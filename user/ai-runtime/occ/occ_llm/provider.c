/* SPDX-License-Identifier: GPL-2.0 */
/*
 * provider.c - occ provider 注册表（T9a1 最小读层 → T9a2 多 provider 正典）
 *
 * a1：[models.cloud] 单段读取（dtchat.c:1183-1233 式行扫描）。
 * a2：全文段扫描——[models.*] 槽位 + [provider.*] 引用段 + provider.toml
 * [providers] available 类型表；向导写辅助（原子写 + 600）。
 * 键值行语义与 a1 一致（key = "value"，# 后注释尾，值内引号截止）。
 *
 * 红线：api_key 只进内存（heap），本文件与调用方绝不 printf/log 它；
 * 释放前 memset 清零（不留堆残影）。
 */
#define _POSIX_C_SOURCE 200809L
#include "occ_provider.h"

#include <fcntl.h>
#include <sys/file.h>
#include <dirent.h>			/* P-2a：models.d 目录收集 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>			/* O-3：cfg_diag_add va_list */
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "occ_utf8.h"		/* E10②b：请求体出口 UTF-8 兜底净化 */

#include "occ_core/occ_lang.h"

const char *occ_protocol_name(occ_protocol p)
{
	switch (p) {
	case OCC_PROTO_OPENAI_COMPAT:
		return "openai_compatible";
	case OCC_PROTO_ANTHROPIC:
		return "anthropic";
	}
	return "unknown";
}

occ_protocol occ_protocol_from_type(const char *provider_type)
{
	if (!provider_type)
		return (occ_protocol)-1;
	if (!strcmp(provider_type, "openai_compatible") ||
	    !strcmp(provider_type, "openai"))
		return OCC_PROTO_OPENAI_COMPAT;
	if (!strcmp(provider_type, "anthropic") ||
	    !strcmp(provider_type, "anthropic_messages") ||
	    !strcmp(provider_type, "anthropic_compatible"))
		return OCC_PROTO_ANTHROPIC;
	return (occ_protocol)-1;
}

int occ_chat_url(char *buf, size_t buflen, occ_protocol proto,
		 const char *base_url)
{
	const char *path;
	size_t blen;
	int need_sep;

	if (!buf || buflen == 0 || !base_url || !*base_url)
		return -1;
	/* openai-chat.ts Endpoint.path("/chat/completions")；
	 * anthropic-messages.ts:39 PATH="/messages"（path 带前导 '/'，
	 * base 侧保证分隔符后去重） */
	path = (proto == OCC_PROTO_OPENAI_COMPAT) ?
		"/chat/completions" : "/messages";
	blen = strlen(base_url);
	need_sep = blen > 0 && base_url[blen - 1] != '/';
	if (blen + (size_t)need_sep + strlen(path + 1) + 1 > buflen)
		return -1;
	snprintf(buf, buflen, "%s%s%s", base_url, need_sep ? "/" : "", path + 1);
	return 0;
}

/*
 * occ_build_request - 协议分派 + E10②b 请求体出口 UTF-8 兜底净化。
 *
 * 覆盖面：system/messages（含工具结果回放——bash 坏字节的历史路径、
 * 其他工具、旧库回放）与 tools 定义一切入流字节。每个非法 UTF-8
 * 字节替换 U+FFFD（防服务端「invalid UTF-8」400 → 主会话 llm_fail
 * 死链）。合法请求字节零变化：occ_utf8_valid 全串预检通过即原缓冲
 * 直返（免拷贝——差分 62/62 红线双保险）；预检不过才净化重灌
 * （≤3× 增长）；oom 原样发出（净化尽力，不因分配失败阻断请求）。
 */
char *occ_build_request(const occ_llm_req *req, size_t *outlen)
{
	char *body;
	size_t blen = 0;

	if (!req)
		return NULL;
	if (req->proto == OCC_PROTO_OPENAI_COMPAT)
		body = occ_build_request_openai(req, &blen);
	else if (req->proto == OCC_PROTO_ANTHROPIC)
		body = occ_build_request_anthropic(req, &blen);
	else
		return NULL;
	if (!body)
		return NULL;
	if (!occ_utf8_valid(body, blen)) {
		char *clean = malloc(blen * 3 + 1);

		if (clean) {
			size_t n = occ_utf8_sanitize(body, blen, clean,
						     blen * 3 + 1);

			free(body);
			body = clean;
			blen = n;
		}
	}
	if (outlen)
		*outlen = blen;
	return body;
}

/* 模型 toml / provider 段这类输入都是小文本：上界 64MB（同
 * occ_core/revert.c rv_read 口径）。ftell 对目录桩会给出天文数字
 * （ext4 上实测返回 LONG_MAX），稀疏文件也能报出任意大的表观体量
 * ——拿它直接分配等于把本机文件的表观大小当真：消毒剂构建会因
 * 分配尺寸被中止，普通构建小体量时侥幸 NULL、大体量时真吃内存。
 * 超界/负数一律按不可读处理，调用方按「层不可读=跳过」收场。 */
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

/* 在 [models.cloud] 段内提取 key = "value"（首个命中；值去引号/注释尾） */
static char *toml_section_str(const char *txt, const char *section,
			      const char *key)
{
	const char *seg, *seg_end, *lp;
	size_t klen = strlen(key);
	char *out = NULL;

	seg = strstr(txt, section);
	if (!seg)
		return NULL;
	seg += strlen(section);
	seg_end = strchr(seg, '[');
	if (!seg_end)
		seg_end = seg + strlen(seg);
	lp = seg;
	while (lp < seg_end) {
		const char *le = memchr(lp, '\n', (size_t)(seg_end - lp));
		size_t ln = le ? (size_t)(le - lp) : (size_t)(seg_end - lp);
		size_t iv = 0, jv;

		while (iv < ln && (lp[iv] == ' ' || lp[iv] == '\t'))
			iv++;
		if (iv + klen <= ln && strncmp(lp + iv, key, klen) == 0) {
			jv = iv + klen;
			while (jv < ln && (lp[jv] == ' ' || lp[jv] == '\t'))
				jv++;
			if (jv < ln && lp[jv] == '=') {
				size_t vend;
				int q = 0;

				jv++;
				while (jv < ln && (lp[jv] == ' ' || lp[jv] == '\t'))
					jv++;
				if (jv < ln && (lp[jv] == '"' || lp[jv] == '\'')) {
					q = lp[jv];
					jv++;
				}
				vend = jv;
				while (vend < ln && lp[vend] != '#' &&
				       (q ? lp[vend] != (char)q : 1))
					vend++;
				out = malloc(vend - jv + 1);
				if (!out)
					return NULL;
				memcpy(out, lp + jv, vend - jv);
				out[vend - jv] = '\0';
				return out;
			}
		}
		if (!le)
			break;
		lp = le + 1;
	}
	return NULL;
}

static void set_str(char *dst, size_t dstlen, char *heap_val)
{
	if (!heap_val)
		return;
	snprintf(dst, dstlen, "%s", heap_val);
	free(heap_val);
}

int occ_provider_load_cloud(occ_provider *p, const char *toml_path)
{
	char *txt, *ptype, *burl, *model, *apikey;

	memset(p, 0, sizeof(*p));
	txt = read_file(toml_path, NULL);
	if (!txt)
		return -1;
	ptype = toml_section_str(txt, "[models.cloud]", "provider_type");
	burl = toml_section_str(txt, "[models.cloud]", "base_url");
	model = toml_section_str(txt, "[models.cloud]", "model_name");
	apikey = toml_section_str(txt, "[models.cloud]", "api_key");
	free(txt);
	if (!ptype) {
		free(burl);
		free(model);
		free(apikey);
		return -1;
	}
	p->proto = occ_protocol_from_type(ptype);
	free(ptype);
	if ((int)p->proto == -1) {
		free(burl);
		free(model);
		free(apikey);
		return -1;
	}
	snprintf(p->name, sizeof(p->name), "cloud");
	set_str(p->base_url, sizeof(p->base_url), burl);
	set_str(p->model, sizeof(p->model), model);
	if (apikey) {
		p->api_key = apikey;
	} else {
		p->api_key = calloc(1, 1);
		if (!p->api_key)
			return -1;
	}
	return 0;
}

void occ_provider_free(occ_provider *p)
{
	if (!p)
		return;
	if (p->api_key) {
		/* 清零后释放，密钥不留堆残影 */
		memset(p->api_key, 0, strlen(p->api_key));
		free(p->api_key);
	}
	memset(p, 0, sizeof(*p));
}

