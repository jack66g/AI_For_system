/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tui_view.h - occ TUI 视图框架：布局 + 事件队列 + 30fps 主循环（T9c2）
 *
 * 结构（OCD §1；E 方案改版后）：转写区/输入区各一圈单线框（框线
 * 零文字）+ 全宽一行 footer；会话侧栏 ctrl+b 展开（22 列 C 形态合体
 * 框；宽 <60 强制收起）。旧回落路径（fill_usage 缺）保留 T1 两行
 * （元数据行/状态行）形态。tui_chat 双段 scrollbox 不变。
 *
 * 线程模型（T9C2-PROGRESS 裁定 2/3）：worker 线程跑 occ_loop_run，
 * sink 回调 → tui_view_post（互斥事件环 + 自唤醒 pipe）→ 主循环
 * drain → 更新 chat 模型 → dirty → 30fps 渲染。主循环 poll(stdin∪pipe)。
 *
 * 中断（裁定 2）：运行中 Esc → hooks->on_interrupt（occ.c 置
 * occ_interrupt_flag + pthread_kill(worker, SIGINT)，复用 b2 通路；
 * 进屏后 SIGINT 处理器覆盖为仅置旗标，见 occ.c on_entered）。
 *
 * 取舍（报告）：OCD 双击 Esc 5s 武装窗口简化为运行中单 Esc 立即中断；
 * 侧栏宽度拖拽归 c3；转写区不回放历史（每进屏从空开始，裁定 12）。
 */
#ifndef OCC_TUI_VIEW_H
#define OCC_TUI_VIEW_H

#include <stddef.h>
#include <stdint.h>

#include "tui_chat.h"
#include "tui_core.h"
#include "tui_keymap.h"
#include "tui_overlay.h"
#include "tui_sidebar.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct tui_view tui_view;

/*
 * UXAB A+B：图形化 footer 供数结构（fill_usage 填充；全部字段可零）。
 * E 渲染形态（一行流 footer）：`[ctrl+b] 会话 · model · N% ·
 * ↑in ↓out ccr · cwd`（· dim、↑ 绿/↓ 正常/c 紫槽、水位按 tier 着色；
 * 会话名不出现在 footer）。
 * est=1 → 百分比前缀 `~`；fallback=1 → 百分比后缀 `*`
 *（P-45 从模型名后缀挪来——模型段含 /su 档标（… · 特权*），两星同形
 * 相叠曾致「特权*」假提权观感；catalog 未命中语义不变）。
 */
struct tui_footer {
	char model[64];		/* 模型 id（如 glm-5.3） */
	char cwd[160];		/* 尾段目录（空=不渲染尾段） */
	long long in;		/* ↑ input tokens */
	long long out;		/* ↓ output tokens */
	long long cache_read;	/* c cache read tokens */
	int pct;		/* 上下文占用 %（tui_usage_pct；<0 未知） */
	int est;		/* 1=估算（~ 前缀） */
	int fallback;		/* 1=catalog 未命中（百分比段 * 后缀） */
};

/*
 * 事件 kind：0..5 与 occ_sink_kind 逐位对齐（occ.c 直接透传 sink 事件，
 * 见 occ_loop.h）；6.. 为 view 本地事件。
 */
