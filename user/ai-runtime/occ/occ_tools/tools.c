/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tools.c - occ 工具面实现（T9b1 六件套 + O-17 文件管理三件；
 * OPENCODE-PLAN §7）
 *
 * read/write/edit/glob/grep 直接实现（朴素、零第三方依赖：fnmatch +
 * 字节子串搜索，不引 PCRE——任务书明示）；bash 经 occ_tools/sandbox.c
 * 的 aik-sandbox 对接（namespace 隔离；不可用即拒）；O-17 rm/mv/
 * mkdir 走宿主面（write 同款域守卫——AI 建得了也删得掉）。
 *
 * 每次执行的副作用链（occ_tool_exec 单入口）：
 *   参数解析 → （write/edit）快照 stage → 执行 → trace JSONL →
 *   （ctx->db 给定）occ_toolcall 行 + tool 结果消息单事务落库
 *   （durable：先落库再回灌——loop 下轮从库重读，OPENCODE-PLAN §6）。
 *
 * 结果文本化：成功=payload（read/grep 带行号等上下文），失败=
 * "ERROR: <人话>"；一律 UTF-8 边界安全截断至 8KB。
 */
#define _GNU_SOURCE
#include "occ_tools.h"
#include "occ_tools_priv.h"
#include "sha256.h"			/* S-FINDING-01：快照 sidecar */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "occ_core/orch.h"			/* E3：task 工具执行面 */
#include "occ_core/occ_sme.h"	/* E6：recall 记忆检索 */
#include "occ_core/review.h"			/* E4：return 走验收环 */
#include "occ_core/occ_ac.h"		/* E5：done→request_compact 闸 */
#include "occ_llm/occ_catalog.h"		/* E7：定价四字段消费点
						 * （task 工具 budget 段
						 * 显示参考——只读查询） */

#include "store/store_json.h"

#include "occ_utf8.h"		/* E10②：UTF-8 校验/净化共用件
				 * （bash 工具结果源端净化与 occ_llm
				 * 请求体出口兜底同一实现） */

#include "occ_core/occ_lang.h"		/* O-20 A2：语档文案面 */

#include "policy/ai_user_policy.h"	/* P-60/D3：W2 裁决落审计 */

/* ---- P-60/D3（AIF-05a）：W2 裁决落审计 ----
 * 审计 API 以弱引用接入：occ 主程序链入 policy 对象（真落
 * ~/.aikernel/audit.log）；只链 occ_tools 的单测二进制不链 policy——弱
 * 未定义符号解析为 NULL、审计静默跳过（user/ai-runtime/occ/Makefile 各条测试
 * 链接行零改动）。test_w2gate 以强定义桩压过弱引用，截获调用断言字段。
 * 审计写失败（含符号缺席）绝不改变裁决结果。 */
extern int ai_policy_audit_ex(uid_t uid, enum ai_policy_mode mode,
			      const char *tool, const char *args,
			      const char *result, const char *lease_id,
			      const char *danger,
			      const char *confirm_source)
	__attribute__((weak));
extern enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
	__attribute__((weak));

/* B2 路 B：model 工具执行面弱引用——只链 occ_tools 的单测不链
 * model_tools.o，符号缺席时调用点诚实报错（开关关闭时不触达）。occ
 * 主程序与 test_model_tools 强链 model_tools.o。 */
extern int occ_model_tool_exec(const occ_tool_ctx *ctx, const char *name,
			       const char *args_json, char **out_text)
	__attribute__((weak));

/* B2 §4.3 路 C：netlink_sense 执行面弱引用——只链 occ_tools 的单测不
 * 链 kernel_tools.o，符号缺席时调用点诚实报错（开关关闭时不触达）。
 * occ 主程序与 test_kernel_tools 强链 kernel_tools.o。 */
extern int occ_kernel_tool_exec(const occ_tool_ctx *ctx, const char *name,
				const char *args_json, char **out_text)
	__attribute__((weak));

/* ---- 结果缓冲（occ_tools_priv.h 契约实现） ---- */

void occ_ob_put(occ_obuf *o, const char *s, size_t n)
{
	o->total += n;
	if (o->len + n <= OCC_TOOL_OUT_MAX) {
		memcpy(o->buf + o->len, s, n);
		o->len += n;
	} else {
		size_t room = OCC_TOOL_OUT_MAX > o->len ?
			      OCC_TOOL_OUT_MAX - o->len : 0;

		if (room) {
			size_t keep = n < room ? n : room;
			size_t cut = keep;

			/* UTF-8 边界回退（不切多字节字符） */
			while (cut > 0 &&
			       ((unsigned char)s[cut] & 0xC0) == 0x80)
				cut--;
			if (cut == 0)
				cut = keep;
			memcpy(o->buf + o->len, s, cut);
			o->len += cut;
		}
		o->truncated = 1;
	}
}

void occ_ob_puts(occ_obuf *o, const char *s)
{
	occ_ob_put(o, s, strlen(s));
}

void occ_ob_printf(occ_obuf *o, const char *fmt, ...)
{
	char tmp[512];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	occ_ob_puts(o, tmp);
}

/* ---- 参数 schema（LLM 请求 tools 定义；键序=此处字面序） ---- */

