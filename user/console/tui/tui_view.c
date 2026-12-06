/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tui_view.c - occ TUI 视图框架实现（T9c2）
 *
 * 事件队列：互斥环（QMAX）+ 自唤醒 pipe（post 后写 1 字节，主循环
 * poll(stdin ∪ pipe) 立即醒来 drain）。队列满 → cond_timedwait 让主循环
 * 排空；三连超时才丢弃（dropped 计数，测试断言用）。closing 置位后
 * post 立即失败——防 shutdown join 时 worker 卡在满队列上死锁。
 *
 * 主循环：drain → resize → 帧门渲染（dirty && frame_due，30fps）→
 * 算 poll 超时（frame_wait / 运行中 33ms / Esc 结算截止）→ poll →
 * 喂字节/排空 pipe → 派发键事件 → tui_input_tick（孤立 Esc 结算）。
 */
#define _DEFAULT_SOURCE 1
#include "tui_view.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "tui_chat.h"
#include "tui_frame.h"
#include "tui_input.h"
#include "tui_input_trace.h"
#include "tui_inputbox.h"
#include "occ_core/occ_lang.h"
#include "tui_usage.h"
#include "tui_utf8.h"

#define TV_QMAX 512		/* 事件环容量（33ms drain 一次，远够） */
#define TV_WAIT_MS 100		/* 队列满单次 cond 等待 */
#define TV_WAIT_TRIES 3		/* 超时次数上限 → 丢弃 */

typedef struct {
	int kind;
	char *text;			/* heap 拷贝（sink 合同：回调后失效） */
	char *arg;
	size_t len;
	int rc;
} tv_ev;

struct tui_view {
	tui_view_hooks hooks;
	tui_theme th;
	tui_term term;
	tui_input input;
	tui_frame frame;
	tui_renderer *ren;
	tui_chat *chat;
	tui_inputbox *ib;
	tui_sb_data sb_data;
	int running;			/* turn 进行中（submit 接受→TURN_END） */
	uint64_t run_start_ms;		/* T1：turn 起点（水印计时；0=未计时） */
	int interrupted;		/* 本 turn 收到过 Esc 中断请求 */
	int quit;
	int closing;			/* 置位后 post 拒收（shutdown 死锁防护） */
	int dirty_needed;		/* 下帧门到期时重绘 */
	int busy;			/* OCC-DEBT：异步验证中（spinner 常刷+Esc 改派） */
	int tr_h;			/* 上帧转写区高（PgUp/PgDn/滚轮翻页量） */
	int tr_x, tr_w;			/* 上帧转写区 x/宽（B5 鼠标命中判定） */
	int tr_y;			/* UXAB：上帧转写区 y（顶栏占 1 行时=1） */
	int mouse_on;			/* B5：tui_mouse_enable 成功（help 如实） */
	int kitty_pushed;		/* B6：已发 CSI > 1 u（退出前 pop） */
	int sb_open;			/* E：ctrl+b 会话侧栏展开（缺省收起） */
	/* T9c3：覆盖层 + 键位表 + leader 序列 */
	tui_overlay *ov;
	tui_keymap *km;
	int leader_pending;		/* leader 键已按、等续键（2s 超时） */
	uint64_t leader_deadline;
	uint64_t next_tick;		/* E8：on_tick 到点（0=进屏即 tick 一次） */
	int hb_ms;			/* P-41/P-44b：空闲心跳周期（0=禁用） */
	uint64_t hb_next;		/* 下次心跳探针到点 */
	int cursor_hidden;		/* 列表覆盖层隐藏光标（成对恢复） */
	char init_notice[2][320];	/* theme/keymap 回落 notice（进屏后打） */
	/* 事件环（worker post / 主循环 drain） */
	pthread_mutex_t qm;
	pthread_cond_t qc;
	tv_ev q[TV_QMAX];
	int qh, qn;
	unsigned long dropped;
	int wake[2];			/* 自唤醒 pipe（非阻塞） */
};

/* ---- 小工具 ---- */

static uint64_t tv_now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000);
}

static void tv_deadline(struct timespec *ts, long ms)
{
	clock_gettime(CLOCK_REALTIME, ts);
	ts->tv_nsec += ms * 1000000L;
	while (ts->tv_nsec >= 1000000000L) {
		ts->tv_sec++;
		ts->tv_nsec -= 1000000000L;
	}
}

/* ---- UXAB A+B：字符串宽度（顶栏标题 CJK 安全） ----
 * T1/LT-BUG-005：宽度/截断已提升为 tui_utf8 公共原语（occ.c 通知同源），
 * 这里只留 int 便捷包装（布局算式用 int 计量）。 */
static int tv_str_cols(const char *s)
{
	size_t w = tui_utf8_cols(s);

	return w > 0x7fffffff ? 0x7fffffff : (int)w;
}

/* ---- 事件队列 ---- */

static void tv_free_ev(tv_ev *e)
{
	free(e->text);
	free(e->arg);
	e->text = NULL;
	e->arg = NULL;
}

static void footer_degrade(char *fb, size_t cap, int cols);

int tui_view_post(tui_view *v, int kind, const char *text, size_t len,
		  const char *arg, int rc)
{
	tv_ev *slot;
	int tries = 0;
	char b = 'x';

	if (!v)
		return -1;
	pthread_mutex_lock(&v->qm);
	while (v->qn >= TV_QMAX && !v->closing) {
		struct timespec ts;

		tv_deadline(&ts, TV_WAIT_MS);
		if (pthread_cond_timedwait(&v->qc, &v->qm, &ts) == ETIMEDOUT &&
		    ++tries >= TV_WAIT_TRIES) {
			v->dropped++;
			pthread_mutex_unlock(&v->qm);
			return -2;
		}
	}
	if (v->closing) {
		pthread_mutex_unlock(&v->qm);
		return -1;
	}
	slot = &v->q[(v->qh + v->qn) % TV_QMAX];
	slot->kind = kind;
	slot->rc = rc;
	slot->len = len;
	slot->text = NULL;
	slot->arg = NULL;
	if (text) {
		slot->text = strndup(text, len ? len : strlen(text));
		if (!slot->text) {
			v->dropped++;
			pthread_mutex_unlock(&v->qm);
			return -2;
		}
		if (!len)
			slot->len = strlen(slot->text);
	}
	if (arg) {
		slot->arg = strdup(arg);
		if (!slot->arg) {
			free(slot->text);
			slot->text = NULL;
			v->dropped++;
			pthread_mutex_unlock(&v->qm);
			return -2;
		}
	}
	v->qn++;
	pthread_mutex_unlock(&v->qm);
	/* 自唤醒：字节失败仅意味着 pipe 已满=已有待处理唤醒，可忽略 */
	if (write(v->wake[1], &b, 1) < 0 && errno != EAGAIN) {
		/* 尽力而为 */
	}
	return 0;
}

