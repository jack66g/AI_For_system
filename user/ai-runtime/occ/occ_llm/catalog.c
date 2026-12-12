/* SPDX-License-Identifier: GPL-2.0 */
/*
 * catalog.c - models.dev 目录快照解析与查询（T9a2）
 *
 * 快照格式（_meta.format；/1 与 /2 都读，键缺失容错，字段表见
 * occ_catalog.h 顶注）：
 *   {"_meta":{source,fetched_utc,original_sha256,...},
 *    "providers":{"<pid>":{"name":..,"models":{"<mid>":{...}}}}}
 * 模型字段见 occ_catalog.h 结构注释；全部字段缺省容错。
 * /2 的能力键（reasoning/input/api/recommended_api/compat/limit）产自
 * build/gen_catalog_snapshot.py，解析进 occ_catalog_caps。
 */
#include "occ_catalog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "store/store_json.h"

/* 目录快照 JSON 也是小文本：上界 64MB（同 occ_llm/provider.c 与
 * occ_core/revert.c rv_read 口径）。ftell 对目录桩会给出天文数字
 * （ext4 上实测返回 LONG_MAX），稀疏文件也能报出任意大的表观体量
 * ——拿它直接分配等于把本机文件的表观大小当真。超界/负数一律按
 * 不可读处理，调用方按「快照不可读=降级」收场（既有语义）。 */
#define OCC_READ_FILE_MAX (64L * 1024 * 1024)

static char *read_file(const char *path, size_t *outlen)
{
	FILE *f = fopen(path, "rb");
	char *buf;
	long n;

	if (!f)
		return NULL;
	if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 ||
	    n > OCC_READ_FILE_MAX || fseek(f, 0, SEEK_SET)) {
		fclose(f);
		return NULL;
	}
	if (n <= 0) {
		fclose(f);
		return NULL;
	}
	buf = malloc((size_t)n + 1);
	if (!buf) {
		fclose(f);
		return NULL;
	}
	if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
		free(buf);
		fclose(f);
		return NULL;
	}
	fclose(f);
	buf[n] = '\0';
	if (outlen)
		*outlen = (size_t)n;
	return buf;
}

static char *xstrdup(const char *s)
{
	size_t n = strlen(s) + 1;
	char *d = malloc(n);

	if (d)
		memcpy(d, s, n);
	return d;
}

static const char *jstr(const aik_json *obj, const char *key)
{
	const aik_json *v = aik_json_get(obj, key);

	if (v && aik_json_typeof(v) == AIK_JSON_STR)
		return aik_json_str(v);
	return NULL;
}

static long long jint(const aik_json *obj, const char *key)
{
	const aik_json *v = aik_json_get(obj, key);

	return v ? aik_json_int(v) : 0;
}

static double jnum(const aik_json *obj, const char *key)
{
	const aik_json *v = aik_json_get(obj, key);

	if (!v)
		return 0.0;
	if (aik_json_typeof(v) == AIK_JSON_NULL)
		return 0.0;
	return aik_json_num(v);
}

static int jbool(const aik_json *obj, const char *key)
{
	const aik_json *v = aik_json_get(obj, key);

	if (!v || aik_json_typeof(v) == AIK_JSON_NULL)
		return 0;
	return aik_json_bool(v);
}

const char *occ_catalog_api_name(occ_api_style style)
{
	switch ((int)style) {
	case OCC_API_CHAT_COMPLETIONS:
		return "chat-completions";
	case OCC_API_MESSAGES:
		return "messages";
	case OCC_API_RESPONSES:
		return "responses";
	default:
		return NULL;
	}
}

static int cat_push(occ_catalog *c, const occ_catalog_model *m)
{
	if (c->nmodels == c->cap) {
		size_t nc = c->cap ? c->cap * 2 : 256;
		occ_catalog_model *nm = realloc(c->models,
			nc * sizeof(*nm));
		if (!nm)
			return -1;
		c->models = nm;
		c->cap = nc;
	}
	c->models[c->nmodels++] = *m;
	return 0;
}

/* ---- format /2 capability keys -> occ_catalog_caps ---- */

/* One modalities value (already folded by the trimmer, MIME kept for
 * robustness) -> an OCC_INPUT_* bit, 0 when it folds to none. */
static int input_bit(const char *v)
{
	if (!v)
		return 0;
	if (!strcmp(v, "text"))
		return OCC_INPUT_TEXT;
	if (!strcmp(v, "pdf") || !strcmp(v, "application/pdf"))
		return OCC_INPUT_PDF;
	if (!strncmp(v, "image", 5) && (v[5] == '/' || v[5] == '\0'))
		return OCC_INPUT_IMAGE;
	if (!strncmp(v, "audio", 5) && (v[5] == '/' || v[5] == '\0'))
		return OCC_INPUT_AUDIO;
	if (!strncmp(v, "video", 5) && (v[5] == '/' || v[5] == '\0'))
		return OCC_INPUT_VIDEO;
	return 0;
}