/* ======================================================================
 * T9a2：多 provider 正典读层 + 写辅助（OPENCODE-PLAN §2.3）
 * ====================================================================== */

#define TOML_SEC_NAME_MAX 128
#define TOML_MAX_SECS 256

struct toml_sec {
	char name[TOML_SEC_NAME_MAX];		/* 段名（[] 内原文） */
	size_t head_off;			/* 段头行行首字节偏移 */
	size_t seg_end;				/* 段末（最后行行尾之后或 EOF） */
};

/* 行首 [name] → 段头；命中填充 name_out 返回 0 */
static int toml_section_header(const char *line, size_t len,
			       char *name_out, size_t name_max)
{
	size_t i = 0, j;

	while (i < len && (line[i] == ' ' || line[i] == '\t'))
		i++;
	if (i >= len || line[i] != '[')
		return -1;
	i++;
	j = i;
	while (j < len && line[j] != ']' && line[j] != '#')
		j++;
	if (j >= len || line[j] != ']')
		return -1;
	while (j > i && (line[j - 1] == ' ' || line[j - 1] == '\t'))
		j--;
	if (j == i || j - i >= name_max)
		return -1;
	memcpy(name_out, line + i, j - i);
	name_out[j - i] = '\0';
	return 0;
}

/*
 * 全文 → 段表。seg_end 语义：每吸收一行推进到该行行尾 \n 后
 * （无 \n 的 EOF 行推进到文本末）；段整段字节范围 = [head_off, seg_end)。
 * 返回全文段头总数（超 TOML_MAX_SECS 截断——超出段仍计数但无记录，
 * 读层循环只遍历已记录段，写层保守拒收超限文件）。
 */
static size_t toml_split_sections(const char *txt, struct toml_sec *secs,
				  size_t max)
{
	size_t nsecs = 0, recorded = 0;
	const char *lp = txt;
	size_t cur = (size_t)-1;
	size_t pos = 0;

	while (txt[pos]) {
		const char *le = strchr(lp, '\n');
		size_t ln = le ? (size_t)(le - lp) : strlen(lp);
		size_t next = le ? (size_t)(le - txt) + 1 : strlen(txt);
		char name[TOML_SEC_NAME_MAX];

		if (toml_section_header(lp, ln, name, sizeof(name)) == 0) {
			if (recorded < max) {
				cur = recorded;
				snprintf(secs[cur].name,
					 sizeof(secs[cur].name), "%s", name);
				secs[cur].head_off = pos;
				secs[cur].seg_end = next;
				recorded++;
			} else {
				cur = (size_t)-1;
			}
			nsecs++;
		} else if (cur != (size_t)-1) {
			secs[cur].seg_end = next;
		}
		if (!le)
			break;
		pos = next;
		lp = le + 1;
	}
	return nsecs;
}

/* 段体（head_off 段头行之后）内提取 key = "value"；语义同 toml_section_str */
static char *toml_body_str(const char *txt, const struct toml_sec *s,
			   const char *key)
{
	/* 段体起点 = 段头行行尾之后 */
	const char *head_end = strchr(txt + s->head_off, '\n');
	const char *lp, *end;
	size_t klen = strlen(key);

	if (!head_end)
		return NULL;
	lp = head_end + 1;
	end = txt + s->seg_end;
	while (lp < end) {
		const char *le = memchr(lp, '\n', (size_t)(end - lp));
		size_t ln = le ? (size_t)(le - lp) : (size_t)(end - lp);
		size_t iv = 0, jv;

		while (iv < ln && (lp[iv] == ' ' || lp[iv] == '\t'))
			iv++;
		if (iv + klen <= ln && strncmp(lp + iv, key, klen) == 0) {
			jv = iv + klen;
			while (jv < ln && (lp[jv] == ' ' || lp[jv] == '\t'))
				jv++;
			if (jv < ln && lp[jv] == '=') {
				size_t vend;
				int q = 0;

				jv++;
				while (jv < ln && (lp[jv] == ' ' || lp[jv] == '\t'))
					jv++;
				if (jv < ln && (lp[jv] == '"' || lp[jv] == '\'')) {
					q = lp[jv];
					jv++;
				}
				vend = jv;
				while (vend < ln && lp[vend] != '#' &&
				       (q ? lp[vend] != (char)q : 1))
					vend++;
				{
					char *out = malloc(vend - jv + 1);
					if (!out)
						return NULL;
					memcpy(out, lp + jv, vend - jv);
					out[vend - jv] = '\0';
					return out;
				}
			}
		}
		if (!le)
			break;
		lp = le + 1;
	}
	return NULL;
}

static void heap_scrub_free(char **p)
{
	if (*p) {
		memset(*p, 0, strlen(*p));
		free(*p);
		*p = NULL;
	}
}

void occ_provider_config_init(occ_provider_config *cfg)
{
	if (!cfg)
		return;
	memset(cfg, 0, sizeof(*cfg));
}

void occ_provider_config_free(occ_provider_config *cfg)
{
	size_t i;

	if (!cfg)
		return;
	for (i = 0; i < cfg->nslots; i++)
		heap_scrub_free(&cfg->slots[i].api_key);
	free(cfg->slots);
	for (i = 0; i < cfg->nproviders; i++)
		heap_scrub_free(&cfg->providers[i].api_key);
	free(cfg->providers);
	memset(cfg, 0, sizeof(*cfg));
}

static int cfg_reserve(void **arr, size_t *cap, size_t need, size_t esz)
{
	if (need <= *cap)
		return 0;
	{
		size_t nc = *cap ? *cap * 2 : 8;
		void *na;

		while (nc < need)
			nc *= 2;
		na = realloc(*arr, nc * esz);
		if (!na)
			return -1;
		*arr = na;
		*cap = nc;
	}
	return 0;
}

/* O-3：被拒段诊断收集（人话一行；超上限只计 malformed 不丢进程） */
static void cfg_diag_add(occ_provider_config *cfg, const char *fmt, ...)
{
	va_list ap;

	if (!cfg || cfg->nslot_diag >= OCC_CFG_DIAG_MAX)
		return;
	va_start(ap, fmt);
	(void)vsnprintf(cfg->slot_diag[cfg->nslot_diag],
			OCC_CFG_DIAG_LEN, fmt, ap);
	va_end(ap);
	cfg->nslot_diag++;
}

static void parse_model_section(const char *txt, const struct toml_sec *s,
				occ_provider_config *cfg)
{
	occ_model_slot slot;
	char *v;
	int had_ptype = 0;			/* O-3：键在但值不识别=错值 */

	memset(&slot, 0, sizeof(slot));
	snprintf(slot.id, sizeof(slot.id), "%s", s->name + 7);
	slot.proto = (occ_protocol)-1;
	v = toml_body_str(txt, s, "provider");
	if (v) {
		snprintf(slot.provider_ref, sizeof(slot.provider_ref), "%s", v);
		free(v);
	}
	v = toml_body_str(txt, s, "provider_type");
	if (v) {
		had_ptype = 1;
		snprintf(slot.provider_type, sizeof(slot.provider_type), "%s", v);
		slot.proto = occ_protocol_from_type(slot.provider_type);
		free(v);
	}
	v = toml_body_str(txt, s, "base_url");
	if (v) {
		snprintf(slot.base_url, sizeof(slot.base_url), "%s", v);
		free(v);
	}
	/* B3（T9A3 §5.5 清欠）：direct 地址（forwarder 代理失效时的
	 * 直连兜底，槽位级覆盖 provider 段） */
	v = toml_body_str(txt, s, "direct_base_url");
	if (v) {
		snprintf(slot.direct_base_url, sizeof(slot.direct_base_url),
			 "%s", v);
		free(v);
	}
	v = toml_body_str(txt, s, "model_name");
	if (!v)
		v = toml_body_str(txt, s, "model");
	if (v) {
		snprintf(slot.model, sizeof(slot.model), "%s", v);
		free(v);
	}
	slot.api_key = toml_body_str(txt, s, "api_key");
	if ((int)slot.proto == -1 && !slot.provider_ref[0]) {
		/* 无类型无引用 → 坏段（容错跳过计数）。O-3：不再无声——
		 * 逐段留诊断（缺键/错值分说；键名拼错如 ptype/model 名错
		 * 均落此分支），load_all 收尾统一 stderr。 */
		if (had_ptype)
			cfg_diag_add(cfg,
				     L_("model.toml: [models.%s] provider_type "
				       "值无法识别（%.32s；期望 "
				       "provider_type/model_name/base_url/"
				       "api_key）——该模型未列入"),
				     s->name + 7, slot.provider_type);
		else
			cfg_diag_add(cfg,
				     L_("model.toml: [models.%s] 缺 "
				       "provider_type（期望 provider_type/"
				       "model_name/base_url/api_key）——"
				       "该模型未列入"),
				     s->name + 7);
		heap_scrub_free(&slot.api_key);
		cfg->malformed++;
		return;
	}
	if (cfg_reserve((void **)&cfg->slots, &cfg->slots_cap,
			cfg->nslots + 1, sizeof(*cfg->slots)) < 0) {
		heap_scrub_free(&slot.api_key);
		return;
	}
	cfg->slots[cfg->nslots++] = slot;
}

