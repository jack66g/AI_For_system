/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "observer.h"
#include "wire.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

struct connection {
	int fd;
	struct dsk_reader reader;
	int watch_tasks;
	int task_replay;
	int history_page;
	int overview, pin_supported, session_pin_supported, pin_pending;
	char pin_sid[DSK_WORKSPACE_SID], pin_task[DSK_WORKSPACE_SID];
	int session_opened;
	const struct dsk_observer *observer;
};

struct history_ui {
	uint64_t ordinal;
	uint64_t snapshot_head;
	int64_t deadline;
	char request_id[48];
	char next[DSK_HISTORY_TOKEN_SIZE];
	int pending, refresh_after;
	int earlier;
	int input_open;
	int command;
};

struct task_history {
	char database[DSK_TASK_DB_ID_CAPACITY];
	uint64_t cursor;
};

static int observe(const struct connection *connection, enum dsk_view_update kind,
		   const aik_json *data, int earlier)
{
	const struct dsk_observer *observer = connection->observer;

	return observer ? observer->update(observer->context, kind, data, earlier) : 0;
}

static const char *field(const aik_json *object, const char *key)
{
	const aik_json *node = aik_json_get(object, key);
	const char *value = aik_json_str(node);

	return value && strlen(value) == aik_json_strlen(node) ? value : NULL;
}

static int same(const char *left, const char *right)
{
	return left && !strcmp(left, right);
}

static int send_request(int fd, const char *id, const char *method,
			const char *params)
{
	char line[512];
	int length = snprintf(line, sizeof(line),
		"{\"id\":\"%s\",\"method\":\"%s\",\"params\":%s}\n",
		id, method, params);
	if (length < 0 || (size_t)length >= sizeof(line))
		return -1;
	return dsk_wire_write(fd, line, (size_t)length);
}

static aik_json *request(struct connection *connection, const char *id,
			 const char *method, const char *params)
{
	aik_json *message = NULL;

	if (send_request(connection->fd, id, method, params) ||
	    dsk_wire_read(connection->fd, &connection->reader, 10000, &message) != DSK_FRAME ||
	    !same(field(message, "id"), id) || aik_json_get(message, "error") ||
	    aik_json_typeof(aik_json_get(message, "result")) != AIK_JSON_OBJ) {
		if (same(field(aik_json_get(message, "error"), "code"), "E_EVENT_GAP")) {
			fputs("Task history cursor is unavailable. Reopen the preview for a fresh snapshot.\n",
			      stderr);
		} else {
			fprintf(stderr, "%s: request failed or response did not match\n", method);
		}
		aik_json_free(message);
		return NULL;
	}
	return message;
}

static int hello(struct connection *connection, int history_requested)
{
	char params[256];
	const struct dsk_observer *observer = connection->observer;

	snprintf(params, sizeof(params),
		 "{\"versions\":[0],\"caps\":[\"sessions\",\"turn-stream\",\"watch-state\","
		 "\"watch-tasks\",\"task-replay\"%s%s%s%s],\"lang\":\"zh\",\"max_line\":65536}",
		 history_requested ? ",\"history-page\"" : "",
		 observer && observer->next_session ? ",\"" DSK_WORKSPACE_CAP "\"" : "",
		 observer && observer->pinned_task ? ",\"" DSK_PIN_CAP "\"" : "",
		 observer && observer->pinned_task ? ",\"" DSK_SESSION_PIN_CAP "\"" : "");
	aik_json *message = request(connection, "1", "hello", params);
	const aik_json *result = aik_json_get(message, "result");
	const aik_json *version = aik_json_get(result, "version");
	const aik_json *line = aik_json_get(result, "max_line");
	const aik_json *uid = aik_json_get(result, "uid");
	const aik_json *caps = aik_json_get(result, "caps");
	int sessions = 0, stream = 0;

	for (size_t i = 0; aik_json_typeof(caps) == AIK_JSON_ARR &&
	     i < aik_json_count(caps); ++i) {
		const aik_json *cap = aik_json_at(caps, i);
		const char *name = aik_json_str(cap);

		if (!name || strlen(name) != aik_json_strlen(cap))
			continue;
		sessions |= same(name, "sessions");
		stream |= same(name, "turn-stream") || same(name, "watch-state");
		connection->watch_tasks |= same(name, "watch-tasks");
		connection->task_replay |= same(name, "task-replay");
		connection->history_page |= history_requested && same(name, "history-page");
		connection->overview |= observer && observer->next_session && same(name, DSK_WORKSPACE_CAP);
		connection->pin_supported |= observer && observer->pinned_task && same(name, DSK_PIN_CAP);
		connection->session_pin_supported |= observer && observer->pinned_task && same(name, DSK_SESSION_PIN_CAP);
	}
	int valid = aik_json_typeof(version) == AIK_JSON_INT &&
		aik_json_int(version) == 0 && aik_json_typeof(line) == AIK_JSON_INT &&
		aik_json_int(line) == DSK_LINE_LIMIT && aik_json_typeof(uid) == AIK_JSON_INT &&
		aik_json_int(uid) == (long long)getuid() && sessions && stream;

	aik_json_free(message);
	if (!valid)
		fputs("hello: expected same-user v0 session and stream capabilities\n", stderr);
	return valid;
}

