/* SPDX-License-Identifier: GPL-2.0 */
/*
 * kernel_tools.c - B2 §4.3 路 C：内核感知面（netlink_sense，R）+ /config
 *                  只读快照（人类命令）
 *
 * netlink_sense（OCC_KERNEL_TOOLS=1 才注册）
 *   旧 shell `netlink sense [all|<cpu>] [count] [raw|human]` 的 OCC 工具
 *   形态。实现通道=复用 runtime/netlink/ai_netlink_client.c（NETLINK_AI
 *   SENSE，协议族 31）：cpu/count/format 保真，内核单次应答上限
 *   AI_NL_PAYLOAD_MAX=64KB（见 uapi/linux/ai_netlink.h:42-58）。
 *
 *   为什么不用 /proc/ai/telemetry：该节点格式由写模式决定（raw/human
 *   二选一，见 ai_procfs.c:483-570），读面无法按调用指定 cpu/format，
 *   count 也无记录数语义；用它只能登记「all-CPU/human/count 弱化」。
 *   netlink 客户端是单文件 libc-only（socket/recvmsg），不拖 LLM/
 *   provider 闭包，故按任务书优先项 (a) 保语义。
 *
 *   读即消费：内核 SENSE 与 /proc telemetry 读都会排空 ring
 *   （ai_netlink.c:207-251）；本工具输出固定注明。
 *   权限：K2b K1B-13 起 SENSE 需 CAP_SYS_ADMIN（ai_netlink.c:231）；
 *   非 root 得到 EACCES → 诚实报错（不降级、不空成功）。内核未启用/
 *   未提供 NETLINK_AI → EPROTONOSUPPORT/EPERM → 诚实报错。
 *   输出：occ_tool_exec 统一 8KB 截断；raw 只 hexdump 前 8192 B（更多
 *   也会被 8KB 截断）。审计只记 cpu/count/format/bytes，绝不记记录
 *   正文（遥测可能含命令行/路径）。
 *
 * act/act2/act2batch/confirm/reg：B5-3 决定——**人类写面，不迁移为 AI
 *   工具**（AI 侧只有 netlink_sense；本文件头注即能力基线登记）。旧 AI 面
 *   是 D3+ 租约写面（executor.c:5888-5892、ai_lease.c:1381-1385），降成
 *   W2 y/N 就是把 D3 降级。人类写面的固定面校验与发送前审计在 shell 侧
 *   （cmd_netlink.c：/proc/ai/control 命中 + $HOME/.aikernel/audit.log）。
 *
 * /config（人类斜杠命令；不做 AI 工具——配置含凭据）
 *   occ_kernel_config_probe 只读 model.toml（occ_provider_load_all），
 *   返回 config_dir/model_count/model + api_key 的「已配置/未配置 +
 *   长度」；坏文件人话降级。ctx_limit/lang/session 是 OCC 运行时值，
 *   由 occ.c 传入。occ_kernel_config_set 只分类：lang 交 /lang 同源
 *   应用；session 指 /sessions；旧键 ctx_len/max_tokens/stream/
 *   local_api/color/verbose 在 OCC 无消费者 → 明确退役，绝不写文件。
 *
 * 测试钩子（生产语义不变）：客户端符号以弱引用接入；未链接
 *   ai_netlink_client.o 的测试面可用强定义桩替换（test_kernel_tools）。
 */
#define _GNU_SOURCE
#include "occ_tools.h"
#include "occ_tools_priv.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <unistd.h>

#include "ai_types.h"
#include "netlink/ai_netlink_client.h"
#include "store/store_json.h"

#include "occ_core/occ_lang.h"
#include "occ_llm/occ_provider.h"
#include "policy/ai_user_policy.h"

/* ---- 弱引用：审计（与 tools.c/model_tools.c 同款） ---- */
extern int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode,
			      const char *tool, const char *args,
			      const char *result, const char *lease_id,
			      const char *danger,
			      const char *confirm_source)
	__attribute__((weak));
extern enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
	__attribute__((weak));

