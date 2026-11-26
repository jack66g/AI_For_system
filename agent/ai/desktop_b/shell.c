/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "fb_seat.h"
#include "observer.h"
#include "surface.h"
#include "wire.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { FRAME_WIDTH = 1440, FRAME_HEIGHT = 900, PAGE_SIZE = 4, TASK_WINDOW = 50 };
enum {
	BACK = 0xeff3f5, WHITE = 0xffffff, INK = 0x1a2b36, MUTED = 0x526674,
	RAIL = 0x192831, RAIL_CARD = 0x293b45, RAIL_DIM = 0xaabdc7, LINE = 0xdce5e8,
	ACCENT = 0xd27659, TEAL = 0x246451, TEAL_WASH = 0xe1f1ea,
};

enum {
	BUTTON_Y = 819, BUTTON_H = 42, OLDER_X = 306, OLDER_W = 132,
	REFRESH_X = 450, REFRESH_W = 105, EXIT_X = 567, EXIT_W = 105,
};

struct message_row {
	char body[DSK_HISTORY_TEXT_BYTES + 1];
	int assistant;
};

struct task_row {
	char id[65], title[160], state[24];
};

struct stage {
	struct surface surface;
	const char *output;
	struct fb_seat *seat;
	char sid[65], title[160], status[24];
	struct message_row messages[PAGE_SIZE];
	struct task_row tasks[TASK_WINDOW];
	size_t message_count, task_count;
	int connected, tasks_ready, history_ready, history_stale, history_unavailable;
	int earlier, more, excerpt;
};

static const char *field(const aik_json *object, const char *key)
{
	const char *value = aik_json_str(aik_json_get(object, key));

	return value ? value : "";
}

static const char *state_text(const char *state)
{
	if (!strcmp(state, "active"))
		return "空闲";
	if (!strcmp(state, "running"))
		return "运行中";
	if (!strcmp(state, "pending"))
		return "待派发";
	if (!strcmp(state, "dispatched"))
		return "已派发";
	if (!strcmp(state, "done"))
		return "已完成";
	if (!strcmp(state, "archived"))
		return "已归档";
	if (!strcmp(state, "interrupted") || !strcmp(state, "cancelled"))
		return "已中断";
	if (!strcmp(state, "error") || !strcmp(state, "failed"))
		return "出错";
	return state[0] ? state : "待同步";
}

static void rail(struct stage *v)
{
	struct surface *s = &v->surface;
	size_t visible = v->task_count < 5 ? v->task_count : 5;

	box(s, 0, 0, 248, FRAME_HEIGHT, 0, RAIL);
	box(s, 23, 30, 43, 43, 11, ACCENT);
	box(s, 42, 38, 5, 27, 2, WHITE);
	box(s, 31, 49, 27, 5, 2, WHITE);
	box(s, 40, 47, 9, 9, 4, RAIL);
	label(s, 79, 30, 150, 23, 1, WHITE, "AIKernel");
	label(s, 80, 59, 142, 13, 1, RAIL_DIM, "AI 操作台");

	label(s, 25, 116, 190, 13, 1, RAIL_DIM, "当前会话");
	box(s, 19, 145, 210, 57, 11, RAIL_CARD);
	box(s, 19, 160, 3, 26, 0, ACCENT);
	label(s, 32, 163, 182, 16, 1, WHITE, v->title);

	char heading[80];
	snprintf(heading, sizeof(heading), "近期 Agent 任务  %zu", v->task_count);
	label(s, 25, 246, 196, 15, 1, RAIL_DIM, heading);
	if (!visible)
		label(s, 25, 284, 188, 14, 1, RAIL_DIM,
		      v->tasks_ready ? "本会话暂无任务" : "等待任务快照");
	for (size_t i = 0; i < visible; ++i) {
		const struct task_row *task = &v->tasks[i];
		int y = 282 + (int)i * 67;

		box(s, 25, y + 9, 8, 8, 4, !strcmp(task->state, "done") ?
		    0x80cbb0 : 0xd89674);
		label(s, 46, y, 173, 16, 1, WHITE, task->title);
		label(s, 46, y + 28, 166, 13, 1, RAIL_DIM, state_text(task->state));
	}
	if (v->task_count > visible) {
		snprintf(heading, sizeof(heading), "另有 %zu 项", v->task_count - visible);
		label(s, 25, 300 + (int)visible * 67, 187, 13, 1, RAIL_DIM, heading);
	}
	box(s, 23, 823, 201, 1, 0, 0x40535d);
	box(s, 25, 850, 8, 8, 4, v->connected ? 0x80cbb0 : RAIL_DIM);
	label(s, 44, 844, 184, 14, 1, RAIL_DIM, v->connected ? "本地连接" : "连接已断开");
}

static void key(struct surface *s, int x, int width, const char *name,
		const char *action, int enabled)
{
	box(s, x, BUTTON_Y, width, BUTTON_H, 10, enabled ? 0xe9f0f3 : 0xf5f7f7);
	box(s, x + 9, 827, 25, 25, 6, WHITE);
	label(s, x + 16, 829, 17, 15, 1, enabled ? INK : MUTED, name);
	label(s, x + 42, 829, width - 49, 15, 1, enabled ? INK : MUTED, action);
}

