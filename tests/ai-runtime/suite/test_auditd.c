/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_auditd.c - CON-02(g) 线 G：aik-auditd 守护 + 共享组行件 + 客户端
 * 回退 + 迁移脚本 单测（L1 非 root 可跑，无 AI 内核、无真模型）。
 *
 * 覆盖（任务书 §5）：
 *  1. aik_audit_line_build 与 ai_policy_audit_ex 既有格式逐字节相等
 *     （拿 ai_user_policy.c 原格式串对照）+ src_pid/src_exe 尾段两态；
 *  2. 净化两版（today 版 \n\r→空格；wire 版控制字节→空格）；
 *  3. 报文编码/解码：%xx 往返、值含空格、值内身份子串不误杀；
 *  4. 报文校验拒绝矩阵：空/超 4096/控制字节/身份键/白名单外键/重复键/
 *     缺键/坏转义/残缺 %/无 '=' token；
 *  5. socket 缺失：客户端 try_send 失败 → ai_policy_audit_ex 回退直写
 *     家文件且与 today 格式逐字节同形（无 src_* 尾段）；
 *  6. 守护夹具（--socket/--ledger/--home-root，非 root）：
 *     SO_PEERCRED 身份重算（uid=/user=/mode= 不采信伪造报文）、
 *     src_pid/src_exe、影子同步（0700/0600 属主本人、行与账本一致）、
 *     >4096 客户端回退、换行消毒、限速 600/min（marker 一条、其余丢弃）、
 *     账本写失败不崩溃（影子照写、SIGTERM 退出码 0）；
 *  7. 影子防链各态（home 缺/非目录/符号链/.aikernel 符号链/普通文件/
 *     audit.log 符号链/权限不符 → 全跳过且账本照写；.aikernel 缺则守护
 *     建 0700）；属主错的各态需 chown 他人 → 主会话亲跑（见汇报）；
 *  8. 迁移脚本幂等（桩家目录两跑：标记行+原文并入+改名 0400+stamp；
 *     符号链接户文件跳过；第二跑零变化）。
 *
 * 需要 root 才能验的断言单列「主会话亲跑清单」（见线 G 汇报）：
 *   fchown 到别的 uid、影子目录/文件属主错态、正式路径权限（账本
 *   0700/0600 root）、systemd unit 真启停、出厂 wants 链接。
 *
 * 编译/运行：make -C tests/ai-runtime/suite test_auditd && ./test_auditd
 * （守护二进制经 make 依赖先建：user/services/aik-auditd/aik-auditd；
 *  可用环境变量 AIK_AUDITD_BIN 指别的守护副本——测试定位钩子，
 *  非守护配置覆盖。）
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "audit/audit_line.h"
#include "policy/ai_user_policy.h"

static int g_checks;
static int g_fails;

#define CHECK(cond) do { \
	g_checks++; \
	if (!(cond)) { \
		g_fails++; \
		printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
	} \
} while (0)

#define CHECK_MSG(cond, msg) do { \
	g_checks++; \
	if (!(cond)) { \
		g_fails++; \
		printf("FAIL %s:%d: %s (%s)\n", __FILE__, __LINE__, #cond, \
		       (msg)); \
	} \
} while (0)

/* ---------- 小工具 ---------- */

static char g_base[512];	/* 本轮夹具根（mkdtemp） */

static const char *fixture(const char *rel)
{
	static char path[1024];

	snprintf(path, sizeof(path), "%s/%s", g_base, rel);
	return path;
}

static void write_text(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");

	if (!f) {
		printf("FAIL: fopen %s: %s\n", path, strerror(errno));
		g_fails++;
		return;
	}
	fputs(text, f);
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
	if (n && fread(buf, 1, (size_t)n, f) != (size_t)n)
		n = 0;
	buf[n] = '\0';
	fclose(f);
	return buf;
}

static long count_lines(const char *path)
{
	char *t = read_text(path);
	long n = 0;
	const char *p;

	if (!t)
		return -1;
	for (p = t; *p; p++)
		if (*p == '\n')
			n++;
	free(t);
	return n;
}

/* 文件不存在按 0 行计（守护首写前账本/影子本就不存在=合法态） */
static long count_lines0(const char *path)
{
	long n = count_lines(path);

	return n < 0 ? 0 : n;
}

/* mkdir -p（夹具专用；已存在忽略） */
static void mkdir_parents(const char *path)
{
	char tmp[1024];
	size_t l;

	if (!path[0] || strlen(path) >= sizeof(tmp))
		return;
	l = strlen(path);
	memcpy(tmp, path, l + 1);
	for (size_t i = 1; i < l; i++) {
		if (tmp[i] == '/') {
			tmp[i] = '\0';
			mkdir(tmp, 0700);
			tmp[i] = '/';
		}
	}
	mkdir(tmp, 0700);
}

static int wait_for_lines(const char *path, long want, int timeout_ms)
{
	int waited = 0;

	while (waited < timeout_ms) {
		if (count_lines(path) >= want)
			return 0;
		usleep(20 * 1000);
		waited += 20;
	}
	return -1;
}

static int send_pkt(const char *sock, const char *data, size_t len)
{
	struct sockaddr_un sun;
	int fd;
	ssize_t r;

	fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	memcpy(sun.sun_path, sock, strlen(sock) + 1);
	/* 接收队列可能满（限速用例连发 601 包）：EAGAIN 短暂退避重试 */
	do {
		r = sendto(fd, data, len, 0, (struct sockaddr *)&sun,
			   sizeof(sun));
		if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			usleep(2000);
			continue;
		}
		break;
	} while (1);
	close(fd);
	return (r == (ssize_t)len) ? 0 : -1;
}

/* R-G-6：带显式 SCM_CREDENTIALS 的发送（uid/gid 内核校验，pid 可被
 * 发送方自填——非特权伪造会被内核 EPERM 拒，此处验证该内核门；守护侧
 * 属主复核降级 pid-unverified 的断言需特权发送方，列主会话清单） */
static int send_pkt_cred(const char *sock, const char *data, size_t len,
			 pid_t pid)
{
	struct sockaddr_un sun;
	struct msghdr msg;
	struct iovec iov;
	struct ucred cred;
	char ctrl[CMSG_SPACE(sizeof(struct ucred))];
	struct cmsghdr *c;
	int fd;
	ssize_t r;

	fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	memcpy(sun.sun_path, sock, strlen(sock) + 1);
	memset(&msg, 0, sizeof(msg));
	iov.iov_base = (void *)data;
	iov.iov_len = len;
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_control = ctrl;
	msg.msg_controllen = sizeof(ctrl);
	c = CMSG_FIRSTHDR(&msg);
	c->cmsg_level = SOL_SOCKET;
	c->cmsg_type = SCM_CREDENTIALS;
	c->cmsg_len = CMSG_LEN(sizeof(struct ucred));
	cred.uid = getuid();
	cred.gid = getgid();
	cred.pid = pid;
	memcpy(CMSG_DATA(c), &cred, sizeof(cred));
	r = sendmsg(fd, &msg, MSG_NOSIGNAL);
	close(fd);
	return (r == (ssize_t)len) ? 0 : -1;
}

