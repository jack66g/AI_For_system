/* SPDX-License-Identifier: GPL-2.0 */
/*
 * model_tools.c - B2 §4.3 路 B：本地模型生命周期 OCC 工具执行面
 *
 * 迁移旧 shell 的 `model install` / `model benchmark` / `model remove`
 * 独有能力（shell/commands/model_lifecycle.c），语义不降级：
 *   model_install (W2)
 *     目录查找 → 硬件门（RAM/磁盘）→ POST /api/pull 流式下载 →
 *     POST /api/show（manifest）+ POST /api/generate（小推理 ping）
 *     验证 → 失败尽力 DELETE 清理半成品并诚实报错 → 经
 *     occ_provider_toml_add_slot 写入 OCC 可解析的 openai_compatible
 *     槽位（base_url=<ollama>/v1，0600/锁/原子/值校验）。持久化失败
 *     报 FAILED（新拉取的模型顺手清理），绝不报 "installed but ..."。
 *   model_remove (W2)
 *     目录校验 → 活动模型必须 confirm_active=true（W2 面板之后的
 *     第二次显式确认）→ DELETE /api/delete → 幂等（本来不在=成功）→
 *     注销槽位（provider writer 写墓碑段，OCC 不再解析/列出）→
 *     活动槽位先把 [default].model 切到可解析的兜底槽位（云端优先）。
 *   model_benchmark (W1)
 *     3 条固定提示 → /api/generate 非流式 → p50/p95/tok-s →
 *     ~/.aikernel/model-bench.json（0600）；单条超时 180s；rounds
 *     钳制 1-10；无模型/base_url 人话失败。
 *
 * 配置写入红线：只经 provider writer（occ_provider_toml_add_slot /
 * occ_provider_toml_stage_active）；本文件不直接 fopen model.toml，
 * 也不读/打印 api_key（provider 解析出的 key 只在内存用后清零）。
 *
 * 测试面（产品配置，非后门；与 OCC_DB 同族）：
 *   OCC_MODEL_TOOLS      1=注册三件（缺省关——默认清单/请求字节零变化）
 *   OCC_OLLAMA_URL       ollama 服务根（缺省 http://127.0.0.1:11434）
 *   OCC_MODEL_CATALOG    模型目录（缺省工厂路径，其次 tools/model-catalog.json）
 *   OCC_MODEL_BENCH_PATH 基准结果路径（缺省 ~/.aikernel/model-bench.json）
 *   AIK_HW_MEM_TOTAL_KB / AIK_HW_DISK_FREE_MB  硬件门覆盖（测试确定性）
 */
#define _GNU_SOURCE
#include "occ_tools/occ_tools.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <unistd.h>

#include "ai_types.h"
#include "local/local_http.h"
#include "store/store_json.h"

#include "occ_core/occ_lang.h"
#include "occ_llm/occ_provider.h"
#include "policy/ai_user_policy.h"

/* W1 基准审计：与 tools.c 的 W2 审计同 API（弱引用——只链 model_tools.o
 * 的单测不链 policy 时静默跳过；test_model_tools 以强定义桩截获）。 */
extern int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode,
			      const char *tool, const char *args,
			      const char *result, const char *lease_id,
			      const char *danger,
			      const char *confirm_source)
	__attribute__((weak));
extern enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
	__attribute__((weak));

#define MT_CATALOG_FACTORY "/usr/local/share/aikernel/model-catalog.json"
#define MT_CATALOG_DEV     "tools/model-catalog.json"
#define MT_MAX_ENTRIES     64
#define MT_MAX_FILE        (4 * 1024 * 1024)

#define MT_PULL_TIMEOUT_MS  3600000	/* 多 GB 下载：1 小时上限 */
#define MT_SHOW_TIMEOUT_MS     30000
#define MT_PING_TIMEOUT_MS    120000
#define MT_DELETE_TIMEOUT_MS   30000
#define MT_BENCH_TIMEOUT_MS   180000	/* 单条基准 */
#define MT_BENCH_ROUNDS_DEF        3
#define MT_BENCH_ROUNDS_MAX       10

/* ---- 动态文本缓冲（结果文本；occ_tool_exec 侧再做 8KB 截断） ---- */

struct mt_buf {
	char *s;
	size_t len;
	size_t cap;
};

/* join：base+suffix（容量不足返回 -1；避免 snprintf 截断告警） */
static int mt_join(char *out, size_t cap, const char *base,
		   const char *suffix)
{
	size_t bl = strlen(base);
	size_t sl = strlen(suffix);

	if (bl + sl + 1 > cap)
		return -1;
	memcpy(out, base, bl);
	memcpy(out + bl, suffix, sl + 1);
	return 0;
}

static int mtb_addn(struct mt_buf *b, const char *s, size_t n)
{
	if (b->len + n + 1 > b->cap) {
		size_t nc = b->cap ? b->cap : 256;
		char *np;

		while (nc < b->len + n + 1)
			nc *= 2;
		np = realloc(b->s, nc);
		if (!np)
			return -1;
		b->s = np;
		b->cap = nc;
	}
	memcpy(b->s + b->len, s, n);
	b->len += n;
	b->s[b->len] = '\0';
	return 0;
}

static int mtb_addf(struct mt_buf *b, const char *fmt, ...)
{
	char tmp[2048];
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	if (n < 0)
		return -1;
	if ((size_t)n >= sizeof(tmp)) {
		char *big = malloc((size_t)n + 1);

		if (!big)
			return -1;
		va_start(ap, fmt);
		vsnprintf(big, (size_t)n + 1, fmt, ap);
		va_end(ap);
		if (mtb_addn(b, big, (size_t)n)) {
			free(big);
			return -1;
		}
		free(big);
		return 0;
	}
	return mtb_addn(b, tmp, (size_t)n);
}

/* ---- 小工具 ---- */

static char *mt_read_file(const char *path, size_t max, size_t *outlen)
{
	FILE *fp = fopen(path, "rb");
	char *buf;
	long sz;

	if (!fp)
		return NULL;
	if (fseek(fp, 0, SEEK_END) || (sz = ftell(fp)) < 0 ||
	    fseek(fp, 0, SEEK_SET) || (size_t)sz > max) {
		fclose(fp);
		return NULL;
	}
	buf = malloc((size_t)sz + 1);
	if (!buf) {
		fclose(fp);
		return NULL;
	}
	if (sz > 0 && fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
		free(buf);
		fclose(fp);
		return NULL;
	}
	fclose(fp);
	buf[sz] = '\0';
	if (outlen)
		*outlen = (size_t)sz;
	return buf;
}