enum {
	TUI_VIEW_TEXT = 0,		/* == OCC_SINK_TEXT */
	TUI_VIEW_REASONING = 1,		/* == OCC_SINK_REASONING */
	TUI_VIEW_TOOL_START = 2,	/* == OCC_SINK_TOOL_START */
	TUI_VIEW_TOOL_END = 3,		/* == OCC_SINK_TOOL_END */
	TUI_VIEW_NOTICE = 4,		/* == OCC_SINK_NOTICE */
	TUI_VIEW_RESET = 5,		/* == OCC_SINK_RESET */
	TUI_VIEW_TURN_END = 6,		/* text=footer（可 NULL）；rc=0 正常 */
	/* ---- OCC-DEBT：历史回放（进屏//sessions 切换时 occ.c 投递；主线程
	 * 或 worker 均可 post——与 sink 事件同一队列） ---- */
	TUI_VIEW_HIST_USER = 7,		/* 定稿 user 消息（text） */
	TUI_VIEW_HIST_SEP = 8,		/* 「… 更早 N 条」分隔行（text） */
	TUI_VIEW_HIST_BEGIN = 9,	/* assistant 回放块开始（live 语义） */
	TUI_VIEW_HIST_CLEAR = 10,	/* 清空转写（切会话前旧内容） */
	/* ---- OCC-DEBT：异步结果回投（向导验证 worker → 主循环）；
	 * rc/text 语义由 occ.c 定义（0=成功 1=失败(text=错误) 2=取消） ---- */
	TUI_VIEW_ASYNC_RESULT = 11,
	/* ---- T2：增量历史加载的视口锚点（text=消息 id，rc=行偏移）。
	 * 投递顺序契约：HIST_CLEAR → 全部回放事件 → HIST_ANCHOR（最后）。 ---- */
	TUI_VIEW_HIST_ANCHOR = 12,
	TUI_VIEW_CONFIRM_REQ = 13,	/* O-9：W2 确认请求（worker→view）；
					 * text="标题\n详情"、rc=ov_id——view 开 y/n
					 * 面板；text 空=关确认面板（超时兜底） */
	/* ---- PL-1 B1：/~ 终端输出块（独立区域，不复用 notice）---- */
	TUI_VIEW_TERM_BEGIN = 14,	/* text=命令行；arg=cwd（仅留档） */
	TUI_VIEW_TERM_LINE = 15,	/* text=一行输出（不含换行） */
	TUI_VIEW_TERM_END = 16		/* text=块尾 `[exit=N · cwd=… · Nms]` */
};

/* P-52 病①：W2 确认面板 ov_id——与 occ.c 覆盖层枚举 OV_W2 同源单值
 * （occ.c 以本宏初始化，单一事实）；view 侧 y/n 单键应答需认得该面板 */
#define TUI_VIEW_OV_W2 22

