/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_catalog.c - occ 目录快照解析/查询单测（T9a2 + 快照格式 /2）
 *
 * 用例：正常解析（字段逐断言）/ 坏 JSON / 缺字段容错 / 无 id 跳过 /
 * 空目录 / find（id+别名+厂商）/ by_provider / search 子串；
 * /2 能力键（reasoning/input/api/recommended_api/compat/limit）、
 * 缺键容错、occ_catalog_query_json 逐字节合同（与桌面
 * chat_process_model_json 同一形状）、effort 写法小表、aik_json
 * 深度上限（512 层守卫两侧）。
 * 真数据冒烟：设 OCC_SNAPSHOT=<真快照路径> 时加载并断言规模与能力
 * （L1 用），顺带打印 occ_catalog_load 耗时与进程峰值 RSS。
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "occ_llm/occ_catalog.h"

static int fails;

#define OK(cond, name) do { \
	if (cond) { printf("ok %s\n", name); } \
	else { printf("FAIL %s (%s:%d)\n", name, __FILE__, __LINE__); fails++; } \
} while (0)

static const char FIXTURE[] =
	"{\"_meta\":{\"format\":\"occ-catalog-snapshot/1\","
	"\"source\":\"https://models.opencode.ai/experimental/v2.0/api.json\","
	"\"fetched_utc\":\"2026-11-06T19:47:43Z\","
	"\"original_sha256\":\"5919dab6a18334592a2021a5ffb3be30cbe173f1de732bf6991d33264fedac59\"},"
	"\"providers\":{"
	"\"anthropic\":{\"name\":\"Anthropic\",\"models\":{"
	"\"claude-sonnet-4-5\":{\"id\":\"claude-sonnet-4-5\","
	"\"canonical_id\":\"anthropic/claude-sonnet-4-5\",\"name\":\"Claude Sonnet 4.5\","
	"\"type\":\"chat\",\"context_limit\":200000,\"max_output\":64000,"
	"\"cost_input_per_m\":3.0,\"cost_output_per_m\":15.0,"
	"\"cost_cache_read\":0.3,\"cost_cache_write\":3.75,"
	"\"tools\":true,\"reasoning\":true,\"release_date\":\"2025-09-29\"},"
	"\"claude-2\":{\"id\":\"claude-2\",\"name\":\"Claude 2\","
	"\"type\":\"chat\",\"status\":\"deprecated\","
	"\"context_limit\":100000,\"max_output\":4000,\"tools\":false}"
	"}},"
	"\"deepseek\":{\"name\":\"DeepSeek\",\"models\":{"
	"\"deepseek-flash\":{\"id\":\"deepseek-flash\","
	"\"canonical_id\":\"deepseek/deepseek-flash\",\"name\":\"DeepSeek Flash\","
	"\"type\":\"chat\",\"context_limit\":128000,\"max_output\":8192,"
	"\"cost_input_per_m\":0.27,\"cost_output_per_m\":1.1,"
	"\"tools\":true,\"reasoning\":false}"
	"}},"
	"\"broken\":{\"name\":\"Broken Co\",\"models\":{"
	"\"no-id\":{\"name\":\"Ghost\"},"
	"\"half\":{\"id\":\"half\",\"type\":\"decision\"}"
	"}}}}";

/* occ-catalog-snapshot/2 形态：能力键齐全（compat 键序=文件序，
 * 不必排好——解析按文件序保留）。 */