static const char SCHEMA_READ[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"path\":{\"type\":\"string\",\"description\":\"文件绝对或相对"
	"（工作目录）路径\"},"
	"\"offset\":{\"type\":\"integer\",\"description\":\"起始行号"
	"（1 起；缺省 1）\",\"minimum\":1},"
	"\"limit\":{\"type\":\"integer\",\"description\":\"读取行数上限"
	"（缺省 500）\",\"minimum\":1}"
	"},\"required\":[\"path\"]}";

static const char SCHEMA_WRITE[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"path\":{\"type\":\"string\",\"description\":\"目标文件路径"
	"（限工作目录子树、/tmp、/var/ai、$HOME）\"},"
	"\"content\":{\"type\":\"string\",\"description\":\"完整文件内容"
	"（整文件覆写）\"}"
	"},\"required\":[\"path\",\"content\"]}";

static const char SCHEMA_EDIT[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"path\":{\"type\":\"string\",\"description\":\"目标文件路径\"},"
	"\"oldString\":{\"type\":\"string\",\"description\":\"被替换的精确"
	"字符串（必须在文件中唯一，或配合 replaceAll）\"},"
	"\"newString\":{\"type\":\"string\",\"description\":\"替换后的"
	"字符串\"},"
	"\"replaceAll\":{\"type\":\"boolean\",\"description\":\"true=替换"
	"全部出现；缺省 false（多处命中即报错）\"}"
	"},\"required\":[\"path\",\"oldString\",\"newString\"]}";

static const char SCHEMA_GLOB[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"pattern\":{\"type\":\"string\",\"description\":\"glob 模式："
	"** 跨任意层目录，* 不跨 /；点文件需模式显式以 . 开头"
	"（如 **/.*）\"},"
	"\"path\":{\"type\":\"string\",\"description\":\"搜索根目录"
	"（缺省工作目录）\"}"
	"},\"required\":[\"pattern\"]}";

static const char SCHEMA_GREP[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"pattern\":{\"type\":\"string\",\"description\":\"搜索文本"
	"（朴素字节子串匹配，大小写敏感；中文可用）\"},"
	"\"path\":{\"type\":\"string\",\"description\":\"搜索目标：文件或"
	"目录（缺省工作目录，递归）\"},"
	"\"glob\":{\"type\":\"string\",\"description\":\"仅搜文件名匹配"
	"该 glob 的文件（如 *.c）\"}"
	"},\"required\":[\"pattern\"]}";

static const char SCHEMA_BASH[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"command\":{\"type\":\"string\",\"description\":\"要执行的 shell"
	" 命令（在 aik-sandbox 隔离区内以 /bin/sh -c 运行；工作目录以读写"
	"方式挂入，宿主其余路径不可见；网络保留）\"},"
	"\"workdir\":{\"type\":\"string\",\"description\":\"工作目录"
	"（缺省 occ 启动目录；将以读写方式挂入沙箱，须与沙箱同 uid 属主）\"},"
	"\"timeout\":{\"type\":\"integer\",\"description\":\"超时秒数"
	"（缺省 60，上限同全局配置）\",\"minimum\":1}"
	"},\"required\":[\"command\"]}";

/* O-17 文件管理三件（write 同款宿主面；守卫=occ_write_target_ok 域
 * + w2_confirmed 豁免——mv 两端各查）。v1 诚实限制内嵌 description：
 * AI 读 schema 即知边界，不靠试错。 */
static const char SCHEMA_RM[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"path\":{\"type\":\"string\",\"description\":\"要删除的文件路径"
	"（相对路径按工作目录解析）。仅普通文件与空目录——非空目录报错"
	"（请逐个删除，v1 不做递归删）。目标域=工作目录子树∪/tmp∪/var/ai"
	"∪$HOME（越界须 W2 确认；~/.occ 恒拒）\"}"
	"},\"required\":[\"path\"]}";

static const char SCHEMA_MV[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"src\":{\"type\":\"string\",\"description\":\"源路径（文件或目录；"
	"相对路径按工作目录解析）\"},"
	"\"dst\":{\"type\":\"string\",\"description\":\"目标路径。已存在则"
	"报错（v1 不覆盖已有目标——防误覆盖）；跨设备报错（不做 copy+"
	"unlink，可 read+write 复制后 rm）。两端均须在目标域"
	"（工作目录子树∪/tmp∪/var/ai∪$HOME；越界须 W2 确认；"
	"~/.occ 恒拒）\"}"
	"},\"required\":[\"src\",\"dst\"]}";

static const char SCHEMA_MKDIR[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"path\":{\"type\":\"string\",\"description\":\"要创建的目录路径"
	"（-p 语义：父目录递归创建；已存在=幂等成功）。目标域=工作目录"
	"子树∪/tmp∪/var/ai∪$HOME（越界须 W2 确认；~/.occ 恒拒）\"}"
	"},\"required\":[\"path\"]}";

/* E3 第七工具（ORCH-DESIGN §3 拍板字段集；仅 OCC_ORCH_TOOLS=1 注册）
 * E4：return 动作升级走验收环——机械判（§4）先行，verdict/pass=裁判
 * 表态（机械判过才生效）；fail 出整改词（§3 模板）与三路去向。 */
static const char SCHEMA_TASK[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"spawn\",\"status\","
	"\"wait\",\"read_result\",\"return\"],\"description\":\"spawn=建任务"
	"并派发子智能体（可选 task_id=对该回炉任务再派）；status=查任务"
	"状态；wait=限时等待终局；"
	"read_result=读子报告与终局摘要；return=验收表态（触发验收环："
	"机械判→回炉整改词/超限升级/通过结项）\"},"
	"\"brief\":{\"type\":\"object\",\"description\":\"spawn 任务书"
	"（§3 字段集）：goal 目标一句话（必填）；fileset 授权文件集"
	"（必填非空数组，独占声明——并发任务声明同一文件会被拒绝）；"
	"forbidden 禁改清单；deliverables 交付物清单；acceptance 验收标准"
	"（尽量可机械判——file:/md5:/contains:/exit: 机检令牌会被验收环"
	"逐条核对）；selfcheck 自检清单；auth_note 授权说明；"
	"budget 预算配额（可含 wall_ms 墙钟上限毫秒、max_tokens 任务累计"
	"输入+输出 token 上限——超限即熔断取消并升级）；context 必要上下文；"
	"rework_max 回炉上限覆写（1-3，缺省 2）\"},"
	"\"task_id\":{\"type\":\"string\",\"description\":\"目标任务 id"
	"（tsk_…，spawn 返回）：status/wait/read_result/return 必填；"
	"spawn 可选=对该任务回炉再派（仅 rework 态受理工具面再派，"
	"其余态拒绝）\"},"
	"\"timeout_ms\":{\"type\":\"integer\",\"description\":\"wait 限时"
	"毫秒（缺省 2000，上限 120000；到点未终局如实返回未终局而非挂死）\","
	"\"minimum\":100},"
	"\"verdict\":{\"type\":\"string\",\"description\":\"return 动作："
	"主会话（裁判）对结果的表态原文（差距/亲跑抽查依据，记入任务"
	"事件与裁决审计）\"},"
	"\"pass\":{\"type\":\"boolean\",\"description\":\"return 动作："
	"裁判表态位（true=认可；缺省按 verdict 文本推断——含「不通过/"
	"不认可/拒绝」按否决）。仅在机械判通过后生效：机械判 fail 时"
	"强行 pass 无效（防转述验收，§4）\"}"
	"},\"required\":[\"action\"]}";

static const occ_tool_def TOOLS[] = {
	{ OCC_T_READ,  "读取文件内容（带行号，支持行窗 offset/limit）。二进制文件拒绝。", SCHEMA_READ },
	{ OCC_T_WRITE, "整文件写入（覆盖），父目录不存在则递归创建；写前自动快照原文件（可撤销地基）。", SCHEMA_WRITE },
	{ OCC_T_EDIT,  "精确字符串替换：oldString 必须在文件中唯一命中，或 replaceAll=true 全部替换；未命中/多处命中不带 replaceAll 均报错。", SCHEMA_EDIT },
	{ OCC_T_GLOB,  "文件模式匹配（递归，** 跨目录）；返回匹配路径列表。", SCHEMA_GLOB },
	{ OCC_T_GREP,  "文本搜索（字节子串匹配，含中文；返回 文件:行号:行）。", SCHEMA_GREP },
	{ OCC_T_BASH,  "在 aik-sandbox 隔离区（mount/pid/uts namespace，能力裁剪）内执行 shell 命令；沙箱不可用时拒绝执行（绝不裸跑）。", SCHEMA_BASH },
	{ OCC_T_RM,    "删除文件（宿主面，不经沙箱）：仅普通文件与空目录，非空目录报错建议逐个删；越界目标须 W2 确认。", SCHEMA_RM },
	{ OCC_T_MV,    "移动/改名（宿主面，不经沙箱）：rename 语义，不覆盖已有目标，跨设备报错；两端越界须 W2 确认。", SCHEMA_MV },
	{ OCC_T_MKDIR, "创建目录（宿主面，不经沙箱）：-p 语义父目录递归创建，已存在幂等成功；越界目标须 W2 确认。", SCHEMA_MKDIR },
};

/*
 * E3：开关组合表——OCC_ORCH_TOOLS=1 时六件套尾部追加 task。首用拷贝
 * 构造（只读静态源，无并发写面）；默认路径恒返回 TOOLS 原数组（差分
 * /p-smoke 红线：请求字节零变化）。
 */
	/* E6 第八工具：recall（ORCH §6 拍板 2026-11-12 补——模型侧记忆检索；
 * 不依赖 orch 运行时；同 OCC_ORCH_TOOLS 闸） */
static const char SCHEMA_RECALL[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"query\":{\"type\":\"string\",\"description\":\"检索词"
	"（会话名/主题/任务目标等）\"},"
	"\"layer\":{\"type\":\"string\",\"description\":\"层过滤："
	"t:<task_id>=任务层私有记忆；failed=被否决/失败尝试（默认只查"
	"清洁层——防污染）\"}"
	"},\"required\":[\"query\"]}";

/* C-P2a 第九工具：config_write_network（OCC_NETCFG_TOOLS=1 注册）。
 * 结构化写 /etc/systemd/network/70-static-<iface>.network（字典序先于
 * 出厂 80-wired → systemd-networkd 首个匹配生效=静态覆盖 DHCP；删文件
 * 即回 DHCP）。固定路径模式+全参校验——不经 write 工具的自由路径面；
 * write/remove 两动作恒 W2（人工确认门），show 只读。 */
static const char SCHEMA_NETCFG[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"write\",\"remove\","
	"\"show\"],\"description\":\"write=写静态配置文件；remove=删该"
	"文件回 DHCP；show=列出现存 .network 关键行\"},"
	"\"iface\":{\"type\":\"string\",\"description\":\"接口名（如 "
	"eth0/enp0s3；write/remove 必填；show 可选=只看该口）\"},"
	"\"address\":{\"type\":\"string\",\"description\":\"静态地址 "
	"CIDR（write 必填，如 192.168.1.10/24，掩码段 0-32）\"},"
	"\"gateway\":{\"type\":\"string\",\"description\":\"网关 IPv4"
	"（可选）\"},"
	"\"dns\":{\"type\":\"string\",\"description\":\"DNS 服务器，"
	"逗号分隔（可选，如 223.5.5.5,1.1.1.1）\"}"
	"},\"required\":[\"action\"]}";

static int occ_netcfg_tools_enabled(void)
{
	const char *e = getenv("OCC_NETCFG_TOOLS");

	return e && e[0] && strcmp(e, "0") != 0;
}

/* B2 路 B：model 生命周期工具开关（OCC_MODEL_TOOLS=1/非 "0"）。 */
static int occ_model_tools_enabled(void)
{
	const char *e = getenv("OCC_MODEL_TOOLS");

	return e && e[0] && strcmp(e, "0") != 0;
}

/* B2 §4.3 路 C：内核感知面开关（OCC_KERNEL_TOOLS=1/非 "0"）。缺省关
 * ——默认工具清单/请求字节零变化。 */
static int occ_kernel_tools_enabled(void)
{
	const char *e = getenv("OCC_KERNEL_TOOLS");

	return e && e[0] && strcmp(e, "0") != 0;
}

/* B4 §D：recall 单列开关（OCC_RECALL_TOOL=1/非 "0"）。recall 的注册
 * 条件 = OCC_ORCH_TOOLS || OCC_RECALL_TOOL；task 仍仅 OCC_ORCH_TOOLS
 * （task 留 B5）。两者都置时 recall 只追加一次（见 occ_tools_flag_key/
 * occ_tool_defs）。 */
static int occ_recall_tool_enabled(void)
{
	const char *e = getenv("OCC_RECALL_TOOL");

	return (e && e[0] && strcmp(e, "0") != 0) || occ_orch_tools_enabled();
}

/* B4 §A：15 件只读系统工具开关（OCC_READ_TOOLS=1/非 "0"；缺省关——
 * 工具清单/请求字节零变化）。仅开关打开且未容量溢出时进入 known/R。 */
static int occ_read_tools_enabled(void)
{
	const char *e = getenv("OCC_READ_TOOLS");

	return e && e[0] && strcmp(e, "0") != 0;
}

/* ---- B5.3 §4.2 S3：子代理模式（OCC_CHILD_MODE=1）最小工具面 ----
 * 子代理（orch spawn 注入 OCC_CHILD_MODE=1）只拿：
 *   read glob grep recall + 15 件 read（OCC_READ_TOOLS 闸）
 *   + write edit rm mv mkdir（fileset 强制，沿用 write_guard）
 * 没有 bash/task/netcfg/model 四件/netlink_sense——请求这些名字一律
 * "未知工具 (child)"（不是"权限不足"），执行面与定义面双处过滤。 */
static int occ_child_mode(void)
{
	const char *e = getenv(OCC_ORCH_CHILD_ENV);

	return e && e[0] && strcmp(e, "0") != 0;
}

static int occ_child_base_tool(const char *name)
{
	return name && (!strcmp(name, OCC_T_READ) ||
			!strcmp(name, OCC_T_GLOB) ||
			!strcmp(name, OCC_T_GREP) ||
			!strcmp(name, OCC_T_WRITE) ||
			!strcmp(name, OCC_T_EDIT) ||
			!strcmp(name, OCC_T_RM) ||
			!strcmp(name, OCC_T_MV) ||
			!strcmp(name, OCC_T_MKDIR));
}

/* child 面是否放行该名（recall 走开关；15 件 read 走既有 known 闸） */
static int occ_child_tool_allowed(const char *name)
{
	if (!name)
		return 0;
	if (occ_child_base_tool(name))
		return 1;
	if (!strcmp(name, OCC_T_RECALL))
		return occ_recall_tool_enabled();
	if (occ_read_tools_enabled() && occ_read_tool_known &&
	    occ_read_tool_known(name))
		return 1;
	return 0;
}

/* B2 §4.3 路 B：model 生命周期工具 schema（OCC_MODEL_TOOLS=1 注册）。
 * install/remove 恒 W2 且禁会话放行；benchmark W1。 */
static const char SCHEMA_MODEL_INSTALL[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"name\":{\"type\":\"string\",\"description\":\"模型目录中的名称"
	"（如 qwen3:8b）或 ollama_ref\"},"
	"\"bench\":{\"type\":\"boolean\",\"description\":\"装后顺带跑一次"
	"基准（缺省 false）\"}"
	"},\"required\":[\"name\"]}";

static const char SCHEMA_MODEL_BENCHMARK[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"name\":{\"type\":\"string\",\"description\":\"模型名/ollama_ref；"
	"缺省=最近安装的本地槽位模型\"},"
	"\"rounds\":{\"type\":\"integer\",\"description\":\"轮数 1-10"
	"（缺省 3）\",\"minimum\":1,\"maximum\":10}"
	"}}";

static const char SCHEMA_MODEL_REMOVE[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"name\":{\"type\":\"string\",\"description\":\"模型目录中的名称"
	"或 ollama_ref\"},"
	"\"confirm_active\":{\"type\":\"boolean\",\"description\":\"待卸载"
	"模型是当前活动模型时必须置 true（W2 面板之后的第二次显式确认）\"}"
	"},\"required\":[\"name\"]}";

static void def_model_install_set(occ_tool_def *d)
{
	d->name = OCC_T_MODEL_INSTALL;
	d->description =
		"安装本地模型（W2，每次确认）：目录/硬件门（RAM/磁盘）"
		"→ ollama /api/pull 流式下载 → /api/show + 小推理 ping 验证"
		"→ 失败清理并诚实报错 → 经 provider writer 写入 OCC 可解析的"
		"openai_compatible 槽位（0600、原子）。持久化失败即失败。";
	d->parameters = SCHEMA_MODEL_INSTALL;
}

static void def_model_benchmark_set(occ_tool_def *d)
{
	d->name = OCC_T_MODEL_BENCHMARK;
	d->description =
		"本地模型基准（W1，免确认但审计）：3 条固定提示 → "
		"/api/generate 非流式 → p50/p95/tok-s，写 "
		"~/.aikernel/model-bench.json（0600）；单条超时 180s，"
		"rounds 钳制 1-10。";
	d->parameters = SCHEMA_MODEL_BENCHMARK;
}

static void def_model_remove_set(occ_tool_def *d)
{
	d->name = OCC_T_MODEL_REMOVE;
	d->description =
		"卸载本地模型（W2，每次确认）：目录校验 → 活动模型须"
		" confirm_active=true 二次确认 → ollama DELETE（本来不在="
		"幂等成功）→ 注销 OCC 槽位并切回云端兜底。";
	d->parameters = SCHEMA_MODEL_REMOVE;
}

/* B2 §4.3 路 C：netlink_sense schema（OCC_KERNEL_TOOLS=1 注册）。 */
static const char SCHEMA_NETLINK_SENSE[] =
	"{\"type\":\"object\",\"properties\":{"
	"\"cpu\":{\"type\":\"string\",\"description\":\"CPU 编号或 all"
	"（缺省 all；编号 0..nr_cpu_ids-1 由内核校验）\"},"
	"\"count\":{\"type\":\"integer\",\"description\":\"记录数 1-4096"
	"（缺省 32；越界钳制）\",\"minimum\":1,\"maximum\":4096},"
	"\"format\":{\"type\":\"string\",\"enum\":[\"human\",\"raw\"],"
	"\"description\":\"human=文本行；raw=定长记录头+原始数据"
	"（hexdump）\"}"
	"}}";

static void def_netlink_sense_set(occ_tool_def *d)
{
	d->name = OCC_T_NETLINK_SENSE;
	d->description =
		"读取内核 NETLINK_AI 感知流（遥测记录，R 只读）：cpu 选 "
		"CPU 或 all、count 1-4096、format human/raw。注意读即消费"
		"——本次读取会排空内核 ring 中的记录；需 CAP_SYS_ADMIN"
		"（root）；内核未启用/未提供 NETLINK_AI 时诚实报错，绝不"
		"返回空成功。结果 8KB 截断，审计只记 cpu/count/format/"
		"bytes。";
	d->parameters = SCHEMA_NETLINK_SENSE;
}

/* def 复用段（TOOLS_ORCH 与 TOOLS_NET 两个旗控组装体共用） */
static void def_task_set(occ_tool_def *d)
{
	d->name = OCC_T_TASK;
	d->description =
		"主从编排（先按 L0/L1/L2 判级决定是否派发）："
		"spawn 提交 brief 任务书派发子智能体（goal 与"
		"非空 fileset 必填；fileset 为独占声明）；"
		"status 查状态；wait 限时等终局；read_result 读"
		"子报告；return 对结果表态。返回结构化 JSON。";
	d->parameters = SCHEMA_TASK;
}

static void def_recall_set(occ_tool_def *d)
{
	d->name = OCC_T_RECALL;
	d->description =
		"长期记忆检索（SME）：按 query 查 〈记忆〉；"
		"layer=t:<task_id> 查任务层私有；"
		"include_failed=true 含失败/被否决尝试"
		"（默认防污染只查清洁层）。";
	d->parameters = SCHEMA_RECALL;
}

static void def_netcfg_set(occ_tool_def *d)
{
	d->name = OCC_T_NETCFG;
	d->description =
		"静态 IP 配置（结构化，W2 确认门）：write 写 "
		"/etc/systemd/network/70-static-<iface>.network（iface+"
		"address CIDR 必填，gateway/dns 可选——全参校验，覆盖出厂 "
		"DHCP）；remove 删文件回 DHCP；show 列现存配置。生效指引"
		"随结果返回。";
	d->parameters = SCHEMA_NETCFG;
}


/*
 * B2 §4.3：旗控工具清单的单一组装体（/tools 第一段与 LLM 请求定义面
 * 共用）。默认（四旗全关）仍返回 TOOLS 原数组——请求字节零变化。
 * 顺序固定：基础 9 → netcfg → task/recall → model 3 → netlink_sense →
 * read 15（B4 §C.2）。既有测试索引依赖：model 单独开时 9..11；
 * netcfg+orch 时 9=netcfg；全旗时 read 15 占尾部（30 为最后一件）。
 * 缓存键=旗组合（env 切换后重建；默认路径不进缓存）。
 * B4 §C.1：组装前先算 need；超 OCC_TOOL_DYN_MAX fail-closed 回落基础
 * 9 件（只首次 stderr 警告），不静默截断；追加循环内每项再查上限。
 */
static occ_tool_def TOOLS_DYN[OCC_TOOL_DYN_MAX];
static size_t tools_dyn_n;
static int tools_dyn_key = -1;
static int tools_overflow_warned;
/* B5.3 §4.2 S3：子代理最小工具表（OCC_CHILD_MODE=1；缓存键=read/recall
 * 旗组合——开关切换后重建；与 TOOLS_DYN 同款首用构造）。 */
static occ_tool_def TOOLS_CHILD[OCC_TOOL_DYN_MAX];
static size_t tools_child_n;
static int tools_child_key = -1;

#define OCC_TOOLS_BASE_N (sizeof(TOOLS) / sizeof(TOOLS[0]))

static int occ_tools_flag_key(void)
{
	int k = 0;

	if (occ_netcfg_tools_enabled())
		k |= 1;
	if (occ_orch_tools_enabled())
		k |= 2;
	if (occ_model_tools_enabled())
		k |= 4;
	if (occ_kernel_tools_enabled())
		k |= 8;
	/* 16=recall 单列（ORCH 已置时仍置位，但追加公式去重）；
	 * 32=read 15 件。 */
	if (getenv("OCC_RECALL_TOOL") && getenv("OCC_RECALL_TOOL")[0] &&
	    strcmp(getenv("OCC_RECALL_TOOL"), "0") != 0)
		k |= 16;
	if (occ_read_tools_enabled())
		k |= 32;
	return k;
}

/* B4 §C.1：need 公式（含 read 工具真实件数；read 执行面未链接时按 0
 * 计，避免已知面大于定义面）。超限即 fail-closed。 */
static size_t occ_tools_need(int key)
{
	size_t need = OCC_TOOLS_BASE_N;

	if (key & 1)
		need += 1;			/* netcfg */
	if (key & 2)
		need += 2;			/* task+recall */
	else if (key & 16)
		need += 1;			/* recall 单列 */
	if (key & 4)
		need += 3;			/* model 3 */
	if (key & 8)
		need += 1;			/* netlink_sense */
	if ((key & 32) && occ_read_tool_defs) {
		size_t rn = 0;

		(void)occ_read_tool_defs(&rn);
		need += rn;			/* read 15 */
	}
	return need;
}

static int occ_tools_overflow(int key)
{
	return occ_tools_need(key) > OCC_TOOL_DYN_MAX;
}

const occ_tool_def *occ_tool_defs(size_t *n)
{
	int key = occ_tools_flag_key();

	/* B5.3 §4.2 S3：child 模式=最小表（无 bash/task/netcfg/model 系列/
	 * netlink_sense）；键只看 read/recall 两旗，与父侧旗组合解耦。 */
	if (occ_child_mode()) {
		int ck = (occ_read_tools_enabled() ? 2 : 0) |
			 (occ_recall_tool_enabled() ? 4 : 0);

		if (ck != tools_child_key) {
			size_t i, k = 0;

			for (i = 0; i < OCC_TOOLS_BASE_N &&
				    k < OCC_TOOL_DYN_MAX; i++) {
				if (!strcmp(TOOLS[i].name, OCC_T_BASH))
					continue;
				TOOLS_CHILD[k++] = TOOLS[i];
			}
			if ((ck & 4) && k < OCC_TOOL_DYN_MAX)
				def_recall_set(&TOOLS_CHILD[k++]);
			if ((ck & 2) && occ_read_tool_defs) {
				const occ_tool_def *rd;
				size_t rn = 0, j;

				rd = occ_read_tool_defs(&rn);
				for (j = 0; rd && j < rn; j++) {
					if (k >= OCC_TOOL_DYN_MAX)
						break;
					TOOLS_CHILD[k++] = rd[j];
				}
			}
			tools_child_n = k;
			tools_child_key = ck;
		}
		if (n)
			*n = tools_child_n;
		return TOOLS_CHILD;
	}
	if (key == 0) {
		if (n)
			*n = OCC_TOOLS_BASE_N;
		return TOOLS;
	}
	if (occ_tools_overflow(key)) {
		/* fail-closed：动态名不进清单（known=0/risk=W2），基础 9
		 * 件照常可用。只首次警告——每次调用刷 stderr 会污染 TUI。 */
		if (!tools_overflow_warned) {
			tools_overflow_warned = 1;
			fprintf(stderr,
				L_("occ-tools: 工具面超容量（need=%zu > %d），回落基础 %zu 件\n"),
				occ_tools_need(key), (int)OCC_TOOL_DYN_MAX,
				(size_t)OCC_TOOLS_BASE_N);
		}
		tools_dyn_n = OCC_TOOLS_BASE_N;
		tools_dyn_key = -2;		/* 溢出哨兵 */
		if (n)
			*n = tools_dyn_n;
		return TOOLS;
	}
	if (key != tools_dyn_key) {
		size_t i, k = 0;
		int overflow = 0;

		for (i = 0; i < OCC_TOOLS_BASE_N && k < OCC_TOOL_DYN_MAX; i++)
			TOOLS_DYN[k++] = TOOLS[i];
		if (key & 1) {
			if (k < OCC_TOOL_DYN_MAX)
				def_netcfg_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
		}
		if (key & 2) {
			if (k < OCC_TOOL_DYN_MAX)
				def_task_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
			if (k < OCC_TOOL_DYN_MAX)
				def_recall_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
		} else if (key & 16) {
			if (k < OCC_TOOL_DYN_MAX)
				def_recall_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
		}
		if (key & 4) {
			if (k < OCC_TOOL_DYN_MAX)
				def_model_install_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
			if (k < OCC_TOOL_DYN_MAX)
				def_model_benchmark_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
			if (k < OCC_TOOL_DYN_MAX)
				def_model_remove_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
		}
		if (key & 8) {
			if (k < OCC_TOOL_DYN_MAX)
				def_netlink_sense_set(&TOOLS_DYN[k++]);
			else
				overflow = 1;
		}
		if ((key & 32) && occ_read_tool_defs) {
			size_t rn = 0, j;
			const occ_tool_def *rd = occ_read_tool_defs(&rn);

			for (j = 0; rd && j < rn; j++) {
				if (k >= OCC_TOOL_DYN_MAX) {
					overflow = 1;
					break;
				}
				TOOLS_DYN[k++] = rd[j];
			}
		}
		if (overflow) {
			if (!tools_overflow_warned) {
				tools_overflow_warned = 1;
				fprintf(stderr,
					L_("occ-tools: 工具面超容量（need=%zu > %d），回落基础 %zu 件\n"),
					occ_tools_need(key),
					(int)OCC_TOOL_DYN_MAX,
					(size_t)OCC_TOOLS_BASE_N);
			}
			tools_dyn_n = OCC_TOOLS_BASE_N;
			tools_dyn_key = -2;
		} else {
			tools_dyn_n = k;
			tools_dyn_key = key;
		}
	}
	if (n)
		*n = tools_dyn_n;
	return tools_dyn_key == -2 ? TOOLS : TOOLS_DYN;
}

int occ_tool_is_known(const char *name)
{
	size_t i;
	int key = occ_tools_flag_key();

	if (!name)
		return 0;
	/* B5.3 §4.2 S3：child 面=最小表；bash/task/netcfg/model 系列/
	 * netlink_sense 一律未知（fail-closed，防工具表外调用） */
	if (occ_child_mode())
		return occ_child_tool_allowed(name);
	for (i = 0; i < OCC_TOOLS_BASE_N; i++)
		if (!strcmp(TOOLS[i].name, name))
			return 1;
	/* B4 §C.1：容量溢出时动态名一律未知（与 occ_tool_defs 回落一致）。
	 * 溢出与缓存无关——按当前 env 现算，避免 is_known/defs 时序差。 */
	if (occ_tools_overflow(key))
		return 0;
	if (occ_orch_tools_enabled() &&
	    (!strcmp(OCC_T_TASK, name) || !strcmp(OCC_T_RECALL, name)))
		return 1;	/* E3/E6：orch 闸（task+recall） */
	if (occ_recall_tool_enabled() && !strcmp(OCC_T_RECALL, name))
		return 1;	/* B4 §D：recall 单列闸 */
	if (occ_netcfg_tools_enabled() && !strcmp(OCC_T_NETCFG, name))
		return 1;	/* C-P2a：同闸入已知面 */
	if (occ_model_tools_enabled() &&
	    (!strcmp(OCC_T_MODEL_INSTALL, name) ||
	     !strcmp(OCC_T_MODEL_BENCHMARK, name) ||
	     !strcmp(OCC_T_MODEL_REMOVE, name)))
		return 1;	/* B2 路 B：同闸入已知面 */
	if (occ_kernel_tools_enabled() && !strcmp(OCC_T_NETLINK_SENSE, name))
		return 1;	/* B2 路 C：同闸入已知面 */
	if (occ_read_tools_enabled() && occ_read_tool_known &&
	    occ_read_tool_known(name))
		return 1;	/* B4 §A：15 件只读工具（未链接时未知） */
	return 0;
}

/* ---- 通用小件 ---- */

long long occ_monotonic_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

size_t occ_utf8_trunc(const char *src, size_t len, size_t max,
		      char *dst, size_t dstlen)
{
	size_t keep = len <= max ? len : max;

	(void)dstlen;
	if (keep < len) {
		size_t cut = keep;

		while (cut > 0 && ((unsigned char)src[cut] & 0xC0) == 0x80)
			cut--;
		if (cut == 0)
			cut = keep;	/* 防御：整段续字节 */
		keep = cut;
	}
	memcpy(dst, src, keep);
	dst[keep] = '\0';
	return keep;
}

int occ_path_is_under(const char *abs, const char *base)
{
	size_t lb;

	if (!abs || !base || abs[0] != '/' || base[0] != '/')
		return 0;
	lb = strlen(base);
	if (lb > 1 && base[lb - 1] == '/')
		lb--;
	if (!strncmp(abs, base, lb) && abs[lb] == '\0')
		return 1;
	if (lb == 1)
		return 1;			/* base="/" */
	return !strncmp(abs, base, lb) && abs[lb] == '/';
}

/* ~/.occ（会话库/快照区）子树判定——P-45 红线：一律拒绝，任何豁免
 * 不得越过（P-52 刀2 write_guard 的 w2_confirmed 豁免复用同口径）。
 * sec2 1.1：sec1 对 ~/.aikernel 的自含判定按「树名」参数化（一棵树
 * 一份调用，不复制粘贴第二份），~/.occ 用同一套——字面规范化、
 * /root/.occ 不看 HOME、<HOME>/.occ 三路比、末分量悬空链接跟到目标
 * 再判、跟不动按受保护处理、只认 .occ 这一个名字（邻名不受累）。
 * HOME 不缓存：每次 getenv 直读（旧判定把 HOME 缓存了一次——首用
 * 即定、其后改桩无效；sec1 的判定不缓存，两棵树口径要一致）。
 * 只换判定，调用点与拒绝语义零变化。 */
static int occ_abs_under_home_tree(const char *abs, const char *name);

static int occ_abs_under_home_occ(const char *abs)
{
	return occ_abs_under_home_tree(abs, ".occ");
}

/* 字面规范化（sec1）：折掉 //、/./ 与「分量/..」，不跟符号链接。只用于
 * 以 / 开头的绝对路径。调用方已把存在的分量 realpath 过，这里剩下的 ..
 * 只出现在尚不存在的尾部（occ_resolve_path 对中间分量缺失的目标原样
 * 保留 ..）——那一段的 .. 就是字面意义的上一级。超长返回 -1。 */
static int occ_path_lex(const char *abs, char *out, size_t outlen)
{
	size_t n = 0;
	const char *p = abs;

	while (*p) {
		const char *s = p;
		size_t len;

		while (*p && *p != '/')
			p++;
		len = (size_t)(p - s);
		while (*p == '/')
			p++;
		if (!len || (len == 1 && s[0] == '.'))
			continue;
		if (len == 2 && s[0] == '.' && s[1] == '.') {
			while (n > 1 && out[n - 1] != '/')
				n--;
			if (n > 1)
				n--;		/* 连同分量前的 '/' 一起去掉 */
			continue;
		}
		if (n + 1 + len + 1 > outlen)
			return -1;
		out[n++] = '/';
		memcpy(out + n, s, len);
		n += len;
	}
	if (!n)
		out[n++] = '/';
	out[n] = '\0';
	return 0;
}

/* 受保护树子树判定——sec1 立 ~/.aikernel：本人的审计记录、模型密钥、
 * 桌面席位令牌与会话都落在这棵树下，五件宿主写类工具
 * （write/edit/rm/mv/mkdir）不得改动；sec2 1.1 把判定按树名参数化，
 * ~/.occ 同一套（见 occ_abs_under_home_occ）。两棵树同在
 * occ_write_target_ok 首步硬拒，任何档位、确认与放行表都不豁免
 * （write_guard 的 w2_confirmed 豁免同一判定复拒）。
 * 判定口径（p 已字面规范化；name=树名，自带前导点）：
 *   - 先按字面路径比：目标尚不存在时 realpath 必然失败，不能因此放行；
 *     再按规范路径比——符号链接指进树里的，调用方已把存在的分量归一，
 *     按归一后的规范路径照样拒；末分量是悬空链接的，跟到目标再判；
 *   - /root/<name> 不看 HOME（HOME 为空、非绝对或指向别处时照拒）；
 *     其余只认 <HOME>/<name> 这一个名字，~/.occ-old、~/.occ2 一类
 *     邻名不受累；
 *   - HOME 空/非绝对/超长=只判 /root。
 * 不缓存：单测按例改桩 HOME。 */
/* 至多跟这么多跳符号链接；用尽仍是链接（成环或链更深）按受保护处理 */
#define OCC_GUARD_LINK_HOPS	8

/* 就地跟末分量的符号链接。交来的是字面规范化的绝对路径，其中存在的
 * 分量都已由 occ_resolve_path 归一过，所以这里遇到的链接必是没解析开
 * 的——目标尚不存在（悬空）或成环。write 顺着悬空链接会把新文件建到
 * 链接目标处，所以跟到目标再判。读不出目标、放不下、跳数用尽返回 -1。 */
static int occ_follow_links(char *cur, size_t cap)
{
	char tgt[4096], nxt[4096];
	struct stat st;
	size_t dl;
	ssize_t tl;
	int hop;

	for (hop = 0; hop < OCC_GUARD_LINK_HOPS; hop++) {
		const char *slash;

		if (lstat(cur, &st))
			return 0;		/* 到头：不存在（或看不到） */
		if (!S_ISLNK(st.st_mode))
			return 0;
		tl = readlink(cur, tgt, sizeof(tgt) - 1);
		if (tl < 0)
			return -1;
		tgt[tl] = '\0';
		if (tgt[0] == '/') {
			if (occ_path_lex(tgt, nxt, sizeof(nxt)))
				return -1;
		} else {
			/* 相对目标：以链接所在目录为基（cur 以 / 开头） */
			slash = strrchr(cur, '/');
			if (!slash)
				return -1;
			dl = (size_t)(slash - cur) + 1;
			if (dl + (size_t)tl + 1 > sizeof(nxt))
				return -1;
			memcpy(nxt, cur, dl);
			memcpy(nxt + dl, tgt, (size_t)tl + 1);
			if (occ_path_lex(nxt, tgt, sizeof(tgt)))
				return -1;
			memcpy(nxt, tgt, strlen(tgt) + 1);
		}
		if (strlen(nxt) + 1 > cap)
			return -1;
		memcpy(cur, nxt, strlen(nxt) + 1);
	}
	return lstat(cur, &st) == 0 && S_ISLNK(st.st_mode) ? -1 : 0;
}

static int occ_lex_under_home_tree(const char *p, const char *name)
{
	char base[576], canon[4096], roottree[64];
	const char *home = getenv("HOME");
	size_t n, nl;

	nl = strlen(name);
	if (snprintf(roottree, sizeof(roottree), "/root/%s", name) >=
	    (int)sizeof(roottree))
		return 0;
	if (occ_path_is_under(p, roottree))
		return 1;
	if (!home || home[0] != '/' ||
	    strlen(home) + nl + 2 > sizeof(base))
		return 0;
	/* 字面基名 <HOME>/<name>（HOME 的尾随斜杠与 .. 一并折掉） */
	snprintf(base, sizeof(base), "%s/%s", home, name);
	if (occ_path_lex(base, canon, sizeof(canon)))
		return 0;
	if (occ_path_is_under(p, canon))
		return 1;
	/* 规范基名三路：<HOME>/<name> 自身是符号链接时它指向的位置（目标
	 * 还在=realpath；目标已不在=悬空链接，照样跟过去——写进那个位置，
	 * 经链接看就是写进了树里）；realpath(<HOME>)/<name>——家目录路径
	 * 含符号链接分量时，归一后的目标与字面基名对不上。解析不出来就按
	 * 字面结果。 */
	if (realpath(base, canon)) {
		if (occ_path_is_under(p, canon))
			return 1;
	} else {
		if (occ_path_lex(base, canon, sizeof(canon)) ||
		    occ_follow_links(canon, sizeof(canon)))
			return 0;
		if (occ_path_is_under(p, canon))
			return 1;
	}
	if (realpath(home, canon)) {
		n = strlen(canon);
		if (n + 1 + nl + 1 <= sizeof(canon)) {
			canon[n++] = '/';
			memcpy(canon + n, name, nl + 1);
			return occ_path_is_under(p, canon);
		}
	}
	return 0;
}

/* 两棵受保护树对外的两个名字：判定的唯一分岔是树名（occ_abs_under_
 * home_tree 的 name 参数），调用点保持原函数名（审计脚本 F21 的字面
 * 钉子钉着这两处调用）。 */
static int occ_abs_under_home_tree(const char *abs, const char *name)
{
	char cur[4096], before[4096];

	if (!abs || abs[0] != '/')
		return 0;
	if (occ_path_lex(abs, cur, sizeof(cur)))
		return 1;		/* 规范化不了：按受保护处理 */
	if (occ_lex_under_home_tree(cur, name))
		return 1;
	memcpy(before, cur, strlen(cur) + 1);
	if (occ_follow_links(cur, sizeof(cur)))
		return 1;		/* 跟不动：按受保护处理 */
	if (!strcmp(cur, before))
		return 0;
	return occ_lex_under_home_tree(cur, name);
}

static int occ_abs_under_home_aikernel(const char *abs)
{
	return occ_abs_under_home_tree(abs, ".aikernel");
}

int occ_write_target_ok(const char *abs, const char *cwd)
{
	if (!abs || abs[0] != '/')
		return 0;
	if (occ_abs_under_home_occ(abs))
		return 0;			/* 会话库/快照区拒绝 */
	if (occ_abs_under_home_aikernel(abs))
		return 0;			/* sec1：审计/密钥/席位区拒绝 */
	if (occ_path_is_under(abs, "/tmp") ||
	    occ_path_is_under(abs, "/var/ai"))
		return 1;
	/* O-6：$HOME 子树放行（/root 直写/直删——对齐 w2_path_safe 分
	 * 类面已有口径，消「判 W1 却被守卫拒」假阳；HOME 空/非绝对/
	 * 超长跳过（不缓存——getenv 直读，单测可桩 HOME）；~/.occ、
	 * ~/.aikernel 首步恒拒不豁免） */
	{
		const char *h = getenv("HOME");

		if (h && h[0] == '/' && h[1] &&
		    strlen(h) < 512 &&
		    occ_path_is_under(abs, h))
			return 1;
	}
	if (cwd && cwd[0] == '/' && occ_path_is_under(abs, cwd))
		return 1;
	return 0;
}

/* mkdir -p（忽略已存在） */
static int mkdirs(const char *path)
{
	char buf[4096];
	size_t i, n = strlen(path);

	if (!n || n + 1 > sizeof(buf))
		return -1;
	memcpy(buf, path, n + 1);
	for (i = 1; i < n; i++) {
		if (buf[i] == '/') {
			buf[i] = '\0';
			if (mkdir(buf, 0777) && errno != EEXIST)
				return -1;
			buf[i] = '/';
		}
	}
	if (mkdir(buf, 0777) && errno != EEXIST)
		return -1;
	return 0;
}

/* 读整文件（上限 max 字节；*out heap NUL 结尾） */
int occ_private_stream_state_path(const char *path)
{
	return occ_path_is_under(path, "/var/lib/aikernel-streams");
}

/* ---- sec2 1.3：只读拒绝面（名单一份——read/grep/glob 与 file_hash
 *      共用；读面只取凭据与审计类） ---- */

/* 路径是否以 tail 结尾；tail 以 '/' 开头时自带目录边界（不会把
 * "x.aikernel/..." 这类无边界前缀算进来）。 */
static int rd_path_tail(const char *path, const char *tail)
{
	size_t pl = strlen(path), tl = strlen(tail);

	return pl >= tl && !strcmp(path + pl - tl, tail);
}

/* ssh_host_*_key 显式规则。通用 "_key" 规则已覆盖，这里显式保留，
 * 让拒绝面在审计/测试里一眼可见。 */
static int rd_ssh_host_key(const char *base)
{
	size_t bl = strlen(base);

	return bl > 13 && !strncmp(base, "ssh_host_", 9) &&
	       !strcmp(base + bl - 4, "_key");
}

/* 凭据与审计类名单（一份；原 read_tools.c 的 rd_path_denied 主体上收
 * 至此，sec2 1.3：read/grep/glob 与 file_hash 共用，不另抄一份）。
 * 名单：/etc 口令、/etc/aikernel 门面、系统级 API 令牌与 TLS 私钥、
 * /var/log/aikernel 正式审计账本（含轮转族）、~/.aikernel 点名（模型
 * 配置、审计账本、桌面席位、桥接凭据、防御项）、任意目录下的私钥基名、
 * ~/.occ 会话树（HOME 口径——写前快照在 ~/.occ/snapshots 里可能有
 * 含密内容的副本）。read/grep/glob 的读面用这一份——工单口径「范围
 * 只有读面，且只对凭据与审计类生效」。 */
static int rd_cred_denied(const char *logical)
{
	const char *base;
	const char *home;
	size_t bl;

	if (!logical || !logical[0])
		return 1;
	if (!strcmp(logical, "/etc/shadow") ||
	    !strcmp(logical, "/etc/gshadow"))
		return 1;
	if (!strcmp(logical, "/etc/aikernel/console-gate") ||
	    !strcmp(logical, "/etc/aikernel/aistreamd.conf") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last.vga") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last.serial"))
		return 1;
	/*
	 * 任意用户 home 下的 AI/SSH 凭据与审计/席位/桥接类点名文件：按
	 * 「目录组件 + 固定文件名」匹配，不依赖 HOME 环境（root 与普通
	 * 用户一致）。只列点名文件，不扩大到整个 ~/.aikernel 或 ~/.ssh
	 * （lang.conf、sessions/ 一类普通偏好与数据不在其列）；也刻意
	 * 不做 .bak/.old/~ 后缀扩张——最小集合优先，扩张会误伤
	 * model.toml.example 一类模板。明文备份副本是否另立规则留给审查
	 * 定夺。sec2 1.3：追加审计账本 audit.log、桌面席位令牌
	 * desktop/token 与 desktop/url、虚拟机桥凭据 vm138.conf。
	 */
	if (rd_path_tail(logical, "/.aikernel/model.toml") ||
	    rd_path_tail(logical, "/.aikernel/provider.toml") ||
	    rd_path_tail(logical, "/.aikernel/console-gate") ||
	    rd_path_tail(logical, "/.aikernel/aistreamd.conf") ||
	    rd_path_tail(logical, "/.aikernel/audit.log") ||
	    rd_path_tail(logical, "/.aikernel/desktop/token") ||
	    rd_path_tail(logical, "/.aikernel/desktop/url") ||
	    rd_path_tail(logical, "/.aikernel/vm138.conf") ||
	    rd_path_tail(logical, "/.ssh/authorized_keys"))
		return 1;
	/* 系统级凭据与审计账本（sec2 补充，验收复核）：API 令牌（工厂
	 * aik-token --file 轮换写 600，API 服务与 web-demo 读）、TLS 网关
	 * 私钥（README 与 aik-cert-gen 的封闭清单里唯一的私钥件；crt 两件
	 * 是公开证书不拦）、正式审计账本 /var/log/aikernel/audit.log
	 * （aik-auditd 以 root 独写）及其 audit.log.<n> 轮转族——树内无
	 * 轮转配置，后缀族按防御保留。 */
	if (!strcmp(logical, "/etc/aikernel/api-token") ||
	    rd_path_tail(logical, "/etc/aikernel/tls/server.key"))
		return 1;
	{
		const char *led = "/var/log/aikernel/audit.log";
		size_t ll = strlen(led);

		if (!strncmp(logical, led, ll) &&
		    (logical[ll] == '\0' || logical[ll] == '.'))
			return 1;
	}
	base = strrchr(logical, '/');
	base = base ? base + 1 : logical;
	bl = strlen(base);
	if (!strcmp(base, "id_rsa") || !strcmp(base, "id_ed25519") ||
	    (bl > 5 && !strcmp(base + bl - 5, "_key")) ||
	    rd_ssh_host_key(base))
		return 1;
	home = getenv("HOME");
	if (home && home[0]) {
		char occp[4200];
		size_t ol;

		snprintf(occp, sizeof(occp), "%s/.occ", home);
		ol = strlen(occp);
		if (!strncmp(logical, occp, ol) &&
		    (logical[ol] == '\0' || logical[ol] == '/'))
			return 1;
	}
	return 0;
}

/* file_hash 的完整口径（read_tools.c 调用；对逻辑路径，realpath 前后
 * 各判一次——调用方口径不变）：在凭据与审计类名单之外，再加流状态
 * 目录与 /proc、/sys、/dev——这三类不是凭据，读面（read/grep/glob）
 * 不拦（工单范围只有凭据与审计类；既有 /proc 读与流状态目录的读测
 * 试钉着这两处行为）。 */
int occ_read_path_denied(const char *logical)
{
	if (!logical || !logical[0] || occ_private_stream_state_path(logical))
		return 1;
	if ((!strncmp(logical, "/proc", 5) &&
	     (logical[5] == '\0' || logical[5] == '/')) ||
	    (!strncmp(logical, "/sys", 4) &&
	     (logical[4] == '\0' || logical[4] == '/')) ||
	    (!strncmp(logical, "/dev", 4) &&
	     (logical[4] == '\0' || logical[4] == '/')))
		return 1;
	return rd_cred_denied(logical);
}

/* 只读拒绝面的判定（sec2 1.3 立，原为三件默认只读工具 internal；此后
 * 升格为共用入口）：名单取凭据与审计类一份（rd_cred_denied），树面
 * 另加 ~/.occ 的强判定（occ_abs_under_home_occ——1.1 同款：/root/.occ
 * 不看 HOME、链接跟到目标）。按规范路径多路判：先原样，再字面规范化
 * （折 ..——resolve 对尚不存在的尾部保留字面 ..），再 realpath（父目
 * 录软链绕行），末分量悬空链接跟到目标再判；跟不动=看不清，按拒处
 * 理（失败的方向是安全的）。间接读面（task read_result 的结果文件、
 * review 的结果文件与 md5/contains 证据、编排器的 stdout 尾窗——路
 * 径来自注册表/事件流/子智能体报告，不经模型直接参数）在打开文件前
 * 共用本判定，不另抄名单。 */
int occ_read_denied(const char *abs)
{
	char lex[4096], real[4096], cur[4096];

	if (!abs || abs[0] != '/')
		return 0;
	if (rd_cred_denied(abs))
		return 1;
	if (occ_path_lex(abs, lex, sizeof(lex)))
		return 1;		/* 放不下/不规范：按拒处理 */
	if (occ_abs_under_home_occ(lex))
		return 1;
	if (strcmp(lex, abs) && rd_cred_denied(lex))
		return 1;
	if (realpath(abs, real)) {
		if (rd_cred_denied(real))
			return 1;
		if (strcmp(real, lex) && occ_abs_under_home_occ(real))
			return 1;
	}
	/* 末分量悬空链接：跟到目标再判；跟不动按拒处理 */
	memcpy(cur, lex, strlen(lex) + 1);
	if (occ_follow_links(cur, sizeof(cur)))
		return 1;
	if (strcmp(cur, lex) &&
	    (rd_cred_denied(cur) || occ_abs_under_home_occ(cur)))
		return 1;
	return 0;
}

/* 打开后的复核（检查与使用之间的时间窗）：读面的判定在门前做，都是
 * 对路径字串判；判完到 open() 之间，路径上的某个分量可以被换成符号
 * 链接。所以打开之后、读第一个字节之前，按 /proc/self/fd/<fd> 取内
 * 核给的真实路径再判一次名单。解析不出来（无 procfs/权限）按拒——
 * 看不清=不读，失败的方向安全；readlink 结果带「 (deleted)」尾注的
 * 先剥掉再判（fd 还读得出内容，真实路径按剥掉后的算）。1=命中（调
 * 用方须关掉拒），0=未命中。 */
int occ_read_fd_denied(int fd)
{
	char fd_path[64], opened[4096], cut[4096];
	ssize_t n;
	size_t l;

	if (fd < 0)
		return 1;
	snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", fd);
	n = readlink(fd_path, opened, sizeof(opened) - 1);
	if (n < 0 || (size_t)n >= sizeof(opened))
		return 1;
	opened[n] = '\0';
	snprintf(cut, sizeof(cut), "%s", opened);
	l = strlen(cut);
	if (l > 10 && !strcmp(cut + l - 10, " (deleted)"))
		cut[l - 10] = '\0';
	return occ_read_denied(cut);
}

/* 相对/绝对路径的间接读面收口（occ_tools.h 声明；review 的结果文件与
 * md5/contains 证据、编排器的 stdout 尾窗共用这一个入口——归一与判名
 * 单两步此前三处三写，收成一份）。空串、归一后放不下、解析不出来=
 * 「读不到」（返回 1，不落审计——不是命中名单）；命中=一行 DENY/
 * protected 审计（tool=调用方名字，args 摘要 "-"，与 w2 口径一致）
 * 并返回 1。返回 0 时 buf 已是归一后的绝对路径，调用方用它打开。
 * *hit（可 NULL）区分两种「不读」：1=命中名单（审计已落）、0=读不到
 * （空串/解析不出来/归一后放不下）——调用方的拒绝明细要分开说：
 * 放不下就是放不下，不冒充命中。 */
int occ_read_rel_denied(const char *tool, char *buf, size_t cap, int *hit)
{
	char abs[OCC_RESOLVE_PATH_MAX];

	if (hit)
		*hit = 0;
	if (!buf || !buf[0])
		return 1;
	if (occ_resolve_path(".", buf, abs, sizeof(abs)))
		return 1;
	if (occ_read_denied(abs)) {
		occ_audit_deny_protected(tool, NULL);
		if (hit)
			*hit = 1;
		return 1;
	}
	if (strlen(abs) + 1 > cap)
		return 1;		/* 归一后放不下：不读，绝不截断 */
	memcpy(buf, abs, strlen(abs) + 1);
	return 0;
}

/* 时间窗测试钩子（读点接多处：本文件 read_whole——read/grep/edit/
 * netcfg 展示/写前快照共用——与 tool_edit 的写回、read_file_head——
 * task read_result；read_tools.c 的 rd_hash_file——file_hash；review.c
 * 的 read_file_cap 与 occ_review_md5_file；orch.c 的 read_stdout_tail）。
 * 生产实现为空（本文件这个弱定义；出货二进制里没有任何按环境换路径
 * 的行为），单测以强定义覆盖：在「门前的判定之后、open() 之前」把路
 * 径上的一级目录换成指向受保护树的符号链接，确定性复现检查与使用之
 * 间的时间窗（不靠 sleep 碰运气）。钩子只做调用方本就能做的
 * rename+symlink，不提权、不绕过任何判定——打开后的 /proc/self/fd
 * 复核照常把关。 */
__attribute__((weak)) void occ_test_dir_swap_hook(const char *path)
{
	(void)path;			/* 生产：空实现（见 occ_tools.h） */
}



static int read_whole(const char *path, size_t max, char **out, size_t *len,
		      const char *audit_tool)
{
	FILE *f;
	char *buf;
	char fd_path[64], opened[4096];
	ssize_t n;
	long sz;

	if (occ_private_stream_state_path(path)) {
		errno = EACCES;
		return -1;
	}
	/* 时间窗测试钩子（生产 no-op）：门前的判定到这里 open 之间换目录
	 * 分量的确定性复现（见函数注释）。 */
	occ_test_dir_swap_hook(path);
	f = fopen(path, "rb");
	if (!f)
		return -1;
	/* read/grep/edit share this path. Check the opened file as well as the
	 * caller's path, so a renamed directory or alias cannot expose state. */
	snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", fileno(f));
	n = readlink(fd_path, opened, sizeof(opened) - 1);
	if (n >= 0) {
		opened[n] = '\0';
		if (occ_private_stream_state_path(opened)) {
			fclose(f);
			errno = EACCES;
			return -1;
		}
	}
	/* 打开后的复核（时间窗兜底）：真实路径命中读面名单即关掉拒——
	 * 一行 DENY/protected 审计（audit_tool=调用方工具名；参数摘要走
	 * "-"，与 w2 口径一致）；拒绝文案交给调用方的失败路（门前判定
	 * 已有人话，这里不再重复）。audit_tool=NULL 的调用方不接复核
	 * （不接复核的调用方各自另有域判定）。命中一律 errno=EPERM——
	 * 与 fopen 本身的权限错（EACCES）分开，调用方靠它区分「命中拒」
	 * 与「普通读失败」（快照的命中拒=连写也不做）。 */
	if (audit_tool && occ_read_fd_denied(fileno(f))) {
		fclose(f);
		errno = EPERM;
		occ_audit_deny_protected(audit_tool ? audit_tool : "read",
					 NULL);
		return -1;
	}
	if (fseek(f, 0, SEEK_END)) {
		fclose(f);
		return -1;
	}
	sz = ftell(f);
	if (sz < 0 || (unsigned long)sz > max) {
		fclose(f);
		errno = EFBIG;
		return -1;
	}
	rewind(f);
	if (sz == 0) {
		/* LT-BUG-003：procfs/sysfs 虚拟文件 stat 尺寸为 0——
		 * fseek/ftell 快路读出空内容假象（实测 /proc/1/comm 报
		 * 「空文件」）；流式读至 EOF。read/edit/grep/bash 出读
		 * 共用本函数，一处修全家。 */
		size_t cap = 8192, n = 0, r;

		buf = malloc(cap + 1);
		if (!buf) {
			fclose(f);
			errno = ENOMEM;
			return -1;
		}
		while (n < max && (r = fread(buf + n, 1, cap - n, f)) > 0) {
			n += r;
			if (n == cap && cap < max) {
				char *nb;
				size_t nc = cap * 2;

				if (nc > max)
					nc = max;
				nb = realloc(buf, nc + 1);
				if (!nb) {
					free(buf);
					fclose(f);
					errno = ENOMEM;
					return -1;
				}
				buf = nb;
				cap = nc;
			}
		}
		buf[n] = '\0';
		fclose(f);
		*out = buf;
		*len = n;
		return 0;
	}
	buf = malloc((size_t)sz + 1);
	if (!buf) {
		fclose(f);
		errno = ENOMEM;
		return -1;
	}
	if (sz > 0 && fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
		free(buf);
		fclose(f);
		return -1;
	}
	fclose(f);
	buf[sz] = '\0';
	*out = buf;
	*len = (size_t)sz;
	return 0;
}

static int is_binary(const char *buf, size_t len)
{
	return memchr(buf, '\0', len) != NULL;
}

/* 朴素字节子串搜索（不依赖 GNU memmem） */
static const char *byte_search(const char *hay, size_t hlen,
			       const char *needle, size_t nlen)
{
	if (nlen == 0)
		return hay;
	if (hlen < nlen)
		return NULL;
	for (size_t i = 0; i + nlen <= hlen; i++)
		if (hay[i] == needle[0] && !memcmp(hay + i, needle, nlen))
			return hay + i;
	return NULL;
}

static size_t count_occurrences(const char *hay, size_t hlen,
				const char *needle, size_t nlen)
{
	size_t n = 0;
	size_t off = 0;

	if (!nlen)
		return 0;
	while (off < hlen) {
		const char *hit = byte_search(hay + off, hlen - off,
					      needle, nlen);

		if (!hit)
			break;
		n++;
		off = (size_t)(hit - hay) + nlen;
	}
	return n;
}

/* ---- 参数视图（args JSON → 便捷取值；解析失败按缺失处理） ---- */

typedef struct {
	aik_json *root;			/* NULL=无/坏参数 */
	int bad;			/* E3：原文非空但解析失败（坏 JSON） */
} occ_args;

static void args_init(occ_args *a, const char *args_json)
{
	char err[128];

	a->root = NULL;
	a->bad = 0;
	if (!args_json || !args_json[0] || !strcmp(args_json, "{}"))
		return;
	a->root = aik_json_parse(args_json, strlen(args_json),
				 err, sizeof(err));
	if (!a->root)
		a->bad = 1;
}

static void args_free(occ_args *a)
{
	if (a->root)
		aik_json_free(a->root);
	a->root = NULL;
}

static const char *args_str(const occ_args *a, const char *key)
{
	if (!a->root)
		return NULL;
	return aik_json_str(aik_json_get(a->root, key));
}

static long long args_int(const occ_args *a, const char *key, long long dflt)
{
	const aik_json *v;

	if (!a->root)
		return dflt;
	v = aik_json_get(a->root, key);
	if (!v)
		return dflt;
	if (aik_json_typeof(v) == AIK_JSON_STR)
		return atoll(aik_json_str(v));
	return aik_json_int(v);
}

static int args_bool(const occ_args *a, const char *key)
{
	const aik_json *v;

	if (!a->root)
		return 0;
	v = aik_json_get(a->root, key);
	if (!v)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_STR)
		return strcasecmp(aik_json_str(v), "true") == 0;
	return aik_json_bool(v);
}

/* 工作目录（优先 ctx，缺省 getcwd；失败 NULL） */
static const char *ctx_cwd(const occ_tool_ctx *ctx, char *buf, size_t buflen)
{
	if (ctx->workdir && ctx->workdir[0]) {
		snprintf(buf, buflen, "%s", ctx->workdir);
		return buf;
	}
	return getcwd(buf, buflen);
}

/* 路径参数 → 绝对路径（相对按工作目录；存在则 realpath 归一，
 * 不存在则父目录归一 + 基名拼接——write 新文件路径）。
 * b2：主体抽出为 occ_resolve_path（revert.c undo 以 session.workdir
 * 同口径解析历史 toolcall 的 file_path）。
 * realpath 的输出长度由实现按 PATH_MAX 写、不看调用方的 outlen——
 * 成功分支先落在本函数的 PATH_MAX 缓冲里，再按 outlen 有界拷回；
 * 放不下=失败（绝不截断着用：截断路径可能指到另一个真实存在的
 * 文件，判与读都会落到错的对象上）。调用方给 out 的缓冲统一用
 * OCC_RESOLVE_PATH_MAX（occ_tools.h）。 */
int occ_resolve_path(const char *workdir, const char *raw,
		     char *out, size_t outlen)
{
	char trial[4200];
	char full[4200];	/* realpath 按 PATH_MAX 写；4200 容得住 */

	if (!raw || !raw[0])
		return -1;
	if (raw[0] == '/') {
		snprintf(trial, sizeof(trial), "%s", raw);
	} else {
		if (!workdir || !workdir[0])
			return -1;
		snprintf(trial, sizeof(trial), "%s/%s", workdir, raw);
	}
	if (realpath(trial, full)) {
		size_t fl = strlen(full);

		if (fl + 1 > outlen)
			return -1;	/* 放不下：诚实失败，不截断 */
		memcpy(out, full, fl + 1);
		return 0;
	}
	{
		/*
		 * 目标不存在（write 新文件等）：向上找最近的现存祖先
		 * （父目录可多级缺失——write 负责递归建），归一后拼回
		 * 缺失后缀。
		 */
		char parent[4200];
		char rp[4200];
		size_t plen, rlen, slen;
		int up;

		snprintf(parent, sizeof(parent), "%s", trial);
		for (up = 0; up < 64; up++) {
			char *slash = strrchr(parent, '/');

			if (!slash || slash == parent)
				return -1;
			*slash = '\0';
			if (realpath(parent, rp))
				break;
		}
		if (up >= 64)
			return -1;
		plen = strlen(parent);
		rlen = strlen(rp);
		slen = strlen(trial) - plen;	/* 含前导 '/' 的后缀 */
		if (rlen + slen + 1 > outlen)
			return -1;
		memcpy(out, rp, rlen);
		memcpy(out + rlen, trial + plen, slen + 1);
	}
	return 0;
}

static int resolve_arg_path(const occ_tool_ctx *ctx, const char *raw,
			    char *out, size_t outlen)
{
	char cwd[4096];

	if (raw && raw[0] != '/')
		return occ_resolve_path(ctx_cwd(ctx, cwd, sizeof(cwd)), raw,
					out, outlen);
	return occ_resolve_path(NULL, raw, out, outlen);
}

/* ---- read ---- */

static int tool_read(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *path = args_str(a, "path");
	char abs[4096];
	char *data = NULL;
	size_t len = 0;
	long long offset = args_int(a, "offset", 1);
	long long limit = args_int(a, "limit", 500);
	size_t lineno = 0, shown = 0;

	if (!path) {
		occ_ob_puts(o, L_("ERROR: read 缺少参数 path"));
		return -1;
	}
	if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
		occ_ob_printf(o, L_("ERROR: read 路径无法解析：%s"), path);
		return -1;
	}
	if (read_whole(abs, 4 * 1024 * 1024, &data, &len, OCC_T_READ)) {
		if (errno == EFBIG) {
			occ_ob_printf(o, L_("ERROR: read %s 过大（上限 4MB）"), abs);
		} else {
			occ_ob_printf(o, L_("ERROR: read %s 失败：%s"), abs, strerror(errno));
		}
		return -1;
	}
	if (is_binary(data, len)) {
		free(data);
		occ_ob_printf(o, L_("ERROR: read %s 拒绝读取二进制文件（%zu 字节，含 NUL）"), abs, len);
		return -1;
	}
	if (offset < 1)
		offset = 1;
	if (limit < 1)
		limit = 1;
	{
		char *p = data;
		char *end = data + len;

		while (p < end) {
			char *nl = memchr(p, '\n', (size_t)(end - p));
			size_t ll = nl ? (size_t)(nl - p) :
					 (size_t)(end - p);

			lineno++;
			if ((long long)lineno >= offset &&
			    (long long)shown < limit) {
				occ_ob_printf(o, "%6zu\t", lineno);
				occ_ob_put(o, p, ll);
				occ_ob_puts(o, "\n");
				shown++;
			}
			p = nl ? nl + 1 : end;
			if ((long long)shown >= limit)
				break;
		}
	}
	free(data);
	if (!shown && lineno)
		occ_ob_printf(o, L_("（%s 共 %zu 行，offset=%lld 超出范围）"), abs, lineno, offset);
	else if (!shown)
		occ_ob_printf(o, L_("（%s 为空文件）"), abs);
	else
		occ_ob_printf(o, L_("（%s 第 %lld-%zu 行，共 %zu 行）"), abs, offset, offset + shown - 1, lineno);
	return 0;
}

/* ---- write ---- */

/* P-31：子任务 fileset 写面强制（orch spawn 注 env；主会话/非子任务
 * 无此 env=零扰动）。命中=目标恰为声明项或在其子树内；零分配（不因
 * 守卫 oom 饿死/误放任务）。bash 命令写面不在此列（沙箱 workdir 域
 * 约束），边界已在 ORCH 设计与台账登记。 */
static int task_fileset_ok(const char *abs)
{
	const char *fs = getenv("OCC_TASK_FILESET");
	const char *p;

	if (!fs || !*fs || !abs || abs[0] != '/')
		return 1;
	p = fs;
	while (*p) {
		const char *nl = strchr(p, '\n');
		size_t n = nl ? (size_t)(nl - p) : strlen(p);

		if (n && !strncmp(abs, p, n) &&
		    (abs[n] == '/' || abs[n] == '\0'))
			return 1;
		if (!nl)
			break;
		p = nl + 1;
	}
	return 0;
}

/* 守卫与门前判定共用的拒绝文案（sec2 1.2：门前的受保护判定回同一句
 * 话，不另立说法）。~/.aikernel 把理由说清（不说文件内容）；路径单独
 * 放，免得中文被 512 字节的格式缓冲从中间切断。其余（~/.occ、普通越
 * 界）回越界句——与 sec1 之前守卫的用字逐字相同。 */
static void write_target_refusal(occ_obuf *o, const char *abs)
{
	if (occ_abs_under_home_aikernel(abs)) {
		occ_ob_puts(o, L_("ERROR: DENIED: 目标在受保护目录 ~/.aikernel 内——那里放着审计记录、模型密钥、桌面席位令牌和您的会话，AI 的写类工具不得改动，任何档位与确认都不放行（模型与语言设置请走 /models、/config、/lang 或桌面设置页）："));
		occ_ob_puts(o, abs);
		return;
	}
	occ_ob_printf(o, L_("ERROR: 目标 %s 越界：允许域=工作目录子树 ∪ /tmp ∪ /var/ai ∪ $HOME 子树（W1 惯例；~/.occ 一律拒绝）"), abs);
}

/* 两棵受保护树（~/.aikernel、~/.occ）的强判定——沙箱 bash 的显式
 * workdir 门前与执行面共用（occ_tools.h 声明）。判定本体就是 sec1/
 * sec2 按树名参数化的那一份（字面、字面规范化、/root/<树> 不看 HOME、
 * 链接跟到目标、跟不动按拒），不另抄。 */
int occ_abs_under_home_protected(const char *abs)
{
	return occ_abs_under_home_occ(abs) ||
	       occ_abs_under_home_aikernel(abs);
}

/* 受保护目标的拒绝文案——bash 显式 workdir 的执行面拒绝与五件写工具
 * 门前同一句（occ_tools_priv.h 声明；write_target_refusal 薄包装，
 * 不另立说法）。 */
void occ_write_target_refusal(occ_obuf *o, const char *abs)
{
	write_target_refusal(o, abs);
}

static int write_guard(const occ_tool_ctx *ctx, const char *abs, occ_obuf *o)
{
	char cwd[4096];
	const char *cwdp = ctx_cwd(ctx, cwd, sizeof(cwd));

	if (!task_fileset_ok(abs)) {
		occ_ob_printf(o, L_("ERROR: 子任务 fileset 未声明 %s——独占声明外不可写（P-31 写面强制）"), abs);
		return -1;
	}
	if (occ_write_target_ok(abs, cwdp ? cwdp : ""))
		return 0;
	/* J-7=A（P-52 刀2·病②「双门」）：本次调用已经 W2 门确认/放行
	 * （w2_confirmed——occ_tool_exec 门后置位，含 --allow-w2 显式
	 * 开门）且特权档——越界写放行；~/.occ 红线不豁免（occ_write_
	 * target_ok 首步已拒，此处复判同口径兜底）。受限档仍走下方
	 * 原样硬拒——W2 门与写域校验自此单门贯通，不再「确认了还拒」。
	 * sec1：~/.aikernel 同一步复拒——守卫一拒，rm/mv/mkdir 的分类就
	 * 变成 W2，过门后 w2_confirmed=1 会走到这里；不在同一个条件里
	 * 复拒，特权档确认一次、完全访问档或 --allow-w2 之后就能把整棵
	 * ~/.aikernel 搬走。 */
	if (ctx->w2_confirmed && ctx->w2 &&
	    ctx->w2->tier == OCC_W2_TIER_PRIVILEGED &&
	    !occ_abs_under_home_occ(abs) &&
	    !occ_abs_under_home_aikernel(abs))
		return 0;
	/* sec2 1.2：拒绝文案抽到 write_target_refusal（门前判定回同一句
	 * 话）；本函数仍是执行面守卫——保留作兜底（检查与使用之间的时
	 * 间窗、不经 occ_tool_exec 的调用方），上面的 w2_confirmed 豁免
	 * 照旧不豁免两棵受保护树。 */
	write_target_refusal(o, abs);
	return -1;
}

/* 写回落盘（三处共用；实现与收口语义见函数体前的长注释） */
static int writeback_write(occ_obuf *o, const char *tool, const char *abs,
			   const char *content, size_t clen);

static int tool_write(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *path = args_str(a, "path");
	const char *content = args_str(a, "content");
	char abs[4096];
	char snapbuf[512];
	size_t clen;

	if (!path || !content) {
		occ_ob_puts(o, L_("ERROR: write 缺少参数 path/content"));
		return -1;
	}
	if (strlen(content) > 512 * 1024) {
		occ_ob_puts(o, L_("ERROR: write content 过大（上限 512KB）"));
		return -1;
	}
	if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
		occ_ob_printf(o, L_("ERROR: write 路径无法解析：%s"), path);
		return -1;
	}
	if (write_guard(ctx, abs, o))
		return -1;
	/* 快照 stage（原文件不存在 → ABSENT 墓碑；/undo 地基，b2 接）。
	 * 快照读原文件也过打开后的复核（时间窗兜底）：命中=-2，快照不取
	 * ——快照是为了可撤回，取不到就不能写，这次写整体拒绝。 */
	if (occ_snapshot_stage(ctx->db, ctx->snaproot, ctx->session_id,
			       ctx->msg_id, abs, snapbuf, sizeof(snapbuf),
			       OCC_T_WRITE) == -2) {
		occ_ob_printf(o, L_("ERROR: %s 写前快照被拒（原文件命中只读拒绝面，快照取不到就不写）：%s"),
			      OCC_T_WRITE, abs);
		return -1;
	}
	/* 父目录递归建 */
	{
		char *slash = strrchr(abs, '/');
		char parent[4096];

		if (slash && slash != abs) {
			size_t pl = (size_t)(slash - abs);

			memcpy(parent, abs, pl);
			parent[pl] = '\0';
			if (mkdirs(parent)) {
				occ_ob_printf(o, L_("ERROR: write 建父目录 %s 失败：%s"), parent, strerror(errno));
				return -1;
			}
		}
	}
	clen = strlen(content);
	if (writeback_write(o, OCC_T_WRITE, abs, content, clen))
		return -1;
	occ_ob_printf(o, L_("已写入 %s（%zu 字节）"), abs, clen);
	return 0;
}

/* 写回落盘（write / edit / config_write_network 三处共用）。门前守卫判
 * 的是归一路径字串，判完到写回打开之间，路径上的一级目录可以被换成指
 * 向受保护树的链接——旧写法 fopen "wb" 的 O_TRUNC 会顺着链接把受保护
 * 件截断改写。三步收口：
 *   1) 先不带 O_TRUNC 打开目标，按 /proc/self/fd 的真实路径复核一次名
 *      单——命中即关掉：一个字节都不写、原文件（含被换进去的受保护
 *      件）零触碰，一行 DENY/protected 审计；
 *   2) 内容先写进同目录的临时文件（O_EXCL 独占建名），临时文件的描述
 *      符同样过一次打开后复核——同目录本身也可被换链，临时件得在被
 *      挪进受保护树时就拒绝，不能等落盘；落满并 fsync、把属主与权限
 *      对齐既有目标之后，才 rename 到目标。rename 原子换名：目标从此
 *      只有「原内容」或「完整新内容」两种状态——写中途任何失败都不
 *      再留半截或空的目标（此前 ftruncate 之后写失败会把文件停在半截，
 *      只能靠写前快照手工撤回）。
 *   3) 落盘路上任何一步失败（建临时件、复核、写、fsync、对齐属主、
 *      rename）：清掉临时件、目标保持原内容原属主原权限，回话如实说
 *      失败。属主对不齐（他人所有的共享件 fchown 需特权）也按失败收
 *      场——不偷偷换一个属主不同的文件。同目录不可写（建不出临时件
 *      的常见原因）同样如实失败，不回退旧的直接截断写法——回退会把
 *      「不留半截」的保证在恰好最需要它的场景撤掉。
 *   4) 目标不是普通文件（fstat 的 S_ISREG 不过）：按失败收场，临时件
 *      不建、目标零触碰、回话说清「不是普通文件，没有写入」——rename
 *      换上去的一定是普通文件，不能把 FIFO 一类节点悄悄换成普通文件。
 *      套接字与目录的 open 在此之前本就失败；设备节点非特权建不出，
 *      形态与 FIFO 同路，按类型一刀切。
 * 目标最终分量是符号链接：把落点解析到链接指向的名字（相对链接相对
 * 链接所在目录解析，最多跟 8 层，再往深按打开失败收场），保持旧写法
 * 的语义——链接保留在原地、内容落到链接指向的名字、不留 0 字节残
 * 留。门前归一对已存在的路径 realpath 全解析（已存在的链接因此不受
 * 这段影响），只有悬空链接走到这里；目录分量不在此解析（门前已归
 * 一），最终打开的描述符照旧过按 fd 的复核把关。
 * fsync 是本函数补的（旧写法只 fclose；rename 之后若数据未落盘，断电
 * 会出现空的新文件——比旧写法更糟的形态），失败按写失败收场。
 * 与 rename 语义一起被接受的（如实写明，不改行为）：目标有多硬链接
 * 时，rename 换的是目标名字上的 inode——其它名字仍指旧 inode、内容
 * 保持写前状态（与 sed -i 一类编辑器的换文件写法同形；OCC 自己没有
 * 按别名再读回或校验的路径）；外部进程在写前打开的句柄此后读到的是
 * 旧 inode 的旧内容（rename 换名的标准行为；OCC 写回成功即返回，没
 * 有持旧句柄再读的路径）。
 * 返回 0=已落盘（成功文案归调用方）；-1=失败（回话已写出）。
 * 时间窗测试钩子照 read_whole 同款放在目标 open 之前。 */
static int writeback_write(occ_obuf *o, const char *tool, const char *abs,
			   const char *content, size_t clen)
{
	char tmp[4640];
	char dst[8192];		/* 落点：目标最终分量解析符号链接后的路径 */
	struct stat st;
	FILE *tf;
	int wfd, tfd = -1, saved;
	unsigned n;
	static unsigned seq;

	occ_test_dir_swap_hook(abs);
	/* 最终分量若是符号链接，解析出它指向的名字当落点：相对链接相对
	 * 链接所在目录解析，链式跟随最多 8 层。读不出目标或拼不下落点
	 * 时停在当前路径——交给随后的 open 按它的失败路收场，不静默换
	 * 名。 */
	memcpy(dst, abs, strlen(abs) + 1);
	{
		char cur[8192];
		struct stat lst;
		int hop;

		memcpy(cur, abs, strlen(abs) + 1);
		for (hop = 0; hop < 8; hop++) {
			char tgt[4096];
			const char *slash;
			size_t dl;
			ssize_t rl;

			if (lstat(cur, &lst) || !S_ISLNK(lst.st_mode))
				break;
			rl = readlink(cur, tgt, sizeof(tgt) - 1);
			if (rl <= 0 || (size_t)rl >= sizeof(tgt) - 1)
				break;
			tgt[rl] = '\0';
			slash = strrchr(cur, '/');
			if (tgt[0] == '/') {
				if (strlen(tgt) + 1 > sizeof(dst))
					break;	/* 拼不下：按字面继续 */
				memcpy(dst, tgt, strlen(tgt) + 1);
			} else if (slash) {
				dl = (size_t)(slash - cur);
				if (dl + 1 + strlen(tgt) + 1 > sizeof(dst))
					break;
				memcpy(dst, cur, dl);
				dst[dl] = '/';
				memcpy(dst + dl + 1, tgt, strlen(tgt) + 1);
			} else {
				if (strlen(tgt) + 1 > sizeof(dst))
					break;
				memcpy(dst, tgt, strlen(tgt) + 1);
			}
			memcpy(cur, dst, strlen(dst) + 1);
		}
	}
	wfd = open(dst, O_WRONLY | O_CREAT, 0666);
	if (wfd < 0) {
		occ_ob_printf(o, L_("ERROR: %s 打开 %s 失败：%s"),
			      tool, abs, strerror(errno));
		return -1;
	}
	if (occ_read_fd_denied(wfd)) {
		close(wfd);
		occ_audit_deny_protected(tool, NULL);
		occ_ob_printf(o, L_("ERROR: %s 写回目标命中只读拒绝面——一个字节都不写：%.60s"),
			      tool, abs);
		return -1;
	}
	if (fstat(wfd, &st)) {
		saved = errno;
		close(wfd);
		occ_ob_printf(o, L_("ERROR: %s 写回失败（原文件保持原样）：%.60s：%s"),
			      tool, abs, strerror(saved));
		return -1;
	}
	/* rename 换上去的一定是普通文件：FIFO 一类节点不能被悄悄换成普
	 * 通文件（open 对 FIFO 是接上管道——写进去读者也收不到，再换名
	 * 等于把节点毁掉）。按失败收场：目标零触碰、临时件不建。 */
	if (!S_ISREG(st.st_mode)) {
		close(wfd);
		occ_ob_printf(o, L_("ERROR: %s 写回目标不是普通文件（FIFO/套接字/设备等），没有写入：%.60s"),
			      tool, abs);
		return -1;
	}
	/* 同目录（落点的目录）唯一临时名（.名.tmp-pid-序号；O_EXCL 撞名
	 * 换序号重试）。名里的落点基名截到 140 字节：唯一性由 pid+序号
	 * 保证，截断只影响可读性。 */
	{
		const char *slash = strrchr(dst, '/');
		char dir[4096], base[144];
		size_t dl;

		if (slash) {
			dl = (size_t)(slash - dst);
			memcpy(dir, dst, dl);
			dir[dl] = '\0';
			snprintf(base, sizeof(base), "%.140s", slash + 1);
		} else {
			memcpy(dir, ".", 2);
			snprintf(base, sizeof(base), "%.140s", dst);
		}
		for (n = 0; n < 4; n++) {
			snprintf(tmp, sizeof(tmp), "%s/.%s.tmp-%ld-%u",
				 dir, base, (long)getpid(), seq++);
			tfd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
			if (tfd >= 0)
				break;
			if (errno != EEXIST)
				break;		/* 目录不可写等：不再重试 */
		}
	}
	if (tfd < 0) {
		saved = errno;
		close(wfd);
		occ_ob_printf(o, L_("ERROR: %s 写回失败（原文件保持原样）：%.60s：%s"),
			      tool, abs, strerror(saved));
		return -1;
	}
	if (occ_read_fd_denied(tfd)) {
		close(tfd);
		unlink(tmp);
		close(wfd);
		occ_audit_deny_protected(tool, NULL);
		occ_ob_printf(o, L_("ERROR: %s 写回目标命中只读拒绝面——一个字节都不写：%.60s"),
			      tool, abs);
		return -1;
	}
	tf = fdopen(tfd, "wb");
	if (!tf) {
		saved = errno;
		close(tfd);
		unlink(tmp);
		close(wfd);
		occ_ob_printf(o, L_("ERROR: %s 写回失败（原文件保持原样）：%.60s：%s"),
			      tool, abs, strerror(saved));
		return -1;
	}
	if (clen && fwrite(content, 1, clen, tf) != clen)
		goto fail_stream;
	if (fflush(tf) || fsync(fileno(tf)))
		goto fail_stream;
	/* rename 换的是整个文件：属主与权限照既有目标对齐（新建目标=
	 * fstat 拿到的 0666&~umask，与自己刚建的一样）。对不齐=失败收
	 * 场，绝不带着别人的属主差异把文件换上去。 */
	if (fchmod(tfd, st.st_mode & 07777) ||
	    fchown(tfd, st.st_uid, st.st_gid))
		goto fail_stream;
	if (fclose(tf))		/* fclose 后 fd 已关（成败都已关） */
		goto fail_closed;
	if (rename(tmp, dst))
		goto fail_closed;
	close(wfd);		/* rename 后 wfd 指着旧文件：孤儿句柄 */
	return 0;
fail_stream:
	saved = errno;
	fclose(tf);
	unlink(tmp);
	close(wfd);
	occ_ob_printf(o, L_("ERROR: %s 写回失败（原文件保持原样）：%.60s：%s"),
		      tool, abs, strerror(saved));
	return -1;
fail_closed:
	saved = errno;
	unlink(tmp);
	close(wfd);
	occ_ob_printf(o, L_("ERROR: %s 写回失败（原文件保持原样）：%.60s：%s"),
		      tool, abs, strerror(saved));
	return -1;
}

/* ---- edit ---- */

static int tool_edit(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *path = args_str(a, "path");
	const char *olds = args_str(a, "oldString");
	const char *news = args_str(a, "newString");
	int all = args_bool(a, "replaceAll");
	char abs[4096];
	char snapbuf[512];
	char *data = NULL, *out = NULL;
	size_t len = 0, olen, nold, nnew, nocc;

	if (!path || !olds || !news) {
		occ_ob_puts(o, L_("ERROR: edit 缺少参数 path/oldString/newString"));
		return -1;
	}
	if (!olds[0]) {
		occ_ob_puts(o, L_("ERROR: edit oldString 为空串（必须给出非空精确文本）"));
		return -1;
	}
	if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
		occ_ob_printf(o, L_("ERROR: edit 路径无法解析：%s"), path);
		return -1;
	}
	if (write_guard(ctx, abs, o))
		return -1;
	/* 读（替换定位）也过打开后的复核（audit_tool=edit）：门前守卫判
	 * 的是归一路径字串，判完到 open 之间一级目录可被换成指向受保护
	 * 树的链接——命中即关掉拒（读或写任何一头命中，这次编辑整体拒
	 * 绝），一行 DENY/protected 审计。 */
	if (read_whole(abs, 8 * 1024 * 1024, &data, &len, OCC_T_EDIT)) {
		if (errno == EFBIG) {
			occ_ob_printf(o, L_("ERROR: edit %s 过大（上限 8MB）"), abs);
		} else {
			occ_ob_printf(o, L_("ERROR: edit 读 %s 失败：%s"), abs, strerror(errno));
		}
		return -1;
	}
	if (is_binary(data, len)) {
		free(data);
		occ_ob_printf(o, L_("ERROR: edit %s 拒绝编辑二进制文件（含 NUL 字节）"), abs);
		return -1;
	}
	nold = strlen(olds);
	nnew = strlen(news);
	nocc = count_occurrences(data, len, olds, nold);
	if (!nocc) {
		free(data);
		occ_ob_printf(o, L_("ERROR: edit %s 未找到 oldString（%zu 字节精确文本，0 次命中）"), abs, nold);
		return -1;
	}
	if (nocc > 1 && !all) {
		free(data);
		occ_ob_printf(o, L_("ERROR: edit %s oldString 命中 %zu 处——需改到唯一片段，或 replaceAll=true"), abs, nocc);
		return -1;
	}
	/* 快照 stage（原文件必然存在——上面 read_whole 已证）。快照读原
	 * 文件也过打开后的复核：命中=-2，快照不取（快照是为了可撤回，
	 * 取不到就不能写），这次编辑整体拒绝。 */
	if (occ_snapshot_stage(ctx->db, ctx->snaproot, ctx->session_id,
			       ctx->msg_id, abs, snapbuf, sizeof(snapbuf),
			       OCC_T_EDIT) == -2) {
		free(data);
		occ_ob_printf(o, L_("ERROR: %s 写前快照被拒（原文件命中只读拒绝面，快照取不到就不写）：%s"),
			      OCC_T_EDIT, abs);
		return -1;
	}

	out = malloc(len + (nnew > nold ? (nnew - nold) * nocc : 0) + 1);
	if (!out) {
		free(data);
		occ_ob_puts(o, L_("ERROR: edit 内存不足"));
		return -1;
	}
	{
		char *dst = out;
		size_t off = 0;

		while (off < len) {
			const char *hit = byte_search(data + off, len - off,
						      olds, nold);

			if (!hit) {
				memcpy(dst, data + off, len - off);
				dst += len - off;
				break;
			}
			memcpy(dst, data + off, (size_t)(hit - data) - off);
			dst += (size_t)(hit - data) - off;
			memcpy(dst, news, nnew);
			dst += nnew;
			off = (size_t)(hit - data) + nold;
			if (!all) {
				memcpy(dst, data + off, len - off);
				dst += len - off;
				break;
			}
		}
		*dst = '\0';
		olen = (size_t)(dst - out);
	}
	/* 写回面（时间窗兜底）：与 write/config_write_network 三处共用
	 * writeback_write——先不带 O_TRUNC 打开、按 /proc/self/fd 的真实
	 * 路径复核一次名单（命中=一个字节都不写、原文件零触碰、一行
	 * DENY/protected 审计），核过才经同目录临时文件+rename 原子替换
	 * 落盘：截断之后写失败不再把文件留在半截或空的状态（读或写任
	 * 何一头命中，这次编辑整体拒绝）。 */
	if (writeback_write(o, OCC_T_EDIT, abs, out, olen)) {
		free(data);
		free(out);
		return -1;
	}
	free(data);
	free(out);
	occ_ob_printf(o, L_("已编辑 %s：%zu 处替换（%s），文件 %zu → %zu 字节"), abs, nocc, all ? "replaceAll" : L_("唯一命中"), len, olen);
	return 0;
}

/* ---- O-17：文件管理三件 rm/mv/mkdir（write 同款宿主面） ---- */

static int tool_rm(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *path = args_str(a, "path");
	char abs[4096];
	struct stat st;

	if (!path) {
		occ_ob_puts(o, L_("ERROR: rm 缺少参数 path"));
		return -1;
	}
	if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
		occ_ob_printf(o, L_("ERROR: rm 路径无法解析：%s"), path);
		return -1;
	}
	if (write_guard(ctx, abs, o))
		return -1;
	if (lstat(abs, &st)) {
		occ_ob_printf(o, L_("ERROR: rm %s 不存在：%s"), abs, strerror(errno));
		return -1;
	}
	if (S_ISDIR(st.st_mode)) {
		/* v1 诚实限制：仅空目录（非空报错建议逐个删——不做递归） */
		if (rmdir(abs)) {
			occ_ob_printf(o, L_("ERROR: rm %s 非空目录（v1 仅删普通文件与空目录——请逐个删除后再删目录）"), abs);
			return -1;
		}
		occ_ob_printf(o, L_("已删除空目录 %s"), abs);
		return 0;
	}
	if (!S_ISREG(st.st_mode)) {
		occ_ob_printf(o, L_("ERROR: rm %s 非普通文件（符号链接/设备等 v1 不删）"), abs);
		return -1;
	}
	if (unlink(abs)) {
		occ_ob_printf(o, L_("ERROR: rm %s 删除失败：%s"), abs, strerror(errno));
		return -1;
	}
	occ_ob_printf(o, L_("已删除 %s"), abs);
	return 0;
}

static int tool_mv(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *src = args_str(a, "src");
	const char *dst = args_str(a, "dst");
	char sabs[4096], dabs[4096];
	struct stat st;

	if (!src || !dst) {
		occ_ob_puts(o, L_("ERROR: mv 缺少参数 src/dst"));
		return -1;
	}
	if (resolve_arg_path(ctx, src, sabs, sizeof(sabs))) {
		occ_ob_printf(o, L_("ERROR: mv 源路径无法解析：%s"), src);
		return -1;
	}
	if (resolve_arg_path(ctx, dst, dabs, sizeof(dabs))) {
		occ_ob_printf(o, L_("ERROR: mv 目标路径无法解析：%s"), dst);
		return -1;
	}
	/* mv 两端各查（与 write_guard 同构：域 + w2_confirmed 豁免） */
	if (write_guard(ctx, sabs, o) || write_guard(ctx, dabs, o))
		return -1;
	if (lstat(sabs, &st)) {
		occ_ob_printf(o, L_("ERROR: mv 源 %s 不存在：%s"), sabs, strerror(errno));
		return -1;
	}
	if (!lstat(dabs, &st)) {
		/* v1 诚实限制：不覆盖已有目标（防误覆盖——rename(2) 对
		 * 普通文件会静默覆盖，显式拒绝） */
		occ_ob_printf(o, L_("ERROR: mv 目标 %s 已存在（v1 不覆盖——先 rm 再 mv，或换个名字）"), dabs);
		return -1;
	}
	if (rename(sabs, dabs)) {
		if (errno == EXDEV)
			occ_ob_printf(o, L_("ERROR: mv %s → %s 跨设备（v1 不做 copy+unlink——可 read+write 复制后 rm 原件）"), sabs, dabs);
		else
			occ_ob_printf(o, L_("ERROR: mv %s → %s 失败：%s"), sabs, dabs, strerror(errno));
		return -1;
	}
	occ_ob_printf(o, L_("已移动 %s → %s"), sabs, dabs);
	return 0;
}

static int tool_mkdir(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *path = args_str(a, "path");
	char abs[4096];

	if (!path) {
		occ_ob_puts(o, L_("ERROR: mkdir 缺少参数 path"));
		return -1;
	}
	if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
		occ_ob_printf(o, L_("ERROR: mkdir 路径无法解析：%s"), path);
		return -1;
	}
	if (write_guard(ctx, abs, o))
		return -1;
	/* -p 语义：父目录递归建（mkdirs 幂等——EEXIST 不算错） */
	if (mkdirs(abs)) {
		occ_ob_printf(o, L_("ERROR: mkdir %s 创建失败：%s"), abs, strerror(errno));
		return -1;
	}
	occ_ob_printf(o, L_("已创建目录 %s（已存在则幂等成功）"), abs);
	return 0;
}

/* ---- glob ---- */

#define GLOB_MAX_RESULTS 200
#define GLOB_MAX_DEPTH   24
#define GLOB_MAX_COMPS   32

typedef struct {
	char *comps[GLOB_MAX_COMPS];	/* pattern 组件（strdup） */
	size_t ncomps;
	char *results[GLOB_MAX_RESULTS];
	size_t nresults;
	size_t c0;			/* 起始组件索引（LT-BUG-002 锚定） */
	int overflow;
} glob_walk;

static int glob_match_c(const glob_walk *g, size_t ci, size_t ri,
			char **parts, size_t np)
{
	if (ci == g->ncomps)
		return ri == np;
	if (!strcmp(g->comps[ci], "**")) {
		for (size_t k = ri; k <= np; k++)
			if (glob_match_c(g, ci + 1, k, parts, np))
				return 1;
		return 0;
	}
	if (ri < np && !fnmatch(g->comps[ci], parts[ri], FNM_PERIOD))
		return glob_match_c(g, ci + 1, ri + 1, parts, np);
	return 0;
}

/* 递归走查：parts 为当前相对路径组件（heap 拷贝，防 readdir 缓冲复用） */
static void glob_walk_dir(glob_walk *g, const char *dir, char **parts,
			  size_t np, int depth)
{
	DIR *d;
	struct dirent *de;

	/* sec2 1.3：受保护树的子树不进、结果不列（剪枝） */
	if (occ_read_denied(dir))
		return;
	d = opendir(dir);
	if (!d)
		return;
	if (depth > GLOB_MAX_DEPTH) {
		closedir(d);
		g->overflow = 1;
		return;
	}
	while ((de = readdir(d)) != NULL) {
		char full[4096];
		char *name = strdup(de->d_name);
		struct stat st;

		if (!name)
			continue;
		if (!strcmp(name, ".") || !strcmp(name, "..")) {
			free(name);
			continue;
		}
		snprintf(full, sizeof(full), "%s/%s", dir, name);
		parts[np] = name;
		if (glob_match_c(g, g->c0, 0, parts, np + 1) &&
		    !occ_read_denied(full)) {
			if (g->nresults < GLOB_MAX_RESULTS)
				g->results[g->nresults++] = strdup(full);
			else
				g->overflow = 1;
		}
		if (!stat(full, &st) && S_ISDIR(st.st_mode) &&
		    np + 1 < 60)
			glob_walk_dir(g, full, parts, np + 1, depth + 1);
		free(name);
	}
	closedir(d);
}

static int cmp_str(const void *a, const void *b)
{
	return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int tool_glob(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *pattern = args_str(a, "pattern");
	const char *path = args_str(a, "path");
	char root[4096];
	glob_walk g;
	char *parts[64];
	char *pbuf;
	char *save = NULL;
	size_t i;

	if (!pattern || !pattern[0]) {
		occ_ob_puts(o, L_("ERROR: glob 缺少参数 pattern"));
		return -1;
	}
	if (path && path[0]) {
		if (resolve_arg_path(ctx, path, root, sizeof(root))) {
			occ_ob_printf(o, L_("ERROR: glob 根目录无法解析：%s"), path);
			return -1;
		}
	} else if (!ctx_cwd(ctx, root, sizeof(root))) {
		occ_ob_puts(o, L_("ERROR: glob 无法确定工作目录"));
		return -1;
	}
	memset(&g, 0, sizeof(g));
	memset(parts, 0, sizeof(parts));
	pbuf = strdup(pattern);
	if (!pbuf) {
		occ_ob_puts(o, L_("ERROR: glob 内存不足"));
		return -1;
	}
	for (char *tok = strtok_r(pbuf, "/", &save); tok;
	     tok = strtok_r(NULL, "/", &save)) {
		if (g.ncomps < GLOB_MAX_COMPS)
			g.comps[g.ncomps++] = strdup(tok);
	}
	/* LT-BUG-002：绝对模式（/ 开头）以 / 为根——修前绝对前导被
	 * 静默当相对组件（如 /var/log 加星号的绝对模式在工作目录下
	 * 永无匹配，报错文案还误导）。并把连续字面前缀组件锚定为
	 * 起点目录
	 * 下钻：朴素走查无剪枝，/ 起步=全盘遍历；字面前缀只可能在
	 * 同一路径下命中，锚定后绝对/相对语义不变。 */
	{
		size_t ci = 0;
		char anchor[4000];
		struct stat st;

		if (pattern[0] == '/')
			snprintf(root, sizeof(root), "/");
		anchor[0] = '\0';
		while (ci < g.ncomps && !strpbrk(g.comps[ci], "*?[")) {
			size_t cl = strlen(g.comps[ci]);
			size_t al = strlen(anchor);

			if ((al ? al + 1 : 0) + cl + 1 > sizeof(anchor))
				break;
			if (al) {
				anchor[al] = '/';
				anchor[al + 1] = '\0';
			}
			strcat(anchor, g.comps[ci]);
			ci++;
		}
		if (anchor[0]) {
			char full[8200];

			if (!strcmp(root, "/"))
				snprintf(full, sizeof(full), "/%s", anchor);
			else
				snprintf(full, sizeof(full), "%s/%s", root,
					 anchor);
			if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
				if (strlen(full) < sizeof(root))
					strcpy(root, full);
				g.c0 = ci;
			} else if (stat(full, &st) == 0 &&
				   S_ISREG(st.st_mode) && ci == g.ncomps) {
				/* 全字面且目标是文件（如 /etc/hostname）：
				 * 最后组件留给匹配 */
				char *sl = strrchr(full, '/');

				if (sl && sl != full) {
					*sl = '\0';
					if (strlen(full) < sizeof(root))
						strcpy(root, full);
					g.c0 = ci - 1;
				}
			} else {
				/* 字面前缀不存在/非目录（且非全字面文件）：
				 * 必然无匹配——快路空结果 */
				occ_ob_printf(o, L_("（%s 下无匹配 %s 的路径）"), root, pattern);
				for (i = 0; i < g.ncomps; i++)
					free(g.comps[i]);
				free(pbuf);
				return 0;
			}
		}
	}
	glob_walk_dir(&g, root, parts, 0, 0);
	qsort(g.results, g.nresults, sizeof(char *), cmp_str);
	for (i = 0; i < g.nresults; i++) {
		occ_ob_puts(o, g.results[i]);
		occ_ob_puts(o, "\n");
		free(g.results[i]);
	}
	for (i = 0; i < g.ncomps; i++)
		free(g.comps[i]);
	free(pbuf);
	if (!g.nresults)
		occ_ob_printf(o, L_("（%s 下无匹配 %s 的路径）"), root, pattern);
	else
		occ_ob_printf(o, L_("（%zu 项%s）"), g.nresults, g.overflow ? L_("，超 200 上限截断") : "");
	return 0;
}

/* ---- grep ---- */

#define GREP_MAX_LINES 100
#define GREP_FILE_MAX  (4 * 1024 * 1024)

static void grep_file(const char *abs, const char *needle,
		      const char *globf, occ_obuf *o, size_t *hits)
{
	char *data = NULL;
	size_t len = 0;
	const char *base = strrchr(abs, '/');
	size_t nlen = strlen(needle);
	size_t lineno = 0;
	char *p, *end;

	base = base ? base + 1 : abs;
	if (globf && globf[0] && fnmatch(globf, base, FNM_PERIOD) != 0)
		return;
	/* sec2 1.3：命中只读拒绝面的文件不扫（静默跳过） */
	if (occ_read_denied(abs))
		return;
	if (read_whole(abs, GREP_FILE_MAX, &data, &len, OCC_T_GREP))
		return;				/* 打不开/过大：跳过 */
	if (is_binary(data, len > 4096 ? 4096 : len)) {
		free(data);
		return;				/* 二进制跳过 */
	}
	p = data;
	end = data + len;
	while (p < end && *hits < GREP_MAX_LINES) {
		char *nl = memchr(p, '\n', (size_t)(end - p));
		size_t ll = nl ? (size_t)(nl - p) : (size_t)(end - p);

		lineno++;
		if (byte_search(p, ll, needle, nlen)) {
			occ_ob_printf(o, "%s:%zu:", abs, lineno);
			occ_ob_put(o, p, ll);
			occ_ob_puts(o, "\n");
			(*hits)++;
		}
		p = nl ? nl + 1 : end;
	}
	free(data);
}

static void grep_walk(const char *dir, const char *needle, const char *globf,
		      occ_obuf *o, size_t *hits, int depth)
{
	DIR *d;
	struct dirent *de;

	/* sec2 1.3：受保护树的子树不进——列目录都不做（剪枝） */
	if (occ_read_denied(dir))
		return;
	d = opendir(dir);
	if (!d || depth > GLOB_MAX_DEPTH)
		return;
	while ((de = readdir(d)) != NULL && *hits < GREP_MAX_LINES) {
		char full[4096];
		struct stat st;

		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
		if (stat(full, &st))
			continue;
		if (S_ISDIR(st.st_mode)) {
			grep_walk(full, needle, globf, o, hits, depth + 1);
		} else if (S_ISREG(st.st_mode)) {
			grep_file(full, needle, globf, o, hits);
		}
	}
	closedir(d);
}

static int tool_grep(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *pattern = args_str(a, "pattern");
	const char *path = args_str(a, "path");
	const char *globf = args_str(a, "glob");
	char abs[4096];
	size_t hits = 0;
	struct stat st;

	if (!pattern || !pattern[0]) {
		occ_ob_puts(o, L_("ERROR: grep 缺少参数 pattern"));
		return -1;
	}
	if (path && path[0]) {
		if (resolve_arg_path(ctx, path, abs, sizeof(abs))) {
			occ_ob_printf(o, L_("ERROR: grep 路径无法解析：%s"), path);
			return -1;
		}
	} else if (!ctx_cwd(ctx, abs, sizeof(abs))) {
		occ_ob_puts(o, L_("ERROR: grep 无法确定工作目录"));
		return -1;
	}
	if (stat(abs, &st)) {
		occ_ob_printf(o, L_("ERROR: grep %s 不存在：%s"), abs, strerror(errno));
		return -1;
	}
	if (S_ISREG(st.st_mode)) {
		grep_file(abs, pattern, globf, o, &hits);
	} else if (S_ISDIR(st.st_mode)) {
		grep_walk(abs, pattern, globf, o, &hits, 0);
	} else {
		occ_ob_printf(o, L_("ERROR: grep %s 非普通文件/目录"), abs);
		return -1;
	}
	if (!hits)
		occ_ob_printf(o, L_("（%s 下未匹配到「%s」）"), abs, pattern);
	else
		occ_ob_printf(o, L_("（%zu 行命中%s）"), hits, hits >= GREP_MAX_LINES ? L_("，达 100 行上限截断") : "");
	return 0;
}

/* ---- bash（底座在 sandbox.c） ---- */

int occ_sandbox_bash(const occ_tool_ctx *ctx, const char *command,
		     const char *workdir, long long timeout_ms, void *obuf);

static int tool_bash(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *command = args_str(a, "command");
	const char *workdir = args_str(a, "workdir");
	long long timeout_s = args_int(a, "timeout", 0);
	occ_obuf raw;
	char *clean;
	size_t n;
	int rc;

	if (!command || !command[0]) {
		occ_ob_puts(o, L_("ERROR: bash 缺少参数 command"));
		return -1;
	}
	memset(&raw, 0, sizeof(raw));
	rc = occ_sandbox_bash(ctx, command, workdir,
			      timeout_s > 0 ? timeout_s * 1000 : 0, &raw);
	/*
	 * E10②a 源端净化：沙箱原始输出可能含非法 UTF-8 字节（实战
	 * 毒化链：bash tail -c 咬出坏字节 → 工具结果入库回放 → 请求
	 * 体非法 UTF-8 → 服务端 400 → 主会话死）。进结果缓冲前把每个
	 * 非法字节替换为 U+FFFD；合法输出逐字节零变化。oom 时原样
	 * 尽力（净化不因分配失败阻断工具结果）。
	 */
	clean = malloc(sizeof(raw.buf) * 3);	/* 最坏 1B→3B（FFFD） */
	if (clean) {
		n = occ_utf8_sanitize(raw.buf, raw.len, clean,
				      sizeof(raw.buf) * 3);
		occ_ob_put(o, clean, n);
		free(clean);
	} else {
		occ_ob_put(o, raw.buf, raw.len);
	}
	if (raw.truncated)
		o->truncated = 1;
	o->total = raw.total;	/* 产物量按净化前原始字节记账 */
	return rc;
}

/* ---- task（E3 第七工具；R1=工具层。ORCH-DESIGN §3 派发协议） ---- */

/* E10⑧：wait 限时上限（真模型子会话常超 30s——上调 120s；缺省仍
 * 2000ms，schema minimum 100 同步描述） */
#define OCC_TASK_WAIT_MAX_MS	120000LL

/* 动态字符串（prompt 渲染——任务书全文可超 obuf 8KB 截断域） */
struct sbuf {
	char *buf;
	size_t len, cap;
	int oom;
};

static void sb_putn(struct sbuf *b, const char *s, size_t n)
{
	if (b->oom || !n)
		return;
	if (b->len + n + 1 > b->cap) {
		size_t nc = b->cap ? b->cap : 512;
		char *nb;

		while (b->len + n + 1 > nc)
			nc *= 2;
		nb = realloc(b->buf, nc);
		if (!nb) {
			b->oom = 1;
			return;
		}
		b->buf = nb;
		b->cap = nc;
	}
	memcpy(b->buf + b->len, s, n);
	b->len += n;
	b->buf[b->len] = '\0';
}

static void sb_puts(struct sbuf *b, const char *s)
{
	sb_putn(b, s, strlen(s));
}

static void sb_printf(struct sbuf *b, const char *fmt, ...)
{
	char tmp[1024];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	sb_puts(b, tmp);
}

static void sb_free(struct sbuf *b)
{
	free(b->buf);
	memset(b, 0, sizeof(*b));
}

/* 文件头窗读取（read_result 报告摘要；失败 NULL）。*deny（可 NULL）
 * 置 1=打开后的复核命中读面名单（未读任何字节、审计由调用方按其拒绝
 * 口径落）。 */
static char *read_file_head(const char *path, size_t max, int *deny)
{
	int fd;
	char *buf;
	ssize_t got;

	if (deny)
		*deny = 0;
	if (!path || !path[0])
		return NULL;
	/* 时间窗测试钩子（生产 no-op）：门前的判定到这里 open 之间换目录
	 * 分量的确定性复现（见函数注释）。 */
	occ_test_dir_swap_hook(path);
	fd = open(path, O_RDONLY);
	if (fd < 0)
		return NULL;
	/* 打开后的复核（时间窗兜底）：间接读面的门前面判的是路径字串，
	 * 判完到 open 之间路径分量可被换成符号链接。按 /proc/self/fd 取
	 * 内核给的真实路径再判一次名单；命中即关掉、一个字节都不读。 */
	if (occ_read_fd_denied(fd)) {
		close(fd);
		if (deny)
			*deny = 1;
		return NULL;
	}
	buf = malloc(max + 1);
	if (!buf) {
		close(fd);
		return NULL;
	}
	got = read(fd, buf, max);
	close(fd);
	if (got < 0) {
		free(buf);
		return NULL;
	}
	/* UTF-8 边界回退（不切多字节） */
	while (got > 0 && ((unsigned char)buf[got] & 0xC0) == 0x80)
		got--;
	buf[got] = '\0';
	return buf;
}

/* aik_json 构造 → 紧凑 dump → obuf（工具返回一律结构化 JSON 文本）。
 * 文本成功写出返回 0；oom → -1（降级人话错误）。 */
static int jout(occ_obuf *o, aik_json *obj)
{
	char *txt = NULL;
	size_t tl = 0;
	int rc = aik_json_dump(obj, &txt, &tl);

	if (rc != 0 || !txt) {
		free(txt);
		occ_ob_puts(o, L_("ERROR: task 结果 JSON 序列化失败（oom）"));
		return -1;
	}
	occ_ob_put(o, txt, tl);
	free(txt);
	return 0;
}

/* ---- E7：预算记账消费点（task 工具 status/read_result 的 budget 段；
 *      显示参考，不精确计费——§10 风险 6「定价仅显示参考」） ---- */

/*
 * task_catalog - 目录快照惰性一次（进程生命期；搜索链与 occ.c
 * app_load_catalog 同源复制——OCC_CATALOG env → cwd →
 * /proc/self/exe 同目录 → 系统安装位。失败保持零值目录=无定价面，
 * 查询自然未命中降级「pricing unavailable」，绝不阻断工具返回）。
 * 只读消费，无写面；不上 free（进程退出回收，同 occ.c cat 生命期）。
 */
static occ_catalog *task_catalog(void)
{
	static occ_catalog cat;
	static int tried;
	char path[1100], exed[1024];
	const char *env;
	ssize_t n;

	if (tried)
		return &cat;
	tried = 1;
	env = getenv("OCC_CATALOG");
	if (env && env[0] && occ_catalog_load(&cat, env) == 0)
		return &cat;
	if (occ_catalog_load(&cat, "models.dev.snapshot.json") == 0)
		return &cat;
	n = readlink("/proc/self/exe", exed, sizeof(exed) - 1);
	if (n > 0) {
		char *slash;

		exed[n] = '\0';
		slash = strrchr(exed, '/');
		if (slash) {
			snprintf(path, sizeof(path),
				 "%s/models.dev.snapshot.json", exed);
			if (occ_catalog_load(&cat, path) == 0)
				return &cat;
		}
	}
	if (occ_catalog_load(
		    &cat,
		    "/usr/local/share/aikernel/models.dev.snapshot.json") == 0)
		return &cat;
	return &cat;		/* 零值目录（nmodels=0）=无定价面 */
}

/*
 * budget_json - budget 段组装（heap JSON obj；oom NULL——调用方降级
 * 略段不炸整体返回）。金额算式（occ_catalog_cost_usd 同式）：
 *
 *   cost_usd_ref = tokens_in × in_per_m / 1e6 + tokens_out × out_per_m / 1e6
 *
 * （单价=catalog 定价四字段 in/out 两档，单位 美元/1M token；
 *   cache_read/write 另档不并入——与 occ_tokens total=in+out 口径
 *   一致）。模型名取子会话 model 列（烧 token 的那一端）；目录未
 *   装载/未命中/子会话缺 → pricing="unavailable"（tokens 仍如实）。
 */
static aik_json *budget_json(occ_db *db, const occ_task_row *trow)
{
	aik_json *b;
	double ipm = 0.0, opm = 0.0;
	char model[96];
	int priced = 0;

	if (!trow)
		return NULL;
	model[0] = '\0';
	if (trow->child_session[0]) {
		occ_session_row srow;

		if (occ_session_get(db, trow->child_session, &srow, NULL,
				    0) == 1)
			snprintf(model, sizeof(model), "%s", srow.model);
	}
	if (model[0])
		priced = occ_catalog_price(task_catalog(), model,
					   &ipm, &opm) == 1;
	b = aik_json_new_obj();
	if (!b)
		return NULL;
	if (aik_json_obj_put(b, "tokens_in",
			     aik_json_new_int(trow->budget_in)) ||
	    aik_json_obj_put(b, "tokens_out",
			     aik_json_new_int(trow->budget_out)) ||
	    aik_json_obj_put(b, "tokens_total", aik_json_new_int(
				     trow->budget_in + trow->budget_out))) {
		aik_json_free(b);
		return NULL;
	}
	if (priced) {
		char cbuf[48];

		/* 量×单价/1M（算式见函数头注；%.6f 美元——显示参考） */
		snprintf(cbuf, sizeof(cbuf), "%.6f",
			 occ_catalog_cost_usd(ipm, opm, trow->budget_in,
					      trow->budget_out));
		if (aik_json_obj_put(b, "model", aik_json_new_str(model)) ||
		    aik_json_obj_put(b, "unit",
				     aik_json_new_str("USD/1M")) ||
		    aik_json_obj_put(b, "in_per_m",
				     aik_json_new_num(ipm)) ||
		    aik_json_obj_put(b, "out_per_m",
				     aik_json_new_num(opm)) ||
		    aik_json_obj_put(b, "cost_usd_ref",
				     aik_json_new_str(cbuf))) {
			aik_json_free(b);
			return NULL;
		}
	} else {
		if (aik_json_obj_put(b, "pricing", aik_json_new_str(
					     "unavailable"))) {
			aik_json_free(b);
			return NULL;
		}
	}
	return b;
}

/* budget 段挂入（oom 降级略段——budget 是显示参考，不炸整体返回） */
static void budget_put(aik_json *obj, occ_db *db, const occ_task_row *trow)
{
	aik_json *bj = budget_json(db, trow);

	if (bj && aik_json_obj_put(obj, "budget", bj) != 0)
		aik_json_free(bj);	/* 未挂入（或挂失败）才独释 */
}

/* 错误 JSON：{"ok":false,"error":…[,"code":…]}；文本写出成功也返回
 * -1——错误响应=工具失败（occ_tool_result.rc=1，trace 口径）。 */
static int jerr(occ_obuf *o, const char *code, const char *fmt, ...)
{
	char msg[512];
	va_list ap;
	aik_json *obj, *s;

	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	obj = aik_json_new_obj();
	s = aik_json_new_str(msg);
	if (!obj || !s || aik_json_obj_put(obj, "ok",
					   aik_json_new_bool(0)) ||
	    aik_json_obj_put(obj, "error", s)) {
		aik_json_free(obj);
		aik_json_free(s);
		occ_ob_printf(o, L_("ERROR: task %s"), msg);
		return -1;
	}
	if (code && code[0] &&
	    aik_json_obj_put(obj, "code", aik_json_new_str(code))) {
		aik_json_free(obj);
		occ_ob_printf(o, L_("ERROR: task %s"), msg);
		return -1;
	}
	(void)jout(o, obj);
	aik_json_free(obj);
	return -1;
}

static void str_arr_free(char **v, size_t n)
{
	size_t i;

	for (i = 0; i < n; i++)
		free(v[i]);
	free(v);
}

/* spawn 错误码 → JSON code 串 */
static const char *spawn_code(int rc)
{
	switch (rc) {
	case OCC_ORCH_ELIMIT:		return "ELIMIT";
	case OCC_ORCH_EBACKOFF:		return "EBACKOFF";
	case OCC_ORCH_EFILESET:		return "EFILESET";
	case OCC_ORCH_ESPAWN:		return "ESPAWN";
	case OCC_ORCH_EDB:		return "EDB";
	case OCC_ORCH_EARGS:		return "EARGS";
	case OCC_ORCH_EDEPTH:		return "EDEPTH";
	default:			return "EORCH";
	}
}

/* heap 字符串数组 → JSON 数组（brief 列表字段组装） */
static aik_json *arr_from_vec(char **v, size_t n)
{
	aik_json *arr = aik_json_new_arr();
	size_t i;

	if (!arr)
		return NULL;
	for (i = 0; i < n; i++) {
		if (aik_json_arr_push(arr, aik_json_new_str(v[i]))) {
			aik_json_free(arr);
			return NULL;
		}
	}
	return arr;
}

/* ---- task 动作体 ---- */

/* B5.3 §4.4：task 审计入口（定义在 w2_audit 之后；tool_task 先用） */
static void task_audit_spawn(const occ_tool_ctx *ctx, occ_args *a, int rc,
			     long long prompt_len, int orch_rc);
static void task_audit_return(const occ_tool_ctx *ctx, occ_args *a, int rc);

/* B2 §4.3：plan 继承——task 子代理是独立 `occ -p` 进程，plan 状态经
 * env 通道下传（occ.c run_turn 读 OCC_PLAN_MODE 初始化
 * opts.plan_mode，子 loop 的 exec_pending 再写入 occ_tool_ctx）。
 * plan 下 task 工具本身按 W1 被拒（防绕过），本通道是纵深防御：
 * 任何已放行的 spawn 路径都不会让子代理在 plan 中执行写操作。 */
static const char *const PLAN_CHILD_ENV[] = { "OCC_PLAN_MODE=1", NULL };

static const char *const *task_plan_env(const occ_tool_ctx *ctx)
{
	return ctx && ctx->plan_mode ? PLAN_CHILD_ENV : NULL;
}

/* brief 列表字段（fileset 之外的四个可选清单）取值+任务书渲染共用 */
static int brief_list(const aik_json *brief, const char *key, char ***out,
		      size_t *n, const char *label, occ_obuf *o)
{
	const aik_json *arr = aik_json_get(brief, key);
	size_t i, cnt;
	char **vec;

	*out = NULL;
	*n = 0;
	if (!arr)
		return 0;			/* 缺省=无该清单 */
	if (aik_json_typeof(arr) != AIK_JSON_ARR)
		return jerr(o, NULL, L_("brief.%s 须为字符串数组"), label);
	cnt = 0;
	while (aik_json_at(arr, cnt))
		cnt++;
	vec = calloc(cnt ? cnt : 1, sizeof(*vec));
	if (!vec)
		return jerr(o, NULL, L_("内存不足（brief.%s 解析）"), label);
	for (i = 0; i < cnt; i++) {
		const char *s = aik_json_str(aik_json_at(arr, i));

		if (!s) {
			str_arr_free(vec, i);
			return jerr(o, NULL, L_("brief.%s 元素须为字符串"), label);
		}
		vec[i] = strdup(s);
		if (!vec[i]) {
			str_arr_free(vec, i);
			return jerr(o, NULL, L_("内存不足（brief.%s 解析）"), label);
		}
	}
	*out = vec;
	*n = cnt;
	return 0;
}

/* 列表 → 任务书渲染（行式） */
static void sb_list(struct sbuf *b, char **v, size_t n, const char *empty)
{
	size_t i;

	if (!n) {
		sb_puts(b, empty);
		return;
	}
	for (i = 0; i < n; i++)
		sb_printf(b, " %zu. %s\n", i + 1, v[i]);
}

/* task_spawn 中间产物统一清理（fs 只清前 n_have 个——半构状态安全） */
static void spawn_cleanup(char **forb, size_t nforb, char **deliv,
			  size_t ndeliv, char **acc, size_t nacc,
			  char **selfc, size_t nselfc, char **fs, size_t nfs,
			  char *budget_txt, char *brief_txt)
{
	str_arr_free(forb, nforb);
	str_arr_free(deliv, ndeliv);
	str_arr_free(acc, nacc);
	str_arr_free(selfc, nselfc);
	str_arr_free(fs, nfs);
	free(budget_txt);
	free(brief_txt);
}

/*
 * task_respawn - E10④：spawn+task_id 工具面再派（回炉腿）。任务须
 * 处 rework 态（其余态人话拒——含 in_review/done/escalated/pending/
 * dispatched）；走既有 occ_orch_spawn(task_id) C 路（rework→
 * dispatched 状态机 + 新子会话 + 预算熔断检查点全继承）。prompt=
 * 「回炉再派」头 + 可选本轮补充 brief + 原任务书（brief_json——
 * E10⑥ 起含 # VERDICT 报告格式要求）。brief 给了须为对象（内容
 * 不再强制 goal/fileset——回炉的授权面沿原任务）。
 */
static int task_respawn(const occ_tool_ctx *ctx, occ_args *a,
			const char *tid, occ_obuf *o, long long *prompt_len,
			int *orch_rc)
{
	const aik_json *brief;
	occ_task_row trow;
	struct sbuf prompt = { NULL, 0, 0, 0 };
	occ_orch_spawn_opts so;
	occ_orch_child *c = NULL;
	char err[256], dbuf[256], stbuf[24];
	char *brief_txt = NULL;
	size_t bl;
	int rc;

	if (prompt_len)
		*prompt_len = 0;
	if (orch_rc)
		*orch_rc = 0;

	if (occ_task_get(ctx->db, tid, &trow, dbuf, sizeof(dbuf)) != 1)
		return jerr(o, NULL, L_("再派任务 %s 不存在（任务库无此 id）"), tid);
	snprintf(stbuf, sizeof(stbuf), "%s", trow.status);
	if (strcmp(trow.status, OCC_TASK_ST_REWORK)) {
		occ_task_row_free(&trow);
		return jerr(o, NULL, L_("spawn+task_id 仅对 rework（验收不通过待回炉）态任务再派——任务 %s 当前态 %s：新建任务请不带 task_id，终局任务用 read_result/return"), tid, stbuf);
	}
	brief = a->root ? aik_json_get(a->root, "brief") : NULL;
	if (brief && aik_json_typeof(brief) != AIK_JSON_OBJ) {
		occ_task_row_free(&trow);
		return jerr(o, NULL, L_("再派参数 brief 须为对象（本轮补充要求；可省略=按原任务书重派）"));
	}
	if (brief && aik_json_dump(brief, &brief_txt, &bl) != 0)
		brief_txt = NULL;
	sb_puts(&prompt, "【回炉再派（上一轮验收不通过——按整改要求修复）】\n");
	if (brief_txt && brief_txt[0])
		sb_printf(&prompt, "本轮补充要求（brief）：%s\n", brief_txt);
	sb_printf(&prompt, "原任务书：\n%s\n",
		  trow.brief_json ? trow.brief_json : "(无)");
	occ_task_row_free(&trow);
	if (prompt.oom) {
		sb_free(&prompt);
		free(brief_txt);
		return jerr(o, NULL, L_("task spawn 再派任务书组装失败（oom）"));
	}
	memset(&so, 0, sizeof(so));
	so.prompt = prompt.buf;
	so.task_id = tid;		/* rework 再派：任务面复用 */
	so.workdir = ctx->workdir;
	so.env = task_plan_env(ctx);	/* B2 §4.3：plan 子代理继承 */
	if (prompt_len && prompt.buf)
		*prompt_len = (long long)strlen(prompt.buf);
	rc = occ_orch_spawn((occ_orch *)ctx->orch, &so, &c, err, sizeof(err));
	sb_free(&prompt);
	free(brief_txt);
	if (rc != OCC_ORCH_OK) {
		if (orch_rc)
			*orch_rc = rc;
		return jerr(o, spawn_code(rc), "%s", err);
	}
	{
		aik_json *robj = aik_json_new_obj();
		int okk = robj &&
			  aik_json_obj_put(robj, "ok",
					   aik_json_new_bool(1)) == 0 &&
			  aik_json_obj_put(robj, "action",
					   aik_json_new_str("spawn")) == 0 &&
			  aik_json_obj_put(robj, "respawn",
					   aik_json_new_bool(1)) == 0 &&
			  aik_json_obj_put(robj, "task_id",
					   aik_json_new_str(tid)) == 0 &&
			  aik_json_obj_put(robj, "session_id",
					   aik_json_new_str(
						occ_orch_child_session(c))) == 0 &&
			  aik_json_obj_put(robj, "pid",
					   aik_json_new_int(
						occ_orch_child_pid(c))) == 0 &&
			  aik_json_obj_put(robj, "result_file",
					   aik_json_new_str(
						occ_orch_result_path(
						(occ_orch *)ctx->orch,
						tid))) == 0;
		int r2 = okk ? jout(o, robj) : -1;

		if (!okk)
			occ_ob_puts(o, L_("ERROR: task spawn 再派结果组装失败（oom）"));
		aik_json_free(robj);
		return okk ? r2 : -1;
	}
}

static int task_spawn(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o,
		      long long *prompt_len, int *orch_rc)
{
	const aik_json *brief, *fsj, *budget;
	const char *goal, *auth_note, *context, *s;
	char *budget_txt = NULL, *brief_txt = NULL;
	char **forb = NULL, **deliv = NULL, **acc = NULL, **selfc = NULL;
	char **fs_abs = NULL;
	size_t nfs = 0, nforb = 0, ndeliv = 0, nacc = 0, nselfc = 0;
	size_t i, bl;
	aik_json *bo, *sub;
	struct sbuf prompt = { NULL, 0, 0, 0 };
	occ_orch_spawn_opts so;
	occ_orch_child *c = NULL;
	char err[256], abs[4096];
	long long rework_max = 2, wall_ms = 0, max_tokens = 0;
	int rc;
	const char *rtid = args_str(a, "task_id");

	if (prompt_len)
		*prompt_len = 0;
	if (orch_rc)
		*orch_rc = 0;

	/* E10④：spawn+task_id=对回炉任务再派（独立路——原 spawn 新建
	 * 路零变化）；未带 task_id 走下方原路 */
	if (rtid && rtid[0]) {
		if (!ctx->session_id || !ctx->session_id[0])
			return jerr(o, NULL, L_("task spawn 需要会话上下文（任务要挂在主会话名下——当前工具执行无 session）"));
		if (!ctx->orch)
			return jerr(o, NULL, L_("编排未启用（occ_tool_ctx.orch 为空或 OCC_ORCH_TOOLS 未开）——task 工具不可用"));
		if (!ctx->db)
			return jerr(o, NULL, L_("编排未启用（库缺失）——task 工具不可用"));
		return task_respawn(ctx, a, rtid, o, prompt_len, orch_rc);
	}
	brief = a->root ? aik_json_get(a->root, "brief") : NULL;
	if (!brief || aik_json_typeof(brief) != AIK_JSON_OBJ)
		return jerr(o, NULL, L_("spawn 缺少参数 brief（任务书对象——字段集：goal/fileset/forbidden/deliverables/acceptance/selfcheck/auth_note/budget/context/rework_max）"));
	goal = aik_json_str(aik_json_get(brief, "goal"));
	if (!goal || !goal[0])
		return jerr(o, NULL, L_("brief.goal 必填（目标一句话）"));
	fsj = aik_json_get(brief, "fileset");
	if (!fsj || aik_json_typeof(fsj) != AIK_JSON_ARR)
		return jerr(o, NULL, L_("brief.fileset 必填（授权文件集数组——独占声明，互斥依据）"));
	while (aik_json_at(fsj, nfs))
		nfs++;
	if (!nfs)
		return jerr(o, NULL, L_("brief.fileset 不能为空数组（独占声明至少一个文件）"));
	auth_note = aik_json_str(aik_json_get(brief, "auth_note"));
	context = aik_json_str(aik_json_get(brief, "context"));
	rework_max = aik_json_int(aik_json_get(brief, "rework_max"));
	if (rework_max == 0)
		rework_max = OCC_TASK_REWORK_MAX_DEF;	/* R2 缺省 2 */
	if (rework_max < 1 || rework_max > OCC_TASK_REWORK_MAX_HI)
		return jerr(o, NULL, L_("brief.rework_max 越界（1-%d；缺省 %d）"), OCC_TASK_REWORK_MAX_HI, OCC_TASK_REWORK_MAX_DEF);
	budget = aik_json_get(brief, "budget");
	if (budget) {
		if (aik_json_typeof(budget) == AIK_JSON_OBJ) {
			wall_ms = aik_json_int(aik_json_get(budget,
							    "wall_ms"));
			/* E7：token 预算上限（budget_in+out 累计超限熔断） */
			max_tokens = aik_json_int(aik_json_get(budget,
							       "max_tokens"));
			if (aik_json_dump(budget, &budget_txt, &bl) != 0)
				budget_txt = NULL;
		} else {
			wall_ms = aik_json_int(budget);
		}
		if (wall_ms < 0)
			wall_ms = 0;
		if (max_tokens < 0)
			max_tokens = 0;
	}
	/* 可选清单（错误即返——人话指出字段） */
	rc = brief_list(brief, "forbidden", &forb, &nforb, "forbidden", o);
	if (!rc)
		rc = brief_list(brief, "deliverables", &deliv, &ndeliv,
				"deliverables", o);
	if (!rc)
		rc = brief_list(brief, "acceptance", &acc, &nacc,
				"acceptance", o);
	if (!rc)
		rc = brief_list(brief, "selfcheck", &selfc, &nselfc,
				"selfcheck", o);
	if (rc) {
		spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
			      selfc, nselfc, NULL, 0, budget_txt, NULL);
		return -1;
	}
	/* 环境检查（参数校验后置——模型先拿到具体的参数错误） */
	if (!ctx->session_id || !ctx->session_id[0]) {
		spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
			      selfc, nselfc, NULL, 0, budget_txt, NULL);
		return jerr(o, NULL, L_("task spawn 需要会话上下文（任务要挂在主会话名下——当前工具执行无 session）"));
	}
	if (!ctx->orch) {
		spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
			      selfc, nselfc, NULL, 0, budget_txt, NULL);
		return jerr(o, NULL, L_("编排未启用（occ_tool_ctx.orch 为空或 OCC_ORCH_TOOLS 未开）——task 工具不可用"));
	}
	/* fileset 归一化（相对路径按工作目录→绝对；互斥登记按归一键） */
	fs_abs = calloc(nfs, sizeof(*fs_abs));
	if (!fs_abs) {
		spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
			      selfc, nselfc, NULL, 0, budget_txt, NULL);
		return jerr(o, NULL, L_("内存不足（fileset 解析）"));
	}
	for (i = 0; i < nfs; i++) {
		s = aik_json_str(aik_json_at(fsj, i));
		if (!s || !s[0] || resolve_arg_path(ctx, s, abs,
						    sizeof(abs))) {
			spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
				      selfc, nselfc, fs_abs, i, budget_txt,
				      NULL);
			return jerr(o, NULL, L_("brief.fileset[%zu] 路径无法解析：%.120s"), i, s ? s : L_("(空)"));
		}
		fs_abs[i] = strdup(abs);
		if (!fs_abs[i]) {
			spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
				      selfc, nselfc, fs_abs, i, budget_txt,
				      NULL);
			return jerr(o, NULL, L_("内存不足（fileset 拷贝）"));
		}
	}

	/* brief_json 组装（§3 拍板字段集，键序=字面序；UTF-8 JSON） */
	bo = aik_json_new_obj();
	if (!bo)
		goto oom;
	if (aik_json_obj_put(bo, "goal", aik_json_new_str(goal)))
		goto oom;
	sub = arr_from_vec(fs_abs, nfs);
	if (!sub || aik_json_obj_put(bo, "fileset", sub)) {
		aik_json_free(sub);
		goto oom;
	}
	sub = arr_from_vec(forb, nforb);
	if (!sub || aik_json_obj_put(bo, "forbidden", sub)) {
		aik_json_free(sub);
		goto oom;
	}
	sub = arr_from_vec(deliv, ndeliv);
	if (!sub || aik_json_obj_put(bo, "deliverables", sub)) {
		aik_json_free(sub);
		goto oom;
	}
	sub = arr_from_vec(acc, nacc);
	if (!sub || aik_json_obj_put(bo, "acceptance", sub)) {
		aik_json_free(sub);
		goto oom;
	}
	sub = arr_from_vec(selfc, nselfc);
	if (!sub || aik_json_obj_put(bo, "selfcheck", sub)) {
		aik_json_free(sub);
		goto oom;
	}
	if ((auth_note && aik_json_obj_put(bo, "auth_note",
					   aik_json_new_str(auth_note))) ||
	    (budget_txt && aik_json_obj_put(bo, "budget",
					    aik_json_new_str(budget_txt))) ||
	    (context && aik_json_obj_put(bo, "context",
					 aik_json_new_str(context))) ||
	    aik_json_obj_put(bo, "rework_max",
			     aik_json_new_int(rework_max)))
		goto oom;
	if (aik_json_dump(bo, &brief_txt, &bl) != 0)
		goto oom;
	aik_json_free(bo);
	bo = NULL;

	/* 任务书渲染（发给 `occ -p` 的指令文本；子进程另经
	 * OCC_TASK_RESULT_FILE 收报告） */
	sb_puts(&prompt, "【子智能体任务书（brief）】\n");
	sb_printf(&prompt, "目标：%s\n", goal);
	sb_puts(&prompt, "授权文件集（独占声明，只许改这些文件）：\n");
	for (i = 0; i < nfs; i++)
		sb_printf(&prompt, " %zu. %s\n", i + 1, fs_abs[i]);
	sb_puts(&prompt, "禁改清单：\n");
	sb_list(&prompt, forb, nforb, "（无）\n");
	sb_puts(&prompt, "交付物：\n");
	sb_list(&prompt, deliv, ndeliv, "（见验收标准）\n");
	sb_puts(&prompt, "验收标准：\n");
	sb_list(&prompt, acc, nacc, "（见目标与交付物）\n");
	sb_puts(&prompt, "自检清单（完成前逐条自查）：\n");
	sb_list(&prompt, selfc, nselfc, "（无）\n");
	if (auth_note && auth_note[0])
		sb_printf(&prompt, "授权说明：%s\n", auth_note);
	if (wall_ms > 0 || max_tokens > 0) {
		sb_puts(&prompt, "预算：");
		if (wall_ms > 0)
			sb_printf(&prompt, "墙钟上限 %lld ms", wall_ms);
		if (wall_ms > 0 && max_tokens > 0)
			sb_puts(&prompt, "；");
		if (max_tokens > 0)
			sb_printf(&prompt, "token 上限 %lld"
				  "（累计输入+输出超限即熔断取消）",
				  max_tokens);
		sb_puts(&prompt, "\n");
	}
	if (context && context[0])
		sb_printf(&prompt, "必要上下文：%s\n", context);
	sb_printf(&prompt, "回炉上限：%lld 次\n", rework_max);
	sb_puts(&prompt, "报告要求：完成后把最终报告写入环境变量 "
		OCC_ORCH_RESULT_ENV " 指向的文件，并在标准输出打印一行完成"
		"摘要。报告须含 # VERDICT 表（| criterion | result | "
		"evidence | self | 固定表头，逐条验收标准一行，result="
		"pass/fail，evidence 用 file:/md5:/contains:/exit: 机检令牌"
		"——验收环逐条机检，无表或自由文本证据不采信）。\n");
	if (prompt.oom) {
		sb_free(&prompt);
		goto oom_soft;
	}
	sb_printf(&prompt, "——brief_json 原文（机器可读）：%s\n",
		  brief_txt ? brief_txt : "{}");

	/* 派发（走 orch 闸：并发 2+退避+文件集互斥） */
	if (prompt_len && prompt.buf)
		*prompt_len = (long long)strlen(prompt.buf);
	memset(&so, 0, sizeof(so));
	so.prompt = prompt.buf;
	so.parent_session = ctx->session_id;
	so.title = goal;
	so.fileset = (const char *const *)fs_abs;
	so.nfileset = nfs;
	so.timeout_ms = wall_ms;
	so.workdir = ctx->workdir;
	so.env = task_plan_env(ctx);	/* B2 §4.3：plan 子代理继承 */
	so.rework_max = (int)rework_max;	/* R1：brief 覆写透传（缺省
						 * 2 亦显式传——occ_task
						 * 行与 brief_json 恒一致） */
	so.max_tokens = max_tokens;	/* E7：预算熔断（0=不设限） */
	rc = occ_orch_spawn((occ_orch *)ctx->orch, &so, &c, err, sizeof(err));
	sb_free(&prompt);
	if (rc != OCC_ORCH_OK) {
		if (orch_rc)
			*orch_rc = rc;
		spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
			      selfc, nselfc, fs_abs, nfs, budget_txt,
			      brief_txt);
		return jerr(o, spawn_code(rc), "%s", err);
	}
	/* 成功输出（robj/rf：fileset 数组最后挂入——失败面无双 free） */
	{
		aik_json *robj = aik_json_new_obj();
		aik_json *rf = aik_json_new_arr();
		int okk = robj && rf;

		for (i = 0; okk && i < nfs; i++)
			okk = aik_json_arr_push(rf,
						aik_json_new_str(fs_abs[i])) == 0;
		okk = okk &&
		      aik_json_obj_put(robj, "ok",
				       aik_json_new_bool(1)) == 0 &&
		      aik_json_obj_put(robj, "action",
				       aik_json_new_str("spawn")) == 0 &&
		      aik_json_obj_put(robj, "task_id", aik_json_new_str(
				occ_orch_child_task(c))) == 0 &&
		      aik_json_obj_put(robj, "session_id", aik_json_new_str(
				occ_orch_child_session(c))) == 0 &&
		      aik_json_obj_put(robj, "pid", aik_json_new_int(
				occ_orch_child_pid(c))) == 0 &&
		      aik_json_obj_put(robj, "result_file",
				       aik_json_new_str(occ_orch_result_path(
					(occ_orch *)ctx->orch,
					occ_orch_child_task(c)))) == 0 &&
		      aik_json_obj_put(robj, "rework_max",
				       aik_json_new_int(rework_max)) == 0;
		if (okk && max_tokens > 0)	/* E7：预算上限回显（缺省略） */
			okk = aik_json_obj_put(robj, "max_tokens",
					       aik_json_new_int(max_tokens)) == 0;
		if (!okk || aik_json_obj_put(robj, "fileset", rf) != 0) {
			aik_json_free(rf);	/* 未挂入（或挂失败）才独释 */
			aik_json_free(robj);
			goto oom_soft;
		}
		{
			int r2 = jout(o, robj);

			aik_json_free(robj);
			spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc,
				      selfc, nselfc, fs_abs, nfs, budget_txt,
				      brief_txt);
			return r2;
		}
	}
oom:
	if (bo)
		aik_json_free(bo);
	sb_free(&prompt);
oom_soft:
	spawn_cleanup(forb, nforb, deliv, ndeliv, acc, nacc, selfc, nselfc,
		      fs_abs, nfs, budget_txt, brief_txt);
	return jerr(o, NULL, L_("task spawn 组装失败（oom）"));
}