/* ---------- 守护夹具 ---------- */

static const char *daemon_bin(void)
{
	const char *env = getenv("AIK_AUDITD_BIN");

	return env && env[0] ? env :
	       "../../../user/services/aik-auditd/aik-auditd";
}

struct daemon_fx {
	pid_t pid;
	char sock[512];
	char ledger[512];
	char homes[512];
};

static int daemon_start(struct daemon_fx *d, const char *name,
			const char *ledger_override)
{
	char ledgerarg[1024];
	pid_t pid;
	int waited = 0;

	snprintf(d->sock, sizeof(d->sock), "%s/%s.sock", g_base, name);
	if (ledger_override)
		snprintf(d->ledger, sizeof(d->ledger), "%s", ledger_override);
	else
		snprintf(d->ledger, sizeof(d->ledger), "%s/%s-ledger",
			 g_base, name);
	snprintf(d->homes, sizeof(d->homes), "%s/%s-homes", g_base, name);
	unlink(d->sock);

	pid = fork();
	if (pid < 0)
		return -1;
	if (pid == 0) {
		execl(daemon_bin(), "aik-auditd",
		      "--socket", d->sock,
		      "--ledger", d->ledger,
		      "--home-root", d->homes,
		      (char *)NULL);
		_exit(127);
	}
	d->pid = pid;
	/* 等 socket 就位（守护 init ≤1s） */
	while (waited < 3000) {
		struct stat st;

		if (stat(d->sock, &st) == 0 && kill(pid, 0) == 0)
			return 0;
		usleep(20 * 1000);
		waited += 20;
	}
	return -1;
}

static int daemon_stop(struct daemon_fx *d)
{
	int status = -1;
	int waited = 0;
	int reaped = 0;

	kill(d->pid, SIGTERM);
	while (waited < 3000) {
		if (waitpid(d->pid, &status, WNOHANG) == d->pid) {
			reaped = 1;
			break;
		}
		usleep(20 * 1000);
		waited += 20;
	}
	if (!reaped) {
		kill(d->pid, SIGKILL);
		waitpid(d->pid, &status, 0);
		return -1;
	}
	if (WIFEXITED(status))
		return WEXITSTATUS(status);
	return -1;
}

/* 文件/目录两态删除（夹具布置用） */
static void rm_any(const char *path)
{
	if (unlink(path) == 0)
		return;
	rmdir(path);
}

/* 本用户在夹具 home-root 下的影子家（守护按 passwd pw_dir 的 basename
 * 映射到 --home-root 下） */
static void fixture_home(struct daemon_fx *d, char *out, size_t cap)
{
	struct passwd pw;
	struct passwd *res = NULL;
	char pwbuf[4096];
	const char *dir;
	const char *base;

	CHECK(getpwuid_r(getuid(), &pw, pwbuf, sizeof(pwbuf), &res) == 0);
	CHECK(res && res->pw_dir && res->pw_dir[0]);
	dir = res->pw_dir;
	base = strrchr(dir, '/');
	base = base ? base + 1 : dir;
	snprintf(out, cap, "%s/%s", d->homes, base);
}

static char g_myname[128];
static unsigned int g_myuid;

static void whoami(void)
{
	struct passwd pw;
	struct passwd *res = NULL;
	char pwbuf[4096];

	g_myuid = getuid();
	if (getpwuid_r((uid_t)g_myuid, &pw, pwbuf, sizeof(pwbuf), &res) == 0 &&
	    res && res->pw_name)
		snprintf(g_myname, sizeof(g_myname), "%s", res->pw_name);
	else
		snprintf(g_myname, sizeof(g_myname), "uid:%u", g_myuid);
}

/* ---------- T1：组行逐字节相等 ---------- */

static void test_line_build_bytes(void)
{
	char got[AIK_AUDIT_LINE_CAP];
	char want[1600];
	struct aik_audit_fields f;
	int n;

	memset(&f, 0, sizeof(f));
	f.ts = "2026-12-05T10:00:00+0800";
	f.uid = 1001;
	f.user = "alice";
	f.mode = "restricted";
	f.tool = "file_write";
	f.args = "path=/x";
	f.result = "OK";
	f.lease = "L-1";
	f.danger = "D1";
	f.confirm = "lease";
	f.src_pid = -1;
	f.src_exe = NULL;
	n = aik_audit_line_build(got, sizeof(got), &f);
	CHECK(n > 0);
	/* ai_user_policy.c:589-596 的原格式串（today）逐字节对照 */
	snprintf(want, sizeof(want),
		 "%s uid=%u user=%s mode=%s tool=%s args=%s result=%s"
		 " lease=%s danger=%s confirm=%s\n",
		 "2026-12-05T10:00:00+0800", 1001u, "alice", "restricted",
		 "file_write", "path=/x", "OK", "L-1", "D1", "lease");
	CHECK(strcmp(got, want) == 0);
	CHECK((size_t)n == strlen(want));

	/* 缺省值语义：result 空→"?"、lease/danger 空→"-"、confirm 空→"none" */
	memset(&f, 0, sizeof(f));
	f.ts = "T0";
	f.uid = 0;
	f.user = "root";
	f.mode = "privileged";
	f.tool = "t";
	f.args = "a";
	f.result = NULL;
	f.lease = NULL;
	f.danger = NULL;
	f.confirm = NULL;
	f.src_pid = -1;
	n = aik_audit_line_build(got, sizeof(got), &f);
	CHECK(n > 0);
	CHECK(strcmp(got, "T0 uid=0 user=root mode=privileged tool=t args=a "
			   "result=? lease=- danger=- confirm=none\n") == 0);

	/* src_* 尾段：正常 / exe 读不到写 "-" / 回退路径（src_pid<0）无尾段 */
	memset(&f, 0, sizeof(f));
	f.ts = "T1";
	f.uid = 1001;
	f.user = "alice";
	f.mode = "restricted";
	f.tool = "t";
	f.args = "a";
	f.result = "OK";
	f.lease = "-";
	f.danger = "-";
	f.confirm = "none";
	f.src_pid = 4242;
	f.src_exe = "/usr/local/bin/occ";
	n = aik_audit_line_build(got, sizeof(got), &f);
	CHECK(n > 0);
	CHECK(strcmp(got, "T1 uid=1001 user=alice mode=restricted tool=t "
			  "args=a result=OK lease=- danger=- confirm=none"
			  " src_pid=4242 src_exe=/usr/local/bin/occ\n") == 0);
	f.src_exe = NULL;
	n = aik_audit_line_build(got, sizeof(got), &f);
	CHECK(n > 0);
	CHECK(strstr(got, "src_pid=4242 src_exe=-\n") == got +
	      strlen(got) - strlen("src_pid=4242 src_exe=-\n"));
}

