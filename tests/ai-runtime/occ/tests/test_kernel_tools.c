/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_kernel_tools.c - B2 §4.3 路 C 单测（netlink_sense + /config + /tools）
 *
 * 面1 sense 成功：human/raw、cpu/count/format 透传、count 钳制、读即消费
 *   提示；审计恰一行且只记 cpu/count/format/bytes（记录正文不入审计）。
 * 面2 sense 诚实失败：客户端未链接（本测试强链 kernel_tools.o，故以
 *   open 桩模拟 EPROTONOSUPPORT）/内核 EACCES 需 CAP_SYS_ADMIN——必须
 *   "ERROR: ..." 非空失败，不得空列表/成功。
 * 面3 8KB 截断：>8KB 记录流经 occ_tool_exec 截断并带 truncated 注记；
 *   out_bytes 保留截断前大小。
 * 面4 plan：netlink_sense（R）在 plan 下放行；write（W1）同轮被拒且
 *   文件不存在（对照证明是 plan 拦的）。
 * 面5 /config：字段、api_key 只显示已配置/长度（明文零出现）、坏 toml
 *   人话降级、无 HOME 错误、retired set 不改 model.toml（mtime+内容）、
 *   lang/session 的消费者分类。
 * 面6 /tools 两段式：OCC 段计数==occ_tool_defs() 实际数（live catalog），
 *   真实 237 件注册表段标注「只读目录/未接执行器/不可执行」；overlay
 *   过滤仍工作（含按「不可执行」筛出 237 件）。
 * 面7 默认开关：defs 9 件零变化；kernel 开 +1；既有 netcfg/orch/model
 *   组合计数不变（12/11/12）。
 *
 * NETLINK_AI 客户端不链：本文件以强定义桩压过 kernel_tools.c 的弱引用，
 * 不碰真内核、无需 CAP_SYS_ADMIN；生产 occ 强链真客户端。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "ai_types.h"
#include "netlink/ai_netlink_client.h"
#include "policy/ai_user_policy.h"

#include "occ_tools/occ_tools.h"
#include "tui_data.h"
#include "tui_overlay.h"

static int fails;
static int checks;

#define CK(cond, msg) do { \
	checks++; \
	if (cond) { \
		printf("ok %s\n", msg); \
	} else { \
		printf("FAIL %s (line %d)\n", msg, __LINE__); \
		fails++; \
	} \
} while (0)

/* ---- 审计桩（强定义压过 tools.c/kernel_tools.c 弱引用） ---- */

static char g_audit[32][800];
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
	return AI_POLICY_MODE_RESTRICTED;
}

static void audit_reset(void)
{
	memset(g_audit, 0, sizeof(g_audit));
	g_audit_n = 0;
}

static int audit_find(const char *needle)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], needle))
			return 1;
	return 0;
}

/* ---- NETLINK_AI 客户端桩（kernel_tools.c 弱引用被强定义覆盖） ---- */

static unsigned char g_stream[70000];
static size_t g_stream_len;
static unsigned g_records;
static __u32 g_last_cpu, g_last_count, g_last_format;
static int g_open_rc = AI_OK, g_open_errno;
static int g_sense_rc = AI_OK, g_kern_err;
static int g_open_calls, g_close_calls, g_sense_calls;

int ai_nl_client_open(struct ai_nl_client *cli)
{
	g_open_calls++;
	if (g_open_rc != AI_OK) {
		errno = g_open_errno;
		return g_open_rc;
	}
	memset(cli, 0, sizeof(*cli));
	cli->fd = 4242;
	cli->portid = 7;
	return AI_OK;
}

void ai_nl_client_close(struct ai_nl_client *cli)
{
	g_close_calls++;
	if (cli)
		cli->fd = -1;
}

int ai_nl_send_sense(struct ai_nl_client *cli, __u32 cpu, __u32 max_records,
		     __u32 format, struct ai_nl_sense_ack *ack, void *stream,
		     size_t stream_cap, size_t *stream_len, int *kern_err)
{
	(void)cli;
	g_sense_calls++;
	g_last_cpu = cpu;
	g_last_count = max_records;
	g_last_format = format;
	if (g_sense_rc != AI_OK) {
		if (kern_err)
			*kern_err = g_kern_err;
		return g_sense_rc;
	}
	if (g_stream_len > stream_cap)
		return AI_ERR_INVALID_ARG;
	memcpy(stream, g_stream, g_stream_len);
	*stream_len = g_stream_len;
	memset(ack, 0, sizeof(*ack));
	ack->records = g_records;
	ack->bytes = (__u32)g_stream_len;
	return AI_OK;
}