/* ---- 弱引用：NETLINK_AI 客户端 ----
 * 生产 occ 强链 ai_netlink_client.o；单测以强定义桩替换（不碰真内核/
 * 不需要 CAP_SYS_ADMIN）。符号缺席时本文件诚实报"未链接"，绝不假装
 * 成功。 */
extern int ai_nl_client_open(struct ai_nl_client *cli)
	__attribute__((weak));
extern void ai_nl_client_close(struct ai_nl_client *cli)
	__attribute__((weak));
extern int ai_nl_send_sense(struct ai_nl_client *cli, __u32 cpu,
			    __u32 max_records, __u32 format,
			    struct ai_nl_sense_ack *ack, void *stream,
			    size_t stream_cap, size_t *stream_len,
			    int *kern_err)
	__attribute__((weak));
extern const char *ai_nl_errno_hint(int errno_val)
	__attribute__((weak));

#define KS_SENSE_COUNT_DEF 32
#define KS_SENSE_HEX_MAX   8192

/* ---- 小型动态文本缓冲（结果全文；8KB 截断由 occ_tool_exec 统一做） ---- */

struct ks_buf {
	char *s;
	size_t len;
	size_t cap;
};

static int kb_reserve(struct ks_buf *b, size_t need)
{
	if (b->len + need + 1 <= b->cap)
		return 0;
	{
		size_t nc = b->cap ? b->cap : 512;
		char *np;

		while (nc < b->len + need + 1)
			nc *= 2;
		np = realloc(b->s, nc);
		if (!np)
			return -1;
		b->s = np;
		b->cap = nc;
	}
	return 0;
}

static int kb_addn(struct ks_buf *b, const char *s, size_t n)
{
	if (kb_reserve(b, n) != 0)
		return -1;
	memcpy(b->s + b->len, s, n);
	b->len += n;
	b->s[b->len] = '\0';
	return 0;
}

static int kb_puts(struct ks_buf *b, const char *s)
{
	return kb_addn(b, s, strlen(s));
}

static int kb_printf(struct ks_buf *b, const char *fmt, ...)
{
	char tmp[1024];
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	if (n < 0)
		return -1;
	if ((size_t)n < sizeof(tmp))
		return kb_addn(b, tmp, (size_t)n);
	/* 超长（理论不可达）：只追加截断部分 */
	return kb_addn(b, tmp, sizeof(tmp) - 1);
}

/* 失败出口：统一 "ERROR: <人话>"（非空文本，绝不空成功） */
static int ks_fail(char **out, const char *fmt, ...)
{
	char msg[512];
	char *p;
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	if (n < 0)
		msg[0] = '\0';
	p = malloc(strlen(msg) + 9);
	if (!p)
		return -1;
	sprintf(p, "ERROR: %s", msg);
	if (out)
		*out = p;
	else
		free(p);
	return -1;
}

/* ---- JSON 参数 ---- */

static const aik_json *ks_jval(const aik_json *root, const char *key)
{
	return root ? aik_json_get(root, key) : NULL;
}

static int ks_parse_cpu(const aik_json *root, __u32 *cpu)
{
	const aik_json *v = ks_jval(root, "cpu");

	*cpu = AI_NL_SENSE_CPU_ALL;
	if (!v || aik_json_typeof(v) == AIK_JSON_NULL)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_STR) {
		const char *s = aik_json_str(v);

		if (!s || !s[0] || !strcasecmp(s, "all"))
			return 0;
		{
			char *end = NULL;
			unsigned long long x;

			errno = 0;
			x = strtoull(s, &end, 0);
			if (errno || end == s || !end || *end ||
			    x > 0xFFFFFFFEull)
				return -1;
			*cpu = (__u32)x;
			return 0;
		}
	}
	if (aik_json_typeof(v) == AIK_JSON_INT) {
		long long x = aik_json_int(v);

		if (x < 0 || x > 0xFFFFFFFELL)
			return -1;
		*cpu = (__u32)x;
		return 0;
	}
	return -1;
}