static int task_status(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *tid = args_str(a, "task_id");
	occ_orch_child *c;
	occ_task_row trow;
	char dbuf[256];
	aik_json *obj;

	if (!tid || !tid[0])
		return jerr(o, NULL, L_("status 缺少参数 task_id"));
	if (!ctx->orch || !ctx->db)
		return jerr(o, NULL, L_("编排未启用（orch 运行时/库缺失）——task 工具不可用"));
	c = occ_orch_find_task((occ_orch *)ctx->orch, tid);
	if (c) {
		obj = aik_json_new_obj();
		if (!obj || aik_json_obj_put(obj, "ok",
					     aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "action",
				     aik_json_new_str("status")) ||
		    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
		    aik_json_obj_put(obj, "state",
				     aik_json_new_str("running")) ||
		    aik_json_obj_put(obj, "pid",
				     aik_json_new_int(occ_orch_child_pid(c))) ||
		    aik_json_obj_put(obj, "session_id",
				     aik_json_new_str(occ_orch_child_session(c)))) {
			aik_json_free(obj);
			return jerr(o, NULL, L_("status 结果组装失败（oom）"));
		}
		/* E7：budget 段（活表路也带账面——在跑期间为最近落账值） */
		if (occ_task_get(ctx->db, tid, &trow, NULL, 0) == 1) {
			budget_put(obj, ctx->db, &trow);
			occ_task_row_free(&trow);
		}
		{
			int r = jout(o, obj);

			aik_json_free(obj);
			return r;
		}
	}
	{
		int g = occ_task_get(ctx->db, tid, &trow, dbuf, sizeof(dbuf));

		if (g != 1) {
			return jerr(o, NULL, L_("任务 %s 不存在（活表与任务库均无）"), tid);
		}
		obj = aik_json_new_obj();
		if (!obj || aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "action",
				     aik_json_new_str("status")) ||
		    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
		    aik_json_obj_put(obj, "state",
				     aik_json_new_str(trow.status)) ||
		    aik_json_obj_put(obj, "child_session",
				     aik_json_new_str(trow.child_session)) ||
		    aik_json_obj_put(obj, "rework_count",
				     aik_json_new_int(trow.rework_count)) ||
		    aik_json_obj_put(obj, "rework_max",
				     aik_json_new_int(trow.rework_max))) {
			occ_task_row_free(&trow);
			aik_json_free(obj);
			return jerr(o, NULL, L_("status 结果组装失败（oom）"));
		}
		budget_put(obj, ctx->db, &trow);	/* E7：budget 段 */
		{
			int r = jout(o, obj);

			aik_json_free(obj);
			occ_task_row_free(&trow);
			return r;
		}
	}
}

