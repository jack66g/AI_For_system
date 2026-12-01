/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_act_closed.c - B5-3：/act 写面收口（宿主可跑，无需 AI 内核/root）。
 *
 * 覆盖：
 *  1. 无 token → 401；
 *  2. AIK_API_ALLOW_WRITE 精确语义（只有 "1" 放行）；
 *  3. 默认关：单参数与 batch 都 403 {"error":"write_disabled"}，hint 指向
 *     AIK_API_ALLOW_WRITE=1 + service drop-in；
 *  4. 审计行：真实 uid/user、mode=api、tool=api_act、args 含
 *     sub/param/domain/n/confirm=self|none、result=ALLOW/DENY/NEED_CONFIRM/
 *     write-disabled；绝不含 token；
 *  5. 开启后越过门：缺 confirm → 409 NEED_CONFIRM；confirm=true →
 *     内核通道（测试用 --wrap=api_nl_act 模拟）成功/诚实 EACCES。
 *  6. B6-A1 fail-closed：审计落盘失败时写请求 503 audit_unavailable 且
 *     不调用内核；ATTEMPT 行先于内核调用；读路径（/health）不受影响。
 *
 * 测试手段（不改生产代码）：链接器 --wrap 重定向 open（把
 * /proc/ai/control 与 /var/log/ai-audit.log 指到临时夹具）、
 * api_http_read_body（注入请求体）、api_nl_act（模拟内核成功/EACCES）。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "apic/api.h"
#include "desktop/dtjson.h"

/* apiv2.c 导出（不在 api.h：B5-3 仅测试面需要） */
extern int api_write_allowed(void);

static int g_checks;
static int g_fails;

#define CHECK(cond) do { \
	g_checks++; \
	if (!(cond)) { \
		g_fails++; \
		printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
	} \
} while (0)

/* ---- --wrap 注入点 ---- */
static char g_control_path[512];
static char g_audit_path[512];
static const char *g_body = "{}";
static int g_nl_fail;
static int g_audit_fail;
static int g_nl_calls;
static int g_attempt_seen_at_nl;

static char *read_text(const char *path);

int __real_open(const char *path, int flags, ...);

static const char *redirect_path(const char *path)
{
	if (strcmp(path, API_CONTROL_PROC) == 0)
		return g_control_path;
	if (strcmp(path, API_AUDIT_LOG) == 0)
		return g_audit_path;
	return path;
}

static int wrap_open_common(const char *path, int flags, va_list ap)
{
	mode_t mode = 0;

	if (g_audit_fail && strcmp(path, API_AUDIT_LOG) == 0) {
		errno = EACCES;
		return -1;
	}
	if (flags & (O_CREAT | O_TMPFILE)) {
		mode = (mode_t)va_arg(ap, int);
	}
	return __real_open(redirect_path(path), flags, mode);
}

int __wrap_open(const char *path, int flags, ...)
{
	va_list ap;
	int rc;

	va_start(ap, flags);
	rc = wrap_open_common(path, flags, ap);
	va_end(ap);
	return rc;
}

int __wrap_open64(const char *path, int flags, ...)
{
	va_list ap;
	int rc;

	va_start(ap, flags);
	rc = wrap_open_common(path, flags, ap);
	va_end(ap);
	return rc;
}

char *__wrap_api_http_read_body(struct api_http_req *req, size_t *out_len,
				int *rc)
{
	size_t n = strlen(g_body);
	char *buf = malloc(n + 1);

	(void)req;
	if (!buf) {
		*rc = -3;
		*out_len = 0;
		return NULL;
	}
	memcpy(buf, g_body, n + 1);
	*out_len = n;
	*rc = 0;
	return buf;
}

int __wrap_api_nl_act(const char *param, long long value, long long pid,
		      aik_json **ack_out, char **err_out)
{
	char *snap;

	(void)param;
	(void)value;
	(void)pid;
	g_nl_calls++;
	/* B6-A1 顺序证据：内核调用发生时 ATTEMPT 必须已在审计文件里 */
	snap = read_text(g_audit_path);
	if (snap && strstr(snap, "result=ATTEMPT") != NULL)
		g_attempt_seen_at_nl = 1;
	free(snap);
	*ack_out = NULL;
	*err_out = NULL;
	if (g_nl_fail) {
		*err_out = strdup("netlink socket: [Errno 13] Permission denied");
		return -1;
	}
	*ack_out = dt_new_obj();
	dt_put_int(*ack_out, "executed", 1);
	dt_put_int(*ack_out, "hit", 1);
	dt_put_int(*ack_out, "ai_err", 0);
	return 0;
}

/* ---- 工具 ---- */
static void write_text(const char *path, const char *text)
{
	FILE *f = fopen(path, "wb");

	CHECK(f != NULL);
	if (!f)
		return;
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
		buf[0] = '\0';
	buf[n] = '\0';
	fclose(f);
	return buf;
}

static int file_line_count(const char *path)
{
	FILE *f = fopen(path, "r");
	int lines = 0;
	int c;

	if (!f)
		return -1;
	while ((c = fgetc(f)) != EOF) {
		if (c == '\n')
			lines++;
	}
	fclose(f);
	return lines;
}