/* 排空事件环到本地并应用到 chat 模型；返回是否有事件 */
static int tv_drain(tui_view *v)
{
	tv_ev local[TV_QMAX];
	int n = 0;
	int i;
	int freed_space = 0;

	pthread_mutex_lock(&v->qm);
	while (v->qn > 0) {
		tv_ev *src = &v->q[v->qh];

		local[n++] = *src;
		v->qh = (v->qh + 1) % TV_QMAX;
		v->qn--;
	}
	if (n > 0)
		freed_space = 1;
	pthread_mutex_unlock(&v->qm);
	if (freed_space)
		pthread_cond_signal(&v->qc);	/* 唤醒满队列等待者 */

	for (i = 0; i < n; i++) {
		tv_ev *e = &local[i];

		switch (e->kind) {
		case TUI_VIEW_TEXT:
			if (e->text && e->len)
				tui_chat_append_text(v->chat, e->text, e->len);
			break;
		case TUI_VIEW_REASONING:
			if (e->text && e->len)
				tui_chat_append_reasoning(v->chat, e->text,
							 e->len);
			break;
		case TUI_VIEW_TOOL_START:
			if (e->text)
				tui_chat_tool_start(v->chat, e->text, e->arg);
			break;
		case TUI_VIEW_TOOL_END:
			if (e->text)
				tui_chat_tool_end(v->chat, e->text, e->arg,
						  e->rc);
			break;
		case TUI_VIEW_NOTICE:
			if (e->text)
				tui_chat_add_notice(v->chat, e->text);
			break;
		case TUI_VIEW_RESET:
			/* 中断导致的 EINTR 读错会被传输层分级为可重试 →
			 * 发 RESET；但本轮不会再重发——若照清，已流出的
			 * 正文被抹、空块又被 TURN_END 丢弃（footer 丢失）。
			 * 中断请求后到达的 RESET 一律忽略；真重试（无中断）
			 * 不受影响。 */
			if (!v->interrupted)
				tui_chat_reset_live(v->chat);
			break;
		case TUI_VIEW_TURN_END: {
			char fb[192];
			int cols = 80;

			v->running = 0;
			v->run_start_ms = 0;	/* T1：停表 */
			snprintf(fb, sizeof(fb), "%s", e->text ? e->text : "");
			if (v->ren) {
				tui_screen *s = tui_renderer_front(v->ren);

				if (s)
					cols = s->cols;
			}
			footer_degrade(fb, sizeof(fb), cols);
			tui_chat_end_assistant(v->chat, fb);
			/* 主线程拉会话快照（无并发写：worker 已收口） */
			if (v->hooks.fill_sessions)
				v->hooks.fill_sessions(v->hooks.ud,
						       &v->sb_data);
			break;
		}
		/* ---- OCC-DEBT：历史回放（occ.c 主线程投递；渲染形态与
		 * live 完全同路——定稿进 scrollback，live 块不受影响） ---- */
		case TUI_VIEW_HIST_USER:
			if (e->text && e->len)
				tui_chat_add_user(v->chat, e->text, e->len);
			break;
		case TUI_VIEW_HIST_SEP:
			if (e->text)
				tui_chat_add_notice(v->chat, e->text);
			break;
		case TUI_VIEW_HIST_BEGIN:
			tui_chat_begin_assistant(v->chat);
			break;
		case TUI_VIEW_HIST_CLEAR:
			tui_chat_clear(v->chat);
			break;
		/* T2：回放完成后的视口锚（occ.c 保证排在 CLEAR+回放全部
		 * 事件之后——此处转写区已换成更大预算的新内容）。 */
		case TUI_VIEW_HIST_ANCHOR:
			if (tui_chat_scroll_to_msg(v->chat,
						   e->text ? e->text : "",
						   e->rc) != 0) {
				/* 锚点丢失：退到新加载内容顶部（最旧行）并
				 * 如实通告（不静默丢定位） */
				tui_chat_scroll(v->chat, 0x7fffffff);
				tui_chat_add_notice(v->chat,
							    L_("锚点丢失，已跳到加载起点"));
			}
			v->dirty_needed = 1;
			break;
		case TUI_VIEW_ASYNC_RESULT:
			/* 异步 worker 结果回投主循环（occ.c 决策后续 UI） */
			if (v->hooks.on_async_result)
				v->hooks.on_async_result(v->hooks.ud,
							 e->rc,
							 e->text ? e->text :
							 "");
			break;
		case TUI_VIEW_CONFIRM_REQ:
			/* O-9（UX-O §2）：worker 请求 W2 确认——开 y/n 面板，
			 * 应答走既有 on_overlay_submit / on_overlay_close；
			 * text 空=urlWorker 超时收尾——关面板（应答已无人等） */
			if (!e->text || !e->text[0]) {
				tui_overlay_clear(v->ov);
				v->dirty_needed = 1;
				break;
			}
			{
				char title[TUI_OV_TITLE_MAX];
				const char *nl = strchr(e->text, '\n');
				size_t tl = nl ? (size_t)(nl - e->text) :
					 strlen(e->text);
				/* O-18：三项——y 执行/n 取消/s 本会话同类放行
				 * （idx2=verdict 1+理由键入会话放行表，同键免问） */
				tui_ov_item it[3];

				if (tl >= sizeof(title))
					tl = sizeof(title) - 1;
				memcpy(title, e->text, tl);
				title[tl] = '\0';
				memset(it, 0, sizeof(it));
				snprintf(it[0].text, sizeof(it[0].text),
					 "%s", L_("y 执行"));
				snprintf(it[0].detail, sizeof(it[0].detail),
					 "%.199s",
					 nl && nl[1] ? nl + 1 : "");
				snprintf(it[1].text, sizeof(it[1].text),
					 "%s", L_("n 取消"));
				snprintf(it[2].text, sizeof(it[2].text),
					 "%s", L_("s 本会话同类放行"));
				(void)tui_overlay_set_list(v->ov, e->rc,
							       title, it, 3, 0,
							       L_("y 执行 · s 本会话同类 · n/Esc 取消"));
				v->dirty_needed = 1;
			}
			break;
		/* ---- PL-1 B1：/~ 终端输出块（独立区域；BEGIN/LINE/END
		 * 由 occ 的 shell worker 线程投递，主线程照常处理 W2 面板/
		 * 中断/重绘） ---- */
		case TUI_VIEW_TERM_BEGIN:
			tui_chat_term_begin(v->chat,
					    e->text ? e->text : "");
			v->dirty_needed = 1;
			break;
		case TUI_VIEW_TERM_LINE:
			if (e->text)
				tui_chat_term_line(v->chat, e->text,
						   e->len);
			v->dirty_needed = 1;
			break;
		case TUI_VIEW_TERM_END:
			tui_chat_term_end(v->chat, e->text ? e->text : "");
			v->dirty_needed = 1;
			break;
		default:
			break;
		}
		tv_free_ev(e);
	}
	return n > 0;
}

int tui_view_flush(tui_view *v)
{
	if (!v)
		return -1;
	if (tv_drain(v))
		v->dirty_needed = 1;
	return 0;
}

unsigned long tui_view_dropped(const tui_view *v)
{
	return v ? v->dropped : 0;
}

/* ---- 会话快照 ---- */

static void tv_pull_sessions(tui_view *v)
{
	if (v->hooks.fill_sessions)
		v->hooks.fill_sessions(v->hooks.ud, &v->sb_data);
}

/* ---- 命令 ---- */

/* /help 文本（动态：exit 绑定与 leader 取自 keymap——覆盖文件生效后不撒谎；
 * /compact//clear//new 语义与 occ.c 实现对齐：换窗=occ_ac_compact_now
 * （前置门：OCC_AC=on、turn 空闲、已有会话）、/clear=归档+换窗（E1：
 * occ_session_archive——会话标 archived 可找回、窗口回 native 空基线、
 * 下一条消息新会话；turn 运行中拒绝）；B2 起 /shell 退役，系统命令走 /~；
 * B5：mouse 行如实反映 tui_mouse_enable 结果——off 时注明原因，不假交互；
 * E1 三分文案（§2 拍板 6）+ 会话 kind 区分（main 用户/child 任务）） */
static void tv_help_text(tui_view *v, char *buf, size_t cap)
{
	char exitb[96];
	char mline[192];
	const char *term = getenv("TERM");

	exitb[0] = '\0';
	if (v->km)
		(void)tui_keymap_binding_str(v->km, "app.exit", exitb,
					     sizeof(exitb));
	if (v->mouse_on)
		snprintf(mline, sizeof(mline), "%s",
			 L_("滚轮=滚动 · 点击 ○/● thinking/thought 行=展开/收起"
			    "（SGR 1006）"));
	else
		snprintf(mline, sizeof(mline),
			 L_("off（TERM=%.16s 无鼠标能力——未启用，仅键盘）"),
			 term && term[0] ? term : "(unset)");
	snprintf(buf, cap,
		 L_("commands: /exit /clear /help (built-in) · /new /sessions"
		    " /status /config /models /rename /tools /sandbox /trace /lease"
		    " /compact · /tasks 任务面板 · /plan /unplan 只读调研"
		    " · /autocompact /memory\n"
		    "/~: 系统命令（/~pwd /~cd；其余沙箱 sh -c；单独 /~ 帮助）\n"
		    "/compact: 手动 autocondense 换窗（OCC_AC=on）\n"
		    "三分：/compact=摘要进新窗 · /clear=归档+换窗（可找回）"
		    " · /new=另起会话 · kind main=用户/child=任务会话\n"
		    "UI: ▌/◆=消息块头（▌你 / ◆ 模型 · 时间 dim）· ├─=工具树"
		    "（+ 成功 × 失败）· ○/●=thought 折叠（点击展开/收起）·"
		    " N%%=上下文水位（70 黄 90 红）· footer ↑输入 ↓输出 c缓存读"
		    "（色可经 ~/.occ/theme.ini 覆盖）\n"
		    "keys: Enter=send · ctrl+b=会话侧栏 · ctrl+n=/new ·"
		    " Tab=complete · Esc=interrupt · PgUp/PgDn=scroll ·"
		    " Home/End=顶/底 · exit=%s · leader=%s (%ld ms;"
		    " ~/.occ/keymap 可覆盖) · overlay: ↑↓/PgUp/PgDn/Home/End"
		    " 导航 · Enter 确认 · Esc 关闭 · 输入即过滤\n"
		    "mouse: %s\n		 档位：/su 提权（W2 门）· /su 0 回落 · /exit=退出并注销"),
		 exitb[0] ? exitb : "ctrl+c, ctrl+d",
		 v->km ? tui_keymap_leader(v->km) : "ctrl+x",
		 tui_keymap_leader_timeout_ms(v->km),
		 mline);
}

static void tv_quit(tui_view *v)
{
	char b = 'q';

	v->quit = 1;
	/* 唤醒可能阻塞在 poll(-1) 的主循环 */
	if (write(v->wake[1], &b, 1) < 0 && errno != EAGAIN) {
		/* 尽力而为 */
	}
}

void tui_view_quit(tui_view *v)
{
	if (v)
		tv_quit(v);
}

void tui_view_notice(tui_view *v, const char *text)
{
	if (!v || !text)
		return;
	tui_chat_add_notice(v->chat, text);
	v->dirty_needed = 1;
}

static void tv_submit(tui_view *v)
{
	size_t len = 0;
	const char *text = tui_inputbox_text(v->ib, &len);
	int rc;

	if (len == 0)
		return;
	/* 整行退出词（OCD §2.5） */
	if (strcmp(text, "exit") == 0 || strcmp(text, "quit") == 0 ||
	    strcmp(text, ":q") == 0) {
		tui_inputbox_clear(v->ib);
		tv_quit(v);
		return;
	}
	if (text[0] == '/') {
		if (strcmp(text, "/exit") == 0) {
			tui_inputbox_clear(v->ib);
			tv_quit(v);
			return;
		}
		if (strcmp(text, "/clear") == 0) {
			/* E1（ORCH §2 拍板 6）：/clear=归档+换窗+清屏——
			 * 库面在 occ.c on_command（需会话库；含 turn 运行
			 * 拒绝/清屏事件/态复位）。钩子已处理（rc=0）→ 侧栏
			 * 活拉反映归档；无钩子/未处理（嵌入式用方/旧测试）
			 * 回落 T9c2 纯清屏行为 */
			int crc = v->hooks.on_command ?
				  v->hooks.on_command(v->hooks.ud,
						      "/clear") : 1;

			if (crc == 0)
				tv_pull_sessions(v);
			else
				tui_chat_clear(v->chat);
			tui_inputbox_clear(v->ib);
			v->dirty_needed = 1;
			return;
		}
		if (strcmp(text, "/help") == 0) {
			/* E1 加三分+kind 行并全线压行：24 行端末聊天区净 17 行
			 * ——文案超行则顶部（commands/needle 行）滚出视口永不
			 * 渲染（test_view_pty I/KT2 实证）；最坏 ~1400B */
			char help[2048];

			tv_help_text(v, help, sizeof(help));
			tui_chat_add_notice(v->chat, help);
			tui_inputbox_clear(v->ib);
			v->dirty_needed = 1;
			return;
		}
		rc = v->hooks.on_command ?
		     v->hooks.on_command(v->hooks.ud, text) : 1;
		if (rc != 0) {
			char buf[320];

			snprintf(buf, sizeof(buf),
				 "unknown command: %.240s (try /help)", text);
			tui_chat_add_notice(v->chat, buf);
		} else {
			tv_pull_sessions(v);
		}
		tui_inputbox_clear(v->ib);
		v->dirty_needed = 1;
		return;
	}
	if (v->running) {
		tui_chat_add_notice(v->chat,
				    "busy — turn running (Esc to interrupt)");
		v->dirty_needed = 1;
		return;
	}
	if (!v->hooks.on_submit ||
	    v->hooks.on_submit(v->hooks.ud, text, len) != 0) {
		tui_chat_add_notice(v->chat, "submit failed (busy?)");
		v->dirty_needed = 1;
		return;
	}
	tui_chat_add_user(v->chat, text, len);
	tui_chat_begin_assistant(v->chat);
	tui_chat_jump_latest(v->chat);
	tui_inputbox_clear(v->ib);
	v->running = 1;
	v->run_start_ms = tv_now_ms();	/* T1：水印计时起点 */
	v->interrupted = 0;		/* 新 turn：解除 RESET 过滤 */
	v->dirty_needed = 1;
}