/* occ.c 提供的钩子（全部主线程调用；on_submit/on_interrupt 例外见注） */
typedef struct {
	void *ud;
	/* 进屏成功后调一次（occ.c 在此覆盖 SIGINT 为仅置旗标处理器） */
	void (*on_entered)(void *ud);
	/* 用户提交非命令文本；0=accepted（worker 已启动），1=busy */
	int (*on_submit)(void *ud, const char *text, size_t len);
	/* 运行中 Esc：置中断旗标 + pthread_kill(worker, SIGINT) */
	void (*on_interrupt)(void *ud);
	/* slash 命令（/exit /clear /help 由 view 内置，不到这）；
	 * 返回 0=已处理，1=未知命令（view 出提示） */
	int (*on_command)(void *ud, const char *line);
	/* 元数据行：写主体 "occ · model · 12.3k/200k"（不含百分比——
	 * view 按返回的 pct 追加 " (N%)" 并按 70 黄/90 红着色；
	 * pct<0=未知则不加后缀）。
	 * UXAB：fill_usage 存在时本钩子不被调用（新图形 footer 取代），
	 * 保留为回落路径（fill_usage==NULL 的嵌入方/旧测试）。 */
	int (*fill_meta)(void *ud, char *buf, size_t cap);
	/* 状态行（idle）：写 "cwd:branch"；返回写入长度。
	 * UXAB：同 fill_meta——fill_usage 存在时不再调用。 */
	int (*fill_status)(void *ud, char *buf, size_t cap);
	/* ---- UXAB A+B：顶栏 + 图形化 footer（结构化供数；任一为 NULL
	 * 则对应元素不渲染并回落旧两行布局——零钩子=完全旧行为） ---- */
	/* 顶栏：title=当前会话标题（空串=无会话，左侧留空）；model=
	 * "glm-5.3 · zhipu" 形式的模型标签（右侧）。NULL=不渲染顶栏行 */
	void (*fill_topbar)(void *ud, char *title, size_t tcap,
			    char *model, size_t mcap);
	/* footer 结构化供数（NULL=回落 fill_meta+fill_status 旧布局） */
	void (*fill_usage)(void *ud, struct tui_footer *out);
	/* 会话侧栏快照（启动/TURN_END/命令后 view 主动拉取） */
	void (*fill_sessions)(void *ud, tui_sb_data *out);
	/* 退屏后、销毁前调（occ.c：中断 + join worker） */
	void (*on_shutdown)(void *ud);
	/* ---- T9c3 覆盖层钩子（全部主线程；occ.c 决策并自行开关 overlay） ---- */
	/* 列表 Enter：idx=原始 items 下标（分组头不可选到）。返回 0=已处理
	 *（occ.c 可关/换内容）；非 0 → view 打状态行「该条目不可用」 */
	int (*on_overlay_submit)(void *ud, int ov_id, int idx);
	/* 输入态 Enter（rename/key/base_url） */
	int (*on_overlay_input)(void *ud, int ov_id, const char *text,
				size_t len);
	/* overlay 专用动作（model.add=ctrl+a / model.favorite=ctrl+f /
	 * model.nonchat=ctrl+t / busy 态 Esc → overlay.cancel）；
	 * idx=当前选择的原始下标（无=-1）；返回 0=已处理，非 0 → 状态行 */
	int (*on_overlay_key)(void *ud, int ov_id, const char *action,
			      int idx);
	/* Esc 关面板（occ 侧清理：向导取消时 key 即刻清零） */
	void (*on_overlay_close)(void *ud, int ov_id);
	/* ---- OCC-DEBT：异步 worker 结果（TUI_VIEW_ASYNC_RESULT 出队时；
	 * rc/text 语义 occ.c 定义——向导验证 0=成功 1=失败 2=取消） ---- */
	void (*on_async_result)(void *ud, int rc, const char *text);
	/* ---- T2：长历史增量加载（主线程；session.page.up / scroll.top
	 * 在转写区已到顶时调用，替代滚动）。返回 1=已发起一次加载/回放，
	 * 0=无更多/忙/内存上限（occ.c 自行出 notice）。调用方随后自行
	 * 投递 HIST_CLEAR → 回放事件 → TUI_VIEW_HIST_ANCHOR。 ---- */
	int (*on_load_more)(void *ud);
	/* ---- E8：1s 节流 tick（主线程主循环驱动——poll 超时兜底保证
	 * 到点必醒，无事件窗口不睡死）。occ.c 在此轮询 /tasks 面板异步
	 * 进度（读库+指纹比对，变化才重绘——见 occ.c tui_app_on_tick）；
	 * NULL=零钩子零扰动（嵌入方/旧测试不受影响）。 ---- */
	void (*on_tick)(void *ud);
} tui_view_hooks;

/* 创建视图（hooks 各回调可 NULL）。非 tty 的判定在 tui_view_run。 */
tui_view *tui_view_create(const tui_view_hooks *hooks);

/* 进屏 → 主循环 → 退屏。返回 0 正常退出；2=非 tty（stderr 已报人话）；
 * -1=系统错。销毁前会调 hooks->on_shutdown。 */
int tui_view_run(tui_view *v);

/*
 * CON-01：最近一次 tui_view_run 以 72 自退时的触发面——"no-progress"
 * （终端楔死）/ "slow-progress"（涓流对端）/ "io"（写出错）。空串=未触发。
 * 进程级单值，tui_view_destroy 之后仍可读（occ 据此写退出 marker）。
 */
const char *tui_view_exit_kind(void);

void tui_view_destroy(tui_view *v);

/*
 * 事件入队（线程安全；sink 回调线程可直接调）。text/arg 会被拷贝，
 * 调用方可立即释放。kind 见 TUI_VIEW_*；0..5 与 occ_sink_kind 对齐。
 * 返回 0=入队；-1=视图关闭中（事件丢弃）；-2=队列满超时（丢弃计数）。
 */