/* Render visible text without terminal escapes or directional controls. */
static void print_visible(const char *label, const char *text, size_t limit)
{
	mbstate_t state = {0};
	size_t size = text ? strlen(text) : 0;

	fputs(label, stdout);
	for (size_t count = 0; size && count < limit; ++count) {
		wchar_t value;
		size_t consumed = mbrtowc(&value, text, size, &state);

		if (consumed == (size_t)-1 || consumed == (size_t)-2) {
			state = (mbstate_t){0};
			consumed = 1;
			value = L'?';
			fputc('?', stdout);
		} else if (value < 0x20 || (value >= 0x7f && value <= 0x9f) ||
			   value == 0x61c || (value >= 0x200e && value <= 0x200f) ||
			   (value >= 0x2028 && value <= 0x202e) ||
			   (value >= 0x2066 && value <= 0x2069)) {
			fputc(' ', stdout);
		} else {
			fwrite(text, 1, consumed, stdout);
		}
		text += consumed;
		size -= consumed;
	}
	if (size)
		fputs("...", stdout);
	fputc('\n', stdout);
}

static void print_line(const char *label, const char *text)
{
	print_visible(label, text, 160);
}

static void describe_task(const aik_json *task)
{
	const char *id = field(task, "task_id");
	const char *title = field(task, "title");

	print_line("Agent task: ", field(task, "state"));
	if (id)
		print_line("  Task ID: ", id);
	if (title && *title)
		print_line("  Task title: ", title);
}

static int workspace_text(const aik_json *object, const char *key, size_t max, int required)
{
	const char *value = field(object, key);

	return value && (!required || *value) && strlen(value) <= max;
}

static int valid_overview(const aik_json *body, const char *sid)
{
	const aik_json *sessions = aik_json_get(body, "sessions");
	const size_t count = aik_json_count(sessions);

	if (aik_json_typeof(sessions) != AIK_JSON_ARR || !count ||
	    count > DSK_WORKSPACE_SESSIONS ||
	    aik_json_typeof(aik_json_get(body, "truncated")) != AIK_JSON_BOOL ||
	    !same(field(aik_json_at(sessions, 0), "sid"), sid))
		return 0;
	for (size_t i = 0; i < count; ++i) {
		const aik_json *session = aik_json_at(sessions, i);
		const char *id = field(session, "sid");
		const aik_json *tasks = aik_json_get(session, "tasks");

		if (!dsk_wire_session_id(id) || !workspace_text(session, "title", 127, 0) ||
		    !workspace_text(session, "status", 15, 1) ||
		    aik_json_typeof(tasks) != AIK_JSON_ARR || aik_json_count(tasks) > DSK_WORKSPACE_TASKS ||
		    aik_json_typeof(aik_json_get(session, "tasks_truncated")) != AIK_JSON_BOOL)
			return 0;
		for (size_t previous = 0; previous < i; ++previous)
			if (same(field(aik_json_at(sessions, previous), "sid"), id))
				return 0;
		for (size_t j = 0; j < aik_json_count(tasks); ++j) {
			const aik_json *task = aik_json_at(tasks, j);

			if (!workspace_text(task, "task_id", 64, 1) ||
			    !workspace_text(task, "title", 159, 0) ||
			    !workspace_text(task, "state", 15, 1))
				return 0;
		}
	}
	return 1;
}

