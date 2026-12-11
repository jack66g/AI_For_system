/* SPDX-License-Identifier: GPL-2.0 */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "canvas_ui.h"
#include "desktop_lang.h"	/* 桌面界面语言（L_/init/set） */
#include "fb_seat.h"
#include "desktop/component_lease.h"
#include "ime_process.h"
#include "model_process.h"
#include "notice_drawer.h"
#include "observer.h"
#include "tty_raw.h"
#include "workspace.h"
#include "voice_process.h"
#include "x11_process.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <png.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <sys/timerfd.h>
#include <unistd.h>

struct x11_grab {
	size_t slot;
	unsigned buttons, x, y;
};

enum { EDGE_ART_SIZE = 96 };
extern const unsigned char edge_companion_png[], edge_companion_png_end[];

enum edge_state { EDGE_PEEK, EDGE_BALL, EDGE_PANEL };
enum edge_target { EDGE_OUTSIDE, EDGE_TOGGLE, EDGE_OPEN_AI, EDGE_OPEN_TASK, EDGE_OPEN_SESSION, EDGE_NOTICE, EDGE_BODY, EDGE_SETTINGS, EDGE_DICTATE };

struct stage {
	struct surface surface;
	const char *output;
	/* The framebuffer seat (--fb), or NULL for the frame.png preview. Pointer
	 * state is read through pointer_state(): the seat's, or without a seat the
	 * soft pointer that terminal mouse reports move. */
	struct fb_seat *seat;
	struct fb_seat soft;
	int selection_dirty;	/* a mouse selection changed since the last frame */
	int timer_fd, key_fd;
	size_t timer_source, chat_source, signal_source, ime_source, model_source, key_source;
	size_t key_length, x11_source;
	const char *x11_worker, *x11_server;
	struct x11_process x11[CANVAS_X11_LIMIT];
	struct x11_grab x11_grab;
	unsigned char sequence[16];
	struct dsk_observer *observer;
	const char *occ, *database, *ime_binary, *bridge_binary;
	pid_t bridge_pid;
	char source[DSK_TASK_DB_ID_CAPACITY];
	struct chat_process child;
	struct ime_process ime;
	/* The text box that holds the keyboard focus, as the input method sees it;
	 * focus_field() fills it in anew on every call. */
	struct aik_input_field field;
	struct model_process model;
	struct voice_config voice_config;
	const char *speaker;
	struct voice_process voice;
	size_t voice_source;
	int voice_from_edge, voice_error, voice_auto_send, voice_round;
	char voice_sid[DSK_WORKSPACE_SID];
	/* The pinyin engine (see ime_launch()): when its last launch began, on
	 * the monotonic clock in ms, which is also what spaces the launches; how
	 * many launches in a row came to nothing; whether the switch is waiting
	 * for that pause to end; and which message of the composer is the
	 * engine's own. */
	int64_t ime_started_ms;
	int ime_failures, ime_retry;
	const char *ime_notice;
	struct termios terminal;
	sigset_t original_mask;
	int terminal_saved, input_signal;
	struct workspace workspace;
	struct canvas_ui canvases;
	struct notice_drawer notice;
	enum edge_state edge;
	int edge_scroll;
	int edge_art_ready;
	unsigned char edge_art[EDGE_ART_SIZE * EDGE_ART_SIZE * 4];
	enum edge_target edge_pressed;
	struct { char id[65], sid[DSK_WORKSPACE_SID]; } edge_task_press;
	unsigned edge_buttons;
	int64_t edge_canvas;
	enum canvas_mode edge_window;
	size_t edge_x11;
	unsigned confirmation_drawn, confirmation_press;
	int confirmation_focus, confirmation_button;
	struct chat_tool_event visible_tool;
};

static void model_cancel(struct stage *v);
static void update_pointer(struct stage *v);
static const struct aik_input_field *canvas_field(struct stage *v);
static int preview_pointer(struct stage *v, enum dsk_control *action);
static enum dsk_control seat_update(struct stage *v, enum seat_event event, const struct seat_mouse_report *report);

static const char *field(const aik_json *object, const char *key)
{
	const char *value = aik_json_str(aik_json_get(object, key));

	return value ? value : "";
}

static int task_unread(const struct workspace *w)
{
	int count = 0;

	for (size_t i = 0; i < w->activity_count; ++i)
		count += w->unread[i];
	return count;
}

/* Pointer state of either input path: the framebuffer seat's, or without one
 * the soft pointer that terminal mouse reports move over the frame.png preview. */
static struct fb_seat *pointer_state(struct stage *v)
{
	return v->seat ? v->seat : &v->soft;
}

/* The view on screen has text fields that take edit keys and mouse selection:
 * Settings over anything, or the AI workspace. */
static int text_view(const struct stage *v)
{
	return v->workspace.settings != SETTINGS_CLOSED || v->canvases.mode == CANVAS_HIDDEN;
}

enum {
	EDGE_DIAMETER = 40, EDGE_Y = DESKTOP_HEIGHT / 2 - EDGE_DIAMETER / 2,
	EDGE_PANEL_X = DESKTOP_WIDTH - 368, EDGE_PANEL_W = 306,
	EDGE_BAR_X = 985, EDGE_BAR_W = 114, EDGE_CONTENT_Y = 49, EDGE_TASK_CARD_H = 46,
	VOICE_BAR_X = 692, VOICE_BAR_W = 138, VOICE_PANEL_X = 157,
};

static int edge_available(const struct stage *v)
{
	if (v->child.confirmation.id || !v->canvases.store || v->workspace.settings != SETTINGS_CLOSED ||
	    v->notice.tab != NOTICE_CLOSED)
		return 0;
	switch (v->canvases.mode) {
	case CANVAS_HIDDEN: case CANVAS_DESKTOP: case CANVAS_FILES: case CANVAS_APPS:
	case CANVAS_X11: case CANVAS_SWITCHER: case CANVAS_MANAGE: case CANVAS_HISTORY:
		return 1;
	default:
		return 0;
	}
}

static int voice_available(const struct stage *v)
{
	return v->voice_config.recorder && v->seat && v->seat->active &&
	       workspace_can_compose(&v->workspace);
}

static int voice_available_in_edge(const struct stage *v)
{
	const char *pinned = v->workspace.edge_target.sid;

	return voice_available(v) && (!pinned[0] || !strcmp(pinned, v->workspace.sid));
}

static void voice_cancel(struct stage *v)
{
	v->voice_auto_send = v->voice_round = 0;
	if (v->voice.phase == VOICE_IDLE)
		return;
	v->observer->control_fds[v->voice_source] = -1;
	voice_process_cancel(&v->voice);
	puts("Voice dictation cancelled.");
}

static const char *voice_label(const struct stage *v)
{
	switch (v->voice.phase) {
	case VOICE_RECORDING: return L_("正在录音");
	case VOICE_STOPPING: return L_("正在停止录音");
	case VOICE_RECORDED: return L_("松开转写");
	case VOICE_TRANSCRIBING: return L_("本地转写中");
	case VOICE_SPEAKING: return L_("正在播报");
	default: return v->voice_error ? L_("听写失败 · 重试") :
		v->workspace.voice_turn ? L_("按住对话") : L_("按住听写");
	}
}

static int edge_ball_x(const struct stage *v)
{
	return DESKTOP_WIDTH - (v->edge == EDGE_PEEK ? EDGE_DIAMETER / 2 : EDGE_DIAMETER + 8);
}

static enum edge_target edge_hit(const struct stage *v, int x, int y)
{
	if (!edge_available(v))
		return EDGE_OUTSIDE;
	if (v->canvases.mode == CANVAS_HIDDEN) {
		if (voice_available(v) && x >= WORK_VOICE_X && x < WORK_VOICE_X + WORK_VOICE_W &&
		    y >= WORK_VOICE_Y && y < WORK_VOICE_Y + WORK_VOICE_H)
			return EDGE_DICTATE;
		return x >= WORK_HIDE_X && x < WORK_HIDE_X + WORK_HIDE_W &&
		       y >= WORK_HIDE_Y && y < WORK_HIDE_Y + WORK_HIDE_H ? EDGE_OPEN_AI : EDGE_OUTSIDE;
	}
	int left = edge_ball_x(v);
	if (x >= left && x < left + EDGE_DIAMETER && y >= EDGE_Y && y < EDGE_Y + EDGE_DIAMETER)
		return EDGE_TOGGLE;
	int height = workspace_edge_height(&v->workspace);
	int top = (DESKTOP_HEIGHT - height) / 2;

	if (v->edge == EDGE_PANEL && x >= EDGE_PANEL_X && x < EDGE_PANEL_X + EDGE_PANEL_W &&
	    y >= top && y < top + height) {
		if (y < top + 46 && x >= EDGE_PANEL_X + EDGE_PANEL_W - 64)
			return EDGE_SETTINGS;
		if (x >= EDGE_PANEL_X + 15 && x < EDGE_PANEL_X + EDGE_PANEL_W - 15 &&
		    y >= top + EDGE_CONTENT_Y && y < top + EDGE_CONTENT_Y + EDGE_TASK_CARD_H) {
			const struct workspace *w = &v->workspace;

			if (w->edge_quiet)
				return EDGE_NOTICE;
			if (w->edge_target.sid[0] && !w->edge_target.task[0] &&
			    w->edge_session_available && (w->edge_items & CANVAS_EDGE_TASK))
				return EDGE_OPEN_SESSION;
			if ((w->edge_items & CANVAS_EDGE_TASK) && workspace_side_task(w).task)
				return EDGE_OPEN_TASK;
		}
		if (y >= top + height - 44) {
			if (voice_available_in_edge(v) && x >= EDGE_PANEL_X + VOICE_PANEL_X && x < EDGE_PANEL_X + EDGE_PANEL_W - 15)
				return EDGE_DICTATE;
			return EDGE_OPEN_AI;
		}
		return EDGE_BODY;
	}
	return EDGE_OUTSIDE;
}

static void edge_toggle_workspace(struct stage *v)
{
	struct canvas_ui *ui = &v->canvases;

	voice_cancel(v);
	if (ui->mode == CANVAS_HIDDEN) {
		if (!canvas_ui_resume(ui))
			return;
		if (ui->current.id == v->edge_canvas) {
			if (v->edge_window == CANVAS_FILES || v->edge_window == CANVAS_APPS) {
				ui->mode = v->edge_window;
			} else if (v->edge_window == CANVAS_X11 && v->edge_x11 < CANVAS_X11_LIMIT &&
				   ui->x11[v->edge_x11].owner == ui->current.id &&
				   !ui->x11[v->edge_x11].minimized) {
				ui->x11_active = v->edge_x11;
				ui->mode = CANVAS_X11;
			}
		}
		puts("AI workspace tucked away.");
	} else {
		v->edge_canvas = ui->current.id;
		v->edge_window = ui->mode;
		v->edge_x11 = ui->x11_active;
		canvas_ui_hide(ui);
		puts("AI workspace restored.");
	}
	v->edge = EDGE_PEEK;
	v->edge_scroll = 0;
}

static void edge_box(struct surface *s, int x, int y, int w, int h, int radius, uint32_t color)
{
	int left = x * s->width / DESKTOP_WIDTH;
	int top = y * s->height / DESKTOP_HEIGHT;

	box(s, left, top, (x + w) * s->width / DESKTOP_WIDTH - left,
	    (y + h) * s->height / DESKTOP_HEIGHT - top,
	    radius * s->width / DESKTOP_WIDTH, color);
}

