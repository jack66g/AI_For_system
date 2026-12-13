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
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "occ_core/occ_loop.h"
#include "occ_core/occ_session.h"
#include "occ_llm/occ_llm.h"
#include "occ_tools/occ_tools.h"
#include "occ_tools/read_tools.h"
#include "policy/ai_user_policy.h"
#include "desktop/occ_chat.h"	/* LD-01：M/S/N 帧常量 */

#include <sqlite3.h>

/* ---- occ.c 并入本 TU（设置错误句显示面直测） ----
 * /permission、/autocompact 的状态句由 occ.c 的静态函数拼装、经
 * tui_view_notice 交给显示面。occ.c 不在任何测试的链接集里，这里
 * 按仓内先例（tests/console/test_aik_seat_display.c）以改名 main
 * 把整个 occ.c 并入本 TU，直接驱动那两个静态入口；tui 的对象不在
 * 本测试链接集：tui_view_notice 用抓取桩接住交出的句子，其余 tui_*
 * 外部符号给空桩（仅满足链接，受测路径不达）。 */
#define main occ_main_under_test
#include "../../../user/ai-runtime/occ/occ.c"
#undef main

/* 抓取桩：记录最后一次交给显示面的句子 */
static char g_notice[8192];
static size_t g_notice_len;

void tui_view_notice(tui_view *v, const char *text)
{
	(void)v;
	if (!text)
		return;
	g_notice_len = (size_t)snprintf(g_notice, sizeof(g_notice), "%s",
					text);
}

/* 链接空桩：occ.c 引用、但本测试不链接的 tui/策略/内核配置面——受测
 * 路径不达，只须满足链接。逐一抄原型太脆：这里每个符号定义同一个
 * 空体，再用汇编 .set 把符号名别名到它（仅 ELF/ GNU as；仓内测试
 * 本就只在 Linux 构建机上跑）。 */
#define OCC_TEST_LINK_STUB(name) \
	long occ_test_stub_##name(void); \
	long occ_test_stub_##name(void) { return 0; } \
	__asm__(".globl " #name "\n.set " #name ", occ_test_stub_" #name);

OCC_TEST_LINK_STUB(ai_policy_audit)
OCC_TEST_LINK_STUB(ai_policy_init)
OCC_TEST_LINK_STUB(occ_desktop_model_setup)
OCC_TEST_LINK_STUB(occ_exit_marker_write)
OCC_TEST_LINK_STUB(occ_exit_marker_write_kind)
OCC_TEST_LINK_STUB(occ_kernel_config_get)
OCC_TEST_LINK_STUB(occ_kernel_config_overview)
OCC_TEST_LINK_STUB(occ_kernel_config_probe)
OCC_TEST_LINK_STUB(occ_kernel_config_set)
OCC_TEST_LINK_STUB(occ_zoom_edit_fbtermrc)
OCC_TEST_LINK_STUB(occ_zoom_index)
OCC_TEST_LINK_STUB(occ_zoom_size)
OCC_TEST_LINK_STUB(occ_zoom_step)
OCC_TEST_LINK_STUB(tui_data_items_free)
OCC_TEST_LINK_STUB(tui_data_lease_dir)
OCC_TEST_LINK_STUB(tui_data_lease_load)
OCC_TEST_LINK_STUB(tui_data_tools_load_ex)
OCC_TEST_LINK_STUB(tui_data_tools_path)
OCC_TEST_LINK_STUB(tui_data_trace_dir)
OCC_TEST_LINK_STUB(tui_data_trace_load)
OCC_TEST_LINK_STUB(tui_gate_authed_user)
OCC_TEST_LINK_STUB(tui_gate_enter)
OCC_TEST_LINK_STUB(tui_gate_path)
OCC_TEST_LINK_STUB(tui_gate_read_user)
OCC_TEST_LINK_STUB(tui_gate_verify)
OCC_TEST_LINK_STUB(tui_theme_current_preset)
OCC_TEST_LINK_STUB(tui_theme_preset_at)
OCC_TEST_LINK_STUB(tui_theme_preset_find)
OCC_TEST_LINK_STUB(tui_theme_write_ini)
OCC_TEST_LINK_STUB(tui_usage_ctx)
OCC_TEST_LINK_STUB(tui_usage_fmt)
OCC_TEST_LINK_STUB(tui_usage_items)
OCC_TEST_LINK_STUB(tui_usage_pct)
OCC_TEST_LINK_STUB(tui_utf8_clip_cols)
OCC_TEST_LINK_STUB(tui_view_close_overlay)
OCC_TEST_LINK_STUB(tui_view_create)
OCC_TEST_LINK_STUB(tui_view_destroy)
OCC_TEST_LINK_STUB(tui_view_exit_kind)
OCC_TEST_LINK_STUB(tui_view_flush)
OCC_TEST_LINK_STUB(tui_view_open_input)
OCC_TEST_LINK_STUB(tui_view_open_list)
OCC_TEST_LINK_STUB(tui_view_overlay_clear_input)
OCC_TEST_LINK_STUB(tui_view_overlay_id)
OCC_TEST_LINK_STUB(tui_view_overlay_open)
OCC_TEST_LINK_STUB(tui_view_overlay_status)
OCC_TEST_LINK_STUB(tui_view_paint)
OCC_TEST_LINK_STUB(tui_view_post)
OCC_TEST_LINK_STUB(tui_view_quit)
OCC_TEST_LINK_STUB(tui_view_refresh_sessions)
OCC_TEST_LINK_STUB(tui_view_run)
OCC_TEST_LINK_STUB(tui_view_scroll_info)
OCC_TEST_LINK_STUB(tui_view_set_assist_label)
OCC_TEST_LINK_STUB(tui_view_set_busy)
OCC_TEST_LINK_STUB(tui_view_top_anchor)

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
static char g_audit_file[320];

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

/* ---- B5 后半：confirm 模式帧协议台架（起真 ./occ 子进程） ----
 *
 * 单测面覆盖门语义（confirm_writes + 回调/stub）；帧面必须打真 occ
 * 二进制（occ.c 不链进本单测），故本文件内置一个最小回环 SSE mock
 * 与子进程驱动：P 帧输入 → C 帧 → A 帧 y/n/s/坏帧/超时/EOF。全程
 * HOME/DB/POLICY 隔离，不触网（127.0.0.1 mock）、不碰用户资产。 */

#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>

static int g_confirm_stub_calls;

/* LD-01：子进程环境开关（PERMS 握手 / OCC_USER_TIER 覆盖）。
 * 缺省=都不设（既有用例与旧桌面协议逐字节相同的兼容面，拍板 F）。 */
static int g_child_perms;
static const char *g_child_tier;

static int gate_confirm_yes(void *ud, const char *title, const char *detail)
{
	(void)ud;
	(void)title;
	(void)detail;
	g_confirm_stub_calls++;
	return 1;
}

static int gate_confirm_no(void *ud, const char *title, const char *detail)
{
	(void)ud;
	(void)title;
	(void)detail;
	g_confirm_stub_calls++;
	return 0;
}

/* TUI s 语义桩：ud=gate；入表成功=放行，不可放行=拒 */
static int gate_confirm_s(void *ud, const char *title, const char *detail)
{
	occ_w2_gate *g = ud;

	(void)title;
	(void)detail;
	g_confirm_stub_calls++;
	return occ_w2_ses_allow_add_if_allowed(g) == 0;
}

struct mock_llm {
	int listen_fd;
	int port;
	pthread_t thread;
	char path[320];
	volatile int stop;
};

static struct mock_llm g_mock = { .listen_fd = -1 };

static long long now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000L;
}

static int fd_write_all(int fd, const void *buf, size_t len)
{
	const char *p = buf;

	while (len) {
		ssize_t n = write(fd, p, len);

		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return -1;
		p += n;
		len -= (size_t)n;
	}
	return 0;
}

