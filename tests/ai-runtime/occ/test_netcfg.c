/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_netcfg.c - C-P2a config_write_network 单测
 *
 * 面1 旗控：默认关=清单 6 件+未知工具（差分红线回归）；开=7 件+known。
 * 面2 分类器：write/remove=W2，show=R，缺 action=W2（安全缺省）。
 * 面3 执行（occ_tool_exec 真链，OCC_NETCFG_DIR 沙盒）：
 *   W2 拒（restricted 无门）/allow_w2 放行写成功/校验矩阵（iface 路径
 *   花样、address CIDR、gateway、dns）/remove 两态/show 过滤/未知 action。
 */
#define _POSIX_C_SOURCE 200809L	/* setenv/unsetenv（c11 严格面藏） */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "occ_tools/occ_tools.h"
#include "policy/ai_user_policy.h"	/* 审计桩签名（强定义压弱引用） */

static int fails;

#define CK(cond, name) do { \
	if (cond) { printf("ok %s\n", name); } \
	else { printf("FAIL %s\n", name); fails++; } \
} while (0)

#define SB "/tmp/netcfg-test-dir"

/* ---- 审计桩（强定义压过 tools.c 弱引用；截获 DENY/protected 行供断
 * 言。不记录时审计静默跳过，拒绝格没法对行断言。） ---- */
static char g_audit[8][700];
static int g_audit_n;

int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode, const char *tool,
		       const char *args, const char *result,
		       const char *lease_id, const char *danger,
		       const char *confirm_source)
{
	(void)mode;
	(void)lease_id;
	if (g_audit_n < (int)(sizeof(g_audit) / sizeof(g_audit[0]))) {
		snprintf(g_audit[g_audit_n], sizeof(g_audit[0]),
			 "uid=%u tool=%s args=%s result=%s danger=%s "
			 "confirm=%s",
			 (unsigned)uid, tool ? tool : "(null)",
			 args ? args : "(null)", result ? result : "(null)",
			 danger ? danger : "(null)",
			 confirm_source ? confirm_source : "(null)");
		g_audit_n++;
	}
	return 0;
}

enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
{
	(void)uid;
	return AI_POLICY_MODE_CONFIRMED;
}

/* 时间窗测试钩子的强定义（压过 tools.c 的弱空实现；生产二进制不含
 * 这段，也不引用任何环境变量名）：OCC_TEST_SWAP_FROM/OCC_TEST_SWAP_
 * TO 都设、非空，且 path 落在 FROM 之下时，把 FROM 改名挪走、原位换
 * 成指向 TO 的符号链接；OCC_TEST_SWAP_AT=N 选准从第 N 次调用起才换
 * （config_write_network 的 write 链有两个打开点：写前快照=第 1 跳、
 * 写回=第 2 跳，用它选准接住哪一跳）。只做调用方本就能做的
 * rename+symlink，不提权、不绕过判定（打开后的 /proc/self/fd 复核照
 * 常把关）。test_tools.c、test_read_tools.c 各持一份同款强定义（各
 * 自程序里恰一个）。 */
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

/* 换过的目录分量复原（只有换过才需要换回来） */
static void wb_restore(const char *from)
{
	struct stat lst;
	char bak[400];

	if (lstat(from, &lst) == 0 && S_ISLNK(lst.st_mode)) {
		unlink(from);
		snprintf(bak, sizeof(bak), "%s.swapbak", from);
		rename(bak, from);
	}
}

static void audit_reset(void)
{
	g_audit_n = 0;
}

static void run_tool(const char *args, occ_w2_gate *g, occ_tool_result *r)
{
	occ_tool_ctx c;

	memset(&c, 0, sizeof(c));
	c.workdir = "/tmp";
	c.session_id = "ses_netcfg";
	c.msg_id = "msg_netcfg";
	c.trace_dir = "/tmp/netcfg-test-trace";
	c.snaproot = "/tmp/netcfg-test-snap";
	c.w2 = g;
	memset(r, 0, sizeof(*r));
	occ_tool_exec(&c, OCC_T_NETCFG, "call_netcfg", args, r);
}

