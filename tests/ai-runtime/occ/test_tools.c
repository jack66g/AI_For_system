/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_tools.c - occ_tools 六件套单测（T9b1）
 *
 * 覆盖（任务书 5）：
 *   edit 边界 12 例（唯一/多处/replaceAll/未命中/空串/超长/二进制拒绝/
 *     同文件多 edit/replaceAll 未命中/越界目标/缺参数/等价替换）
 *   read 行窗（offset/limit/空/二进制/目录）
 *   glob 递归 + 隐藏文件；grep 中文 + glob 过滤 + 行号
 *   bash 沙箱契约：stub aik-sandbox（参数透传/退出码透传/超时组杀/
 *     旧版无 --rw-path=拒/二进制缺失=拒/沙箱 create 失败=拒——红线：
 *     一律拒绝文本，绝不裸跑）
 *   快照 stage/恢复（存在/ABSENT 墓碑/内容还原）
 *   trace JSONL 行形态；occ_tool_record 单事务落库 + pending 判定
 *
 * mock/ stub 仅本单测（生产路径走 /usr/local/bin/aik-sandbox 真件）。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>				/* open/O_NONBLOCK：FIFO 读者端 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pwd.h>				/* P-2：per-user 回退取名 */
#include <signal.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <dirent.h>
#include <sys/types.h>
#include <unistd.h>

#include <sqlite3.h>

#include "occ_core/occ_session.h"
#include "occ_tools/occ_tools.h"
#include "occ_tools/occ_tools_priv.h"	/* occ_obuf：沙箱执行面直调断言 */
#include "occ_utf8.h"		/* E10②：UTF-8 校验/净化共用件单测 */
#include "policy/ai_user_policy.h"	/* B5.3 §4.4：task 审计桩签名 */

static int n_fail;
static int n_ok;

/* ---- B5.3 §4.4：统一审计桩 ----
 * 强定义压过 tools.c 弱引用（本二进制不链 policy 对象）；截获
 * task/task-return 行供字段断言。返回 0=模拟写成功。 */
static char g_audit[48][800];
static int g_audit_n;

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
	return 0;
}

static int audit_find(const char *needle)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], needle))
			return 1;
	return 0;
}

/* 恰一行 DENY confirm=protected（且 tool= 名字相符）；其余行不计——
 * 读类工具被拒时 R 面自带一行 ERROR/read-tool（sec2 裁决第 3 项保持
 * 两行不并），打开后复核的拒绝格断言按 DENY 行数数。返回：1=恰一行；
 * 0=没有；-1=有但 tool 名不对；>1=多行。 */
static int audit_deny_protected_exact(const char *tool)
{
	char want[48];
	int i, n = 0;

	snprintf(want, sizeof(want), " tool=%s ", tool);
	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], "result=DENY") &&
		    strstr(g_audit[i], "confirm=protected")) {
			n++;
			if (!strstr(g_audit[i], want))
				return -1;
		}
	return n;
}

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("ok %s\n", name); } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static char tmpdir[256];

static void wfile_n(const char *rel, const void *content, size_t n)
{
	char p[512];
	FILE *f;

	snprintf(p, sizeof(p), "%s/%s", tmpdir, rel);
	f = fopen(p, "wb");
	if (f) {
		if (n)
			fwrite(content, 1, n, f);
		fclose(f);
	}
}

static void wfile(const char *rel, const char *content)
{
	wfile_n(rel, content, strlen(content));
}

/* 绝对路径版（夹具不在 tmpdir 直下时用；toctou 等段） */
static void wfile_abs(const char *abs, const char *content)
{
	FILE *f = fopen(abs, "wb");

	if (f) {
		fputs(content, f);
		fclose(f);
	}
}

/* 沙箱执行面直调（sandbox.c 定义；occ_tools.h 未声明——tools.c 以相
 * 同的本地声明使用）。 */
int occ_sandbox_bash(const occ_tool_ctx *ctx, const char *command,
		     const char *workdir, long long timeout_ms, void *obuf);

/* 时间窗测试钩子的强定义（压过 tools.c 的弱空实现；生产二进制不含
 * 这段，也不引用任何环境变量名）：OCC_TEST_SWAP_FROM/OCC_TEST_SWAP_
 * TO 都设、非空，且 path 落在 FROM 之下时，把 FROM 改名挪走、原位换
 * 成指向 TO 的符号链接——单测借此在「门前的判定之后、open() 之前」
 * 确定性地换掉路径上的一级目录。只做调用方本就能做的 rename+symlink，
 * 不提权、不绕过判定（打开后的 /proc/self/fd 复核照常把关）。
 * test_read_tools.c 另持一份同款强定义（各自程序里恰一个）。 */
void occ_test_dir_swap_hook(const char *path)
{
	const char *from = getenv("OCC_TEST_SWAP_FROM");
	const char *to = getenv("OCC_TEST_SWAP_TO");
	const char *at = getenv("OCC_TEST_SWAP_AT");
	static char last_at[16];
	static int cnt;
	char bak[4200];
	size_t fl;
	long atn = 0;

	if (!path || !from || !from[0] || !to || !to[0])
		return;
	/* OCC_TEST_SWAP_AT=N（可缺省）：只从本程序内第 N 次起才换——一条
	 * 调用链上有多个读点（edit 的读/写前快照/写回各有 open）时用它
	 * 选准接住哪一跳；换值即重计数。 */
	if (at && at[0]) {
		if (strcmp(at, last_at)) {
			snprintf(last_at, sizeof(last_at), "%s", at);
			cnt = 0;
		}
		atn = atol(at);
		if (atn > 0 && ++cnt < (int)atn)
			return;		/* 未到序号：这一跳不换 */
	}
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

static char *rfile(const char *rel)
{
	char p[512];
	FILE *f;
	long sz;
	char *b;

	snprintf(p, sizeof(p), "%s/%s", tmpdir, rel);
	f = fopen(p, "rb");
	if (!f)
		return NULL;
	fseek(f, 0, SEEK_END);
	sz = ftell(f);
	rewind(f);
	b = malloc((size_t)sz + 1);
	if (!b) {
		fclose(f);
		return NULL;
	}
	if (fread(b, 1, (size_t)sz, f) != (size_t)sz) {
		/* 空文件 */
	}
	fclose(f);
	b[sz] = '\0';
	return b;
}

/* ---- 工具执行便捷封装 ---- */

static occ_tool_result g_res;

static const char *exec_tool(const char *name, const char *args)
{
	occ_tool_ctx tc;

	memset(&tc, 0, sizeof(tc));
	tc.workdir = tmpdir;
	tc.snaproot = NULL;
	tc.trace_dir = NULL;
	tc.timeout_ms = 8000;		/* 单测快速收口 */
	occ_tool_result_free(&g_res);
	if (occ_tool_exec(&tc, name, "call_test", args, &g_res) < 0)
		return NULL;
	return g_res.text;
}

static int exec_rc(void)
{
	return g_res.rc;
}


/* 快照调用垫片：新源码的 occ_snapshot_stage 带 audit_tool 尾参（版本钉
 * OCC_SNAPSHOT_AUDIT_TOOL_ARG），旧源码没有——同一份测试文件在两边源
 * 码上都可编译、语义一致（NULL=不走打开后复核的直调格）。 */
static int snap_stage(const char *abs, char *buf, size_t buflen)
{
#ifdef OCC_SNAPSHOT_AUDIT_TOOL_ARG
	return occ_snapshot_stage(NULL, tmpdir, "ses_snap", "msg_snap", abs,
				  buf, buflen, NULL);
#else
	return occ_snapshot_stage(NULL, tmpdir, "ses_snap", "msg_snap", abs,
				  buf, buflen);
#endif
}

/* 绝对路径读全文（堆；调用方 free；读不到 NULL）——toctou 等段用 */
static char *rfile_abs(const char *abs)
{
	FILE *f = fopen(abs, "rb");
	long sz;
	char *b;

	if (!f)
		return NULL;
	if (fseek(f, 0, SEEK_END))
		sz = -1;
	else
		sz = ftell(f);
	if (sz >= 0)
		rewind(f);
	if (sz < 0) {
		fclose(f);
		return NULL;
	}
	b = malloc((size_t)sz + 1);
	if (!b) {
		fclose(f);
		return NULL;
	}
	sz = (long)fread(b, 1, (size_t)sz, f);
	fclose(f);
	b[sz] = '\0';
	return b;
}

/* 快照目录里有没有快照件（edit/write 拒绝格用：命中即快照不取——目
 * 录里不该出现新件；目录不存在也算没有） */
static int dir_has_snap_entry(const char *dir)
{
	DIR *d = opendir(dir);
	struct dirent *de;
	int n = 0;

	if (!d)
		return 0;
	while ((de = readdir(d)) != NULL)
		if (strcmp(de->d_name, ".") && strcmp(de->d_name, ".."))
			n++;
	closedir(d);
	return n > 0;
}

/* 快照目录里内容件的完整路径（0=找到，-1=没有）。目录里内容件与
 * .sha256 sidecar 同在，这里取内容件。 */
static int snap_entry_path(const char *dir, char *buf, size_t cap)
{
	DIR *d = opendir(dir);
	struct dirent *de;
	size_t l;

	if (!d)
		return -1;
	while ((de = readdir(d)) != NULL) {
		l = strlen(de->d_name);
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (l > 7 && !strcmp(de->d_name + l - 7, ".sha256"))
			continue;
		snprintf(buf, cap, "%s/%s", dir, de->d_name);
		closedir(d);
		return 0;
	}
	closedir(d);
	return -1;
}

/* 目录里有没有写回的临时残留件（写回落盘失败必须清掉临时件——回归
 * 钉子：漏清即红。临时名形如 .名.tmp-<pid>-<序号>）。 */
static int dir_has_tmp_leftover(const char *dir)
{
	DIR *d = opendir(dir);
	struct dirent *de;
	int hit = 0;

	if (!d)
		return 0;
	while ((de = readdir(d)) != NULL)
		if (de->d_name[0] == '.' && strstr(de->d_name, ".tmp-"))
			hit++;
	closedir(d);
	return hit;
}

/* 换过的目录分量复原（只有换过才需要换回来；edit/write 各格共用） */
static void tct_restore(const char *from)
{
	struct stat lst;
	char bak[760];

	if (lstat(from, &lst) == 0 && S_ISLNK(lst.st_mode)) {
		unlink(from);
		snprintf(bak, sizeof(bak), "%s.swapbak", from);
		rename(bak, from);
	}
}

/* 带会话身份的执行面（快照 stage 需要 session_id/msg_id 才会真的去读
 * 原文件；exec_tool 不带身份，快照在身份检查处就空转） */
static const char *exec_tool_snap(const char *name, const char *args,
				  const char *msg)
{
	occ_tool_ctx tc;

	memset(&tc, 0, sizeof(tc));
	tc.workdir = tmpdir;
	tc.session_id = "edittoctou-ses";
	tc.msg_id = msg;
	tc.snaproot = tmpdir;
	tc.timeout_ms = 8000;
	occ_tool_result_free(&g_res);
	if (occ_tool_exec(&tc, name, "call_test", args, &g_res) < 0)
		return NULL;
	return g_res.text;
}

/* ======== edit 与写前快照：读/写两头的打开后复核 ========
 * 门前的守卫判的是归一路径字串；判完到 open 之间一级目录被换成指向
 * 受保护树的链接时：读一头（替换定位）会把受保护件内容读进来，写回
 * 一头（O_TRUNC）会顺着链接把受保护件截断改写，写前快照还会把受保护
 * 件内容收进快照树。新码三个读点各按 /proc/self/fd 真实路径复核一次
 * 名单：读命中=拒绝不读；快照命中=快照不取、随后的写也不做（快照是
 * 为可撤回，取不到就不能写）；写回先不带 O_TRUNC 打开、复核过才截断
 * ——命中时一个字节都不写、原文件零触碰。读或写任何一头命中，这次
 * 编辑整体拒绝；命中一行 DENY/protected 审计（tool=edit/write）。钩
 * 子序号 OCC_TEST_SWAP_AT 选准接住哪一跳（edit 链：读=1、快照=2、写
 * 回=3；write 链：快照=1）。红本没有这些复核（写回连钩子缝都没有），
 * 断言恒红——红本 AT=2 格里写回顺着链接把受保护件截断改写、受保护
 * 内容进快照树，即写穿面实况。夹具密钥一律假值。 */
static void edit_writeback_cells(void)
{
	char ehome[300], edir[340], eprot[400], esnap1[600], esnap2[600];
	char jp[1200];
	char *s3;

	snprintf(ehome, sizeof(ehome), "%s/edittoctou-home", tmpdir);
	snprintf(edir, sizeof(edir), "%s/edittoctou", tmpdir);
	mkdir(ehome, 0700);
	snprintf(eprot, sizeof(eprot), "%s/.aikernel", ehome);
	mkdir(eprot, 0700);
	snprintf(eprot, sizeof(eprot), "%s/.aikernel/audit.log", ehome);
	wfile_abs(eprot, "fixture-not-a-key PROTECTED-EDIT-MARKER EDIT-TARGET\n");
	mkdir(edir, 0700);
	snprintf(eprot, sizeof(eprot), "%s/audit.log", edir);
	wfile_abs(eprot, "PLAIN-EDIT-MARKER EDIT-TARGET\n");
	/* 快照树断言按产品布局 <snaproot>/<session>/<msg>（exec_tool_snap
	 * 传的 snaproot=tmpdir，本段不含 snapshots/——那一段只在运行时
	 * 缺省根 ~/.occ/snapshots 里出现）；两格各查各的消息位。 */
	snprintf(esnap1, sizeof(esnap1),
		 "%s/edittoctou-ses/edittoctou-m1", tmpdir);
	snprintf(esnap2, sizeof(esnap2),
		 "%s/edittoctou-ses/edittoctou-m2", tmpdir);

	setenv("OCC_TEST_SWAP_FROM", edir, 1);
	snprintf(eprot, sizeof(eprot), "%s/.aikernel", ehome);
	setenv("OCC_TEST_SWAP_TO", eprot, 1);
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s/audit.log\","
		 "\"oldString\":\"EDIT-TARGET\","
		 "\"newString\":\"REPLACED\"}", edir);

	/* 1) 读一头命中（默认第 1 跳=替换定位的读）：拒绝，受保护件零触
	 *    碰、无快照。 */
	g_audit_n = 0;
	s3 = (char *)exec_tool_snap("edit", jp, "edittoctou-m1");
	OK(exec_rc() != 0, "edit-toctou-read-denied");
	OK(s3 && !strstr(s3, "PROTECTED-EDIT-MARKER"),
	   "edit-toctou-read-no-content");
	OK(audit_deny_protected_exact("edit") == 1, "edit-toctou-read-audit");
	snprintf(eprot, sizeof(eprot), "%s/.aikernel/audit.log", ehome);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PROTECTED-EDIT-MARKER") && !strstr(s3, "REPLACED"),
	   "edit-toctou-read-protected-untouched");
	free(s3);
	OK(dir_has_snap_entry(esnap1) == 0, "edit-toctou-read-no-snap");
	tct_restore(edir);

	/* 2) 写前快照命中（第 2 跳）：快照不取、写也不做。 */
	setenv("OCC_TEST_SWAP_AT", "2", 1);
	g_audit_n = 0;
	s3 = (char *)exec_tool_snap("edit", jp, "edittoctou-m2");
	OK(exec_rc() != 0 && s3 && strstr(s3, "写前快照被拒") != NULL,
	   "edit-toctou-snap-denied");
	OK(audit_deny_protected_exact("edit") == 1, "edit-toctou-snap-audit");
	snprintf(eprot, sizeof(eprot), "%s/.aikernel/audit.log", ehome);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PROTECTED-EDIT-MARKER") && !strstr(s3, "REPLACED"),
	   "edit-toctou-snap-protected-untouched");
	free(s3);
	OK(dir_has_snap_entry(esnap2) == 0, "edit-toctou-snap-no-snap");
	tct_restore(edir);
	snprintf(eprot, sizeof(eprot), "%s/audit.log", edir);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PLAIN-EDIT-MARKER") && !strstr(s3, "REPLACED"),
	   "edit-toctou-snap-target-untouched");
	free(s3);

	/* 3) 写回一头命中（第 3 跳）：读与快照拿的都是普通件，写回打开时
	 *    目录已指向受保护树——先不带 O_TRUNC 打开、复核命中即关掉：
	 *    一个字节都不写、受保护件零触碰（旧码这里会顺着链接把受保
	 *    护件截断）。 */
	setenv("OCC_TEST_SWAP_AT", "3", 1);
	g_audit_n = 0;
	s3 = (char *)exec_tool_snap("edit", jp, "edittoctou-m3");
	OK(exec_rc() != 0 && s3 && strstr(s3, "一个字节都不写") != NULL,
	   "edit-toctou-writeback-denied");
	OK(audit_deny_protected_exact("edit") == 1,
	   "edit-toctou-writeback-audit");
	snprintf(eprot, sizeof(eprot), "%s/.aikernel/audit.log", ehome);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PROTECTED-EDIT-MARKER") &&
	   !strstr(s3, "REPLACED") && !strstr(s3, "PLAIN-EDIT-MARKER"),
	   "edit-toctou-writeback-protected-untouched");
	free(s3);
	tct_restore(edir);
	unsetenv("OCC_TEST_SWAP_AT");

	/* 4) write 工具的写前快照命中（第 1 跳）：快照取不到就不写。 */
	snprintf(eprot, sizeof(eprot), "%s/audit.log", edir);
	wfile_abs(eprot, "PLAIN-W-MARKER\n");
	setenv("OCC_TEST_SWAP_AT", "1", 1);
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s/audit.log\","
		 "\"content\":\"NEW-W-CONTENT\"}", edir);
	s3 = (char *)exec_tool_snap("write", jp, "write-m1");
	OK(exec_rc() != 0 && s3 && strstr(s3, "写前快照被拒") != NULL,
	   "write-toctou-snap-denied");
	OK(audit_deny_protected_exact("write") == 1, "write-toctou-snap-audit");
	snprintf(eprot, sizeof(eprot), "%s/.aikernel/audit.log", ehome);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PROTECTED-EDIT-MARKER") &&
	   !strstr(s3, "NEW-W-CONTENT"),
	   "write-toctou-snap-protected-untouched");
	free(s3);
	tct_restore(edir);
	snprintf(eprot, sizeof(eprot), "%s/audit.log", edir);
	s3 = rfile_abs(eprot);
	OK(s3 && strstr(s3, "PLAIN-W-MARKER") && !strstr(s3, "NEW-W-CONTENT"),
	   "write-toctou-snap-target-untouched");
	free(s3);
	unsetenv("OCC_TEST_SWAP_AT");
	unsetenv("OCC_TEST_SWAP_FROM");
	unsetenv("OCC_TEST_SWAP_TO");
}

/* ======== write 工具写回的打开后复核 ========
 * write 链的时间窗跳：写前快照=第 1 跳（既有格），写回=第 2 跳。旧码
 * 写回 fopen "wb" 既没有复核也没有钩子缝：AT=2 时全程无换链、断言
 * 「写回被拒」恒红（快照打开与写回打开之间的换链竞争窗口没有复核拦
 * 着）；受保护件被写穿的实况由既有格 write-toctou-snap-*（AT=1，快
 * 照跳换链后写回顺链接落笔）在红本钉住。新码写回先不带 O_TRUNC 打
 * 开、按 /proc/self/fd 的真实路径复核，命中即拒。夹具密钥一律假值。
 * （config_write_network 写回的同一件事在 test_netcfg.c。） */
static void writeback_cells(void)
{
	char whome[300], wdir[340], wprot[400];
	char jp[1200];
	char *s3;

	snprintf(whome, sizeof(whome), "%s/wbtoctou-home", tmpdir);
	snprintf(wdir, sizeof(wdir), "%s/wbtoctou", tmpdir);
	mkdir(whome, 0700);
	snprintf(wprot, sizeof(wprot), "%s/.aikernel", whome);
	mkdir(wprot, 0700);
	snprintf(wprot, sizeof(wprot), "%s/.aikernel/audit.log", whome);
	wfile_abs(wprot, "fixture-not-a-key PROTECTED-WB-MARKER WB-TARGET\n");
	mkdir(wdir, 0700);
	snprintf(wprot, sizeof(wprot), "%s/audit.log", wdir);
	wfile_abs(wprot, "PLAIN-WB-MARKER\n");

	setenv("OCC_TEST_SWAP_FROM", wdir, 1);
	snprintf(wprot, sizeof(wprot), "%s/.aikernel", whome);
	setenv("OCC_TEST_SWAP_TO", wprot, 1);
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s/audit.log\",\"content\":\"NEW-WB-CONTENT\"}",
		 wdir);

	/* 写回一头命中（第 2 跳）：快照拿的是普通件，写回打开时目录已
	 * 指向受保护树——复核命中即拒：一个字节都不写、受保护件零触
	 * 碰、恰一行 DENY/protected 审计。 */
	setenv("OCC_TEST_SWAP_AT", "2", 1);
	g_audit_n = 0;
	s3 = (char *)exec_tool_snap("write", jp, "write-wb-m1");
	OK(exec_rc() != 0 && s3 && strstr(s3, "一个字节都不写") != NULL,
	   "write-toctou-writeback-denied");
	/* 返回值由 g_res 持有：不 free（下一次 exec 自动收） */
	OK(audit_deny_protected_exact("write") == 1,
	   "write-toctou-writeback-audit");
	snprintf(wprot, sizeof(wprot), "%s/.aikernel/audit.log", whome);
	s3 = rfile_abs(wprot);
	OK(s3 && strstr(s3, "PROTECTED-WB-MARKER") &&
	   !strstr(s3, "NEW-WB-CONTENT"),
	   "write-toctou-writeback-protected-untouched");
	free(s3);
	tct_restore(wdir);

	/* 不命中的正常路径（同一输入；AT=3 超出 write 链的跳数=钩子在
	 * 而不触发）：写回逐字节落盘、无 DENY 行。 */
	setenv("OCC_TEST_SWAP_AT", "3", 1);
	g_audit_n = 0;
	snprintf(wprot, sizeof(wprot), "%s/audit.log", wdir);
	wfile_abs(wprot, "PLAIN-WB-MARKER\n");
	s3 = (char *)exec_tool_snap("write", jp, "write-wb-m2");
	OK(exec_rc() == 0 && s3 && strstr(s3, "已写入") != NULL,
	   "write-toctou-writeback-plain-ok");
	s3 = rfile_abs(wprot);
	OK(s3 && !strcmp(s3, "NEW-WB-CONTENT"),
	   "write-toctou-writeback-plain-content");
	free(s3);
	OK(audit_deny_protected_exact("write") == 0,
	   "write-toctou-writeback-plain-no-deny");

	unsetenv("OCC_TEST_SWAP_AT");
	unsetenv("OCC_TEST_SWAP_FROM");
	unsetenv("OCC_TEST_SWAP_TO");
}

