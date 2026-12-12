/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_tools.h - occ 工具六件套（T9b1；OPENCODE-PLAN §7）
 *
 * 语义对齐 opencode（SURVEY §5：tool/plugin/ 内置件）：
 *   read  行窗/偏移读（cat -n 风格带行号）
 *   write 整文件写（父目录递归建）
 *   edit  精确字符串替换（oldString 唯一命中或 replaceAll；未命中/
 *         多处不带 all=错误——opencode edit.ts 同语义）
 *   glob  模式匹配（fnmatch 递归，** 跨目录，* 不越 /，点文件需显式）
 *   grep  行匹配+行号（朴素字节子串，不引 PCRE）
 *   bash  命令执行——必经 aik-sandbox（namespace 隔离）；沙箱不可用
 *         即拒绝执行并人话报错，绝不降级裸跑（红线）
 *
 * 审计与快照：
 *   每次执行写 trace JSONL（~/.occ/trace/<session>.jsonl，trace.c；
 *   形态对齐系统 ai_trace：ts ISO8601+毫秒+时区/mono_ms/seq/单行
 *   O_APPEND 原子写/永不阻断主流程）。
 *   write/edit 执行前把原文件快照到 ~/.occ/snapshots/<session>/<msg>/
 *   <file>（原文件不存在则落 <file>.ABSENT 墓碑；/undo 三段式的 stage
 *   段，b2 棒接交互）。
 *
 * 与注册表的关系：六件套已入 agent/ai/tools.json 正典（230→236，
 * channel=occ，risk R/W1/W2 分级；executor 不路由该通道，occ_tools
 * 自执行）。LLM 请求的 tools 定义由 occ_tool_defs() 提供（a1 构造器
 * 双协议序列化：openai function.parameters / anthropic input_schema）。
 *
 * O-17 文件管理三件 rm/mv/mkdir（write 同款宿主面——不经沙箱）：
 *   write 走宿主、bash 走沙箱两视图——AI 建得了删不掉（演示残留
 *   dome.txt 无法自清；沙箱回退工作区此后挪到数据目录
 *   ${XDG_DATA_HOME:-$HOME/.local/share}/aikernel/work，不再落在受保
 *   护的 ~/.aikernel 树里）。守卫与 write_guard 同构（occ_write_target_ok
 *   域 + w2_confirmed 豁免；mv 两端各查；~/.occ 与 ~/.aikernel 两棵
 *   子树不豁免）；v1 诚实限制：rm 仅普通
 *   文件与空目录（非空报错建议逐个删）、mv 跨设备报错（不做
 *   copy+unlink）、mv 不覆盖已有目标、mkdir 幂等；均不落撤销快照
 *   （/undo 不回滚这三件——如实限制，见 W2-CHANGES）。
 *
 * E3 第七工具 task（ORCH-DESIGN §3/R1——工具层，非运行时直调）：
 *   五动作 spawn/status/wait/read_result/return；OCC_ORCH_TOOLS=1
 *   才注册（默认关——默认路径 LLM 请求字节零变化，差分/p-smoke 红线）；
 *   执行面=occ_core/orch.c 运行时（经 occ_tool_ctx.orch 注入）。
 *   工具返回一律结构化 JSON 文本（模型可读）。
 *
 * 环境覆盖（产品配置，非测试后门；与 OCC_DB 同族）：
 *   OCC_SNAPROOT       快照根（缺省 ~/.occ/snapshots）
 *   OCC_TRACE_DIR      trace 目录（缺省 ~/.occ/trace）
 *   OCC_SANDBOX_BIN    aik-sandbox 路径（缺省先 AIKERNEL_SANDBOX_BIN
 *                      ——executor 同名约定——后 /usr/local/bin/aik-sandbox）
 *   OCC_TOOL_TIMEOUT_MS 每工具超时毫秒（缺省 60000；bash 参数可下调，
 *                      上限同此值）
 */
#ifndef _OCC_TOOLS_H
#define _OCC_TOOLS_H

#include <stddef.h>
#include <sys/types.h>		/* uid_t/gid_t（P-2：per-user 回退工作区） */
#include <time.h>

#include "occ_llm/occ_llm.h"		/* occ_tool_def */
#include "occ_core/occ_session.h"	/* occ_db / OCC_ID_LEN */

/* 工具名（LLM 面；与 tools.json 注册名一致） */
#define OCC_T_READ  "read"
#define OCC_T_WRITE "write"
#define OCC_T_EDIT  "edit"
#define OCC_T_GLOB  "glob"
#define OCC_T_GREP  "grep"
#define OCC_T_BASH  "bash"
#define OCC_T_RM    "rm"			/* O-17：文件管理三件（宿主
						 * 面；write 同款域守卫） */
#define OCC_T_MV    "mv"
#define OCC_T_MKDIR "mkdir"
#define OCC_T_RECALL "recall"			/* E6：第八工具
					 * （OCC_ORCH_TOOLS=1
					 * 才注册） */
#define OCC_T_RECALL "recall"			/* E6：第八工具
					 * （OCC_ORCH_TOOLS=1
					 * 才注册） */
#define OCC_T_TASK  "task"			/* E3：第七工具
						 * （OCC_ORCH_TOOLS=1
						 * 才注册） */