static int fd_read_full(int fd, void *buf, size_t len)
{
	unsigned char *p = buf;

	while (len) {
		ssize_t n = read(fd, p, len);

		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return -1;
		p += n;
		len -= (size_t)n;
	}
	return 0;
}

static void mock_reply(int fd, const char *body)
{
	char head[256];
	int n = snprintf(head, sizeof(head),
			 "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n"
			 "Content-Length: %zu\r\nConnection: close\r\n\r\n",
			 strlen(body));

	fd_write_all(fd, head, (size_t)n);
	fd_write_all(fd, body, strlen(body));
}

/* 请求体最后一条消息的 role 是否 tool（=模型已看到工具结果）。只看
 * 最后出现的 "role" 键——历史里旧 tool_call_id 不得误判本轮。 */
static int body_last_role_is_tool(const char *body)
{
	const char *p = body, *last = NULL;

	while ((p = strstr(p, "\"role\"")) != NULL) {
		last = p;
		p += 6;
	}
	if (!last)
		return 0;
	last += 6;
	while (*last == ' ' || *last == '\t' || *last == '\r' ||
	       *last == '\n')
		last++;
	if (*last != ':')
		return 0;
	last++;
	while (*last == ' ' || *last == '\t' || *last == '\r' ||
	       *last == '\n')
		last++;
	return strncmp(last, "\"tool\"", 6) == 0;
}

static void *mock_loop(void *arg)
{
	struct mock_llm *m = arg;

	while (!m->stop) {
		int fd = accept(m->listen_fd, NULL, NULL);
		char req[32768];
		size_t used = 0, header = 0, need = 0;
		char *end;

		if (fd < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		while (used < sizeof(req) - 1) {
			ssize_t n = read(fd, req + used,
					 sizeof(req) - 1 - used);

			if (n < 0 && errno == EINTR)
				continue;
			if (n <= 0)
				break;
			used += (size_t)n;
			req[used] = '\0';
			end = strstr(req, "\r\n\r\n");
			if (end) {
				header = (size_t)(end - req) + 4;
				break;
			}
		}
		req[used] = '\0';
		if (header) {
			char *cl = strstr(req, "Content-Length:");

			if (cl)
				need = header +
				       (size_t)strtoul(cl + 15, NULL, 10);
			while (used < need && used < sizeof(req) - 1) {
				ssize_t n = read(fd, req + used,
						 sizeof(req) - 1 - used);

				if (n <= 0)
					break;
				used += (size_t)n;
			}
			req[used] = '\0';
		}
		/* 工具结果回投（最后一条 role=tool）→ 收口文本；否则发
		 * write toolCall（目标=g_mock.path，演练侧先设好）。 */
		if (header && body_last_role_is_tool(req + header)) {
			mock_reply(fd,
				   "data: {\"choices\":[{\"delta\":{\"role\":"
				   "\"assistant\",\"content\":"
				   "\"CONFIRM-TURN-DONE\"}}]}\n\n"
				   "data: {\"choices\":[{\"delta\":{},"
				   "\"finish_reason\":\"stop\"}]}\n\n"
				   "data: [DONE]\n\n");
		} else if (header) {
			char args[640], escaped[1400], body[2048];
			size_t i, j = 0;

			snprintf(args, sizeof(args),
				 "{\"path\":\"%s\",\"content\":\"P/A-WRITE\"}",
				 m->path);
			for (i = 0; args[i] && j + 3 < sizeof(escaped); i++) {
				if (args[i] == '"' || args[i] == '\\')
					escaped[j++] = '\\';
				escaped[j++] = args[i];
			}
			escaped[j] = '\0';
			snprintf(body, sizeof(body),
				 "data: {\"choices\":[{\"delta\":{\"role\":"
				 "\"assistant\",\"tool_calls\":[{\"index\":0,"
				 "\"id\":\"call_c1\",\"type\":\"function\","
				 "\"function\":{\"name\":\"write\","
				 "\"arguments\":\"%s\"}}]}}]}\n\n"
				 "data: {\"choices\":[{\"delta\":{},"
				 "\"finish_reason\":\"tool_calls\"}]}\n\n"
				 "data: [DONE]\n\n", escaped);
			mock_reply(fd, body);
		}
		close(fd);
	}
	return NULL;
}

static int mock_start(const char *path)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);

	snprintf(g_mock.path, sizeof(g_mock.path), "%s", path);
	g_mock.listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (g_mock.listen_fd < 0)
		return -1;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = 0;
	if (bind(g_mock.listen_fd, (struct sockaddr *)&addr, sizeof(addr)) ||
	    listen(g_mock.listen_fd, 16) ||
	    getsockname(g_mock.listen_fd, (struct sockaddr *)&addr, &len)) {
		close(g_mock.listen_fd);
		g_mock.listen_fd = -1;
		return -1;
	}
	g_mock.port = ntohs(addr.sin_port);
	if (pthread_create(&g_mock.thread, NULL, mock_loop, &g_mock)) {
		close(g_mock.listen_fd);
		g_mock.listen_fd = -1;
		return -1;
	}
	return 0;
}

static void mock_stop(void)
{
	struct sockaddr_in addr;

	if (g_mock.listen_fd < 0)
		return;
	g_mock.stop = 1;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons((uint16_t)g_mock.port);
	{
		int fd = socket(AF_INET, SOCK_STREAM, 0);

		if (fd >= 0) {
			(void)connect(fd, (struct sockaddr *)&addr,
				      sizeof(addr));
			close(fd);
		}
	}
	pthread_join(g_mock.thread, NULL);
	close(g_mock.listen_fd);
	g_mock.listen_fd = -1;
}

struct turn_child {
	pid_t pid;
	int in_fd;
	int out_fd;
};

static int occ_binary_path(char *out, size_t cap)
{
	char exe[512];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	char *slash;

	if (n <= 0 || (size_t)n >= sizeof(exe))
		return -1;
	exe[n] = '\0';
	slash = strrchr(exe, '/');
	if (!slash)
		return -1;
	*slash = '\0';			/* …/occ/tests */
	slash = strrchr(exe, '/');
	if (!slash)
		return -1;
	*slash = '\0';			/* …/occ */
	if (strlen(exe) + 5 > cap)
		return -1;
	memcpy(out, exe, strlen(exe));
	memcpy(out + strlen(exe), "/occ", 4);
	out[strlen(exe) + 4] = '\0';
	return access(out, X_OK);
}

static int send_frame(int fd, char opcode, const char *payload, size_t len)
{
	unsigned char header[3] = { (unsigned char)opcode,
				    (unsigned char)(len >> 8),
				    (unsigned char)len };

	return fd_write_all(fd, header, sizeof(header)) ||
	       fd_write_all(fd, payload, len) ? -1 : 0;
}

/* R1-D4：跑一个非会话子命令（真 occ 二进制：occ theme default），
 * stderr 落 errpath、stdout 落 outpath；返回退出码（-1=fork/exec
 * 失败/信号死）。失败路径都在 stderr 说真话（exec 失败原因、哪个
 * 信号）：「退出码非 0 且 stderr 空」无从排查，是测试自己的盲区。
 * 子进程清掉桌面/档位通道变量，HOME 等继承测试进程（tmp 树）。
 *
 * 泄漏检查对所有子进程开着：theme/zoom 的早退分支已改为经 main
 * 末尾的 out 关库句柄，不再有「不关库、退出码被消毒剂翻成 1」
 * 的面——早先只对这一个子进程加的 detect_leaks=0 豁免随之取消。 */