static int task_wait(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *tid = args_str(a, "task_id");
	long long tmo = args_int(a, "timeout_ms", 2000);
	long long t0, elapsed;
	occ_orch_child *c;
	occ_orch_result r;
	occ_task_row trow;
	char dbuf[256];
	aik_json *obj;

	if (!tid || !tid[0])
		return jerr(o, NULL, L_("wait 缺少参数 task_id"));
	if (tmo < 100)
		tmo = 100;
	if (tmo > OCC_TASK_WAIT_MAX_MS)
		tmo = OCC_TASK_WAIT_MAX_MS;	/* 主进程不死等 */
	if (!ctx->orch || !ctx->db)
		return jerr(o, NULL, L_("编排未启用（orch 运行时/库缺失）——task 工具不可用"));
	c = occ_orch_find_task((occ_orch *)ctx->orch, tid);
	if (c) {
		int done = 0;

		t0 = occ_monotonic_ms();
		while (occ_monotonic_ms() - t0 < tmo) {
			if (occ_orch_poll(c, &r) == 1) {
				done = 1;
				break;
			}
			{
				struct timespec ts = { 0, 20 * 1000 * 1000 };

				nanosleep(&ts, NULL);
			}
		}
		elapsed = occ_monotonic_ms() - t0;
		if (!done) {
			obj = aik_json_new_obj();
			if (!obj || aik_json_obj_put(obj, "ok",
						     aik_json_new_bool(1)) ||
			    aik_json_obj_put(obj, "action",
					     aik_json_new_str("wait")) ||
			    aik_json_obj_put(obj, "task_id",
					     aik_json_new_str(tid)) ||
			    aik_json_obj_put(obj, "done",
					     aik_json_new_bool(0)) ||
			    aik_json_obj_put(obj, "pid",
					     aik_json_new_int(
						occ_orch_child_pid(c))) ||
			    aik_json_obj_put(obj, "waited_ms",
					     aik_json_new_int(elapsed))) {
				aik_json_free(obj);
				return jerr(o, NULL, L_("wait 结果组装失败（oom）"));
			}
			{
				int rr = jout(o, obj);

				aik_json_free(obj);
				return rr;
			}
		}
		/* 终局：终局摘要 + 任务面落点 */
		{
			const char *ts = "in_review";

			if (occ_task_get(ctx->db, tid, &trow, dbuf,
					 sizeof(dbuf)) == 1) {
				snprintf(dbuf, sizeof(dbuf), "%s", trow.status);
				ts = dbuf;
				occ_task_row_free(&trow);
			}
			obj = aik_json_new_obj();
			if (!obj ||
			    aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
			    aik_json_obj_put(obj, "action",
					     aik_json_new_str("wait")) ||
			    aik_json_obj_put(obj, "task_id",
					     aik_json_new_str(tid)) ||
			    aik_json_obj_put(obj, "done",
					     aik_json_new_bool(1)) ||
			    aik_json_obj_put(obj, "end", aik_json_new_str(
					r.end == OCC_ORCH_END_EXIT ? "exit" :
					r.end == OCC_ORCH_END_SIGNAL ? "signal" :
					r.end == OCC_ORCH_END_CANCELLED ?
					"cancelled" : "timeout")) ||
			    aik_json_obj_put(obj, "exit_code",
					     aik_json_new_int(r.exit_code)) ||
			    aik_json_obj_put(obj, "dur_ms",
					     aik_json_new_int(r.dur_ms)) ||
			    aik_json_obj_put(obj, "reviewed",
					     aik_json_new_bool(r.reviewed)) ||
			    aik_json_obj_put(obj, "task_state",
					     aik_json_new_str(ts))) {
				aik_json_free(obj);
				occ_orch_result_free(&r);
				return jerr(o, NULL, L_("wait 结果组装失败（oom）"));
			}
			{
				int rr = jout(o, obj);

				aik_json_free(obj);
				occ_orch_result_free(&r);
				return rr;
			}
		}
	}
	/* 不在活表：查任务面（已终局）或不存在 */
	{
		int g = occ_task_get(ctx->db, tid, &trow, dbuf, sizeof(dbuf));

		if (g != 1)
			return jerr(o, NULL, L_("任务 %s 不存在（活表与任务库均无）"), tid);
		obj = aik_json_new_obj();
		if (!obj || aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "action",
				     aik_json_new_str("wait")) ||
		    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
		    aik_json_obj_put(obj, "done", aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "task_state",
				     aik_json_new_str(trow.status))) {
			occ_task_row_free(&trow);
			aik_json_free(obj);
			return jerr(o, NULL, L_("wait 结果组装失败（oom）"));
		}
		{
			int rr = jout(o, obj);

			aik_json_free(obj);
			occ_task_row_free(&trow);
			return rr;
		}
	}
}