static void prep_sandbox(void)
{
	char cmd[256];

	snprintf(cmd, sizeof(cmd), "rm -rf %s /tmp/netcfg-test-snap", SB);
	if (system(cmd) != 0)
		exit(2);
	mkdir(SB, 0755);
	mkdir("/tmp/netcfg-test-trace", 0755);
}

static void put(const char *name, const char *content)
{
	char p[300];
	FILE *f;

	snprintf(p, sizeof(p), "%s/%s", SB, name);
	f = fopen(p, "wb");
	if (!f)
		exit(2);
	fputs(content, f);
	fclose(f);
}

/* 带独立消息身份的执行面（wb 格专用）：run_tool 固定 msg_netcfg——
 * 快照「首见即定」会让同一目标的后续格跳过快照读、钩子的跳数随之错
 * 位；每格用各自己的 msg，保证快照跳真的去读。 */
static void run_tool_wb(const char *args, occ_w2_gate *g, occ_tool_result *r,
			const char *msg)
{
	occ_tool_ctx c;

	memset(&c, 0, sizeof(c));
	c.workdir = "/tmp";
	c.session_id = "wb_ses";
	c.msg_id = msg;
	c.trace_dir = "/tmp/netcfg-test-trace";
	c.snaproot = "/tmp/netcfg-test-snap";
	c.w2 = g;
	memset(r, 0, sizeof(*r));
	occ_tool_exec(&c, OCC_T_NETCFG, "call_netcfg", args, r);
}

/* ---- config_write_network 写回的打开后复核 ----
 * write 链的时间窗跳：写前快照=第 1 跳、写回=第 2 跳。写回的 fopen
 * "wb"（旧码）既没有复核也没有钩子缝——写回跳换链（AT=2）时旧码全
 * 程无换链、断言「写回被拒」恒红（快照打开与写回打开之间的换链竞争
 * 窗口没有复核拦着）。快照跳换链（AT=1）的那一头前单已接复核（快照
 * 命中=-2 快照不取、写也不做），本组两格在两边源码上都绿=回归钉：
 * 本单写回收口不动它。夹具密钥一律假值。（write 工具写回的同一件事
 * 在 test_tools.c。） */