static void parse_provider_section(const char *txt, const struct toml_sec *s,
				   occ_provider_config *cfg)
{
	occ_provider_def def;
	char *v;

	memset(&def, 0, sizeof(def));
	snprintf(def.name, sizeof(def.name), "%s", s->name + 9);
	v = toml_body_str(txt, s, "type");
	if (v) {
		snprintf(def.type, sizeof(def.type), "%s", v);
		free(v);
	} else {
		snprintf(def.type, sizeof(def.type), "openai_compatible");
	}
	def.proto = occ_protocol_from_type(def.type);
	if ((int)def.proto == -1)
		def.proto = OCC_PROTO_OPENAI_COMPAT;	/* 未知类型容错 */
	v = toml_body_str(txt, s, "base_url");
	if (v) {
		snprintf(def.base_url, sizeof(def.base_url), "%s", v);
		free(v);
	}
	v = toml_body_str(txt, s, "direct_base_url");
	if (v) {
		snprintf(def.direct_base_url, sizeof(def.direct_base_url),
			 "%s", v);
		free(v);
	}
	def.api_key = toml_body_str(txt, s, "key");
	if (!def.api_key)
		def.api_key = toml_body_str(txt, s, "api_key");
	if (cfg_reserve((void **)&cfg->providers, &cfg->providers_cap,
			cfg->nproviders + 1, sizeof(*cfg->providers)) < 0) {
		heap_scrub_free(&def.api_key);
		return;
	}
	cfg->providers[cfg->nproviders++] = def;
}

/* provider.toml [providers] 的 available = ["a","b"] → 类型表 */
static void parse_available(const char *txt, const struct toml_sec *s,
			    occ_provider_config *cfg)
{
	char *raw = toml_body_str(txt, s, "available");
	const char *p;

	if (!raw)
		return;
	p = raw;
	while (*p && cfg->navailable < 16) {
		const char *q1 = strchr(p, '"');
		const char *q2;
		size_t len;

		if (!q1)
			break;
		q2 = strchr(q1 + 1, '"');
		if (!q2)
			break;
		len = (size_t)(q2 - q1 - 1);
		if (len > 0 && len < sizeof(cfg->available_types[0])) {
			memcpy(cfg->available_types[cfg->navailable],
			       q1 + 1, len);
			cfg->available_types[cfg->navailable][len] = '\0';
			cfg->navailable++;
		}
		p = q2 + 1;
	}
	memset(raw, 0, strlen(raw));
	free(raw);
}

/*
 * 顶层 model = "<slot>" 兼容形（[default].model 缺失时的兜底；LT-BUG-011）：
 * 命中写 cfg->selector，未命中留空。只认首个 model 键；model_name 等前缀
 * 键不误吃；引号值（TOML 字符串）才收，裸值不认（选择器留空走缺省链）。
 */
static void parse_top_selector(const char *txt, occ_provider_config *cfg)
{
	const char *lp = txt;

	cfg->selector[0] = '\0';
	while (*lp) {
		const char *le = strchr(lp, '\n');
		size_t ln = le ? (size_t)(le - lp) : strlen(lp);
		size_t k = 0;

		while (k < ln && (lp[k] == ' ' || lp[k] == '\t'))
			k++;
		if (k < ln && lp[k] == '[')
			break;		/* 首个节头：顶层结束 */
		if (k < ln && lp[k] != '#' && ln - k >= 6 &&
		    !strncmp(lp + k, "model", 5) &&
		    (lp[k + 5] == ' ' || lp[k + 5] == '\t' ||
		     lp[k + 5] == '=')) {
			const char *eq = memchr(lp + k, '=', ln - k);

			if (eq) {
				const char *v = eq + 1;
				const char *end = lp + ln;

				while (v < end && (*v == ' ' || *v == '\t'))
					v++;
				if (v < end && (*v == '"' || *v == '\'')) {
					const char *vs;
					char q = *v++;

					vs = v;
					while (v < end && *v != q)
						v++;
					if (v > vs &&
					    (size_t)(v - vs) <
						    sizeof(cfg->selector)) {
						memcpy(cfg->selector, vs,
						       (size_t)(v - vs));
						cfg->selector[v - vs] = '\0';
					}
				}
			}
			return;		/* 顶层 model 只认首个 */
		}
		lp = le ? le + 1 : lp + ln;
	}
}

/* 单文件解析主体（P-2a 抽出供链式加载复用；不 init cfg、不读
 * provider.toml、不打诊断——调用方收口）。成功 0；不可读/超限 -1。 */
static int parse_model_toml_into(occ_provider_config *cfg, const char *path)
{
	char *txt;
	struct toml_sec secs[TOML_MAX_SECS];
	size_t nsecs, i;

	txt = read_file(path, NULL);
	if (!txt)
		return -1;
	{
		/* 选择器正典：[default].model（config_manager/shell model
		 * switch 同源）→ 顶层 model=（兼容旧形）。LT-BUG-011。 */
		char *sel = toml_section_str(txt, "[default]", "model");

		if (sel) {
			snprintf(cfg->selector, sizeof(cfg->selector), "%s",
				 sel);
			free(sel);
		} else {
			parse_top_selector(txt, cfg);
		}
	}
	nsecs = toml_split_sections(txt, secs, TOML_MAX_SECS);
	if (nsecs > TOML_MAX_SECS) {
		/* 超限文件拒收（写层保持可预测） */
		free(txt);
		return -1;
	}
	for (i = 0; i < nsecs; i++) {
		if (!strncmp(secs[i].name, "models.", 7) && secs[i].name[7])
			parse_model_section(txt, &secs[i], cfg);
		else if (!strncmp(secs[i].name, "provider.", 9) &&
			 secs[i].name[9])
			parse_provider_section(txt, &secs[i], cfg);
	}
	free(txt);
	return 0;
}

/* provider.toml 类型表（load_all/load_chain 收口共用） */
static void load_provider_types(occ_provider_config *cfg,
				const char *provider_toml)
{
	if (provider_toml) {
		char *ptxt = read_file(provider_toml, NULL);

		if (ptxt) {
			struct toml_sec psecs[64];
			size_t np = toml_split_sections(ptxt, psecs, 64);
			size_t j;

			if (np <= 64)
				for (j = 0; j < np; j++)
					if (!strcmp(psecs[j].name, "providers"))
						parse_available(ptxt, &psecs[j],
								cfg);
			free(ptxt);
		}
		/* provider.toml 缺/坏 → 类型表空（不影响模型槽位） */
	}
}

/* O-3（LT-1 踩坑）：被拒段诊断收口——逐条 stderr 人话告警（headless/
 * TUI 同源；TUI 侧另取首条进 notice，见 occ.c）。合法段零条零输出。 */
static void diag_print(const occ_provider_config *cfg)
{
	size_t i;

	for (i = 0; i < cfg->nslot_diag; i++)
		fprintf(stderr, "%s\n", cfg->slot_diag[i]);
}

int occ_provider_load_all(occ_provider_config *cfg, const char *model_toml,
			  const char *provider_toml)
{
	if (!cfg || !model_toml)
		return -1;
	occ_provider_config_init(cfg);
	if (parse_model_toml_into(cfg, model_toml) != 0)
		return -1;
	load_provider_types(cfg, provider_toml);
	diag_print(cfg);
	return 0;
}

/* ---- P-2a 多用户：三层查找链（读面） ---- */