/*
 * result_path_resolve - E10③：结果文件路径跨进程恢复。运行时注册表
 * （进程私有，进程死即失）miss 时查任务事件流 kind='result_file' 兜底
 * （spawn 时持久化落库的登记；回炉再派多条取最近一条；payload=
 * {"path":"…"}）。活表命中或无事件 → 返回活表值（可 NULL/空）。
 * 命中兜底时路径写入调用方缓冲 out 并返回 out。
 */
static const char *result_path_resolve(occ_orch *o, occ_db *db,
				       const char *tid,
				       char *out, size_t outlen)
{
	const char *rp = occ_orch_result_path(o, tid);
	occ_task_event_row *evs = NULL;
	size_t nevs = 0, i;
	char pj[384], perr[64];
	aik_json *v;

	if ((rp && rp[0]) || !db || !tid || !tid[0] || !out || !outlen)
		return rp;
	pj[0] = '\0';
	if (occ_task_events(db, tid, &evs, &nevs, NULL, 0) != 0)
		return rp;
	for (i = 0; i < nevs; i++)
		if (!strcmp(evs[i].kind, OCC_TASK_EV_RESULT_FILE) &&
		    evs[i].payload_json && evs[i].payload_json[0])
			snprintf(pj, sizeof(pj), "%s", evs[i].payload_json);
	occ_task_event_rows_free(evs, nevs);
	if (!pj[0])
		return rp;
	v = aik_json_parse(pj, strlen(pj), perr, sizeof(perr));
	if (v) {
		const char *p = aik_json_str(aik_json_get(v, "path"));

		if (p && p[0])
			snprintf(out, outlen, "%s", p);
		aik_json_free(v);
	}
	return out[0] ? out : rp;
}

static int task_read_result(const occ_tool_ctx *ctx, occ_args *a,
			    occ_obuf *o)
{
	const char *tid = args_str(a, "task_id");
	const char *rp;
	char *report = NULL;
	occ_task_row trow;
	occ_task_event_row *evs = NULL;
	size_t nevs = 0, i;
	const char *last_payload = NULL;
	const char *last_mv = NULL;
	char dbuf[256];
	char rbuf[384];
	aik_json *obj;

	if (!tid || !tid[0])
		return jerr(o, NULL, L_("read_result 缺少参数 task_id"));
	if (!ctx->orch || !ctx->db)
		return jerr(o, NULL, L_("编排未启用（orch 运行时/库缺失）——task 工具不可用"));
	if (occ_task_get(ctx->db, tid, &trow, dbuf, sizeof(dbuf)) != 1)
		return jerr(o, NULL, L_("任务 %s 不存在"), tid);
	/* 结果文件：运行时注册表 → E10③ 事件流兜底（派发进程死后
	 * 跨进程恢复——任务仍可 read_result/return 验收） */
	rbuf[0] = '\0';
	rp = result_path_resolve((occ_orch *)ctx->orch, ctx->db, tid,
				 rbuf, sizeof(rbuf));
	if (rp && rp[0]) {
		/* 间接读面：结果文件路径来自运行时注册表与任务事件流兜底
		 * （不经模型直接参数——事件里若有任意路径，这里就是绕过
		 * 读面名单的读手）。打开前过读面名单：归一不出来=看不清，
		 * 与命中一样 fail-closed 拒绝（不再放行读原文——安全相关
		 * 的默认是拒绝）；命中即拒：不读文件、回话不带内容，一行
		 * DENY/protected 审计。读的就是归一后的绝对路径——门前判
		 * 的和打开的是同一路径（相对写法按会话工作目录归一；旧码
		 * 判归一路、读原串，相对路径在判与读之间落点可以不同）。
		 * 打开后再按 /proc/self/fd 真实路径复核一次（时间窗兜底，
		 * 命中同口径拒绝）。归一按会话工作目录（resolve_arg_path/
		 * ctx_cwd——注册表/事件里的路径以派发方视角落地）；与
		 * review/orch 的共用入口 occ_read_rel_denied（进程 cwd 口
		 * 径）不同 base，故不经那个入口。缓冲按
		 * OCC_RESOLVE_PATH_MAX（occ_resolve_path 对放不下诚实失
		 * 败，绝不截断）。 */
		char rabs[OCC_RESOLVE_PATH_MAX];
		int fd_deny = 0;

		if (resolve_arg_path(ctx, rp, rabs, sizeof(rabs)) != 0) {
			/* 归一不出来=看不清：不读。拒绝明细分开说——放不
			 * 下/解析不出来不是命中名单，不冒充命中、不落
			 * DENY/protected 审计（与共用入口的口径一致）。 */
			occ_task_row_free(&trow);
			return jerr(o, NULL, "%s%.80s",
				    L_("read_result 结果文件路径无法归一（解析不出来或归一后放不下）——不读取："),
				    rp);
		}
		if (occ_read_denied(rabs)) {
			occ_task_row_free(&trow);
			occ_audit_deny_protected(OCC_T_TASK, NULL);
			/* 人话回话只报拒绝与路径，不带文件内容（与三件只读
			 * 工具的门前面同口径）。 */
			return jerr(o, NULL, "%s%s",
				    L_("read_result 结果文件路径命中只读拒绝面（AI 凭据、审计账本、桌面席位令牌、桥接凭据、系统口令/私钥、会话库）——不读取："),
				    rabs);
		}
		report = read_file_head(rabs, 4096, &fd_deny);
		if (fd_deny) {
			occ_task_row_free(&trow);
			occ_audit_deny_protected(OCC_T_TASK, NULL);
			return jerr(o, NULL, "%s%s",
				    L_("read_result 结果文件路径命中只读拒绝面（AI 凭据、审计账本、桌面席位令牌、桥接凭据、系统口令/私钥、会话库）——不读取："),
				    rabs);
		}
	}
	/* 终局 result 事件摘要（E2 collect 落的 end/exit_code/stdout_path）
	 * + E4 机械预判（occ_review_prenote 落的 machine_verdict 事件） */
	if (occ_task_events(ctx->db, tid, &evs, &nevs, NULL, 0) == 0) {
		for (i = 0; i < nevs; i++)
			if (evs[i].payload_json) {
				if (!strcmp(evs[i].kind, OCC_TASK_EV_RESULT))
					last_payload = evs[i].payload_json;
				else if (!strcmp(evs[i].kind,
						 OCC_TASK_EV_RETURN) &&
					 strstr(evs[i].payload_json,
						"\"machine_verdict\""))
					last_mv = evs[i].payload_json;
			}
	}
	obj = aik_json_new_obj();
	if (!obj || aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
	    aik_json_obj_put(obj, "action",
			     aik_json_new_str("read_result")) ||
	    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
	    aik_json_obj_put(obj, "task_state",
			     aik_json_new_str(trow.status)) ||
	    aik_json_obj_put(obj, "result_file",
			     rp && rp[0] ? aik_json_new_str(rp) :
					   aik_json_new_null()) ||
	    aik_json_obj_put(obj, "report",
			     report ? aik_json_new_str(report) :
				      aik_json_new_null()) ||
	    aik_json_obj_put(obj, "result_event",
			     last_payload ? aik_json_new_str(last_payload) :
					    aik_json_new_null()) ||
	    aik_json_obj_put(obj, "machine_verdict",
			     last_mv ? aik_json_new_str(last_mv) :
				       aik_json_new_null())) {
		occ_task_row_free(&trow);
		occ_task_event_rows_free(evs, nevs);
		aik_json_free(obj);
		free(report);
		return jerr(o, NULL, L_("read_result 结果组装失败（oom）"));
	}
	budget_put(obj, ctx->db, &trow);	/* E7：budget 段（显示参考） */
	{
		int r = jout(o, obj);

		aik_json_free(obj);
		occ_task_row_free(&trow);
		occ_task_event_rows_free(evs, nevs);
		free(report);
		return r;
	}
}

/*
 * task_return - E4 升级：从「note 最小实现」走验收环（§4）。
 *   in_review 态：occ_review_run 机械判（verdict 表逐行+文件在场+
 *   md5 对照+断言行+退出码——判据表见 review.c 头注）→ 三路
 *   （done/rework+整改词/escalated+升级词）；judge 表态 pass 仅在
 *   机械判通过后生效（机械判 fail 强制回炉——防转述验收，报告自称
 *   完成不采信）。其余状态（未终局/已结项）保持 E3 note 语义
 *   （只记表态不动状态机，recorded 如实回显）。
 */
static int task_return(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *tid = args_str(a, "task_id");
	const char *verdict = args_str(a, "verdict");
	const aik_json *passj;
	occ_task_row trow;
	char dbuf[256], stbuf[24];
	char *distill_txt = NULL;	/* E5：蒸馏文（done 时） */
	aik_json *pj, *obj;

	if (!tid || !tid[0])
		return jerr(o, NULL, L_("return 缺少参数 task_id"));
	if (!verdict || !verdict[0])
		return jerr(o, NULL, L_("return 缺少参数 verdict（对结果的表态：通过与否/差距/依据）"));
	if (!ctx->orch || !ctx->db)
		return jerr(o, NULL, L_("编排未启用（orch 运行时/库缺失）——task 工具不可用"));
	if (occ_task_get(ctx->db, tid, &trow, dbuf, sizeof(dbuf)) != 1) {
		return jerr(o, NULL, L_("任务 %s 不存在"), tid);
	}
	snprintf(stbuf, sizeof(stbuf), "%s", trow.status);
	if (!strcmp(trow.status, OCC_TASK_ST_IN_REVIEW)) {
		/* E4 验收环：机械判 → 三路（judge.pass 仅机械判过后生效） */
		occ_review_opts ro;
		occ_review_verdict rv;
		char brief[OCC_RV_BRIEF_MAX];
		char state[24];
		char rbuf[384];
		int jpass = 1;

		passj = a->root ? aik_json_get(a->root, "pass") : NULL;
		if (passj) {
			if (aik_json_typeof(passj) != AIK_JSON_BOOL)
				return jerr(o, NULL, L_("return 参数 pass 须为布尔（表态位：机械判通过后生效）"));
			jpass = aik_json_bool(passj);
		} else if (strstr(verdict, "不通过") ||
			   strstr(verdict, "不认可") ||
			   strstr(verdict, "拒绝") ||
			   strncasecmp(verdict, "fail", 4) == 0) {
			jpass = 0;	/* 表态文本兜底推断（显式 pass 优先） */
		}
		memset(&ro, 0, sizeof(ro));
		/* E10③：机械判的结果文件同走注册表→事件流兜底（跨进程
		 * 恢复后 return 验收环仍可读到报告） */
		rbuf[0] = '\0';
		ro.result_path = result_path_resolve(
			(occ_orch *)ctx->orch, ctx->db, tid, rbuf,
			sizeof(rbuf));
		ro.base_dir = ctx->workdir;
		ro.judge_note = verdict;
		ro.judge_pass = jpass;
		occ_task_row_free(&trow);
		if (occ_review_run(ctx->db, tid, &ro, &rv, brief,
				   sizeof(brief), state, sizeof(state),
				   dbuf, sizeof(dbuf)) != 0)
			return jerr(o, NULL, L_("return 验收环失败：%s"), dbuf[0] ? dbuf : L_("库错"));
		/* E5 闸1+蒸馏：验收通过 → 子会话蒸馏归档 + 主会话请求
		 * 回合收口压缩（defer；force 语义=任务完成触发闸） */
		distill_txt = !strcmp(state, OCC_TASK_ST_DONE) ?
			occ_orch_distill(ctx->db, tid) : NULL;
		if (!strcmp(state, OCC_TASK_ST_DONE))
			occ_ac_request_compact();
		obj = aik_json_new_obj();
		if (!obj ||
		    aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "action",
				     aik_json_new_str("return")) ||
		    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
		    aik_json_obj_put(obj, "event",
				     aik_json_new_str("return")) ||
		    aik_json_obj_put(obj, "recorded",
				     aik_json_new_bool(1)) ||
		    aik_json_obj_put(obj, "state", aik_json_new_str(state)) ||
		    aik_json_obj_put(obj, "machine_pass",
				     aik_json_new_bool(rv.pass)) ||
		    aik_json_obj_put(obj, "judge_pass",
				     aik_json_new_bool(jpass)) ||
		    aik_json_obj_put(obj, "forced_fail",
				     aik_json_new_bool(!rv.pass)) ||
		    aik_json_obj_put(obj, "n_hit",
				     aik_json_new_int(rv.n_hit)) ||
		    aik_json_obj_put(obj, "rework_brief",
				     brief[0] ? aik_json_new_str(brief) :
						aik_json_new_null())) {
			aik_json_free(obj);
			free(distill_txt);
			return jerr(o, NULL, L_("return 结果组装失败（oom）"));
		}
		if (distill_txt) {
			/* 蒸馏实体清单随工具结果进主上下文（两级蒸馏第二级） */
			int pr = aik_json_obj_put(obj, "distill",
						  aik_json_new_str(
							  distill_txt));

			if (pr) {
				aik_json_free(obj);
				free(distill_txt);
				return jerr(o, NULL, L_("return 结果组装失败（oom）"));
			}
		}
		free(distill_txt);
		{
			int r = jout(o, obj);

			aik_json_free(obj);
			return r;
		}
	}
	occ_task_row_free(&trow);
	/* 非 in_review（未终局/已结项）：E3 note 语义保留（只记表态） */
	pj = aik_json_new_obj();
	if (!pj || aik_json_obj_put(pj, "action",
				    aik_json_new_str("return")) ||
	    aik_json_obj_put(pj, "verdict", aik_json_new_str(verdict))) {
		aik_json_free(pj);
		return jerr(o, NULL, L_("return 事件组装失败（oom）"));
	}
	{
		char *txt = NULL;
		size_t tl = 0;
		int rc;

		if (aik_json_dump(pj, &txt, &tl) != 0 || !txt) {
			aik_json_free(pj);
			return jerr(o, NULL, L_("return 事件组装失败（oom）"));
		}
		aik_json_free(pj);
		rc = occ_task_note(ctx->db, tid, txt, dbuf, sizeof(dbuf));
		free(txt);
		if (rc != 0)
			return jerr(o, NULL, L_("return 记录失败：%s"), dbuf[0] ? dbuf : L_("任务不存在或库错"));
	}
	obj = aik_json_new_obj();
	if (!obj || aik_json_obj_put(obj, "ok", aik_json_new_bool(1)) ||
	    aik_json_obj_put(obj, "action",
			     aik_json_new_str("return")) ||
	    aik_json_obj_put(obj, "task_id", aik_json_new_str(tid)) ||
	    aik_json_obj_put(obj, "event", aik_json_new_str("return")) ||
	    aik_json_obj_put(obj, "recorded", aik_json_new_bool(1)) ||
	    aik_json_obj_put(obj, "state",
			     aik_json_new_str(stbuf))) {
		aik_json_free(obj);
		return jerr(o, NULL, L_("return 结果组装失败（oom）"));
	}
	{
		int r = jout(o, obj);

		aik_json_free(obj);
		return r;
	}
}

/* E6 第八工具实现（SCHEMA/声明在前部 TOOLS_ORCH 区） */
static int tool_recall(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *query = args_str(a, "query");
	const char *layer = args_str(a, "layer");
	char lay[160];
	char *blk;

	(void)ctx;
	if (!query || !query[0])
		return jerr(o, NULL, L_("recall 缺少参数 query"));
	if (layer && layer[0])
		snprintf(lay, sizeof(lay), "%.150s", layer);
	else
		lay[0] = '\0';
	blk = occ_sme_lookup_ex(query, lay[0] ? lay : NULL);
	if (!blk)
		return jerr(o, NULL, L_("recall：无命中（或记忆服务不可达）"));
	occ_ob_printf(o, "%s", blk);
	free(blk);
	return 0;
}

static int tool_task(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *action;

	if (a->bad)
		return jerr(o, NULL, L_("task 参数不是合法 JSON（拒绝执行——请给出合法 JSON 参数）"));
	action = args_str(a, "action");
	if (!action || !action[0])
		return jerr(o, NULL, L_("task 缺少参数 action（spawn/status/wait/read_result/return）"));
	if (!strcmp(action, "spawn")) {
		long long plen = 0;
		int orc = 0;
		int rc = task_spawn(ctx, a, o, &plen, &orc);

		/* B5.3 §4.4：每次派发落一行 task 审计（ALLOW/DENY+reason） */
		task_audit_spawn(ctx, a, rc, plen, orc);
		return rc;
	}
	if (!strcmp(action, "status"))
		return task_status(ctx, a, o);
	if (!strcmp(action, "wait"))
		return task_wait(ctx, a, o);
	if (!strcmp(action, "read_result"))
		return task_read_result(ctx, a, o);
	if (!strcmp(action, "return")) {
		int rc = task_return(ctx, a, o);

		/* B5.3 §4.4：验收收口单独一行 tool=task-return */
		task_audit_return(ctx, a, rc);
		return rc;
	}
	return jerr(o, NULL, L_("未知 action「%s」（可用：spawn/status/wait/read_result/return）"), action);
}

/* ---- 快照 stage ---- */

/*
 * b2 mangle 修复：'%'→%25、'/'→%2f、'.'→%2e 百分比编码（单射，单遍
 * 左到右可安全反解）。b1 的 '/'→'_' 使 /tmp/a_b 与 /tmp/a/b 碰撞同名
 * ——同消息两次写这类路径时快照互相覆盖、undo 会恢复错文件（b2 勘察
 * 发现，报告在案）。'.' 必须编码：否则名为 x.ABSENT 的文件快照与
 * x 的墓碑条目同名不可分。b1 旧编码快照与新编码不兼容（b1 快照从未
 * 被消费，无负担）。
 */
void occ_snap_mangle(const char *abs, char *out, size_t outlen)
{
	size_t i, j = 0;

	for (i = 0; abs[i] && j + 6 < outlen; i++) {
		if (abs[i] == '%') {
			out[j++] = '%';
			out[j++] = '2';
			out[j++] = '5';
		} else if (abs[i] == '/') {
			out[j++] = '%';
			out[j++] = '2';
			out[j++] = 'f';
		} else if (abs[i] == '.') {
			out[j++] = '%';
			out[j++] = '2';
			out[j++] = 'e';
		} else {
			out[j++] = abs[i];
		}
	}
	out[j] = '\0';
}

/*
 * occ_snap_unmangle - occ_snap_mangle 的逆（单遍左到右 %XX 解码）。
 * mangle 是单射 ⇒ 逆映射良定。返回 0；outlen 不足截断（返回 -1）。
 * undo 扫描快照目录时把条目名还原为绝对路径。
 */
int occ_snap_unmangle(const char *mangled, char *out, size_t outlen)
{
	size_t i = 0, j = 0;

	if (!mangled || !out || !outlen)
		return -1;
	while (mangled[i]) {
		if (mangled[i] == '%' && mangled[i + 1] && mangled[i + 2]) {
			char hx[3] = { mangled[i + 1], mangled[i + 2], '\0' };
			char *end = NULL;
			long v = strtol(hx, &end, 16);

			if (end && *end == '\0' && j + 1 < outlen) {
				out[j++] = (char)v;
				i += 3;
				continue;
			}
		}
		if (j + 1 >= outlen)
			return -1;
		out[j++] = mangled[i++];
	}
	out[j] = '\0';
	return 0;
}

/* 快照根解析（参数显式 > OCC_SNAPROOT > ~/.occ/snapshots）；buf 静态
 * 或调用方缓冲均可——返回 NULL=无 HOME。b2 起 revert.c 复用。 */
const char *occ_snap_root(char *buf, size_t buflen)
{
	const char *env = getenv("OCC_SNAPROOT");
	const char *home;

	if (env && env[0])
		return env;
	home = getenv("HOME");
	if (!home)
		return NULL;
	if (snprintf(buf, buflen, "%s/.occ/snapshots", home) >= (int)buflen)
		return NULL;
	return buf;
}

/* ===================== C-P2a：config_write_network =====================
 * 目标恒为 <NETCFG_DIR>/70-static-<iface>.network（字典序先于出厂
 * 80-wired.network → systemd-networkd 首个匹配生效：静态覆盖 DHCP；
 * 删文件即回 DHCP）。NETCFG_DIR 可经 OCC_NETCFG_DIR 覆盖=测试沙盒
 * 钩子（OCC_CATALOG 同款惯例，出厂不设）。
 * write/remove 恒 W2（分类器裁定）；show 只读。 */

static const char *netcfg_dir(void)
{
	const char *e = getenv("OCC_NETCFG_DIR");

	return (e && e[0]) ? e : "/etc/systemd/network";
}

static int ip4_valid(const char *s)
{
	unsigned a, b, c, d;
	char extra;
	size_t i;

	if (!s || !*s)
		return 0;
	for (i = 0; s[i]; i++)
		if (!((s[i] >= '0' && s[i] <= '9') || s[i] == '.'))
			return 0;
	if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4)
		return 0;
	return a <= 255 && b <= 255 && c <= 255 && d <= 255;
}

static int cidr_valid(const char *s, char *ip, size_t ipcap, int *pfx)
{
	const char *slash;
	char pbuf[8];
	size_t pl;
	long v;
	char *end;

	if (!s)
		return 0;
	slash = strchr(s, '/');
	if (!slash || slash == s || !slash[1])
		return 0;
	pl = (size_t)(slash - s);
	if (pl == 0 || pl >= ipcap)
		return 0;
	memcpy(ip, s, pl);
	ip[pl] = '\0';
	if (!ip4_valid(ip))
		return 0;
	pl = strlen(slash + 1);
	if (pl < 1 || pl > 2)
		return 0;
	memcpy(pbuf, slash + 1, pl);
	pbuf[pl] = '\0';
	v = strtol(pbuf, &end, 10);
	if (*end || v < 0 || v > 32)
		return 0;
	*pfx = (int)v;
	return 1;
}

static int iface_valid(const char *s)
{
	size_t i, n;

	if (!s)
		return 0;
	n = strlen(s);
	if (n < 1 || n > 15)
		return 0;
	if (!((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z') ||
	      (s[0] >= '0' && s[0] <= '9')))
		return 0;
	for (i = 1; i < n; i++) {
		char c = s[i];

		if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
		      (c >= '0' && c <= '9') || c == '.' || c == '_' ||
		      c == '-'))
			return 0;
	}
	return 1;
}

/* dns 列表校验（逗号分隔 IPv4；空段拒绝） */
static int dns_valid(const char *s)
{
	char buf[256];
	char *tok, *save;
	size_t n;

	if (!s || !*s)
		return 0;
	n = strlen(s);
	if (n >= sizeof(buf))
		return 0;
	memcpy(buf, s, n + 1);
	for (tok = strtok_r(buf, ",", &save); tok;
	     tok = strtok_r(NULL, ",", &save)) {
		if (!ip4_valid(tok))
			return 0;
	}
	return 1;
}

/* 拼 .network 配置正文（写回前整块备好，交 writeback_write 原子落盘）。
 * 返回 0=OK（*len_out 为字节数）；-1=放不下（防御：dns 列表在 dns_valid
 * 里已限 256 字节，正常到不了这一步）。 */
static int netcfg_body(char *body, size_t cap, size_t *len_out,
		       const char *iface, const char *addr,
		       const char *gw, const char *dns)
{
	char dnsbuf[256];
	char *tok, *save;
	int bn;
	size_t bo;

	bn = snprintf(body, cap,
		      "# AIKernel 静态网络（config_write_network"
		      " 生成；删本文件即回 DHCP 出厂 80-wired）\n"
		      "[Match]\nName=%s\n\n[Network]\nAddress=%s\n",
		      iface, addr);
	if (bn < 0 || (size_t)bn >= cap)
		return -1;
	bo = (size_t)bn;
	if (gw && gw[0]) {
		bn = snprintf(body + bo, cap - bo, "Gateway=%s\n", gw);
		if (bn < 0 || (size_t)bn >= cap - bo)
			return -1;
		bo += (size_t)bn;
	}
	if (dns && dns[0]) {
		snprintf(dnsbuf, sizeof(dnsbuf), "%s", dns);
		for (tok = strtok_r(dnsbuf, ",", &save); tok;
		     tok = strtok_r(NULL, ",", &save)) {
			bn = snprintf(body + bo, cap - bo, "DNS=%s\n", tok);
			if (bn < 0 || (size_t)bn >= cap - bo)
				return -1;
			bo += (size_t)bn;
		}
	}
	*len_out = bo;
	return 0;
}

static int tool_netcfg(const occ_tool_ctx *ctx, occ_args *a, occ_obuf *o)
{
	const char *action = args_str(a, "action");
	const char *iface = args_str(a, "iface");
	const char *dir = netcfg_dir();

	if (!action || !action[0]) {
		occ_ob_puts(o, L_("ERROR: config_write_network 缺少 action（write/remove/show）"));
		return -1;
	}
	if (!strcmp(action, "show")) {
		DIR *d = opendir(dir);
		struct dirent *de;
		int found = 0;

		if (!d) {
			occ_ob_printf(o, L_("ERROR: 打开 %s 失败：%s"), dir, strerror(errno));
			return -1;
		}
		occ_ob_printf(o, L_("== %s 现存 .network 配置 =="), dir);
		while ((de = readdir(d)) != NULL) {
			char fp[600];
			char *buf;
			size_t n, i, ls, le;

			if (!strstr(de->d_name, ".network"))
				continue;
			if (iface && iface[0] &&
			    !strstr(de->d_name, iface))
				continue;
			snprintf(fp, sizeof(fp), "%s/%s", dir, de->d_name);
			/* 网配展示的读也过打开后的复核（audit_tool=本工具）：
			 * 展示目录里的条目可以是符号链接（或目录分量被换成
			 * 链接），打开后按 /proc/self/fd 的真实路径再判一次
			 * 名单，命中即跳过该件、不展示其内容（一行 DENY/
			 * protected 审计）。名单是凭据与审计类——展示域里的
			 * .network 配置本身不在名单上，接复核防的是「打开的
			 * 东西顺着链接落到名单件上」。 */
			if (read_whole(fp, 8192, &buf, &n, OCC_T_NETCFG) != 0)
				continue;
			found++;
			occ_ob_printf(o, "-- %s --", de->d_name);
			for (i = 0; i < n;) {
				/* 行窗 [ls,le) */
				ls = i;
				while (i < n && buf[i] != '\n')
					i++;
				le = i;
				if (i < n)
					i++;
				{
					size_t kl = (size_t)(le - ls);
					char save_ch = buf[le];

					buf[le] = '\0';
					if (buf[ls] != '#' &&
					    (strncmp(buf + ls, "Name=", 5) == 0 ||
					     strncmp(buf + ls, "Address=", 8) == 0 ||
					     strncmp(buf + ls, "Gateway=", 8) == 0 ||
					     strncmp(buf + ls, "DNS=", 4) == 0 ||
					     strncmp(buf + ls, "DHCP=", 5) == 0)) {
						if (kl > 100)
							buf[ls + 100] = '\0';
						occ_ob_printf(o, "  %s",
							      buf + ls);
					}
					buf[le] = save_ch;
				}
			}
			free(buf);
		}
		closedir(d);
		if (!found)
			occ_ob_puts(o, L_("（无匹配 .network 文件）"));
		return 0;
	}
	/* write/remove：iface 必填且严格校验（进文件名——拒绝路径花样） */
	if (!iface || !iface_valid(iface)) {
		occ_ob_puts(o, L_("ERROR: iface 非法（[A-Za-z0-9] 开头，[A-Za-z0-9._-]{1,15}，如 eth0/enp0s3）"));
		return -1;
	}
	{
		char path[512];
		char snapbuf[512];

		snprintf(path, sizeof(path), "%s/70-static-%s.network",
			 dir, iface);
		if (!strcmp(action, "remove")) {
			if (unlink(path) != 0) {
				if (errno == ENOENT) {
					occ_ob_printf(o, L_("%s 不存在（本就无静态配置）"), path);
					return 0;
				}
				occ_ob_printf(o, L_("ERROR: 删除 %s 失败：%s"), path, strerror(errno));
				return -1;
			}
			occ_ob_printf(o, L_("已删除 %s。回 DHCP 生效两步：networkctl reload && networkctl reconfigure %s"), path, iface);
			return 0;
		}
		if (strcmp(action, "write")) {
			occ_ob_printf(o, L_("ERROR: 未知 action「%s」（write/remove/show）"), action);
			return -1;
		}
		{
			const char *addr = args_str(a, "address");
			const char *gw = args_str(a, "gateway");
			const char *dns = args_str(a, "dns");
			char ip[48];
			int pfx;
			char body[4096];
			size_t bo;

			if (!addr || !cidr_valid(addr, ip, sizeof(ip),
						 &pfx)) {
				occ_ob_puts(o, L_("ERROR: address 非法（需 CIDR 如 192.168.1.10/24，掩码段 0-32）"));
				return -1;
			}
			if (gw && gw[0] && !ip4_valid(gw)) {
				occ_ob_puts(o, L_("ERROR: gateway 非法（IPv4 点分十进制）"));
				return -1;
			}
			if (dns && dns[0] && !dns_valid(dns)) {
				occ_ob_puts(o, L_("ERROR: dns 非法（逗号分隔 IPv4，如 223.5.5.5,1.1.1.1）"));
				return -1;
			}
			/* 快照 stage（undo 地基；与 write 工具同口径）。命中
			 * 打开后的复核=-2：快照取不到就不写（可撤回性优先），
			 * 这次写入整体拒绝。 */
			if (occ_snapshot_stage(ctx->db, ctx->snaproot,
					       ctx->session_id, ctx->msg_id,
					       path, snapbuf, sizeof(snapbuf),
					       OCC_T_NETCFG) == -2) {
				occ_ob_printf(o, L_("ERROR: %s 写前快照被拒（原文件命中只读拒绝面，快照取不到就不写）：%s"),
					      OCC_T_NETCFG, path);
				return -1;
			}
			/* 内容先拼进内存再交 writeback_write（同 write/edit
			 * 的写回：复核+临时文件+rename 原子落盘）。 */
			if (netcfg_body(body, sizeof(body), &bo, iface,
					addr, gw, dns)) {
				occ_ob_puts(o, L_("ERROR: 网络配置内容过长，未写入"));
				return -1;
			}
			if (writeback_write(o, OCC_T_NETCFG, path, body, bo))
				return -1;
			occ_ob_printf(o, L_("已写入 %s。生效两步（经 bash 执行）：networkctl reload && networkctl reconfigure %s；查看 networkctl status %s；撤销=action remove"), path, iface, iface);
		}
	}
	return 0;
}

int occ_snapshot_stage(occ_db *db, const char *snaproot,
		       const char *session_id, const char *msg_id,
		       const char *abs_path, char *buf, size_t buflen,
		       const char *audit_tool)
{
	char dir[4300], dst[12512], mangled[8192];
	char *data = NULL;
	size_t len = 0;
	FILE *f;
	const char *root = (snaproot && snaproot[0]) ? snaproot : NULL;
	static char defroot[512];

	if (!root) {
		root = occ_snap_root(defroot, sizeof(defroot));
		if (!root)
			return -1;
	}
	if (!session_id || !msg_id || !abs_path || abs_path[0] != '/')
		return -1;
	snprintf(dir, sizeof(dir), "%s/%s/%s", root, session_id, msg_id);
	if (mkdirs(dir)) {
		fprintf(stderr, "occ-snap: mkdir %s: %s\n", dir,
			strerror(errno));
		return -1;
	}
	occ_snap_mangle(abs_path, mangled, sizeof(mangled));
	snprintf(dst, sizeof(dst), "%s/%s", dir, mangled);
	if (buf)
		snprintf(buf, buflen, "%s", dst);
	/*
	 * b2 首见即定：同消息内同文件多次 write/edit 时保留最早快照
	 * （=该消息触及前的原状态）——undo 恢复目标是「进入该回合前」，
	 * 覆盖会把快照推进到中间态。recover 重放 write 也依赖此（不把
	 * 快照污染成已写入态）。内容与墓碑任一已存在即跳过。
	 * P-50：早退路径绝不做 manifest 落库——不给旧快照补锚（攻击者
	 * 若已改过旧快照内容，补录=给毒内容盖章；只锚本次亲手写的字节）。
	 */
	{
		char probe[12520];

		snprintf(probe, sizeof(probe), "%s", dst);
		if (!access(probe, F_OK))
			return 0;
		snprintf(probe, sizeof(probe), "%s.ABSENT", dst);
		if (!access(probe, F_OK))
			return 0;
	}
	/* 读原文件也过打开后的复核（audit_tool=调用方工具名）：门前守卫
	 * 判完到快照 open 之间路径分量可被换成指向受保护树的链接——命中
	 * 即拒绝并返回 -2，快照不取、也不落墓碑（调用方须就此放弃本次
	 * 写：快照是为了可撤回，取不到就不能写；更不能把受保护件内容收
	 * 进快照树）。EPERM 由 read_whole 的复核命中专用，与普通读失败
	 * （EACCES 等）区分开。 */
	if (read_whole(abs_path, 64 * 1024 * 1024, &data, &len, audit_tool)) {
		if (errno == EPERM)
			return -2;	/* 复核命中：快照不取（调用方拒绝写） */
		if (errno != ENOENT) {
			fprintf(stderr, "occ-snap: read %s: %s\n", abs_path,
				strerror(errno));
			return -1;
		}
		/* 原文件不存在：ABSENT 墓碑（b2 /undo 据此删除还原） */
		snprintf(dst, sizeof(dst), "%s/%s.ABSENT", dir, mangled);
		f = fopen(dst, "wb");
		if (!f)
			return -1;
		fputs("absent\n", f);
		fclose(f);
		/* P-49（B6 验收线）：墓碑同入完整性校验面——<墓碑>.sha256
		 * 与内容快照 sidecar 同款（undo/redo 消费侧 absent_verify：
		 * 规范形态直通，非规范须 sidecar 对上，否则拒收）。写失败
		 * 不阻断快照本体（退化为 legacy 规范形态校验）。 */
		{
			char hex[OCC_SHA256_HEX + 1];

			if (occ_sha256_hex("absent\n", 7, hex) == 0) {
				FILE *sf;
				char sp[12560];

				snprintf(sp, sizeof(sp), "%s.sha256", dst);
				sf = fopen(sp, "w");
				if (sf) {
					fprintf(sf, "%s\n", hex);
					fclose(sf);
				} else {
					fprintf(stderr, L_("occ-snap: sidecar 写失败（退化为无校验）：%s\n"), sp);
				}
				/* P-50：墓碑 manifest 落库（DB 外部锚——
				 * undo 消费侧对账；落库失败=退化为 legacy
				 * sidecar 校验，不阻断快照本体） */
				if (db) {
					char merr[192];

					if (occ_snap_put(db, msg_id, abs_path,
							 "absent", hex, merr,
							 sizeof(merr)))
						fprintf(stderr, L_("occ-snap: manifest 落库失败（退化为 legacy 校验）：%s\n"), merr);
				} else {
					fputs(L_("occ-snap: manifest 落库失败（退化为 legacy 校验）：无 DB 句柄\n"), stderr);
				}
			}
		}
		return 0;
	}
	f = fopen(dst, "wb");
	if (!f) {
		free(data);
		return -1;
	}
	if (len && fwrite(data, 1, len, f) != len) {
		fclose(f);
		free(data);
		return -1;
	}
	fclose(f);
	/* S-FINDING-01（S-TRACK §5）：快照完整性 sidecar——原内容摘要落
	 * <dst>.sha256（undo/redo 恢复前校验；sidecar 写失败不阻断快照
	 * 本体，stderr 警告=退化为 legacy 无校验语义）。ABSENT 墓碑的
	 * sidecar 在上面墓碑分支随写（P-49，同款语义）。 */
	{
		char hex[OCC_SHA256_HEX + 1];

		if (occ_sha256_hex(data, len, hex) == 0) {
			FILE *sf;
			char sp[12560];

			snprintf(sp, sizeof(sp), "%s.sha256", dst);
			sf = fopen(sp, "w");
			if (sf) {
				fprintf(sf, "%s\n", hex);
				fclose(sf);
			} else {
				fprintf(stderr, L_("occ-snap: sidecar 写失败（退化为无校验）：%s\n"), sp);
			}
			/* P-50：内容快照 manifest 落库（同墓碑分支——sidecar
			 * 与快照同目录=自证，DB 行才是对快照树无写权可用的
			 * 真锚；落库失败退化 legacy，不阻断快照本体） */
			if (db) {
				char merr[192];

				if (occ_snap_put(db, msg_id, abs_path, "snap",
						 hex, merr, sizeof(merr)))
					fprintf(stderr, L_("occ-snap: manifest 落库失败（退化为 legacy 校验）：%s\n"), merr);
			} else {
				fputs(L_("occ-snap: manifest 落库失败（退化为 legacy 校验）：无 DB 句柄\n"), stderr);
			}
		}
	}
	free(data);
	return 0;
}