static void caps_free(occ_catalog_caps *caps)
{
	int st;
	size_t i;

	if (!caps)
		return;
	for (st = 0; st < OCC_API_STYLE_COUNT; st++) {
		free(caps->api[st]);
		for (i = 0; i < caps->ncompat[st]; i++) {
			free(caps->compat[st][i].key);
			free(caps->compat[st][i].text);
		}
		free(caps->compat[st]);
	}
	free(caps->recommended_api);
	free(caps->reasoning_default_type);
	free(caps->reasoning_default);
	for (i = 0; i < caps->nreasoning_efforts; i++)
		free(caps->reasoning_efforts[i]);
	free(caps->reasoning_efforts);
	free(caps);
}

/* compat.<style> value object -> note rows (scalars only); -1 on OOM. */
static int parse_compat(const aik_json *notes, occ_catalog_note **out,
			size_t *nout)
{
	size_t n = aik_json_count(notes), kept = 0, i;
	occ_catalog_note *rows = calloc(n ? n : 1, sizeof(*rows));

	if (!rows)
		return -1;
	for (i = 0; i < n; i++) {
		const char *key = aik_json_key_at(notes, i);
		const aik_json *v = aik_json_val_at(notes, i);
		occ_note_type t;
		long long integer = 0;
		double num = 0.0;
		const char *s = NULL;

		if (!key || !v)
			continue;
		switch (aik_json_typeof(v)) {
		case AIK_JSON_STR:
			s = aik_json_str(v);
			if (!s || !*s)
				continue;
			t = OCC_NOTE_STR;
			break;
		case AIK_JSON_BOOL:
			t = OCC_NOTE_BOOL;
			integer = aik_json_bool(v);
			break;
		case AIK_JSON_INT:
			t = OCC_NOTE_INT;
			integer = aik_json_int(v);
			break;
		case AIK_JSON_NUM:
			t = OCC_NOTE_NUM;
			num = aik_json_num(v);
			break;
		default:
			continue;
		}
		rows[kept].key = xstrdup(key);
		if (!rows[kept].key)
			goto oom;
		if (t == OCC_NOTE_STR) {
			rows[kept].text = xstrdup(s);
			if (!rows[kept].text) {
				free(rows[kept].key);
				goto oom;
			}
		}
		rows[kept].type = t;
		rows[kept].integer = integer;
		rows[kept].number = num;
		kept++;
	}
	if (!kept) {
		free(rows);
		return 0;
	}
	*out = rows;
	*nout = kept;
	return 0;
oom:
	for (i = 0; i < kept; i++) {
		free(rows[i].key);
		free(rows[i].text);
	}
	free(rows);
	return -1;
}

/* capabilities.reasoning object -> caps (values kept as written); -1 on OOM. */
static int parse_reasoning(const aik_json *r, occ_catalog_caps *caps)
{
	const aik_json *d = aik_json_get(r, "default");

	caps->reasoning = jbool(r, "supported");
	if (d && aik_json_typeof(d) == AIK_JSON_OBJ) {
		const char *t = jstr(d, "type");
		const aik_json *val = aik_json_get(d, "value");

		if (t && *t) {
			caps->reasoning_default_type = xstrdup(t);
			if (!caps->reasoning_default_type)
				return -1;
			if (val && aik_json_typeof(val) == AIK_JSON_STR) {
				const char *s = aik_json_str(val);

				if (s && *s) {
					caps->reasoning_default = xstrdup(s);
					if (!caps->reasoning_default)
						return -1;
				}
			} else if (val &&
				   aik_json_typeof(val) == AIK_JSON_BOOL) {
				caps->reasoning_default_is_bool = 1;
				caps->reasoning_default_bool = aik_json_bool(val);
			} else if (val &&
				   (aik_json_typeof(val) == AIK_JSON_INT ||
				    aik_json_typeof(val) == AIK_JSON_NUM)) {
				caps->reasoning_default_budget = aik_json_int(val);
				caps->reasoning_default_is_number = 1;
			}
		}
	}
	{
		const aik_json *eff = aik_json_get(r, "effort");

		if (eff && aik_json_typeof(eff) == AIK_JSON_ARR) {
			size_t n = aik_json_count(eff), i;

			if (n) {
				caps->reasoning_efforts =
					calloc(n, sizeof(char *));
				if (!caps->reasoning_efforts)
					return -1;
				for (i = 0; i < n; i++) {
					const aik_json *v = aik_json_at(eff, i);
					const char *s =
						(v && aik_json_typeof(v) ==
						 AIK_JSON_STR) ?
						aik_json_str(v) : NULL;

					if (s && *s) {
						caps->reasoning_efforts
							[caps->nreasoning_efforts] =
							xstrdup(s);
						if (!caps->reasoning_efforts
							     [caps->nreasoning_efforts])
							return -1;
						caps->nreasoning_efforts++;
					}
				}
				if (!caps->nreasoning_efforts) {
					free(caps->reasoning_efforts);
					caps->reasoning_efforts = NULL;
				}
			}
		}
	}
	{
		const aik_json *tog = aik_json_get(r, "toggle");

		if (tog && aik_json_typeof(tog) == AIK_JSON_BOOL)
			caps->reasoning_toggle = aik_json_bool(tog) ? 1 : 0;
	}
	{
		const aik_json *bud = aik_json_get(r, "budget");

		if (bud && aik_json_typeof(bud) == AIK_JSON_OBJ) {
			const aik_json *mn = aik_json_get(bud, "min");
			const aik_json *mx = aik_json_get(bud, "max");

			caps->reasoning_budget |= 4;
			if (mn && (aik_json_typeof(mn) == AIK_JSON_INT ||
				   aik_json_typeof(mn) == AIK_JSON_NUM)) {
				caps->reasoning_budget_min = aik_json_int(mn);
				caps->reasoning_budget |= 1;
			}
			if (mx && (aik_json_typeof(mx) == AIK_JSON_INT ||
				   aik_json_typeof(mx) == AIK_JSON_NUM)) {
				caps->reasoning_budget_max = aik_json_int(mx);
				caps->reasoning_budget |= 2;
			}
		}
	}
	return 0;
}