/* 后层并入前层：槽位/引用段按 id/name 覆盖（api_key 所有权移交，
 * 旧值净化释放）；类型表追加去重；选择器后层非空才覆盖；诊断/
 * malformed 累加。 */
static void chain_merge_cfg(occ_provider_config *dst,
			    occ_provider_config *src)
{
	size_t i, j;

	for (i = 0; i < src->nslots; i++) {
		occ_model_slot *s = &src->slots[i];

		for (j = 0; j < dst->nslots; j++)
			if (!strcmp(dst->slots[j].id, s->id))
				break;
		if (j < dst->nslots) {
			heap_scrub_free(&dst->slots[j].api_key);
			dst->slots[j] = *s;
		} else {
			if (cfg_reserve((void **)&dst->slots,
					&dst->slots_cap, dst->nslots + 1,
					sizeof(*s)) != 0)
				continue;	/* 内存穷：丢该槽不炸 */
			dst->slots[dst->nslots++] = *s;
		}
		s->api_key = NULL;		/* 所有权移交 dst */
	}
	for (i = 0; i < src->nproviders; i++) {
		occ_provider_def *d = &src->providers[i];

		for (j = 0; j < dst->nproviders; j++)
			if (!strcmp(dst->providers[j].name, d->name))
				break;
		if (j < dst->nproviders) {
			heap_scrub_free(&dst->providers[j].api_key);
			dst->providers[j] = *d;
		} else {
			if (cfg_reserve((void **)&dst->providers,
					&dst->providers_cap,
					dst->nproviders + 1,
					sizeof(*d)) != 0)
				continue;
			dst->providers[dst->nproviders++] = *d;
		}
		d->api_key = NULL;
	}
	for (i = 0; i < src->navailable; i++) {
		for (j = 0; j < dst->navailable; j++)
			if (!strcmp(dst->available_types[j],
				    src->available_types[i]))
				break;
		if (j == dst->navailable &&
		    dst->navailable < sizeof(dst->available_types) /
				      sizeof(dst->available_types[0]))
			snprintf(dst->available_types[dst->navailable++],
				 sizeof(dst->available_types[0]), "%s",
				 src->available_types[i]);
	}
	if (src->selector[0])
		snprintf(dst->selector, sizeof(dst->selector), "%s",
			 src->selector);
	dst->malformed += src->malformed;
	for (i = 0; i < src->nslot_diag; i++) {
		if (dst->nslot_diag >= OCC_CFG_DIAG_MAX)
			break;
		snprintf(dst->slot_diag[dst->nslot_diag],
			 OCC_CFG_DIAG_LEN, "%s", src->slot_diag[i]);
		dst->nslot_diag++;
	}
}

int occ_provider_load_chain(occ_provider_config *cfg,
			    const char *const *paths, size_t npaths,
			    const char *provider_toml)
{
	size_t k;
	int any = 0;

	if (!cfg)
		return -1;
	occ_provider_config_init(cfg);
	for (k = 0; k < npaths; k++) {
		occ_provider_config tmp;

		if (!paths[k] || !paths[k][0])
			continue;
		occ_provider_config_init(&tmp);
		if (parse_model_toml_into(&tmp, paths[k]) == 0) {
			chain_merge_cfg(cfg, &tmp);
			any = 1;
		} else if (access(paths[k], F_OK) == 0) {
			/* 文件在却读不出/超限：一行人话告警后跳过该层
			 * （缺文件=正常缺层，静默——诚实降级不噪） */
			fprintf(stderr,
				L_("occ: models 层不可读，已跳过（%s）\n"),
				paths[k]);
		}
		occ_provider_config_free(&tmp);
	}
	if (!any)
		return -1;
	load_provider_types(cfg, provider_toml);
	diag_print(cfg);
	return 0;
}

/* 系统层目录收集：*.toml 非点文件，文件名序（strcmp 全序=alphasort
 * 语义）。返回写入 bufs 的层数（≤maxb；越界文件截断不炸）。 */
static size_t modelsd_collect(const char *dir,
			      char (*bufs)[OCC_MODELS_D_PATH], size_t maxb)
{
	DIR *d;
	struct dirent *e;
	char *names[OCC_MODELS_D_MAX];
	size_t n = 0, i, j;

	d = opendir(dir);
	if (!d)
		return 0;
	while ((e = readdir(d)) != NULL) {
		const char *dn = e->d_name;
		size_t dl = strlen(dn);

		if (dn[0] == '.' || dl < 6 ||
		    strcmp(dn + dl - 5, ".toml") != 0)
			continue;
		if (n < OCC_MODELS_D_MAX)
			names[n++] = strdup(dn);
	}
	closedir(d);
	/* 插入序（n≤OCC_MODELS_D_MAX 小表直插，免 qsort 依赖） */
	for (i = 1; i < n; i++) {
		char *key = names[i];

		for (j = i; j > 0 && strcmp(names[j - 1], key) > 0; j--)
			names[j] = names[j - 1];
		names[j] = key;
	}
	for (i = 0; i < n && i < maxb; i++)
		snprintf(bufs[i], OCC_MODELS_D_PATH, "%s/%s", dir, names[i]);
	for (i = 0; i < n; i++)
		free(names[i]);
	return n < maxb ? n : maxb;
}

int occ_provider_load_user_system(occ_provider_config *cfg,
				  const char *env_toml,
				  const char *user_toml,
				  const char *sys_dir,
				  const char *provider_toml)
{
	char bufs[OCC_MODELS_D_MAX][OCC_MODELS_D_PATH];
	const char *paths[OCC_MODELS_D_MAX + 1];
	size_t n = 0, k;

	/* env 显式=单文件老语义（最高优先，整链旁路——语义不变） */
	if (env_toml && env_toml[0])
		return occ_provider_load_all(cfg, env_toml, provider_toml);
	if (sys_dir && sys_dir[0])
		n = modelsd_collect(sys_dir, bufs, OCC_MODELS_D_MAX);
	for (k = 0; k < n; k++)
		paths[k] = bufs[k];
	if (user_toml && user_toml[0])
		paths[n++] = user_toml;		/* 用户层最后=覆盖系统层 */
	return occ_provider_load_chain(cfg, paths, n, provider_toml);
}

const char *occ_provider_default_slot(const occ_provider_config *cfg)
{
	size_t i;

	if (!cfg)
		return NULL;
	if (cfg->selector[0]) {
		for (i = 0; i < cfg->nslots; i++)
			if (!strcmp(cfg->slots[i].id, cfg->selector))
				return cfg->slots[i].id;
		return NULL;	/* 选择器悬空：不静默兜底（人话错由调用方报） */
	}
	for (i = 0; i < cfg->nslots; i++)
		if (!strcmp(cfg->slots[i].id, "cloud"))
			return cfg->slots[i].id;
	return cfg->nslots ? cfg->slots[0].id : NULL;
}

/*
 * occ_provider_validate_url - B3（T9A3 §5.5）：provider 地址人话校验。
 * 通过返回 0；不通过 -1 且 err 写人话（截断安全）。规则：
 *   - 必须以 http:// 或 https:// 开头（大小写敏感——scheme 小写正典）
 *   - scheme 后非空（有主机名）
 *   - 全程无 ASCII 控制字符/空格/引号（防 TOML 值截断/注入）
 */
int occ_provider_validate_url(const char *url, char *err, size_t errlen)
{
	size_t i, slen;
	const char *scheme = NULL;

	if (!err || errlen == 0)
		return -1;
	err[0] = '\0';
	if (!url || !url[0]) {
		snprintf(err, errlen, "%s", L_("地址为空"));
		return -1;
	}
	if (!strncmp(url, "http://", 7))
		scheme = "http://";
	else if (!strncmp(url, "https://", 8))
		scheme = "https://";
	if (!scheme) {
		snprintf(err, errlen,
			 L_("地址必须以 http:// 或 https:// 开头（当前开头 24 字符：%.24s）"),
			 url);
		return -1;
	}
	if (!url[strlen(scheme)]) {
		snprintf(err, errlen, L_("scheme 后为空（缺主机名）：%s"), url);
		return -1;
	}
	slen = strlen(url);
	for (i = 0; i < slen; i++) {
		unsigned char c = (unsigned char)url[i];

		if (c < 0x21 || c == 0x7f || c == '"' || c == '\'') {
			snprintf(err, errlen,
				 L_("地址含非法字符（第 %zu 字节，ASCII 0x%02x）"),
				 i + 1, c);
			return -1;
		}
	}
	return 0;
}

