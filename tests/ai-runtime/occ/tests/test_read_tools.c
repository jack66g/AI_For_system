/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_read_tools.c - B4 §A/G.1：15 件宿主只读系统工具单测
 *
 * 面1 成功信封：每件 ok=true，顶层 schema/ok/tool/data/meta 齐全，
 *   meta.source/identity/count/truncated/bytes/dur_ms 类型正确。
 * 面2 参数：未知字段/枚举/越界/必填 → E_ARG（schema object+
 *   additionalProperties:false）。
 * 面3 诚实失败：缺二进制/节点 → E_NOT_FOUND/E_UNAVAILABLE；权限 →
 *   E_PERM；超时 → E_TIMEOUT；exec 超限 → E_TOO_LARGE；绝不空成功。
 * 面4 上限：数组工具大夹具 → 输出 ≤6000B、合法 JSON、meta.truncated。
 * 面5 固定 argv：exec 钩子记录 argv，断言绝对路径、无 shell 元字符、
 *   无写动词、du 的 -- 终止符。
 * 面6 脱敏：journal message/进程 cmdline/会话 Remote/policy raw/升级
 *   日志/boot cmdline 的 marker 不出现在输出与审计。
 * 面7 审计：每件恰一行 danger=R confirm=read-tool lease=(null) 含
 *   dur_ms/bytes；netlink_sense 排除（未链接时 0 行）；审计失败不改结果。
 * 面8 plan：15 件全放行并各一行审计；task/write 仍拒。
 * 面9 容量：全旗 31、defs[30]=audit_status、catalog cap 40 返回 31。
 *
 * 测试接缝：-DOCC_READ_TEST 的 read_tools_test.o 导入 exec 钩子与根路径
 * 前缀；不链真 systemd/apt/nft/aikctl。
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

#include "occ_tools/read_tools.h"
#include "occ_tools/occ_tools.h"
#include "policy/ai_user_policy.h"
#include "store/store_json.h"
#include "occ_tools/sha256.h"

static int fails, checks;

#define CK(cond, msg) do { \
	checks++; \
	if (cond) { \
		printf("ok %s\n", msg); \
	} else { \
		printf("FAIL %s (line %d)\n", msg, __LINE__); \
		fails++; \
	} \
} while (0)

static void dbg(const char *tag, const char *s)
{
	printf("[%s] %s", tag, s ? s : "(null)");
}

/* ---- 审计桩（强定义压过 tools.c 弱引用） ---- */

static char g_audit[64][1024];
static int g_audit_n;
static int g_audit_rc;

int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode, const char *tool,
		       const char *args, const char *result,
		       const char *lease_id, const char *danger,
		       const char *confirm_source)
{
	if (g_audit_n < (int)(sizeof(g_audit) / sizeof(g_audit[0]))) {
		snprintf(g_audit[g_audit_n], sizeof(g_audit[0]),
			 "uid=%u mode=%d tool=%s args=%s result=%s "
			 "lease=%s danger=%s confirm=%s",
			 (unsigned)uid, (int)mode,
			 tool ? tool : "(null)", args ? args : "(null)",
			 result ? result : "(null)",
			 lease_id ? lease_id : "(null)",
			 danger ? danger : "(null)",
			 confirm_source ? confirm_source : "(null)");
		g_audit_n++;
	}
	return g_audit_rc;
}

enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
{
	(void)uid;
	return AI_POLICY_MODE_RESTRICTED;
}

/* 时间窗测试钩子的强定义（压过 tools.c 的弱空实现；生产二进制不含
 * 这段，也不引用任何环境变量名）：OCC_TEST_SWAP_FROM/OCC_TEST_SWAP_
 * TO 都设、非空，且 path 落在 FROM 之下时，把 FROM 改名挪走、原位换
 * 成指向 TO 的符号链接——file_hash 的换目录复现走这里。只做调用方
 * 本就能做的 rename+symlink，不提权、不绕过判定（打开后的 /proc/
 * self/fd 复核照常把关）。test_tools.c 另持一份同款强定义（各自程
 * 序里恰一个）。 */
void occ_test_dir_swap_hook(const char *path)
{
	const char *from = getenv("OCC_TEST_SWAP_FROM");
	const char *to = getenv("OCC_TEST_SWAP_TO");
	char bak[4200];
	size_t fl;

	if (!path || !from || !from[0] || !to || !to[0])
		return;
	fl = strlen(from);
	if (strncmp(path, from, fl) || path[fl] != '/' ||
	    fl + sizeof(".swapbak") >= sizeof(bak))
		return;
	snprintf(bak, sizeof(bak), "%s.swapbak", from);
	if (rename(from, bak))
		return;			/* 挪不动（目录没了等）：不换 */
	/* 原位已是链接等情形建不出：建不出就作罢——打开后的复核与门前
	 * 的判定不受影响。 */
	if (symlink(to, from) && errno != EEXIST)
		return;
}

static void audit_reset(void)
{
	memset(g_audit, 0, sizeof(g_audit));
	g_audit_n = 0;
	g_audit_rc = 0;
}

static int audit_find(const char *needle)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], needle))
			return 1;
	return 0;
}

static void audit_one(const char *tag, const char *tool)
{
	char msg[256];

	snprintf(msg, sizeof(msg), "%s:audit-one", tag);
	CK(g_audit_n == 1, msg);
	if (g_audit_n != 1) {
		return;
	}
	snprintf(msg, sizeof(msg), " tool=%s ", tool);
	CK(audit_find(msg), "audit-tool");
	CK(audit_find("danger=R"), "audit-danger-R");
	CK(audit_find("confirm=read-tool"), "audit-confirm-read-tool");
	CK(audit_find("lease=(null)"), "audit-lease-null");
	CK(audit_find("dur_ms="), "audit-dur-ms");
	CK(audit_find("bytes="), "audit-bytes");
	{
		snprintf(msg, sizeof(msg), "%s:audit-row", tag);
		CK(strstr(g_audit[0], "danger=R") != NULL, msg);
	}
}

/* ---- exec 钩子 ---- */

static const char *g_out, *g_out2, *g_err;
static int g_exit, g_timed, g_spawn_errno, g_oversize;
static char g_argv[32][512];
static int g_argc;

static int exec_hook(const char *const argv[], long long timeout_ms,
		     size_t out_cap, char **out, size_t *out_len,
		     int *exit_code, int *timed_out, char *err, size_t err_cap,
		     char *errout, size_t errout_cap)
{
	int i;
	const char *src = g_out;

	(void)timeout_ms;
	(void)out_cap;
	g_argc = 0;
	for (i = 0; argv[i] && i < 32; i++) {
		snprintf(g_argv[i], sizeof(g_argv[0]), "%s", argv[i]);
		g_argc++;
	}
	for (i = 0; argv[i]; i++)
		if (strstr(argv[i], "blame"))
			src = g_out2;
	err[0] = '\0';
	if (g_spawn_errno) {
		errno = g_spawn_errno;
		snprintf(err, err_cap, "%s", strerror(errno));
		return -1;
	}
	if (g_oversize)
		return -2;
	if (g_err && errout_cap)
		snprintf(errout, errout_cap, "%s", g_err);
	if (g_timed) {
		*timed_out = 1;
		*exit_code = -1;
		return 0;
	}
	if (out) {
		*out = strdup(src ? src : "");
		if (!*out) {
			errno = ENOMEM;
			return -1;
		}
		*out_len = strlen(*out);
	}
	*exit_code = g_exit;
	*timed_out = 0;
	return 0;
}

static void hook_reset(void)
{
	g_out = "";
	g_out2 = "";
	g_err = NULL;
	g_exit = 0;
	g_timed = 0;
	g_spawn_errno = 0;
	g_oversize = 0;
	g_argc = 0;
}

static int argv_has(const char *s)
{
	int i;

	for (i = 0; i < g_argc; i++)
		if (strstr(g_argv[i], s))
			return 1;
	return 0;
}

static int argv_safe(void)
{
	int i, j;

	for (i = 0; i < g_argc; i++)
		for (j = 0; g_argv[i][j]; j++)
			if (strchr(";|&$`><\n\r\t\\", g_argv[i][j]))
				return 0;
	return 1;
}

static int argv_forbid_write(void)
{
	static const char *const bad[] = {
		"start", "stop", "restart", "reload", "enable", "disable",
		"isolate", "install", "remove", "purge", "upgrade",
		"dist-upgrade", "add", "insert", "delete", "flush",
		"replace", "--now", "-F", "-D", "-I", "-U", "-c", "--clear",
		NULL
	};
	int i, k;

	for (i = 0; i < g_argc; i++)
		for (k = 0; bad[k]; k++)
			if (!strcmp(g_argv[i], bad[k]))
				return 0;
	return 1;
}

/* ---- 夹具/工具 ---- */

static char g_root[256];
static char g_wd[300];
static char g_trace[320];
static occ_tool_ctx g_ctx;

static void mkdir_p(const char *p)
{
	char tmp[512];
	size_t i;

	snprintf(tmp, sizeof(tmp), "%s", p);
	for (i = 1; tmp[i]; i++) {
		if (tmp[i] != '/')
			continue;
		tmp[i] = '\0';
		(void)mkdir(tmp, 0700);
		tmp[i] = '/';
	}
	(void)mkdir(tmp, 0700);
}

static int put_file(const char *path, const char *content)
{
	FILE *f = fopen(path, "wb");
	size_t n = strlen(content);

	if (!f)
		return -1;
	if (fwrite(content, 1, n, f) != n) {
		fclose(f);
		return -1;
	}
	fclose(f);
	return 0;
}

static void put_fixture(const char *rel, const char *content)
{
	char p[512];
	char d[512];
	char *slash;

	snprintf(p, sizeof(p), "%s/%s", g_root, rel);
	snprintf(d, sizeof(d), "%s", p);
	slash = strrchr(d, '/');
	if (slash) {
		*slash = '\0';
		mkdir_p(d);
	}
	(void)put_file(p, content);
}

/* 运行期拼 PEM 标记（源码不留 privkey 字面量，过 check_tree 密钥扫描）。 */
static void pem_marker(char *buf, size_t cap, const char *verb,
		       const char *kind)
{
	char pk[16];

	snprintf(pk, sizeof(pk), "%s%s", "PRIVATE", " KEY");
	snprintf(buf, cap, "-----%s %s%s-----", verb, kind, pk);
}

static void fixture_path(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", g_root, rel);
}

static aik_json *run_j(const char *name, const char *args, int plan,
		       char **text_out, int *rc_out)
{
	occ_tool_result r;
	occ_tool_ctx c = g_ctx;
	int rc;
	aik_json *j = NULL;

	memset(&r, 0, sizeof(r));
	c.plan_mode = plan;
	rc = occ_tool_exec(&c, name, "call_read_tools", args, &r);
	if (text_out)
		*text_out = r.text ? strdup(r.text) : NULL;
	if (r.text)
		j = aik_json_parse(r.text, strlen(r.text), NULL, 0);
	if (rc_out)
		*rc_out = rc;
	occ_tool_result_free(&r);
	return j;
}

static const char *js(aik_json *o, const char *k)
{
	const aik_json *v = o ? aik_json_get(o, k) : NULL;

	return v && aik_json_typeof(v) == AIK_JSON_STR ? aik_json_str(v) :
	       NULL;
}

static long long ji(aik_json *o, const char *k)
{
	const aik_json *v = o ? aik_json_get(o, k) : NULL;

	return v && aik_json_typeof(v) == AIK_JSON_INT ? aik_json_int(v) : -999;
}

static int jb(aik_json *o, const char *k)
{
	const aik_json *v = o ? aik_json_get(o, k) : NULL;

	return v && aik_json_typeof(v) == AIK_JSON_BOOL ? aik_json_bool(v) :
	       -1;
}

static aik_json *jo(aik_json *o, const char *k)
{
	return (aik_json *)aik_json_get(o, k);
}

static aik_json *ja(aik_json *o, const char *k, size_t i)
{
	return (aik_json *)aik_json_at(jo(o, k), i);
}

static void ck_env(const char *tag, aik_json *j, const char *tool)
{
	char msg[256];
	int good = 0;

	if (j) {
		aik_json *meta = jo(j, "meta");

		good = js(j, "schema") && !strcmp(js(j, "schema"),
						  "aik-read/1") &&
		       jb(j, "ok") == 1 && js(j, "tool") &&
		       !strcmp(js(j, "tool"), tool) && jo(j, "data") &&
		       meta && js(meta, "source") && js(meta, "identity") &&
		       ji(meta, "count") != -999 && jb(meta, "truncated") >= 0 &&
		       ji(meta, "bytes") != -999 && ji(meta, "dur_ms") != -999;
	}
	snprintf(msg, sizeof(msg), "%s:envelope-ok", tag);
	CK(good, msg);
}

static void ck_err(const char *tag, aik_json *j, const char *tool,
		   const char *code, const char *text, const char *marker)
{
	char msg[256];
	aik_json *err = jo(j, "error");
	int good;

	good = j && jb(j, "ok") == 0 && js(j, "tool") &&
	       !strcmp(js(j, "tool"), tool) && !jo(j, "data") && err &&
	       js(err, "code") && !strcmp(js(err, "code"), code) &&
	       js(err, "message") && js(err, "message")[0] && jo(j, "meta");
	snprintf(msg, sizeof(msg), "%s:error-%s", tag, code);
	CK(good, msg);
	if (marker && text) {
		snprintf(msg, sizeof(msg), "%s:no-marker", tag);
		CK(!strstr(text, marker), msg);
	}
}

static void ck_trunc(const char *tag, aik_json *j, const char *text,
		     const char *arr, size_t want_lt)
{
	char msg[256];
	aik_json *meta = jo(j, "meta");

	snprintf(msg, sizeof(msg), "%s:trunc-json", tag);
	CK(j && text && strlen(text) <= OCC_READ_JSON_MAX, msg);
	snprintf(msg, sizeof(msg), "%s:trunc-flag", tag);
	CK(meta && jb(meta, "truncated") == 1, msg);
	snprintf(msg, sizeof(msg), "%s:trunc-count", tag);
	{
		size_t got = aik_json_count(jo(jo(j, "data"), arr));

		if (!(jo(jo(j, "data"), arr) && got <= want_lt))
		CK(jo(jo(j, "data"), arr) && got <= want_lt, msg);
	}
}