/* base_url（可含 /v1）→ 服务根（去 /v1、去尾斜杠、去尾空白） */
static void mt_strip_v1(const char *url, char *out, size_t cap)
{
	size_t n;

	if (!url)
		url = "";
	while (*url == ' ' || *url == '\t')
		url++;
	n = strlen(url);
	while (n > 0 && (url[n - 1] == '/' || url[n - 1] == ' ' ||
			 url[n - 1] == '\t'))
		n--;
	if (n >= 3 && !strcmp(url + n - 3, "/v1"))
		n -= 3;
	while (n > 0 && url[n - 1] == '/')
		n--;
	if (n >= cap)
		n = cap - 1;
	memcpy(out, url, n);
	out[n] = '\0';
}

static int mt_env_ll(const char *key, long long dflt)
{
	const char *v = getenv(key);

	return (v && v[0]) ? atoll(v) : dflt;
}

static int mt_ollama_root(char *out, size_t cap)
{
	const char *env = getenv("OCC_OLLAMA_URL");

	mt_strip_v1((env && env[0]) ? env : "http://127.0.0.1:11434",
		    out, cap);
	return out[0] ? 0 : -1;
}

static int mt_home(char *out, size_t cap)
{
	const char *home = getenv("HOME");

	if (!home || !home[0])
		return -1;
	snprintf(out, cap, "%s", home);
	return 0;
}

static int mt_model_toml_path(char *out, size_t cap)
{
	const char *env = getenv("OCC_MODEL_TOML");
	char home[512];

	if (env && env[0]) {
		snprintf(out, cap, "%s", env);
		return 0;
	}
	if (mt_home(home, sizeof(home)))
		return -1;
	return mt_join(out, cap, home, "/.aikernel/model.toml");
}

static int mt_provider_toml_path(char *out, size_t cap)
{
	const char *env = getenv("OCC_PROVIDER_TOML");
	char home[512];

	if (env && env[0]) {
		snprintf(out, cap, "%s", env);
		return 0;
	}
	if (mt_home(home, sizeof(home)))
		return -1;
	return mt_join(out, cap, home, "/.aikernel/provider.toml");
}

static int mt_bench_path(char *out, size_t cap)
{
	const char *env = getenv("OCC_MODEL_BENCH_PATH");
	char home[512];

	if (env && env[0]) {
		snprintf(out, cap, "%s", env);
		return 0;
	}
	if (mt_home(home, sizeof(home)))
		return -1;
	return mt_join(out, cap, home, "/.aikernel/model-bench.json");
}

/* ---- 模型目录（tools/model-catalog.json 同构 entries[]） ---- */

struct mt_entry {
	char name[96];
	char ref[192];
	int ram_min_gb;
	double disk_gb;
	char notes[240];
};

struct mt_catalog {
	struct mt_entry e[MT_MAX_ENTRIES];
	int n;
	char path[512];
};

static int mt_catalog_path(char *out, size_t cap)
{
	const char *env = getenv("OCC_MODEL_CATALOG");

	if (env && env[0]) {
		snprintf(out, cap, "%s", env);
		return 0;
	}
	if (access(MT_CATALOG_FACTORY, R_OK) == 0) {
		snprintf(out, cap, "%s", MT_CATALOG_FACTORY);
		return 0;
	}
	snprintf(out, cap, "%s", MT_CATALOG_DEV);
	return 0;
}

static int mt_catalog_load(struct mt_catalog *cat, char *err, size_t errlen)
{
	char *txt;
	size_t len = 0;
	aik_json *root;
	const aik_json *entries;
	size_t i, cnt;
	char jerr[96];

	cat->n = 0;
	if (mt_catalog_path(cat->path, sizeof(cat->path))) {
		snprintf(err, errlen, "%s", L_("模型目录路径不可用"));
		return -1;
	}
	txt = mt_read_file(cat->path, MT_MAX_FILE, &len);
	if (!txt) {
		snprintf(err, errlen,
			 L_("模型目录不可读：%s（先确认 aik model catalog 数据存在）"),
			 cat->path);
		return -1;
	}
	root = aik_json_parse(txt, len, jerr, sizeof(jerr));
	free(txt);
	if (!root) {
		snprintf(err, errlen,
			 L_("模型目录 JSON 解析失败：%s（%s）"),
			 cat->path, jerr);
		return -1;
	}
	entries = aik_json_get(root, "entries");
	if (!entries || aik_json_typeof(entries) != AIK_JSON_ARR) {
		aik_json_free(root);
		snprintf(err, errlen,
			 L_("模型目录缺 entries 数组：%s"), cat->path);
		return -1;
	}
	cnt = aik_json_count(entries);
	for (i = 0; i < cnt && cat->n < MT_MAX_ENTRIES; i++) {
		const aik_json *o = aik_json_at(entries, i);
		const char *name, *ref, *notes;
		struct mt_entry *e;

		if (!o || aik_json_typeof(o) != AIK_JSON_OBJ)
			continue;
		name = aik_json_str(aik_json_get(o, "name"));
		ref = aik_json_str(aik_json_get(o, "ollama_ref"));
		if (!name || !name[0] || !ref || !ref[0])
			continue;
		e = &cat->e[cat->n];
		memset(e, 0, sizeof(*e));
		snprintf(e->name, sizeof(e->name), "%s", name);
		snprintf(e->ref, sizeof(e->ref), "%s", ref);
		e->ram_min_gb = (int)aik_json_int(aik_json_get(o,
							       "ram_min_gb"));
		e->disk_gb = aik_json_num(aik_json_get(o, "disk_gb"));
		notes = aik_json_str(aik_json_get(o, "notes"));
		if (notes)
			snprintf(e->notes, sizeof(e->notes), "%s", notes);
		cat->n++;
	}
	aik_json_free(root);
	if (!cat->n) {
		snprintf(err, errlen,
			 L_("模型目录无有效条目：%s"), cat->path);
		return -1;
	}
	return 0;
}

static const struct mt_entry *mt_catalog_find(const struct mt_catalog *cat,
					      const char *name)
{
	int i;

	if (!name || !name[0])
		return NULL;
	for (i = 0; i < cat->n; i++)
		if (!strcmp(cat->e[i].name, name) ||
		    !strcmp(cat->e[i].ref, name))
			return &cat->e[i];
	return NULL;
}

/* ---- 硬件门（RAM/磁盘；env 覆盖用于测试确定性） ---- */

struct mt_hw {
	long long mem_total_kb;
	long long disk_free_mb;
};

static void mt_hw_probe(struct mt_hw *hw)
{
	FILE *fp;
	char line[256];
	struct statvfs vfs;

	memset(hw, 0, sizeof(*hw));
	fp = fopen("/proc/meminfo", "r");
	if (fp) {
		while (fgets(line, sizeof(line), fp))
			if (!strncmp(line, "MemTotal:", 9))
				hw->mem_total_kb = atoll(line + 9);
		fclose(fp);
	}
	if (statvfs("/", &vfs) == 0 && vfs.f_bsize > 0)
		hw->disk_free_mb = (long long)vfs.f_bavail * vfs.f_bsize /
				   (1024 * 1024);
	hw->mem_total_kb = mt_env_ll("AIK_HW_MEM_TOTAL_KB", hw->mem_total_kb);
	hw->disk_free_mb = mt_env_ll("AIK_HW_DISK_FREE_MB", hw->disk_free_mb);
}