const char *ai_nl_errno_hint(int errno_val)
{
	if (errno_val == EACCES)
		return "权限不足：该 NETLINK_AI 操作需要 CAP_SYS_ADMIN（请用 root/sudo 运行）";
	if (errno_val == EPERM)
		return "内核 AI 子系统未启用（启动参数 ai.enabled=0），NETLINK_AI 协议族未创建";
	return NULL;
}

static void stub_stream(const char *s)
{
	g_stream_len = strlen(s);
	memcpy(g_stream, s, g_stream_len);
}

static void stub_stream_fill(size_t n, char c)
{
	size_t i;

	if (n > sizeof(g_stream))
		n = sizeof(g_stream);
	for (i = 0; i < n; i++) {
		g_stream[i] = (unsigned char)c;
		if ((i + 1) % 80 == 0)
			g_stream[i] = '\n';
	}
	g_stream_len = n;
}

/* ---- 夹具 ---- */

static char g_root[256];
static char g_wd[300];
static char g_trace[320];
static char g_home[300];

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

static int file_content_is(const char *path, const char *want)
{
	char buf[4096];
	FILE *f = fopen(path, "rb");
	size_t n;

	if (!f)
		return 0;
	n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = '\0';
	return strcmp(buf, want) == 0;
}

static long long file_mtime(const char *path)
{
	struct stat st;

	if (stat(path, &st) != 0)
		return -1;
	return (long long)st.st_mtime;
}

static int run_tool(int plan, const char *name, const char *args,
		    occ_tool_result *r)
{
	occ_tool_ctx c;

	memset(&c, 0, sizeof(c));
	c.session_id = "ses_kernel_tools";
	c.msg_id = "msg_kernel_tools";
	c.workdir = g_wd;
	c.trace_dir = g_trace;
	c.plan_mode = plan;
	return occ_tool_exec(&c, name, "call_kernel_tools", args, r);
}

static int find_tools_json(char *buf, size_t cap)
{
	static const char *const cands[] = {
		"../tools.json",
		"user/ai-runtime/tools.json",
		"tools/tools.json",
		"/usr/local/share/aikernel/tools.json",
		NULL
	};
	int i;

	for (i = 0; cands[i]; i++) {
		if (access(cands[i], R_OK) == 0) {
			snprintf(buf, cap, "%s", cands[i]);
			return 0;
		}
	}
	return -1;
}

/* ---- 面1/2/3/4：netlink_sense ---- */