int occ_provider_resolve(const occ_provider_config *cfg, const char *slot_id,
			 occ_provider *out)
{
	return occ_provider_resolve_ex(cfg, slot_id, out, NULL, 0);
}

/*
 * occ_provider_resolve_ex - B3：resolve + 人话报错（err 可 NULL=不要
 * 详情；resolve 失败时 out 已清零、无泄漏）。校验面：base_url 必填
 * 合法；direct_base_url 选填但给值必须合法（B3 conf 校验门）。
 */
int occ_provider_resolve_ex(const occ_provider_config *cfg, const char *slot_id,
			    occ_provider *out, char *err, size_t errlen)
{
	size_t i;
	const occ_model_slot *slot = NULL;
	const occ_provider_def *def = NULL;
	char verr[192];

	if (!err || errlen == 0) {
		err = NULL;
		errlen = 0;
	} else {
		err[0] = '\0';
	}
	if (!cfg || !slot_id || !out) {
		if (err)
			snprintf(err, errlen, "%s", L_("内部错误：参数为空"));
		return -1;
	}
	for (i = 0; i < cfg->nslots; i++)
		if (!strcmp(cfg->slots[i].id, slot_id)) {
			slot = &cfg->slots[i];
			break;
		}
	if (!slot) {
		if (err)
			snprintf(err, errlen,
				 L_("model.toml 无 [models.%s] 槽位（可用槽位 %zu 个）"),
				 slot_id, cfg->nslots);
		return -1;
	}
	if (slot->provider_ref[0]) {
		for (i = 0; i < cfg->nproviders; i++)
			if (!strcmp(cfg->providers[i].name,
				    slot->provider_ref)) {
				def = &cfg->providers[i];
				break;
			}
		if (!def) {
			if (err)
				snprintf(err, errlen,
					 L_("[models.%s] 引用的 [provider.%s] 段不存在"),
					 slot->id, slot->provider_ref);
			return -1;	/* 引用目标不存在 */
		}
	}
	memset(out, 0, sizeof(*out));
	snprintf(out->name, sizeof(out->name), "%s", slot->id);
	out->proto = (int)slot->proto != -1 ? slot->proto :
		    (def ? def->proto : OCC_PROTO_OPENAI_COMPAT);
	if (slot->base_url[0])
		snprintf(out->base_url, sizeof(out->base_url), "%s",
			 slot->base_url);
	else if (def && def->base_url[0])
		snprintf(out->base_url, sizeof(out->base_url), "%s",
			 def->base_url);
	if (!out->base_url[0]) {
		if (err)
			snprintf(err, errlen,
				 L_("[models.%s] 无 base_url（直填式缺键，或引用的 [provider.%s] 段也未给）"),
				 slot->id, slot->provider_ref[0] ?
				 slot->provider_ref : "-");
		return -1;
	}
	if (occ_provider_validate_url(out->base_url, verr, sizeof(verr))) {
		if (err)
			snprintf(err, errlen,
				 L_("[models.%s] base_url 非法：%s"), slot->id,
				 verr);
		return -1;
	}
	/* B3：direct 地址——槽位级覆盖 provider 段；给值必须过校验 */
	if (slot->direct_base_url[0])
		snprintf(out->direct_base_url,
			 sizeof(out->direct_base_url), "%s",
			 slot->direct_base_url);
	else if (def && def->direct_base_url[0])
		snprintf(out->direct_base_url,
			 sizeof(out->direct_base_url), "%s",
			 def->direct_base_url);
	if (out->direct_base_url[0] &&
	    occ_provider_validate_url(out->direct_base_url, verr,
				      sizeof(verr))) {
		if (err)
			snprintf(err, errlen,
				 L_("[models.%s] direct_base_url 非法：%s"),
				 slot->id, verr);
		out->direct_base_url[0] = '\0';
		return -1;
	}
	if (slot->model[0])
		snprintf(out->model, sizeof(out->model), "%s", slot->model);
	else if (def && def->base_url[0])
		snprintf(out->model, sizeof(out->model), "%s", def->name);
	/* key：槽位优先，其次 provider 段（红线性拷贝，不落日志） */
	if (slot->api_key && slot->api_key[0])
		out->api_key = strdup(slot->api_key);
	else if (def && def->api_key && def->api_key[0])
		out->api_key = strdup(def->api_key);
	else
		out->api_key = calloc(1, 1);
	if (!out->api_key) {
		if (err)
			snprintf(err, errlen, "%s", L_("内存不足（key 拷贝）"));
		return -1;
	}
	return 0;
}

/* ---- 写辅助（向导；原子写 + 600） ---- */

static char *render_slot_section(const occ_model_slot *slot)
{
	size_t cap = 512 + (slot->api_key ? strlen(slot->api_key) : 0);
	char *buf = malloc(cap);
	int n;

	if (!buf)
		return NULL;
	n = snprintf(buf, cap, "[models.%s]\n", slot->id);
	n += snprintf(buf + n, cap - n, "provider_type = \"%s\"\n",
		      slot->provider_type[0] ? slot->provider_type :
		      occ_protocol_name(slot->proto));
	if (slot->provider_ref[0])
		n += snprintf(buf + n, cap - n, "provider = \"%s\"\n",
			      slot->provider_ref);
	if (slot->base_url[0])
		n += snprintf(buf + n, cap - n, "base_url = \"%s\"\n",
			      slot->base_url);
	if (slot->direct_base_url[0])
		n += snprintf(buf + n, cap - n,
			      "direct_base_url = \"%s\"\n",
			      slot->direct_base_url);
	if (slot->model[0])
		n += snprintf(buf + n, cap - n, "model_name = \"%s\"\n",
			      slot->model);
	if (slot->api_key && slot->api_key[0])
		n += snprintf(buf + n, cap - n, "api_key = \"%s\"\n",
			      slot->api_key);
	if (n < 0 || (size_t)n >= cap) {
		free(buf);
		return NULL;
	}
	return buf;
}

static char *render_provider_section(const occ_provider_def *def)
{
	size_t cap = 512 + (def->api_key ? strlen(def->api_key) : 0);
	char *buf = malloc(cap);
	int n;

	if (!buf)
		return NULL;
	n = snprintf(buf, cap, "[provider.%s]\n", def->name);
	n += snprintf(buf + n, cap - n, "type = \"%s\"\n", def->type);
	if (def->base_url[0])
		n += snprintf(buf + n, cap - n, "base_url = \"%s\"\n",
			      def->base_url);
	if (def->direct_base_url[0])
		n += snprintf(buf + n, cap - n,
			      "direct_base_url = \"%s\"\n",
			      def->direct_base_url);
	if (def->api_key && def->api_key[0])
		n += snprintf(buf + n, cap - n, "key = \"%s\"\n",
			      def->api_key);
	if (n < 0 || (size_t)n >= cap) {
		free(buf);
		return NULL;
	}
	return buf;
}

/* 值含引号/反斜杠/换行 → 拒收（向导输入为裸 key/URL）。
 * P-37 注记：\n/\r 拒收即多行粘贴防线——api_key 含换行/串口 \r 的
 * 值在此整段拒绝，model.toml 结构不可能被多行碎片破坏；onboarding
 * 侧同位防线见 cmd_onboarding.c（裁边+含空白拒收重输）。 */
static int value_safe(const char *v)
{
	for (; v && *v; v++)
		if (*v == '"' || *v == '\\' || *v == '\n' || *v == '\r')
			return 0;
	return 1;
}

static int slot_values_safe(const occ_model_slot *s)
{
	return value_safe(s->id) && value_safe(s->provider_type) &&
	       value_safe(s->provider_ref) && value_safe(s->base_url) &&
	       value_safe(s->model) && value_safe(s->api_key) &&
	       value_safe(s->direct_base_url);	/* B3 */
}

static int def_values_safe(const occ_provider_def *d)
{
	return value_safe(d->name) && value_safe(d->type) &&
	       value_safe(d->base_url) && value_safe(d->api_key) &&
	       value_safe(d->direct_base_url);	/* B3 */
}

/*
 * 段替换核心：读原文件（不存在=新建）→ 同名段整段替换（无则文件尾
 * 追加）→ 0600 临时文件写入并刷盘 → rename。section_text 为完整
 * 段文本（"[name]\n" + 键值行，行尾 \n）。
 * 「在而读不了」（体量超界/权限错/读半途失败）与「不存在」是两回事：
 * 前者如实失败、原文件一个字节不动——把 NULL 一律当不存在会把原有
 * 配置静默重写成只剩新段。
 */