/* ---- 键事件派发（T9c3：keymap 动作层 + 覆盖层模态 + 输入框编辑层） ---- */

/* 合成 slash 命令 → on_command 现有路径（/new /sessions /models …） */
static void tv_run_command(tui_view *v, const char *cmd)
{
	int rc = v->hooks.on_command ?
		 v->hooks.on_command(v->hooks.ud, cmd) : 1;

	if (rc != 0) {
		char buf[320];

		snprintf(buf, sizeof(buf),
			 "unknown command: %.240s (try /help)", cmd);
		tui_chat_add_notice(v->chat, buf);
	} else {
		tv_pull_sessions(v);
	}
}

/*
 * 执行 BASE 动作。is_exit/is_clear=该键是否绑在两个退出类动作上
 * （普通路径查表得；leader 路径按动作名推导）——「空=退出/有字=清空」
 * 语义分裂与 c2 逐键等价，app.exit 有字=失效（OCD §2.5）。
 */
static void tv_exec_action(tui_view *v, const char *act, int is_exit,
			   int is_clear)
{
	if (!strcmp(act, "app.exit") || !strcmp(act, "prompt.clear")) {
		int empty = tui_inputbox_empty(v->ib);

		if (!empty && is_clear) {
			tui_inputbox_clear(v->ib);
			return;
		}
		if (is_exit && empty) {
			tv_quit(v);
			return;
		}
		return;		/* 其余组合：无操作（不误退不误清） */
	}
	if (!strcmp(act, "session.interrupt")) {
		if (v->running && v->hooks.on_interrupt) {
			v->interrupted = 1;
			v->hooks.on_interrupt(v->hooks.ud);
		}
		return;
	}
	if (!strcmp(act, "session.page.up")) {
		/* T2：已顶到最旧行 → 交 occ 增量加载（不滚动；钩子返回
		 * 0=无更多/忙 时也不滚——已在顶部，滚动本身是空操作） */
		if (tui_chat_at_top(v->chat) && v->hooks.on_load_more) {
			(void)v->hooks.on_load_more(v->hooks.ud);
			v->dirty_needed = 1;
			return;
		}
		tui_chat_scroll(v->chat, v->tr_h > 0 ? v->tr_h : 10);
		return;
	}
	if (!strcmp(act, "session.page.down")) {
		tui_chat_scroll(v->chat, -(v->tr_h > 0 ? v->tr_h : 10));
		return;
	}
	/* T1：Home/End——视口顶/底（top 用大正值由 tui_sb_scroll 钳到最旧；
	 * bottom=jump_latest 同时恢复 follow-latest）
	 * T2：已在顶时 Home 与 PgUp 同义——触发增量加载，不重复滚动。 */
	if (!strcmp(act, "session.scroll.top")) {
		if (tui_chat_at_top(v->chat) && v->hooks.on_load_more) {
			(void)v->hooks.on_load_more(v->hooks.ud);
			v->dirty_needed = 1;
			return;
		}
		tui_chat_scroll(v->chat, 0x7fffffff);
		return;
	}
	if (!strcmp(act, "session.scroll.bottom")) {
		tui_chat_jump_latest(v->chat);
		return;
	}
	if (!strcmp(act, "session.new")) {
		tv_run_command(v, "/new");
		return;
	}
	if (!strcmp(act, "session.list")) {
		tv_run_command(v, "/sessions");
		return;
	}
	if (!strcmp(act, "model.list")) {
		tv_run_command(v, "/models");
		return;
	}
	if (!strcmp(act, "session.rename")) {
		tv_run_command(v, "/rename");
		return;
	}
	if (!strcmp(act, "session.compact")) {
		tv_run_command(v, "/compact");
		return;
	}
	if (!strcmp(act, "opencode.status")) {
		tv_run_command(v, "/status");
		return;
	}
	if (!strcmp(act, "sidebar.toggle")) {
		/* E：会话侧栏展开/收起（<60 列渲染层仍强制收起——
		 * TUI_SB_MIN_COLS 语义保留） */
		v->sb_open = !v->sb_open;
		v->dirty_needed = 1;
		return;
	}
}

/* 覆盖层模态键（dialog.* 导航/确认/关闭 + 模型框行内动作 + 字符输入） */
static void tv_dispatch_overlay(tui_view *v, const tui_event *ev,
				const char *ks, int has_ks)
{
	const char *act = has_ks ?
			 tui_keymap_lookup(v->km, ks, TUI_KM_CTX_OVERLAY) :
			 NULL;

	if (act) {
		if (!strcmp(act, "dialog.close")) {
			/* OCC-DEBT：busy 态（异步验证中）Esc 不关面板——
			 * 改派 overlay.cancel（返回 0=已处理留步可重试；
			 * 非 0=无处理器，回落正常关闭语义） */
			if (v->busy && v->hooks.on_overlay_key &&
			    v->hooks.on_overlay_key(v->hooks.ud,
						    tui_overlay_id(v->ov),
						    "overlay.cancel",
						    -1) == 0) {
				v->dirty_needed = 1;
				return;
			}
			if (v->hooks.on_overlay_close)
				v->hooks.on_overlay_close(v->hooks.ud,
							  tui_overlay_id(v->ov));
			tui_overlay_clear(v->ov);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.submit")) {
			if (tui_overlay_is_input(v->ov)) {
				size_t l = 0;
				const char *txt =
					tui_overlay_input_text(v->ov, &l);

				if (v->hooks.on_overlay_input)
					(void)v->hooks.on_overlay_input(
						v->hooks.ud,
						tui_overlay_id(v->ov), txt,
						l);
			} else {
				int idx = tui_overlay_submit_idx(v->ov);

				if (idx < 0) {
					tui_overlay_status(v->ov,
							   L_("无可选项"), 1);
				} else if (!v->hooks.on_overlay_submit) {
					tui_overlay_status(v->ov,
							   L_("无处理器"), 1);
				} else if (v->hooks.on_overlay_submit(
							   v->hooks.ud,
							   tui_overlay_id(v->ov),
							   idx) != 0) {
					tui_overlay_status(v->ov,
							   L_("该条目不可用"),
							   1);
				} else {
					tv_pull_sessions(v);
				}
			}
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.prev")) {
			(void)tui_overlay_nav(v->ov, -1);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.next")) {
			(void)tui_overlay_nav(v->ov, 1);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.page_up")) {
			(void)tui_overlay_page(v->ov, -1);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.page_down")) {
			(void)tui_overlay_page(v->ov, 1);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.home")) {
			(void)tui_overlay_home(v->ov);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "dialog.select.end")) {
			(void)tui_overlay_end(v->ov);
			v->dirty_needed = 1;
			return;
		}
		if (!strcmp(act, "model.add") ||
		    !strcmp(act, "model.favorite") ||
		    !strcmp(act, "model.nonchat")) {
			int idx = tui_overlay_submit_idx(v->ov);
			int rc = v->hooks.on_overlay_key ?
				 v->hooks.on_overlay_key(v->hooks.ud,
							  tui_overlay_id(v->ov),
							  act, idx) : 1;

			if (rc != 0)
				tui_overlay_status(v->ov,
						   L_("此覆盖层不支持该动作"), 1);
			v->dirty_needed = 1;
			return;
		}
		v->dirty_needed = 1;	/* 其余已绑动作：面板吞 */
		return;
	}
	/* P-52 病①：W2 确认面板 y/n 单键应答——字符落入过滤/输入缓冲前
	 * 拦截，与 Enter 走完全同一条提交链（on_overlay_submit(OV_W2,
	 * idx)→occ.c 唤醒在途 worker 并关面板），不另起唤醒逻辑；带修饰
	 * 键不劫持，其他 overlay（过滤/输入态）字符输入不受影响。 */
	if (ev->key == TUI_KEY_CHAR &&
	    tui_overlay_id(v->ov) == TUI_VIEW_OV_W2 &&
	    !(ev->mods & (TUI_MOD_CTRL | TUI_MOD_ALT | TUI_MOD_SUPER)) &&
	    (ev->ch == 'y' || ev->ch == 'Y' || ev->ch == 'n' ||
	     ev->ch == 'N' || ev->ch == 's' || ev->ch == 'S')) {
		/* O-18：s=本会话同类放行（idx 2）——on_overlay_submit
		 * 侧 verdict=1 且理由键入会话放行表 */
		int w2idx = (ev->ch == 'y' || ev->ch == 'Y') ? 0 :
			    (ev->ch == 's' || ev->ch == 'S') ? 2 : 1;

		if (!v->hooks.on_overlay_submit) {
			tui_overlay_status(v->ov, L_("无处理器"), 1);
		} else if (v->hooks.on_overlay_submit(v->hooks.ud,
						      tui_overlay_id(v->ov),
						      w2idx) != 0) {
			tui_overlay_status(v->ov, L_("该条目不可用"), 1);
		} else {
			tv_pull_sessions(v);
		}
		v->dirty_needed = 1;
		return;
	}
	/* 无动作 → 字符进过滤/输入缓冲（输入态与可过滤列表） */
	if (ev->key == TUI_KEY_CHAR) {
		uint8_t u[4];
		size_t n;

		if (ev->mods & (TUI_MOD_CTRL | TUI_MOD_ALT | TUI_MOD_SUPER))
			return;
		if (ev->ch < 0x20 || ev->ch == 0x7f)
			return;
		n = tui_utf8_encode(ev->ch, u);
		if (n)
			(void)tui_overlay_type(v->ov, (const char *)u, n);
		v->dirty_needed = 1;
		return;
	}
	if (ev->key == TUI_KEY_BACKSPACE) {
		(void)tui_overlay_backspace(v->ov);
		v->dirty_needed = 1;
		return;
	}
	/* 其余键（未绑定的 return/方向键等）：模态吞掉 */
}