static void edge_label(struct surface *s, int x, int y, int w, int size, uint32_t color, const char *text)
{
	int pixels = (size * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	label(s, x * s->width / DESKTOP_WIDTH, y * s->height / DESKTOP_HEIGHT,
	      w * s->width / DESKTOP_WIDTH, pixels > 0 ? pixels : 1, 1, color, text);
}

static void edge_art_read(struct stage *v)
{
	png_image image = { .version = PNG_IMAGE_VERSION };
	size_t size = (uintptr_t)edge_companion_png_end - (uintptr_t)edge_companion_png;

	if (png_image_begin_read_from_memory(&image, edge_companion_png, size) &&
	    image.width == EDGE_ART_SIZE && image.height == EDGE_ART_SIZE) {
		image.format = PNG_FORMAT_RGBA;
		v->edge_art_ready = png_image_finish_read(&image, NULL, v->edge_art, 0, NULL);
	}
	png_image_free(&image);
}

static void edge_companion(struct stage *v, int x, int y, int diameter)
{
	struct surface *s = &v->surface;
	int left = x * s->width / DESKTOP_WIDTH;
	int top = y * s->height / DESKTOP_HEIGHT;
	int width = (x + diameter) * s->width / DESKTOP_WIDTH - left;
	int height = width;
	top = (top + (y + diameter) * s->height / DESKTOP_HEIGHT - height) / 2;

	if (!v->edge_art_ready) {
		edge_box(s, x, y, diameter, diameter, diameter / 2, 0x7695dc);
		return;
	}
	for (int row = 0; row < height && top + row < s->height; ++row) {
		int sy = row * EDGE_ART_SIZE / height;
		for (int col = 0; col < width && left + col < s->width; ++col) {
			int sx = col * EDGE_ART_SIZE / width;
			const unsigned char *src = v->edge_art + (sy * EDGE_ART_SIZE + sx) * 4;
			unsigned char *dst = s->rgb + ((size_t)(top + row) * s->width + left + col) * 3;
			unsigned a = src[3];

			for (int c = 0; c < 3; ++c)
				dst[c] = (unsigned char)((src[c] * a + dst[c] * (255 - a) + 127) / 255);
		}
	}
}

static const char *edge_task_phase(const struct task_row *task)
{
	if (!strcmp(task->state, "dispatched")) return L_("已派给子智能体");
	if (!strcmp(task->state, "in_review")) return L_("已交回 · 等待主会话验收");
	if (!strcmp(task->state, "done")) return L_("主会话验收通过");
	if (!strcmp(task->state, "rework")) return L_("验收退回 · 等待返工");
	return workspace_state_text(task->state);
}

static void edge_panel_draw(struct stage *v, int x, int y, int preview)
{
	struct surface *s = &v->surface;
	const struct workspace *w = &v->workspace;
	enum {
		PAPER = 0x111e30, BORDER = 0x45617a, TITLE = 0xf1f6ff,
		BODY = 0xc9d7eb, MUTED = 0x9badc6, ACCENT = 0x99e4ef,
	};
	int height = workspace_edge_height(w);
	int content = y + EDGE_CONTENT_Y;
	char key[8];

	edge_box(s, x - 3, y + 4, EDGE_PANEL_W + 6, height + 2, 20, 0x0a1522);
	edge_box(s, x - 1, y - 1, EDGE_PANEL_W + 2, height + 2, 18, BORDER);
	edge_box(s, x, y, EDGE_PANEL_W, height, 17, PAPER);
	edge_companion(v, x + 15, y + 13, 27);
	int session_pin = w->edge_target.sid[0] && !w->edge_target.task[0];
	int have_session = session_pin && w->connected && w->edge_session_available &&
		!strcmp(w->edge_target.sid, w->edge_snapshot.sid);
	const char *heading = w->edge_quiet || !w->edge_items ? L_("AI 工作台") :
		session_pin ? (have_session ? w->edge_session_title : L_("固定会话")) :
		workspace_session_title(w->title);

	edge_label(s, x + 51, y + 15, EDGE_PANEL_W - (preview ? 69 : 112), 19, TITLE,
		   heading[0] ? heading : L_("AI 工作台"));
	if (!preview) {
		edge_box(s, x + EDGE_PANEL_W - 62, y + 12, 47, 27, 6, 0x233854);
		const char *settings_word = L_("设置");
		int edge = surface_text_room(s, 13, 38, settings_word);

		edge_label(s, x + EDGE_PANEL_W - 15 - edge, y + 17, edge, 13, ACCENT, settings_word);
	}
	if (w->edge_quiet) {
		char status[85];
		int count = task_unread(w);

		snprintf(status, sizeof(status), count ? LN_("%d 条任务更新 · 打开通知", count) : L_("打开通知"), count);
		edge_box(s, x + 15, content, EDGE_PANEL_W - 30, EDGE_TASK_CARD_H, 7, 0x1b2b42);
		edge_label(s, x + 25, content + 14, EDGE_PANEL_W - 48, 15, BODY, status);
	} else if (w->edge_items & CANVAS_EDGE_TASK) {
		const struct task_row *task = session_pin ? NULL : workspace_side_task(w).task;

		edge_box(s, x + 15, content, EDGE_PANEL_W - 30, EDGE_TASK_CARD_H, 7, 0x1b2b42);
		if (task) {
			edge_label(s, x + 25, content + 5, EDGE_PANEL_W - 70, 14, BODY, task->title);
			char phase[112];

			snprintf(phase, sizeof(phase), "%s%s", w->edge_target.sid[0] ? L_("固定 · ") : "", edge_task_phase(task));
			edge_label(s, x + 25, content + 25, EDGE_PANEL_W - 70, 13, ACCENT, phase);
			if (!preview)
				edge_label(s, x + EDGE_PANEL_W - 40, content + 12, 20, 16, ACCENT, "›");
		} else if (session_pin) {
			char status[90];

			snprintf(status, sizeof(status), L_("固定会话 · %s"), have_session ?
				 workspace_state_text(w->edge_session_state) : L_("暂不可见"));
			edge_label(s, x + 25, content + 14, EDGE_PANEL_W - 50, 14, have_session ? ACCENT : MUTED, status);
		} else {
			const char *status = !w->connected ? L_("连接已断开") : w->edge_target.sid[0] ?
				L_("固定任务暂不可见") : w->tasks_ready ? L_("当前会话没有任务") : L_("正在同步任务");

			edge_label(s, x + 25, content + 14, EDGE_PANEL_W - 50, 14, MUTED, status);
		}
		content += WORKSPACE_EDGE_TASK_HEIGHT;
	}
	if (!w->edge_quiet && (w->edge_items & CANVAS_EDGE_RECENT)) {
		edge_label(s, x + 16, content, EDGE_PANEL_W - 32, 13, MUTED,
			   session_pin ? L_("固定会话近期对话") : w->history_open ? L_("当前对话页") : L_("近期对话"));
		if (session_pin ? have_session : w->history_ready && !w->history_stale && w->connected) {
			const struct message_row *messages = session_pin ? w->edge_messages : w->messages;
			size_t count = session_pin ? w->edge_message_count : w->message_count;
			size_t start = (preview || !v->edge_scroll) && count > 3 ? count - 3 : 0;

			for (size_t i = start; i < count && i - start < 3; ++i) {
				int row = content + 25 + (int)(i - start) * 25;
				const struct message_row *message = &messages[i];

				edge_box(s, x + 17, row + 5, 3, 11, 1, message->assistant ? ACCENT : BORDER);
				edge_label(s, x + 28, row, EDGE_PANEL_W - 43, 15, BODY, message->body);
			}
		} else {
			edge_label(s, x + 16, content + 25, EDGE_PANEL_W - 32, 15, BODY, L_("对话暂不可用"));
		}
	}
	int mic = !preview && voice_available_in_edge(v);
	int open_width = mic ? VOICE_PANEL_X - 22 : EDGE_PANEL_W - 30;
	int footer = y + height - 43;

	edge_box(s, x + 15, footer, open_width, 30, 7, 0x233854);
	edge_label(s, x + 26, footer + 4, open_width - 45, 15, TITLE, mic ? L_("AI 工作台") : L_("打开 AI 工作台"));
	snprintf(key, sizeof(key), "F%u", w->edge_key);
	edge_label(s, x + open_width - 18, footer + 5, 38, 13, ACCENT, key);
	if (mic) {
		uint32_t color = v->voice.phase == VOICE_RECORDING ? 0x8f3e4c : 0x264258;

		edge_box(s, x + VOICE_PANEL_X, footer, EDGE_PANEL_W - VOICE_PANEL_X - 15, 30, 7, color);
		edge_label(s, x + VOICE_PANEL_X + 11, footer + 4, EDGE_PANEL_W - VOICE_PANEL_X - 25,
			   15, TITLE, voice_label(v));
	}
}

static void edge_draw(struct stage *v)
{
	struct surface *s = &v->surface;

	if (!edge_available(v))
		return;
	if (v->canvases.mode == CANVAS_HIDDEN)
		return;
	int left = edge_ball_x(v);
	edge_box(s, left - 2, EDGE_Y - 2, EDGE_DIAMETER + 4, EDGE_DIAMETER + 4,
		 EDGE_DIAMETER / 2 + 2, 0x101c2b);
	edge_companion(v, left, EDGE_Y, EDGE_DIAMETER);
	if (v->workspace.edge_quiet && task_unread(&v->workspace))
		edge_box(s, left + 9, EDGE_Y - 1, 8, 8, 4, 0xffba76);
	if (v->edge == EDGE_PANEL)
		edge_panel_draw(v, EDGE_PANEL_X, (DESKTOP_HEIGHT - workspace_edge_height(&v->workspace)) / 2, 0);
}

static int redraw(struct stage *v, const char *announcement)
{
	struct surface *s = &v->surface;
	const struct aik_ime *ime = workspace_ime();

	if (v->seat && !v->seat->graphics) {
		if (!v->workspace.history_ready && !v->workspace.history_stale &&
		    !v->workspace.history_unavailable)
			return 0;
		if (fb_seat_activate(v->seat)) {
			perror("Could not activate the framebuffer seat");
			return -1;
		}
	}
	enum notice_tab tab = v->notice.tab;

	canvas_ui_refresh_reminders(&v->canvases, tab == NOTICE_REMINDERS);
	if (tab == NOTICE_TASKS)
		memset(v->workspace.unread, 0, sizeof(v->workspace.unread));
	int64_t count = v->canvases.reminders_total + task_unread(&v->workspace);

	/* The dock's 中/英 pill reads the desktop's 中/英 switch. */
	v->canvases.ime = ime->state == IME_READY ? (ime->chinese ? 1 : 0) : -1;
	v->canvases.ime_retry = ime->state == IME_UNAVAILABLE && ime->relaunch;
	if (v->canvases.mode == CANVAS_HIDDEN) {
		v->workspace.voice_present = voice_available(v);
		v->workspace.voice_status = voice_label(v);
		workspace_draw(&v->workspace, s, count, tab != NOTICE_CLOSED);
	} else {
		const struct desktop_readings readings = {
			v->workspace.ram, v->workspace.disk, v->workspace.network_ready, v->workspace.audio_ready,
		};
		/* The pinyin the input method composes in a text box of the Files window
		 * is drawn before its caret: the canvas reads it through the pointer it
		 * is given here. Its candidates go under the box once it is drawn, as
		 * they do under a box of Settings, and stay inside the Files window,
		 * above its status line. A composition the composer keeps under the
		 * canvas is not shown here, as nothing else of it is. */
		const struct aik_input_field *field = canvas_field(v);
		int x, y, width, height, inside = canvas_ui_files_bounds(&v->canvases, &x, &y, &width, &height);

		canvas_ui_set_preedit(&v->canvases, field ? aik_ime_preedit(field->buf) : NULL);
		canvas_ui_draw(&v->canvases, s, &readings, count, tab != NOTICE_CLOSED,
			       v->workspace.settings != SETTINGS_CLOSED);
		if (field)
			aik_ime_candidates(s, field, inside ? x + 20 : 20, inside ? x + width - 20 : FRAME_WIDTH - 20,
					   inside ? y + height - 50 : DESKTOP_DOCK_Y - 10);
	}
	if (tab != NOTICE_CLOSED)
		notice_draw(&v->notice, &v->workspace, &v->canvases, s);
	else if (v->workspace.settings != SETTINGS_CLOSED) {
		workspace_settings_draw(&v->workspace, s);
		if (v->workspace.settings == SETTINGS_EDGE)
			edge_panel_draw(v, WORKSPACE_EDGE_PREVIEW_X, WORKSPACE_EDGE_PREVIEW_Y, 1);
	}
	if (v->child.confirmation.id) {
		if (v->confirmation_drawn != v->child.confirmation.id)
			v->confirmation_focus = 0;
		workspace_confirm_draw(s, &v->child.confirmation, v->confirmation_focus);
	}
	edge_draw(v);
	update_pointer(v);
	if (v->seat) {
		v->seat->pointer_amber = canvas_ui_pointer_amber(&v->canvases);
		if (fb_seat_present(v->seat, s)) {
			perror("framebuffer draw");
			return -1;
		}
	} else if (surface_publish(s, v->output)) {
		fprintf(stderr, "Could not publish the graphical frame to %s\n", v->output);
		return -1;
	}
	v->confirmation_drawn = !v->seat || v->seat->active ? v->child.confirmation.id : 0;
	v->selection_dirty = 0;
	if (announcement)
		puts(announcement);
	return 0;
}

static void project_task(struct task_row *task, const aik_json *data)
{
	snprintf(task->id, sizeof(task->id), "%s", field(data, "task_id"));
	snprintf(task->title, sizeof(task->title), "%s", field(data, "title"));
	snprintf(task->state, sizeof(task->state), "%s", field(data, "state"));
}

static const struct workspace_session *find_session(const struct workspace *v, const char *sid)
{
	for (size_t i = 0; i < v->session_count; ++i)
		if (!strcmp(v->sessions[i].sid, sid))
			return &v->sessions[i];
	return NULL;
}

static void background_changes(struct workspace *v, const struct workspace_session *current)
{
	const struct workspace_session *previous;

	if (!strcmp(current->sid, v->sid))
		return; /* The dedicated task stream carries the open session. */
	previous = find_session(v, current->sid);
	if (!previous)
		return;
	for (size_t i = 0; i < current->task_count; ++i)
		for (size_t j = 0; j < previous->task_count; ++j) {
			const struct task_row *after = &current->tasks[i];
			const struct task_row *before = &previous->tasks[j];

			if (!strcmp(after->id, before->id) && strcmp(after->state, before->state))
				workspace_record(v, current->sid, current->title, after);
		}
}

static void update_overview(struct workspace *v, const aik_json *data)
{
	const aik_json *rows = aik_json_get(data, "sessions");
	struct workspace_session next[DSK_WORKSPACE_SESSIONS] = {0};
	size_t count = aik_json_count(rows);

	for (size_t i = 0; i < count; ++i) {
		const aik_json *item = aik_json_at(rows, i);
		const aik_json *tasks = aik_json_get(item, "tasks");
		struct workspace_session *entry = &next[i];
		const char *title = field(item, "title");

		snprintf(entry->sid, sizeof(entry->sid), "%s", field(item, "sid"));
		/* Without a title a session is stored under the placeholder, as zh
		 * bytes like a stored value: the pages say it in the language on
		 * show (workspace_session_title). */
		snprintf(entry->title, sizeof(entry->title), "%s", title[0] ? title : "未命名会话");
		snprintf(entry->status, sizeof(entry->status), "%s", field(item, "status"));
		entry->truncated = aik_json_bool(aik_json_get(item, "tasks_truncated"));
		entry->task_count = aik_json_count(tasks);
		for (size_t j = 0; j < entry->task_count; ++j)
			project_task(&entry->tasks[j], aik_json_at(tasks, j));
		background_changes(v, entry);
	}
	memcpy(v->sessions, next, sizeof(next));
	v->session_count = count;
	v->overview_truncated = aik_json_bool(aik_json_get(data, "truncated"));
	v->overview_ready = 1;
}

static void locate_requested_task(struct workspace *v)
{
	if (!v->wanted_task[0])
		return;
	if (workspace_focus_task(v, v->wanted_task)) {
		v->detail_open = 1;
		puts("Requested task opened.");
		v->feedback = WORK_FEEDBACK_NONE;
	} else {
		v->selection[0] = 0;
		v->feedback = WORK_TASK_MISSING;
		if (!strcmp(v->edge_target.sid, v->sid) && !strcmp(v->edge_target.task, v->wanted_task) &&
		    strcmp(v->edge_snapshot.task, v->wanted_task))
			return; /* A pinned task can arrive after the regular task list. */
	}
	v->wanted_task[0] = 0;
}

static void update_task(struct workspace *v, const aik_json *message, int recent)
{
	const char *id = field(message, "task_id");
	size_t i;

	if (strcmp(field(message, "sid"), v->sid) || !id[0] ||
	    strlen(id) >= sizeof(v->tasks[0].id))
		return;
	for (i = 0; i < v->task_count; ++i)
		if (!strcmp(v->tasks[i].id, id))
			break;
	if (i == v->task_count && v->task_count < TASK_WINDOW)
		++v->task_count;
	if (recent) {
		size_t shift = i < TASK_WINDOW ? i : TASK_WINDOW - 1;

		memmove(v->tasks + 1, v->tasks, shift * sizeof(v->tasks[0]));
		i = 0;
	}
	if (i >= TASK_WINDOW)
		return;
	struct task_row *row = &v->tasks[i];

	project_task(row, message);
	if (recent)
		workspace_record(v, v->sid, v->title, row);
}

static int database_matches(const char *path, const char *expected)
{
	struct stat info;
	char id[48];

	if (!path || !expected[0] || lstat(path, &info) || !S_ISREG(info.st_mode) ||
	    info.st_uid != getuid())
		return 0;
	snprintf(id, sizeof(id), "%jx:%jx", (uintmax_t)info.st_dev, (uintmax_t)info.st_ino);
	return !strcmp(id, expected);
}

static int update(void *context, enum dsk_view_update kind, const aik_json *data,
		  int earlier)
{
	struct stage *view = context;
	struct workspace *v = &view->workspace;

	switch (kind) {
	case DSK_VIEW_SESSION: {
		voice_cancel(view);
		const char *sid = field(data, "sid");
		const char *title = field(data, "title");

		if (strcmp(v->sid, sid)) {
			v->selection[0] = '\0';
			v->task_start = 0;
			v->history_open = 0;
			v->panel = WORKSPACE_MAIN;
			snprintf(v->sid, sizeof(v->sid), "%s", sid);
		}
		v->wanted_sid[0] = '\0';
		v->chat.source = 0;
		view->source[0] = 0;

		/* The placeholder of a session without a title: zh bytes, as in
		 * update_overview(). */
		snprintf(v->title, sizeof(v->title), "%s", title[0] ? title : "未命名会话");
		snprintf(v->status, sizeof(v->status), "%s", field(data, "status"));
		v->connected = 1;
		v->overview_ready = 0;
		v->edge_snapshot = (struct canvas_edge_target){0};
		v->message_count = v->task_count = 0;
		v->tasks_ready = v->history_ready = v->history_stale = 0;
		v->history_unavailable = v->more = v->excerpt = 0;
		v->chat.canvas_design = 0;
		workspace_sample(v);
		break;
	}
	case DSK_VIEW_SOURCE:
		snprintf(view->source, sizeof(view->source), "%s", field(data, "task_db_id"));
		v->chat.source = database_matches(view->database, view->source);
		if (v->chat.source)
			puts("Chat source ready.");
		break;
	case DSK_VIEW_OVERVIEW:
		update_overview(v, data);
		return redraw(view, "Workspace overview updated.");
	case DSK_VIEW_PINNED_TASK:
		if (!v->edge_target.sid[0] || strcmp(v->edge_target.sid, field(data, "task_sid")) ||
		    strcmp(v->edge_target.task, field(data, "task_id")))
			break;
		v->edge_snapshot = v->edge_target;
		if (!v->edge_target.task[0]) {
			const aik_json *items = aik_json_get(data, "items");

			v->edge_session_available = aik_json_bool(aik_json_get(data, "available"));
			v->edge_message_count = v->edge_session_available ? aik_json_count(items) : 0;
			if (v->edge_message_count > DSK_SESSION_PIN_MESSAGES)
				return -1;
			snprintf(v->edge_session_title, sizeof(v->edge_session_title), "%s", field(data, "title"));
			snprintf(v->edge_session_state, sizeof(v->edge_session_state), "%s", field(data, "state"));
			for (size_t i = 0; i < v->edge_message_count; ++i) {
				const aik_json *item = aik_json_at(items, i);
				const aik_json *part = aik_json_at(aik_json_get(item, "parts"), 0);

				snprintf(v->edge_messages[i].body, sizeof(v->edge_messages[i].body), "%s", field(part, "text"));
				v->edge_messages[i].assistant = !strcmp(field(item, "role"), "assistant");
			}
			return redraw(view, v->edge_session_available ? "AI pinned session updated." : "AI pinned session unavailable.");
		}
		v->edge_snapshot_task = (struct task_row){0};
		if (aik_json_bool(aik_json_get(data, "available"))) {
			project_task(&v->edge_snapshot_task, data);
			puts("AI pinned task updated.");
		} else {
			puts("AI pinned task unavailable.");
		}
		if (!strcmp(v->sid, v->edge_snapshot.sid)) {
			for (size_t i = 0; i < v->task_count; ++i) {
				if (strcmp(v->tasks[i].id, v->edge_snapshot.task))
					continue;
				if (v->edge_snapshot_task.id[0]) {
					v->tasks[i] = v->edge_snapshot_task;
				} else {
					--v->task_count;
					memmove(v->tasks + i, v->tasks + i + 1, (v->task_count - i) * sizeof(v->tasks[0]));
					if (!strcmp(v->selection, v->edge_snapshot.task))
						v->selection[0] = 0;
				}
				break;
			}
		}
		locate_requested_task(v);
		break;
	case DSK_VIEW_SWITCH_FAILED:
		v->wanted_sid[0] = v->wanted_task[0] = '\0';
		v->feedback = WORK_SWITCH_FAILED;
		break;
	case DSK_VIEW_TASKS:
		v->tasks_ready = 1;
		v->task_count = 0;
		for (size_t i = 0; i < aik_json_count(data); ++i)
			update_task(v, aik_json_at(data, i), 0);
		locate_requested_task(v);
		break;
	case DSK_VIEW_TASK_CHANGED:
		update_task(v, data, 1);
		break;
	case DSK_VIEW_HISTORY: {
		const aik_json *items = aik_json_get(data, "items");

		v->message_count = aik_json_count(items);
		if (v->message_count > PAGE_SIZE)
			return -1;
		v->earlier = earlier;
		v->history_ready = 1;
		v->history_stale = 0;
		v->more = field(data, "next")[0] != 0;
		v->excerpt = aik_json_bool(aik_json_get(data, "truncated"));
		for (size_t i = 0; i < v->message_count; ++i) {
			const aik_json *item = aik_json_at(items, i);
			const aik_json *part = aik_json_at(aik_json_get(item, "parts"), 0);

			snprintf(v->messages[i].body, sizeof(v->messages[i].body), "%s", field(part, "text"));
			v->messages[i].assistant = !strcmp(field(item, "role"), "assistant");
			v->messages[i].complete =
				aik_json_typeof(aik_json_get(item, "text_truncated")) == AIK_JSON_BOOL &&
				!aik_json_bool(aik_json_get(item, "text_truncated")) &&
				!aik_json_bool(aik_json_get(item, "reverted"));
		}
		break;
	}
	case DSK_VIEW_HISTORY_STALE:
		v->history_stale = 1;
		v->message_count = 0;
		v->more = v->excerpt = 0;
		break;
	case DSK_VIEW_HISTORY_UNAVAILABLE:
		v->history_unavailable = 1;
		break;
	case DSK_VIEW_STATE:
		snprintf(v->status, sizeof(v->status), "%s", field(data, "status"));
		break;
	case DSK_VIEW_DISCONNECTED:
		voice_cancel(view);
		model_cancel(view);
		if (!v->connected)
			return 0;
		v->connected = 0;
		v->overview_ready = 0;
		v->edge_snapshot = (struct canvas_edge_target){0};
		v->chat.source = 0;
		break;
	}
	return redraw(view, "Graphical frame ready.");
}

/* Bringing the pinyin engine back within one session, without a crash loop.
 * Once the engine went away the switch asks for it again (ime_retry()). No
 * launch begins within IME_LAUNCH_GAP_MS of the last one, and at most
 * IME_LAUNCH_LIMIT launches in a row may come to nothing; an engine that came
 * up starts the count at zero again. Past the limit the desktop stays without
 * pinyin until the user signs in again. A starting engine has
 * IME_START_TIMEOUT_MS to say that it is ready. */
enum {
	IME_LAUNCH_LIMIT = 3, IME_LAUNCH_GAP_MS = 2000, IME_START_TIMEOUT_MS = 60000,
};

/* What the composer says of the engine, in the strip over the text box. */
#define IME_NOTICE_LOST L_("拼音不可用。已切回直接输入，草稿保留。再按 Ctrl+空格可重新启动。")
#define IME_NOTICE_FAILED L_("拼音启动失败。已切回直接输入，草稿保留。可再按 Ctrl+空格重试。")

static void ime_lost(struct stage *v, int failed);

static const char *ime_giveup_notice(void)
{
	static char text[sizeof(((struct composer *)0)->notice)];

	/* Written anew at every call: the sentence follows a language switched
	 * at runtime, where one written at the first call would stay in the
	 * language the desktop started with. */
	snprintf(text, sizeof(text), L_("拼音连续 %d 次启动失败，本次登录内不再重试。请退出重新登录后再使用中文输入。"),
		 IME_LAUNCH_LIMIT);
	return text;
}

/* The composer says it in the strip over the text box (chat.notice). The shell
 * keeps which message is the engine's own, so that the next launch takes that
 * one back and leaves every other message of the composer alone. */
static void ime_notice(struct stage *v, const char *text)
{
	v->ime_notice = text;
	snprintf(v->workspace.chat.notice, sizeof(v->workspace.chat.notice), "%s", text);
}

/* Launch the pinyin engine: when the desktop starts, and again whenever it
 * went away and the switch asked for it. The observer slot of the engine was
 * taken once (start_ime()), and every launch uses it again, so that none
 * costs a descriptor slot. Returns 0 while the engine is starting. */
static int ime_launch(struct stage *v)
{
	v->ime_started_ms = dsk_wire_monotonic_ms();
	if (ime_process_start(&v->ime, v->ime_binary)) {
		ime_lost(v, 1);
		return -1;
	}
	workspace_ime()->state = IME_STARTING;
	/* What the engine had the composer say when it went away is no news now. */
	if (v->ime_notice && !strcmp(v->workspace.chat.notice, v->ime_notice))
		v->workspace.chat.notice[0] = 0;
	v->ime_notice = NULL;
	v->observer->control_fds[v->ime_source] = v->ime.fd;
	return 0;
}

/* The pinyin engine is gone: every box takes its keys as typed from now on,
 * and the text a box has on screen stays as it is. `failed` says that a launch
 * did not come up, rather than that a working engine went away: only that
 * counts towards IME_LAUNCH_LIMIT. */
static void ime_lost(struct stage *v, int failed)
{
	struct aik_ime *ime = workspace_ime();
	const char *notice = IME_NOTICE_LOST;

	v->observer->control_fds[v->ime_source] = -1;
	ime_process_close(&v->ime);
	ime->relaunch = 1;
	if (failed) {
		v->ime_failures++;
		ime->relaunch = v->ime_failures < IME_LAUNCH_LIMIT;
		notice = ime->relaunch ? IME_NOTICE_FAILED : ime_giveup_notice();
	}
	ime->state = IME_UNAVAILABLE;
	ime->chinese = ime->pick = 0;
	ime->owner = NULL;
	ime->strip_w = 0;
	ime->reply = (struct aik_ime_reply){0};
	ime_notice(v, notice);
	puts("Pinyin input unavailable.");
	if (failed && !ime->relaunch)
		printf("Pinyin input gave up after %d failed launches: sign out and in again.\n",
		       IME_LAUNCH_LIMIT);
}

/* The switch was turned to Chinese with the engine gone (ime_toggle()): the
 * engine is launched again, at once if the last launch is long enough ago,
 * and else once it is, when the sample timer or the next frame asks here
 * again (v->ime_retry). With no launches left the composer hears why, and
 * nothing is launched. */
static void ime_retry(struct stage *v)
{
	struct aik_ime *ime = workspace_ime();
	int64_t now;

	if (ime->state != IME_UNAVAILABLE) {
		ime->restart = 0; /* the engine is starting or back: nothing is left to ask for */
		return;
	}
	if (ime->restart) {
		ime->restart = 0;
		v->ime_retry = ime->relaunch;
		if (!ime->relaunch) {
			ime_notice(v, ime_giveup_notice());
			puts("Pinyin input stays off for this login: sign out and in again.");
			return;
		}
	}
	now = dsk_wire_monotonic_ms();
	if (!v->ime_retry || now < 0 || v->ime_started_ms < 0 ||
	    now - v->ime_started_ms < IME_LAUNCH_GAP_MS)
		return;
	v->ime_retry = 0;
	ime->chinese = 1; /* what the switch asked for, from the moment the engine is up */
	puts("Pinyin input restarting.");
	(void)ime_launch(v);
}

/* One key for the input method, typed into `field`: what it commits goes into
 * that box. Returns 1 when the box must not see the key, because the input
 * method took it or because it is gone (ime_lost() then put the desktop back
 * to direct input on the way). */
static int ime_key(struct stage *v, unsigned key, const struct aik_input_field *field)
{
	struct aik_ime *ime = workspace_ime();
	struct aik_ime_reply reply;

	if (ime_process_key(&v->ime, key, &reply)) {
		ime_lost(v, 0);
		return 1;
	}
	ime->reply = reply;
	ime->owner = field && ime_reply_is_composing(&reply) ? field->buf : NULL;
	if (reply.commit[0] && field)
		(void)aik_input_commit(field, reply.commit);
	return reply.consumed || reply.commit[0];
}

/* Drop the composition on show. Its letters are not typed anywhere: the user
 * turned to another box or another control before choosing a word. */
static void cancel_composition(struct stage *v)
{
	if (ime_reply_is_composing(&workspace_ime()->reply)) {
		workspace_ime()->pick = 0;
		ime_key(v, AIK_IME_RESET, NULL);
	}
}

/* The text box of the Files window that has the keys, as the input method sees
 * it, or NULL. The canvas tells where the box is and what it holds
 * (canvas_ui_focus_field()); the input method writes into it through the same
 * struct, and the canvas hears of that through canvas_ui_text_changed(). It
 * has the keys only while the notice drawer and Settings are closed: under
 * Settings they are Settings'. */
static const struct aik_input_field *canvas_field(struct stage *v)
{
	struct canvas_text_field box;

	if (text_view(v) || v->notice.tab != NOTICE_CLOSED || !canvas_ui_focus_field(&v->canvases, &box))
		return NULL;
	v->field = (struct aik_input_field){
		.x = box.x, .y = box.y, .width = box.width, .height = box.height,
		.buf = box.buf, .cap = box.cap,
		.length = box.length, .cursor = box.cursor, .anchor = box.anchor,
		.changed = canvas_ui_text_changed, .context = &v->canvases,
	};
	return &v->field;
}

/* The text box that holds the keyboard focus, as the input method sees it, or
 * NULL when none does: a box of the Files window when it has them, else what
 * the workspace answers. The composer also holds it while a canvas, Settings or
 * the notice drawer is shown over the AI workspace, and its composition with
 * it. */
static const struct aik_input_field *focus_field(struct stage *v)
{
	const struct aik_input_field *field = canvas_field(v);

	if (field)
		return field;
	v->field = (struct aik_input_field){0};
	return workspace_focus_field(&v->workspace, &v->field) ? &v->field : NULL;
}

/* The box the keys are typed into in the view on screen, or NULL. A canvas and
 * an X11 window take their own keys, except for a text box of the Files window
 * while it has them: the shell draws its candidates with
 * workspace_ime_candidates() after canvas_ui_draw(), as it does for Settings.
 * Under Settings the keys are Settings', so the composer, which keeps its
 * focus underneath, does not get them. */
static const struct aik_input_field *key_field(struct stage *v)
{
	const struct aik_input_field *field;

	if (v->notice.tab != NOTICE_CLOSED)
		return NULL;
	if (!text_view(v))
		return canvas_field(v);
	field = focus_field(v);
	if (field && v->workspace.settings != SETTINGS_CLOSED && field->buf == v->workspace.chat.draft)
		return NULL;
	return field;
}

static void voice_start(struct stage *v)
{
	if (!voice_available(v) || v->voice.phase != VOICE_IDLE)
		return;
	v->voice_error = !database_matches(v->database, v->source) ||
		voice_process_start(&v->voice, &v->voice_config) != 0;
	if (!v->voice_error) {
		v->voice_from_edge = v->canvases.mode != CANVAS_HIDDEN;
		v->voice_auto_send = v->workspace.voice_turn && !v->workspace.chat.length &&
			!v->workspace.chat.canvas_design && !ime_reply_is_composing(&workspace_ime()->reply);
		strcpy(v->voice_sid, v->workspace.sid);
		v->observer->control_fds[v->voice_source] = v->voice.ready_fd;
		puts("Voice capture started.");
	}
}

static enum dsk_control repaint(struct stage *v, enum dsk_control command);

static enum dsk_control voice_update(struct stage *v)
{
	if (v->voice.pid <= 0)
		return DSK_CONTROL_NONE;
	enum voice_result result = voice_process_update(&v->voice, &v->voice_config);

	v->observer->control_fds[v->voice_source] = v->voice.ready_fd;
	if (result == VOICE_DRAFT) {
		struct workspace *w = &v->workspace;

		int send = v->voice_auto_send && w->voice_turn && !w->chat.length &&
			!w->chat.canvas_design && !ime_reply_is_composing(&workspace_ime()->reply);

		cancel_composition(v);
		if (voice_available(v) && !strcmp(v->voice_sid, w->sid) && database_matches(v->database, v->source) &&
		    workspace_dictation(w, v->voice.text)) {
			if (v->canvases.mode != CANVAS_HIDDEN)
				edge_toggle_workspace(v);
			strcpy(w->chat.notice, L_("听写已加入草稿，可修改后发送。"));
			puts("Voice transcript added to draft.");
			if (send) {
				voice_process_cancel(&v->voice);
				enum dsk_control command = repaint(v, DSK_CONTROL_SEND);

				v->voice_round = w->chat.sending;
				if (v->voice_round)
					puts("Voice turn submitted.");
				return command;
			}
		} else {
			v->voice_error = 1;
		}
		voice_process_cancel(&v->voice);
	} else if (result == VOICE_PLAYED) {
		puts("Voice playback finished.");
	} else if (result == VOICE_FAILED) {
		v->voice_error = 1;
		puts("Voice dictation failed.");
	}
	return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

static void model_disconnect(struct stage *v)
{
	if (v->workspace.model.enabled)
		v->observer->control_fds[v->model_source] = -1;
	model_process_close(&v->model);
}

static void model_cancel(struct stage *v)
{
	struct model_settings *m = &v->workspace.model;

	if (m->phase == MODEL_APPLYING)
		return;
	model_disconnect(v);
	explicit_bzero(&m->form, sizeof(m->form));
	m->phase = MODEL_VIEW;
	m->error = 0;
}

static void model_start(struct stage *v, enum dsk_control action)
{
	struct model_settings *m = &v->workspace.model;
	const struct aik_setup_request status = { .version = AIK_SETUP_VERSION, .operation = AIK_SETUP_STATUS };
	int edit = action == DSK_CONTROL_MODEL_TEST;
	const struct aik_setup_request *request = edit ? &m->form : &status;
	int rc = model_process_start(&v->model, v->occ, request);

	if (edit)
		explicit_bzero(m->form.key, sizeof(m->form.key));
	m->error = 0;
	if (rc) {
		m->phase = edit ? MODEL_EDIT : MODEL_VIEW;
		if (edit)
			m->error = AIK_SETUP_UNSAFE;
		return;
	}
	m->phase = edit ? MODEL_TESTING : MODEL_LOADING;
	v->observer->control_fds[v->model_source] = v->model.fd;
}

static enum dsk_control model_update(struct stage *v)
{
	struct model_settings *m = &v->workspace.model;
	struct aik_setup_reply reply = {0};
	const char *notice = "Model setup unavailable.";
	int valid = !model_process_receive(&v->model, &reply);

	switch (m->phase) {
	case MODEL_LOADING:
		m->current = (struct aik_setup_reply){0};
		if (valid && reply.result == AIK_SETUP_VIEW) {
			m->current = reply;
			notice = "Model settings loaded.";
		}
		m->phase = MODEL_VIEW;
		break;
	case MODEL_TESTING:
		if (valid && reply.result == AIK_SETUP_TESTED) {
			m->phase = MODEL_TESTED;
			return redraw(v, "Model connection tested.") ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
		}
		m->phase = MODEL_EDIT;
		m->error = valid && reply.result >= AIK_SETUP_INVALID ? reply.result : AIK_SETUP_PROBE_FAILED;
		notice = "Model setup test failed.";
		break;
	case MODEL_APPLYING:
		if (valid && reply.result == AIK_SETUP_APPLIED) {
			m->current = reply;
			m->saved = 1;
			m->phase = MODEL_VIEW;
			explicit_bzero(&m->form, sizeof(m->form));
			notice = "Model settings applied.";
		} else {
			m->phase = MODEL_EDIT;
			m->error = valid && reply.result >= AIK_SETUP_INVALID ? reply.result : AIK_SETUP_WRITE_FAILED;
			notice = "Model settings were not applied.";
		}
		break;
	case MODEL_TESTED:
		m->phase = MODEL_EDIT;
		m->error = AIK_SETUP_STALE;
		break;
	default:
		break;
	}
	model_disconnect(v);
	return redraw(v, notice) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

static int canvas_allows_panel(enum canvas_mode mode)
{
	switch (mode) {
	case CANVAS_DRAFT_TARGET:
	case CANVAS_DRAFT_REVIEW:
	case CANVAS_APPEARANCE:
	case CANVAS_PREVIEW:
	case CANVAS_RENAME:
	case CANVAS_TIMER_PANEL:
		return 0;
	default:
		return 1;
	}
}

static void notice_toggle(struct stage *v)
{
	if (v->notice.tab != NOTICE_CLOSED) {
		v->notice = (struct notice_drawer){0};
		puts("Notification drawer closed.");
		return;
	}
	if (v->workspace.settings != SETTINGS_CLOSED || !canvas_allows_panel(v->canvases.mode))
		return;
	int reminders = v->canvases.reminders_total &&
		(v->canvases.mode != CANVAS_HIDDEN || !task_unread(&v->workspace));

	v->canvases.reminders_offset = 0;
	v->notice = (struct notice_drawer){ .tab = reminders ? NOTICE_REMINDERS : NOTICE_TASKS };
	puts("Notification drawer opened.");
}

static enum dsk_control notice_key(struct stage *v, int key)
{
	struct notice_drawer *n = &v->notice;
	struct canvas_ui *ui = &v->canvases;

	if (key >= 'A' && key <= 'Z')
		key += 'a' - 'A';
	if (key == 27 || key == 'n') {
		notice_toggle(v);
	} else if (key == 't' || ((key == 'm' || key == '\t') && ui->store)) {
		n->tab = key == 'm' || (key == '\t' && n->tab == NOTICE_TASKS) ?
			NOTICE_REMINDERS : NOTICE_TASKS;
		n->feedback = NULL;
	} else if (key >= '1' && key < '1' + CANVAS_PAGE) {
		size_t index = (size_t)(key - '1');

		if (n->tab == NOTICE_TASKS && index < v->workspace.activity_count) {
			if (!v->workspace.connected) {
				n->feedback = L_("会话连接暂不可用");
				return DSK_CONTROL_NONE;
			}
			notice_toggle(v);
			canvas_ui_hide(ui);
			return workspace_open_activity(&v->workspace, index);
		}
		if (n->tab == NOTICE_REMINDERS && index < ui->reminders_count) {
			enum canvas_result result = canvas_ui_visit_reminder(ui, index);

			if (result == CANVAS_OK)
				notice_toggle(v);
			else
				n->feedback = result == CANVAS_STALE || result == CANVAS_MISSING ?
					L_("提醒已更新，请查看最新列表") : L_("暂时打不开来源画布");
		}
	} else if (n->tab == NOTICE_REMINDERS && key == 'p' && ui->reminders_offset) {
		ui->reminders_offset -= CANVAS_PAGE;
		ui->reminders_count = 0;
		n->feedback = NULL;
	} else if (n->tab == NOTICE_REMINDERS && key == ']' &&
		   ui->reminders_offset + (int64_t)ui->reminders_count < ui->reminders_total) {
		ui->reminders_offset += CANVAS_PAGE;
		ui->reminders_count = 0;
		n->feedback = NULL;
	}
	return DSK_CONTROL_NONE;
}

static void cancel_x11_grab(struct stage *v)
{
	if (v->x11_grab.buttons) {
		x11_process_release(&v->x11[v->x11_grab.slot]);
		v->x11_grab.buttons = 0;
		pointer_state(v)->drag_cancelled = 1;
	}
}

static void close_x11(struct stage *v, size_t slot, const char *feedback)
{
	if (v->x11_grab.slot == slot)
		cancel_x11_grab(v);
	v->observer->control_fds[v->x11_source + slot] = -1;
	x11_process_close(&v->x11[slot]);
	canvas_ui_x11_closed(&v->canvases, slot, feedback);
}

static enum dsk_control repaint(struct stage *v, enum dsk_control command)
{
	struct composer *chat = &v->workspace.chat;

	/* The switch asked for the engine that went away (ime_toggle()): launch it
	 * again before the frame shows what became of that. */
	if (workspace_ime()->restart || v->ime_retry)
		ime_retry(v);
	if (v->x11_grab.buttons &&
	    (!canvas_ui_x11_visible(&v->canvases, v->x11_grab.slot) ||
	     v->canvases.x11_active != v->x11_grab.slot))
		cancel_x11_grab(v);
	if (command == DSK_CONTROL_QUIT)
		return command;
	if ((command == DSK_CONTROL_SETTINGS || command == DSK_CONTROL_STATUS) &&
	    v->notice.tab == NOTICE_CLOSED && canvas_allows_panel(v->canvases.mode))
		command = workspace_settings_toggle(&v->workspace, command == DSK_CONTROL_STATUS);
	if (v->workspace.settings != SETTINGS_MODEL && v->workspace.model.phase != MODEL_VIEW)
		model_cancel(v);
	switch (command) {
	case DSK_CONTROL_X11_OPEN: {
		size_t slot = v->canvases.x11_requested;
		const struct app_item *item = &v->canvases.x11[slot].item;

		if (x11_process_start(&v->x11[slot], v->x11_worker, v->x11_server, item->id[0] ? item : NULL))
			strcpy(v->canvases.app_notice, L_("无法启动 X11 兼容组件。"));
		else {
			canvas_ui_x11_opened(&v->canvases, slot);
			v->observer->control_fds[v->x11_source + slot] = v->x11[slot].fd;
		}
		command = DSK_CONTROL_NONE;
		break;
	}
	case DSK_CONTROL_X11_CLOSE:
		close_x11(v, v->canvases.x11_active, "");
		puts("X11 application closed.");
		command = DSK_CONTROL_NONE;
		break;
	case DSK_CONTROL_CANVAS_REVIEW: {
		const char *reply = workspace_canvas_reply(&v->workspace);

		if (reply && canvas_ui_offer(&v->canvases, reply)) {
			strcpy(chat->notice, L_("草稿格式或卡片不符合预览要求。请让 AI 生成更短的布局。"));
			puts("Canvas draft rejected.");
		}
		command = DSK_CONTROL_NONE;
		break;
	}
	case DSK_CONTROL_NOTICES:
		notice_toggle(v);
		if (v->notice.tab != NOTICE_CLOSED)
			cancel_x11_grab(v);
		command = DSK_CONTROL_NONE;
		break;
	case DSK_CONTROL_DESKTOP_SWITCHER:
		model_cancel(v);
		canvas_ui_switcher(&v->canvases);
		command = DSK_CONTROL_NONE;
		break;
	case DSK_CONTROL_MODEL_STATUS:
	case DSK_CONTROL_MODEL_TEST:
		model_start(v, command);
		command = DSK_CONTROL_NONE;
		break;
	case DSK_CONTROL_MODEL_APPLY:
		if (model_process_apply(&v->model)) {
			model_disconnect(v);
			v->workspace.model.phase = MODEL_EDIT;
			v->workspace.model.error = AIK_SETUP_STALE;
		} else {
			v->workspace.model.phase = MODEL_APPLYING;
		}
		command = DSK_CONTROL_NONE;
		break;
	case DSK_CONTROL_MODEL_CANCEL:
		model_cancel(v);
		command = DSK_CONTROL_NONE;
		break;
	default:
		break;
	}
	if (v->voice.phase != VOICE_IDLE &&
	    (command == DSK_CONTROL_SWITCH || command == DSK_CONTROL_SEND || !edge_available(v) ||
	     v->voice_from_edge != (v->canvases.mode != CANVAS_HIDDEN) ||
	     (v->voice_from_edge && v->edge != EDGE_PANEL)))
		voice_cancel(v);
	/* A composition belongs to the box it was started in and goes on only while
	 * that box keeps the focus and the switch still says Chinese. Whatever
	 * moved the focus on, a click, Tab, Esc, a window that closed, is settled
	 * by now: the composition is dropped here, before the frame shows, and its
	 * letters are dropped with it rather than typed raw into any box. */
	const struct aik_input_field *field = focus_field(v);
	struct aik_ime *ime = workspace_ime();

	if (ime->owner && (!ime->chinese || !field || field->buf != ime->owner))
		cancel_composition(v);
	if (ime->pick) {
		int key = ime->pick;

		ime->pick = 0;
		ime_key(v, (unsigned)key, field);
	}
	if (command == DSK_CONTROL_SEND) {
		static const char canvas_prompt[] =
			"\n\nAIKernel canvas design: return only one fenced block with language aik-canvas, "
			"total <=512 UTF-8 bytes. Example:\n"
			"```aik-canvas\n"
			"{\"columns\":12,\"items\":[{\"id\":\"clock\",\"type\":\"card\","
			"\"rect\":[0,0,6,3],\"label\":\"时间\",\"value\":{\"bind\":\"clock\"}}]}\n```\n"
			"Use at most 12 columns and 8 rows, non-overlapping integer rects [x,y,w,h], "
			"unique lowercase IDs, card or text, labels and values {bind:clock|ram|disk} or "
			"{literal:short text}. For a file manager shortcut use type app, "
			"value {\"app\":\"files\"}, height at least 2. "
			"Existing .desktop shortcuts in the reference can move. Keep their tile ID and app value. "
			"For one reminder card use type timer, value {\"bind\":\"timer\"}, at least 3x3. The user sets the time later. "
			"To only add one timer card use {\"operation\":\"timer.add\"} as the entire fenced JSON. "
			"Optional style: normal or accent. Optional top-level wallpaper: fjord, basalt or plain. "
			"Prefer a version-bound changes object for edits to an existing canvas: "
			"{\"canvas\":<target id>,\"base\":<target revision>,\"changes\":{\"wallpaper\":\"basalt\"}}. "
			"Include only changed fields. Allowed changes: wallpaper, columns, items (full array), "
			"dock (bottom|top|hidden), notice (right|left|hidden), theme (graphite|light), "
			"pointer (classic|amber), windows (complete list of {app,anchor,size}). "
			"Window app is files or an existing pinned .desktop ID, anchor center|left|right, "
			"size normal|compact|wide (files only normal). This sets geometry, it does not open apps. "
			"Use the supplied canvas id and base revision. Match the user's language.";
		char design_request[AIK_CHAT_PROMPT_BYTES + 1];
		const char *prompt = chat->draft;

		if (chat->canvas_design) {
			if (chat->length + sizeof(canvas_prompt) > sizeof(design_request)) {
				strcpy(chat->notice, L_("设计说明过长，请删减后发送。"));
				return redraw(v, "Graphical frame ready.") ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
			}
			static const char reference[] = "\nCurrent layout of the most recently opened canvas:\n";
			char base[1537], target[128];
			struct canvas_summary canvas;
			int64_t id;

			memcpy(design_request, chat->draft, chat->length);
			memcpy(design_request + chat->length, canvas_prompt, sizeof(canvas_prompt));
			size_t used = chat->length + sizeof(canvas_prompt) - 1;

			if (canvas_current(v->canvases.store, &id) == CANVAS_OK &&
			    canvas_find(v->canvases.store, id, &canvas) == CANVAS_OK) {
				int length = snprintf(target, sizeof(target),
						      "\nTarget canvas id=%" PRId64 ", base revision=%" PRId64 ".",
						      canvas.id, canvas.revision);

				if (length > 0 && (size_t)length < sizeof(target) &&
				    (size_t)length < sizeof(design_request) - used) {
					memcpy(design_request + used, target, (size_t)length + 1);
					used += (size_t)length;
				}
				if (canvas_copy_body(v->canvases.store, id, canvas.revision, base, sizeof(base)) == CANVAS_OK &&
				    strlen(base) + sizeof(reference) <= sizeof(design_request) - used) {
					memcpy(design_request + used, reference, sizeof(reference) - 1);
					strcpy(design_request + used + sizeof(reference) - 1, base);
				}
			}
			prompt = design_request;
		}
		if (!database_matches(v->database, v->source)) {
			chat->source = 0;
			strcpy(chat->notice, L_("会话库已变化，请重新打开工作台。"));
		} else if (chat_process_start(&v->child, v->occ, v->database, v->workspace.sid,
					      v->source, prompt, v->canvases.store && !chat->canvas_design)) {
			strcpy(chat->notice, L_("无法启动对话进程。草稿已保留。"));
		} else {
			v->observer->control_fds[v->chat_source] = v->child.fd;
			chat->sending = 1;
			chat->canvas_design = 0;
			chat->editing = 0;
			chat->notice[0] = chat->live[0] = 0;
			puts("Chat turn submitted.");
		}
		command = DSK_CONTROL_NONE;
	} else if (command == DSK_CONTROL_STOP) {
		chat_process_stop(&v->child);
		strcpy(chat->notice, L_("正在停止回复…"));
		puts("Chat stop requested.");
		command = DSK_CONTROL_NONE;
	}
	return redraw(v, "Graphical frame ready.") ? DSK_CONTROL_ERROR : command;
}

static enum dsk_control chat_update(struct stage *v)
{
	struct composer *chat = &v->workspace.chat;
	enum chat_result result = chat_process_update(&v->child);
	const char *message;

	v->observer->control_fds[v->chat_source] = v->child.fd;
	if (result == CHAT_ACTIVE) {
		int changed = strcmp(chat->live, v->child.live);
		int tool_changed = memcmp(&v->visible_tool, &v->child.tool, sizeof(v->visible_tool));
		unsigned pending = v->child.confirmation.id;

		if (changed || tool_changed || pending != v->confirmation_drawn) {
			int first = !chat->live[0] && v->child.live[0];

			strcpy(chat->live, v->child.live);
			v->visible_tool = v->child.tool;
			v->workspace.tool = &v->visible_tool;
			if (redraw(v, pending && pending != v->confirmation_drawn ? "Chat confirmation ready." :
				   first ? "Chat reply streaming." : NULL))
				return DSK_CONTROL_ERROR;
		}
		return DSK_CONTROL_NONE;
	}
	chat->sending = 0;
	chat->live[0] = 0;
	if (result == CHAT_COMPLETE && v->voice_round && v->workspace.voice_speak &&
	    v->seat && v->seat->active && v->canvases.mode == CANVAS_HIDDEN &&
	    v->workspace.settings == SETTINGS_CLOSED && !voice_process_speak(&v->voice, v->speaker, v->child.live)) {
		v->observer->control_fds[v->voice_source] = v->voice.ready_fd;
		puts("Voice playback started.");
	}
	v->voice_round = 0;
	switch (result) {
	case CHAT_COMPLETE:
		message = L_("回复已保存到当前会话。");
		break;
	case CHAT_STOPPED:
		message = L_("已停止本轮。已提交的输入保留在历史中。");
		break;
	case CHAT_NO_MODEL:
		message = L_("需要先在文字控制台配置模型。草稿已保留。");
		break;
	case CHAT_SESSION_BUSY:
		message = L_("会话有进行中或待处理的轮次。草稿已保留。");
		break;
	case CHAT_SOURCE_CHANGED:
		chat->source = 0;
		message = L_("会话库不可用。草稿已保留。");
		break;
	default:
		message = L_("本轮未完成，已请求刷新历史。");
		break;
	}
	int refresh = result == CHAT_COMPLETE || result == CHAT_STOPPED || result == CHAT_FAILED;

	if (refresh) {
		chat->draft[0] = 0;
		chat->length = 0;
	}
	snprintf(chat->notice, sizeof(chat->notice), "%s", message);
	if (redraw(v, result == CHAT_COMPLETE ? "Chat turn saved." : "Chat turn ended."))
		return DSK_CONTROL_ERROR;
	return refresh ? DSK_CONTROL_REFRESH : DSK_CONTROL_NONE;
}

static void close_bridge(struct stage *v)
{
	if (v->bridge_pid <= 0)
		return;
	for (int i = 0; i < 10; ++i) {
		pid_t result = waitpid(v->bridge_pid, NULL, WNOHANG);

		if (result == v->bridge_pid || (result < 0 && errno == ECHILD)) {
			v->bridge_pid = -1;
			return;
		}
		nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
	}
	kill(v->bridge_pid, SIGKILL);
	while (waitpid(v->bridge_pid, NULL, 0) < 0 && errno == EINTR)
		;
	v->bridge_pid = -1;
}

static int connect_bridge(void *context)
{
	struct stage *v = context;
	char *const argv[] = { (char *)v->bridge_binary, (char *)v->database, NULL };
	int endpoints[2];

	close_bridge(v);
	if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, endpoints)) {
		perror("Could not open a private observation socket");
		return -1;
	}
	if (endpoints[0] < 3 || endpoints[1] < 3 ||
	    desktop_spawn_socket(endpoints[1], endpoints[0], &v->bridge_pid, argv)) {
		close(endpoints[0]);
		close(endpoints[1]);
		fputs("Could not launch the private observation bridge.\n", stderr);
		return -1;
	}
	close(endpoints[1]);
	return endpoints[0];
}

static void pinned_task(void *context, const char **sid, const char **id)
{
	const struct stage *v = context;

	*sid = v->workspace.edge_target.sid;
	*id = v->workspace.edge_target.task;
}

static const char *next_session(void *context)
{
	const struct stage *v = context;

	return v->workspace.wanted_sid;
}

static enum dsk_control keyboard(void *context, int command)
{
	struct stage *v = context;

	if (v->notice.tab != NOTICE_CLOSED)
		return repaint(v, notice_key(v, command));
	if (v->workspace.settings != SETTINGS_CLOSED)
		return repaint(v, workspace_settings_input(&v->workspace, command));
	if (!strchr("BCDGSNPRJKQVZbcdgsnprjkqvz12345678", command))
		return DSK_CONTROL_NONE;
	return repaint(v, workspace_key(&v->workspace, command));
}

static enum dsk_control canvas_control_result(enum canvas_control action)
{
	switch (action) {
	case CANVAS_OPEN_NOTICES: return DSK_CONTROL_NOTICES;
	case CANVAS_OPEN_SETTINGS: return DSK_CONTROL_SETTINGS;
	case CANVAS_OPEN_STATUS: return DSK_CONTROL_STATUS;
	case CANVAS_OPEN_X11: return DSK_CONTROL_X11_OPEN;
	case CANVAS_CLOSE_X11: return DSK_CONTROL_X11_CLOSE;
	case CANVAS_EXIT: return DSK_CONTROL_QUIT;
	default: return DSK_CONTROL_NONE;
	}
}

static void answer_confirmation(struct stage *v, int allow)
{
	unsigned id = v->child.confirmation.id;

	if (!id || id != v->confirmation_drawn)
		return;
	if (chat_process_answer(&v->child, id, allow)) {
		chat_process_stop(&v->child);
		strcpy(v->workspace.chat.notice, L_("确认已失效，本轮已停止。"));
	} else {
		puts(allow ? "Chat confirmation approved once." : "Chat confirmation declined.");
	}
	v->confirmation_focus = 0;
	v->confirmation_press = 0;
}

/* The desktop has one 中/英 switch, workspace_ime_toggle(): the workspace
 * button, the Ctrl+Space key, the dock's pill and the button of the Settings
 * keyboard page all run it, so they cannot disagree. A composition on show is
 * dropped with the turn. With the engine gone the switch asks for it instead
 * (struct aik_ime.restart), which repaint() answers. */
static void ime_toggle(struct stage *v)
{
	cancel_composition(v);
	workspace_ime_toggle(&v->workspace);
}

static enum dsk_control input_key(struct stage *v, unsigned char key, int *stop)
{
	/* Ctrl+Space turns the 中/英 switch wherever the keys would go next: no
	 * view, no dialog and no text box of the desktop takes this byte. */
	if (!key) {
		ime_toggle(v);
		return DSK_CONTROL_NONE;
	}
	if (key == 27 && v->voice.phase != VOICE_IDLE) {
		voice_cancel(v);
		*stop = 1;
		return DSK_CONTROL_NONE;
	}
	if (v->child.confirmation.id) {
		if (key == '\t')
			v->confirmation_focus = v->confirmation_focus == 1 ? 2 : 1;
		else if (key == 27)
			answer_confirmation(v, 0);
		else if ((key == '\r' || key == '\n') && v->confirmation_focus) {
			answer_confirmation(v, v->confirmation_focus == 2);
			*stop = 1;
		}
		return DSK_CONTROL_NONE;
	}
	if (v->notice.tab != NOTICE_CLOSED)
		return notice_key(v, key);
	/* Chinese: the keys of the text box that has them go to the input method
	 * first (ime_key()); what it does not take go on as they were typed. The
	 * keys the boxes clear themselves with, and the bytes of a UTF-8 sequence,
	 * drop a composition instead and go on. */
	const struct aik_input_field *field = key_field(v);

	if (aik_ime_active(field)) {
		int consumed = 0;

		if (key == 21 || key >= 128)
			cancel_composition(v);
		else
			consumed = ime_key(v, key, field);
		if (workspace_ime()->state == IME_UNAVAILABLE || consumed) {
			*stop = workspace_ime()->state == IME_UNAVAILABLE;
			return DSK_CONTROL_NONE;
		}
	}
	if (v->workspace.settings != SETTINGS_CLOSED)
		return workspace_settings_input(&v->workspace, key);
	if (v->canvases.mode == CANVAS_X11) {
		struct x11_process *window = &v->x11[v->canvases.x11_active];

		if (window->pixels) {
			if (key == 9 || key == 13 || key == 10 || (key >= ' ' && key <= '~'))
				x11_process_input(window, AIK_X11_KEY, key == 10 ? 13 : key, 0);
			else if (window->extended_input && (key == 8 || key == 127))
				x11_process_input(window, AIK_X11_KEY, AIK_X11_BACKSPACE, 0);
		}
		return key == 27 ? DSK_CONTROL_X11_CLOSE : DSK_CONTROL_NONE;
	}
	if (v->canvases.mode != CANVAS_HIDDEN) {
		int review_visible = v->canvases.mode == CANVAS_DRAFT_REVIEW && !v->canvases.show_base;
		int time_visible = v->canvases.mode == CANVAS_TIMER_PANEL && v->canvases.timer_proposed;
		enum dsk_control action;

		action = canvas_control_result(canvas_ui_key(&v->canvases, key));

		/* Draw confirmation before accepting another key from the same input. */
		*stop = (!review_visible && v->canvases.mode == CANVAS_DRAFT_REVIEW && !v->canvases.show_base) ||
			(!time_visible && v->canvases.mode == CANVAS_TIMER_PANEL && v->canvases.timer_proposed);
		return action;
	}
	return workspace_input(&v->workspace, key);
}

static unsigned x11_edit_sequence(const unsigned char *key, size_t length)
{
	if (length == 3 && (key[1] == '[' || key[1] == 'O')) {
		switch (key[2]) {
		case 'A': return AIK_X11_ARROW_UP;
		case 'B': return AIK_X11_ARROW_DOWN;
		case 'C': return AIK_X11_ARROW_RIGHT;
		case 'D': return AIK_X11_ARROW_LEFT;
		case 'H': return AIK_X11_HOME;
		case 'F': return AIK_X11_END;
		}
	}
	if (length == 4 && key[1] == '[' && key[3] == '~') {
		switch (key[2]) {
		case '1': case '7': return AIK_X11_HOME;
		case '2': return AIK_X11_INSERT;
		case '3': return AIK_X11_DELETE;
		case '4': case '8': return AIK_X11_END;
		case '5': return AIK_X11_PAGE_UP;
		case '6': return AIK_X11_PAGE_DOWN;
		}
	}
	return 0;
}

static unsigned edge_function_key(const unsigned char *key, size_t len)
{
	if (len == 3 && key[1] == 'O' && key[2] >= 'P' && key[2] <= 'S')
		return key[2] - 'P' + 1;
	if (len == 4 && key[1] == '[' && key[2] == '[' && key[3] >= 'A' && key[3] <= 'D')
		return key[3] - 'A' + 1;
	if (len == 5 && key[1] == '[' && key[4] == '~') {
		if (key[2] == '1' && key[3] >= '1' && key[3] <= '4')
			return key[3] - '0';
		if (key[2] == '2' && key[3] == '3')
			return 11;
	}
	return 0;
}

/* While a text box of the canvas composes (canvas_field() says it has the keys
 * and the composition on show is its own), the edit keys wait until the
 * candidates are gone, as they always did in the composer, and Enter in every
 * form the console reports it commits the highlighted candidate. Returns 1
 * when the sequence was settled here, 0 when the canvas may have it. */
static int canvas_box_composing_sequence(struct stage *v, const unsigned char *key, size_t len)
{
	const struct aik_input_field *field = canvas_field(v);
	enum workspace_edit_key edit;

	if (!field || !aik_ime_composing(field->buf))
		return 0;
	edit = aik_input_parse_sequence(key, len);
	if (edit == WORK_KEY_NONE)
		return 0;
	if (edit == WORK_KEY_ENTER || edit == WORK_KEY_SHIFT_ENTER || edit == WORK_KEY_CTRL_ENTER)
		workspace_ime()->pick = '\r'; /* the shell hands this key to the input method */
	return 1;
}

static enum dsk_control desktop_sequence(struct stage *v)
{
	const unsigned char *key = v->sequence;
	size_t len = v->key_length;

	if (v->child.confirmation.id)
		return DSK_CONTROL_NONE;
	if (edge_available(v) &&
	    (edge_function_key(key, len) == v->workspace.edge_key ||
	     (len == 8 && (!memcmp(key, "\x1b[97;10u", 8) || !memcmp(key, "\x1b[65;10u", 8))))) {
		edge_toggle_workspace(v);
		return DSK_CONTROL_NONE;
	}
	if (((len == 5 && !memcmp(key, "\x1b[15~", 5)) ||
	     (len == 4 && !memcmp(key, "\x1b[[E", 4))) && edge_available(v) &&
	    v->canvases.mode != CANVAS_HIDDEN) {
		v->edge = v->edge == EDGE_PANEL ? EDGE_PEEK : EDGE_PANEL;
		v->edge_scroll = 0;
		puts(v->edge == EDGE_PANEL ? "AI edge panel opened." : "AI edge panel closed.");
		return DSK_CONTROL_NONE;
	}
	if (len == 5 && !memcmp(key, "\x1b[20~", 5)) {
		notice_toggle(v);
		return DSK_CONTROL_NONE;
	}
	if (len == 5 && !memcmp(key, "\x1b[21~", 5))
		return DSK_CONTROL_SETTINGS;
	/* A text field of the view on screen owns the edit sequences: the composer
	 * while the AI workspace is shown, a field of Settings while it is open.
	 * They then never reach the canvas arrows. An X11 window, a canvas and the
	 * notice drawer keep their keys even when the composer is still in its
	 * editing state underneath. */
	if (v->notice.tab == NOTICE_CLOSED && text_view(v)) {
		enum dsk_control action;

		if (workspace_sequence(&v->workspace, key, len, &action))
			return action;
	}
	if (v->notice.tab != NOTICE_CLOSED || v->workspace.settings != SETTINGS_CLOSED)
		return DSK_CONTROL_NONE;
	/* A text box of the Files window that is composing keeps its edit keys
	 * waiting until the candidates are gone, as the composer does; Enter, in
	 * every form the console reports it, commits the highlighted candidate.
	 * Otherwise the window takes the cursor keys with their modifiers, Home,
	 * End, Delete, F2 and Ctrl+Enter itself. */
	if (!text_view(v) && canvas_box_composing_sequence(v, key, len))
		return DSK_CONTROL_NONE;
	if (v->canvases.mode != CANVAS_HIDDEN && canvas_ui_sequence(&v->canvases, key, len))
		return DSK_CONTROL_NONE;
	if (len == 5 && !memcmp(key, "\x1b[24~", 5) && v->canvases.mode == CANVAS_X11)
		return canvas_control_result(canvas_ui_key(&v->canvases, 'm'));
	if (len == 5 && !memcmp(key, "\x1b[17~", 5)) {
		canvas_ui_x11_toggle(&v->canvases);
		return DSK_CONTROL_NONE;
	}
	if (v->canvases.mode == CANVAS_X11) {
		unsigned edit = x11_edit_sequence(key, len);
		struct x11_process *window = &v->x11[v->canvases.x11_active];

		if (edit && window->extended_input) {
			x11_process_input(window, AIK_X11_KEY, edit, 0);
			return DSK_CONTROL_NONE;
		}
	}
	if (len == 3 && (key[1] == '[' || key[1] == 'O')) {
		switch (key[2]) {
		case 'A': canvas_ui_arrow(&v->canvases, CANVAS_UP); break;
		case 'B': canvas_ui_arrow(&v->canvases, CANVAS_DOWN); break;
		case 'D': canvas_ui_arrow(&v->canvases, CANVAS_LEFT); break;
		case 'C': canvas_ui_arrow(&v->canvases, CANVAS_RIGHT); break;
		}
		return DSK_CONTROL_NONE;
	}
	if ((len == 5 && !memcmp(key, "\x1b[18~", 5)) ||
	    (len == 6 && !memcmp(key, "\x1b[1;5D", 6)))
		canvas_ui_step(&v->canvases, -1);
	else if ((len == 5 && !memcmp(key, "\x1b[19~", 5)) ||
		 (len == 6 && !memcmp(key, "\x1b[1;5C", 6)))
		canvas_ui_step(&v->canvases, 1);
	return DSK_CONTROL_NONE;
}

/* Typed keys end a drag in the making: the hints of the canvas go away, and a
 * button still held no longer counts as dragged when it comes up. */
static void end_drag(struct stage *v)
{
	if (pointer_state(v)->pressed)
		pointer_state(v)->drag_cancelled = 1;
	canvas_ui_drag_clear(&v->canvases);
}

/* Whether the escape sequence still waiting for the rest of it may turn out to
 * be a terminal mouse report of the preview: it is ESC, ESC [ or begins with
 * ESC [ <. */
static int report_pending(const struct stage *v)
{
	size_t shown = v->key_length < 3 ? v->key_length : 3;

	return shown > 0 && !memcmp(v->sequence, "\x1b[<", shown);
}

static enum dsk_control byte_input(void *context, const unsigned char *bytes, size_t size)
{
	struct stage *v = context;
	enum dsk_control action = DSK_CONTROL_NONE;
	int stop = 0, processed = 0, pointer = 0;
	/* What this read held besides mouse reports: plain keys, other escape
	 * sequences, or its own unfinished one (opening: how much of that one the
	 * last read had already brought, for when nothing came in front of it). */
	int plain = 0, sequence = 0;
	size_t opening = v->key_length;

	if (v->seat && !v->seat->active)
		return DSK_CONTROL_NONE;
	/* Typed keys end a drag in the making. The seat hears its pointer devices
	 * through their own descriptors, so every byte of its keyboard is typing.
	 * The preview's terminal mouse reports come in among the keys, and a read
	 * may cut one in two, so there what was typing is sorted out below. */
	if (v->seat)
		end_drag(v);
	for (size_t i = 0; i < size && action == DSK_CONTROL_NONE && !stop; ++i) {
		unsigned char key = bytes[i];

		if (v->key_length >= 2) {
			if (v->key_length < sizeof(v->sequence))
				v->sequence[v->key_length++] = key;
			/* Linux VT function keys F1–F5 use ESC [[ followed by A–E. */
			if (v->key_length == 3 && v->sequence[1] == '[' && key == '[')
				continue;
			if (key >= 0x40 && key <= 0x7e) {
				if (!v->seat && report_pending(v)) {
					/* Keys read in front of a report are painted first: the
					 * report's answer then comes after them. */
					if (processed) {
						action = repaint(v, action);
						processed = 0;
						if (action != DSK_CONTROL_NONE) {
							v->key_length = 0;
							break;
						}
					}
					if (preview_pointer(v, &action)) {
						/* A terminal mouse report of the preview: it ran the
						 * pointer path, which repaints by itself. */
						v->key_length = 0;
						pointer = 1;
						continue;
					}
				}
				action = desktop_sequence(v);
				v->key_length = 0;
				processed = sequence = 1;
			}
			continue;
		}
		if (v->key_length == 1) {
			if (key == '[' || key == 'O') {
				v->sequence[v->key_length++] = key;
				continue;
			}
			v->key_length = 0;
			action = input_key(v, 27, &stop);
			processed = plain = 1;
			if (action != DSK_CONTROL_NONE || stop)
				break;
		}
		if (key == 27) {
			v->sequence[0] = key;
			v->key_length = 1;
		} else {
			action = input_key(v, key, &stop);
			processed = plain = 1;
		}
	}
	if (!v->seat && (plain || sequence ||
			 (v->key_length > (plain || sequence || pointer ? 0 : opening) && !report_pending(v))))
		end_drag(v);
	/* The deadline sorts out a lone ESC. The preview's terminal may hand a
	 * mouse report over in pieces: ESC [ and ESC [ < … are the start of one,
	 * not of a key, and are left for the rest to arrive. */
	int unsettled = v->key_length && (v->seat || v->key_length < 2 || !report_pending(v));
	struct itimerspec timeout = { .it_value.tv_nsec = unsettled ? 45000000 : 0 };

	if (timerfd_settime(v->key_fd, 0, &timeout, NULL))
		return DSK_CONTROL_ERROR;
	/* The keys of a read share one repaint, as ever, whatever else the read
	 * held; a read of nothing but pointer reports comes back as it is, since
	 * their own path has painted. */
	if (processed)
		return repaint(v, action);
	return action;
}

static enum dsk_control key_deadline(struct stage *v)
{
	uint64_t expired;
	ssize_t bytes = read(v->key_fd, &expired, sizeof(expired));

	if (bytes < 0 && (errno == EAGAIN || errno == EINTR))
		return DSK_CONTROL_NONE;
	if (bytes != sizeof(expired))
		return DSK_CONTROL_ERROR;
	int escape = v->key_length == 1 && (!v->seat || v->seat->active);
	int stop = 0;

	v->key_length = 0;
	if (!escape)
		return DSK_CONTROL_NONE;
	/* The preview leaves it to the keys to say what a byte was: a lone ESC
	 * that nothing followed is the Escape key, and so is typing. */
	if (!v->seat)
		end_drag(v);
	return repaint(v, input_key(v, 27, &stop));
}

static int prepare_input(struct stage *v, struct dsk_observer *observer)
{
	if (!v->seat) {
		sigset_t watch;

		sigemptyset(&watch);
		sigaddset(&watch, SIGINT);
		sigaddset(&watch, SIGTERM);
		if (sigprocmask(SIG_BLOCK, &watch, &v->original_mask))
			return -1;
		v->input_signal = signalfd(-1, &watch, SFD_CLOEXEC | SFD_NONBLOCK);
		if (v->input_signal < 0) {
			sigprocmask(SIG_SETMASK, &v->original_mask, NULL);
			return -1;
		}
		v->signal_source = observer->control_count;
		observer->control_fds[observer->control_count++] = v->input_signal;
	}
	if (isatty(STDIN_FILENO)) {
		struct termios input;

		if (tcgetattr(STDIN_FILENO, &v->terminal))
			return -1;
		input = v->terminal;
		dsk_terminal_raw(v->seat != NULL, &input);
		if (tcsetattr(STDIN_FILENO, TCSANOW, &input))
			return -1;
		v->terminal_saved = 1;
	}
	v->key_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
	if (v->key_fd < 0)
		return -1;
	v->key_source = observer->control_count;
	observer->control_fds[observer->control_count++] = v->key_fd;
	v->chat_source = observer->control_count;
	observer->control_fds[observer->control_count++] = -1;
	observer->input = byte_input;
	return 0;
}

static void start_ime(struct stage *v)
{
	struct dsk_observer *observer = v->observer;

	/* One slot for every launch of the engine, this one and each later one. */
	v->ime_source = observer->control_count++;
	observer->control_fds[v->ime_source] = -1;
	(void)ime_launch(v);
}

static enum dsk_control ime_update(struct stage *v)
{
	struct aik_ime *ime = workspace_ime();
	struct aik_ime_reply ready;
	int starting = ime->state == IME_STARTING;

	/* A starting engine says first that it is ready, with an empty reply.
	 * Anything else the slot has to say means the engine is gone: a launch
	 * that did not come up, or a working engine that went away. */
	if (starting && !ime_process_receive(&v->ime, &ready) &&
	    !ready.composing && !ready.count && !ready.consumed && !ready.commit[0]) {
		ime->state = IME_READY;
		v->ime_failures = 0; /* the engine came up: the launches count from zero again */
		puts("Pinyin input ready.");
	} else if (starting || ime->state == IME_READY) {
		ime_lost(v, starting);
	}
	return redraw(v, "Graphical frame ready.") ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

static enum dsk_control sample_timer(struct stage *v)
{
	uint64_t expired;
	ssize_t bytes = read(v->timer_fd, &expired, sizeof(expired));

	if (bytes < 0 && (errno == EAGAIN || errno == EINTR))
		return DSK_CONTROL_NONE;
	if (bytes != sizeof(expired))
		return DSK_CONTROL_ERROR;
	workspace_sample(&v->workspace);
	if (v->voice.deadline && dsk_wire_monotonic_ms() >= v->voice.deadline) {
		if (v->voice.phase == VOICE_TRANSCRIBING)
			puts("Voice transcription timed out.");
		voice_cancel(v);
		v->voice_error = 1;
	}
	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i)
		if (v->x11[i].release_pending)
			x11_process_release(&v->x11[i]);
	/* An engine that is not ready in time is a launch that came to nothing,
	 * the first launch and every later one alike. */
	if (workspace_ime()->state == IME_STARTING) {
		int64_t now = dsk_wire_monotonic_ms();

		if (now >= 0 && v->ime_started_ms >= 0 && now - v->ime_started_ms >= IME_START_TIMEOUT_MS)
			ime_lost(v, 1);
	}
	/* The switch asked for the engine sooner than the pause between two
	 * launches allowed (ime_retry()): by now that may be over. */
	if (v->ime_retry)
		ime_retry(v);
	if (v->child.pid > 0 && v->child.fd < 0) {
		enum dsk_control action = chat_update(v);

		if (action != DSK_CONTROL_NONE)
			return action;
	}
	return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

static void enable_system_refresh(struct stage *v, struct dsk_observer *observer)
{
	const struct itimerspec interval = { .it_interval.tv_sec = 2, .it_value.tv_sec = 2 };
	int fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);

	if (fd < 0)
		return;
	if (timerfd_settime(fd, 0, &interval, NULL)) {
		close(fd);
		return;
	}
	v->timer_fd = fd;
	v->timer_source = observer->control_count;
	v->workspace.periodic_sample = 1;
	observer->control_fds[observer->control_count++] = fd;
}

/* Logical coordinates of a point of the output. On the seat it is a pixel of
 * the framebuffer; in the preview it is a pixel of the frame itself. */
static int pointer_location(const struct stage *v, int px, int py, int *x, int *y)
{
	if (v->seat) {
		if (!fb_seat_map(v->seat, &v->surface, px, py, x, y))
			return 0;
	} else if (px >= 0 && py >= 0 && px < v->surface.width && py < v->surface.height) {
		*x = px;
		*y = py;
	} else {
		return 0;
	}
	*x = *x * FRAME_WIDTH / v->surface.width;
	*y = *y * FRAME_HEIGHT / v->surface.height;
	return 1;
}

static unsigned x11_buttons(unsigned mask)
{
	return (mask & SEAT_LEFT ? AIK_X11_LEFT : 0) | (mask & SEAT_RIGHT ? AIK_X11_RIGHT : 0);
}

enum x11_mouse_result { X11_MOUSE_CONTINUE, X11_MOUSE_CAPTURED, X11_MOUSE_FOCUSED };

static enum x11_mouse_result x11_mouse(struct stage *v, const struct seat_mouse_report *report)
{
	struct canvas_ui *ui = &v->canvases;
	struct x11_grab *grab = &v->x11_grab;
	struct fb_seat *p = pointer_state(v);
	unsigned down = x11_buttons(report->down), up = x11_buttons(report->up), x = 0, y = 0;
	int logical_x, logical_y;
	int moved = report->moved;
	int wheel = report->wheel;
	int captured = grab->buttons != 0;
	size_t before = ui->x11_active;

	if (report->reset) {
		cancel_x11_grab(v);
		return X11_MOUSE_CONTINUE;
	}
	if (ui->mode != CANVAS_X11 || v->notice.tab != NOTICE_CLOSED ||
	    v->workspace.settings != SETTINGS_CLOSED || (!captured && !down && !moved && !wheel))
		return X11_MOUSE_CONTINUE;
	int mapped = pointer_location(v, p->x, p->y, &logical_x, &logical_y);
	size_t slot = grab->slot;

	if (captured) {
		if (mapped)
			canvas_ui_x11_grab_point(ui, slot, logical_x, logical_y, &grab->x, &grab->y);
		x = grab->x;
		y = grab->y;
	} else {
		if (!mapped)
			return X11_MOUSE_CONTINUE;
		slot = canvas_ui_x11_hit(ui, logical_x, logical_y);
		if (slot == CANVAS_X11_LIMIT || !v->x11[slot].extended_input ||
		    !canvas_ui_x11_point(ui, logical_x, logical_y, down != 0, &x, &y))
			return X11_MOUSE_CONTINUE;
		if (down)
			*grab = (struct x11_grab){ .slot = slot, .x = x, .y = y };
	}
	struct x11_process *process = &v->x11[slot];
	unsigned pressed = grab->buttons | down;
	unsigned remaining = pressed & ~up;

	if (down || moved || (captured && up)) {
		if (x11_process_pointer(process, x, y, pressed) ||
		    (remaining != pressed && x11_process_pointer(process, x, y, remaining))) {
			if (captured || down)
				x11_process_release(process);
			remaining = 0;
		}
		grab->buttons = remaining;
	}
	for (int i = 0; i < abs(wheel); ++i)
		if (x11_process_input(process, wheel > 0 ? AIK_X11_SCROLL_UP : AIK_X11_SCROLL_DOWN, x, y))
			break;
	if (captured || down) {
		p->drag_cancelled = 1;
		return before != ui->x11_active ? X11_MOUSE_FOCUSED : X11_MOUSE_CAPTURED;
	}
	return X11_MOUSE_CONTINUE;
}

/* Give the shell control a complete press/release before forwarding app input. */
static int edge_pointer(struct stage *v, enum seat_event event,
			const struct seat_mouse_report *report, enum dsk_control *command)
{
	int x, y;
	enum edge_target at = pointer_location(v, pointer_state(v)->x, pointer_state(v)->y, &x, &y) ?
		edge_hit(v, x, y) : EDGE_OUTSIDE;

	if (report->reset) {
		v->edge_buttons = 0;
		if (v->voice.phase != VOICE_IDLE) {
			voice_cancel(v);
			return 2;
		}
		return 0;
	}
	if (!v->x11_grab.buttons && at != EDGE_OUTSIDE) {
		v->edge_buttons |= report->down;
		if (report->down & SEAT_LEFT) {
			v->edge_pressed = at;
			if (at == EDGE_OPEN_TASK) {
				const struct workspace_task_ref task = workspace_side_task(&v->workspace);

				strcpy(v->edge_task_press.id, task.task->id);
				strcpy(v->edge_task_press.sid, task.sid);
			} else if (at == EDGE_OPEN_SESSION) {
				strcpy(v->edge_task_press.sid, v->workspace.edge_target.sid);
				v->edge_task_press.id[0] = 0;
			}
			if (at == EDGE_DICTATE) {
				if (v->voice.phase != VOICE_IDLE)
					voice_cancel(v);
				else
					voice_start(v);
				if (!(report->up & SEAT_LEFT))
					return 2;
			}
		}
	}
	if (!v->x11_grab.buttons && !v->edge_buttons && v->edge == EDGE_PANEL &&
	    at == EDGE_BODY && report->wheel && (v->workspace.edge_items & CANVAS_EDGE_RECENT)) {
		v->edge_scroll = report->wheel > 0;
		return 2;
	}
	if (!v->edge_buttons)
		return 0;
	int click = event == SEAT_CLICK && (v->edge_buttons & SEAT_LEFT) && at == v->edge_pressed;

	v->edge_buttons &= ~report->up;
	if (v->edge_pressed == EDGE_DICTATE && (report->up & SEAT_LEFT)) {
		if (v->voice.phase == VOICE_RECORDING || v->voice.phase == VOICE_RECORDED) {
			if (at == EDGE_DICTATE) {
				v->voice_error = voice_process_release(&v->voice, &v->voice_config) != 0;
				v->observer->control_fds[v->voice_source] = v->voice.ready_fd;
				puts("Voice capture released.");
			} else {
				voice_cancel(v);
			}
		}
		return 2;
	}
	if (click && at == EDGE_OPEN_AI) {
		edge_toggle_workspace(v);
		return 2;
	}
	if (click && at == EDGE_NOTICE) {
		*command = DSK_CONTROL_NOTICES;
		return 2;
	}
	if (click && at == EDGE_OPEN_SESSION &&
	    !strcmp(v->workspace.edge_target.sid, v->edge_task_press.sid) && !v->workspace.edge_target.task[0]) {
		edge_toggle_workspace(v);
		*command = workspace_open_task(&v->workspace, v->edge_task_press.sid, NULL);
		return 2;
	}
	if (click && at == EDGE_OPEN_TASK) {
		const struct workspace_task_ref task = workspace_side_task(&v->workspace);

		if (task.task && !strcmp(task.sid, v->edge_task_press.sid) && !strcmp(task.task->id, v->edge_task_press.id)) {
			int current = !strcmp(task.sid, v->workspace.sid);

			edge_toggle_workspace(v);
			*command = workspace_open_task(&v->workspace, task.sid, task.task->id);
			if (current)
				puts("AI edge task opened.");
			return 2;
		}
	}
	if (click && at == EDGE_SETTINGS) {
		workspace_open_edge_settings(&v->workspace);
		return 2;
	}
	if (click && at == EDGE_TOGGLE) {
		v->edge = v->edge == EDGE_PEEK ? EDGE_BALL :
			  v->edge == EDGE_BALL ? EDGE_PANEL : EDGE_PEEK;
		v->edge_scroll = 0;
		return 2;
	}
	return 1;
}

static const char *pointer_name(enum desktop_pointer pointer)
{
	switch (pointer) {
	case DESKTOP_POINTER_TEXT: return "text";
	case DESKTOP_POINTER_GRAB: return "grab";
	case DESKTOP_POINTER_GRABBING: return "grabbing";
	case DESKTOP_POINTER_RESIZE: return "resize";
	case DESKTOP_POINTER_BLOCKED: return "blocked";
	default: return "arrow";
	}
}

static void update_pointer(struct stage *v)
{
	struct fb_seat *p = pointer_state(v);
	int x, y;

	p->pointer = DESKTOP_POINTER_ARROW;
	if (!pointer_location(v, p->x, p->y, &x, &y) || v->notice.tab != NOTICE_CLOSED)
		return;
	/* Settings and the AI workspace answer from the hit targets of their last
	 * draw: over a text field the cursor is the I-beam, elsewhere the arrow. */
	p->pointer = text_view(v) ? workspace_pointer(&v->workspace, x, y) :
		canvas_ui_pointer(&v->canvases, x, y, p->pressed);
}

/* The frame after a change only the cursor shows: the seat moves its cursor
 * over the frame already on screen, the preview has nothing to repaint. */
static enum dsk_control pointer_frame(struct stage *v)
{
	if (!v->seat)
		return DSK_CONTROL_NONE;
	return fb_seat_pointer(v->seat, &v->surface) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

/* A mouse selection changed. The seat drains a burst of motion reports first
 * and paints once at the end of it (see control()); the preview paints now. */
static enum dsk_control selection_frame(struct stage *v)
{
	v->selection_dirty = 1;
	if (v->seat && fb_seat_mouse_pending(v->seat))
		return DSK_CONTROL_NONE;
	return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

/* One decimal field of a terminal mouse report. */
static const unsigned char *report_number(const unsigned char *at, const unsigned char *end, unsigned *out)
{
	unsigned value = 0;
	int digits = 0;

	for (; at < end && *at >= '0' && *at <= '9'; ++at) {
		value = value * 10 + (unsigned)(*at - '0');
		if (++digits > 6)
			return NULL;
	}
	if (!digits)
		return NULL;
	*out = value;
	return at;
}

/* A terminal mouse report of the frame.png preview, in the SGR-1006 form
 * (ESC [ < button ; x ; y M for a press or a move, the same ending in m for a
 * release; x and y count frame pixels from 1; button 64 and 65 are the wheel).
 * It moves the soft pointer the way the seat's devices move theirs and runs
 * the same pointer path, so a script on the terminal can drive the dock, the
 * selection and the edge panel. Without a framebuffer seat only: the seat
 * keeps the pointer devices to itself. Returns 1 when the sequence was one. */
static int preview_pointer(struct stage *v, enum dsk_control *action)
{
	const unsigned char *seq = v->sequence, *at, *end;
	struct seat_mouse_report report = {0};
	struct fb_seat *p = &v->soft;
	enum seat_event event = SEAT_POINTER;
	unsigned button, held, x, y, width = (unsigned)v->surface.width, height = (unsigned)v->surface.height;
	int release, wheel, down, moved, threshold;

	*action = DSK_CONTROL_NONE;
	if (v->key_length < 3 || memcmp(seq, "\x1b[<", 3))
		return 0;
	end = seq + v->key_length - 1;
	release = *end == 'm';
	if (!release && *end != 'M')
		return 0;
	if (!(at = report_number(seq + 3, end, &button)) || *at++ != ';' ||
	    !(at = report_number(at, end, &x)) || *at++ != ';' ||
	    !(at = report_number(at, end, &y)) || at != end || !width || !height)
		return 1;
	/* The button number names the button in its low two bits; bit 2 is Shift,
	 * bit 3 Meta and bit 4 Ctrl held with it, bit 5 motion and bit 6 the
	 * wheel. */
	held = button & 3;
	/* Pixels count from 1; a point past an edge stays on the edge, as a pointer does. */
	x = x > 1 ? x - 1 : 0;
	y = y > 1 ? y - 1 : 0;
	x = x < width ? x : width - 1;
	y = y < height ? y : height - 1;
	moved = (int)x != p->x || (int)y != p->y;
	p->x = (int)x;
	p->y = (int)y;

	/* What fb_seat_mouse() concludes at the end of an event batch. */
	wheel = (button & 64) != 0;
	down = !release && !wheel && !(button & 32) && (held == 0 || held == 2);
	if (wheel) {
		report.wheel = button & 1 ? -1 : 1;
	} else if (down) {
		report.down = held == 0 ? SEAT_LEFT : SEAT_RIGHT;
		if (held == 0) {
			p->pressed = 1;
			p->dragged = p->drag_cancelled = 0;
			p->click_ctrl = (button & 16) != 0;
			p->click_shift = (button & 4) != 0;
		}
		p->down_x = p->x;
		p->down_y = p->y;
	}
	threshold = v->surface.width / 160 + 1;
	if (p->pressed && (abs(p->x - p->down_x) >= threshold || abs(p->y - p->down_y) >= threshold))
		p->dragged = 1;
	if (release && !wheel && (held == 0 || held == 2)) {
		report.up = held == 0 ? SEAT_LEFT : SEAT_RIGHT;
		p->hit_x = p->x;
		p->hit_y = p->y;
		p->from_x = p->down_x;
		p->from_y = p->down_y;
		if (held == 0) {
			p->pressed = 0;
			event = p->drag_cancelled ? SEAT_POINTER : p->dragged ? SEAT_DRAG : SEAT_CLICK;
		} else {
			event = p->pressed ? SEAT_POINTER : SEAT_CONTEXT;
		}
	}
	report.moved = moved;
	if (event == SEAT_POINTER && !moved)
		event = SEAT_IDLE;
	*action = seat_update(v, event, &report);
	/* The preview has no cursor to show: each report is acknowledged with where
	 * the pointer is and which shape it has there now. */
	printf("Pointer %d,%d: %s.\n", p->x, p->y, pointer_name(p->pointer));
	return 1;
}

static enum dsk_control seat_update(struct stage *v, enum seat_event event, const struct seat_mouse_report *report)
{
	struct fb_seat *p = pointer_state(v);
	int x, y;

	if (event == SEAT_EXIT)
		return DSK_CONTROL_QUIT;
	if (event == SEAT_ERROR)
		return DSK_CONTROL_ERROR;
	if (report) {
		update_pointer(v);
		if (v->child.confirmation.id) {
			if (report->reset)
				v->confirmation_press = 0;
			if (report->down & SEAT_LEFT) {
				v->confirmation_press = v->confirmation_drawn;
				v->confirmation_button = pointer_location(v, p->down_x, p->down_y, &x, &y) ?
					workspace_confirm_action(x, y) : 0;
			}
			if (report->up & SEAT_LEFT) {
				int selected = event == SEAT_CLICK &&
					pointer_location(v, p->hit_x, p->hit_y, &x, &y) ?
					workspace_confirm_action(x, y) : 0;

				if (selected && selected == v->confirmation_button &&
				    v->confirmation_press == v->confirmation_drawn)
					answer_confirmation(v, selected > 0);
				v->confirmation_press = 0;
				return repaint(v, DSK_CONTROL_NONE);
			}
			return pointer_frame(v);
		}
		enum dsk_control command = DSK_CONTROL_NONE;
		int edge = edge_pointer(v, event, report, &command);

		if (edge == 2)
			return repaint(v, command);
		if (edge == 1)
			return pointer_frame(v);
		enum x11_mouse_result input = x11_mouse(v, report);

		if (input == X11_MOUSE_FOCUSED)
			return repaint(v, DSK_CONTROL_NONE);
		if (input == X11_MOUSE_CAPTURED)
			return pointer_frame(v);
		/* The wheel the edge panel and an X11 window left goes to the dock: its
		 * task area pages sideways once the running items overflow it. */
		if (report->wheel && v->notice.tab == NOTICE_CLOSED && v->workspace.settings == SETTINGS_CLOSED &&
		    pointer_location(v, p->x, p->y, &x, &y) && canvas_ui_wheel(&v->canvases, x, y, report->wheel))
			return redraw(v, "Taskbar scrolled.") ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
	}
	if (event == SEAT_IDLE)
		return DSK_CONTROL_NONE;

	if (event == SEAT_DRAG || event == SEAT_CONTEXT) {
		int from_x, from_y;
		int mapped = pointer_location(v, p->hit_x, p->hit_y, &x, &y);
		int from = mapped && pointer_location(v, p->from_x, p->from_y, &from_x, &from_y);

		canvas_ui_drag_clear(&v->canvases);
		if (v->notice.tab == NOTICE_CLOSED && mapped) {
			if (v->workspace.settings == SETTINGS_CLOSED) {
				if (event == SEAT_CONTEXT) {
					if (v->canvases.mode == CANVAS_DESKTOP || v->canvases.mode == CANVAS_SWITCHER ||
					    v->canvases.mode == CANVAS_FILES || v->canvases.mode == CANVAS_X11)
						canvas_ui_context(&v->canvases, x, y);
				} else if (from) {
					canvas_ui_drop(&v->canvases, from_x, from_y, x, y);
				}
			}
			/* The selection of a text field follows the drag to where it ended. */
			if (event == SEAT_DRAG && from && text_view(v))
				workspace_drag_select(&v->workspace, from_x, from_y, x, y);
		}
		return repaint(v, DSK_CONTROL_NONE);
	}
	if (event == SEAT_POINTER) {
		int from_x, from_y;
		int located = v->notice.tab == NOTICE_CLOSED && p->pressed && p->dragged && !p->drag_cancelled &&
			pointer_location(v, p->down_x, p->down_y, &from_x, &from_y) &&
			pointer_location(v, p->x, p->y, &x, &y);

		/* Left button held over a text field of the AI workspace or of
		 * Settings: the selection grows and shrinks with the pointer. */
		if (located && text_view(v) && workspace_drag_select(&v->workspace, from_x, from_y, x, y))
			return selection_frame(v);
		int dragging = located && v->workspace.settings == SETTINGS_CLOSED;

		if (dragging && canvas_ui_drag_hint(&v->canvases, from_x, from_y, x, y))
			return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
		int over_dock = !dragging && v->notice.tab == NOTICE_CLOSED &&
			v->workspace.settings == SETTINGS_CLOSED &&
			pointer_location(v, p->x, p->y, &x, &y);
		int hover_changed = canvas_ui_dock_hover(&v->canvases, over_dock ? x : -1, over_dock ? y : -1);

		if ((!dragging && canvas_ui_drag_clear(&v->canvases)) || hover_changed)
			return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
	}
	if (event == SEAT_CLICK && pointer_location(v, p->hit_x, p->hit_y, &x, &y)) {
		if (v->notice.tab != NOTICE_CLOSED)
			return repaint(v, notice_key(v, notice_click(&v->notice, &v->workspace, &v->canvases, x, y)));
		if (v->workspace.settings != SETTINGS_CLOSED)
			return repaint(v, workspace_click(&v->workspace, x, y));
		if (v->canvases.mode == CANVAS_X11) {
			unsigned app_x, app_y;

			size_t hit = canvas_ui_x11_hit(&v->canvases, x, y);

			if (hit < CANVAS_X11_LIMIT && !v->x11[hit].extended_input &&
			    canvas_ui_x11_point(&v->canvases, x, y, 1, &app_x, &app_y)) {
				struct x11_process *process = &v->x11[v->canvases.x11_active];

				if (process->pixels)
					x11_process_input(process, AIK_X11_CLICK, app_x, app_y);
				return repaint(v, DSK_CONTROL_NONE);
			}
		}
		if (v->canvases.mode != CANVAS_HIDDEN) {
			const struct aik_input_field *field = canvas_field(v);
			enum canvas_control action;

			/* A click on a candidate under a text box of the Files window picks
			 * it, as a click on the composer's strip does; the strip lies over
			 * the window, so it is answered first. */
			if (field && aik_ime_candidate_click(field, x, y))
				return repaint(v, DSK_CONTROL_NONE);
			/* With the modifiers the keyboard held, where they are known: the
			 * preview reads them off the terminal's report; the seat does not
			 * tell them yet, so there a click comes without any. */
			action = canvas_ui_click_modifiers(&v->canvases, x, y, p->click_ctrl, p->click_shift);

			/* The dock's 中/英 pill switches through the composer's own action. */
			if (action == CANVAS_TOGGLE_IME)
				ime_toggle(v);
			return repaint(v, canvas_control_result(action));
		}
		return repaint(v, workspace_click(&v->workspace, x, y));
	}
	return pointer_frame(v);
}

static enum dsk_control control(void *context, size_t source)
{
	struct stage *v = context;

	if (v->input_signal >= 0 && source == v->signal_source)
		return DSK_CONTROL_QUIT;
	if (v->workspace.chat.enabled && source == v->chat_source)
		return chat_update(v);
	if (v->timer_fd >= 0 && source == v->timer_source)
		return sample_timer(v);
	if (v->key_fd >= 0 && source == v->key_source)
		return key_deadline(v);
	if (v->ime_binary && source == v->ime_source)
		return ime_update(v);
	if (v->workspace.model.enabled && source == v->model_source)
		return model_update(v);
	if (v->voice_config.recorder && source == v->voice_source)
		return voice_update(v);

	if (v->canvases.x11_available && source >= v->x11_source && source - v->x11_source < CANVAS_X11_LIMIT) {
		size_t slot = source - v->x11_source;
		struct x11_process *process = &v->x11[slot];
		struct canvas_x11_window *window = &v->canvases.x11[slot];
		int frame = x11_process_frame(process);

		if (!frame)
			return DSK_CONTROL_NONE;
		if (frame < 0) {
			if (pointer_state(v)->pressed && slot == v->canvases.x11_active)
				pointer_state(v)->drag_cancelled = 1;
			close_x11(v, slot, window->pixels ? L_("X11 应用已退出。") : L_("未打开图形窗口。请刷新应用列表后重试。"));
			return redraw(v, "X11 application exited.") ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
		}
		const char *announcement = window->pixels ? NULL : "X11 application visible.";

		window->pixels = process->pixels;
		if (!canvas_ui_x11_visible(&v->canvases, slot) && v->canvases.mode != CANVAS_SWITCHER)
			return DSK_CONTROL_NONE;
		return redraw(v, announcement) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
	}
	if (source == 0) {
		int was_active = v->seat->active;
		enum seat_event event = fb_seat_signal(v->seat);

		if (was_active && !v->seat->active) {
			if (v->child.confirmation.id) {
				if (chat_process_answer(&v->child, v->child.confirmation.id, 0))
					chat_process_stop(&v->child);
				v->confirmation_press = 0;
				v->confirmation_drawn = 0;
			}
			voice_cancel(v);
			v->edge_buttons = 0;
			cancel_x11_grab(v);
			canvas_ui_drag_clear(&v->canvases);
			cancel_composition(v);
			model_cancel(v);
			v->workspace.chat.editing = 0;
			v->key_length = 0;
			v->workspace.chat.pending = 0;
			return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
		}
		return seat_update(v, event, NULL);
	}
	enum dsk_control action;

	do {
		struct seat_mouse_report report;
		enum seat_event event = fb_seat_mouse(v->seat, &report);

		action = seat_update(v, event, &report);
	} while (action == DSK_CONTROL_NONE && fb_seat_mouse_pending(v->seat));
	/* A selection that moved while reports were still queued is painted now. */
	if (v->selection_dirty && action == DSK_CONTROL_NONE)
		return redraw(v, NULL) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
	return action;
}

int main(int argc, char **argv)
{
	/* 语言档解析一次并 setenv OCC_LANG——先于一切 L_() 消费点
	 * 与子进程（occ --desktop-chat 等）spawn。 */
	desktop_lang_init();
	struct stage view = {
		.timer_fd = -1, .key_fd = -1, .input_signal = -1, .bridge_pid = -1,
		.soft = { .active = 1 },
		.child = { .fd = -1, .pid = -1 }, .ime = { .fd = -1, .pid = -1 },
		.model = { .fd = -1, .pid = -1 },
		.voice = { .ready_fd = -1, .audio_fd = -1, .text_fd = -1, .pid = -1 },
		.x11_worker = "/usr/local/libexec/aikernel/desktop-x11/aik-x11-compat",
	};
	for (size_t slot = 0; slot < CANVAS_X11_LIMIT; ++slot)
		view.x11[slot] = (struct x11_process){ .fd = -1, .pid = -1 };
	struct fb_seat seat;
	struct dsk_observer observer = {
		.context = &view, .update = update, .history_limit = PAGE_SIZE,
		.key = keyboard, .next_session = next_session, .pinned_task = pinned_task, .control = control,
	};
	int hardware = argc > 1 && !strcmp(argv[1], "--fb");
	int font_arg = hardware ? 5 : 2;
	int first = font_arg + 2;
	const char *canvas_directory = NULL, *files_root = NULL;
	char *end;
	long face;
	int rc = 1;

	if (desktop_component_lease("aik-desktop-graphics")) {
		fputs("Desktop package is changing or unavailable.\n", stderr);
		return 1;
	}
	if (argc == 2 && !strcmp(argv[1], "--pointer-device"))
		return fb_seat_list_pointer();
	view.observer = &observer;
	if (argc > first && !strcmp(argv[first], "--canvas")) {
		if (argc <= first + 2 || argv[first + 1][0] != '/')
			return 2;
		canvas_directory = argv[first + 1];
		first += 2;
		if (argc > first && !strcmp(argv[first], "--files-root")) {
			if (argc <= first + 2 || argv[first + 1][0] != '/')
				return 2;
			files_root = argv[first + 1];
			first += 2;
		}
	}
	if (argc > first && !strcmp(argv[first], "--x11-host")) {
		if (!canvas_directory || argc <= first + 3 || argv[first + 1][0] != '/' || argv[first + 2][0] != '/')
			return 2;
		view.x11_worker = argv[first + 1];
		view.x11_server = argv[first + 2];
		first += 3;
	}
	if (argc > first && !strcmp(argv[first], "--chat")) {
		if (argc <= first + 3 || argv[first + 1][0] != '/' || argv[first + 2][0] != '/')
			return 2;
		view.occ = argv[first + 1];
		view.database = argv[first + 2];
		view.workspace.chat.enabled = 1;
		first += 3;
		if (argc > first && !strcmp(argv[first], "--model-setup")) {
			view.workspace.model.enabled = 1;
			++first;
		}
		if (argc > first && !strcmp(argv[first], "--ime")) {
			if (argc <= first + 2 || argv[first + 1][0] != '/')
				return 2;
			view.ime_binary = argv[first + 1];
			first += 2;
		}
		if (argc > first && !strcmp(argv[first], "--bridge")) {
			if (argc <= first + 2 || argv[first + 1][0] != '/')
				return 2;
			view.bridge_binary = argv[first + 1];
			observer.open_connection = connect_bridge;
			first += 2;
		}
	}
	if (argc > first && !strcmp(argv[first], "--voice-setup")) {
		if (!hardware || !view.workspace.chat.enabled || argc <= first + 2)
			return 2;
		if (!strcmp(argv[first + 1], "model"))
			view.workspace.voice_setup = VOICE_SETUP_MODEL;
		else if (!strcmp(argv[first + 1], "runtime"))
			view.workspace.voice_setup = VOICE_SETUP_RUNTIME;
		else
			return 2;
		first += 2;
	} else if (argc > first && !strcmp(argv[first], "--voice")) {
		if (!hardware || !canvas_directory || !view.workspace.chat.enabled || argc <= first + 4 ||
		    argv[first + 1][0] != '/' || argv[first + 2][0] != '/' || argv[first + 3][0] != '/')
			return 2;
		view.voice_config = (struct voice_config){ argv[first + 1], argv[first + 2], argv[first + 3] };
		view.workspace.voice_configured = 1;
		first += 4;
		if (argc > first && !strcmp(argv[first], "--speak")) {
			if (argc <= first + 2 || argv[first + 1][0] != '/')
				return 2;
			view.speaker = argv[first + 1];
			view.workspace.voice_speaker_available = !access(view.speaker, X_OK);
			first += 2;
		}
	}
	if (argc <= first || (hardware && !strcmp(argv[first], "--follow"))) {
		fprintf(stderr, "Usage: %s frame.png font face-index [--canvas STATE [--files-root DIRECTORY]] [--x11-host WORKER XVFB] [--chat OCC DB [--model-setup] [--ime AIK-IME] [--bridge WATCH]] [--follow] [socket] session-id\n"
				"       %s --fb /dev/fbN /dev/ttyN /dev/input/eventN font face-index [--canvas STATE [--files-root DIRECTORY]] [--x11-host WORKER XVFB] [--chat OCC DB [--model-setup] [--ime AIK-IME] [--bridge WATCH]] [--voice ARECORD WHISPER MODEL [--speak ESPEAK] | --voice-setup model|runtime] [socket] session-id\n",
			argv[0], argv[0]);
		return 2;
	}
	errno = 0;
	face = strtol(argv[font_arg + 1], &end, 10);
	if (errno || end == argv[font_arg + 1] || *end || face < 0) {
		fputs("Provide a nonnegative font face index.\n", stderr);
		return 2;
	}
	view.output = argv[1];
	if (hardware) {
		if (fb_seat_open(&seat, argv[2], argv[3], argv[4], FRAME_WIDTH, FRAME_HEIGHT, canvas_directory != NULL)) {
			perror("Could not take the active framebuffer seat");
			return 1;
		}
		struct stat console, output;

		if (!fstat(seat.tty_fd, &console) && !fstat(STDOUT_FILENO, &output) &&
		    S_ISCHR(output.st_mode) && console.st_rdev == output.st_rdev) {
			int quiet = open("/dev/null", O_WRONLY | O_CLOEXEC);

			if (quiet < 0 || dup2(quiet, STDOUT_FILENO) < 0) {
				perror("Could not redirect framebuffer diagnostics");
				if (quiet >= 0)
					close(quiet);
				goto restore;
			}
			close(quiet);
		}
		view.seat = &seat;
		observer.control_fds[0] = seat.signal_fd;
		observer.control_fds[1] = seat.mouse_fd;
		observer.control_count = 2;
		fprintf(stderr, "Framebuffer %ux%u, %u bpp\n", seat.mode.xres, seat.mode.yres,
		       seat.mode.bits_per_pixel);
	}
	if (surface_open(&view.surface, hardware ? seat.width : FRAME_WIDTH,
			 hardware ? seat.height : FRAME_HEIGHT, argv[font_arg], face)) {
		fputs("Could not open the graphical surface or font.\n", stderr);
		goto restore;
	}
	if (!hardware) {
		/* The preview's soft pointer waits in the middle, where a seat's starts. */
		view.soft.x = view.surface.width / 2;
		view.soft.y = view.surface.height / 2;
	}
	enable_system_refresh(&view, &observer);
	if (canvas_directory) {
		if (canvas_ui_open(&view.canvases, canvas_directory))
			fputs("Canvas state is unavailable; the AI workspace remains usable.\n", stderr);
		else {
			view.workspace.canvases = 1;
			view.workspace.edge_store = view.canvases.store;
			view.workspace.edge_items = canvas_edge_items(view.canvases.store);
			view.workspace.edge_key = canvas_edge_key(view.canvases.store);
			view.workspace.edge_quiet = canvas_edge_quiet(view.canvases.store);
			(void)canvas_edge_target_get(view.canvases.store, &view.workspace.edge_target);
			view.canvases.files_root = files_root;
			view.canvases.surface_width = view.surface.width;
			view.canvases.surface_height = view.surface.height;
			if (hardware && canvas_store_created(view.canvases.store))
				canvas_ui_resume(&view.canvases);
			view.canvases.x11_available = geteuid() != 0 && !access(view.x11_worker, X_OK) &&
				!access(view.x11_server ? view.x11_server : "/usr/bin/Xvfb", X_OK);
			view.canvases.x11_clock = view.canvases.x11_available && !access("/usr/bin/xclock", X_OK);
			if (view.canvases.x11_available) {
				view.x11_source = observer.control_count;
				for (size_t slot = 0; slot < CANVAS_X11_LIMIT; ++slot)
					observer.control_fds[observer.control_count++] = -1;
			}
		}
	}
	if ((view.workspace.chat.enabled || view.workspace.canvases) &&
	    (view.timer_fd < 0 || prepare_input(&view, &observer))) {
		fputs("Unable to prepare the graphical input.\n", stderr);
		goto restore;
	}
	if (view.ime_binary)
		start_ime(&view);
	if (view.workspace.model.enabled) {
		view.model_source = observer.control_count++;
		observer.control_fds[view.model_source] = -1;
	}
	if (view.voice_config.recorder) {
		view.voice_source = observer.control_count++;
		observer.control_fds[view.voice_source] = -1;
	}
	if (view.canvases.store)
		edge_art_read(&view);
	rc = dsk_preview_run(argc, argv, first, &observer);
restore:
	voice_process_cancel(&view.voice);
	if (view.terminal_saved && tcsetattr(STDIN_FILENO, TCSANOW, &view.terminal))
		rc = 1;
	if (view.timer_fd >= 0)
		close(view.timer_fd);
	if (view.key_fd >= 0)
		close(view.key_fd);
	if (hardware && fb_seat_close(&seat)) {
		fputs("Could not fully restore the text console.\n", stderr);
		rc = 1;
	}
	for (size_t slot = 0; slot < CANVAS_X11_LIMIT; ++slot)
		x11_process_close(&view.x11[slot]);
	chat_process_close(&view.child);
	ime_process_close(&view.ime);
	model_process_close(&view.model);
	explicit_bzero(&view.workspace.model.form, sizeof(view.workspace.model.form));
	close_bridge(&view);
	if (view.input_signal >= 0) {
		struct signalfd_siginfo pending;

		while (read(view.input_signal, &pending, sizeof(pending)) == sizeof(pending))
			;
		close(view.input_signal);
		sigprocmask(SIG_SETMASK, &view.original_mask, NULL);
	}
	canvas_ui_close(&view.canvases);
	surface_close(&view.surface);
	return rc;
}