static void test_defs_switches(void)
{
	const occ_tool_def *defs;
	size_t n = 0;

	/* B5.3 §4.1：缺省开——本面要基础 9 件基线，显式置 0 */
	unsetenv("OCC_NETCFG_TOOLS");
	setenv("OCC_ORCH_TOOLS", "0", 1);
	unsetenv("OCC_MODEL_TOOLS");
	unsetenv("OCC_KERNEL_TOOLS");
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	defs = occ_tool_defs(&n);
	CK(n == 9, "defs-default-9");
	CK(defs != NULL && strcmp(defs[0].name, OCC_T_READ) == 0,
	   "defs-default-order");
	CK(!occ_tool_is_known(OCC_T_NETLINK_SENSE),
	   "defs-kernel-off-unknown");

	setenv("OCC_KERNEL_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 10, "defs-kernel-10");
	CK(strcmp(defs[9].name, OCC_T_NETLINK_SENSE) == 0,
	   "defs-kernel-appended");
	CK(occ_tool_is_known(OCC_T_NETLINK_SENSE), "defs-kernel-known");
	CK(strcmp(occ_tool_effective_risk(NULL, OCC_T_NETLINK_SENSE, "{}"),
		  "R") == 0, "risk-sense-R");
	unsetenv("OCC_KERNEL_TOOLS");
	defs = occ_tool_defs(&n);
	CK(n == 9, "defs-kernel-off-9-again");

	/* 既有组合计数不变（旗控顺序/索引保持）：netcfg 单独=10，
	 * netcfg+orch=12（既有 test_lang_tools 基线），orch=11，
	 * model=12（model 占 9..11）。 */
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 10, "defs-netcfg-10");
	CK(strcmp(defs[9].name, OCC_T_NETCFG) == 0, "defs-netcfg-index");
	setenv("OCC_ORCH_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 12, "defs-netcfg-orch-12");
	CK(strcmp(defs[9].name, OCC_T_NETCFG) == 0 &&
	   strcmp(defs[10].name, OCC_T_TASK) == 0 &&
	   strcmp(defs[11].name, OCC_T_RECALL) == 0,
	   "defs-netcfg-orch-index");
	unsetenv("OCC_NETCFG_TOOLS");
	defs = occ_tool_defs(&n);
	CK(n == 11, "defs-orch-11");
	CK(strcmp(defs[9].name, OCC_T_TASK) == 0 &&
	   strcmp(defs[10].name, OCC_T_RECALL) == 0, "defs-orch-index");
	setenv("OCC_ORCH_TOOLS", "0", 1);	/* B5.3：缺省开，显式关 */
	setenv("OCC_MODEL_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 12, "defs-model-12");
	CK(strcmp(defs[9].name, OCC_T_MODEL_INSTALL) == 0 &&
	   strcmp(defs[10].name, OCC_T_MODEL_BENCHMARK) == 0 &&
	   strcmp(defs[11].name, OCC_T_MODEL_REMOVE) == 0,
	   "defs-model-index");
	unsetenv("OCC_MODEL_TOOLS");

	setenv("OCC_KERNEL_TOOLS", "1", 1);
}

static void test_sense_success(void)
{
	occ_tool_result r;
	char args[256];
	int rc;

	stub_stream("rec-1 alpha\nrec-2 beta\n");
	g_records = 2;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	g_open_calls = g_close_calls = g_sense_calls = 0;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE,
		      "{\"cpu\":\"all\",\"count\":32,\"format\":\"human\"}",
		      &r);
	CK(rc == 0, "sense-human-ok");
	CK(r.text && strstr(r.text, "records: 2") != NULL &&
	   strstr(r.text, "rec-1 alpha") != NULL,
	   "sense-human-body");
	CK(r.text && strstr(r.text, "读即消费") != NULL,
	   "sense-consume-notice");
	CK(g_last_cpu == AI_NL_SENSE_CPU_ALL && g_last_count == 32 &&
	   g_last_format == AI_NL_FORMAT_HUMAN, "sense-args-passthrough");
	CK(g_open_calls == 1 && g_close_calls == 1 && g_sense_calls == 1,
	   "sense-socket-lifecycle");
	CK(g_audit_n == 1, "sense-audit-one-row");
	CK(audit_find("tool=netlink_sense") &&
	   audit_find("cpu=all; count=32; format=human; bytes=23") &&
	   audit_find("result=OK"), "sense-audit-fields");
	CK(!audit_find("rec-1 alpha") && !audit_find("rec-2 beta"),
	   "sense-audit-no-record-body");
	occ_tool_result_free(&r);

	/* raw + cpu 编号 + count 上限钳制 */
	stub_stream_fill(44, 0x41);
	g_records = 3;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE,
		      "{\"cpu\":1,\"count\":99999,\"format\":\"raw\"}", &r);
	CK(rc == 0, "sense-raw-ok");
	CK(g_last_cpu == 1 && g_last_count == 4096 &&
	   g_last_format == AI_NL_FORMAT_RAW, "sense-count-clamp-raw");
	CK(r.text && strstr(r.text, "format: raw") != NULL &&
	   strstr(r.text, "records: 3") != NULL &&
	   strstr(r.text, "00000000") != NULL, "sense-raw-hexdump");
	occ_tool_result_free(&r);

	/* count 小于 1 钳到 1；字符串数字也接受 */
	stub_stream("x\n");
	g_records = 1;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	rc = run_tool(0, OCC_T_NETLINK_SENSE,
		      "{\"cpu\":\"all\",\"count\":\"0\"}", &r);
	CK(rc == 0 && g_last_count == 1, "sense-count-clamp-min");
	occ_tool_result_free(&r);

	/* 参数坏：诚实错误、不触达 socket */
	g_open_calls = g_close_calls = g_sense_calls = 0;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{\"cpu\":\"nope\"}", &r);
	CK(rc == 1 && r.text && strncmp(r.text, "ERROR: ", 7) == 0,
	   "sense-bad-cpu-error");
	CK(g_sense_calls == 0, "sense-bad-cpu-no-socket");
	CK(audit_find("result=ERROR") && audit_find("bytes=0"),
	   "sense-bad-cpu-audit");
	occ_tool_result_free(&r);

	snprintf(args, sizeof(args), "{\"format\":\"bogus\"}");
	rc = run_tool(0, OCC_T_NETLINK_SENSE, args, &r);
	CK(rc == 1 && r.text && strstr(r.text, "format") != NULL,
	   "sense-bad-format-error");
	occ_tool_result_free(&r);
}