/* ======== 截断之后写失败的收场（RLIMIT_FSIZE 注入） ========
 * 注入办法：进程内 setrlimit(RLIMIT_FSIZE) + 忽略 SIGXFSZ——超限的
 * fwrite 返回短计数（errno=EFBIG），与磁盘满/配额的现实失败同形，不
 * 需要测试钩子也不需要链接期包装。夹具原文件与快照都小于限额，超限
 * 的只有替换/写入的新内容——失败的正是「截断之后写」那一跳。
 * 旧码：截断（ftruncate 或 fopen "wb"）成功后写失败，目标停在空/半
 * 截，只能靠写前快照手工撤回；新码：内容先落同目录临时件、rename 前
 * 目标零触碰——失败即清临时件，目标保持原内容，回话照实说失败。
 * 「目标=原内容或完整新内容，二者必居其一」由 target-state（失败注
 * 入下=原内容）与 fullwrite（限额内完整写=完整新内容）两格合钉。 */
static void writefail_cells(void)
{
	struct rlimit rl, saved_rl;
	char fdir[340], ftgt[400], fsnap[600], sp[1400], cmd[3000];
	char *s3, *big, *jp, *orig, *expected;
	size_t orig_len;

	snprintf(fdir, sizeof(fdir), "%s/fsize", tmpdir);
	mkdir(fdir, 0700);
	snprintf(ftgt, sizeof(ftgt), "%s/fsize.txt", fdir);
	/* 原文件 ≈17KB：读与快照都在限额内；SEED 是唯一命中位（逐格只
	 * 换这一处，避免 replaceAll 把每段都换成超限内容） */
	{
		FILE *f = fopen(ftgt, "wb");
		int i;

		if (f) {
			for (i = 0; i < 1024; i++)
				fputs("filler-line-AAAA\n", f);
			fputs("SEED\n", f);
			fclose(f);
		}
	}
	orig = rfile_abs(ftgt);
	orig_len = orig ? strlen(orig) : 0;
	big = malloc(300 * 1024 + 1);
	if (big) {
		memset(big, 'X', 300 * 1024);
		big[300 * 1024] = '\0';
	}
	OK(orig && big, "fsize-fixture-made");

	/* 注入：限额 192KB（> 原文件与快照，< 超限新内容） */
	OK(getrlimit(RLIMIT_FSIZE, &saved_rl) == 0, "fsize-rlimit-get");
	rl.rlim_cur = 192 * 1024;
	rl.rlim_max = saved_rl.rlim_max;
	signal(SIGXFSZ, SIG_IGN);
	OK(setrlimit(RLIMIT_FSIZE, &rl) == 0, "fsize-rlimit-set");

	/* ---- edit：ftruncate 之后短写 ---- */
	if (orig && big) {
		g_audit_n = 0;
		jp = malloc(310 * 1024);
		snprintf(jp, 310 * 1024,
			 "{\"path\":\"%s\",\"oldString\":\"SEED\","
			 "\"newString\":\"%s\"}", ftgt, big);
		s3 = (char *)exec_tool_snap("edit", jp, "fsize-m1");
		free(jp);
		OK(exec_rc() != 0 && s3 && strstr(s3, "失败") != NULL,
		   "edit-fsize-fail-honest");
		/* 快照在且是原内容（可撤回的地基在） */
		snprintf(fsnap, sizeof(fsnap),
			 "%s/edittoctou-ses/fsize-m1", tmpdir);
		OK(dir_has_snap_entry(fsnap) == 1, "edit-fsize-snap-exists");
		OK(snap_entry_path(fsnap, sp, sizeof(sp)) == 0,
		   "edit-fsize-snap-found");
		s3 = rfile_abs(sp);
		OK(s3 && !strcmp(s3, orig), "edit-fsize-snap-content");
		free(s3);
		/* 目标状态：失败注入下合法状态只有原内容（旧码停在空/半
		 * 截——红相）。 */
		s3 = rfile_abs(ftgt);
		OK(s3 && !strcmp(s3, orig), "edit-fsize-target-state");
		free(s3);
		OK(dir_has_tmp_leftover(fdir) == 0,
		   "edit-fsize-no-tmp-leftover");
		/* 撤回（拷回快照）能把原内容放回（两边同绿） */
		OK(snap_entry_path(fsnap, sp, sizeof(sp)) == 0,
		   "edit-fsize-undo-found");
		snprintf(cmd, sizeof(cmd), "cp '%s' '%s'", sp, ftgt);
		OK(system(cmd) == 0, "edit-fsize-undo-cp");
		s3 = rfile_abs(ftgt);
		OK(s3 && !strcmp(s3, orig), "edit-fsize-undo-restores");
		free(s3);

		/* 限额内的完整写（同一注入下）：目标=完整新内容。SEED（4
		 * 字节）换成 64KB 'Y'，其余原样——out ≈81KB < 限额。 */
		{
			char *mid = malloc(64 * 1024 + 1);

			g_audit_n = 0;
			if (mid) {
				memset(mid, 'Y', 64 * 1024);
				mid[64 * 1024] = '\0';
			}
			jp = malloc(80 * 1024);
			expected = malloc(orig_len + 64 * 1024 + 2);
			if (expected && orig) {
				memcpy(expected, orig, orig_len - 5);
				if (mid)
					memcpy(expected + orig_len - 5, mid,
					       64 * 1024);
				expected[orig_len - 5 + 64 * 1024] =
					orig[orig_len - 1];
				expected[orig_len - 5 + 64 * 1024 + 1] = '\0';
			}
			snprintf(jp, 80 * 1024,
				 "{\"path\":\"%s\",\"oldString\":\"SEED\","
				 "\"newString\":\"%s\"}", ftgt,
				 mid ? mid : "");
			s3 = (char *)exec_tool_snap("edit", jp, "fsize-m2");
			free(jp);
			OK(exec_rc() == 0, "edit-fsize-fullwrite-ok");
			s3 = rfile_abs(ftgt);
			OK(s3 && expected && !strcmp(s3, expected),
			   "edit-fsize-fullwrite-content");
			free(s3);
			free(expected);
			free(mid);
		}
	}

	/* ---- write：fopen "wb" 截断之后短写（旧码同语义的另一处） ---- */
	snprintf(ftgt, sizeof(ftgt), "%s/fsize-w.txt", fdir);
	{
		FILE *f = fopen(ftgt, "wb");
		int i;

		if (f) {
			for (i = 0; i < 1024; i++)
				fputs("filler-line-BBBB\n", f);
			fclose(f);
		}
	}
	free(orig);
	orig = rfile_abs(ftgt);
	orig_len = orig ? strlen(orig) : 0;
	if (orig && big) {
		g_audit_n = 0;
		jp = malloc(310 * 1024);
		snprintf(jp, 310 * 1024,
			 "{\"path\":\"%s\",\"content\":\"%s\"}", ftgt, big);
		s3 = (char *)exec_tool_snap("write", jp, "fsize-w1");
		free(jp);
		OK(exec_rc() != 0 && s3 && strstr(s3, "失败") != NULL,
		   "write-fsize-fail-honest");
		snprintf(fsnap, sizeof(fsnap),
			 "%s/edittoctou-ses/fsize-w1", tmpdir);
		OK(dir_has_snap_entry(fsnap) == 1, "write-fsize-snap-exists");
		OK(snap_entry_path(fsnap, sp, sizeof(sp)) == 0,
		   "write-fsize-snap-found");
		s3 = rfile_abs(sp);
		OK(s3 && !strcmp(s3, orig), "write-fsize-snap-content");
		free(s3);
		s3 = rfile_abs(ftgt);
		OK(s3 && !strcmp(s3, orig), "write-fsize-target-state");
		free(s3);
		OK(dir_has_tmp_leftover(fdir) == 0,
		   "write-fsize-no-tmp-leftover");
		OK(snap_entry_path(fsnap, sp, sizeof(sp)) == 0,
		   "write-fsize-undo-found");
		snprintf(cmd, sizeof(cmd), "cp '%s' '%s'", sp, ftgt);
		OK(system(cmd) == 0, "write-fsize-undo-cp");
		s3 = rfile_abs(ftgt);
		OK(s3 && !strcmp(s3, orig), "write-fsize-undo-restores");
		free(s3);
	}

	OK(setrlimit(RLIMIT_FSIZE, &saved_rl) == 0, "fsize-rlimit-restore");
	signal(SIGXFSZ, SIG_DFL);
	free(orig);
	free(big);
}

/* ======== 写回目标的类型与符号链接形态 ========
 * 1) FIFO：写回不能把节点悄悄换成普通文件——FIFO 保持 FIFO、回话拒
 *    绝「不是普通文件」、持着读端的读者收不到任何字节（不做类型检查
 *    的收口会把节点换成普通文件；更旧的直接写法把内容写进管道）。
 * 2) 套接字与目录：open 本就失败、两边源码都拒绝——回归钉。
 * 3) 符号链接：门前归一对已存在的路径 realpath 全解析（已存在的链接
 *    因此落点就是链接目标——回归钉）；悬空链接停在链接字面路径，写
 *    回把落点解析到链接指向的名字（相对链接相对链接所在目录、绝对
 *    链接直取），链接保留在原地、内容落到链接指向的名字、无 0 字节
 *    残留（不解析链接的收口会把链接本身换成普通文件并在链接指向的
 *    名字留下 0 字节残留）。 */
static void writeback_type_cells(void)
{
	char tdir[340], p[400], q[400];
	char jp[1200];
	char *s3;
	int rdfd = -1, wrfd = -1;

	snprintf(tdir, sizeof(tdir), "%s/wbtype", tmpdir);
	mkdir(tdir, 0700);

	/* ---- FIFO：类型检查 ---- */
	snprintf(p, sizeof(p), "%s/pipe.fifo", tdir);
	OK(mkfifo(p, 0600) == 0, "wb-fifo-made");
	/* 持住非阻塞读端：write 的写端 open 立即成功（不阻塞），跑完后
	 * 验证读者有没有收到字节。再持一个非阻塞写端：write 链里对 FIFO
	 * 的快照读 fopen("rb") 是不带 O_NONBLOCK 的读端打开——要等管道
	 * 上出现写端才返回，读端的存在解除不了这个等待；测试持着写端，
	 * 收口里的每一次打开都立即返回。 */
	rdfd = open(p, O_RDONLY | O_NONBLOCK);
	OK(rdfd >= 0, "wb-fifo-reader-open");
	wrfd = open(p, O_WRONLY | O_NONBLOCK);
	OK(wrfd >= 0, "wb-fifo-writer-open");
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-FIFO\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-fifo-m1");
	OK(exec_rc() != 0 && s3 && strstr(s3, "不是普通文件") != NULL,
	   "wb-fifo-denied");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISFIFO(lst.st_mode),
		   "wb-fifo-still-fifo");
	}
	{
		char rb[64];
		ssize_t got = read(rdfd, rb, sizeof(rb));

		/* 只读这一次：排干会把「收到过字节」的事实抹掉 */
		OK(got <= 0, "wb-fifo-reader-empty");
	}
	if (rdfd >= 0)
		close(rdfd);
	if (wrfd >= 0)
		close(wrfd);

	/* ---- 套接字：回归钉（两边源码都拒绝） ---- */
	snprintf(p, sizeof(p), "%s/sock.unix", tdir);
	{
		int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
		struct sockaddr_un sa;

		OK(sfd >= 0, "wb-socket-made");
		memset(&sa, 0, sizeof(sa));
		sa.sun_family = AF_UNIX;
		/* sun_path 上限 108：夹具名短，实际不会截断；wb-socket-still-
		 * socket 格若红即说明名字被截断了 */
		snprintf(sa.sun_path, sizeof(sa.sun_path), "%.100s", p);
		OK(bind(sfd, (struct sockaddr *)&sa, sizeof(sa)) == 0,
		   "wb-socket-bound");
		close(sfd);
	}
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-SOCKET\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-sock-m1");
	OK(exec_rc() != 0, "wb-socket-refused");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISSOCK(lst.st_mode),
		   "wb-socket-still-socket");
	}

	/* ---- 目录：回归钉（两边源码都拒绝） ---- */
	snprintf(p, sizeof(p), "%s/dir.d", tdir);
	OK(mkdir(p, 0700) == 0, "wb-dir-made");
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-DIR\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-dir-m1");
	OK(exec_rc() != 0, "wb-dir-refused");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISDIR(lst.st_mode),
		   "wb-dir-still-dir");
	}

	/* ---- 悬空链接，相对 target：链接保留、内容落到指向的名字 ---- */
	snprintf(p, sizeof(p), "%s/dang.lnk", tdir);
	snprintf(q, sizeof(q), "%s/dang-target.txt", tdir);
	unlink(q);
	OK(symlink("dang-target.txt", p) == 0, "wb-dang-link-made");
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-DANG\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-dang-m1");
	OK(exec_rc() == 0 && s3 && strstr(s3, "已写入") != NULL,
	   "wb-dang-written");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISLNK(lst.st_mode),
		   "wb-dang-link-kept");
	}
	s3 = rfile_abs(q);
	OK(s3 && !strcmp(s3, "NEW-DANG"), "wb-dang-content-landed");
	free(s3);

	/* ---- 悬空链接，绝对 target：同款 ---- */
	snprintf(p, sizeof(p), "%s/dangabs.lnk", tdir);
	snprintf(q, sizeof(q), "%s/dangabs-target.txt", tdir);
	unlink(q);
	OK(symlink(q, p) == 0, "wb-dangabs-link-made");
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-ABS-DANG\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-dangabs-m1");
	OK(exec_rc() == 0, "wb-dangabs-written");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISLNK(lst.st_mode),
		   "wb-dangabs-link-kept");
	}
	s3 = rfile_abs(q);
	OK(s3 && !strcmp(s3, "NEW-ABS-DANG"), "wb-dangabs-content-landed");
	free(s3);

	/* ---- 既有链接（回归钉，两边源码同绿）：门前已解析到目标 ---- */
	snprintf(p, sizeof(p), "%s/exist.lnk", tdir);
	snprintf(q, sizeof(q), "%s/exist-target.txt", tdir);
	wfile_abs(q, "ORIG-EXIST");
	OK(symlink(q, p) == 0, "wb-exist-link-made");
	g_audit_n = 0;
	snprintf(jp, sizeof(jp),
		 "{\"path\":\"%s\",\"content\":\"NEW-EXIST\"}", p);
	s3 = (char *)exec_tool_snap("write", jp, "wb-exist-m1");
	OK(exec_rc() == 0, "wb-exist-written");
	{
		struct stat lst;

		OK(lstat(p, &lst) == 0 && S_ISLNK(lst.st_mode),
		   "wb-exist-link-kept");
	}
	s3 = rfile_abs(q);
	OK(s3 && !strcmp(s3, "NEW-EXIST"), "wb-exist-content-updated");
	free(s3);
}

/* ---- 沙箱 stub ---- */

static void write_stub_ok(const char *path)
{
	char body[4096];
	FILE *f;

	/*
	 * 契约 stub（AIF-09 新协议）：usage 含 --rw-path 与 --status-fd；
	 * create/destroy=0；run 解析 --status-fd N，跑完命令后在 fd N 写一行
	 *   AIK-SANDBOX-STATUS v1 phase=child rc=<命令退出码>
	 * 并以同码退出（真件同款口径）。OCC_STUB_SLEEP 控制 run 阶段睡眠；
	 * OCC_STUB_PHASE/OCC_STUB_RC 伪造沙箱面相位；OCC_STUB_RAW[_RC] 原样
	 * 写坏状态（伪造/截断用例）。
	 */
	f = fopen(path, "wb");
	if (!f) {
		perror("stub");
		exit(2);
	}
	snprintf(body, sizeof(body),
 "#!/bin/bash\n"
 "# occ test stub for aik-sandbox (test only)\n"
 "if [ \"$1\" = \"--occ-probe\" ] || [ $# -eq 0 ]; then\n"
 "  echo 'usage: stub create|run|destroy [--rw-path P] [--status-fd N] [--userns] [--no-cgroup] -- cmd'\n"
 "  exit 1\n"
 "fi\n"
 "case \"$1\" in\n"
 "  create|destroy) exit 0 ;;\n"
 "  run)\n"
 "    shift\n"
 "    zone=$1; shift\n"
 "    rw=\"\"; sfd=\"\"; userns=0; nocg=0\n"
 "    while [ $# -gt 0 ]; do\n"
 "      case \"$1\" in\n"
 "        --rw-path) rw=$2; shift 2 ;;\n"
 "        --status-fd) sfd=$2; shift 2 ;;\n"
 "        --userns) userns=1; shift ;;\n"
 "        --no-cgroup) nocg=1; shift ;;\n"
 "        --) shift; break ;;\n"
 "        *) shift ;;\n"
 "      esac\n"
 "    done\n"
 "    echo \"stub-zone=$zone rw=$rw userns=$userns nocg=$nocg base=${AIKERNEL_SANDBOX_BASE:-none}\"\n"
 "    if [ -n \"$OCC_STUB_SLEEP\" ]; then sleep \"$OCC_STUB_SLEEP\"; fi\n"
 "    if [ -n \"$OCC_STUB_RAW\" ]; then\n"
 "      if [ -n \"$sfd\" ]; then printf '%%s' \"$OCC_STUB_RAW\" >&$sfd; fi\n"
 "      exit \"${OCC_STUB_RAW_RC:-0}\"\n"
 "    fi\n"
 "    if [ -n \"$OCC_STUB_PHASE\" ]; then\n"
 "      rc=${OCC_STUB_RC:-0}\n"
 "      if [ -n \"$sfd\" ]; then\n"
 "        printf 'AIK-SANDBOX-STATUS v1 phase=%%s rc=%%s\\n' "
 "\"$OCC_STUB_PHASE\" \"$rc\" >&$sfd\n"
 "      fi\n"
 "      exit \"$rc\"\n"
 "    fi\n"
 "    \"$@\"\n"
 "    rc=$?\n"
 "    if [ -n \"$sfd\" ]; then\n"
 "      printf 'AIK-SANDBOX-STATUS v1 phase=child rc=%%s\\n' \"$rc\" >&$sfd\n"
 "    fi\n"
 "    exit $rc\n"
 "    ;;\n"
 "  *) exit 1 ;;\n"
 "esac\n");
	fputs(body, f);
	fclose(f);
	chmod(path, 0755);
}

static void write_stub_legacy(const char *path)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror("stub-legacy");
		exit(2);
	}
	/* 旧包装器契约：usage 有 --rw-path、**没有** --status-fd；run 直接
	 * exec 命令、不写状态 → occ 必须标「来源未定」并原样保留输出。 */
	fputs("#!/bin/bash\n"
	      "# 旧版 stub：无状态通道（AIF-09 过渡兼容用例）\n"
	      "if [ \"$1\" = \"--occ-probe\" ] || [ $# -eq 0 ]; then\n"
	      "  echo 'usage: legacy create|run|destroy [--rw-path P] --userns -- cmd'\n"
	      "  exit 1\n"
	      "fi\n"
	      "case \"$1\" in\n"
	      "  create|destroy) exit 0 ;;\n"
	      "  run)\n"
	      "    shift; zone=$1; shift\n"
	      "    while [ $# -gt 0 ]; do\n"
	      "      case \"$1\" in\n"
	      "        --rw-path) shift 2 ;;\n"
	      "        --) shift; break ;;\n"
	      "        *) shift ;;\n"
	      "      esac\n"
	      "    done\n"
	      "    echo \"legacy-zone=$zone\"\n"
	      "    exec \"$@\"\n"
	      "    ;;\n"
	      "  *) exit 1 ;;\n"
	      "esac\n", f);
	fclose(f);
	chmod(path, 0755);
}

/*
 * 测试专用 sudo shim：真 sudo（1.9.x）执行命令前会关闭 >=3 的 fd，状态
 * 通道（fd 3）在非 root 测试机上就永远不可达。这里只做「去 -n 后直接
 * exec」，保住 fd 3，让协议路径在无 root 的 CI/开发机上也能被测到。
 * 生产路径不经过它（occ 生产调用真 sudo，非 root 走「来源未定」）。
 */
static void write_sudo_shim(const char *dir)
{
	char path[600];
	FILE *f;

	snprintf(path, sizeof(path), "%s/sudo", dir);
	f = fopen(path, "wb");
	if (!f) {
		perror("sudo-shim");
		exit(2);
	}
	fputs("#!/bin/sh\n"
	      "# test-only sudo shim (see test_tools.c)\n"
	      "[ \"$1\" = \"-n\" ] && shift\n"
      "if [ -n \"${OCC_SUDO_MARK:-}\" ]; then echo yes > \"$OCC_SUDO_MARK\"; fi\n"
	      "exec \"$@\"\n", f);
	fclose(f);
	chmod(path, 0755);
}