static int ks_parse_count(const aik_json *root, __u32 *count)
{
	const aik_json *v = ks_jval(root, "count");
	long long x = KS_SENSE_COUNT_DEF;

	*count = KS_SENSE_COUNT_DEF;
	if (!v || aik_json_typeof(v) == AIK_JSON_NULL)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_STR) {
		const char *s = aik_json_str(v);
		char *end = NULL;

		if (!s || !s[0])
			return -1;
		errno = 0;
		x = strtoll(s, &end, 0);
		if (errno || end == s || !end || *end)
			return -1;
	} else if (aik_json_typeof(v) == AIK_JSON_INT ||
		   aik_json_typeof(v) == AIK_JSON_NUM) {
		x = aik_json_int(v);
	} else {
		return -1;
	}
	/* 钳制（不拒绝）：0/负→1，超过内核上限→4096 */
	if (x < 1)
		x = 1;
	if (x > AI_NL_SENSE_MAX_RECORDS)
		x = AI_NL_SENSE_MAX_RECORDS;
	*count = (__u32)x;
	return 0;
}

static int ks_parse_format(const aik_json *root, __u32 *format)
{
	const aik_json *v = ks_jval(root, "format");
	const char *s;

	*format = AI_NL_FORMAT_HUMAN;
	if (!v || aik_json_typeof(v) == AIK_JSON_NULL)
		return 0;
	if (aik_json_typeof(v) != AIK_JSON_STR)
		return -1;
	s = aik_json_str(v);
	if (!s || !s[0] || !strcasecmp(s, "human"))
		return 0;
	if (!strcasecmp(s, "raw")) {
		*format = AI_NL_FORMAT_RAW;
		return 0;
	}
	return -1;
}

/* ---- 审计：只记 cpu/count/format/bytes ---- */

static void ks_audit(const char *cpu_s, __u32 count, const char *fmt,
		     size_t bytes, int ok)
{
	enum ai_policy_mode mode = AI_POLICY_MODE_RESTRICTED;
	char args[160];

	if (!ai_policy_audit_ex)
		return;
	if (ai_policy_mode_for_uid)
		mode = ai_policy_mode_for_uid(getuid());
	snprintf(args, sizeof(args),
		 "cpu=%s; count=%u; format=%s; bytes=%zu",
		 cpu_s && cpu_s[0] ? cpu_s : "-", count,
		 fmt && fmt[0] ? fmt : "-", bytes);
	(void)ai_policy_audit_ex(getuid(), mode, OCC_T_NETLINK_SENSE, args,
				 ok ? "OK" : "ERROR", NULL, "R", "tool");
}

/* ---- 错误映射（内核接口不在 = 诚实错误） ---- */

static void ks_errmsg(int rc, int kern_err, char *buf, size_t cap)
{
	int e = kern_err ? kern_err : errno;
	const char *hint = NULL;

	if (rc == AI_ERR_MEMORY) {
		snprintf(buf, cap, "%s", L_("内存不足"));
		return;
	}
	if (rc == AI_ERR_INVALID_ARG) {
		snprintf(buf, cap, "%s",
			 L_("参数不被内核接受（count 1-4096 / cpu 编号）"));
		return;
	}
	if (rc == AI_ERR_PARSE) {
		snprintf(buf, cap, "%s",
			 L_("NETLINK_AI 应答解析失败（协议漂移）"));
		return;
	}
	if (e == EPROTONOSUPPORT || e == EAFNOSUPPORT) {
		snprintf(buf, cap, "%s",
			 L_("内核未提供 NETLINK_AI（协议族 31 未注册）——AIKernel 内核未启用或未加载"));
		return;
	}
	if (e == EACCES) {
		snprintf(buf, cap, "%s",
			 L_("需要 CAP_SYS_ADMIN（root）；非 root 无法执行 netlink sense，未做任何修改"));
		return;
	}
	if (ai_nl_errno_hint && e)
		hint = ai_nl_errno_hint(e);
	if (hint) {
		snprintf(buf, cap, "%s", hint);
		return;
	}
	if (e) {
		snprintf(buf, cap, "%s: %s", L_("NETLINK_AI 失败"),
			 strerror(e));
		return;
	}
	snprintf(buf, cap, "%s",
		 L_("NETLINK_AI 无应答（内核接口未启用或未响应）"));
}

