/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "store/store_json.h"

#include <errno.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <wchar.h>

#define LINE_LIMIT (64 * 1024)

struct connection {
	int fd;
	FILE *input;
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

/* Stop at the negotiated bound, including when a peer never sends LF. */
static int read_frame(FILE *input, aik_json **message)
{
	char line[LINE_LIMIT];
	size_t size = 0;
	int byte;

	*message = NULL;
	while ((byte = getc(input)) != EOF && byte != '\n') {
		if (byte == '\0' || size == sizeof(line))
			return -1;
		line[size++] = (char)byte;
	}
	if (byte == EOF)
		return size || ferror(input) ? -1 : 0;
	*message = aik_json_parse(line, size, NULL, 0);
	if (aik_json_typeof(*message) != AIK_JSON_OBJ) {
		aik_json_free(*message);
		*message = NULL;
		return -1;
	}
	return 1;
}

static int send_request(int fd, const char *id, const char *method,
			const char *params)
{
	char line[512];
	int length = snprintf(line, sizeof(line),
		"{\"id\":\"%s\",\"method\":\"%s\",\"params\":%s}\n",
		id, method, params);
	size_t position = 0;

	if (length < 0 || (size_t)length >= sizeof(line))
		return -1;
	while (position < (size_t)length) {
		ssize_t written = send(fd, line + position, (size_t)length - position,
				       MSG_NOSIGNAL);

		if (written < 0 && errno == EINTR)
			continue;
		if (written <= 0)
			return -1;
		position += (size_t)written;
	}
	return 0;
}

static aik_json *request(struct connection *connection, const char *id,
			 const char *method, const char *params)
{
	aik_json *message = NULL;

	if (send_request(connection->fd, id, method, params) ||
	    read_frame(connection->input, &message) != 1 ||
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
		"{\"versions\":[0],\"caps\":[\"sessions\",\"turn-stream\"],"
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
		stream |= same(name, "turn-stream");
	}
	int valid = aik_json_typeof(version) == AIK_JSON_INT &&
		aik_json_int(version) == 0 && aik_json_typeof(line) == AIK_JSON_INT &&
		aik_json_int(line) == LINE_LIMIT && aik_json_typeof(uid) == AIK_JSON_INT &&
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
		print_line("Agent task: ", field(body, "state"));
	else if (same(name, "turn.started"))
		print_line("Turn started: ", field(body, "turn_id"));
	else if (same(name, "turn.finished"))
		print_line("Turn finished: ", field(body, "state"));
	else if (same(name, "notice"))
		print_line("Notice: ", field(body, "text"));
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

	snprintf(params, sizeof(params), "{\"sid\":\"%s\"}", sid);
	message = request(connection, "3", "subscribe", params);
	result = aik_json_get(message, "result");
	sub = field(result, "sub");
	if (!sub || !*sub || !sequence(field(result, "seq"), &high_water)) {
		aik_json_free(message);
		fputs("subscribe: invalid stream cursor\n", stderr);
		return 1;
	}
	puts("Listening for session events. Ctrl+C to exit.");
	while ((frame = read_frame(connection->input, &event)) == 1) {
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
	struct connection connection;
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
	connection.input = fdopen(connection.fd, "r");
	if (!connection.input) {
		perror("fdopen");
		close(connection.fd);
		return 1;
	}
	status = watch(&connection, argv[2]);
	fclose(connection.input);
	return status;
}
