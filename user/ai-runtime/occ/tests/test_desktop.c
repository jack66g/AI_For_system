/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_desktop.c - B5 §4.3（W1）：桌面统一后端的环语义单测
 *
 * 覆盖（与 desktop_drill.sh 的端到端面互补）：
 *   面1 no_pending 保留工具面：模型发 read 调用 → 真执行、结果回灌、
 *       收口回复非空；审计恰一行 danger=R confirm=read-tool result=OK。
 *   面2 text_only 语义未变：tdefs=NULL（请求 0 工具）、模型吐 tool_call
 *       判失败（ELLM，"unrequested tool call"）。
 *   面3 no_pending 只拦 pending：会话留未应答 toolCall（status=interrupted
 *       ——occ unstuck 后的真实形态）→ EBUSY + "pending" 人话；同会话
 *       把 no_pending 置 0 则照旧执行待办（证明新增的只是一道门）。
 *   面4 W2 restricted：write 出写域 → tier-deny 拒绝、目标文件不落、
 *       审计 DENY/tier-deny。
 *   面5 W2 privileged：同调用无确认面 → CONFIRM=unattended 拒绝、
 *       目标文件不落、审计 result=CONFIRM=unattended confirm=none。
 *
 * 审计以强定义桩截获（tools.c 对 ai_policy_audit_ex 是弱引用）；
 * 传输/策略均为进程内替身，不触网、不写用户资产（HOME 指临时树）。
 * 另提供 `--make-pending <db>`：给 desktop_drill.sh 造一个 pending 会话
 * （走生产 API occ_session_create + occ_msg_add_assistant_ex interim）。
 */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "occ_core/occ_loop.h"
#include "occ_core/occ_session.h"
#include "occ_llm/occ_llm.h"
#include "occ_tools/occ_tools.h"
#include "occ_tools/read_tools.h"
#include "policy/ai_user_policy.h"

#include <sqlite3.h>

static int n_ok;
static int n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("ok %s\n", name); } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

/* ---- 审计桩（强定义压过 tools.c 弱引用） ---- */

static char g_audit[16][1024];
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

static int audit_has(const char *needle)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], needle))
			return 1;
	return 0;
}

/* ---- 伪传输：按序回放内联 SSE，并记录最近一次请求的消息面 ---- */

static const char *g_seq[4];
static int g_seq_n;
static int g_seq_i;
static int g_req_ntools;
static char g_req_dump[16384];

static void dump_append(const char *s)
{
	size_t used;

	if (!s)
		return;
	used = strlen(g_req_dump);
	if (used + 2 < sizeof(g_req_dump))
		snprintf(g_req_dump + used, sizeof(g_req_dump) - used,
			 "%s\n", s);
}

static int fake_llm_call(const occ_provider *p, const occ_llm_req *req,
			 occ_event_cb cb, void *ud, char **err_out)
{
	const char *cur;
	occ_sse *sse;
	size_t i;

	(void)p;
	if (err_out)
		*err_out = NULL;
	g_req_ntools = (int)req->ntools;
	g_req_dump[0] = '\0';
	for (i = 0; i < req->nmsgs; i++) {
		if (req->msgs[i].role == OCC_ROLE_TOOL) {
			dump_append("[TOOL]");
			dump_append(req->msgs[i].text);
		} else {
			dump_append(req->msgs[i].text);
		}
	}
	cur = g_seq[g_seq_i < g_seq_n ? g_seq_i : g_seq_n - 1];
	g_seq_i++;
	sse = occ_sse_new(req->proto, cb, ud);
	if (!sse)
		return -1;
	occ_sse_feed(sse, cur, strlen(cur));
	occ_sse_finish(sse);
	occ_sse_free(sse);
	return 0;
}

/* ---- SSE 构造 ---- */

static char g_sse[2][8192];

static void jesc(char *out, size_t cap, const char *s)
{
	size_t j = 0;
	size_t i;

	for (i = 0; s && s[i] && j + 3 < cap; i++) {
		if (s[i] == '"' || s[i] == '\\')
			out[j++] = '\\';
		out[j++] = s[i];
	}
	out[j] = '\0';
}

static void sse_text(const char *text)
{
	char t[2048];

	jesc(t, sizeof(t), text);
	snprintf(g_sse[0], sizeof(g_sse[0]),
		 "data: {\"choices\":[{\"delta\":{\"role\":\"assistant\","
		 "\"content\":\"%s\"}}]}\n\n"
		 "data: {\"choices\":[{\"delta\":{},"
		 "\"finish_reason\":\"stop\"}]}\n\n"
		 "data: {\"choices\":[],\"usage\":{\"prompt_tokens\":10,"
		 "\"completion_tokens\":5}}\n\n"
		 "data: [DONE]\n\n", t);
	g_seq[0] = g_sse[0];
	g_seq_n = 1;
	g_seq_i = 0;
}