static const char FIXTURE_V2[] =
	"{\"_meta\":{\"format\":\"occ-catalog-snapshot/2\","
	"\"source\":\"https://models.opencode.ai/experimental/v2.0/api.json\","
	"\"fetched_utc\":\"2026-12-09T05:22:06Z\","
	"\"original_sha256\":\"1ddb6c5882ca9d12123909a424073d7071112f053672a10d28753d36369ebbf7\","
	"\"original_bytes\":13026851},"
	"\"providers\":{"
	"\"deepseek\":{\"name\":\"DeepSeek\",\"models\":{"
	"\"deepseek-v4-pro\":{\"id\":\"deepseek-v4-pro\","
	"\"canonical_id\":\"deepseek/deepseek-v4-pro-0813\",\"name\":\"DeepSeek V4 Pro\","
	"\"type\":\"chat\",\"status\":\"beta\",\"release_date\":\"2026-08-13\","
	"\"context_limit\":1048576,\"max_output\":393216,"
	"\"cost_input_per_m\":0.66,\"cost_output_per_m\":1.98,\"cost_cache_read\":0.022,"
	"\"tools\":true,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"effort\",\"value\":\"high\"},"
	"\"effort\":[\"low\",\"high\",\"max\"],\"toggle\":true,\"budget\":{\"min\":1024,\"max\":63999}},"
	"\"input\":[\"text\",\"image\",\"application/pdf\",\"acme/x-odd\"],"
	"\"api\":{\"chat-completions\":\"https://api.deepseek.com\","
	"\"messages\":\"https://api.deepseek.com/anthropic/v1\","
	"\"responses\":\"https://api.deepseek.com\"},"
	"\"recommended_api\":\"chat-completions\","
	"\"compat\":{\"chat-completions\":{\"max_tokens_field\":\"max_tokens\","
	"\"reasoning_field\":\"reasoning_content\",\"strict\":true}},"
	"\"limit\":{\"context\":1048576,\"output\":393216,\"input\":600000}},"
	"\"budget-default\":{\"id\":\"budget-default\",\"name\":\"B D\",\"type\":\"chat\","
	"\"context_limit\":8000,\"tools\":false,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"budget\",\"value\":4096}}},"
	"\"toggle-default\":{\"id\":\"toggle-default\",\"name\":\"T D\",\"type\":\"chat\","
	"\"context_limit\":1000,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"toggle\",\"value\":false}}}"
	"}},"
	"\"bare\":{\"models\":{"
	"\"bare\":{\"id\":\"bare\"}"
	"}}}}";

/* query_json 的逐字节合同（occ 与桌面两端都要给出这些字节） */
static const char V2_QUERY[] =
	"{\"provider\":\"deepseek\",\"id\":\"deepseek-v4-pro\","
	"\"canonical_id\":\"deepseek/deepseek-v4-pro-0813\",\"name\":\"DeepSeek V4 Pro\","
	"\"type\":\"chat\",\"status\":\"beta\",\"release_date\":\"2026-08-13\","
	"\"limit\":{\"context\":1048576,\"output\":393216,\"input\":600000},"
	"\"input\":[\"text\",\"image\",\"pdf\"],"
	"\"tools\":true,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"effort\",\"value\":\"high\"},"
	"\"effort\":[\"low\",\"high\",\"max\"],\"toggle\":true,\"budget\":{\"min\":1024,\"max\":63999}},"
	"\"api\":{\"chat-completions\":\"https://api.deepseek.com\","
	"\"messages\":\"https://api.deepseek.com/anthropic/v1\","
	"\"responses\":\"https://api.deepseek.com\"},"
	"\"recommended_api\":\"chat-completions\","
	"\"compat\":{\"chat-completions\":{\"max_tokens_field\":\"max_tokens\","
	"\"reasoning_field\":\"reasoning_content\",\"strict\":true}}}";

static const char V2_BUDGET_QUERY[] =
	"{\"provider\":\"deepseek\",\"id\":\"budget-default\","
	"\"canonical_id\":\"deepseek/budget-default\",\"name\":\"B D\","
	"\"type\":\"chat\",\"limit\":{\"context\":8000},"
	"\"tools\":false,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"budget\",\"value\":4096}}}";

static const char V2_TOGGLE_QUERY[] =
	"{\"provider\":\"deepseek\",\"id\":\"toggle-default\","
	"\"canonical_id\":\"deepseek/toggle-default\",\"name\":\"T D\","
	"\"type\":\"chat\",\"limit\":{\"context\":1000},"
	"\"tools\":false,"
	"\"reasoning\":{\"supported\":true,\"default\":{\"type\":\"toggle\",\"value\":false}}}";