/* ---- raw 模式 hexdump（只前 8KB） ---- */

static void ks_hexdump(struct ks_buf *b, const unsigned char *p, size_t len)
{
	size_t i, j, cap = len > KS_SENSE_HEX_MAX ? KS_SENSE_HEX_MAX : len;

	for (i = 0; i < cap; i += 16) {
		kb_printf(b, "%08zx  ", i);
		for (j = 0; j < 16; j++) {
			if (i + j < cap)
				kb_printf(b, "%02x ", p[i + j]);
			else
				kb_puts(b, "   ");
			if (j == 7)
				kb_puts(b, " ");
		}
		kb_puts(b, " |");
		for (j = 0; j < 16 && i + j < cap; j++) {
			unsigned char c = p[i + j];

			kb_puts(b, (c >= 0x20 && c < 0x7f) ?
				   (char[]){ (char)c, 0 } : ".");
		}
		kb_puts(b, "|\n");
	}
	if (len > cap)
		kb_printf(b, L_("\n…[hexdump 仅前 %zu B；记录流共 %zu B]\n"),
			  cap, len);
}

/* ---- netlink_sense 执行面 ---- */

static int ks_sense(const char *args_json, char **out_text)
{
	aik_json *root = NULL;
	char jerr[64];
	__u32 cpu = AI_NL_SENSE_CPU_ALL;
	__u32 count = KS_SENSE_COUNT_DEF;
	__u32 format = AI_NL_FORMAT_HUMAN;
	const char *fmt_s = "human";
	char cpu_s[32];
	unsigned char *stream = NULL;
	struct ai_nl_client cli;
	struct ai_nl_sense_ack ack;
	size_t stream_len = 0;
	int kern_err = 0;
	int rc;
	struct ks_buf b;

	if (out_text)
		*out_text = NULL;
	if (!out_text)
		return -1;
	if (args_json && args_json[0]) {
		root = aik_json_parse(args_json, strlen(args_json), jerr,
				      sizeof(jerr));
		if (!root) {
			ks_audit("-", 0, "-", 0, 0);
			return ks_fail(out_text,
				       L_("参数 JSON 解析失败：%s"),
				       jerr[0] ? jerr : "?");
		}
	}
	if (ks_parse_cpu(root, &cpu) != 0) {
		ks_audit("-", 0, "-", 0, 0);
		aik_json_free(root);
		return ks_fail(out_text,
			       L_("cpu 参数无效（all 或 0..nr_cpu_ids-1）"));
	}
	if (ks_parse_count(root, &count) != 0) {
		ks_audit("-", 0, "-", 0, 0);
		aik_json_free(root);
		return ks_fail(out_text,
			       L_("count 参数无效（整数 1-4096；越界钳制）"));
	}
	if (ks_parse_format(root, &format) != 0) {
		ks_audit("-", count, "-", 0, 0);
		aik_json_free(root);
		return ks_fail(out_text,
			       L_("format 参数无效（human/raw）"));
	}
	aik_json_free(root);
	fmt_s = format == AI_NL_FORMAT_RAW ? "raw" : "human";
	if (cpu == AI_NL_SENSE_CPU_ALL)
		snprintf(cpu_s, sizeof(cpu_s), "all");
	else
		snprintf(cpu_s, sizeof(cpu_s), "%u", cpu);

	if (!ai_nl_client_open || !ai_nl_send_sense ||
	    !ai_nl_client_close) {
		ks_audit(cpu_s, count, fmt_s, 0, 0);
		return ks_fail(out_text,
			       L_("netlink 客户端未链接（ai_netlink_client.o 缺失）"));
	}
	stream = malloc(AI_NL_PAYLOAD_MAX);
	if (!stream) {
		ks_audit(cpu_s, count, fmt_s, 0, 0);
		return ks_fail(out_text, "%s", L_("内存不足"));
	}
	memset(&cli, 0, sizeof(cli));
	errno = 0;
	rc = ai_nl_client_open(&cli);
	if (rc != AI_OK) {
		int e = errno;
		char why[256];

		ks_errmsg(rc, e, why, sizeof(why));
		ai_nl_client_close(&cli);
		free(stream);
		ks_audit(cpu_s, count, fmt_s, 0, 0);
		return ks_fail(out_text, "%s", why);
	}
	memset(&ack, 0, sizeof(ack));
	errno = 0;
	rc = ai_nl_send_sense(&cli, cpu, count, format, &ack, stream,
			      AI_NL_PAYLOAD_MAX, &stream_len, &kern_err);
	{
		int saved_errno = errno;

		ai_nl_client_close(&cli);
		errno = saved_errno;
	}
	if (rc != AI_OK) {
		int e = kern_err ? kern_err : errno;
		char why[256];

		ks_errmsg(rc, e, why, sizeof(why));
		free(stream);
		ks_audit(cpu_s, count, fmt_s, 0, 0);
		return ks_fail(out_text, "%s", why);
	}

	memset(&b, 0, sizeof(b));
	kb_puts(&b, "=== NETLINK_AI SENSE ===\n");
	kb_printf(&b, "cpu: %s\n", cpu_s);
	kb_printf(&b, "count: %u\n", count);
	kb_printf(&b, "format: %s\n", fmt_s);
	kb_printf(&b, "records: %u\n", ack.records);
	kb_printf(&b, "bytes: %zu\n", stream_len);
	kb_puts(&b, L_("note: 读即消费——本次读取已排空内核 ring 中这些记录\n"));
	kb_puts(&b, "\n");
	if (format == AI_NL_FORMAT_RAW)
		ks_hexdump(&b, stream, stream_len);
	else if (stream_len)
		kb_addn(&b, (const char *)stream, stream_len);
	if (!b.s)
		b.s = strdup("");
	free(stream);
	if (!b.s) {
		ks_audit(cpu_s, count, fmt_s, stream_len, 0);
		return ks_fail(out_text, "%s", L_("内存不足"));
	}
	ks_audit(cpu_s, count, fmt_s, stream_len, 1);
	*out_text = b.s;
	return 0;
}