static const char *message_text(const aik_json *item, const char *sid);

static int show_pin_event(const struct connection *connection, const aik_json *body)
{
	const char *sid = field(body, "task_sid"), *task = field(body, "task_id");
	const aik_json *available = aik_json_get(body, "available");

	if (!dsk_wire_session_id(sid) || !task ||
	    (!dsk_wire_task_id(task) && (*task || !connection->session_pin_supported)) ||
	    aik_json_typeof(available) != AIK_JSON_BOOL)
		return 0;
	if (!same(sid, connection->pin_sid) || !same(task, connection->pin_task))
		return 1;
	if (aik_json_bool(available) && (!workspace_text(body, "title", 159, 0) ||
	    !workspace_text(body, "state", 15, 1)))
		return 0;
	if (!*task && aik_json_bool(available)) {
		const aik_json *items = aik_json_get(body, "items");

		if (aik_json_typeof(items) != AIK_JSON_ARR || aik_json_count(items) > DSK_SESSION_PIN_MESSAGES)
			return 0;
		for (size_t i = 0; i < aik_json_count(items); ++i)
			if (!message_text(aik_json_at(items, i), sid))
				return 0;
	}
	return observe(connection, DSK_VIEW_PINNED_TASK, body, 0) == 0;
}

static int show_event(const struct connection *connection,
		      const aik_json *message, const char *sid,
		      const char *sub, uint64_t *high_water, struct task_history *history)
{
	const char *name = field(message, "event");
	const aik_json *body = aik_json_get(message, "body");
	uint64_t next;

	if (!name || !same(field(message, "sub"), sub))
		return 1;
	if (!dsk_wire_sequence(field(message, "seq"), &next))
		return 0;
	if (same(name, "stream.gap")) {
		fputs("Stream requires a fresh snapshot. Reopen the preview.\n", stderr);
		return 0;
	}
	if (next <= *high_water)
		return 1;
	*high_water = next;
	if (!same(field(body, "sid"), sid))
		return 1;
	if (same(name, DSK_PIN_METHOD) && connection->pin_supported)
		return show_pin_event(connection, body);
	if (same(name, "workspace.snapshot") && connection->overview)
		return valid_overview(body, sid) && observe(connection, DSK_VIEW_OVERVIEW, body, 0) == 0;
	if (same(name, "task.activity") && history) {
		uint64_t cursor;
		const char *id = field(body, "task_id");
		const char *kind = field(body, "kind");

		if (!id || !*id || !kind || !*kind ||
		    !dsk_wire_sequence(field(body, "task_event_cursor"), &cursor) ||
		    !cursor || cursor > LLONG_MAX)
			return 0;
		if (cursor > history->cursor) {
			print_line("Task activity: ", kind);
			print_line("  Task ID: ", id);
			history->cursor = cursor;
		}
	} else if (same(name, "session.state")) {
		print_line("Session status: ", field(body, "status"));
		return observe(connection, DSK_VIEW_STATE, body, 0) == 0;
	} else if (same(name, "task.changed")) {
		describe_task(body);
		return observe(connection, DSK_VIEW_TASK_CHANGED, body, 0) == 0;
	} else if (same(name, "turn.started"))
		print_line("Turn started: ", field(body, "turn_id"));
	else if (same(name, "turn.finished"))
		print_line("Turn finished: ", field(body, "state"));
	else if (same(name, "notice"))
		print_line("Notice: ", field(body, "text"));
	return 1;
}

static int show_initial_tasks(struct connection *connection, const char *sid)
{
	char params[160];
	aik_json *message;
	const aik_json *result, *items;

	snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"limit\":50}", sid);
	message = request(connection, "3", "task.list", params);
	result = aik_json_get(message, "result");
	items = aik_json_get(result, "items");
	if (aik_json_typeof(items) != AIK_JSON_ARR) {
		aik_json_free(message);
		return 0;
	}
	printf("Recent tasks: %zu\n", aik_json_count(items));
	for (size_t i = 0; i < aik_json_count(items); ++i) {
		const aik_json *task = aik_json_at(items, i);
		if (same(field(task, "sid"), sid))
			describe_task(task);
	}
	if (aik_json_bool(aik_json_get(result, "truncated")))
		puts("Task list is limited to recent entries.");
	int rc = observe(connection, DSK_VIEW_TASKS, items, 0);
	aik_json_free(message);
	return rc == 0;
}

