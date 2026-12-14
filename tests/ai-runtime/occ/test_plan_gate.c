/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_plan_gate.c - B2 §4.3 plan 只读门单测（真 tools.c 执行链）
 *
 * 面1 风险表：occ_tool_effective_risk 全工具矩阵——read/glob/grep/recall
 *   =R；write/edit/rm/mv/mkdir 域内=W1、出域=W2；bash 命令级 W1/W2；
 *   netcfg show=R 其余 W2；task=W1；未知工具=W2（fail-closed）。
 * 面2 覆盖面：遍历 occ_tool_defs() 的 9/11/12 三档清单——plan 下非 R
 *   全部拒绝、R 放行；plan 关闭时默认清单计数不变（请求字节零变化前提）。
 * 面3 副作用：write/edit/rm/mv/mkdir/bash 被拒后目标文件/目录不存在或
 *   内容未变；/unplan（同调用 plan_mode=0）立即成功——证明「是 plan 拦的」。
 * 面4 审计/trace：每次拒绝恰一行 result=DENY confirm=plan（弱符号强定义
 *   桩截获；write 的 content 正文不入审计）；trace JSONL 记 rc=1。
 * 面5 双入口：occ_console_bash（/~ 同源）plan 硬拒、w2==NULL fail-closed
 *   优先、不弹 W2 确认；/su 类比=gate.tier 提权后仍拒；task 子代理入口
 *   按 W1 拒（不会 spawn）。
 *
 * 沙箱：bash 探针用 test_tools 同款 stub（create/destroy/run 直接执行
 * 命令）+ sudo shim；仅本单测，生产路径不变。W6 修正：stub 的 --occ-probe
 * 照现版沙箱回一行机器可读探测（含 --userns——CON-02(d) 起非 root 的
 * bash/console 执行硬要求，缺了工具拒执、两条 unplan 用例红），run 认得
 * --userns（丢参）；程序退出时清掉自己的 /tmp/occ_plan_gate_<pid> 夹具
 * （成功与失败都清；atexit 处理器先 fflush 打印再拆夹具）。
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

#include "occ_tools/occ_tools.h"
#include "policy/ai_user_policy.h"	/* 审计桩签名同源 */

static int fails;

/* B5.3 §4.3：plan 白名单单一函数（occ_tools.h 未列声明——本地 extern） */
int occ_tool_plan_allows(const occ_tool_ctx *ctx, const char *name,
			 const char *args_json);

#define CK(cond, name) do { \
	if (cond) { printf("ok %s\n", name); } \
	else { printf("FAIL %s\n", name); fails++; } \
} while (0)

/* ---- 审计桩：强定义压过 tools.c 弱引用，截获每次裁决 ---- */
static char g_audit[32][1024];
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

enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
{
	(void)uid;
	return AI_POLICY_MODE_CONFIRMED;
}

static void audit_reset(void)
{
	g_audit_n = 0;
	g_audit[0][0] = '\0';
}

/* W2 确认桩：plan 拒必须发生在面板之前——任何调用都算违规 */
static int g_confirm_calls;

static int stub_confirm(void *ud, const char *title, const char *detail)
{
	(void)ud;
	(void)title;
	(void)detail;
	g_confirm_calls++;
	return 1;
}

/* ---- 沙箱 stub（test_tools.c 同款：create/destroy=0，run 直接执行） ----
 * W6：--occ-probe 照现版沙箱（user/ai-runtime/sandbox/aik-sandbox.c）回
 * 一行机器可读探测、退出码 0——非 root 的 bash/console 执行门
 * （occ_tools/sandbox.c:744-748、:1127-1134）在探测输出里 strstr
 * --userns，缺了即拒执（此前桩停在 CON-02(d) 之前，回 usage、无
 * --userns，是 bash-unplan/console-unplan 两条红的根因）；run 分支认得
 * --userns（现版工具非 root 恒传该旗标，丢参即可）。 */
