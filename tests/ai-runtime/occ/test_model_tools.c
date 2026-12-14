/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_model_tools.c - B2 §4.3 路 B：OCC model 生命周期工具单测
 *
 * 全 mock（进程内 fork 127.0.0.1 随机端口 ollama /api 语义），不真下载、
 * 不出网。覆盖：
 *   面1 开关：OCC_MODEL_TOOLS 未置位默认 9 件、置位 +3（12 件）
 *   面2 风险表：install/remove=W2、benchmark=W1；plan 下三者全 DENY
 *        （confirm=plan、零 HTTP、model.toml 字节 hash 不变）
 *   面3 W2 拒绝：无确认/档位不足/headless → 零 HTTP、model.toml 不变、
 *        无半成品槽位；拒绝审计行 result=CONFIRM=no|DENY
 *   面4 会话放行：model_install 的 ses_allowable=0——s 入表被拒、
 *        即便表里有人工键 decide 也照样问/拒
 *   面5 install 成功：pull/show/ping → 槽位 0600 写入，
 *        occ_provider_resolve 可解析；失败路径（pull/show/ping/硬件门）
 *        诚实报错、无槽位、partial 清理
 *   面6 benchmark：固定 eval_count/eval_duration → p50/p95/tok-s 公式
 *        + bench.json 0600；rounds 钳制；无模型人话失败；W1 免确认
 *   面7 remove：活动模型二次确认（confirm_active）；delete 失败/成功；
 *        槽位注销；默认切云端兜底；幂等
 *
 * mock 计数：子进程每收到一个请求向 $HOME/req.log 追加一行，父进程按
 * 行数断言「零 HTTP」；安装状态在 $HOME/mock-state（子进程维护）。
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ai_types.h"
#include "local/local_http.h"
#include "store/store_json.h"

#include "occ_tools/occ_tools.h"
#include "occ_llm/occ_provider.h"
#include "policy/ai_user_policy.h"	/* 审计桩签名同源 */

static int fails;

#define CK(cond, msg) do { \
	if (cond) { printf("ok %s\n", msg); } \
	else { printf("FAIL %s\n", msg); fails++; } \
} while (0)

/* ---- 审计桩（强定义压过 tools.c 弱引用） ---- */

static char g_audit[64][900];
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
}

static int audit_has(const char *tool, const char *result,
		     const char *confirm)
{
	int i;

	for (i = 0; i < g_audit_n; i++)
		if (strstr(g_audit[i], tool) &&
		    strstr(g_audit[i], result) &&
		    strstr(g_audit[i], confirm))
			return 1;
	return 0;
}

/* ---- W2 确认桩 ---- */

static int g_confirm_calls;
static int g_confirm_answer = 1;

static int stub_confirm(void *ud, const char *title, const char *detail)
{
	(void)ud;
	(void)title;
	(void)detail;
	g_confirm_calls++;
	return g_confirm_answer;
}

/* ---- 文件小件 ---- */

static unsigned long long hash_file(const char *path)
{
	FILE *fp = fopen(path, "rb");
	unsigned long long h = 1469598103934665603ULL;
	unsigned char buf[4096];
	size_t n;

	if (!fp)
		return 0;
	while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
		size_t i;

		for (i = 0; i < n; i++) {
			h ^= buf[i];
			h *= 1099511628211ULL;
		}
	}
	fclose(fp);
	return h;
}

static int file_mode(const char *path)
{
	struct stat st;

	if (stat(path, &st))
		return -1;
	return (int)(st.st_mode & 0777);
}

static char *read_text(const char *path)
{
	FILE *fp = fopen(path, "rb");
	char *buf;
	long sz;

	if (!fp)
		return NULL;
	fseek(fp, 0, SEEK_END);
	sz = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (sz < 0 || sz > 1024 * 1024) {
		fclose(fp);
		return NULL;
	}
	buf = malloc((size_t)sz + 1);
	if (!buf) {
		fclose(fp);
		return NULL;
	}
	if (sz && fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
		free(buf);
		fclose(fp);
		return NULL;
	}
	fclose(fp);
	buf[sz] = '\0';
	return buf;
}

static int write_text(const char *path, const char *text)
{
	FILE *fp = fopen(path, "wb");

	if (!fp)
		return -1;
	if (fputs(text, fp) == EOF || fclose(fp))
		return -1;
	return 0;
}

/* ---- mock ollama（子进程）夹具路径/端口 ---- */

static char g_home[256];
static char g_cat[512];
static char g_toml[512];
static char g_provider_toml[512];
static char g_bench[512];
static char g_reqlog[512];
static char g_state[512];
static char g_trace[512];
static int g_port;
static pid_t g_mock_pid;

static void write_toml_default(const char *slot_id)
{
	char text[2048];
	int local = strcmp(slot_id, "cloud") != 0;

	if (local) {
		snprintf(text, sizeof(text),
			 "[default]\nmodel = \"%s\"\n\n"
			 "[models.cloud]\nprovider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:9/v1\"\n"
			 "model_name = \"cloud-model\"\n\n"
			 "[models.local-mock-model]\n"
			 "provider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:%d/v1\"\n"
			 "model_name = \"mock/model:1b\"\n",
			 slot_id, g_port);
	} else {
		snprintf(text, sizeof(text),
			 "[default]\nmodel = \"%s\"\n\n"
			 "[models.cloud]\nprovider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:9/v1\"\n"
			 "model_name = \"cloud-model\"\n",
			 slot_id);
	}
	(void)write_text(g_toml, text);
}

static long mock_clen(const char *buf, const char *hend)
{
	const char *p = buf;
	int ci = 0;

	while (p < hend) {
		if ((ci ? (p[-1] == '\r' || p[-1] == '\n') : 1) &&
		    strncasecmp(p, "Content-Length:", 15) == 0)
			return strtol(p + 15, NULL, 10);
		p++;
		ci = 1;
	}
	return 0;
}

static void mock_log(const char *method, const char *path)
{
	int fd = open(g_reqlog, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
		      0600);

	if (fd >= 0) {
		char line[640];
		int n = snprintf(line, sizeof(line), "%s %s\n", method, path);

		if (n > 0) {
			ssize_t wr = write(fd, line, (size_t)n);

			(void)wr;
		}
		close(fd);
	}
}

static int mock_state_has(const char *ref)
{
	char *text = read_text(g_state);
	char *line, *save = NULL;
	int found = 0;

	if (!text)
		return 0;
	for (line = strtok_r(text, "\n", &save); line;
	     line = strtok_r(NULL, "\n", &save))
		if (!strcmp(line, ref)) {
			found = 1;
			break;
		}
	free(text);
	return found;
}