/* C-P2a：结构化静态网络写入（OCC_NETCFG_TOOLS=1 才注册——差分红线：
 * 默认工具清单与请求字节零变化；出厂面在 aik-console/api 侧置位） */
#define OCC_T_NETCFG "config_write_network"

/* B2 §4.3 路 B：本地模型生命周期（OCC_MODEL_TOOLS=1 才注册——差分红线
 * 同上：默认工具清单与请求字节零变化）。install/remove=W2（禁会话放
 * 行），benchmark=W1（免确认但审计）。执行面=occ_tools/model_tools.c。 */
#define OCC_T_MODEL_INSTALL   "model_install"
#define OCC_T_MODEL_BENCHMARK "model_benchmark"
#define OCC_T_MODEL_REMOVE    "model_remove"

/* B2 §4.3 路 C：内核感知面只读工具（OCC_KERNEL_TOOLS=1 才注册——默认
 * 工具清单/请求字节零变化）。实现=NETLINK_AI 客户端（ai_netlink_client）
 * 保真 cpu/count/raw；读即消费（内核 ring 记录被本次读取排空）。内核
 * 未启用/未提供 NETLINK_AI 或非 root（SENSE 需 CAP_SYS_ADMIN）→ 诚实
 * 错误，绝不返回空列表/成功。act/act2/act2batch/confirm/reg 不在 B2
 * 迁移，登记到 B5 的租约/D3 写面。执行面=occ_tools/kernel_tools.c。 */
#define OCC_T_NETLINK_SENSE "netlink_sense"

/* ---- B4 §A：15 件宿主只读系统工具（OCC_READ_TOOLS=1 才注册） ----
 * 全部有效风险 R；统一 JSON 信封 aik-read/1（成功 schema/ok/tool/data/
 * meta，失败 schema/ok=false/tool/error{code,message}/meta）；实现=
 * occ_tools/read_tools.c（固定 argv 宿主只读 exec、6000B 内部硬上限、
 * 脱敏、统一 R 审计见 tools.c）。默认关：工具清单/请求字节零变化；
 * 关闭时 occ_tool_is_known=0、occ_tool_effective_risk=W2（fail-closed）。
 * 执行面经 occ_read_tool_exec 弱符号接入——未链接时 dispatch 返回
 * ERROR，绝不假成功。 */
#define OCC_T_SERVICE_STATUS "service_status"
#define OCC_T_LOG_QUERY      "log_query"
#define OCC_T_PROCESS_LIST   "process_list"
#define OCC_T_DISK_USAGE     "disk_usage"
#define OCC_T_PKG_STATUS     "pkg_status"
#define OCC_T_SESSION_LIST   "session_list"
#define OCC_T_BOOT_STATUS    "boot_status"
#define OCC_T_FIREWALL_STATUS "firewall_status"
#define OCC_T_TIME_STATUS    "time_status"
#define OCC_T_CGROUP_STATUS  "cgroup_status"
#define OCC_T_UPGRADE_STATUS "upgrade_status"
#define OCC_T_CONNTRACK_LIST "conntrack_list"
#define OCC_T_FILE_HASH      "file_hash"
#define OCC_T_POLICY_STATUS  "policy_status"
#define OCC_T_AUDIT_STATUS   "audit_status"

/* 结果文本化截断上限（任务书：8KB） */
#define OCC_TOOL_OUT_MAX 8192

/*
 * B4 §C：旗控动态工具数组容量。默认 9 件 + netcfg 1 + task/recall 2 +
 * model 3 + netlink_sense 1 + read 15 = 全旗 31 件；40 留 9 位余量。
 * occ_tool_defs() 组装前按 §C.1 公式算 need，超限 fail-closed 回落
 * 基础 9 件并仅首次 stderr 警告；追加循环内每项再查本上限。
 * occ.c 的 /tools 目录数组与 test_kernel_tools 的 rows/live 同用本值。
 */
#define OCC_TOOL_DYN_MAX 40

/* 每工具默认/上限超时（ms；可配 OCC_TOOL_TIMEOUT_MS） */
#define OCC_TOOL_TIMEOUT_DEF_MS 60000

/*
 * 工具面定义（name/description/parameters JSON Schema 文本）。返回静态
 * 数组；默认 *n 恒 9（六件套 + O-17 文件管理三件 rm/mv/mkdir）。直接
 * 喂 occ_llm_req.tools。
 * E3：OCC_ORCH_TOOLS=1 时返回 11 件（尾部追加 task+recall——判级/派发
 * 协议见 orch.h）。
 * B2 §4.3：C-P2a netcfg（+1）、路 B model（+3）、路 C netlink_sense
 * （+1）按 env 旗控追加；未置位时仍返回 TOOLS 原数组（9 件，请求字节
 * 零变化）。/tools 第一段与请求定义面共用本函数（单一真源）。
 */
const occ_tool_def *occ_tool_defs(size_t *n);
int occ_tool_is_known(const char *name);

/* O-6：cwd 是否命中 aik-sandbox 显式 bind 源拒绝面（ro/rw 共用表，
 * 与 user/ai-runtime/sandbox/aik-sandbox.c valid_bind_src 同源硬编码——见
 * sandbox.c 注；P-2 Phase A 起 occ 侧保守面多拒 /home——家目录树
 * 不进沙箱视图）。启动处命中即回退 workdir=/var/ai/work（mkdir -p
 * 0755），否则首发 bash 全灭（rw-path 拒挂）。纯判定不动文件系统。 */