/* Capability keys of one model entry -> caps (NULL when the entry names
 * none); -1 on OOM, which fails the whole load. */
static int parse_caps(occ_catalog_model *m, const aik_json *mj)
{
	const aik_json *reasoning = aik_json_get(mj, "reasoning");
	const aik_json *input = aik_json_get(mj, "input");
	const aik_json *api = aik_json_get(mj, "api");
	const aik_json *recommended = aik_json_get(mj, "recommended_api");
	const aik_json *compat = aik_json_get(mj, "compat");
	const aik_json *limit = aik_json_get(mj, "limit");
	occ_catalog_caps *caps;
	const char *s;
	int st;

	if (!reasoning && !input && !api && !recommended && !compat &&
	    !limit && !aik_json_get(mj, "status") &&
	    !aik_json_get(mj, "release_date") && !aik_json_get(mj, "type"))
		return 0;
	caps = calloc(1, sizeof(*caps));
	if (!caps)
		return -1;
	caps->reasoning_toggle = -1;	/* calloc 的 0 是合法值（false） */
	m->caps = caps;
	if ((s = jstr(mj, "type")) && *s)
		snprintf(caps->type, sizeof(caps->type), "%s", s);
	if ((s = jstr(mj, "status")) && *s)
		snprintf(caps->status, sizeof(caps->status), "%s", s);
	if ((s = jstr(mj, "release_date")) && *s)
		snprintf(caps->release_date, sizeof(caps->release_date),
			 "%s", s);
	if (input && aik_json_typeof(input) == AIK_JSON_ARR) {
		size_t i, n = aik_json_count(input);

		for (i = 0; i < n; i++) {
			const aik_json *v = aik_json_at(input, i);

			if (v && aik_json_typeof(v) == AIK_JSON_STR)
				caps->input |= (unsigned)input_bit(aik_json_str(v));
		}
	}
	if (limit && aik_json_typeof(limit) == AIK_JSON_OBJ) {
		/* The mirrors carry the fact; the limit object fills a
		 * missing mirror and keeps limit.input. */
		if (m->context_limit == 0)
			m->context_limit = jint(limit, "context");
		if (m->max_output == 0)
			m->max_output = jint(limit, "output");
		caps->limit_input = jint(limit, "input");
	}
	if (api && aik_json_typeof(api) == AIK_JSON_OBJ) {
		for (st = 0; st < OCC_API_STYLE_COUNT; st++) {
			const char *url = jstr(api,
				occ_catalog_api_name((occ_api_style)st));

			if (url && *url) {
				caps->api[st] = xstrdup(url);
				if (!caps->api[st])
					goto oom;
			}
		}
	}
	if ((s = jstr(mj, "recommended_api")) && *s) {
		caps->recommended_api = xstrdup(s);
		if (!caps->recommended_api)
			goto oom;
	}
	if (compat && aik_json_typeof(compat) == AIK_JSON_OBJ) {
		for (st = 0; st < OCC_API_STYLE_COUNT; st++) {
			const aik_json *notes = aik_json_get(compat,
				occ_catalog_api_name((occ_api_style)st));

			if (notes && aik_json_typeof(notes) == AIK_JSON_OBJ &&
			    parse_compat(notes, &caps->compat[st],
					 &caps->ncompat[st]) < 0)
				goto oom;
		}
	}
	if (reasoning && aik_json_typeof(reasoning) == AIK_JSON_OBJ &&
	    parse_reasoning(reasoning, caps) < 0)
		goto oom;
	return 0;
oom:
	caps_free(caps);
	m->caps = NULL;
	return -1;
}

/* 一条模型 JSON → occ_catalog_model；id 缺失/为空返回 1（跳过）；
 * 内存不足返回 -1（整体失败）；成功 0。 */