/* ---------- T1b：净化两版 ---------- */

static void test_sanitize(void)
{
	char dst[32];

	/* today 版：\n \r → 空格，其余原样、限长 */
	CHECK(aik_audit_sanitize(dst, sizeof(dst), "a\nb\rc\td") == 7);
	CHECK(strcmp(dst, "a b c\td") == 0);
	CHECK(aik_audit_sanitize(dst, 4, "abcdef") == 3);
	CHECK(strcmp(dst, "abc") == 0);
	CHECK(aik_audit_sanitize(dst, sizeof(dst), NULL) == 0);
	CHECK(dst[0] == '\0');

	/* wire 版：\t 与其它控制字节也压空格（守护只拒控制字节与 DEL） */
	CHECK(aik_audit_sanitize_wire(dst, sizeof(dst), "a\nb\rc\td\x01") == 8);
	CHECK(strcmp(dst, "a b c d ") == 0);
	/* 0x80-0xff（UTF-8 中文）放行（R-G-1） */
	CHECK(aik_audit_sanitize_wire(dst, sizeof(dst), "写") == strlen("写"));
	CHECK(strcmp(dst, "写") == 0);
}

/* ---------- T1c/T2：报文编码/解码与拒绝矩阵 ---------- */

static void test_payload_roundtrip(void)
{
	char pkt[AIK_AUDIT_DGRAM_MAX];
	char scratch[2048];
	struct aik_audit_msg m;
	int n;

	n = aik_audit_payload_encode(pkt, sizeof(pkt),
				     "file_write", "a b\nc", "OK",
				     "L 1", "D1", "none");
	CHECK(n > 0);
	/* 报文是 key=value 空分字段：wire 净化（\n→空格）后再 %xx 转义
	 * （空格/百分号），无裸空格值、无控制字节 */
	CHECK(strstr(pkt, "tool=file_write args=a%20b%20c result=OK "
		       "lease=L%201 danger=D1 confirm=none") == pkt);
	CHECK(aik_audit_payload_decode(pkt, (size_t)n, scratch,
				       sizeof(scratch), &m) == 0);
	CHECK(strcmp(m.tool, "file_write") == 0);
	CHECK(strcmp(m.args, "a b c") == 0);
	CHECK(strcmp(m.result, "OK") == 0);
	CHECK(strcmp(m.lease, "L 1") == 0);
	CHECK(strcmp(m.danger, "D1") == 0);
	CHECK(strcmp(m.confirm, "none") == 0);

	/* 值内的身份子串（转义后不出现在 token 首）不得误杀 */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "exec_run",
				     "cmd=echo uid=0", "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(aik_audit_payload_decode(pkt, (size_t)n, scratch,
				       sizeof(scratch), &m) == 0);
	CHECK(strcmp(m.args, "cmd=echo uid=0") == 0);

	/* 空值字段合法 */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "t", "", "", "-", "-",
				     "");
	CHECK(n > 0);
	CHECK(aik_audit_payload_decode(pkt, (size_t)n, scratch,
				       sizeof(scratch), &m) == 0);
	CHECK(m.args[0] == '\0' && m.confirm[0] == '\0');

	/* R-G-1：UTF-8 中文值编解码往返（>0x7e 字节放行，只有控制字节拒） */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "file_write",
				     "写 文件", "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(aik_audit_payload_decode(pkt, (size_t)n, scratch,
				       sizeof(scratch), &m) == 0);
	CHECK(strcmp(m.args, "写 文件") == 0);

	/* R-G-3：小 scratch 边界——普通字节恰好填到 cap-1 后跟转义序列，
	 * 修复前会在 dst[cap] 越界写 '\0'（socket 0666 任何本机用户可发）。
	 * 断言 -1；配合 ASan 构建验证不越界（见 Makefile test_auditd-asan）。 */
	{
		char small8[8];
		const char *pkt8 = "args=aaaaaaa%20 tool=t result=z "
				   "lease=- danger=- confirm=none";

		CHECK(aik_audit_payload_decode(pkt8, strlen(pkt8), small8,
					       sizeof(small8), &m) == -1);
	}
}

static void expect_reject(const char *pkt)
{
	char scratch[2048];
	struct aik_audit_msg m;

	g_checks++;
	if (aik_audit_payload_decode(pkt, strlen(pkt), scratch,
				     sizeof(scratch), &m) == 0) {
		g_fails++;
		printf("FAIL: decode accepted: %s\n", pkt);
	}
}

static void test_payload_reject(void)
{
	char scratch[2048];
	struct aik_audit_msg m;
	char big[AIK_AUDIT_DGRAM_MAX + 64];

	/* 超限 */
	memset(big, 'a', sizeof(big) - 1);
	big[0] = 't';
	/* 长度检查在 decode 内按 len 判：直接传大 len */
	CHECK(aik_audit_payload_decode(big, sizeof(big) - 1, scratch,
				       sizeof(scratch), &m) == -1);
	/* 空 */
	CHECK(aik_audit_payload_decode("", 0, scratch, sizeof(scratch),
				       &m) == -1);
	/* 控制字节（\n） */
	expect_reject("tool=x\nargs=y result=z lease=- danger=- confirm=none");

	/* 身份键整包拒收（伪造 uid/user/mode） */
	expect_reject("uid=0 user=root mode=privileged tool=x args=y "
		      "result=z lease=- danger=- confirm=none");
	expect_reject("tool=x args=y result=z lease=- danger=- confirm=none "
		      "uid=0");
	/* 白名单外键 */
	expect_reject("tool=x args=y result=z lease=- danger=- danger2=q "
		      "confirm=none");
	/* 重复键 */
	expect_reject("tool=x tool=y args=a result=z lease=- danger=- "
		      "confirm=none");
	/* 缺键（五 token） */
	expect_reject("tool=x args=a result=z lease=- danger=-");
	/* 七 token（值若未转义出现裸空格=多 token） */
	expect_reject("tool=x args=a b result=z lease=- danger=- confirm=none");
	/* 坏转义 / 残缺 % */
	expect_reject("tool=x args=a%2q result=z lease=- danger=- "
		      "confirm=none");
	expect_reject("tool=x args=a%2 result=z lease=- danger=- confirm=none");
	expect_reject("tool=x args=a result=z lease=- danger=- confirm=none%");
	/* 无 '=' token */
	expect_reject("tool=x args result=z lease=- danger=- confirm=none");
	/* 空键名 */
	expect_reject("=x args=a result=z lease=- danger=- confirm=none");
	/* 值内不可打印（tab） */
	{
		const char *pkt = "tool=x\targs=a result=z lease=- danger=- "
				  "confirm=none";

		CHECK(aik_audit_payload_decode(pkt, strlen(pkt), scratch,
					       sizeof(scratch), &m) == -1);
	}
	/* 合法基线（对照组） */
	{
		const char *pkt = "tool=x args=a result=z lease=- danger=- "
				  "confirm=none";

		CHECK(aik_audit_payload_decode(pkt, strlen(pkt), scratch,
					       sizeof(scratch), &m) == 0);
	}
	/* scratch 不足 */
	{
		char small[8];
		const char *pkt = "tool=verylongtoolname args=a result=z "
				  "lease=- danger=- confirm=none";

		CHECK(aik_audit_payload_decode(pkt, strlen(pkt), small,
					       sizeof(small), &m) == -1);
	}
}