static void test_sense_no_kernel(void)
{
	occ_tool_result r;
	int rc;

	/* 协议族未注册（无 AIKernel 内核）→ 诚实错误，非空成功 */
	g_open_rc = AI_ERR_NETWORK;
	g_open_errno = EPROTONOSUPPORT;
	g_sense_rc = AI_OK;
	g_open_calls = g_close_calls = g_sense_calls = 0;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 1, "sense-no-kernel-rc");
	CK(r.text && strncmp(r.text, "ERROR: ", 7) == 0 &&
	   strlen(r.text) > 8, "sense-no-kernel-nonempty-error");
	CK(r.text && strstr(r.text, "NETLINK_AI") != NULL,
	   "sense-no-kernel-honest");
	CK(r.text && strstr(r.text, "records:") == NULL &&
	   strstr(r.text, "=== NETLINK_AI SENSE ===") == NULL,
	   "sense-no-kernel-no-success-body");
	CK(g_sense_calls == 0, "sense-no-kernel-no-send");
	CK(audit_find("result=ERROR"), "sense-no-kernel-audit");
	occ_tool_result_free(&r);

	/* 内核拒绝 SENSE（非 root EACCES）→ CAP_SYS_ADMIN 人话 */
	g_open_rc = AI_OK;
	g_sense_rc = AI_ERR_API;
	g_kern_err = EACCES;
	g_open_calls = g_close_calls = g_sense_calls = 0;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 1 && r.text && strstr(r.text, "CAP_SYS_ADMIN") != NULL,
	   "sense-eacces-honest");
	CK(g_sense_calls == 1 && g_close_calls == 1,
	   "sense-eacces-closed");
	occ_tool_result_free(&r);

	/* 内核 AI 子系统未启用 EPERM */
	g_open_rc = AI_OK;
	g_sense_rc = AI_ERR_API;
	g_kern_err = EPERM;
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 1 && r.text && strstr(r.text, "未启用") != NULL,
	   "sense-eperm-honest");
	occ_tool_result_free(&r);
}

static void test_sense_truncation(void)
{
	occ_tool_result r;
	int rc;

	stub_stream_fill(12000, 'A');
	g_records = 100;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 0, "sense-trunc-ok");
	CK(r.text && strlen(r.text) <= 8192 + 160,
	   "sense-trunc-8k");
	CK(r.text && strstr(r.text, "truncated") != NULL,
	   "sense-trunc-note");
	CK(r.out_bytes > 12000, "sense-trunc-outbytes-full");
	CK(audit_find("bytes=12000"), "sense-trunc-audit-full-bytes");
	occ_tool_result_free(&r);

	/* 审计不记正文：流里放哨兵，审计行不得出现 */
	stub_stream("CANARY-SECRET-LINE\n");
	g_records = 1;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	audit_reset();
	rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 0 && r.text && strstr(r.text, "CANARY-SECRET-LINE") != NULL,
	   "sense-body-visible-to-model");
	CK(g_audit_n == 1 && !audit_find("CANARY") &&
	   audit_find("cpu=all; count=32; format=human; bytes=19"),
	   "sense-audit-no-body-canary");
	occ_tool_result_free(&r);
}

static void test_sense_plan(void)
{
	occ_tool_result r;
	char p[400];
	int rc;

	/* plan 下 R 放行 */
	stub_stream("plan-allowed\n");
	g_records = 1;
	g_open_rc = AI_OK;
	g_sense_rc = AI_OK;
	audit_reset();
	rc = run_tool(1, OCC_T_NETLINK_SENSE, "{}", &r);
	CK(rc == 0 && r.text && strstr(r.text, "plan-allowed") != NULL,
	   "plan-sense-R-allowed");
	CK(!audit_find("confirm=plan"), "plan-sense-no-deny-audit");
	occ_tool_result_free(&r);

	/* 同轮 write 被 plan 拒且无副作用（对照） */
	snprintf(p, sizeof(p), "%s/plan-write.txt", g_wd);
	{
		char args[512];

		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"x\"}", p);
		audit_reset();
		rc = run_tool(1, OCC_T_WRITE, args, &r);
		CK(rc == 1 && r.text &&
		   strstr(r.text, "DENIED: plan 模式") != NULL,
		   "plan-write-denied");
		CK(access(p, F_OK) != 0, "plan-write-no-file");
		CK(audit_find("confirm=plan"), "plan-write-audit");
		occ_tool_result_free(&r);
	}
}

/* ---- 面5：/config ---- */