static int parse_model(occ_catalog_model *m, const char *pid,
		       const char *pname, const aik_json *mj)
{
	const char *s;

	memset(m, 0, sizeof(*m));
	s = jstr(mj, "id");
	if (!s || !*s)
		return 1;
	snprintf(m->id, sizeof(m->id), "%s", s);
	s = jstr(mj, "canonical_id");
	if (s)
		snprintf(m->canonical_id, sizeof(m->canonical_id), "%s", s);
	else	/* 缺省别名=厂商/模型 全名（models.dev 惯例） */
		snprintf(m->canonical_id, sizeof(m->canonical_id),
			 "%s/%s", pid, m->id);
	s = jstr(mj, "name");
	if (s && *s)
		snprintf(m->name, sizeof(m->name), "%s", s);
	else
		snprintf(m->name, sizeof(m->name), "%s", m->id);
	snprintf(m->provider, sizeof(m->provider), "%s", pid);
	if (pname && *pname)
		snprintf(m->provider_name, sizeof(m->provider_name),
			 "%s", pname);
	else
		snprintf(m->provider_name, sizeof(m->provider_name),
			 "%s", pid);
	s = jstr(mj, "type");
	m->is_chat = (s && !strcmp(s, "chat"));
	s = jstr(mj, "status");
	m->is_deprecated = (s && !strcmp(s, "deprecated"));
	m->context_limit = jint(mj, "context_limit");
	m->max_output = jint(mj, "max_output");
	m->cost_input_per_m = jnum(mj, "cost_input_per_m");
	m->cost_output_per_m = jnum(mj, "cost_output_per_m");
	m->cost_cache_read = jnum(mj, "cost_cache_read");
	m->cost_cache_write = jnum(mj, "cost_cache_write");
	m->tools = jbool(mj, "tools");
	/* format /1: a bool; format /2: an object whose `supported` is the
	 * same fact (aik_json_bool on the object itself would give 0). */
	{
		const aik_json *r = aik_json_get(mj, "reasoning");

		if (r && aik_json_typeof(r) == AIK_JSON_OBJ)
			m->reasoning = jbool(r, "supported");
		else
			m->reasoning = jbool(mj, "reasoning");
	}
	return parse_caps(m, mj);
}

int occ_catalog_load(occ_catalog *c, const char *json_path)
{
	char *txt;
	size_t txtlen;
	char perr[96];
	aik_json *root;
	const aik_json *providers, *meta;
	size_t i;

	if (!c || !json_path)
		return -1;
	memset(c, 0, sizeof(*c));
	txt = read_file(json_path, &txtlen);
	if (!txt)
		return -1;
	root = aik_json_parse(txt, txtlen, perr, sizeof(perr));
	free(txt);
	if (!root)
		return -1;
	if (aik_json_typeof(root) != AIK_JSON_OBJ) {
		aik_json_free(root);
		return -1;
	}

	meta = aik_json_get(root, "_meta");
	if (meta && aik_json_typeof(meta) == AIK_JSON_OBJ) {
		const char *s = jstr(meta, "source");
		if (s)
			snprintf(c->source, sizeof(c->source), "%s", s);
		s = jstr(meta, "fetched_utc");
		if (s)
			snprintf(c->fetched_utc, sizeof(c->fetched_utc),
				 "%s", s);
		s = jstr(meta, "original_sha256");
		if (s)
			snprintf(c->original_sha256,
				 sizeof(c->original_sha256), "%s", s);
		s = jstr(meta, "format");
		if (s)
			snprintf(c->format, sizeof(c->format), "%s", s);
		{
			const aik_json *b = aik_json_get(meta, "original_bytes");

			if (b && (aik_json_typeof(b) == AIK_JSON_INT ||
				  aik_json_typeof(b) == AIK_JSON_NUM))
				c->original_bytes = aik_json_int(b);
		}
	}

	providers = aik_json_get(root, "providers");
	if (!providers || aik_json_typeof(providers) != AIK_JSON_OBJ) {
		/* 空/缺 providers：合法空目录 */
		aik_json_free(root);
		return 0;
	}
	for (i = 0; i < aik_json_count(providers); i++) {
		const char *pid = aik_json_key_at(providers, i);
		const aik_json *pv = aik_json_val_at(providers, i);
		const aik_json *pmodels, *pname;
		const char *pdisp = NULL;
		size_t j;

		if (!pid || !pv || aik_json_typeof(pv) != AIK_JSON_OBJ)
			continue;
		pname = aik_json_get(pv, "name");
		if (pname && aik_json_typeof(pname) == AIK_JSON_STR)
			pdisp = aik_json_str(pname);
		pmodels = aik_json_get(pv, "models");
		if (!pmodels || aik_json_typeof(pmodels) != AIK_JSON_OBJ)
			continue;
		for (j = 0; j < aik_json_count(pmodels); j++) {
			const aik_json *mj = aik_json_val_at(pmodels, j);
			occ_catalog_model m;
			int rc;

			if (!mj || aik_json_typeof(mj) != AIK_JSON_OBJ) {
				c->nskipped++;
				continue;
			}
			rc = parse_model(&m, pid, pdisp, mj);
			if (rc == 1) {
				c->nskipped++;
				continue;
			}
			if (rc < 0) {
				aik_json_free(root);
				occ_catalog_free(c);
				return -1;
			}
			if (cat_push(c, &m) < 0) {
				aik_json_free(root);
				occ_catalog_free(c);
				return -1;
			}
		}
	}
	aik_json_free(root);
	return 0;
}

void occ_catalog_free(occ_catalog *c)
{
	size_t i;

	if (!c)
		return;
	for (i = 0; i < c->nmodels; i++)
		caps_free(c->models[i].caps);
	free(c->models);
	memset(c, 0, sizeof(*c));
}

const occ_catalog_model *occ_catalog_find(const occ_catalog *c,
					  const char *provider,
					  const char *model_id)
{
	size_t i;

	if (!c || !model_id)
		return NULL;
	for (i = 0; i < c->nmodels; i++) {
		const occ_catalog_model *m = &c->models[i];

		if (strcmp(m->id, model_id) &&
		    strcmp(m->canonical_id, model_id))
			continue;
		if (provider && *provider &&
		    strcmp(m->provider, provider))
			continue;
		return m;
	}
	return NULL;
}