/* ---- B5：鼠标事件派发（滚轮=滚动；点击=推理折叠行展开/收起） ----
 * mouse_on=0（TERM 无能力/未开）时忽略——绝不假交互；覆盖层模态吞点击
 * （面板无鼠标语义，不穿透）。滚动条点击无设计依据（本无滚动条）——不做。 */
#define TV_WHEEL_LINES 3

static void tv_dispatch_mouse(tui_view *v, const tui_event *ev)
{
	if (!v->mouse_on)
		return;
	switch (ev->key) {
	case TUI_MOUSE_WHEEL_UP:
		tui_chat_scroll(v->chat, TV_WHEEL_LINES);
		v->dirty_needed = 1;
		break;
	case TUI_MOUSE_WHEEL_DOWN:
		tui_chat_scroll(v->chat, -TV_WHEEL_LINES);
		v->dirty_needed = 1;
		break;
	case TUI_MOUSE_PRESS: {
		int x = (int)ev->mx - 1;	/* SGR 1 基 → 0 基 */
		int y = (int)ev->my - 1 - v->tr_y;	/* UXAB：顶栏偏移扣除 */

		if (tui_overlay_active(v->ov))
			break;		/* 模态吞 */
		if (y < 0 || y >= v->tr_h || x < v->tr_x ||
		    x >= v->tr_x + v->tr_w)
			break;		/* 转写区外：无语义 */
		if (tui_chat_click(v->chat, y))
			v->dirty_needed = 1;
		break;
	}
	default:
		break;			/* release/motion：无语义 */
	}
}

/* ---- B6：kitty 键盘协议接线 ----
 * 探测回复 flags 位 0（disambiguate）置位 → push CSI > 1 u（增强键型
 * CSI-u 与 legacy 两路解析并存）；无回复/位 0 未置 → 不 push（纯 legacy，
 * 现行为）。push 过则退出前 pop（CSI < u）——不留终端在增强模式。 */
static void tv_on_kitty_flags(tui_view *v, uint32_t flags)
{
	char seq[16];
	int n;

	if (v->kitty_pushed || !(flags & 1u))
		return;
	n = tui_kitty_push_seq(seq, sizeof(seq), 1);
	if (n <= 0)
		return;
	(void)tui_term_write(&v->term, seq, (size_t)n);
	v->kitty_pushed = 1;
}

static void tv_kitty_pop(tui_view *v)
{
	char seq[16];
	int n;

	if (!v->kitty_pushed)
		return;
	n = tui_kitty_pop_seq(seq, sizeof(seq));
	if (n > 0)
		(void)tui_term_write(&v->term, seq, (size_t)n);
	v->kitty_pushed = 0;
}

static void tv_dispatch(tui_view *v, const tui_event *ev)
{
	char ks[96];
	int klen;
	int act_domain;

	if (ev->type == TUI_EV_MOUSE) {
		tv_dispatch_mouse(v, ev);
		return;
	}
	if (ev->type == TUI_EV_KITTY_FLAGS) {
		tv_on_kitty_flags(v, ev->ch);
		return;
	}
	if (ev->type != TUI_EV_KEY)
		return;			/* paste-start/end 忽略 */
	klen = tui_event_keystr(ev, ks, sizeof(ks));
	if (klen < 0) {
		ks[0] = '\0';
		klen = 0;
	}

	/* 覆盖层模态优先（对话框内 session.interrupt 等不穿透） */
	if (tui_overlay_active(v->ov)) {
		tv_dispatch_overlay(v, ev, ks, klen > 0);
		return;
	}

	/* leader 序列：2s 超时（主循环结算）、Esc 取消、无匹配取消并重放 */
	if (v->leader_pending) {
		if (ev->key == TUI_KEY_ESCAPE) {
			v->leader_pending = 0;
			return;
		}
		if (klen > 0) {
			const char *lact =
				tui_keymap_lookup_leader(v->km, ks);

			if (lact) {
				v->leader_pending = 0;
				tv_exec_action(v, lact,
					       !strcmp(lact, "app.exit"),
					       !strcmp(lact,
						       "prompt.clear"));
				v->dirty_needed = 1;
				return;
			}
		}
		v->leader_pending = 0;	/* 取消；本键按普通键继续 */
	}
	if (klen > 0 && !strcmp(ks, tui_keymap_leader(v->km))) {
		v->leader_pending = 1;
		v->leader_deadline = tv_now_ms() +
			(uint64_t)tui_keymap_leader_timeout_ms(v->km);
		return;
	}

	/* keymap 动作层（BASE 上下文） */
	if (klen > 0) {
		const char *act =
			tui_keymap_lookup(v->km, ks, TUI_KM_CTX_BASE);

		if (act) {
			tv_exec_action(v, act,
				       tui_keymap_matches(v->km, "app.exit",
							  ks,
							  TUI_KM_CTX_BASE),
				       tui_keymap_matches(v->km,
							  "prompt.clear", ks,
							  TUI_KM_CTX_BASE));
			v->dirty_needed = 1;
			return;
		}
	}
	/* 动作域键（escape/pgup/pgdn/ctrl+c/ctrl+d）未绑定=keymap 权威：
	 * 吞掉不落回输入框（覆盖 c2 的硬编码路径；单测直调输入框不受影响） */
	act_domain = klen > 0 && (!strcmp(ks, "escape") ||
				  !strcmp(ks, "pageup") ||
				  !strcmp(ks, "pagedown") ||
				  !strcmp(ks, "ctrl+c") ||
				  !strcmp(ks, "ctrl+d"));
	if (act_domain)
		return;

	/* 输入框编辑层（字符/光标/Tab/return/ctrl+j——c2 内置，裁定 3） */
	{
		int act = tui_inputbox_key(v->ib, ev);

		switch (act) {
		case TUI_IN_SUBMIT:
			tv_submit(v);
			break;
		case TUI_IN_EXIT:
			tv_quit(v);
			break;
		case TUI_IN_CLEAR:
			v->dirty_needed = 1;
			break;
		case TUI_IN_SCROLL_UP:
			tui_chat_scroll(v->chat, v->tr_h > 0 ? v->tr_h : 10);
			v->dirty_needed = 1;
			break;
		case TUI_IN_SCROLL_DOWN:
			tui_chat_scroll(v->chat,
					-(v->tr_h > 0 ? v->tr_h : 10));
			v->dirty_needed = 1;
			break;
		default:
			v->dirty_needed = 1;
			break;
		}
	}
}

static void tv_drain_keys(tui_view *v)
{
	tui_event ev;

	while (tui_input_next(&v->input, &ev))
		tv_dispatch(v, &ev);
}

/* ---- 渲染 ---- */

/* 裁定 7：assistant 尾行宽度降级——<36 去时长段、<28 再去 model 段。
 * footer 由 occ.c 生成 "OCC · model · 1.2s · 34.5 tok/s"，以 " · "
 * （U+00B7 两侧空格，4 字节）为分隔切段，不能按字符集 strtok。 */
static void footer_degrade(char *fb, size_t cap, int cols)
{
	char parts[4][96];
	int np = 0;
	char tmp[192];
	char *p;

	if (cols >= 36 || !fb || !fb[0])
		return;
	snprintf(tmp, sizeof(tmp), "%s", fb);
	p = tmp;
	while (np < 4) {
		char *sep = strstr(p, " · ");
		size_t n = sep ? (size_t)(sep - p) : strlen(p);

		if (n >= sizeof(parts[0]))
			n = sizeof(parts[0]) - 1;
		memcpy(parts[np], p, n);
		parts[np][n] = '\0';
		np++;
		if (!sep)
			break;
		p = sep + 4;		/* " · " = 1+3(U+00B7)+1? 实为1+2+1=4 */
	}
	if (np < 4)
		return;			/* 段数不足（如 OCC · interrupted） */
	if (cols < 28)			/* 去 model+时长：OCC · tok/s */
		snprintf(fb, cap, "%.40s · %.80s", parts[0], parts[3]);
	else			/* 28..35 去时长：OCC · model · tok/s */
		snprintf(fb, cap, "%.40s · %.60s · %.70s", parts[0],
			 parts[1], parts[3]);
}

/* T1：空态面板（无消息且非运行中）——纯屏幕绘制，绝不进输入缓冲/消息
 * 模型（LT-BUG-004 教训）。位置 (x0, y0)=转写区首行+1、主列左缘+2；
 * 每行按剩余列宽做显示列安全裁剪（CJK 双宽不溢出）。 */
static void tv_render_empty(tui_screen *s, int mx, int y0, int mw)
{
	const char *bodies[] = {		/* O-20 A：L_ 运行期取文案（空态低频渲染） */
		L_("  新对话"),
		"",
		L_("  直接输入消息开始"),
		L_("  /help 指令 · /sessions 历史会话 · /models 模型"),
	};
	int x0 = mx + 2;
	int maxcols = mw - 2;
	int i;

	if (!s || maxcols < 4)
		return;
	if (y0 + 5 > s->rows)
		return;
	/* 标题行：▎ accent + 文字 FG 加粗 */
	(void)tui_screen_put(s, y0, x0, "▎", strlen("▎"),
			     tui_thm_attr(TUI_THM_ACCENT, TUI_THM_BG, 0));
	{
		char clip[128];

		tui_utf8_clip_cols(" AIKernel · occ",
				   maxcols > 1 ? (size_t)(maxcols - 1) : 0,
				   clip, sizeof(clip));
		(void)tui_screen_put(s, y0, x0 + 1, clip, strlen(clip),
				     tui_thm_attr(TUI_THM_FG, TUI_THM_BG,
						  TUI_ST_BOLD));
	}
	for (i = 0; i < (int)(sizeof(bodies) / sizeof(bodies[0])); i++) {
		char clip[256];
		tui_attr a = i == 0 ? tui_thm_attr(TUI_THM_FG, TUI_THM_BG, 0) :
				      tui_thm_muted();

		if (!bodies[i][0])
			continue;		/* 空行：留白 */
		tui_utf8_clip_cols(bodies[i], (size_t)maxcols, clip,
				   sizeof(clip));
		(void)tui_screen_put(s, y0 + 1 + i, x0, clip, strlen(clip), a);
	}
}