int occ_sandbox_cwd_denied(const char *cwd);

/* P-2 Phase A（C 棒，MULTIUSER §6/§7）：per-user 沙箱回退工作区。
 * occ_sandbox_user_workdir_for：纯路径计算（不碰文件系统；单测直接
 * 喂 uid）。uid==0 → -1（root/admin 保持共享 /var/ai/work，兼容现役
 * +现有测试）；无 passwd 条目/名字不合法（仅许 [A-Za-z0-9._-]，路径
 * 段防注入）→ -1（诚实回落共享路径，不炸）；否则 buf 填
 * "/var/ai/work/<pw_name>" 返回 0。
 * occ_sandbox_ensure_user_workdir：懒建 per-user 目录（0700 属
 * uid:gid；euid==0 时 mkdir+chown，非 root 组装者 mkdir 属自己——
 * 父目录不可写即失败，由调用方诚实回落共享路径）。幂等：已有同名
 * 目录不重建不清空；同名非目录=失败。bash 执行面（occ_sandbox_bash）
 * 在 workdir 为共享回退路径且非 root 时接线这两件；env 无既有覆盖
 * 通道（OCC_SANDBOX_WORKDIR 不存在）——默认路径计算即唯一面。 */
int occ_sandbox_user_workdir_for(uid_t uid, char *buf, size_t buflen);
int occ_sandbox_ensure_user_workdir(const char *path, uid_t uid, gid_t gid);

/* ---- O-9/O-4（UX-O §2）：occ 面 W2 高危确认门 ---- */
struct occ_tool_ctx;			/* 前向（本块早于 ctx typedef） */
#define OCC_W2_TIER_PRIVILEGED 0	/* root / /su 提权：W2=确认后放行 */
#define OCC_W2_TIER_CONFIRMED  1	/* sudo 组：W1 only */
#define OCC_W2_TIER_RESTRICTED 2	/* 其他用户：W1 only（安全兜底档） */

/* ---- LD-01：用户权限三档（settings.toml permission_mode） ----
 * 与上面的系统策略档（tier 字段）正交：tier 是 policy 派生的上限，
 * user_tier 是用户偏好；用户档只能在上限之内起作用（policy 非
 * privileged 时 W2 仍全拒，full 也抬不动——红线）。
 * readonly 有意取 0：memset 清零的 gate（嵌入/旧测试面）落最窄档
 * fail-closed；生产 gate 由 occ.c 启动时显式解析（env > settings）。
 * headless（confirm 回调为空）不受用户档位影响：三档分支均要求
 * 交互面存在，-p 默认拒 W2 / W1 自动放行的现行为零变化。 */
#define OCC_USER_TIER_READONLY 0	/* 只读：非 R 一律拒（不询问） */
#define OCC_USER_TIER_AUTO     1	/* 自动审批（新装默认）：W2 同类
					 * 问一次（会话内 s 后免问） */
#define OCC_USER_TIER_FULL     2	/* 完全访问：W2 全自动放行（沙箱/
					 * 审计/上限照旧；记住跨会话） */

/* 审计参数摘要上限（W2/W1 裁决与桌面 C 帧 digest 共用；与 policy 层
 * args 上限 255 留余量） */
#define W2_AUDIT_MAX 240

typedef struct occ_w2_gate {
	volatile int tier;	/* 档位（O-10：main 按 policy 初始化；
				 * /su 成功→PRIVILEGED、/su 0→回落） */
	volatile int user_tier;	/* LD-01：用户档位（OCC_USER_TIER_*）；
				 * volatile 与相邻 tier 同口径（R1-D5）：
				 * TUI 主线程（/permission、桌面 S 帧）写、
				 * worker 线程每次 occ_tool_exec 重读。
				 * 只读档拒非 R（occ_tool_exec）、auto 档
				 * W2 同类问一次、full 档 W2 全自动——
				 * 均只在交互面（confirm 非空）生效；
				 * 上限判定仍只看 tier（policy//su）。
				 * D1（R1）：/~ 人手通道不受本档约束
				 * （见 tools.c w2_gate_decide human 参数） */
	int allow_w2;		/* headless --allow-w2：显式开门免确认 */
	int denied;		/* 已拒绝计数（-p 收尾 stderr 指引用） */
	/* 交互确认回调（TUI）：1=放行 0=拒绝/超时；NULL=headless（默认拒） */
	int (*confirm)(void *ud, const char *title, const char *detail);
	void *ud;
	/* O-18：会话级放行表（面板「s 本会话同类放行」入键；decide 在
	 * confirm 前查表命中即放行——同会话同理由键免再问，跨会话不
	 * 复用（进程退出即焚）；headless 无面板→表恒空→行为零变化）。
	 * last_key=最近一次 classify W2 的归一理由键（occ_tool_exec
	 * decide 前存；TUI s 应答侧经 occ_w2_ses_allow_add 取去入表——
	 * 主线程写与 worker 读的序由 w2 应答 cond 链定序）。
	 * ses_allowable=本次 W2 是否允许「s 本会话同类放行」；B2 §4.3
	 * 路 B：model_install/model_remove 每次都必须显式确认（多 GB
	 * 下载/删模型），置 0——decide 跳过放行表、TUI s 应答被拒。 */
	char ses_allow[8][48];
	int ses_allow_n;
	int ses_allow_hits;
	char last_key[48];
	int ses_allowable;		/* 1=可入会话放行表（缺省不可） */
	/* B5 后半（桌面 confirm 模式）：确认面来源（审计 confirm= 与桌面
	 * C 帧共用；NULL→"tui"=TUI/旧行为）；last_tool/last_risk/
	 * last_digest=最近一次过确认门的调用展示字段（desktop_confirm_cb
	 * 发 C 帧用；TUI/headless 不读，零行为变化） */
	const char *confirm_source;
	char last_tool[48];
	char last_risk[8];
	char last_digest[W2_AUDIT_MAX + 1];
} occ_w2_gate;