static const char *MODEL_TOML_GOOD =
	"[default]\n"
	"model = \"cloud\"\n"
	"[models.cloud]\n"
	"provider_type = \"openai_compatible\"\n"
	"model_name = \"deepseek-chat\"\n"
	"base_url = \"https://example.invalid/v1\"\n"
	"api_key = \"sk-CANARY-KEY-1234567890\"\n";

static void test_config(void)
{
	char mt[512];
	char out[1024];
	occ_kernel_config_view v;
	char *slash;
	long long mtime0;
	int rc;

	mkdir_p(g_home);
	snprintf(mt, sizeof(mt), "%s/.aikernel/model.toml", g_home);
	mkdir_p(g_home);
	{
		char d[512];

		snprintf(d, sizeof(d), "%s/.aikernel", g_home);
		mkdir_p(d);
	}
	CK(put_file(mt, MODEL_TOML_GOOD) == 0, "config-fixture");
	setenv("HOME", g_home, 1);
	unsetenv("OCC_MODEL_TOML");

	rc = occ_kernel_config_probe(NULL, &v);
	CK(rc == 0 && !v.degraded, "config-probe-ok");
	slash = strrchr(v.config_dir, '/');
	CK(slash && strcmp(slash, "/.aikernel") == 0, "config-dir");
	CK(v.model_count == 1, "config-model-count");
	CK(strcmp(v.model, "deepseek-chat") == 0, "config-model-name");
	CK(v.api_key_state == 1 &&
	   v.api_key_len == strlen("sk-CANARY-KEY-1234567890"),
	   "config-api-key-state-len");

	rc = occ_kernel_config_get(&v, "config_dir", 200000, "zh", "ses_x",
				   out, sizeof(out));
	CK(rc == 0 && strcmp(out, v.config_dir) == 0, "config-get-dir");
	rc = occ_kernel_config_get(&v, "model_count", 200000, "zh", "ses_x",
				   out, sizeof(out));
	CK(rc == 0 && strcmp(out, "1") == 0, "config-get-count");
	rc = occ_kernel_config_get(&v, "model", 200000, "zh", "ses_x", out,
				   sizeof(out));
	CK(rc == 0 && strcmp(out, "deepseek-chat") == 0, "config-get-model");
	rc = occ_kernel_config_get(&v, "ctx_limit", 200000, "zh", "ses_x",
				   out, sizeof(out));
	CK(rc == 0 && strcmp(out, "200000") == 0, "config-get-ctx");
	rc = occ_kernel_config_get(&v, "lang", 200000, "en", "ses_x", out,
				   sizeof(out));
	CK(rc == 0 && strcmp(out, "en") == 0, "config-get-lang");
	rc = occ_kernel_config_get(&v, "session", 200000, "zh", "ses_x", out,
				   sizeof(out));
	CK(rc == 0 && strcmp(out, "ses_x") == 0, "config-get-session");
	rc = occ_kernel_config_get(&v, "api_key", 200000, "zh", "ses_x", out,
				   sizeof(out));
	CK(rc == 0 && strstr(out, "已配置") != NULL &&
	   strstr(out, "sk-CANARY") == NULL, "config-get-key-masked");
	rc = occ_kernel_config_get(&v, "nope", 200000, "zh", "ses_x", out,
				   sizeof(out));
	CK(rc == -2 && strstr(out, "未知键") != NULL, "config-get-unknown");

	rc = occ_kernel_config_overview(&v, 200000, "zh", "ses_x", out,
					sizeof(out));
	CK(rc == 0 && strstr(out, "config_dir=") != NULL &&
	   strstr(out, "model_count=1") != NULL &&
	   strstr(out, "model=deepseek-chat") != NULL &&
	   strstr(out, "ctx_limit=200000") != NULL &&
	   strstr(out, "lang=zh") != NULL &&
	   strstr(out, "session=ses_x") != NULL &&
	   strstr(out, "api_key=已配置") != NULL, "config-overview-fields");
	CK(strstr(out, "sk-CANARY") == NULL, "config-overview-no-key");

	/* retired set：明确退役、model.toml 内容/mtime 不变 */
	mtime0 = file_mtime(mt);
	rc = occ_kernel_config_set("ctx_len", "32000", out, sizeof(out));
	CK(rc == OCC_CFG_SET_RETIRED && strstr(out, "已退役") != NULL,
	   "config-set-ctx-retired");
	CK(strstr(out, "32000") == NULL, "config-set-retired-no-fake-value");
	rc = occ_kernel_config_set("max_tokens", "1", out, sizeof(out));
	CK(rc == OCC_CFG_SET_RETIRED, "config-set-maxtok-retired");
	rc = occ_kernel_config_set("stream", "on", out, sizeof(out));
	CK(rc == OCC_CFG_SET_RETIRED, "config-set-stream-retired");
	rc = occ_kernel_config_set("local_api", "v1", out, sizeof(out));
	CK(rc == OCC_CFG_SET_RETIRED, "config-set-localapi-retired");
	CK(file_content_is(mt, MODEL_TOML_GOOD), "config-set-file-content");
	CK(file_mtime(mt) == mtime0, "config-set-file-mtime");

	rc = occ_kernel_config_set("lang", "en", out, sizeof(out));
	CK(rc == OCC_CFG_SET_LANG && strstr(out, "en") != NULL,
	   "config-set-lang-consumer");
	rc = occ_kernel_config_set("lang", "fr", out, sizeof(out));
	CK(rc == OCC_CFG_SET_UNKNOWN, "config-set-lang-bad");
	rc = occ_kernel_config_set("session", "other", out, sizeof(out));
	CK(rc == OCC_CFG_SET_REDIRECT && strstr(out, "/sessions") != NULL,
	   "config-set-session-redirect");
	rc = occ_kernel_config_set("bogus", "x", out, sizeof(out));
	CK(rc == OCC_CFG_SET_UNKNOWN, "config-set-unknown");
	CK(file_content_is(mt, MODEL_TOML_GOOD), "config-set-never-writes");

	/* 坏 model.toml：人话降级不崩 */
	{
		char bad[512];

		snprintf(bad, sizeof(bad), "%s/bad-model.toml", g_home);
		CK(put_file(bad, "[[[ not a toml\n") == 0, "config-bad-fixture");
		rc = occ_kernel_config_probe(bad, &v);
		CK(rc == 0 && v.degraded == 1 && v.diag[0],
		   "config-bad-degrade");
		rc = occ_kernel_config_overview(&v, 200000, "zh", "(new)",
						out, sizeof(out));
		CK(rc == 0 && strstr(out, "警告") != NULL,
		   "config-bad-overview");
		rc = occ_kernel_config_get(&v, "model_count", 200000, "zh",
					   "(new)", out, sizeof(out));
		CK(rc == 0 && strstr(out, "0") != NULL,
		   "config-bad-count-readable");
	}
	/* 无 api_key：只回未配置 */
	{
		char nk[512];
		const char *toml =
			"[models.cloud]\n"
			"provider_type = \"openai_compatible\"\n"
			"model_name = \"m\"\n"
			"base_url = \"https://example.invalid/v1\"\n";

		snprintf(nk, sizeof(nk), "%s/no-key.toml", g_home);
		CK(put_file(nk, toml) == 0, "config-nokey-fixture");
		rc = occ_kernel_config_probe(nk, &v);
		CK(rc == 0 && v.api_key_state == 0 && v.api_key_len == 0,
		   "config-nokey-state");
		rc = occ_kernel_config_get(&v, "api_key", 200000, "zh",
					   "(new)", out, sizeof(out));
		CK(rc == 0 && strcmp(out, "未配置") == 0,
		   "config-nokey-get");
	}
	/* 无 HOME：诚实错误 */
	unsetenv("HOME");
	unsetenv("OCC_MODEL_TOML");
	rc = occ_kernel_config_probe(NULL, &v);
	CK(rc == -1 && strstr(v.diag, "HOME") != NULL,
	   "config-no-home-error");
	setenv("HOME", g_home, 1);
}