size_t occ_catalog_by_provider(const occ_catalog *c, const char *provider,
			       const occ_catalog_model **out, size_t outmax)
{
	size_t i, n = 0;

	if (!c)
		return 0;
	for (i = 0; i < c->nmodels; i++) {
		if (provider && *provider &&
		    strcmp(c->models[i].provider, provider))
			continue;
		if (out && n < outmax)
			out[n] = &c->models[i];
		n++;
	}
	return n;
}

/* 大小写不敏感子串（ASCII 降档——目录 id/name 实测 ASCII 为主，
 * 非 ASCII 按原字节比较） */
static int ci_contains(const char *hay, const char *needle)
{
	const char *h, *n;

	if (!needle || !*needle)
		return 1;
	if (!hay)
		return 0;
	for (h = hay; *h; h++) {
		for (n = needle;; n++) {
			if (!*n)
				return 1;
			if (!h[n - needle] ||
			    tolower((unsigned char)h[n - needle]) !=
			    tolower((unsigned char)*n))
				break;
		}
	}
	return 0;
}

size_t occ_catalog_search(const occ_catalog *c, const char *needle,
			  int include_deprecated,
			  const occ_catalog_model **out, size_t outmax)
{
	size_t i, n = 0;

	if (!c)
		return 0;
	for (i = 0; i < c->nmodels; i++) {
		const occ_catalog_model *m = &c->models[i];

		if (!include_deprecated && m->is_deprecated)
			continue;
		if (ci_contains(m->id, needle) ||
		    ci_contains(m->canonical_id, needle) ||
		    ci_contains(m->name, needle)) {
			if (out && n < outmax)
				out[n] = m;
			n++;
		}
	}
	return n;
}

/* ---- E7 记账消费点（ORCH-DESIGN §8 棒 E7；语义见 occ_catalog.h） ---- */

/* ASCII 大小写不敏感精确等值（name 档匹配用；与 ci_contains 同降档） */
static int ci_equal(const char *a, const char *b)
{
	while (a && *a && b && *b) {
		if (tolower((unsigned char)*a) !=
		    tolower((unsigned char)*b))
			return 0;
		a++;
		b++;
	}
	return a && b && *a == '\0' && *b == '\0';
}

int occ_catalog_price(const occ_catalog *c, const char *model_name,
		      double *in_per_m, double *out_per_m)
{
	const occ_catalog_model *m;
	size_t i;

	if (in_per_m)
		*in_per_m = 0.0;
	if (out_per_m)
		*out_per_m = 0.0;
	if (!c || !model_name || !model_name[0])
		return 0;
	/* 档1：id/canonical_id 精确（occ_catalog_find 语义） */
	m = occ_catalog_find(c, NULL, model_name);
	/* 档2：显示名精确（大小写不敏感） */
	if (!m) {
		for (i = 0; i < c->nmodels; i++) {
			if (ci_equal(c->models[i].name, model_name)) {
				m = &c->models[i];
				break;
			}
		}
	}
	if (!m)
		return 0;
	if (in_per_m)
		*in_per_m = m->cost_input_per_m;
	if (out_per_m)
		*out_per_m = m->cost_output_per_m;
	return 1;
}

double occ_catalog_cost_usd(double in_per_m, double out_per_m,
			    long long tokens_in, long long tokens_out)
{
	/* 量×单价/1M（算式与单位口径见 occ_catalog.h 头注） */
	return (double)tokens_in * in_per_m / 1000000.0 +
	       (double)tokens_out * out_per_m / 1000000.0;
}

/* ---- capability queries (read-only) ---- */

int occ_catalog_reasoning_supported(const occ_catalog_model *m)
{
	return m ? m->reasoning : 0;
}

const char *occ_catalog_reasoning_default(const occ_catalog_model *m,
					  const char **type)
{
	if (!m || !m->caps || !m->caps->reasoning_default_type)
		return NULL;
	if (type)
		*type = m->caps->reasoning_default_type;
	/* A numeric default (a budget) has no level to name. */
	if (!m->caps->reasoning_default_is_number)
		return m->caps->reasoning_default;
	return NULL;
}

size_t occ_catalog_reasoning_efforts(const occ_catalog_model *m,
				     const char *const **out)
{
	if (out)
		*out = NULL;
	if (!m || !m->caps || !m->caps->nreasoning_efforts)
		return 0;
	if (out)
		*out = (const char *const *)(void *)m->caps->reasoning_efforts;
	return m->caps->nreasoning_efforts;
}

int occ_catalog_reasoning_has_effort(const occ_catalog_model *m,
				     const char *effort)
{
	const char *const *efforts = NULL;
	size_t n, i;

	if (!m || !effort)
		return 0;
	n = occ_catalog_reasoning_efforts(m, &efforts);
	for (i = 0; i < n; i++)
		if (!strcmp(efforts[i], effort))
			return 1;
	return 0;
}

int occ_catalog_accepts_input(const occ_catalog_model *m, int kind)
{
	return m && m->caps ? (m->caps->input & (unsigned)kind) != 0 : 0;
}

const char *occ_catalog_api_url(const occ_catalog_model *m, occ_api_style style)
{
	if (!m || !m->caps || (int)style < 0 ||
	    (int)style >= OCC_API_STYLE_COUNT)
		return NULL;
	return m->caps->api[style];
}