/* 渲染一帧。P-41/P-44：返回 flush 结果——重绘行数（≥0）；-2=输出看门狗
 * 超时（消费端楔死）；-1=输出 IO 错（pty 消亡）。主循环据 -1/-2 走 72
 * 自愈退出；tui_view_paint 忽略返回值（粘性 wd 保证主循环下一帧捕获）。 */
static int tv_render(tui_view *v, uint64_t now)
{
	tui_screen *s = tui_renderer_front(v->ren);
	int rows = s->rows, cols = s->cols;
	int sbw, mx, mw;
	int status_y, input_h, input_y, meta_y, tr_y, tr_h;
	int cr = 0, cc = 0;
	char buf[256];
	tui_attr a_muted = tui_thm_muted();
	tui_attr a_err = tui_thm_attr(TUI_THM_ERROR, TUI_THM_BG, 0);
	tui_attr a_warn = tui_thm_attr(TUI_THM_WARN, TUI_THM_BG, 0);
	/* UXAB A+B：fill_usage 在=新布局；缺=回落旧两行（元数据行+状态行）
	 * ——嵌入方/旧测试零变化。E 方案只重排新布局（T1/T2 形态 →
	 * B 收起 + C 线条：框线面板/ctrl+b 侧栏/一行 footer）。 */
	int newui = v->hooks.fill_usage != NULL;
	int topbar = v->hooks.fill_topbar != NULL;
	/* E 几何：上框（转写/侧栏合体）+ 1 行框间空行 + 输入框 + footer */
	int ub_h = 0;			/* 上框高（含框线）；0=不画框 */
	int ib_y = 0;			/* 输入框顶行 */
	int gap_rows = 0;

	/* 底色填充（renderer 与 back 逐行 diff，未变行零字节） */
	tui_screen_fill(s, tui_thm_plain());

	/* 布局：E=侧栏收起缺省（ctrl+b 展开；宽 <60 强制收起）；
	 * 旧回落=侧栏常显 22 列（宽 <60 隐藏）| 主列 */
	sbw = (newui ? (v->sb_open && cols >= TUI_SB_MIN_COLS) :
		       (cols >= TUI_SB_MIN_COLS)) ? TUI_SB_WIDTH : 0;
	mx = sbw;
	mw = cols - sbw;
	if (mw < 8) {
		mx = 0;
		mw = cols;
		sbw = 0;
	}

	/* 纵向（E）：上框（转写区±侧栏）/ 框间空行 / 输入框（含框线）/
	 * footer 1 行——24 行+单行输入下转写区净 17 行；旧：转写区 /
	 * 元数据行 / 输入 / 状态行 */
	status_y = rows - 1;
	input_h = tui_inputbox_lines(v->ib);
	{
		int max_ih = rows / 3;

		if (max_ih < 1)
			max_ih = 1;
		if (max_ih > 8)
			max_ih = 8;
		if (input_h > max_ih)
			input_h = max_ih;
		if (input_h > rows - 3)
			input_h = rows - 3;
		if (input_h < 1)
			input_h = 1;
	}
	if (newui) {
		int input_box_h = input_h + 2;

		gap_rows = (rows >= 14) ? 1 : 0;
		ib_y = status_y - input_box_h;
		ub_h = ib_y - gap_rows;
		if (ub_h < 3) {
			ub_h = 0;	/* 过矮：退化裸转写（不画框） */
			gap_rows = 0;
		}
		/* 转写区净区（框内） */
		tr_y = ub_h > 0 ? 1 : 0;
		tr_h = ub_h > 0 ? ub_h - 2 : ib_y - tr_y;
		if (tr_h < 0)
			tr_h = 0;
		input_y = ib_y + 1;
		meta_y = -1;
	} else {
		input_y = status_y - input_h;
		tr_y = topbar ? 1 : 0;
		meta_y = input_y - 1;
		tr_h = meta_y - tr_y;
		if (tr_h < 0)
			tr_h = 0;
	}
	/* E 主列（转写区）：收起=框内全宽 [1, cols-2]；展开=右面板
	 * [sbw, cols-2]（左侧栏 [1, sbw-2]，sbw-1 为合体分隔立柱） */
	if (newui) {
		mx = sbw > 0 ? sbw : 1;
		mw = (cols - 1) - mx;
		if (mw < 2) {
			mx = 1;
			mw = cols - 2;
		}
	}
	v->tr_h = tr_h;
	v->tr_x = mx;			/* B5：鼠标命中判定用（上帧几何） */
	v->tr_w = mw;
	v->tr_y = tr_y;

	/* 侧栏（旧回落：T1 形态常显；E：框内列表，随 ctrl+b） */
	if (sbw > 0 && !newui)
		tui_sidebar_render(&v->sb_data, s, rows, &v->th);

	/* UXAB 1. 顶栏：标题(左,截断) + dim ─ 填充 + 模型标签(右)。
	 * 数据每帧拉取（fill_topbar 只做互斥+快照拷贝——无 IO），
	 * 模型/会话切换天然即时反映。
	 * E：新布局顶栏退役（信息一职一地：会话名→侧栏、模型→footer），
	 * 仅旧回落路径保留。 */
	if (!newui && topbar && rows > 0 && mw > 4) {
		char title[160], mlab[128], clip[160];
		char fill[341 * 3];
		int tc, mc, fc, i, c;

		title[0] = mlab[0] = '\0';
		v->hooks.fill_topbar(v->hooks.ud, title, sizeof(title),
				     mlab, sizeof(mlab));
		mc = tv_str_cols(mlab);
		tc = title[0] ? tv_str_cols(title) : 0;
		/* 标题可用宽 = 总宽 - 模型 - 至少 3 列填充 */
		if (tc > mw - mc - 3) {
			tui_utf8_clip_cols(title,
					   (size_t)(mw - mc - 3 > 3 ?
						    mw - mc - 3 : 3),
					   clip, sizeof(clip));
			tc = tv_str_cols(clip);
		} else {
			snprintf(clip, sizeof(clip), "%s", title);
		}
		c = mx;
		if (tc > 0)
			c = tui_screen_put(s, 0, mx, clip, strlen(clip),
					   tui_thm_attr(TUI_THM_FG, TUI_THM_BG,
							TUI_ST_BOLD));
		if (mlab[0] && mc > 0 && mc <= mw)
			(void)tui_screen_put(s, 0, mx + mw - mc, mlab,
					     strlen(mlab),
					     tui_thm_attr(TUI_THM_ACCENT,
							  TUI_THM_BG, 0));
		/* 中段 dim ─ 填充（标题后到模型标签前） */
		fc = (mx + mw - mc) - c;
		if (fc < 0)
			fc = 0;
		if (fc > (int)(sizeof(fill) / 3))
			fc = (int)(sizeof(fill) / 3);
		for (i = 0; i < fc; i++) {
			memcpy(fill + i * 3, "─", 3);
		}
		if (fc > 0)
			(void)tui_screen_put(s, 0, c, fill, (size_t)(fc * 3),
					     a_muted);
	}

	/* E：上框（转写区一圈单线框；展开=左侧栏合体分隔立柱，C 形态）。
	 * 框线零文字；字形=U+2500 系白名单（tui_frame_box 原语）。 */
	if (newui && ub_h > 0 && cols >= 2) {
		tui_frame_box(s, 0, 0, cols, ub_h, a_muted);
		if (sbw > 0 && sbw < cols - 1) {
			tui_frame_divider(s, sbw - 1, 0, ub_h, a_muted);
			tui_sidebar_render_panel(&v->sb_data, s, 1, tr_y,
						sbw - 2, tr_h, &v->th);
		}
	}

	/* 转写区（chat 内部按宽度自适应 rewidth） */
	if (tr_h > 0 && mw > 0)
		tui_chat_render(v->chat, s, mx, tr_y, mw, tr_h, now);

	/* T1：空态面板（无对话消息且非运行中）——新/清空会话的引导语。
	 * T2/O-14：notice-only 屏（如冷启动 catalog 提示）同样显示；
	 * 面板起始行下移过已占的 notice 行数（不重叠），notice 行数把
	 * 面板挤出转写区（nl+6 > tr_h）时不画。 */
	{
		int nl = tui_chat_notice_lines(v->chat);

		if (tr_h > 0 && mw > 6 && !v->running &&
		    (tui_chat_is_empty(v->chat) || nl > 0) &&
		    nl + 6 <= tr_h)
			tv_render_empty(s, mx, tr_y + 1 + nl, mw);
	}

	/* T1→E：滚动条滑块改走框线右列（收起态无侧栏末列可挂——
	 * 框线右缘 │ 作轨道 + █ 滑块；滚动位置永远可见）。 */
	if (newui && ub_h > 0 && tr_h > 0 && cols >= 2) {
		int scol = cols - 1;
		int ry;
		struct tui_chat_scrollinfo si;

		if (tui_chat_scroll_info(v->chat, &si) == 0 && si.rows > 0 &&
		    si.total > si.rows) {
			int vh = si.rows < tr_h ? si.rows : tr_h;
			long long sh = ((long long)tr_h * vh) / si.total;
			int span = si.hi - si.lo;
			int off = 0;

			if (sh < 1)
				sh = 1;
			if (sh > tr_h)
				sh = tr_h;
			if (span > 0)
				off = (int)(((long long)(si.top - si.lo) *
					     (tr_h - (int)sh)) / span);
			if (off < 0)
				off = 0;
			if (off > tr_h - (int)sh)
				off = tr_h - (int)sh;
			for (ry = 0; ry < (int)sh; ry++) {
				(void)tui_screen_put(s, tr_y + off + ry, scol,
						     "█", strlen("█"),
						     tui_thm_attr(TUI_THM_ACCENT,
								  TUI_THM_BG, 0));
			}
		}
	}

	/* E：输入框一圈单线框（全宽；框线零文字） */
	if (newui && ib_y >= 0 && cols >= 2 &&
	    ib_y + input_h + 2 <= status_y + 1)
		tui_frame_box(s, 0, ib_y, cols, input_h + 2, a_muted);

	/* 元数据行（旧回落路径；新布局由图形 footer 取代）：
	 * fill_meta 给主体（含五项 usage），view 追加按水位着色的 (N%)。 */
	if (!newui && meta_y >= 0 && mw > 0) {
		int pct = -1;
		size_t ml;
		int col = mx;
		char suf[32];
		int sn = 0;

		buf[0] = '\0';
		if (v->hooks.fill_meta)
			pct = v->hooks.fill_meta(v->hooks.ud, buf, sizeof(buf));
		if (pct >= 0) {
			sn = snprintf(suf, sizeof(suf), " (%d%%)", pct);
			if (sn < 0)
				sn = 0;
		}
		ml = strlen(buf);
		{
			int avail = mw - sn;

			if (avail < 0)
				avail = 0;
			if (ml > (size_t)avail) {
				ml = (size_t)avail;
				while (ml > 0 &&
				       ((unsigned char)buf[ml] & 0xC0) == 0x80)
					ml--;
			}
		}
		if (ml > 0)
			col = tui_screen_put(s, meta_y, mx, buf, ml, a_muted);
		if (pct >= 0 && sn > 0 && col >= mx) {
			int tier = tui_usage_tier(pct);
			tui_attr a = tier == 2 ? a_err :
				     tier == 1 ? a_warn : a_muted;

			(void)tui_screen_put(s, meta_y, col, suf, (size_t)sn,
					     a);
		}
	}

	/* 输入框（E：框内净区全宽 [1, cols-2]；旧：区域右缘==屏幕右缘，
	 * put 自然截断） */
	{
		int ix = newui ? 1 : mx;
		int iw = newui ? cols - 2 : mw;

		if (input_y >= 0 && iw > 0)
			tui_inputbox_render(v->ib, s, ix, input_y, iw,
					    input_h, &cr, &cc);

		/* UXAB 5/7. 输入行占位水印：空态 dim 提示；turn 运行中替换为
		 * spinner + Esc 中断提示（半块动画——运行中 30fps 常刷） */
		if (input_y >= 0 && input_h >= 1 && iw > 2 &&
		    tui_inputbox_empty(v->ib)) {
			if (v->running) {
				const char *sp = tui_thm_spinner(now);
				int col = tui_screen_put(s, input_y, ix, sp,
							 strlen(sp),
							 tui_thm_attr(TUI_THM_FG,
								      TUI_THM_BG,
								      TUI_ST_BOLD));

				if (col > ix) {
					/* T1：计时水印（Ns——30fps 常刷已有） */
					char hint[96];
					char clip[96];
					unsigned long long secs = 0;
					int avail;

					if (v->run_start_ms &&
					    now >= v->run_start_ms)
						secs = (now - v->run_start_ms) /
						       1000u;
					snprintf(hint, sizeof(hint),
						 L_(" occ 正在思考… %llus · Esc 中断"),
						 secs);
					avail = iw - (col - ix);
					tui_utf8_clip_cols(hint,
							   avail > 0 ?
								(size_t)avail : 0,
							   clip, sizeof(clip));
					(void)tui_screen_put(s, input_y, col,
							     clip,
							     strlen(clip),
							     a_muted);
				}
			} else {
				const char *wm =
					L_("▌ 输入消息…  / 指令 · Tab 补全");

				(void)tui_screen_put(s, input_y, ix, wm,
						     strlen(wm), a_muted);
			}
		}
	}

	if (newui) {
		/* UXAB 6/E. 一行流 footer（全宽底部，无框）：
		 * `[ctrl+b] 会话 · model · N% · ↑in ↓out ccr · cwd`——
		 * 会话名不出现在 footer（一职一地：会话名→侧栏、
		 * token/计数→footer 唯一一处）；↑绿/↓正常/c紫、水位按
		 * tier 着色（70 黄 90 红）。窄宽降级：先去 cwd、再去
		 * tokens、再去水位、再去键位提示（模型名最后保底）。 */
		struct tui_footer f;
		char sin[24], sout[24], scr[24], pctb[24];
		char modelb[80], tokb[96], hint[32];
		int wseg[5], on[5];
		tui_attr sega[5];
		int i, nseg, need, col = 0;
		static const char sep[] = " · ";

		memset(&f, 0, sizeof(f));
		v->hooks.fill_usage(v->hooks.ud, &f);
		/* P-45：ctx fallback 星挪水位段尾（~42%*）——模型段含
		 * 档标（… · 特权*），旧位置两星同形相叠致「特权*」假
		 * 提权观感（真机 P-45 实证①）；水位段无 pct 时随降级
		 * 丢弃（cwd→tokens→水位递减序不变）。 */
		snprintf(modelb, sizeof(modelb), "%s", f.model);
		tui_usage_fmt(f.in > 0 ? f.in : 0, sin, sizeof(sin));
		tui_usage_fmt(f.out > 0 ? f.out : 0, sout, sizeof(sout));
		tui_usage_fmt(f.cache_read > 0 ? f.cache_read : 0, scr,
			      sizeof(scr));
		if (f.pct >= 0)
			snprintf(pctb, sizeof(pctb), "%s%d%%%s",
				 f.est ? "~" : "", f.pct,
				 f.fallback ? "*" : "");
		else
			pctb[0] = '\0';
		snprintf(tokb, sizeof(tokb), "↑%s "
			 "↓%s c%s", sin, sout, scr);
		hint[0] = '\0';
		{
			char kb[24];

			kb[0] = '\0';
			if (v->km)
				(void)tui_keymap_binding_str(v->km,
							     "sidebar.toggle",
							     kb, sizeof(kb));
			if (kb[0])
				snprintf(hint, sizeof(hint), L_("[%s] 会话"), kb);
			else
				snprintf(hint, sizeof(hint), "%s", L_("会话"));
		}
		/* 段表（顺序=渲染顺序）：hint / model / pct / tokens / cwd */
		on[0] = 1;
		wseg[0] = tv_str_cols(hint);
		sega[0] = a_muted;
		on[1] = 1;
		wseg[1] = tv_str_cols(modelb);
		sega[1] = tui_thm_attr(TUI_THM_FG, TUI_THM_BG, TUI_ST_BOLD);
		on[2] = pctb[0] ? 1 : 0;
		wseg[2] = tv_str_cols(pctb);
		sega[2] = f.pct >= 0 ?
			  (tui_usage_tier(f.pct) == 2 ? a_err :
			   tui_usage_tier(f.pct) == 1 ? a_warn : a_muted) :
			  a_muted;
		on[3] = 1;
		wseg[3] = tv_str_cols(tokb);
		sega[3] = a_muted;
		on[4] = f.cwd[0] ? 1 : 0;
		wseg[4] = tv_str_cols(f.cwd);
		sega[4] = a_muted;
		for (;;) {
			need = 0;
			nseg = 0;
			for (i = 0; i < 5; i++) {
				if (!on[i])
					continue;
				need += wseg[i];
				nseg++;
			}
			if (nseg > 1)
				need += (nseg - 1) * 3;
			if (need <= cols)
				break;
			if (on[4]) {
				on[4] = 0;
				continue;
			}
			if (on[3]) {
				on[3] = 0;
				continue;
			}
			if (on[2]) {
				on[2] = 0;
				continue;
			}
			if (on[0]) {
				on[0] = 0;
				continue;
			}
			break;		/* 只剩模型名（put 自然截断） */
		}
		for (i = 0; i < 5; i++) {
			if (!on[i])
				continue;
			if (col > 0)
				col = tui_screen_put(s, status_y, col, sep,
						     sizeof(sep) - 1, a_muted);
			if (col < 0)
				col = 0;
			if (i == 3) {
				/* tokens 三色段：↑绿 ↓正常 c紫 */
				char piece[64];
				tui_attr a_up = tui_thm_attr(TUI_THM_OK,
							     TUI_THM_BG, 0);
				tui_attr a_dn = tui_thm_attr(TUI_THM_FG,
							     TUI_THM_BG, 0);
				tui_attr a_ca = tui_thm_attr(TUI_THM_CACHE,
							     TUI_THM_BG, 0);

				snprintf(piece, sizeof(piece),
					 "↑%s", sin);
				col = tui_screen_put(s, status_y, col, piece,
						     strlen(piece), a_up);
				snprintf(piece, sizeof(piece),
					 " ↓%s", sout);
				col = tui_screen_put(s, status_y, col, piece,
						     strlen(piece), a_dn);
				snprintf(piece, sizeof(piece), " c%s", scr);
				col = tui_screen_put(s, status_y, col, piece,
						     strlen(piece), a_ca);
			} else {
				const char *txt = i == 0 ? hint :
						  i == 1 ? modelb :
						  i == 2 ? pctb : f.cwd;

				col = tui_screen_put(s, status_y, col, txt,
						     strlen(txt), sega[i]);
			}
			if (col < 0)
				col = 0;
		}
	} else if (!newui && mw > 0) {
		/* 状态行（旧回落）：运行中 spinner+提示；空闲 cwd:repo */
		if (v->running) {
			static const char hint[] = " esc interrupt";
			const char *sp = tui_thm_spinner(now);
			int col = tui_screen_put(s, status_y, mx, sp,
						 strlen(sp), a_muted);

			if (col > mx)
				(void)tui_screen_put(s, status_y, col,
						     hint, sizeof(hint) - 1,
						     a_muted);
		} else {
			buf[0] = '\0';
			if (v->hooks.fill_status)
				(void)v->hooks.fill_status(v->hooks.ud, buf,
							   sizeof(buf));
			if (buf[0])
				(void)tui_screen_put(s, status_y, mx, buf,
						     strlen(buf), a_muted);
		}
	}

	/* W2 stays modal, but leaves the upper conversation visible. */
	if (tui_overlay_active(v->ov)) {
		tui_screen panel = *s;
		const int w2_rows = 10;
		int top = 0;
		int ovr = -1, ovc = -1;

		if (tui_overlay_id(v->ov) == TUI_VIEW_OV_W2 && s->rows > w2_rows) {
			top = s->rows - w2_rows;
			panel.rows = w2_rows;
			panel.cells += (size_t)top * s->cols;
			panel.dirty += top;
		}
		tui_overlay_render(v->ov, &panel, &ovr, &ovc);
		if (ovr >= 0) {
			ovr += top;
			if (v->cursor_hidden) {
				tui_term_show_cursor(&v->term);
				v->cursor_hidden = 0;
			}
			cr = ovr;
			cc = ovc;
		} else {
			if (!v->cursor_hidden) {
				tui_term_hide_cursor(&v->term);
				v->cursor_hidden = 1;
			}
			cr = -1;
			cc = -1;
		}
	} else if (v->cursor_hidden) {
		tui_term_show_cursor(&v->term);
		v->cursor_hidden = 0;
	}

	return tui_renderer_flush(v->ren, cr, cc);
}