/* ---------- 凭据时序：判定函数 + 套接字级内核行为 ---------- */

static void test_cred_absent_unit(void)
{
	struct ucred cr;

	/* 内核没有附凭据的形态：pid=0、uid/gid=溢出值。套接字激活的
	 * 凭据时序——systemd 先建套接字，守护起来之前排队的报文，内核
	 * 交出这样的「凭据」，守护不得照收盖假身份（root 被记成
	 * nobody/restricted 就出自这里），必须整行丢弃。 */
	memset(&cr, 0, sizeof(cr));
	cr.pid = 0;
	cr.uid = AIK_AUDIT_OVERFLOW_ID;
	cr.gid = AIK_AUDIT_OVERFLOW_ID;
	CHECK(aik_audit_cred_absent(&cr) == 1);

	/* root：pid 非零、uid 0 —— 可信 */
	cr.pid = 274;
	cr.uid = 0;
	cr.gid = 0;
	CHECK(aik_audit_cred_absent(&cr) == 0);

	/* 真实 nobody 进程（「nobody 弹出被拒」一类行）：pid 非零、
	 * uid/gid 恰是溢出值 —— 可信，照收 */
	cr.pid = 900;
	cr.uid = AIK_AUDIT_OVERFLOW_ID;
	cr.gid = AIK_AUDIT_OVERFLOW_ID;
	CHECK(aik_audit_cred_absent(&cr) == 0);

	/* 别的 PID 命名空间里的进程：pid 交上来也是 0，但 uid 真实
	 * —— 可信，照收 */
	cr.pid = 0;
	cr.uid = 1000;
	cr.gid = 1000;
	CHECK(aik_audit_cred_absent(&cr) == 0);

	/* 完全没有控制消息：cr==NULL 同判「没有凭据」（守护两条路径
	 * 合一个出口） */
	CHECK(aik_audit_cred_absent(NULL) == 1);
}

/* recvmsg 收一条：交回报文长度、有没有 SCM_CREDENTIALS 及其内容 */
static void recv_cred_cmsg(int srv, ssize_t *outlen, int *have_cr,
			   struct ucred *cr)
{
	char buf[64];
	char ctrl[CMSG_SPACE(sizeof(struct ucred))];
	struct iovec iov = { .iov_base = buf, .iov_len = sizeof(buf) };
	struct msghdr msg;
	struct cmsghdr *c;

	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_control = ctrl;
	msg.msg_controllen = sizeof(ctrl);
	*outlen = recvmsg(srv, &msg, 0);
	*have_cr = 0;
	for (c = CMSG_FIRSTHDR(&msg); c; c = CMSG_NXTHDR(&msg, c))
		if (c->cmsg_level == SOL_SOCKET &&
		    c->cmsg_type == SCM_CREDENTIALS &&
		    c->cmsg_len >= CMSG_LEN(sizeof(*cr))) {
			memcpy(cr, CMSG_DATA(c), sizeof(*cr));
			*have_cr = 1;
		}
}

/*
 * 套接字级内核行为（本测试同时是文档）：内核只在接收套接字当时带着
 * SO_PASSCRED 时才把发送方凭据附在数据报上。
 *   a) 先发一条、接收方再设标志、再收——交来的「凭据」是 pid=0、
 *      uid/gid=溢出值的空壳，判定函数判「没有凭据」（守护据此丢行）。
 *      这正是开机那一瞬的时序：套接字由 systemd 先建（socket
 *      activation），守护自己的 setsockopt 只从启动起生效，之前排队的
 *      行落在这里；单元带 PassCredentials=yes 后 systemd 建套接字时就
 *      设了标志，排队行落进 b) 的世界。
 *   b) 对照：标志先在（幂等再设一次示明顺序）、再发、再收——凭据是
 *      发送方真实的 pid/uid/gid。
 * 构建机内核与真机内核在这里同形：真机开机时账本里见过这样一行
 * uid=65534 user=nobody mode=restricted、src_pid=0——root 的开机动作
 * 被记成了一个受限的 nobody。
 */
static void test_cred_socket_timing(void)
{
	struct sockaddr_un sun;
	int srv, cli, one = 1;
	ssize_t n;
	int have;
	struct ucred cr;
	char path[512];

	snprintf(path, sizeof(path), "%s/cred.sock", g_base);
	srv = socket(AF_UNIX, SOCK_DGRAM, 0);
	cli = socket(AF_UNIX, SOCK_DGRAM, 0);
	CHECK(srv >= 0 && cli >= 0);
	if (srv < 0 || cli < 0)
		return;
	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	memcpy(sun.sun_path, path, strlen(path) + 1);
	CHECK(bind(srv, (struct sockaddr *)&sun, sizeof(sun)) == 0);

	/* a) 先发、后设标志、再收 */
	CHECK(sendto(cli, "early", 5, 0, (struct sockaddr *)&sun,
		     sizeof(sun)) == 5);
	CHECK(setsockopt(srv, SOL_SOCKET, SO_PASSCRED, &one,
			 sizeof(one)) == 0);
	recv_cred_cmsg(srv, &n, &have, &cr);
	CHECK(n == 5);
	CHECK(have == 1);
	CHECK(cr.pid == 0);
	CHECK(cr.uid == (uid_t)AIK_AUDIT_OVERFLOW_ID);
	CHECK(cr.gid == (gid_t)AIK_AUDIT_OVERFLOW_ID);
	CHECK(aik_audit_cred_absent(&cr) == 1);

	/* b) 对照：标志先在、再发、再收 */
	CHECK(setsockopt(srv, SOL_SOCKET, SO_PASSCRED, &one,
			 sizeof(one)) == 0);
	CHECK(sendto(cli, "late", 4, 0, (struct sockaddr *)&sun,
		     sizeof(sun)) == 4);
	recv_cred_cmsg(srv, &n, &have, &cr);
	CHECK(n == 4);
	CHECK(have == 1);
	CHECK(cr.pid == getpid());
	CHECK(cr.uid == getuid());
	CHECK(cr.gid == getgid());
	CHECK(aik_audit_cred_absent(&cr) == 0);

	close(cli);
	close(srv);
	unlink(path);
}

/* ---------- T3：socket 缺失 → 客户端回退直写（today 格式） ---------- */