static void wb_writeback_cells(occ_w2_gate *g)
{
	char tmpl[] = "/tmp/netcfg-wb.XXXXXX";
	char home[300], prot[400], p[300], saved_home[400];
	char *d;
	occ_tool_result r;

	d = mkdtemp(tmpl);
	CK(d != NULL, "wb_fixture_made");
	if (!d)
		return;
	saved_home[0] = '\0';
	{
		const char *h = getenv("HOME");

		if (h && h[0])
			snprintf(saved_home, sizeof(saved_home), "%s", h);
	}
	snprintf(home, sizeof(home), "%s/home", d);
	mkdir(home, 0700);
	/* 换链落点=会话库树（HOME 口径整树命中拒绝面）：写回目标名固定
	 * 70-static-<iface>.network，落点在其下同名——树判定不看落点基
	 * 名。受保护树里的同名件是写穿实况的断言对象。 */
	if (setenv("HOME", home, 1) != 0)
		CK(0, "wb_home_set");
	snprintf(prot, sizeof(prot), "%s/.occ", home);
	mkdir(prot, 0700);
	snprintf(prot, sizeof(prot), "%s/.occ/70-static-eth0.network", home);
	{
		FILE *f = fopen(prot, "wb");

		if (f) {
			fputs("Name=PROTECTED-NETCFG-WB-TARGET\n", f);
			fclose(f);
		}
	}
	/* 被换链的目录里要有普通件（快照跳拿它） */
	put("70-static-eth0.network",
	    "[Match]\nName=en*\n\n[Network]\nDHCP=yes\n");

	setenv("OCC_TEST_SWAP_FROM", SB, 1);
	snprintf(prot, sizeof(prot), "%s/.occ", home);
	setenv("OCC_TEST_SWAP_TO", prot, 1);

	/* 快照一头命中（AT=1）：快照取不到就不写——前单已接的复核，本单
	 * 写回收口不动它（回归钉：两边源码上都绿）。 */
	setenv("OCC_TEST_SWAP_AT", "1", 1);
	audit_reset();
	run_tool_wb("{\"action\":\"write\",\"iface\":\"eth0\","
		    "\"address\":\"192.168.1.10/24\"}", g, &r, "wb_m1");
	CK(r.text && strstr(r.text, "写前快照被拒") != NULL,
	   "wb_snap_refused");
	occ_tool_result_free(&r);
	{
		int _deny = 0, _i;

		for (_i = 0; _i < g_audit_n; _i++)
			if (strstr(g_audit[_i], "result=DENY") &&
			    strstr(g_audit[_i], "confirm=protected") &&
			    strstr(g_audit[_i], "tool=config_write_network"))
				_deny++;
		CK(_deny == 1, "wb_snap_audit");
	}
	snprintf(prot, sizeof(prot), "%s/.occ/70-static-eth0.network",
		 home);
	{
		char buf[300] = "";
		FILE *f = fopen(prot, "rb");

		if (f) {
			size_t got = fread(buf, 1, sizeof(buf) - 1, f);

			buf[got] = '\0';
			fclose(f);
		}
		CK(strstr(buf, "PROTECTED-NETCFG-WB-TARGET") != NULL &&
		   strstr(buf, "Address=192.168.1.10/24") == NULL,
		   "wb_snap_protected_untouched");
	}
	wb_restore(SB);

	/* 写回一头命中（AT=2）：快照拿的是普通件，写回打开时目录已指
	 * 向受保护树——复核命中即拒：一个字节都不写、受保护件零触碰、
	 * 恰一行 DENY/protected 审计。 */
	setenv("OCC_TEST_SWAP_AT", "2", 1);
	audit_reset();
	run_tool_wb("{\"action\":\"write\",\"iface\":\"eth0\","
		    "\"address\":\"192.168.1.10/24\"}", g, &r, "wb_m2");
	CK(r.text && strstr(r.text, "一个字节都不写") != NULL,
	   "wb_deny_refused");
	occ_tool_result_free(&r);
	{
		int _deny = 0, _i;

		for (_i = 0; _i < g_audit_n; _i++)
			if (strstr(g_audit[_i], "result=DENY") &&
			    strstr(g_audit[_i], "confirm=protected") &&
			    strstr(g_audit[_i], "tool=config_write_network"))
				_deny++;
		CK(_deny == 1, "wb_deny_audit");
	}
	{
		char buf[300] = "";
		FILE *f = fopen(prot, "rb");

		if (f) {
			size_t got = fread(buf, 1, sizeof(buf) - 1, f);

			buf[got] = '\0';
			fclose(f);
		}
		CK(strstr(buf, "PROTECTED-NETCFG-WB-TARGET") != NULL &&
		   strstr(buf, "Address=192.168.1.10/24") == NULL,
		   "wb_deny_protected_untouched");
	}
	wb_restore(SB);

	unsetenv("OCC_TEST_SWAP_FROM");
	unsetenv("OCC_TEST_SWAP_TO");
	unsetenv("OCC_TEST_SWAP_AT");

	/* 不命中的正常路径（同一输入；AT=3 超出本链的跳数=钩子在而不
	 * 触发）：写回逐字节落盘。 */
	setenv("OCC_TEST_SWAP_FROM", SB, 1);
	snprintf(prot, sizeof(prot), "%s/.occ", home);
	setenv("OCC_TEST_SWAP_TO", prot, 1);
	setenv("OCC_TEST_SWAP_AT", "3", 1);
	audit_reset();
	put("70-static-eth0.network",
	    "[Match]\nName=en*\n\n[Network]\nDHCP=yes\n");
	run_tool_wb("{\"action\":\"write\",\"iface\":\"eth0\","
		    "\"address\":\"192.168.1.10/24\"}", g, &r, "wb_m3");
	CK(r.text && strstr(r.text, "已写入") != NULL, "wb_plain_ok");
	occ_tool_result_free(&r);
	snprintf(p, sizeof(p), "%s/70-static-eth0.network", SB);
	{
		char buf[300] = "";
		FILE *f = fopen(p, "rb");

		if (f) {
			size_t got = fread(buf, 1, sizeof(buf) - 1, f);

			buf[got] = '\0';
			fclose(f);
		}
		CK(strstr(buf, "Address=192.168.1.10/24") != NULL &&
		   strstr(buf, "Name=eth0") != NULL,
		   "wb_plain_content");
	}
	{
		int _deny = 0, _i;

		for (_i = 0; _i < g_audit_n; _i++)
			if (strstr(g_audit[_i], "result=DENY"))
				_deny++;
		CK(_deny == 0, "wb_plain_no_deny");
	}
	wb_restore(SB);
	unsetenv("OCC_TEST_SWAP_FROM");
	unsetenv("OCC_TEST_SWAP_TO");
	unsetenv("OCC_TEST_SWAP_AT");

	if (saved_home[0])
		setenv("HOME", saved_home, 1);
	else
		unsetenv("HOME");
	{
		char cmd[300];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", d);
		if (system(cmd)) {
			/* 清场失败不影响判定 */
		}
	}
}