static int run_occ_subcmd(const char *errpath, const char *outpath)
{
	char exe[512];
	pid_t pid;
	int st = -1;

	if (occ_binary_path(exe, sizeof(exe))) {
		fprintf(stderr,
			"run_occ_subcmd: occ binary unusable (errno=%s)\n",
			strerror(errno));
		return -1;
	}
	pid = fork();
	if (pid == 0) {
		int ef = open(errpath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
		int nf = outpath ? open(outpath, O_WRONLY | O_CREAT | O_TRUNC,
					0600)
				 : open("/dev/null", O_WRONLY);

		if (nf >= 0) {
			dup2(nf, STDOUT_FILENO);
			close(nf);
		}
		if (ef >= 0) {
			dup2(ef, STDERR_FILENO);
			close(ef);
		}
		unsetenv("OCC_USER_TIER");
		unsetenv("OCC_DESKTOP_CONFIRM");
		unsetenv("OCC_DESKTOP_PERMS");
		unsetenv("OCC_DESKTOP_SES_ALLOW");
		execl(exe, exe, "theme", "default", (char *)NULL);
		fprintf(stderr, "exec %s failed: %s\n", exe,
			strerror(errno));
		_exit(127);
	}
	if (pid < 0)
		return -1;
	if (waitpid(pid, &st, 0) < 0)
		return -1;
	if (!WIFEXITED(st)) {
		fprintf(stderr,
			"run_occ_subcmd: child died by signal %d\n",
			WIFSIGNALED(st) ? WTERMSIG(st) : 0);
		return -1;
	}
	return WEXITSTATUS(st);
}

static int turn_start(struct turn_child *t, const char *db, const char *sid,
		      const char *ident, const char *prompt, int confirm,
		      const char *ses_allow, const char *timeout_ms,
		      const char *policy)
{
	int to_child[2], from_child[2];
	char exe[512];

	memset(t, 0, sizeof(*t));
	t->in_fd = t->out_fd = -1;
	if (occ_binary_path(exe, sizeof(exe)) || pipe(to_child) ||
	    pipe(from_child))
		return -1;
	t->pid = fork();
	if (t->pid < 0)
		return -1;
	if (t->pid == 0) {
		int nullfd = open("/dev/null", O_WRONLY);

		dup2(to_child[0], STDIN_FILENO);
		dup2(from_child[1], STDOUT_FILENO);
		if (nullfd >= 0)
			dup2(nullfd, STDERR_FILENO);
		close(to_child[0]);
		close(to_child[1]);
		close(from_child[0]);
		close(from_child[1]);
		if (confirm) {
			setenv("OCC_DESKTOP_CONFIRM", "1", 1);
			if (ses_allow)
				setenv("OCC_DESKTOP_SES_ALLOW", ses_allow, 1);
			else
				unsetenv("OCC_DESKTOP_SES_ALLOW");
		} else {
			unsetenv("OCC_DESKTOP_CONFIRM");
			unsetenv("OCC_DESKTOP_SES_ALLOW");
		}
		if (timeout_ms)
			setenv("OCC_DESKTOP_CONFIRM_TIMEOUT_MS", timeout_ms,
			       1);
		else
			unsetenv("OCC_DESKTOP_CONFIRM_TIMEOUT_MS");
		if (policy)
			setenv("AIKERNEL_POLICY", policy, 1);
		else
			unsetenv("AIKERNEL_POLICY");
		if (g_child_perms)
			setenv("OCC_DESKTOP_PERMS", "1", 1);
		else
			unsetenv("OCC_DESKTOP_PERMS");
		if (g_child_tier)
			setenv("OCC_USER_TIER", g_child_tier, 1);
		else
			unsetenv("OCC_USER_TIER");
		execl(exe, exe, "--desktop-chat", db, sid, ident,
		      (char *)NULL);
		_exit(127);
	}
	close(to_child[0]);
	close(from_child[1]);
	t->in_fd = to_child[1];
	t->out_fd = from_child[0];
	if (confirm) {
		/* LD-01：prompt==NULL=PERMS 握手面——P 由用例在 M/S/N
		 * 之后手动发（OCC 先发 M、再收 setup 帧）。 */
		if (!prompt)
			return 0;
		return send_frame(t->in_fd, 'P', prompt, strlen(prompt));
	}
	if (fd_write_all(t->in_fd, prompt, strlen(prompt)))
		return -1;
	close(t->in_fd);		/* plain：读到 EOF */
	t->in_fd = -1;
	return 0;
}

/* 0=ok，1=超时，2=EOF/错 */
static int turn_read_frame(struct turn_child *t, int timeout_ms, char *op,
			   char *payload, size_t cap, size_t *len)
{
	struct pollfd pfd = { .fd = t->out_fd, .events = POLLIN };
	unsigned char header[3];
	int rc;

	if (timeout_ms < 0)
		timeout_ms = 0;
	rc = poll(&pfd, 1, timeout_ms);
	if (rc == 0)
		return 1;
	if (rc < 0)
		return 2;
	if (fd_read_full(t->out_fd, header, sizeof(header)))
		return 2;
	*len = ((size_t)header[1] << 8) | header[2];
	if (*len > cap)
		return 2;
	if (fd_read_full(t->out_fd, payload, *len))
		return 2;
	*op = (char)header[0];
	return 0;
}

/* 读到 C 帧（*got_c=1）或 EOF/超时（*got_c=0）；T 文本累积。 */
static void turn_read_until(struct turn_child *t, int timeout_ms,
			    char *text, size_t tcap, size_t *tlen,
			    char *cframe, size_t ccap, int *got_c)
{
	long long deadline = now_ms() + timeout_ms;
	char payload[2048], op;
	size_t len;

	*got_c = 0;
	if (cframe && ccap)
		cframe[0] = '\0';
	for (;;) {
		long long remain = deadline - now_ms();
		int rc;

		if (remain <= 0)
			return;
		rc = turn_read_frame(t, (int)remain, &op, payload,
				     sizeof(payload), &len);
		if (rc)
			return;
		if (op == 'T') {
			if (*tlen + len < tcap) {
				memcpy(text + *tlen, payload, len);
				*tlen += len;
				text[*tlen] = '\0';
			}
		} else if (op == 'C') {
			if (cframe && len < ccap) {
				memcpy(cframe, payload, len);
				cframe[len] = '\0';
			}
			*got_c = 1;
			return;
		}
	}
}

static void turn_drain(struct turn_child *t, int timeout_ms,
		       char *text, size_t tcap, size_t *tlen)
{
	long long deadline = now_ms() + timeout_ms;
	char payload[2048], op;
	size_t len;

	for (;;) {
		long long remain = deadline - now_ms();

		if (remain <= 0)
			return;
		if (turn_read_frame(t, (int)remain, &op, payload,
				    sizeof(payload), &len))
			return;
		if (op == 'T' && *tlen + len < tcap) {
			memcpy(text + *tlen, payload, len);
			*tlen += len;
			text[*tlen] = '\0';
		}
	}
}

static int turn_finish(struct turn_child *t, int *child_rc)
{
	int st = 0, waited = 0;

	if (t->in_fd >= 0) {
		close(t->in_fd);
		t->in_fd = -1;
	}
	if (t->out_fd >= 0) {
		close(t->out_fd);
		t->out_fd = -1;
	}
	while (waitpid(t->pid, &st, WNOHANG) == 0) {
		struct timespec nap = { .tv_sec = 0, .tv_nsec = 20000000L };

		if (waited >= 10000) {
			kill(t->pid, SIGKILL);
			waitpid(t->pid, &st, 0);
			break;
		}
		nanosleep(&nap, NULL);
		waited += 20;
	}
	*child_rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
	return 0;
}

static void turn_abort(struct turn_child *t)
{
	if (t->in_fd >= 0)
		close(t->in_fd);
	if (t->out_fd >= 0)
		close(t->out_fd);
	t->in_fd = t->out_fd = -1;
	if (t->pid > 0) {
		kill(t->pid, SIGKILL);
		waitpid(t->pid, NULL, 0);
	}
	t->pid = 0;
}

enum { ANSWER_SEND, ANSWER_SILENT, ANSWER_EOF };

/* 一轮 confirm 模式对话（真 occ 子进程）：发 P，等 C，按 mode 应答，
 * 收尾。返回 0=完整跑完；-1=台架失败（已 kill 子进程）。 */
static int confirm_turn(const char *db, const char *sid, const char *ident,
			const char *prompt, const char *answer, int answer_mode,
			const char *ses_allow, const char *timeout_ms,
			const char *policy, char *text, size_t tcap,
			char *cframe, size_t ccap, int *got_c, int *child_rc,
			long long *elapsed_ms)
{
	struct turn_child t;
	size_t tlen = 0;
	long long t0 = now_ms();
	int rc;

	text[0] = '\0';
	if (turn_start(&t, db, sid, ident, prompt, 1, ses_allow, timeout_ms,
		       policy)) {
		turn_abort(&t);
		return -1;
	}
	turn_read_until(&t, 20000, text, tcap, &tlen, cframe, ccap, got_c);
	if (*got_c && answer_mode == ANSWER_SEND) {
		if (send_frame(t.in_fd, 'A', answer, strlen(answer))) {
			turn_abort(&t);
			return -1;
		}
	} else if (*got_c && answer_mode == ANSWER_EOF) {
		close(t.in_fd);
		t.in_fd = -1;
	}
	turn_drain(&t, 30000, text, tcap, &tlen);
	rc = turn_finish(&t, child_rc);
	*elapsed_ms = now_ms() - t0;
	return rc;
}

static int audit_file_count(const char *needle)
{
	FILE *f = fopen(g_audit_file, "rb");
	char line[2048];
	int count = 0;

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f))
		if (strstr(line, needle))
			count++;
	fclose(f);
	return count;
}