static const char BARE_QUERY[] =
	"{\"provider\":\"bare\",\"id\":\"bare\",\"canonical_id\":\"bare/bare\","
	"\"name\":\"bare\",\"type\":\"decision\",\"tools\":false,"
	"\"reasoning\":{\"supported\":false}}";

static const char HALF_QUERY[] =
	"{\"provider\":\"broken\",\"id\":\"half\",\"canonical_id\":\"broken/half\","
	"\"name\":\"half\",\"type\":\"decision\",\"tools\":false,"
	"\"reasoning\":{\"supported\":false}}";

static const char SONNET1_QUERY[] =
	"{\"provider\":\"anthropic\",\"id\":\"claude-sonnet-4-5\","
	"\"canonical_id\":\"anthropic/claude-sonnet-4-5\",\"name\":\"Claude Sonnet 4.5\","
	"\"type\":\"chat\",\"release_date\":\"2025-09-29\","
	"\"limit\":{\"context\":200000,\"output\":64000},"
	"\"tools\":true,\"reasoning\":{\"supported\":true}}";

static const char CLAUDE2_QUERY[] =
	"{\"provider\":\"anthropic\",\"id\":\"claude-2\","
	"\"canonical_id\":\"anthropic/claude-2\",\"name\":\"Claude 2\","
	"\"type\":\"chat\",\"status\":\"deprecated\","
	"\"limit\":{\"context\":100000,\"output\":4000},"
	"\"tools\":false,\"reasoning\":{\"supported\":false}}";

static const char BAD_JSON[] = "{\"providers\":{{{";
static const char EMPTY_OBJ[] = "{}";
static const char EMPTY_PROVIDERS[] =
	"{\"_meta\":{},\"providers\":{}}";

static char *write_tmp(const char *content)
{
	char tmpl[] = "/tmp/occ-cat-test-XXXXXX";
	int fd = mkstemp(tmpl);
	FILE *f;
	char *path;

	if (fd < 0)
		return NULL;
	f = fdopen(fd, "w");
	if (!f) {
		close(fd);
		return NULL;
	}
	fputs(content, f);
	fclose(f);
	path = malloc(64);
	if (path)
		snprintf(path, 64, "%s", tmpl);
	return path;
}

static void test_parse_normal(void)
{
	char *p = write_tmp(FIXTURE);
	occ_catalog c;
	const occ_catalog_model *m;

	OK(p != NULL, "fixture-write");
	if (occ_catalog_load(&c, p) == 0) {
		OK(c.nmodels == 4, "count-4");
		OK(c.nskipped == 1, "skip-no-id");
		OK(!strcmp(c.source,
			   "https://models.opencode.ai/experimental/v2.0/api.json"),
		   "meta-source");
		OK(!strcmp(c.original_sha256,
			   "5919dab6a18334592a2021a5ffb3be30cbe173f1de732bf6991d33264fedac59"),
		   "meta-sha256");
		OK(!strcmp(c.fetched_utc, "2026-11-06T19:47:43Z"),
		   "meta-fetched");
		OK(!strcmp(c.format, "occ-catalog-snapshot/1"), "meta-format");
		OK(c.original_bytes == 0, "meta-original-bytes-absent");
		m = occ_catalog_find(&c, "anthropic", "claude-sonnet-4-5");
		OK(m != NULL, "find-exact");
		if (m) {
			OK(m->context_limit == 200000, "ctx-limit");
			OK(m->max_output == 64000, "max-out");
			OK(m->tools == 1 && m->reasoning == 1, "caps");
			OK(m->cost_input_per_m == 3.0, "cost-in");
			OK(m->cost_output_per_m == 15.0, "cost-out");
			OK(m->cost_cache_read == 0.3, "cost-cr");
			OK(m->cost_cache_write == 3.75, "cost-cw");
			OK(m->is_chat == 1, "is-chat");
			OK(m->is_deprecated == 0, "not-deprecated");
			OK(!strcmp(m->provider_name, "Anthropic"),
			   "provider-name");
		}
		/* 别名（canonical_id）命中 */
		m = occ_catalog_find(&c, "deepseek",
				     "deepseek/deepseek-flash");
		OK(m != NULL, "find-alias-canonical");
		/* 厂商过滤不对 → NULL */
		m = occ_catalog_find(&c, "anthropic", "deepseek-flash");
		OK(m == NULL, "find-wrong-provider");
		occ_catalog_free(&c);
	} else {
		OK(0, "parse-normal-load");
	}
	unlink(p);
	free(p);
}