static int mt_hw_fits(const struct mt_hw *hw, const struct mt_entry *e,
		      char *err, size_t errlen)
{
	long long total_gb = hw->mem_total_kb > 0 ?
			     hw->mem_total_kb / 1024 / 1024 : 0;

	if (total_gb > 0 && (long long)e->ram_min_gb > total_gb) {
		snprintf(err, errlen,
			 L_("内存不足：%s 需要 %dGB，本机 %lldGB"),
			 e->name, e->ram_min_gb, total_gb);
		return -1;
	}
	if (hw->disk_free_mb > 0 &&
	    (long long)(e->disk_gb * 1024.0) > hw->disk_free_mb) {
		snprintf(err, errlen,
			 L_("磁盘不足：%s 需要约 %gGB，可用 %lldMB"),
			 e->name, e->disk_gb, hw->disk_free_mb);
		return -1;
	}
	return 0;
}

static void mt_alternatives(const struct mt_catalog *cat,
			    const struct mt_hw *hw,
			    const struct mt_entry *cur,
			    char *out, size_t outlen)
{
	size_t used = 0;
	int i;

	out[0] = '\0';
	for (i = 0; i < cat->n && used + 32 < outlen; i++) {
		char dummy[8];

		if (&cat->e[i] == cur)
			continue;
		if (mt_hw_fits(hw, &cat->e[i], dummy, sizeof(dummy)))
			continue;
		used += (size_t)snprintf(out + used, outlen - used, "%s%s",
					 used ? L_("、") : "", cat->e[i].name);
	}
}

/* ---- JSON/HTTP 辅助 ---- */

static char *mt_json_body(aik_json *obj)
{
	char *body = NULL;
	size_t len = 0;

	if (!obj || aik_json_dump(obj, &body, &len)) {
		aik_json_free(obj);
		return NULL;
	}
	aik_json_free(obj);
	return body;
}

/* 小对象构造：k1/v1 必填；k2/v2、k3/v3 传 NULL 跳过（值均为字符串） */
static aik_json *mt_obj_strs(const char *k1, const char *v1,
			     const char *k2, const char *v2,
			     const char *k3, const char *v3)
{
	aik_json *o = aik_json_new_obj();

	if (!o)
		return NULL;
	aik_json_obj_put(o, k1, aik_json_new_str(v1));
	if (k2 && v2)
		aik_json_obj_put(o, k2, aik_json_new_str(v2));
	if (k3 && v3)
		aik_json_obj_put(o, k3, aik_json_new_str(v3));
	return o;
}

static int mt_http_post(const char *root, const char *api, const char *body,
			int timeout_ms, char **resp, int *status,
			char *err, size_t errlen)
{
	char url[768];
	char *em = NULL;
	int rc;

	snprintf(url, sizeof(url), "%s%s", root, api);
	*resp = NULL;
	*status = 0;
	rc = local_http_post(url, "", body, timeout_ms, resp, &em, status);
	if (rc != AI_OK) {
		snprintf(err, errlen, "%s",
			 em && em[0] ? em : L_("网络请求失败"));
		free(em);
		return -1;
	}
	free(em);
	return 0;
}

struct mt_pull_ctx {
	char line[1024];
	size_t fill;
	char error[256];
};

static void mt_pull_line(struct mt_pull_ctx *pc, const char *line)
{
	aik_json *root;
	char jerr[64];
	const char *v;

	if (!line || !line[0])
		return;
	root = aik_json_parse(line, strlen(line), jerr, sizeof(jerr));
	if (!root)
		return;
	v = aik_json_str(aik_json_get(root, "error"));
	if (v && v[0])
		snprintf(pc->error, sizeof(pc->error), "%s", v);
	aik_json_free(root);
}

static void mt_pull_cb(void *ud, const char *data, size_t len)
{
	struct mt_pull_ctx *pc = ud;
	size_t i;

	for (i = 0; i < len; i++) {
		if (data[i] == '\n') {
			pc->line[pc->fill] = '\0';
			mt_pull_line(pc, pc->line);
			pc->fill = 0;
		} else if (pc->fill + 1 < sizeof(pc->line)) {
			pc->line[pc->fill++] = data[i];
		}
	}
}

static int mt_pull(const char *root, const char *ref, char *err,
		   size_t errlen)
{
	char url[768];
	char *body = NULL;
	char *resp = NULL;
	char *em = NULL;
	struct mt_pull_ctx pc;
	int status = 0;
	int rc;

	memset(&pc, 0, sizeof(pc));
	body = mt_json_body(mt_obj_strs("name", ref, NULL, NULL, NULL, NULL));
	if (!body) {
		snprintf(err, errlen, "%s", L_("请求体构造失败（内存不足）"));
		return -1;
	}
	/* stream=true：pull 必须流式（多 GB 进度/错误行） */
	{
		aik_json *o = aik_json_new_obj();

		if (o) {
			aik_json_obj_put(o, "name", aik_json_new_str(ref));
			aik_json_obj_put(o, "stream", aik_json_new_bool(1));
			free(body);
			body = mt_json_body(o);
		}
	}
	if (!body) {
		snprintf(err, errlen, "%s", L_("请求体构造失败（内存不足）"));
		return -1;
	}
	snprintf(url, sizeof(url), "%s/api/pull", root);
	rc = local_http_post_stream(url, "", body, MT_PULL_TIMEOUT_MS,
				    mt_pull_cb, &pc, &resp, &em, &status);
	if (pc.fill) {
		pc.line[pc.fill] = '\0';
		mt_pull_line(&pc, pc.line);
	}
	free(body);
	if (rc != AI_OK || status != 200 || pc.error[0]) {
		snprintf(err, errlen, L_("pull %s 失败：%s（status=%d）"),
			 ref,
			 pc.error[0] ? pc.error :
			 (em && em[0] ? em : L_("网络错误")),
			 status);
		free(resp);
		free(em);
		return -1;
	}
	free(resp);
	free(em);
	return 0;
}

static int mt_show(const char *root, const char *ref, char *err,
		   size_t errlen)
{
	char *body = NULL;
	char *resp = NULL;
	int status = 0;
	int rc;

	body = mt_json_body(mt_obj_strs("model", ref, NULL, NULL, NULL, NULL));
	if (!body) {
		snprintf(err, errlen, "%s", L_("请求体构造失败（内存不足）"));
		return -1;
	}
	rc = mt_http_post(root, "/api/show", body, MT_SHOW_TIMEOUT_MS,
			  &resp, &status, err, errlen);
	free(body);
	if (rc != 0) {
		char tmp[512];

		snprintf(tmp, sizeof(tmp), "%s", err);
		snprintf(err, errlen, L_("验证 /api/show 失败：%s"), tmp);
		free(resp);
		return -1;
	}
	if (status != 200 || !resp || !resp[0]) {
		snprintf(err, errlen,
			 L_("验证 /api/show 失败：HTTP %d，响应为空"), status);
		free(resp);
		return -1;
	}
	free(resp);
	return 0;
}