/* ---- 主循环 ---- */

/* P-41/P-44：输出致命（flush -2/-1 或心跳探针 -2/-1）的人话日志行
 * （fbterm 链上 stderr 落 aik-console.err）——wd 行带触发时限毫秒值。
 * CON-01：楔死 / 慢消费分面与明细行由 tui_sink_fatal_log 统一落
 * （与登录门同一格式） */
static void tv_sink_fatal_msg(const tui_renderer *ren, int frc)
{
	tui_sink_fatal_log(&ren->sink, frc);
}

/* CON-01：致命自退的触发面（"no-progress" / "slow-progress" / "io"）。
 * 进程级单值：occ 在 view 销毁后读它，写进退出 marker，登录链日志
 * 才分得清楔死、慢消费与 IO 错。空串=本次 run 未触发。 */
static char tv_exit_kind[16];

static void tv_note_fatal(const tui_view *v, int frc)
{
	const char *k = "io";

	if (frc == -2)
		k = v->ren->sink.wd_kind == TUI_WD_SLOW_PROGRESS ?
		    "slow-progress" : "no-progress";
	snprintf(tv_exit_kind, sizeof(tv_exit_kind), "%s", k);
	tv_sink_fatal_msg(v->ren, frc);
}

const char *tui_view_exit_kind(void)
{
	return tv_exit_kind;
}