/* LD-01：任意文件行计数（settings.audit / settings.toml 断言用） */
static int file_line_count(const char *path, const char *needle)
{
	FILE *f = fopen(path, "rb");
	char line[2048];
	int count = 0;

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f))
		if (strstr(line, needle))
			count++;
	fclose(f);
	return count;
}

/* LD-01：M 帧字段提取（payload 按 TAB 分段；idx 从 0 起）。0=命中 */
static int mfield(const char *payload, int idx, char *out, size_t cap)
{
	char buf[AIK_CHAT_CHUNK_BYTES + 1];
	char *f[4];
	int n = 0;
	char *p;

	snprintf(buf, sizeof(buf), "%s", payload);
	f[n++] = buf;
	for (p = buf; *p && n < 4; p++) {
		if (*p == '\t') {
			*p = '\0';
			f[n++] = p + 1;
		}
	}
	if (idx >= n)
		return -1;
	snprintf(out, cap, "%s", f[idx]);
	return 0;
}


/* ---- 设置错误句在显示面的完整性（读侧缓冲与写侧 g_load_err 同径） ----
 * 造一个「加载失败且错误句尾部（路径末段）落在第 255 字节之后」的
 * 设置路径：OCC_SETTINGS_PATH 的倒数第二段建成普通文件，加载在
 * 「<g_dir> 不是目录——无法读写用户设置」处失败（g_dir=其父目录
 * 链：句首是路径、句尾是固定文案）——读侧缓冲若只有 255 字节，
 * 句子被截断，路径末段的标记丢失；与写侧同径后整句应原样到达
 * 显示面。 */
/* 一档夹具 = 「OCC_SETTINGS_PATH 倒数第二段是普通文件」：加载在
 * s_ensure_dir 处失败，错误句以 g_dir（=其父目录链）开头、尾为固定
 * 文案——g_dir 末段里的标记随句子交给显示面。rootlen 控制 g_dir
 * 长度：≈272 时句子约 330 字节（只压读侧 255 那层）；≈738 时句子
 * 约 790 字节 > 768（压显示句中转缓冲那层：旧 768 中转会在 767 处
 * 把尾段截掉）。 */