/* ---- 内核工具执行面入口 ---- */

int occ_kernel_tool_exec(const occ_tool_ctx *ctx, const char *name,
			 const char *args_json, char **out_text)
{
	(void)ctx;
	if (out_text)
		*out_text = NULL;
	if (!name || !out_text)
		return -1;
	if (!strcmp(name, OCC_T_NETLINK_SENSE))
		return ks_sense(args_json, out_text);
	return ks_fail(out_text, L_("未知 kernel 工具「%s」"), name);
}

/* ---- /config 只读快照 ---- */

static const occ_model_slot *cfg_find_slot(const occ_provider_config *cfg,
					   const char *id)
{
	size_t i;

	if (!cfg || !id || !id[0])
		return NULL;
	for (i = 0; i < cfg->nslots; i++)
		if (!strcmp(cfg->slots[i].id, id))
			return &cfg->slots[i];
	return NULL;
}

static const occ_provider_def *cfg_find_provider(
		const occ_provider_config *cfg, const char *name)
{
	size_t i;

	if (!cfg || !name || !name[0])
		return NULL;
	for (i = 0; i < cfg->nproviders; i++)
		if (!strcmp(cfg->providers[i].name, name))
			return &cfg->providers[i];
	return NULL;
}

int occ_kernel_config_probe(const char *model_toml_override,
			    occ_kernel_config_view *v)
{
	char path[512];
	char provider_toml[544];
	const char *ptoml = NULL;
	occ_provider_config cfg;
	int lr;
	char *slash;

	if (!v)
		return -1;
	memset(v, 0, sizeof(*v));
	v->model_count = -1;
	v->api_key_state = -1;
	if (model_toml_override && model_toml_override[0]) {
		snprintf(path, sizeof(path), "%s", model_toml_override);
	} else {
		const char *env = getenv("OCC_MODEL_TOML");

		if (env && env[0]) {
			snprintf(path, sizeof(path), "%s", env);
		} else {
			const char *home = getenv("HOME");

			if (!home || !home[0]) {
				snprintf(v->diag, sizeof(v->diag), "%s",
					 L_("无 HOME，无法定位 ~/.aikernel/model.toml"));
				return -1;
			}
			snprintf(path, sizeof(path),
				 "%s/.aikernel/model.toml", home);
		}
	}
	snprintf(v->model_toml, sizeof(v->model_toml), "%s", path);
	snprintf(v->config_dir, sizeof(v->config_dir), "%s", path);
	slash = strrchr(v->config_dir, '/');
	if (slash) {
		if (slash == v->config_dir)
			slash[1] = '\0';
		else
			*slash = '\0';
	} else {
		snprintf(v->config_dir, sizeof(v->config_dir), ".");
	}
	snprintf(provider_toml, sizeof(provider_toml), "%s/provider.toml",
		 v->config_dir);
	if (access(provider_toml, R_OK) == 0)
		ptoml = provider_toml;

	occ_provider_config_init(&cfg);
	lr = occ_provider_load_all(&cfg, v->model_toml, ptoml);
	if (lr != 0) {
		v->degraded = 1;
		snprintf(v->diag, sizeof(v->diag),
			 L_("model.toml 不可读或损坏（%s）；已降级为只读概览"),
			 v->model_toml);
		occ_provider_config_free(&cfg);
		return 0;
	}
	v->model_count = (int)cfg.nslots;
	if (cfg.nslots == 0) {
		v->degraded = 1;
		snprintf(v->diag, sizeof(v->diag), "%s",
			 L_("model.toml 无可用 [models.*] 槽位；已降级为只读概览"));
	} else {
		const char *slot = occ_provider_default_slot(&cfg);

		if (!slot) {
			v->degraded = 1;
			if (cfg.selector[0])
				snprintf(v->diag, sizeof(v->diag),
					 L_("model.toml model = \"%s\" 指向的 [models.%s] 不存在"),
					 cfg.selector, cfg.selector);
			else
				snprintf(v->diag, sizeof(v->diag), "%s",
					 L_("model.toml 无可解析的活动槽位"));
		} else {
			const occ_model_slot *s = cfg_find_slot(&cfg, slot);
			const char *key = NULL;

			if (s) {
				snprintf(v->model, sizeof(v->model), "%s",
					 s->model[0] ? s->model : s->id);
				key = s->api_key;
				if ((!key || !key[0]) &&
				    s->provider_ref[0]) {
					const occ_provider_def *pd =
						cfg_find_provider(
							&cfg,
							s->provider_ref);

					if (pd)
						key = pd->api_key;
				}
			}
			v->api_key_state = (key && key[0]) ? 1 : 0;
			v->api_key_len = key ? strlen(key) : 0;
		}
	}
	/* 坏段诊断首条并入 diag（不把整份文件判死——合法槽位仍可用） */
	if (!v->degraded && cfg.nslot_diag > 0)
		snprintf(v->diag, sizeof(v->diag), "%s",
			 cfg.slot_diag[0]);
	occ_provider_config_free(&cfg);
	return 0;
}