/* ---- 面6：/tools 两段式 ---- */

static void test_tools(void)
{
	occ_tool_ctx dc;
	occ_tool_catalog_row rows[OCC_TOOL_DYN_MAX];
	tui_data_occ_tool live[OCC_TOOL_DYN_MAX];
	tui_ov_item *items = NULL;
	int n = 0;
	int rc;
	char err[240];
	char path[512];
	const occ_tool_def *defs;
	size_t nn, i;
	int hdr2;
	int occ_n = 0, reg_n = 0;
	tui_overlay *ov;

	memset(&dc, 0, sizeof(dc));
	dc.workdir = g_wd;
	unsetenv("AIKERNEL_TOOLS_JSON");
	defs = occ_tool_defs(&nn);
	CK(defs != NULL, "tools-defs");
	CK(nn == 10, "tools-defs-count-kernel");
	nn = occ_tool_catalog(&dc, rows, sizeof(rows) / sizeof(rows[0]));
	CK(nn == 10, "tools-catalog-count-eq-defs");
	CK(strcmp(rows[nn - 1].name, OCC_T_NETLINK_SENSE) == 0 &&
	   strcmp(rows[nn - 1].risk, "R") == 0 &&
	   rows[nn - 1].confirm == 0, "tools-catalog-sense-R");
	memset(live, 0, sizeof(live));
	for (i = 0; i < nn; i++) {
		snprintf(live[i].name, sizeof(live[i].name), "%.160s",
			 rows[i].name);
		snprintf(live[i].risk, sizeof(live[i].risk), "%.48s",
			 rows[i].risk);
		live[i].confirm = rows[i].confirm;
	}
	CK(find_tools_json(path, sizeof(path)) == 0,
	   "tools-real-json-found");
	rc = tui_data_tools_load_ex(path, live, nn, &items, &n, err,
				    sizeof(err));
	CK(rc == 0, "tools-two-stage-load");
	CK(items != NULL && strstr(items[0].text, "OCC 可执行工具（10）") != NULL,
	   "tools-occ-header");
	hdr2 = 1;
	for (i = 1; i < (size_t)n; i++) {
		if (items[i].flags & TUI_OV_HEADER) {
			hdr2 = (int)i;
			break;
		}
		occ_n++;
	}
	CK(occ_n == (int)nn, "tools-occ-section-count-eq-defs");
	CK(items[hdr2].flags & TUI_OV_HEADER, "tools-registry-header");
	CK(strstr(items[hdr2].text, "内核工具注册表（237") != NULL &&
	   strstr(items[hdr2].text, "只读目录") != NULL &&
	   strstr(items[hdr2].text, "未接执行器") != NULL,
	   "tools-registry-header-honest");
	for (i = (size_t)hdr2 + 1; i < (size_t)n; i++) {
		if (items[i].flags & TUI_OV_HEADER)
			continue;
		reg_n++;
		if (i == (size_t)hdr2 + 1) {
			CK(strstr(items[i].tag, "不可执行") != NULL &&
			   strstr(items[i].detail, "只读目录") != NULL &&
			   strstr(items[i].detail, "ID=") != NULL,
			   "tools-registry-item-not-executable");
		}
	}
	CK(reg_n == 237, "tools-registry-237-items");

	/* overlay 过滤：两段条目都可过滤；「不可执行」恰筛出 237 件 */
	ov = tui_overlay_create();
	CK(ov != NULL, "tools-overlay-create");
	if (ov) {
		int total;

		CK(tui_overlay_set_list(ov, 3, "tools", items, n, 1, "") == 0,
		   "tools-overlay-list");
		total = tui_overlay_count_selectable(ov);
		CK(total == (int)(nn + 237), "tools-overlay-selectable-count");
		(void)tui_overlay_type(ov, "\xe4\xb8\x8d\xe5\x8f\xaf"
					   "\xe6\x89\xa7\xe8\xa1\x8c", 9);
		CK(tui_overlay_count_selectable(ov) == 237,
		   "tools-filter-not-executable-237");
		CK(tui_overlay_set_list(ov, 3, "tools", items, n, 1, "") == 0,
		   "tools-overlay-reset");
		(void)tui_overlay_type(ov, "netlink_sense", 13);
		CK(tui_overlay_count_selectable(ov) >= 1 &&
		   tui_overlay_count_selectable(ov) < total,
		   "tools-filter-sense");
		CK(tui_overlay_set_list(ov, 3, "tools", items, n, 1, "") == 0,
		   "tools-overlay-reset2");
		(void)tui_overlay_type(ov, "zzz-no-such-tool", 16);
		CK(tui_overlay_count_selectable(ov) == 0,
		   "tools-filter-none");
		tui_overlay_destroy(ov);
	}
	tui_data_items_free(items);
	items = NULL;

	/* 注册表缺失：仍出 OCC 段 + 诚实提示（不静默丢第一段） */
	rc = tui_data_tools_load_ex(NULL, live, nn, &items, &n, err,
				    sizeof(err));
	CK(rc == 0 && n == (int)nn + 3, "tools-missing-json-count");
	CK(items && strstr(items[0].text, "OCC 可执行工具（10）") != NULL &&
	   strstr(items[1 + (int)nn].text, "内核工具注册表（0") != NULL,
	   "tools-missing-json-headers");
	tui_data_items_free(items);
}