/* O-18：把最近一次 W2 的归一理由键入会话放行表（TUI 面板 s 应答侧
 * 调；去重；满 8 槽淘汰最老）。 */
void occ_w2_ses_allow_add(struct occ_w2_gate *g);

/*
 * B2 路 B：带可放行判定的入表入口——ses_allowable=0（model_install/
 * model_remove）时拒绝入表并返回 -1；成功 0。occ.c 的 TUI s 应答侧
 * 必须走本函数（原 occ_w2_ses_allow_add 保留给既有测试/内部去重）。
 */
int occ_w2_ses_allow_add_if_allowed(struct occ_w2_gate *g);

/*
 * occ_w2_classify - 判定一次调用的有效风险级（O-9/O-4）
 * 返回 "R"/"W1"/"W2"；W2 时 detail 填人话理由。口径：
 *   write/edit 目标出安全区（workdir/$HOME 子树 + /tmp）→ W2；
 *   bash 命令级 W2 表（mkfs 前缀/dd of=/rm -r/reboot/kill 等）+
 *   O-4 粘贴形态（多行/sudo/管道进 sh/链式≥2）→ W2；
 *   bash 其余=W1（aik-sandbox 面隔离；通道级 W2 上限以 tools.json
 *   正典为准——本门是命令级有效风险，口径同 executor 哲学）。
 */
const char *occ_w2_classify(const struct occ_tool_ctx *ctx,
				    const char *name,
			    const char *args_json, char *detail, size_t dcap);

/*
 * occ_tool_effective_risk - plan 只读门的全工具有效风险单一真源（B2 §4.3）
 * 返回 "R"/"W1"/"W2"：
 *   read/glob/grep/recall                 → R（只读调研面）
 *   write/edit                            → W1；目标出写域（复用
 *                                           occ_write_target_ok：
 *                                           workdir∪/tmp∪/var/ai∪$HOME，
 *                                           ~/.occ、~/.aikernel 恒拒）= W2
 *   rm/mv/mkdir                           → W1；出域 = W2（同
 *                                           occ_write_target_ok）
 *   bash                                  → W1；w2_bash_hit 命中 = W2
 *   config_write_network                  → show=R；write/remove=W2
 *   model_install / model_remove          → W2（每次确认；禁会话放行）
 *   model_benchmark                       → W1（plan 下拒）
 *   netlink_sense                         → R（OCC_KERNEL_TOOLS 关闭时
 *                                           不在清单内→未知=W2）
 *   task                                  → W1（plan 下拒——防子代理绕过）
 *   未知工具                              → W2（fail-closed）
 * 只读工具清单必须覆盖 occ_tool_defs() 的每一件（新增工具未登记即
 * 落 W2 拒绝，不是默认放行）。plan 关闭时本函数不影响执行链。
 */
const char *occ_tool_effective_risk(const struct occ_tool_ctx *ctx,
				    const char *name,
				    const char *args_json);

/*
 * B2 §4.3 路 C：/tools 第一段（OCC 可执行工具）的展示行。单一真源=
 * occ_tool_defs()：逐件取 name + occ_tool_effective_risk() 的代表性
 * 风险（参数相关的工具在 risk 文本里注明另一档，如「W1（出域 W2）」），
 * confirm=该工具是否可能触发 W2 确认门。返回写入行数（≤cap）。
 */
typedef struct occ_tool_catalog_row {
	char name[64];
	char risk[32];
	int confirm;
} occ_tool_catalog_row;

size_t occ_tool_catalog(const struct occ_tool_ctx *ctx,
			occ_tool_catalog_row *rows, size_t cap);