static void conversation(struct stage *v)
{
	struct surface *s = &v->surface;
	char page[64];

	box(s, 279, 148, 781, 726, 18, WHITE);
	label(s, 306, 175, 410, 22, 1, INK, "会话记录");
	if (v->history_ready) {
		snprintf(page, sizeof(page), "%s  ·  %zu 条", v->earlier ? "更早" : "最近",
			 v->message_count);
		label(s, 886, 181, 147, 14, 1, MUTED, page);
	}
	box(s, 306, 221, 726, 1, 0, LINE);
	if (v->history_unavailable)
		label(s, 307, 275, 688, 17, 1, MUTED, "当前服务未启用历史分页。");
	else if (v->history_stale)
		label(s, 307, 275, 688, 17, 1, MUTED, "历史已经变化，按 R 刷新可重新加载。");
	else if (v->history_ready && !v->message_count)
		label(s, 307, 275, 688, 17, 1, MUTED, "此会话暂无可见消息。");
	else if (!v->history_ready)
		label(s, 307, 275, 688, 17, 1, MUTED, "正在读取会话历史…");

	for (size_t i = 0; i < v->message_count; ++i) {
		const struct message_row *row = &v->messages[i];
		int y = 245 + (int)i * 131;
		uint32_t tone = row->assistant ? 0x9b462c : 0x20566b;

		box(s, 307, y + 6, 36, 36, 9, row->assistant ? 0xf6e8e0 : 0xe5eff2);
		label(s, row->assistant ? 316 : 317, y + 12, 24, 15, 1, tone,
		      row->assistant ? "AI" : "你");
		box(s, 357, y, 673, 111, 13, row->assistant ? 0xfaf6f2 : 0xf2f7f9);
		label(s, 377, y + 22, 630, 20, 2, INK, row->body[0] ? row->body : "无正文");
	}
	box(s, 306, 801, 726, 1, 0, LINE);
	key(s, OLDER_X, OLDER_W, "P", "更早记录", v->more && v->connected);
	key(s, REFRESH_X, REFRESH_W, "R", "刷新", v->connected && !v->history_unavailable);
	if (v->seat)
		key(s, EXIT_X, EXIT_W, "Q", "退出", 1);
	if (!v->history_unavailable)
		label(s, 892, 831, 140, 13, 1, MUTED,
		      v->excerpt ? "长消息显示预览" : "按键后回车");
}

static void overview(struct stage *v)
{
	struct surface *s = &v->surface;
	size_t completed = 0;
	char task_progress[80];
	uint32_t tint = 0xe9eff1, status_color = MUTED;

	if (!strcmp(v->status, "running")) {
		tint = TEAL_WASH;
		status_color = TEAL;
	} else if (!strcmp(v->status, "error")) {
		tint = 0xf8e8e4;
		status_color = 0x8f402c;
	}

	for (size_t i = 0; i < v->task_count; ++i)
		completed += !strcmp(v->tasks[i].state, "done");
	box(s, 1083, 148, 326, 329, 18, WHITE);
	label(s, 1109, 175, 274, 22, 1, INK, "运行状态");
	box(s, 1109, 221, 274, 1, 0, LINE);

	label(s, 1109, 244, 136, 15, 1, MUTED, "会话状态");
	box(s, 1272, 239, 110, 31, 8, tint);
	box(s, 1284, 251, 7, 7, 3, status_color);
	label(s, 1299, 244, 75, 14, 1, status_color, state_text(v->status));

	label(s, 1109, 291, 154, 15, 1, MUTED, "观察连接");
	label(s, 1282, 291, 101, 15, 1, INK, v->connected ? "已连接" : "已断开");
	box(s, 1109, 329, 274, 1, 0, LINE);
	label(s, 1109, 352, 274, 17, 1, INK, "Agent 任务");
	snprintf(task_progress, sizeof(task_progress), "%zu / %zu 项已完成", completed, v->task_count);
	label(s, 1109, 386, 274, 15, 1, MUTED,
	      v->tasks_ready ? task_progress : "等待任务快照");
	box(s, 1109, 431, 274, 6, 3, 0xe5edef);
	if (completed) {
		int progress = (int)(274 * completed / v->task_count);
		box(s, 1109, 431, progress, 6, 3, TEAL);
	}
}