static int accept_task_history(const aik_json *result, struct task_history *history)
{
	const char *database = field(result, "task_db_id");
	uint64_t cursor;
	size_t size = database ? strlen(database) : 0;

	if (!size || size >= sizeof(history->database) ||
	    strspn(database, "0123456789abcdef:") != size ||
	    !dsk_wire_sequence(field(result, "task_event_cursor"), &cursor) ||
	    cursor > LLONG_MAX)
		return 0;
	if (history->database[0])
		return same(database, history->database) && cursor == history->cursor;
	strcpy(history->database, database);
	history->cursor = cursor;
	return 1;
}

static int request_history(struct connection *connection, const char *sid,
			   struct history_ui *ui, int earlier)
{
	char params[192];

	if (earlier && !ui->next[0]) {
		puts("Beginning of history. Press r then Enter to reload.");
		return 0;
	}
	if (ui->ordinal == UINT64_MAX)
		return -1;
	snprintf(ui->request_id, sizeof(ui->request_id), DSK_HISTORY_REQUEST_PREFIX "%" PRIu64,
		 ++ui->ordinal);
	if (connection->observer) {
		size_t limit = connection->observer->history_limit;

		if (earlier)
			snprintf(params, sizeof(params),
				 "{\"sid\":\"%s\",\"limit\":%zu,\"before\":\"%s\"}", sid, limit, ui->next);
		else
			snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"limit\":%zu}", sid, limit);
	} else if (earlier) {
		snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"before\":\"%s\"}", sid, ui->next);
	} else {
		snprintf(params, sizeof(params), "{\"sid\":\"%s\"}", sid);
	}
	if (send_request(connection->fd, ui->request_id, "history.list", params))
		return -1;
	int64_t now = dsk_wire_monotonic_ms();

	if (now < 0)
		return -1;
	ui->deadline = now + 10000;
	ui->earlier = earlier;
	ui->pending = 1;
	return 0;
}

static const char *message_text(const aik_json *item, const char *sid)
{
	const aik_json *parts = aik_json_get(item, "parts");
	const aik_json *part = aik_json_at(parts, 0);
	const char *role = field(item, "role");
	const char *message = field(part, "text");

	if (!same(field(item, "sid"), sid) || !field(item, "mid") ||
	    (!same(role, "user") && !same(role, "assistant")) ||
	    aik_json_typeof(parts) != AIK_JSON_ARR || aik_json_count(parts) > 1)
		return NULL;
	if (aik_json_count(parts) == 0)
		return "";
	return same(field(part, "type"), "text") && message &&
		strlen(message) <= DSK_HISTORY_TEXT_BYTES ? message : NULL;
}