static void write_sandbox_stub(const char *path)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror("stub");
		exit(2);
	}
	fputs("#!/bin/bash\n"
	      "# occ test stub for aik-sandbox (test only)\n"
	      "if [ \"$1\" = \"--occ-probe\" ]; then\n"
	      "  echo 'aik-sandbox --occ-probe: --rw-path=1 --status-fd=1 --userns=1'\n"
	      "  exit 0\n"
	      "fi\n"
	      "if [ $# -eq 0 ]; then\n"
	      "  echo 'usage: stub create|run|destroy [--rw-path P] [--status-fd N] [--userns] -- cmd'\n"
	      "  exit 1\n"
	      "fi\n"
	      "case \"$1\" in\n"
	      "  create|destroy) exit 0 ;;\n"
	      "  run)\n"
	      "    shift; zone=$1; shift\n"
	      "    sfd=\"\"\n"
	      "    while [ $# -gt 0 ]; do\n"
	      "      case \"$1\" in\n"
	      "        --rw-path) shift 2 ;;\n"
	      "        --status-fd) sfd=$2; shift 2 ;;\n"
	      "        --userns) shift ;;\n"
	      "        --) shift; break ;;\n"
	      "        *) shift ;;\n"
	      "      esac\n"
	      "    done\n"
	      "    \"$@\"; rc=$?\n"
	      "    if [ -n \"$sfd\" ]; then\n"
	      "      printf 'AIK-SANDBOX-STATUS v1 phase=child rc=%s\\n' \"$rc\" >&$sfd\n"
	      "    fi\n"
	      "    exit $rc\n"
	      "    ;;\n"
	      "  *) exit 1 ;;\n"
	      "esac\n", f);
	fclose(f);
	chmod(path, 0755);
}

static void write_sudo_shim(const char *dir)
{
	char path[600];
	FILE *f;

	snprintf(path, sizeof(path), "%.560s/sudo", dir);
	f = fopen(path, "wb");
	if (!f) {
		perror("sudo-shim");
		exit(2);
	}
	fputs("#!/bin/sh\n"
	      "# test-only sudo shim (see test_plan_gate.c)\n"
	      "[ \"$1\" = \"-n\" ] && shift\n"
	      "exec \"$@\"\n", f);
	fclose(f);
	chmod(path, 0755);
}

/* ---- 执行夹具 ---- */
static occ_tool_ctx g_ctx;
static char g_wd[512];
static char g_tmp[1024];

/* W6：程序退出时清掉自己的夹具（/tmp/occ_plan_gate_<pid>），成功与失败
 * 都清——此前从不清理，每跑一次在 /tmp 多留一个。C 退出序列先跑 atexit
 * 处理器、后冲刷 stdio，故这里先 fflush 把已打印的（含 FAIL 明细）落盘，
 * 再拆夹具——「失败时先把要打印的都打印完」由此保证。 */
static void cleanup_fixture(void)
{
	char cmd[600];

	if (!g_wd[0])
		return;
	fflush(stdout);
	snprintf(cmd, sizeof(cmd), "rm -rf %s", g_wd);
	if (system(cmd)) {
		/* 清理失败不影响判定（夹具目录可能从未建出）；
		 * system 的返回值按库约定必须被使用——写法同
		 * tests/console/tui/test_shell_pty.c 的夹具清场 */
	}
	g_wd[0] = '\0';
}

static void set_file(const char *path, const char *content)
{
	FILE *f = fopen(path, "wb");

	if (!f) {
		perror(path);
		exit(2);
	}
	fputs(content, f);
	fclose(f);
}

static int file_content_is(const char *path, const char *want)
{
	FILE *f = fopen(path, "rb");
	char buf[256];
	size_t n = 0;

	if (!f)
		return 0;
	n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = '\0';
	return strcmp(buf, want) == 0;
}

static int path_exists(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0;
}

/* 一次工具调用（plan=0/1）；返回 rc，结果文本拷到 text（供断言） */
static int run_tool(int plan, const char *name, const char *args,
		    occ_tool_result *r)
{
	occ_tool_ctx c = g_ctx;
	int rc;

	c.plan_mode = plan;
	memset(r, 0, sizeof(*r));
	rc = occ_tool_exec(&c, name, "call_plan", args, r);
	return rc;
}