static int redraw(struct stage *v)
{
	struct surface *s = &v->surface;

	if (v->seat && !v->seat->graphics) {
		if (!v->history_ready && !v->history_stale && !v->history_unavailable)
			return 0;
		if (fb_seat_activate(v->seat)) {
			perror("Could not activate the framebuffer seat");
			return -1;
		}
	}
	box(s, 0, 0, FRAME_WIDTH, FRAME_HEIGHT, 0, BACK);
	rail(v);
	label(s, 283, 31, 820, 15, 1, MUTED, "桌面一  /  AI 操作台");
	label(s, 282, 61, 1000, 34, 1, INK, v->title[0] ? v->title : "当前会话");
	box(s, 1320, 41, 88, 34, 8, 0xe7edf0);
	label(s, 1344, 48, 55, 14, 1, MUTED, "只读");
	conversation(v);
	overview(v);
	if (v->seat) {
		if (fb_seat_present(v->seat, s)) {
			perror("framebuffer draw");
			return -1;
		}
	} else if (surface_publish(s, v->output)) {
		fprintf(stderr, "Could not publish the graphical frame to %s\n", v->output);
		return -1;
	}
	puts("Graphical frame ready.");
	return 0;
}

static void update_task(struct stage *v, const aik_json *message, int recent)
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

	snprintf(row->id, sizeof(row->id), "%s", id);
	snprintf(row->title, sizeof(row->title), "%s", field(message, "title"));
	snprintf(row->state, sizeof(row->state), "%s", field(message, "state"));
}

static int update(void *context, enum dsk_view_update kind, const aik_json *data,
		  int earlier)
{
	struct stage *v = context;

	switch (kind) {
	case DSK_VIEW_SESSION:
		snprintf(v->sid, sizeof(v->sid), "%s", field(data, "sid"));
		const char *title = field(data, "title");

		snprintf(v->title, sizeof(v->title), "%s", title[0] ? title : "未命名会话");
		snprintf(v->status, sizeof(v->status), "%s", field(data, "status"));
		v->connected = 1;
		v->message_count = v->task_count = 0;
		v->tasks_ready = v->history_ready = v->history_stale = 0;
		v->history_unavailable = v->more = v->excerpt = 0;
		break;
	case DSK_VIEW_TASKS:
		v->tasks_ready = 1;
		v->task_count = 0;
		for (size_t i = 0; i < aik_json_count(data); ++i)
			update_task(v, aik_json_at(data, i), 0);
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
		if (!v->connected)
			return 0;
		v->connected = 0;
		break;
	}
	return redraw(v);
}

static enum dsk_control control(void *context, size_t source)
{
	struct stage *v = context;
	enum seat_event event = source == 0 ? fb_seat_signal(v->seat) : fb_seat_mouse(v->seat);
	int x, y;

	if (event == SEAT_EXIT)
		return DSK_CONTROL_QUIT;
	if (event == SEAT_ERROR)
		return DSK_CONTROL_ERROR;
	if (event == SEAT_IDLE)
		return DSK_CONTROL_NONE;
	if (fb_seat_present(v->seat, &v->surface))
		return DSK_CONTROL_ERROR;
	if (event != SEAT_CLICK || !fb_seat_position(v->seat, &v->surface, &x, &y) ||
	    y < BUTTON_Y || y >= BUTTON_Y + BUTTON_H)
		return DSK_CONTROL_NONE;
	if (x >= EXIT_X && x < EXIT_X + EXIT_W)
		return DSK_CONTROL_QUIT;
	if (x >= OLDER_X && x < OLDER_X + OLDER_W && v->more)
		return DSK_CONTROL_OLDER;
	if (x >= REFRESH_X && x < REFRESH_X + REFRESH_W && !v->history_unavailable)
		return DSK_CONTROL_REFRESH;
	return DSK_CONTROL_NONE;
}

int main(int argc, char **argv)
{
	struct stage view = {0};
	struct fb_seat seat;
	struct dsk_observer observer = {
		.context = &view, .update = update, .history_limit = PAGE_SIZE,
	};
	int hardware = argc > 1 && !strcmp(argv[1], "--fb");
	int font_arg = hardware ? 5 : 2;
	int first = font_arg + 2;
	char *end;
	long face;
	int rc = 1;

	if (argc <= first || (hardware && !strcmp(argv[first], "--follow"))) {
		fprintf(stderr, "Usage: %s frame.png font face-index [--follow] [socket] session-id\n"
				"       %s --fb /dev/fbN /dev/ttyN /dev/input/eventN font face-index [socket] session-id\n",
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
	if (surface_open(&view.surface, FRAME_WIDTH, FRAME_HEIGHT, argv[font_arg], face)) {
		fputs("Could not open the graphical surface or font.\n", stderr);
		return 1;
	}
	if (hardware) {
		if (fb_seat_open(&seat, argv[2], argv[3], argv[4], FRAME_WIDTH, FRAME_HEIGHT)) {
			perror("Could not take the active framebuffer seat");
			goto done;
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
		observer.control = control;
		fprintf(stderr, "Framebuffer %ux%u, %u bpp\n", seat.mode.xres, seat.mode.yres,
		       seat.mode.bits_per_pixel);
	}
	rc = dsk_preview_run(argc, argv, first, &observer);
restore:
	if (hardware && fb_seat_close(&seat)) {
		fputs("Could not fully restore the text console.\n", stderr);
		rc = 1;
	}
done:
	surface_close(&view.surface);
	return rc;
}