/* ---- O-9/O-4（UX-O §2）：W2 分类与裁决 ---- */

/* 安全区前缀判定（workdir/$HOME 子树 + /tmp）；abs 已由
 * resolve_arg_path 归一（write/edit 执行面同源——零口径漂移）。 */
static int w2_path_safe(const occ_tool_ctx *ctx, const char *abs)
{
	char base[4096];
	const char *home = getenv("HOME");
	const char *wd = (ctx && ctx->workdir && ctx->workdir[0]) ?
		ctx->workdir : getcwd(base, sizeof(base));

	if (strstr(abs, ".."))
		return 0;	/* 偏执兜底：归一后不应残留 */
	if (wd && wd[0]) {
		size_t l = strlen(wd);

		if (!strncmp(abs, wd, l) &&
		    (abs[l] == '\0' || abs[l] == '/'))
			return 1;
	}
	if (home && home[0]) {
		size_t l = strlen(home);

		if (!strncmp(abs, home, l) &&
		    (abs[l] == '\0' || abs[l] == '/'))
			return 1;
	}
	if (!strcmp(abs, "/tmp") || !strncmp(abs, "/tmp/", 5))
		return 1;
	return 0;
}

static void w2_detail(char *detail, size_t dcap, const char *fmt,
		      const char *a1)
{
	if (detail && dcap)
		snprintf(detail, dcap, fmt, a1);
}

/* R1（2026-11-30 二轮）/R7（三轮）：词归一区间——剥词首
 * `('"` 反引号 $ < > { } !、词尾 )'"` 反引号 ; , & | { } !，再取
 * 最后一个 '/' 之后的基名（/bin/rm → rm；$(rm → rm；{rm → rm）。
 * 返回相对 s 的 [*bp,*ep)。所有命令位比较共用这一套（不再另写一份
 * basename/引号逻辑）。 */
static void w2_word_span(const char *s, size_t n, size_t *bp, size_t *ep)
{
	size_t b = 0, e = n, k;

	while (b < e && strchr("'\"`($<>{!}", s[b]))
		b++;
	while (e > b && strchr(";,&|()\"'`{}!", s[e - 1]))
		e--;
	k = e;
	while (k > b && s[k - 1] != '/')
		k--;
	*bp = k;
	*ep = e;
}

/* 完整词（到空白为止）归一后截进 tok（31B + NUL）；返回原始词长，
 * 调用方用 p + 返回值 定位其后参数。 */
static size_t w2_norm_word(const char *w, size_t wl, char *tok, size_t tcap)
{
	size_t b = 0, e = 0, n;

	w2_word_span(w, wl, &b, &e);
	n = e - b;
	if (n >= tcap)
		n = tcap - 1;
	if (n > 0)
		memcpy(tok, w + b, n);
	tok[n] = '\0';
	return wl;
}

/* O-21（P-52 刀1）：chmod 语义级命中——替代原「chmod 777」字面 strstr
 * （666/o+w 等全 family 不再漏）。前提=cmd 首个空白分隔 token 是 chmod；
 * 数字模式 [0-7]{3,4} 看 other-write 位（644/755 不命中）；符号模式
 * [ugoa]*[+-][rwxXst]+（单子句）：o/a/无前缀授 w 且 +/= 直判命中，
 * 授 x 且 + 时对 chmod 与模式 token 之后各非 '-' 参数逐个 stat——任一
 * 已存在且世界可写=两步等效 777（stat 全败/无 o+w 不命中）。u/g 档
 * 不命中。仅 libc 手写匹配（busybox 语境不引正则）。 */
static int w2_chmod_hit(const char *cmd, char *detail, size_t dcap)
{
	char buf[1024];
	char t120[128];
	char *tok[40];
	char *sp, *t;
	const char *p = cmd;
	const char *m;
	size_t hn = 0, wi = 0;
	int n = 0, i, mi = -1, others = 0, grant_w = 0, grant_x = 0;
	char op;

	if (strstr(cmd, "chmod 777")) {
		w2_detail(detail, dcap, "chmod 777（世界可写）", NULL);
		return 1;	/* 廉价兜底：字面命中直走（原 strstr 语义） */
	}
	/* 前提：首个空白分隔 token 归一后 == chmod（/bin/chmod 同判） */
	while (*p == ' ' || *p == '\t')
		p++;
	while (p[hn] && p[hn] != ' ' && p[hn] != '\t')
		hn++;
	{
		size_t hb = 0, he = 0;

		w2_word_span(p, hn, &hb, &he);
		if (he - hb != 5 || memcmp(p + hb, "chmod", 5) != 0)
			return 0;
	}
	/* 模式 token = chmod 之后首个非 '-' 开头参数（选项先行的惯序）；
	 * 继续收齐余下 token——两步绕过检测要对模式之后的文件参数 stat */
	snprintf(buf, sizeof(buf), "%s", cmd);
	for (t = strtok_r(buf, " \t", &sp); t && n < 40;
	     t = strtok_r(NULL, " \t", &sp)) {
		size_t tl = strlen(t);

		/* P-52 A6b 真机补（TC155）：`; echo $?` 类尾随标点会粘在
		 * 路径/模式 token 上——stat ENOENT→两步检测漏放。收 token
		 * 即剥首尾 ;,&|()"'
		 * 与反引号（引号包裹路径顺带受益） */
		while (tl > 0 && strchr(";,&|()\"'`", t[tl - 1]))
			t[--tl] = '\0';
		while (*t && strchr(";,&|()\"'`", *t))
			t++;
		if (!*t)
			continue;
		tok[n++] = t;
		if (n > 1 && t[0] != '-' && mi < 0)
			mi = n - 1;
	}
	if (mi < 0)
		return 0;
	m = tok[mi];
	snprintf(t120, sizeof(t120), "%.120s", cmd);
	/* 数字模式：3-4 位纯八进制 */
	if (strlen(m) >= 3 && strlen(m) <= 4) {
		int oct = 1, mode = 0;

		for (i = 0; m[i]; i++) {
			if (m[i] < '0' || m[i] > '7') {
				oct = 0;
				break;
			}
			mode = mode * 8 + (m[i] - '0');
		}
		if (oct) {
			if (mode & 0002) {
				w2_detail(detail, dcap,
					  "chmod 数字模式世界可写（%s）",
					  t120);
				return 1;
			}
			return 0;	/* 644/755 等：数字面干净收场 */
		}
	}
	/* 符号模式：对象前缀 [ugoa]* → 操作 [+-=] → 权限 [rwxXst]+ */
	while (m[wi] == 'u' || m[wi] == 'g' || m[wi] == 'o' ||
	       m[wi] == 'a') {
		if (m[wi] == 'o' || m[wi] == 'a')
			others = 1;
		wi++;
	}
	if (wi == 0)
		others = 1;			/* 无对象前缀=默认 a */
	op = m[wi];
	if (op != '+' && op != '-' && op != '=')
		return 0;
	for (i = 0; m[wi + 1 + i]; i++)
		if (!strchr("rwxXst", m[wi + 1 + i]))
			return 0;	/* 形态不符（非模式 token） */
	if (strchr(m + wi + 1, 'w'))
		grant_w = 1;
	if (strchr(m + wi + 1, 'x'))
		grant_x = 1;
	if (grant_w && others && (op == '+' || op == '=')) {
		w2_detail(detail, dcap, "chmod 符号模式授权他人可写", NULL);
		return 1;
	}
	if (grant_x && others && op == '+') {
		/* 两步绕过检测：+x 落在已世界可写文件上=等效 777 */
		for (i = mi + 1; i < n; i++) {
			struct stat st;

			if (tok[i][0] == '-')
				continue;
			if (stat(tok[i], &st) == 0 &&
			    (st.st_mode & S_IWOTH)) {
				w2_detail(detail, dcap,
					  "对已世界可写文件加执行位"
					  "（两步等效 777）", NULL);
				return 1;
			}
		}
	}
	return 0;
}

/* W2 命令表（按 shell 段首 token 查；段分隔见 w2_bash_hit） */
static const char *const w2_hard_cmds[] = {
	"mkfs", "fdisk", "sfdisk", "parted", "wipefs", "blockdev",
	"dd", "reboot", "shutdown", "poweroff", "halt", "init",
	"telinit", "swapon", "swapoff", "mount", "umount",
	"kill", "killall", "killall5", "pkill", "iptables", "nft",
	"chattr", NULL
};
static const char *const w2_sc_bad[] = {
	"stop", "disable", "mask", "kill", "isolate",
	"emergency", "rescue", NULL
};

/* B2（2026-11-30）：段首前缀——包装词不改命令语义，但会把真实危险
 * 命令挤出段首 token（`env A=1 rm -rf x` 旧实现只看 token=env）。
 * R6（三轮）：eval 同管（`eval "rm -rf x"`）。
 * `sudo` 不进表：w2_bash_hit 仍按整串拦（原口径不动）。 */
static const char *const w2_wrap_cmds[] = {
	"env", "command", "exec", "nohup", "time", "nice", "ionice",
	"stdbuf", "doas", "busybox", "eval", NULL
};

/* R5（三轮）：段首 shell 控制关键字——`if rm -rf x; then …`、`while …;
 * do …` 等结构里真实命令不是段首词。只跳段首词，不做全段替换；
 * `time` 在包装词表，不重复。 */
static const char *const w2_head_keywords[] = {
	"if", "then", "else", "elif", "fi", "do", "done", "while",
	"until", "for", "case", "esac", "function", "select", NULL
};

/* 包装词里「选项词 + 独立取值」的选项（nice -n 10 / ionice -c 2 /
 * stdbuf -o L / env -u NAME / doas -u root …）。不收值的 -i/-p/-v
 * 不进表（env -i / command -p / command -v），否则会把真命令名当
 * 取值吃掉（`env -i rm -rf x` 漏判）。 */
static const struct {
	const char *wrap;
	const char *opt;
} w2_wrap_valopts[] = {
	{ "env", "-u" }, { "env", "-C" }, { "env", "-S" },
	{ "env", "--unset" }, { "env", "--chdir" },
	{ "env", "--split-string" },
	{ "nice", "-n" }, { "nice", "--adjustment" },
	{ "ionice", "-c" }, { "ionice", "-n" }, { "ionice", "-p" },
	{ "ionice", "--class" }, { "ionice", "--classdata" },
	{ "ionice", "--pid" },
	{ "stdbuf", "-i" }, { "stdbuf", "-o" }, { "stdbuf", "-e" },
	{ "stdbuf", "--input" }, { "stdbuf", "--output" },
	{ "stdbuf", "--error" },
	{ "doas", "-u" }, { "doas", "-C" },
	{ "exec", "-a" },
	{ "time", "-o" }, { "time", "-f" }, { "time", "--output" },
	{ "time", "--format" },
	{ NULL, NULL }
};

/* 词是否等于 word（归一区间同 w2_word_span：剥首尾标点/取基名——
 * find -exec 与 xargs 的参数常带 {} / 引号 / 绝对路径）。 */
static int w2_word_eq(const char *s, size_t n, const char *word)
{
	size_t b = 0, e = 0, wl = strlen(word);

	w2_word_span(s, n, &b, &e);
	return e > b && e - b == wl && !strncmp(s + b, word, wl);
}

/* 归一后的词是否是 shell（R3/R4：内层命令提取入口） */
static int w2_word_is_shell(const char *s, size_t n)
{
	return w2_word_eq(s, n, "sh") || w2_word_eq(s, n, "bash") ||
	       w2_word_eq(s, n, "dash") || w2_word_eq(s, n, "zsh") ||
	       w2_word_eq(s, n, "ksh");
}

/* 剥段首前缀到真实命令位：循环跳 NAME=value 赋值词与包装词（含其
 * 选项词/已知选项取值）。返回段内命令位（可能指向 '\0'）。 */
static char *w2_skip_prefix(char *p)
{
	for (;;) {
		size_t wn = 0, i;
		int assign = 0;

		while (*p == ' ' || *p == '\t')
			p++;
		if (!*p)
			return p;
		while (p[wn] && p[wn] != ' ' && p[wn] != '\t')
			wn++;
		/* R5：段首纯标点词（{ } ( ) ! $ 等，归一后为空）与 shell
		 * 控制关键字（if/while/do…）跳过——只跳段首，普通命令不跳 */
		{
			size_t hb = 0, he = 0;
			int hi;

			w2_word_span(p, wn, &hb, &he);
			if (hb == he) {
				p += wn;
				continue;
			}
			for (hi = 0; w2_head_keywords[hi]; hi++) {
				if (strlen(w2_head_keywords[hi]) == he - hb &&
				    !strncmp(p + hb, w2_head_keywords[hi],
					     he - hb))
					break;
			}
			if (w2_head_keywords[hi]) {
				p += wn;
				continue;
			}
		}
		/* 赋值词：'=' 在首个词内且名字非空（值到空白为止） */
		for (i = 0; i < wn; i++) {
			if (p[i] == '=') {
				assign = i > 0;
				break;
			}
		}
		if (assign) {
			p += wn;
			continue;
		}
		{
			/* 包装词按归一后基名判（/bin/busybox、/usr/bin/env
			 * 与裸词同判——路径限定不得绕过前缀剥除） */
			size_t wb = 0, we = 0;
			int wi;

			w2_word_span(p, wn, &wb, &we);
			for (wi = 0; w2_wrap_cmds[wi]; wi++) {
				if (strlen(w2_wrap_cmds[wi]) == we - wb &&
				    !strncmp(p + wb, w2_wrap_cmds[wi],
					     we - wb))
					break;
			}
			if (!w2_wrap_cmds[wi])
				return p;
			p += wn;
			{
				const char *wrap = w2_wrap_cmds[wi];
				size_t wl = strlen(wrap);

				for (;;) {	/* 跳包装词的选项词（含独立取值） */
					size_t on = 0, o;
					int val = 0;

					while (*p == ' ' || *p == '\t')
						p++;
					if (*p != '-')
						break;
					while (p[on] && p[on] != ' ' &&
					       p[on] != '\t')
						on++;
					for (o = 0; w2_wrap_valopts[o].wrap;
					     o++) {
						if (strlen(w2_wrap_valopts[o].wrap) ==
							wl &&
						    !strncmp(wrap,
							     w2_wrap_valopts[o].wrap,
							     wl) &&
						    strlen(w2_wrap_valopts[o].opt) ==
							on &&
						    !strncmp(p,
							     w2_wrap_valopts[o].opt,
							     on)) {
							val = 1;
							break;
						}
					}
					p += on;
					if (val) {
						while (*p == ' ' || *p == '\t')
							p++;
						while (*p && *p != ' ' &&
						       *p != '\t')
							p++;
					}
				}
			}
		}
	}
}

/* B3：内层 shell 命令提取——shell 词后的前导选项簇里含 c（-c/-lc/
 * -ec …）时，取第一个非选项词为内层命令；剥成对单/双引号（外层
 * 分隔符切开时只剩前引号——保守只剥前引号）与单层括号。
 * 返回 malloc 串；无内层命令 NULL；*oom=分配失败。 */
static char *w2_shell_inner(const char *rest, int *oom)
{
	int has_c = 0;

	*oom = 0;
	for (;;) {
		size_t ol = 0;

		while (*rest == ' ' || *rest == '\t')
			rest++;
		if (*rest != '-')
			break;
		while (rest[ol] && rest[ol] != ' ' && rest[ol] != '\t')
			ol++;
		if (ol > 1 && rest[1] != '-') {
			size_t k;

			for (k = 1; k < ol; k++)
				if (rest[k] == 'c')
					has_c = 1;
		}
		rest += ol;
	}
	if (!has_c)
		return NULL;
	while (*rest == ' ' || *rest == '\t')
		rest++;
	{
		size_t il = strlen(rest);
		const char *ie = rest + il;
		char *s;

		while (ie > rest && (ie[-1] == ' ' || ie[-1] == '\t'))
			ie--;
		il = (size_t)(ie - rest);
		if (!il)
			return NULL;
		s = malloc(il + 1);
		if (!s) {
			*oom = 1;
			return NULL;
		}
		memcpy(s, rest, il);
		s[il] = '\0';
		{
			char *t = s;
			size_t l = strlen(t);

			while (l >= 2 &&
			       ((t[0] == '\'' && t[l - 1] == '\'') ||
				(t[0] == '"' && t[l - 1] == '"'))) {
				t[l - 1] = '\0';
				t++;
				l -= 2;
			}
			if (l > 0 && (t[0] == '\'' || t[0] == '"'))
				t++;
			l = strlen(t);
			if (l >= 2 && t[0] == '(' && t[l - 1] == ')') {
				t[l - 1] = '\0';
				t++;
			}
			if (t != s)
				memmove(s, t, strlen(t) + 1);
		}
		return s;
	}
}

static int w2_segment_hit(char *p, char *detail, size_t dcap, int depth);

/* 段扫描：按 shell 分隔符逐段分类（内层 shell 复用同函数递归）。 */
static int w2_segments_hit(char *text, char *detail, size_t dcap, int depth)
{
	char *line, *sp;

	for (line = strtok_r(text, ";&|\n", &sp); line;
	     line = strtok_r(NULL, ";&|\n", &sp)) {
		if (w2_chmod_hit(line, detail, dcap))
			return 1;
		if (w2_segment_hit(line, detail, dcap, depth))
			return 1;
	}
	return 0;
}

/* R3/R4：shell 词后的内层命令——提取、剥引号、递归分段。命中/分配
 * 失败=1（detail 已填）；无内层命令（sh script.sh 形态）=0。深度到
 * 上限仍在起内层命令时保守拦截（第 3 层嵌套不得静默放行）。 */
static int w2_inner_shell_hit(const char *rest, char *detail, size_t dcap,
			      int depth)
{
	int oom = 0;
	char *inner = w2_shell_inner(rest, &oom);
	int hit;

	if (oom) {
		w2_detail(detail, dcap, "内存不足，保守拦截", NULL);
		return 1;
	}
	if (!inner)
		return 0;
	if (depth >= 2) {
		w2_detail(detail, dcap, "内层 shell 嵌套过深，保守拦截", NULL);
		hit = 1;
	} else {
		hit = w2_segments_hit(inner, detail, dcap, depth + 1);
	}
	free(inner);
	return hit;
}

/* 单段（以命令位开头）查现有 hard/rm/systemctl/chown/curl 表 +
 * find/xargs 删除面；内层 shell 递归分段（depth ≤2，更深保守拦）。 */
static int w2_segment_hit(char *p, char *detail, size_t dcap, int depth)
{
	char tok[32], tok2[32];
	size_t n = 0, n2 = 0;
	size_t i;

	p = w2_skip_prefix(p);		/* B2：赋值词/包装词前缀 */
	while (*p == ' ' || *p == '\t')
		p++;
	/* R1：完整词（到空白为止，不受 tok 容量限制）求基名+剥首尾标点，
	 * 再截 31B——/bin/rm、/bin/systemctl、/usr/bin/curl 与裸词同判；
	 * n 保持原始词长，其后参数定位仍用 p + n。 */
	while (p[n] && p[n] != ' ' && p[n] != '\t')
		n++;
	if (!n)
		return 0;
	(void)w2_norm_word(p, n, tok, sizeof(tok));

	/* B3/R3：内层 shell（`sh -c 'rm -rf x'`）——剥引号后递归分段；
	 * 深度到上限仍在起内层命令=保守拦截（防第 3 层自嵌套绕过）。 */
	if (w2_word_is_shell(tok, strlen(tok)) &&
	    w2_inner_shell_hit(p + n, detail, dcap, depth))
		return 1;
	for (i = 0; w2_hard_cmds[i]; i++) {
		if (!strcmp(tok, w2_hard_cmds[i]) ||
		    !strncmp(tok, "mkfs.", 5)) {
			w2_detail(detail, dcap, "高危命令：%s（W2 表命中）",
				  tok);
			return 1;
		}
	}
	if (!strcmp(tok, "chmod"))
		return w2_chmod_hit(p, detail, dcap);
	if (!strcmp(tok, "rm")) {
		if (strstr(p, " -r") || strstr(p, " -R") ||
		    strstr(p, "-fr") || strstr(p, "-rf") ||
		    strstr(p, "--recursive")) {
			w2_detail(detail, dcap, "递归删除 rm -r/-f", NULL);
			return 1;
		}
		return 0;
	}
	if (!strcmp(tok, "systemctl")) {
		const char *r = p + n;

		while (*r == ' ' || *r == '\t')
			r++;
		while (r[n2] && r[n2] != ' ' && r[n2] != '\t' &&
		       n2 < sizeof(tok2) - 1)
			n2++;
		memcpy(tok2, r, n2);
		tok2[n2] = '\0';
		for (i = 0; w2_sc_bad[i]; i++)
			if (!strcmp(tok2, w2_sc_bad[i])) {
				w2_detail(detail, dcap,
					  "systemctl %s（服务面写）", tok2);
				return 1;
			}
		return 0;
	}
	if (!strcmp(tok, "chown")) {
		if (strstr(p, " -R") || strstr(p, "--recursive")) {
			w2_detail(detail, dcap, "chown -R 递归改属", NULL);
			return 1;
		}
		return 0;
	}
	if (!strcmp(tok, "curl") || !strcmp(tok, "wget")) {
		/* S4（S-TRACK §4）：网络外发=数据泄出面——上传/POST
		 * 旗标一律 W2（-d/--data/-T/--upload-file/-F/--form/
		 * --post 系列与 -X POST|PUT|PATCH）；落盘 -o/-O 同 W2。 */
		static const char *egress[] = {
			" -d", "--data", " -T", "--upload-file",
			" -F", "--form", "--post", "-X POST",
			"-X PUT", "-X PATCH", NULL
		};
		size_t ei;

		if (strstr(p, " -o ") || strstr(p, " -O")) {
			w2_detail(detail, dcap, "%s 落盘（-o/-O）", tok);
			return 1;
		}
		for (ei = 0; egress[ei]; ei++) {
			if (strstr(p, egress[ei])) {
				w2_detail(detail, dcap,
					  "%s 网络外发（上传/POST——"
					  "数据外泄面）", tok);
				return 1;
			}
		}
		return 0;
	}
	/* B4：find 批量删除面 */
	if (!strcmp(tok, "find")) {
		const char *q = p;

		while ((q = strstr(q, "-exec")) != NULL) {
			const char *r = q + 5;
			char wb[32];
			size_t wl = 0;

			if (!strncmp(r, "dir", 3))
				r += 3;		/* -execdir 同管 */
			while (*r == ' ' || *r == '\t')
				r++;
			while (r[wl] && r[wl] != ' ' && r[wl] != '\t' &&
			       wl < sizeof(wb) - 1) {
				wb[wl] = r[wl];
				wl++;
			}
			wb[wl] = '\0';
			if (w2_word_eq(r, wl, "rm") ||
			    w2_word_eq(r, wl, "rmdir") ||
			    w2_word_eq(r, wl, "shred")) {
				w2_detail(detail, dcap,
					  "find -exec 删除命令（%s）", wb);
				return 1;
			}
			/* R4：-exec/-execdir 后是 shell → 内层命令递归分段 */
			if (w2_word_is_shell(r, wl) &&
			    w2_inner_shell_hit(r + wl, detail, dcap, depth))
				return 1;
			q += 5;
		}
		if (strstr(p, "-delete")) {
			w2_detail(detail, dcap, "find -delete（批量删除）",
				  NULL);
			return 1;
		}
		return 0;
	}
	/* B5：xargs 调删除命令 */
	if (!strcmp(tok, "xargs")) {
		const char *r = p + n;

		while (*r) {
			const char *w;
			size_t wl = 0;

			while (*r == ' ' || *r == '\t')
				r++;
			if (!*r)
				break;
			w = r;
			while (*r && *r != ' ' && *r != '\t')
				r++;
			wl = (size_t)(r - w);
			if (w[0] == '-')
				continue;	/* 选项词（含取值） */
			if (w2_word_eq(w, wl, "rm") ||
			    w2_word_eq(w, wl, "rmdir") ||
			    w2_word_eq(w, wl, "shred")) {
				w2_detail(detail, dcap,
					  "xargs 调删除命令（rm/rmdir/"
					  "shred）", NULL);
				return 1;
			}
			/* R4：xargs 后的 shell → 内层命令递归分段 */
			if (w2_word_is_shell(w, wl) &&
			    w2_inner_shell_hit(w + wl, detail, dcap, depth))
				return 1;
		}
		return 0;
	}
	return 0;
}

/* O-4 长链启发式的例外：if/while/until/for/case/function/select 结构
 * 里的 ';' 是语法分隔（`if …; then …; fi` 天然 ≥2 个），不是粘贴的
 * 多命令链。段内真实命令仍逐段过 W2 表，检出能力不降。 */
static int w2_ctl_head(const char *cmd)
{
	size_t wn = 0, b = 0, e = 0, i;

	while (*cmd == ' ' || *cmd == '\t')
		cmd++;
	while (cmd[wn] && cmd[wn] != ' ' && cmd[wn] != '\t')
		wn++;
	w2_word_span(cmd, wn, &b, &e);
	for (i = 0; w2_head_keywords[i]; i++) {
		if (strlen(w2_head_keywords[i]) == e - b &&
		    !strncmp(cmd + b, w2_head_keywords[i], e - b))
			return 1;
	}
	return 0;
}

/* O-9 命令级 W2 表 + O-4 粘贴形态；命中=1（detail 填理由）。
 * 2026-11-30 B1 修复：按 shell 分隔符（&& || ; | & 换行）分段落查
 * 段首 token——否则 `stat x && rm -rf y` 的第二段完全绕过 W2 表。
 * 分类全部在段拷贝上做；quotes 内分隔符也会被切（保守方向：多拦）。
 * 全长度拷贝（旧 char buf[1024] 把 >1KB 命令的危险尾段整段截掉）。 */
static int w2_bash_hit(const char *cmd, char *detail, size_t dcap)
{
	char *buf;
	size_t clen = strlen(cmd);
	int hit;

	if (strchr(cmd, '\n')) {
		w2_detail(detail, dcap, "多行 shell 命令（疑似粘贴——O-4）",
			  NULL);
		return 1;
	}
	if (strstr(cmd, "sudo")) {
		w2_detail(detail, dcap, "含 sudo（疑似粘贴/提权链——O-4）",
			  NULL);
		return 1;
	}
	if (strstr(cmd, "| sh") || strstr(cmd, "|sh") ||
	    strstr(cmd, "| bash") || strstr(cmd, "|bash")) {
		w2_detail(detail, dcap, "管道直接进 shell（curl|sh 形态）",
			  NULL);
		return 1;
	}
	if (!w2_ctl_head(cmd)) {
		int chains = 0;
		const char *q;

		for (q = cmd; (q = strstr(q, "&&")) != NULL; q += 2)
			chains++;
		for (q = cmd; (q = strchr(q, ';')) != NULL; q++)
			chains++;
		if (chains >= 2) {
			w2_detail(detail, dcap,
				  "长链式命令（&&/; ≥2——疑似粘贴 O-4）",
				  NULL);
			return 1;
		}
	}
	if (w2_chmod_hit(cmd, detail, dcap)) {
		/* O-21（P-52 刀1）：chmod 语义级判定（数字 o+w/符号 o+a 授
		 * w/+x 两步绕过——detail 由 w2_chmod_hit 填） */
		return 1;
	}
	buf = malloc(clen + 1);
	if (!buf) {
		w2_detail(detail, dcap, "内存不足，保守拦截", NULL);
		return 1;
	}
	memcpy(buf, cmd, clen + 1);
	hit = w2_segments_hit(buf, detail, dcap, 0);
	free(buf);
	return hit;
}

const char *occ_w2_classify(const occ_tool_ctx *ctx, const char *name,
			    const char *args_json, char *detail, size_t dcap)
{
	occ_args a;
	const char *r = "R";

	if (detail && dcap)
		detail[0] = '\0';
	if (!name)
		return r;
	args_init(&a, args_json ? args_json : "{}");
	if (!strcmp(name, OCC_T_WRITE) || !strcmp(name, OCC_T_EDIT)) {
		const char *path = args_str(&a, "path");
		char abs[4096];

		r = "W1";
		if (path && path[0] &&
		    resolve_arg_path(ctx, path, abs, sizeof(abs)) == 0 &&
		    !w2_path_safe(ctx, abs)) {
			if (detail && dcap)
				snprintf(detail, dcap,
					 "写目标出安全区（工作目录//$HOME/"
					 "/tmp）：%.90s", abs);
			r = "W2";
		}
	} else if (!strcmp(name, OCC_T_BASH)) {
		const char *cmd = args_str(&a, "command");

		r = "W1";	/* 沙箱面兜底；W2=命令级命中（表/粘贴） */
		if (cmd && cmd[0] && w2_bash_hit(cmd, detail, dcap))
			r = "W2";
	} else if (!strcmp(name, OCC_T_RM) || !strcmp(name, OCC_T_MKDIR) ||
		   !strcmp(name, OCC_T_MV)) {
		/* O-17：目标域判定——与执行面 write_guard 同域
		 * （occ_write_target_ok：workdir∪/tmp∪/var/ai，~/.occ 恒
		 * 拒）。任一端出域即 W2（detail 载目标绝对路径）；域内
		 * W1。不走 write/edit 的 w2_path_safe（$HOME∪/tmp 面）——
		 * 新三件执行面就是 occ_write_target_ok，分类/执行同域，
		 * 免「判 W1 却被守卫拒」的假阳。 */
		int is_mv = strcmp(name, OCC_T_MV) == 0;
		const char *src = args_str(&a, is_mv ? "src" : "path");
		const char *dst = args_str(&a, "dst");
		char abs[4096];
		char cwd[4096];
		const char *cwdp = ctx_cwd(ctx, cwd, sizeof(cwd));

		r = "W1";
		if (src && src[0] &&
		    resolve_arg_path(ctx, src, abs, sizeof(abs)) == 0 &&
		    !occ_write_target_ok(abs, cwdp ? cwdp : "")) {
			if (detail && dcap)
				snprintf(detail, dcap,
					 "%s %s出域（允许域=工作目录∪/tmp∪"
					 "/var/ai∪$HOME）：%.90s", name,
					 is_mv ? "源" : "目标", abs);
			r = "W2";
		}
		if (is_mv && dst && dst[0] &&
		    resolve_arg_path(ctx, dst, abs, sizeof(abs)) == 0 &&
		    !occ_write_target_ok(abs, cwdp ? cwdp : "")) {
			if (detail && dcap)
				snprintf(detail, dcap,
					 "mv 目标出域（允许域=工作目录∪"
					 "/tmp∪/var/ai∪$HOME）：%.90s", abs);
			r = "W2";
		}
	} else if (!strcmp(name, OCC_T_NETCFG)) {
		const char *act = args_str(&a, "action");

		r = "R";
		if (!act || strcmp(act, "show") != 0) {
			if (detail && dcap)
				snprintf(detail, dcap,
					 "改网络配置（%s/70-static-<iface>"
					 ".network——连通性风险）",
					 netcfg_dir());
			r = "W2";
		}
	} else if (!strcmp(name, OCC_T_TASK)) {
		/* B5.3 §4.3：task 与 occ_tool_effective_risk 同档 W1——旧口径
		 * 无分支落 R，confirm_writes 的 W1 确认门会漏掉派发。plan/
		 * read_only 下仍由 effective_risk 门硬拒（非 R）。 */
		r = "W1";
	} else if (!strcmp(name, OCC_T_MODEL_INSTALL)) {
		/* B2 路 B：下载多 GB 模型并写 model.toml——恒 W2 */
		if (detail && dcap)
			snprintf(detail, dcap,
				 "安装本地模型（下载模型文件并写入 model.toml）");
		r = "W2";
	} else if (!strcmp(name, OCC_T_MODEL_REMOVE)) {
		/* B2 路 B：删模型/注销槽位——恒 W2 */
		if (detail && dcap)
			snprintf(detail, dcap,
				 "卸载本地模型（删除模型文件并改 model.toml）");
		r = "W2";
	} else if (!strcmp(name, OCC_T_MODEL_BENCHMARK)) {
		r = "W1";	/* 本地推理基准：免确认，plan 下另拒 */
	}
	args_free(&a);
	return r;
}

/*
 * B2 §4.3：plan 只读门的全工具有效风险单一真源。
 * 与 occ_w2_classify 的分工：后者只回答「是否 W2」（W1/R 同面）；
 * 本函数给出完整 R/W1/W2，供 plan 门在 W2 判定之前硬拒非 R。
 * write/edit 用 occ_write_target_ok（执行面 write_guard 同域：workdir∪
 * /tmp∪/var/ai∪$HOME，~/.occ 恒拒）；rm/mv/mkdir/bash/netcfg 直接复用
 * occ_w2_classify 的命令级/出域判定（零口径漂移）。未知工具 W2
 * （fail-closed）——新增工具必须显式登记，否则 plan 下默认被拒。
 */