static void test_bad_and_empty(void)
{
	char *p;
	occ_catalog c;

	p = write_tmp(BAD_JSON);
	OK(occ_catalog_load(&c, p) == -1, "bad-json-rejected");
	unlink(p);
	free(p);

	p = write_tmp(EMPTY_OBJ);
	OK(occ_catalog_load(&c, p) == 0 && c.nmodels == 0, "empty-obj-ok");
	occ_catalog_free(&c);
	unlink(p);
	free(p);

	p = write_tmp(EMPTY_PROVIDERS);
	OK(occ_catalog_load(&c, p) == 0 && c.nmodels == 0,
	   "empty-providers-ok");
	occ_catalog_free(&c);
	unlink(p);
	free(p);

	OK(occ_catalog_load(&c, "/nonexistent/occ.json") == -1,
	   "missing-file-rejected");
}

static void test_defaults_and_queries(void)
{
	char *p = write_tmp(FIXTURE);
	occ_catalog c;
	const occ_catalog_model *out[16];
	size_t n;

	if (occ_catalog_load(&c, p) != 0) {
		OK(0, "query-load");
		unlink(p);
		free(p);
		return;
	}
	/* 缺字段条目默认值：half（仅 id+type） */
	{
		const occ_catalog_model *m = occ_catalog_find(&c, "broken",
							      "half");
		OK(m != NULL, "half-found");
		if (m) {
			OK(m->context_limit == 0, "half-default-ctx");
			OK(m->tools == 0, "half-default-tools");
			OK(m->is_chat == 0, "half-is-decision");
			OK(m->is_deprecated == 0, "half-not-deprecated");
			OK(!strcmp(m->canonical_id, "broken/half"),
			   "half-default-alias");
		}
	}
	/* by_provider */
	n = occ_catalog_by_provider(&c, "anthropic", out, 16);
	OK(n == 2, "by-provider-anthropic-2");
	n = occ_catalog_by_provider(&c, NULL, out, 16);
	OK(n == 4, "by-provider-all-4");
	n = occ_catalog_by_provider(&c, "nobody", out, 16);
	OK(n == 0, "by-provider-none");
	/* search 子串（大小写不敏感） */
	n = occ_catalog_search(&c, "SONNET", 0, out, 16);
	OK(n == 1, "search-sonnet");
	n = occ_catalog_search(&c, "claude", 0, out, 16);
	OK(n == 1, "search-claude-excl-deprecated");
	n = occ_catalog_search(&c, "claude", 1, out, 16);
	OK(n == 2, "search-claude-incl-deprecated");
	n = occ_catalog_search(&c, "", 0, out, 16);
	OK(n == 3, "search-empty-all-nondep");
	n = occ_catalog_search(&c, "zzz-not-exist", 1, out, 16);
	OK(n == 0, "search-miss");
	occ_catalog_free(&c);
	unlink(p);
	free(p);
}

/* ---- 快照格式 /2：能力键解析与查询 ---- */