static int show_history_result(const struct connection *connection,
			       struct history_ui *ui, const char *sid,
			       const aik_json *message)
{
	const aik_json *error = aik_json_get(message, "error");
	const aik_json *result = aik_json_get(message, "result");
	const aik_json *items = aik_json_get(result, "items");
	const aik_json *next = aik_json_get(result, "next");
	const char *token = field(result, "next");
	size_t count = aik_json_count(items);
	uint64_t head;

	if (!ui->pending || !same(field(message, "id"), ui->request_id))
		return -1;
	ui->pending = 0;
	if (same(field(error, "code"), "E_CURSOR_STALE")) {
		ui->next[0] = 0;
		puts("History changed. Press r then Enter to reload.");
		return observe(connection, DSK_VIEW_HISTORY_STALE, NULL, 0);
	}
	if (error) {
		ui->next[0] = 0;
		fputs("History unavailable. Press r then Enter to retry, or reopen the preview.\n",
		      stderr);
		return observe(connection, DSK_VIEW_HISTORY_STALE, NULL, 0);
	}
	if (aik_json_typeof(items) != AIK_JSON_ARR || count > DSK_HISTORY_LIMIT ||
	    !dsk_wire_sequence(field(result, "snapshot_head"), &head) ||
	    (ui->earlier && head != ui->snapshot_head) ||
	    (token && (strlen(token) != DSK_HISTORY_TOKEN_SIZE - 1 ||
		       strspn(token, "0123456789abcdef") != DSK_HISTORY_TOKEN_SIZE - 1 ||
		       !count || same(token, ui->next))) ||
	    (!token && (!next || aik_json_typeof(next) != AIK_JSON_NULL)) ||
	    aik_json_typeof(aik_json_get(result, "truncated")) != AIK_JSON_BOOL)
		return -1;
	for (size_t i = 0; i < count; ++i)
		if (!message_text(aik_json_at(items, i), sid))
			return -1;

	printf("%s messages (%zu)\n", ui->earlier ? "Older" : "Recent", count);
	for (size_t i = 0; i < count; ++i) {
		const aik_json *item = aik_json_at(items, i);
		const char *body = message_text(item, sid);

		if (*body && !(connection->observer && connection->observer->input))
			print_visible(same(field(item, "role"), "user") ? "You: " : "AI: ",
				      body, DSK_HISTORY_TEXT_BYTES);
	}
	if (aik_json_bool(aik_json_get(result, "truncated")))
		puts("Some messages are shown as excerpts.");
	ui->snapshot_head = head;
	snprintf(ui->next, sizeof(ui->next), "%s", token ? token : "");
	puts(token ? "Press p then Enter for older messages, or r then Enter to reload." :
	     "Beginning of history. Press r then Enter to reload.");
	return observe(connection, DSK_VIEW_HISTORY, result, ui->earlier);
}

enum { PREVIEW_QUIT = 2, PREVIEW_SWITCH = 3 };

static int history_input(struct connection *connection, const char *sid,
			 struct history_ui *ui)
{
	const struct dsk_observer *observer = connection->observer;
	unsigned char bytes[128];
	ssize_t length = read(STDIN_FILENO, bytes, observer && observer->input ? sizeof(bytes) : 1);

	if (length < 0 && (errno == EINTR || errno == EAGAIN))
		return 0;
	if (length <= 0) {
		ui->input_open = 0;
		return 0;
	}
	if (connection->observer && connection->observer->input) {
		enum dsk_control action = observer->input(observer->context, bytes, (size_t)length);

		if (action == DSK_CONTROL_ERROR)
			return -1;
		if (action == DSK_CONTROL_QUIT)
			return PREVIEW_QUIT;
		if (action == DSK_CONTROL_SWITCH)
			return PREVIEW_SWITCH;
		if (connection->history_page &&
		    (action == DSK_CONTROL_OLDER || action == DSK_CONTROL_REFRESH))
			return request_history(connection, sid, ui, action == DSK_CONTROL_OLDER);
		return 0;
	}
	unsigned char key = bytes[0];

	if (key == '\n') {
		int command = ui->command;

		ui->command = 0;
		if (command == 'q')
			return PREVIEW_QUIT;
		if (command > 0 && connection->observer && connection->observer->key) {
			const struct dsk_observer *observer = connection->observer;
			enum dsk_control action = observer->key(observer->context, command);

			if (action == DSK_CONTROL_ERROR)
				return -1;
			if (action == DSK_CONTROL_QUIT)
				return PREVIEW_QUIT;
			if (action == DSK_CONTROL_SWITCH)
				return PREVIEW_SWITCH;
			command = action == DSK_CONTROL_OLDER ? 'p' :
				  action == DSK_CONTROL_REFRESH ? 'r' : 0;
		}
		if (connection->history_page && (command == 'p' || command == 'r'))
			return request_history(connection, sid, ui, command == 'p');
	} else {
		ui->command = ui->command == 0 && key > ' ' && key < 127 ? key : -1;
	}
	return 0;
}

static int sync_pin(struct connection *connection)
{
	const struct dsk_observer *observer = connection->observer;
	const char *sid, *task;
	char params[120] = "{}";

	if (!connection->pin_supported || connection->pin_pending)
		return 0;
	observer->pinned_task(observer->context, &sid, &task);
	if (*sid && !*task && !connection->session_pin_supported)
		sid = "";
	if (same(sid, connection->pin_sid) && same(task, connection->pin_task))
		return 0;
	if (*sid || *task) {
		if (!dsk_wire_session_id(sid) || (*task && !dsk_wire_task_id(task)))
			return -1;
		snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"task_id\":\"%s\"}", sid, task);
	}
	if (send_request(connection->fd, DSK_PIN_CAP, DSK_PIN_METHOD, params))
		return -1;
	strcpy(connection->pin_sid, sid);
	strcpy(connection->pin_task, task);
	connection->pin_pending = 1;
	return 0;
}