int tui_view_post(tui_view *v, int kind, const char *text, size_t len,
		  const char *arg, int rc);

/* 请求退出（/exit、ctrl+d 空缓冲等；主线程） */
void tui_view_quit(tui_view *v);

/* 主线程：往转写区推通告行（on_command 响应、/sessions 列表等） */
void tui_view_notice(tui_view *v, const char *text);

/* 被丢弃的事件数（诊断/测试断言） */
unsigned long tui_view_dropped(const tui_view *v);

/* T2：主线程立即排空事件环（应用事件到 chat 模型，不渲染）。
 * 供 occ.c 大批量历史回放时分段投递——回放事件数可远超队列槽位
 * （TV_QMAX），不分段会触发 300ms/事件的满队列等待并丢弃事件。
 * 仅主线程可调（worker/sink 线程勿用）。返回 0。 */
int tui_view_flush(tui_view *v);

/* ---- T9c3 覆盖层 API（occ.c 供数/决策；view 管键导航/渲染） ---- */

/* 开列表覆盖层（items 深拷贝；searchable=1 出过滤行）。0=ok */
int tui_view_open_list(tui_view *v, int ov_id, const char *title,
		       const tui_ov_item *items, int n, int searchable,
		       const char *footer);
/* 开输入覆盖层（mask=1 渲染 `*`——key 输入用） */
int tui_view_open_input(tui_view *v, int ov_id, const char *title,
			const char *prompt, const char *initial, int mask);
/* 关闭覆盖层 */
void tui_view_close_overlay(tui_view *v);
	/* 框内状态行（向导「验证中…」/错误；msg=NULL 清除） */
	void tui_view_overlay_status(tui_view *v, const char *msg, int is_err);
	/* P-45：清空输入覆盖层当前文本（面板保留——错密码重输防残留拼接） */
	void tui_view_overlay_clear_input(tui_view *v);
/* 覆盖层是否打开 */
int tui_view_overlay_open(const tui_view *v);
/* E8：覆盖层 ov_id（未开=0）——occ.c 轮询刷新只认自己的面板 */
int tui_view_overlay_id(const tui_view *v);
/* 立即渲染一帧（向导阻塞验证前预渲染状态；主线程、run 内调用） */
void tui_view_paint(tui_view *v);
/*
 * OCC-DEBT：busy 态（异步验证中）：①主循环按运行中口径常刷（spinner
 * 动画）；②覆盖层状态行前缀 spinner（tui_overlay_busy）；③覆盖层
 * dialog.close（Esc）不再关面板——改派 on_overlay_key "overlay.cancel"
 * （返回 0=已处理留步可重试；非 0=回落正常关闭）。
 */
void tui_view_set_busy(tui_view *v, int on);

/* B8：主线程拉会话侧栏快照并置脏（异步改名等改数据后的刷新口） */
void tui_view_refresh_sessions(tui_view *v);

/* UXAB：assistant 消息块头标签（`◆ <label> · HH:MM`；缺省 "occ"）。
 * occ.c 在模型解析/切换后设为模型名——每条 assistant 消息随块留档 */
void tui_view_set_assist_label(tui_view *v, const char *label);

/* ---- T2：转写区锚点/内存闸观察口（occ.c 增量加载用） ---- */
/* 滚动指标（同 tui_chat_scroll_info；render 后取值才有本帧几何）。
 * 返回 0=有效；-1=v 空。 */
int tui_view_scroll_info(const tui_view *v, struct tui_chat_scrollinfo *out);
/* 当前视口顶锚（同 tui_chat_top_anchor）。返回 0=有效；-1=无锚。 */
int tui_view_top_anchor(const tui_view *v, char *msg_id, size_t cap,
			int *line_off);

#ifdef __cplusplus
}
#endif
#endif /* OCC_TUI_VIEW_H */