const char *occ_catalog_recommended_api(const occ_catalog_model *m)
{
	return m && m->caps ? m->caps->recommended_api : NULL;
}

const char *occ_catalog_compat_note(const occ_catalog_model *m,
				    occ_api_style style, const char *key)
{
	const occ_catalog_note *rows;
	size_t n, i;

	if (!m || !m->caps || (int)style < 0 ||
	    (int)style >= OCC_API_STYLE_COUNT || !key)
		return NULL;
	rows = m->caps->compat[style];
	n = m->caps->ncompat[style];
	for (i = 0; i < n; i++)
		if (!strcmp(rows[i].key, key))
			return rows[i].type == OCC_NOTE_STR ? rows[i].text :
							      NULL;
	return NULL;
}

/* ---- 请求侧思考强度写法小表（本轮只是数据，不接到请求上） ----
 *
 * Row sources, pinned as of 2026-12-09:
 *   CATALOG   - the catalog's own data (compat.<style> / recommended_api).
 *   VENDOR    - checked against the vendor's own parameter definitions
 *               (the official Python SDKs; DeepSeek's published guide).
 *               OpenAI's and Anthropic's web docs were unreachable (403 /
 *               region-blocked), so the SDK definitions are the reference.
 *   UNVERIFIED- do not build a request from such a row.
 * The catalog gives the RESPONSE field of the reasoning text
 * (compat.<style>.reasoning_field, chat-completions only) and each model's
 * level words, but no request spelling at all; this table adds the request
 * side, and a row without a source stays unverified.
 * Lookup order: the model's provider row first (rows 1-4), then the generic
 * row of the style (rows 5-7).
 */
const occ_reasoning_effort_syntax
	occ_reasoning_effort_syntax_table[OCC_EFFORT_SYNTAX_ROWS] = {
	{ OCC_API_MESSAGES, "anthropic", "output_config.effort",
	  "low/medium/high/xhigh/max; or thinking:{type:\"enabled\","
	  "budget_tokens>=1024}",
	  OCC_EFFORT_SOURCE_VENDOR,
	  "anthropic-sdk-python types/output_config_param.py, "
	  "types/thinking_config_enabled_param.py (2026-12-09)" },
	{ OCC_API_CHAT_COMPLETIONS, "deepseek", "thinking.type + reasoning_effort",
	  "thinking.type=enabled|disabled; reasoning_effort=low/high/max",
	  OCC_EFFORT_SOURCE_VENDOR,
	  "api-docs.deepseek.com/guides/thinking_mode (2026-12-09; the lab "
	  "maps minimal->low, medium/xhigh->high, ultra->max)" },
	{ OCC_API_RESPONSES, "openai", "reasoning.effort",
	  "none/minimal/low/medium/high/xhigh/max",
	  OCC_EFFORT_SOURCE_VENDOR,
	  "openai-python src/openai/types/shared/reasoning.py (2026-12-09)" },
	{ OCC_API_CHAT_COMPLETIONS, "openai", "reasoning_effort",
	  "none/minimal/low/medium/high/xhigh/max",
	  OCC_EFFORT_SOURCE_VENDOR,
	  "openai-python src/openai/types/chat/completion_create_params.py "
	  "(2026-12-09)" },
	{ OCC_API_CHAT_COMPLETIONS, NULL, NULL, NULL,
	  OCC_EFFORT_SOURCE_UNVERIFIED,
	  "other OpenAI-compatible hosts: the catalog gives each model's "
	  "levels and response field but no request spelling; check the host "
	  "before sending" },
	{ OCC_API_MESSAGES, NULL, NULL, NULL,
	  OCC_EFFORT_SOURCE_UNVERIFIED,
	  "non-Anthropic hosts serving the messages wire: unverified" },
	{ OCC_API_RESPONSES, NULL, NULL, NULL,
	  OCC_EFFORT_SOURCE_UNVERIFIED,
	  "non-OpenAI hosts serving responses: unverified" },
};

int occ_catalog_effort_syntax(const occ_catalog_model *m, occ_api_style style,
			      occ_effort_syntax *out)
{
	const occ_reasoning_effort_syntax *row = NULL;
	const char *const *efforts = NULL;
	const char *type = NULL, *dflt;
	int st = (int)style;
	size_t n, i;

	if (!m || !out || st < 0 || st >= OCC_API_STYLE_COUNT)
		return 0;
	for (i = 0; i < OCC_EFFORT_SYNTAX_ROWS && !row; i++) {
		const occ_reasoning_effort_syntax *r =
			&occ_reasoning_effort_syntax_table[i];

		if (r->style == style && r->provider && m->provider[0] &&
		    !strcmp(r->provider, m->provider))
			row = r;
	}
	for (i = 0; i < OCC_EFFORT_SYNTAX_ROWS && !row; i++) {
		const occ_reasoning_effort_syntax *r =
			&occ_reasoning_effort_syntax_table[i];

		if (r->style == style && !r->provider)
			row = r;
	}
	if (!row)
		return 0;
	n = occ_catalog_reasoning_efforts(m, &efforts);
	dflt = occ_catalog_reasoning_default(m, &type);
	/* The default effort of the table row is the model's catalog default
	 * when it is a level (an effort word), not a toggle or a budget. */
	if (!dflt || !type || strcmp(type, "effort"))
		dflt = NULL;
	out->row = row;
	out->response_field = occ_catalog_compat_note(m, style,
						      "reasoning_field");
	out->efforts = efforts;
	out->nefforts = n;
	out->default_effort = dflt;
	out->recommended_api = occ_catalog_recommended_api(m);
	return 1;
}