static int mt_ping(const char *root, const char *ref, char *err,
		   size_t errlen)
{
	char *body = NULL;
	char *resp = NULL;
	int status = 0;
	int rc;
	aik_json *rootj;
	const char *v;
	char jerr[64];
	aik_json *o;

	o = aik_json_new_obj();
	if (!o) {
		snprintf(err, errlen, "%s", L_("请求体构造失败（内存不足）"));
		return -1;
	}
	aik_json_obj_put(o, "model", aik_json_new_str(ref));
	aik_json_obj_put(o, "prompt",
			 aik_json_new_str("Reply with the single word: OK"));
	aik_json_obj_put(o, "stream", aik_json_new_bool(0));
	body = mt_json_body(o);
	if (!body) {
		snprintf(err, errlen, "%s", L_("请求体构造失败（内存不足）"));
		return -1;
	}
	rc = mt_http_post(root, "/api/generate", body, MT_PING_TIMEOUT_MS,
			  &resp, &status, err, errlen);
	free(body);
	if (rc != 0) {
		char tmp[512];

		snprintf(tmp, sizeof(tmp), "%s", err);
		snprintf(err, errlen, L_("验证推理 ping 失败：%s"), tmp);
		free(resp);
		return -1;
	}
	if (status != 200 || !resp || !resp[0]) {
		snprintf(err, errlen,
			 L_("验证推理 ping 失败：HTTP %d，响应为空"), status);
		free(resp);
		return -1;
	}
	rootj = aik_json_parse(resp, strlen(resp), jerr, sizeof(jerr));
	v = rootj ? aik_json_str(aik_json_get(rootj, "response")) : NULL;
	if (!v || !v[0]) {
		aik_json_free(rootj);
		free(resp);
		snprintf(err, errlen, "%s",
			 L_("验证推理 ping 失败：响应缺 response 字段"));
		return -1;
	}
	aik_json_free(rootj);
	free(resp);
	return 0;
}

static int mt_delete(const char *root, const char *ref)
{
	char url[768];
	char *body = NULL;
	char *resp = NULL;
	char *em = NULL;
	int status = 0;
	int rc;

	body = mt_json_body(mt_obj_strs("model", ref, "name", ref,
					NULL, NULL));
	if (!body)
		return -1;
	snprintf(url, sizeof(url), "%s/api/delete", root);
	rc = local_http_request("DELETE", url, "", body,
				MT_DELETE_TIMEOUT_MS, &resp, &em, &status);
	free(body);
	free(resp);
	free(em);
	return (rc == AI_OK && status >= 200 && status < 300) ? 0 : -1;
}

/* 1=已安装；0=不在；-1=查询失败（服务不可达） */
static int mt_installed(const char *root, const char *ref)
{
	char url[768];
	char *resp = NULL;
	char *em = NULL;
	int status = 0;
	int rc;
	aik_json *rootj;
	const aik_json *models;
	size_t i, cnt;
	int found = 0;
	char jerr[64];

	snprintf(url, sizeof(url), "%s/api/tags", root);
	rc = local_http_get(url, 10000, &resp, &em, &status);
	free(em);
	if (rc != AI_OK || status != 200 || !resp) {
		free(resp);
		return -1;
	}
	rootj = aik_json_parse(resp, strlen(resp), jerr, sizeof(jerr));
	free(resp);
	if (!rootj)
		return -1;
	models = aik_json_get(rootj, "models");
	if (models && aik_json_typeof(models) == AIK_JSON_ARR) {
		cnt = aik_json_count(models);
		for (i = 0; i < cnt && !found; i++) {
			const aik_json *o = aik_json_at(models, i);
			const char *name = o ? aik_json_str(aik_json_get(o,
								 "name")) : NULL;
			const char *model = o ? aik_json_str(aik_json_get(o,
								  "model")) : NULL;

			if ((name && name[0] &&
			     (strcmp(name, ref) == 0 ||
			      strncmp(name, ref, strlen(ref)) == 0)) ||
			    (model && model[0] &&
			     (strcmp(model, ref) == 0 ||
			      strncmp(model, ref, strlen(ref)) == 0)))
				found = 1;
		}
	}
	aik_json_free(rootj);
	return found;
}

/* ---- 槽位/配置辅助 ---- */

static int mt_load_cfg(const char *model_toml, const char *provider_toml,
		       occ_provider_config *cfg)
{
	occ_provider_config_init(cfg);
	if (getenv("OCC_MODEL_TOML") && getenv("OCC_MODEL_TOML")[0])
		return occ_provider_load_all(cfg, model_toml, provider_toml);
	return occ_provider_load_user_system(cfg, NULL, model_toml,
					     OCC_MODELS_D_DIR, provider_toml);
}

static void mt_slot_id(const char *name, char *out, size_t cap)
{
	const unsigned char *p = (const unsigned char *)name;
	size_t n;
	int dash = 0;

	snprintf(out, cap, "local-");
	n = strlen(out);
	for (; *p && n + 1 < cap; p++) {
		unsigned char c = *p;

		if (c >= 'A' && c <= 'Z')
			c = (unsigned char)(c - 'A' + 'a');
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
			out[n++] = (char)c;
			dash = 0;
		} else if (!dash && n > 6) {
			out[n++] = '-';
			dash = 1;
		}
	}
	while (n > 6 && out[n - 1] == '-')
		n--;
	out[n] = '\0';
}

/* 在 cfg 中找模型槽位（model_name/ref 或槽位 id 命中） */
static const occ_model_slot *mt_find_slot(const occ_provider_config *cfg,
					  const char *name, const char *ref)
{
	size_t i;

	for (i = 0; i < cfg->nslots; i++) {
		const occ_model_slot *s = &cfg->slots[i];

		if ((ref && ref[0] && !strcmp(s->model, ref)) ||
		    (name && name[0] && (!strcmp(s->model, name) ||
					 !strcmp(s->id, name))))
			return s;
	}
	return NULL;
}

/*
 * 找一个可作为默认兜底的槽位（云端优先）：必须可 resolve，且 id 满足
 * occ_provider_toml_stage_active 的字符集约束（小写字母/下划线——该
 * provider writer 的既有契约）。返回 0 并写 id。
 */
