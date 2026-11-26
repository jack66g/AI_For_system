/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "wire.h"

#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <wchar.h>

struct connection {
	int fd;
	struct dsk_reader reader;
	int watch_tasks;
};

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
		fprintf(stderr, "%s: request failed or response did not match\n", method);
		aik_json_free(message);
		return NULL;
	}
	return message;
}

static int hello(struct connection *connection)
{
	aik_json *message = request(connection, "1", "hello",
		"{\"versions\":[0],\"caps\":[\"sessions\",\"turn-stream\",\"watch-state\",\"watch-tasks\"],"
		"\"lang\":\"zh\",\"max_line\":65536}");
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
static void print_line(const char *label, const char *text)
{
	mbstate_t state = {0};
	size_t size = text ? strlen(text) : 0;

	fputs(label, stdout);
	for (size_t count = 0; size && count < 160; ++count) {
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

static int sequence(const char *text, uint64_t *number)
{
	uint64_t value = 0;

	if (!text || !*text)
		return 0;
	for (; *text; ++text) {
		unsigned int digit = (unsigned int)(*text - '0');

		if (digit > 9 || value > (UINT64_MAX - digit) / 10)
			return 0;
		value = value * 10 + digit;
	}
	*number = value;
	return 1;
}

static int show_event(const aik_json *message, const char *sid,
		      const char *sub, uint64_t *high_water)
{
	const char *name = field(message, "event");
	const aik_json *body = aik_json_get(message, "body");
	uint64_t next;

	if (!name || !same(field(message, "sub"), sub))
		return 1;
	if (!sequence(field(message, "seq"), &next))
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
	if (same(name, "session.state"))
		print_line("Session status: ", field(body, "status"));
	else if (same(name, "task.changed"))
		describe_task(body);
	else if (same(name, "turn.started"))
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
	aik_json_free(message);
	return 1;
}

static int watch(struct connection *connection, const char *sid)
{
	char params[160];
	aik_json *message, *event;
	const aik_json *result, *session;
	const char *sub;
	uint64_t high_water;
	int frame;

	if (!hello(connection))
		return 1;
	snprintf(params, sizeof(params), "{\"sid\":\"%s\",\"mode\":\"watch\"}", sid);
	message = request(connection, "2", "session.open", params);
	session = aik_json_get(aik_json_get(message, "result"), "session");
	if (!same(field(session, "sid"), sid)) {
		aik_json_free(message);
		fputs("session.open: response did not identify the requested session\n", stderr);
		return 1;
	}
	puts("AIKernel | Read-only desktop preview");
	print_line("Session: ", field(session, "title"));
	print_line("Status: ", field(session, "status"));
	aik_json_free(message);

	if (connection->watch_tasks && !show_initial_tasks(connection, sid))
		return 1;
	snprintf(params, sizeof(params), "{\"sid\":\"%s\"}", sid);
	message = request(connection, connection->watch_tasks ? "4" : "3", "subscribe", params);
	result = aik_json_get(message, "result");
	sub = field(result, "sub");
	if (!sub || !*sub || !sequence(field(result, "seq"), &high_water)) {
		aik_json_free(message);
		fputs("subscribe: invalid stream cursor\n", stderr);
		return 1;
	}
	puts("Listening for session events. Ctrl+C to exit.");
	while ((frame = dsk_wire_read(connection->fd, &connection->reader,
				      -1, &event)) == DSK_FRAME) {
		int next = show_event(event, sid, sub, &high_water);

		aik_json_free(event);
		if (!next) {
			frame = -1;
			break;
		}
	}
	aik_json_free(message);
	if (frame < 0) {
		fputs("Session event stream stopped before it could be read safely.\n", stderr);
		return 1;
	}
	puts("Session event stream disconnected.");
	return 0;
}

static int connect_local(const char *path)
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
		perror("connect");
		close(fd);
		return -1;
	}
	if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &length) < 0 ||
	    length != sizeof(peer) || peer.uid != getuid()) {
		fputs("Preview requires a service process running as the current user.\n", stderr);
		close(fd);
		return -1;
	}
	return fd;
}

int main(int argc, char **argv)
{
	struct connection connection = {0};
	const char *alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
			       "0123456789._:-";
	int status;

	if (argc != 3 || !argv[2][0] || strlen(argv[2]) > 64 ||
	    strspn(argv[2], alphabet) != strlen(argv[2])) {
		fprintf(stderr, "Usage: %s /absolute/socket/path session-id\n", argv[0]);
		return 2;
	}
	if (!setlocale(LC_CTYPE, "C.UTF-8")) {
		fputs("Preview requires a UTF-8 locale.\n", stderr);
		return 1;
	}
	setvbuf(stdout, NULL, _IOLBF, 0);
	connection.fd = connect_local(argv[1]);
	if (connection.fd < 0)
		return 1;
	status = watch(&connection, argv[2]);
	close(connection.fd);
	return status;
}