static void make_req(struct api_http_req *req, const char *token)
{
	static char auth[256];

	memset(req, 0, sizeof(*req));
	req->method = "POST";
	req->target = "/act";
	req->path = "/act";
	req->query = "";
	if (token) {
		snprintf(auth, sizeof(auth), "Bearer %s", token);
		req->authorization = auth;
	}
}

static int post_act(const char *token, const char *body, int *status,
		    char **out_body)
{
	struct api_http_req req;
	struct api_http_resp resp;

	memset(&resp, 0, sizeof(resp));
	make_req(&req, token);
	g_body = body;
	api_do_act(&req, &resp);
	*status = resp.status;
	*out_body = resp.body;
	return 0;
}

int main(void)
{
	char dir[] = "/tmp/act_closed_XXXXXX";
	char model_dir[512];
	char model_path[1024];
	char audit_copy[512];
	char *d;
	char *body;
	char *audit;
	char user[96];
	int status;
	int lines_before;
	struct passwd pwd;
	struct passwd *pw = NULL;
	char pwbuf[1024];

	d = mkdtemp(dir);
	CHECK(d != NULL);
	if (!d)
		return 1;

	snprintf(g_control_path, sizeof(g_control_path), "%s/control.txt", d);
	snprintf(g_audit_path, sizeof(g_audit_path), "%s/ai-audit.log", d);
	snprintf(audit_copy, sizeof(audit_copy), "%s", g_audit_path);
	snprintf(model_dir, sizeof(model_dir), "%s/.aikernel", d);
	snprintf(model_path, sizeof(model_path), "%s/model.toml", model_dir);
	CHECK(mkdir(model_dir, 0700) == 0);
	write_text(model_path,
		   "[api]\ntoken = \"b5c-test-token-0123456789\"\n");
	write_text(g_control_path,
		   "llm.top_k domain=6 [real] min=1 max=100 "
		   "current=40 default=40\n");
	CHECK(setenv("HOME", d, 1) == 0);
	snprintf(g_api.toml_file, sizeof(g_api.toml_file), "%s", model_path);

	if (getpwuid_r(getuid(), &pwd, pwbuf, sizeof(pwbuf), &pw) == 0 &&
	    pw && pw->pw_name)
		snprintf(user, sizeof(user), "%s", pw->pw_name);
	else
		snprintf(user, sizeof(user), "uid:%u", (unsigned)getuid());

	/* 1) 无 token → 401 */
	CHECK(post_act(NULL, "{}", &status, &body) == 0);
	CHECK(status == 401);
	CHECK(body && strstr(body, "\"unauthorized\"") != NULL);
	free(body);

	/* 2) AIK_API_ALLOW_WRITE 精确语义：只有 "1" */
	CHECK(unsetenv("AIK_API_ALLOW_WRITE") == 0);
	CHECK(api_write_allowed() == 0);
	CHECK(setenv("AIK_API_ALLOW_WRITE", "1", 1) == 0);
	CHECK(api_write_allowed() == 1);
	CHECK(setenv("AIK_API_ALLOW_WRITE", "0", 1) == 0);
	CHECK(api_write_allowed() == 0);
	CHECK(setenv("AIK_API_ALLOW_WRITE", "yes", 1) == 0);
	CHECK(api_write_allowed() == 0);
	CHECK(setenv("AIK_API_ALLOW_WRITE", "1 ", 1) == 0);
	CHECK(api_write_allowed() == 0);

	/* 3) 默认关：单参数 403 write_disabled */
	CHECK(unsetenv("AIK_API_ALLOW_WRITE") == 0);
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"param\":\"llm.top_k\",\"value\":50}",
		       &status, &body) == 0);
	CHECK(status == 403);
	CHECK(body && strstr(body, "\"error\": \"write_disabled\"") != NULL);
	CHECK(body && strstr(body, "AIK_API_ALLOW_WRITE=1") != NULL);
	CHECK(body && strstr(body, "service drop-in") != NULL);
	free(body);

	/* 4) batch 形态同样被门拦住（判断在 ops 分流之前） */
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"ops\":[{\"param\":\"llm.top_k\",\"value\":50}]}",
		       &status, &body) == 0);
	CHECK(status == 403);
	CHECK(body && strstr(body, "\"write_disabled\"") != NULL);
	free(body);

	/* 5) 审计行：真实 uid/user、无 token、result=write-disabled */
	audit = read_text(audit_copy);
	CHECK(audit != NULL);
	if (audit) {
		char want_uid[64];
		char want_user[128];

		snprintf(want_uid, sizeof(want_uid), " uid=%u ", (unsigned)getuid());
		snprintf(want_user, sizeof(want_user), " user=%s ", user);
		CHECK(strstr(audit, want_uid) != NULL);
		CHECK(strstr(audit, want_user) != NULL);
		CHECK(strstr(audit, " mode=api ") != NULL);
		CHECK(strstr(audit, " tool=api_act ") != NULL);
		CHECK(strstr(audit, "\"sub\": \"act\"") != NULL);
		CHECK(strstr(audit, "result=write-disabled") != NULL);
		CHECK(strstr(audit, "b5c-test-token-0123456789") == NULL);
		free(audit);
	}

	/* 6) 开门后：缺 confirm → 409 NEED_CONFIRM（证明已越过门） */
	CHECK(setenv("AIK_API_ALLOW_WRITE", "1", 1) == 0);
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"param\":\"llm.top_k\",\"value\":50}",
		       &status, &body) == 0);
	CHECK(status == 409);
	CHECK(body && strstr(body, "NEED_CONFIRM") != NULL);
	free(body);

	/* 7) 未知参数仍按 control 表拒（404），固定面未被门削弱 */
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"param\":\"nope.param\",\"value\":1,\"confirm\":true}",
		       &status, &body) == 0);
	CHECK(status == 404);
	CHECK(body && strstr(body, "unknown_param") != NULL);
	free(body);

	/* 8) confirm=true + 内核成功 → 200，审计 ATTEMPT→ALLOW（各一行） */
	lines_before = file_line_count(audit_copy);
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"param\":\"llm.top_k\",\"value\":50,"
		       "\"confirm\":true}", &status, &body) == 0);
	CHECK(status == 200);
	CHECK(body && strstr(body, "\"ok\": true") != NULL);
	free(body);
	CHECK(file_line_count(audit_copy) == lines_before + 2);
	CHECK(g_attempt_seen_at_nl == 1);
	audit = read_text(audit_copy);
	CHECK(audit != NULL);
	if (audit) {
		const char *pa = strstr(audit, "result=ATTEMPT");
		const char *pl = strstr(audit, "result=ALLOW");

		CHECK(pa != NULL);
		CHECK(pl != NULL);
		CHECK(pa && pl && pa < pl);
		CHECK(strstr(audit, "\"confirm\": \"self\"") != NULL);
		CHECK(strstr(audit, "\"param\": \"llm.top_k\"") != NULL);
		CHECK(strstr(audit, "\"domain\": 6") != NULL);
		CHECK(strstr(audit, "\"n\": 1") != NULL);
		CHECK(strstr(audit, "b5c-test-token-0123456789") == NULL);
		free(audit);
	}

	/* 9) confirm=true + 内核 EACCES → 502 诚实拒绝，审计 DENY/self */
	g_nl_fail = 1;
	CHECK(post_act("b5c-test-token-0123456789",
		       "{\"param\":\"llm.top_k\",\"value\":50,"
		       "\"confirm\":true}", &status, &body) == 0);
	CHECK(status == 502);
	CHECK(body && strstr(body, "kernel_rejected") != NULL);
	CHECK(body && strstr(body, "Permission denied") != NULL);
	free(body);
	audit = read_text(audit_copy);
	CHECK(audit != NULL);
	if (audit) {
		CHECK(strstr(audit, "result=DENY") != NULL);
		CHECK(strstr(audit, "\"confirm\": \"self\"") != NULL);
		free(audit);
	}
	g_nl_fail = 0;

	/* 10) B6-A1：审计落盘失败 → 写请求 503 且不调用内核（fail-closed） */
	{
		int calls_before = g_nl_calls;
		int lines0 = file_line_count(audit_copy);

		g_audit_fail = 1;
		CHECK(post_act("b5c-test-token-0123456789",
			       "{\"param\":\"llm.top_k\",\"value\":50,"
			       "\"confirm\":true}", &status, &body) == 0);
		CHECK(status == 503);
		CHECK(body && strstr(body, "\"audit_unavailable\"") != NULL);
		free(body);
		CHECK(g_nl_calls == calls_before);
		/* batch 同样 fail-closed（403 门已在 #4 验过，这里走写路径） */
		CHECK(post_act("b5c-test-token-0123456789",
			       "{\"ops\":[{\"param\":\"llm.top_k\","
			       "\"value\":50}],\"confirm\":true}",
			       &status, &body) == 0);
		CHECK(status == 503);
		CHECK(body && strstr(body, "\"audit_unavailable\"") != NULL);
		free(body);
		CHECK(g_nl_calls == calls_before);
		/* 读路径不受影响：/health 在审计失败时仍 200（只丢行） */
		{
			struct api_http_req req;
			struct api_http_resp resp;

			memset(&req, 0, sizeof(req));
			memset(&resp, 0, sizeof(resp));
			req.method = "GET";
			req.target = "/health";
			req.path = "/health";
			req.query = "";
			api_do_health(&req, &resp);
			CHECK(resp.status == 200);
			free(resp.body);
		}
		CHECK(file_line_count(audit_copy) == lines0);
		g_audit_fail = 0;
	}

	/* 11) 审计文件 0600（root 服务同口径） */
	{
		struct stat st;

		CHECK(stat(audit_copy, &st) == 0);
		CHECK((st.st_mode & 0777) == 0600);
	}

	unlink(model_path);
	unlink(g_control_path);
	unlink(audit_copy);
	rmdir(model_dir);
	rmdir(d);

	printf("test_act_closed: %d checks, %s\n",
	       g_checks, g_fails ? "FAIL" : "all pass");
	return g_fails ? 1 : 0;
}