static int mt_pick_fallback(const occ_provider_config *cfg,
			    const char *skip_id, char *id_out,
			    size_t id_cap)
{
	int pass;

	for (pass = 0; pass < 2; pass++) {
		size_t i;

		for (i = 0; i < cfg->nslots; i++) {
			const occ_model_slot *s = &cfg->slots[i];
			occ_provider p;
			int is_cloud;

			if (!strcmp(s->id, skip_id))
				continue;
			if (strspn(s->id, "abcdefghijklmnopqrstuvwxyz_") !=
			    strlen(s->id))
				continue;
			if (occ_provider_resolve(cfg, s->id, &p))
				continue;
			is_cloud = p.proto == OCC_PROTO_OPENAI_COMPAT;
			occ_provider_free(&p);
			if (pass == 0 && !is_cloud)
				continue;
			snprintf(id_out, id_cap, "%s", s->id);
			return 0;
		}
	}
	return -1;
}

/* 把 [default].model 切到 id（provider writer：加锁 + stage_active） */
static int mt_switch_default(const char *model_toml,
			     const occ_provider_config *cfg,
			     const char *id, char *err, size_t errlen)
{
	const occ_model_slot *s = NULL;
	occ_provider p;
	occ_model_slot fs;
	int lock;
	int rc = -1;
	size_t i;

	for (i = 0; i < cfg->nslots; i++)
		if (!strcmp(cfg->slots[i].id, id)) {
			s = &cfg->slots[i];
			break;
		}
	if (!s) {
		snprintf(err, errlen, L_("兜底槽位 %s 不存在"), id);
		return -1;
	}
	if (occ_provider_resolve(cfg, id, &p)) {
		snprintf(err, errlen, L_("兜底槽位 %s 无法解析"), id);
		return -1;
	}
	memset(&fs, 0, sizeof(fs));
	snprintf(fs.id, sizeof(fs.id), "%s", s->id);
	snprintf(fs.provider_type, sizeof(fs.provider_type), "%s",
		 occ_protocol_name(p.proto));
	snprintf(fs.base_url, sizeof(fs.base_url), "%s", p.base_url);
	snprintf(fs.model, sizeof(fs.model), "%s", p.model);
	snprintf(fs.direct_base_url, sizeof(fs.direct_base_url), "%s",
		 p.direct_base_url);
	fs.proto = p.proto;
	fs.api_key = p.api_key;		/* 归 occ_provider_free 释放 */
	lock = occ_provider_toml_lock(model_toml);
	if (lock < 0) {
		snprintf(err, errlen,
			 L_("model.toml 写锁获取失败（并发写或权限）：%s"),
			 model_toml);
		occ_provider_free(&p);
		return -1;
	}
	rc = occ_provider_toml_stage_active(model_toml, &fs);
	close(lock);
	if (rc != 0)
		snprintf(err, errlen,
			 L_("切换默认槽位到 %s 失败（provider writer）"), id);
	occ_provider_free(&p);
	return rc;
}

/* 注销槽位：provider writer 写墓碑段（provider_type 无法识别 → 重载
 * 时该 [models.<id>] 段被跳过，不再出现在 /models 或可解析面）。 */
static int mt_poison_slot(const char *model_toml, const char *id,
			  char *err, size_t errlen)
{
	occ_model_slot dead;

	memset(&dead, 0, sizeof(dead));
	snprintf(dead.id, sizeof(dead.id), "%s", id);
	dead.proto = (occ_protocol)-1;
	if (occ_provider_toml_add_slot(model_toml, &dead)) {
		snprintf(err, errlen,
			 L_("注销槽位 %s 失败（provider writer）"), id);
		return -1;
	}
	return 0;
}

/* ---- 基准 ---- */

struct mt_bench {
	char model[192];
	int rounds;
	long long p50_ms;
	long long p95_ms;
	long long tokens;
	double tok_per_s;
	long long samples[MT_BENCH_ROUNDS_MAX];
	int nsamples;
	char path[512];
};

static int mt_cmp_ll(const void *a, const void *b)
{
	long long x = *(const long long *)a;
	long long y = *(const long long *)b;

	return x < y ? -1 : x > y ? 1 : 0;
}

static void mt_mkdir_parent(const char *path)
{
	char dir[512];
	char *slash;

	snprintf(dir, sizeof(dir), "%s", path);
	slash = strrchr(dir, '/');
	if (!slash)
		return;
	*slash = '\0';
	if (dir[0] && mkdir(dir, 0700) && errno != EEXIST)
		return;	/* 写文件时再诚实报错 */
}

static int mt_bench_write(const struct mt_bench *b, char *err, size_t errlen)
{
	aik_json *o, *arr;
	char *text = NULL;
	size_t len = 0;
	int fd;
	size_t off = 0;

	o = aik_json_new_obj();
	arr = aik_json_new_arr();
	if (!o || !arr) {
		aik_json_free(o);
		aik_json_free(arr);
		snprintf(err, errlen, "%s", L_("内存不足"));
		return -1;
	}
	aik_json_obj_put(o, "model", aik_json_new_str(b->model));
	aik_json_obj_put(o, "rounds", aik_json_new_int(b->rounds));
	aik_json_obj_put(o, "p50_ms", aik_json_new_int(b->p50_ms));
	aik_json_obj_put(o, "p95_ms", aik_json_new_int(b->p95_ms));
	aik_json_obj_put(o, "tokens", aik_json_new_int(b->tokens));
	aik_json_obj_put(o, "tok_per_s", aik_json_new_num(b->tok_per_s));
	{
		int i;

		for (i = 0; i < b->nsamples; i++) {
			if (aik_json_arr_push(arr,
					      aik_json_new_int(b->samples[i]))) {
				aik_json_free(o);
				snprintf(err, errlen, "%s",
					 L_("内存不足（samples）"));
				return -1;
			}
		}
	}
	aik_json_obj_put(o, "samples_ms", arr);
	if (aik_json_dump(o, &text, &len)) {
		aik_json_free(o);
		snprintf(err, errlen, "%s", L_("基准 JSON 序列化失败"));
		return -1;
	}
	aik_json_free(o);
	mt_mkdir_parent(b->path);
	fd = open(b->path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if (fd < 0) {
		snprintf(err, errlen, L_("无法写入基准文件 %s：%s"), b->path,
			 strerror(errno));
		free(text);
		return -1;
	}
	(void)fchmod(fd, 0600);
	while (off < len) {
		ssize_t n = write(fd, text + off, len - off);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			snprintf(err, errlen,
				 L_("写入基准文件失败 %s：%s"), b->path,
				 strerror(errno));
			close(fd);
			free(text);
			return -1;
		}
		off += (size_t)n;
	}
	if (fsync(fd)) {
		snprintf(err, errlen, L_("基准文件 fsync 失败 %s：%s"),
			 b->path, strerror(errno));
		close(fd);
		free(text);
		return -1;
	}
	if (close(fd)) {
		snprintf(err, errlen, L_("基准文件关闭失败 %s：%s"),
			 b->path, strerror(errno));
		free(text);
		return -1;
	}
	free(text);
	return 0;
}

