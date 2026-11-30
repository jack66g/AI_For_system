/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_provider.h - occ provider 最小注册表（T9a1：仅结构 + model.toml
 * [models.cloud] 读取；完整目录/catalog/多 provider 正典是 a2 棒，不越界）
 *
 * model.toml 键面（L1 实况，值不落日志）：
 *   [models.cloud] provider_type / model_name / base_url / api_key
 *   provider_type 取值（provider.toml [providers].available）：openai_compatible
 */
#ifndef _OCC_PROVIDER_H
#define _OCC_PROVIDER_H

#include "occ_llm.h"

#define OCC_PROVIDER_NAME_MAX 64
#define OCC_PROVIDER_URL_MAX 256
#define OCC_PROVIDER_MODEL_MAX 96

typedef struct occ_provider {
	char name[OCC_PROVIDER_NAME_MAX];	/* 槽位名（"cloud"） */
	occ_protocol proto;
	char base_url[OCC_PROVIDER_URL_MAX];
	char model[OCC_PROVIDER_MODEL_MAX];
	char *api_key;				/* heap；绝不打印/落日志 */
	char direct_base_url[OCC_PROVIDER_URL_MAX];	/* B3：直连兜底地址
							 *（空=未配置；槽位
							 * 覆盖 provider 段） */
} occ_provider;

/* provider_type 字符串 → 协议；未知返回 -1 */
occ_protocol occ_protocol_from_type(const char *provider_type);

/*
 * occ_provider_load_cloud - 读 toml 的 [models.cloud] 段（dtchat 式行扫描）
 * 段缺/键缺 → -1；成功 0（api_key 无则空串）。
 */
int occ_provider_load_cloud(occ_provider *p, const char *toml_path);

void occ_provider_free(occ_provider *p);	/* 释放 api_key 并清零 */

/*
 * occ_llm_call - 一次流式调用（构造请求 → cloud/http https_post_stream
 * → occ_sse 消费 → 事件回调）。err_out 可 NULL；成功 0。
 * 事件流即 occ_event_cb（含 OCC_EV_USAGE 账本钩子）。
 */
int occ_llm_call(const occ_provider *p, const occ_llm_req *req,
		 occ_event_cb cb, void *ud, char **err_out);

/* ---- 多 provider 正典（T9a2；OPENCODE-PLAN §2.3） ---- */

#define OCC_TOML_ID_MAX 64

/*
 * occ_model_slot - model.toml [models.<id>] 槽位。
 * 两种形态（与 L1 现有单 deepseek 配置兼容）：
 *   旧式（a1）：provider_type/model_name/base_url/api_key 直填；
 *   引用式：provider = "<name>" → [provider.<name>] 的 base_url/key/type
 *   （model/base_url 可在槽位覆盖 provider 段缺省）。
 */
typedef struct occ_model_slot {
	char id[OCC_TOML_ID_MAX];		/* [models.<id>] 的 <id> */
	char provider_ref[OCC_TOML_ID_MAX];	/* provider 引用；空=直填式 */
	char provider_type[48];			/* provider_type 直填 */
	occ_protocol proto;			/* 解析后的协议 */
	char base_url[OCC_PROVIDER_URL_MAX];
	char model[OCC_PROVIDER_MODEL_MAX];
	char *api_key;				/* heap 或 NULL（引用式为
						 * NULL——key 在 provider 段） */
	char direct_base_url[OCC_PROVIDER_URL_MAX];	/* B3（空=缺省） */
} occ_model_slot;

/* occ_provider_def - model.toml [provider.<name>] 段（key/base_url） */
typedef struct occ_provider_def {
	char name[OCC_TOML_ID_MAX];
	char type[48];				/* 缺省 openai_compatible */
	occ_protocol proto;
	char base_url[OCC_PROVIDER_URL_MAX];	/* 代理/forwarder 地址 */
	char direct_base_url[OCC_PROVIDER_URL_MAX];	/* B3：直连地址（空=
							 * 未配置） */
	char *api_key;				/* key；heap 或 NULL */
} occ_provider_def;