static void sse_tool_then_text(const char *tool, const char *args_json,
			       const char *text)
{
	char a[2048];
	char t[2048];

	jesc(a, sizeof(a), args_json);
	jesc(t, sizeof(t), text);
	snprintf(g_sse[0], sizeof(g_sse[0]),
		 "data: {\"choices\":[{\"delta\":{\"role\":\"assistant\","
		 "\"tool_calls\":[{\"index\":0,\"id\":\"call_d1\","
		 "\"type\":\"function\",\"function\":{\"name\":\"%s\","
		 "\"arguments\":\"%s\"}}]}}]}\n\n"
		 "data: {\"choices\":[{\"delta\":{},"
		 "\"finish_reason\":\"tool_calls\"}]}\n\n"
		 "data: {\"choices\":[],\"usage\":{\"prompt_tokens\":40,"
		 "\"completion_tokens\":8}}\n\n"
		 "data: [DONE]\n\n", tool, a);
	snprintf(g_sse[1], sizeof(g_sse[1]),
		 "data: {\"choices\":[{\"delta\":{\"role\":\"assistant\","
		 "\"content\":\"%s\"}}]}\n\n"
		 "data: {\"choices\":[{\"delta\":{},"
		 "\"finish_reason\":\"stop\"}]}\n\n"
		 "data: {\"choices\":[],\"usage\":{\"prompt_tokens\":60,"
		 "\"completion_tokens\":6}}\n\n"
		 "data: [DONE]\n\n", t);
	g_seq[0] = g_sse[0];
	g_seq[1] = g_sse[1];
	g_seq_n = 2;
	g_seq_i = 0;
}

/* ---- 夹具 ---- */

static char tmpdir[256];
static char g_dbp[320];

/* 只读计数（验证工具真的落库执行过；开新连接读同库） */
static int db_count(const char *sql)
{
	sqlite3 *h = NULL;
	sqlite3_stmt *st = NULL;
	int n = -1;

	if (sqlite3_open_v2(g_dbp, &h, SQLITE_OPEN_READONLY, NULL) !=
	    SQLITE_OK) {
		if (h)
			sqlite3_close(h);
		return -1;
	}
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK &&
	    sqlite3_step(st) == SQLITE_ROW)
		n = sqlite3_column_int(st, 0);
	if (st)
		sqlite3_finalize(st);
	sqlite3_close(h);
	return n;
}

static void write_file(const char *path, const char *body)
{
	FILE *f = fopen(path, "wb");

	if (!f)
		return;
	fwrite(body, 1, strlen(body), f);
	fclose(f);
}

static void opts_base(occ_loop_opts *o, occ_w2_gate *g, const char *prompt)
{
	memset(o, 0, sizeof(*o));
	o->prompt = prompt;
	o->llm_call = fake_llm_call;
	o->stream_out = tmpfile();
	o->workdir = tmpdir;
	o->w2 = g;
	o->text_only = 0;
	o->no_pending = 1;
}

/* 给 desktop_drill.sh 造 pending 会话：assistant(toolCall, interim=1) 后
 * 把状态置 interrupted（= occ unstuck 之后的真实形态），输出
 * "ses_...\tdev:ino"。 */
static int make_pending(const char *path)
{
	char err[512];
	occ_db *db;
	occ_session_row s;
	occ_tool_call call = { "call_pending_1", "read",
			       "{\"path\":\"/nonexistent/b5-pending\"}" };
	struct stat info;

	if (!path || path[0] != '/') {
		fputs("test_desktop: --make-pending 需要绝对路径\n", stderr);
		return 2;
	}
	db = occ_db_open(path, err, sizeof(err));
	if (!db) {
		fprintf(stderr, "test_desktop: %s\n", err);
		return 1;
	}
	if (occ_session_create(db, "", &s, err, sizeof(err)) ||
	    occ_msg_add_assistant_ex(db, s.id, "", NULL, &call, 1, NULL, 0,
				     "tool_calls", 1, NULL, 0, err,
				     sizeof(err)) ||
	    occ_session_set_status(db, s.id, "interrupted", err,
				   sizeof(err))) {
		fprintf(stderr, "test_desktop: %s\n", err);
		occ_db_close(db);
		return 1;
	}
	if (stat(path, &info)) {
		fprintf(stderr, "test_desktop: stat %s\n", path);
		occ_db_close(db);
		return 1;
	}
	printf("%s\t%jx:%jx\n", s.id, (uintmax_t)info.st_dev,
	       (uintmax_t)info.st_ino);
	fflush(stdout);
	occ_db_close(db);
	return 0;
}