/* ---- occ_catalog_query_json：对外只读查询出口（文字端） ---- */

static int put_str(aik_json *o, const char *key, const char *val)
{
	aik_json *n;

	if (!val)
		return 0;
	n = aik_json_new_str(val);
	if (!n)
		return -1;
	if (aik_json_obj_put(o, key, n) < 0) {
		aik_json_free(n);
		return -1;
	}
	return 0;
}

static int put_int(aik_json *o, const char *key, long long v)
{
	aik_json *n = aik_json_new_int(v);

	if (!n)
		return -1;
	if (aik_json_obj_put(o, key, n) < 0) {
		aik_json_free(n);
		return -1;
	}
	return 0;
}

static int put_num(aik_json *o, const char *key, double v)
{
	aik_json *n = aik_json_new_num(v);

	if (!n)
		return -1;
	if (aik_json_obj_put(o, key, n) < 0) {
		aik_json_free(n);
		return -1;
	}
	return 0;
}

static int put_bool(aik_json *o, const char *key, int v)
{
	aik_json *n = aik_json_new_bool(v);

	if (!n)
		return -1;
	if (aik_json_obj_put(o, key, n) < 0) {
		aik_json_free(n);
		return -1;
	}
	return 0;
}

/* attach only; the caller frees `sub` when this fails */
static int put_node(aik_json *o, const char *key, aik_json *sub)
{
	return aik_json_obj_put(o, key, sub) < 0 ? -1 : 0;
}

static int push_str(aik_json *arr, const char *val)
{
	aik_json *n = aik_json_new_str(val);

	if (!n)
		return -1;
	if (aik_json_arr_push(arr, n) < 0) {
		aik_json_free(n);
		return -1;
	}
	return 0;
}

/* The reasoning object of the query reply: key order fixed (supported,
 * default, effort, toggle, budget), only the facts the snapshot gives. */
static aik_json *build_reasoning(const occ_catalog_model *m)
{
	const occ_catalog_caps *caps = m->caps;
	aik_json *r = aik_json_new_obj();

	if (!r)
		return NULL;
	if (put_bool(r, "supported", m->reasoning) != 0)
		goto fail;
	if (caps && caps->reasoning_default_type) {
		aik_json *d = aik_json_new_obj();
		int bad;

		if (!d)
			goto fail;
		bad = put_str(d, "type", caps->reasoning_default_type);
		if (!bad)
			bad = caps->reasoning_default_is_number ?
			      put_int(d, "value",
				      caps->reasoning_default_budget) :
			      caps->reasoning_default_is_bool ?
			      put_bool(d, "value",
				       caps->reasoning_default_bool) :
			      put_str(d, "value", caps->reasoning_default);
		if (!bad)
			bad = put_node(r, "default", d);
		if (bad) {
			aik_json_free(d);
			goto fail;
		}
	}
	if (caps && caps->nreasoning_efforts) {
		aik_json *e = aik_json_new_arr();
		size_t i;

		if (!e)
			goto fail;
		for (i = 0; i < caps->nreasoning_efforts; i++) {
			if (push_str(e, caps->reasoning_efforts[i]) != 0) {
				aik_json_free(e);
				goto fail;
			}
		}
		if (put_node(r, "effort", e) != 0) {
			aik_json_free(e);
			goto fail;
		}
	}
	if (caps && caps->reasoning_toggle >= 0 &&
	    put_bool(r, "toggle", caps->reasoning_toggle) != 0)
		goto fail;
	if (caps && (caps->reasoning_budget & 4)) {
		aik_json *b = aik_json_new_obj();
		int bad = 0;

		if (!b)
			goto fail;
		if (caps->reasoning_budget & 1)
			bad = put_int(b, "min", caps->reasoning_budget_min);
		if (!bad && (caps->reasoning_budget & 2))
			bad = put_int(b, "max", caps->reasoning_budget_max);
		if (!bad)
			bad = put_node(r, "budget", b);
		if (bad) {
			aik_json_free(b);
			goto fail;
		}
	}
	return r;
fail:
	aik_json_free(r);
	return NULL;
}