/*
 * occ_provider_config - 一份 model.toml（+可选 provider.toml 类型表）的
 * 全量解析结果。malformed=被容错跳过的坏段数（不炸进程）。
 * O-3：slot_diag=被拒段逐条人话诊断（段名+缺/错键名+期望键清单）——
 * load_all 收尾逐条 stderr；调用方（TUI）可取首条进 notice。合法段
 * 零条目（不噪）。
 */
#define OCC_CFG_DIAG_MAX 16		/* 被拒段诊断上限（超出只计数） */
#define OCC_CFG_DIAG_LEN 192		/* 单条诊断长度上限 */

typedef struct occ_provider_config {
	occ_model_slot *slots;			/* [models.*] */
	size_t nslots, slots_cap;
	occ_provider_def *providers;		/* [provider.*] */
	size_t nproviders, providers_cap;
	char available_types[16][32];		/* provider.toml [providers]
						 * available 数组（结构对齐
						 * L1 ~/.aikernel/provider.toml） */
	size_t navailable;
	size_t malformed;
	char slot_diag[OCC_CFG_DIAG_MAX][OCC_CFG_DIAG_LEN];
	size_t nslot_diag;			/* ≤OCC_CFG_DIAG_MAX；
						 * malformed 可大于之 */
	char selector[OCC_TOML_ID_MAX];		/* 活动槽位选择器（LT-BUG-011）：
						 * [default].model（系统正典）→
						 * 顶层 model=（兼容）；空=未指定 */
} occ_provider_config;

void occ_provider_config_init(occ_provider_config *cfg);
void occ_provider_config_free(occ_provider_config *cfg);

/*
 * occ_provider_load_all - 解析 model.toml 全部 [models.*]/[provider.*] 段
 * + 活动槽位选择器（cfg->selector：[default].model → 顶层 model=）+
 * provider.toml 的 [providers] available 类型表（provider_toml 可 NULL
 * =跳过类型表）。model_toml 不可读 → -1；其余容错（缺键段跳过计
 * malformed）。api_key 绝不落日志。
 */
int occ_provider_load_all(occ_provider_config *cfg, const char *model_toml,
			  const char *provider_toml);

/*
 * P-2a 多用户：models 三层查找链（读面；出厂迁移写面归 B 棒/主会话）。
 *
 * occ_provider_load_chain - 按 paths 顺序（低→高优先级）逐层解析合并：
 * 槽位/引用段按 id/name 后层覆盖前层（api_key 所有权移交）；类型表
 * 追加去重；选择器后层非空覆盖；任一层不可读=跳过该层（文件在却读
 * 不出给一行 stderr 告警——诚实降级，不整脸崩）；全层不可读 → -1。
 * provider_toml 类型表只在收口读一次。
 */
int occ_provider_load_chain(occ_provider_config *cfg,
			    const char *const *paths, size_t npaths,
			    const char *provider_toml);

/*
 * occ_provider_load_user_system - 查找链入口：
 *   env_toml（$OCC_MODEL_TOML，显式最高）非空 → 单文件老语义
 *   （load_all 整链旁路，语义不变）；否则 sys_dir 下 *.toml 按文件
 *   名序（系统层）+ user_toml（用户层，同名 id 覆盖系统层）。
 *   sys_dir 目录不存在=空系统层（现状等价，只走用户层）。
 */
#define OCC_MODELS_D_DIR "/etc/aikernel/models.d"
#define OCC_MODELS_D_MAX 32		/* 系统层文件数上限（超出截断） */
#define OCC_MODELS_D_PATH 320		/* 单层完整路径缓冲 */

int occ_provider_load_user_system(occ_provider_config *cfg,
				  const char *env_toml,
				  const char *user_toml,
				  const char *sys_dir,
				  const char *provider_toml);

/*
 * occ_provider_default_slot - 默认活动槽位（LT-BUG-011 口径）：
 * 顶层 model = 选择器命中 → 该槽；未指定 → "cloud"（有则）→ 首槽。
 * 选择器悬空（指向不存在的槽）→ NULL 且不静默兜底（调用方报人话错）；
 * 无槽位亦 NULL。返回值为 cfg 内部 id 指针（随 cfg 生命周期）。
 */