int main(int argc, char **argv)
{
	char err[512] = "";
	char datafile[320];
	char sessions[300];
	char snaps[300];
	char traces[300];
	occ_db *db;
	occ_provider p;
	occ_loop_opts opts;
	occ_loop_result res;
	occ_w2_gate gate;
	int rc;

	if (argc == 3 && !strcmp(argv[1], "--make-pending"))
		return make_pending(argv[2]);

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/occ_desktop_t_%d",
		 (int)getpid());
	mkdir(tmpdir, 0700);
	setenv("HOME", tmpdir, 1);
	snprintf(sessions, sizeof(sessions), "%s/sessions", tmpdir);
	snprintf(snaps, sizeof(snaps), "%s/snaps", tmpdir);
	snprintf(traces, sizeof(traces), "%s/trace", tmpdir);
	setenv("OCC_SESSIONS_DIR", sessions, 1);
	setenv("OCC_SNAPROOT", snaps, 1);
	setenv("OCC_TRACE_DIR", traces, 1);
	/* 工具清单固定为基础 9 件（环境外的开关不得改变断言面） */
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	unsetenv("OCC_NETCFG_TOOLS");
	unsetenv("OCC_ORCH_TOOLS");
	unsetenv("OCC_KERNEL_TOOLS");
	unsetenv("OCC_MODEL_TOOLS");

	snprintf(g_dbp, sizeof(g_dbp), "%s/sessions.db", tmpdir);
	db = occ_db_open(g_dbp, err, sizeof(err));
	OK(db != NULL, "db-open");
	if (!db)
		return 1;

	memset(&p, 0, sizeof(p));
	p.proto = OCC_PROTO_OPENAI_COMPAT;
	snprintf(p.model, sizeof(p.model), "mock-desktop");
	snprintf(p.base_url, sizeof(p.base_url), "http://127.0.0.1:1");

	/* ---- 面1：no_pending 保留工具面（R 工具真执行 + 审计一行） ---- */
	{
		char args[512];

		snprintf(datafile, sizeof(datafile), "%s/readme.txt",
			 tmpdir);
		write_file(datafile, "desktop-read-body\n");
		snprintf(args, sizeof(args), "{\"path\":\"%s\"}", datafile);
		sse_tool_then_text("read", args, "DESKTOP-READ-DONE");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "读文件");
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk1-rc-ok");
		OK(g_req_ntools == 9, "desk1-tool-surface-9");
		OK(res.text && strstr(res.text, "DESKTOP-READ-DONE") != NULL,
		   "desk1-final-reply");
		OK(strstr(g_req_dump, "desktop-read-body") != NULL,
		   "desk1-tool-result-fed-back");
		OK(g_audit_n == 1, "desk1-audit-exactly-one-line");
		OK(audit_has("tool=read "), "desk1-audit-tool-read");
		OK(audit_has("danger=R"), "desk1-audit-danger-R");
		OK(audit_has("confirm=read-tool"), "desk1-audit-confirm");
		OK(audit_has("result=OK"), "desk1-audit-result-ok");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面2：text_only 语义未变（无工具面 + tool_call 判失败） ---- */
	{
		char args[512];

		snprintf(args, sizeof(args), "{\"path\":\"%s\"}", datafile);
		sse_tool_then_text("read", args, "SHOULD-NOT-APPEAR");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "纯文本");
		opts.text_only = 1;
		opts.no_pending = 0;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_ELLM, "desk2-text-only-rc-ellm");
		OK(g_req_ntools == 0, "desk2-text-only-no-tools");
		OK(strstr(err, "unrequested tool call") != NULL,
		   "desk2-text-only-message");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面3：no_pending 只拦 pending（unstuck 残留形态） ---- */
	{
		occ_session_row s;
		occ_tool_call call = { "call_p1", "read",
				       "{\"path\":\"/nonexistent/b5-pend\"}" };

		OK(occ_session_create(db, "mock", &s, err, sizeof(err)) == 0,
		   "desk3-create");
		OK(occ_msg_add_assistant_ex(db, s.id, "", NULL, &call, 1,
					    NULL, 0, "tool_calls", 1,
					    NULL, 0, err,
					    sizeof(err)) == 0,
		   "desk3-pending-row");
		OK(occ_session_set_status(db, s.id, "interrupted", err,
					  sizeof(err)) == 0,
		   "desk3-status-interrupted");
		sse_text("SHOULD-NOT-REACH-THIS-TURN");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "继续");
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, s.id, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_EBUSY, "desk3-no-pending-ebusy");
		OK(strstr(err, "pending tool calls") != NULL,
		   "desk3-no-pending-message");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* 对照：no_pending=0 时同会话照旧续跑待办（--recover 语义
		 * 不变）——prompt=NULL 走重放，pending 先执行再收口。 */
		sse_text("PENDING-EXECUTED");
		audit_reset();
		opts_base(&opts, &gate, NULL);
		opts.no_pending = 0;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, s.id, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk3-control-rc-ok");
		OK(res.text && strstr(res.text, "PENDING-EXECUTED") != NULL,
		   "desk3-control-text");
		OK(db_count("SELECT COUNT(*) FROM occ_toolcall"
			    " WHERE tool='read' AND rc=1") == 1,
		   "desk3-control-pending-executed");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面4：W2 restricted → tier-deny，文件不落 ---- */
	{
		const char *target = "/opt/aikernel_b5_desktop_probe.txt";
		char args[512];

		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"NO-WRITE\"}",
			 target);
		unlink(target);
		sse_tool_then_text("write", args, "WRITE-ATTEMPTED");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk4-rc-ok");
		OK(access(target, F_OK) != 0, "desk4-no-file-written");
		OK(strstr(g_req_dump, "当前档位不允许高危写") != NULL,
		   "desk4-tier-deny-fed-back");
		OK(g_audit_n == 1, "desk4-audit-exactly-one-line");
		OK(audit_has("tool=write"), "desk4-audit-tool-write");
		OK(audit_has("result=DENY"), "desk4-audit-deny");
		OK(audit_has("confirm=tier-deny"),
		   "desk4-audit-confirm-tier-deny");
		OK(!audit_has("danger=R"), "desk4-audit-no-r-line");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面5：W2 privileged 且无确认面 → CONFIRM=unattended ---- */
	{
		const char *target = "/opt/aikernel_b5_desktop_probe.txt";
		char args[512];

		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"NO-WRITE\"}",
			 target);
		unlink(target);
		sse_tool_then_text("write", args, "WRITE-ATTEMPTED");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_PRIVILEGED;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk5-rc-ok");
		OK(access(target, F_OK) != 0, "desk5-no-file-written");
		OK(strstr(g_req_dump, "headless 默认拒绝") != NULL,
		   "desk5-unattended-fed-back");
		OK(g_audit_n == 1, "desk5-audit-exactly-one-line");
		OK(audit_has("tool=write"), "desk5-audit-tool-write");
		OK(audit_has("result=CONFIRM=unattended"),
		   "desk5-audit-unattended");
		OK(audit_has("confirm=none"), "desk5-audit-confirm-none");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面6：read_only=1（桌面入口）只放 R：write 域内(W1)被
	 *      DENY readonly-entry；read 照常执行 ---- */
	{
		char target[320];
		char args[512];

		snprintf(target, sizeof(target), "%s/readonly-probe.txt",
			 tmpdir);
		unlink(target);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"RO-SHOULD-NOT\"}",
			 target);
		sse_tool_then_text("write", args, "WRITE-ATTEMPTED");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.read_only = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk6-write-rc-ok");
		OK(access(target, F_OK) != 0, "desk6-write-no-file");
		OK(strstr(g_req_dump, "只开只读面") != NULL,
		   "desk6-readonly-denied-fed-back");
		OK(g_audit_n == 1, "desk6-audit-exactly-one-line");
		OK(audit_has("tool=write"), "desk6-audit-tool-write");
		OK(audit_has("result=DENY"), "desk6-audit-deny");
		OK(audit_has("confirm=readonly-entry"),
		   "desk6-audit-confirm-readonly");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* 同一 read_only=1 下 R 工具照常 */
		snprintf(args, sizeof(args), "{\"path\":\"%s\"}", datafile);
		sse_tool_then_text("read", args, "READONLY-READ-OK");
		audit_reset();
		opts_base(&opts, &gate, "读文件");
		opts.read_only = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk6-read-rc-ok");
		OK(res.text && strstr(res.text, "READONLY-READ-OK") != NULL,
		   "desk6-read-reply");
		OK(g_audit_n == 1 && audit_has("danger=R"),
		   "desk6-read-audit-r");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面7：read_only=0（控制台/-p 口径）+ no_pending=1 → 同
	 *      write 调用照旧执行（门只在桌面入口） ---- */
	{
		char target[320];
		char args[512];
		FILE *f;

		snprintf(target, sizeof(target), "%s/writable-probe.txt",
			 tmpdir);
		unlink(target);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"WRITE-OK\"}",
			 target);
		sse_tool_then_text("write", args, "WRITE-DONE");
		memset(&gate, 0, sizeof(gate));
		gate.tier = OCC_W2_TIER_RESTRICTED;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.read_only = 0;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err,
				  sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk7-rc-ok");
		f = fopen(target, "rb");
		OK(f != NULL, "desk7-file-written");
		if (f) {
			char body[64];
			size_t n = fread(body, 1, sizeof(body) - 1, f);

			body[n] = '\0';
			OK(!strcmp(body, "WRITE-OK"), "desk7-file-content");
			fclose(f);
		}
		OK(!audit_has("readonly-entry"), "desk7-no-readonly-deny");
		OK(res.text && strstr(res.text, "WRITE-DONE") != NULL,
		   "desk7-reply");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面8：桌面 env 工具面锁定——26 件；R 只允许只读白名单，
	 *      其余一律非 R（read_only 门拒）。防将来新增/改档误把有副
	 *      作用的工具标 R 而被桌面放行。 ---- */
	{
		occ_tool_ctx c0;
		const occ_tool_def *defs;
		const occ_tool_def *rd;
		size_t n = 0, rn = 0, i, j;
		int r_count = 0, nr_count = 0, bad = 0;

		setenv("OCC_READ_TOOLS", "1", 1);
		setenv("OCC_RECALL_TOOL", "1", 1);
		setenv("OCC_NETCFG_TOOLS", "1", 1);
		memset(&c0, 0, sizeof(c0));
		c0.workdir = tmpdir;
		defs = occ_tool_defs(&n);
		rd = occ_read_tool_defs(&rn);
		OK(n == 26, "desk8-desktop-tool-count-26");
		for (i = 0; i < n; i++) {
			const char *arg = "{}";
			const char *risk;
			int expect_r;

			if (!strcmp(defs[i].name, "config_write_network"))
				arg = "{\"action\":\"show\"}";
			risk = occ_tool_effective_risk(&c0, defs[i].name,
						       arg);
			printf("desk8 tool=%s risk=%s\n", defs[i].name,
			       risk);
			expect_r = !strcmp(defs[i].name, "read") ||
				   !strcmp(defs[i].name, "glob") ||
				   !strcmp(defs[i].name, "grep") ||
				   !strcmp(defs[i].name, "recall") ||
				   !strcmp(defs[i].name,
					   "config_write_network");
			for (j = 0; rd && j < rn; j++)
				if (!strcmp(rd[j].name, defs[i].name))
					expect_r = 1;
			if (!strcmp(risk, "R") && !expect_r) {
				printf("FAIL desk8: %s risk=R not in"
				       " allowlist\n", defs[i].name);
				bad = 1;
			}
			if (expect_r && strcmp(risk, "R") != 0) {
				printf("FAIL desk8: %s expected R got %s\n",
				       defs[i].name, risk);
				bad = 1;
			}
			if (!strcmp(risk, "R"))
				r_count++;
			else
				nr_count++;
		}
		OK(r_count == 20, "desk8-r-count-20");
		OK(nr_count == 6, "desk8-nonr-count-6");
		OK(!bad, "desk8-r-allowlist");
		/* 即使开关把 task/model_* 也注册进来，非 R 仍进不了桌面：
		 * task=W1、model_benchmark=W1、install/remove=W2。 */
		OK(strcmp(occ_tool_effective_risk(&c0, "task", "{}"),
			  "R") != 0, "desk8-task-not-r");
		OK(strcmp(occ_tool_effective_risk(&c0, "model_benchmark",
						  "{}"), "R") != 0,
		   "desk8-model-benchmark-not-r");
		OK(strcmp(occ_tool_effective_risk(&c0, "model_install",
						  "{}"), "R") != 0,
		   "desk8-model-install-not-r");
		OK(strcmp(occ_tool_effective_risk(&c0, "model_remove",
						  "{}"), "R") != 0,
		   "desk8-model-remove-not-r");
		unsetenv("OCC_READ_TOOLS");
		unsetenv("OCC_RECALL_TOOL");
		unsetenv("OCC_NETCFG_TOOLS");
	}

	occ_db_close(db);
	printf("test_desktop: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