int occ_catalog_query_json(const occ_catalog *c, const char *provider,
			   const char *model, char *out, size_t cap)
{
	const occ_catalog_model *m = NULL;
	const occ_catalog_caps *caps;
	aik_json *o;
	char *dump = NULL;
	size_t dlen = 0, i;
	int rc = 0, st;

	if (!c || !model || !model[0] || !out || cap == 0)
		return -1;
	/* Resolution follows occ_catalog_price: exact id/canonical_id
	 * (provider narrows when given), then the exact display name. */
	m = occ_catalog_find(c, provider, model);
	if (!m) {
		for (i = 0; i < c->nmodels; i++) {
			if (ci_equal(c->models[i].name, model)) {
				m = &c->models[i];
				break;
			}
		}
	}
	if (!m)
		return 0;
	caps = m->caps;
	o = aik_json_new_obj();
	if (!o)
		return -1;
	if (!rc)
		rc = put_str(o, "provider", m->provider);
	if (!rc)
		rc = put_str(o, "id", m->id);
	if (!rc)
		rc = put_str(o, "canonical_id", m->canonical_id);
	if (!rc)
		rc = put_str(o, "name", m->name[0] ? m->name : m->id);
	if (!rc) {
		const char *t = (caps && caps->type[0]) ? caps->type :
				(m->is_chat ? "chat" : "decision");

		rc = put_str(o, "type", t);
	}
	if (!rc && caps && caps->status[0])
		rc = put_str(o, "status", caps->status);
	if (!rc && caps && caps->release_date[0])
		rc = put_str(o, "release_date", caps->release_date);
	if (!rc && (m->context_limit > 0 || m->max_output > 0 ||
		    (caps && caps->limit_input > 0))) {
		aik_json *l = aik_json_new_obj();

		if (!l) {
			rc = -1;
		} else {
			if (m->context_limit > 0)
				rc = put_int(l, "context", m->context_limit);
			if (!rc && m->max_output > 0)
				rc = put_int(l, "output", m->max_output);
			if (!rc && caps && caps->limit_input > 0)
				rc = put_int(l, "input", caps->limit_input);
			if (!rc)
				rc = put_node(o, "limit", l);
			if (rc)
				aik_json_free(l);
		}
	}
	if (!rc && caps && caps->input) {
		static const struct { int bit; const char *name; } kinds[] = {
			{ OCC_INPUT_TEXT, "text" },
			{ OCC_INPUT_IMAGE, "image" },
			{ OCC_INPUT_AUDIO, "audio" },
			{ OCC_INPUT_VIDEO, "video" },
			{ OCC_INPUT_PDF, "pdf" },
		};
		aik_json *a = aik_json_new_arr();
		size_t k;

		if (!a) {
			rc = -1;
		} else {
			for (k = 0; k < sizeof(kinds) / sizeof(kinds[0]) && !rc;
			     k++)
				if (caps->input & (unsigned)kinds[k].bit)
					rc = push_str(a, kinds[k].name);
			if (!rc)
				rc = put_node(o, "input", a);
			if (rc)
				aik_json_free(a);
		}
	}
	if (!rc)
		rc = put_bool(o, "tools", m->tools);
	if (!rc) {
		aik_json *r = build_reasoning(m);

		if (!r) {
			rc = -1;
		} else {
			rc = put_node(o, "reasoning", r);
			if (rc)
				aik_json_free(r);
		}
	}
	if (!rc && caps) {
		int n = 0;

		for (st = 0; st < OCC_API_STYLE_COUNT; st++)
			if (caps->api[st])
				n++;
		if (n) {
			aik_json *a = aik_json_new_obj();

			if (!a) {
				rc = -1;
			} else {
				for (st = 0; st < OCC_API_STYLE_COUNT && !rc;
				     st++)
					if (caps->api[st])
						rc = put_str(a,
							occ_catalog_api_name(
								(occ_api_style)st),
							caps->api[st]);
				if (!rc)
					rc = put_node(o, "api", a);
				if (rc)
					aik_json_free(a);
			}
		}
	}
	if (!rc && caps && caps->recommended_api)
		rc = put_str(o, "recommended_api", caps->recommended_api);
	if (!rc && caps) {
		int total = 0;

		for (st = 0; st < OCC_API_STYLE_COUNT; st++)
			total += (int)caps->ncompat[st];
		if (total) {
			aik_json *cj = aik_json_new_obj();

			if (!cj) {
				rc = -1;
			} else {
				for (st = 0; st < OCC_API_STYLE_COUNT && !rc;
				     st++) {
					aik_json *sobj;
					size_t k;

					if (!caps->ncompat[st])
						continue;
					sobj = aik_json_new_obj();
					if (!sobj) {
						rc = -1;
						break;
					}
					for (k = 0; k < caps->ncompat[st] && !rc;
					     k++) {
						const occ_catalog_note *note =
							&caps->compat[st][k];

						switch (note->type) {
						case OCC_NOTE_STR:
							rc = put_str(sobj,
							     note->key,
							     note->text);
							break;
						case OCC_NOTE_BOOL:
							rc = put_bool(sobj,
							     note->key,
							     note->integer != 0);
							break;
						case OCC_NOTE_INT:
							rc = put_int(sobj,
							     note->key,
							     note->integer);
							break;
						default:
							rc = put_num(sobj,
							     note->key,
							     note->number);
							break;
						}
					}
					if (!rc)
						rc = put_node(cj,
							occ_catalog_api_name(
								(occ_api_style)st),
							sobj);
					if (rc)
						aik_json_free(sobj);
				}
				if (!rc)
					rc = put_node(o, "compat", cj);
				if (rc)
					aik_json_free(cj);
			}
		}
	}
	if (rc) {
		aik_json_free(o);
		return -1;
	}
	if (aik_json_dump(o, &dump, &dlen) != 0 || !dump) {
		aik_json_free(o);
		return -1;
	}
	aik_json_free(o);
	if (dlen + 1 > cap) {
		free(dump);
		return -1;
	}
	memcpy(out, dump, dlen + 1);
	free(dump);
	return 1;
}