static void test_notice_one(size_t rootlen, const char *marker)
{
	char path[1104], err[512], pre[1104];
	int fd;
	size_t plen, mlen;
	struct tui_app a;
	char *p;

	snprintf(pre, sizeof(pre), "%s/d", tmpdir);
	while ((plen = strlen(pre)) < rootlen) {
		char seg[32];

		snprintf(seg, sizeof(seg), "/%016lx", (unsigned long)plen);
		strncat(pre, seg, sizeof(pre) - strlen(pre) - 1);
	}
	for (p = pre + strlen(tmpdir) + 1; *p; p++) {
		if (*p == '/') {
			*p = 0;
			mkdir(pre, 0700);
			*p = '/';
		}
	}
	fd = open(pre, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	if (fd >= 0)
		close(fd);
	mlen = strlen(marker);
	plen = strlen(pre);
	/* 守卫之上界保证放得下：「/<marker>-dir/settings.toml」+NUL 用
	 * memcpy 拼接，编译器可证 */
	if (plen + mlen + 20 > sizeof(path)) {
		OK(0, "notice: 夹具根过长（不构成受测面）");
		return;
	}
	memcpy(path, pre, plen);
	path[plen] = '/';
	memcpy(path + plen + 1, marker, mlen);
	memcpy(path + plen + 1 + mlen, "-dir/settings.toml", 19);
	setenv("OCC_SETTINGS_PATH", path, 1);
	err[0] = 0;
	(void)occ_settings_init(err, sizeof(err));	/* 失败 → 记全句 */

	memset(&a, 0, sizeof(a));
	pthread_mutex_init(&a.mu, NULL);
	a.view = (tui_view *)&a;	/* 抓取桩不看视图指针 */

	g_notice_len = 0;
	cmd_permission(&a, "");
	if (rootlen > 500)
		OK(g_notice_len > 767,
		   "notice(deep): /permission 显示句超过 767 字节（第三层不截）");
	OK(g_notice_len > 255 && strstr(g_notice, marker) != NULL &&
	   strstr(g_notice, "设置读取异常") != NULL,
	   "notice: /permission 显示句含句尾路径标记");
	g_notice_len = 0;
	cmd_autocompact(&a, "status");
	if (rootlen > 500)
		OK(g_notice_len > 767,
		   "notice(deep): /autocompact 显示句超过 767 字节（第三层不截）");
	OK(g_notice_len > 255 && strstr(g_notice, marker) != NULL &&
	   strstr(g_notice, "设置读取异常") != NULL,
	   "notice: /autocompact 显示句含句尾路径标记");
	pthread_mutex_destroy(&a.mu);

	/* 还原进程级设置面：本测试其余分节继续用 HOME 下的真设置 */
	unsetenv("OCC_SETTINGS_PATH");
	err[0] = 0;
	(void)occ_settings_init(err, sizeof(err));
}

static void test_notice_longpath(void)
{
	/* 浅档：g_dir≈285、出错句约 330 字节——读侧 255 那层的回归钉。 */
	test_notice_one(272, "lmtail9z");
	/* 深档：g_dir≈751、出错句约 790 字节 > 768——显示句中转缓冲
	 * 那层（旧 nb[768] 会在 767 处截掉尾段）。 */
	test_notice_one(738, "deepk9z7");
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

	/* LD-01：auto/full 档的 turn 在无 C/A 往返时收口更快——mock 线程
	 * 对已退出子进程的 HTTP 写会触发进程级 SIGPIPE。写面本就检查
	 * 返回值（fd_write_all/send_frame→-1），忽略信号让竞态退化为
	 * 可见的断言失败而不是测试进程暴毙。 */
	signal(SIGPIPE, SIG_IGN);

	if (argc == 3 && !strcmp(argv[1], "--make-pending"))
		return make_pending(argv[2]);

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/occ_desktop_t_%d",
		 (int)getpid());
	mkdir(tmpdir, 0700);
	setenv("HOME", tmpdir, 1);
	snprintf(g_audit_file, sizeof(g_audit_file), "%s/.aikernel/audit.log",
		 tmpdir);
	{
		char kdir[320];

		snprintf(kdir, sizeof(kdir), "%s/.aikernel", tmpdir);
		mkdir(kdir, 0700);
	}
	snprintf(sessions, sizeof(sessions), "%s/sessions", tmpdir);
	snprintf(snaps, sizeof(snaps), "%s/snaps", tmpdir);
	snprintf(traces, sizeof(traces), "%s/trace", tmpdir);
	setenv("OCC_SESSIONS_DIR", sessions, 1);
	setenv("OCC_SNAPROOT", snaps, 1);
	setenv("OCC_TRACE_DIR", traces, 1);
	/* 工具清单固定为基础 9 件（环境外的开关不得改变断言面）。
	 * B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——桌面语义务必显式 0
	 * （dtchat 只剔除继承值；真实桌面入口待主会话补 0，见交接）。 */
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	unsetenv("OCC_NETCFG_TOOLS");
	setenv("OCC_ORCH_TOOLS", "0", 1);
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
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

	/* ---- 面9（B5 后半）：confirm_writes=1 的 W1 确认门 ----
	 * y→文件落盘、审计恰一行 CONFIRM=yes/desktop；n→不落盘、
	 * CONFIRM=no/desktop-refused；无回调→CONFIRM=unattended/none；
	 * s→入会话表，第二次同键免问 ALLOW/session。W1 门不放
	 * w2_confirmed 是代码结构保证（W1 分支不写该位）；可观察面=
	 * W1 放行/拒绝与审计，域外写仍归 W2 门（面4/5）。 */
	{
		char target[320], args[512];

		/* y */
		snprintf(target, sizeof(target), "%s/w1-yes-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-YES\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-YES-DONE");
		memset(&gate, 0, sizeof(gate));
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
		gate.tier = OCC_W2_TIER_RESTRICTED;
		gate.confirm = gate_confirm_yes;
		gate.confirm_source = "desktop";
		g_confirm_stub_calls = 0;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.confirm_writes = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk9-w1-yes-rc-ok");
		OK(access(target, F_OK) == 0, "desk9-w1-yes-file");
		OK(g_confirm_stub_calls == 1, "desk9-w1-yes-confirm-called");
		OK(g_audit_n == 1, "desk9-w1-yes-audit-one");
		OK(audit_has("tool=write") && audit_has("result=CONFIRM=yes") &&
		   audit_has("confirm=desktop"), "desk9-w1-yes-audit");
		OK(strcmp(gate.last_key, "write") == 0, "desk9-w1-key");
		OK(!strcmp(gate.last_tool, "write") &&
		   !strcmp(gate.last_risk, "W1"), "desk9-w1-last-fields");
		OK(strstr(gate.last_digest, "path=") != NULL, "desk9-w1-digest");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* n */
		snprintf(target, sizeof(target), "%s/w1-no-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-NO\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-NO-DONE");
		gate.confirm = gate_confirm_no;
		g_confirm_stub_calls = 0;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.confirm_writes = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(rc == OCC_LOOP_OK, "desk9-w1-no-rc-ok");
		OK(access(target, F_OK) != 0, "desk9-w1-no-file");
		OK(g_confirm_stub_calls == 1, "desk9-w1-no-confirm-called");
		OK(strstr(g_req_dump, "ERROR: W1") != NULL,
		   "desk9-w1-no-error-fed-back");
		OK(g_audit_n == 1 && audit_has("result=CONFIRM=no") &&
		   audit_has("confirm=desktop-refused"), "desk9-w1-no-audit");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* 无确认面 → unattended/none */
		snprintf(target, sizeof(target), "%s/w1-unatt-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-UNATT\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-UNATT-DONE");
		gate.confirm = NULL;
		gate.confirm_source = NULL;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.confirm_writes = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(access(target, F_OK) != 0, "desk9-w1-unatt-no-file");
		OK(g_audit_n == 1 &&
		   audit_has("result=CONFIRM=unattended") &&
		   audit_has("confirm=none"), "desk9-w1-unatt-audit");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* s：首次入表放行；第二次同键免问 ALLOW/session */
		snprintf(target, sizeof(target), "%s/w1-s1-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-S1\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-S1-DONE");
		gate.confirm = gate_confirm_s;
		gate.ud = &gate;
		gate.confirm_source = "desktop";
		g_confirm_stub_calls = 0;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.confirm_writes = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(rc == OCC_LOOP_OK && access(target, F_OK) == 0,
		   "desk9-w1-s-pass");
		OK(gate.ses_allow_n == 1 && !strcmp(gate.last_key, "write"),
		   "desk9-w1-s-table");
		OK(g_audit_n == 1 && audit_has("result=CONFIRM=yes") &&
		   audit_has("confirm=desktop"), "desk9-w1-s-audit");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		snprintf(target, sizeof(target), "%s/w1-s2-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-S2\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-S2-DONE");
		gate.confirm = gate_confirm_yes;	/* 不应被调 */
		g_confirm_stub_calls = 0;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		opts.confirm_writes = 1;
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(rc == OCC_LOOP_OK && access(target, F_OK) == 0,
		   "desk9-w1-s2-pass");
		OK(g_confirm_stub_calls == 0, "desk9-w1-s2-no-ask");
		OK(gate.ses_allow_hits == 1, "desk9-w1-s2-hit");
		OK(g_audit_n == 1 && audit_has("result=ALLOW") &&
		   audit_has("confirm=session"), "desk9-w1-s2-audit");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);

		/* 门关（confirm_writes=0）：同 W1 调用不弹确认（旧行为） */
		snprintf(target, sizeof(target), "%s/w1-off-probe.txt", tmpdir);
		snprintf(args, sizeof(args),
			 "{\"path\":\"%s\",\"content\":\"W1-OFF\"}", target);
		unlink(target);
		sse_tool_then_text("write", args, "W1-OFF-DONE");
		memset(&gate, 0, sizeof(gate));
		gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档（新装默认） */
		gate.tier = OCC_W2_TIER_RESTRICTED;
		gate.confirm = gate_confirm_yes;
		g_confirm_stub_calls = 0;
		audit_reset();
		opts_base(&opts, &gate, "写文件");
		memset(&res, 0, sizeof(res));
		rc = occ_loop_run(db, &p, NULL, &opts, &res, err, sizeof(err));
		OK(rc == OCC_LOOP_OK && access(target, F_OK) == 0,
		   "desk9-w1-off-pass");
		OK(g_confirm_stub_calls == 0, "desk9-w1-off-no-confirm");
		fclose(opts.stream_out);
		occ_loop_result_free(&res);
	}

	/* ---- 面10+（B5 后半）：confirm 模式帧协议（真 occ 子进程） ----
	 * P/A/C 帧、y/n/s、超时（1500ms）、EOF、坏帧、id 不符、
	 * OCC_DESKTOP_SES_ALLOW 预载（命中/非法项忽略）、plain 零变化。 */
	{
		char sid[64], ident[64], policy[320];
		char model_toml[320], mt[1024], textbuf[8192], cframe[2048];
		struct stat st;
		occ_session_row srow;
		int got_c = 0, child_rc = -1;
		long long elapsed = 0;

		snprintf(g_mock.path, sizeof(g_mock.path),
			 "%s/confirm-probe.txt", tmpdir);
		OK(mock_start(g_mock.path) == 0 && g_mock.listen_fd >= 0,
		   "desk10-mock-up");
		snprintf(model_toml, sizeof(model_toml),
			 "%s/.aikernel/model.toml", tmpdir);
		snprintf(mt, sizeof(mt),
			 "[models.cloud]\nprovider_type = \"openai_compatible\"\n"
			 "model_name = \"mock-desktop\"\n"
			 "base_url = \"http://127.0.0.1:%d/v1\"\n"
			 "api_key = \"mock-key-not-real\"\n", g_mock.port);
		write_file(model_toml, mt);
		snprintf(policy, sizeof(policy), "%s/policy-restricted.conf",
			 tmpdir);
		write_file(policy, "[default]\nmode = restricted\n");
		OK(occ_session_create(db, "confirm-frames", &srow, err,
				      sizeof(err)) == 0, "desk10-session");
		snprintf(sid, sizeof(sid), "%s", srow.id);
		snprintf(ident, sizeof(ident), "%jx:%jx", (uintmax_t)0,
			 (uintmax_t)0);
		if (!stat(g_dbp, &st))
			snprintf(ident, sizeof(ident), "%jx:%jx",
				 (uintmax_t)st.st_dev, (uintmax_t)st.st_ino);
		if (g_mock.listen_fd < 0) {
			OK(0, "desk10-mock-unavailable");
		} else {
			/* y：C 帧 7 段 + 文件落盘 + CONFIRM=yes/desktop */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-y.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write confirm y",
					  "1 y", ANSWER_SEND, NULL, NULL,
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 1, "desk10-y-c-frame");
			OK(child_rc == 0, "desk10-y-rc0");
			OK(access(g_mock.path, F_OK) == 0, "desk10-y-file");
			OK(audit_file_count("tool=write") == 1 &&
			   audit_file_count("result=CONFIRM=yes") == 1 &&
			   audit_file_count("confirm=desktop") == 1,
			   "desk10-y-audit");
			OK(strstr(textbuf, "CONFIRM-TURN-DONE") != NULL,
			   "desk10-y-text");
			{
				char *fields[7];
				int nf = 0;
				char *q = cframe;

				while (nf < 7 && q) {
					fields[nf++] = q;
					q = strchr(q, '\t');
					if (q)
						*q++ = '\0';
				}
				OK(nf == 7, "desk10-y-7-fields");
				if (nf == 7) {
					OK(!strcmp(fields[0], "1"),
					   "desk10-y-id");
					OK(!strcmp(fields[1], "write"),
					   "desk10-y-tool");
					OK(!strcmp(fields[2], "W1"),
					   "desk10-y-risk");
					OK(!strcmp(fields[3], "1"),
					   "desk10-y-ses-allow");
					OK(!strcmp(fields[4], "write"),
					   "desk10-y-key");
					OK(strstr(fields[6], "path=") != NULL,
					   "desk10-y-digest");
				}
			}

			/* n：不落盘 + desktop-refused */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-n.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write confirm n",
					  "1 n", ANSWER_SEND, NULL, NULL,
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-n-run");
			OK(access(g_mock.path, F_OK) != 0, "desk10-n-no-file");
			OK(audit_file_count("result=CONFIRM=no") == 1 &&
			   audit_file_count("confirm=desktop-refused") == 1,
			   "desk10-n-audit");

			/* s：本轮放行；下一进程 OCC_DESKTOP_SES_ALLOW 预载
			 * 同键 → 不再出 C 帧，审计 ALLOW/session */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-s.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write confirm s",
					  "1 s", ANSWER_SEND, NULL, NULL,
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-s-run");
			OK(access(g_mock.path, F_OK) == 0, "desk10-s-file");
			OK(audit_file_count("result=CONFIRM=yes") == 1 &&
			   audit_file_count("confirm=desktop") == 1,
			   "desk10-s-audit");
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-s2.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write confirm s2",
					  NULL, ANSWER_SILENT, "write", NULL,
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 0 && child_rc == 0,
			   "desk10-preload-no-c");
			OK(access(g_mock.path, F_OK) == 0,
			   "desk10-preload-file");
			OK(audit_file_count("result=ALLOW") == 1 &&
			   audit_file_count("confirm=session") == 1,
			   "desk10-preload-audit");

			/* 预载非法项忽略：只有非法键 → 仍要确认 */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-badkey.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write confirm bad",
					  "1 n", ANSWER_SEND,
					  "bad!key,../x,bad key,, ", NULL,
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 1, "desk10-badkey-still-asks");
			OK(access(g_mock.path, F_OK) != 0,
			   "desk10-badkey-no-file");

			/* 超时：1500ms 未应答 → 拒（CONFIRM=no） */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-timeout.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write timeout",
					  NULL, ANSWER_SILENT, NULL, "1500",
					  policy, textbuf, sizeof(textbuf),
					  cframe, sizeof(cframe), &got_c,
					  &child_rc, &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-timeout-run");
			OK(elapsed >= 1400 && elapsed < 15000,
			   "desk10-timeout-window");
			OK(access(g_mock.path, F_OK) != 0,
			   "desk10-timeout-no-file");
			OK(audit_file_count("result=CONFIRM=no") == 1 &&
			   audit_file_count("confirm=desktop-refused") == 1,
			   "desk10-timeout-audit");

			/* EOF（关 stdin）= 拒 */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-eof.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write eof", NULL,
					  ANSWER_EOF, NULL, NULL, policy,
					  textbuf, sizeof(textbuf), cframe,
					  sizeof(cframe), &got_c, &child_rc,
					  &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-eof-run");
			OK(access(g_mock.path, F_OK) != 0, "desk10-eof-no-file");
			OK(audit_file_count("result=CONFIRM=no") == 1,
			   "desk10-eof-audit");

			/* 坏 payload（答案非 y/n/s）= 拒 */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-bad.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write bad", "1 x",
					  ANSWER_SEND, NULL, NULL, policy,
					  textbuf, sizeof(textbuf), cframe,
					  sizeof(cframe), &got_c, &child_rc,
					  &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-bad-run");
			OK(access(g_mock.path, F_OK) != 0, "desk10-bad-no-file");
			OK(audit_file_count("result=CONFIRM=no") == 1,
			   "desk10-bad-audit");

			/* id 不符 = 拒 */
			snprintf(g_mock.path, sizeof(g_mock.path),
				 "%s/confirm-id.txt", tmpdir);
			unlink(g_mock.path);
			unlink(g_audit_file);
			rc = confirm_turn(g_dbp, sid, ident, "write id", "99 y",
					  ANSWER_SEND, NULL, NULL, policy,
					  textbuf, sizeof(textbuf), cframe,
					  sizeof(cframe), &got_c, &child_rc,
					  &elapsed);
			OK(rc == 0 && got_c == 1 && child_rc == 0,
			   "desk10-id-run");
			OK(access(g_mock.path, F_OK) != 0, "desk10-id-no-file");
			OK(audit_file_count("result=CONFIRM=no") == 1,
			   "desk10-id-audit");

			/* plain（不设 OCC_DESKTOP_CONFIRM）零变化：
			 * 无 C 帧、write 被 read_only 拒、审计
			 * DENY/readonly-entry */
			{
				struct turn_child t;
				char tbuf[8192];
				size_t tlen = 0;
				int plain_c = 0;

				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/confirm-plain.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				if (turn_start(&t, g_dbp, sid, ident,
					       "plain write", 0, NULL, NULL,
					       policy) == 0) {
					turn_read_until(&t, 20000, tbuf,
							sizeof(tbuf), &tlen,
							NULL, 0, &plain_c);
					turn_drain(&t, 30000, tbuf,
						   sizeof(tbuf), &tlen);
					turn_finish(&t, &child_rc);
					OK(!plain_c && child_rc == 0,
					   "desk10-plain-run");
					OK(access(g_mock.path, F_OK) != 0,
					   "desk10-plain-no-file");
					OK(audit_file_count(
						   "confirm=readonly-entry") ==
					   1, "desk10-plain-readonly");
					OK(strstr(tbuf, "CONFIRM-TURN-DONE") !=
					   NULL, "desk10-plain-text");
				} else {
					OK(0, "desk10-plain-start");
				}
			}
			/* ---- LD-01：权限/模式帧（M/S/N）+ 用户三档 ----
			 * policy 变量=restricted——正好覆盖上限夹住；full/
			 * auto 的 W2 面用 policy-privileged（[default]
			 * privileged）另起。W2 探针=mock 写 /var/tmp（出域
			 * →W2）；W1 探针=mock 写 tmpdir（域内）。 */
			{
				struct turn_child t;
				char tbuf[8192];
				char mbuf[256], f0[32], f1[32], f2[32];
				char setpath[600], setaudit[600];
				char privpolicy[320];
				size_t flen = 0, tlen = 0;
				char op;
				int got_c2 = 0, rc2 = 0;

				snprintf(setpath, sizeof(setpath),
					 "%s/.occ/settings.toml", tmpdir);
				snprintf(setaudit, sizeof(setaudit),
					 "%s/.occ/settings.audit", tmpdir);
				snprintf(privpolicy, sizeof(privpolicy),
					 "%s/policy-privileged.conf", tmpdir);
				write_file(privpolicy,
					   "[default]\nmode = privileged\n");

				/* 1) PERMS 握手（restricted 策略）：M 先行
				 * auto/0/restricted → S full → M(full)+落盘
				 * +settings.audit → S 同档=空操作（E）→ S
				 * 非法=忽略 → N 1 → M(plan=1) → P → write
				 * 被 plan 门拒（confirm=plan 恰一行）。 */
				g_child_perms = 1;
				g_child_tier = NULL;
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/perm-plan.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				unlink(setpath);
				OK(turn_start(&t, g_dbp, sid, ident, NULL, 1,
					      NULL, NULL, policy) == 0,
				   "perm1-start");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-first");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "auto") &&
				   mfield(mbuf, 1, f1, sizeof(f1)) == 0 &&
				   !strcmp(f1, "0") &&
				   mfield(mbuf, 2, f2, sizeof(f2)) == 0 &&
				   !strcmp(f2, "restricted"),
				   "perm1-m-initial-fields");
				OK(send_frame(t.in_fd, 'S', "full", 4) == 0,
				   "perm1-send-s");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-s");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "full"), "perm1-m-tier-full");
				OK(access(setpath, F_OK) == 0 &&
				   file_line_count(setpath,
						   "permission_mode = \"full\"") == 1,
				   "perm1-settings-persisted");
				OK(file_line_count(setaudit,
						   "name=permission_mode old=auto new=full source=desktop result=ok") == 1,
				   "perm1-settings-audit");
				OK(send_frame(t.in_fd, 'S', "full", 4) == 0,
				   "perm1-send-s-again");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-s-again");
				OK(file_line_count(setaudit,
						   "name=permission_mode") == 1,
				   "perm1-s-same-tier-noop-no-audit");
				OK(send_frame(t.in_fd, 'S', "hack", 4) == 0,
				   "perm1-send-s-bad");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-s-bad");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "full"),
				   "perm1-s-bad-ignored");
				/* R1-D3：负载含内嵌 NUL=非法值——不得把
				 * 截断前缀（"readonly"/"1"）当合法值生效；
				 * 与非法 token 同款：忽略并回 M。 */
				OK(send_frame(t.in_fd, 'S', "readonly\0junk",
					      13) == 0,
				   "perm1-send-s-nul");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-s-nul");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "full"),
				   "perm1-s-nul-ignored");
				OK(file_line_count(setaudit,
						   "name=permission_mode") == 1,
				   "perm1-s-nul-no-persist-no-audit");
				OK(send_frame(t.in_fd, 'N', "1\0junk", 6) == 0,
				   "perm1-send-n-nul");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-n-nul");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 1, f1, sizeof(f1)) == 0 &&
				   !strcmp(f1, "0"),
				   "perm1-n-nul-ignored");
				OK(send_frame(t.in_fd, 'N', "1", 1) == 0,
				   "perm1-send-n");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm1-m-after-n");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 1, f1, sizeof(f1)) == 0 &&
				   !strcmp(f1, "1"), "perm1-m-plan-after-n");
				OK(send_frame(t.in_fd, 'P', "write perm plan",
					      strlen("write perm plan")) == 0,
				   "perm1-send-p");
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm1-turn-done");
				OK(access(g_mock.path, F_OK) != 0,
				   "perm1-plan-no-file");
				OK(audit_file_count("confirm=plan") == 1,
				   "perm1-plan-audit");

				/* 2) full + privileged：W2 探针不出 C 帧，
				 *    审计 ALLOW confirm=full；恢复提示审计
				 *    一行 tool=permission-mode RESTORE。 */
				g_child_tier = NULL;
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "/var/tmp/occ_dt_w2_full_%d.txt",
					 (int)getpid());
				unlink(g_mock.path);
				unlink(g_audit_file);
				OK(turn_start(&t, g_dbp, sid, ident,
					      "write full w2", 1, NULL, NULL,
					      privpolicy) == 0, "perm2-start");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm2-m-first");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "full") &&
				   mfield(mbuf, 2, f2, sizeof(f2)) == 0 &&
				   !strcmp(f2, "privileged"),
				   "perm2-m-full-privileged");
				OK(audit_file_count("tool=permission-mode") == 1 &&
				   audit_file_count("result=RESTORE") == 1,
				   "perm2-restore-audit");
				turn_read_until(&t, 20000, tbuf, sizeof(tbuf),
						&tlen, cframe, sizeof(cframe),
						&got_c2);
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm2-turn-done");
				OK(got_c2 == 0, "perm2-full-w2-no-c");
				OK(access(g_mock.path, F_OK) == 0,
				   "perm2-full-w2-file");
				OK(audit_file_count("result=ALLOW") == 1 &&
				   audit_file_count("confirm=full") == 1,
				   "perm2-full-w2-audit");
				unlink(g_mock.path);

				/* 3) full 被 policy 上限夹住（restricted）：
				 *    M 仍报 full/ceiling=restricted（原样
				 *    记住），W2 照拒 tier-deny。 */
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "/var/tmp/occ_dt_w2_clamp_%d.txt",
					 (int)getpid());
				unlink(g_mock.path);
				unlink(g_audit_file);
				OK(turn_start(&t, g_dbp, sid, ident,
					      "write clamp w2", 1, NULL, NULL,
					      policy) == 0, "perm3-start");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm3-m-first");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "full") &&
				   mfield(mbuf, 2, f2, sizeof(f2)) == 0 &&
				   !strcmp(f2, "restricted"),
				   "perm3-m-clamped-fields");
				OK(audit_file_count("result=RESTORE-clamped") == 1,
				   "perm3-restore-clamped-audit");
				turn_read_until(&t, 20000, tbuf, sizeof(tbuf),
						&tlen, cframe, sizeof(cframe),
						&got_c2);
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm3-turn-done");
				OK(got_c2 == 0, "perm3-clamped-no-c");
				OK(access(g_mock.path, F_OK) != 0,
				   "perm3-clamped-no-file");
				OK(audit_file_count("confirm=tier-deny") == 1,
				   "perm3-clamped-audit");
				unlink(g_mock.path);

				/* 4) auto 档（删 settings 回新装默认）：
				 *    W2 出 C 帧、key 字段=write-outzone（C②
				 *    的归一键）、s 应答放行；下一 spawn 带
				 *    SES_ALLOW 预载同键 → 免问 ALLOW/session。 */
				unlink(setpath);
				g_child_tier = NULL;
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "/var/tmp/occ_dt_w2_auto_%d.txt",
					 (int)getpid());
				unlink(g_mock.path);
				unlink(g_audit_file);
				OK(turn_start(&t, g_dbp, sid, ident,
					      "write auto w2", 1, NULL, NULL,
					      privpolicy) == 0, "perm4-start");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm4-m-first");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "auto"), "perm4-m-tier-auto");
				turn_read_until(&t, 20000, tbuf, sizeof(tbuf),
						&tlen, cframe, sizeof(cframe),
						&got_c2);
				OK(got_c2 == 1, "perm4-auto-w2-c-frame");
				OK(strstr(cframe, "write-outzone") != NULL,
				   "perm4-c-key-is-reason-key");
				OK(send_frame(t.in_fd, 'A', "1 s", 3) == 0,
				   "perm4-send-s-answer");
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm4-s-turn-done");
				OK(access(g_mock.path, F_OK) == 0,
				   "perm4-s-file");
				OK(audit_file_count("result=CONFIRM=yes") == 1 &&
				   audit_file_count("confirm=desktop") == 1,
				   "perm4-s-audit");
				unlink(g_audit_file);
				unlink(g_mock.path);
				OK(turn_start(&t, g_dbp, sid, ident,
					      "write auto w2 again", 1,
					      "write-outzone", NULL,
					      privpolicy) == 0,
				   "perm4-preload-start");
				turn_read_until(&t, 20000, tbuf, sizeof(tbuf),
						&tlen, cframe, sizeof(cframe),
						&got_c2);
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0,
				   "perm4-preload-turn-done");
				OK(got_c2 == 0, "perm4-preload-no-c");
				OK(access(g_mock.path, F_OK) == 0,
				   "perm4-preload-file");
				OK(audit_file_count("result=ALLOW") == 1 &&
				   audit_file_count("confirm=session") == 1,
				   "perm4-preload-audit");
				unlink(g_mock.path);

				/* 5) 只读档（S 切换）：W1 写直接拒、不出 C
				 *    帧，审计 DENY confirm=tier-readonly。 */
				g_child_tier = NULL;
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/perm-ro.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				OK(turn_start(&t, g_dbp, sid, ident, NULL, 1,
					      NULL, NULL, policy) == 0,
				   "perm5-start");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm5-m-first");
				OK(send_frame(t.in_fd, 'S', "readonly", 8) == 0,
				   "perm5-send-s");
				OK(turn_read_frame(&t, 20000, &op, mbuf,
						   sizeof(mbuf) - 1,
						   &flen) == 0 && op == 'M',
				   "perm5-m-after-s");
				mbuf[flen] = 0;
				OK(mfield(mbuf, 0, f0, sizeof(f0)) == 0 &&
				   !strcmp(f0, "readonly"),
				   "perm5-m-tier-readonly");
				OK(send_frame(t.in_fd, 'P', "write ro",
					      strlen("write ro")) == 0,
				   "perm5-send-p");
				turn_read_until(&t, 20000, tbuf, sizeof(tbuf),
						&tlen, cframe, sizeof(cframe),
						&got_c2);
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm5-turn-done");
				OK(got_c2 == 0, "perm5-ro-no-c");
				OK(access(g_mock.path, F_OK) != 0,
				   "perm5-ro-no-file");
				OK(audit_file_count("result=DENY") == 1 &&
				   audit_file_count("confirm=tier-readonly") == 1,
				   "perm5-ro-audit");

				/* 6) OCC_USER_TIER env 覆盖（无 PERMS）：
				 *    readonly → 拒；非法值 → 忽略（W1 照旧
				 *    出 C 帧=auto 缺省）。先清 5) 落盘的
				 *    readonly，回到缺省 auto 基线。 */
				unlink(setpath);
				g_child_perms = 0;
				g_child_tier = "readonly";
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/perm-env-ro.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				rc = confirm_turn(g_dbp, sid, ident,
						  "write env ro", NULL,
						  ANSWER_SILENT, NULL, NULL,
						  policy, textbuf,
						  sizeof(textbuf), cframe,
						  sizeof(cframe), &got_c,
						  &child_rc, &elapsed);
				OK(rc == 0 && got_c == 0 && child_rc == 0,
				   "perm6-env-ro-denied");
				OK(access(g_mock.path, F_OK) != 0,
				   "perm6-env-ro-no-file");
				OK(audit_file_count("confirm=tier-readonly") == 1,
				   "perm6-env-ro-audit");
				g_child_tier = "hack";
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/perm-env-bad.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				rc = confirm_turn(g_dbp, sid, ident,
						  "write env bad", "1 y",
						  ANSWER_SEND, NULL, NULL,
						  policy, textbuf,
						  sizeof(textbuf), cframe,
						  sizeof(cframe), &got_c,
						  &child_rc, &elapsed);
				OK(rc == 0 && got_c == 1 && child_rc == 0,
				   "perm6-env-bad-ignored-asks");
				OK(access(g_mock.path, F_OK) == 0,
				   "perm6-env-bad-run");
				g_child_tier = NULL;

				/* 7) 兼容（拍板 F）：不设 PERMS 的 confirm
				 *    一轮，帧流只含 T/C（无 M/S/N 字节）。 */
				snprintf(g_mock.path, sizeof(g_mock.path),
					 "%s/perm-compat.txt", tmpdir);
				unlink(g_mock.path);
				unlink(g_audit_file);
				OK(turn_start(&t, g_dbp, sid, ident,
					      "write compat", 1, NULL, NULL,
					      policy) == 0, "perm7-start");
				{
					char ops[64];
					size_t nops = 0;

					ops[0] = '\0';
					for (;;) {
						char p2[2048];
						size_t l2 = 0;

						rc2 = turn_read_frame(&t, 20000,
								      &op, p2,
								      sizeof(p2) - 1,
								      &l2);
						if (rc2)
							break;
						if (nops + 1 < sizeof(ops))
							ops[nops++] = op;
						if (op == 'C')
							break;	/* OCC 在等 A 帧 */
					}
					ops[nops] = '\0';
					OK(strchr(ops, 'M') == NULL &&
					   strchr(ops, 'S') == NULL &&
					   strchr(ops, 'N') == NULL &&
					   strchr(ops, 'C') != NULL,
					   "perm7-legacy-frames-no-perms");
				}
				OK(send_frame(t.in_fd, 'A', "1 y", 3) == 0,
				   "perm7-answer");
				turn_drain(&t, 30000, tbuf, sizeof(tbuf),
					   &tlen);
				OK(turn_finish(&t, &child_rc) == 0 &&
				   child_rc == 0, "perm7-turn-done");
				OK(access(g_mock.path, F_OK) == 0,
				   "perm7-run");

				/* 8) R1-D4：非会话子命令不提示不记账——
				 *    settings=full 时 `occ theme default`
				 *    的 stderr 无「已恢复完全访问档」行、
				 *    audit.log 无 permission-mode/RESTORE
				 *    行（会话入口的对照面由 perm2/perm3
				 *    钉住）。 */
				{
					char errpath[600];
					char outpath[600];
					char stderrbuf[4096];
					char stdoutbuf[512];
					FILE *ef;

					write_file(setpath,
						   "# OCC 用户设置\n"
						   "autocompact = true\n"
						   "memory_write = true\n"
						   "permission_mode = \"full\"\n");
					unlink(g_audit_file);
					snprintf(errpath, sizeof(errpath),
						 "%s/perm8-theme.err",
						 tmpdir);
					snprintf(outpath, sizeof(outpath),
						 "%s/perm8-theme.out",
						 tmpdir);
					rc2 = run_occ_subcmd(errpath, outpath);
					stderrbuf[0] = '\0';
					ef = fopen(errpath, "rb");
					if (ef) {
						size_t k = fread(stderrbuf,
								 1, sizeof(stderrbuf) - 1,
								 ef);

						stderrbuf[k] = '\0';
						fclose(ef);
					}
					stdoutbuf[0] = '\0';
					ef = fopen(outpath, "rb");
					if (ef) {
						size_t k = fread(stdoutbuf,
								 1, sizeof(stdoutbuf) - 1,
								 ef);

						stdoutbuf[k] = '\0';
						fclose(ef);
					}
					/* 失败就把退出码与子进程两路输出
					 * 说出来：静默的红无从排查（先读
					 * 后判，断言面不变） */
					if (rc2 != 0)
						fprintf(stderr,
							"perm8: occ theme rc=%d "
							"stderr=[%s] stdout=[%s]\n",
							rc2, stderrbuf,
							stdoutbuf);
					OK(rc2 == 0, "perm8-theme-rc");
					OK(strstr(stderrbuf,
						  "已恢复完全访问档") == NULL,
					   "perm8-theme-no-restore-stderr");
					OK(audit_file_count(
						   "tool=permission-mode") == 0 &&
					   audit_file_count(
						   "result=RESTORE") == 0,
					   "perm8-theme-no-restore-audit");
					unlink(errpath);
					unlink(outpath);
				}
				g_child_perms = 0;
			}
			mock_stop();
		}
	}

	test_notice_longpath();

	occ_db_close(db);
	printf("test_desktop: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