static void test_caps_v2(void)
{
	char *p = write_tmp(FIXTURE_V2);
	occ_catalog c;
	const occ_catalog_model *m;
	const char *type = NULL, *dflt;
	const char *const *efforts = NULL;
	size_t n;

	OK(p != NULL, "fixture-v2-write");
	if (occ_catalog_load(&c, p) != 0) {
		OK(0, "caps-v2-load");
		unlink(p);
		free(p);
		return;
	}
	OK(c.nmodels == 4, "caps-v2-count-3");
	OK(c.nskipped == 0, "caps-v2-no-skip");
	OK(!strcmp(c.format, "occ-catalog-snapshot/2"), "caps-v2-format");
	OK(c.original_bytes == 13026851, "caps-v2-original-bytes");

	m = occ_catalog_find(&c, "deepseek", "deepseek-v4-pro");
	OK(m != NULL, "caps-v2-find");
	if (!m) {
		occ_catalog_free(&c);
		unlink(p);
		free(p);
		return;
	}
	OK(m->reasoning == 1, "caps-v2-reasoning-supported");
	OK(m->tools == 1, "caps-v2-tools");
	OK(m->cost_cache_read == 0.022, "caps-v2-cost-cache-read");
	OK(occ_catalog_reasoning_supported(m) == 1, "query-supported");
	dflt = occ_catalog_reasoning_default(m, &type);
	OK(dflt && !strcmp(dflt, "high"), "query-default-value");
	OK(type && !strcmp(type, "effort"), "query-default-type");
	n = occ_catalog_reasoning_efforts(m, &efforts);
	OK(n == 3, "query-efforts-count");
	OK(n == 3 && !strcmp(efforts[0], "low") && !strcmp(efforts[1], "high") &&
	   !strcmp(efforts[2], "max"), "query-efforts-order");
	OK(occ_catalog_reasoning_has_effort(m, "max") == 1, "query-has-effort");
	OK(occ_catalog_reasoning_has_effort(m, "medium") == 0,
	   "query-no-medium");
	OK(occ_catalog_accepts_input(m, OCC_INPUT_TEXT) == 1, "input-text");
	OK(occ_catalog_accepts_input(m, OCC_INPUT_IMAGE) == 1, "input-image");
	OK(occ_catalog_accepts_input(m, OCC_INPUT_PDF) == 1, "input-pdf");
	OK(occ_catalog_accepts_input(m, OCC_INPUT_AUDIO) == 0, "no-audio");
	OK(occ_catalog_accepts_input(m, OCC_INPUT_VIDEO) == 0, "no-video");
	OK(occ_catalog_api_url(m, OCC_API_CHAT_COMPLETIONS) &&
	   !strcmp(occ_catalog_api_url(m, OCC_API_CHAT_COMPLETIONS),
		   "https://api.deepseek.com"), "api-url-cc");
	OK(occ_catalog_api_url(m, OCC_API_MESSAGES) &&
	   !strcmp(occ_catalog_api_url(m, OCC_API_MESSAGES),
		   "https://api.deepseek.com/anthropic/v1"), "api-url-msg");
	OK(occ_catalog_api_url(m, OCC_API_RESPONSES) &&
	   !strcmp(occ_catalog_api_url(m, OCC_API_RESPONSES),
		   "https://api.deepseek.com"), "api-url-resp");
	OK(occ_catalog_api_url(m, (occ_api_style)99) == NULL, "api-url-bad");
	OK(occ_catalog_recommended_api(m) &&
	   !strcmp(occ_catalog_recommended_api(m), "chat-completions"),
	   "recommended-api");
	OK(occ_catalog_compat_note(m, OCC_API_CHAT_COMPLETIONS,
				   "reasoning_field") &&
	   !strcmp(occ_catalog_compat_note(m, OCC_API_CHAT_COMPLETIONS,
					   "reasoning_field"),
		   "reasoning_content"), "compat-reasoning-field");
	OK(occ_catalog_compat_note(m, OCC_API_CHAT_COMPLETIONS,
				   "max_tokens_field") &&
	   !strcmp(occ_catalog_compat_note(m, OCC_API_CHAT_COMPLETIONS,
					   "max_tokens_field"), "max_tokens"),
	   "compat-max-tokens-field");
	/* 布尔 note：compat_note 只回文本（其余类型走 query_json） */
	OK(occ_catalog_compat_note(m, OCC_API_CHAT_COMPLETIONS,
				   "strict") == NULL, "compat-bool-note-null");
	OK(occ_catalog_compat_note(m, OCC_API_MESSAGES,
				   "reasoning_field") == NULL,
	   "compat-other-style");
	OK(occ_catalog_compat_note(m, (occ_api_style)7, "x") == NULL,
	   "compat-bad-style");

	/* effort 写法小表：deepseek 的 chat-completions 行=官方文档核对过 */
	{
		occ_effort_syntax es;

		OK(occ_catalog_effort_syntax(m, OCC_API_CHAT_COMPLETIONS,
					     &es) == 1, "effort-syntax-cc");
		OK(es.row && es.row->request &&
		   !strcmp(es.row->request,
			   "thinking.type + reasoning_effort"),
		   "effort-syntax-request");
		OK(es.row && es.row->source == OCC_EFFORT_SOURCE_VENDOR,
		   "effort-syntax-vendor");
		OK(es.response_field &&
		   !strcmp(es.response_field, "reasoning_content"),
		   "effort-syntax-response-field");
		OK(es.nefforts == 3 && es.default_effort &&
		   !strcmp(es.default_effort, "high"),
		   "effort-syntax-model-facts");
		OK(es.recommended_api &&
		   !strcmp(es.recommended_api, "chat-completions"),
		   "effort-syntax-recommended");
		/* 该模型没有 anthropic 专属行 → 落到通用未核实行 */
		OK(occ_catalog_effort_syntax(m, OCC_API_MESSAGES, &es) == 1 &&
		   es.row && es.row->source == OCC_EFFORT_SOURCE_UNVERIFIED &&
		   es.row->request == NULL, "effort-syntax-unverified");
		OK(occ_catalog_effort_syntax(m, (occ_api_style)42, &es) == 0,
		   "effort-syntax-bad-style");
	}

	/* 数值默认档（budget）：reasoning_default 无档位词，type 给 budget */
	m = occ_catalog_find(&c, "deepseek", "budget-default");
	OK(m != NULL, "budget-default-found");
	if (m) {
		type = NULL;
		OK(occ_catalog_reasoning_default(m, &type) == NULL,
		   "budget-default-no-level");
		OK(type && !strcmp(type, "budget"), "budget-default-type");
	}
	/* 布尔默认档（toggle）：同样是「非档位词」的默认 */
	m = occ_catalog_find(&c, "deepseek", "toggle-default");
	OK(m != NULL, "toggle-default-found");
	if (m) {
		type = NULL;
		OK(occ_catalog_reasoning_default(m, &type) == NULL,
		   "toggle-default-no-level");
		OK(type && !strcmp(type, "toggle"), "toggle-default-type");
	}
	/* bare 条目：无任何能力键 → caps=NULL，查询全按缺省 */
	m = occ_catalog_find(&c, "bare", "bare");
	OK(m != NULL && m->caps == NULL, "bare-no-caps");
	occ_catalog_free(&c);
	unlink(p);
	free(p);
}