static void write_stub_old(const char *path)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror("stub-old");
		exit(2);
	}
	fputs("#!/bin/bash\n"
	      "# 旧版 stub：usage 无 --rw-path（探测应拒）\n"
	      "echo 'usage: old-stub create|run|destroy <name> -- cmd'\n"
	      "exit 1\n", f);
	fclose(f);
	chmod(path, 0755);
}

static void write_stub_fail_create(const char *path)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror("stub-fc");
		exit(2);
	}
	fputs("#!/bin/bash\n"
	      "# create 失败 stub：沙箱组装失败=拒（红线）\n"
	      "if [ \"$1\" = create ]; then\n"
	      "  echo 'stub: cgroup root 不可写' >&2\n"
	      "  exit 2\n"
	      "fi\n"
	      "echo 'usage: stub create|run|destroy --rw-path P --userns -- cmd'\n"
	      "exit 1\n", f);
	fclose(f);
	chmod(path, 0755);
}

/* 标记 stub：create/run/destroy 任一被调就在 OCC_SBX_MARK 落一个标记
 * 件（--occ-probe 只回 usage，不留标记——探测不算「拉起」）。run 按
 * 契约真跑命令。拒绝路径的「沙箱没有被拉起」断言用它。 */
static void write_stub_mark(const char *path)
{
	static const char body[] =
"#!/bin/bash\n"
"# occ test stub for aik-sandbox (test only)\n"
"if [ \"$1\" = \"--occ-probe\" ] || [ $# -eq 0 ]; then\n"
"  echo 'usage: stub create|run|destroy [--rw-path P] [--status-fd N] [--userns] [--no-cgroup] -- cmd'\n"
"  exit 1\n"
"fi\n"
"case \"$1\" in\n"
"  create|destroy) [ -n \"$OCC_SBX_MARK\" ] && touch \"$OCC_SBX_MARK\"\n"
"    exit 0 ;;\n"
"  run)\n"
"    shift; zone=$1; shift\n"
"    rw=\"\"; sfd=\"\"\n"
"    while [ $# -gt 0 ]; do\n"
"      case \"$1\" in\n"
"        --rw-path) rw=$2; shift 2 ;;\n"
"        --status-fd) sfd=$2; shift 2 ;;\n"
"        --userns) shift ;;\n"
"        --no-cgroup) shift ;;\n"
"        --) shift; break ;;\n"
"        *) shift ;;\n"
"      esac\n"
"    done\n"
"    [ -n \"$OCC_SBX_MARK\" ] && touch \"$OCC_SBX_MARK\"\n"
"    echo \"stub-zone=$zone rw=$rw\"\n"
"    \"$@\"\n"
"    rc=$?\n"
"    if [ -n \"$sfd\" ]; then\n"
"      printf 'AIK-SANDBOX-STATUS v1 phase=child rc=%s\\n' \"$rc\" >&$sfd\n"
"    fi\n"
"    exit $rc\n"
"    ;;\n"
"  *) exit 1 ;;\n"
"esac\n";
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror("stub-mark");
		exit(2);
	}
	fputs(body, f);
	fclose(f);
	chmod(path, 0755);
}

/* ---- DB helper（occ_tool_record/pending 用例） ---- */

static char *dbpath(void)
{
	static char path[300];

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	return path;
}