static int mt_bench_run(const char *root, const char *model, int rounds,
			struct mt_bench *b, char *err, size_t errlen)
{
	static const char *const prompts[MT_BENCH_ROUNDS_DEF] = {
		"用一句话说明 /proc/meminfo 的作用。",
		"列出查看磁盘空间的两个常用命令。",
		"把这句话翻译成英文：系统运行正常。",
	};
	int i;
	long long tokens = 0, gen_ns = 0;

	memset(b, 0, sizeof(*b));
	snprintf(b->model, sizeof(b->model), "%s", model);
	if (rounds <= 0)
		rounds = MT_BENCH_ROUNDS_DEF;
	if (rounds > MT_BENCH_ROUNDS_MAX)
		rounds = MT_BENCH_ROUNDS_MAX;
	if (mt_bench_path(b->path, sizeof(b->path))) {
		snprintf(err, errlen, "%s",
			 L_("无法定位基准结果路径（HOME 缺失）"));
		return -1;
	}
	for (i = 0; i < rounds; i++) {
		aik_json *o;
		char *body;
		char *resp = NULL;
		int status = 0;
		int rc;
		long long t0, dt;
		aik_json *rj;

		o = aik_json_new_obj();
		if (!o) {
			snprintf(err, errlen, "%s", L_("内存不足"));
			return -1;
		}
		aik_json_obj_put(o, "model", aik_json_new_str(model));
		aik_json_obj_put(o, "prompt",
				 aik_json_new_str(prompts[i %
						MT_BENCH_ROUNDS_DEF]));
		aik_json_obj_put(o, "stream", aik_json_new_bool(0));
		body = mt_json_body(o);
		if (!body) {
			snprintf(err, errlen, "%s", L_("内存不足"));
			return -1;
		}
		t0 = occ_monotonic_ms();
		rc = mt_http_post(root, "/api/generate", body,
				  MT_BENCH_TIMEOUT_MS, &resp, &status,
				  err, errlen);
		dt = occ_monotonic_ms() - t0;
		free(body);
		if (rc != 0 || status != 200 || !resp || !resp[0]) {
			char tmp[256];

			snprintf(tmp, sizeof(tmp), "%s",
				 err[0] ? err : L_("响应为空"));
			snprintf(err, errlen,
				 L_("benchmark 第 %d 轮失败（status=%d）：%s"),
				 i + 1, status, tmp);
			free(resp);
			return -1;
		}
		rj = aik_json_parse(resp, strlen(resp), NULL, 0);
		free(resp);
		if (!rj) {
			snprintf(err, errlen,
				 L_("benchmark 第 %d 轮响应不是合法 JSON"),
				 i + 1);
			return -1;
		}
		tokens += aik_json_int(aik_json_get(rj, "eval_count"));
		gen_ns += aik_json_int(aik_json_get(rj, "eval_duration"));
		aik_json_free(rj);
		b->samples[b->nsamples++] = dt;
	}
	qsort(b->samples, (size_t)b->nsamples, sizeof(b->samples[0]),
	      mt_cmp_ll);
	b->rounds = b->nsamples;
	b->p50_ms = b->samples[b->nsamples / 2];
	b->p95_ms = b->samples[b->nsamples - 1];
	b->tokens = tokens;
	b->tok_per_s = gen_ns > 0 ?
		       (double)tokens / ((double)gen_ns / 1e9) : 0.0;
	return mt_bench_write(b, err, errlen);
}

/* ---- 工具执行 ---- */

static int mt_fail(char **out, const char *fmt, ...)
{
	char tmp[2048];
	va_list ap;
	char *p;

	va_start(ap, fmt);
	vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	p = malloc(strlen(tmp) + 32);
	if (p)
		sprintf(p, "ERROR: %s", tmp);
	*out = p;
	return -1;
}

static const char *mt_arg_str(const aik_json *root, const char *key)
{
	return root ? aik_json_str(aik_json_get(root, key)) : NULL;
}

static int mt_arg_bool(const aik_json *root, const char *key)
{
	const aik_json *v = root ? aik_json_get(root, key) : NULL;

	if (!v)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_BOOL)
		return aik_json_bool(v);
	if (aik_json_typeof(v) == AIK_JSON_STR)
		return !strcasecmp(aik_json_str(v), "true") ||
		       !strcmp(aik_json_str(v), "1");
	return aik_json_int(v) != 0;
}

static long long mt_arg_int(const aik_json *root, const char *key,
			    long long dflt)
{
	const aik_json *v = root ? aik_json_get(root, key) : NULL;

	if (!v)
		return dflt;
	if (aik_json_typeof(v) == AIK_JSON_STR)
		return atoll(aik_json_str(v));
	return aik_json_int(v);
}