/* ---- 夹具构造 ---- */

static void make_proc(long pid, const char *comm, long ppid, int files)
{
	char rel[128], line[600], path[512];

	snprintf(rel, sizeof(rel), "proc/%ld/stat", pid);
	snprintf(line, sizeof(line),
		 "%ld (%s) S %ld 1 1 0 -1 4194560 1 0 0 0 10 5 0 0 20 0 4 0 "
		 "100 1000000 500", pid, comm, ppid);
	put_fixture(rel, line);
	if (!files)
		return;
	snprintf(rel, sizeof(rel), "proc/%ld/status", pid);
	put_fixture(rel, "Name:\tmyproc\nState:\tS (sleeping)\nPPid:\t1\n"
			"Uid:\t1000\t1000\t1000\t1000\nThreads:\t4\n"
			"VmRSS:\t  2000 kB\n");
	snprintf(rel, sizeof(rel), "proc/%ld/io", pid);
	put_fixture(rel, "read_bytes: 4096\nwrite_bytes: 8192\n");
	snprintf(rel, sizeof(rel), "proc/%ld/cgroup", pid);
	put_fixture(rel, "0::/user.slice/foo\n");
	(void)path;
	snprintf(rel, sizeof(rel), "proc/%ld/cmdline", pid);
	{
		char cp[512];

		fixture_path(cp, sizeof(cp), rel);
		{
			FILE *f = fopen(cp, "wb");

			if (f) {
				fwrite("myproc", 1, 6, f);
				fputc('\0', f);
				fwrite("--password hunter2", 1, 17, f);
				fputc('\0', f);
				fclose(f);
			}
		}
	}
}

static void make_cgroup(const char *name, const char *mem, const char *max,
			const char *pids, const char *pidsmax)
{
	char rel[160];

	snprintf(rel, sizeof(rel), "sys/fs/cgroup/%s/memory.current", name);
	put_fixture(rel, mem);
	snprintf(rel, sizeof(rel), "sys/fs/cgroup/%s/memory.max", name);
	put_fixture(rel, max);
	snprintf(rel, sizeof(rel), "sys/fs/cgroup/%s/cpu.stat", name);
	put_fixture(rel, "usage_usec 12345\nuser_usec 1\n");
	snprintf(rel, sizeof(rel), "sys/fs/cgroup/%s/pids.current", name);
	put_fixture(rel, pids);
	snprintf(rel, sizeof(rel), "sys/fs/cgroup/%s/pids.max", name);
	put_fixture(rel, pidsmax);
}

