/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "wire.h"

#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

int64_t dsk_wire_monotonic_ms(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return -1;
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int wait_ready(int fd, short events, int64_t deadline)
{
	struct pollfd poll_fd = { .fd = fd, .events = events };
	int rc;

	do {
		int timeout = -1;
		if (deadline >= 0) {
			int64_t now = dsk_wire_monotonic_ms();
			if (now < 0)
				return DSK_INVALID;
			if (now >= deadline)
				return DSK_TIMEOUT;
			timeout = (int)(deadline - now);
		}
		rc = poll(&poll_fd, 1, timeout);
	} while (rc < 0 && errno == EINTR);
	if (rc == 0)
		return DSK_TIMEOUT;
	if (rc < 0)
		return DSK_INVALID;
	return DSK_FRAME;
}

int dsk_wire_read(int fd, struct dsk_reader *reader, int timeout_ms,
		  aik_json **message)
{
	int64_t now = dsk_wire_monotonic_ms();
	int64_t deadline = timeout_ms >= 0 ? now + timeout_ms : -1;

	*message = NULL;
	if (now < 0)
		return DSK_INVALID;
	for (;;) {
		const char *lf = memchr(reader->bytes, '\n', reader->used);
		if (lf) {
			size_t length = (size_t)(lf - reader->bytes);
			size_t tail = reader->used - length - 1;
			*message = aik_json_parse_strict_object(reader->bytes, length, NULL, 0);
			memmove(reader->bytes, lf + 1, tail);
			reader->used = tail;
			return *message ? DSK_FRAME : DSK_INVALID;
		}
		if (reader->used == sizeof(reader->bytes))
			return DSK_INVALID;
		int ready = wait_ready(fd, POLLIN, deadline);
		if (ready != DSK_FRAME)
			return ready;
		ssize_t count = recv(fd, reader->bytes + reader->used,
				     sizeof(reader->bytes) - reader->used,
				     MSG_DONTWAIT);
		if (count == 0)
			return reader->used ? DSK_INVALID : DSK_EOF;
		if (count < 0) {
			if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
				continue;
			return DSK_INVALID;
		}
		reader->used += (size_t)count;
	}
}

int dsk_wire_write(int fd, const char *bytes, size_t length)
{
	int64_t deadline = dsk_wire_monotonic_ms();

	if (deadline < 0)
		return -1;
	deadline += 5000;
	while (length) {
		if (wait_ready(fd, POLLOUT, deadline) != DSK_FRAME)
			return -1;
		ssize_t count = send(fd, bytes, length, MSG_NOSIGNAL | MSG_DONTWAIT);
		if (count < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
			continue;
		if (count <= 0)
			return -1;
		bytes += (size_t)count;
		length -= (size_t)count;
	}
	return 0;
}

int dsk_wire_sequence(const char *text, uint64_t *number)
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

static int resource_id(const char *id, const char *prefix)
{
	return id && strlen(id) == 36 && !strncmp(id, prefix, 4) &&
		strspn(id + 4, "0123456789abcdef") == 32;
}

int dsk_wire_session_id(const char *sid)
{
	return resource_id(sid, "ses_");
}

int dsk_wire_task_id(const char *id)
{
	return resource_id(id, "tsk_");
}