int tui_view_run(tui_view *v)
{
	int rc;
	int wd_exit = 0;		/* P-41/P-44：72=输出看门狗/IO 自退 */
	int rows = 24, cols = 80;
	tui_sink sink;

	tv_exit_kind[0] = '\0';

	if (!v)
		return -1;
	tui_term_init(&v->term, STDOUT_FILENO);
	rc = tui_term_enter(&v->term);
	if (rc != 0)
		return rc;		/* 2=非 tty（stderr 已报）/-1=系统错 */
	tui_term_show_cursor(&v->term);
	if (v->hooks.on_entered)
		v->hooks.on_entered(v->hooks.ud);

	tui_term_get_size(v->term.fd, &rows, &cols);
	/* P-41/P-44：fd 汇改缓冲模式——一帧字节先进缓冲、flush 尾一次
	 * drain（整帧原子批次；消费端健康时整帧一次 write(2)，fbterm 解析
	 * 器碎片饲喂面同步收敛），配输出看门狗（fbterm 楔死不消费 pty 时
	 * 15s 内自退，aik-console v7 重启整链）。O_NONBLOCK 只影响本 fd
	 * 描述；leave 收尾 set_blocking 还原。 */
	if (tui_sink_init_fd_buf(&sink, STDOUT_FILENO) != 0) {
		tui_term_leave(&v->term);
		return -1;
	}
	v->ren = tui_renderer_create(rows, cols, sink);
	if (!v->ren) {
		tui_sink_fini(&sink);
		tui_term_leave(&v->term);
		return -1;
	}
	/* 权威副本=ren->sink（create 已修正 ctx 自指）；term 的光标/鼠标/
	 * kitty 序列也走它——渲染过程中的序列与帧同批，不破坏帧原子性 */
	v->term.bsink = &v->ren->sink;
	/* P-41/P-44c：空闲心跳周期 env OCC_TUI_HB_MS（缺省 5000，0=禁用，
	 * 钳位 [0,600000] 防误配抖动）——wd 只能伴帧输出计时，静止窗口
	 * （chat 空闲无 busy 水印）零输出=楔死不可见；体量心跳（56KB
	 * "\x1b[m" 拍，见 tui_renderer_heartbeat）补此真空 */
	v->hb_ms = 5000;
	{
		const char *e = getenv("OCC_TUI_HB_MS");

		if (e && e[0]) {
			long hv = strtol(e, NULL, 10);

			if (hv >= 0 && hv <= 600000)
				v->hb_ms = (int)hv;
		}
	}
	v->hb_next = tv_now_ms() + (uint64_t)v->hb_ms;
	/* B5：能力诚实开鼠标（TERM 缺失/dumb → tui_mouse_enable -1 →
	 * mouse_on=0，无假交互；/help 按此如实展示） */
	v->mouse_on = (tui_mouse_enable(&v->term, 1) == 0);
	tv_pull_sessions(v);
	/* theme/keymap 回落 notice（create 期发现；进屏后打——诚实注明） */
	if (v->init_notice[0][0])
		tui_chat_add_notice(v->chat, v->init_notice[0]);
	if (v->init_notice[1][0])
		tui_chat_add_notice(v->chat, v->init_notice[1]);
	v->dirty_needed = 1;

	for (;;) {
		uint64_t now = tv_now_ms();
		struct pollfd pf[2];
		int timeout = -1;
		int n;
		long esc;

		/* leader 序列 2s 超时结算（OCD keymap.tsx:143） */
		if (v->leader_pending && now >= v->leader_deadline)
			v->leader_pending = 0;

		if (tv_drain(v))
			v->dirty_needed = 1;
		/* resize：SIGWINCH 只置 flag，这里消费 */
		{
			int nr = 0, nc = 0;

			if (tui_frame_check_resize(v->term.fd, &nr, &nc)) {
				tui_renderer_resize(v->ren, nr, nc);
				v->dirty_needed = 1;
			}
		}
		/* 运行中：30fps 常刷（spinner 动画 + 流式即时性）；
		 * busy 态（异步验证）同口径常刷驱动 overlay spinner */
		if (v->running || v->busy)
			v->dirty_needed = 1;
		if (v->dirty_needed && tui_frame_due(&v->frame, now)) {
			int frc = tv_render(v, now);

			tui_frame_mark(&v->frame, now);
			v->dirty_needed = 0;
			/* P-41/P-44：输出看门狗/IO 错——退出码 72 自退
			 * （occ.c 清理链照走后以 72 退出；aik-console v7
			 * sleep 2 重启整链=冻结自愈）。先人话落 stderr
			 * （fbterm 链上进 aik-console.err），再走循环尾
			 * 统一收口（join/复位/leave——leave 对楔死终端
			 * 跳过恢复字节防挂死）。 */
			if (frc == -2 || frc == -1) {
				tv_note_fatal(v, frc);
				wd_exit = 72;
				break;
			}
		}
		if (v->quit)
			break;

		/* poll 超时：待渲染/busy 态（spinner 常刷——无事件也要按时醒）
		 * → 帧门剩余；孤立 Esc→结算截止。
		 * T1：running 也计入——上面渲染后 dirty 清零，若只看 dirty
		 * 会在「等首个 token」这类无事件窗口里 poll(-1) 睡死：spinner
		 * 冻帧、计时水印不走（T1 视觉自证实测）。 */
		if (v->dirty_needed || v->busy || v->running) {
			uint64_t w = tui_frame_wait_ms(&v->frame, now);

			timeout = (w > 0x7ffffffu) ? 0x7fffffff : (int)w;
		}
		esc = tui_input_esc_deadline(&v->input, now);
		if (esc >= 0 && (timeout < 0 || esc < timeout))
			timeout = (int)esc;
		if (v->leader_pending) {
			uint64_t rem = v->leader_deadline > now ?
				       v->leader_deadline - now : 0;
			int li = rem > 0x7fffffffu ? 0x7fffffff : (int)rem;

			if (timeout < 0 || li < timeout)
				timeout = li;
		}
		/* E8：on_tick 1s 节流（到点必调——poll 超时兜底，无事件
		 * 窗口不睡死；occ.c 侧自判面板开合，闭态 no-op 零开销） */
		if (v->hooks.on_tick) {
			if (now >= v->next_tick) {
				v->hooks.on_tick(v->hooks.ud);
				v->next_tick = now + 1000;
			} else {
				uint64_t trem = v->next_tick - now;

				if (trem > 0x7fffffffu)
					trem = 0x7fffffffu;
				if (timeout < 0 || trem < (uint64_t)timeout)
					timeout = (int)trem;
			}
		}
		/* P-41/P-44c：空闲心跳——wd 只能伴帧输出计时，静止窗口
		 * （无事件/无 busy 水印）零输出=楔死不可见。到期发体量
		 * 心跳（56KB SGR 复位拍+cur_attr 重放，零视觉）+立即
		 * drain；-1/-2 走既有 72 自退路径。心跳自身不置 dirty、
		 * 不重绘；poll 超时无条件并入「距下次心跳」——探针刚发
		 * 过也要并入（否则 timeout 留 -1，空闲 poll(-1) 睡死到
		 * 下个外部事件，心跳变一次性）。 */
		if (v->hb_ms > 0) {
			if (now >= v->hb_next) {
				int prc = tui_renderer_heartbeat(v->ren);

				v->hb_next = now + (uint64_t)v->hb_ms;
				if (prc == -2 || prc == -1) {
					tv_note_fatal(v, prc);
					wd_exit = 72;
					break;
				}
			}
			{
				uint64_t hrem = v->hb_next > now ?
						v->hb_next - now : 0;

				if (hrem > 0x7fffffffu)
					hrem = 0x7fffffffu;
				if (timeout < 0 || hrem < (uint64_t)timeout)
					timeout = (int)hrem;
			}
		}

		pf[0].fd = STDIN_FILENO;
		pf[0].events = POLLIN;
		pf[0].revents = 0;
		pf[1].fd = v->wake[0];	/* 自唤醒 pipe 读端（写端=post） */		pf[1].events = POLLIN;
		pf[1].revents = 0;
		n = poll(pf, 2, timeout);
		if (n < 0) {
			if (errno == EINTR)
				continue;	/* SIGWINCH/SIGINT：回到循环顶 */
			break;
		}
		if (pf[0].revents & (POLLIN | POLLHUP)) {
			char buf[1024];
			ssize_t r = read(STDIN_FILENO, buf, sizeof(buf));

			if (r > 0) {
				(void)tui_input_feed(&v->input, buf,
						     (size_t)r, tv_now_ms());
				/* CON-01：输入到达留痕——只记字节数、事件环
				 * 丢弃数与占用，绝不记键内容 */
				tui_input_trace_note((size_t)r, v->input.dropped,
						     v->input.q_count);
				tv_drain_keys(v);
			} else if (r == 0) {
				break;		/* stdin EOF → 退出 */
			} else if (errno != EINTR && errno != EAGAIN) {
				break;
			}
		}
		if (pf[1].revents & POLLIN) {
			char sinkbuf[256];

			while (read(v->wake[0], sinkbuf, sizeof(sinkbuf)) > 0)
				;		/* 排空唤醒字节 */
		}
		/* 孤立 Esc 结算（25ms 无续字节 → ESC 键事件） */
		(void)tui_input_tick(&v->input, tv_now_ms());
		tv_drain_keys(v);
	}

	/* 收口：拒收新事件 → 中断+join worker（on_shutdown）→ 鼠标/kitty
	 * 复位（B5/B6：不留终端在增强模式）→ 退屏（leave 内先 drain+
	 * set_blocking；wd 路径跳过恢复字节防挂死） */
	pthread_mutex_lock(&v->qm);
	v->closing = 1;
	pthread_cond_broadcast(&v->qc);
	pthread_mutex_unlock(&v->qm);
	if (v->hooks.on_shutdown)
		v->hooks.on_shutdown(v->hooks.ud);
	tv_kitty_pop(v);
	if (v->mouse_on)
		(void)tui_mouse_enable(&v->term, 0);
	tui_term_leave(&v->term);
	tui_input_trace_flush();	/* CON-01：末次计数落盘 */
	/* P-41/P-44d：致命自退（72）单点击毙楔死的 fbterm 父进程——
	 * 时机选「收口链后、return 前」而非 stderr 行后即杀：单点恰一次
	 * （多处调用有 ppid 复用误杀风险），且 stderr 本就落 aik-console
	 * .err 文件（不经 pty）——日志交付与击毙顺序无耦合；收口链
	 * 在粘性 wd 下按设计全非阻塞，毫秒级延迟可忽略 */
	if (wd_exit)
		tui_out_fatal_kill_parent();
	return wd_exit;		/* 72=输出看门狗/IO 自退；0=正常退出 */
}