static void test_query_json(void)
{
	char q[OCC_CAT_QUERY_JSON_MAX];
	char *p = write_tmp(FIXTURE_V2), *p1 = write_tmp(FIXTURE);
	occ_catalog c, c1;

	if (occ_catalog_load(&c, p) == 0) {
		OK(occ_catalog_query_json(&c, NULL, "deepseek-v4-pro", q,
					  sizeof(q)) == 1, "qj-v2-rc");
		OK(!strcmp(q, V2_QUERY), "qj-v2-bytes");
		/* 按显示名解析（大小写不敏感）→ 同一条目 */
		OK(occ_catalog_query_json(&c, NULL, "DEEPSEEK V4 PRO", q,
					  sizeof(q)) == 1, "qj-by-name-rc");
		OK(!strcmp(q, V2_QUERY), "qj-by-name-bytes");
		OK(occ_catalog_query_json(&c, "deepseek", "budget-default", q,
					  sizeof(q)) == 1, "qj-budget-rc");
		if (strcmp(q, V2_BUDGET_QUERY))
			printf("  budget got: %s\n", q);
		OK(!strcmp(q, V2_BUDGET_QUERY), "qj-budget-bytes");
		OK(occ_catalog_query_json(&c, "deepseek", "toggle-default", q,
					  sizeof(q)) == 1, "qj-toggle-rc");
		OK(!strcmp(q, V2_TOGGLE_QUERY), "qj-toggle-bytes");
		OK(occ_catalog_query_json(&c, "bare", "bare", q,
					  sizeof(q)) == 1, "qj-bare-rc");
		OK(!strcmp(q, BARE_QUERY), "qj-bare-bytes");
		OK(occ_catalog_query_json(&c, NULL, "no-such-model", q,
					  sizeof(q)) == 0, "qj-miss");
		OK(occ_catalog_query_json(&c, NULL, "deepseek-v4-pro", q,
					  16) == -1, "qj-small-cap");
		OK(occ_catalog_query_json(&c, NULL, "deepseek-v4-pro", NULL,
					  sizeof(q)) == -1, "qj-bad-args");
		OK(strlen(q) < OCC_CAT_QUERY_JSON_MAX, "qj-fits-const");
		occ_catalog_free(&c);
	} else {
		OK(0, "qj-v2-load");
	}
	/* /1 旧格式条目：同样的查询出口，只有旧键的事实 */
	if (occ_catalog_load(&c1, p1) == 0) {
		OK(occ_catalog_query_json(&c1, NULL, "claude-sonnet-4-5", q,
					  sizeof(q)) == 1, "qj-1-rc");
		if (strcmp(q, SONNET1_QUERY))
			printf("  sonnet got: %s\n", q);
		OK(!strcmp(q, SONNET1_QUERY), "qj-1-sonnet-bytes");
		OK(occ_catalog_query_json(&c1, NULL, "claude-2", q,
					  sizeof(q)) == 1, "qj-1-dep-rc");
		OK(!strcmp(q, CLAUDE2_QUERY), "qj-1-dep-bytes");
		OK(occ_catalog_query_json(&c1, "broken", "half", q,
					  sizeof(q)) == 1, "qj-1-half-rc");
		OK(!strcmp(q, HALF_QUERY), "qj-1-half-bytes");
		occ_catalog_free(&c1);
	} else {
		OK(0, "qj-1-load");
	}
	unlink(p);
	free(p);
	unlink(p1);
	free(p1);
}