/* ---- 执行上下文 ---- */
struct occ_orch;			/* 前向（occ_core/orch.h；避免头环） */
typedef struct occ_tool_ctx {
	occ_db *db;			/* 可 NULL（无 durable 落库需求时） */
	const char *session_id;		/* ses_…（trace/快照路径；task
					 * 工具 spawn 的 parent） */
	const char *msg_id;		/* 携带该 toolCall 的 assistant msg */
	const char *workdir;		/* 工作目录（glob/bash rw 面）；
					 * NULL=getcwd */
	const char *snaproot;		/* NULL=OCC_SNAPROOT/~/.occ/snapshots */
	const char *trace_dir;		/* NULL=OCC_TRACE_DIR/~/.occ/trace */
	long long timeout_ms;		/* 0=缺省 OCC_TOOL_TIMEOUT_DEF_MS */
	struct occ_orch *orch;		/* E3：编排运行时（task 工具执行
					 * 面；NULL=编排未启用——task
					 * 调用返回结构化人话错误） */
	struct occ_w2_gate *w2;		/* O-9（UX-O §2）：W2 确认门；
					 * NULL=嵌入/测试面零行为变化 */
	int w2_confirmed;			/* J-7=A（P-52 病②）：本次调用
						 * 已经 W2 门确认/放行——
						 * write/edit 域校验对特权档
						 * 放行越界写（~/.occ、
						 * ~/.aikernel 红线不豁免）；
						 * occ_tool_exec
						 * 门后置位，嵌入面恒 0 */
	int plan_mode;				/* B2 §4.3：plan 只读调研
						 * （会话级；occ_loop_opts
						 * 透传，控制台 ctx 同源）。
						 * 1=非 R 工具在 W2 判定
						 * 之前硬拒（不弹面板，
						 * 审计 DENY/plan） */
	int read_only;				/* B5 §4.3（W1）：桌面入口
						 * 只开 R 面——非 R 工具在
						 * W2 判定之前硬拒（审计
						 * DENY/readonly-entry）；
						 * 确认通道是 B5 后半 */
	int confirm_writes;			/* B5 后半：桌面 confirm 模式
						 * （OCC_DESKTOP_CONFIRM=1）——
						 * 门序 plan→read_only→W1
						 * 确认→W2；0=旧行为（W1
						 * 直接放行，审计零变化） */
} occ_tool_ctx;

/* ---- 执行结果 ---- */
typedef struct occ_tool_result {
	char *text;			/* 结果文本（截断至 8KB；heap） */
	int rc;				/* 0=成功；非 0=失败（text 带 ERROR） */
	long long dur_ms;		/* 耗时 */
	size_t out_bytes;		/* 截断前产物大小 */
	char toolcall_id[OCC_ID_LEN];	/* occ_toolcall 行 id（tc_…；
					 * 落库成功时非空） */
} occ_tool_result;

void occ_tool_result_free(occ_tool_result *r);

/*
 * occ_tool_exec - 执行一次工具调用（完整链：参数解析→（write/edit）
 * 快照→执行→trace JSONL→（ctx->db 非空）occ_toolcall 行落库）。
 * name 未知 → rc=ENOENT 风格错误文本（回灌模型，不崩）。args_json
 * NULL/空按 {} 处理。不会因任何工具失败而终止调用方。
 */
int occ_tool_exec(const occ_tool_ctx *ctx, const char *name,
		  const char *call_id, const char *args_json,
		  occ_tool_result *out);

/* ---- B2 §4.3 路 B：本地模型生命周期工具（OCC_MODEL_TOOLS=1 注册） ----
 * occ_model_tool_exec：model_install/model_benchmark/model_remove 执行
 * 面（tool 名已由调用方校验；成功/失败均返回堆文本，调用方 free；
 * rc 0=成功，-1=失败）。真实语义见 model_tools.c 头注：install 硬件门
 * → ollama pull/show/ping → 经 occ_provider_toml_add_slot 写槽位；
 * remove 目录校验/活动模型二次确认/delete/注销/云端兜底；benchmark
 * 3 条固定提示 → p50/p95/tok-s → ~/.aikernel/model-bench.json (0600)。
 * 所有配置写入只走 provider writer；绝不读/打印 api_key。
 * tools.c 以弱符号接入（未链接 model_tools.o 的单测面不炸；真执行面
 * 只在 occ 主程序与 test_model_tools 链入）。 */
int occ_model_tool_exec(const occ_tool_ctx *ctx, const char *name,
			const char *args_json, char **out_text);

/* ---- B2 §4.3 路 C：内核感知面（OCC_KERNEL_TOOLS=1 注册） ----
 * occ_kernel_tool_exec：netlink_sense 执行面（成功/失败均返回堆文本，
 * 调用方 free；rc 0=成功，-1=失败）。真实语义见 kernel_tools.c 头注：
 * NETLINK_AI SENSE 客户端（cpu 编号/all、count 1..4096、human/raw），
 * 读即消费，输出 8KB 截断，审计只记 cpu/count/format/bytes。无内核/
 * 非 root/客户端未链接 → "ERROR: ..." 人话失败，绝不空成功。
 * tools.c 以弱符号接入（未链接 kernel_tools.o 的单测面 fail-closed；
 * 真执行面只在 occ 主程序与 test_kernel_tools 链入）。 */
int occ_kernel_tool_exec(const occ_tool_ctx *ctx, const char *name,
			 const char *args_json, char **out_text);

/* ---- B4 §A：15 件宿主只读系统工具执行面（OCC_READ_TOOLS=1 注册） ----
 * 实现=occ_tools/read_tools.c（接口细节见 read_tools.h：JSON 信封
 * aik-read/1、6000B 内部硬上限、固定 argv 宿主只读 exec、脱敏、错误码
 * 表）。本处只做弱声明：tools.c 用弱符号接入，未链接 read_tools.o 的
 * 测试面 dispatch 诚实报「执行面未链接」，绝不空成功/假成功；occ 主
 * 程序与 test_kernel_tools 强链 read_tools.o。默认关（OCC_READ_TOOLS
 * 未置位）时 defs/known/risk 均不受影响（请求字节零变化）。
 * OCC_READ_TOOLS_IMPL 由 read_tools.c 定义——避免执行面定义吃到本块
 * 的 weak 属性（定义必须保持强符号）。 */