/* ---- 构造/析构 ---- */

tui_view *tui_view_create(const tui_view_hooks *hooks)
{
	tui_view *v = calloc(1, sizeof(*v));

	if (!v)
		return NULL;
	if (hooks)
		v->hooks = *hooks;
	tui_theme_default(&v->th);
	tui_input_init(&v->input);
	tui_frame_init(&v->frame);
	v->chat = tui_chat_create(&v->th);
	v->ib = tui_inputbox_create(&v->th);
	v->ov = tui_overlay_create();
	v->km = tui_keymap_create();
	if (!v->chat || !v->ib || !v->ov || !v->km) {
		tui_view_destroy(v);
		return NULL;
	}
	/* ---- T9c3 数据文件（产品配置路径；坏文件回落+进屏 notice） ---- */
	{
		char path[512];
		char e[300];
		const char *home = getenv("HOME");
		const char *env = getenv("OCC_THEME");

		path[0] = '\0';
		if (env && env[0])
			snprintf(path, sizeof(path), "%s", env);
		else if (home && home[0])
			snprintf(path, sizeof(path), "%s/.occ/theme.ini",
				 home);
		e[0] = '\0';
		if (path[0] && tui_thm_load(path, e, sizeof(e)) != 0)
			snprintf(v->init_notice[0], sizeof(v->init_notice[0]),
				 L_("%s — 已回落出厂缺省调色板"), e);
	}
	{
		char path[512];
		char e[300];
		const char *home = getenv("HOME");
		const char *env = getenv("OCC_KEYMAP");

		path[0] = '\0';
		if (env && env[0])
			snprintf(path, sizeof(path), "%s", env);
		else if (home && home[0])
			snprintf(path, sizeof(path), "%s/.occ/keymap", home);
		e[0] = '\0';
		if (path[0] && tui_keymap_load(v->km, path, e, sizeof(e)) != 0)
			snprintf(v->init_notice[1], sizeof(v->init_notice[1]),
				 L_("%s — 已回落默认键位表"), e);
	}
	pthread_mutex_init(&v->qm, NULL);
	pthread_cond_init(&v->qc, NULL);
	if (pipe(v->wake) != 0) {
		tui_view_destroy(v);
		return NULL;
	}
	(void)fcntl(v->wake[0], F_SETFL, O_NONBLOCK);
	(void)fcntl(v->wake[1], F_SETFL, O_NONBLOCK);
	(void)fcntl(v->wake[0], F_SETFD, FD_CLOEXEC);
	(void)fcntl(v->wake[1], F_SETFD, FD_CLOEXEC);
	return v;
}

void tui_view_destroy(tui_view *v)
{
	int i;

	if (!v)
		return;
	/* 防御：未走 run 的早退路径也要拒收 */
	pthread_mutex_lock(&v->qm);
	v->closing = 1;
	pthread_cond_broadcast(&v->qc);
	for (i = 0; i < v->qn; i++)
		tv_free_ev(&v->q[(v->qh + i) % TV_QMAX]);
	v->qn = 0;
	pthread_mutex_unlock(&v->qm);

	if (v->wake[0] >= 0)
		close(v->wake[0]);
	if (v->wake[1] >= 0)
		close(v->wake[1]);
	pthread_cond_destroy(&v->qc);
	pthread_mutex_destroy(&v->qm);
	if (v->ren)
		tui_renderer_destroy(v->ren);
	tui_chat_destroy(v->chat);
	tui_inputbox_destroy(v->ib);
	tui_overlay_destroy(v->ov);
	tui_keymap_destroy(v->km);
	free(v);
}

/* ---- T9c3 覆盖层 API ---- */

int tui_view_open_list(tui_view *v, int ov_id, const char *title,
		       const tui_ov_item *items, int n, int searchable,
		       const char *footer)
{
	int rc;

	if (!v)
		return -1;
	v->leader_pending = 0;		/* 开面板取消 leader 序列 */
	rc = tui_overlay_set_list(v->ov, ov_id, title, items, n, searchable,
				  footer);
	v->dirty_needed = 1;
	return rc;
}

int tui_view_open_input(tui_view *v, int ov_id, const char *title,
			const char *prompt, const char *initial, int mask)
{
	int rc;

	if (!v)
		return -1;
	v->leader_pending = 0;
	rc = tui_overlay_set_input(v->ov, ov_id, title, prompt, initial,
				   mask);
	v->dirty_needed = 1;
	return rc;
}

void tui_view_close_overlay(tui_view *v)
{
	if (!v)
		return;
	tui_overlay_clear(v->ov);
	v->dirty_needed = 1;
}

void tui_view_overlay_status(tui_view *v, const char *msg, int is_err)
{
	if (!v)
		return;
	tui_overlay_status(v->ov, msg, is_err);
	v->dirty_needed = 1;
}

/* P-45：清空输入覆盖层当前文本（面板保留——/su 错密码后防残留拼接） */
void tui_view_overlay_clear_input(tui_view *v)
{
	if (!v)
		return;
	tui_overlay_clear_input(v->ov);
	v->dirty_needed = 1;
}

int tui_view_overlay_open(const tui_view *v)
{
	return v && tui_overlay_active(v->ov);
}

/* E8：覆盖层 ov_id（未开=0）——occ.c 轮询刷新只认自己的面板 */
int tui_view_overlay_id(const tui_view *v)
{
	return (v && tui_overlay_active(v->ov)) ? tui_overlay_id(v->ov) : 0;
}

void tui_view_paint(tui_view *v)
{
	if (!v || !v->ren)
		return;
	/* P-41/P-44：paint 由 occ.c 阻塞调用前主动落帧；wd/IO 失败不在此
	 * 处置——wd 粘性保证主循环下一帧 flush 捕获并 72 自退 */
	(void)tv_render(v, tv_now_ms());
	v->dirty_needed = 0;
}

void tui_view_set_busy(tui_view *v, int on)
{
	if (!v)
		return;
	v->busy = on ? 1 : 0;
	tui_overlay_busy(v->ov, v->busy);
	v->dirty_needed = 1;
}

/* B8：异步改会话数据后拉侧栏快照（/rename AI 标题成功路径——主线程） */
void tui_view_refresh_sessions(tui_view *v)
{
	if (!v)
		return;
	tv_pull_sessions(v);
	v->dirty_needed = 1;
}

/* UXAB：assistant 块头标签透传（occ.c 在模型解析/切换后调用） */
void tui_view_set_assist_label(tui_view *v, const char *label)
{
	if (!v)
		return;
	tui_chat_set_assist_label(v->chat, label);
	v->dirty_needed = 1;
}

/* ---- T2：转写区观察口（occ.c 增量加载/内存闸） ---- */

int tui_view_scroll_info(const tui_view *v, struct tui_chat_scrollinfo *out)
{
	if (!v)
		return -1;
	return tui_chat_scroll_info(v->chat, out);
}

int tui_view_top_anchor(const tui_view *v, char *msg_id, size_t cap,
			int *line_off)
{
	if (!v)
		return -1;
	return tui_chat_top_anchor(v->chat, msg_id, cap, line_off);
}