/* aik_json DOM 的上限：嵌套 512 层守卫。600 层=坏 JSON 整体拒绝；
 * 100 层在守卫内，DOM 建得起来，条目按非对象跳过。 */
static void test_depth_limits(void)
{
	char deep[1201], buf[1400];
	size_t i;
	char *p;
	occ_catalog c;

	for (i = 0; i < 600; i++) {
		deep[i] = '[';
		deep[600 + i] = ']';
	}
	deep[1200] = '\0';
	/* 注意：600 深数组本身作根 */
	p = write_tmp(deep);
	OK(p != NULL, "depth-fixture");
	OK(occ_catalog_load(&c, p) == -1, "depth-600-rejected");
	unlink(p);
	free(p);

	buf[0] = '\0';
	snprintf(buf, sizeof(buf), "{\"_meta\":{},\"providers\":{\"p\":"
				 "{\"models\":{\"m\":");
	i = strlen(buf);
	for (size_t k = 0; k < 100; k++)
		buf[i + k] = '[';
	for (size_t k = 0; k < 100; k++)
		buf[i + 100 + k] = ']';
	buf[i + 200] = '\0';
	strncat(buf, "}}}}", sizeof(buf) - strlen(buf) - 1);
	p = write_tmp(buf);
	OK(occ_catalog_load(&c, p) == 0 && c.nmodels == 0 && c.nskipped == 1,
	   "depth-100-entry-skipped");
	occ_catalog_free(&c);
	unlink(p);
	free(p);
}