int occ_kernel_config_get(const occ_kernel_config_view *v, const char *key,
			  long long ctx_limit, const char *lang,
			  const char *session, char *out, size_t cap)
{
	if (!v || !key || !out || cap == 0)
		return -2;
	if (!strcmp(key, "config_dir")) {
		snprintf(out, cap, "%s", v->config_dir[0] ?
			 v->config_dir : "-");
		return 0;
	}
	if (!strcmp(key, "model_count")) {
		if (v->model_count < 0)
			snprintf(out, cap, "%s",
				 L_("未知（model.toml 不可解析）"));
		else
			snprintf(out, cap, "%d", v->model_count);
		return 0;
	}
	if (!strcmp(key, "model")) {
		snprintf(out, cap, "%s", v->model[0] ? v->model :
			 L_("(未配置)"));
		return 0;
	}
	if (!strcmp(key, "ctx_limit")) {
		if (ctx_limit > 0)
			snprintf(out, cap, "%lld", ctx_limit);
		else
			snprintf(out, cap, "%s", L_("未知"));
		return 0;
	}
	if (!strcmp(key, "lang")) {
		snprintf(out, cap, "%s", lang && lang[0] ? lang : "zh");
		return 0;
	}
	if (!strcmp(key, "session")) {
		snprintf(out, cap, "%s",
			 session && session[0] ? session : L_("(new)"));
		return 0;
	}
	if (!strcmp(key, "api_key")) {
		if (v->api_key_state == 1)
			snprintf(out, cap, L_("已配置（长度 %zu）"),
				 v->api_key_len);
		else if (v->api_key_state == 0)
			snprintf(out, cap, "%s", L_("未配置"));
		else
			snprintf(out, cap, "%s",
				 L_("未知（model.toml 不可解析）"));
		return 0;
	}
	snprintf(out, cap,
		 L_("未知键「%s」（可用：config_dir/model_count/model/ctx_limit/lang/session/api_key）"),
		 key);
	return -2;
}