/* ---- B4 §C：read 15 件容量/接线（全旗 31；defs[30] 最后一件 read） ---- */

static void test_b4_read_capacity(void)
{
	const occ_tool_def *defs;
	occ_tool_ctx dc;
	occ_tool_catalog_row rows[OCC_TOOL_DYN_MAX];
	size_t n = 0, nn, i;

	unsetenv("OCC_NETCFG_TOOLS");
	setenv("OCC_ORCH_TOOLS", "0", 1);	/* B5.3：缺省开，显式关 */
	unsetenv("OCC_MODEL_TOOLS");
	unsetenv("OCC_KERNEL_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	setenv("OCC_READ_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 24, "read-flag-defs-24");
	CK(n == 24 && strcmp(defs[23].name, OCC_T_AUDIT_STATUS) == 0,
	   "read-flag-last-audit");
	CK(occ_tool_is_known(OCC_T_SERVICE_STATUS), "read-flag-known");
	CK(strcmp(occ_tool_effective_risk(NULL, OCC_T_SERVICE_STATUS, "{}"),
		  "R") == 0, "read-flag-risk-R");
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 25, "read-netcfg-25");

	unsetenv("OCC_NETCFG_TOOLS");
	unsetenv("OCC_READ_TOOLS");
	setenv("OCC_RECALL_TOOL", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 10, "recall-only-10");
	CK(strcmp(defs[9].name, OCC_T_RECALL) == 0, "recall-only-index");
	CK(!occ_tool_is_known(OCC_T_TASK), "recall-only-task-unknown");
	CK(strcmp(occ_tool_effective_risk(NULL, OCC_T_RECALL, "{}"), "R") == 0,
	   "recall-only-R");
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 11, "netcfg-recall-11");
	unsetenv("OCC_NETCFG_TOOLS");

	setenv("OCC_READ_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 25, "read-recall-25");
	CK(!occ_tool_is_known(OCC_T_TASK), "read-recall-task-unknown");
	setenv("OCC_NETCFG_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 26, "netcfg-read-recall-26");
	setenv("OCC_MODEL_TOOLS", "1", 1);
	setenv("OCC_KERNEL_TOOLS", "1", 1);
	setenv("OCC_ORCH_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 31, "all-flags-31");
	CK(n == 31 && strcmp(defs[30].name, OCC_T_AUDIT_STATUS) == 0,
	   "all-flags-defs30-last-read");
	{
		size_t cnt = 0;

		for (i = 0; i < n; i++)
			if (!strcmp(defs[i].name, OCC_T_RECALL))
				cnt++;
		CK(cnt == 1, "all-flags-recall-once");
	}
	memset(&dc, 0, sizeof(dc));
	dc.workdir = "/tmp";
	nn = occ_tool_catalog(&dc, rows, sizeof(rows) / sizeof(rows[0]));
	CK(nn == 31, "all-flags-catalog-31");
	CK(nn == 31 && strcmp(rows[30].name, OCC_T_AUDIT_STATUS) == 0 &&
	   strcmp(rows[30].risk, "R") == 0 && rows[30].confirm == 0,
	   "all-flags-catalog-last-R");

	/* 还原内核单开（后续 test_tools 与收尾依赖；B5.3：显式关） */
	setenv("OCC_ORCH_TOOLS", "0", 1);
	unsetenv("OCC_NETCFG_TOOLS");
	unsetenv("OCC_MODEL_TOOLS");
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	setenv("OCC_KERNEL_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 10, "restore-kernel-10");
}

int main(void)
{
	occ_tool_result r;

	snprintf(g_root, sizeof(g_root), "/tmp/occ-kernel-tools-%d",
		 (int)getpid());
	mkdir_p(g_root);
	snprintf(g_wd, sizeof(g_wd), "%s/work", g_root);
	mkdir_p(g_wd);
	snprintf(g_trace, sizeof(g_trace), "%s/trace", g_root);
	mkdir_p(g_trace);
	snprintf(g_home, sizeof(g_home), "%s/home", g_root);

	printf("== B2 §4.3 路 C: kernel_tools (netlink_sense / config / tools) ==\n");
	test_defs_switches();
	test_sense_success();
	test_sense_no_kernel();
	test_sense_truncation();
	test_sense_plan();
	test_config();
	test_tools();
	test_b4_read_capacity();

	/* 开关关闭：sense 回到未知工具面（不误触达执行面） */
	unsetenv("OCC_KERNEL_TOOLS");
	{
		int rc = run_tool(0, OCC_T_NETLINK_SENSE, "{}", &r);

		CK(rc == 1 && r.text && strstr(r.text, "未知工具") != NULL,
		   "sense-flag-off-unknown");
		occ_tool_result_free(&r);
	}

	printf("== %s (%d checks, %d fail) ==\n",
	       fails ? "FAIL" : "ALL GREEN", checks, fails);
	return fails ? 1 : 0;
}