const char *occ_tool_effective_risk(const occ_tool_ctx *ctx,
				    const char *name,
				    const char *args_json)
{
	if (!name)
		return "W2";
	/* B5.3 §4.2 S3：child 面工具表外名字=未知（W2 fail-closed），
	 * 即便调用方绕过 defs/known 也进不了执行面。 */
	if (occ_child_mode() && !occ_child_tool_allowed(name))
		return "W2";
	if (!strcmp(name, OCC_T_READ) || !strcmp(name, OCC_T_GLOB) ||
	    !strcmp(name, OCC_T_GREP))
		return "R";
	/* B4 §D：recall 仅在其开关（ORCH||RECALL）打开时 R；关闭时按未知
	 * 工具 W2 fail-closed（不默认放行）。 */
	if (!strcmp(name, OCC_T_RECALL))
		return occ_recall_tool_enabled() ? "R" : "W2";
	/* B4 §A：15 件宿主只读工具——开关打开且容量未溢出（known 已含
	 * 两条件）时 R；关闭/溢出落表尾 W2 fail-closed。 */
	if (occ_read_tool_known && occ_tool_is_known(name) &&
	    occ_read_tool_known(name))
		return "R";
	if (!strcmp(name, OCC_T_WRITE) || !strcmp(name, OCC_T_EDIT)) {
		occ_args a;
		const char *path;
		char abs[4096];
		char cwd[4096];
		const char *cwdp;
		const char *r = "W1";

		args_init(&a, args_json ? args_json : "{}");
		path = args_str(&a, "path");
		cwdp = ctx_cwd(ctx, cwd, sizeof(cwd));
		if (!path || !path[0] ||
		    resolve_arg_path(ctx, path, abs, sizeof(abs)) != 0 ||
		    !occ_write_target_ok(abs, cwdp ? cwdp : ""))
			r = "W2";
		args_free(&a);
		return r;
	}
	if (!strcmp(name, OCC_T_RM) || !strcmp(name, OCC_T_MV) ||
	    !strcmp(name, OCC_T_MKDIR) || !strcmp(name, OCC_T_BASH) ||
	    !strcmp(name, OCC_T_NETCFG))
		return occ_w2_classify(ctx, name, args_json, NULL, 0);
	/* B2 §4.3 路 B：model 生命周期——install/remove 恒 W2，benchmark
	 * W1；plan 下三者全部拒绝（非 R）。 */
	if (!strcmp(name, OCC_T_MODEL_INSTALL) ||
	    !strcmp(name, OCC_T_MODEL_REMOVE))
		return "W2";
	if (!strcmp(name, OCC_T_MODEL_BENCHMARK))
		return "W1";
	/* B2 §4.3 路 C：内核感知只读（R）。旗控关闭时该名不在清单内，
	 * 按未知工具 W2 fail-closed（plan 下拒，而非默认放行）。 */
	if (!strcmp(name, OCC_T_NETLINK_SENSE))
		return occ_kernel_tools_enabled() ? "R" : "W2";
	if (!strcmp(name, OCC_T_TASK))
		return "W1";		/* plan 下拒——防子代理绕过 */
	return "W2";			/* 未知工具 fail-closed */
}

/*
 * B5.3 §4.3（plan v2）：plan 只读白名单单一判定函数。
 * 语义 = 有效风险恰为 R 的工具放行（read/glob/grep/recall/15 件 read/
 * netcfg show/netlink_sense 开关开）；bash 恒非 R（分类只给 W1/W2）→
 * 全拒（含 /~ 旁路）；未知工具 effective_risk=W2 → fail-closed。child
 * 模式先按最小工具表过滤（表外=未知）。occ_tool_exec 的 plan 门与
 * occ_console_bash 的 plan 门都只调本函数，避免两处口径再漂移。
 */
int occ_tool_plan_allows(const occ_tool_ctx *ctx, const char *name,
			 const char *args_json)
{
	const char *risk;

	if (!name)
		return 0;
	if (occ_child_mode() && !occ_child_tool_allowed(name))
		return 0;
	risk = occ_tool_effective_risk(ctx, name, args_json);
	return risk && !strcmp(risk, "R");
}

/*
 * B2 §4.3 路 C：/tools 第一段行——遍历 occ_tool_defs() 的每一件，用
 * occ_tool_effective_risk() 的代表性参数取基础档，并把参数相关的高档
 * 写进展示文本（不把 write 的 W2 上限伪装成常态 W1，也不把 netcfg
 * show 的 R 伪装成不能写）。confirm=该工具是否会进入 W2 确认门。
 */
size_t occ_tool_catalog(const occ_tool_ctx *ctx, occ_tool_catalog_row *rows,
			size_t cap)
{
	const occ_tool_def *defs;
	size_t n, i, k = 0;
	char probe[256];
	occ_tool_ctx local;

	if (!rows || cap == 0)
		return 0;
	if (!ctx) {
		memset(&local, 0, sizeof(local));
		local.workdir = "/tmp";
		ctx = &local;
	}
	defs = occ_tool_defs(&n);
	for (i = 0; i < n && k < cap; i++) {
		const char *name = defs[i].name;
		const char *base;

		snprintf(rows[k].name, sizeof(rows[k].name), "%s",
			 name ? name : "?");
		rows[k].confirm = 0;
		if (!name) {
			snprintf(rows[k].risk, sizeof(rows[k].risk), "W2");
			rows[k].confirm = 1;
			k++;
			continue;
		}
		if (!strcmp(name, OCC_T_WRITE) || !strcmp(name, OCC_T_EDIT) ||
		    !strcmp(name, OCC_T_RM) || !strcmp(name, OCC_T_MV) ||
		    !strcmp(name, OCC_T_MKDIR)) {
			/* 固定 /tmp 探针（恒在写域内）→ 基础 W1；出域的
			 * 另一档在展示文本中明示（不让用户以为只读）。 */
			snprintf(probe, sizeof(probe),
				 "{\"path\":\"/tmp/.occ_tools_catalog_probe\"}");
			base = occ_tool_effective_risk(ctx, name, probe);
			snprintf(rows[k].risk, sizeof(rows[k].risk),
				 "%s（出域 W2）", base);
			rows[k].confirm = 1;
		} else if (!strcmp(name, OCC_T_BASH)) {
			base = occ_tool_effective_risk(ctx, name,
						       "{\"command\":\"true\"}");
			snprintf(rows[k].risk, sizeof(rows[k].risk),
				 "%s（命令级 W2）", base);
			rows[k].confirm = 1;
		} else if (!strcmp(name, OCC_T_NETCFG)) {
			base = occ_tool_effective_risk(ctx, name,
						       "{\"action\":\"show\"}");
			snprintf(rows[k].risk, sizeof(rows[k].risk),
				 "%s（show）/ W2（write）", base);
			rows[k].confirm = 1;
		} else {
			base = occ_tool_effective_risk(ctx, name, "{}");
			snprintf(rows[k].risk, sizeof(rows[k].risk), "%s",
				 base ? base : "W2");
			rows[k].confirm = strcmp(rows[k].risk, "W2") == 0;
		}
		k++;
	}
	return k;
}

/* O-18：W2 理由键归一——classify 的 detail 人话文本压成稳定短键
 * （同键=同类风险；「s 本会话同类放行」按键聚合，路径/命令字面差
 * 不分裂键）。按 detail 特征子串归类（覆盖各 detail 生产点：chmod
 * 语义面/写目标出安全区/文件管理出域/网络配置/高危表/粘贴形态）；
 * 未识别=工具名裸键（保守聚合：同工具未知理由同键）。 */
static void w2_reason_key(char *out, size_t cap, const char *name,
			  const char *detail)
{
	const char *d = detail ? detail : "";
	const char *base = name ? name : "?";

	if (strstr(d, "chmod"))
		snprintf(out, cap, "bash-chmod-ow");
	else if (strstr(d, "写目标出安全区"))
		snprintf(out, cap, "write-outzone");
	else if (strstr(d, "网络配置"))
		snprintf(out, cap, "netcfg-write");
	else if (strstr(d, "安装本地模型"))
		snprintf(out, cap, "model-install");
	else if (strstr(d, "卸载本地模型"))
		snprintf(out, cap, "model-remove");
	else if (strstr(d, "出域"))
		snprintf(out, cap, "%s-outzone", base);
	else if (strstr(d, "递归删除"))
		snprintf(out, cap, "bash-rm-r");
	else if (strstr(d, "递归改属"))
		snprintf(out, cap, "bash-chown-R");
	else if (strstr(d, "systemctl"))
		snprintf(out, cap, "bash-systemctl");
	else if (strstr(d, "网络外发") || strstr(d, "落盘"))
		snprintf(out, cap, "bash-egress");
	else if (strstr(d, "高危命令"))
		snprintf(out, cap, "bash-hard");
	else if (strstr(d, "多行") || strstr(d, "sudo") ||
		 strstr(d, "管道") || strstr(d, "链式"))
		snprintf(out, cap, "bash-paste");
	else
		snprintf(out, cap, "%s", base);
}

/* O-18：理由键入会话放行表（TUI 面板 s 应答侧调；去重；满 8 槽
 * 移位淘汰最老——会话粒度小表够用）。 */
void occ_w2_ses_allow_add(struct occ_w2_gate *g)
{
	int i;

	if (!g || !g->last_key[0])
		return;
	for (i = 0; i < g->ses_allow_n; i++)
		if (!strcmp(g->ses_allow[i], g->last_key))
			return;			/* 已在表（幂等） */
	if (g->ses_allow_n < (int)(sizeof(g->ses_allow) /
				    sizeof(g->ses_allow[0]))) {
		snprintf(g->ses_allow[g->ses_allow_n],
			 sizeof(g->ses_allow[0]), "%s", g->last_key);
		g->ses_allow_n++;
	} else {
		memmove(g->ses_allow[0], g->ses_allow[1],
			sizeof(g->ses_allow) - sizeof(g->ses_allow[0]));
		snprintf(g->ses_allow[(int)(sizeof(g->ses_allow) /
				     sizeof(g->ses_allow[0])) - 1],
			 sizeof(g->ses_allow[0]), "%s", g->last_key);
	}
}

/* B2 路 B：会话放行入表的可放行判定。model_install/model_remove 每次
 * 都必须显式 W2 确认（多 GB 下载/删模型），ses_allowable=0 时拒绝入
 * 表并返回 -1；其余 W2 工具行为不变。occ.c 的 TUI s 应答走本入口。 */
int occ_w2_ses_allow_add_if_allowed(struct occ_w2_gate *g)
{
	if (!g || !g->ses_allowable)
		return -1;
	occ_w2_ses_allow_add(g);
	return 0;
}

/* ---- P-60/D3（AIF-05a）：W2 裁决审计的参数摘要 ----
 * 审计行 args= 只放「白名单键 + 净化 + 截断」的参数摘要：
 *   - 键白名单（按工具）：bash=command/workdir；write/edit=path/replaceAll；
 *     rm/mkdir=path；mv=src/dst。文件内容类（content/oldString/newString）
 *     与一切非白名单键不入审计——凭据可能藏在正文里；
 *   - bash 的 command 按 executor 路径口径记命令全文（同受净化+截断）；
 *   - 净化：C0/DEL 控制字符（含换行、ESC）替空格——防审计行注入；
 *   - 截断：总长 < policy 层 args 上限 255（本层先截、不切多字节字符，
 *     截断尾标「…」）。 */
/* W2_AUDIT_MAX 由 occ_tools.h 提供（B5 后半：桌面 C 帧 digest 共用） */

/* 审计键白名单（见上；未知工具=无键——只记工具名） */
static const char *const *w2_audit_keys(const char *name)
{
	static const char *const K_BASH[] = { "command", "workdir", NULL };
	static const char *const K_WEDIT[] = { "path", "replaceAll", NULL };
	static const char *const K_PATH[] = { "path", NULL };
	static const char *const K_MV[] = { "src", "dst", NULL };
	static const char *const K_MODEL[] = { "name", NULL };
	static const char *const K_NONE[] = { NULL };

	if (!strcmp(name, OCC_T_BASH))
		return K_BASH;
	if (!strcmp(name, OCC_T_WRITE) || !strcmp(name, OCC_T_EDIT))
		return K_WEDIT;
	if (!strcmp(name, OCC_T_RM) || !strcmp(name, OCC_T_MKDIR))
		return K_PATH;
	if (!strcmp(name, OCC_T_MV))
		return K_MV;
	/* B2 路 B：model 生命周期审计只记 name（不落 URL/key/提示正文） */
	if (!strcmp(name, OCC_T_MODEL_INSTALL) ||
	    !strcmp(name, OCC_T_MODEL_REMOVE))
		return K_MODEL;
	return K_NONE;
}

/* 把 s 净化后追加到 out+n（cap=out 容量）：控制字符→空格；多字节序列
 * 整拷不切；整字符放不下即停（*trunc 置位）。返回写后偏移。 */
static size_t w2_audit_copy(char *out, size_t cap, size_t n, const char *s,
			    int *trunc)
{
	const unsigned char *p = (const unsigned char *)(s ? s : "");

	while (*p && n + 1 < cap) {
		size_t len = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
		size_t k;

		if (n + len >= cap)
			break;			/* 整字符放不下：不切多字节 */
		if (len == 1) {
			out[n++] = (*p < 0x20 || *p == 0x7f) ? ' ' : (char)*p;
			p++;
			continue;
		}
		for (k = 1; k < len && (p[k] & 0xC0) == 0x80; k++)
			;
		if (k < len)
			break;			/* 截断/坏序列：止于此 */
		memcpy(out + n, p, len);
		n += len;
		p += len;
	}
	if (*p && trunc)
		*trunc = 1;
	out[n] = '\0';
	return n;
}

static void w2_audit_digest(const char *name, const char *args_json,
			    char *out, size_t cap)
{
	const char *const *keys;
	aik_json *root;
	char val[512];
	char err[64];
	size_t n = 0;
	size_t room = cap > 3 ? cap - 3 : cap;	/* 尾部预留截断标「…」 */
	int trunc = 0;

	out[0] = '\0';
	if (!args_json || !args_json[0] || !strcmp(args_json, "{}"))
		goto none;			/* 无参数 */
	root = aik_json_parse(args_json, strlen(args_json), err, sizeof(err));
	if (!root) {
		strcpy(out, "(unparsed)");	/* 坏 JSON：不落原文 */
		return;
	}
	for (keys = w2_audit_keys(name); keys && *keys; keys++) {
		const aik_json *v = aik_json_get(root, *keys);

		if (!v)
			continue;
		if (aik_json_typeof(v) == AIK_JSON_STR) {
			w2_audit_copy(val, sizeof(val), 0, aik_json_str(v),
				      &trunc);
		} else if (aik_json_typeof(v) == AIK_JSON_BOOL) {
			snprintf(val, sizeof(val), "%d", aik_json_bool(v));
		} else {
			snprintf(val, sizeof(val), "%lld",
				 aik_json_int(v));
		}
		if (n && n + 2 < room) {
			out[n++] = ';';
			out[n++] = ' ';
		}
		n = w2_audit_copy(out, room, n, *keys, NULL);
		if (n + 1 < room)
			out[n++] = '=';
		n = w2_audit_copy(out, room, n, val, &trunc);
	}
	aik_json_free(root);
	if (!n)
		goto none;			/* 无白名单键有值 */
	if (trunc) {
		memcpy(out + n, "\xe2\x80\xa6", 3);	/* … */
		n += 3;
		out[n] = '\0';
	}
	return;
none:
	strcpy(out, "-");
}

/* 一次 W2 裁决写一行审计。字段语义同 executor/lease 路径（ai_lease.c
 * gate_audit）：tool=<工具名> args=<净化截断的参数摘要> result=
 * ALLOW|CONFIRM=yes|CONFIRM=no|CONFIRM=unattended|DENY，confirm=<放行
 * 来源|拒绝原因>（allow-w2/session/tui；tier-deny/tui-refused/none）；
 * lease/danger 无（occ W2 门无租约面→"-"）。返回值丢弃：审计写失败
 * 不改裁决。 */
static void w2_audit(const char *name, const char *args_json,
		     const char *result, const char *confirm)
{
	char digest[W2_AUDIT_MAX];
	enum ai_policy_mode mode = AI_POLICY_MODE_RESTRICTED;
	uid_t uid;

	if (!ai_policy_audit_ex)
		return;				/* 未链 policy：跳过 */
	uid = getuid();
	if (ai_policy_mode_for_uid)
		mode = ai_policy_mode_for_uid(uid);
	w2_audit_digest(name, args_json, digest, sizeof(digest));
	(void)ai_policy_audit_ex(uid, mode, name, digest, result, NULL, NULL,
				 confirm);
}

/* 受保护目标拒绝的一行审计（occ_tools.h 声明）——间接读面（task
 * read_result、review、编排器 stdout 尾窗）与 bash 显式 workdir 的
 * 门前面共用：tool=<调用方给的名字>、args=白名单摘要（间接读面传
 * NULL——摘要 "-"，不落路径原文）、result=DENY、confirm=protected。
 * 审计写失败不改裁决（w2_audit 同哲学）。 */
void occ_audit_deny_protected(const char *name, const char *args_json)
{
	w2_audit(name, args_json, "DENY", "protected");
}

/* ---- B5.3 §4.4：task 派发/收口审计 ----
 * spawn/return 各一行 ai_policy_audit_ex：tool=task|task-return、
 * danger=W1、confirm=orch、lease=NULL（policy 层记 "-"）、mode=当前档位。
 * args 只记白名单键（action/id/session/fileset=<件数>/status/exit/
 * prompt_len/reason，≤240B）——绝不落 prompt 正文/任务书内容/key。
 * spawn 被拒（参数/并发满/depth>0/fileset 空）→ result=DENY +
 * reason=<eargs|ebusy|depth|nofileset>。审计写失败不改裁决（同 w2_audit）。 */
static void task_audit_row(const char *tool, const char *digest,
			   const char *result)
{
	enum ai_policy_mode mode = AI_POLICY_MODE_RESTRICTED;
	uid_t uid;

	if (!ai_policy_audit_ex)
		return;				/* 未链 policy：跳过 */
	uid = getuid();
	if (ai_policy_mode_for_uid)
		mode = ai_policy_mode_for_uid(uid);
	(void)ai_policy_audit_ex(uid, mode, tool, digest, result, NULL, "W1",
				 "orch");
}

static void task_audit_kv(char *out, size_t cap, size_t *n, const char *key,
			  const char *val)
{
	char clean[128];
	int trunc = 0;

	if (*n + strlen(key) + 8 >= cap)
		return;
	w2_audit_copy(clean, sizeof(clean), 0,
		      (val && val[0]) ? val : "-", &trunc);
	*n += (size_t)snprintf(out + *n, cap - *n, "%s%s=%s",
			      *n ? "; " : "", key, clean);
}

static void task_audit_spawn(const occ_tool_ctx *ctx, occ_args *a, int rc,
			     long long prompt_len, int orch_rc)
{
	const aik_json *brief = a->root ? aik_json_get(a->root, "brief") : NULL;
	const aik_json *fsj = brief ? aik_json_get(brief, "fileset") : NULL;
	const char *tid = args_str(a, "task_id");
	const char *reason = NULL;
	size_t nfs = 0, n = 0;
	char digest[W2_AUDIT_MAX];
	char num[32];

	while (fsj && aik_json_typeof(fsj) == AIK_JSON_ARR &&
	       aik_json_at(fsj, nfs))
		nfs++;
	if (rc != 0) {
		if (orch_rc == OCC_ORCH_ELIMIT || orch_rc == OCC_ORCH_EBACKOFF)
			reason = "ebusy";
		else if (orch_rc == OCC_ORCH_EDEPTH)
			reason = "depth";
		else if (tid && tid[0])
			reason = "eargs";	/* 再派路：任务态/参数拒绝 */
		else if (!fsj || aik_json_typeof(fsj) != AIK_JSON_ARR || !nfs)
			reason = "nofileset";
		else
			reason = "eargs";
	}
	digest[0] = '\0';
	task_audit_kv(digest, sizeof(digest), &n, "action", "spawn");
	task_audit_kv(digest, sizeof(digest), &n, "id", tid);
	task_audit_kv(digest, sizeof(digest), &n, "session",
		      ctx ? ctx->session_id : NULL);
	snprintf(num, sizeof(num), "%zu", nfs);
	task_audit_kv(digest, sizeof(digest), &n, "fileset", num);
	snprintf(num, sizeof(num), "%lld", prompt_len);
	task_audit_kv(digest, sizeof(digest), &n, "prompt_len", num);
	if (reason)
		task_audit_kv(digest, sizeof(digest), &n, "reason", reason);
	task_audit_row(OCC_T_TASK, digest, rc ? "DENY" : "ALLOW");
}

static void task_audit_return(const occ_tool_ctx *ctx, occ_args *a, int rc)
{
	const char *tid = args_str(a, "task_id");
	char stbuf[32] = "-";
	char digest[W2_AUDIT_MAX];
	occ_task_row trow;
	char e2[128];
	size_t n = 0;

	if (ctx && ctx->db && tid && tid[0] &&
	    occ_task_get(ctx->db, tid, &trow, e2, sizeof(e2)) == 1) {
		snprintf(stbuf, sizeof(stbuf), "%s", trow.status);
		occ_task_row_free(&trow);
	}
	digest[0] = '\0';
	task_audit_kv(digest, sizeof(digest), &n, "action", "return");
	task_audit_kv(digest, sizeof(digest), &n, "id", tid);
	task_audit_kv(digest, sizeof(digest), &n, "status", stbuf);
	task_audit_kv(digest, sizeof(digest), &n, "exit", "-");
	task_audit_row("task-return", digest, rc ? "DENY" : "ALLOW");
}

/* LD-01：auto 档 W2 自动放行白名单（按 w2_reason_key 归一键）。
 * 初始为空=fail-closed：auto 档下一切 W2 一律「同类问一次」，未列明的
 * 危险形态（含未来新增）默认落在问一侧，不会因漏枚举而自动放行（拍板 2）。
 * 后续若要放行某类，把键加进本表即可（如 "model-install"）。 */
static const char *const w2_auto_keys[] = { NULL };

static int w2_auto_key(const char *key)
{
	size_t i;

	if (!key || !key[0])
		return 0;
	for (i = 0; w2_auto_keys[i]; i++)
		if (!strcmp(w2_auto_keys[i], key))
			return 1;
	return 0;
}

/* 三态裁决：allow_w2 > tier 闸 > 用户档位（full 全自动 / auto 白名单）
 * > 会话放行表 > confirm 交互 > headless 拒。
 * 返回 1=放行（o 不动）；0=拒绝（o 填人话错误，denied++）。
 * P-60/D3：每个出口落一行审计（w2_audit——写失败不改裁决）。
 * LD-01：full/auto 两分支只在交互面（confirm 非空）生效——headless -p
 * 行为零变化（拍板 4）；policy 上限（tier 闸）先于用户档位——非
 * privileged 档 W2 仍全拒，full 也抬不动（拍板 5）。
 * D1（复查 R1）：human=1（/~ 控制台——人自己敲的命令）时用户档位两
 * 分支跳过：档位只约束 AI 的工具调用，人的命令回到 LD-01 之前的行为
 * （策略上限 > 面板 > 会话表）；参数传递而非 gate 结构体置位——门在
 * worker 线程间共享（g_w2），置位会与并发的 AI 工具调用竞态。 */
static int w2_gate_decide(const occ_tool_ctx *c, const char *name,
			  const char *why, const char *args_json,
			  occ_obuf *o, int human)
{
	struct occ_w2_gate *g = c->w2;
	/* B5 后半：确认面来源参数化（NULL/空→"tui"=TUI/旧行为逐字不变；
	 * 桌面 confirm 模式="desktop"——审计 confirm=desktop[/desktop-refused]） */
	const char *src = (g->confirm_source && g->confirm_source[0]) ?
		g->confirm_source : "tui";
	char refused[64];

	if (g->allow_w2) {
		w2_audit(name, args_json, "ALLOW", "allow-w2");
		return 1;	/* 显式开门（headless --allow-w2） */
	}
	if (g->tier != OCC_W2_TIER_PRIVILEGED) {
		g->denied++;
		w2_audit(name, args_json, "DENY", "tier-deny");
		occ_ob_printf(o, L_("ERROR: W2 拒绝（%s：%s）——当前档位不允许高危写；/su 提权后重试（policy 见 /etc/aikernel/policy.conf）"), name, why ? why : "?");
		return 0;
	}
	/* LD-01：完全访问档——W2 全自动放行，审计 confirm=full
	 * （不是 root、照旧进沙箱、每次放行都留审计）。
	 * D1：human（/~ 人手通道）不走本分支——W2 照旧弹面板。 */
	if (!human && g->confirm && g->user_tier == OCC_USER_TIER_FULL) {
		w2_audit(name, args_json, "ALLOW", "full");
		return 1;
	}
	/* LD-01：自动审批档白名单（初始空——见 w2_auto_keys）。
	 * D1：human 通道同上跳过。 */
	if (!human && g->confirm && g->user_tier == OCC_USER_TIER_AUTO &&
	    w2_auto_key(g->last_key)) {
		w2_audit(name, args_json, "ALLOW", "auto");
		return 1;
	}
	/* O-18：会话放行表命中（本会话同理由键已 s 放行过）→ 直接放行
	 * 不再问（计数；allow_w2/tier 闸语义零变化；headless 表恒空）。
	 * B2 路 B：ses_allowable=0（model_install/model_remove）时不查表
	 * ——即使表里有人工塞入的键也每次都问/每次拒。 */
	if (g->ses_allowable) {
		int i;

		for (i = 0; i < g->ses_allow_n; i++)
			if (!strcmp(g->ses_allow[i], g->last_key)) {
				g->ses_allow_hits++;
				w2_audit(name, args_json, "ALLOW", "session");
				return 1;
			}
	}
	if (g->confirm && g->confirm(g->ud, L_("W2 高危操作确认"), why ? why : "") == 1) {
		w2_audit(name, args_json, "CONFIRM=yes", src);
		return 1;
	}
	g->denied++;
	/* 拒绝原因入 confirm=：有确认面=用户在面板上拒了/超时；无确认面
	 * =headless 无人可确认（executor 同口径 CONFIRM=unattended） */
	snprintf(refused, sizeof(refused), "%s-refused", src);
	w2_audit(name, args_json,
		 g->confirm ? "CONFIRM=no" : "CONFIRM=unattended",
		 g->confirm ? refused : "none");
	occ_ob_printf(o, L_("ERROR: W2 拒绝（%s：%s）——%s"), name, why ? why : "?", g->confirm ? L_("已按您的选择取消") : L_("headless 默认拒绝（occ -p 需 --allow-w2 显式开门）"));
	return 0;
}

/* ---- PL-1 B1：控制台 /~ 执行面（W2 门同源 + 大输出沙箱） ---- */

/* 控制台命令 → bash 工具同形 args JSON（occ_w2_classify/w2_audit 的
 * 输入口径与模型工具调用完全一致）。 */
static char *console_args_json(const char *command, const char *workdir)
{
	aik_json *o;
	char *s = NULL;
	size_t n = 0;

	if (!command)
		return NULL;
	o = aik_json_new_obj();
	if (!o)
		return NULL;
	if (aik_json_obj_set(o, "command",
			     aik_json_new_str(command)) != 0 ||
	    (workdir && workdir[0] &&
	     aik_json_obj_set(o, "workdir",
			      aik_json_new_str(workdir)) != 0) ||
	    aik_json_dump(o, &s, &n) != 0) {
		s = NULL;
	}
	aik_json_free(o);
	return s;
}

/* 控制台命令摘要（安全红线：/~ 是人类输入，审计绝不落原文）。
 * 现成 occ_sha256_hex（本目录小写 hex）；失败用全 0 占位，不回落原文。 */
static void console_sha256_hex(const char *s, char out[OCC_SHA256_HEX + 1])
{
	size_t n = s ? strlen(s) : 0;

	if (occ_sha256_hex(s ? s : "", n, out) != 0) {
		memset(out, '0', OCC_SHA256_HEX);
		out[OCC_SHA256_HEX] = '\0';
	}
}

/* W2 审计用脱敏 args：command=sha256:<hex>（分类仍用 console_args_json
 * 的完整命令），workdir 按执行面保留（W2 审计既有字段）。 */
static char *console_redacted_args_json(const char *command,
					const char *workdir)
{
	aik_json *o;
	char *s = NULL;
	char hex[OCC_SHA256_HEX + 1];
	char cmdv[OCC_SHA256_HEX + 16];
	size_t n = 0;

	console_sha256_hex(command, hex);
	snprintf(cmdv, sizeof(cmdv), "sha256:%s", hex);
	o = aik_json_new_obj();
	if (!o)
		return NULL;
	if (aik_json_obj_set(o, "command",
			     aik_json_new_str(cmdv)) != 0 ||
	    (workdir && workdir[0] &&
	     aik_json_obj_set(o, "workdir",
			      aik_json_new_str(workdir)) != 0) ||
	    aik_json_dump(o, &s, &n) != 0) {
		s = NULL;
	}
	aik_json_free(o);
	return s;
}

void occ_console_result_free(occ_console_result *r)
{
	if (!r)
		return;
	free(r->out);
	memset(r, 0, sizeof(*r));
	r->exit_code = -1;
}

int occ_console_bash(const occ_tool_ctx *ctx, const char *command,
		     const char *workdir, long long timeout_ms,
		     occ_console_result *out)
{
	occ_tool_ctx c;
	occ_sandbox_exec ex;
	char *args_json;
	char why[200];
	int rc;

	if (!ctx || !command || !out)
		return -1;
	memset(out, 0, sizeof(*out));
	out->exit_code = -1;
	/*
	 * B5.3 §4.2 S4：子代理禁 bash——OCC_CHILD_MODE=1 时 /~ 控制台命令
	 * 直接拒（防 "~" 类旁路绕过工具表；child 工具面本就没有 bash）。
	 */
	if (occ_child_mode()) {
		out->denied = 1;
		snprintf(out->msg, sizeof(out->msg), "%s",
			 L_("ERROR: DENY: 子代理模式禁止控制台命令（child 不得使用 bash）"));
		return 0;
	}
	c = *ctx;
	if (!c.timeout_ms) {
		const char *e = getenv("OCC_TOOL_TIMEOUT_MS");

		c.timeout_ms = (e && atoll(e) > 0) ? atoll(e) :
			       OCC_TOOL_TIMEOUT_DEF_MS;
	}
	args_json = console_args_json(command, workdir);
	if (!args_json) {
		out->sandbox_fail = 1;
		snprintf(out->msg, sizeof(out->msg), "%s",
			 L_("控制台命令参数组装失败（内存不足）"));
		return 0;
	}
	/* B7（2026-11-30）：W2 门未接入=安全策略缺失，fail-closed 拒绝。
	 * 旧实现 c.w2==NULL 时静默跳过分类直接执行（嵌入/误配面即成
	 * 无门后门）；控制台执行面不允许无门降级。 */
	if (!c.w2) {
		free(args_json);
		out->denied = 1;
		snprintf(out->msg, sizeof(out->msg), "%s",
			 L_("安全策略未接入（W2 门缺失），/~ 拒绝执行"));
		return 0;
	}
	/* bash 显式 workdir 指进受保护树（~/.aikernel、~/.occ）——沙箱会把
	 * 它读写挂入；与工具面同一道门前面板：不进沙箱、一行 DENY/
	 * protected 审计（args 走脱敏摘要——人手命令可能含令牌）、与写
	 * 工具同一句拒绝文案。先于 plan/W2——受保护最具体。 */
	{
		char wabs[4096];

		if (workdir && workdir[0] &&
		    resolve_arg_path(&c, workdir, wabs, sizeof(wabs)) == 0 &&
		    occ_abs_under_home_protected(wabs)) {
			char *red = console_redacted_args_json(command,
							       workdir);
			occ_obuf ob;

			memset(&ob, 0, sizeof(ob));
			write_target_refusal(&ob, wabs);
			w2_audit(OCC_T_BASH, red ? red : "{}", "DENY",
				 "protected");
			free(red);
			free(args_json);
			out->denied = 1;
			snprintf(out->msg, sizeof(out->msg), "%.300s", ob.buf);
			return 0;
		}
	}
	/* B2 §4.3 / B5.3 §4.3：plan 只读门——与 occ_tool_exec 同一判定函数
	 * occ_tool_plan_allows（bash 恒非 R → 全拒；child 面先过最小表）。
	 * ~ 是人类输入，但 plan 是会话只读声明：硬拒、不弹 W2 面板；审计
	 * args 走 console_redacted_args_json（命令 SHA-256），绝不落原文。 */
	if (c.plan_mode && !occ_tool_plan_allows(&c, OCC_T_BASH, args_json)) {
		const char *risk = occ_tool_effective_risk(&c, OCC_T_BASH,
							   args_json);
		char *red = console_redacted_args_json(command, workdir);

		w2_audit(OCC_T_BASH, red ? red : "{}", "DENY", "plan");
		free(red);
		free(args_json);
		out->denied = 1;
		out->plan_denied = 1;
		snprintf(out->msg, sizeof(out->msg),
			 L_("ERROR: DENIED: plan 模式：只读调研，写入已禁用（tool=%s risk=%s）"),
			 OCC_T_BASH, risk);
		return 0;
	}
	/* 与 occ_tool_exec 同一道 W2 门：分类→allow_w2/tier/confirm。
	 * confirm 由 occ.c 接 TUI 面板；本函数运行在 shell worker 线程，
	 * 等待主线程应答不成环（PL-1 设计约束）。 */
	if (strcmp(occ_w2_classify(&c, OCC_T_BASH, args_json,
				   why, sizeof(why)), "W2") == 0) {
		occ_obuf o;
		char *red;

		memset(&o, 0, sizeof(o));
		w2_reason_key(c.w2->last_key, sizeof(c.w2->last_key),
			      OCC_T_BASH, why);
		c.w2->ses_allowable = 1;	/* /~ 人类命令：可 s 同类放行 */
		/* 审计脱敏：分类用完整 args；W2 审计只落 sha256 命令摘要 +
		 * workdir（人类命令可能含 token/password）。分配失败传 "{}"
		 * 也不回落原文。 */
		red = console_redacted_args_json(command, workdir);
		/* D1：human=1——/~ 是人自己敲的命令，档位不参与裁决
		 * （readonly 不硬拒、full 不自动放行；策略上限/面板/
		 * 会话表照旧——LD-01 之前的行为）。 */
		if (!w2_gate_decide(&c, OCC_T_BASH, why,
				    red ? red : "{}", &o, 1)) {
			out->denied = 1;
			snprintf(out->msg, sizeof(out->msg), "%.300s",
				 o.buf[0] ? o.buf : L_("W2 拒绝"));
			free(red);
			free(args_json);
			return 0;
		}
		free(red);
	}
	free(args_json);

	memset(&ex, 0, sizeof(ex));
	rc = occ_sandbox_bash_ex(&c, command, workdir, timeout_ms, &ex);
	if (rc != 0) {
		out->sandbox_fail = 1;
		snprintf(out->msg, sizeof(out->msg), "%s",
			 L_("控制台执行器调用失败"));
		occ_sandbox_exec_free(&ex);
		return 0;
	}
	out->out = ex.out;
	out->len = ex.out_len;
	out->exit_code = ex.exit_code;
	out->timed_out = ex.timed_out;
	out->phase = ex.phase;
	out->sandbox_fail = ex.rc != 0;
	if (ex.err[0])
		snprintf(out->msg, sizeof(out->msg), "%.300s", ex.err);
	ex.out = NULL;
	occ_sandbox_exec_free(&ex);
	return 0;
}

void occ_console_audit(const char *command, const char *workdir,
		       const char *result, const char *danger,
		       long long dur_ms)
{
	char args[512];
	char chex[OCC_SHA256_HEX + 1];
	char cwd_clean[208];
	enum ai_policy_mode mode = AI_POLICY_MODE_RESTRICTED;
	uid_t uid;
	int trunc = 0;

	if (!ai_policy_audit_ex)
		return;
	uid = getuid();
	if (ai_policy_mode_for_uid)
		mode = ai_policy_mode_for_uid(uid);
	/* 安全红线：/~ 是人类输入，命令可能含 token/口令——审计只落
	 * SHA-256 摘要与长度，绝不落命令原文（内置 pwd/cd 同口径）。
	 * cwd 按计划 §4.2 保留可读（控制字符→空格、≤200B，运维可对账）；
	 * W2 审计同由 console_redacted_args_json 脱敏 command。 */
	console_sha256_hex(command, chex);
	(void)w2_audit_copy(cwd_clean, 201, 0,
			    workdir && workdir[0] ? workdir : "-", &trunc);
	snprintf(args, sizeof(args),
		 "cmd_sha256=%s; cmd_len=%zu; cwd=%s; dur=%lldms",
		 chex, command ? strlen(command) : 0, cwd_clean, dur_ms);
	(void)ai_policy_audit_ex(uid, mode, "console-shell", args,
				 result ? result : "-", NULL,
				 danger ? danger : "-", "console");
}