#ifndef OCC_READ_TOOLS_IMPL
extern const occ_tool_def *occ_read_tool_defs(size_t *n)
	__attribute__((weak));
extern int occ_read_tool_known(const char *name)
	__attribute__((weak));
extern int occ_read_tool_exec(const occ_tool_ctx *ctx, const char *name,
			      const char *args_json, char **out_text)
	__attribute__((weak));
#endif

/* sec2 1.3：只读拒绝面名单（tools.c 定义一份；file_hash 与
 * 三件默认只读工具 read/grep/glob 共用）。1=命中。tools.o 恒
 * 在链接闭包里——普通强声明，无弱引用缺席面。 */
int occ_read_path_denied(const char *logical);

/* 只读拒绝面的判定与打开后复核（tools.c 定义一份；间接读面——task
 * read_result 的结果文件、review 的结果文件与 md5/contains 证据、编排
 * 器的 stdout 尾窗——与读工具打开后的时间窗复核共用这一份，不另抄名
 * 单）。occ_read_denied 判绝对路径（原样→字面规范化→realpath→末分量
 * 悬空链接跟到目标，跟不动按拒）；occ_read_fd_denied 按已打开 fd 的
 * /proc/self/fd 真实路径判（解析不出来按拒——失败的方向安全）。
 * 1=命中。 */
int occ_read_denied(const char *abs);
int occ_read_fd_denied(int fd);

/* 归一化路径缓冲的统一尺寸：occ_resolve_path 对「归一后放不下」诚实
 * 失败、绝不截断着用（截断路径可能指到另一个真实存在的文件，判与读
 * 都会落到错的对象上）——调用方给 out 的缓冲一律用这个常量。 */
#define OCC_RESOLVE_PATH_MAX 4096

/* 相对/绝对路径的间接读面收口（tools.c 定义一份）：buf 里的路径先按
 * 进程工作目录归一成绝对路径（occ_resolve_path 的相对分支要求显式工
 * 作目录，"." 即进程工作目录），再过读面名单（occ_read_denied）。
 * 返回 1=不读：buf 为空、归一后放不下、解析不出来（三者都按「读到
 * 不到」处理）或命中名单（命中另落一行 DENY/protected 审计，tool=
 * 调用方给的名字，args 摘要 "-"）。返回 0 时 buf 已是归一后的绝对路
 * 径——调用方用它打开。*hit（可 NULL）区分两种「不读」：1=命中名单
 * （审计已落）、0=读不到——调用方的拒绝明细分开说：放不下就是放不
 * 下，不冒充命中。review 的结果文件/证据、编排器的 stdout 尾窗共用
 * 这一个入口，不另抄。 */
int occ_read_rel_denied(const char *tool, char *buf, size_t cap, int *hit);

/* 两棵受保护树（~/.aikernel、~/.occ）的强判定（sec1/sec2 按树名参数
 * 化的判定，两树各一）：字面、字面规范化、/root/<树> 不看 HOME、链接
 * 跟到目标、跟不动按拒。bash 显式 workdir 的门前与执行面共用。 */
int occ_abs_under_home_protected(const char *abs);

/* 受保护目标拒绝的一行审计（DENY confirm=protected；tools.c 的
 * w2_audit 薄包装——审计写失败不改裁决）。间接读面与沙箱 workdir 的
 * 拒绝共用；args 无白名单键时参数摘要为 "-"（与 w2 口径一致）。 */
void occ_audit_deny_protected(const char *name, const char *args_json);

/* 时间窗测试钩子（读点接多处：tools.c 的 read_whole——read/grep/
 * edit/网配展示/写前快照共用——与 tool_edit 的写回、read_file_head
 * ——task read_result；read_tools.c 的 rd_hash_file——file_hash；
 * review.c 的 read_file_cap 与 occ_review_md5_file；orch.c 的
 * read_stdout_tail）。生产实现为空（tools.c 里的弱定义；出货二进制
 * 不含任何按环境换路径的行为，也不引用相应环境变量名）；单测二进制
 * 以强定义覆盖——把「门前的判定之后、open() 之前」这段窗口里换掉路
 * 径上一级目录的动作做成确定性的（不靠 sleep 碰运气）。钩子只做调
 * 用方本就能做的 rename+symlink，不提权、不绕过任何判定——打开后的
 * /proc/self/fd 复核照常把关。 */
void occ_test_dir_swap_hook(const char *path);

/* ---- B2 §4.3 路 C：/config 只读快照（人类命令；不做 AI 工具） ----
 * 配置含凭据：本 API 只返回 api_key 的「已配置/未配置 + 长度」，绝不
 * 暴露明文；model.toml 只读解析（occ_provider_load_all），坏文件人话
 * 降级。config_dir/model_count/model 来自 model.toml；ctx_limit/lang/
 * session 是 OCC 运行时值，由调用方传入。 */
