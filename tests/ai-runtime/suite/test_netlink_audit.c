/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_netlink_audit.c - B5-3：netlink 人类写面收口单测（L1 可跑，无 AI 内核）。
 *
 * 覆盖：
 *  1. /proc/ai/control 固定面解析（纯函数 + fixture）：合法/畸形/空/重复/CRLF；
 *     domain 命中、param 名字+域命中；
 *  2. 读不到 control（不存在路径/空文件）= load 失败 → 调用方必须拒绝；
 *  3. 发送前审计行：ALLOW/local-yes、DENY/local-no、DENY/non-tty 三态，
 *     行格式 uid/user/mode=netlink/tool/args/result/lease/danger/confirm；
 *  4. 审计不可写不阻塞（返回 -1 且不崩溃；stderr 明示）；
 *  5. 非 tty fail-closed（stdin /dev/null → -1）；
 *  6. -EACCES/-EPERM 的 CAP_SYS_ADMIN 追加文案。
 *
 * 编译：gcc -DNL_CTRL_PARSE_ONLY test_netlink_audit.c cmd_netlink.c
 * （tests/Makefile 的 ai-runtime 目标负责挂链）。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

struct nl_control_set;

/* cmd_netlink.c 在 -DNL_CTRL_PARSE_ONLY 下导出的纯函数 */
extern struct nl_control_set *nl_control_new(void);
extern void nl_control_free(struct nl_control_set *set);
extern int nl_control_parse(const char *text, struct nl_control_set *set);
extern int nl_control_load_from(const char *path,
				struct nl_control_set **out);
extern int nl_control_has_domain(const struct nl_control_set *set,
				 unsigned int domain);
extern int nl_control_has_name(const struct nl_control_set *set,
			       const char *name);
extern int nl_control_has_param(const struct nl_control_set *set,
				unsigned int domain, const char *name);
extern void nl_audit_build_args(char *buf, size_t cap, const char *op,
				int domain, const char *param, size_t n);
extern int nl_audit_format(char *buf, size_t cap, const char *ts,
			   unsigned int uid, const char *user,
			   const char *tool, const char *args,
			   const char *result, const char *confirm);
extern int nl_audit_write(const char *tool, const char *args,
			  const char *result, const char *confirm);
extern int nl_confirm_read(char *buf, size_t cap);
extern const char *nl_cap_hint(int kern_err);

static int g_checks;
static int g_fails;

#define CHECK(cond) do { \
	g_checks++; \
	if (!(cond)) { \
		g_fails++; \
		printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
	} \
} while (0)

static const char *const CONTROL_FIXTURE =
	"mm.swappiness domain=2 [real] min=0 max=200 current=60 default=60\n"
	"sched.nice domain=1 [real] min=-20 max=19 current=0 default=0\n"
	"llm.top_k domain=6 [real] min=1 max=100 current=40 default=40\n";

static void write_text(const char *path, const char *text)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		printf("FAIL: fopen %s: %s\n", path, strerror(errno));
		g_fails++;
		return;
	}
	fwrite(text, 1, strlen(text), f);
	fclose(f);
}

static char *read_text(const char *path)
{
	FILE *f = fopen(path, "rb");
	char *buf;
	long n;

	if (!f)
		return NULL;
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (n < 0) {
		fclose(f);
		return NULL;
	}
	buf = malloc((size_t)n + 1);
	if (!buf) {
		fclose(f);
		return NULL;
	}
	if (fread(buf, 1, (size_t)n, f) != (size_t)n)
		n = 0;
	buf[n] = '\0';
	fclose(f);
	return buf;
}