static void mock_state_set(const char *ref, int present)
{
	char *text = read_text(g_state);
	char *out = malloc(4096);
	size_t used = 0;
	char *line, *save = NULL;

	if (!out)
		return;
	out[0] = '\0';
	if (text) {
		for (line = strtok_r(text, "\n", &save); line;
		     line = strtok_r(NULL, "\n", &save)) {
			if (!strcmp(line, ref))
				continue;
			used += (size_t)snprintf(out + used, 4096 - used,
						 "%s\n", line);
			if (used >= 4000)
				break;
		}
		free(text);
	}
	if (present && used < 4000)
		used += (size_t)snprintf(out + used, 4096 - used, "%s\n", ref);
	(void)write_text(g_state, out);
	free(out);
}

static void mock_serve(int lfd)
{
	for (;;) {
		int cfd = accept(lfd, NULL, NULL);
		char buf[16384];
		char method[16], path[512];
		size_t len = 0;
		ssize_t r;
		char *hend = NULL;
		long clen = 0;
		const char *body = "";

		if (cfd < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		for (;;) {
			if (len >= sizeof(buf) - 1)
				break;
			r = recv(cfd, buf + len, sizeof(buf) - 1 - len, 0);
			if (r <= 0)
				break;
			len += (size_t)r;
			buf[len] = '\0';
			hend = strstr(buf, "\r\n\r\n");
			if (hend) {
				clen = mock_clen(buf, hend);
				if (len >= (size_t)(hend - buf) + 4 +
					   (size_t)clen)
					break;
			}
		}
		if (sscanf(buf, "%15s %511s", method, path) != 2) {
			close(cfd);
			continue;
		}
		mock_log(method, path);
		if (hend && len > (size_t)(hend - buf) + 4)
			body = hend + 4;

		if (strstr(path, "/api/pull")) {
			if (strstr(body, "broken/model")) {
				const char *lines =
					"{\"status\":\"pulling manifest\"}\n"
					"{\"error\":\"pull failed: manifest not found\"}\n";

				dprintf(cfd,
					"HTTP/1.1 200 OK\r\nContent-Type: "
					"application/x-ndjson\r\n"
					"Content-Length: %zu\r\n"
					"Connection: close\r\n\r\n%s",
					strlen(lines), lines);
			} else {
				const char *ref = NULL;
				const char *lines =
					"{\"status\":\"pulling manifest\"}\n"
					"{\"status\":\"success\"}\n";

				if (strstr(body, "show-fail/model"))
					ref = "show-fail/model";
				else if (strstr(body, "ping-fail/model"))
					ref = "ping-fail/model";
				else if (strstr(body, "delete-fail/model"))
					ref = "delete-fail/model";
				else if (strstr(body, "mock/model:1b"))
					ref = "mock/model:1b";
				if (ref) {
					mock_state_set(ref, 1);
					dprintf(cfd,
						"HTTP/1.1 200 OK\r\nContent-Type: "
						"application/x-ndjson\r\n"
						"Content-Length: %zu\r\n"
						"Connection: close\r\n\r\n%s",
						strlen(lines), lines);
				} else {
					dprintf(cfd,
						"HTTP/1.1 404 Not Found\r\n"
						"Content-Length: 0\r\n"
						"Connection: close\r\n\r\n");
				}
			}
		} else if (strstr(path, "/api/show")) {
			if (strstr(body, "show-fail/model")) {
				dprintf(cfd,
					"HTTP/1.1 500 Internal Server Error\r\n"
					"Content-Length: 0\r\n"
					"Connection: close\r\n\r\n");
			} else {
				const char *resp =
					"{\"license\":\"apache-2.0\","
					"\"modelfile\":\"# mock\","
					"\"parameters\":\"\"}";

				dprintf(cfd,
					"HTTP/1.1 200 OK\r\nContent-Type: "
					"application/json\r\n"
					"Content-Length: %zu\r\n"
					"Connection: close\r\n\r\n%s",
					strlen(resp), resp);
			}
		} else if (strstr(path, "/api/generate")) {
			if (strstr(body, "ping-fail/model")) {
				dprintf(cfd,
					"HTTP/1.1 500 Internal Server Error\r\n"
					"Content-Length: 0\r\n"
					"Connection: close\r\n\r\n");
			} else {
				const char *resp =
					"{\"model\":\"mock\",\"response\":\"OK\","
					"\"eval_count\":8,"
					"\"eval_duration\":16000000000}";

				dprintf(cfd,
					"HTTP/1.1 200 OK\r\nContent-Type: "
					"application/json\r\n"
					"Content-Length: %zu\r\n"
					"Connection: close\r\n\r\n%s",
					strlen(resp), resp);
			}
		} else if (strstr(path, "/api/tags")) {
			char *text = read_text(g_state);
			char out[8192];
			size_t used = 0;
			char *line, *save = NULL;
			int first = 1;

			used += (size_t)snprintf(out + used, sizeof(out) - used,
						 "{\"models\":[");
			if (text) {
				for (line = strtok_r(text, "\n", &save); line;
				     line = strtok_r(NULL, "\n", &save)) {
					if (used > sizeof(out) - 300)
						break;
					used += (size_t)snprintf(
						out + used, sizeof(out) - used,
						"%s{\"name\":\"%s\",\"model\":\"%.*s\"}",
						first ? "" : ",", line,
						(int)strcspn(line, ":"), line);
					first = 0;
				}
				free(text);
			}
			used += (size_t)snprintf(out + used, sizeof(out) - used,
						 "]}");
			dprintf(cfd,
				"HTTP/1.1 200 OK\r\nContent-Type: "
				"application/json\r\nContent-Length: %zu\r\n"
				"Connection: close\r\n\r\n%s",
				used, out);
		} else if (strstr(path, "/api/delete")) {
			if (strstr(body, "delete-fail/model")) {
				dprintf(cfd,
					"HTTP/1.1 500 Internal Server Error\r\n"
					"Content-Length: 0\r\n"
					"Connection: close\r\n\r\n");
			} else {
				static const char *const refs[] = {
					"mock/model:1b", "show-fail/model",
					"ping-fail/model", "delete-fail/model"
				};
				size_t ri;

				for (ri = 0; ri < sizeof(refs) / sizeof(refs[0]);
				     ri++)
					if (strstr(body, refs[ri]))
						mock_state_set(refs[ri], 0);
				dprintf(cfd,
					"HTTP/1.1 200 OK\r\nContent-Type: "
					"application/json\r\n"
					"Content-Length: 15\r\n"
					"Connection: close\r\n\r\n"
					"{\"status\":\"ok\"}");
			}
		} else {
			dprintf(cfd,
				"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n"
				"Connection: close\r\n\r\n");
		}
		close(cfd);
	}
}

static void mock_start(void)
{
	struct sockaddr_in addr;
	socklen_t alen = sizeof(addr);
	int lfd = socket(AF_INET, SOCK_STREAM, 0);
	int one = 1;

	setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = 0;
	if (bind(lfd, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
	    listen(lfd, 8) != 0 ||
	    getsockname(lfd, (struct sockaddr *)&addr, &alen) != 0) {
		perror("mock bind");
		exit(2);
	}
	g_port = ntohs(addr.sin_port);
	g_mock_pid = fork();
	if (g_mock_pid == 0) {
		signal(SIGINT, SIG_DFL);
		mock_serve(lfd);
		_exit(0);
	}
	close(lfd);
}

static int req_count(void)
{
	char *text = read_text(g_reqlog);
	char *p;
	int n = 0;

	if (!text)
		return 0;
	for (p = text; *p; p++)
		if (*p == '\n')
			n++;
	free(text);
	return n;
}

static void req_reset(void)
{
	(void)write_text(g_reqlog, "");
}

/* ---- 环境/夹具 ---- */

static void env_setup(void)
{
	char buf[640];

	snprintf(g_home, sizeof(g_home), "/tmp/occ-mt-%d", (int)getpid());
	snprintf(g_cat, sizeof(g_cat), "%s/catalog.json", g_home);
	snprintf(g_toml, sizeof(g_toml), "%s/.aikernel/model.toml", g_home);
	snprintf(g_provider_toml, sizeof(g_provider_toml),
		 "%s/.aikernel/provider.toml", g_home);
	snprintf(g_bench, sizeof(g_bench),
		 "%s/.aikernel/model-bench.json", g_home);
	snprintf(g_reqlog, sizeof(g_reqlog), "%s/req.log", g_home);
	snprintf(g_state, sizeof(g_state), "%s/mock-state", g_home);
	snprintf(g_trace, sizeof(g_trace), "%s/trace", g_home);
	mkdir(g_home, 0755);
	snprintf(buf, sizeof(buf), "%s/.aikernel", g_home);
	mkdir(buf, 0700);
	mkdir(g_trace, 0700);
	(void)write_text(g_reqlog, "");
	(void)write_text(g_state, "");

	snprintf(buf, sizeof(buf),
		 "{\"entries\":["
		 "{\"name\":\"mock-model\",\"ollama_ref\":\"mock/model:1b\","
		 "\"ram_min_gb\":2,\"disk_gb\":0.01,\"notes\":\"mock\"},"
		 "{\"name\":\"broken-model\",\"ollama_ref\":\"broken/model\","
		 "\"ram_min_gb\":1,\"disk_gb\":0.01,\"notes\":\"pull fails\"},"
		 "{\"name\":\"show-fail-model\",\"ollama_ref\":\"show-fail/model\","
		 "\"ram_min_gb\":1,\"disk_gb\":0.01,\"notes\":\"show fails\"},"
		 "{\"name\":\"ping-fail-model\",\"ollama_ref\":\"ping-fail/model\","
		 "\"ram_min_gb\":1,\"disk_gb\":0.01,\"notes\":\"ping fails\"},"
		 "{\"name\":\"delete-fail-model\","
		 "\"ollama_ref\":\"delete-fail/model\",\"ram_min_gb\":1,"
		 "\"disk_gb\":0.01,\"notes\":\"delete fails\"}"
		 "]}");
	(void)write_text(g_cat, buf);
	write_toml_default("cloud");
	chmod(g_toml, 0600);

	setenv("HOME", g_home, 1);
	setenv("OCC_MODEL_TOML", g_toml, 1);
	setenv("OCC_PROVIDER_TOML", g_provider_toml, 1);
	setenv("OCC_MODEL_CATALOG", g_cat, 1);
	setenv("OCC_MODEL_BENCH_PATH", g_bench, 1);
	setenv("AIK_HW_MEM_TOTAL_KB", "67108864", 1);
	setenv("AIK_HW_DISK_FREE_MB", "1048576", 1);
}

static void set_ollama_url(void)
{
	char url[128];

	snprintf(url, sizeof(url), "http://127.0.0.1:%d", g_port);
	setenv("OCC_OLLAMA_URL", url, 1);
}
static void run_tool(const char *name, const char *args,
		     occ_w2_gate *gate, occ_tool_result *r)
{
	occ_tool_ctx ctx;

	memset(&ctx, 0, sizeof(ctx));
	ctx.session_id = "ses_model_test";
	ctx.msg_id = "msg_model_test";
	ctx.trace_dir = g_trace;
	ctx.w2 = gate;
	ctx.timeout_ms = 30000;
	memset(r, 0, sizeof(*r));
	(void)occ_tool_exec(&ctx, name, "tc_model_test", args, r);
}

static void gate_yes(occ_w2_gate *g)
{
	memset(g, 0, sizeof(*g));
	g->tier = OCC_W2_TIER_PRIVILEGED;
	g->user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	g->confirm = stub_confirm;
	g_confirm_calls = 0;
	g_confirm_answer = 1;
}

static void gate_no(occ_w2_gate *g)
{
	memset(g, 0, sizeof(*g));
	g->tier = OCC_W2_TIER_PRIVILEGED;
	g->user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	g->confirm = stub_confirm;
	g_confirm_calls = 0;
	g_confirm_answer = 0;
}

static int slot_count(void)
{
	occ_provider_config cfg;
	int n;

	if (occ_provider_load_all(&cfg, g_toml, NULL))
		return -1;
	n = (int)cfg.nslots;
	occ_provider_config_free(&cfg);
	return n;
}

static int slot_resolvable(const char *id, occ_provider *out)
{
	occ_provider_config cfg;
	int rc;

	if (occ_provider_load_all(&cfg, g_toml, NULL))
		return -1;
	rc = occ_provider_resolve(&cfg, id, out);
	occ_provider_config_free(&cfg);
	return rc;
}

static int toml_default_is(const char *id)
{
	occ_provider_config cfg;
	const char *d;
	int ok = 0;

	if (occ_provider_load_all(&cfg, g_toml, NULL))
		return 0;
	d = occ_provider_default_slot(&cfg);
	if (d && !strcmp(d, id))
		ok = 1;
	occ_provider_config_free(&cfg);
	return ok;
}

/* 原始选择器（空=未指定；用于证明 clear_default 真的清了）。 */
static int selector_is(const char *want)
{
	occ_provider_config cfg;
	int ok;

	if (occ_provider_load_all(&cfg, g_toml, NULL))
		return 0;
	ok = !strcmp(cfg.selector, want);
	occ_provider_config_free(&cfg);
	return ok;
}

/* 取 [name] 段整段原文（含段头行，至下一段头或 EOF）；无该段 NULL。 */
static char *section_text(const char *path, const char *name)
{
	char *txt = read_text(path);
	char *out = NULL;
	size_t nlen = strlen(name);
	const char *p, *start = NULL, *end = NULL;

	if (!txt)
		return NULL;
	for (p = txt; *p; ) {
		const char *le = strchr(p, '\n');
		size_t ln = le ? (size_t)(le - p) : strlen(p);
		size_t i = 0, j, k;

		while (i < ln && (p[i] == ' ' || p[i] == '\t'))
			i++;
		if (i < ln && p[i] == '[') {
			j = i + 1;
			while (j < ln && p[j] != ']')
				j++;
			k = j;
			while (k > i + 1 &&
			       (p[k - 1] == ' ' || p[k - 1] == '\t'))
				k--;
			if (j < ln && k - (i + 1) == nlen &&
			    !memcmp(p + i + 1, name, nlen)) {
				const char *q;

				start = p;
				end = le ? le + 1 : p + ln;
				q = le ? le + 1 : p + ln;
				while (*q) {
					const char *qe = strchr(q, '\n');
					size_t ql = qe ? (size_t)(qe - q) :
							 strlen(q);
					size_t m = 0;

					while (m < ql && (q[m] == ' ' ||
							  q[m] == '\t'))
						m++;
					if (m < ql && q[m] == '[') {
						end = q;
						break;
					}
					if (!qe) {
						end = q + ql;
						break;
					}
					q = qe + 1;
				}
				if (!*q)
					end = q;
				break;
			}
		}
		if (!le)
			break;
		p = le + 1;
	}
	if (start && end && end >= start) {
		size_t len = (size_t)(end - start);

		out = malloc(len + 1);
		if (out) {
			memcpy(out, start, len);
			out[len] = '\0';
		}
	}
	free(txt);
	return out;
}

/* 捕获 occ_provider_load_all 的 stderr 诊断（返回加载 rc）。 */
static int load_diag(char *out, size_t cap)
{
	char path[640];
	int fd, saved, rc;
	occ_provider_config cfg;

	if (cap)
		out[0] = '\0';
	snprintf(path, sizeof(path), "%s/diag.txt", g_home);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if (fd < 0)
		return -1;
	fflush(stderr);
	saved = dup(STDERR_FILENO);
	if (saved < 0) {
		close(fd);
		return -1;
	}
	if (dup2(fd, STDERR_FILENO) < 0) {
		close(saved);
		close(fd);
		return -1;
	}
	close(fd);
	occ_provider_config_init(&cfg);
	rc = occ_provider_load_all(&cfg, g_toml, NULL);
	occ_provider_config_free(&cfg);
	fflush(stderr);
	dup2(saved, STDERR_FILENO);
	close(saved);
	{
		char *t = read_text(path);

		if (t) {
			snprintf(out, cap, "%s", t);
			free(t);
		}
	}
	return rc;
}

/* ---- 主测试 ---- */

int main(void)
{
	occ_tool_result r;
	occ_w2_gate gate;
	unsigned long long h0;
	size_t n = 0;
	const occ_tool_def *defs;
	int i;

	signal(SIGCHLD, SIG_DFL);
	env_setup();
	unsetenv("OCC_READ_TOOLS");
	unsetenv("OCC_RECALL_TOOL");
	/* B5.3 §4.1：OCC_ORCH_TOOLS 缺省开——本面要基础 9 件，显式关 */
	setenv("OCC_ORCH_TOOLS", "0", 1);
	mock_start();
	set_ollama_url();

	/* ---- 面1：开关与 defs ---- */
	unsetenv("OCC_MODEL_TOOLS");
	defs = occ_tool_defs(&n);
	CK(n == 9, "flag off: 9 default defs");
	for (i = 0; i < (int)n; i++)
		if (!strcmp(defs[i].name, OCC_T_MODEL_INSTALL) ||
		    !strcmp(defs[i].name, OCC_T_MODEL_BENCHMARK) ||
		    !strcmp(defs[i].name, OCC_T_MODEL_REMOVE))
			break;
	CK(i == (int)n, "flag off: no model defs");
	CK(!occ_tool_is_known(OCC_T_MODEL_INSTALL),
	   "flag off: model_install unknown");
	setenv("OCC_MODEL_TOOLS", "1", 1);
	defs = occ_tool_defs(&n);
	CK(n == 12, "flag on: 9+3 defs");
	CK(!strcmp(defs[9].name, OCC_T_MODEL_INSTALL) &&
	   !strcmp(defs[10].name, OCC_T_MODEL_BENCHMARK) &&
	   !strcmp(defs[11].name, OCC_T_MODEL_REMOVE),
	   "flag on: model defs appended");
	CK(occ_tool_is_known(OCC_T_MODEL_INSTALL) &&
	   occ_tool_is_known(OCC_T_MODEL_BENCHMARK) &&
	   occ_tool_is_known(OCC_T_MODEL_REMOVE),
	   "flag on: model tools known");

	/* ---- 面2：风险表 ---- */
	CK(!strcmp(occ_tool_effective_risk(NULL, OCC_T_MODEL_INSTALL, "{}"),
		   "W2"), "risk install=W2");
	CK(!strcmp(occ_tool_effective_risk(NULL, OCC_T_MODEL_REMOVE, "{}"),
		   "W2"), "risk remove=W2");
	CK(!strcmp(occ_tool_effective_risk(NULL, OCC_T_MODEL_BENCHMARK, "{}"),
		   "W1"), "risk benchmark=W1");
	{
		occ_tool_ctx c;

		memset(&c, 0, sizeof(c));
		CK(!strcmp(occ_w2_classify(&c, OCC_T_MODEL_INSTALL, "{}",
					   NULL, 0), "W2"),
		   "classify install=W2");
		CK(!strcmp(occ_w2_classify(&c, OCC_T_MODEL_REMOVE, "{}",
					   NULL, 0), "W2"),
		   "classify remove=W2");
		CK(!strcmp(occ_w2_classify(&c, OCC_T_MODEL_BENCHMARK, "{}",
					   NULL, 0), "W1"),
		   "classify benchmark=W1");
	}

	/* ---- 面2b：plan 门全拒（零 HTTP、hash 不变、不弹确认） ---- */
	h0 = hash_file(g_toml);
	gate_yes(&gate);
	{
		static const char *const tools[3] = {
			OCC_T_MODEL_INSTALL, OCC_T_MODEL_BENCHMARK,
			OCC_T_MODEL_REMOVE
		};
		static const char *const args[3] = {
			"{\"name\":\"mock-model\"}",
			"{\"name\":\"mock-model\"}",
			"{\"name\":\"mock-model\"}"
		};
		occ_tool_ctx ctx;

		for (i = 0; i < 3; i++) {
			memset(&ctx, 0, sizeof(ctx));
			ctx.session_id = "ses_plan";
			ctx.msg_id = "msg_plan";
			ctx.trace_dir = g_trace;
			ctx.w2 = &gate;
			ctx.plan_mode = 1;
			memset(&r, 0, sizeof(r));
			(void)occ_tool_exec(&ctx, tools[i], "tc_plan", args[i],
					    &r);
			if (!(r.rc != 0 && r.text &&
			      strstr(r.text, "DENIED") &&
			      strstr(r.text, "plan")))
				printf("  [plan text] rc=%d text=%s\n", r.rc,
				       r.text ? r.text : "(null)");
			CK(r.rc != 0 && r.text && strstr(r.text, "DENIED") &&
			   strstr(r.text, "plan"),
			   i == 0 ? "plan deny install" :
			   i == 1 ? "plan deny benchmark" :
				    "plan deny remove");
			occ_tool_result_free(&r);
		}
		CK(g_confirm_calls == 0, "plan: confirm never called");
		CK(req_count() == 0, "plan: zero HTTP");
		CK(hash_file(g_toml) == h0, "plan: model.toml unchanged");
	}

	/* ---- 面3：W2 拒绝（无确认/档位/headless） ---- */
	gate_no(&gate);
	audit_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "W2"),
	   "W2 deny install (confirm=no)");
	CK(g_confirm_calls == 1, "W2 deny: asked exactly once");
	CK(req_count() == 0, "W2 deny: zero HTTP");
	CK(hash_file(g_toml) == h0, "W2 deny: model.toml unchanged");
	CK(slot_count() == 1, "W2 deny: no half slot");
	CK(audit_has(OCC_T_MODEL_INSTALL, "CONFIRM=no", "tui-refused"),
	   "W2 deny: audit CONFIRM=no");
	CK(audit_has(OCC_T_MODEL_INSTALL, "name=mock-model",
		     "tui-refused"),
	   "W2 deny: audit keeps name only (no URL/key)");
	occ_tool_result_free(&r);

	memset(&gate, 0, sizeof(gate));
	gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	gate.tier = OCC_W2_TIER_RESTRICTED;
	gate.confirm = stub_confirm;
	g_confirm_calls = 0;
	g_confirm_answer = 1;
	audit_reset();
	run_tool(OCC_T_MODEL_REMOVE, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "W2"),
	   "W2 deny remove (restricted tier)");
	CK(g_confirm_calls == 0, "tier deny: confirm not called");
	CK(req_count() == 0 && hash_file(g_toml) == h0,
	   "tier deny: zero HTTP/toml unchanged");
	CK(audit_has(OCC_T_MODEL_REMOVE, "DENY", "tier-deny"),
	   "tier deny: audit DENY tier-deny");
	occ_tool_result_free(&r);

	memset(&gate, 0, sizeof(gate));
	gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	gate.tier = OCC_W2_TIER_PRIVILEGED;
	g_confirm_calls = 0;
	audit_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "W2"),
	   "W2 deny install (headless no confirm)");
	CK(req_count() == 0 && hash_file(g_toml) == h0,
	   "headless deny: zero HTTP/toml unchanged");
	CK(audit_has(OCC_T_MODEL_INSTALL, "CONFIRM=unattended", "none"),
	   "headless deny: audit unattended");
	occ_tool_result_free(&r);

	/* ---- 面4：会话放行（LD-01 拍板 1：auto 档 model 两件也「同类问
	 * 一次」——见 test_w2gate 的 tier_auto_model_* 面；B2 的「model 不
	 * 入会话表」特例在 headless 面保持原断言（ses_allowable=0：auto
	 * 档会把位置 1，但 headless 表恒空、生产无 s 应答者），add_if_allowed
	 * 的拒绝路径直接单元钉住） ---- */
	memset(&gate, 0, sizeof(gate));
	gate.user_tier = OCC_USER_TIER_READONLY;	/* headless：档位分支不生效，保 B2 ses_allowable=0 */
	gate.tier = OCC_W2_TIER_PRIVILEGED;
	g_confirm_calls = 0;
	gate.ses_allowable = 0;
	snprintf(gate.last_key, sizeof(gate.last_key), "model-install");
	CK(occ_w2_ses_allow_add_if_allowed(&gate) == -1 &&
	   gate.ses_allow_n == 0,
	   "ses: add_if_allowed refuses ses_allowable=0");
	occ_w2_ses_allow_add(&gate);	/* 人工塞入，模拟最坏情形 */
	CK(gate.ses_allow_n == 1, "ses: manual key injected");
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc != 0 && g_confirm_calls == 0 && gate.ses_allow_hits == 0,
	   "ses: headless model table hit ignored");
	CK(req_count() == 0 && hash_file(g_toml) == h0,
	   "ses deny: zero HTTP/toml unchanged");
	CK(audit_has(OCC_T_MODEL_INSTALL, "CONFIRM=unattended", "none"),
	   "ses: headless deny audited unattended");
	occ_tool_result_free(&r);
	gate.ses_allowable = 1;		/* 上面的 headless exec 已按 B2 置 0 */
	snprintf(gate.last_key, sizeof(gate.last_key), "write-outzone");
	CK(occ_w2_ses_allow_add_if_allowed(&gate) == 0 &&
	   gate.ses_allow_n == 2,
	   "ses: non-model key accepted by unit call");

	/* ---- 面6a：benchmark 无模型/无槽位 → 人话失败 ---- */
	memset(&gate, 0, sizeof(gate));
	gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	gate.tier = OCC_W2_TIER_RESTRICTED;
	gate.confirm = stub_confirm;
	g_confirm_calls = 0;
	run_tool(OCC_T_MODEL_BENCHMARK, "{}", &gate, &r);
	CK(r.rc != 0 && r.text &&
	   (strstr(r.text, "未指定模型") || strstr(r.text, "没有本地槽位")),
	   "benchmark: no model -> human error");
	CK(g_confirm_calls == 0, "benchmark: W1 no confirm");
	occ_tool_result_free(&r);

	/* ---- 面5：install 成功 ---- */
	gate_yes(&gate);
	audit_reset();
	req_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc == 0 && r.text && strstr(r.text, "installed mock/model:1b"),
	   "install: success text");
	CK(r.text && strstr(r.text, "slot=local-mock-model"),
	   "install: slot id reported");
	CK(req_count() >= 3, "install: pull/show/ping HTTP");
	CK(g_confirm_calls == 1, "install: W2 asked once");
	CK(mock_state_has("mock/model:1b"), "install: mock has model");
	{
		occ_provider p;
		char want[128];

		snprintf(want, sizeof(want), "http://127.0.0.1:%d/v1",
			 g_port);
		CK(slot_resolvable("local-mock-model", &p) == 0,
		   "install: slot resolves");
		CK(!strcmp(p.base_url, want) &&
		   !strcmp(p.model, "mock/model:1b") &&
		   p.proto == OCC_PROTO_OPENAI_COMPAT,
		   "install: slot base_url/model/proto");
		CK(p.api_key && !p.api_key[0],
		   "install: no api key for local ollama");
		occ_provider_free(&p);
	}
	CK(file_mode(g_toml) == 0600, "install: model.toml 0600");
	CK(audit_has(OCC_T_MODEL_INSTALL, "CONFIRM=yes", "tui"),
	   "install: audit CONFIRM=yes");
	occ_tool_result_free(&r);

	/* ---- 面5c：默认管理 writer API（任意 id；只改 default 键） ---- */
	{
		occ_model_slot qs;
		char err2[256];
		char *cloud_before, *q_before, *sec;
		unsigned long long hq;

		memset(&qs, 0, sizeof(qs));
		snprintf(qs.id, sizeof(qs.id), "local-qwen2-7b");
		snprintf(qs.provider_type, sizeof(qs.provider_type),
			 "openai_compatible");
		snprintf(qs.base_url, sizeof(qs.base_url),
			 "http://127.0.0.1:9/v1");
		snprintf(qs.model, sizeof(qs.model), "qwen2-7b");
		qs.proto = OCC_PROTO_OPENAI_COMPAT;
		CK(occ_provider_toml_add_slot(g_toml, &qs) == 0,
		   "writer: add slot with digit/hyphen id");
		cloud_before = section_text(g_toml, "models.cloud");
		q_before = section_text(g_toml, "models.local-qwen2-7b");
		CK(cloud_before && q_before, "writer: slot sections present");

		CK(occ_provider_toml_set_default(g_toml, "local-qwen2-7b",
						 err2, sizeof(err2)) == 0,
		   "set_default: arbitrary id accepted");
		CK(toml_default_is("local-qwen2-7b"),
		   "set_default: active is digit/hyphen id");
		{
			char *c2 = section_text(g_toml, "models.cloud");
			char *q2 = section_text(g_toml, "models.local-qwen2-7b");

			CK(c2 && q2 && !strcmp(c2, cloud_before) &&
			   !strcmp(q2, q_before),
			   "set_default: slot sections byte-identical");
			free(c2);
			free(q2);
		}
		sec = section_text(g_toml, "default");
		CK(sec && strstr(sec, "model = \"local-qwen2-7b\""),
		   "set_default: [default].model written");
		free(sec);

		CK(occ_provider_toml_clear_default(g_toml, err2,
						   sizeof(err2)) == 0 &&
		   selector_is(""),
		   "clear_default: selector cleared");
		{
			char *c2 = section_text(g_toml, "models.cloud");
			char *q2 = section_text(g_toml, "models.local-qwen2-7b");

			CK(c2 && q2 && !strcmp(c2, cloud_before) &&
			   !strcmp(q2, q_before),
			   "clear_default: slot sections byte-identical");
			free(c2);
			free(q2);
		}
		hq = hash_file(g_toml);
		CK(occ_provider_toml_clear_default(g_toml, err2,
						   sizeof(err2)) == 0 &&
		   hash_file(g_toml) == hq,
		   "clear_default: second call idempotent (no rewrite)");

		hq = hash_file(g_toml);
		err2[0] = '\0';
		CK(occ_provider_toml_set_default(g_toml, "no-such-slot",
						 err2, sizeof(err2)) == -1 &&
		   err2[0] && hash_file(g_toml) == hq,
		   "set_default: missing slot -> human error, file unchanged");
		err2[0] = '\0';
		CK(occ_provider_toml_set_default(g_toml, "bad\"id",
						 err2, sizeof(err2)) == -1 &&
		   err2[0] && hash_file(g_toml) == hq,
		   "set_default: illegal id -> human error, file unchanged");
		err2[0] = '\0';
		CK(occ_provider_toml_remove_slot(g_toml, "no-such-slot",
						 err2, sizeof(err2)) == 0 &&
		   hash_file(g_toml) == hq,
		   "remove_slot: absent slot idempotent");
		err2[0] = '\0';
		CK(occ_provider_toml_remove_slot(g_toml, "bad]id", err2,
						 sizeof(err2)) == -1 &&
		   err2[0] && hash_file(g_toml) == hq,
		   "remove_slot: illegal id -> human error, file unchanged");

		CK(occ_provider_toml_set_default(g_toml, "local-qwen2-7b",
						 err2, sizeof(err2)) == 0,
		   "remove_slot: target made default first");
		CK(occ_provider_toml_remove_slot(g_toml, "local-qwen2-7b",
						 err2, sizeof(err2)) == 0,
		   "remove_slot: existing slot removed");
		sec = section_text(g_toml, "models.local-qwen2-7b");
		CK(sec == NULL, "remove_slot: [models.<id>] section gone");
		free(sec);
		CK(selector_is(""),
		   "remove_slot: dangling [default].model cleared");
		{
			char *c2 = section_text(g_toml, "models.cloud");

			CK(c2 && !strcmp(c2, cloud_before),
			   "remove_slot: other slot bytes untouched");
			free(c2);
		}
		{
			char diag[512];

			CK(load_diag(diag, sizeof(diag)) == 0 && diag[0] == '\0',
			   "remove_slot: reload has no provider_type diagnostic");
		}
		free(cloud_before);
		free(q_before);
	}

	/* ---- 面6b：benchmark 公式/落盘/W1 ---- */
	memset(&gate, 0, sizeof(gate));
	gate.user_tier = OCC_USER_TIER_AUTO;	/* LD-01：既有面=自动审批档 */
	gate.tier = OCC_W2_TIER_RESTRICTED;	/* W2 档但 benchmark W1 */
	gate.confirm = stub_confirm;
	g_confirm_calls = 0;
	req_reset();
	run_tool(OCC_T_MODEL_BENCHMARK,
		 "{\"name\":\"mock-model\",\"rounds\":3}", &gate, &r);
	CK(r.rc == 0 && r.text && strstr(r.text, "benchmark mock/model:1b"),
	   "benchmark: success text");
	CK(g_confirm_calls == 0, "benchmark: no confirm (W1)");
	CK(audit_has(OCC_T_MODEL_BENCHMARK,
		     "name=mock-model", "w1"),
	   "benchmark: W1 audit row (name only)");
	CK(file_mode(g_bench) == 0600, "benchmark: bench.json 0600");
	{
		char *jt = read_text(g_bench);
		aik_json *root = jt ? aik_json_parse(jt, strlen(jt), NULL, 0) :
				 NULL;
		const aik_json *samples;
		long long s[10];
		int ns = 0;

		CK(root != NULL, "benchmark: bench.json parses");
		if (root) {
			CK(aik_json_int(aik_json_get(root, "rounds")) == 3,
			   "benchmark: rounds=3");
			CK(aik_json_int(aik_json_get(root, "tokens")) == 24,
			   "benchmark: tokens=24");
			CK(aik_json_num(aik_json_get(root, "tok_per_s")) > 0.499 &&
			   aik_json_num(aik_json_get(root, "tok_per_s")) <
			   0.501,
			   "benchmark: tok/s = tokens/(eval_ns/1e9)");
			samples = aik_json_get(root, "samples_ms");
			CK(samples && aik_json_typeof(samples) == AIK_JSON_ARR &&
			   aik_json_count(samples) == 3,
			   "benchmark: 3 samples");
			while (samples && ns < 10 &&
			       (size_t)ns < aik_json_count(samples)) {
				s[ns] = aik_json_int(aik_json_at(samples,
								 (size_t)ns));
				ns++;
			}
			/* 3 样本排序后 p50=s[1]、p95=s[2] */
			if (ns == 3) {
				long long a = s[0], b = s[1], c = s[2], t;

				if (a > b) { t = a; a = b; b = t; }
				if (b > c) { t = b; b = c; c = t; }
				if (a > b) { t = a; a = b; b = t; }
				CK(aik_json_int(aik_json_get(root,
							     "p50_ms")) == b &&
				   aik_json_int(aik_json_get(root,
							     "p95_ms")) == c,
				   "benchmark: p50/p95 formula");
			}
		}
		aik_json_free(root);
		free(jt);
	}
	occ_tool_result_free(&r);

	req_reset();
	run_tool(OCC_T_MODEL_BENCHMARK,
		 "{\"name\":\"mock-model\",\"rounds\":99}", &gate, &r);
	CK(r.rc == 0 && file_mode(g_bench) == 0600,
	   "benchmark: rounds=99 accepted");
	{
		char *jt = read_text(g_bench);
		aik_json *root = jt ? aik_json_parse(jt, strlen(jt), NULL, 0) :
				 NULL;

		CK(root && aik_json_int(aik_json_get(root, "rounds")) == 10 &&
		   aik_json_int(aik_json_get(root, "tokens")) == 80,
		   "benchmark: rounds clamped to 10");
		aik_json_free(root);
		free(jt);
	}
	occ_tool_result_free(&r);

	/* trace 审计：benchmark W1 也有 JSONL 记录 */
	{
		char path[640];
		char *t;
		int found = 0;
		static const char *const sess[2] = { "ses_model_test",
						     "ses_plan" };

		for (i = 0; i < 2 && !found; i++) {
			snprintf(path, sizeof(path), "%s/%s.jsonl", g_trace,
				 sess[i]);
			t = read_text(path);
			if (t && strstr(t, "model_benchmark"))
				found = 1;
			free(t);
		}
		CK(found, "benchmark: trace JSONL audit row");
	}

	/* ---- 面5b：install 失败路径 ---- */
	h0 = hash_file(g_toml);
	gate_yes(&gate);
	req_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"broken-model\"}", &gate,
		 &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "FAILED") &&
	   strstr(r.text, "NOT installed") &&
	   strstr(r.text, "partial cleaned"),
	   "install pull failure: honest error + cleaned");
	CK(!mock_state_has("broken/model"), "pull failure: no mock residue");
	CK(slot_count() == 2 && hash_file(g_toml) == h0,
	   "pull failure: no slot/toml change");
	occ_tool_result_free(&r);

	req_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"show-fail-model\"}",
		 &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "装后验证失败"),
	   "install show failure: verify error");
	CK(!mock_state_has("show-fail/model"),
	   "show failure: partial cleaned");
	CK(hash_file(g_toml) == h0, "show failure: toml unchanged");
	occ_tool_result_free(&r);

	req_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"ping-fail-model\"}",
		 &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "装后验证失败"),
	   "install ping failure: verify error");
	CK(!mock_state_has("ping-fail/model"),
	   "ping failure: partial cleaned");
	CK(hash_file(g_toml) == h0, "ping failure: toml unchanged");
	occ_tool_result_free(&r);

	setenv("AIK_HW_MEM_TOTAL_KB", "1048576", 1);
	req_reset();
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"mock-model\"}", &gate,
		 &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "内存不足"),
	   "install hardware gate: insufficient RAM");
	CK(req_count() == 0 && hash_file(g_toml) == h0,
	   "hardware gate: zero HTTP/toml unchanged");
	occ_tool_result_free(&r);
	setenv("AIK_HW_MEM_TOTAL_KB", "67108864", 1);

	/* ---- 面7：remove 活动模型二次确认 / 成功 / 幂等 ---- */
	write_toml_default("local-mock-model");
	chmod(g_toml, 0600);
	h0 = hash_file(g_toml);
	gate_yes(&gate);
	req_reset();
	run_tool(OCC_T_MODEL_REMOVE, "{\"name\":\"mock-model\"}", &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "confirm_active"),
	   "remove active: second confirmation required");
	CK(req_count() == 0 && hash_file(g_toml) == h0,
	   "remove active no-confirm: zero HTTP/toml unchanged");
	occ_tool_result_free(&r);

	gate_yes(&gate);
	req_reset();
	run_tool(OCC_T_MODEL_REMOVE,
		 "{\"name\":\"mock-model\",\"confirm_active\":true}",
		 &gate, &r);
	CK(r.rc == 0 && r.text && strstr(r.text, "removed mock/model:1b"),
	   "remove active: success");
	CK(r.text && strstr(r.text, "default -> cloud"),
	   "remove active: cloud fallback");
	CK(!mock_state_has("mock/model:1b"), "remove: ollama deleted");
	CK(toml_default_is("cloud") && slot_count() == 1,
	   "remove: default=cloud, slot deleted");
	{
		char *sec = section_text(g_toml, "models.local-mock-model");
		char *all = read_text(g_toml);
		char diag[512];

		CK(sec == NULL,
		   "remove active: [models.local-mock-model] section gone");
		free(sec);
		CK(all && !strstr(all, "provider_type = \"unknown\""),
		   "remove active: no tombstone provider_type");
		free(all);
		CK(load_diag(diag, sizeof(diag)) == 0 && diag[0] == '\0',
		   "remove active: reload emits no provider_type diagnostic");
	}
	CK(file_mode(g_toml) == 0600, "remove: model.toml 0600");
	occ_tool_result_free(&r);

	gate_yes(&gate);
	req_reset();
	run_tool(OCC_T_MODEL_REMOVE,
		 "{\"name\":\"mock-model\",\"confirm_active\":true}",
		 &gate, &r);
	CK(r.rc == 0 && r.text && strstr(r.text, "idempotent"),
	   "remove again: idempotent success");
	occ_tool_result_free(&r);

	/* ---- 面7b：活动删除切到任意 id 兜底（数字/连字符） ---- */
	{
		char text[2048];
		char *cloud_before, *fb_before, *sec;
		char diag[512];

		snprintf(text, sizeof(text),
			 "[default]\nmodel = \"local-active-7b\"\n\n"
			 "[models.local-active-7b]\n"
			 "provider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:%d/v1\"\n"
			 "model_name = \"mock/model:1b\"\n\n"
			 "[models.cloud]\n"
			 "provider_type = \"openai_compatible\"\n"
			 "model_name = \"cloud-model\"\n\n"
			 "[models.local-fallback-7b]\n"
			 "provider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:9/v1\"\n"
			 "model_name = \"fallback-model\"\n",
			 g_port);
		CK(write_text(g_toml, text) == 0, "fallback fixture: written");
		chmod(g_toml, 0600);
		cloud_before = section_text(g_toml, "models.cloud");
		fb_before = section_text(g_toml, "models.local-fallback-7b");
		gate_yes(&gate);
		req_reset();
		run_tool(OCC_T_MODEL_REMOVE,
			 "{\"name\":\"mock-model\",\"confirm_active\":true}",
			 &gate, &r);
		CK(r.rc == 0 && r.text &&
		   strstr(r.text, "default -> local-fallback-7b"),
		   "remove active: fallback to digit/hyphen id");
		CK(toml_default_is("local-fallback-7b"),
		   "remove active: default is arbitrary fallback id");
		sec = section_text(g_toml, "models.local-active-7b");
		CK(sec == NULL, "remove active: active section deleted");
		free(sec);
		{
			char *c2 = section_text(g_toml, "models.cloud");
			char *f2 = section_text(g_toml,
						"models.local-fallback-7b");

			CK(c2 && f2 && cloud_before && fb_before &&
			   !strcmp(c2, cloud_before) &&
			   !strcmp(f2, fb_before),
			   "remove active: other sections byte-identical");
			free(c2);
			free(f2);
		}
		CK(load_diag(diag, sizeof(diag)) == 0 && diag[0] == '\0',
		   "remove active: no provider_type diagnostic");
		free(cloud_before);
		free(fb_before);
		occ_tool_result_free(&r);
	}

	/* ---- 面7c：无兜底 → HTTP 前诚实拒绝，default 不悬空 ---- */
	{
		char text[1024];
		unsigned long long h1;
		occ_provider p;

		snprintf(text, sizeof(text),
			 "[default]\nmodel = \"local-only-7b\"\n\n"
			 "[models.local-only-7b]\n"
			 "provider_type = \"openai_compatible\"\n"
			 "base_url = \"http://127.0.0.1:%d/v1\"\n"
			 "model_name = \"mock/model:1b\"\n",
			 g_port);
		CK(write_text(g_toml, text) == 0, "no-fallback fixture: written");
		chmod(g_toml, 0600);
		h1 = hash_file(g_toml);
		gate_yes(&gate);
		req_reset();
		run_tool(OCC_T_MODEL_REMOVE,
			 "{\"name\":\"mock-model\",\"confirm_active\":true}",
			 &gate, &r);
		CK(r.rc != 0 && r.text &&
		   strstr(r.text, "没有可用的兜底槽位"),
		   "remove no fallback: honest refusal");
		CK(req_count() == 0 && hash_file(g_toml) == h1,
		   "remove no fallback: zero HTTP/toml unchanged");
		memset(&p, 0, sizeof(p));
		CK(toml_default_is("local-only-7b") &&
		   slot_resolvable("local-only-7b", &p) == 0,
		   "remove no fallback: default/slot intact");
		occ_provider_free(&p);
		occ_tool_result_free(&r);
	}

	/* delete 失败：服务端仍列出 → 诚实失败，槽位保留 */
	gate_yes(&gate);
	run_tool(OCC_T_MODEL_INSTALL, "{\"name\":\"delete-fail-model\"}",
		 &gate, &r);
	CK(r.rc == 0, "install delete-fail-model: success");
	occ_tool_result_free(&r);
	gate_yes(&gate);
	run_tool(OCC_T_MODEL_REMOVE, "{\"name\":\"delete-fail-model\"}",
		 &gate, &r);
	CK(r.rc != 0 && r.text && strstr(r.text, "ollama delete 失败"),
	   "remove delete failure: honest error");
	{
		occ_provider dp;

		CK(slot_resolvable("local-delete-fail-model", &dp) == 0,
		   "remove delete failure: slot retained");
		occ_provider_free(&dp);
	}
	occ_tool_result_free(&r);

	/* ---- 开关关闭回到 9 件 ---- */
	unsetenv("OCC_MODEL_TOOLS");
	defs = occ_tool_defs(&n);
	CK(n == 9, "flag off again: 9 defs");

	printf("\n%s (%d failure%s)\n", fails ? "FAILED" : "ALL GREEN",
	       fails, fails == 1 ? "" : "s");
	kill(g_mock_pid, SIGTERM);
	return fails ? 1 : 0;
}
