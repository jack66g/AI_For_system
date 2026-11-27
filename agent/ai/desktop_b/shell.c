/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "fb_seat.h"
#include "observer.h"
#include "workspace.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/timerfd.h>
#include <unistd.h>

struct stage {
	struct surface surface;
	const char *output;
	struct fb_seat *seat;
	int timer_fd;
	size_t timer_source;
	struct workspace workspace;
};

static const char *field(const aik_json *object, const char *key)
{
	const char *value = aik_json_str(aik_json_get(object, key));

	return value ? value : "";
}

static int redraw(struct stage *v, const char *announcement)
{
	struct surface *s = &v->surface;

	if (v->seat && !v->seat->graphics) {
		if (!v->workspace.history_ready && !v->workspace.history_stale &&
		    !v->workspace.history_unavailable)
			return 0;
		if (fb_seat_activate(v->seat)) {
			perror("Could not activate the framebuffer seat");
			return -1;
		}
	}
	workspace_draw(&v->workspace, s);
	if (v->seat) {
		if (fb_seat_present(v->seat, s)) {
			perror("framebuffer draw");
			return -1;
		}
	} else if (surface_publish(s, v->output)) {
		fprintf(stderr, "Could not publish the graphical frame to %s\n", v->output);
		return -1;
	}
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
}

static void locate_requested_task(struct workspace *v)
{
	if (!v->wanted_task[0])
		return;
	strcpy(v->selection, v->wanted_task);
	v->wanted_task[0] = '\0';
	for (size_t i = 0; i < v->task_count; ++i)
		if (!strcmp(v->selection, v->tasks[i].id))
			return;
	v->selection[0] = '\0';
	v->feedback = WORK_TASK_MISSING;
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

static int update(void *context, enum dsk_view_update kind, const aik_json *data,
		  int earlier)
{
	struct stage *view = context;
	struct workspace *v = &view->workspace;

	switch (kind) {
	case DSK_VIEW_SESSION: {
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

		snprintf(v->title, sizeof(v->title), "%s", title[0] ? title : "未命名会话");
		snprintf(v->status, sizeof(v->status), "%s", field(data, "status"));
		v->connected = 1;
		v->message_count = v->task_count = 0;
		v->tasks_ready = v->history_ready = v->history_stale = 0;
		v->history_unavailable = v->more = v->excerpt = 0;
		workspace_sample(v);
		break;
	}
	case DSK_VIEW_OVERVIEW:
		update_overview(v, data);
		return redraw(view, "Workspace overview updated.");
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
	return redraw(view, "Graphical frame ready.");
}

static enum dsk_control repaint(struct stage *v, enum dsk_control command)
{
	if (command == DSK_CONTROL_QUIT)
		return command;
	return redraw(v, "Graphical frame ready.") ? DSK_CONTROL_ERROR : command;
}

static const char *next_session(void *context)
{
	const struct stage *v = context;

	return v->workspace.wanted_sid;
}

static enum dsk_control keyboard(void *context, int command)
{
	struct stage *v = context;

	if (!strchr("CSNPRJKQVcsnprjkqv12345678", command))
		return DSK_CONTROL_NONE;
	return repaint(v, workspace_key(&v->workspace, command));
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

static enum dsk_control control(void *context, size_t source)
{
	struct stage *v = context;
	int x, y;

	if (v->timer_fd >= 0 && source == v->timer_source)
		return sample_timer(v);
	enum seat_event event = source == 0 ? fb_seat_signal(v->seat) : fb_seat_mouse(v->seat);

	if (event == SEAT_EXIT)
		return DSK_CONTROL_QUIT;
	if (event == SEAT_ERROR)
		return DSK_CONTROL_ERROR;
	if (event == SEAT_IDLE)
		return DSK_CONTROL_NONE;
	if (event == SEAT_CLICK && fb_seat_position(v->seat, &v->surface, &x, &y)) {
		int logical_x = x * FRAME_WIDTH / v->surface.width;
		int logical_y = y * FRAME_HEIGHT / v->surface.height;

		return repaint(v, workspace_click(&v->workspace, logical_x, logical_y));
	}
	return fb_seat_present(v->seat, &v->surface) ? DSK_CONTROL_ERROR : DSK_CONTROL_NONE;
}

int main(int argc, char **argv)
{
	struct stage view = { .timer_fd = -1 };
	struct fb_seat seat;
	struct dsk_observer observer = {
		.context = &view, .update = update, .history_limit = PAGE_SIZE,
		.key = keyboard, .next_session = next_session, .control = control,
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
	if (hardware) {
		if (fb_seat_open(&seat, argv[2], argv[3], argv[4], FRAME_WIDTH, FRAME_HEIGHT)) {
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
	enable_system_refresh(&view, &observer);
	rc = dsk_preview_run(argc, argv, first, &observer);
restore:
	if (view.timer_fd >= 0)
		close(view.timer_fd);
	if (hardware && fb_seat_close(&seat)) {
		fputs("Could not fully restore the text console.\n", stderr);
		rc = 1;
	}
	surface_close(&view.surface);
	return rc;
}