static void test_control_parse(void)
{
	struct nl_control_set *set = nl_control_new();
	struct nl_control_set *bad;

	CHECK(set != NULL);
	if (!set)
		return;

	CHECK(nl_control_parse(CONTROL_FIXTURE, set) == 0);
	CHECK(set && nl_control_has_name(set, "mm.swappiness"));
	CHECK(nl_control_has_name(set, "sched.nice"));
	CHECK(nl_control_has_name(set, "llm.top_k"));
	CHECK(!nl_control_has_name(set, "nope.param"));
	CHECK(!nl_control_has_name(set, ""));
	CHECK(nl_control_has_domain(set, 1));
	CHECK(nl_control_has_domain(set, 2));
	CHECK(nl_control_has_domain(set, 6));
	CHECK(!nl_control_has_domain(set, 0));
	CHECK(!nl_control_has_domain(set, 12));
	CHECK(nl_control_has_param(set, 2, "mm.swappiness"));
	CHECK(nl_control_has_param(set, 1, "sched.nice"));
	CHECK(!nl_control_has_param(set, 1, "mm.swappiness")); /* 域不一致 */
	CHECK(!nl_control_has_param(set, 2, "nope.param"));
	nl_control_free(set);

	/* 空文本 / 全畸形：解析必须失败（fail-closed 的原料） */
	bad = nl_control_new();
	CHECK(bad != NULL);
	CHECK(nl_control_parse("", bad) == -1);
	CHECK(nl_control_parse("\n\n", bad) == -1);
	CHECK(nl_control_parse("junk line without pattern\n", bad) == -1);
	CHECK(nl_control_parse("x domain=2 min=0 max=1 current=0 default=0\n",
			       bad) == -1); /* 缺 [real] */

	/* 混入畸形行：只收合法项 */
	CHECK(nl_control_parse("junk\n"
			       "a.b domain=3 [real] min=0 max=1 current=0 default=0\n"
			       "b.c domain=x [real] min=0 max=1 current=0 default=0\n",
			       bad) == 0);
	CHECK(nl_control_has_name(bad, "a.b"));
	CHECK(!nl_control_has_name(bad, "b.c"));
	CHECK(nl_control_has_domain(bad, 3));

	/* 重复名字去重（保留首个 domain） */
	CHECK(nl_control_parse("a.b domain=3 [real] min=0 max=1 current=0 default=0\n"
			       "a.b domain=4 [real] min=0 max=1 current=0 default=0\n",
			       bad) == 0);
	CHECK(nl_control_has_param(bad, 3, "a.b"));
	CHECK(!nl_control_has_param(bad, 4, "a.b"));

	/* CRLF 行尾（gate 可能面对 CRLF fixture） */
	CHECK(nl_control_parse("a.b domain=3 [real] min=0 max=1 current=0 default=0\r\n",
			       bad) == 0);
	CHECK(nl_control_has_name(bad, "a.b"));
	nl_control_free(bad);
}

static void test_control_load(void)
{
	char dir[] = "/tmp/nl_audit_ctrl_XXXXXX";
	char path[512];
	char empty[512];
	char *d;
	struct nl_control_set *set = NULL;

	d = mkdtemp(dir);
	CHECK(d != NULL);
	if (!d)
		return;
	snprintf(path, sizeof(path), "%s/control.txt", dir);
	snprintf(empty, sizeof(empty), "%s/empty.txt", dir);
	write_text(path, CONTROL_FIXTURE);
	write_text(empty, "");

	/* 读不到 = 拒绝（不猜） */
	CHECK(nl_control_load_from("/nonexistent/ai-control-path", &set) == -1);
	CHECK(set == NULL);

	/* 空文件 = 拒绝 */
	CHECK(nl_control_load_from(empty, &set) == -1);
	CHECK(set == NULL);

	/* fixture 文件 = 成功 */
	CHECK(nl_control_load_from(path, &set) == 0);
	CHECK(set != NULL);
	if (set) {
		CHECK(nl_control_has_param(set, 2, "mm.swappiness"));
		nl_control_free(set);
	}
	unlink(path);
	unlink(empty);
	rmdir(dir);
}

static void test_audit_args(void)
{
	char buf[256];

	nl_audit_build_args(buf, sizeof(buf), "act", 2, "-", 1);
	CHECK(strcmp(buf, "op=act;domain=2;param=-;n=1") == 0);

	nl_audit_build_args(buf, sizeof(buf), "act2", 6, "llm.top_k", 1);
	CHECK(strcmp(buf, "op=act2;domain=6;param=llm.top_k;n=1") == 0);

	nl_audit_build_args(buf, sizeof(buf), "act2batch", -1, "-", 3);
	CHECK(strcmp(buf, "op=act2batch;domain=-;param=-;n=3") == 0);

	/* 清洗：空白/分号/换行不得注入成新字段 */
	nl_audit_build_args(buf, sizeof(buf), "act2", 1, "a b;c\nd", 1);
	CHECK(strcmp(buf, "op=act2;domain=1;param=a_b_c_d;n=1") == 0);
}