/* ---- B4 §B：统一 R 审计 ----
 * 位置：occ_tool_exec 的 w2_done（args 释放）→ t1 之后、trace 之前，
 * 恰一次。判定=tool_self_audits（仅 netlink_sense，内部 ks_audit 已
 * 自记，防双行）→ 已注册（occ_tool_is_known）→ 有效风险 R。覆盖既有
 * read/glob/grep、15 件新 read 工具（OCC_READ_TOOLS）、recall（启用
 * 时）；W2 路径走 w2_audit（有效风险非 R，本面不触发，不重复）；
 * task 是 W1 且走 §4.4 专属审计（task_audit_spawn/return），本面不重复。
 * 审计字段：result=OK/ERROR、danger="R"、confirm_source="read-tool"、
 * lease=NULL；args 是 k=v; 摘要（≤240B，仅 ASCII）：路径/查询/单元/
 * 会话/包名做 sha256+_len，枚举/数字/布尔原值，绝不落原文/命令/输出；
 * 末尾固定 rc/dur_ms/bytes（有 meta.count 时先记 count）。审计失败
 * 忽略返回值、不加 stderr、不改变 rc/text（与 w2_audit 同哲学）。 */
#define R_AUDIT_MAX 240
#define R_AUDIT_RESERVE 48		/* 尾部 rc/dur_ms/bytes 预留 */

static int tool_self_audits(const char *name)
{
	return name && !strcmp(name, OCC_T_NETLINK_SENSE);
}

static void r_dig_append(char *out, size_t cap, size_t *n, const char *fmt, ...)
{
	char tmp[208];
	va_list ap;
	int len;

	va_start(ap, fmt);
	len = vsnprintf(tmp, sizeof(tmp), fmt, ap);
	va_end(ap);
	if (len <= 0 || *n + (size_t)len + R_AUDIT_RESERVE > cap)
		return;			/* 整字段放不下即弃（保尾部字段） */
	memcpy(out + *n, tmp, (size_t)len + 1);
	*n += (size_t)len;
}

static void r_dig_sha(char *out, size_t cap, size_t *n, const char *key,
		      const char *val)
{
	char hex[OCC_SHA256_HEX + 1];

	if (!val || !val[0]) {
		r_dig_append(out, cap, n, "%s=-; ", key);
		return;
	}
	if (occ_sha256_hex(val, strlen(val), hex) != 0)
		memset(hex, '0', OCC_SHA256_HEX), hex[OCC_SHA256_HEX] = '\0';
	r_dig_append(out, cap, n, "%s_sha256=%s; %s_len=%zu; ", key, hex, key,
		     strlen(val));
}

/* 枚举/数字/布尔原值：JSON 值 → ASCII 安全文本（非白名单字符替 '_'；
 * 缺失/类型不符 → "-"）。 */
static void r_dig_val(char *out, size_t cap, size_t *n, const char *key,
		      const aik_json *root)
{
	const aik_json *v = root ? aik_json_get(root, key) : NULL;
	char buf[96];
	size_t i;

	if (!v) {
		r_dig_append(out, cap, n, "%s=-; ", key);
		return;
	}
	switch (aik_json_typeof(v)) {
	case AIK_JSON_BOOL:
		snprintf(buf, sizeof(buf), "%d", aik_json_bool(v));
		break;
	case AIK_JSON_INT:
		snprintf(buf, sizeof(buf), "%lld", aik_json_int(v));
		break;
	case AIK_JSON_STR: {
		const char *s = aik_json_str(v);

		snprintf(buf, sizeof(buf), "%.80s", s ? s : "");
		for (i = 0; buf[i]; i++)
			if (!((buf[i] >= 'a' && buf[i] <= 'z') ||
			      (buf[i] >= 'A' && buf[i] <= 'Z') ||
			      (buf[i] >= '0' && buf[i] <= '9') ||
			      buf[i] == '.' || buf[i] == '_' || buf[i] == '-' ||
			      buf[i] == ':' || buf[i] == '/'))
				buf[i] = '_';
		if (!buf[0])
			strcpy(buf, "-");
		break;
	}
	default:
		strcpy(buf, "-");
		break;
	}
	r_dig_append(out, cap, n, "%s=%s; ", key, buf);
}

/* 输出树里取 JSON 键 key，但审计标签用 label（file_hash 的 bytes →
 * file_bytes，避开尾部 bytes= 重复）。 */
static void r_dig_key_as(char *out, size_t cap, size_t *n, const char *label,
			 const aik_json *root, const char *key)
{
	const aik_json *v = root ? aik_json_get(root, key) : NULL;

	if (v && aik_json_typeof(v) == AIK_JSON_INT)
		r_dig_append(out, cap, n, "%s=%lld; ", label, aik_json_int(v));
	else if (v && aik_json_typeof(v) == AIK_JSON_BOOL)
		r_dig_append(out, cap, n, "%s=%d; ", label, aik_json_bool(v));
	else
		r_dig_append(out, cap, n, "%s=-; ", label);
}

static void r_audit_digest(const char *name, const char *args_json, int rc,
			   long long dur_ms, size_t bytes,
			   const char *out_text, char *out, size_t cap)
{
	aik_json *root = NULL;
	aik_json *oroot = NULL;
	const aik_json *ometa = NULL;
	const aik_json *odata = NULL;
	const aik_json *ocount = NULL;
	size_t n = 0;

	out[0] = '\0';
	if (args_json && args_json[0] && strcmp(args_json, "{}") != 0)
		root = aik_json_parse(args_json, strlen(args_json), NULL, 0);
	if (out_text && out_text[0]) {
		oroot = aik_json_parse(out_text, strlen(out_text), NULL, 0);
		if (oroot) {
			ometa = aik_json_get(oroot, "meta");
			odata = aik_json_get(oroot, "data");
			ocount = aik_json_get(ometa, "count");
		}
	}

	if (!strcmp(name, OCC_T_SERVICE_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "unit", root ?
			  aik_json_str(aik_json_get(root, "unit")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_LOG_QUERY)) {
		r_dig_val(out, cap, &n, "source", root);
		r_dig_sha(out, cap, &n, "unit", root ?
			  aik_json_str(aik_json_get(root, "unit")) : NULL);
		r_dig_val(out, cap, &n, "priority", root);
		r_dig_sha(out, cap, &n, "since", root ?
			  aik_json_str(aik_json_get(root, "since")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
		r_dig_val(out, cap, &n, "redacted", ometa);
	} else if (!strcmp(name, OCC_T_PROCESS_LIST)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_val(out, cap, &n, "pid", root);
		r_dig_val(out, cap, &n, "sort", root);
		r_dig_val(out, cap, &n, "limit", root);
		r_dig_val(out, cap, &n, "include_cmdline", root);
	} else if (!strcmp(name, OCC_T_DISK_USAGE)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "path", root ?
			  aik_json_str(aik_json_get(root, "path")) : NULL);
		r_dig_val(out, cap, &n, "depth", root);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_PKG_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "package", root ?
			  aik_json_str(aik_json_get(root, "package")) : NULL);
		r_dig_sha(out, cap, &n, "query", root ?
			  aik_json_str(aik_json_get(root, "query")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_SESSION_LIST)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "session", root ?
			  aik_json_str(aik_json_get(root, "session")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_BOOT_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_val(out, cap, &n, "limit", root);
		r_dig_append(out, cap, &n, "slots_present=%d; ",
			     aik_json_get(odata, "slots") ? 1 : 0);
	} else if (!strcmp(name, OCC_T_FIREWALL_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_val(out, cap, &n, "family", root);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_TIME_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
	} else if (!strcmp(name, OCC_T_CGROUP_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "path", root ?
			  aik_json_str(aik_json_get(root, "path")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_UPGRADE_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_CONNTRACK_LIST)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_val(out, cap, &n, "proto", root);
		r_dig_sha(out, cap, &n, "src", root ?
			  aik_json_str(aik_json_get(root, "src")) : NULL);
		r_dig_sha(out, cap, &n, "dst", root ?
			  aik_json_str(aik_json_get(root, "dst")) : NULL);
		r_dig_val(out, cap, &n, "limit", root);
	} else if (!strcmp(name, OCC_T_FILE_HASH)) {
		r_dig_sha(out, cap, &n, "path", root ?
			  aik_json_str(aik_json_get(root, "path")) : NULL);
		r_dig_val(out, cap, &n, "algo", root);
		r_dig_key_as(out, cap, &n, "file_bytes", odata, "bytes");
		r_dig_val(out, cap, &n, "max_bytes", root);
		r_dig_val(out, cap, &n, "truncated", odata);
	} else if (!strcmp(name, OCC_T_POLICY_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
		r_dig_sha(out, cap, &n, "key", root ?
			  aik_json_str(aik_json_get(root, "key")) : NULL);
		r_dig_append(out, cap, &n, "users=%zu; ",
			     aik_json_count(aik_json_get(odata, "users")));
	} else if (!strcmp(name, OCC_T_AUDIT_STATUS)) {
		r_dig_val(out, cap, &n, "action", root);
	} else if (!strcmp(name, OCC_T_RECALL)) {
		r_dig_sha(out, cap, &n, "query", root ?
			  aik_json_str(aik_json_get(root, "query")) : NULL);
		r_dig_val(out, cap, &n, "layer", root);
	} else if (!strcmp(name, OCC_T_READ)) {
		r_dig_sha(out, cap, &n, "path", root ?
			  aik_json_str(aik_json_get(root, "path")) : NULL);
	} else if (!strcmp(name, OCC_T_GLOB) ||
		   !strcmp(name, OCC_T_GREP)) {
		r_dig_sha(out, cap, &n, "pattern", root ?
			  aik_json_str(aik_json_get(root, "pattern")) : NULL);
		r_dig_sha(out, cap, &n, "path", root ?
			  aik_json_str(aik_json_get(root, "path")) : NULL);
	}
	/* meta.count（B4 新工具信封有；legacy 非 JSON 输出无） */
	if (ocount && aik_json_typeof(ocount) == AIK_JSON_INT)
		r_dig_append(out, cap, &n, "count=%lld; ",
			     aik_json_int(ocount));
	/* 尾部固定：rc/dur_ms/bytes（不足保证预留） */
	{
		char tail[R_AUDIT_RESERVE];
		int tl = snprintf(tail, sizeof(tail), "rc=%d; dur_ms=%lld; "
				  "bytes=%zu", rc ? 1 : 0, dur_ms, bytes);
		size_t tln = (tl > 0) ? (size_t)tl : 0;

		/* M7：snprintf 截断时返回值可能 ≥ sizeof(tail)，先 clamp 再
		 * memcpy，避免越界读。 */
		if (tln >= sizeof(tail))
			tln = sizeof(tail) - 1;
		if (tln > 0 && n + tln + 1 <= cap) {
			memcpy(out + n, tail, tln + 1);
			n += tln;
		}
	}
	if (root)
		aik_json_free(root);
	if (oroot)
		aik_json_free(oroot);
}

static void r_audit(const char *name, const char *args_json, int rc,
		    long long dur_ms, size_t bytes, const char *out_text)
{
	char digest[R_AUDIT_MAX];
	enum ai_policy_mode mode = AI_POLICY_MODE_RESTRICTED;
	uid_t uid;

	if (!ai_policy_audit_ex)
		return;			/* 未链 policy：跳过 */
	uid = getuid();
	if (ai_policy_mode_for_uid)
		mode = ai_policy_mode_for_uid(uid);
	r_audit_digest(name, args_json, rc, dur_ms, bytes, out_text, digest,
		       sizeof(digest));
	(void)ai_policy_audit_ex(uid, mode, name, digest,
				 rc ? "ERROR" : "OK", NULL, "R",
				 "read-tool");
}

/* 判定一次调用是否落统一 R 审计（§B.1 五条）。 */
static int tool_r_audit(const occ_tool_ctx *c, const char *name,
			const char *args_json)
{
	const char *risk;

	if (!name)
		return 0;
	if (tool_self_audits(name))
		return 0;
	if (!occ_tool_is_known(name))
		return 0;
	risk = occ_tool_effective_risk(c, name, args_json);
	return risk && !strcmp(risk, "R");
}

/* ---- 单入口 ---- */

void occ_tool_result_free(occ_tool_result *r)
{
	if (!r)
		return;
	free(r->text);
	memset(r, 0, sizeof(*r));
}

/* ---- sec2 1.3：三件默认只读工具的门前面 ----
 * read/grep/glob 的 path 落在只读拒绝面（凭据/审计/席位/桥接点名名单、
 * ~/.occ 树）即拒绝：一行 DENY confirm=protected 的审计 + 人话回话。
 * 不改默认工具清单、不改请求字节——工具照常注册、名称/参数表/描述
 * 不动，拒绝发生在执行面。回话不回显命中详情（命中哪一类不说），不
 * 泄露文件内容，也不断言存在与否（拒在开文件之前）。glob/grep 走查
 * 里的剪枝在工具本体（grep_walk/grep_file/glob_walk_dir）另做——受
 * 保护树的子树不进、命中拒绝面的结果不列。 */
static int protected_read_target(const occ_tool_ctx *ctx, const char *name,
				 const char *args_json, occ_args *a,
				 occ_obuf *o)
{
	const char *raw;
	char abs[4096];

	if (strcmp(name, OCC_T_READ) && strcmp(name, OCC_T_GREP) &&
	    strcmp(name, OCC_T_GLOB))
		return 0;
	raw = args_str(a, "path");
	if (raw && raw[0] &&
	    resolve_arg_path(ctx, raw, abs, sizeof(abs)) == 0 &&
	    occ_read_denied(abs)) {
		occ_ob_puts(o, L_("ERROR: DENIED: 路径命中只读拒绝面（AI 凭据、审计账本、桌面席位令牌、桥接凭据、系统口令/私钥、会话库）——只读工具不读取："));
		occ_ob_puts(o, abs);
		w2_audit(name, args_json, "DENY", "protected");
		return 1;
	}
	return 0;
}

/* ---- sec2 1.2：门前的受保护判定 ----
 * 五件宿主写类工具（write/edit/rm/mv/mkdir）在进 plan 门、只读入口、
 * 用户档位与 W2 门之前，先判目标是否落在受保护树（~/.occ、
 * ~/.aikernel；mv 源与目标两端各判）：命中即一行 DENY confirm=protected
 * 的审计 + 与执行面守卫同一句拒绝文案（write_target_refusal），不再
 * 进门、不再问人——特权档带确认也不弹卡，「先问后拒」到此为止；受
 * 保护是最具体的拒绝原因，任何入口与档位都不豁免。执行面守卫保留作
 * 兜底：检查与使用之间的时间窗、不经 occ_tool_exec 的调用方（sec1
 * 口径不变）。路径解析不出来（raw 缺失/无法归一）不在此拦——交给工
 * 具本体与守卫按各自的面回话。审计写失败不改裁决（w2_audit 同哲学）。 */
static int protected_write_target(const occ_tool_ctx *ctx, const char *name,
				  const char *args_json, occ_args *a,
				  occ_obuf *o)
{
	int is_mv = !strcmp(name, OCC_T_MV);
	const char *raw;
	char abs[4096];

	if (strcmp(name, OCC_T_WRITE) && strcmp(name, OCC_T_EDIT) &&
	    strcmp(name, OCC_T_RM) && strcmp(name, OCC_T_MKDIR) && !is_mv)
		return 0;
	raw = args_str(a, is_mv ? "src" : "path");
	if (raw && raw[0] &&
	    resolve_arg_path(ctx, raw, abs, sizeof(abs)) == 0 &&
	    (occ_abs_under_home_occ(abs) || occ_abs_under_home_aikernel(abs))) {
		write_target_refusal(o, abs);
		w2_audit(name, args_json, "DENY", "protected");
		return 1;
	}
	if (is_mv) {
		raw = args_str(a, "dst");
		if (raw && raw[0] &&
		    resolve_arg_path(ctx, raw, abs, sizeof(abs)) == 0 &&
		    (occ_abs_under_home_occ(abs) ||
		     occ_abs_under_home_aikernel(abs))) {
			write_target_refusal(o, abs);
			w2_audit(name, args_json, "DENY", "protected");
			return 1;
		}
	}
	return 0;
}

/* ---- bash 显式 workdir 的门前面 ----
 * bash 的 workdir 显式给出且落在受保护树（~/.aikernel、~/.occ）时，
 * 沙箱会把它以读写挂进沙箱——宿主五件写工具进不去的树，bash 从这个
 * 后门进得去（沙箱内一条命令就能改审计记录、模型密钥、会话库）。门
 * 前与写工具同款：显式 workdir 命中两棵树的强判定
 * （occ_abs_under_home_protected——字面、字面规范化、/root/<树> 不看
 * HOME、链接跟到目标、跟不动按拒）即拒绝——不进沙箱、一行 DENY
 * confirm=protected 审计、与写工具同一句拒绝文案；任何档位与确认都
 * 不豁免，确认面不被问。路径按 bash 执行面同款解析（相对按工作目录，
 * 存在则 realpath 归一；不存在的目标走「最近现存祖先+缺失后缀」同
 * 口径），判定的是真源路径。解析不出来不在此拦——交给执行面按
 * 「workdir 不存在/不可用」诚实拒绝。执行面（sb_nonroot_workdir 显式
 * 分支）另有同判定兜底：不经 occ_tool_exec 的调用方（控制台 /~——它
 * 在 occ_console_bash 里有自己的门前判定）与判后到挂载之间的时间窗。 */
static int protected_bash_workdir(const occ_tool_ctx *ctx, const char *name,
				  const char *args_json, occ_args *a,
				  occ_obuf *o)
{
	const char *raw;
	char abs[4096];

	if (strcmp(name, OCC_T_BASH))
		return 0;
	raw = args_str(a, "workdir");
	if (!raw || !raw[0])
		return 0;
	if (resolve_arg_path(ctx, raw, abs, sizeof(abs)))
		return 0;
	if (!occ_abs_under_home_protected(abs))
		return 0;
	write_target_refusal(o, abs);
	w2_audit(name, args_json, "DENY", "protected");
	return 1;
}

int occ_tool_exec(const occ_tool_ctx *ctx, const char *name,
		  const char *call_id, const char *args_json,
		  occ_tool_result *out)
{
	occ_args a;
	occ_obuf o;
	long long t0, t1;
	int rc = 0;
	char err[160];
	char wd[200];		/* O-9：W2 理由 */
	occ_tool_ctx c;

	if (!ctx || !name || !out)
		return -1;
	memset(out, 0, sizeof(*out));
	memset(&o, 0, sizeof(o));
	c = *ctx;
	if (!c.timeout_ms) {
		const char *e = getenv("OCC_TOOL_TIMEOUT_MS");

		c.timeout_ms = (e && atoll(e) > 0) ? atoll(e) :
			       OCC_TOOL_TIMEOUT_DEF_MS;
	}
	args_init(&a, args_json);
	t0 = occ_monotonic_ms();
	/* B5.3 §4.2 S3/S4：child 工具表外名字=未知工具 (child)——任何执行
	 * 面都不可达（bash/task/netcfg/model 四件/netlink_sense 全在此拦掉；
	 * 定义面/known/risk 另有同口径过滤，此处兜底）。 */
	if (occ_child_mode() && !occ_child_tool_allowed(name)) {
		occ_ob_printf(&o, L_("ERROR: 未知工具「%s」(child 模式：可用 "
			"read/glob/grep/recall + 只读工具 + write/edit/rm/mv/mkdir，"
			"无 bash/task)"), name);
		rc = -1;
		goto w2_done;
	}
	/* sec2 1.2：门前的受保护判定（先于 plan/只读入口/档位/W2 门；
	 * 命中即 DENY/protected 一行审计 + 与守卫同一句拒绝文案，不再
	 * 进门、不再问人）。 */
	if (protected_write_target(&c, name, args_json, &a, &o)) {
		rc = -1;
		goto w2_done;
	}
	/* sec2 1.3：三件默认只读工具的门前面（path 命中只读拒绝面
	 * 即 DENY/protected；走查/通配里的剪枝在工具本体另做）。 */
	if (protected_read_target(&c, name, args_json, &a, &o)) {
		rc = -1;
		goto w2_done;
	}
	/* bash 显式 workdir 指进受保护树的门前面（命中即 DENY/protected，
	 * 先于 plan/只读入口/档位/W2 门——确认面不被问，沙箱不拉起）。 */
	if (protected_bash_workdir(&c, name, args_json, &a, &o)) {
		rc = -1;
		goto w2_done;
	}
	/* B2 §4.3 / B5.3 §4.3（plan v2）：plan 只读门——必须先于 W2 判定
	 * （plan 是硬拒，不能先弹确认面板再拒）。白名单判定收敛到单一函数
	 * occ_tool_plan_allows（与 occ_console_bash 同源）：read/glob/grep/
	 * recall/15 件 read/netcfg-show/netlink_sense 放行，bash 全拒，
	 * 未知 fail-closed。审计恰一行 result=DENY confirm=plan，参数经
	 * w2_audit_digest 白名单（content/oldString/newString 等不入审计）。 */
	if (c.plan_mode && !occ_tool_plan_allows(&c, name, args_json)) {
		const char *risk = occ_tool_effective_risk(&c, name, args_json);

		w2_audit(name, args_json, "DENY", "plan");
		occ_ob_printf(&o, L_("ERROR: DENIED: plan 模式：只读调研，写入已禁用（tool=%s risk=%s）"), name, risk);
		rc = -1;
		goto w2_done;
	}
	/* B5 §4.3（W1）：桌面入口只开只读面——非 R 工具在 W2 判定
	 * 之前硬拒（不弹确认面；写/执行的确认通道是 B5 后半）。
	 * 风险口径与 plan 门同一真源；审计一行 DENY/readonly-entry。
	 * 其它入口 read_only=0（零行为变化）。 */
	if (c.read_only) {
		const char *risk = occ_tool_effective_risk(&c, name,
							   args_json);

		if (strcmp(risk, "R") != 0) {
			w2_audit(name, args_json, "DENY", "readonly-entry");
			occ_ob_printf(&o, L_("ERROR: DENIED: 桌面入口当前只开只读面（tool=%s risk=%s）——写面待确认通道（B5 后半）"), name, risk);
			rc = -1;
			goto w2_done;
		}
	}
	/* LD-01：用户只读档（permission_mode=readonly）——非 R 一律拒、
	 * 不询问。判定复用 occ_tool_effective_risk 单一真源（与 plan/
	 * read_only 门同源，不另立口径）。仅交互面生效（headless -p
	 * 不受档位影响，拍板 4）；plan 门在前——plan 开时拒绝行审计
	 * confirm=plan，只读档自己的拒绝行 confirm=tier-readonly（与
	 * plan / readonly-entry 可区分；两者叠加都只放 R，行为不矛盾）。 */
	if (c.w2 && c.w2->confirm &&
	    c.w2->user_tier == OCC_USER_TIER_READONLY) {
		const char *risk = occ_tool_effective_risk(&c, name,
							   args_json);

		if (strcmp(risk, "R") != 0) {
			w2_audit(name, args_json, "DENY", "tier-readonly");
			occ_ob_printf(&o, L_("ERROR: DENIED: 只读档（permission_mode=readonly）：仅放行只读工具，不执行写入/运行（tool=%s risk=%s）"), name, risk);
			rc = -1;
			goto w2_done;
		}
	}
	/* B5 后半（桌面 confirm 模式）：W1 写面人工确认门。门序
	 * plan→read_only→W1→W2；仅 confirm_writes=1 生效（TUI/-p/plain
	 * 桌面入口零行为变化）。会话放行表命中→免问（ALLOW/session）；
	 * 否则 confirm()==1 放行（CONFIRM=yes/<src>），拒绝/无确认面→
	 * 审计一行并拒。W1 目标在域内，不放 w2_confirmed（域外写本来就
	 * 是 W2，走下面的 W2 门）。 */
	if (c.confirm_writes) {
		const char *risk;

		if (!c.w2) {
			/* 配置错误必须 fail-closed：绝不因缺门而免确认写 */
			w2_audit(name, args_json, "DENY", "confirm-no-gate");
			occ_ob_printf(&o,
				      L_("ERROR: DENY: 桌面确认门未初始化（tool=%s）"),
				      name);
			rc = -1;
			goto w2_done;
		}
		/* B5.3 §4.3（plan v2）：W1 确认门以 occ_tool_effective_risk
		 * 为唯一真源（旧实现用 occ_w2_classify——task 无分支落 R，
		 * 派发漏确认）。classify 仅填 W1/W2 人话理由（wd）；两者不
		 * 一致时一律以 effective_risk 为准。 */
		risk = occ_tool_effective_risk(&c, name, args_json);
		(void)occ_w2_classify(&c, name, args_json, wd, sizeof(wd));

		if (strcmp(risk, "W1") == 0) {
			struct occ_w2_gate *g = c.w2;
			const char *src = (g->confirm_source &&
					   g->confirm_source[0]) ?
				g->confirm_source : "tui";
			char refused[64];
			int allowed = 0, i;

			w2_reason_key(g->last_key, sizeof(g->last_key),
				      name, wd);
			g->ses_allowable = 1;
			snprintf(g->last_tool, sizeof(g->last_tool), "%s",
				 name);
			snprintf(g->last_risk, sizeof(g->last_risk), "W1");
			w2_audit_digest(name, args_json, g->last_digest,
					sizeof(g->last_digest));
			for (i = 0; i < g->ses_allow_n; i++)
				if (!strcmp(g->ses_allow[i], g->last_key)) {
					g->ses_allow_hits++;
					w2_audit(name, args_json, "ALLOW",
						 "session");
					allowed = 1;
					break;
				}
			if (!allowed && g->confirm &&
			    g->confirm(g->ud, L_("W1 操作确认"), wd) == 1) {
				w2_audit(name, args_json, "CONFIRM=yes", src);
				allowed = 1;
			}
			if (!allowed) {
				g->denied++;
				snprintf(refused, sizeof(refused), "%s-refused",
					 src);
				w2_audit(name, args_json,
					 g->confirm ? "CONFIRM=no" :
					 "CONFIRM=unattended",
					 g->confirm ? refused : "none");
				occ_ob_printf(&o, L_("ERROR: W1 拒绝（%s：%s）——%s"),
					      name, wd[0] ? wd : "?",
					      g->confirm ?
					      L_("已按您的选择取消") :
					      L_("无人确认，默认拒绝"));
				rc = -1;
				goto w2_done;
			}
		}
	}
	/* LD-01（B）：auto/full 档（交互面）W1 自动放行留一行审计——
	 * result=ALLOW confirm=auto|full，与 W2 自动放行同口径（用户要能
	 * 在审计里查到 AI 改过什么）。桌面 confirm_writes 的 W1 确认/
	 * 会话放行行不受影响（其块内已出审计，!c.confirm_writes 防重复）；
	 * headless confirm==NULL 不写——-p 行为零变化（拍板 4）。R/W2 不进
	 * 本行（R 无需审计、W2 由 w2_gate_decide 出行）。 */
	if (!c.confirm_writes && c.w2 && c.w2->confirm &&
	    (c.w2->user_tier == OCC_USER_TIER_AUTO ||
	     c.w2->user_tier == OCC_USER_TIER_FULL)) {
		const char *risk = occ_tool_effective_risk(&c, name, args_json);

		if (risk && strcmp(risk, "W1") == 0)
			w2_audit(name, args_json, "ALLOW",
				 c.w2->user_tier == OCC_USER_TIER_AUTO ?
				 "auto" : "full");
	}
	/* O-9/O-4（UX-O §2）：W2 确认门（ctx->w2==NULL=嵌入/测试面
	 * 零行为变化；命中→allow_w2/tier/confirm 三态裁决） */
	if (c.w2 && strcmp(occ_w2_classify(&c, name, args_json,
					   wd, sizeof(wd)), "W2") == 0) {
		/* O-18：归一理由键暂存 gate（decide 查会话放行表与 TUI s
		 * 应答侧入表共用）。B2 路 B：model_install/model_remove
		 * 每次显式确认——ses_allowable=0（decide 跳过放行表、TUI
		 * s 应答经 occ_w2_ses_allow_add_if_allowed 被拒）。
		 * LD-01：auto 档「W2 同类问一次」覆盖 model 两件（拍板：
		 * auto 档 install/remove 也问一次、s 可入表）；readonly 档
		 * 不可达、full 档不查表——该位只在 headless（表恒空）维持
		 * B2 原值，行为零变化。 */
		w2_reason_key(c.w2->last_key, sizeof(c.w2->last_key),
			      name, wd);
		c.w2->ses_allowable =
			c.w2->user_tier == OCC_USER_TIER_AUTO ? 1 :
			!(strcmp(name, OCC_T_MODEL_INSTALL) == 0 ||
			  strcmp(name, OCC_T_MODEL_REMOVE) == 0);
		/* B5 后半：确认面展示字段（桌面 confirm 模式的 C 帧取用；
		 * TUI/headless 不读——零行为变化） */
		snprintf(c.w2->last_tool, sizeof(c.w2->last_tool), "%s", name);
		snprintf(c.w2->last_risk, sizeof(c.w2->last_risk), "W2");
		w2_audit_digest(name, args_json, c.w2->last_digest,
				sizeof(c.w2->last_digest));
		if (!w2_gate_decide(&c, name, wd, args_json, &o, 0)) {
			rc = -1;
			goto w2_done;
		}
		/* J-7=A（P-52 刀2）：门已放行（confirm 确认/allow_w2 开
		 * 门）——标记下传 write_guard，特权档越界写豁免放行 */
		c.w2_confirmed = 1;
	}
	if (!strcmp(name, OCC_T_READ)) {
		rc = tool_read(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_WRITE)) {
		rc = tool_write(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_EDIT)) {
		rc = tool_edit(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_GLOB)) {
		rc = tool_glob(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_GREP)) {
		rc = tool_grep(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_BASH)) {
		rc = tool_bash(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_RM)) {
		/* O-17：文件管理三件（宿主面；无开关恒注册） */
		rc = tool_rm(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_MV)) {
		rc = tool_mv(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_MKDIR)) {
		rc = tool_mkdir(&c, &a, &o);
	} else if (!strcmp(name, OCC_T_NETCFG)) {
		/* C-P2a：开关关=未知工具面（差分红线：默认清单零变化） */
		if (!occ_netcfg_tools_enabled()) {
			occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir）"), name);
			rc = -1;
		} else {
			rc = tool_netcfg(&c, &a, &o);
		}
	} else if (!strcmp(name, OCC_T_TASK)) {
		/* E3 第七工具：开关关=未知工具面（清单不含 task）；
		 * 开=五动作（内部再校验 ctx->orch） */
		if (!occ_orch_tools_enabled()) {
			occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir）"), name);
			rc = -1;
		} else {
			rc = tool_task(&c, &a, &o);
		}
	} else if (!strcmp(name, OCC_T_RECALL)) {
		/* E6 第八工具 + B4 §D 单列：开关（ORCH||RECALL）关=未知
		 * 工具面；开=记忆检索。task 仍仅 ORCH（见上）。 */
		if (!occ_recall_tool_enabled()) {
			occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir）"), name);
			rc = -1;
		} else {
			rc = tool_recall(&c, &a, &o);
		}
	} else if (!strcmp(name, OCC_T_MODEL_INSTALL) ||
		   !strcmp(name, OCC_T_MODEL_BENCHMARK) ||
		   !strcmp(name, OCC_T_MODEL_REMOVE)) {
		/* B2 路 B：model 生命周期工具。开关关=未知工具面（默认
		 * 清单/请求字节零变化）；开=model_tools.c 真执行面。 */
		if (!occ_model_tools_enabled()) {
			occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir）"), name);
			rc = -1;
		} else if (!occ_model_tool_exec) {
			occ_ob_printf(&o, L_("ERROR: model 工具执行面未链接（occ_tools/model_tools.o 缺失）"));
			rc = -1;
		} else {
			char *mt = NULL;

			rc = occ_model_tool_exec(&c, name, args_json, &mt);
			if (mt) {
				occ_ob_puts(&o, mt);
				free(mt);
			}
		}
		} else if (!strcmp(name, OCC_T_NETLINK_SENSE)) {
			/* B2 §4.3 路 C：内核感知（R）。开关关=未知工具面
			 * （默认清单零变化）；开=kernel_tools.c 真执行面。 */
			if (!occ_kernel_tools_enabled()) {
				occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir）"), name);
				rc = -1;
			} else if (!occ_kernel_tool_exec) {
				occ_ob_printf(&o, L_("ERROR: netlink_sense 执行面未链接（occ_tools/kernel_tools.o 缺失）"));
				rc = -1;
			} else {
				char *kt = NULL;

				rc = occ_kernel_tool_exec(&c, name, args_json,
							  &kt);
				if (kt) {
					occ_ob_puts(&o, kt);
					free(kt);
				}
			}
		} else if (occ_read_tools_enabled() && occ_read_tool_known &&
			   occ_read_tool_known(name) &&
			   !occ_tools_overflow(occ_tools_flag_key())) {
			/* B4 §A：15 件宿主只读工具（R）。开关关/容量溢出=
			 * 落到下方未知工具面（fail-closed，不假成功）；执行
			 * 面未链接=诚实 ERROR（差分红线：绝不空成功）。 */
			if (!occ_read_tool_exec) {
				occ_ob_printf(&o, L_("ERROR: %s 执行面未链接（occ_tools/read_tools.o 缺失）"), name);
				rc = -1;
			} else {
				char *rt = NULL;

				rc = occ_read_tool_exec(&c, name, args_json,
							&rt);
				if (rt) {
					occ_ob_puts(&o, rt);
					free(rt);
				}
			}
		} else {
			occ_ob_printf(&o, L_("ERROR: 未知工具「%s」（可用：read/write/edit/glob/grep/bash/rm/mv/mkdir%s%s%s%s%s）"), name,
				      occ_orch_tools_enabled() ? "/task" : "",
				      occ_recall_tool_enabled() ? "/recall" : "",
				      occ_netcfg_tools_enabled() ?
				      "/config_write_network" : "",
				      occ_model_tools_enabled() ?
				      "/model_install/model_benchmark/model_remove" : "",
				      occ_kernel_tools_enabled() ?
				      "/netlink_sense" : "");
			rc = -1;
		}
w2_done:
	args_free(&a);
	t1 = occ_monotonic_ms();

	/* B4 §B：统一 R 审计（w2_done 之后、trace 之前，恰一次）。判定=
	 * 已注册 + 有效风险 R + 非 netlink_sense（其内部 ks_audit 自记）；
	 * W2 路径有效风险非 R，不会与本行重复。审计失败不改 rc/text。 */
	if (tool_r_audit(&c, name, args_json))
		r_audit(name, args_json, rc, t1 - t0, o.total, o.buf);

	if (o.truncated) {
		/* 截断注记：缓冲已满，直接落尾部 slack（buf 容量
		 * MAX+256，len≤MAX，note≤96——必然放得下） */
		char note[96];
		size_t nl = (size_t)snprintf(note, sizeof(note), L_("\n…[truncated %zu B]"), o.total - o.len);

		if (o.len + nl + 1 <= sizeof(o.buf)) {
			memcpy(o.buf + o.len, note, nl + 1);
			o.len += nl;
		}
	}
	if (!o.len)
		occ_ob_puts(&o, L_("（无输出）"));
	out->text = strdup(o.buf[0] ? o.buf : L_("（无输出）"));
	out->rc = rc ? 1 : 0;
	out->dur_ms = t1 - t0;
	out->out_bytes = o.total;

	/* trace（永不阻断；失败仅 stderr 警告一次） */
	occ_trace_tool(c.trace_dir, c.session_id, c.msg_id, name,
		       args_json, out->rc, out->dur_ms, out->out_bytes);

	/* durable：occ_toolcall 行 + tool 结果消息单事务落库
	 * （先落库再回灌——loop 下轮从库重读） */
	if (c.db && c.session_id && c.msg_id) {
		char msg_id[OCC_ID_LEN];

		if (occ_tool_record(c.db, c.session_id, c.msg_id, name,
				    args_json ? args_json : "{}",
				    out->text, out->rc, out->dur_ms,
				    call_id, msg_id, sizeof(msg_id),
				    out->toolcall_id,
				    sizeof(out->toolcall_id),
				    err, sizeof(err)))
			fprintf(stderr, L_("occ-tool: durable record 失败：%s\n"), err);
	}
	return out->rc;
}