int occ_kernel_config_overview(const occ_kernel_config_view *v,
			       long long ctx_limit, const char *lang,
			       const char *session, char *out, size_t cap)
{
	char mc[64], ctx[32], ak[64];

	if (!v || !out || cap == 0)
		return -1;
	if (v->model_count < 0)
		snprintf(mc, sizeof(mc), "%s", L_("未知"));
	else
		snprintf(mc, sizeof(mc), "%d", v->model_count);
	if (ctx_limit > 0)
		snprintf(ctx, sizeof(ctx), "%lld", ctx_limit);
	else
		snprintf(ctx, sizeof(ctx), "%s", L_("未知"));
	if (v->api_key_state == 1)
		snprintf(ak, sizeof(ak), L_("已配置（长度 %zu）"),
			 v->api_key_len);
	else if (v->api_key_state == 0)
		snprintf(ak, sizeof(ak), "%s", L_("未配置"));
	else
		snprintf(ak, sizeof(ak), "%s", L_("未知"));
	snprintf(out, cap,
		 "config_dir=%s · model_count=%s · model=%s · ctx_limit=%s · lang=%s · session=%s · api_key=%s%s%s",
		 v->config_dir[0] ? v->config_dir : "-", mc,
		 v->model[0] ? v->model : L_("(未配置)"), ctx,
		 lang && lang[0] ? lang : "zh",
		 session && session[0] ? session : L_("(new)"), ak,
		 v->degraded && v->diag[0] ? L_(" · 警告：") : "",
		 v->degraded && v->diag[0] ? v->diag : "");
	return 0;
}

int occ_kernel_config_set(const char *key, const char *value,
			  char *out, size_t cap)
{
	if (!key || !out || cap == 0)
		return 0;
	if (!strcmp(key, "lang")) {
		if (!value || (strcmp(value, "zh") && strcmp(value, "en"))) {
			snprintf(out, cap, "%s",
				 L_("lang 取值 zh|en（例：/config set lang en；与 /lang 同源）"));
			return OCC_CFG_SET_UNKNOWN;
		}
		snprintf(out, cap, L_("语言档 → %s（与 /lang 同源，已应用）"),
			 value);
		return OCC_CFG_SET_LANG;
	}
	if (!strcmp(key, "session")) {
		snprintf(out, cap, "%s",
			 L_("session 切换请用 /sessions（/config 不写会话；当前会话不受影响）"));
		return OCC_CFG_SET_REDIRECT;
	}
	if (!strcmp(key, "ctx_len") || !strcmp(key, "max_tokens") ||
	    !strcmp(key, "stream") || !strcmp(key, "local_api") ||
	    !strcmp(key, "color") || !strcmp(key, "verbose")) {
		snprintf(out, cap,
			 L_("OCC 不支持该键「%s」，已退役（无消费者；未修改 model.toml）"),
			 key);
		return OCC_CFG_SET_RETIRED;
	}
	snprintf(out, cap,
		 L_("未知配置键「%s」（可用：lang、session；其余旧键已退役）"),
		 key);
	return OCC_CFG_SET_UNKNOWN;
}