static void print_peak_rss(void)
{
	FILE *f = fopen("/proc/self/status", "r");
	char line[128];

	if (!f)
		return;
	while (fgets(line, sizeof(line), f))
		if (!strncmp(line, "VmHWM:", 6)) {
			printf("  peak rss (VmHWM): %s", line + 6);
			break;
		}
	fclose(f);
}

static void test_real_snapshot_smoke(void)
{
	const char *snap = getenv("OCC_SNAPSHOT");
	struct timespec t0, t1;
	double ms;
	occ_catalog c;

	if (!snap || !*snap) {
		printf("ok real-snapshot-smoke (skipped: OCC_SNAPSHOT unset)\n");
		return;
	}
	clock_gettime(CLOCK_MONOTONIC, &t0);
	if (occ_catalog_load(&c, snap) != 0) {
		OK(0, "real-snapshot-load");
		return;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	ms = (t1.tv_sec - t0.tv_sec) * 1000.0 +
	     (t1.tv_nsec - t0.tv_nsec) / 1000000.0;
	OK(c.nmodels > 8000, "real-snapshot-size");
	OK(c.nskipped == 0, "real-snapshot-no-skip");
	OK(!strcmp(c.format, "occ-catalog-snapshot/2"), "real-snapshot-format");
	OK(c.original_bytes == 13026851, "real-snapshot-original-bytes");
	{
		const occ_catalog_model *m =
			occ_catalog_find(&c, "deepseek", "deepseek-v4-pro");
		const char *type = NULL;
		const char *dflt;
		const char *const *efforts = NULL;
		char q[OCC_CAT_QUERY_JSON_MAX];

		OK(m != NULL, "real-find-deepseek-v4-pro");
		OK(occ_catalog_find(&c, "anthropic", "claude-sonnet-5-5") !=
		   NULL, "real-find-anthropic");
		if (m) {
			OK(m->context_limit == 1048576, "real-ctx");
			OK(occ_catalog_reasoning_supported(m) == 1,
			   "real-reasoning");
			dflt = occ_catalog_reasoning_default(m, &type);
			OK(dflt && !strcmp(dflt, "high") && type &&
			   !strcmp(type, "effort"), "real-default");
			OK(occ_catalog_reasoning_efforts(m, &efforts) == 3,
			   "real-efforts");
			OK(occ_catalog_api_url(m, OCC_API_CHAT_COMPLETIONS) &&
			   !strcmp(occ_catalog_api_url(m,
				    OCC_API_CHAT_COMPLETIONS),
				   "https://api.deepseek.com"), "real-api");
			OK(occ_catalog_accepts_input(m, OCC_INPUT_TEXT) &&
			   !occ_catalog_accepts_input(m, OCC_INPUT_AUDIO),
			   "real-input");
			OK(occ_catalog_query_json(&c, "deepseek",
						  "deepseek-v4-pro",
						  q, sizeof(q)) == 1,
			   "real-query");
			OK(!strncmp(q,
				    "{\"provider\":\"deepseek\","
				    "\"id\":\"deepseek-v4-pro\",", 44),
			   "real-query-prefix");
		}
	}
	printf("  real snapshot: %zu models, %zu skipped, load %.1f ms\n",
	       c.nmodels, c.nskipped, ms);
	print_peak_rss();
	occ_catalog_free(&c);
}

int main(void)
{
	test_parse_normal();
	test_bad_and_empty();
	test_defaults_and_queries();
	test_caps_v2();
	test_query_json();
	test_depth_limits();
	test_real_snapshot_smoke();
	if (fails) {
		printf("test_catalog: FAIL(%d)\n", fails);
		return 1;
	}
	printf("test_catalog: ALL GREEN\n");
	return 0;
}