static int toml_replace_section_unlocked(const char *toml_path, const char *sec_name,
				const char *section_text)
{
	char *txt = NULL;
	size_t txtlen = 0;
	struct toml_sec secs[TOML_MAX_SECS];
	size_t nsecs = 0, i, root_end = 0;
	char *out;
	size_t out_cap, out_len = 0;
	char tmp_path[1024];
	FILE *f;
	int fd, n, failed;
	int replaced = 0;

	txt = read_file(toml_path, &txtlen);
	if (!txt && access(toml_path, F_OK) == 0)
		return -1;		/* 在而读不了：如实失败，不动原文件 */
	if (txt) {
		nsecs = toml_split_sections(txt, secs, TOML_MAX_SECS);
		if (nsecs > TOML_MAX_SECS) {
			free(txt);
			return -1;
		}
	}
	out_cap = (txt ? txtlen : 0) + strlen(section_text) + 64;
	out = malloc(out_cap);
	if (!out) {
		free(txt);
		return -1;
	}
	/* 根区（首个段头行之前）原样保留 */
	if (nsecs)
		root_end = secs[0].head_off;
	else if (txt)
		root_end = txtlen;
	if (root_end > out_cap - 1)
		root_end = out_cap - 1;
	if (root_end) {
		memcpy(out, txt, root_end);
		out_len = root_end;
	}
	for (i = 0; i < nsecs; i++) {
		size_t seg_start = secs[i].head_off;
		size_t seg_end = secs[i].seg_end;
		size_t need;

		if (seg_end > txtlen)
			seg_end = txtlen;
		if (!strcmp(secs[i].name, sec_name)) {
			need = strlen(section_text) + 1;
			if (out_len + need > out_cap)
				goto oom;
			memcpy(out + out_len, section_text,
			       strlen(section_text));
			out_len += strlen(section_text);
			if (out_len && out[out_len - 1] != '\n')
				out[out_len++] = '\n';
			replaced = 1;
			continue;
		}
		need = (seg_end - seg_start) + 1;
		if (out_len + need > out_cap)
			goto oom;
		memcpy(out + out_len, txt + seg_start, seg_end - seg_start);
		out_len += seg_end - seg_start;
		if (out_len && out[out_len - 1] != '\n')
			out[out_len++] = '\n';
	}
	if (!replaced) {
		size_t need = strlen(section_text) + 1;

		if (out_len + need > out_cap)
			goto oom;
		if (out_len && out[out_len - 1] != '\n')
			out[out_len++] = '\n';
		memcpy(out + out_len, section_text, strlen(section_text));
		out_len += strlen(section_text);
		if (out[out_len - 1] != '\n')
			out[out_len++] = '\n';
	}
	free(txt);

	n = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.XXXXXX", toml_path);
	if (n <= 0 || (size_t)n >= sizeof(tmp_path) || (fd = mkstemp(tmp_path)) < 0) {
		free(out);
		return -1;
	}
	f = fdopen(fd, "w");
	if (!f) {
		close(fd);
		unlink(tmp_path);
		free(out);
		return -1;
	}
	failed = fwrite(out, 1, out_len, f) != out_len || fflush(f) || fsync(fd);
	if (fclose(f))
		failed = 1;
	free(out);
	if (failed || rename(tmp_path, toml_path)) {
		unlink(tmp_path);
		return -1;
	}
	return 0;
oom:
	free(txt);
	free(out);
	return -1;
}

int occ_provider_toml_lock(const char *path)
{
	struct stat st;
	char lock_path[1024];
	int n = snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
	int fd;

	if (n <= 0 || (size_t)n >= sizeof(lock_path))
		return -1;
	fd = open(lock_path, O_RDONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_uid != getuid() ||
	    (st.st_mode & 0077) || flock(fd, LOCK_EX | LOCK_NB)) {
		close(fd);
		return -1;
	}
	return fd;
}

static int toml_replace_section(const char *path, const char *name, const char *section)
{
	int lock = occ_provider_toml_lock(path);

	if (lock < 0)
		return -1;
	int rc = toml_replace_section_unlocked(path, name, section);

	close(lock);
	return rc;
}

/* ---- B2 §4.3：槽位删除 / 默认槽位管理（任意 id，不再受 [a-z_]+ 限制） ----
 *
 * 三个 API 共用 add_slot 的写安全：同路径 .lock 独占锁 → 0600 临时文件
 * （mkstemp）→ fsync → 原子 rename；失败只 unlink 临时文件，原文件不动。
 * 与 add_slot 不同，这里的 id 只作为既有段名/默认值匹配，不要求小写
 * 字母下划线：数字/连字符/下划线/字母均接受。
 */