static int read_observation(struct connection *connection, const char *sid,
			    struct history_ui *ui, aik_json **event)
{
	const struct dsk_observer *observer = connection->observer;
	size_t extra = observer ? observer->control_count : 0;

	if (!connection->history_page && !extra && !(observer && observer->key))
		return dsk_wire_read(connection->fd, &connection->reader, -1, event);
	for (;;) {
		struct pollfd ready[2 + DSK_CONTROL_LIMIT] = {
			{ .fd = connection->fd, .events = POLLIN },
			{ .fd = ui->input_open && !ui->pending ? STDIN_FILENO : -1,
			  .events = POLLIN },
		};
		int buffered = memchr(connection->reader.bytes, '\n', connection->reader.used) != NULL ||
			connection->reader.used == sizeof(connection->reader.bytes);
		int rc, timeout = -1;

		if (sync_pin(connection))
			return DSK_INVALID;
		if (ui->refresh_after && !ui->pending) {
			ui->refresh_after = 0;
			if (request_history(connection, sid, ui, 0))
				return DSK_INVALID;
		}
		if (ui->pending) {
			int64_t now = dsk_wire_monotonic_ms();

			if (now < 0 || now >= ui->deadline) {
				fputs("History page request timed out.\n", stderr);
				return DSK_INVALID;
			}
			timeout = (int)(ui->deadline - now);
		}
		for (size_t i = 0; i < extra; ++i)
			ready[2 + i] = (struct pollfd){ .fd = observer->control_fds[i], .events = POLLIN };
		rc = poll(ready, 2 + extra, buffered ? 0 : timeout);

		if (rc < 0 && errno == EINTR)
			continue;
		if (rc < 0)
			return DSK_INVALID;
		if (!rc && !buffered)
			continue;
		for (size_t i = 0; i < extra; ++i) {
			enum dsk_control action;

			if (!ready[2 + i].revents)
				continue;
			action = observer->control(observer->context, i);
			if (action == DSK_CONTROL_ERROR)
				return DSK_INVALID;
			if (action == DSK_CONTROL_QUIT)
				return PREVIEW_QUIT;
			if (action == DSK_CONTROL_SWITCH)
				return PREVIEW_SWITCH;
			if (connection->history_page && action == DSK_CONTROL_REFRESH && ui->pending) {
				ui->refresh_after = 1;
			} else if (!ui->pending && connection->history_page &&
				   (action == DSK_CONTROL_OLDER || action == DSK_CONTROL_REFRESH) &&
				   request_history(connection, sid, ui, action == DSK_CONTROL_OLDER)) {
				return DSK_INVALID;
			}
		}
		if (ready[1].revents && !ui->pending) {
			rc = history_input(connection, sid, ui);
			if (rc == PREVIEW_QUIT || rc == PREVIEW_SWITCH)
				return rc;
			if (rc)
				return DSK_INVALID;
		}
		if (buffered || ready[0].revents) {
			rc = dsk_wire_read(connection->fd, &connection->reader, 250, event);
			if (rc != DSK_TIMEOUT)
				return rc;
		}
	}
}

static int watch(struct connection *connection, const char *sid,
		 struct task_history *history, int history_requested)
{
	char params[192];
	aik_json *message, *event;
	const aik_json *result, *session;
	const char *sub;
	uint64_t high_water;
	int frame;
	struct history_ui history_ui = { .input_open = 1 };