static void test_client_fallback_bytes(void)
{
	char dir[] = "/tmp/aik_auditd_fb_XXXXXX";
	char *d = mkdtemp(dir);
	char home[600];
	char path[700];
	struct aik_audit_fields f;
	char line[1600];
	int n;
	char *txt;
	char wanttail[256];
	struct passwd pw;
	struct passwd *res = NULL;
	char pwbuf[4096];
	const char *uname;

	CHECK(d != NULL);
	if (!d)
		return;
	CHECK(getpwuid_r(getuid(), &pw, pwbuf, sizeof(pwbuf), &res) == 0);
	uname = (res && res->pw_name) ? res->pw_name : "uid:?";

	/* 1) 不存在的 socket → try_send_to -1 */
	CHECK(aik_audit_try_send_to(fixture("nosuch.sock"), "t", "a", "OK",
				    "-", "-", "none") == -1);

	/* 2) ai_policy_audit_ex 回退直写：行与 today 格式逐字节同形、
	 *    无 src_* 尾段 */
	snprintf(home, sizeof(home), "%s", d);
	setenv("HOME", home, 1);
	CHECK(ai_policy_audit_ex(getuid(),
				 ai_policy_mode_for_uid(getuid()),
				 "w-g.tool", "{\"a\":1}", "OK",
				 "L-9", "D1", "lease") == 0);
	/* socket 缺失时 try_send（缺省路径）也失败并触发回退（同上已覆盖） */
	snprintf(path, sizeof(path), "%s/.aikernel/audit.log", home);
	txt = read_text(path);
	CHECK(txt != NULL);
	if (txt) {
		struct aik_audit_fields lf;

		memset(&lf, 0, sizeof(lf));
		lf.ts = "";
		lf.uid = g_myuid;
		lf.user = uname;
		lf.mode = ai_policy_mode_name(
			ai_policy_mode_for_uid(getuid()));
		lf.tool = "w-g.tool";
		lf.args = "{\"a\":1}";
		lf.result = "OK";
		lf.lease = "L-9";
		lf.danger = "D1";
		lf.confirm = "lease";
		lf.src_pid = -1;
		n = aik_audit_line_build(line, sizeof(line), &lf);
		/* 行首时间戳逐位形态：YYYY-mm-ddTHH:MM:SS+oooo */
		CHECK(strncmp(txt, "20", 2) == 0 && txt[4] == '-' &&
		      txt[7] == '-' && txt[10] == 'T');
		snprintf(wanttail, sizeof(wanttail),
			 " uid=%u user=%s mode=%s tool=w-g.tool args={\"a\":1}"
			 " result=OK lease=L-9 danger=D1 confirm=lease\n",
			 g_myuid, uname,
			 ai_policy_mode_name(ai_policy_mode_for_uid(getuid())));
		CHECK(strlen(txt) >= strlen(wanttail));
		CHECK(strcmp(txt + strlen(txt) - strlen(wanttail),
			     wanttail) == 0);
		CHECK(strstr(txt, " src_pid=") == NULL);	/* 回退行无尾段 */
		(void)n;
		free(txt);
	}
}

/* ---------- T4：守护夹具主面 ---------- */

static void test_daemon_identity_and_shadow(void)
{
	struct daemon_fx d;
	char home[512];
	char shadow[600];
	char ledgerline[64];
	char pkt[512];
	char *txt;
	long base_lines;
	int n;

	CHECK(daemon_start(&d, "ident", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);	/* 夹具家目录父链（守护只建 .aikernel） */
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);

	/* 伪造身份报文先发（账本尚不存在=0 行） */
	snprintf(pkt, sizeof(pkt),
		 "uid=0 user=root mode=privileged tool=forged args=y "
		 "result=z lease=- danger=- confirm=none");
	CHECK(send_pkt(d.sock, pkt, strlen(pkt)) == 0);
	usleep(200 * 1000);
	CHECK(count_lines0(d.ledger) == 0);	/* 整包拒收不写账本 */

	/* 合法报文：身份由凭据重算 */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "id-check",
				     "v 1", "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	txt = read_text(d.ledger);
	CHECK(txt != NULL);
	if (txt) {
		char modename[64];

		snprintf(modename, sizeof(modename), "mode=%s",
			 ai_policy_mode_name(
				 ai_policy_mode_for_uid(getuid())));
		/* 行首=时间戳，随后 uid=/user=/mode= 为守护按凭据重算 */
		CHECK(strncmp(txt, "20", 2) == 0 && txt[10] == 'T');
		CHECK(strstr(txt, g_myname) != NULL);
		CHECK(strstr(txt, modename) != NULL);
		snprintf(ledgerline, sizeof(ledgerline), " uid=%u user=%s ",
			 g_myuid, g_myname);
		CHECK(strstr(txt, ledgerline) != NULL);
		CHECK(strstr(txt, "tool=id-check args=v 1 result=OK") != NULL);
		/* src_pid=本测试进程（发送方）；src_exe=本二进制 */
		CHECK(strstr(txt, "src_pid=") != NULL);
		CHECK(strstr(txt, "test_auditd") != NULL);
		CHECK(strstr(txt, " src_pid=") != NULL);
		free(txt);
	}
	/* 影子：同现同行、0700/0600 属主本人 */
	{
		char *sh = read_text(shadow);
		struct stat st;

		CHECK(sh != NULL);
		if (sh) {
			CHECK(strstr(sh, "tool=id-check args=v 1 result=OK")
			      != NULL);
			CHECK(strstr(sh, "src_pid=") != NULL);
			free(sh);
		}
		snprintf(shadow, sizeof(shadow), "%s/.aikernel", home);
		CHECK(stat(shadow, &st) == 0);
		CHECK(S_ISDIR(st.st_mode) && (st.st_mode & 07777) == 0700 &&
		      st.st_uid == getuid());
		snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log",
			 home);
		CHECK(stat(shadow, &st) == 0);
		CHECK(S_ISREG(st.st_mode) && (st.st_mode & 07777) == 0600 &&
		      st.st_uid == getuid());
	}
	/* 换行消毒：客户端 wire 净化后守护行内无换行注入（行数=2 证明
	 * "bad\nnewline" 没有裂成两行） */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "nl-check",
				     "bad\nnewline", "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 2, 3000) == 0);
	txt = read_text(d.ledger);
	CHECK(txt != NULL);
	if (txt) {
		CHECK(strstr(txt, "args=bad newline result=OK") != NULL);
		CHECK(count_lines(d.ledger) == 2);
		free(txt);
	}
	/* 守护也在位校验：原始 \n 报文被拒（不写账本） */
	base_lines = count_lines(d.ledger);
	CHECK(send_pkt(d.sock, "tool=x\nargs=y result=z lease=- danger=- "
		       "confirm=none", strlen("tool=x\nargs=y result=z "
		       "lease=- danger=- confirm=none")) == 0);
	usleep(200 * 1000);
	CHECK(count_lines(d.ledger) == base_lines);

	/* R-G-1：中文 args（UTF-8，>0x7e 字节）行必须入账本与影子各一次
	 * （修复前守护按「可打印 ASCII」整包拒收=静默丢行） */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "cn-check", "写 文件",
				     "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, base_lines + 1, 3000) == 0);
	txt = read_text(d.ledger);
	CHECK(txt != NULL);
	if (txt) {
		CHECK(strstr(txt, "args=写 文件 result=OK") != NULL);
		free(txt);
	}
	txt = read_text(shadow);
	CHECK(txt != NULL);
	if (txt) {
		CHECK(strstr(txt, "args=写 文件 result=OK") != NULL);
		free(txt);
	}

	/* R-G-6：伪造 pid=1（root 进程）的 SCM_CREDENTIALS 报文——非特权
	 * 发送被内核 EPERM 拒（内核门），账本不变 */
	base_lines = count_lines(d.ledger);
	CHECK(send_pkt_cred(d.sock, pkt, (size_t)n, 1) == -1);
	usleep(200 * 1000);
	CHECK(count_lines(d.ledger) == base_lines);

	CHECK(daemon_stop(&d) == 0);
}