static int mt_install(const aik_json *args, char **out)
{
	const char *name = mt_arg_str(args, "name");
	struct mt_catalog cat;
	struct mt_hw hw;
	const struct mt_entry *e;
	char err[512];
	char root[400];
	char model_toml[512];
	char provider_toml[512];
	char slot_id[OCC_TOML_ID_MAX];
	occ_model_slot slot;
	occ_provider_config cfg;
	occ_provider p;
	char alts[256];
	int tags_ok, was_installed;
	int bench;
	struct mt_buf ob = { 0 };

	if (!name || !name[0])
		return mt_fail(out, L_("install FAILED：缺少模型名（目录名称或 ollama_ref）"));
	if (mt_catalog_load(&cat, err, sizeof(err)))
		return mt_fail(out, L_("install FAILED：%s"), err);
	e = mt_catalog_find(&cat, name);
	if (!e)
		return mt_fail(out,
			       L_("install FAILED：模型 '%s' 不在目录 %s（先 aik model catalog 核对名称）"),
			       name, cat.path);
	mt_hw_probe(&hw);
	if (mt_hw_fits(&hw, e, err, sizeof(err)))
		return mt_fail(out, L_("install FAILED：%s"), err);
	if (mt_model_toml_path(model_toml, sizeof(model_toml)) ||
	    mt_provider_toml_path(provider_toml, sizeof(provider_toml)))
		return mt_fail(out, L_("install FAILED：HOME/OCC_MODEL_TOML 缺失"));
	if (mt_ollama_root(root, sizeof(root)))
		return mt_fail(out, L_("install FAILED：ollama 服务地址无效（OCC_OLLAMA_URL）"));
	if (strlen(e->ref) >= OCC_PROVIDER_MODEL_MAX ||
	    strlen(root) + 4 > OCC_PROVIDER_URL_MAX)
		return mt_fail(out,
			       L_("install FAILED：目录条目 %s 的 ref/服务地址超出 OCC 槽位字段上限"),
			       e->name);

	was_installed = mt_installed(root, e->ref);
	tags_ok = was_installed >= 0;
	if (was_installed < 0)
		was_installed = 0;

	if (mt_pull(root, e->ref, err, sizeof(err))) {
		mt_alternatives(&cat, &hw, e, alts, sizeof(alts));
		if (!was_installed)
			(void)mt_delete(root, e->ref);
		return mt_fail(out,
			       L_("install FAILED：%s；%s；NOT installed%s%s"),
			       err, was_installed ?
			       L_("既有模型未动（非本次下载）") :
			       L_("partial cleaned"),
			       alts[0] ? L_("；本机可装的替代：") : "",
			       alts);
	}
	if (mt_show(root, e->ref, err, sizeof(err)) ||
	    mt_ping(root, e->ref, err, sizeof(err))) {
		char tmp[512];

		snprintf(tmp, sizeof(tmp), "%s", err);
		mt_alternatives(&cat, &hw, e, alts, sizeof(alts));
		if (!was_installed)
			(void)mt_delete(root, e->ref);
		return mt_fail(out,
			       L_("install FAILED：装后验证失败：%s；%s%s%s"),
			       tmp, was_installed ?
			       L_("既有模型未动（非本次下载）") :
			       L_("partial cleaned"),
			       alts[0] ? L_("；替代：") : "", alts);
	}

	/* 幂等：同模型已有槽位时沿用其 id（避免重复槽位） */
	slot_id[0] = '\0';
	if (!mt_load_cfg(model_toml, provider_toml, &cfg)) {
		size_t si;
		size_t rlen = strlen(root);

		for (si = 0; si < cfg.nslots; si++) {
			const occ_model_slot *s = &cfg.slots[si];

			if (!strcmp(s->model, e->ref) &&
			    !strncmp(s->base_url, root, rlen) &&
			    (s->base_url[rlen] == '\0' ||
			     s->base_url[rlen] == '/')) {
				snprintf(slot_id, sizeof(slot_id), "%s",
					 s->id);
				break;
			}
		}
		occ_provider_config_free(&cfg);
	}
	if (!slot_id[0])
		mt_slot_id(e->name, slot_id, sizeof(slot_id));
	memset(&slot, 0, sizeof(slot));
	snprintf(slot.id, sizeof(slot.id), "%s", slot_id);
	snprintf(slot.provider_type, sizeof(slot.provider_type), "%s",
		 "openai_compatible");
	memcpy(slot.base_url, root, strlen(root));
	memcpy(slot.base_url + strlen(root), "/v1", 3);
	memcpy(slot.model, e->ref, strlen(e->ref) + 1);
	slot.proto = OCC_PROTO_OPENAI_COMPAT;
	slot.api_key = NULL;		/* 本地 ollama 无需 key */
	if (occ_provider_toml_add_slot(model_toml, &slot)) {
		char tmp[512];

		snprintf(tmp, sizeof(tmp), "%s", model_toml);
		if (tags_ok && !was_installed)
			(void)mt_delete(root, e->ref);
		return mt_fail(out,
			       L_("install FAILED：模型已下载/验证但槽位持久化失败（%s）；%s"),
			       tmp, (tags_ok && !was_installed) ?
			       L_("新拉取的模型已清理") :
			       L_("模型文件保留在 ollama，OCC 未注册"));
	}
	/* 写后自检：OCC 必须能解析出该槽位（否则 install 等于装了个
	 * OCC 看不见的东西——按失败报，不粉饰）。 */
	if (mt_load_cfg(model_toml, provider_toml, &cfg) ||
	    occ_provider_resolve(&cfg, slot_id, &p)) {
		occ_provider_config_free(&cfg);
		return mt_fail(out,
			       L_("install FAILED：槽位写入后 OCC 无法解析 [models.%s]（model.toml 可能损坏）"),
			       slot_id);
	}
	occ_provider_free(&p);
	occ_provider_config_free(&cfg);

	mtb_addf(&ob,
		 L_("installed %s; slot=%s; base_url=%s/v1; verified (manifest + inference ping OK)"),
		 e->ref, slot_id, root);

	bench = mt_arg_bool(args, "bench");
	if (bench) {
		struct mt_bench b;

		if (mt_bench_run(root, e->ref, 3, &b, err, sizeof(err)))
			mtb_addf(&ob, L_("\nbenchmark FAILED：%s"), err);
		else
			mtb_addf(&ob,
				 L_("\nbenchmark：rounds=%d p50=%lldms p95=%lldms tokens=%lld tok/s=%.2f；%s (0600)"),
				 b.rounds, b.p50_ms, b.p95_ms, b.tokens,
				 b.tok_per_s, b.path);
	}
	*out = ob.s ? ob.s : strdup("installed");
	return 0;
}

static int mt_remove(const aik_json *args, char **out)
{
	const char *name = mt_arg_str(args, "name");
	int confirm_active = mt_arg_bool(args, "confirm_active");
	struct mt_catalog cat;
	const struct mt_entry *e;
	char err[512];
	char root[400];
	char model_toml[512];
	char provider_toml[512];
	occ_provider_config cfg;
	const occ_model_slot *slot;
	const char *fb_id;
	char fallback[OCC_TOML_ID_MAX];
	int active = 0;
	int tags;
	struct mt_buf ob = { 0 };

	if (!name || !name[0])
		return mt_fail(out, L_("remove FAILED：缺少模型名"));
	if (mt_catalog_load(&cat, err, sizeof(err)))
		return mt_fail(out, L_("remove FAILED：%s"), err);
	e = mt_catalog_find(&cat, name);
	if (!e)
		return mt_fail(out,
			       L_("remove FAILED：模型 '%s' 不在目录 %s"),
			       name, cat.path);
	if (mt_model_toml_path(model_toml, sizeof(model_toml)) ||
	    mt_provider_toml_path(provider_toml, sizeof(provider_toml)))
		return mt_fail(out, L_("remove FAILED：HOME/OCC_MODEL_TOML 缺失"));
	if (mt_ollama_root(root, sizeof(root)))
		return mt_fail(out, L_("remove FAILED：ollama 服务地址无效（OCC_OLLAMA_URL）"));
	if (mt_load_cfg(model_toml, provider_toml, &cfg))
		return mt_fail(out, L_("remove FAILED：model.toml 不可读"));

	slot = mt_find_slot(&cfg, name, e->ref);
	if (slot) {
		fb_id = occ_provider_default_slot(&cfg);
		active = !strcmp(cfg.selector, slot->id) ||
			 (!cfg.selector[0] && fb_id &&
			  !strcmp(fb_id, slot->id));
	}
	fallback[0] = '\0';
	if (active) {
		if (!confirm_active) {
			char sid[OCC_TOML_ID_MAX];

			snprintf(sid, sizeof(sid), "%s", slot->id);
			occ_provider_config_free(&cfg);
			return mt_fail(out,
				       L_("remove FAILED：%s 是当前活动模型 [models.%s]——二次确认：W2 确认后再带 confirm_active=true 重试"),
				       e->ref, sid);
		}
		if (mt_pick_fallback(&cfg, slot->id, fallback,
				     sizeof(fallback))) {
			occ_provider_config_free(&cfg);
			return mt_fail(out,
				       L_("remove FAILED：活动模型 %s 没有可用的兜底槽位（需要可解析的云端槽位；不会留下悬空 default）"),
				       e->ref);
		}
	}
	occ_provider_config_free(&cfg);

	if (mt_delete(root, e->ref)) {
		tags = mt_installed(root, e->ref);
		if (tags == 1)
			return mt_fail(out,
				       L_("remove FAILED：ollama delete 失败（%s）"),
				       e->ref);
		if (tags < 0)
			return mt_fail(out,
				       L_("remove FAILED：ollama 不可达，无法确认 %s 是否已删除"),
				       e->ref);
		/* tags == 0：本来就不在，幂等成功 */
	}

	if (mt_load_cfg(model_toml, provider_toml, &cfg)) {
		return mt_fail(out,
			       L_("remove FAILED：模型已删除，但 model.toml 重读失败"));
	}
	slot = mt_find_slot(&cfg, name, e->ref);
	if (slot) {
		char sid[OCC_TOML_ID_MAX];

		snprintf(sid, sizeof(sid), "%s", slot->id);
		if (fallback[0]) {
			if (mt_switch_default(model_toml, &cfg, fallback,
					      err, sizeof(err))) {
				occ_provider_config_free(&cfg);
				return mt_fail(out,
					       L_("remove FAILED：模型已删除，但默认槽位切换失败：%s"),
					       err);
			}
		}
		if (mt_poison_slot(model_toml, sid, err, sizeof(err))) {
			occ_provider_config_free(&cfg);
			return mt_fail(out,
				       L_("remove FAILED：模型已删除，但 %s"),
				       err);
		}
		mtb_addf(&ob, L_("removed %s; slot=%s deregistered"),
			 e->ref, sid);
		if (fallback[0])
			mtb_addf(&ob, L_("; default -> %s"), fallback);
		occ_provider_config_free(&cfg);
	} else {
		occ_provider_config_free(&cfg);
		mtb_addf(&ob, L_("removed %s (not installed / no OCC slot; idempotent)"),
			 e->ref);
	}
	*out = ob.s ? ob.s : strdup("removed");
	return 0;
}

