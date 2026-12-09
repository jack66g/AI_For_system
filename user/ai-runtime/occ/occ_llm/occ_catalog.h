/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_catalog.h - models.dev 目录快照（T9a2）
 *
 * 数据源：https://models.opencode.ai/experimental/v2.0/api.json
 * （opencode core/src/models-dev.ts 同源；OCD-SPEC §4.3 字段口径）
 * 快照数据文件：user/ai-runtime/occ/models.dev.snapshot.json（出厂带；升级=
 * 换数据文件不改代码）——由 build/gen_catalog_snapshot.py 从原始 api.json
 * 提取 occ 所需字段，_meta 段记录来源 URL / 拉取时间 / 原始 sha256。
 *
 * 解析容错：坏 JSON 整体失败（返回 -1）；单模型条目字段缺失/类型不符
 * → 该字段取默认值（id 缺失则整条跳过），nskipped 计数对外可见——
 * 目录数据升级换代不炸进程。
 *
 * Snapshot formats (_meta.format). occ, the text UI and the desktop's
 * chat_process.c all take both, and a file that names no format at all:
 * each reads only the keys it knows and tolerates a missing key.
 *
 *   occ-catalog-snapshot/1
 *     {"_meta":{...},"providers":{"<pid>":{"name":..,"models":{"<mid>":{
 *       id, canonical_id, name, type, status?, context_limit, max_output,
 *       cost_input_per_m, cost_output_per_m, cost_cache_read, cost_cache_write,
 *       tools, reasoning (a bool), release_date?}}}}}
 *   occ-catalog-snapshot/2
 *     The same shape and the same top-level keys, so a format /1 reader still
 *     gets its limits, prices and tools; plus the capability keys. `reasoning`
 *     is now an object, `supported` being the fact the /1 bool carried:
 *       reasoning  {supported, default?{type,value}, effort?, toggle?,
 *                   budget?{min,max}}  values are the catalog's own words
 *                   (effort levels are not translated; how the UI names them
 *                   is the UI's business)
 *       input      ["text","image","audio","video","pdf", ...]
 *                   modalities.input folded from MIME types; a value that
 *                   folds to none of the five is kept as it is and ignored here
 *       api        {"chat-completions":base_url, "messages":base_url,
 *                   "responses":base_url}  the styles the model is served
 *                   through; a URL may be a template such as ${AWS_REGION}
 *       recommended_api  the style the catalog recommends for clients that
 *                   support it (the order of the catalog's api tables is the
 *                   fallback order)
 *       compat     {"chat-completions":{"reasoning_field":..,
 *                   "max_tokens_field":..}}  compatibility notes per style
 *       limit      {context, output, input}  context_limit and max_output
 *                   mirror limit.context and limit.output for /1 readers
 *
 * Where the /1 keys come from in the catalog (checked against the published
 * schema, packages/core/src/schema-v2.ts of models.dev):
 *   context_limit = limit.context          max_output = limit.output
 *   cost_input_per_m = cost.text.input.price
 *   cost_output_per_m = cost.text.output.price
 *   cost_cache_read = cost.text.input.cache.read
 *   cost_cache_write = cost.text.input.cache.write  (the catalog may price it
 *     per cache lifetime, {5m,1h} or {30m,12h}; the snapshot keeps the first
 *     of 5m, 30m, 1h, 12h that it gives)
 *   tools = capabilities.tools.supported
 *   reasoning = capabilities.reasoning.supported
 *
 * compat.<style>.reasoning_field is easy to read wrong: it names the field of
 * the RESPONSE that carries the reasoning text (reasoning, reasoning_content,
 * reasoning_text, reasoning_details; chat-completions only). It is not the
 * field a request uses to set the effort, and the catalog gives no request
 * spelling at all. The request side is occ_reasoning_effort_syntax below,
 * every row with its source.
 */
#ifndef _OCC_CATALOG_H
#define _OCC_CATALOG_H

#include <stddef.h>

#define OCC_CAT_ID_MAX 128
#define OCC_CAT_NAME_MAX 160
#define OCC_CAT_PROVIDER_MAX 64
#define OCC_CAT_FORMAT_MAX 32		/* _meta.format */
#define OCC_CAT_TYPE_MAX 12		/* type as written ("chat", "decision") */
#define OCC_CAT_STATUS_MAX 12		/* status: alpha / beta / deprecated */
#define OCC_CAT_DATE_MAX 12		/* release_date: YYYY-MM or YYYY-MM-DD */
#define OCC_CAT_URL_MAX 512		/* longest base_url kept (catalog: 134) */
#define OCC_CAT_API_NAME_MAX 32		/* longest recommended_api kept */
#define OCC_CAT_EFFORTS_MAX 64		/* longest effort list kept (catalog: 7) */
#define OCC_CAT_NOTES_MAX 16		/* longest compat note list kept per style */
#define OCC_CAT_QUERY_JSON_MAX 4096	/* buffer that holds occ_catalog_query_json */

/* API styles a model can be served through, in the catalog's own words. */
typedef enum {
	OCC_API_CHAT_COMPLETIONS = 0,	/* "chat-completions": OpenAI-compatible */
	OCC_API_MESSAGES = 1,		/* "messages": Anthropic wire format */
	OCC_API_RESPONSES = 2,		/* "responses": OpenAI Responses */
	OCC_API_STYLE_COUNT = 3
} occ_api_style;

/* Input kinds, folded from the modalities.input MIME types. */
enum {
	OCC_INPUT_TEXT = 1 << 0,
	OCC_INPUT_IMAGE = 1 << 1,
	OCC_INPUT_AUDIO = 1 << 2,
	OCC_INPUT_VIDEO = 1 << 3,
	OCC_INPUT_PDF = 1 << 4,
};

/* JSON type of one compatibility note's value. */
typedef enum {
	OCC_NOTE_STR = 0,		/* text */
	OCC_NOTE_BOOL,			/* integer is 0 or 1 */
	OCC_NOTE_INT,			/* integer */
	OCC_NOTE_NUM,			/* number (double) */
} occ_note_type;

/* One note of compat.<style>: key, the value as the catalog gives it. */
typedef struct occ_catalog_note {
	char *key;
	occ_note_type type;
	char *text;			/* OCC_NOTE_STR */
	long long integer;		/* OCC_NOTE_BOOL, OCC_NOTE_INT */
	double number;			/* OCC_NOTE_NUM */
} occ_catalog_note;

/*
 * Capability record of one model. One heap block per model that has any of
 * it, owned by the catalog: read it, never free it. A fact the snapshot does
 * not give is NULL / "" / 0 (reasoning_toggle: -1).
 */
typedef struct occ_catalog_caps {
	char type[OCC_CAT_TYPE_MAX];		/* "" = not written */
	char status[OCC_CAT_STATUS_MAX];	/* "" = not given */
	char release_date[OCC_CAT_DATE_MAX];	/* "" = not given */
	unsigned input;				/* OCC_INPUT_* bits; 0 = not given */
	char *api[OCC_API_STYLE_COUNT];		/* base_url; NULL = not served that way */
	char *recommended_api;			/* NULL = not given */
	occ_catalog_note *compat[OCC_API_STYLE_COUNT];	/* NULL = no note */
	size_t ncompat[OCC_API_STYLE_COUNT];
	int reasoning;				/* supported */
	char *reasoning_default_type;		/* "effort" / "toggle" / "budget"; NULL */
	char *reasoning_default;		/* a level word (effort); NULL otherwise */
	long long reasoning_default_budget;	/* a numeric default (budget tokens) */
	int reasoning_default_is_number;	/* the default was a JSON number */
	int reasoning_default_is_bool;		/* the default was a JSON bool */
	int reasoning_default_bool;		/* that bool */
	char **reasoning_efforts;		/* levels in catalog order; NULL */
	size_t nreasoning_efforts;
	int reasoning_toggle;			/* -1 not given, 0 false, 1 true */
	unsigned char reasoning_budget;		/* bit 2: budget given; bits 0/1: min/max */
	long long reasoning_budget_min, reasoning_budget_max;
	long long limit_input;			/* limit.input; 0 = not given */
} occ_catalog_caps;

typedef struct occ_catalog_model {
	char id[OCC_CAT_ID_MAX];		/* 模型 id（provider 内键） */
	char canonical_id[OCC_CAT_ID_MAX * 2];	/* 别名一：厂商/模型 全名 */
	char name[OCC_CAT_NAME_MAX];		/* 别名二：显示名 */
	char provider[OCC_CAT_PROVIDER_MAX];	/* 所属厂商 id（分组键） */
	char provider_name[OCC_CAT_NAME_MAX];	/* 厂商显示名 */
	int is_chat;				/* type=="chat"（decision 不入会话列表） */
	int is_deprecated;			/* status=="deprecated"（TUI 过滤） */
	long long context_limit;		/* limit.context；0=未知 */
	long long max_output;			/* limit.output；0=未知 */
	double cost_input_per_m;		/* 每 1M token 输入价（美元） */
	double cost_output_per_m;
	double cost_cache_read;
	double cost_cache_write;		/* 分档取 5m */
	int tools;				/* capabilities.tools.supported */
	int reasoning;				/* capabilities.reasoning.supported */
	occ_catalog_caps *caps;			/* format /2 facts; NULL when none */
} occ_catalog_model;

typedef struct occ_catalog {
	occ_catalog_model *models;
	size_t nmodels, cap;
	size_t nskipped;			/* 容错跳过的条目数 */
	char source[256];			/* _meta.source */
	char fetched_utc[40];			/* _meta.fetched_utc */
	char original_sha256[80];		/* _meta.original_sha256 */
	char format[OCC_CAT_FORMAT_MAX];	/* _meta.format; "" when not written */
	long long original_bytes;		/* _meta.original_bytes; 0 when not written */
} occ_catalog;

/*
 * occ_catalog_load - 解析快照 JSON 文件（aik_json DOM，一次构建后释放）
 * 成功 0（空目录 {}/缺 providers 键也算成功——0 模型）；文件不可读或
 * 坏 JSON 返回 -1。
 *
 * The DOM is built by aik_json_parse: no limit on the number of nodes or on
 * the input size, nesting limited to 512 containers (the snapshot is 7
 * deep; test_catalog.c pins both sides of that limit).
 */
int occ_catalog_load(occ_catalog *c, const char *json_path);

void occ_catalog_free(occ_catalog *c);

/* 精确查找（provider+id 或全 id 匹配）；未命中 NULL */
const occ_catalog_model *occ_catalog_find(const occ_catalog *c,
					  const char *provider,
					  const char *model_id);

/* 按厂商 id 过滤（provider=NULL → 全部）；写入 out 索引数组，返回条数 */
size_t occ_catalog_by_provider(const occ_catalog *c, const char *provider,
			       const occ_catalog_model **out, size_t outmax);

/*
 * occ_catalog_search - 按 id/别名（canonical_id/name）子串过滤（大小写
 * 不敏感）；写入 out 指针数组（上限 outmax），返回实际命中数。
 * include_deprecated=0 时排除 deprecated（dialog-model.tsx 列表语义）。
 */
size_t occ_catalog_search(const occ_catalog *c, const char *needle,
			  int include_deprecated,
			  const occ_catalog_model **out, size_t outmax);

/*
 * E7 记账消费点（定价四字段首个只读消费；ORCH-DESIGN §8 棒 E7）：
 *
 * occ_catalog_price - 按模型名取输入/输出单价（cost_input_per_m /
 * cost_output_per_m——美元每 1M token 两档）。匹配次序：
 *   1) occ_catalog_find 语义（id / canonical_id 全名精确）；
 *   2) 显示名 name（大小写不敏感精确）。
 * 返回 1=命中（两单价写出——未标价模型为 0.0）；0=目录无此模型
 * （model_name 空/NULL 也走此路）。只读查询，无任何写面。
 */
int occ_catalog_price(const occ_catalog *c, const char *model_name,
		      double *in_per_m, double *out_per_m);

/*
 * occ_catalog_cost_usd - 金额算式（显示参考，不精确计费——§10 风险 6
 * 「定价时效」对策：定价仅显示参考」）：
 *
 *   usd = tokens_in × in_per_m / 1e6 + tokens_out × out_per_m / 1e6
 *
 * 单位换算：单价=美元/1M token（catalog 四字段口径），token 量×单价
 * 再除以 1,000,000。cache_read/write 另档计价不并入（与 occ_tokens
 * total=input+output 口径一致——cache 命中不计入 total 不双算）。
 */
double occ_catalog_cost_usd(double in_per_m, double out_per_m,
			    long long tokens_in, long long tokens_out);

/* ---- Capability queries (read-only; a format /1 entry answers what it has) ---- */

/* The catalog's name of a style: "chat-completions", "messages", "responses". */
const char *occ_catalog_api_name(occ_api_style style);

/* 1 when the snapshot says the model reasons (capabilities.reasoning.supported). */
int occ_catalog_reasoning_supported(const occ_catalog_model *m);

/* The level the catalog says a model starts at, as it spells it ("high"), or
 * NULL when it gives none or the default is not a level (a toggle bool or a
 * budget number; `type` still says which). */
const char *occ_catalog_reasoning_default(const occ_catalog_model *m,
					  const char **type);

/* The levels a model can be set to, in the catalog's order and words.
 * `out` receives the list (NULL when there is none), the return its length. */
size_t occ_catalog_reasoning_efforts(const occ_catalog_model *m,
				     const char *const **out);

/* 1 when `effort` is one of the model's levels (compared as written). */
int occ_catalog_reasoning_has_effort(const occ_catalog_model *m,
				     const char *effort);

/* 1 when the snapshot lists `kind` (one OCC_INPUT_*) among the model's inputs. */
int occ_catalog_accepts_input(const occ_catalog_model *m, int kind);

/* The base_url the model is served through for `style`, or NULL. */
const char *occ_catalog_api_url(const occ_catalog_model *m, occ_api_style style);

/* The style the catalog recommends, as it spells it ("responses"), or NULL. */
const char *occ_catalog_recommended_api(const occ_catalog_model *m);

/* One compatibility note of `style` as text (compat.<style>.<key>, such as
 * reasoning_field), or NULL when there is none or it is not a text note. */
const char *occ_catalog_compat_note(const occ_catalog_model *m,
				    occ_api_style style, const char *key);

/*
 * occ_catalog_query_json - the read-only query exit of the text UI: the
 * capability record of one model as a small JSON object, the same bytes the
 * desktop's chat_process_model_json() gives for the same snapshot entry.
 * `model` is resolved as occ_catalog_price resolves it (id or canonical_id,
 * with `provider` narrowing when it is given; then the display name).
 *
 * Keys, in this order (canonical_id falls back to "provider/id", name to the
 * id and type to "decision" when the snapshot does not give them; everything
 * else is absent when the snapshot does not give it):
 *   provider, id, canonical_id, name, type
 *   status, release_date
 *   limit {context, output, input}  each value only when > 0
 *   input [kinds]                   (text, image, audio, video, pdf)
 *   tools                           always; false when not recorded
 *   reasoning {supported, default {type, value}, effort [..], toggle, budget}
 *                                   always with supported; the rest as given
 *   api {"chat-completions":url, "messages":url, "responses":url}
 *   recommended_api
 *   compat {"<style>":{<note>:<value>, ..}}
 *
 * chat_process_model_json() in the desktop builds the same object from the
 * same snapshot entry with the same rules, so both ends answer a model with
 * byte-identical JSON (tests/desktop/native/test_chat_catalog.c pins it).
 *
 * Returns 1 = written to out[cap] (NUL terminated); 0 = no such model;
 * -1 = bad arguments, out too small (nothing is written truncated) or out of
 * memory. OCC_CAT_QUERY_JSON_MAX is large enough for every entry of the
 * committed snapshot.
 */
int occ_catalog_query_json(const occ_catalog *c, const char *provider,
			   const char *model, char *out, size_t cap);

/* ---- How a request spells the reasoning effort (data only, not wired to calls) ---- */

typedef enum {
	OCC_EFFORT_SOURCE_CATALOG = 0,	/* 目录给的 */
	OCC_EFFORT_SOURCE_VENDOR = 1,	/* 官方文档或官方 SDK 参数定义核对过 */
	OCC_EFFORT_SOURCE_UNVERIFIED = 2,	/* 未核实 */
} occ_effort_source;

typedef struct occ_reasoning_effort_syntax {
	occ_api_style style;
	const char *provider;		/* catalog provider id; NULL = every other host */
	const char *request;		/* the request-side spelling; NULL = 未核实 */
	const char *values;		/* what that spelling takes */
	occ_effort_source source;
	const char *evidence;		/* where it was checked, or what was not */
} occ_reasoning_effort_syntax;

#define OCC_EFFORT_SYNTAX_ROWS 7
extern const occ_reasoning_effort_syntax
	occ_reasoning_effort_syntax_table[OCC_EFFORT_SYNTAX_ROWS];

/*
 * What a request for `style` carrying this model's effort looks like.
 * Fills `out` and returns 1; returns 0 for a bad style or a NULL argument.
 *   request / values / source / evidence  the row for the model's provider on
 *     that style, else the row for every other host (source 未核实)
 *   response_field  the catalog's compat.<style>.reasoning_field for this
 *     model (the RESPONSE field of the reasoning text), NULL when not given
 *   efforts / default / recommended  what the catalog says this model takes
 * Nothing here is sent anywhere yet: a row with source 未核实 must be checked
 * against the host's documentation before any request is built from it.
 */
typedef struct occ_effort_syntax {
	const occ_reasoning_effort_syntax *row;
	const char *response_field;	/* 目录给的：响应里思考文本所在字段 */
	const char *const *efforts;	/* 目录给的：档位原词 */
	size_t nefforts;
	const char *default_effort;	/* 目录给的：默认档位；NULL = 没给 */
	const char *recommended_api;	/* 目录给的：推荐的接口写法；NULL = 没给 */
} occ_effort_syntax;

int occ_catalog_effort_syntax(const occ_catalog_model *m, occ_api_style style,
			      occ_effort_syntax *out);

#endif /* _OCC_CATALOG_H */