	if (!hello(connection, history_requested))
		return 1;
	if (history->database[0] && !connection->task_replay) {
		fputs("Task history replay is unavailable on this connection.\n", stderr);
		return 1;
	}
	snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"mode\":\"watch\"}", sid);
	message = request(connection, "2", "session.open", params);
	session = aik_json_get(aik_json_get(message, "result"), "session");
	if (!same(field(session, "sid"), sid)) {
		aik_json_free(message);
		fputs("session.open: response did not identify the requested session\n", stderr);
		return 1;
	}
	connection->session_opened = 1;
	puts("AIKernel | Read-only desktop preview");
	print_line("Session: ", field(session, "title"));
	print_line("Status: ", field(session, "status"));
	int opened = observe(connection, DSK_VIEW_SESSION, session, 0);
	aik_json_free(message);
	if (opened)
		return 1;

	if (connection->watch_tasks && !show_initial_tasks(connection, sid))
		return 1;
	if (connection->task_replay && history->database[0])
		snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"after_task_event\":\"%" PRIu64
			 "\",\"task_db_id\":\"%s\"}", sid, history->cursor, history->database);
	else
		snprintf(params, sizeof(params), "{\"sid\":\"%s\"}", sid);
	message = request(connection, connection->watch_tasks ? "4" : "3", "subscribe", params);
	result = aik_json_get(message, "result");
	sub = field(result, "sub");
	if (!sub || !*sub || !dsk_wire_sequence(field(result, "seq"), &high_water) ||
	    (connection->task_replay && !accept_task_history(result, history))) {
		aik_json_free(message);
		fputs("subscribe: invalid stream cursor\n", stderr);
		return 1;
	}
	if (connection->task_replay && connection->history_page &&
	    connection->observer && connection->observer->input &&
	    observe(connection, DSK_VIEW_SOURCE, result, 0)) {
		aik_json_free(message);
		return 1;
	}
	puts("Listening for session events. Ctrl+C to exit.");
	if (history_requested && !connection->history_page) {
		fputs("History paging is unavailable on this connection.\n", stderr);
		if (observe(connection, DSK_VIEW_HISTORY_UNAVAILABLE, NULL, 0)) {
			aik_json_free(message);
			return 1;
		}
	}
	if (connection->history_page && request_history(connection, sid, &history_ui, 0)) {
		aik_json_free(message);
		return 1;
	}
	while ((frame = read_observation(connection, sid, &history_ui, &event)) == DSK_FRAME) {
		int next;

		if (connection->pin_supported && same(field(event, "id"), DSK_PIN_CAP)) {
			next = connection->pin_pending && aik_json_typeof(aik_json_get(event, "result")) == AIK_JSON_OBJ;
			connection->pin_pending = 0;
		} else if (connection->history_page && aik_json_get(event, "id"))
			next = show_history_result(connection, &history_ui, sid, event) == 0;
		else
			next = show_event(connection, event, sid, sub, &high_water,
					  connection->task_replay ? history : NULL);
		aik_json_free(event);
		if (!next) {
			frame = -1;
			break;
		}
	}
	aik_json_free(message);
	if (frame == PREVIEW_QUIT || frame == PREVIEW_SWITCH)
		return frame;
	if (frame < 0) {
		fputs("Session event stream stopped before it could be read safely.\n", stderr);
		return 1;
	}
	puts("Session event stream disconnected.");
	return 0;
}

enum { SOCKET_RETRY = -2 };

static int connect_local(const char *path, int quiet_retry)
{
	struct sockaddr_un address = { .sun_family = AF_UNIX };
	struct ucred peer;
	socklen_t length = sizeof(peer);
	int fd;

	if (path[0] != '/' || strlen(path) >= sizeof(address.sun_path)) {
		fputs("Provide an absolute local socket path.\n", stderr);
		return -1;
	}
	strcpy(address.sun_path, path);
	fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0) {
		perror("socket");
		return -1;
	}
	if (connect(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		int reason = errno;

		if (!quiet_retry || (reason != ENOENT && reason != ECONNREFUSED))
			perror("connect");
		close(fd);
		return reason == ENOENT || reason == ECONNREFUSED ? SOCKET_RETRY : -1;
	}
	if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &length) < 0 ||
	    length != sizeof(peer) || peer.uid != getuid()) {
		fputs("Preview requires a service process running as the current user.\n", stderr);
		close(fd);
		return -1;
	}
	return fd;
}

static int default_socket(char *path, size_t capacity)
{
	const char *runtime = getenv("XDG_RUNTIME_DIR");
	struct stat info;
	int length;

	if (!runtime || runtime[0] != '/' || lstat(runtime, &info) ||
	    !S_ISDIR(info.st_mode) || info.st_uid != getuid() ||
	    (info.st_mode & 077) || getuid() != geteuid())
		return 0;
	length = snprintf(path, capacity, "%s/aikernel/occ-watch.sock", runtime);
	return length >= 0 && (size_t)length < capacity;
}