static void toml_set_err(char *err, size_t errlen, const char *fmt, ...)
{
	va_list ap;

	if (!err || errlen == 0)
		return;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

/* 槽位 id 用作段名/默认值时必须安全：拒绝会破坏 TOML 结构或注释面的
 * 字节（引号/反斜杠/换行/控制字符/] [ #）。 */
static int toml_slot_id_valid(const char *slot_id, char *err, size_t errlen)
{
	size_t i, n;

	if (!slot_id || !slot_id[0]) {
		toml_set_err(err, errlen, "%s", L_("槽位 id 为空"));
		return -1;
	}
	n = strlen(slot_id);
	if (n + 7 >= TOML_SEC_NAME_MAX) {
		toml_set_err(err, errlen,
			     L_("槽位 id 过长（%zu 字节；上限 %d）"), n,
			     TOML_SEC_NAME_MAX - 8);
		return -1;
	}
	for (i = 0; i < n; i++) {
		unsigned char c = (unsigned char)slot_id[i];

		if (c < 0x20 || c == 0x7f || c == ']' || c == '[' ||
		    c == '#' || c == '"' || c == '\\') {
			toml_set_err(err, errlen,
				     L_("槽位 id 含非法字符（第 %zu 字节 0x%02x）"),
				     i + 1, c);
			return -1;
		}
	}
	return 0;
}

/* 行是否形如 model = "<value>"（单/双引号/裸值/尾注释均识别）；命中
 * 写值指针/长度返回 1。键名必须恰为 model（model_name 等不误吃）。 */
static int toml_line_model(const char *line, size_t len,
			   const char **val, size_t *vlen)
{
	size_t i = 0, j, start, end;
	int quote = 0;

	while (i < len && (line[i] == ' ' || line[i] == '\t'))
		i++;
	if (i + 5 > len || strncmp(line + i, "model", 5))
		return 0;
	j = i + 5;
	while (j < len && (line[j] == ' ' || line[j] == '\t'))
		j++;
	if (j >= len || line[j] != '=')
		return 0;
	j++;
	while (j < len && (line[j] == ' ' || line[j] == '\t'))
		j++;
	if (j < len && (line[j] == '"' || line[j] == '\''))
		quote = line[j++];
	start = j;
	if (quote) {
		while (j < len && line[j] != (char)quote)
			j++;
	} else {
		while (j < len && line[j] != '#' && line[j] != ' ' &&
		       line[j] != '\t')
			j++;
	}
	end = j;
	*val = line + start;
	*vlen = end - start;
	return 1;
}

static int toml_append(char *out, size_t cap, size_t *used,
		       const char *src, size_t n)
{
	if (n > cap - 1 - *used)
		return -1;
	memcpy(out + *used, src, n);
	*used += n;
	out[*used] = '\0';
	return 0;
}

/* 逐行拷贝 [start,end)；drop 时跳过 model 键（any=任意值；否则只跳过
 * 值等于 slot_id 的行）。命中删除置 *changed。 */
static int toml_filter_model_lines(char *out, size_t cap, size_t *used,
				   const char *start, const char *end,
				   const char *slot_id, int any, int *changed)
{
	const char *lp = start;

	while (lp < end) {
		const char *le = memchr(lp, '\n', (size_t)(end - lp));
		const char *next = le ? le + 1 : end;
		size_t ln = le ? (size_t)(le - lp) : (size_t)(end - lp);
		const char *val = NULL;
		size_t vlen = 0;
		int drop = 0;

		if (toml_line_model(lp, ln, &val, &vlen)) {
			if (any)
				drop = 1;
			else if (vlen == strlen(slot_id) &&
				 !memcmp(val, slot_id, vlen))
				drop = 1;
		}
		if (drop) {
			if (changed)
				*changed = 1;
		} else if (toml_append(out, cap, used, lp,
				       (size_t)(next - lp))) {
			return -1;
		}
		lp = next;
	}
	return 0;
}

/* 拷贝段头行（无行尾换行则补一个）；返回段体起点。 */
static const char *toml_emit_header(char *out, size_t cap, size_t *used,
				    const char *txt, const struct toml_sec *s)
{
	const char *head = txt + s->head_off;
	const char *he = memchr(head, '\n', s->seg_end - s->head_off);
	const char *body = he ? he + 1 : txt + s->seg_end;
	size_t hlen = (size_t)(body - head);

	if (toml_append(out, cap, used, head, hlen))
		return NULL;
	if (hlen && head[hlen - 1] != '\n' &&
	    toml_append(out, cap, used, "\n", 1))
		return NULL;
	return body;
}

/* 整文件原子写（0600 临时文件 + fsync + rename；失败不留半截）。 */
static int toml_atomic_write(const char *toml_path, const char *data, size_t len)
{
	char tmp_path[1024];
	FILE *f;
	int fd, n, failed;

	n = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.XXXXXX", toml_path);
	if (n <= 0 || (size_t)n >= sizeof(tmp_path) ||
	    (fd = mkstemp(tmp_path)) < 0)
		return -1;
	(void)fchmod(fd, 0600);
	f = fdopen(fd, "w");
	if (!f) {
		close(fd);
		unlink(tmp_path);
		return -1;
	}
	failed = fwrite(data, 1, len, f) != len || fflush(f) || fsync(fd);
	if (fclose(f))
		failed = 1;
	if (failed || rename(tmp_path, toml_path)) {
		unlink(tmp_path);
		return -1;
	}
	return 0;
}

/* 调用方持锁。删 [models.<id>] 整段；[default].model 或顶层 model=
 * 指向该槽位时一并移除（不留悬空默认）。文件缺失=槽位不存在（0）。 */
static int toml_remove_slot_unlocked(const char *toml_path, const char *slot_id,
				     int *removed_out, char *err, size_t errlen)
{
	char sec_name[TOML_SEC_NAME_MAX];
	char *txt = NULL;
	size_t txtlen = 0;
	struct toml_sec secs[TOML_MAX_SECS];
	size_t nsecs, i, root_end;
	char *out = NULL;
	size_t out_cap, out_len = 0;
	int changed = 0;

	*removed_out = 0;
	snprintf(sec_name, sizeof(sec_name), "models.%s", slot_id);
	txt = read_file(toml_path, &txtlen);
	if (!txt) {
		if (access(toml_path, F_OK) != 0)
			return 0;	/* 幂等：没有文件=没有该槽位 */
		toml_set_err(err, errlen, L_("model.toml 不可读：%s"),
			     toml_path);
		return -1;
	}
	nsecs = toml_split_sections(txt, secs, TOML_MAX_SECS);
	if (nsecs > TOML_MAX_SECS) {
		toml_set_err(err, errlen,
			     L_("model.toml 段数超限（%zu），拒绝改写"), nsecs);
		free(txt);
		return -1;
	}
	out_cap = txtlen + 2;
	out = malloc(out_cap);
	if (!out) {
		toml_set_err(err, errlen, "%s", L_("内存不足"));
		free(txt);
		return -1;
	}
	out[0] = '\0';
	root_end = nsecs ? secs[0].head_off : txtlen;
	if (toml_filter_model_lines(out, out_cap, &out_len, txt, txt + root_end,
				    slot_id, 0, &changed))
		goto oom;
	for (i = 0; i < nsecs; i++) {
		const char *body;

		if (!strcmp(secs[i].name, sec_name)) {
			changed = 1;
			*removed_out = 1;
			continue;
		}
		body = toml_emit_header(out, out_cap, &out_len, txt, &secs[i]);
		if (!body)
			goto oom;
		if (!strcmp(secs[i].name, "default")) {
			if (toml_filter_model_lines(out, out_cap, &out_len,
						    body, txt + secs[i].seg_end,
						    slot_id, 0, &changed))
				goto oom;
		} else if (toml_append(out, out_cap, &out_len, body,
				       (size_t)(txt + secs[i].seg_end - body))) {
			goto oom;
		}
	}
	if (!changed) {
		free(txt);
		free(out);
		return 0;
	}
	free(txt);
	if (toml_atomic_write(toml_path, out, out_len)) {
		toml_set_err(err, errlen, L_("model.toml 写入失败：%s"),
			     toml_path);
		free(out);
		return -1;
	}
	free(out);
	return 0;
oom:
	free(txt);
	free(out);
	toml_set_err(err, errlen, "%s", L_("内存不足"));
	return -1;
}

/* 调用方持锁。clear=1：删首个 [default] 段全部 model 键（任何值），
 * 其它键/段原样；clear=0：先校验 [models.<id>] 存在，再把首个
 * [default] 段的 model 键置为 id（缺段则文件尾追加）。只改默认键，
 * 槽位段逐字节保留。 */
static int toml_rewrite_default_unlocked(const char *toml_path,
					 const char *slot_id, int clear,
					 char *err, size_t errlen)
{
	char sec_name[TOML_SEC_NAME_MAX];
	char *txt = NULL;
	size_t txtlen = 0;
	struct toml_sec secs[TOML_MAX_SECS];
	size_t nsecs, i, root_end;
	char *out = NULL;
	size_t out_cap, out_len = 0;
	int slot_found = 0, default_seen = 0, changed = 0;
	char line[TOML_SEC_NAME_MAX + 40];

	txt = read_file(toml_path, &txtlen);
	if (!txt) {
		if (access(toml_path, F_OK) != 0) {
			if (clear)
				return 0;	/* 幂等：无文件=无默认 */
			toml_set_err(err, errlen,
				     L_("model.toml 不存在，无法设置默认槽位：%s"),
				     toml_path);
			return -1;
		}
		toml_set_err(err, errlen, L_("model.toml 不可读：%s"),
			     toml_path);
		return -1;
	}
	nsecs = toml_split_sections(txt, secs, TOML_MAX_SECS);
	if (nsecs > TOML_MAX_SECS) {
		toml_set_err(err, errlen,
			     L_("model.toml 段数超限（%zu），拒绝改写"), nsecs);
		free(txt);
		return -1;
	}
	if (!clear) {
		snprintf(sec_name, sizeof(sec_name), "models.%s", slot_id);
		for (i = 0; i < nsecs; i++)
			if (!strcmp(secs[i].name, sec_name)) {
				slot_found = 1;
				break;
			}
		if (!slot_found) {
			toml_set_err(err, errlen,
				     L_("model.toml 无 [models.%s] 槽位（不能设为默认）"),
				     slot_id);
			free(txt);
			return -1;
		}
	}
	out_cap = txtlen + (clear ? 8 : strlen(slot_id) + 64);
	out = malloc(out_cap);
	if (!out) {
		toml_set_err(err, errlen, "%s", L_("内存不足"));
		free(txt);
		return -1;
	}
	out[0] = '\0';
	root_end = nsecs ? secs[0].head_off : txtlen;
	if (toml_append(out, out_cap, &out_len, txt, root_end))
		goto oom;
	for (i = 0; i < nsecs; i++) {
		const char *body;
		int n;

		if (strcmp(secs[i].name, "default")) {
			if (toml_append(out, out_cap, &out_len,
					txt + secs[i].head_off,
					secs[i].seg_end - secs[i].head_off))
				goto oom;
			continue;
		}
		if (default_seen++) {
			/* 重复 [default] 非法：原样保留，只管理首个 */
			if (toml_append(out, out_cap, &out_len,
					txt + secs[i].head_off,
					secs[i].seg_end - secs[i].head_off))
				goto oom;
			continue;
		}
		body = toml_emit_header(out, out_cap, &out_len, txt, &secs[i]);
		if (!body)
			goto oom;
		if (!clear) {
			n = snprintf(line, sizeof(line),
				     "model = \"%s\"\n", slot_id);
			if (n < 0 || (size_t)n >= sizeof(line) ||
			    toml_append(out, out_cap, &out_len, line,
					(size_t)n))
				goto oom;
			changed = 1;
		}
		if (toml_filter_model_lines(out, out_cap, &out_len, body,
					    txt + secs[i].seg_end, slot_id,
					    clear, &changed))
			goto oom;
	}
	if (!clear && !default_seen) {
		if (out_len && out[out_len - 1] != '\n' &&
		    toml_append(out, out_cap, &out_len, "\n", 1))
			goto oom;
		if (toml_append(out, out_cap, &out_len, "[default]\n", 10))
			goto oom;
		if (snprintf(line, sizeof(line), "model = \"%s\"\n", slot_id) < 0 ||
		    toml_append(out, out_cap, &out_len, line, strlen(line)))
			goto oom;
		changed = 1;
	}
	if (!changed || (out_len == txtlen && !memcmp(out, txt, out_len))) {
		free(txt);
		free(out);
		return 0;
	}
	free(txt);
	if (toml_atomic_write(toml_path, out, out_len)) {
		toml_set_err(err, errlen, L_("model.toml 写入失败：%s"),
			     toml_path);
		free(out);
		return -1;
	}
	free(out);
	return 0;
oom:
	free(txt);
	free(out);
	toml_set_err(err, errlen, "%s", L_("内存不足"));
	return -1;
}

int occ_provider_toml_remove_slot(const char *model_toml, const char *slot_id,
				  char *err, size_t errlen)
{
	int lock, rc, removed = 0;

	if (err && errlen)
		err[0] = '\0';
	if (!model_toml || !model_toml[0]) {
		toml_set_err(err, errlen, "%s", L_("model.toml 路径为空"));
		return -1;
	}
	if (toml_slot_id_valid(slot_id, err, errlen))
		return -1;
	if (access(model_toml, F_OK) != 0)
		return 0;	/* 幂等：没有文件=没有该槽位 */
	lock = occ_provider_toml_lock(model_toml);
	if (lock < 0) {
		toml_set_err(err, errlen,
			     L_("model.toml 写锁获取失败（并发写或权限）：%s"),
			     model_toml);
		return -1;
	}
	rc = toml_remove_slot_unlocked(model_toml, slot_id, &removed, err,
				       errlen);
	close(lock);
	return rc;
}

int occ_provider_toml_set_default(const char *model_toml, const char *slot_id,
				  char *err, size_t errlen)
{
	int lock, rc;

	if (err && errlen)
		err[0] = '\0';
	if (!model_toml || !model_toml[0]) {
		toml_set_err(err, errlen, "%s", L_("model.toml 路径为空"));
		return -1;
	}
	if (toml_slot_id_valid(slot_id, err, errlen))
		return -1;
	if (access(model_toml, F_OK) != 0) {
		toml_set_err(err, errlen,
			     L_("model.toml 不存在，无法设置默认槽位：%s"),
			     model_toml);
		return -1;
	}
	lock = occ_provider_toml_lock(model_toml);
	if (lock < 0) {
		toml_set_err(err, errlen,
			     L_("model.toml 写锁获取失败（并发写或权限）：%s"),
			     model_toml);
		return -1;
	}
	rc = toml_rewrite_default_unlocked(model_toml, slot_id, 0, err, errlen);
	close(lock);
	return rc;
}

int occ_provider_toml_clear_default(const char *model_toml, char *err,
				    size_t errlen)
{
	int lock, rc;

	if (err && errlen)
		err[0] = '\0';
	if (!model_toml || !model_toml[0]) {
		toml_set_err(err, errlen, "%s", L_("model.toml 路径为空"));
		return -1;
	}
	if (access(model_toml, F_OK) != 0)
		return 0;	/* 幂等：没有文件=没有默认 */
	lock = occ_provider_toml_lock(model_toml);
	if (lock < 0) {
		toml_set_err(err, errlen,
			     L_("model.toml 写锁获取失败（并发写或权限）：%s"),
			     model_toml);
		return -1;
	}
	rc = toml_rewrite_default_unlocked(model_toml, NULL, 1, err, errlen);
	close(lock);
	return rc;
}

int occ_provider_toml_add_slot(const char *toml_path,
			       const occ_model_slot *slot)
{
	char hdr[TOML_SEC_NAME_MAX];
	char *body;
	int rc;

	if (!toml_path || !slot || !slot->id[0] ||
	    strchr(slot->id, '.') || strchr(slot->id, ']'))
		return -1;
	if (!slot_values_safe(slot))
		return -1;
	snprintf(hdr, sizeof(hdr), "models.%s", slot->id);
	body = render_slot_section(slot);
	if (!body)
		return -1;
	rc = toml_replace_section(toml_path, hdr, body);
	free(body);
	return rc;
}

int occ_provider_toml_add_provider(const char *toml_path,
				   const occ_provider_def *def)
{
	char hdr[TOML_SEC_NAME_MAX];
	char *full;
	int rc;

	if (!toml_path || !def || !def->name[0] ||
	    strchr(def->name, '.') || strchr(def->name, ']'))
		return -1;
	if (!def_values_safe(def))
		return -1;
	snprintf(hdr, sizeof(hdr), "provider.%s", def->name);
	full = render_provider_section(def);
	if (!full)
		return -1;
	rc = toml_replace_section(toml_path, hdr, full);
	free(full);
	return rc;
}

/* Keep every other field in [default] while making the staged slot active. */
static char *render_default(const char *path, const char *id)
{
	struct toml_sec sections[TOML_MAX_SECS];
	char *text = read_file(path, NULL), *out = NULL;
	const char *body = NULL, *end = NULL;
	size_t count, used;
	int found = 0;

	if (!text)
		return NULL;
	count = toml_split_sections(text, sections, TOML_MAX_SECS);
	if (count > TOML_MAX_SECS)
		goto done;
	for (size_t i = 0; i < count; ++i) {
		if (strcmp(sections[i].name, "default"))
			continue;
		if (found++)
			goto done;
		end = text + sections[i].seg_end;
		body = memchr(text + sections[i].head_off, '\n',
			      (size_t)(end - text - sections[i].head_off));
		body = body ? body + 1 : end;
	}
	size_t capacity = (body ? (size_t)(end - body) : 0) + OCC_TOML_ID_MAX + 36;

	out = malloc(capacity);
	if (!out)
		goto done;
	used = (size_t)snprintf(out, capacity, "[default]\nmodel = \"%s\"\n", id);
	while (body && body < end) {
		const char *next = memchr(body, '\n', (size_t)(end - body));
		const char *key = body + strspn(body, " \t");
		const char *eq = key;

		next = next ? next + 1 : end;
		if (next - key >= 5 && !strncmp(key, "model", 5))
			eq = key + 5 + strspn(key + 5, " \t");
		if (eq == key || eq >= next || *eq != '=') {
			memcpy(out + used, body, (size_t)(next - body));
			used += (size_t)(next - body);
		}
		body = next;
	}
	out[used] = 0;
done:
	free(text);
	return out;
}

int occ_provider_toml_stage_active(const char *stage_path, const occ_model_slot *slot)
{
	char name[TOML_SEC_NAME_MAX];
	char *body;
	occ_provider_config cfg;
	occ_provider resolved = {0};
	int rc = -1;

	if (!slot || !slot->id[0] || strspn(slot->id, "abcdefghijklmnopqrstuvwxyz_") != strlen(slot->id) ||
	    !slot_values_safe(slot))
		return -1;
	snprintf(name, sizeof(name), "models.%s", slot->id);
	body = render_slot_section(slot);
	if (!body)
		return -1;
	rc = toml_replace_section_unlocked(stage_path, name, body);
	free(body);
	if (rc)
		return -1;
	body = render_default(stage_path, slot->id);
	if (!body)
		return -1;
	rc = toml_replace_section_unlocked(stage_path, "default", body);
	free(body);
	if (rc)
		return -1;
	rc = -1;
	occ_provider_config_init(&cfg);
	if (!occ_provider_load_all(&cfg, stage_path, NULL)) {
		const char *active = occ_provider_default_slot(&cfg);

		if (active && !strcmp(active, slot->id) && !occ_provider_resolve(&cfg, active, &resolved) &&
		    !strcmp(resolved.base_url, slot->base_url) && !strcmp(resolved.model, slot->model) &&
		    resolved.proto == slot->proto && resolved.api_key && !strcmp(resolved.api_key, slot->api_key))
			rc = 0;
	}
	occ_provider_free(&resolved);
	occ_provider_config_free(&cfg);
	return rc;
}