static int mt_benchmark(const aik_json *args, char **out)
{
	const char *name = mt_arg_str(args, "name");
	long long rounds = mt_arg_int(args, "rounds", MT_BENCH_ROUNDS_DEF);
	char root[400];
	char model[192];
	char err[512];
	char model_toml[512];
	char provider_toml[512];
	struct mt_bench b;
	occ_provider_config cfg;
	int have_model = 0;

	mt_strip_v1(getenv("OCC_OLLAMA_URL") && getenv("OCC_OLLAMA_URL")[0] ?
		    getenv("OCC_OLLAMA_URL") : "http://127.0.0.1:11434",
		    root, sizeof(root));
	if (!root[0])
		return mt_fail(out, L_("benchmark FAILED：ollama 服务地址无效"));
	if (name && name[0]) {
		struct mt_catalog cat;

		if (!mt_catalog_load(&cat, err, sizeof(err))) {
			const struct mt_entry *e = mt_catalog_find(&cat, name);

			snprintf(model, sizeof(model), "%s",
				 e ? e->ref : name);
		} else {
			snprintf(model, sizeof(model), "%s", name);
		}
		have_model = 1;
	} else {
		/* 缺省=最近安装的本地槽位（base_url 指向 ollama 服务根） */
		if (mt_model_toml_path(model_toml, sizeof(model_toml)) ||
		    mt_provider_toml_path(provider_toml, sizeof(provider_toml)))
			return mt_fail(out, L_("benchmark FAILED：HOME/OCC_MODEL_TOML 缺失"));
		if (mt_load_cfg(model_toml, provider_toml, &cfg) == 0) {
			size_t i;
			size_t rlen = strlen(root);

			for (i = 0; i < cfg.nslots; i++) {
				const occ_model_slot *s = &cfg.slots[i];

				if (!s->model[0] || !s->base_url[0])
					continue;
				if (!strncmp(s->base_url, root, rlen) &&
				    (s->base_url[rlen] == '\0' ||
				     s->base_url[rlen] == '/')) {
					snprintf(model, sizeof(model), "%s",
						 s->model);
					have_model = 1;
					break;
				}
			}
			occ_provider_config_free(&cfg);
		}
		if (!have_model)
			return mt_fail(out,
				       L_("benchmark FAILED：未指定模型且没有本地槽位（先 model install，或带 name）"));
	}

	if (mt_bench_run(root, model, (int)rounds, &b, err, sizeof(err)))
		return mt_fail(out, L_("benchmark FAILED：%s"), err);
	*out = NULL;
	{
		struct mt_buf ob = { 0 };

		mtb_addf(&ob,
			 L_("benchmark %s: rounds=%d p50=%lldms p95=%lldms tokens=%lld tok/s=%.2f; wrote %s (0600)"),
			 b.model, b.rounds, b.p50_ms, b.p95_ms, b.tokens,
			 b.tok_per_s, b.path);
		*out = ob.s ? ob.s : strdup("benchmark ok");
	}
	return 0;
}

int occ_model_tool_exec(const occ_tool_ctx *ctx, const char *name,
			const char *args_json, char **out_text)
{
	aik_json *root = NULL;
	char jerr[64];
	int rc;

	(void)ctx;
	if (out_text)
		*out_text = NULL;
	if (!name || !out_text)
		return -1;
	if (args_json && args_json[0])
		root = aik_json_parse(args_json, strlen(args_json), jerr,
				      sizeof(jerr));
	if (!strcmp(name, OCC_T_MODEL_INSTALL))
		rc = mt_install(root, out_text);
	else if (!strcmp(name, OCC_T_MODEL_BENCHMARK))
		rc = mt_benchmark(root, out_text);
	else if (!strcmp(name, OCC_T_MODEL_REMOVE))
		rc = mt_remove(root, out_text);
	else
		rc = mt_fail(out_text, L_("未知 model 工具「%s」"), name);
	if (!strcmp(name, OCC_T_MODEL_BENCHMARK) && ai_policy_audit_ex) {
		/* W1 免确认但审计：只记 name/rounds/结果（提示正文/URL/key
		 * 不入审计）。 */
		const char *bn = mt_arg_str(root, "name");
		long long br = mt_arg_int(root, "rounds", MT_BENCH_ROUNDS_DEF);
		enum ai_policy_mode mode = ai_policy_mode_for_uid ?
					   ai_policy_mode_for_uid(getuid()) :
					   AI_POLICY_MODE_RESTRICTED;
		char digest[160];

		snprintf(digest, sizeof(digest), "name=%.80s rounds=%lld",
			 bn && bn[0] ? bn : "-", br);
		(void)ai_policy_audit_ex(getuid(), mode, name, digest,
					 rc ? "FAILED" : "OK", NULL, NULL,
					 "w1");
	}
	aik_json_free(root);
	return rc;
}