static void wait_before_retry(int milliseconds)
{
	struct timespec delay = {
		.tv_sec = milliseconds / 1000,
		.tv_nsec = (milliseconds % 1000) * 1000000L
	};

	while (nanosleep(&delay, &delay) && errno == EINTR)
		;
}

int dsk_preview_run(int argc, char **argv, int first,
		    const struct dsk_observer *observer)
{
	const char *alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
			       "0123456789._:-";
	char default_path[sizeof(((struct sockaddr_un *)0)->sun_path)];
	const char *path, *initial;
	char sid[65], fallback[65] = "";
	struct task_history fallback_history = {0};
	int follow = 0, history_requested = observer != NULL;
	int retry_delay = 250, announced = 0;
	struct task_history history = {0};

	while (first < argc) {
		if (!follow && !strcmp(argv[first], "--follow"))
			follow = 1;
		else if (!history_requested && !strcmp(argv[first], "--history"))
			history_requested = 1;
		else
			break;
		++first;
	}
	int arguments = argc - first;

	if (arguments < 1 || arguments > 2 ||
	    (observer && (observer->control_count > DSK_CONTROL_LIMIT ||
	     (observer->control_count && !observer->control))))
		goto usage;
	initial = argv[argc - 1];
	if (!initial[0] || strlen(initial) > 64 || strspn(initial, alphabet) != strlen(initial))
		goto usage;
	strcpy(sid, initial);
	if (observer && observer->open_connection) {
		if (arguments != 1)
			goto usage;
		path = NULL;
	} else if (arguments == 2) {
		path = argv[first];
	} else {
		if (!default_socket(default_path, sizeof(default_path))) {
			fputs("A private XDG_RUNTIME_DIR is needed for the default desktop socket.\n",
			      stderr);
			return 2;
		}
		path = default_path;
	}
	if (!setlocale(LC_CTYPE, "C.UTF-8")) {
		fputs("Preview requires a UTF-8 locale.\n", stderr);
		return 1;
	}
	setvbuf(stdout, NULL, _IOLBF, 0);
	for (;;) {
		struct connection connection = { .observer = observer };

		connection.fd = path ? connect_local(path, follow) :
			observer->open_connection(observer->context);
		int status = 1;

		if (connection.fd >= 0) {
			status = watch(&connection, sid, &history, history_requested);
			close(connection.fd);
		}
		if (status == PREVIEW_QUIT)
			return 0;
		if (status == PREVIEW_SWITCH) {
			const char *chosen = connection.overview ? observer->next_session(observer->context) : NULL;

			if (!dsk_wire_session_id(chosen) || same(chosen, sid))
				return 1;
			strcpy(fallback, sid);
			strcpy(sid, chosen);
			fallback_history = history;
			history = (struct task_history){0};
			continue;
		}
		if (fallback[0] && !connection.session_opened) {
			if (observe(&connection, DSK_VIEW_SWITCH_FAILED, NULL, 0))
				return 1;
			strcpy(sid, fallback);
			fallback[0] = 0;
			history = fallback_history;
			continue;
		}
		if (connection.fd >= 0) {
			if (observe(&connection, DSK_VIEW_DISCONNECTED, NULL, 0))
				return 1;
			if (status || !follow)
				return status;
			retry_delay = 250;
			announced = 0;
			fallback[0] = 0;
		} else if (!follow || connection.fd != SOCKET_RETRY) {
			return 1;
		}
		if (!announced) {
			puts("Waiting to reconnect and load a fresh snapshot.");
			announced = 1;
		}
		wait_before_retry(retry_delay);
		if (retry_delay < 2000)
			retry_delay *= 2;
	}
usage:
	fprintf(stderr, "Usage: %s [--follow] [--history] [/absolute/socket/path] session-id\n", argv[0]);
	return 2;
}

#ifndef AIK_DESKTOP_GRAPHICS
int main(int argc, char **argv)
{
	return dsk_preview_run(argc, argv, 1, NULL);
}
#endif