static void test_audit_line(void)
{
	char buf[512];

	nl_audit_format(buf, sizeof(buf), "2026-12-01T00:00:00+0000", 1000,
			"tester", "netlink-act2",
			"op=act2;domain=2;param=mm.swappiness;n=1",
			"ALLOW", "local-yes");
	CHECK(strcmp(buf,
		     "2026-12-01T00:00:00+0000 uid=1000 user=tester "
		     "mode=netlink tool=netlink-act2 "
		     "args=op=act2;domain=2;param=mm.swappiness;n=1 "
		     "result=ALLOW lease=- danger=D3+ confirm=local-yes\n") == 0);
}

static void test_audit_write(void)
{
	char dir[] = "/tmp/nl_audit_home_XXXXXX";
	char path[512];
	char notdir[512];
	struct stat st;
	char *d;
	char *text;

	d = mkdtemp(dir);
	CHECK(d != NULL);
	if (!d)
		return;
	snprintf(path, sizeof(path), "%s/.aikernel/audit.log", dir);
	snprintf(notdir, sizeof(notdir), "%s/regular-file", dir);
	CHECK(setenv("HOME", dir, 1) == 0);

	/* 三态：发送成功 / 本地拒绝 / 非 tty */
	CHECK(nl_audit_write("netlink-act", "op=act;domain=2;param=-;n=1",
			     "ALLOW", "local-yes") == 0);
	CHECK(nl_audit_write("netlink-act", "op=act;domain=2;param=-;n=1",
			     "DENY", "local-no") == 0);
	CHECK(nl_audit_write("netlink-act", "op=act;domain=2;param=-;n=1",
			     "DENY", "non-tty") == 0);

	CHECK(stat(path, &st) == 0);
	CHECK((st.st_mode & 0777) == 0600);
	text = read_text(path);
	CHECK(text != NULL);
	if (text) {
		CHECK(strstr(text, "uid=") != NULL);
		CHECK(strstr(text, " user=") != NULL);
		CHECK(strstr(text, " mode=netlink ") != NULL);
		CHECK(strstr(text, " tool=netlink-act ") != NULL);
		CHECK(strstr(text, " args=op=act;domain=2;param=-;n=1 ") != NULL);
		CHECK(strstr(text, " result=ALLOW lease=- danger=D3+ "
				   "confirm=local-yes\n") != NULL);
		CHECK(strstr(text, " result=DENY lease=- danger=D3+ "
				   "confirm=local-no\n") != NULL);
		CHECK(strstr(text, " result=DENY lease=- danger=D3+ "
				   "confirm=non-tty\n") != NULL);
		/* 无 token/key 字段 */
		CHECK(strstr(text, "token=") == NULL);
		CHECK(strstr(text, "key=") == NULL);
		free(text);
	}

	/* 审计目录不可创建 → 返回 -1（调用方仍应发送，不阻塞） */
	write_text(notdir, "x");
	CHECK(setenv("HOME", notdir, 1) == 0);
	CHECK(nl_audit_write("netlink-reg", "op=reg;domain=-;param=-;n=0",
			     "DENY", "none") == -1);
	CHECK(unsetenv("HOME") == 0);
	unlink(path);
	unlink(notdir);
	rmdir(dir);
}

static void test_confirm_gate(void)
{
	char buf[16];

	/* stdin /dev/null：非 tty → fail-closed（返回 -1，不进入 fgets） */
	CHECK(freopen("/dev/null", "r", stdin) != NULL);
	CHECK(nl_confirm_read(buf, sizeof(buf)) == -1);
}

static void test_cap_hint(void)
{
	const char *want =
		"需要 CAP_SYS_ADMIN（root）；非 root 无法执行，未做任何修改";

	CHECK(nl_cap_hint(EACCES) != NULL);
	CHECK(strcmp(nl_cap_hint(EACCES), want) == 0);
	CHECK(strcmp(nl_cap_hint(EPERM), want) == 0);
	CHECK(nl_cap_hint(0) == NULL);
	CHECK(nl_cap_hint(EINVAL) == NULL);
}

int main(void)
{
	test_control_parse();
	test_control_load();
	test_audit_args();
	test_audit_line();
	test_audit_write();
	test_cap_hint();
	test_confirm_gate();	/* 最后：stdin 已重定向到 /dev/null */

	printf("test_netlink_audit: %d checks, %s\n",
	       g_checks, g_fails ? "FAIL" : "all pass");
	return g_fails ? 1 : 0;
}