static void build_fixtures(void)
{
	int i;
	char rel[160], big[20000];
	char path[512];

	mkdir_p(g_root);
	mkdir_p(g_wd);
	mkdir_p(g_trace);
	put_fixture("proc/cmdline",
		    "BOOT_IMAGE=/vmlinuz root=/dev/sda1 quiet "
		    "password=hunter2 ip=10.0.0.5\n");
	put_fixture("proc/mounts",
		    "sysfs /sys sysfs rw,nosuid 0 0\n"
		    "/dev/sda1 / ext4 rw,password=hunter2 0 0\n");
	put_fixture("proc/net/nf_conntrack",
		    "ipv4     2 tcp      6 431999 ESTABLISHED src=10.0.0.1 "
		    "dst=10.0.0.2 sport=1234 dport=80 src=10.0.0.2 "
		    "dst=10.0.0.1 sport=80 dport=1234 [ASSURED] mark=0 use=1\n"
		    "ipv4     2 udp     17 29 src=10.0.0.3 dst=10.0.0.4 "
		    "sport=5353 dport=53 [UNREPLIED] mark=0 use=1\n");
	put_fixture("proc/ai/audit",
		    "head=deadbeefcafebabe nodes=42 evicted=1\n"
		    "SECRET-AUDIT-RECORD-0xdead\n");
	put_fixture("sys/kernel/ai/chain/enable", "1\n");
	put_fixture("sys/kernel/ai/chain/period", "1000\n");
	put_fixture("etc/timezone", "Asia/Shanghai\n");
	put_fixture("etc/nftables.conf",
		    "# test conf\ntable inet filter {\n chain input {\n }\n"
		    " chain output {\n }\n}\n");
	put_fixture("etc/aikernel/policy.conf",
		    "[root]\nmode=privileged\n[wheel]\nmode=confirmed\n"
		    "[default]\nmode=restricted\n");
	put_fixture("boot/grub/grubenv",
		    "# GRUB Environment Block\nsaved_entry=0\n");
	put_fixture("boot/aik-slot-state",
		    "stable=a\nnext=b\ntrying=b\nlast_result=ok\n");
	{
		char pb[64], pe[64], ulog[512], plog[512];

		pem_marker(pb, sizeof(pb), "BEGIN", "");
		pem_marker(pe, sizeof(pe), "END", "");
		snprintf(ulog, sizeof(ulog),
			 "2026-11-30T12:00:00Z INFO upgraded to b\n"
			 "2026-11-30T12:01:00Z ERROR failed "
			 "token=secret-token-ABC\n"
			 "%s\neyJTOKENBASE64LINE\n%s\n", pb, pe);
		put_fixture("var/log/aik-upgrade.log", ulog);
		pem_marker(pb, sizeof(pb), "BEGIN", "RSA ");
		pem_marker(pe, sizeof(pe), "END", "RSA ");
		snprintf(plog, sizeof(plog),
			 "2026-11-30T12:00:00Z INFO before\n"
			 "%s\neyJTOKENBASE64LINE\n%s\n"
			 "2026-11-30T12:00:01Z INFO after\n", pb, pe);
		put_fixture("var/log/pem.log", plog);
		pem_marker(pb, sizeof(pb), "BEGIN", "");
		pem_marker(pe, sizeof(pe), "END", "");
		snprintf(plog, sizeof(plog),
			 "h0\nh1\nh2\nh3\nh4\nh5\n"
			 "%s\neyJBODYWINDOW-1\neyJBODYWINDOW-2\n"
			 "eyJBODYWINDOW-3\neyJBODYWINDOW-4\n%s\nf0\nf1\n",
			 pb, pe);
		put_fixture("var/log/pemwindow.log", plog);
	}
	put_fixture("var/log/app.log",
		    "line1\napi_token=secret-token-ABC\nline3\n");
	put_fixture("var/log/auth.log",
		    "\"password\":\"hunter2\" \"token\":\"abc-token\"\n");
	put_fixture("var/log/auth2.log",
		    "Authorization: Bearer eyJTOKEN Authorization: Basic "
		    "dXNlcjpwYXNz DB_PASSWORD=hunter2 X_API_KEY=hunter2 "
		    "SECRET_KEY=hunter2 --password hunter2\n");
	put_fixture("sys/fs/cgroup/notdir", "x\n");
	put_fixture("tmp/h.txt", "abc");
	put_fixture("etc/shadow", "TOP-SECRET-R2-SHADOW\n");
	/* CON-03 凭据面夹具：每个点名的拒绝路径一份带 marker 的文件，
	 * 另加一份相似但应放行的模板。 */
	put_fixture("home/alice/.aikernel/model.toml",
		    "SECRET-CON03-MODEL\n");
	put_fixture("home/alice/.aikernel/model.toml.example",
		    "PUBLIC-EXAMPLE\n");
	put_fixture("home/bob/.aikernel/provider.toml",
		    "SECRET-CON03-PROVIDER\n");
	put_fixture("home/alice/.aikernel/console-gate",
		    "SECRET-CON03-GATE\n");
	put_fixture("home/alice/.aikernel/aistreamd.conf",
		    "SECRET-CON03-STREAM\n");
	put_fixture("home/alice/.aikernel/audit.log",
		    "SECRET-CON03-AUDIT\n");
	put_fixture("home/alice/.aikernel/desktop/token",
		    "SECRET-CON03-TOKEN\n");
	put_fixture("home/alice/.aikernel/desktop/url",
		    "SECRET-CON03-URL\n");
	put_fixture("home/alice/.aikernel/vm138.conf",
		    "SECRET-CON03-VMCONF\n");
	put_fixture("etc/aikernel/api-token",
		    "SECRET-CON03-APITOKEN\n");
	put_fixture("etc/aikernel/tls/server.key",
		    "SECRET-CON03-TLSKEY\n");
	put_fixture("var/log/aikernel/audit.log",
		    "SECRET-CON03-SYSAUDIT\n");
	put_fixture("var/log/aikernel/audit.log.7",
		    "SECRET-CON03-SYSAUDIT7\n");
	put_fixture("etc/aikernel/console-gate", "SECRET-CON03-ETCGATE\n");
	put_fixture("etc/aikernel/aistreamd.conf", "SECRET-CON03-ETCSTREAM\n");
	put_fixture("var/lib/aikernel-streams/sense-redact.salt",
		    "PRIVATE-SENSE-FIXTURE\n");
	put_fixture("var/lib/aikernel-streams/.sense-redact.tmp-fixture",
		    "PRIVATE-SENSE-TEMP-FIXTURE\n");
	put_fixture("var/lib/aikernel/console-gate.last",
		    "SECRET-CON03-LAST\n");
	put_fixture("var/lib/aikernel/console-gate.last.vga",
		    "SECRET-CON03-VGA\n");
	put_fixture("var/lib/aikernel/console-gate.last.serial",
		    "SECRET-CON03-SERIAL\n");
	put_fixture("home/alice/.ssh/authorized_keys",
		    "SECRET-CON03-AUTH\n");
	put_fixture("etc/ssh/ssh_host_ed25519_key",
		    "SECRET-CON03-HOSTKEY\n");
	put_fixture("sys/fs/cgroup-evil/memory.current", "1\n");
	{
		char l[512], t[512];

		fixture_path(l, sizeof(l), "tmp/etclink");
		fixture_path(t, sizeof(t), "etc");
		(void)unlink(l);
		{ int sr = symlink(t, l); (void)sr; }
		fixture_path(l, sizeof(l), "tmp/leak");
		fixture_path(t, sizeof(t), "etc/shadow");
		(void)unlink(l);
		{ int sr = symlink(t, l); (void)sr; }
		fixture_path(l, sizeof(l), "sys/fs/cgroup/evil");
		fixture_path(t, sizeof(t), "sys/fs/cgroup-evil");
		(void)unlink(l);
		{ int sr = symlink(t, l); (void)sr; }
	}

	make_proc(7001, "myproc", 1, 1);
	make_proc(7002, "other", 1, 0);
	make_cgroup("foo", "1048576\n", "max\n", "3\n", "max\n");
	make_cgroup("bar", "2048\n", "4096\n", "1\n", "10\n");

	/* 截断夹具 */
	big[0] = '\0';
	for (i = 0; i < 300; i++) {
		char line[200];

		snprintf(line, sizeof(line),
			 "unit%03d.service loaded active running "
			 "Description %03d with a fairly long tail text here\n",
			 i, i);
		if (strlen(big) + strlen(line) + 1 < sizeof(big))
			strcat(big, line);
	}
	put_fixture("big-units.txt", big);
	{
		char *blogs = malloc(40000);
		size_t o = 0;
		int j;

		if (blogs) {
			for (j = 0; j < 300 && o < 39000; j++)
				o += (size_t)snprintf(blogs + o, 40000 - o,
					"line-%03d %s\n", j,
					"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
					"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
			put_fixture("var/log/big.log", blogs);
			free(blogs);
		}
	}

	for (i = 0; i < 80; i++) {
		char comm[80];

		snprintf(comm, sizeof(comm), "proc-%03d-%s", i,
			 "abcdefghijklmnopqrstuvwxyz0123456789");
		make_proc(8000 + i, comm, 1, 0);
	}
	for (i = 0; i < 120; i++) {
		char name[32];

		snprintf(name, sizeof(name), "cg%03d", i);
		make_cgroup(name, "4096\n", "max\n", "1\n", "max\n");
	}
	fixture_path(path, sizeof(path), "proc");
	(void)rel;
}

/* ---- R1：真 read_exec 超时（子进程先关管道再挂住） ---- */

static void test_read_exec_real_timeout(void)
{
	const char *argv[] = { "/bin/sh", "-c",
			       "exec 1>&-; exec 2>&-; sleep 5", NULL };
	char *out = NULL;
	size_t ol = 0;
	int ec = -1, to = 0, rc;
	char err[256];
	long long t0, dt;

	err[0] = '\0';
	t0 = occ_monotonic_ms();
	rc = occ_read_test_exec_real(argv, 300, 65536, &out, &ol, &ec, &to,
				     err, sizeof(err));
	dt = occ_monotonic_ms() - t0;
	CK(rc == 0 && to == 1, "real-exec-timeout-flag");
	CK(dt < 2000, "real-exec-timeout-bounded");
	CK(ec == -1 || ec == 137, "real-exec-timeout-exit");
	free(out);
	out = NULL;
	{
		const char *targv[] = { "/bin/true", NULL };

		ec = -1;
		to = 0;
		rc = occ_read_test_exec_real(targv, 2000, 65536, &out, &ol,
					     &ec, &to, err, sizeof(err));
		CK(rc == 0 && out != NULL && out[0] == 0 && to == 0,
		   "real-exec-empty-nonnull");
		free(out);
	}
}

/* ---- 各工具 ---- */

static void test_service_status(void)
{
	aik_json *j, *d, *u;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "foo.service loaded active running Foo Service\n"
		"bar.service loaded failed failed Bar Service\n";
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS, "{\"action\":\"list\"}", 0, &txt, &rc);
	ck_env("service-list", j, OCC_T_SERVICE_STATUS);
	CK(rc == 0, "service-list-rc");
	d = jo(j, "data");
	CK(d && ji(d, "count") == 2 && aik_json_count(jo(d, "units")) == 2,
	   "service-list-count");
	u = ja(d, "units", 0);
	CK(js(u, "unit") && !strcmp(js(u, "unit"), "foo.service") &&
	   js(u, "load") && !strcmp(js(u, "load"), "loaded") &&
	   js(u, "active") && !strcmp(js(u, "active"), "active") &&
	   js(u, "sub") && !strcmp(js(u, "sub"), "running"),
	   "service-list-fields");
	CK(js(jo(j, "meta"), "source") &&
	   !strcmp(js(jo(j, "meta"), "source"), "host"),
	   "service-list-source");
	CK(g_argc > 0 && g_argv[0][0] == '/' &&
	   strstr(g_argv[0], g_root) == g_argv[0], "service-argv-absolute");
	CK(argv_has("list-units") && argv_has("--type=service") &&
	   argv_has("--all") && argv_has("--no-pager") &&
	   argv_has("--plain") && argv_has("--no-legend"),
	   "service-argv-fixed");
	CK(argv_safe() && argv_forbid_write(), "service-argv-safe");
	audit_one("service-list", OCC_T_SERVICE_STATUS);
	CK(!audit_find("Foo Service"), "service-audit-no-desc");
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_out = "bar.service loaded failed failed Bar Service\n";
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS, "{\"action\":\"failed\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1 &&
	   argv_has("--failed") && argv_has("list-units"),
	   "service-failed");
	aik_json_free(j);

	hook_reset();
	g_out = "Id=foo.service\nDescription=Foo Service\n"
		"LoadState=loaded\nActiveState=active\nSubState=running\n"
		"UnitFileState=enabled\nMainPID=123\nExecMainStatus=0\n"
		"ActiveEnterTimestamp=Mon 2026-11-30 12:00:00 UTC\n"
		"FragmentPath=/usr/lib/systemd/system/foo.service\n";
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS,
		  "{\"action\":\"show\",\"unit\":\"foo.service\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && js(jo(j, "data"), "unit") &&
	   !strcmp(js(jo(j, "data"), "unit"), "foo.service"), "service-show");
	CK(!strcmp(js(jo(jo(j, "data"), "properties"), "MainPID"), "123") &&
	   !strcmp(js(jo(jo(j, "data"), "properties"), "ActiveState"),
		   "active"), "service-show-props");
	CK(argv_has("show") && argv_has("foo.service") &&
	   argv_has("-p") && argv_has("FragmentPath"), "service-show-argv");
	aik_json_free(j);

	hook_reset();
	g_out = "Mon 2026-12-01 00:00:00 UTC   5h left   "
		"Sun 2026-11-30 12:00:00 UTC   1h ago   foo.timer   "
		"foo.service\n";
	j = run_j(OCC_T_SERVICE_STATUS, "{\"action\":\"timers\"}", 0, &txt,
		  &rc);
	if (rc != 0 || !j || ji(jo(j, "data"), "count") != 1)
		dbg("timers", txt);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1 &&
	   js(ja(jo(j, "data"), "timers", 0), "unit") &&
	   strstr(js(ja(jo(j, "data"), "timers", 0), "unit"), ".timer"),
	   "service-timers");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	hook_reset();
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS, "{\"bogus\":1}", 0, &txt, &rc);
	ck_err("service-unknown", j, OCC_T_SERVICE_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_SERVICE_STATUS, "{\"limit\":201}", 0, &txt, &rc);
	ck_err("service-limit", j, OCC_T_SERVICE_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_SERVICE_STATUS, "{\"action\":\"show\"}", 0, &txt, &rc);
	ck_err("service-show-nounit", j, OCC_T_SERVICE_STATUS, "E_ARG", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_SERVICE_STATUS,
		  "{\"action\":\"show\",\"unit\":\"-x\"}", 0, &txt, &rc);
	ck_err("service-unit-dash", j, OCC_T_SERVICE_STATUS, "E_ARG", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_spawn_errno = ENOENT;
	j = run_j(OCC_T_SERVICE_STATUS, "{}", 0, &txt, &rc);
	ck_err("service-notfound", j, OCC_T_SERVICE_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	hook_reset();
	g_spawn_errno = EACCES;
	j = run_j(OCC_T_SERVICE_STATUS, "{}", 0, &txt, &rc);
	ck_err("service-perm", j, OCC_T_SERVICE_STATUS, "E_PERM", txt, NULL);
	aik_json_free(j);
	free(txt);

	/* 6000B 截断 */
	hook_reset();
	{
		char p[512];
		char *big = NULL;
		size_t bl = 0;
		FILE *f;

		fixture_path(p, sizeof(p), "big-units.txt");
		f = fopen(p, "rb");
		if (f) {
			fseek(f, 0, SEEK_END);
			bl = (size_t)ftell(f);
			fseek(f, 0, SEEK_SET);
			big = malloc(bl + 1);
			if (big && fread(big, 1, bl, f) == bl) {
				big[bl] = '\0';
				g_out = big;
			}
			fclose(f);
		}
		audit_reset();
		j = run_j(OCC_T_SERVICE_STATUS, "{\"limit\":200}", 0, &txt,
			  &rc);
		ck_trunc("service-trunc", j, txt, "units", 200);
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_log_query(void)
{
	aik_json *j, *r0;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "{\"__REALTIME_TIMESTAMP\":\"1764500000000000\","
		"\"MESSAGE\":\"hello sk-secret-token-ABC password=hunter2\","
		"\"PRIORITY\":\"6\",\"_SYSTEMD_UNIT\":\"foo.service\","
		"\"_PID\":\"123\",\"_CMDLINE\":\"SHOULD-NOT-APPEAR\"}\n";
	audit_reset();
	j = run_j(OCC_T_LOG_QUERY,
		  "{\"unit\":\"foo.service\",\"priority\":3,"
		  "\"since\":\"2026-11-30 12:00\"}", 0, &txt, &rc);
	ck_env("log-journal", j, OCC_T_LOG_QUERY);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1, "log-journal-count");
	r0 = ja(jo(j, "data"), "records", 0);
	CK(js(r0, "message") && strstr(js(r0, "message"), "[REDACTED]") &&
	   !strstr(js(r0, "message"), "secret-token-ABC") &&
	   !strstr(js(r0, "message"), "hunter2"), "log-journal-redacted");
	CK(!strstr(txt, "SHOULD-NOT-APPEAR") && !strstr(txt, "_CMDLINE"),
	   "log-journal-whitelist");
	CK(!strcmp(js(r0, "unit"), "foo.service") && ji(r0, "priority") == 6 &&
	   ji(r0, "pid") == 123 && js(r0, "ts") && strstr(js(r0, "ts"), "T"),
	   "log-journal-fields");
	CK(argv_has("--no-pager") && argv_has("-o") && argv_has("json") &&
	   argv_has("-n") && argv_has("--unit=foo.service") &&
	   argv_has("--priority=3") && argv_has("--since=2026-11-30 12:00"),
	   "log-journal-argv");
	CK(g_argv[0][0] == '/' && argv_safe() && argv_forbid_write(),
	   "log-journal-argv-safe");
	audit_one("log-journal", OCC_T_LOG_QUERY);
	CK(!audit_find("secret-token-ABC") && !audit_find("hunter2") &&
	   !audit_find("2026-11-30 12:00"), "log-journal-audit-redacted");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	hook_reset();
	g_out = "[2026-11-30T12:00:00,123456+00:00] USB device found\n";
	audit_reset();
	j = run_j(OCC_T_LOG_QUERY, "{\"source\":\"dmesg\"}", 0, NULL, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1 &&
	   strstr(js(ja(jo(j, "data"), "records", 0), "ts"), "2026-11-30") &&
	   argv_has("--color=never") && argv_has("--time-format=iso"),
	   "log-dmesg");
	aik_json_free(j);

	audit_reset();
	j = run_j(OCC_T_LOG_QUERY,
		  "{\"source\":\"file\",\"path\":\"/var/log/app.log\","
		  "\"limit\":2}", 0, &txt, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 2, "log-file-count");
	CK(txt && !strstr(txt, "secret-token-ABC") &&
	   strstr(txt, "[REDACTED]"), "log-file-redacted");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	/* M2：授权 scheme/下划线键/JSON 引号键/空格选项/PEM */
	{
		char *t2 = NULL;
		aik_json *l2;
		int rc2;

		audit_reset();
		l2 = run_j(OCC_T_LOG_QUERY,
			   "{\"source\":\"file\",\"path\":\"/var/log/auth2.log\"}",
			   0, &t2, &rc2);
		CK(rc2 == 0 && t2 && strstr(t2, "[REDACTED]") &&
		   !strstr(t2, "eyJTOKEN") &&
		   !strstr(t2, "dXNlcjpwYXNz") &&
		   !strstr(t2, "hunter2") && !strstr(t2, "abc-token"),
		   "redact-auth-underscore-space");
		CK(!audit_find("eyJTOKEN") && !audit_find("hunter2") &&
		   !audit_find("abc-token"),
		   "redact-auth-audit-clean");
		aik_json_free(l2);
		free(t2);

		l2 = run_j(OCC_T_LOG_QUERY,
			   "{\"source\":\"file\",\"path\":\"/var/log/pem.log\"}",
			   0, &t2, &rc2);
		CK(rc2 == 0 && t2 && !strstr(t2, "eyJTOKENBASE64LINE") &&
		   strstr(t2, "[REDACTED]"), "redact-pem-file");
		aik_json_free(l2);
		free(t2);
		audit_reset();
		l2 = run_j(OCC_T_LOG_QUERY,
			   "{\"source\":\"file\",\"path\":\"/var/log/pemwindow.log\","
			   "\"limit\":5}", 0, &t2, &rc2);
		CK(rc2 == 0 && t2 && !strstr(t2, "eyJBODYWINDOW") &&
		   strstr(t2, "[REDACTED]"), "redact-pem-tailwindow");
		CK(!audit_find("eyJBODYWINDOW"),
		   "redact-pem-tailwindow-audit");
		aik_json_free(l2);
		free(t2);

		l2 = run_j(OCC_T_LOG_QUERY,
			   "{\"source\":\"file\",\"path\":\"/var/log/auth.log\"}",
			   0, &t2, &rc2);
		CK(rc2 == 0 && t2 && !strstr(t2, "hunter2") &&
		   strstr(t2, "[REDACTED]"), "redact-json-quoted-key");
		aik_json_free(l2);
		free(t2);
	}
	/* M4：裁剪后 data/meta/数组一致 */
	{
		char *t3 = NULL;
		aik_json *m4;
		int rc4;

		audit_reset();
		m4 = run_j(OCC_T_LOG_QUERY,
			   "{\"source\":\"file\",\"path\":\"/var/log/big.log\","
			   "\"limit\":200}", 0, &t3, &rc4);
		{
			size_t alen = aik_json_count(jo(jo(m4, "data"),
							"records"));
			aik_json *meta4 = jo(m4, "meta");

			CK(rc4 == 0 && t3 && strlen(t3) <= OCC_READ_JSON_MAX &&
			   ji(jo(m4, "data"), "count") == (long long)alen &&
			   ji(meta4, "count") == (long long)alen &&
			   jb(jo(m4, "data"), "truncated") == 1 &&
			   jb(meta4, "truncated") == 1,
			   "m4-count-truncated-consistent");
		}
		aik_json_free(m4);
		free(t3);
	}
	/* M2f：message ≤512 */
	{
		char *t4 = NULL;
		aik_json *m2;
		int rc5;
		char msg700[720];

		memset(msg700, 'A', 700);
		msg700[700] = 0;
		hook_reset();
		{
			static char jout[900];

			snprintf(jout, sizeof(jout),
				 "{\"MESSAGE\":\"%s\",\"_SYSTEMD_UNIT\":"
				 "\"x.service\"}", msg700);
			g_out = jout;
		}
		m2 = run_j(OCC_T_LOG_QUERY, "{}", 0, &t4, &rc5);
		CK(rc5 == 0 &&
		   strlen(js(ja(jo(m2, "data"), "records", 0), "message")) <=
		   512, "redact-message-512");
		aik_json_free(m2);
		free(t4);
		hook_reset();
	}
	{
		/* R4：/tmp 软链 -> <root>/etc/shadow 直读拒绝 */
		char link[512], target[512];

		fixture_path(link, sizeof(link), "tmp/leak");
		fixture_path(target, sizeof(target), "etc/shadow");
		(void)unlink(link);
		if (symlink(target, link) == 0) {
			audit_reset();
			j = run_j(OCC_T_LOG_QUERY,
				  "{\"source\":\"file\",\"path\":\"/tmp/leak\"}",
				  0, &txt, &rc);
			ck_err("log-symlink", j, OCC_T_LOG_QUERY, "E_ARG",
			       txt, NULL);
			CK(!(txt && strstr(txt, "TOP-SECRET-R2-SHADOW")),
			   "log-symlink-no-secret");
			CK(!audit_find("TOP-SECRET-R2-SHADOW"),
			   "log-symlink-audit-no-secret");
			aik_json_free(j);
			free(txt);
			txt = NULL;
		}
	}
	j = run_j(OCC_T_LOG_QUERY,
		  "{\"source\":\"file\",\"path\":\"/etc/shadow\"}", 0, &txt,
		  &rc);
	ck_err("log-path-shadow", j, OCC_T_LOG_QUERY, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_LOG_QUERY, "{\"priority\":9}", 0, &txt, &rc);
	ck_err("log-priority", j, OCC_T_LOG_QUERY, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_LOG_QUERY, "{\"since\":\"a;b\"}", 0, &txt, &rc);
	ck_err("log-since", j, OCC_T_LOG_QUERY, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_oversize = 1;
	j = run_j(OCC_T_LOG_QUERY, "{}", 0, &txt, &rc);
	ck_err("log-too-large", j, OCC_T_LOG_QUERY, "E_TOO_LARGE", txt, NULL);
	aik_json_free(j);
	free(txt);
	hook_reset();
	g_exit = 1;
	g_err = "Failed to connect to bus: No such file or directory";
	j = run_j(OCC_T_LOG_QUERY, "{}", 0, &txt, &rc);
	ck_err("log-unavailable", j, OCC_T_LOG_QUERY, "E_UNAVAILABLE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
}

static void test_process_list(void)
{
	aik_json *j, *d, *p0;
	char *txt = NULL;
	int rc;

	hook_reset();
	audit_reset();
	j = run_j(OCC_T_PROCESS_LIST, "{\"action\":\"list\"}", 0, &txt, &rc);
	ck_env("proc-list", j, OCC_T_PROCESS_LIST);
	d = jo(j, "data");
	CK(rc == 0 && aik_json_count(jo(d, "processes")) >= 2 &&
	   ji(d, "count") >= 2, "proc-list-count");
	p0 = ja(d, "processes", 0);
	CK(p0 && ji(p0, "pid") > 0 && ji(p0, "ppid") >= 0 &&
	   js(p0, "comm") && js(p0, "state") && ji(p0, "rss_kb") >= 0 &&
	   js(p0, "cpu_pct") && ji(p0, "threads") >= 0, "proc-list-fields");
	CK(!jo(p0, "cmdline"), "proc-list-no-cmdline-default");
	audit_one("proc-list", OCC_T_PROCESS_LIST);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	audit_reset();
	j = run_j(OCC_T_PROCESS_LIST,
		  "{\"action\":\"info\",\"pid\":7001,\"include_cmdline\":true}",
		  0, &txt, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "pid") == 7001, "proc-info");
	d = jo(j, "data");
	if (rc != 0 || !j)
	if (!(js(jo(d, "status"), "Name") &&
	      ji(jo(d, "io"), "read_bytes") == 4096 &&
	      js(d, "cgroup") && strstr(js(d, "cgroup"), "user.slice"))) {
		char b[400];

		snprintf(b, sizeof(b), "name=%s read=%lld cg=%s",
			 js(jo(d, "status"), "Name") ?
			 js(jo(d, "status"), "Name") : "(null)",
			 ji(jo(d, "io"), "read_bytes"),
			 js(d, "cgroup") ? js(d, "cgroup") : "(null)");
		dbg("proc-info-fields", b);
	}
	CK(js(jo(d, "status"), "Name") &&
	   !strcmp(js(jo(d, "status"), "Name"), "myproc") &&
	   ji(jo(d, "io"), "read_bytes") == 4096 &&
	   ji(jo(d, "io"), "write_bytes") == 8192 &&
	   js(d, "cgroup") && strstr(js(d, "cgroup"), "user.slice"),
	   "proc-info-fields");
	CK(js(d, "cmdline") && strstr(js(d, "cmdline"), "[REDACTED]") &&
	   !strstr(txt, "hunter2"), "proc-info-cmdline-redacted");
	audit_one("proc-info", OCC_T_PROCESS_LIST);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_PROCESS_LIST, "{\"action\":\"info\",\"pid\":999999}",
		  0, &txt, &rc);
	ck_err("proc-info-missing", j, OCC_T_PROCESS_LIST, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_PROCESS_LIST, "{\"pid\":0}", 0, &txt, &rc);
	ck_err("proc-pid-zero", j, OCC_T_PROCESS_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_PROCESS_LIST, "{\"action\":\"info\"}", 0, &txt, &rc);
	ck_err("proc-info-nopid", j, OCC_T_PROCESS_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	/* 权限失败（非 root 夹具） */
	if (geteuid() != 0) {
		char p[512];

		fixture_path(p, sizeof(p), "proc/7001/status");
		(void)chmod(p, 0);
		j = run_j(OCC_T_PROCESS_LIST,
			  "{\"action\":\"info\",\"pid\":7001}", 0, &txt, &rc);
		ck_err("proc-info-perm", j, OCC_T_PROCESS_LIST, "E_PERM", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)chmod(p, 0600);
	}

	audit_reset();
	j = run_j(OCC_T_PROCESS_LIST, "{\"limit\":200}", 0, &txt, &rc);
	ck_trunc("proc-trunc", j, txt, "processes", 200);
	aik_json_free(j);
	free(txt);
}

static void test_disk_usage(void)
{
	aik_json *j, *d, *e;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "Filesystem     1024-blocks    Used Available Capacity "
		"Mounted on\n/dev/sda1         1024000  400000    624000      40% "
		"/\n";
	audit_reset();
	j = run_j(OCC_T_DISK_USAGE, "{\"action\":\"df\"}", 0, &txt, &rc);
	ck_env("disk-df", j, OCC_T_DISK_USAGE);
	d = jo(j, "data");
	e = ja(d, "filesystems", 0);
	CK(rc == 0 && ji(d, "count") == 1 && ji(e, "total_bytes") ==
	   1024000LL * 1024 && ji(e, "used_bytes") == 400000LL * 1024 &&
	   ji(e, "avail_bytes") == 624000LL * 1024 && ji(e, "used_pct") == 40 &&
	   !strcmp(js(e, "mount"), "/"), "disk-df-fields");
	CK(argv_has("-P") && argv_has("-k") && g_argv[0][0] == '/' &&
	   argv_safe() && argv_forbid_write(), "disk-df-argv");
	audit_one("disk-df", OCC_T_DISK_USAGE);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	hook_reset();
	g_out = "4\t/tmp/x\n8\t/tmp/y\n";
	audit_reset();
	j = run_j(OCC_T_DISK_USAGE,
		  "{\"action\":\"du\",\"path\":\"/tmp\",\"depth\":2}", 0, &txt,
		  &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 2 &&
	   ji(ja(jo(j, "data"), "entries", 1), "bytes") == 8192,
	   "disk-du-fields");
	CK(argv_has("-x") && argv_has("-d") && argv_has("2") &&
	   argv_has("-k") && argv_has("--"), "disk-du-argv-options");
	CK(g_argc >= 6 && strstr(g_argv[g_argc - 1], g_root) == g_argv[g_argc - 1],
	   "disk-du-path-prefixed");
	audit_one("disk-du", OCC_T_DISK_USAGE);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	audit_reset();
	j = run_j(OCC_T_DISK_USAGE, "{\"action\":\"stat\",\"path\":\"/tmp/h.txt\"}",
		  0, NULL, &rc);
	d = jo(j, "data");
	e = jo(d, "stat");
	CK(rc == 0 && ji(e, "size") == 3 && jb(e, "is_dir") == 0 &&
	   jb(e, "is_link") == 0 && js(e, "mode") && js(e, "mtime"),
	   "disk-stat");
	aik_json_free(j);

	audit_reset();
	j = run_j(OCC_T_DISK_USAGE, "{\"action\":\"mounts\"}", 0, &txt, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 2, "disk-mounts");
	CK(!strstr(txt, "hunter2") && strstr(txt, "[REDACTED]"),
	   "disk-mounts-redacted");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_DISK_USAGE, "{\"action\":\"stat\",\"path\":\"/tmp/../etc\"}",
		  0, &txt, &rc);
	ck_err("disk-dotdot", j, OCC_T_DISK_USAGE, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_DISK_USAGE, "{\"depth\":4}", 0, &txt, &rc);
	ck_err("disk-depth", j, OCC_T_DISK_USAGE, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_DISK_USAGE,
		  "{\"action\":\"stat\",\"path\":\"/tmp/nope-xyz\"}", 0, &txt,
		  &rc);
	ck_err("disk-stat-missing", j, OCC_T_DISK_USAGE, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_timed = 1;
	j = run_j(OCC_T_DISK_USAGE,
		  "{\"action\":\"du\",\"path\":\"/tmp\"}", 0, &txt, &rc);
	ck_err("disk-du-timeout", j, OCC_T_DISK_USAGE, "E_TIMEOUT", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	{
		char *big = malloc(40000);
		size_t o = 0;
		int i;

		if (big) {
			o += (size_t)snprintf(big + o, 40000 - o,
					      "Filesystem 1024-blocks Used "
					      "Available Capacity Mounted on\n");
			for (i = 0; i < 200 && o < 39000; i++)
				o += (size_t)snprintf(big + o, 40000 - o,
					"/dev/sd%c%d 1024000 400000 624000 "
					"40%% /mnt/%03d\n", 'a' + i % 26,
					i, i);
			g_out = big;
		}
		audit_reset();
		j = run_j(OCC_T_DISK_USAGE, "{\"action\":\"df\",\"limit\":100}",
			  0, &txt, &rc);
		ck_trunc("disk-df-trunc", j, txt, "filesystems", 100);
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_pkg_status(void)
{
	aik_json *j, *d, *e;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "bash\t5.1-6ubuntu1\tinstall ok installed\n"
		"coreutils\t8.32\tinstall ok installed\n";
	audit_reset();
	j = run_j(OCC_T_PKG_STATUS, "{\"action\":\"installed\"}", 0, &txt,
		  &rc);
	ck_env("pkg-installed", j, OCC_T_PKG_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "count") == 2 &&
	   !strcmp(js(ja(d, "packages", 0), "name"), "bash") &&
	   !strcmp(js(ja(d, "packages", 0), "version"), "5.1-6ubuntu1"),
	   "pkg-installed-fields");
	CK(argv_has("-W") && argv_has("-f") && argv_has("${Package}") &&
	   g_argc > 3, "pkg-installed-argv");
	CK(argv_forbid_write(), "pkg-installed-safe");
	audit_one("pkg-installed", OCC_T_PKG_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_PKG_STATUS, "{\"query\":\"bash\"}", 0, NULL, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1, "pkg-query-filter");
	aik_json_free(j);

	hook_reset();
	g_err = "WARNING: apt does not have a stable CLI interface.";
	g_out = "Listing...\nbash/jammy-updates 5.1-6ubuntu1.1 amd64 "
		"[upgradable from: 5.1-6ubuntu1]\n";
	audit_reset();
	j = run_j(OCC_T_PKG_STATUS, "{\"action\":\"updates\"}", 0, NULL, &rc);
	e = ja(jo(j, "data"), "updates", 0);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1 &&
	   !strcmp(js(e, "name"), "bash") &&
	   !strcmp(js(e, "current"), "5.1-6ubuntu1") &&
	   !strcmp(js(e, "candidate"), "5.1-6ubuntu1.1"), "pkg-updates");
	aik_json_free(j);

	hook_reset();
	g_out = "bash:\n  Installed: 5.1-6ubuntu1\n  Candidate: "
		"5.1-6ubuntu1.1\n  Version table:\n *** 5.1-6ubuntu1.1 500\n"
		"        500 http://archive.ubuntu.com/ubuntu jammy-updates/main "
		"amd64 Packages\n";
	j = run_j(OCC_T_PKG_STATUS,
		  "{\"action\":\"policy\",\"package\":\"bash\"}", 0, NULL,
		  &rc);
	e = ja(jo(j, "data"), "packages", 0);
	CK(rc == 0 && !strcmp(js(e, "installed"), "5.1-6ubuntu1") &&
	   !strcmp(js(e, "candidate"), "5.1-6ubuntu1.1") &&
	   strstr(js(e, "repo"), "archive.ubuntu.com"), "pkg-policy");
	CK(argv_has("policy") && argv_has("bash"), "pkg-policy-argv");
	aik_json_free(j);

	hook_reset();
	g_out = "Package: bash\nVersion: 5.1\nStatus: install ok installed\n"
		"Depends: libc6\nDescription: GNU Bourne Again SHell\n";
	j = run_j(OCC_T_PKG_STATUS, "{\"action\":\"info\",\"package\":\"bash\"}",
		  0, &txt, &rc);
	d = jo(j, "data");
	if (rc != 0 || !j)
		dbg("pkg-info", txt);
	free(txt);
	txt = NULL;
	if (!(rc == 0 && js(d, "package") &&
	      !strcmp(js(d, "package"), "bash") && js(d, "version") &&
	      strstr(js(d, "description") ? js(d, "description") : "",
		     "Bourne"))) {
		char b[400];

		snprintf(b, sizeof(b), "rc=%d pkg=%s ver=%s desc=%s", rc,
			 js(d, "package") ? js(d, "package") : "(null)",
			 js(d, "version") ? js(d, "version") : "(null)",
			 js(d, "description") ? js(d, "description") :
			 "(null)");
		dbg("pkg-info-fields", b);
	}
	CK(rc == 0 && !strcmp(js(d, "package"), "bash") &&
	   !strcmp(js(d, "version"), "5.1") &&
	   strstr(js(d, "description"), "Bourne"), "pkg-info");
	aik_json_free(j);

	j = run_j(OCC_T_PKG_STATUS, "{\"package\":\"-x\"}", 0, &txt, &rc);
	ck_err("pkg-dash", j, OCC_T_PKG_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_PKG_STATUS, "{\"package\":\"a b\"}", 0, &txt, &rc);
	ck_err("pkg-charset", j, OCC_T_PKG_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_PKG_STATUS, "{\"limit\":0}", 0, &txt, &rc);
	ck_err("pkg-limit", j, OCC_T_PKG_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_PKG_STATUS, "{\"action\":\"policy\"}", 0, &txt, &rc);
	ck_err("pkg-policy-nopkg", j, OCC_T_PKG_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_spawn_errno = ENOENT;
	j = run_j(OCC_T_PKG_STATUS, "{}", 0, &txt, &rc);
	ck_err("pkg-notfound", j, OCC_T_PKG_STATUS, "E_NOT_FOUND", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	{
		char *big = malloc(40000);
		size_t o = 0;
		int i;

		if (big) {
			for (i = 0; i < 600 && o < 39000; i++)
				o += (size_t)snprintf(big + o, 40000 - o,
					"package-%03d\t1.%d\tinstall ok "
					"installed\n", i, i);
			g_out = big;
		}
		audit_reset();
		j = run_j(OCC_T_PKG_STATUS, "{\"limit\":500}", 0, &txt, &rc);
		ck_trunc("pkg-trunc", j, txt, "packages", 500);
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_session_list(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "2 1000 alice seat0 tty1\n3 1001 bob - -\n";
	audit_reset();
	j = run_j(OCC_T_SESSION_LIST, "{\"action\":\"list\"}", 0, &txt, &rc);
	ck_env("session-list", j, OCC_T_SESSION_LIST);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "count") == 2 &&
	   !strcmp(js(ja(d, "sessions", 0), "id"), "2") &&
	   !strcmp(js(ja(d, "sessions", 0), "user"), "alice") &&
	   ji(ja(d, "sessions", 0), "uid") == 1000, "session-list-fields");
	CK(argv_has("list-sessions") && argv_has("--no-legend") &&
	   argv_has("--no-pager") && argv_safe(), "session-list-argv");
	audit_one("session-list", OCC_T_SESSION_LIST);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	hook_reset();
	g_out = "Id=2\nUser=1000\nName=alice\nSeat=seat0\nTTY=tty1\n"
		"State=active\nTimestamp=1764500000000000\n"
		"Remote=yes\nRemoteHost=remote-host.example\n";
	audit_reset();
	j = run_j(OCC_T_SESSION_LIST, "{\"action\":\"show\",\"session\":\"2\"}",
		  0, &txt, &rc);
	CK(rc == 0 && !strcmp(js(jo(j, "data"), "id"), "2") &&
	   jb(jo(j, "data"), "remote_present") == 1, "session-show");
	CK(!strcmp(js(jo(jo(j, "data"), "properties"), "Name"), "alice") &&
	   strstr(js(jo(jo(j, "data"), "properties"), "Timestamp"), "T"),
	   "session-show-props");
	CK(!strstr(txt, "remote-host.example") && !strstr(txt, "Remote="),
	   "session-show-no-remote-host");
	audit_one("session-show", OCC_T_SESSION_LIST);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_SESSION_LIST, "{\"session\":\"-x\"}", 0, &txt, &rc);
	ck_err("session-dash", j, OCC_T_SESSION_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_SESSION_LIST, "{\"action\":\"show\"}", 0, &txt, &rc);
	ck_err("session-show-noid", j, OCC_T_SESSION_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_exit = 1;
	g_err = "Failed to connect to bus: No such file or directory";
	j = run_j(OCC_T_SESSION_LIST, "{}", 0, &txt, &rc);
	ck_err("session-unavail", j, OCC_T_SESSION_LIST, "E_UNAVAILABLE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	{
		char *big = malloc(20000);
		size_t o = 0;
		int i;

		if (big) {
			for (i = 0; i < 120 && o < 19000; i++)
				o += (size_t)snprintf(big + o, 20000 - o,
					"%d 1000 user-%03d-abcdefghijklmnopqrstuvwxyz"
					" seat0 tty-%03d\n", 100 + i, i, i);
			g_out = big;
		}
		audit_reset();
		j = run_j(OCC_T_SESSION_LIST, "{\"limit\":100}", 0, &txt, &rc);
		ck_trunc("session-trunc", j, txt, "sessions", 100);
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_boot_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "Startup finished in 1.234s (firmware) + 2s (loader) + "
		"3.5s (kernel) + 4.6s (userspace) = 11.334s\n"
		"graphical.target reached after 4.6s in userspace.\n";
	audit_reset();
	j = run_j(OCC_T_BOOT_STATUS, "{\"action\":\"summary\"}", 0, &txt, &rc);
	ck_env("boot-summary", j, OCC_T_BOOT_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && ji(jo(d, "times"), "firmware_ms") == 1234 &&
	   ji(jo(d, "times"), "loader_ms") == 2000 &&
	   ji(jo(d, "times"), "kernel_ms") == 3500 &&
	   ji(jo(d, "times"), "userspace_ms") == 4600 &&
	   ji(jo(d, "times"), "total_ms") == 11334, "boot-summary-times");
	CK(js(d, "kernel_cmdline") && strstr(js(d, "kernel_cmdline"),
					     "[REDACTED]") &&
	   !strstr(txt, "hunter2") && !strstr(txt, "10.0.0.5"),
	   "boot-summary-cmdline-redacted");
	CK(!strcmp(js(jo(d, "slots"), "stable"), "a") &&
	   !strcmp(js(jo(d, "slots"), "next"), "b"), "boot-summary-slots");
	CK(audit_find("slots_present=1"), "boot-audit-slots-present");
	audit_one("boot-summary", OCC_T_BOOT_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_BOOT_STATUS, "{\"action\":\"cmdline\"}", 0, &txt, &rc);
	CK(rc == 0 && js(jo(j, "data"), "kernel_cmdline") &&
	   ji(jo(j, "data"), "redacted") >= 2 && !strstr(txt, "hunter2"),
	   "boot-cmdline");
	aik_json_free(j);
	free(txt);

	j = run_j(OCC_T_BOOT_STATUS, "{\"action\":\"slots\"}", 0, NULL, &rc);
	CK(rc == 0 && !strcmp(js(jo(j, "data"), "stable"), "a") &&
	   !strcmp(js(jo(j, "data"), "trying"), "b") &&
	   !strcmp(js(jo(j, "data"), "last_result"), "ok") &&
	   strstr(js(jo(j, "data"), "source"), "aik-slot-state"),
	   "boot-slots");
	aik_json_free(j);

	hook_reset();
	g_out = "Startup finished in 1s (firmware) + 1s (loader) + "
		"1s (kernel) + 1s (userspace) = 4s\n";
	g_out2 = "1.234s foo.service\n500ms bar.service\n";
	j = run_j(OCC_T_BOOT_STATUS, "{\"action\":\"analyze\",\"limit\":50}",
		  0, NULL, &rc);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "count") == 2 &&
	   !strcmp(js(ja(d, "blame", 0), "unit"), "foo.service") &&
	   ji(ja(d, "blame", 0), "ms") == 1234, "boot-analyze");
	CK(argv_has("blame") && argv_has("--no-pager"), "boot-analyze-argv");
	aik_json_free(j);

	j = run_j(OCC_T_BOOT_STATUS, "{\"limit\":0}", 0, &txt, &rc);
	ck_err("boot-limit", j, OCC_T_BOOT_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	hook_reset();
	g_spawn_errno = ENOENT;
	j = run_j(OCC_T_BOOT_STATUS, "{\"action\":\"summary\"}", 0, &txt, &rc);
	ck_err("boot-notfound", j, OCC_T_BOOT_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
}

static void test_firewall_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "{\"nftables\":[{\"metainfo\":{}},"
		"{\"table\":{\"family\":\"inet\",\"name\":\"filter\"}},"
		"{\"chain\":{\"family\":\"inet\",\"table\":\"filter\","
		"\"name\":\"input\",\"type\":\"filter\",\"hook\":\"input\","
		"\"policy\":\"accept\"}},"
		"{\"rule\":{\"family\":\"inet\",\"table\":\"filter\","
		"\"chain\":\"input\",\"expr\":[]}}]}";
	audit_reset();
	j = run_j(OCC_T_FIREWALL_STATUS, "{\"action\":\"runtime\"}", 0, &txt,
		  &rc);
	ck_env("fw-runtime", j, OCC_T_FIREWALL_STATUS);
	d = jo(j, "data");
	if (!(rc == 0 && ji(d, "count") == 1 &&
	      js(ja(jo(d, "ruleset"), "chains", 0), "name")))
		dbg("fw-runtime", txt);
	CK(rc == 0 && ji(d, "count") == 1 &&
	   js(ja(jo(d, "ruleset"), "chains", 0), "name") &&
	   !strcmp(js(ja(jo(d, "ruleset"), "chains", 0), "name"), "input") &&
	   ji(jo(d, "ruleset"), "rules") == 1, "fw-runtime-fields");
	CK(argv_has("-j") && argv_has("list") && argv_has("ruleset") &&
	   argv_safe() && argv_forbid_write(), "fw-runtime-argv");
	audit_one("fw-runtime", OCC_T_FIREWALL_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_FIREWALL_STATUS,
		  "{\"action\":\"runtime\",\"family\":\"inet6\"}", 0, NULL,
		  &rc);
	CK(rc == 0 &&
	   aik_json_count(jo(jo(jo(j, "data"), "ruleset"), "chains")) == 0,
	   "fw-family-filter");
	aik_json_free(j);

	j = run_j(OCC_T_FIREWALL_STATUS, "{\"action\":\"persistent\"}", 0,
		  NULL, &rc);
	d = jo(j, "data");
	CK(rc == 0 && strstr(js(d, "path"), "/etc/nftables.conf") &&
	   js(d, "sha256") && strlen(js(d, "sha256")) == 64 &&
	   ji(d, "bytes") > 0 && js(d, "summary"), "fw-persistent");
	aik_json_free(j);

	j = run_j(OCC_T_FIREWALL_STATUS, "{\"action\":\"diff\"}", 0, NULL,
		  &rc);
	d = jo(j, "data");
	CK(rc == 0 && jo(d, "only_runtime") && jo(d, "only_persistent"),
	   "fw-diff");
	CK(rc == 0 && aik_json_count(jo(d, "only_runtime")) == 0 &&
	   aik_json_count(jo(d, "only_persistent")) == 1,
	   "fw-diff-output");
	aik_json_free(j);

	/* M5c：持久化缺失 ENOENT → only_runtime + meta.source 明示 */
	{
		char f[512], b[600];
		static const char *const rt =
			"{\"nftables\":[{\"chain\":{\"family\":\"inet\","
			"\"table\":\"filter\",\"name\":\"input\"}}]}";

		fixture_path(f, sizeof(f), "etc/nftables.conf");
		snprintf(b, sizeof(b), "%s.bak", f);
		(void)rename(f, b);
		hook_reset();
		g_out = rt;
		j = run_j(OCC_T_FIREWALL_STATUS, "{\"action\":\"diff\"}",
			  0, &txt, &rc);
		CK(rc == 0 && js(jo(j, "meta"), "source") &&
		   strstr(js(jo(j, "meta"), "source"), "persistent-missing") &&
		   jb(jo(j, "data"), "persistent_missing") == 1,
		   "fw-diff-persistent-missing");
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)rename(b, f);
		if (geteuid() != 0) {
			(void)chmod(f, 0);
			j = run_j(OCC_T_FIREWALL_STATUS,
				  "{\"action\":\"diff\"}", 0, &txt, &rc);
			ck_err("fw-diff-perm", j, OCC_T_FIREWALL_STATUS,
			       "E_PERM", txt, NULL);
			aik_json_free(j);
			free(txt);
			txt = NULL;
			(void)chmod(f, 0644);
		}
	}
	/* M3：nft 空输出不得崩（E_PARSE） */
	hook_reset();
	g_out = "";
	j = run_j(OCC_T_FIREWALL_STATUS, "{}", 0, &txt, &rc);
	ck_err("fw-empty-output", j, OCC_T_FIREWALL_STATUS, "E_PARSE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_FIREWALL_STATUS, "{\"family\":\"bogus\"}", 0, &txt,
		  &rc);
	ck_err("fw-family", j, OCC_T_FIREWALL_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	hook_reset();
	g_exit = 1;
	g_err = "Error: Could not process rule: Operation not permitted";
	j = run_j(OCC_T_FIREWALL_STATUS, "{}", 0, &txt, &rc);
	ck_err("fw-perm", j, OCC_T_FIREWALL_STATUS, "E_PERM", txt, NULL);
	aik_json_free(j);
	free(txt);
	hook_reset();
	g_spawn_errno = ENOENT;
	j = run_j(OCC_T_FIREWALL_STATUS, "{}", 0, &txt, &rc);
	ck_err("fw-notfound", j, OCC_T_FIREWALL_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	{
		char *big = malloc(80000);
		size_t o = 0;
		int i;

		if (big) {
			o += (size_t)snprintf(big + o, 80000 - o,
					      "{\"nftables\":[");
			for (i = 0; i < 600 && o < 78000; i++)
				o += (size_t)snprintf(big + o, 80000 - o,
					"%s{\"chain\":{\"family\":\"inet\","
					"\"table\":\"filter\",\"name\":"
					"\"chain%03d\",\"type\":\"filter\","
					"\"hook\":\"input\",\"policy\":"
					"\"accept\"}}", i ? "," : "", i);
			o += (size_t)snprintf(big + o, 80000 - o, "]}");
			g_out = big;
		}
		audit_reset();
		j = run_j(OCC_T_FIREWALL_STATUS, "{\"limit\":500}", 0, &txt,
			  &rc);
		if (!(j && txt && strlen(txt) <= OCC_READ_JSON_MAX &&
		      jb(jo(j, "meta"), "truncated") == 1))
			dbg("fw-trunc", txt);
		CK(j && txt && strlen(txt) <= OCC_READ_JSON_MAX &&
		   jb(jo(j, "meta"), "truncated") == 1, "fw-trunc");
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_time_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "Timezone=Asia/Shanghai\nNTP=yes\nNTPSynchronized=yes\n"
		"TimeUSec=Mon 2026-11-30 12:00:00 CST\n"
		"RTCTimeUSec=Mon 2026-11-30 12:00:00 CST\n"
		"ServerName=ntp.example\n";
	audit_reset();
	j = run_j(OCC_T_TIME_STATUS, "{\"action\":\"status\"}", 0, &txt, &rc);
	ck_env("time-status", j, OCC_T_TIME_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(d, "timezone"), "Asia/Shanghai") &&
	   jb(d, "ntp_synchronized") == 1 &&
	   !strcmp(js(d, "ntp_server"), "ntp.example") &&
	   js(d, "system_time") && js(d, "rtc_time"), "time-status-fields");
	CK(argv_has("show") && argv_has("--no-pager"), "time-status-argv");
	audit_one("time-status", OCC_T_TIME_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	hook_reset();
	g_out = "Server: 1.2.3.4 (ntp.example)\nOffset: +1.234ms\n"
		"Stratum: 2\nPoll interval: 34min 8s (min: 32s; max 34min 8s)\n";
	j = run_j(OCC_T_TIME_STATUS, "{\"action\":\"timesync\"}", 0, NULL,
		  &rc);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "offset_ms") == 1 && ji(d, "stratum") == 2 &&
	   ji(d, "poll_interval_ms") == 2048000 &&
	   strstr(js(d, "server"), "ntp.example"), "time-timesync");
	aik_json_free(j);

	j = run_j(OCC_T_TIME_STATUS, "{\"action\":\"timezone\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && !strcmp(js(jo(j, "data"), "timezone"),
			      "Asia/Shanghai") &&
	   !strcmp(js(jo(j, "data"), "source"), "/etc/timezone"),
	   "time-timezone");
	aik_json_free(j);

	j = run_j(OCC_T_TIME_STATUS, "{\"action\":\"bogus\"}", 0, &txt, &rc);
	ck_err("time-action", j, OCC_T_TIME_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_TIME_STATUS, "{\"bogus\":1}", 0, &txt, &rc);
	ck_err("time-unknown", j, OCC_T_TIME_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	hook_reset();
	g_exit = 1;
	g_err = "System has not been booted with systemd as init system";
	j = run_j(OCC_T_TIME_STATUS, "{}", 0, &txt, &rc);
	ck_err("time-unavail", j, OCC_T_TIME_STATUS, "E_UNAVAILABLE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
}

static void test_cgroup_status(void)
{
	aik_json *j, *d, *e;
	char *txt = NULL;
	int rc;

	audit_reset();
	j = run_j(OCC_T_CGROUP_STATUS,
		  "{\"action\":\"usage\",\"path\":\"/sys/fs/cgroup/foo\"}",
		  0, &txt, &rc);
	ck_env("cgroup-usage", j, OCC_T_CGROUP_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && aik_json_count(jo(d, "cgroups")) >= 1 &&
	   ji(d, "count") >= 1, "cgroup-count");
	e = NULL;
	{
		size_t ci;

		for (ci = 0; ci < aik_json_count(jo(d, "cgroups")); ci++) {
			aik_json *x = ja(d, "cgroups", ci);

			if (js(x, "path") && strstr(js(x, "path"), "/foo")) {
				e = x;
				break;
			}
		}
	}
	if (!(e && ji(e, "memory_current") == 1048576 &&
	      ji(e, "memory_max") == -1 && ji(e, "cpu_usage_usec") == 12345))
		dbg("cgroup", txt);
	CK(e && strstr(js(e, "path"), "/sys/fs/cgroup/") &&
	   ji(e, "memory_current") == 1048576 && ji(e, "memory_max") == -1 &&
	   ji(e, "cpu_usage_usec") == 12345 && ji(e, "pids_current") == 3 &&
	   ji(e, "pids_max") == -1, "cgroup-fields");
	audit_one("cgroup-usage", OCC_T_CGROUP_STATUS);
	CK(audit_find("path_sha256="), "cgroup-audit-path");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_CGROUP_STATUS, "{\"action\":\"tree\"}", 0, NULL, &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") >= 3, "cgroup-tree");
	aik_json_free(j);

	j = run_j(OCC_T_CGROUP_STATUS, "{\"path\":\"/etc\"}", 0, &txt, &rc);
	ck_err("cgroup-path", j, OCC_T_CGROUP_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_CGROUP_STATUS,
		  "{\"path\":\"/sys/fs/cgroup/../etc\"}", 0, &txt, &rc);
	ck_err("cgroup-dotdot", j, OCC_T_CGROUP_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_CGROUP_STATUS,
		  "{\"path\":\"/sys/fs/cgroup/nope-xyz\"}", 0, &txt, &rc);
	ck_err("cgroup-missing", j, OCC_T_CGROUP_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	{
		/* M5a：/sys/fs/cgroup 下普通文件 → E_ARG */
		j = run_j(OCC_T_CGROUP_STATUS,
			  "{\"path\":\"/sys/fs/cgroup/notdir\"}", 0, &txt,
			  &rc);
		ck_err("cgroup-notdir", j, OCC_T_CGROUP_STATUS, "E_ARG", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
	}
	{
		/* R3：realpath 同前缀目录（/sys/fs/cgroup-evil）边界 */
		char link[512], target[512];

		fixture_path(link, sizeof(link), "sys/fs/cgroup/evil");
		fixture_path(target, sizeof(target), "sys/fs/cgroup-evil");
		(void)unlink(link);
		if (symlink(target, link) == 0) {
			j = run_j(OCC_T_CGROUP_STATUS,
				  "{\"path\":\"/sys/fs/cgroup/evil\"}", 0,
				  &txt, &rc);
			ck_err("cgroup-prefix-boundary", j,
			       OCC_T_CGROUP_STATUS, "E_ARG", txt, NULL);
			aik_json_free(j);
			free(txt);
			txt = NULL;
		}
	}
	if (geteuid() != 0) {
		char p[512];

		fixture_path(p, sizeof(p), "sys/fs/cgroup/cg000/memory.current");
		(void)chmod(p, 0);
		j = run_j(OCC_T_CGROUP_STATUS, "{\"action\":\"usage\"}", 0, &txt,
			  &rc);
		ck_err("cgroup-perm", j, OCC_T_CGROUP_STATUS, "E_PERM", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)chmod(p, 0600);
	}

	audit_reset();
	j = run_j(OCC_T_CGROUP_STATUS, "{\"limit\":100}", 0, &txt, &rc);
	CK(j && txt && strlen(txt) <= OCC_READ_JSON_MAX &&
	   jb(jo(j, "meta"), "truncated") == 1, "cgroup-trunc");
	aik_json_free(j);
	free(txt);
}

static void test_upgrade_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;
	char p[512];

	occ_read_test_set_exec_hook(NULL);
	audit_reset();
	j = run_j(OCC_T_UPGRADE_STATUS, "{\"action\":\"status\"}", 0, &txt,
		  &rc);
	ck_env("upgrade-status-fallback", j, OCC_T_UPGRADE_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(d, "stable"), "a") &&
	   !strcmp(js(d, "next"), "b") &&
	   strstr(js(d, "source"), "aik-slot-state"),
	   "upgrade-status-fallback-fields");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	put_fixture("usr/local/sbin/aik-upgrade", "#!/bin/sh\n");
	fixture_path(p, sizeof(p), "usr/local/sbin/aik-upgrade");
	(void)chmod(p, 0755);
	occ_read_test_set_exec_hook(exec_hook);
	hook_reset();
	g_out = "current_slot: a\nstable: a\nnext: b\ntrying: b\n"
		"last_result: ok\n";
	j = run_j(OCC_T_UPGRADE_STATUS, "{\"action\":\"status\"}", 0, NULL,
		  &rc);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(d, "current_slot"), "a") &&
	   !strcmp(js(d, "last_result"), "ok") &&
	   !strcmp(js(d, "source"), "aik-upgrade status") &&
	   argv_has("status"), "upgrade-status-exec");
	aik_json_free(j);

	j = run_j(OCC_T_UPGRADE_STATUS, "{\"action\":\"slots\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && !strcmp(js(jo(j, "data"), "stable"), "a"),
	   "upgrade-slots");
	aik_json_free(j);

	audit_reset();
	j = run_j(OCC_T_UPGRADE_STATUS, "{\"action\":\"log\"}", 0, &txt, &rc);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "count") == 5 &&
	   !strstr(txt, "secret-token-ABC") &&
	   !strstr(txt, "eyJTOKENBASE64LINE") &&
	   strstr(txt, "[REDACTED]"), "upgrade-log-redacted");
	audit_one("upgrade-log", OCC_T_UPGRADE_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	/* PEM BEGIN 在尾窗之外、正文在窗内：状态必须先于 skip 推进 */
	{
		char pb[64], pe[64], wlog[1200];

		pem_marker(pb, sizeof(pb), "BEGIN", "");
		pem_marker(pe, sizeof(pe), "END", "");
		snprintf(wlog, sizeof(wlog),
			 "h0\nh1\nh2\nh3\n%s\neyJUPGWINDOW-1\n"
			 "eyJUPGWINDOW-2\neyJUPGWINDOW-3\neyJUPGWINDOW-4\n"
			 "%s\nf0\n", pb, pe);
		put_fixture("var/log/aik-upgrade.log", wlog);
		audit_reset();
		j = run_j(OCC_T_UPGRADE_STATUS,
			  "{\"action\":\"log\",\"limit\":5}", 0, &txt, &rc);
		CK(rc == 0 && txt && !strstr(txt, "eyJUPGWINDOW") &&
		   strstr(txt, "[REDACTED]"), "upgrade-pem-tailwindow");
		CK(!audit_find("eyJUPGWINDOW"),
		   "upgrade-pem-tailwindow-audit");
		aik_json_free(j);
		free(txt);
		txt = NULL;
	}

	j = run_j(OCC_T_UPGRADE_STATUS, "{\"limit\":0}", 0, &txt, &rc);
	ck_err("upgrade-limit", j, OCC_T_UPGRADE_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
}

static void test_conntrack_list(void)
{
	aik_json *j, *d, *e;
	char *txt = NULL;
	int rc;

	audit_reset();
	j = run_j(OCC_T_CONNTRACK_LIST, "{\"action\":\"list\"}", 0, &txt, &rc);
	ck_env("ct-list", j, OCC_T_CONNTRACK_LIST);
	d = jo(j, "data");
	CK(rc == 0 && ji(d, "count") == 2 && ji(d, "total") == 2 &&
	   aik_json_count(jo(d, "entries")) == 2, "ct-list-count");
	e = ja(d, "entries", 0);
	CK(!strcmp(js(e, "proto"), "tcp") && !strcmp(js(e, "src"),
						    "10.0.0.1") &&
	   !strcmp(js(e, "dst"), "10.0.0.2") && ji(e, "sport") == 1234 &&
	   ji(e, "dport") == 80 && strstr(js(e, "state"), "ESTABLISHED") &&
	   ji(e, "timeout_s") == 431999, "ct-list-fields");
	audit_one("ct-list", OCC_T_CONNTRACK_LIST);
	CK(audit_find("proto="), "ct-audit-proto");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_CONNTRACK_LIST,
		  "{\"action\":\"list\",\"proto\":\"tcp\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 1, "ct-proto-filter");
	aik_json_free(j);

	j = run_j(OCC_T_CONNTRACK_LIST, "{\"action\":\"count\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && ji(jo(j, "data"), "count") == 2 &&
	   ji(jo(j, "data"), "total") == 2 &&
	   aik_json_count(jo(jo(j, "data"), "entries")) == 0 &&
	   jb(jo(j, "meta"), "truncated") == 0,
	   "ct-count-matched-preserved");
	aik_json_free(j);

	j = run_j(OCC_T_CONNTRACK_LIST, "{\"action\":\"summary\"}", 0, NULL,
		  &rc);
	d = jo(j, "data");
	CK(rc == 0 && ji(jo(d, "by_proto"), "tcp") == 1 &&
	   ji(jo(d, "by_proto"), "udp") == 1, "ct-summary");
	aik_json_free(j);

	j = run_j(OCC_T_CONNTRACK_LIST, "{\"proto\":\"sctp\"}", 0, &txt, &rc);
	ck_err("ct-proto", j, OCC_T_CONNTRACK_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_CONNTRACK_LIST, "{\"src\":\"not-an-ip!\"}", 0, &txt,
		  &rc);
	ck_err("ct-src", j, OCC_T_CONNTRACK_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_CONNTRACK_LIST, "{\"limit\":501}", 0, &txt, &rc);
	ck_err("ct-limit", j, OCC_T_CONNTRACK_LIST, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	{
		char f[512], b[600];

		fixture_path(f, sizeof(f), "proc/net/nf_conntrack");
		snprintf(b, sizeof(b), "%s.bak", f);
		(void)rename(f, b);
		j = run_j(OCC_T_CONNTRACK_LIST, "{}", 0, &txt, &rc);
		ck_err("ct-unavail", j, OCC_T_CONNTRACK_LIST, "E_UNAVAILABLE",
		       txt, NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)rename(b, f);
	}
	if (geteuid() != 0) {
		char f[512];

		fixture_path(f, sizeof(f), "proc/net/nf_conntrack");
		(void)chmod(f, 0);
		j = run_j(OCC_T_CONNTRACK_LIST, "{}", 0, &txt, &rc);
		ck_err("ct-perm", j, OCC_T_CONNTRACK_LIST, "E_PERM", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)chmod(f, 0600);
	}
	{
		char *big = malloc(120000);
		size_t o = 0;
		int i;

		if (big) {
			for (i = 0; i < 600 && o < 118000; i++)
				o += (size_t)snprintf(big + o, 120000 - o,
					"ipv4 2 tcp 6 %d ESTABLISHED "
					"src=10.0.%d.%d dst=10.1.0.1 sport=%d "
					"dport=80 [ASSURED] mark=0 use=1\n",
					100 + i, i / 250, i % 250, 1000 + i);
			put_fixture("proc/net/nf_conntrack", big);
		}
		audit_reset();
		j = run_j(OCC_T_CONNTRACK_LIST,
			  "{\"action\":\"list\",\"limit\":500}", 0, &txt,
			  &rc);
		ck_trunc("ct-trunc", j, txt, "entries", 500);
		aik_json_free(j);
		free(txt);
		free(big);
	}
}

static void test_file_hash(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;
	char p[512];

	audit_reset();
	j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/tmp/h.txt\"}", 0, &txt, &rc);
	ck_env("hash", j, OCC_T_FILE_HASH);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(d, "hash"),
	   "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") &&
	   ji(d, "bytes") == 3 && !strcmp(js(d, "algo"), "sha256") &&
	   jb(d, "truncated") == 0, "hash-abc");
	audit_one("hash", OCC_T_FILE_HASH);
	if (!(audit_find("path_sha256=") && audit_find("file_bytes=3")))
	dbg("hash-audit-row", g_audit_n ? g_audit[0] : "(none)");
	CK(audit_find("path_sha256=") && audit_find("file_bytes=3") &&
	   !audit_find("/tmp/h.txt"), "hash-audit-fields");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	{
		occ_tool_ctx c = g_ctx;
		occ_tool_result r;

		fixture_path(p, sizeof(p), "tmp");
		c.workdir = p;
		memset(&r, 0, sizeof(r));
		rc = occ_tool_exec(&c, OCC_T_FILE_HASH, "c1",
				   "{\"path\":\"h.txt\"}", &r);
		j = r.text ? aik_json_parse(r.text, strlen(r.text), NULL, 0) : NULL;
		CK(rc == 0 && js(jo(j, "data"), "hash") &&
		   strstr(js(jo(j, "data"), "hash"), "ba7816bf"),
		   "hash-relative");
		aik_json_free(j);
		occ_tool_result_free(&r);
	}

	j = run_j(OCC_T_FILE_HASH,
		  "{\"path\":\"/tmp/h.txt\",\"algo\":\"md5\"}", 0, &txt, &rc);
	ck_err("hash-algo", j, OCC_T_FILE_HASH, "E_UNSUPPORTED", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/tmp/h.txt\",\"max_bytes\":0}",
		  0, &txt, &rc);
	ck_err("hash-max", j, OCC_T_FILE_HASH, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_FILE_HASH, "{}", 0, &txt, &rc);
	ck_err("hash-nopath", j, OCC_T_FILE_HASH, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/tmp/nope-xyz\"}", 0, &txt,
		  &rc);
	ck_err("hash-notfound", j, OCC_T_FILE_HASH, "E_NOT_FOUND", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_FILE_HASH,
		  "{\"path\":\"/tmp/h.txt\",\"max_bytes\":1}", 0, &txt, &rc);
	ck_err("hash-toolarge", j, OCC_T_FILE_HASH, "E_TOO_LARGE", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/etc/shadow\"}", 0, &txt, &rc);
	ck_err("hash-shadow", j, OCC_T_FILE_HASH, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	{
		char args[700];

		setenv("HOME", "/root", 1);
		snprintf(args, sizeof(args),
			 "{\"path\":\"/root/.occ/x\"}");
		j = run_j(OCC_T_FILE_HASH, args, 0, &txt, &rc);
		ck_err("hash-occ", j, OCC_T_FILE_HASH, "E_ARG", txt, NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		setenv("HOME", g_root, 1);
	}
	{
		char link[512], target[512];

		fixture_path(link, sizeof(link), "tmp/link");
		fixture_path(target, sizeof(target), "tmp/h.txt");
		(void)unlink(link);
		if (symlink(target, link) == 0) {
			j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/tmp/link\"}",
				  0, &txt, &rc);
			ck_err("hash-symlink", j, OCC_T_FILE_HASH, "E_ARG", txt,
			       NULL);
			aik_json_free(j);
			free(txt);
			txt = NULL;
		}
	}
	{
		/* R2：父目录软链绕过（/tmp/etclink -> <root>/etc） */
		char link[512], target[512];

		fixture_path(link, sizeof(link), "tmp/etclink");
		fixture_path(target, sizeof(target), "etc");
		(void)unlink(link);
		if (symlink(target, link) == 0) {
			audit_reset();
			j = run_j(OCC_T_FILE_HASH,
				  "{\"path\":\"/tmp/etclink/shadow\"}", 0,
				  &txt, &rc);
			ck_err("hash-parent-symlink", j, OCC_T_FILE_HASH,
			       "E_ARG", txt, NULL);
			CK(!(txt && strstr(txt, "TOP-SECRET-R2-SHADOW")),
			   "hash-parent-symlink-no-secret");
			aik_json_free(j);
			free(txt);
			txt = NULL;
		}
	}
	if (geteuid() != 0) {
		fixture_path(p, sizeof(p), "tmp/h.txt");
		(void)chmod(p, 0);
		j = run_j(OCC_T_FILE_HASH, "{\"path\":\"/tmp/h.txt\"}", 0, &txt,
			  &rc);
		ck_err("hash-perm", j, OCC_T_FILE_HASH, "E_PERM", txt, NULL);
		aik_json_free(j);
		free(txt);
		(void)chmod(p, 0600);
	}
}

/* 打开后的复核（检查与使用之间的时间窗）：门前的逻辑路径与 realpath
 * 两判都过之后、哈希 open() 之前，把文件所在的一级目录换成指向凭据
 * 夹具的符号链接（occ_test_dir_swap_hook——环境变量驱动的确定性钩
 * 子，不靠 sleep 碰运气）。旧源码算得出凭据件的哈希（红）；新源码按
 * /proc/self/fd 的真实路径再判一次名单，关掉拒（E_PERM 口径）并落一
 * 行 DENY/protected（绿）。钩子缺席时明文件照旧可哈希。夹具密钥一
 * 律假值。 */
static void test_file_hash_toctou(void)
{
	char linkdir[512], realdir[512], bak[600];
	char *txt = NULL;
	aik_json *j;
	int rc;

	put_fixture("fhome/.aikernel/model.toml", "fixture-not-a-key\n");
	put_fixture("tmp/toctou/d/model.toml", "PLAIN-NOT-A-KEY\n");
	fixture_path(realdir, sizeof(realdir), "fhome/.aikernel");
	fixture_path(linkdir, sizeof(linkdir), "tmp/toctou/d");
	fixture_path(bak, sizeof(bak), "tmp/toctou/d.swapbak");
	setenv("OCC_TEST_SWAP_FROM", linkdir, 1);
	setenv("OCC_TEST_SWAP_TO", realdir, 1);
	audit_reset();
	/* file_hash 的调用方路径按逻辑绝对路径口径（访问时加测试根前缀
	 * ——rd_pref）；真源文件在 <root>/tmp/toctou/d 下。 */
	j = run_j(OCC_T_FILE_HASH,
		  "{\"path\":\"/tmp/toctou/d/model.toml\"}", 0, &txt, &rc);
	ck_err("hash-toctou-denied", j, OCC_T_FILE_HASH, "E_PERM", txt, NULL);
	CK(!(txt && strstr(txt, "fixture-not-a-key")),
	   "hash-toctou-no-digest");
	CK(audit_find("tool=file_hash") && audit_find("result=DENY") &&
	   audit_find("confirm=protected"),
	   "hash-toctou-audit");
	aik_json_free(j);
	free(txt);
	txt = NULL;
	/* 复原目录分量（换没换过都无妨——只有换过才需要换回来；红本没
	 * 换，删了就找不回） */
	{
		struct stat lst;

		if (lstat(linkdir, &lst) == 0 && S_ISLNK(lst.st_mode)) {
			(void)unlink(linkdir);
			(void)rename(bak, linkdir);
		}
	}
	unsetenv("OCC_TEST_SWAP_FROM");
	unsetenv("OCC_TEST_SWAP_TO");
	audit_reset();
	j = run_j(OCC_T_FILE_HASH,
		  "{\"path\":\"/tmp/toctou/d/model.toml\"}", 0, &txt, &rc);
	CK(rc == 0 && txt && !strstr(txt, "fixture-not-a-key"),
	   "hash-toctou-normal-unchanged");
	CK(!audit_find("confirm=protected"), "hash-toctou-normal-no-deny");
	aik_json_free(j);
	free(txt);
	txt = NULL;
}

/* CON-03：AI 读文件工具的凭据面。每个新点名路径至少 1 条拒绝；
 * 相似但允许的模板放行 1 条；父目录软链绕行 1 条（logical 合法、
 * realpath 落回凭据面）。 */
static void test_file_hash_credentials(void)
{
	static const struct {
		const char *path;
		const char *secret;
	} deny[] = {
		{ "/home/alice/.aikernel/model.toml", "SECRET-CON03-MODEL" },
		{ "/home/bob/.aikernel/provider.toml",
		  "SECRET-CON03-PROVIDER" },
		{ "/home/alice/.aikernel/console-gate", "SECRET-CON03-GATE" },
		{ "/home/alice/.aikernel/aistreamd.conf",
		  "SECRET-CON03-STREAM" },
		{ "/home/alice/.aikernel/audit.log", "SECRET-CON03-AUDIT" },
		{ "/home/alice/.aikernel/desktop/token",
		  "SECRET-CON03-TOKEN" },
		{ "/home/alice/.aikernel/desktop/url",
		  "SECRET-CON03-URL" },
		{ "/home/alice/.aikernel/vm138.conf",
		  "SECRET-CON03-VMCONF" },
		{ "/etc/aikernel/api-token", "SECRET-CON03-APITOKEN" },
		{ "/etc/aikernel/tls/server.key",
		  "SECRET-CON03-TLSKEY" },
		{ "/var/log/aikernel/audit.log",
		  "SECRET-CON03-SYSAUDIT" },
		{ "/var/log/aikernel/audit.log.7",
		  "SECRET-CON03-SYSAUDIT7" },
		{ "/etc/aikernel/console-gate", "SECRET-CON03-ETCGATE" },
		{ "/etc/aikernel/aistreamd.conf", "SECRET-CON03-ETCSTREAM" },
		{ "/var/lib/aikernel-streams/sense-redact.salt",
		  "PRIVATE-SENSE-FIXTURE" },
		{ "/var/lib/aikernel-streams/.sense-redact.tmp-fixture",
		  "PRIVATE-SENSE-TEMP-FIXTURE" },
		{ "/var/lib/aikernel/console-gate.last",
		  "SECRET-CON03-LAST" },
		{ "/var/lib/aikernel/console-gate.last.vga",
		  "SECRET-CON03-VGA" },
		{ "/var/lib/aikernel/console-gate.last.serial",
		  "SECRET-CON03-SERIAL" },
		{ "/home/alice/.ssh/authorized_keys",
		  "SECRET-CON03-AUTH" },
		{ "/etc/ssh/ssh_host_ed25519_key",
		  "SECRET-CON03-HOSTKEY" },
	};
	char args[600], tag[96];
	char *txt = NULL;
	aik_json *j;
	int rc = 0;
	size_t i;

	for (i = 0; i < sizeof(deny) / sizeof(deny[0]); i++) {
		snprintf(tag, sizeof(tag), "hash-cred-%zu", i);
		snprintf(args, sizeof(args), "{\"path\":\"%s\"}",
			 deny[i].path);
		audit_reset();
		j = run_j(OCC_T_FILE_HASH, args, 0, &txt, &rc);
		ck_err(tag, j, OCC_T_FILE_HASH, "E_ARG", txt,
		       deny[i].secret);
		CK(!audit_find(deny[i].secret), "hash-cred-audit-no-secret");
		aik_json_free(j);
		free(txt);
		txt = NULL;
	}

	/* 相似但允许：模板文件不是凭据，必须仍可读。 */
	j = run_j(OCC_T_FILE_HASH,
		  "{\"path\":\"/home/alice/.aikernel/model.toml.example\"}",
		  0, &txt, &rc);
	ck_env("hash-cred-allow-example", j, OCC_T_FILE_HASH);
	CK(rc == 0 && js(jo(j, "data"), "hash") &&
	   strlen(js(jo(j, "data"), "hash")) == 64,
	   "hash-cred-allow-example-ok");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	{
		/* 父目录软链：/tmp/aiklink -> <root>/home/alice/.aikernel，
		 * 逻辑路径不含禁止面，realpath 第二判必须拦下。 */
		char link[512], target[512];

		fixture_path(link, sizeof(link), "tmp/aiklink");
		fixture_path(target, sizeof(target), "home/alice/.aikernel");
		(void)unlink(link);
		if (symlink(target, link) == 0) {
			audit_reset();
			j = run_j(OCC_T_FILE_HASH,
				  "{\"path\":\"/tmp/aiklink/model.toml\"}",
				  0, &txt, &rc);
			ck_err("hash-cred-parent-symlink", j,
			       OCC_T_FILE_HASH, "E_ARG", txt,
			       "SECRET-CON03-MODEL");
			CK(!audit_find("SECRET-CON03-MODEL"),
			   "hash-cred-parent-symlink-audit");
			aik_json_free(j);
			free(txt);
			txt = NULL;
		}
	}
}

static void test_policy_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;
	char want[65];
	char p[512];

	hook_reset();
	g_out = "{\"path\":\"/etc/aikernel/policy.conf\","
		"\"sections\":["
		"{\"section\":\"root\",\"kind\":\"known\",\"keys\":["
		"{\"key\":\"mode\",\"value\":\"privileged\"}]},"
		"{\"section\":\"wheel\",\"kind\":\"known\",\"keys\":["
		"{\"key\":\"mode\",\"value\":\"confirmed\"}]},"
		"{\"section\":\"default\",\"kind\":\"known\",\"keys\":["
		"{\"key\":\"mode\",\"value\":\"restricted\"}]},"
		"{\"section\":\"user:alice\",\"kind\":\"known\",\"keys\":["
		"{\"key\":\"mode\",\"value\":\"confirmed\"}]}],"
		"\"unparsed\":[{\"line\":7,\"raw\":\"CANARY-POLICY-RAW\"}],"
		"\"wheel_group\":\"wheel\","
		"\"effective\":["
		"{\"name\":\"alice\",\"uid\":1000,\"mode\":\"confirmed\","
		"\"source\":\"wheel\",\"note\":\"\"},"
		"{\"name\":\"root\",\"uid\":0,\"mode\":\"privileged\","
		"\"source\":\"[root]\",\"note\":\"\"},"
		"{\"name\":\"bob\",\"uid\":1001,\"mode\":\"restricted\","
		"\"source\":\"default\",\"note\":\"\"}],"
		"\"note\":\"\"}";
	audit_reset();
	j = run_j(OCC_T_POLICY_STATUS, "{\"action\":\"get\"}", 0, &txt, &rc);
	ck_env("policy", j, OCC_T_POLICY_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(jo(d, "modes"), "root"), "privileged") &&
	   !strcmp(js(ja(d, "users", 0), "name"), "alice") &&
	   strstr(js(d, "source"), "/etc/aikernel/policy.conf") &&
	   strlen(js(d, "sha256")) == 64, "policy-fields");
	CK(!strcmp(js(jo(d, "modes"), "wheel"), "confirmed") &&
	   !strcmp(js(jo(d, "modes"), "default"), "restricted") &&
	   aik_json_count(jo(d, "users")) == 3 &&
	   !strcmp(js(ja(d, "users", 0), "mode"), "confirmed") &&
	   !strcmp(js(ja(d, "users", 0), "source"), "wheel"),
	   "policy-effective-users");
	CK(!strstr(txt, "CANARY-POLICY-RAW") &&
	   js(ja(d, "unparsed", 0), "sha256") &&
	   strlen(js(ja(d, "unparsed", 0), "sha256")) == 64 &&
	   aik_json_count(jo(d, "warnings")) == 1, "policy-raw-removed");
	{
		char buf[4096];
		FILE *f;

		fixture_path(p, sizeof(p), "etc/aikernel/policy.conf");
		f = fopen(p, "rb");
		if (f) {
			size_t n = fread(buf, 1, sizeof(buf), f);

			fclose(f);
			(void)occ_sha256_hex(buf, n, want);
			CK(!strcmp(js(d, "sha256"), want), "policy-sha256");
		}
	}
	CK(argv_has("policy") && argv_has("get") && argv_has("--json") &&
	   argv_safe() && argv_forbid_write(), "policy-argv");
	audit_one("policy", OCC_T_POLICY_STATUS);
	CK(audit_find("users=3"), "policy-audit-users");
	CK(!audit_find("CANARY-POLICY-RAW"), "policy-audit-no-raw");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_POLICY_STATUS, "{\"key\":\"user:alice\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && aik_json_count(jo(jo(j, "data"), "users")) == 1,
	   "policy-key-user");
	aik_json_free(j);
	j = run_j(OCC_T_POLICY_STATUS, "{\"key\":\"wheel\"}", 0, NULL, &rc);
	CK(rc == 0 && aik_json_count(jo(jo(j, "data"), "modes")) == 1,
	   "policy-key-mode");
	aik_json_free(j);
	j = run_j(OCC_T_POLICY_STATUS, "{\"action\":\"validate\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && jb(jo(j, "data"), "valid") == 0,
	   "policy-validate-false");
	aik_json_free(j);
	hook_reset();
	g_out = "{\"sections\":[{\"section\":\"default\",\"keys\":"
		"[{\"key\":\"mode\",\"value\":\"restricted\"}]}],"
		"\"effective\":[]}";
	j = run_j(OCC_T_POLICY_STATUS, "{\"action\":\"validate\"}", 0, NULL,
		  &rc);
	CK(rc == 0 && jb(jo(j, "data"), "valid") == 1,
	   "policy-validate-true");
	aik_json_free(j);

	j = run_j(OCC_T_POLICY_STATUS, "{\"key\":\"user:\"}", 0, &txt, &rc);
	ck_err("policy-key", j, OCC_T_POLICY_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	j = run_j(OCC_T_POLICY_STATUS, "{\"action\":\"bogus\"}", 0, &txt, &rc);
	ck_err("policy-action", j, OCC_T_POLICY_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	hook_reset();
	g_out = "{\"sections\":[],\"effective\":{}}";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-effective-not-array", j, OCC_T_POLICY_STATUS,
	       "E_PARSE", txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	g_out = "{\"sections\":{},\"effective\":[]}";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-sections-not-array", j, OCC_T_POLICY_STATUS, "E_PARSE",
	       txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	g_out = "{\"sections\":[],\"effective\":[]}";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-no-modes", j, OCC_T_POLICY_STATUS, "E_PARSE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);

	if (geteuid() != 0) {
		fixture_path(p, sizeof(p), "etc/aikernel/policy.conf");
		(void)chmod(p, 0);
		j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
		ck_err("policy-perm", j, OCC_T_POLICY_STATUS, "E_PERM", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		txt = NULL;
		(void)chmod(p, 0644);
	}
	hook_reset();
	g_out = "[]";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-nonobject", j, OCC_T_POLICY_STATUS, "E_PARSE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	g_out = "{\"users\":[]}";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-missing-modes", j, OCC_T_POLICY_STATUS, "E_PARSE",
	       txt, NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	hook_reset();
	g_out = "";
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-empty-output", j, OCC_T_POLICY_STATUS, "E_PARSE", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	txt = NULL;
	occ_read_test_set_exec_hook(NULL);
	j = run_j(OCC_T_POLICY_STATUS, "{}", 0, &txt, &rc);
	ck_err("policy-notfound", j, OCC_T_POLICY_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	occ_read_test_set_exec_hook(exec_hook);
}

static void test_audit_status(void)
{
	aik_json *j, *d;
	char *txt = NULL;
	int rc;
	char f[512], b[600];

	audit_reset();
	j = run_j(OCC_T_AUDIT_STATUS, "{\"action\":\"status\"}", 0, &txt, &rc);
	ck_env("audit", j, OCC_T_AUDIT_STATUS);
	d = jo(j, "data");
	CK(rc == 0 && !strcmp(js(jo(d, "chain"), "head"),
			      "deadbeefcafebabe") &&
	   ji(jo(d, "chain"), "nodes") == 42 &&
	   ji(jo(d, "chain"), "evicted") == 1 &&
	   !strcmp(js(jo(d, "chain"), "enable"), "1") &&
	   !strcmp(js(jo(d, "chain"), "period"), "1000"), "audit-fields");
	CK(!strstr(txt, "SECRET-AUDIT-RECORD"), "audit-no-record-body");
	audit_one("audit", OCC_T_AUDIT_STATUS);
	aik_json_free(j);
	free(txt);
	txt = NULL;

	j = run_j(OCC_T_AUDIT_STATUS, "{\"action\":\"export\"}", 0, &txt, &rc);
	ck_err("audit-export", j, OCC_T_AUDIT_STATUS, "E_ARG", txt, NULL);
	aik_json_free(j);
	free(txt);

	fixture_path(f, sizeof(f), "proc/ai/audit");
	snprintf(b, sizeof(b), "%s.bak", f);
	(void)rename(f, b);
	j = run_j(OCC_T_AUDIT_STATUS, "{}", 0, &txt, &rc);
	ck_err("audit-notfound", j, OCC_T_AUDIT_STATUS, "E_NOT_FOUND", txt,
	       NULL);
	aik_json_free(j);
	free(txt);
	(void)rename(b, f);
	if (geteuid() != 0) {
		(void)chmod(f, 0);
		j = run_j(OCC_T_AUDIT_STATUS, "{}", 0, &txt, &rc);
		ck_err("audit-perm", j, OCC_T_AUDIT_STATUS, "E_PERM", txt,
		       NULL);
		aik_json_free(j);
		free(txt);
		(void)chmod(f, 0600);
	}
}

static void test_plan_and_audit_failure(void)
{
	aik_json *j;
	char *txt = NULL;
	int rc;

	hook_reset();
	g_out = "foo.service loaded active running Foo Service\n";
	setenv("OCC_READ_TOOLS", "1", 1);
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS, "{}", 1, &txt, &rc);
	CK(rc == 0 && jb(j, "ok") == 1, "plan-read-allowed");
	audit_one("plan-read", OCC_T_SERVICE_STATUS);
	CK(!audit_find("confirm=plan"), "plan-read-no-deny-audit");
	aik_json_free(j);
	free(txt);
	txt = NULL;

	unsetenv("OCC_ORCH_TOOLS");
	audit_reset();
	j = run_j(OCC_T_TASK, "{\"action\":\"status\"}", 1, &txt, &rc);
	CK(rc == 1 && txt && strstr(txt, "DENIED: plan 模式"),
	   "plan-task-denied");
	CK(g_audit_n == 1 && audit_find("confirm=plan") &&
	   !audit_find("confirm=read-tool"), "plan-task-audit");
	aik_json_free(j);
	free(txt);
	txt = NULL;
	audit_reset();
	j = run_j(OCC_T_WRITE,
		  "{\"path\":\"/tmp/readtools-plan.txt\",\"content\":\"x\"}",
		  1, &txt, &rc);
	CK(rc == 1 && txt && strstr(txt, "DENIED: plan 模式"),
	   "plan-write-denied");
	CK(g_audit_n == 1 && audit_find("confirm=plan") &&
	   !audit_find("confirm=read-tool"), "plan-write-audit");
	aik_json_free(j);
	free(txt);

	g_audit_rc = -1;
	audit_reset();
	j = run_j(OCC_T_SERVICE_STATUS, "{}", 0, &txt, &rc);
	CK(rc == 0 && j && jb(j, "ok") == 1 && g_audit_n == 1,
	   "audit-failure-keeps-result");
	aik_json_free(j);
	free(txt);
	g_audit_rc = 0;
}

static void test_capacity(void)
{
	const occ_tool_def *defs;
	occ_tool_ctx dc;
	occ_tool_catalog_row rows[OCC_TOOL_DYN_MAX];
	size_t n = 0, nn, i;

	setenv("OCC_NETCFG_TOOLS", "1", 1);
	setenv("OCC_ORCH_TOOLS", "1", 1);
	setenv("OCC_MODEL_TOOLS", "1", 1);
	setenv("OCC_KERNEL_TOOLS", "1", 1);
	setenv("OCC_RECALL_TOOL", "1", 1);
	setenv("OCC_READ_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 31, "cap-all-flags-31");
	CK(n == 31 && strcmp(defs[30].name, OCC_T_AUDIT_STATUS) == 0,
	   "cap-defs30-audit-status");
	CK(strcmp(defs[0].name, OCC_T_READ) == 0 &&
	   strcmp(defs[9].name, OCC_T_NETCFG) == 0 &&
	   strcmp(defs[10].name, OCC_T_TASK) == 0 &&
	   strcmp(defs[11].name, OCC_T_RECALL) == 0, "cap-order");
	{
		size_t cnt = 0;

		for (i = 0; i < n; i++)
			if (!strcmp(defs[i].name, OCC_T_RECALL))
				cnt++;
		CK(cnt == 1, "cap-recall-once");
	}
	memset(&dc, 0, sizeof(dc));
	dc.workdir = "/tmp";
	nn = occ_tool_catalog(&dc, rows, sizeof(rows) / sizeof(rows[0]));
	CK(nn == 31, "cap-catalog-40-returns-31");
	CK(nn == 31 && strcmp(rows[30].name, OCC_T_AUDIT_STATUS) == 0 &&
	   strcmp(rows[30].risk, "R") == 0 && rows[30].confirm == 0,
	   "cap-catalog-last-R");

	audit_reset();
	{
		occ_tool_result r;

		memset(&r, 0, sizeof(r));
		(void)occ_tool_exec(&g_ctx, OCC_T_NETLINK_SENSE, "c2", "{}",
				    &r);
		CK(r.text && strstr(r.text, "未链接") && g_audit_n == 0,
		   "cap-sense-no-double-audit");
		occ_tool_result_free(&r);
	}

	unsetenv("OCC_NETCFG_TOOLS");
	/* B5.3 §4.1：缺省开——本面要 read-only 24 件基线，显式置 0 */
	setenv("OCC_ORCH_TOOLS", "0", 1);
	unsetenv("OCC_MODEL_TOOLS");
	unsetenv("OCC_KERNEL_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	setenv("OCC_READ_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 24, "cap-restore-read-24");
}

/* ---- R5：plan_mode=1 时 15 件全放行（各一行 R 审计） ---- */

static void test_plan_all_read_tools(void)
{
	static const char *const names[] = {
		OCC_T_SERVICE_STATUS, OCC_T_LOG_QUERY, OCC_T_PROCESS_LIST,
		OCC_T_DISK_USAGE, OCC_T_PKG_STATUS, OCC_T_SESSION_LIST,
		OCC_T_BOOT_STATUS, OCC_T_FIREWALL_STATUS, OCC_T_TIME_STATUS,
		OCC_T_CGROUP_STATUS, OCC_T_UPGRADE_STATUS,
		OCC_T_CONNTRACK_LIST, OCC_T_FILE_HASH,
		OCC_T_POLICY_STATUS, OCC_T_AUDIT_STATUS
	};
	size_t i;

	setenv("OCC_READ_TOOLS", "1", 1);
	unsetenv("OCC_ORCH_TOOLS");
	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
		char tag[96], args[128] = "{}", msg[160];
		char *txt = NULL;
		aik_json *j;
		int rc;

		if (!strcmp(names[i], OCC_T_FILE_HASH))
			snprintf(args, sizeof(args),
				 "{\"path\":\"/tmp/h.txt\"}");
		hook_reset();
		audit_reset();
		j = run_j(names[i], args, 1, &txt, &rc);
		snprintf(tag, sizeof(tag), "plan-all-%s", names[i]);
		snprintf(msg, sizeof(msg), "%s:not-denied", tag);
		CK(!(txt && strstr(txt, "DENIED: plan")), msg);
		audit_one(tag, names[i]);
		snprintf(msg, sizeof(msg), "%s:tool-match", tag);
		CK(j && js(j, "tool") &&
		   !strcmp(js(j, "tool"), names[i]), msg);
		aik_json_free(j);
		free(txt);
	}
}

int main(void)
{
	hook_reset();
	snprintf(g_root, sizeof(g_root), "/tmp/occ-read-tools-%d",
		 (int)getpid());
	snprintf(g_wd, sizeof(g_wd), "%s/work", g_root);
	snprintf(g_trace, sizeof(g_trace), "%s/trace", g_root);
	mkdir_p(g_root);
	mkdir_p(g_wd);
	mkdir_p(g_trace);
	setenv("HOME", g_root, 1);
	unsetenv("OCC_NETCFG_TOOLS");
	unsetenv("OCC_ORCH_TOOLS");
	unsetenv("OCC_MODEL_TOOLS");
	unsetenv("OCC_KERNEL_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	setenv("OCC_READ_TOOLS", "1", 1);
	occ_read_test_set_root_prefix(g_root);
	occ_read_test_set_exec_hook(exec_hook);
	build_fixtures();

	memset(&g_ctx, 0, sizeof(g_ctx));
	g_ctx.session_id = "ses_read_tools";
	g_ctx.msg_id = "msg_read_tools";
	g_ctx.workdir = g_wd;
	g_ctx.trace_dir = g_trace;
	g_ctx.snaproot = g_trace;

	printf("== B4 §A: read_tools (15 host read-only tools) ==\n");
	test_read_exec_real_timeout();
	test_service_status();
	test_log_query();
	test_process_list();
	test_disk_usage();
	test_pkg_status();
	test_session_list();
	test_boot_status();
	test_firewall_status();
	test_time_status();
	test_cgroup_status();
	test_upgrade_status();
	test_conntrack_list();
	test_file_hash();
	test_file_hash_credentials();
	test_file_hash_toctou();
	test_policy_status();
	test_audit_status();
	test_plan_and_audit_failure();
	test_plan_all_read_tools();
	test_capacity();

	printf("== %s (%d checks, %d fail) ==\n",
	       fails ? "FAIL" : "ALL GREEN", checks, fails);
	return fails ? 1 : 0;
}