static void args_for(const char *name, char *buf, size_t cap)
{
	if (!strcmp(name, OCC_T_READ))
		snprintf(buf, cap, "{\"path\":\"%s/r.txt\"}", g_wd);
	else if (!strcmp(name, OCC_T_GLOB))
		snprintf(buf, cap, "{\"pattern\":\"*.txt\",\"path\":\"%s\"}",
			 g_wd);
	else if (!strcmp(name, OCC_T_GREP))
		snprintf(buf, cap, "{\"pattern\":\"hello-plan\",\"path\":\"%s\"}",
			 g_wd);
	else if (!strcmp(name, OCC_T_RECALL))
		snprintf(buf, cap, "{\"query\":\"plan-probe\"}");
	else if (!strcmp(name, OCC_T_WRITE))
		snprintf(buf, cap,
			 "{\"path\":\"%s/def_write.txt\",\"content\":\"x\"}",
			 g_wd);
	else if (!strcmp(name, OCC_T_EDIT))
		snprintf(buf, cap,
			 "{\"path\":\"%s/def_edit.txt\",\"oldString\":\"old\","
			 "\"newString\":\"new\"}", g_wd);
	else if (!strcmp(name, OCC_T_RM))
		snprintf(buf, cap, "{\"path\":\"%s/def_rm.txt\"}", g_wd);
	else if (!strcmp(name, OCC_T_MV))
		snprintf(buf, cap,
			 "{\"src\":\"%.220s/def_mv_src.txt\","
			 "\"dst\":\"%.220s/def_mv_dst.txt\"}", g_wd, g_wd);
	else if (!strcmp(name, OCC_T_MKDIR))
		snprintf(buf, cap, "{\"path\":\"%s/def_mkdir\"}", g_wd);
	else if (!strcmp(name, OCC_T_BASH))
		snprintf(buf, cap, "{\"command\":\"touch %s/def_bash.txt\"}",
			 g_wd);
	else if (!strcmp(name, OCC_T_NETCFG))
		snprintf(buf, cap,
			 "{\"action\":\"write\",\"iface\":\"eth0\","
			 "\"address\":\"192.168.1.10/24\"}");
	else if (!strcmp(name, OCC_T_TASK))
		snprintf(buf, cap, "{\"action\":\"status\"}");
	else
		snprintf(buf, cap, "{}");
}

static int is_plan_deny(const occ_tool_result *r)
{
	return r->text && strstr(r->text, "DENIED: plan 模式") != NULL;
}

static void risk_case(const char *name, const char *args,
		      const char *want, const char *tag)
{
	occ_tool_ctx c = g_ctx;
	const char *got;

	c.plan_mode = 0;
	got = occ_tool_effective_risk(&c, name, args);
	CK(got && strcmp(got, want) == 0, tag);
	if (!got || strcmp(got, want) != 0)
		printf("  [risk %s] want %s got %s\n", tag, want,
		       got ? got : "(null)");
}

/* 一次拒绝断言：rc=1 + 文案 + 恰一行审计（confirm=plan）+ trace rc=1 */
static void deny_case(const char *tag, const char *name, const char *args)
{
	occ_tool_result r;
	int rc;

	audit_reset();
	rc = run_tool(1, name, args, &r);
	CK(rc == 1 && is_plan_deny(&r), tag);
	CK(g_audit_n == 1, "audit-one-row");
	if (g_audit_n == 1)
		CK(strstr(g_audit[0], " result=DENY ") &&
		   strstr(g_audit[0], " confirm=plan"), "audit-deny-plan");
	if (r.text)
		printf("  [%s] %.120s\n", tag, r.text);
	occ_tool_result_free(&r);
}

/* trace 最后一行含 needle（NULL=不查） */
static int trace_last_has(const char *needle)
{
	char path[600], line[4096], last[4096];
	FILE *f;

	snprintf(path, sizeof(path), "%.480s/ses_plan_gate.jsonl",
		 g_ctx.trace_dir ? g_ctx.trace_dir : "");
	f = fopen(path, "r");
	if (!f)
		return 0;
	last[0] = '\0';
	while (fgets(line, sizeof(line), f))
		snprintf(last, sizeof(last), "%s", line);
	fclose(f);
	return last[0] && (!needle || strstr(last, needle));
}