typedef struct occ_kernel_config_view {
	char config_dir[512];
	char model_toml[512];
	char model[96];
	int model_count;	/* -1=未知（不可解析/无槽位） */
	int api_key_state;	/* -1=未知；0=未配置；1=已配置 */
	size_t api_key_len;
	int degraded;		/* 1=model.toml 不可读/无可解析槽位 */
	char diag[256];		/* degraded 时的人话原因 */
} occ_kernel_config_view;

/* 解析 model.toml（override 非空优先；否则 OCC_MODEL_TOML；否则
 * $HOME/.aikernel/model.toml）。无 HOME/无 override → -1 且 diag 写
 * 人话（调用方如实显示）；文件坏 → 0 + degraded=1（其余字段尽力）。 */
int occ_kernel_config_probe(const char *model_toml_override,
			    occ_kernel_config_view *v);

/* /config get <key>：config_dir/model_count/model/ctx_limit/lang/
 * session/api_key。已知键 0；未知键 -2。api_key 只回脱敏文本。 */
int occ_kernel_config_get(const occ_kernel_config_view *v, const char *key,
			  long long ctx_limit, const char *lang,
			  const char *session, char *out, size_t cap);

/* /config 概览（单行；degraded 时附人话警告）。 */
int occ_kernel_config_overview(const occ_kernel_config_view *v,
			       long long ctx_limit, const char *lang,
			       const char *session, char *out, size_t cap);

/* /config set 结果码（>0）；0=参数错误，-1=内部错误。 */
enum occ_kernel_config_set_rc {
	OCC_CFG_SET_LANG = 1,		/* 语言档：调用方按 /lang 同源应用 */
	OCC_CFG_SET_REDIRECT = 2,	/* 有真实消费者但在别的命令（/sessions） */
	OCC_CFG_SET_RETIRED = 3,	/* 旧键在 OCC 无消费者：已退役 */
	OCC_CFG_SET_UNKNOWN = 4,	/* 未知键 */
};

/* /config set <key> <value>：只分类/校验，绝不写 model.toml——旧键
 * ctx_len/max_tokens/stream/local_api/color/verbose 一律退役（不得假
 * 成功）；lang 返回 LANG 由调用方应用 /lang；session 指到 /sessions。 */
int occ_kernel_config_set(const char *key, const char *value,
			  char *out, size_t cap);

/* ---- 快照（write/edit/config_write_network 共用；单测直接调） ----
 * 成功 0（ret 备注路径到 buf）；原文件不存在 → 0 且落 <mangled>.ABSENT。
 * -2=原文件读取被打开后的复核拒绝（audit_tool=调用方工具名，命中落一
 * 行 DENY/protected 审计）——快照不取、不落墓碑，调用方须就此放弃本
 * 次写（快照是为了可撤回，取不到就不能写）。其余失败 -1（err/stderr
 * 文本人话）。路径形态：~/.occ/snapshots/<session>/<msg>/<mangled>；
 * mangled = 百分比编码（'%'→%25、'/'→%2f，单射——b2 修复 b1 的
 * '/'→'_' 碰撞缺陷 /tmp/a_b vs /tmp/a/b，详见 tools.c 头注）。
 * P-50：db 非 NULL 时随快照落 occ_snap manifest 行（DB 外部锚——
 * undo/redo 消费前对账；落库失败仅 stderr 警告并退化为 legacy sidecar
 * 校验，不阻断快照本体，与 sidecar 写失败同款降级哲学）。
 */
int occ_snapshot_stage(occ_db *db, const char *snaproot,
		       const char *session_id, const char *msg_id,
		       const char *abs_path, char *buf, size_t buflen,
		       const char *audit_tool);

/* API 版本钉：occ_snapshot_stage 带 audit_tool 尾参（打开后复核批次起）
 * ——单测据此选调用形态，同一份测试文件在变更前后的源码上都可编译。 */
#define OCC_SNAPSHOT_AUDIT_TOOL_ARG 1

/* b2（revert.c 复用）：mangle 编码（'%','/','.'→%XX，单射）与反解、
 * 快照根解析。unmangle 返回 0 成功 / -1（NULL 或缓冲不足）。 */
void occ_snap_mangle(const char *abs, char *out, size_t outlen);
int occ_snap_unmangle(const char *mangled, char *out, size_t outlen);
const char *occ_snap_root(char *buf, size_t buflen);

/* b2：相对路径按指定 workdir 解析为绝对（与工具执行同口径；undo 用） */
int occ_resolve_path(const char *workdir, const char *raw,
		     char *out, size_t outlen);

/* path_is_under - abs 路径是否位于 base 之下（含相等） */
int occ_path_is_under(const char *abs, const char *base);

/* Private aistreamd state, for both plain and dedicated file readers. */
int occ_private_stream_state_path(const char *path);

/* 写面守卫（write/edit/rm/mv/mkdir）：cwd 子树 ∪ /tmp ∪ /var/ai ∪ $HOME
 * （W1 惯例目标域）；~/.occ（会话库完整性）与 ~/.aikernel（sec1：本人
 * 的审计记录、模型密钥、桌面席位令牌与会话）两棵子树一律拒绝，任何
 * 档位、确认与放行表都不豁免——只认这一个名字，邻名不受累；按字面
 * 规范化后的路径与规范路径两路判，/root/.aikernel 不看 HOME。
 * abs 必须已 realpath 化或以 / 开头。 */