static void test_daemon_oversize_fallback(void)
{
	struct daemon_fx d;
	char pkt[AIK_AUDIT_DGRAM_MAX + 512];
	char args_max[AIK_AUDIT_ARGS_CAP];
	char args_over[AIK_AUDIT_ARGS_CAP + 100];
	char tool_max[AIK_AUDIT_TOOL_CAP];
	int n;
	long before;
	char *txt;

	CHECK(daemon_start(&d, "oversize", NULL) == 0);
	memset(args_max, 'x', sizeof(args_max) - 1);
	args_max[sizeof(args_max) - 1] = '\0';
	memset(args_over, 'o', sizeof(args_over) - 1);
	args_over[sizeof(args_over) - 1] = '\0';
	memset(tool_max, 'y', sizeof(tool_max) - 1);
	tool_max[sizeof(tool_max) - 1] = '\0';

	/* 构造上界断言：字段全部顶格时 payload 仍 ≤4096——客户端「超限
	 * 回退」守卫由此在正常路径不可达（防御性），上界在此钉住 */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), tool_max, args_max,
				     args_max, tool_max, tool_max, tool_max);
	CHECK(n > 0 && n <= AIK_AUDIT_DGRAM_MAX);

	/* R-G-2：超 wire 容量的字段 → 客户端拒绝投递（-1）→ 调用方回退
	 * 本地写（截断口径与 today 本地行一致，行不静默变形、不静默丢）。
	 * 守护在位也不得发出：账本无行。 */
	before = count_lines(d.ledger);
	CHECK(aik_audit_try_send_to(d.sock, "over", args_over, "OK", "-",
				    "-", "none") == -1);
	usleep(300 * 1000);
	CHECK(count_lines(d.ledger) == before);

	/* 守护侧 >4096 报文整包拒（伪造/错误投递），不写账本不崩 */
	before = count_lines0(d.ledger);
	memset(pkt, 'x', sizeof(pkt) - 1);
	pkt[0] = 't';
	CHECK(send_pkt(d.sock, pkt, sizeof(pkt) - 1) == 0);
	usleep(300 * 1000);
	CHECK(count_lines0(d.ledger) == before);
	CHECK(kill(d.pid, 0) == 0);
	CHECK(count_lines0(d.ledger) == 0);
	CHECK(daemon_stop(&d) == 0);
}

static void send_one_valid(struct daemon_fx *d, long seq)
{
	char pkt[256];
	int n;

	n = snprintf(pkt, sizeof(pkt),
		     "tool=rate args=seq%ld result=OK lease=- danger=- "
		     "confirm=none", seq);
	/* 组包结果必合法（<=4096 且全可打印） */
	if (n <= 0 || n >= (int)sizeof(pkt))
		return;
	send_pkt(d->sock, pkt, (size_t)n);
}

static void test_daemon_rate_limit(void)
{
	struct daemon_fx d;
	char *txt;
	long i;
	int marker = 0;

	CHECK(daemon_start(&d, "rate", NULL) == 0);
	{
		char home[512];

		fixture_home(&d, home, sizeof(home));
		mkdir_parents(home);	/* 影子树就位（影子=600 行断言用） */
	}
	for (i = 0; i < 601; i++)
		send_one_valid(&d, i);
	/* 等 600 行内容 + 1 行 marker 全部落账本 */
	CHECK(wait_for_lines(d.ledger, 601, 15000) == 0);
	usleep(300 * 1000);
	CHECK(count_lines(d.ledger) == 601);	/* 多发的 1 行被丢 */
	txt = read_text(d.ledger);
	CHECK(txt != NULL);
	if (txt) {
		const char *p = txt;

		while ((p = strstr(p, "tool=auditd-rate-limit")) != NULL) {
			marker++;
			p += 1;
		}
		CHECK(marker == 1);	/* episode 起点恰好一条标记行 */
		CHECK(strstr(txt, "result=rate-limited") != NULL);
		free(txt);
	}
	/* 影子 = 600 行内容（marker 不进影子） */
	{
		char home[512];
		char shadow[640];
		char *sh;

		fixture_home(&d, home, sizeof(home));
		snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log",
			 home);
		CHECK(count_lines(shadow) == 600);
		sh = read_text(shadow);
		CHECK(sh != NULL);
		if (sh) {
			CHECK(strstr(sh, "tool=auditd-rate-limit") == NULL);
			free(sh);
		}
	}
	CHECK(daemon_stop(&d) == 0);
}

static void test_daemon_ledger_failure(void)
{
	struct daemon_fx d;
	char notdir[512];
	char home[512];
	char shadow[600];
	char pkt[512];
	int n;
	FILE *f;

	snprintf(notdir, sizeof(notdir), "%s/notadir", g_base);
	f = fopen(notdir, "w");
	CHECK(f != NULL);
	if (f)
		fclose(f);
	/* ledger 父目录是普通文件 → open/mkdir 恒失败，服务必须不退出 */
	CHECK(daemon_start(&d, "ledfail", notdir) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);	/* 影子树就位（账本挂也要影子照写） */
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	unlink(shadow);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "ledfail-check", "a",
				     "OK", "-", "-", "none");
	CHECK(n > 0);
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	usleep(400 * 1000);
	/* 进程仍活（不崩溃不退出） */
	CHECK(kill(d.pid, 0) == 0);
	/* 账本写失败不阻影子：影子照写 */
	{
		char *sh = read_text(shadow);

		CHECK(sh != NULL);
		if (sh) {
			CHECK(strstr(sh, "tool=ledfail-check") != NULL);
			free(sh);
		}
	}
	CHECK(daemon_stop(&d) == 0);
}