static int db_count(const char *sql, const char *bind)
{
	sqlite3 *h;
	sqlite3_stmt *st;
	int n = -1;

	if (sqlite3_open_v2(dbpath(), &h, SQLITE_OPEN_READONLY, NULL) !=
	    SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK) {
		if (bind)
			sqlite3_bind_text(st, 1, bind, -1, SQLITE_TRANSIENT);
		if (sqlite3_step(st) == SQLITE_ROW)
			n = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return n;
}

int main(void)
{
	char err[512] = "";
	char p[512];
	char *s;

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/occ_tools_t_%d", (int)getpid());
	mkdir(tmpdir, 0755);
	setenv("OCC_SNAPROOT", tmpdir, 0);	/* 不污染 HOME（可覆盖） */

	/* ======== 通用小件 ======== */
	OK(occ_path_is_under("/a/b/c", "/a/b"), "path-under-yes");
	OK(!occ_path_is_under("/a/bc", "/a/b"), "path-under-no");
	OK(occ_path_is_under("/a/b", "/a/b"), "path-under-eq");
	{
		char dst[32];

		/* 中文 3 字节/字：max=7 应回退到 2 字节边界（…等宽类推） */
		OK(occ_utf8_trunc("abc", 3, 7, dst, sizeof(dst)) == 3 &&
		   !strcmp(dst, "abc"), "utf8-ascii-keep");
		OK(occ_utf8_trunc("你好世界", 12, 7, dst, sizeof(dst)) == 6,
		   "utf8-cut-boundary");
	}
	{
		/* E10② 净化单测：坏字节串 → U+FFFD（最大子部口径）；
		 * 好 UTF-8（ASCII/中文/4 字节 emoji）逐字节零变化；
		 * valid 预检口径一致 */
		static const char bad[] = { 'a', (char)0xFF, 'b',
					    (char)0xC3, (char)0x28, 'c' };
		static const char trunc4[] = { (char)0xF0, (char)0x9F,
					       (char)0x98 };	/* 截断 4B */
		char out[64];
		size_t n;

		OK(occ_utf8_valid("abc你好\xF0\x9F\x98\x80", 3 + 6 + 4) == 1,
		   "utf8san-valid-good");
		OK(occ_utf8_valid(bad, sizeof(bad)) == 0,
		   "utf8san-valid-bad");
		n = occ_utf8_sanitize(bad, sizeof(bad), out, sizeof(out));
		/* a + FFFD(0xFF) + b + FFFD(0xC3 续位中断，0x28 独立
		 * 判读为合法 '(' 透传) + c */
		OK(n == 1 + 3 + 1 + 3 + 1 + 1 &&
		   !memcmp(out, "a\xEF\xBF\xBD""b\xEF\xBF\xBD(c", n),
		   "utf8san-bad-to-fffd");
		n = occ_utf8_sanitize("ok 你好 \xF0\x9F\x98\x80",
				      2 + 1 + 6 + 1 + 4, out, sizeof(out));
		OK(n == 2 + 1 + 6 + 1 + 4 &&
		   !memcmp(out, "ok 你好 \xF0\x9F\x98\x80", n),
		   "utf8san-good-unchanged");
		n = occ_utf8_sanitize(trunc4, sizeof(trunc4), out,
				      sizeof(out));
		OK(n == 3 && !memcmp(out, "\xEF\xBF\xBD", 3),
		   "utf8san-truncated-seq");
		n = occ_utf8_sanitize("a\xE4\xBD""x", 4, out, sizeof(out));
		/* 3B 序列续位中断于 'x'：最大子部 E4 BD → 一枚 FFFD，
		 * 'x' 透传 */
		OK(n == 1 + 3 + 1, "utf8san-partial-seq");
	}
	{
		char cwd[256];

		snprintf(cwd, sizeof(cwd), "%s", tmpdir);
		/* O-6 刀B：$HOME 子树放行三例（HOME=/root 桩——不缓存，
		 * 故可按例改桩；~/.occ 首步恒拒不豁免） */
		setenv("HOME", "/root", 1);
		OK(occ_write_target_ok("/root/f.txt", cwd),
		   "guard-home-ok");
		OK(occ_write_target_ok("/root/.occ/x", cwd) == 0,
		   "guard-home-occ-no");
		setenv("HOME", "", 1);		/* 空 HOME=安全跳过 */
		OK(occ_write_target_ok("/root/f.txt", cwd) == 0,
		   "guard-home-empty-no");
		unsetenv("HOME");			/* 还原，后续用例不依赖 */
		OK(occ_write_target_ok("/tmp/x", cwd), "guard-tmp-ok");
		OK(occ_write_target_ok("/etc/passwd", cwd) == 0,
		   "guard-etc-no");
		/* ---- sec1：~/.aikernel 整树硬拒（守卫首步的自含判定） ----
		 * 夹具都在 tmpdir 下；密钥一律假值。 */
		{
			char h[300], k[320], b[460], f[540];

			snprintf(h, sizeof(h), "%s/hk_home", tmpdir);
			snprintf(k, sizeof(k), "%s/.aikernel", h);
			snprintf(f, sizeof(f), "%s/audit.log", k);
			mkdir(h, 0700);
			mkdir(k, 0700);
			{
				FILE *fp = fopen(f, "wb");

				if (fp) {
					fputs("fixture-not-a-key", fp);
					fclose(fp);
				}
			}

			/* 1) /root/.aikernel 不看 HOME */
			setenv("HOME", "/root", 1);
			OK(occ_write_target_ok("/root/.aikernel/audit.log", cwd) == 0,
			   "guard-aik-root-file-no");
			OK(occ_write_target_ok("/root/.aikernel", cwd) == 0,
			   "guard-aik-root-tree-no");
			/* 目标不存在（本机 /root 下没有这些件）：按字面判，不放行 */
			OK(occ_write_target_ok("/root/.aikernel/new/deeper.txt",
					       cwd) == 0,
			   "guard-aik-root-new-no");
			OK(occ_write_target_ok("/root/no-such-dir/../.aikernel/x",
					       cwd) == 0,
			   "guard-aik-root-dotdot-in-no");
			OK(occ_write_target_ok("/root/.aikernel/../plain.txt",
					       cwd),
			   "guard-aik-root-dotdot-out-ok");
			/* 只认这一个名字：邻名照旧放行 */
			OK(occ_write_target_ok("/root/.aikernel2/x", cwd) &&
			   occ_write_target_ok("/root/.aikernel-old/x", cwd) &&
			   occ_write_target_ok("/root/.aik/x", cwd) &&
			   occ_write_target_ok("/root/.aikernelx/x", cwd) &&
			   occ_write_target_ok("/root/plain.txt", cwd),
			   "guard-aik-root-neighbors-ok");
			/* HOME 为空、非绝对或指向别处：守卫层面「硬拒」与「出域」
			 * 同为 0，分不出来——把工作目录放到 /root，出域那条路
			 * 就关上了：改前经工作目录子树放行，改后首步仍拒 */
			setenv("HOME", "", 1);
			OK(occ_write_target_ok("/root/.aikernel/audit.log",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.aikernel", "/root") == 0 &&
			   occ_write_target_ok("/root/no-such-dir/../.aikernel/x",
					       "/root") == 0,
			   "guard-aik-home-empty-root-no");
			OK(occ_write_target_ok("/root/.aikernel2/x", "/root") == 1 &&
			   occ_write_target_ok("/root/plain.txt", "/root") == 1,
			   "guard-aik-home-empty-neighbor-unchanged");
			setenv("HOME", "relative/home", 1);
			OK(occ_write_target_ok("/root/.aikernel/audit.log",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.aikernel/new.txt",
					       "/root") == 0,
			   "guard-aik-home-relative-root-no");
			snprintf(b, sizeof(b), "%s/hk_elsewhere", tmpdir);
			mkdir(b, 0700);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok("/root/.aikernel/audit.log",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.aikernel/desktop/token",
					       "/root") == 0,
			   "guard-aik-home-elsewhere-root-no");
			OK(occ_write_target_ok("/root/f.txt", "/root") == 1,
			   "guard-aik-home-elsewhere-root-plain-unchanged");

			/* 2) 夹具 HOME：已有的件、尚不存在的件、带 .. 的、邻名 */
			setenv("HOME", h, 1);
			OK(occ_write_target_ok(k, cwd) == 0, "guard-aik-tree-no");
			OK(occ_write_target_ok(f, cwd) == 0, "guard-aik-file-no");
			snprintf(b, sizeof(b), "%s/new.txt", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-new-file-no");
			snprintf(b, sizeof(b), "%s/a/b/c", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-new-nested-no");
			snprintf(b, sizeof(b), "%s/audit.log/", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-trailing-slash-no");
			snprintf(b, sizeof(b), "%s/./desktop/../audit.log", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-dot-slash-no");
			snprintf(b, sizeof(b), "%s/../hk_home/.aikernel/audit.log",
				 h);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-dotdot-in-no");
			snprintf(b, sizeof(b), "%s/no-such/../.aikernel/x", h);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-dotdot-newdir-no");
			snprintf(b, sizeof(b), "%s/.aikernel/../plain.txt", h);
			OK(occ_write_target_ok(b, cwd), "guard-aik-dotdot-out-ok");
			snprintf(b, sizeof(b), "%s/.aikernel/../../hk_home/plain.txt",
				 h);
			OK(occ_write_target_ok(b, cwd),
			   "guard-aik-dotdot-out2-ok");
			snprintf(b, sizeof(b), "%s/.aikernel/../.aikernel2/x", h);
			OK(occ_write_target_ok(b, cwd), "guard-aik-dotdot-neighbor-ok");
			OK(occ_write_target_ok("/tmp/x", cwd), "guard-aik-tmp-ok");
			OK(occ_write_target_ok("/var/ai/x", cwd), "guard-aik-varai-ok");
			OK(occ_write_target_ok(cwd, cwd), "guard-aik-cwd-ok");
			/* HOME 尾随斜杠、/./ 结尾 */
			snprintf(b, sizeof(b), "%s/", h);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-aik-home-slash-no");
			snprintf(b, sizeof(b), "%s/./", h);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-aik-home-dotslash-no");
			setenv("HOME", h, 1);

			/* 3) 符号链接：守卫拿到的正是 write_guard 手里的路径
			 * ——调用方没解析开的链接（目标不存在=悬空，或成环） */
			snprintf(b, sizeof(b), "%s/hk_dang", tmpdir);
			snprintf(f, sizeof(f), "%s/created-by-link.txt", k);
			OK(symlink(f, b) == 0, "guard-aik-link-made-1");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-aik-dangling-no");
			snprintf(f, sizeof(f), "%s/hk_dang_rel", tmpdir);
			OK(symlink("hk_home/.aikernel/created-rel.txt", f) == 0, "guard-aik-link-made-2");
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-aik-dangling-relative-no");
			snprintf(f, sizeof(f), "%s/hk_chain2", tmpdir);
			OK(symlink(k, f) == 0, "guard-aik-link-made-3");		/* 链到树本身（目标存在） */
			snprintf(b, sizeof(b), "%s/hk_chain1", tmpdir);
			OK(symlink("hk_chain2", b) == 0, "guard-aik-link-made-4");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-aik-link-chain-no");
			snprintf(f, sizeof(f), "%s/hk_linkdir", tmpdir);
			OK(symlink(k, f) == 0, "guard-aik-link-made-5");
			OK(occ_write_target_ok(f, cwd) == 0, "guard-aik-linkdir-no");
			snprintf(f, sizeof(f), "%s/hk_loop_b", tmpdir);
			snprintf(b, sizeof(b), "%s/hk_loop_a", tmpdir);
			OK(symlink("hk_loop_a", f) == 0, "guard-aik-link-made-6");
			OK(symlink("hk_loop_b", b) == 0, "guard-aik-link-made-7");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-aik-link-loop-no");
			/* 指向树外的悬空链接、相对链接：照旧放行 */
			snprintf(f, sizeof(f), "%s/hk_out", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/hk_dang_out", tmpdir);
			snprintf(f, sizeof(f), "%s/hk_out/new.txt", tmpdir);
			OK(symlink(f, b) == 0, "guard-aik-link-made-8");
			OK(occ_write_target_ok(b, cwd), "guard-aik-dangling-outside-ok");
			snprintf(f, sizeof(f), "%s/hk_nb", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/hk_rel_nb", tmpdir);
			OK(symlink("hk_nb", b) == 0, "guard-aik-link-made-9");
			OK(occ_write_target_ok(b, cwd), "guard-aik-relative-outside-ok");

			/* 4) HOME 自身是符号链接：规范后的目标也拒 */
			snprintf(b, sizeof(b), "%s/hk_real", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/.aikernel", b);
			mkdir(f, 0700);
			snprintf(f, sizeof(f), "%s/hk_link_home", tmpdir);
			OK(symlink("hk_real", f) == 0, "guard-aik-link-made-10");
			setenv("HOME", f, 1);
			snprintf(b, sizeof(b), "%s/hk_real/.aikernel/audit.log",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-home-link-canonical-no");
			snprintf(b, sizeof(b), "%s/hk_link_home/.aikernel/x", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-home-link-literal-no");
			snprintf(b, sizeof(b), "%s/hk_real/plain.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd), "guard-aik-home-link-plain-ok");

			/* 5) ~/.aikernel 自身是符号链接（指到别处）：链接目标
			 * 那棵树按规范路径拒 */
			snprintf(b, sizeof(b), "%s/hk_store", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/hk_home2", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/hk_home2/.aikernel", tmpdir);
			snprintf(f, sizeof(f), "%s/hk_store", tmpdir);
			OK(symlink(f, b) == 0, "guard-aik-link-made-11");
			snprintf(k, sizeof(k), "%s/hk_home2", tmpdir);
			setenv("HOME", k, 1);
			snprintf(b, sizeof(b), "%s/hk_store/audit.log", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-tree-link-canonical-no");
			snprintf(b, sizeof(b), "%s/hk_home2/.aikernel/new.txt",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-tree-link-literal-no");
			/* 6) ~/.aikernel 自身是悬空链接（指到尚不存在的位置）：
			 * 写进那个位置，经链接看就是写进了树里——同样拒 */
			snprintf(b, sizeof(b), "%s/hk_home3", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/hk_gone", tmpdir);
			snprintf(b, sizeof(b), "%s/hk_home3/.aikernel", tmpdir);
			OK(symlink(f, b) == 0, "guard-aik-link-made-12");
			snprintf(f, sizeof(f), "%s/hk_home3", tmpdir);
			setenv("HOME", f, 1);
			snprintf(b, sizeof(b), "%s/hk_gone/new.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-tree-dangling-link-target-no");
			snprintf(b, sizeof(b), "%s/hk_home3/.aikernel/new.txt",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-aik-tree-dangling-link-literal-no");
			/* 链接目标那棵树之外的件：夹具在 /tmp 下，照 /tmp 规则
			 * 放行（与 HOME 规则无关） */
			snprintf(b, sizeof(b), "%s/hk_store-other/file.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd),
			   "guard-aik-tree-link-unrelated-ok");

			unsetenv("HOME");
		}

		/* ---- sec2 1.1：~/.occ 同款判定（guard-aik 那组断言对
		 * ~/.occ 原样来一遍：悬空链接、链接成环、相对链接、
		 * ~/.occ 自身是链接、HOME 为空或指向别处；夹具都在
		 * tmpdir 下，内容一律假值） ---- */
		{
			char h[300], k[320], b[460], f[540];

			snprintf(h, sizeof(h), "%s/oc_home", tmpdir);
			snprintf(k, sizeof(k), "%s/.occ", h);
			snprintf(f, sizeof(f), "%s/db.sqlite", k);
			mkdir(h, 0700);
			mkdir(k, 0700);
			{
				FILE *fp = fopen(f, "wb");

				if (fp) {
					fputs("fixture-not-a-key", fp);
					fclose(fp);
				}
			}

			/* 1) /root/.occ 不看 HOME */
			setenv("HOME", "/root", 1);
			OK(occ_write_target_ok("/root/.occ/db.sqlite", cwd) == 0,
			   "guard-occ-root-file-no");
			OK(occ_write_target_ok("/root/.occ", cwd) == 0,
			   "guard-occ-root-tree-no");
			OK(occ_write_target_ok("/root/.occ/new/deeper.txt",
					       cwd) == 0,
			   "guard-occ-root-new-no");
			OK(occ_write_target_ok("/root/no-such-dir/../.occ/x",
					       cwd) == 0,
			   "guard-occ-root-dotdot-in-no");
			OK(occ_write_target_ok("/root/.occ/../plain.txt",
					       cwd),
			   "guard-occ-root-dotdot-out-ok");
			/* 只认这一个名字：邻名照旧放行 */
			OK(occ_write_target_ok("/root/.occ2/x", cwd) &&
			   occ_write_target_ok("/root/.occ-old/x", cwd) &&
			   occ_write_target_ok("/root/.oc/x", cwd) &&
			   occ_write_target_ok("/root/.occx/x", cwd) &&
			   occ_write_target_ok("/root/plain.txt", cwd),
			   "guard-occ-root-neighbors-ok");
			/* HOME 为空、非绝对或指向别处：守卫层面「硬拒」与
			 * 「出域」同为 0，工作目录放到 /root 才分得开 */
			setenv("HOME", "", 1);
			OK(occ_write_target_ok("/root/.occ/db.sqlite",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.occ", "/root") == 0 &&
			   occ_write_target_ok("/root/no-such-dir/../.occ/x",
					       "/root") == 0,
			   "guard-occ-home-empty-root-no");
			OK(occ_write_target_ok("/root/.occ2/x", "/root") == 1 &&
			   occ_write_target_ok("/root/plain.txt", "/root") == 1,
			   "guard-occ-home-empty-neighbor-unchanged");
			setenv("HOME", "relative/home", 1);
			OK(occ_write_target_ok("/root/.occ/db.sqlite",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.occ/new.txt",
					       "/root") == 0,
			   "guard-occ-home-relative-root-no");
			snprintf(b, sizeof(b), "%s/oc_elsewhere", tmpdir);
			mkdir(b, 0700);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok("/root/.occ/db.sqlite",
					       "/root") == 0 &&
			   occ_write_target_ok("/root/.occ/desktop/token",
					       "/root") == 0,
			   "guard-occ-home-elsewhere-root-no");
			OK(occ_write_target_ok("/root/f.txt", "/root") == 1,
			   "guard-occ-home-elsewhere-root-plain-unchanged");

			/* 2) HOME 不缓存：旧判定首用即定（本进程首例
			 * HOME=/root），换 HOME 后仍按旧值判——primed 一条
			 * 旧必红；reread 两条新都绿（旧代码恰因旧缓存碰巧
			 * 也绿，不是判定正确） */
			setenv("HOME", h, 1);
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-occ-home-primed-no");
			setenv("HOME", "/root", 1);
			OK(occ_write_target_ok("/root/.occ/db.sqlite", cwd) == 0,
			   "guard-occ-home-reread-no");

			/* 3) 夹具 HOME：已有的件、尚不存在的件、带 .. 的、邻名 */
			setenv("HOME", h, 1);
			OK(occ_write_target_ok(k, cwd) == 0, "guard-occ-tree-no");
			OK(occ_write_target_ok(f, cwd) == 0, "guard-occ-file-no");
			snprintf(b, sizeof(b), "%s/new.sqlite", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-new-file-no");
			snprintf(b, sizeof(b), "%s/a/b/c", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-new-nested-no");
			snprintf(b, sizeof(b), "%s/db.sqlite/", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-trailing-slash-no");
			snprintf(b, sizeof(b), "%s/./snapshots/../db.sqlite", k);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-dot-slash-no");
			snprintf(b, sizeof(b), "%s/../oc_home/.occ/db.sqlite",
				 h);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-dotdot-in-no");
			snprintf(b, sizeof(b), "%s/no-such/../.occ/x", h);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-dotdot-newdir-no");
			snprintf(b, sizeof(b), "%s/.occ/../plain.txt", h);
			OK(occ_write_target_ok(b, cwd), "guard-occ-dotdot-out-ok");
			snprintf(b, sizeof(b), "%s/.occ/../../oc_home/plain.txt",
				 h);
			OK(occ_write_target_ok(b, cwd),
			   "guard-occ-dotdot-out2-ok");
			snprintf(b, sizeof(b), "%s/.occ/../.occ2/x", h);
			OK(occ_write_target_ok(b, cwd),
			   "guard-occ-dotdot-neighbor-ok");
			OK(occ_write_target_ok("/tmp/x", cwd), "guard-occ-tmp-ok");
			OK(occ_write_target_ok("/var/ai/x", cwd),
			   "guard-occ-varai-ok");
			OK(occ_write_target_ok(cwd, cwd), "guard-occ-cwd-ok");
			/* HOME 尾随斜杠、/./ 结尾 */
			snprintf(b, sizeof(b), "%s/", h);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-occ-home-slash-no");
			snprintf(b, sizeof(b), "%s/./", h);
			setenv("HOME", b, 1);
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-occ-home-dotslash-no");
			setenv("HOME", h, 1);

			/* 4) 符号链接：守卫拿到的正是 write_guard 手里的路径
			 * ——调用方没解析开的链接（目标不存在=悬空，或成环）。
			 * 旧判定是纯字符串前缀比对：链接路径不在 <HOME>/.occ
			 * 字面之下，一律放行——本组旧必红。 */
			snprintf(b, sizeof(b), "%s/oc_dang", tmpdir);
			snprintf(f, sizeof(f), "%s/created-by-link.sqlite", k);
			OK(symlink(f, b) == 0, "guard-occ-link-made-1");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-occ-dangling-no");
			snprintf(f, sizeof(f), "%s/oc_dang_rel", tmpdir);
			OK(symlink("oc_home/.occ/created-rel.sqlite", f) == 0, "guard-occ-link-made-2");
			OK(occ_write_target_ok(f, cwd) == 0,
			   "guard-occ-dangling-relative-no");
			snprintf(f, sizeof(f), "%s/oc_chain2", tmpdir);
			OK(symlink(k, f) == 0, "guard-occ-link-made-3");
			snprintf(b, sizeof(b), "%s/oc_chain1", tmpdir);
			OK(symlink("oc_chain2", b) == 0, "guard-occ-link-made-4");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-occ-link-chain-no");
			snprintf(f, sizeof(f), "%s/oc_linkdir", tmpdir);
			OK(symlink(k, f) == 0, "guard-occ-link-made-5");
			OK(occ_write_target_ok(f, cwd) == 0, "guard-occ-linkdir-no");
			snprintf(f, sizeof(f), "%s/oc_loop_b", tmpdir);
			snprintf(b, sizeof(b), "%s/oc_loop_a", tmpdir);
			OK(symlink("oc_loop_a", f) == 0, "guard-occ-link-made-6");
			OK(symlink("oc_loop_b", b) == 0, "guard-occ-link-made-7");
			OK(occ_write_target_ok(b, cwd) == 0, "guard-occ-link-loop-no");
			/* 指向树外的悬空链接、相对链接：照旧放行 */
			snprintf(f, sizeof(f), "%s/oc_out", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/oc_dang_out", tmpdir);
			snprintf(f, sizeof(f), "%s/oc_out/new.txt", tmpdir);
			OK(symlink(f, b) == 0, "guard-occ-link-made-8");
			OK(occ_write_target_ok(b, cwd), "guard-occ-dangling-outside-ok");
			snprintf(f, sizeof(f), "%s/oc_nb", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/oc_rel_nb", tmpdir);
			OK(symlink("oc_nb", b) == 0, "guard-occ-link-made-9");
			OK(occ_write_target_ok(b, cwd), "guard-occ-relative-outside-ok");

			/* 5) HOME 自身是符号链接：规范后的目标也拒 */
			snprintf(b, sizeof(b), "%s/oc_real", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/.occ", b);
			mkdir(f, 0700);
			snprintf(f, sizeof(f), "%s/oc_link_home", tmpdir);
			OK(symlink("oc_real", f) == 0, "guard-occ-link-made-10");
			setenv("HOME", f, 1);
			snprintf(b, sizeof(b), "%s/oc_real/.occ/db.sqlite",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-home-link-canonical-no");
			snprintf(b, sizeof(b), "%s/oc_link_home/.occ/x", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-home-link-literal-no");
			snprintf(b, sizeof(b), "%s/oc_real/plain.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd), "guard-occ-home-link-plain-ok");

			/* 6) ~/.occ 自身是符号链接（指到别处）：链接目标那棵
			 * 树按规范路径拒 */
			snprintf(b, sizeof(b), "%s/oc_store", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/oc_home2", tmpdir);
			mkdir(f, 0700);
			snprintf(b, sizeof(b), "%s/oc_home2/.occ", tmpdir);
			snprintf(f, sizeof(f), "%s/oc_store", tmpdir);
			OK(symlink(f, b) == 0, "guard-occ-link-made-11");
			snprintf(k, sizeof(k), "%s/oc_home2", tmpdir);
			setenv("HOME", k, 1);
			snprintf(b, sizeof(b), "%s/oc_store/db.sqlite", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-tree-link-canonical-no");
			snprintf(b, sizeof(b), "%s/oc_home2/.occ/new.txt",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-tree-link-literal-no");
			/* 7) ~/.occ 自身是悬空链接（指到尚不存在的位置）：
			 * 写进那个位置，经链接看就是写进了树里——同样拒 */
			snprintf(b, sizeof(b), "%s/oc_home3", tmpdir);
			mkdir(b, 0700);
			snprintf(f, sizeof(f), "%s/oc_gone", tmpdir);
			snprintf(b, sizeof(b), "%s/oc_home3/.occ", tmpdir);
			OK(symlink(f, b) == 0, "guard-occ-link-made-12");
			snprintf(f, sizeof(f), "%s/oc_home3", tmpdir);
			setenv("HOME", f, 1);
			snprintf(b, sizeof(b), "%s/oc_gone/new.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-tree-dangling-link-target-no");
			snprintf(b, sizeof(b), "%s/oc_home3/.occ/new.txt",
				 tmpdir);
			OK(occ_write_target_ok(b, cwd) == 0,
			   "guard-occ-tree-dangling-link-literal-no");
			/* 链接目标那棵树之外的件：夹具在 /tmp 下，照 /tmp 规则
			 * 放行（与 HOME 规则无关） */
			snprintf(b, sizeof(b), "%s/oc_store-other/file.txt", tmpdir);
			OK(occ_write_target_ok(b, cwd),
			   "guard-occ-tree-link-unrelated-ok");

			unsetenv("HOME");
		}

		/* ---- sec2 1.3：三件默认只读工具的读拒绝面（名单与
		 * file_hash 共用；~/.occ 树用 1.1 的强判定）。夹具家目录
		 * rd_home；凭据内容一律假值。 ---- */
		{
			char h[300], k[320], b[460], f[540], args[600];
			char *saved = getenv("HOME") ?
				      strdup(getenv("HOME")) : NULL;
			const char *txt;
			int deny_rows, j;

			snprintf(h, sizeof(h), "%s/rd_home", tmpdir);
			snprintf(k, sizeof(k), "%s/.aikernel", h);
			mkdir(h, 0700);
			mkdir(k, 0700);
			snprintf(b, sizeof(b), "%s/desktop", k);
			mkdir(b, 0700);
			snprintf(b, sizeof(b), "%s/.occ", h);
			mkdir(b, 0700);
			snprintf(b, sizeof(b), "%s/.occ/snapshots", h);
			mkdir(b, 0700);
			wfile("rd_ok.txt", "read me marker\n");
			wfile("rd_home/note.txt", "needle here\n");
			wfile("rd_home/.aikernel/model.toml",
			      "api_key = fixture-not-a-key\n");
			wfile("rd_home/.aikernel/audit.log",
			      "audit fixture row\n");
			wfile("rd_home/.aikernel/desktop/token",
			      "fixture-not-a-token\n");
			wfile("rd_home/.aikernel/lang.conf", "zh\n");
			wfile("rd_home/.occ/snapshots/deep.txt",
			      "snapshot copy fixture\n");
#define RD_DENY(tool, path, tag) do { \
		g_audit_n = 0; \
		snprintf(args, sizeof(args), "{\"path\":\"%s\"}", path); \
		txt = exec_tool(tool, args); \
		deny_rows = 0; \
		for (j = 0; j < g_audit_n; j++) \
			if (strstr(g_audit[j], "result=DENY") && \
			    strstr(g_audit[j], "confirm=protected")) \
				deny_rows++; \
		OK(exec_rc() != 0 && txt && \
		   strstr(txt, "ERROR: DENIED: 路径命中只读拒绝面") && \
		   deny_rows == 1 && \
		   !strstr(txt, "fixture-not-a") && \
		   !strstr(txt, "snapshot copy"), \
		   tag); \
	} while (0)

			/* 1) 凭据/审计/席位类：一律拒，不回显内容，恰一行
			 * DENY/protected 审计（另有 R 面自带的 ERROR 行） */
			setenv("HOME", h, 1);
			snprintf(f, sizeof(f), "%s/.aikernel/model.toml", h);
			RD_DENY("read", f, "rd-face-read-model-toml");
			snprintf(f, sizeof(f), "%s/.aikernel/audit.log", h);
			RD_DENY("read", f, "rd-face-read-audit-log");
			snprintf(f, sizeof(f), "%s/.aikernel/desktop/token", h);
			RD_DENY("read", f, "rd-face-read-seat-token");
			/* 不存在的凭据路径：同一句拒绝——不断言存在与否 */
			snprintf(f, sizeof(f), "%s/.aikernel/vm138.conf", h);
			RD_DENY("read", f, "rd-face-read-vmconf-absent");
			/* ~/.occ 树（含写前快照）：拒 */
			snprintf(f, sizeof(f), "%s/.occ/snapshots/deep.txt", h);
			RD_DENY("read", f, "rd-face-read-snapshots");
			/* /root/.occ 不看 HOME（此刻 HOME 指向夹具） */
			RD_DENY("read", "/root/.occ/db.sqlite",
				"rd-face-read-rootocc");
			/* 名单既有项：系统口令 */
			RD_DENY("read", "/etc/shadow", "rd-face-read-shadow");
			/* 系统级凭据与正式审计账本（验收复核补充） */
			RD_DENY("read", "/etc/aikernel/api-token",
				"rd-face-read-api-token");
			RD_DENY("read", "/etc/aikernel/tls/server.key",
				"rd-face-read-tls-key");
			RD_DENY("read", "/var/log/aikernel/audit.log",
				"rd-face-read-sys-audit");
			RD_DENY("read", "/var/log/aikernel/audit.log.7",
				"rd-face-read-sys-audit-rotated");
			/* 绕过写法：符号链接别名、末分量悬空链接、含 ..
			 * 的缺级路径 */
			snprintf(b, sizeof(b), "%s/rd_link_toml", tmpdir);
			snprintf(f, sizeof(f), "%s/.aikernel/model.toml", h);
			OK(symlink(f, b) == 0, "rd-face-link-made-1");
			RD_DENY("read", b, "rd-face-read-link-alias");
			snprintf(b, sizeof(b), "%s/rd_dang", tmpdir);
			snprintf(f, sizeof(f),
				 "%s/.aikernel/provider.toml", h);
			OK(symlink(f, b) == 0, "rd-face-link-made-2");
			RD_DENY("read", b, "rd-face-read-dangling");
			snprintf(f, sizeof(f),
				 "%s/no-such/../.aikernel/model.toml", h);
			RD_DENY("read", f, "rd-face-read-dotdot");

			/* 2) 普通偏好与普通文件照旧可读；grep/glob 走查
			 * 行为只少不差 */
			snprintf(f, sizeof(f), "%s/.aikernel/lang.conf", h);
			g_audit_n = 0;
			snprintf(args, sizeof(args), "{\"path\":\"%s\"}", f);
			txt = exec_tool("read", args);
			OK(exec_rc() == 0 && txt && strstr(txt, "zh") &&
			   !audit_find("result=DENY"),
			   "rd-face-read-lang-conf-allowed");
			g_audit_n = 0;
			snprintf(args, sizeof(args),
				 "{\"path\":\"%s/rd_ok.txt\"}", tmpdir);
			txt = exec_tool("read", args);
			OK(exec_rc() == 0 && txt &&
			   strstr(txt, "read me marker"),
			   "rd-face-read-plain-allowed");
			snprintf(args, sizeof(args),
				 "{\"pattern\":\"fixture-not-a-key\","
				 "\"path\":\"%s\"}", h);
			txt = exec_tool("grep", args);
			OK(exec_rc() == 0 && txt &&
			   strstr(txt, "未匹配到") &&
			   !strstr(txt, "api_key") &&
			   !audit_find("result=DENY"),
			   "rd-face-grep-walk-skip");
			snprintf(args, sizeof(args),
				 "{\"pattern\":\"needle\",\"path\":\"%s\"}",
				 h);
			txt = exec_tool("grep", args);
			OK(exec_rc() == 0 && txt &&
			   strstr(txt, "note.txt") &&
			   strstr(txt, "needle here") &&
			   !strstr(txt, "model.toml"),
			   "rd-face-grep-allowed-hit");
			snprintf(f, sizeof(f), "%s/.aikernel/model.toml", h);
			snprintf(args, sizeof(args),
				 "{\"pattern\":\"api_key\",\"path\":\"%s\"}",
				 f);
			g_audit_n = 0;
			txt = exec_tool("grep", args);
			deny_rows = 0;
			for (j = 0; j < g_audit_n; j++)
				if (strstr(g_audit[j], "result=DENY") &&
				    strstr(g_audit[j], "confirm=protected"))
					deny_rows++;
			OK(exec_rc() != 0 && txt &&
			   strstr(txt, "ERROR: DENIED: 路径命中只读拒绝面") &&
			   !strstr(txt, "fixture-not-a-key") &&
			   deny_rows == 1,
			   "rd-face-grep-direct-denied");
			snprintf(args, sizeof(args),
				 "{\"pattern\":\".aikernel/*\",\"path\":\"%s\"}",
				 h);
			txt = exec_tool("glob", args);
			OK(exec_rc() == 0 && txt &&
			   strstr(txt, "lang.conf") &&
			   !strstr(txt, "model.toml") &&
			   !strstr(txt, "audit.log"),
			   "rd-face-glob-filters");
			snprintf(args, sizeof(args),
				 "{\"pattern\":\"*.txt\",\"path\":\"%s/.occ\"}",
				 h);
			g_audit_n = 0;
			txt = exec_tool("glob", args);
			OK(exec_rc() != 0 && txt &&
			   strstr(txt, "ERROR: DENIED: 路径命中只读拒绝面"),
			   "rd-face-glob-root-denied");
			OK(audit_find("result=DENY") &&
			   audit_find("confirm=protected"),
			   "rd-face-glob-root-audit");

			if (saved)
				setenv("HOME", saved, 1);
			else
				unsetenv("HOME");
			free(saved);
		}
#undef RD_DENY

		/* O-6 刀A：aik-sandbox bind 拒绝面判定（workdir 回退依据；
		 * 表与 user/ai-runtime/sandbox/aik-sandbox.c valid_bind_src 同源） */
		OK(occ_sandbox_cwd_denied("/root"), "sbdeny-root");
		OK(occ_sandbox_cwd_denied("/root/sub"), "sbdeny-root-sub");
		OK(occ_sandbox_cwd_denied("/etc"), "sbdeny-etc");
		OK(occ_sandbox_cwd_denied("/tmp") == 0, "sbdeny-tmp-ok");
		OK(occ_sandbox_cwd_denied("/var/ai/work") == 0,
		   "sbdeny-varaiwork-ok");
		OK(occ_sandbox_cwd_denied("/var/ai/sandbox-artifacts/x"),
		   "sbdeny-artifacts");
		OK(occ_sandbox_cwd_denied(NULL) == 0 &&
		   occ_sandbox_cwd_denied("rel") == 0 &&
		   occ_sandbox_cwd_denied("/") == 0,
		   "sbdeny-bad-input");
		/* P-2 Phase A（C 棒）：deny 扩 /home——家目录树不进沙箱视图
		 * （与 /root 同款前缀匹配；/homex 不命中=目录边界不破） */
		OK(occ_sandbox_cwd_denied("/home"), "sbdeny-home");
		OK(occ_sandbox_cwd_denied("/home/u"), "sbdeny-home-sub");
		OK(occ_sandbox_cwd_denied("/home/u/deep/x"),
		   "sbdeny-home-deep");
		OK(occ_sandbox_cwd_denied("/homex") == 0 &&
		   occ_sandbox_cwd_denied("/homeless") == 0,
		   "sbdeny-home-prefix-no");
	}

	/* ======== P-2 Phase A（C 棒）：per-user 回退工作区 ======== */
	{
		char ub[512], d[512];
		struct stat st;
		struct passwd *pw;
		uid_t ghost = 0;

		/* 纯函数（不碰文件系统）：root → -1（保持共享路径） */
		OK(occ_sandbox_user_workdir_for(0, ub, sizeof(ub)) == -1,
		   "uwd-root-shared");
		/* 无 passwd 条目 uid → 诚实回落共享（-1）；动态挑空缺 uid */
		for (uid_t u = 61000; u < 61100; u++) {
			if (!getpwuid((uid_t)u)) {
				ghost = u;
				break;
			}
		}
		OK(ghost && occ_sandbox_user_workdir_for(ghost, ub,
		       sizeof(ub)) == -1, "uwd-ghost-shared");
		/* 缓冲不足 → -1（不半途而废） */
		OK(occ_sandbox_user_workdir_for(getuid() ? getuid() : 1,
		       ub, 8) == -1, "uwd-buflen-small");
		/* 当前真实 uid（非 root 跑测试时必有 passwd 条目）→
		 * /var/ai/work/<name>；root 跑时 uid==0 恒 -1 已覆盖 */
		pw = getpwuid(getuid());
		if (getuid() != 0 && pw && pw->pw_name) {
			char exp[512];

			snprintf(exp, sizeof(exp), "/var/ai/work/%s",
				 pw->pw_name);
			OK(occ_sandbox_user_workdir_for(getuid(), ub,
			       sizeof(ub)) == 0 && !strcmp(ub, exp),
			   "uwd-self-path");
		}
		/* 懒建（/tmp 面）：建得成/0700/属主/幂等不重建 */
		snprintf(d, sizeof(d), "%s/uwd0", tmpdir);
		OK(occ_sandbox_ensure_user_workdir(d, getuid(),
		       getgid()) == 0, "uens-create");
		OK(stat(d, &st) == 0 && S_ISDIR(st.st_mode) &&
		   (st.st_mode & 0777) == 0700 && st.st_uid == getuid(),
		   "uens-mode-owner");
		OK(occ_sandbox_ensure_user_workdir(d, getuid(),
		       getgid()) == 0, "uens-idempotent");
		/* 同名非目录 → 失败（不重建不清空不误用） */
		wfile("uwd-non-dir", "x");
		snprintf(d, sizeof(d), "%s/uwd-non-dir", tmpdir);
		OK(occ_sandbox_ensure_user_workdir(d, getuid(),
		       getgid()) == -1, "uens-exist-nondir");
		/* root 组装者给他人建：mkdir+chown 归 uid:gid（0700） */
		if (geteuid() == 0) {
			snprintf(d, sizeof(d), "%s/uwd-ownee", tmpdir);
			OK(occ_sandbox_ensure_user_workdir(d, 61234,
			       61234) == 0 && stat(d, &st) == 0 &&
			   st.st_uid == 61234 && (st.st_mode & 0777) == 0700,
			   "uens-root-chown");
		}
	}

	/* ======== 工具定义（9 件=六件套+O-17 文件管理三件、名字/schema 非空） ======== */
	{
		size_t n = 0;
		const occ_tool_def *d;
		int schema_ok = 1;

		/* B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——本面要基础 9 件，显式关 */
		setenv("OCC_ORCH_TOOLS", "0", 1);
		d = occ_tool_defs(&n);
		OK(n == 9, "defs-nine");
		OK(!strcmp(d[0].name, "read") &&
		   !strcmp(d[1].name, "write") &&
		   !strcmp(d[2].name, "edit") &&
		   !strcmp(d[3].name, "glob") &&
		   !strcmp(d[4].name, "grep") &&
		   !strcmp(d[5].name, "bash") &&
		   !strcmp(d[6].name, "rm") &&
		   !strcmp(d[7].name, "mv") &&
		   !strcmp(d[8].name, "mkdir"), "defs-names");
		for (size_t i = 0; i < n; i++)
			if (!d[i].parameters ||
			    !strstr(d[i].parameters, "required") ||
			    !d[i].description)
				schema_ok = 0;
		OK(schema_ok, "defs-schema");
		/* O-17 前 rm 未知面曾是否定断言——三件入正典后翻正 */
		OK(occ_tool_is_known("edit") && occ_tool_is_known("rm") &&
		   occ_tool_is_known("mv") && occ_tool_is_known("mkdir"),
		   "defs-known");
		unsetenv("OCC_ORCH_TOOLS");	/* 复位缺省（开） */
	}

	/* ======== read：行窗 ======== */
	wfile("rd.txt", "L1\nL2\nL3\nL4\nL5\n");
	s = (char *)exec_tool("read",
	      "{\"path\":\"rd.txt\",\"offset\":2,\"limit\":2}");
	OK(exec_rc() == 0 && s && strstr(s, "L2") && strstr(s, "L3") &&
	   !strstr(s, "L1\n") && !strstr(s, "L4"), "read-window-2-2");
	s = (char *)exec_tool("read", "{\"path\":\"rd.txt\"}");
	OK(exec_rc() == 0 && s && strstr(s, "L1") && strstr(s, "L5"),
	   "read-all-default");
	s = (char *)exec_tool("read", "{\"path\":\"rd.txt\",\"offset\":99}");
	OK(exec_rc() == 0 && s && strstr(s, "超出范围"), "read-offset-past");
	wfile("empty.txt", "");
	s = (char *)exec_tool("read", "{\"path\":\"empty.txt\"}");
	OK(exec_rc() == 0 && s && strstr(s, "空文件"), "read-empty");
	wfile_n("bin.dat", "a\0b", 4);
	s = (char *)exec_tool("read", "{\"path\":\"bin.dat\"}");
	OK(exec_rc() != 0 && s && strstr(s, "二进制"), "read-binary-reject");
	s = (char *)exec_tool("read", "{\"path\":\"no_such_file.txt\"}");
	OK(exec_rc() != 0 && s && strstr(s, "ERROR"), "read-missing");
	s = (char *)exec_tool("read",
	      "{\"path\":\"/var/lib/aikernel-streams/sense-redact.salt\"}");
	OK(exec_rc() != 0 && s && strstr(s, strerror(EACCES)),
	   "read-private-stream-state");
	OK(!occ_private_stream_state_path("/var/lib/aikernel-streams-example/salt"),
	   "private-stream-state-prefix-boundary");
	s = (char *)exec_tool("read", "{}");
	OK(exec_rc() != 0 && s && strstr(s, "缺少参数"), "read-noargs");

	/* ======== edit：12 边界 ======== */
	wfile("ed.txt", "alpha beta gamma\n");
	/* 1 唯一命中 */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.txt\",\"oldString\":\"beta\","
	      "\"newString\":\"BETA\"}");
	OK(exec_rc() == 0, "edit1-unique-rc");
	s = rfile("ed.txt");
	OK(s && !strcmp(s, "alpha BETA gamma\n"), "edit1-unique-content");
	free(s);
	/* 2 多处不带 all → 错 */
	wfile("ed.txt", "x ay x ay x\n");
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.txt\",\"oldString\":\"ay\","
	      "\"newString\":\"z\"}");
	OK(exec_rc() != 0 && s && strstr(s, "2 处"), "edit2-multi-no-all");
	/* 3 多处带 all */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.txt\",\"oldString\":\"ay\","
	      "\"newString\":\"z\",\"replaceAll\":true}");
	OK(exec_rc() == 0, "edit3-replaceall-rc");
	s = rfile("ed.txt");
	OK(s && !strcmp(s, "x z x z x\n"), "edit3-replaceall-content");
	free(s);
	/* 4 未命中 → 错 */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.txt\",\"oldString\":\"NOTHERE\","
	      "\"newString\":\"y\"}");
	OK(exec_rc() != 0 && s && strstr(s, "未找到"), "edit4-not-found");
	/* 5 空串 oldString → 错 */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.txt\",\"oldString\":\"\","
	      "\"newString\":\"y\"}");
	OK(exec_rc() != 0 && s && strstr(s, "空串"), "edit5-empty-old");
	/* 6 超长 oldString（> 文件）→ 未命中错 */
	{
		char bigold[4097];
		char args[8192];

		memset(bigold, 'A', sizeof(bigold) - 1);
		bigold[sizeof(bigold) - 1] = '\0';
		snprintf(args, sizeof(args),
			 "{\"path\":\"ed.txt\",\"oldString\":\"%s\","
			 "\"newString\":\"y\"}", bigold);
		s = (char *)exec_tool("edit", args);
		OK(exec_rc() != 0 && s && strstr(s, "未找到"),
		   "edit6-toolong-old");
	}
	/* 7 二进制拒绝 */
	wfile_n("ed.bin", "a\0b\0c", 6);
	s = (char *)exec_tool("edit",
	      "{\"path\":\"ed.bin\",\"oldString\":\"a\","
	      "\"newString\":\"b\"}");
	OK(exec_rc() != 0 && s && strstr(s, "二进制"), "edit7-binary-reject");
	/* 8 同文件多 edit（两次连续，各自唯一命中） */
	wfile("multi.txt", "one two three\n");
	s = (char *)exec_tool("edit",
	      "{\"path\":\"multi.txt\",\"oldString\":\"one\","
	      "\"newString\":\"1\"}");
	OK(exec_rc() == 0, "edit8a-first");
	s = (char *)exec_tool("edit",
	      "{\"path\":\"multi.txt\",\"oldString\":\"three\","
	      "\"newString\":\"3\"}");
	OK(exec_rc() == 0, "edit8b-second");
	s = rfile("multi.txt");
	OK(s && !strcmp(s, "1 two 3\n"), "edit8-multi-content");
	free(s);
	/* 9 replaceAll 未命中 → 错 */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"multi.txt\",\"oldString\":\"zzz\","
	      "\"newString\":\"y\",\"replaceAll\":true}");
	OK(exec_rc() != 0 && strstr(s, "未找到"), "edit9-all-not-found");
	/* 10 越界目标（/etc）→ 守卫拒 */
	s = (char *)exec_tool("edit",
	      "{\"path\":\"/etc/hosts\",\"oldString\":\"a\","
	      "\"newString\":\"b\"}");
	OK(exec_rc() != 0 && s && strstr(s, "越界"), "edit10-out-of-guard");
	/* 11 缺参数 */
	s = (char *)exec_tool("edit", "{\"path\":\"multi.txt\"}");
	OK(exec_rc() != 0 && s && strstr(s, "缺少参数"), "edit11-noargs");
	/* 12 中文替换（UTF-8 多字节精确替换） */
	wfile("cn.txt", "你好，世界\n");
	s = (char *)exec_tool("edit",
	      "{\"path\":\"cn.txt\",\"oldString\":\"世界\","
	      "\"newString\":\"AIKernel\"}");
	OK(exec_rc() == 0, "edit12-cn-rc");
	s = rfile("cn.txt");
	OK(s && !strcmp(s, "你好，AIKernel\n"), "edit12-cn-content");
	free(s);

	/* ======== write：整文件 + 父目录建 ======== */
	s = (char *)exec_tool("write",
	      "{\"path\":\"sub/dir/new.txt\",\"content\":\"created\"}");
	OK(exec_rc() == 0, "write-parents-rc");
	s = rfile("sub/dir/new.txt");
	OK(s && !strcmp(s, "created"), "write-parents-content");
	free(s);
	s = (char *)exec_tool("write",
	      "{\"path\":\"/etc/no occ write\",\"content\":\"x\"}");
	OK(exec_rc() != 0 && s && strstr(s, "越界"), "write-guard");
	s = (char *)exec_tool("write", "{\"path\":\"x.txt\"}");
	OK(exec_rc() != 0 && strstr(s, "缺少参数"), "write-noargs");
	/* 覆写已有（快照见下节断言） */
	s = (char *)exec_tool("write",
	      "{\"path\":\"sub/dir/new.txt\",\"content\":\"v2\"}");
	OK(exec_rc() == 0, "write-overwrite");
	s = rfile("sub/dir/new.txt");
	OK(s && !strcmp(s, "v2"), "write-overwrite-content");
	free(s);

	/* ======== 快照 stage/恢复 ======== */
	{
		char snapbuf[512];
		struct stat st;

		wfile("snap.txt", "ORIGINAL");
		snprintf(p, sizeof(p), "%s/snap.txt", tmpdir);
		OK(snap_stage(p, snapbuf, sizeof(snapbuf)) == 0,
		   "snap-stage-rc");
		OK(!access(snapbuf, R_OK), "snap-stage-file");
		wfile("snap.txt", "MODIFIED");
		s = rfile("snap.txt");
		OK(s && !strcmp(s, "MODIFIED"), "snap-modified-applied");
		free(s);
		/* 恢复=拷回快照 */
		{
			char cmd[1100];

			snprintf(cmd, sizeof(cmd), "cp '%s' '%s'",
				 snapbuf, p);
			OK(system(cmd) == 0, "snap-restore-cp");
		}
		s = rfile("snap.txt");
		OK(s && !strcmp(s, "ORIGINAL"), "snap-restore-content");
		free(s);
		/* 新文件墓碑 */
		snprintf(p, sizeof(p), "%s/absent.txt", tmpdir);
		unlink(p);
		OK(snap_stage(p, snapbuf, sizeof(snapbuf)) == 0,
		   "snap-absent-rc");
		strcat(snapbuf, ".ABSENT");
		OK(!stat(snapbuf, &st), "snap-absent-marker");
	}

	/* ======== glob：递归/隐藏 ======== */
	{
		char sub2[512];
		char cmd[600];

		snprintf(sub2, sizeof(sub2), "%s/a/b", tmpdir);
		/* mkdir -p 语义（a 与 a/b 一次建） */
		snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", sub2);
		if (system(cmd)) {
			/* 失败不影响后续断言语义 */
		}
		wfile("a/top.c", "int a;");
		wfile("a/b/deep.c", "int b;");
		wfile("a/b/notes.txt", "n");
		wfile("a/.hidden.c", "int h;");
		s = (char *)exec_tool("glob", "{\"pattern\":\"**/*.c\"}");
		OK(exec_rc() == 0, "glob-rc");
		OK(s && strstr(s, "deep.c") && strstr(s, "top.c"),
		   "glob-recursive");
		OK(s && !strstr(s, "notes.txt"), "glob-txt-excluded");
		OK(s && !strstr(s, ".hidden.c"), "glob-hidden-excluded");
		s = (char *)exec_tool("glob", "{\"pattern\":\"**/.*.c\"}");
		OK(s && strstr(s, ".hidden.c"), "glob-hidden-explicit");
		/* LT-BUG-002：绝对模式 + 字面前缀锚定（修前绝对前导被当
		 * 相对组件在工作目录下永无匹配） */
		s = (char *)exec_tool("glob",
					      "{\"pattern\":\"/etc/host*\"}");
		OK(exec_rc() == 0, "glob-abs-rc");
		OK(s && strstr(s, "/etc/hostname"), "glob-abs-hit");
		/* LT-BUG-003：procfs 零尺寸虚拟文件流式读（修前报空文件；
		 * read/edit/grep/bash 出读共用路径） */
		s = (char *)exec_tool("read", "{\"path\":\"/proc/version\"}");
		OK(exec_rc() == 0, "read-proc-rc");
		OK(s && strstr(s, "Linux version"), "read-proc-content");
		s = (char *)exec_tool("grep", "{\"pattern\":\"Linux\",\"path\":\"/proc/version\"}");
		OK(exec_rc() == 0, "grep-proc-rc");
		OK(s && strstr(s, "Linux version"), "grep-proc-hit");
		s = (char *)exec_tool("glob", "{\"pattern\":\"a/*.c\"}");
		OK(s && strstr(s, "top.c") && !strstr(s, "deep.c"),
		   "glob-star-no-cross");
	}

	/* ======== grep：中文/行号/glob 过滤 ======== */
	wfile("g1.txt", "第一行 hello\n第二行 world\n第三行 hello again\n");
	wfile("g2.txt", "nothing here\n");
	s = (char *)exec_tool("grep", "{\"pattern\":\"第二行\"}");
	OK(exec_rc() == 0 && s && strstr(s, "g1.txt:2:") &&
	   strstr(s, "world"), "grep-cn-lineno");
	s = (char *)exec_tool("grep", "{\"pattern\":\"hello\"}");
	OK(exec_rc() == 0 && s && strstr(s, ":1:") && strstr(s, ":3:"),
	   "grep-multi-lines");
	s = (char *)exec_tool("grep",
			      "{\"pattern\":\"hello\",\"glob\":\"g2.txt\"}");
	OK(exec_rc() == 0 && s && strstr(s, "未匹配"), "grep-glob-filter");
	s = (char *)exec_tool("grep", "{}");
	OK(exec_rc() != 0 && strstr(s, "缺少参数"), "grep-noargs");

	/* ======== bash：沙箱契约 ======== */
	{
		char stub[512], stub_old[512], stub_fc[512], stub_legacy[512];
		char stubmk[512], sbxmark[600];
		char shim[520];
		char xdg[600], hdir[600], mark[600];
		char *saved_path, *saved_home, *saved_xdg;

		snprintf(stub, sizeof(stub), "%s/stub-sb.sh", tmpdir);
		snprintf(stub_old, sizeof(stub_old), "%s/stub-old.sh", tmpdir);
		snprintf(stub_fc, sizeof(stub_fc), "%s/stub-fc.sh", tmpdir);
		snprintf(stub_legacy, sizeof(stub_legacy), "%s/stub-legacy.sh",
			 tmpdir);
		snprintf(stubmk, sizeof(stubmk), "%s/stub-mark.sh", tmpdir);
		snprintf(sbxmark, sizeof(sbxmark), "%s/sbx-mark", tmpdir);
		snprintf(shim, sizeof(shim), "%s/shim", tmpdir);
		write_stub_ok(stub);
		write_stub_old(stub_old);
		write_stub_fail_create(stub_fc);
		write_stub_legacy(stub_legacy);
		write_stub_mark(stubmk);
		unlink(sbxmark);
		/* AIF-09：状态通道走 fd 3；真 sudo 会关掉它——测试用 shim
		 * 保住 fd（生产非 root 路径走「来源未定」，见 sandbox.c）。 */
		mkdir(shim, 0700);
		write_sudo_shim(shim);
		saved_path = strdup(getenv("PATH") ? getenv("PATH") : "");
		{
			char npath[3072];

			snprintf(npath, sizeof(npath), "%s:%s", shim,
				 saved_path ? saved_path : "");
			setenv("PATH", npath, 1);
		}
		/* CON-02(d)：非 root 私有基目录/工作区断言用确定性环境。
		 * XDG_RUNTIME_DIR 优先；HOME 用作 ~/.aikernel/work 回退。 */
		snprintf(xdg, sizeof(xdg), "%s/xdg", tmpdir);
		snprintf(hdir, sizeof(hdir), "%s/home", tmpdir);
		snprintf(mark, sizeof(mark), "%s/sudo-mark", tmpdir);
		mkdir(xdg, 0700);
		mkdir(hdir, 0700);
		unlink(mark);
		saved_home = strdup(getenv("HOME") ? getenv("HOME") : "");
		saved_xdg = strdup(getenv("XDG_RUNTIME_DIR") ?
				   getenv("XDG_RUNTIME_DIR") : "");
		setenv("XDG_RUNTIME_DIR", xdg, 1);
		setenv("HOME", hdir, 1);
		unsetenv("AIKERNEL_SANDBOX_BASE");
		setenv("OCC_SUDO_MARK", mark, 1);
		setenv("OCC_SANDBOX_BIN", stub, 1);
		occ_sandbox_probe_cache_reset();

		/* B1 正常执行：rw 挂载面 + 退出码透传 */
		s = (char *)exec_tool("bash",
		      "{\"command\":\"echo out-ok; exit 7\"}");
		OK(exec_rc() == 0 && s && strstr(s, "out-ok") &&
		   strstr(s, "[exit=7]") && strstr(s, "stub-zone=occ"),
		   "bash1-exec-exit-passthrough");
		OK(s && strstr(s, tmpdir), "bash1-rwpath-workdir");
		if (geteuid() != 0) {
			char expbase[700];

			snprintf(expbase, sizeof(expbase),
				 "base=%s/xdg/aik-sandbox", tmpdir);
			OK(s && strstr(s, "userns=1") && strstr(s, "nocg=1") &&
			   strstr(s, expbase), "bash1-nonroot-userns-argv");
			OK(access(mark, F_OK) != 0, "bash1-nonroot-no-sudo");
		} else {
			OK(s && strstr(s, "userns=0") && strstr(s, "nocg=0") &&
			   strstr(s, "base=none"), "bash1-root-argv-unchanged");
		}

		/* B1b CON-02(d)：共享回退路径 per-user 化接线。root：
		 * uid==0 不重定向，rw 精确=共享路径（兼容现役）。非 root：
		 * /var/ai/work 不可写 → /var/ai/work/<user>（可写才用）→
		 * 数据目录（XDG_DATA_HOME 或 ~/.local/share）下的
		 * aikernel/work（0700 懒建）；绝不 bind 共享根或整个家目
		 * 录；回退区绝不落在受保护树（~/.aikernel）里——旧落点
		 * $HOME/.aikernel/work 停用：不建、不搬、不删。 */
		{
			occ_tool_ctx tc;
			char rwexp[64];

			memset(&tc, 0, sizeof(tc));
			tc.workdir = "/var/ai/work";
			tc.timeout_ms = 30000;
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_tb",
				      "{\"command\":\"true\"}", &g_res);
			snprintf(rwexp, sizeof(rwexp), "rw=/var/ai/work\n");
			if (getuid() == 0) {
				OK(g_res.rc == 0 && g_res.text &&
				   strstr(g_res.text, rwexp),
				   "bash1b-root-shared-rw");
			} else {
				/* CON-02(d)：共享 /var/ai/work → 两级私有回退
				 * （/var/ai/work/<user> 可写则用它，否则数
				 * 据目录下的 aikernel/work 0700 懒建）；绝不
				 * 把共享根、整个家目录或受保护树 bind 进沙
				 * 箱。 */
				char wd[700], oldwd[700];
				struct stat wst;
				int home_ok = 0;
				int udir_ok = g_res.text &&
					      strstr(g_res.text,
						     "rw=/var/ai/work/");

				snprintf(wd, sizeof(wd),
					 "%s/home/.local/share/aikernel/work",
					 tmpdir);
				home_ok = g_res.text && strstr(g_res.text, wd);
				OK(g_res.rc == 0 && g_res.text &&
				   (home_ok || udir_ok),
				   "bash1b-nonroot-private-workdir");
				OK(!(g_res.text &&
				     strstr(g_res.text, "rw=/var/ai/work\n")),
				   "bash1b-nonroot-not-shared");
				/* 回退区不在受保护树：rw 路径不带 .aikernel/
				 * 分量；旧落点没有被建出来（不建不搬不删）。 */
				OK(g_res.text &&
				   !strstr(g_res.text, ".aikernel/"),
				   "bash1b-nonroot-workdir-not-protected");
				snprintf(oldwd, sizeof(oldwd),
					 "%s/home/.aikernel/work", tmpdir);
				OK(access(oldwd, F_OK) != 0,
				   "bash1b-nonroot-old-workdir-untouched");
				if (home_ok)
					OK(stat(wd, &wst) == 0 &&
					   S_ISDIR(wst.st_mode) &&
					   wst.st_uid == geteuid() &&
					   (wst.st_mode & 0777) == 0700,
					   "bash1b-nonroot-workdir-0700");
			}
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 对照：正常 workdir 不受 per-user 重定向影响 */
			memset(&tc, 0, sizeof(tc));
			tc.workdir = tmpdir;
			tc.timeout_ms = 30000;
			occ_tool_exec(&tc, "bash", "call_tc",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc == 0 && g_res.text &&
			   strstr(g_res.text, tmpdir),
			   "bash1b-normal-workdir-unaffected");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 回退落点的 XDG_DATA_HOME 口径（非 root）：设了落
			 * 它下面；相对路径按未设（缺省 ~/.local/share）；指
			 * 到不可写目录=诚实拒绝（不再退别处）；指进受保护
			 * 树=断言钉住，拒绝执行。 */
			if (geteuid() != 0) {
				char xdgdata[700], rodir[700], wd[700];
				char *saved_xdgdata =
					strdup(getenv("XDG_DATA_HOME") ?
					       getenv("XDG_DATA_HOME") : "");
				struct stat wst;

				snprintf(xdgdata, sizeof(xdgdata),
					 "%s/xdgdata", tmpdir);
				mkdir(xdgdata, 0700);
				setenv("XDG_DATA_HOME", xdgdata, 1);
				memset(&tc, 0, sizeof(tc));
				tc.workdir = "/var/ai/work";
				tc.timeout_ms = 30000;
				occ_tool_result_free(&g_res);
				occ_tool_exec(&tc, "bash", "call_td1",
					      "{\"command\":\"true\"}",
					      &g_res);
				snprintf(wd, sizeof(wd),
					 "%s/xdgdata/aikernel/work", tmpdir);
				OK(g_res.rc == 0 && g_res.text &&
				   strstr(g_res.text, wd) &&
				   stat(wd, &wst) == 0 &&
				   S_ISDIR(wst.st_mode) &&
				   (wst.st_mode & 0777) == 0700,
				   "bash1b-nonroot-workdir-xdgdata");
				occ_tool_result_free(&g_res);
				g_res.text = NULL;
				/* 相对路径的 XDG_DATA_HOME 按 spec 无效 →
				 * 缺省 ~/.local/share */
				setenv("XDG_DATA_HOME", "relative/data", 1);
				occ_tool_exec(&tc, "bash", "call_td2",
					      "{\"command\":\"true\"}",
					      &g_res);
				snprintf(wd, sizeof(wd),
					 "%s/home/.local/share/aikernel/work",
					 tmpdir);
				OK(g_res.rc == 0 && g_res.text &&
				   strstr(g_res.text, wd) &&
				   !strstr(g_res.text, "relative/data"),
				   "bash1b-nonroot-workdir-xdg-relative-ignored");
				occ_tool_result_free(&g_res);
				g_res.text = NULL;
				/* 不可写的数据目录=诚实拒绝（不降级、不再退
				 * 别处、沙箱不拉起——标记桩断言）。 */
				snprintf(rodir, sizeof(rodir), "%s/ro-data",
					 tmpdir);
				mkdir(rodir, 0700);
				chmod(rodir, 0555);
				setenv("XDG_DATA_HOME", rodir, 1);
				setenv("OCC_SANDBOX_BIN", stubmk, 1);
				setenv("OCC_SBX_MARK", sbxmark, 1);
				occ_sandbox_probe_cache_reset();
				unlink(sbxmark);
				occ_tool_exec(&tc, "bash", "call_td3",
					      "{\"command\":\"true\"}",
					      &g_res);
				OK(g_res.rc != 0 && g_res.text &&
				   strstr(g_res.text, "工作区不可用"),
				   "bash1b-nonroot-workdir-xdg-unwritable-refused");
				OK(access(sbxmark, F_OK) != 0,
				   "bash1b-nonroot-workdir-xdg-unwritable-no-sandbox");
				occ_tool_result_free(&g_res);
				g_res.text = NULL;
				/* XDG_DATA_HOME 指进受保护树：断言钉住——
				 * 回退区算出来落树里即拒绝（fail-closed），
				 * 绝不把受保护树当工作区挂进沙箱。 */
				snprintf(wd, sizeof(wd),
					 "%s/home/.aikernel", tmpdir);
				setenv("XDG_DATA_HOME", wd, 1);
				unlink(sbxmark);
				occ_tool_exec(&tc, "bash", "call_td4",
					      "{\"command\":\"true\"}",
					      &g_res);
				OK(g_res.rc != 0,
				   "bash1b-nonroot-workdir-xdg-protected-refused");
				OK(access(sbxmark, F_OK) != 0,
				   "bash1b-nonroot-workdir-xdg-protected-no-sandbox");
				occ_tool_result_free(&g_res);
				g_res.text = NULL;
				/* 恢复契约 stub（后续 bash 用例用） */
				setenv("OCC_SANDBOX_BIN", stub, 1);
				unsetenv("OCC_SBX_MARK");
				occ_sandbox_probe_cache_reset();
				chmod(rodir, 0700);
				if (saved_xdgdata[0])
					setenv("XDG_DATA_HOME", saved_xdgdata,
					       1);
				else
					unsetenv("XDG_DATA_HOME");
				free(saved_xdgdata);
			}
		}

		/* 回退区落点的链接分量错配（非 root）：字面拼出来的回退路
		 * 径先归一再判、建完再取真实路径再判一次。两类错配各一格：
		 * <base>/aikernel 预置为指向夹具 ~/.aikernel 的链接；
		 * XDG_DATA_HOME 本身是这种链接——命中即拒：不建、不挂、沙
		 * 箱不拉起、夹具树零变化。对照：指向普通目录的链接=放行，
		 * 返回的是归一后的真实路径。改前红：旧码按字面判，顺着链接
		 * 在夹具树里建出目录并把它挂进沙箱。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			char xl[700], xreal[700], xlink[700], pk[760];
			char *saved_xdgdata2 =
				strdup(getenv("XDG_DATA_HOME") ?
				       getenv("XDG_DATA_HOME") : "");

			snprintf(xreal, sizeof(xreal), "%s/spw-real", tmpdir);
			snprintf(xl, sizeof(xl), "%s/spw-data", tmpdir);
			snprintf(xlink, sizeof(xlink), "%s/spw-link", tmpdir);
			mkdir(xreal, 0700);
			mkdir(xl, 0700);
			memset(&tc, 0, sizeof(tc));
			tc.workdir = "/var/ai/work";
			tc.timeout_ms = 30000;
			/* 标记桩：拒绝格断言「沙箱没有被拉起」 */
			setenv("OCC_SANDBOX_BIN", stubmk, 1);
			setenv("OCC_SBX_MARK", sbxmark, 1);
			occ_sandbox_probe_cache_reset();

			/* 格1：<base>/aikernel → 夹具 ~/.aikernel */
			snprintf(pk, sizeof(pk), "%s/home/.aikernel", tmpdir);
			{
				char lk[760];

				snprintf(lk, sizeof(lk), "%s/aikernel", xl);
				(void)unlink(lk);
				OK(symlink(pk, lk) == 0, "spw-link1-made");
			}
			setenv("XDG_DATA_HOME", xl, 1);
			unlink(sbxmark);
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_spw1",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc != 0,
			   "bash1b-nonroot-workdir-linkbase-refused");
			snprintf(pk, sizeof(pk),
				 "%s/home/.aikernel/work", tmpdir);
			OK(access(pk, F_OK) != 0,
			   "bash1b-nonroot-workdir-linkbase-tree-untouched");
			OK(access(sbxmark, F_OK) != 0,
			   "bash1b-nonroot-workdir-linkbase-no-sandbox");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			(void)rmdir(pk);	/* 红本若建出（空目录），清掉再跑下一格 */

			/* 格2：XDG_DATA_HOME 本身 → 夹具 ~/.aikernel */
			snprintf(pk, sizeof(pk), "%s/home/.aikernel", tmpdir);
			(void)unlink(xlink);
			OK(symlink(pk, xlink) == 0, "spw-link2-made");
			setenv("XDG_DATA_HOME", xlink, 1);
			unlink(sbxmark);
			occ_tool_exec(&tc, "bash", "call_spw2",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc != 0,
			   "bash1b-nonroot-workdir-linkxdg-refused");
			snprintf(pk, sizeof(pk),
				 "%s/home/.aikernel/aikernel", tmpdir);
			OK(access(pk, F_OK) != 0,
			   "bash1b-nonroot-workdir-linkxdg-tree-untouched");
			OK(access(sbxmark, F_OK) != 0,
			   "bash1b-nonroot-workdir-linkxdg-no-sandbox");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 红本若建出（work 在里头），逐个清掉再跑下一格 */
			snprintf(pk, sizeof(pk),
				 "%s/home/.aikernel/aikernel/work", tmpdir);
			(void)rmdir(pk);
			snprintf(pk, sizeof(pk),
				 "%s/home/.aikernel/aikernel", tmpdir);
			(void)rmdir(pk);

			/* 格3（对照）：<base>/aikernel → 普通目录：放行，返
			 * 回的是归一后的真实路径（链接已折掉）。 */
			{
				char lk[760];

				snprintf(lk, sizeof(lk), "%s/aikernel", xl);
				(void)unlink(lk);
				OK(symlink(xreal, lk) == 0, "spw-link3-made");
			}
			/* 契约 stub：这一格真要跑沙箱；base 用回 <xl>（格2 的
			 * XDG 还指着 <xlink>，那里是错配位） */
			setenv("XDG_DATA_HOME", xl, 1);
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			occ_tool_exec(&tc, "bash", "call_spw3",
				      "{\"command\":\"true\"}", &g_res);
			snprintf(pk, sizeof(pk), "%s/work", xreal);
			OK(g_res.rc == 0 && g_res.text &&
			   strstr(g_res.text, pk),
			   "bash1b-nonroot-workdir-linkbase-plain-resolved");
			if (!(g_res.rc == 0 && g_res.text &&
			      strstr(g_res.text, pk)))
				printf("  [spw3] rc=%d %.200s\n", g_res.rc,
				       g_res.text ? g_res.text : "(null)");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 恢复契约 stub 与环境（后续 bash 用例用） */
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			if (saved_xdgdata2[0])
				setenv("XDG_DATA_HOME", saved_xdgdata2, 1);
			else
				unsetenv("XDG_DATA_HOME");
			free(saved_xdgdata2);
			{
				char lk[760];

				snprintf(lk, sizeof(lk), "%s/aikernel", xl);
				(void)unlink(lk);
			}
			(void)unlink(xlink);
		}

		/* 会话工作目录（非显式 workdir）落在受保护树：与共享目录、
		 * 家目录根同款——改走私有回退区（stderr 那行如实打出实际
		 * 用的区），受保护树零变化、沙箱碰不到它。显式 workdir 的
		 * 门前拒（w2gate 矩阵）与执行面 -2（上面 bashface 格）都碰
		 * 不到这条路——非显式分支自己的判定在这里压。改前红：旧码
		 * 只看属主与可写，把树里的目录当工作区挂进沙箱。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			char sub[700], ko[700], wfb[760];

			snprintf(ko, sizeof(ko), "%s/home/.occ", tmpdir);
			mkdir(ko, 0700);
			snprintf(sub, sizeof(sub), "%s/home/.aikernel/workdir",
				 tmpdir);
			mkdir(sub, 0700);
			memset(&tc, 0, sizeof(tc));
			tc.workdir = sub;	/* 会话工作目录=树里的目录 */
			tc.timeout_ms = 30000;
			setenv("OCC_SANDBOX_BIN", stubmk, 1);
			setenv("OCC_SBX_MARK", sbxmark, 1);
			occ_sandbox_probe_cache_reset();
			/* 沙箱跑起来（rc=0），但挂的是回退区 */
			unlink(sbxmark);
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_swd1",
				      "{\"command\":\"true\"}", &g_res);
			snprintf(wfb, sizeof(wfb),
				 "%s/home/.local/share/aikernel/work", tmpdir);
			OK(g_res.rc == 0 && g_res.text &&
			   strstr(g_res.text, wfb),
			   "bash1b-nonroot-sessionworkdir-aikernel-fallback");
			OK(g_res.text &&
			   !strstr(g_res.text, ".aikernel/"),
			   "bash1b-nonroot-sessionworkdir-aikernel-not-mounted");
			OK(access(sbxmark, F_OK) == 0,
			   "bash1b-nonroot-sessionworkdir-sandbox-ran");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* .occ 同款 */
			memset(&tc, 0, sizeof(tc));
			tc.workdir = ko;
			tc.timeout_ms = 30000;
			unlink(sbxmark);
			occ_tool_exec(&tc, "bash", "call_swd2",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc == 0 && g_res.text &&
			   strstr(g_res.text, wfb),
			   "bash1b-nonroot-sessionworkdir-occ-fallback");
			OK(g_res.text &&
			   !strstr(g_res.text, ".occ"),
			   "bash1b-nonroot-sessionworkdir-occ-not-mounted");
			OK(access(sbxmark, F_OK) == 0,
			   "bash1b-nonroot-sessionworkdir-occ-sandbox-ran");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 对照：普通会话工作目录照旧原样挂（同一环境口径） */
			memset(&tc, 0, sizeof(tc));
			tc.workdir = tmpdir;
			tc.timeout_ms = 30000;
			unlink(sbxmark);
			occ_tool_exec(&tc, "bash", "call_swd3",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc == 0 && g_res.text &&
			   strstr(g_res.text, tmpdir),
			   "bash1b-nonroot-sessionworkdir-plain-unchanged");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 恢复契约 stub（后续 bash 用例用） */
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			(void)unlink(sub);
			(void)rmdir(sub);
		}

		/* 会话工作目录经中间分量符号链接落进受保护树（.local/
		 * linktree → ~/.aikernel，wd 经链接建在树里）：判「未解析
		 * 的原串」时中链直穿——受保护子树整棵挂进沙箱。改后两个
		 * 入口的默认分支都先按内核解析的样子归一再判（判的就是挂
		 * 的）。断言：沙箱跑起来，但 rw= 的真实路径不在两棵树里。
		 * 改前红：rw= 的原串 realpath 落进 ~/.aikernel。第二格压
		 * /~ 的默认路（入口 2，不给 workdir）。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			char lt[700], wd[760], norm[4096], pk[760];

			snprintf(pk, sizeof(pk), "%s/home/.aikernel", tmpdir);
			mkdir(pk, 0700);
			{
				char pd[760];

				snprintf(pd, sizeof(pd), "%s/home/.local",
					 tmpdir);
				mkdir(pd, 0700);
			}
			snprintf(lt, sizeof(lt), "%s/home/.local/linktree",
				 tmpdir);
			(void)unlink(lt);
			OK(symlink(pk, lt) == 0, "midlink-made");
			snprintf(wd, sizeof(wd), "%s/wd", lt);
			mkdir(wd, 0700);	/* 经链接建在树里 */
			memset(&tc, 0, sizeof(tc));
			tc.workdir = wd;	/* 会话工作目录（非显式） */
			tc.timeout_ms = 30000;
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_mid1",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc == 0, "midlink-entry1-ran");
			{
				char *rwp = g_res.text ?
					    strstr(g_res.text, "rw=") : NULL;
				char rbuf[900];
				size_t n2;
				char *e;

				OK(rwp != NULL, "midlink-entry1-rw-shown");
				if (rwp) {
					/* rw= 的值到空白为止（stub 一行里还
					 * 有 userns/base 等别的字段） */
					e = strchr(rwp + 3, '\n');
					{
						char *sp = strchr(rwp + 3,
								  ' ');

						if (sp && (!e || sp < e))
							e = sp;
					}
					n2 = e ? (size_t)(e - (rwp + 3)) :
						strlen(rwp + 3);
					if (n2 >= sizeof(rbuf))
						n2 = sizeof(rbuf) - 1;
					memcpy(rbuf, rwp + 3, n2);
					rbuf[n2] = '\0';
					if (realpath(rbuf, norm) == NULL ||
					    strstr(norm, "/.aikernel/") !=
						NULL ||
					    strstr(norm, "/.occ/") != NULL) {
						OK(0,
						   "midlink-entry1-real-not-protected");
						printf("  [midlink1] rw=%.200s "
						       "real=%.200s\n",
						       rbuf, norm);
					} else {
						OK(1,
						   "midlink-entry1-real-not-protected");
					}
				} else {
					OK(0, "midlink-entry1-real-not-protected");
				}
			}
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 入口 2（/~ 同款默认路：不给 workdir） */
			{
				occ_sandbox_exec ex;

				memset(&ex, 0, sizeof(ex));
				OK(occ_sandbox_bash_ex(&tc, "true", NULL,
						       30000, &ex) == 0,
				   "midlink-entry2-ran");
				{
					char *rwp = ex.out ?
						    strstr(ex.out, "rw=") :
						    NULL;
					char rbuf[900];
					size_t n2;
					char *e;

					OK(rwp != NULL,
					   "midlink-entry2-rw-shown");
					if (rwp) {
						/* rw= 的值到空白为止（同上） */
						e = strchr(rwp + 3, '\n');
						{
							char *sp = strchr(
								rwp + 3, ' ');

							if (sp && (!e || sp < e))
								e = sp;
						}
						n2 = e ? (size_t)(e - (rwp + 3)) :
							strlen(rwp + 3);
						if (n2 >= sizeof(rbuf))
							n2 = sizeof(rbuf) - 1;
						memcpy(rbuf, rwp + 3, n2);
						rbuf[n2] = '\0';
						if (realpath(rbuf, norm) ==
						    NULL ||
						    strstr(norm,
							   "/.aikernel/") !=
							NULL ||
						    strstr(norm, "/.occ/") !=
							NULL) {
							OK(0,
							   "midlink-entry2-real-not-protected");
							printf("  [midlink2] "
							       "rw=%.200s real="
							       "%.200s\n",
							       rbuf, norm);
						} else {
							OK(1,
							   "midlink-entry2-real-not-protected");
						}
					} else {
						OK(0,
						   "midlink-entry2-real-not-protected");
					}
				}
				occ_sandbox_exec_free(&ex);
			}
			/* 清理：经链接删掉树里的 wd，摘链接 */
			(void)rmdir(wd);
			{
				char wd2[760];

				snprintf(wd2, sizeof(wd2),
					 "%s/home/.aikernel/wd", tmpdir);
				(void)rmdir(wd2);
			}
			(void)unlink(lt);
		}

		/* 私有回退区父级严查（基线两级口径的恢复）：落点上一级
		 * （…/aikernel）与落点各查「目录、属主=本人、0700 收敛」。
		 * 父级是普通文件=诚实拒绝；父级权限过宽（0777）=收敛 0700
		 * 后放行——红本（无父级检查）放行但权限仍是 0777，红。父
		 * 级属主是他人（要 root 才造得出）未验，如实记录。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			char xdg2[700], pf[760];
			char *saved_xdg3 =
				strdup(getenv("XDG_DATA_HOME") ?
					       getenv("XDG_DATA_HOME") : "");
			struct stat st2;

			snprintf(xdg2, sizeof(xdg2), "%s/spw-p", tmpdir);
			mkdir(xdg2, 0700);
			memset(&tc, 0, sizeof(tc));
			tc.workdir = "/var/ai/work";
			tc.timeout_ms = 30000;
			/* 格4：父级是普通文件 */
			snprintf(pf, sizeof(pf), "%s/aikernel", xdg2);
			wfile_abs(pf, "x");
			setenv("XDG_DATA_HOME", xdg2, 1);
			setenv("OCC_SANDBOX_BIN", stubmk, 1);
			setenv("OCC_SBX_MARK", sbxmark, 1);
			occ_sandbox_probe_cache_reset();
			unlink(sbxmark);
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_spw4",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc != 0,
			   "bash1b-nonroot-workdir-parentfile-refused");
			OK(access(sbxmark, F_OK) != 0,
			   "bash1b-nonroot-workdir-parentfile-no-sandbox");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			/* 格5：父级 0777 → 收敛 0700 后放行 */
			(void)unlink(pf);
			mkdir(pf, 0777);
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			occ_tool_exec(&tc, "bash", "call_spw5",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc == 0,
			   "bash1b-nonroot-workdir-parentloose-allows");
			OK(stat(pf, &st2) == 0 &&
			   (st2.st_mode & 0777) == 0700,
			   "bash1b-nonroot-workdir-parentloose-converged");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			chmod(pf, 0700);
			if (saved_xdg3[0])
				setenv("XDG_DATA_HOME", saved_xdg3, 1);
			else
				unsetenv("XDG_DATA_HOME");
			free(saved_xdg3);
		}

		/* 两类链接错配补格（代码已诚实拒，这里落钉子）：
		 *   ~/.local/share 本身是链接指向 ~/.aikernel（XDG 未设）
		 *     → 归一后命中 → 拒，树零变化；
		 *   <base>/aikernel 悬空链接指树内 → 解析不出/父级查不到
		 *     → 拒，树零变化。
		 * 改前红：旧回退不吃 XDG（直接用 HOME/.aikernel/work，已
		 * 在场）→ rc=0，断言「拒绝」恒不成立。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			char xdg4[700], pf2[760], pk[760];
			char *saved_xdg4 =
				strdup(getenv("XDG_DATA_HOME") ?
				       getenv("XDG_DATA_HOME") : "");

			memset(&tc, 0, sizeof(tc));
			tc.workdir = "/var/ai/work";
			tc.timeout_ms = 30000;
			setenv("OCC_SANDBOX_BIN", stubmk, 1);
			setenv("OCC_SBX_MARK", sbxmark, 1);
			occ_sandbox_probe_cache_reset();
			/* 格6：HOME 的 .local/share 是链接指树（XDG 未设）。
			 * 先把本进程早前建的真实 <HOME>/.local/share 链清空
			 * （work/aikernel/share 逐个 rmdir），才能换成链接。 */
			snprintf(pk, sizeof(pk),
				 "%s/home/.local/share/aikernel/work",
				 tmpdir);
			(void)rmdir(pk);
			snprintf(pk, sizeof(pk),
				 "%s/home/.local/share/aikernel", tmpdir);
			(void)rmdir(pk);
			snprintf(pk, sizeof(pk), "%s/home/.local/share",
				 tmpdir);
			(void)rmdir(pk);
			{
				char aik[760];

				snprintf(aik, sizeof(aik),
					 "%s/home/.aikernel", tmpdir);
				(void)unlink(pk);
				OK(symlink(aik, pk) == 0, "sharelink-made");
			}
			unsetenv("XDG_DATA_HOME");
			unlink(sbxmark);
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_spw6",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc != 0,
			   "bash1b-nonroot-workdir-sharelink-refused");
			snprintf(pf2, sizeof(pf2),
				 "%s/home/.aikernel/aikernel", tmpdir);
			OK(access(pf2, F_OK) != 0,
			   "bash1b-nonroot-workdir-sharelink-tree-untouched");
			OK(access(sbxmark, F_OK) != 0,
			   "bash1b-nonroot-workdir-sharelink-no-sandbox");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			(void)unlink(pk);
			mkdir(pk, 0700);	/* 还原真实 <HOME>/.local/share */
			{
				char aik[760];

				snprintf(aik, sizeof(aik),
					 "%s/home/.local/share/aikernel",
					 tmpdir);
				mkdir(aik, 0700);
			}
			/* 格7：<base>/aikernel 悬空链接指树内 */
			snprintf(xdg4, sizeof(xdg4), "%s/spw-dangle", tmpdir);
			mkdir(xdg4, 0700);
			snprintf(pf2, sizeof(pf2), "%s/aikernel", xdg4);
			{
				char tgt[760];

				snprintf(tgt, sizeof(tgt),
					 "%s/home/.aikernel/deeper", tmpdir);
				(void)unlink(pf2);
				OK(symlink(tgt, pf2) == 0, "dangle-link-made");
			}
			setenv("XDG_DATA_HOME", xdg4, 1);
			unlink(sbxmark);
			occ_tool_exec(&tc, "bash", "call_spw7",
				      "{\"command\":\"true\"}", &g_res);
			OK(g_res.rc != 0,
			   "bash1b-nonroot-workdir-dangle-refused");
			snprintf(pf2, sizeof(pf2),
				 "%s/home/.aikernel/deeper", tmpdir);
			OK(access(pf2, F_OK) != 0,
			   "bash1b-nonroot-workdir-dangle-tree-untouched");
			OK(access(sbxmark, F_OK) != 0,
			   "bash1b-nonroot-workdir-dangle-no-sandbox");
			occ_tool_result_free(&g_res);
			g_res.text = NULL;
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			if (saved_xdg4[0])
				setenv("XDG_DATA_HOME", saved_xdg4, 1);
			else
				unsetenv("XDG_DATA_HOME");
			free(saved_xdg4);
		}

		/* bash 执行面：显式 workdir 指进受保护树（~/.aikernel、
		 * ~/.occ）=拒绝执行，沙箱进程不拉起；文案与写工具同一句
		 * （直调 occ_sandbox_bash——门前判定在 occ_tool_exec，由
		 * test_w2gate 的矩阵压；这里压执行面兜底：不经 occ_tool_
		 * exec 的调用方与判后到挂载之间的换链）。/root/<树> 字面
		 * 格在执行面表现为「不存在或不是目录」的诚实拒绝（本机非
		 * root，realpath 解不开 /root 下的目标）——受保护理由的
		 * 拒绝由门前判定给出（w2gate /root 组）。夹具密钥一律假
		 * 值。 */
		if (geteuid() != 0) {
			occ_tool_ctx tc;
			occ_obuf ob;
			char ka[700], ko[700], nb[700], alias[700];
			char text[1000];

			snprintf(ka, sizeof(ka), "%s/home/.aikernel", tmpdir);
			snprintf(ko, sizeof(ko), "%s/home/.occ", tmpdir);
			snprintf(nb, sizeof(nb), "%s/home/.aikernel2", tmpdir);
			snprintf(alias, sizeof(alias), "%s/bface-alias",
				 tmpdir);
			mkdir(ka, 0700);
			mkdir(ko, 0700);
			mkdir(nb, 0700);
			{
				char arel[160];

				snprintf(arel, sizeof(arel),
					 "home/.aikernel/audit.log");
				wfile(arel, "fixture-not-a-key\n");
			}
			OK(symlink(ka, alias) == 0, "bashface-alias-made");
			memset(&tc, 0, sizeof(tc));
			tc.workdir = tmpdir;
			tc.timeout_ms = 30000;
			/* 标记桩：拒绝格断言「沙箱没有被拉起」 */
			setenv("OCC_SANDBOX_BIN", stubmk, 1);
			setenv("OCC_SBX_MARK", sbxmark, 1);
			occ_sandbox_probe_cache_reset();
			unlink(sbxmark);
			memset(&ob, 0, sizeof(ob));
			OK(occ_sandbox_bash(&tc, "true", ka, 30000, &ob) != 0,
			   "bashface-aikernel-refused");
			snprintf(text, sizeof(text), "%.900s", ob.buf);
			OK(strstr(text, "受保护目录"),
			   "bashface-aikernel-text");
			OK(access(sbxmark, F_OK) != 0,
			   "bashface-aikernel-no-sandbox");
			memset(&ob, 0, sizeof(ob));
			OK(occ_sandbox_bash(&tc, "true", ko, 30000, &ob) != 0,
			   "bashface-occ-refused");
			snprintf(text, sizeof(text), "%.900s", ob.buf);
			OK(strstr(text, "越界"), "bashface-occ-text");
			OK(access(sbxmark, F_OK) != 0, "bashface-occ-no-sandbox");
			memset(&ob, 0, sizeof(ob));
			OK(occ_sandbox_bash(&tc, "true", alias, 30000,
					    &ob) != 0,
			   "bashface-link-alias-refused");
			OK(access(sbxmark, F_OK) != 0,
			   "bashface-link-alias-no-sandbox");
			/* 负例：邻名目录照常放行（沙箱拉起，命令真跑） */
			memset(&ob, 0, sizeof(ob));
			OK(occ_sandbox_bash(&tc, "true", nb, 30000, &ob) == 0 &&
			   access(sbxmark, F_OK) == 0,
			   "bashface-neighbor-allowed");
			/* 恢复契约 stub（后续 bash 用例用） */
			setenv("OCC_SANDBOX_BIN", stub, 1);
			unsetenv("OCC_SBX_MARK");
			occ_sandbox_probe_cache_reset();
			unlink(alias);
		}

		/* ======== 打开后的复核（检查与使用之间的时间窗） ========
		 * 门前的判定与 open() 之间，路径上的一级目录被换成指向受
		 * 保护树的符号链接（occ_test_dir_swap_hook——环境变量驱动
		 * 的确定性钩子，不靠 sleep 碰运气）。旧源码读得到受保护件
		 * 的内容；新源码在 /proc/self/fd 的真实路径上再判一次名
		 * 单，关掉拒绝并落一行 DENY/protected。受保护件取名单上
		 * 的点名件（~/.aikernel/audit.log；读面只拦凭据与审计类
		 * ——sec2 口径），夹具密钥一律假值。 */
		{
			char chome[300], cswap[300], cd[340], prot[400];
			char *saved_home2 =
				strdup(getenv("HOME") ? getenv("HOME") : "");
			char *s2;

			snprintf(chome, sizeof(chome), "%s/toctou-home",
				 tmpdir);
			snprintf(cswap, sizeof(cswap), "%s/toctou-swap",
				 tmpdir);
			snprintf(cd, sizeof(cd), "%s/d", cswap);
			mkdir(chome, 0700);
			mkdir(cswap, 0700);
			mkdir(cd, 0700);
			snprintf(prot, sizeof(prot), "%s/.aikernel", chome);
			mkdir(prot, 0700);
			snprintf(prot, sizeof(prot),
				 "%s/.aikernel/audit.log", chome);
			wfile_abs(prot,
				  "fixture-not-a-key PROTECTED-AUDIT-MARKER\n");
			snprintf(prot, sizeof(prot), "%s/audit.log", cd);
			wfile_abs(prot, "PLAIN-AUDIT-MARKER\n");
			setenv("HOME", chome, 1);
			setenv("OCC_TEST_SWAP_FROM", cd, 1);
			/* 交换目标=受保护树本身（换完后 <cd>/<基名> 就落到
			 * <HOME>/.aikernel/audit.log——名单上的点名件） */
			snprintf(prot, sizeof(prot), "%s/.aikernel", chome);
			setenv("OCC_TEST_SWAP_TO", prot, 1);
			/* read：门前面看的是真目录，open 时 d 已指向树 */
			g_audit_n = 0;
			{
				char jp[1200];

				snprintf(jp, sizeof(jp),
					 "{\"path\":\"%s/audit.log\"}", cd);
				s2 = (char *)exec_tool("read", jp);
			}
			OK(exec_rc() != 0, "toctou-read-denied");
			OK(s2 && !strstr(s2, "PROTECTED-AUDIT-MARKER"),
			   "toctou-read-no-content");
			OK(audit_deny_protected_exact("read") == 1,
			   "toctou-read-audit");
			/* 复原目录分量（换没换过都无妨——只有换过才需要换
			 * 回来；红本没换，删了就找不回） */
			{
				struct stat lst;

				if (lstat(cd, &lst) == 0 &&
				    S_ISLNK(lst.st_mode)) {
					char bak[760];

					unlink(cd);
					snprintf(bak, sizeof(bak),
						 "%s.swapbak", cd);
					rename(bak, cd);
				}
			}
			/* grep：走查入口看的是真目录，开文件时已指向树 */
			g_audit_n = 0;
			{
				char jp[1200];

				snprintf(jp, sizeof(jp),
					 "{\"pattern\":\"PROTECTED-AUDIT\","
					 "\"path\":\"%s\"}", cd);
				s2 = (char *)exec_tool("grep", jp);
			}
			OK(s2 && !strstr(s2, "PROTECTED-AUDIT-MARKER"),
			   "toctou-grep-no-content");
			OK(s2 && !strstr(s2, "audit.log:1:"),
			   "toctou-grep-no-hit");
			OK(audit_deny_protected_exact("grep") == 1,
			   "toctou-grep-audit");
			/* 复原目录分量（同上：只有换过才需要换回来） */
			{
				struct stat lst;

				if (lstat(cd, &lst) == 0 &&
				    S_ISLNK(lst.st_mode)) {
					char bak[760];

					unlink(cd);
					snprintf(bak, sizeof(bak),
						 "%s.swapbak", cd);
					rename(bak, cd);
				}
			}
			/* 钩子缺席（生产路径）：真目录照旧可读（读工具自带的
			 * R 面审计行不计——只断言没有 DENY/protected 行） */
			unsetenv("OCC_TEST_SWAP_FROM");
			unsetenv("OCC_TEST_SWAP_TO");
			g_audit_n = 0;
			{
				char jp[1200];

				snprintf(jp, sizeof(jp),
					 "{\"path\":\"%s/audit.log\"}", cd);
				s2 = (char *)exec_tool("read", jp);
			}
			OK(exec_rc() == 0 && s2 &&
			   strstr(s2, "PLAIN-AUDIT-MARKER"),
			   "toctou-read-normal-unchanged");
			OK(audit_deny_protected_exact("read") == 0,
			   "toctou-read-normal-no-deny");
			if (saved_home2[0])
				setenv("HOME", saved_home2, 1);
			else
				unsetenv("HOME");
			free(saved_home2);
		}

		/* edit 与写前快照的读/写两头（edit_writeback_cells，本文件
		 * 顶部；读、快照、写回各自的时间窗格） */
		edit_writeback_cells();

		/* write 工具写回的时间窗格（writeback_cells）、截断之后写
		 * 失败的收场格（writefail_cells，RLIMIT_FSIZE 注入）与目标
		 * 类型/符号链接形态格（writeback_type_cells） */
		writeback_cells();
		writefail_cells();
		writeback_type_cells();

		/* ======== occ_resolve_path 的边界格（长度） ========
		 * 恰好 4095 字符的真实目录链：out 缓冲 4096 放得下、4095
		 * 放不下=诚实失败且 out 逐字节不动（绝不截断着用）；短符
		 * 号链接指向很长真实路径同款两格。 */
		{
			char deep[4400], lnk[600], out[4096], out2[4096];
			size_t S, L;
			int i, q, r;

			memset(out2, 'A', sizeof(out2) - 1);
			out2[sizeof(out2) - 1] = '\0';
			snprintf(deep, sizeof(deep), "%s/rb", tmpdir);
			mkdir(deep, 0700);
			S = 4095 - strlen(deep);
			q = (int)(S / 256);
			r = (int)(S % 256);
			L = strlen(deep);
			for (i = 0; i < q; i++) {
				snprintf(deep + L, sizeof(deep) - L,
					 "/%0*d", 255, 0);
				mkdir(deep, 0700);
				L = strlen(deep);
			}
			if (r == 1 && q > 0) {
				/* 整除余 1：上一级让 1 字符出来给末级 */
				snprintf(deep + L - 255,
					 sizeof(deep) - L + 255,
					 "/%0*d", 254, 0);
				L = strlen(deep);
				snprintf(deep + L, sizeof(deep) - L, "/x");
				mkdir(deep, 0700);
				L = strlen(deep);
			} else if (r > 1) {
				snprintf(deep + L, sizeof(deep) - L,
					 "/%0*d", r - 1, 0);
				mkdir(deep, 0700);
				L = strlen(deep);
			}
			OK(L == 4095, "rslv-boundary-built");

			OK(occ_resolve_path(NULL, deep, out,
					    sizeof(out)) == 0,
			   "rslv-4095-fits-4096");
			OK(strlen(out) == 4095, "rslv-4095-length");
			OK(occ_resolve_path(NULL, deep, out2, 4095) == -1,
			   "rslv-4095-refused-4095");
			OK(out2[0] == 'A' && out2[4094] == 'A',
			   "rslv-refusal-out-untouched");

			snprintf(lnk, sizeof(lnk), "%s/rblink", tmpdir);
			(void)unlink(lnk);
			OK(symlink(deep, lnk) == 0, "rslv-link-made");
			OK(occ_resolve_path(NULL, lnk, out,
					    sizeof(out)) == 0 &&
			   strlen(out) == 4095, "rslv-link-4095-fits");
			OK(occ_resolve_path(NULL, lnk, out2, 4095) == -1,
			   "rslv-link-4095-refused");
			OK(out2[0] == 'A' && out2[4094] == 'A',
			   "rslv-link-refusal-out-untouched");
			(void)unlink(lnk);
		}

		/* B2 超时：SIGKILL 全组 + 人话 */
		{
			occ_tool_ctx tc;

			memset(&tc, 0, sizeof(tc));
			tc.workdir = tmpdir;
			tc.timeout_ms = 1500;
			setenv("OCC_STUB_SLEEP", "30", 1);
			occ_tool_result_free(&g_res);
			occ_tool_exec(&tc, "bash", "call_to",
				      "{\"command\":\"sleep 29\"}", &g_res);
			unsetenv("OCC_STUB_SLEEP");
			OK(g_res.rc != 0 && g_res.text &&
			   strstr(g_res.text, "超时"),
			   "bash2-timeout-kill");
		}

		/* B3 旧版沙箱（无 --rw-path）→ 拒（红线：不降级裸跑） */
		setenv("OCC_SANDBOX_BIN", stub_old, 1);
		occ_sandbox_probe_cache_reset();
		s = (char *)exec_tool("bash", "{\"command\":\"echo hi\"}");
		OK(exec_rc() != 0 && s && strstr(s, "拒绝执行") &&
		   strstr(s, "--rw-path"), "bash3-old-sandbox-refused");
		OK(s && !strstr(s, "[exit="), "bash3-no-bare-run");

		/* B4 二进制缺失 → 拒 */
		setenv("OCC_SANDBOX_BIN", "/nonexistent/aik-sandbox", 1);
		occ_sandbox_probe_cache_reset();
		s = (char *)exec_tool("bash", "{\"command\":\"echo hi\"}");
		OK(exec_rc() != 0 && s && strstr(s, "拒绝执行"),
		   "bash4-missing-bin-refused");

		/* B5 create 失败（沙箱组装失败）→ 拒 */
		setenv("OCC_SANDBOX_BIN", stub_fc, 1);
		occ_sandbox_probe_cache_reset();
		s = (char *)exec_tool("bash", "{\"command\":\"echo hi\"}");
		OK(exec_rc() != 0 && s && strstr(s, "create 失败") &&
		   strstr(s, "拒绝执行"), "bash5-create-fail-refused");

		/* B6 缺参数 */
		setenv("OCC_SANDBOX_BIN", stub, 1);
		occ_sandbox_probe_cache_reset();
		s = (char *)exec_tool("bash", "{}");
		OK(exec_rc() != 0 && strstr(s, "缺少参数"), "bash6-noargs");

		/* B7 未知工具（O-17 起 rm 是真工具——探针换 never_a_tool） */
		s = (char *)exec_tool("never_a_tool", "{\"path\":\"x\"}");
		OK(exec_rc() != 0 && strstr(s, "未知工具"), "bash7-unknown");

		/* B8 E10②a 源端净化：stub 透传 printf 坏字节（0xFF）→
		 * 工具结果在进缓冲前已替换 U+FFFD（无裸坏字节入库） */
		s = (char *)exec_tool("bash",
		      "{\"command\":\"printf 'a\\\\377b'\"}");
		OK(exec_rc() == 0 && s &&
		   strstr(s, "a\xEF\xBF\xBD""b") &&
		   !memchr(s, 0xFF, strlen(s)),
		   "bash8-utf8-sanitize-source");

		/* ======== AIF-09：状态通道分类 ======== */

		/* B9 命令自己的非零退出码 = 命令结果（不再误报沙箱失败） */
		s = (char *)exec_tool("bash", "{\"command\":\"exit 1\"}");
		OK(exec_rc() == 0 && s && strstr(s, "[exit=1]") &&
		   !strstr(s, "沙箱执行失败"), "bash9-child-exit1-ok");
		s = (char *)exec_tool("bash", "{\"command\":\"exit 2\"}");
		OK(exec_rc() == 0 && s && strstr(s, "[exit=2]") &&
		   !strstr(s, "沙箱执行失败"), "bash9-child-exit2-ok");
		s = (char *)exec_tool("bash",
		      "{\"command\":\"exit 127\"}");
		OK(exec_rc() == 0 && s && strstr(s, "[exit=127]") &&
		   !strstr(s, "沙箱执行失败"), "bash9-child-exit127-ok");
		s = (char *)exec_tool("bash",
		      "{\"command\":\"kill -TERM $$\"}");
		OK(exec_rc() == 0 && s && strstr(s, "[exit=143]") &&
		   !strstr(s, "沙箱执行失败"), "bash9-child-signal-ok");
		/* grep 无匹配（1）/systemctl 式用法错误（2）是命令结果 */
		s = (char *)exec_tool("bash",
		      "{\"command\":\"grep never /dev/null\"}");
		OK(exec_rc() == 0 && s && strstr(s, "[exit=1]"),
		   "bash9-grep-nomatch-ok");

		/* B10 沙箱面故障：usage/setup/exec 才是工具错误 */
		{
			struct {
				const char *phase;
				const char *rc;
				const char *want;
				const char *name;
			} fakes[] = {
				{ "setup", "2", "阶段 setup", "bash10-setup-fault" },
				{ "usage", "1", "阶段 usage", "bash10-usage-fault" },
				{ "exec", "127", "阶段 exec", "bash10-exec-fault" },
				{ "timeout", "3", "timeout", "bash10-timeout-phase" },
				{ "signal", "143", "被信号终止",
				  "bash10-signal-phase" },
			};
			size_t k;

			for (k = 0; k < sizeof(fakes) / sizeof(fakes[0]);
			     k++) {
				setenv("OCC_STUB_PHASE", fakes[k].phase, 1);
				setenv("OCC_STUB_RC", fakes[k].rc, 1);
				s = (char *)exec_tool("bash",
				      "{\"command\":\"true\"}");
				unsetenv("OCC_STUB_PHASE");
				unsetenv("OCC_STUB_RC");
				OK(exec_rc() != 0 && s &&
				   strstr(s, fakes[k].want), fakes[k].name);
			}
		}

		/* B11 旧包装器（无状态通道）→ 来源未定 + 输出原样 */
		setenv("OCC_SANDBOX_BIN", stub_legacy, 1);
		occ_sandbox_probe_cache_reset();
		s = (char *)exec_tool("bash",
		      "{\"command\":\"echo legacy-out; exit 1\"}");
		OK(exec_rc() != 0 && s && strstr(s, "legacy-out") &&
		   strstr(s, "来源未定") && strstr(s, "沙箱执行失败") &&
		   !strstr(s, "[exit=1]"), "bash11-legacy-unknown-exit1");
		s = (char *)exec_tool("bash", "{\"command\":\"exit 2\"}");
		OK(exec_rc() != 0 && s && strstr(s, "来源未定") &&
		   strstr(s, "沙箱执行失败") &&
		   !strstr(s, "[exit=2]"), "bash11-legacy-unknown-exit2");

		/* B12 状态伪造/截断 → 来源未定（不得当成功或沙箱失败） */
		setenv("OCC_SANDBOX_BIN", stub, 1);
		occ_sandbox_probe_cache_reset();
		setenv("OCC_STUB_RAW",
		       "AIK-SANDBOX-STATUS v1 phase=child rc=0\n", 1);
		setenv("OCC_STUB_RAW_RC", "1", 1);
		s = (char *)exec_tool("bash", "{\"command\":\"true\"}");
		unsetenv("OCC_STUB_RAW");
		unsetenv("OCC_STUB_RAW_RC");
		OK(exec_rc() != 0 && s && strstr(s, "来源未定") &&
		   strstr(s, "沙箱执行失败") && !strstr(s, "[exit=0]"),
		   "bash12-forged-rc-mismatch");
		setenv("OCC_STUB_RAW",
		       "AIK-SANDBOX-STATUS v1 phase=child rc=1", 1);
		setenv("OCC_STUB_RAW_RC", "1", 1);
		s = (char *)exec_tool("bash", "{\"command\":\"true\"}");
		unsetenv("OCC_STUB_RAW");
		unsetenv("OCC_STUB_RAW_RC");
		OK(exec_rc() != 0 && s && strstr(s, "来源未定"),
		   "bash12-truncated-line");
		setenv("OCC_STUB_RAW",
		       "AIK-SANDBOX-STATUS v1 phase=nonsense rc=0\n", 1);
		setenv("OCC_STUB_RAW_RC", "0", 1);
		s = (char *)exec_tool("bash", "{\"command\":\"true\"}");
		unsetenv("OCC_STUB_RAW");
		unsetenv("OCC_STUB_RAW_RC");
		OK(exec_rc() == 0 && s && strstr(s, "来源未定"),
		   "bash12-bogus-phase");
		setenv("OCC_STUB_RAW",
		       "AIK-SANDBOX-STATUS v1 phase=child rc=0\n"
		       "AIK-SANDBOX-STATUS v1 phase=child rc=0\n", 1);
		setenv("OCC_STUB_RAW_RC", "0", 1);
		s = (char *)exec_tool("bash", "{\"command\":\"true\"}");
		unsetenv("OCC_STUB_RAW");
		unsetenv("OCC_STUB_RAW_RC");
		OK(exec_rc() == 0 && s && strstr(s, "来源未定"),
		   "bash12-extra-line");

		/* 恢复 PATH/环境（本块专用） */
		unsetenv("OCC_SUDO_MARK");
		if (saved_path) {
			setenv("PATH", saved_path, 1);
			free(saved_path);
		}
		if (saved_home) {
			setenv("HOME", saved_home, 1);
			free(saved_home);
		}
		if (saved_xdg) {
			setenv("XDG_RUNTIME_DIR", saved_xdg, 1);
			free(saved_xdg);
		}
	}

	/* ======== trace JSONL（带 session/trace_dir 的 ctx 直执） ======== */
	{
		char path[512];
		char line[1024];
		FILE *f;
		int nlines = 0, fields_ok = 0;
		occ_tool_ctx tc;

		memset(&tc, 0, sizeof(tc));
		tc.workdir = tmpdir;
		tc.session_id = "ses_snap";
		tc.trace_dir = tmpdir;		/* → <tmpdir>/ses_snap.jsonl */
		occ_tool_result_free(&g_res);
		occ_tool_exec(&tc, "read", "call_tr",
			      "{\"path\":\"rd.txt\"}", &g_res);
		snprintf(path, sizeof(path), "%s/ses_snap.jsonl", tmpdir);
		f = fopen(path, "r");
		OK(f != NULL, "trace-file-exists");
		if (f) {
			while (fgets(line, sizeof(line), f)) {
				nlines++;
				if (strstr(line, "\"event\":\"tool_exec\"") &&
				    strstr(line, "\"tool\":\"read\"") &&
				    strstr(line, "\"rc\":0") &&
				    strstr(line, "\"dur_ms\":") &&
				    strstr(line, "\"out_bytes\":") &&
				    strstr(line, "\"ts\":\"") &&
				    strstr(line, "\"session\":\"ses_snap\""))
					fields_ok++;
			}
			fclose(f);
		}
		OK(nlines >= 1 && fields_ok == nlines,
		   "trace-lines-wellformed");
	}

	/* ======== occ_tool_record + pending（durable 单事务） ======== */
	{
		occ_db *db = occ_db_open(dbpath(), err, sizeof(err));
		occ_session_row ses;
		occ_tool_call tc[1];
		char mid[OCC_ID_LEN], tcid[OCC_ID_LEN];
		occ_toolcall_part *pend = NULL;
		size_t npend = 0;

		OK(db != NULL, "durable-db-open");
		if (db) {
			OK(occ_session_create(db, "m", &ses, err,
					      sizeof(err)) == 0,
			   "durable-session");
			occ_msg_add_user(db, ses.id, "u", NULL, 0, err,
					 sizeof(err));
			tc[0].id = "call_x";
			tc[0].name = "read";
			tc[0].arguments = "{\"path\":\"x\"}";
			OK(occ_msg_add_assistant(db, ses.id, "", NULL, tc, 1,
						 NULL, 0, "tool-calls", mid,
						 sizeof(mid), err,
						 sizeof(err)) == 0,
			   "durable-assistant-interim");
			/* interim 直接落库后 status=active（a3 语义：
			 * add_assistant 无 interim 参数收口——此处仅造数，
			 * pending 判定与 status 无关） */
			OK(occ_msg_pending_calls(db, ses.id, &pend, &npend,
						 NULL, 0, err,
						 sizeof(err)) == 1 &&
			   npend == 1 && pend && pend[0].id &&
			   !strcmp(pend[0].id, "call_x"),
			   "durable-pending-1");
			for (size_t q = 0; q < npend; q++) {
				free(pend[q].id);
				free(pend[q].tool);
				free(pend[q].arguments);
			}
			free(pend);
			pend = NULL;
			OK(occ_tool_record(db, ses.id, mid, "read",
					   "{\"path\":\"x\"}", "内容", 0, 5,
					   "call_x", NULL, 0, tcid,
					   sizeof(tcid), err,
					   sizeof(err)) == 0,
			   "durable-record-rc");
			OK(db_count("SELECT COUNT(*) FROM occ_toolcall"
				    " WHERE tool='read' AND rc=0", NULL) == 1,
			   "durable-toolcall-row");
			OK(db_count("SELECT COUNT(*) FROM occ_message WHERE"
				    " session_id=?1 AND role='tool'",
				    ses.id) == 1, "durable-tool-msg");
			OK(occ_msg_pending_calls(db, ses.id, &pend, &npend,
						 NULL, 0, err,
						 sizeof(err)) == 0 &&
			   npend == 0, "durable-pending-0-after");
			/* tool 消息解析视图：tool_call_id + text=output */
			{
				sqlite3 *h;
				sqlite3_stmt *st;
				char q[512];
				char *cj = NULL, *tcview = NULL;

				snprintf(q, sizeof(q),
					 "SELECT content_json FROM"
					 " occ_message WHERE session_id='%s'"
					 " AND role='tool'", ses.id);
				if (sqlite3_open_v2(dbpath(), &h,
					SQLITE_OPEN_READONLY,
					NULL) == SQLITE_OK &&
				    sqlite3_prepare_v2(h, q, -1, &st,
						       NULL) == SQLITE_OK &&
				    sqlite3_step(st) == SQLITE_ROW) {
					const unsigned char *t =
						sqlite3_column_text(st, 0);

					cj = strdup((const char *)t);
					sqlite3_finalize(st);
					sqlite3_close(h);
				}
				(void)tcview;
				OK(cj && strstr(cj,
						"\"toolCallID\":\"call_x\"") &&
				   strstr(cj, "\"type\":\"toolResult\""),
				   "durable-toolresult-shape");
				free(cj);
			}
			occ_db_close(db);
		}
	}

	/* ======== 结果截断 8KB ======== */
	{
		char big[64 * 1024];

		memset(big, 'x', sizeof(big) - 1);
		big[sizeof(big) - 1] = '\0';
		wfile("big.txt", big);
		s = (char *)exec_tool("read",
				      "{\"path\":\"big.txt\",\"limit\":5000}");
		OK(g_res.out_bytes > OCC_TOOL_OUT_MAX, "trunc-total-counted");
		OK(g_res.text && strlen(g_res.text) <=
		   OCC_TOOL_OUT_MAX + 200 && strstr(g_res.text, "truncated"),
		   "trunc-8k-cap");
	}

	/* ======== E3：task 第七工具（开关/边界；全链演练在 test_orch） ======== */
	{
		size_t n = 0;
		const occ_tool_def *d;

		/* B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——未置位即 11 件（task+
		 * recall），task 已知；显式 "0" 才回基础 9 件。 */
		unsetenv("OCC_ORCH_TOOLS");
		d = occ_tool_defs(&n);
		OK(n == 11 && d && !strcmp(d[9].name, "task") &&
		   occ_tool_is_known("task"), "task-default-on");
		s = (char *)exec_tool("task",
				      "{\"action\":\"status\",\"task_id\":\"tsk_x\"}");
		OK(exec_rc() != 0 && s && strstr(s, "编排未启用"),
		   "task-default-no-orch");
		/* 非法取值（非 0/1 首字符）→ 按缺省开（stderr 提示一次） */
		setenv("OCC_ORCH_TOOLS", "bogus", 1);
		d = occ_tool_defs(&n);
		OK(n == 11 && occ_tool_is_known("task"),
		   "task-invalid-value-default-on");
		/* 显式 =1 兼容：九件+task+recall=11（旗控尾部追加不变） */
		setenv("OCC_ORCH_TOOLS", "1", 1);
		d = occ_tool_defs(&n);
		OK(n == 11 && d && !strcmp(d[9].name, "task") &&
		   d[9].description && strstr(d[9].parameters, "spawn") &&
		   strstr(d[9].parameters, "fileset") &&
		   strstr(d[9].parameters, "rework_max"),
		   "task-on-eleven-defs");
		/* E10④⑧：schema 同步——spawn+task_id 再派面 + wait 上限
		 * 120000（缺省 2000 / minimum 100 不变） */
		OK(strstr(d[9].parameters, "120000") &&
		   strstr(d[9].parameters, "缺省 2000") &&
		   strstr(d[9].parameters, "再派"),
		   "task-schema-wait-respawn");
		OK(!strcmp(d[10].name, "recall") &&
		   strstr(d[10].parameters, "layer"), "recall-tenth-def");
		OK(occ_tool_is_known("task") && occ_tool_is_known("recall") &&
		   occ_tool_is_known("rm"), "task-on-known");
		/* 无 orch 运行时 → 结构化人话错误（JSON） */
		s = (char *)exec_tool("task",
				      "{\"action\":\"status\",\"task_id\":\"tsk_x\"}");
		OK(exec_rc() != 0 && s && strstr(s, "\"ok\":false") &&
		   strstr(s, "编排未启用"), "task-no-orch");
		/* 坏 JSON 参数 → 人话拒绝（不静默按缺失） */
		s = (char *)exec_tool("task", "{\"action\":");
		OK(exec_rc() != 0 && s && strstr(s, "JSON") &&
		   strstr(s, "参数"), "task-bad-json");
		/* 缺 action / 未知 action */
		s = (char *)exec_tool("task", "{}");
		OK(exec_rc() != 0 && s && strstr(s, "action"), "task-no-action");
		s = (char *)exec_tool("task", "{\"action\":\"fly\"}");
		OK(exec_rc() != 0 && s && strstr(s, "fly") &&
		   strstr(s, "未知 action"), "task-unknown-action");
		/* spawn 边界：缺 brief / brief 非 object / 缺 goal / 缺
		 * fileset / fileset 空数组 / rework_max 越界（R2 上限 1-3） */
		s = (char *)exec_tool("task", "{\"action\":\"spawn\"}");
		OK(exec_rc() != 0 && s && strstr(s, "brief"), "task-spawn-no-brief");
		s = (char *)exec_tool("task", "{\"action\":\"spawn\","
				      "\"brief\":\"不是对象\"}");
		OK(exec_rc() != 0 && s && strstr(s, "brief"), "task-spawn-brief-notobj");
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":{}}");
		OK(exec_rc() != 0 && s && strstr(s, "goal"), "task-spawn-no-goal");
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"做点事\"}}");
		OK(exec_rc() != 0 && s && strstr(s, "fileset"), "task-spawn-no-fileset");
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"做点事\",\"fileset\":[]}}");
		OK(exec_rc() != 0 && s && strstr(s, "空数组"),
		   "task-spawn-empty-fileset");
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"做点事\",\"fileset\":[\"a.c\"],"
				      "\"rework_max\":9}}");
		OK(exec_rc() != 0 && s && strstr(s, "rework_max") &&
		   strstr(s, "越界"), "task-spawn-rework-max-hi");
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"做点事\",\"fileset\":[\"a.c\"],"
				      "\"rework_max\":0}}");
		/* rework_max=0=缺省 2——过参数校验，走到环境检查
		 *（session 缺失——exec_tool 的 ctx 无 session_id） */
		OK(exec_rc() != 0 && s && strstr(s, "会话上下文"),
		   "task-spawn-rework-max-default2");
		/* 清单字段类型错误 → 人话 */
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"做点事\",\"fileset\":[\"a.c\"],"
				      "\"forbidden\":\"不是数组\"}}");
		OK(exec_rc() != 0 && s && strstr(s, "forbidden"),
		   "task-spawn-bad-list");
		/* status/read_result 缺 task_id */
		s = (char *)exec_tool("task", "{\"action\":\"status\"}");
		OK(exec_rc() != 0 && s && strstr(s, "task_id"),
		   "task-status-no-tid");
		s = (char *)exec_tool("task", "{\"action\":\"read_result\"}");
		OK(exec_rc() != 0 && s && strstr(s, "task_id"),
		   "task-readres-no-tid");
		/* return 缺 verdict */
		s = (char *)exec_tool("task",
				      "{\"action\":\"return\",\"task_id\":\"tsk_x\"}");
		OK(exec_rc() != 0 && s && strstr(s, "verdict"),
		   "task-return-no-verdict");
		/* 显式关（OCC_ORCH_TOOLS=0）：回基础 9 件，task 未知 */
		setenv("OCC_ORCH_TOOLS", "0", 1);
		OK(occ_tool_defs(&n) && n == 9 && !occ_tool_is_known("task"),
		   "task-off-explicit-0");
		s = (char *)exec_tool("task",
				      "{\"action\":\"status\",\"task_id\":\"tsk_x\"}");
		OK(exec_rc() != 0 && s && strstr(s, "未知工具"),
		   "task-off-unknown");
		unsetenv("OCC_ORCH_TOOLS");
	}

	/* ======== B5.3 §4.4：task 审计行（DENY/字段/无 prompt；ALLOW 全链
	 * 与 task-return ALLOW 在 test_orch 真 spawn 面断言） ======== */
	{
		g_audit_n = 0;
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"审计探针目标\",\"fileset\":[]}}");
		OK(exec_rc() != 0 && s != NULL,
		   "task-audit-empty-fileset-fails");
		OK(g_audit_n == 1 && audit_find("tool=task args=") &&
		   audit_find("action=spawn") && audit_find("fileset=0") &&
		   audit_find("session=-") && audit_find("prompt_len=0") &&
		   audit_find("reason=nofileset") &&
		   audit_find("result=DENY") && audit_find("danger=W1") &&
		   audit_find("confirm=orch"), "task-audit-nofileset-fields");
		OK(audit_find("id=-"), "task-audit-no-id-dash");
		OK(!audit_find("审计探针目标"), "task-audit-no-prompt-text");
		/* 无 session 上下文（参数齐）→ reason=eargs */
		g_audit_n = 0;
		s = (char *)exec_tool("task",
				      "{\"action\":\"spawn\",\"brief\":"
				      "{\"goal\":\"审计探针目标\","
				      "\"fileset\":[\"a.c\"]}}");
		OK(exec_rc() != 0 && audit_find("tool=task args=") &&
		   audit_find("reason=eargs") &&
		   audit_find("fileset=1"), "task-audit-eargs");
		/* task-return：不存在的任务 → 单独一行 DENY（status=-） */
		g_audit_n = 0;
		s = (char *)exec_tool("task",
				      "{\"action\":\"return\","
				      "\"task_id\":\"tsk_none\","
				      "\"verdict\":\"认可\"}");
		OK(exec_rc() != 0 && g_audit_n == 1,
		   "task-return-audit-one-row");
		OK(audit_find("tool=task-return args=") &&
		   audit_find("action=return") && audit_find("id=tsk_none") &&
		   audit_find("status=-") && audit_find("result=DENY") &&
		   audit_find("danger=W1") && audit_find("confirm=orch"),
		   "task-return-audit-fields");
		OK(!audit_find("认可"), "task-return-audit-no-verdict-text");
	}

	/* ======== O-17：rm/mv/mkdir 端到端（宿主面；w2=NULL 嵌入面——
	 * 域外由 write_guard 硬拒；W2 分类/确认面见 test_w2gate） ======== */
	{
		struct stat st;
		char p[600], p2[600];
		char *t;

		snprintf(p, sizeof(p), "%s/o17.txt", tmpdir);
		/* write 建 → rm 删 → 无 */
		wfile("o17.txt", "dome");
		s = (char *)exec_tool("rm", "{\"path\":\"o17.txt\"}");
		OK(exec_rc() == 0 && s && strstr(s, "已删除"), "o17-rm-file");
		OK(stat(p, &st) != 0, "o17-rm-file-gone");
		/* rm 不存在 → 人话报错 */
		s = (char *)exec_tool("rm", "{\"path\":\"o17.txt\"}");
		OK(exec_rc() != 0 && s && strstr(s, "不存在"),
		   "o17-rm-missing");
		/* mkdir -p 递归 → 有；幂等 */
		s = (char *)exec_tool("mkdir",
				      "{\"path\":\"o17sub/deep/dir\"}");
		OK(exec_rc() == 0 && s && strstr(s, "已创建"), "o17-mkdir-p");
		snprintf(p, sizeof(p), "%s/o17sub/deep/dir", tmpdir);
		OK(stat(p, &st) == 0 && S_ISDIR(st.st_mode),
		   "o17-mkdir-exists");
		s = (char *)exec_tool("mkdir",
				      "{\"path\":\"o17sub/deep/dir\"}");
		OK(exec_rc() == 0, "o17-mkdir-idempotent");
		/* rm 空目录 → ok；非空目录 → 人话（v1 诚实限制） */
		s = (char *)exec_tool("rm", "{\"path\":\"o17sub/deep/dir\"}");
		OK(exec_rc() == 0 && s && strstr(s, "空目录"),
		   "o17-rm-empty-dir");
		s = (char *)exec_tool("rm", "{\"path\":\"o17sub\"}");
		OK(exec_rc() != 0 && s && strstr(s, "非空目录"),
		   "o17-rm-nonempty-dir");
		/* mv 改名 → 旧无新有；内容随迁；不覆盖已有目标 */
		wfile("o17old.txt", "moved");
		s = (char *)exec_tool("mv",
				      "{\"src\":\"o17old.txt\","
				      "\"dst\":\"o17new.txt\"}");
		OK(exec_rc() == 0 && s && strstr(s, "已移动"), "o17-mv-rename");
		snprintf(p, sizeof(p), "%s/o17old.txt", tmpdir);
		snprintf(p2, sizeof(p2), "%s/o17new.txt", tmpdir);
		OK(stat(p, &st) != 0, "o17-mv-old-gone");
		t = rfile("o17new.txt");
		OK(t && strcmp(t, "moved") == 0, "o17-mv-content");
		free(t);
		s = (char *)exec_tool("mv",
				      "{\"src\":\"o17new.txt\","
				      "\"dst\":\"o17new.txt\"}");
		OK(exec_rc() != 0 && s && strstr(s, "已存在"),
		   "o17-mv-no-overwrite");
		/* 域外（w2=NULL 嵌入面）：write_guard 硬拒（~/.occ 同拒） */
		s = (char *)exec_tool("rm", "{\"path\":\"/etc/hosts\"}");
		OK(exec_rc() != 0 && s && strstr(s, "越界"), "o17-rm-etc-no");
		s = (char *)exec_tool("mkdir", "{\"path\":\"/etc/o17x\"}");
		OK(exec_rc() != 0 && s && strstr(s, "越界"),
		   "o17-mkdir-etc-no");
		{
			const char *home = getenv("HOME");

			if (home && home[0]) {
				char args[600];

				snprintf(args, sizeof(args),
					 "{\"path\":\"%s/.occ/o17db\"}", home);
				s = (char *)exec_tool("rm", args);
				OK(exec_rc() != 0 && s && strstr(s, "越界"),
				   "o17-rm-homeocc-no");
			}
		}
	}

	/* ---- P-31：子任务 fileset 写面强制（env 注入面=orch spawn） ---- */
	{
		char p1[600], p2[600], p3[600], args[1300];

		snprintf(p1, sizeof(p1), "%s/p31_ok.txt", tmpdir);
		snprintf(p2, sizeof(p2), "%s/p31_out.txt", tmpdir);
		snprintf(p3, sizeof(p3), "%s/p31_dir_ok", tmpdir);
		/* env=多条 \n 分隔（文件 p1+目录 p3 声明）；p2 未声明 */
		{
			char fenv[1300];

			snprintf(fenv, sizeof(fenv), "%s\n%s", p1, p3);
			setenv("OCC_TASK_FILESET", fenv, 1);
		}
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"x\"}", p1);
		s = (char *)exec_tool("write", args);
		OK(exec_rc() == 0, "p31-write-declared-ok");
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s/p31_sub.txt\",\"content\":\"x\"}",
			 p3);
		s = (char *)exec_tool("write", args);
		OK(exec_rc() == 0, "p31-write-declared-subtree-ok");
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"x\"}", p2);
		s = (char *)exec_tool("write", args);
		OK(exec_rc() != 0 && s && strstr(s, "fileset"),
		   "p31-write-undeclared-deny");
		snprintf(args, sizeof(args), "{\"path\":\"%s\"}", p2);
		s = (char *)exec_tool("mkdir", args);
		OK(exec_rc() != 0 && s && strstr(s, "fileset"),
		   "p31-mkdir-undeclared-deny");
		s = (char *)exec_tool("rm", args);
		OK(exec_rc() != 0 && s && strstr(s, "fileset"),
		   "p31-rm-undeclared-deny");
		snprintf(args, sizeof(args),
			 "{\"src\":\"%s\",\"dst\":\"%s\"}", p1, p2);
		s = (char *)exec_tool("mv", args);
		OK(exec_rc() != 0 && s && strstr(s, "fileset"),
		   "p31-mv-dst-undeclared-deny");
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"oldString\":\"x\","
			 "\"newString\":\"y\"}", p1);
		s = (char *)exec_tool("edit", args);
		OK(exec_rc() == 0, "p31-edit-declared-ok");
		/* 无 env=零扰动（主会话面不受限） */
		unsetenv("OCC_TASK_FILESET");
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"x\"}", p2);
		s = (char *)exec_tool("write", args);
		OK(exec_rc() == 0, "p31-noenv-unrestricted");
	}

	occ_tool_result_free(&g_res);
	{
		char cmd[300];

		snprintf(cmd, sizeof(cmd), "rm -rf %.240s", tmpdir);
		if (system(cmd)) {
			/* 清理失败不影响判定 */
		}
	}
	printf("test_tools: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