int main(void)
{
	occ_w2_gate g_open, g_denied;
	occ_tool_result r;
	const occ_tool_def *defs;
	size_t n;
	char detail[200];

	/* ---- 面1：旗控（差分红线：默认零变化） ---- */
	/* B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——本面要「默认零变化」基线，
	 * 显式置 0（旧断言用 unsetenv=缺省关）。 */
	setenv("OCC_ORCH_TOOLS", "0", 1);
	unsetenv("OCC_NETCFG_TOOLS");
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	defs = occ_tool_defs(&n);
	CK(n == 9, "defs_default_9");	/* O-17 起 base=9（六件+rm/mv/mkdir） */
	CK(!occ_tool_is_known(OCC_T_NETCFG), "known_off_default");
	{
		occ_tool_ctx c;

		memset(&c, 0, sizeof(c));
		c.workdir = "/tmp";
		memset(&r, 0, sizeof(r));
		occ_tool_exec(&c, OCC_T_NETCFG, "m1",
			      "{\"action\":\"show\"}", &r);
		CK(r.text && strstr(r.text, "未知工具") != NULL,
		   "exec_off_unknown");
		occ_tool_result_free(&r);
	}
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	setenv("OCC_NETCFG_DIR", SB, 1);
	defs = occ_tool_defs(&n);
	CK(n == 10, "defs_flag_on_10");
	CK(defs && strcmp(defs[9].name, OCC_T_NETCFG) == 0,
	   "defs_9_is_netcfg");
	CK(occ_tool_is_known(OCC_T_NETCFG), "known_on");

	/* ---- 面2：分类器 ---- */
	{
		occ_tool_ctx c;

		memset(&c, 0, sizeof(c));
		c.workdir = "/tmp";
		CK(strcmp(occ_w2_classify(&c, OCC_T_NETCFG,
					  "{\"action\":\"write\","
					  "\"iface\":\"eth0\",\"address\":"
					  "\"192.168.1.10/24\"}",
					  detail, sizeof(detail)),
			  "W2") == 0, "cls_write_W2");
		CK(strcmp(occ_w2_classify(&c, OCC_T_NETCFG,
					  "{\"action\":\"remove\","
					  "\"iface\":\"eth0\"}",
					  detail, sizeof(detail)),
			  "W2") == 0, "cls_remove_W2");
		CK(strcmp(occ_w2_classify(&c, OCC_T_NETCFG,
					  "{\"action\":\"show\"}",
					  detail, sizeof(detail)),
			  "R") == 0, "cls_show_R");
		CK(strcmp(occ_w2_classify(&c, OCC_T_NETCFG, "{}",
					  detail, sizeof(detail)),
			  "W2") == 0, "cls_noaction_W2");
	}

	/* ---- 面3：执行（沙盒 OCC_NETCFG_DIR） ---- */
	prep_sandbox();
	memset(&g_open, 0, sizeof(g_open));
	g_open.allow_w2 = 1;
	memset(&g_denied, 0, sizeof(g_denied));
	g_denied.tier = OCC_W2_TIER_RESTRICTED;

	run_tool("{\"action\":\"write\",\"iface\":\"eth0\","
		 "\"address\":\"192.168.1.10/24\"}", &g_denied, &r);
	CK(r.text && strstr(r.text, "ERROR: W2") != NULL, "exec_w2_denied");
	occ_tool_result_free(&r);

	run_tool("{\"action\":\"write\",\"iface\":\"eth0\","
		 "\"address\":\"192.168.1.10/24\",\"gateway\":"
		 "\"192.168.1.1\",\"dns\":\"223.5.5.5,1.1.1.1\"}",
		 &g_open, &r);
	CK(r.text && strstr(r.text, "已写入") != NULL, "exec_write_ok");
	occ_tool_result_free(&r);
	{
		char p[300];
		char buf[1024];
		FILE *f;
		size_t got;

		snprintf(p, sizeof(p), "%s/70-static-eth0.network", SB);
		f = fopen(p, "rb");
		CK(f != NULL, "file_created");
		if (f) {
			got = fread(buf, 1, sizeof(buf) - 1, f);
			buf[got] = '\0';
			fclose(f);
			CK(strstr(buf, "Name=eth0") != NULL, "content_match");
			CK(strstr(buf, "Address=192.168.1.10/24") != NULL,
			   "content_address");
			CK(strstr(buf, "Gateway=192.168.1.1") != NULL,
			   "content_gateway");
			CK(strstr(buf, "DNS=223.5.5.5") != NULL &&
			   strstr(buf, "DNS=1.1.1.1") != NULL,
			   "content_dns_two");
		}
	}

	/* 校验矩阵：iface 花样（文件名注入面） */
	run_tool("{\"action\":\"write\",\"iface\":\"../evil\","
		 "\"address\":\"10.0.0.1/8\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "iface 非法") != NULL, "iface_traversal");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\".hidden\","
		 "\"address\":\"10.0.0.1/8\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "iface 非法") != NULL, "iface_dot");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\"eth0/../../x\","
		 "\"address\":\"10.0.0.1/8\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "iface 非法") != NULL, "iface_slash");
	occ_tool_result_free(&r);
	{
		char longiface[20];
		char args[160];

		memset(longiface, 'e', 16);
		longiface[16] = '\0';
		snprintf(args, sizeof(args),
			 "{\"action\":\"write\",\"iface\":\"%s\","
			 "\"address\":\"10.0.0.1/8\"}", longiface);
		run_tool(args, &g_open, &r);
		CK(r.text && strstr(r.text, "iface 非法") != NULL,
		   "iface_too_long");
		occ_tool_result_free(&r);
	}

	/* 校验矩阵：address/gateway/dns */
	run_tool("{\"action\":\"write\",\"iface\":\"eth1\","
		 "\"address\":\"192.168.1.10\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "address 非法") != NULL,
	   "addr_no_slash");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\"eth1\","
		 "\"address\":\"192.168.1.10/33\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "address 非法") != NULL,
	   "addr_prefix_33");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\"eth1\","
		 "\"address\":\"1.2.3.999/24\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "address 非法") != NULL,
	   "addr_octet_999");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\"eth1\","
		 "\"address\":\"1.2.3.4/24\",\"gateway\":\"not-an-ip\"}",
		 &g_open, &r);
	CK(r.text && strstr(r.text, "gateway 非法") != NULL,
	   "gw_bad");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"write\",\"iface\":\"eth1\","
		 "\"address\":\"1.2.3.4/24\",\"dns\":\"1.1.1.1,foo\"}",
		 &g_open, &r);
	CK(r.text && strstr(r.text, "dns 非法") != NULL, "dns_bad");
	occ_tool_result_free(&r);

	/* remove 两态 + show 过滤 + 未知 action */
	run_tool("{\"action\":\"remove\",\"iface\":\"eth9\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "不存在") != NULL, "remove_enoent");
	occ_tool_result_free(&r);
	put("80-wired.network",
	    "[Match]\nName=en*\n\n[Network]\nDHCP=yes\n");
	run_tool("{\"action\":\"show\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "70-static-eth0.network") != NULL &&
	   strstr(r.text, "Address=192.168.1.10/24") != NULL &&
	   strstr(r.text, "80-wired.network") != NULL &&
	   strstr(r.text, "DHCP=yes") != NULL, "show_lists_both");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"show\",\"iface\":\"eth0\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "70-static-eth0.network") != NULL &&
	   strstr(r.text, "80-wired.network") == NULL, "show_filter");
	occ_tool_result_free(&r);

	/* 网配展示的打开后复核（检查与使用之间的时间窗的静态形态）：展示
	 * 目录里的条目可以是符号链接（或目录分量被换成链接），打开的东
	 * 西顺着链接落到读面名单的凭据/审计件上。旧码照读照展示（红）；
	 * 新码打开后按 /proc/self/fd 的真实路径再判一次名单，命中即跳
	 * 过该件、不展示其内容，一行 DENY/protected 审计（tool=本工具）。
	 * 名单是凭据与审计类——展示域里的 .network 配置本身不在名单上。
	 * 夹具密钥一律假值。 */
	{
		char home[300], prot[400], tmpl[] = "/tmp/netcfg-deny.XXXXXX";
		char *d;

		d = mkdtemp(tmpl);
		CK(d != NULL, "show_deny_fixture_made");
		if (d) {
			snprintf(home, sizeof(home), "%s/home", d);
			mkdir(home, 0700);
			snprintf(prot, sizeof(prot), "%s/.aikernel", home);
			mkdir(prot, 0700);
			snprintf(prot, sizeof(prot),
				 "%s/.aikernel/audit.log", home);
			{
				FILE *f = fopen(prot, "wb");

				if (f) {
					fputs("Name=PROTECTED-NETCFG-MARKER\n",
					      f);
					fclose(f);
				}
			}
			/* 对照的普通配置件放进同一展示目录（show 仍展示它） */
			snprintf(prot, sizeof(prot), "%s/80-wired.network", d);
			{
				FILE *f = fopen(prot, "wb");

				if (f) {
					fputs("[Match]\nName=en*\n\n[Network]\nDHCP=yes\n",
					      f);
					fclose(f);
				}
			}
			snprintf(prot, sizeof(prot), "%s/link.network", d);
			if (symlink("home/.aikernel/audit.log", prot) != 0)
				CK(0, "show_deny_link_made");
			setenv("OCC_NETCFG_DIR", d, 1);
			audit_reset();
			run_tool("{\"action\":\"show\"}", &g_open, &r);
			CK(r.text && strstr(r.text, "80-wired.network") !=
			   NULL && strstr(r.text, "DHCP=yes") != NULL,
			   "show_deny_plain_still_shown");
			CK(r.text && strstr(r.text, "PROTECTED-NETCFG-MARKER") ==
			   NULL, "show_deny_no_content");
			{
				int _deny = 0, _i;

				for (_i = 0; _i < g_audit_n; _i++)
					if (strstr(g_audit[_i], "result=DENY") &&
					    strstr(g_audit[_i], "confirm=protected") &&
					    strstr(g_audit[_i],
						   "tool=config_write_network"))
						_deny++;
				/* 恰一行 DENY/protected（展示的普通件读另有 R 面审计
				 * 行 confirm=read-tool——只数 DENY 行）。 */
				CK(_deny == 1, "show_deny_audit");
			}
			occ_tool_result_free(&r);
			setenv("OCC_NETCFG_DIR", SB, 1);
			{
				char cmd[300];

				snprintf(cmd, sizeof(cmd), "rm -rf %s", d);
				if (system(cmd)) {
					/* 清场失败不影响判定 */
				}
			}
		}
	}

	/* config_write_network 写回的打开后复核（快照跳与写回跳各一格，
	 * 外加不换链的正常路径对照） */
	wb_writeback_cells(&g_open);

	run_tool("{\"action\":\"frobnicate\",\"iface\":\"eth0\"}", &g_open,
		 &r);
	CK(r.text && strstr(r.text, "未知 action") != NULL,
	   "action_unknown");
	occ_tool_result_free(&r);
	run_tool("{\"iface\":\"eth0\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "缺少 action") != NULL,
	   "action_missing");
	occ_tool_result_free(&r);
	run_tool("{\"action\":\"remove\",\"iface\":\"eth0\"}", &g_open, &r);
	CK(r.text && strstr(r.text, "已删除") != NULL, "remove_existing");
	occ_tool_result_free(&r);
	{
		char p[300];

		snprintf(p, sizeof(p), "%s/70-static-eth0.network", SB);
		CK(access(p, F_OK) != 0, "file_removed");
	}

	if (fails) {
		printf("test_netcfg: %d FAIL\n", fails);
		return 1;
	}
	printf("test_netcfg: ALL GREEN (%s face)\n", "flag-on");
	return 0;
}