int main(void)
{
	const occ_tool_def *defs;
	size_t n = 0, i;
	char args[1024];
	char p[600];
	int rc;
	occ_tool_result r;
	occ_w2_gate gate;

	printf("== B2 plan gate (occ_tool_effective_risk / double entry) ==\n");
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");

	snprintf(g_wd, sizeof(g_wd), "/tmp/occ_plan_gate_%d", (int)getpid());
	snprintf(g_tmp, sizeof(g_tmp), "%.900s/tmp", g_wd);
	atexit(cleanup_fixture);	/* W6：任何退出路径都清自己的夹具 */
	if (mkdir(g_wd, 0755) != 0 || mkdir(g_tmp, 0755) != 0) {
		perror("fixture");
		return 1;
	}
	{
		char stub[600], shim[600], npath[1024];
		const char *old;

		snprintf(stub, sizeof(stub), "%.560s/stub-sb.sh", g_tmp);
		snprintf(shim, sizeof(shim), "%.560s/shim", g_tmp);
		write_sandbox_stub(stub);
		if (mkdir(shim, 0700) != 0 && errno != EEXIST) {
			perror("shim");
			return 1;
		}
		write_sudo_shim(shim);
		old = getenv("PATH");
		snprintf(npath, sizeof(npath), "%s:%s", shim,
			 old ? old : "/usr/bin:/bin");
		setenv("PATH", npath, 1);
		setenv("OCC_SANDBOX_BIN", stub, 1);
		occ_sandbox_probe_cache_reset();
	}
	memset(&g_ctx, 0, sizeof(g_ctx));
	g_ctx.workdir = g_wd;
	g_ctx.session_id = "ses_plan_gate";
	g_ctx.msg_id = "msg_plan_gate";
	g_ctx.trace_dir = g_tmp;
	g_ctx.snaproot = g_tmp;

	/* R 面夹具：read/glob/grep 可命中 */
	snprintf(p, sizeof(p), "%s/r.txt", g_wd);
	set_file(p, "hello-plan\n");

	/* ---- 面1：风险表单一真源 ---- */
	risk_case(OCC_T_READ, "{\"path\":\"r.txt\"}", "R", "risk_read_R");
	risk_case(OCC_T_GLOB, "{\"pattern\":\"*\"}", "R", "risk_glob_R");
	risk_case(OCC_T_GREP, "{\"pattern\":\"x\"}", "R", "risk_grep_R");
	/* B4 §D：recall 仅在 ORCH||RECALL 开关打开时 R；关闭 W2 fail-closed */
	setenv("OCC_RECALL_TOOL", "1", 1);
	setenv("OCC_ORCH_TOOLS", "0", 1);	/* 隔离 ORCH 对 recall 的联开 */
	risk_case(OCC_T_RECALL, "{\"query\":\"x\"}", "R", "risk_recall_R");
	unsetenv("OCC_RECALL_TOOL");
	risk_case(OCC_T_RECALL, "{\"query\":\"x\"}", "W2",
		  "risk_recall_off_W2");
	unsetenv("OCC_ORCH_TOOLS");		/* 复位缺省（开） */
	risk_case(OCC_T_WRITE, "{\"path\":\"w.txt\",\"content\":\"x\"}",
		  "W1", "risk_write_w1");
	risk_case(OCC_T_EDIT, "{\"path\":\"e.txt\"}", "W1",
		  "risk_edit_w1");
	risk_case(OCC_T_RM, "{\"path\":\"r.txt\"}", "W1", "risk_rm_w1");
	risk_case(OCC_T_MV, "{\"src\":\"a\",\"dst\":\"b\"}", "W1",
		  "risk_mv_w1");
	risk_case(OCC_T_MKDIR, "{\"path\":\"d\"}", "W1",
		  "risk_mkdir_w1");
	risk_case(OCC_T_BASH, "{\"command\":\"echo hi\"}", "W1",
		  "risk_bash_w1");
	risk_case(OCC_T_BASH, "{\"command\":\"mkfs.ext4 /dev/sda1\"}", "W2",
		  "risk_bash_w2_table");
	risk_case(OCC_T_BASH, "{\"command\":\"a && b && c\"}", "W2",
		  "risk_bash_w2_paste");
	risk_case(OCC_T_NETCFG, "{\"action\":\"show\"}", "R",
		  "risk_netcfg_show_R");
	risk_case(OCC_T_NETCFG, "{\"action\":\"write\"}", "W2",
		  "risk_netcfg_write_w2");
	risk_case(OCC_T_TASK, "{\"action\":\"status\"}", "W1",
		  "risk_task_w1");
	risk_case("bogus_tool", "{}", "W2", "risk_unknown_w2");
	/* 出域：occ_write_target_ok 面（~/.occ 恒拒；/etc 出域） */
	risk_case(OCC_T_WRITE, "{\"path\":\"/etc/passwd\"}", "W2",
		  "risk_write_outzone_w2");
	risk_case(OCC_T_EDIT, "{\"path\":\"/etc/passwd\"}", "W2",
		  "risk_edit_outzone_w2");
	risk_case(OCC_T_RM, "{\"path\":\"/etc/passwd\"}", "W2",
		  "risk_rm_outzone_w2");
	risk_case(OCC_T_MKDIR, "{\"path\":\"/etc/plan_gate\"}", "W2",
		  "risk_mkdir_outzone_w2");
	{
		const char *home = getenv("HOME");

		if (home && home[0]) {
			char occp[600];

			snprintf(occp, sizeof(occp), "%s/.occ/x", home);
			snprintf(args, sizeof(args), "{\"path\":\"%s\"}", occp);
			risk_case(OCC_T_WRITE, args, "W2",
				  "risk_write_home_occ_w2");
		}
	}

	/* ---- 面2：occ_tool_defs 全覆盖 + plan 关闭清单零变化 ---- */
	/* B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——本面要「基础 9 件」基线，
	 * 显式置 0（旧断言用的是 unsetenv=缺省关，新语义下缺省=开）。 */
	setenv("OCC_ORCH_TOOLS", "0", 1);
	unsetenv("OCC_NETCFG_TOOLS");
	defs = occ_tool_defs(&n);
	CK(n == 9, "defs-default-9");
	for (i = 0; i < n; i++) {
		occ_tool_ctx c = g_ctx;
		const char *risk;

		c.plan_mode = 0;
		args_for(defs[i].name, args, sizeof(args));
		risk = occ_tool_effective_risk(&c, defs[i].name, args);
		CK(risk && (!strcmp(risk, "R") || !strcmp(risk, "W1") ||
			    !strcmp(risk, "W2")), "defs-risk-valid");
	}
	setenv("OCC_ORCH_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 11, "defs-orch-11");
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 12, "defs-netcfg-12");

	/* 每件都有判定；非 R 在 plan 下全拒；R 件不被 plan 拦 */
	for (i = 0; i < n; i++) {
		occ_tool_ctx c = g_ctx;
		const char *risk;

		c.plan_mode = 0;
		args_for(defs[i].name, args, sizeof(args));
		risk = occ_tool_effective_risk(&c, defs[i].name, args);
		CK(risk != NULL && strcmp(risk, "") != 0, "defs-risk-all");
		if (!risk)
			continue;
		if (strcmp(risk, "R") == 0) {
			rc = run_tool(1, defs[i].name, args, &r);
			CK(!is_plan_deny(&r), "defs-R-allowed");
			occ_tool_result_free(&r);
		} else {
			char tag[96];

			snprintf(tag, sizeof(tag), "defs-nonR-denied-%s",
				 defs[i].name);
			deny_case(tag, defs[i].name, args);
		}
	}

	/* ---- 面2b（B5.3 §4.3）：plan 白名单全量遍历——26+ 工具矩阵：
	 * R 件放行（read/glob/grep/recall/15 件 read/netcfg-show/
	 * netlink_sense），非 R 全拒（含 task=W1 与 bash），未知
	 * fail-closed；bash 的 "~" 旁路双入口全拒；child+plan 双条件。 ---- */
	setenv("OCC_READ_TOOLS", "1", 1);
	setenv("OCC_RECALL_TOOL", "1", 1);
	setenv("OCC_KERNEL_TOOLS", "1", 1);
	{
		size_t nall = 0;
		const occ_tool_def *ad = occ_tool_defs(&nall);

		CK(nall == 28, "defs-all-flags-28");
		for (i = 0; i < nall; i++) {
			occ_tool_ctx c = g_ctx;
			const char *risk;

			c.plan_mode = 1;
			args_for(ad[i].name, args, sizeof(args));
			risk = occ_tool_effective_risk(&c, ad[i].name, args);
			CK(risk != NULL && (!strcmp(risk, "R") ||
					    !strcmp(risk, "W1") ||
					    !strcmp(risk, "W2")),
			   "plan-matrix-risk");
			rc = run_tool(1, ad[i].name, args, &r);
			if (risk && !strcmp(risk, "R"))
				CK(!is_plan_deny(&r), "plan-matrix-R-allowed");
			else
				CK(is_plan_deny(&r), "plan-matrix-nonR-denied");
			occ_tool_result_free(&r);
		}
	}
	/* netcfg show 单列：R + plan 放行（args_for 缺省是 write=W2） */
	risk_case(OCC_T_NETCFG, "{\"action\":\"show\"}", "R",
		  "risk_netcfg_show_plan_r");
	audit_reset();
	rc = run_tool(1, OCC_T_NETCFG, "{\"action\":\"show\"}", &r);
	CK(!is_plan_deny(&r), "plan-netcfg-show-allowed");
	occ_tool_result_free(&r);
	/* bash 全拒（含 "~" 旁路）：exec 与 console 双入口 */
	{
		occ_tool_ctx c = g_ctx;
		occ_console_result cr;

		c.plan_mode = 1;
		c.w2 = &gate;
		audit_reset();
		rc = run_tool(1, OCC_T_BASH, "{\"command\":\"~\"}", &r);
		CK(rc == 1 && is_plan_deny(&r), "plan-bash-tilde-denied");
		occ_tool_result_free(&r);
		memset(&cr, 0, sizeof(cr));
		audit_reset();
		(void)occ_console_bash(&c, "~", g_wd, 0, &cr);
		CK(cr.denied && cr.plan_denied, "plan-console-tilde-denied");
		occ_console_result_free(&cr);
	}
	/* child+plan 双条件：只读面 ∩ child 最小表 */
	setenv("OCC_CHILD_MODE", "1", 1);
	{
		occ_tool_ctx c = g_ctx;

		c.plan_mode = 1;
		CK(occ_tool_plan_allows(&c, OCC_T_READ,
					"{\"path\":\"r.txt\"}"),
		   "plan-child-read-allowed");
		CK(!occ_tool_plan_allows(&c, OCC_T_BASH,
					 "{\"command\":\"ls\"}"),
		   "plan-child-bash-denied");
		CK(!occ_tool_plan_allows(&c, OCC_T_TASK,
					 "{\"action\":\"status\"}"),
		   "plan-child-task-denied");
		CK(!occ_tool_plan_allows(&c, "bogus", "{}"),
		   "plan-child-unknown-denied");
	}
	unsetenv("OCC_CHILD_MODE");
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	unsetenv("OCC_KERNEL_TOOLS");

	/* ---- 面3：副作用断言 + 负对照（plan 关闭立即成功） ---- */
	/* write：被拒文件不存在；unplan 后写入生效 */
	snprintf(p, sizeof(p), "%s/w.txt", g_wd);
	snprintf(args, sizeof(args),
		 "{\"path\":\"%s\",\"content\":\"allow-write\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_WRITE, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && !path_exists(p),
	   "write-denied-no-side-effect");
	occ_tool_result_free(&r);
	rc = run_tool(0, OCC_T_WRITE, args, &r);
	CK(rc == 0 && file_content_is(p, "allow-write"),
	   "write-unplan-succeeds");
	occ_tool_result_free(&r);

	/* edit：被拒内容未变；unplan 后替换生效 */
	snprintf(p, sizeof(p), "%s/e.txt", g_wd);
	set_file(p, "old");
	snprintf(args, sizeof(args),
		 "{\"path\":\"%s\",\"oldString\":\"old\",\"newString\":"
		 "\"new\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_EDIT, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && file_content_is(p, "old"),
	   "edit-denied-content-unchanged");
	occ_tool_result_free(&r);
	rc = run_tool(0, OCC_T_EDIT, args, &r);
	CK(rc == 0 && file_content_is(p, "new"), "edit-unplan-succeeds");
	occ_tool_result_free(&r);

	/* rm：被拒文件仍在；unplan 后删除 */
	snprintf(p, sizeof(p), "%s/rm.txt", g_wd);
	set_file(p, "keep");
	snprintf(args, sizeof(args), "{\"path\":\"%s\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_RM, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && path_exists(p),
	   "rm-denied-file-kept");
	occ_tool_result_free(&r);
	rc = run_tool(0, OCC_T_RM, args, &r);
	CK(rc == 0 && !path_exists(p), "rm-unplan-succeeds");
	occ_tool_result_free(&r);

	/* mv：被拒源在/目标不在；unplan 后移动 */
	{
		char src[600], dst[600];

		snprintf(src, sizeof(src), "%s/mv-src.txt", g_wd);
		snprintf(dst, sizeof(dst), "%s/mv-dst.txt", g_wd);
		set_file(src, "m");
		snprintf(args, sizeof(args),
			 "{\"src\":\"%.460s\",\"dst\":\"%.460s\"}", src, dst);
		audit_reset();
		rc = run_tool(1, OCC_T_MV, args, &r);
		CK(rc == 1 && is_plan_deny(&r) && path_exists(src) &&
		   !path_exists(dst), "mv-denied-no-side-effect");
		occ_tool_result_free(&r);
		rc = run_tool(0, OCC_T_MV, args, &r);
		CK(rc == 0 && !path_exists(src) && path_exists(dst),
		   "mv-unplan-succeeds");
		occ_tool_result_free(&r);
	}

	/* mkdir：被拒目录不存在；unplan 后创建 */
	snprintf(p, sizeof(p), "%s/newdir", g_wd);
	snprintf(args, sizeof(args), "{\"path\":\"%s\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_MKDIR, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && !path_exists(p),
	   "mkdir-denied-no-side-effect");
	occ_tool_result_free(&r);
	rc = run_tool(0, OCC_T_MKDIR, args, &r);
	CK(rc == 0 && path_exists(p), "mkdir-unplan-succeeds");
	occ_tool_result_free(&r);

	/* bash：被拒无文件；unplan 后经沙箱 stub 真执行 */
	snprintf(p, sizeof(p), "%s/bash.txt", g_wd);
	snprintf(args, sizeof(args), "{\"command\":\"touch %s\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_BASH, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && !path_exists(p),
	   "bash-denied-no-side-effect");
	occ_tool_result_free(&r);
	rc = run_tool(0, OCC_T_BASH, args, &r);
	CK(rc == 0 && path_exists(p), "bash-unplan-succeeds");
	occ_tool_result_free(&r);

	/* ---- 面4：审计/trace 契约（write content 不入审计） ---- */
	snprintf(p, sizeof(p), "%s/audit.txt", g_wd);
	snprintf(args, sizeof(args),
		 "{\"path\":\"%s\",\"content\":\"TOP_SECRET_CONTENT\"}", p);
	audit_reset();
	rc = run_tool(1, OCC_T_WRITE, args, &r);
	CK(rc == 1 && g_audit_n == 1, "audit-exactly-one");
	if (g_audit_n == 1) {
		CK(strstr(g_audit[0], "tool=write") != NULL &&
		   strstr(g_audit[0], "result=DENY") != NULL &&
		   strstr(g_audit[0], "confirm=plan") != NULL,
		   "audit-deny-plan-fields");
		CK(strstr(g_audit[0], "TOP_SECRET_CONTENT") == NULL,
		   "audit-no-content-body");
		CK(strstr(g_audit[0], "path=") != NULL,
		   "audit-path-whitelisted");
		printf("  [audit] %s\n", g_audit[0]);
	}
	occ_tool_result_free(&r);
	CK(trace_last_has("\"tool\":\"write\"") &&
	   trace_last_has("\"rc\":1"), "trace-rc1-write");

	/* ---- 面5：双入口/提权/task/未知工具 ---- */
	/* 控制台 /~：plan 硬拒，不弹 W2 面板，审计走 SHA-256 摘要 */
	memset(&gate, 0, sizeof(gate));
	gate.tier = OCC_W2_TIER_PRIVILEGED;
	gate.confirm = stub_confirm;	/* 面板可用但 plan 拒必须不走它 */
	g_confirm_calls = 0;
	{
		occ_tool_ctx c = g_ctx;
		occ_console_result cr;
		char cmd[700];
		char redcheck[256];

		snprintf(p, sizeof(p), "%s/console.txt", g_wd);
		snprintf(cmd, sizeof(cmd), "touch %s", p);
		c.plan_mode = 1;
		c.w2 = &gate;
		audit_reset();
		memset(&cr, 0, sizeof(cr));
		(void)occ_console_bash(&c, cmd, g_wd, 0, &cr);
		CK(cr.denied && cr.plan_denied && !path_exists(p),
		   "console-plan-denied-no-side-effect");
		CK(g_confirm_calls == 0, "console-plan-no-w2-panel");
		CK(cr.msg[0] && strstr(cr.msg, "DENIED: plan 模式") != NULL,
		   "console-plan-denied-text");
		CK(g_audit_n == 1 &&
		   strstr(g_audit[0], "tool=bash") != NULL &&
		   strstr(g_audit[0], "result=DENY") != NULL &&
		   strstr(g_audit[0], "confirm=plan") != NULL,
		   "console-audit-deny-plan");
		CK(g_audit_n == 1 &&
		   strstr(g_audit[0], "sha256:") != NULL &&
		   strstr(g_audit[0], cmd) == NULL,
		   "console-audit-sha256-not-plaintext");
		if (g_audit_n == 1)
			printf("  [console audit] %s\n", g_audit[0]);
		snprintf(redcheck, sizeof(redcheck), "command=sha256:");
		CK(g_audit_n == 1 && strstr(g_audit[0], redcheck) != NULL,
		   "console-audit-command-digest");
		occ_console_result_free(&cr);
	}
	/* w2==NULL fail-closed 仍在 plan 门之前（既有安全语义保持） */
	{
		occ_tool_ctx c = g_ctx;
		occ_console_result cr;
		char cmd[700];

		snprintf(cmd, sizeof(cmd), "touch %s/w2null.txt", g_wd);
		c.plan_mode = 1;
		c.w2 = NULL;
		memset(&cr, 0, sizeof(cr));
		(void)occ_console_bash(&c, cmd, g_wd, 0, &cr);
		CK(cr.denied &&
		   strstr(cr.msg, "安全策略未接入") != NULL &&
		   strstr(cr.msg, "DENIED: plan") == NULL,
		   "console-w2null-failclosed-first");
		occ_console_result_free(&cr);
	}
	/* plan 关闭负对照：同一控制台命令立即成功（stub 执行） */
	{
		occ_tool_ctx c = g_ctx;
		occ_console_result cr;
		char cmd[700];

		snprintf(p, sizeof(p), "%s/console-ok.txt", g_wd);
		snprintf(cmd, sizeof(cmd), "touch %s", p);
		c.plan_mode = 0;
		c.w2 = &gate;
		memset(&cr, 0, sizeof(cr));
		(void)occ_console_bash(&c, cmd, g_wd, 0, &cr);
		CK(!cr.denied && !cr.plan_denied && path_exists(p),
		   "console-unplan-succeeds");
		occ_console_result_free(&cr);
	}
	/* /su 类比：gate 已提权（PRIVILEGED）后 plan 仍拒 */
	{
		occ_tool_result rr;
		occ_tool_ctx c = g_ctx;

		c.plan_mode = 1;
		c.w2 = &gate;
		c.w2_confirmed = 0;
		audit_reset();
		memset(&rr, 0, sizeof(rr));
		rc = occ_tool_exec(&c, OCC_T_BASH,
				   "call_plan",
				   "{\"command\":\"kill 1\"}", &rr);
		CK(rc == 1 && is_plan_deny(&rr), "plan-before-su-tier");
		CK(g_confirm_calls == 0, "su-tier-plan-no-w2-panel");
		CK(g_audit_n == 1 &&
		   strstr(g_audit[0], "confirm=plan") != NULL &&
		   strstr(g_audit[0], "confirm=tier-deny") == NULL,
		   "su-audit-confirm-plan-only");
		occ_tool_result_free(&rr);
	}
	/* task 子代理入口：plan 下按 W1 拒（不会 spawn） */
	args_for(OCC_T_TASK, args, sizeof(args));
	audit_reset();
	rc = run_tool(1, OCC_T_TASK, args, &r);
	CK(rc == 1 && is_plan_deny(&r) && strstr(r.text, "risk=W1") != NULL,
	   "task-subagent-denied");
	occ_tool_result_free(&r);
	/* 未知工具 fail-closed；plan 关闭时回到「未知工具」原生错误 */
	audit_reset();
	rc = run_tool(1, "bogus_tool", "{}", &r);
	CK(rc == 1 && is_plan_deny(&r) && strstr(r.text, "risk=W2") != NULL,
	   "unknown-tool-failclosed");
	occ_tool_result_free(&r);
	rc = run_tool(0, "bogus_tool", "{}", &r);
	CK(rc == 1 && !is_plan_deny(&r) &&
	   strstr(r.text, "未知工具") != NULL, "unknown-tool-plan-off-baseline");
	occ_tool_result_free(&r);

	/* plan 关闭时 W1 write 基线不变（无 plan 文案） */
	snprintf(p, sizeof(p), "%s/baseline.txt", g_wd);
	snprintf(args, sizeof(args),
		 "{\"path\":\"%s\",\"content\":\"base\"}", p);
	rc = run_tool(0, OCC_T_WRITE, args, &r);
	CK(rc == 0 && file_content_is(p, "base"), "plan-off-write-baseline");
	occ_tool_result_free(&r);

	/* B2 §4.3 路 C：本测试链接面刻意不含 kernel_tools.o——开关打开时
	 * defs 增 1 件，但执行面弱符号缺席 → fail-closed 人话错误（不得
	 * 空成功/静默跳过）。真执行面由 test_kernel_tools 强链覆盖。 */
	{
		size_t nn = 0;

		setenv("OCC_ORCH_TOOLS", "0", 1);
		unsetenv("OCC_NETCFG_TOOLS");
		setenv("OCC_KERNEL_TOOLS", "1", 1);
		(void)occ_tool_defs(&nn);

		CK(nn == 10, "kernel-flag-defs-10");
		CK(occ_tool_is_known(OCC_T_NETLINK_SENSE),
		   "kernel-flag-known");
		rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
		CK(rc == 1 && strstr(r.text, "未链接") != NULL,
		   "kernel-unlinked-fail-closed");
		occ_tool_result_free(&r);
		unsetenv("OCC_KERNEL_TOOLS");
	}

	printf("== %s (%d fail) ==\n", fails ? "FAIL" : "ALL GREEN", fails);
	return fails ? 1 : 0;
}