int occ_write_target_ok(const char *abs, const char *cwd);

/* UTF-8 边界安全截断：至多 max 字节，返回实际保留字节数（不切多字节）。
 * 尾部补 suffix（如 "\n…[truncated N B]"）写入 dst。 */
size_t occ_utf8_trunc(const char *src, size_t len, size_t max,
		      char *dst, size_t dstlen);

/* ---- trace（单测直接调） ----
 * 单行 JSONL 追加。args 摘要：原文截 256 字节（UTF-8 安全）。
 * 永不失败阻断：打开/写失败仅 stderr 警告一次。
 */
int occ_trace_tool(const char *trace_dir, const char *session_id,
		   const char *msg_id, const char *tool,
		   const char *args_json, int rc, long long dur_ms,
		   size_t out_bytes);

/* ---- 控制台 /~ 执行面（PL-1 B1，2026-11-30） ----
 * 与 occ_sandbox_bash 同一 aik-sandbox create/run/destroy 管线与同一条
 * 红线（沙箱不可用即拒绝，绝不降级裸跑），但：
 *   - 输出交回堆缓冲（上限 1MB），不受工具面 8KB 截断；
 *   - phase/exit_code/timed_out 原样保留（AIF-09 相位语义），供控制台
 *     终端块把「组装失败/沙箱失败/命令非零/超时/信号」分别呈现。
 * 仅供 occ.c 的 /~ 路径使用；工具调用的 8KB 语义不变。 */
typedef struct occ_sandbox_exec {
	char *out;		/* heap；stdout+stderr 合流，NUL 结尾 */
	size_t out_len;
	int rc;			/* 0=命令已执行（含非零退出）；-1=沙箱面失败 */
	int exit_code;		/* 命令退出码；128+N=信号；-1=未知 */
	int timed_out;		/* 1=超时（已 SIGKILL 全进程组） */
	const char *phase;	/* AIF-09 相位字面量；NULL=来源未定 */
	char err[512];		/* rc=-1 时人话原因 */
} occ_sandbox_exec;

int occ_sandbox_bash_ex(const occ_tool_ctx *ctx, const char *command,
			const char *workdir_arg, long long timeout_ms,
			occ_sandbox_exec *res);
void occ_sandbox_exec_free(occ_sandbox_exec *res);

/* ---- 控制台 /~ 单入口（plan 门 + W2 门 + 大输出沙箱执行） ----
 * 人类在控制台输入的命令与 bash 工具同源：plan 模式先硬拒（非 R 不
 * 可执行，审计 DENY/plan）→ occ_w2_classify 判定 W2 →
 * w2_gate_decide（allow_w2/tier/confirm 三态；confirm 由 occ.c 接
 * TUI 面板，可在 worker 线程等待主线程应答）→ occ_sandbox_bash_ex。
 * 不落 occ_toolcall / 不进模型上下文（/~ 输出只进终端块；审计另记
 * console-shell 行）。 */
typedef struct occ_console_result {
	char *out;		/* heap；命令输出（可能 NULL） */
	size_t len;
	int exit_code;		/* 命令退出码；128+N=信号；-1=未知 */
	int timed_out;
	int denied;		/* 1=W2/策略拒绝（未执行） */
	int plan_denied;	/* 1=plan 只读门拒绝（B2 §4.3：denied 子集，
				 * 供 TUI 区分 [blocked · plan] 与 W2 面板拒） */
	int sandbox_fail;	/* 1=组装/沙箱面失败（未完成） */
	const char *phase;	/* AIF-09 相位；NULL=来源未定 */
	char msg[320];		/* denied/sandbox_fail 的人话原因 */
} occ_console_result;

int occ_console_bash(const occ_tool_ctx *ctx, const char *command,
		     const char *workdir, long long timeout_ms,
		     occ_console_result *out);
void occ_console_result_free(occ_console_result *r);

/* 控制台命令审计（~/.aikernel/audit.log；tool=console-shell）：
 * 安全红线：/~ 是人类输入，命令可能含 token/口令——args 只记
 * cmd_sha256=<64hex>、cmd_len、cwd=<净化截断路径 ≤200B>、dur，绝不
 * 落命令原文（内置 pwd/cd 同口径；cwd 按计划 §4.2 保留可读）。
 * result 记 exit=N / timeout / signal=N /
 * DENY w2 / DENY tty / DENY cwd / DENY too-long / sandbox-fail，danger
 * 记 w2/tty/cwd/too-long/timeout/signal/phase。写失败不改执行结果
 * （与 W2 审计同哲学；W2 路径的命令也以 sha256 摘要进 args）。 */
void occ_console_audit(const char *command, const char *workdir,
		       const char *result, const char *danger,
		       long long dur_ms);

/* 当前单调毫秒（耗时测量） */
long long occ_monotonic_ms(void);

/* 测试钩子：清空 aik-sandbox --rw-path 探测缓存（单测换 stub 用；
 * 生产进程探测一次即缓存，不调用本函数） */
void occ_sandbox_probe_cache_reset(void);

#endif /* _OCC_TOOLS_H */