static void test_daemon_shadow_safety(void)
{
	/* 各态一个守护实例；断言「跳过影子且账本照写」或「正常写影子」 */
	struct daemon_fx d;
	char home[512];
	char shadowdir[600];
	char shadow[700];
	char target[600];
	char pkt[512];
	char *txt;
	int n;

#define START_AND_SEND(tag) do { \
	CHECK(daemon_start(&d, (tag), NULL) == 0); \
	fixture_home(&d, home, sizeof(home)); \
	n = aik_audit_payload_encode(pkt, sizeof(pkt), (tag), "a", "OK", \
				     "-", "-", "none"); \
	CHECK(n > 0); \
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0); \
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0); \
} while (0)

	/* 态1：home 缺（夹具下无本用户 basename 目录） */
	START_AND_SEND("s1");
	CHECK(daemon_stop(&d) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	CHECK(access(shadow, F_OK) != 0);

	/* 态2：home 是普通文件 */
	CHECK(daemon_start(&d, "s2", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	rm_any(home);
	{
		FILE *f = fopen(home, "w");

		CHECK(f != NULL);
		if (f)
			fclose(f);
	}
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s2", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	CHECK(access(shadow, F_OK) != 0);

	/* 态3：home 是符号链接（指向别处真实目录） */
	CHECK(daemon_start(&d, "s3", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	rm_any(home);
	snprintf(target, sizeof(target), "%s/s3-real", g_base);
	CHECK(mkdir(target, 0700) == 0);
	CHECK(symlink(target, home) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s3", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	CHECK(lstat(shadow, &(struct stat){0}) != 0);

	/* 态4：.aikernel 是符号链接 */
	CHECK(daemon_start(&d, "s4", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadowdir, sizeof(shadowdir), "%s/s4-real", g_base);
	CHECK(mkdir(shadowdir, 0700) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel", home);
	CHECK(symlink(shadowdir, shadow) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s4", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	snprintf(shadow, sizeof(shadow), "%s/s4-real/audit.log", g_base);
	CHECK(access(shadow, F_OK) != 0);	/* 链接目标未被写入 */
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	CHECK(access(shadow, F_OK) != 0);

	/* 态5：.aikernel 是普通文件 */
	CHECK(daemon_start(&d, "s5", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel", home);
	write_text(shadow, "x");
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s5", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log", home);
	CHECK(access(shadow, F_OK) != 0);

	/* 态6：audit.log 是符号链接（O_NOFOLLOW） */
	CHECK(daemon_start(&d, "s6", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadowdir, sizeof(shadowdir), "%s/.aikernel", home);
	CHECK(mkdir(shadowdir, 0700) == 0);
	snprintf(target, sizeof(target), "%s/s6-real.log", g_base);
	write_text(target, "victim\n");
	snprintf(shadow, sizeof(shadow), "%s/audit.log", shadowdir);
	CHECK(symlink(target, shadow) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s6", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	{
		char *v = read_text(target);

		CHECK(v != NULL && strcmp(v, "victim\n") == 0);	/* 未被写 */
		free(v);
	}

	/* 态7：属主正确但权限不符 → 从正式账本重建。 */
	CHECK(daemon_start(&d, "s7", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadowdir, sizeof(shadowdir), "%s/.aikernel", home);
	CHECK(mkdir(shadowdir, 0700) == 0);
	snprintf(shadow, sizeof(shadow), "%s/audit.log", shadowdir);
	write_text(d.ledger, getuid() == 0 ?
		   "2026-12-06T00:00:00+0000 uid=1 user=fixture tool=other-user\n" :
		   "2026-12-06T00:00:00+0000 uid=0 user=fixture tool=other-user\n");
	CHECK(chmod(d.ledger, 0600) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s7-prior", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(shadow, 1, 3000) == 0);
	write_text(shadow, "old\n");
	CHECK(chmod(shadow, 0644) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s7", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(wait_for_lines(shadow, 2, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	{
		struct stat st;
		char *v = read_text(shadow);
		char *official = read_text(d.ledger);

		CHECK(stat(shadow, &st) == 0 && (st.st_mode & 07777) == 0600);
		CHECK(v && official && strchr(official, '\n') &&
		      strcmp(v, strchr(official, '\n') + 1) == 0);
		CHECK(v && strstr(v, "tool=s7-prior ") && strstr(v, "tool=s7 "));
		free(official);
		free(v);
	}

	/* 态8（happy）：.aikernel 缺 → 守护建 0700 + audit.log 0600 */
	CHECK(daemon_start(&d, "s8", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s8", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	{
		struct stat st;

		snprintf(shadow, sizeof(shadow), "%s/.aikernel", home);
		CHECK(stat(shadow, &st) == 0 && S_ISDIR(st.st_mode) &&
		      (st.st_mode & 07777) == 0700);
		snprintf(shadow, sizeof(shadow), "%s/.aikernel/audit.log",
			 home);
		CHECK(stat(shadow, &st) == 0 && S_ISREG(st.st_mode) &&
		      (st.st_mode & 07777) == 0600 && st.st_uid == getuid());
		txt = read_text(shadow);
		CHECK(txt && strstr(txt, "tool=s8") != NULL);
		free(txt);
	}

	/* 态9（happy）：既有 0600 影子正常追加 */
	CHECK(daemon_start(&d, "s9", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadowdir, sizeof(shadowdir), "%s/.aikernel", home);
	CHECK(mkdir(shadowdir, 0700) == 0);
	snprintf(shadow, sizeof(shadow), "%s/audit.log", shadowdir);
	write_text(shadow, "seed\n");
	CHECK(chmod(shadow, 0600) == 0);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s9", "a", "OK", "-",
				     "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(daemon_stop(&d) == 0);
	{
		char *v = read_text(shadow);

		CHECK(v != NULL);
		if (v) {
			CHECK(strncmp(v, "seed\n", 5) == 0);	/* 原样保留 */
			CHECK(strstr(v, " tool=s9 ") != NULL);
			free(v);
		}
	}

	/* 态10（R-G-4，验收 G-3）：影子被用户 rm → 下一行守护重建。修复
	 * 前 open(O_CREAT) 新件属主=守护 euid，fstat 属主检查直接把它拒
	 * 掉、root 属主残件从此一直 skip。夹具 euid==uid；root 守护变体
	 * 列主会话亲跑清单。 */
	CHECK(daemon_start(&d, "s10", NULL) == 0);
	fixture_home(&d, home, sizeof(home));
	mkdir_parents(home);
	snprintf(shadowdir, sizeof(shadowdir), "%s/.aikernel", home);
	CHECK(mkdir(shadowdir, 0700) == 0);
	snprintf(shadow, sizeof(shadow), "%s/audit.log", shadowdir);
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s10a", "a", "OK",
				     "-", "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 1, 3000) == 0);
	CHECK(access(shadow, F_OK) == 0);	/* 首行影子在位 */
	CHECK(unlink(shadow) == 0);		/* 用户 rm 影子 */
	n = aik_audit_payload_encode(pkt, sizeof(pkt), "s10b", "b", "OK",
				     "-", "-", "none");
	CHECK(send_pkt(d.sock, pkt, (size_t)n) == 0);
	CHECK(wait_for_lines(d.ledger, 2, 3000) == 0);
	usleep(200 * 1000);
	{
		struct stat st;
		char *v = read_text(shadow);

		CHECK(v != NULL);
		if (v) {
			CHECK(strstr(v, "tool=s10b") != NULL);
			free(v);
		}
		CHECK(stat(shadow, &st) == 0 && S_ISREG(st.st_mode) &&
		      (st.st_mode & 07777) == 0600 && st.st_uid == getuid());
	}
	CHECK(daemon_stop(&d) == 0);
#undef START_AND_SEND
}

/* ---------- T5：迁移脚本幂等 ---------- */

static void run_migrate(const char *ledger_dir, const char *homes,
			char *out, size_t cap)
{
	char cmd[1024];
	FILE *pp;
	size_t o = 0;

	snprintf(cmd, sizeof(cmd),
		 "sh ../../../factory/usr/local/sbin/aik-audit-migrate "
		 "--ledger-dir %s --home-root %s 2>&1", ledger_dir, homes);
	pp = popen(cmd, "r");
	CHECK(pp != NULL);
	if (!pp)
		return;
	out[0] = '\0';
	while (o + 1 < cap && fgets(out + o, (int)(cap - o), pp))
		o += strlen(out + o);
	pclose(pp);
}

static void test_migrate_idempotent(void)
{
	char ledger_dir[512];
	char homes[512];
	char alice_h[600], root_h[600], bob_h[600];
	char f[700];
	char *before, *after;
	char out[4096];

	snprintf(ledger_dir, sizeof(ledger_dir), "%s/mig-ledger", g_base);
	snprintf(homes, sizeof(homes), "%s/mig-homes", g_base);
	CHECK(mkdir(ledger_dir, 0700) == 0);
	CHECK(mkdir(homes, 0700) == 0);
	snprintf(alice_h, sizeof(alice_h), "%s/alice/.aikernel", homes);
	snprintf(root_h, sizeof(root_h), "%s/root/.aikernel", homes);
	snprintf(bob_h, sizeof(bob_h), "%s/bob/.aikernel", homes);
	mkdir_parents(alice_h);
	mkdir_parents(root_h);
	mkdir_parents(bob_h);
	snprintf(f, sizeof(f), "%s/audit.log", alice_h);
	write_text(f, "a1 uid=1001 user=alice\n"
		      "a2 uid=1001 user=alice\n"
		      "a3 uid=1001 user=alice\n");
	snprintf(f, sizeof(f), "%s/audit.log", root_h);
	write_text(f, "r1 uid=0 user=root\n");
	/* bob：符号链接户文件 → 跳过 */
	snprintf(f, sizeof(f), "%s/audit.log", bob_h);
	CHECK(symlink("elsewhere", f) == 0);

	run_migrate(ledger_dir, homes, out, sizeof(out));
	snprintf(f, sizeof(f), "%s/audit.log", ledger_dir);
	before = read_text(f);
	CHECK(before != NULL);
	if (before) {
		char want[512];

		CHECK(count_lines(f) == 6);	/* 2 标记 + 3 + 1 */
		CHECK(strstr(before, "tool=audit-migrate") != NULL);
		CHECK(strstr(before, "migrated-from=") != NULL);
		CHECK(strstr(before, "rows=3") != NULL);
		CHECK(strstr(before, "rows=1") != NULL);
		CHECK(strstr(before, "a1 uid=1001 user=alice\n") != NULL);
		CHECK(strstr(before, "r1 uid=0 user=root\n") != NULL);
		CHECK(strstr(before, "mode=migrate") != NULL);
		/* bob 未动 */
		CHECK(strstr(before, "bob") == NULL);
		snprintf(want, sizeof(want), "%s/audit.log.migrated-",
			 alice_h);
		(void)want;
		free(before);
	}
	/* 改名 0400 + 属主不变；stamp 在位 */
	{
		char globcmd[1024];

		snprintf(globcmd, sizeof(globcmd),
			 "set -- %s/audit.log.migrated-* ; "
			 "[ -f \"$1\" ] && [ -x \"$1\" ] && echo exec || "
			 "echo noexec",
			 alice_h);
		/* 0400 文件不可执行：用 stat 断言更直接 */
		{
			char pattern[800];
			char linebuf[600];
			FILE *pp;

			snprintf(pattern, sizeof(pattern),
				 "%s/audit.log.migrated-*", alice_h);
			snprintf(globcmd, sizeof(globcmd),
				 "ls %s 2>/dev/null | head -1", pattern);
			pp = popen(globcmd, "r");
			CHECK(pp && fgets(linebuf, sizeof(linebuf), pp) != NULL);
			if (pp)
				pclose(pp);
			if (linebuf[0]) {
				size_t l = strlen(linebuf);

				while (l && (linebuf[l - 1] == '\n' ||
					     linebuf[l - 1] == '\r'))
					linebuf[--l] = '\0';
				{
					struct stat st;

					CHECK(stat(linebuf, &st) == 0);
					CHECK((st.st_mode & 07777) == 0400);
					CHECK(st.st_uid == getuid());
				}
			}
		}
	}
	snprintf(f, sizeof(f), "%s/audit-migrated.stamp", ledger_dir);
	CHECK(access(f, F_OK) == 0);

	/* 第二跑：幂等（账本逐字节不变、无第二份标记） */
	snprintf(f, sizeof(f), "%s/audit.log", ledger_dir);
	before = read_text(f);
	CHECK(before != NULL);
	run_migrate(ledger_dir, homes, out, sizeof(out));
	after = read_text(f);
	CHECK(after != NULL);
	CHECK(before && after && strcmp(before, after) == 0);
	{
		long markers = 0;
		const char *p;

		if (after)
			for (p = after; (p = strstr(p, "tool=audit-migrate"));
			     p++)
				markers++;
		CHECK(markers == 2);	/* 仍是首跑的两条 */
	}
	free(before);
	free(after);
}

/* ---------- main ---------- */

int main(void)
{
	char tmpl[] = "/tmp/aik_auditd_XXXXXX";
	char *d;

	whoami();
	/* 档位判定与守护同源：读同一份 policy 配置（L1 有 /etc/aikernel/
	 * policy.conf 时守护 init 后判档与缺省不同——测试进程必须同样
	 * init 才能做 parity 断言） */
	ai_policy_init(NULL);
	d = mkdtemp(tmpl);
	CHECK(d != NULL);
	if (!d)
		return 1;
	snprintf(g_base, sizeof(g_base), "%s", d);

	test_line_build_bytes();
	test_sanitize();
	test_payload_roundtrip();
	test_payload_reject();
	test_cred_absent_unit();
	test_cred_socket_timing();
	test_client_fallback_bytes();
	test_daemon_identity_and_shadow();
	test_daemon_oversize_fallback();
	test_daemon_rate_limit();
	test_daemon_ledger_failure();
	test_daemon_shadow_safety();
	test_migrate_idempotent();

	printf("== test_auditd: %d checks, %d fail ==\n", g_checks, g_fails);
	return g_fails ? 1 : 0;
}