const char *occ_provider_default_slot(const occ_provider_config *cfg);

/*
 * occ_provider_resolve - 槽位 → 可调用的 occ_provider（解析 provider 引用
 * 链：槽位缺 base_url/key 时取 [provider.<ref>] 补齐）。槽位缺协议/无
 * base_url → -1。api_key 归 out 所有（occ_provider_free 清零释放）。
 * B3：direct_base_url 同链解析（槽位级覆盖 provider 段）填入
 * out->direct_base_url（未配置=空串）。
 */
int occ_provider_resolve(const occ_provider_config *cfg, const char *slot_id,
			 occ_provider *out);

/*
 * occ_provider_resolve_ex - B3（T9A3 §5.5 清欠）：resolve + conf 校验 +
 * 人话报错。err/errlen 可 NULL/0=不要详情。校验：base_url 必填且合法
 * （http(s):// 前缀、无控制字符/空格/引号）；direct_base_url 选填但
 * 给值必须合法。失败 -1 且 err 写人话（中文，含槽位/段名上下文）；
 * out 已清零无泄漏。
 */
int occ_provider_resolve_ex(const occ_provider_config *cfg, const char *slot_id,
			    occ_provider *out, char *err, size_t errlen);

/*
 * occ_provider_validate_url - B3：单地址校验（resolve_ex 内部用；单测
 * 直测）。通过 0；-1 且 err 人话。规则见 provider.c 实现头注。
 */
int occ_provider_validate_url(const char *url, char *err, size_t errlen);

/*
 * occ_provider_toml_add_slot - 向导写辅助：[models.<slot->id>] 段整段
 * 替换（不存在则文件尾追加）。持有同路径写锁，0600 暂存后原子替换；
 * api_key=NULL 则不写该键。成功 0。
 */
int occ_provider_toml_add_slot(const char *toml_path,
			       const occ_model_slot *slot);

/* 同上，写 [provider.<def->name>] 段（type/key/base_url） */
int occ_provider_toml_add_provider(const char *toml_path,
				   const occ_provider_def *def);

/*
 * B2 §4.3：槽位删除 / 默认槽位管理（provider writer 面）。
 *
 * 三者与 add_slot 同写安全：同路径独占锁、0600 临时文件、fsync、原子
 * rename；失败原文件不动。槽位 id 只做既有段名/默认值匹配，接受数字/
 * 连字符/下划线/字母（不再要求 [a-z_]+），拒绝会破坏 TOML 的字节
 * （] [ # " \ 控制字符）。
 *
 * occ_provider_toml_remove_slot - 删 [models.<id>] 整段（含键值），其它
 * 段/注释/顺序原样；[default].model（及顶层兼容 model=）指向该槽位时
 * 一并移除，绝不留悬空默认。槽位不存在（含文件缺失）→ 幂等成功 0；
 * 参数非法/读失败/写失败 → -1 且 err 人话。
 */
int occ_provider_toml_remove_slot(const char *model_toml, const char *slot_id,
				  char *err, size_t errlen);

/*
 * occ_provider_toml_set_default - 把首个 [default] 段的 model 置为
 * slot_id（保留该段其它键/注释；缺段则文件尾追加 [default]）。只改
 * 默认键，[models.*] 段逐字节不动。要求该槽位段存在（否则 -1 人话，
 * 文件不变）。成功 0。
 */
int occ_provider_toml_set_default(const char *model_toml, const char *slot_id,
				  char *err, size_t errlen);

/*
 * occ_provider_toml_clear_default - 删首个 [default] 段的全部 model 键
 * （任何值），保留其它键/段。无默认键/无文件 → 幂等成功 0；写失败
 * → -1 人话。
 */
int occ_provider_toml_clear_default(const char *model_toml, char *err,
				    size_t errlen);

/* The desktop uses the same per-file writer lock as the text wizard.
 * Prepare a private copy only; the owner checks the original before rename. */
int occ_provider_toml_lock(const char *path);
int occ_provider_toml_stage_active(const char *stage_path, const occ_model_slot *slot);

#endif /* _OCC_PROVIDER_H */
