/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "ime_process.h"
#include "chat_process.h"

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int ime_process_start(struct ime_process *p, const char *binary)
{
	char *const argv[] = { (char *)binary, "--desktop", NULL };
	int endpoints[2];
	int rc = -1;

	if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, endpoints))
		return -1;
	if (endpoints[0] >= 3 && endpoints[1] >= 3 &&
	    !desktop_spawn_socket(endpoints[1], endpoints[0], &p->pid, argv)) {
		p->fd = endpoints[0];
		rc = 0;
	}
	if (rc)
		close(endpoints[0]);
	close(endpoints[1]);
	return rc;
}

static int64_t monotonic_ms(void)
{
	struct timespec now;

	if (clock_gettime(CLOCK_MONOTONIC, &now))
		return 0;
	return (int64_t)now.tv_sec * 1000 + (int64_t)(now.tv_nsec / 1000000);
}

int ime_process_receive(const struct ime_process *p, struct aik_ime_reply *reply)
{
	ssize_t n;

	if (!p || p->fd < 0 || !reply)
		return -1;
	do {
		n = recv(p->fd, reply, sizeof(*reply), MSG_DONTWAIT | MSG_TRUNC);
	} while (n < 0 && errno == EINTR);
	if (n != sizeof(*reply) || reply->version != AIK_IME_VERSION ||
	    reply->consumed > 1 || reply->composing > 1 || reply->more > 1 ||
	    reply->count > AIK_IME_CANDIDATES ||
	    (reply->count && reply->selected >= reply->count) ||
	    !memchr(reply->preedit, 0, sizeof(reply->preedit)) ||
	    !memchr(reply->commit, 0, sizeof(reply->commit)))
		return -1;
	for (size_t i = 0; i < reply->count; ++i)
		if (!memchr(reply->candidate[i], 0, sizeof(reply->candidate[i])))
			return -1;
	if (!reply->count)
		reply->selected = 0;
	return 0;
}

int ime_process_key(const struct ime_process *p, unsigned key, struct aik_ime_reply *reply)
{
	const struct aik_ime_request request = { AIK_IME_VERSION, key };
	struct pollfd ready;
	ssize_t sent;
	int64_t deadline;

	if (!p || p->fd < 0 || !reply)
		return -1;
	do {
		sent = send(p->fd, &request, sizeof(request), MSG_DONTWAIT | MSG_NOSIGNAL);
	} while (sent < 0 && errno == EINTR);
	if (sent != sizeof(request))
		return -1;
	ready = (struct pollfd){ .fd = p->fd, .events = POLLIN };
	deadline = monotonic_ms() + 120;
	for (;;) {
		int64_t remaining = deadline - monotonic_ms();
		int rc = poll(&ready, 1, remaining > 0 ? (int)remaining : 0);

		if (rc < 0 && errno == EINTR)
			continue;
		if (rc != 1 || !(ready.revents & POLLIN))
			return -1;
		break;
	}
	return ime_process_receive(p, reply);
}

int ime_process_reset(const struct ime_process *p, struct aik_ime_reply *reply)
{
	struct aik_ime_reply ignored;
	struct aik_ime_reply *out = reply ? reply : &ignored;

	memset(out, 0, sizeof(*out));
	if (!p || p->fd < 0)
		return 0;
	return ime_process_key(p, AIK_IME_RESET, out);
}

int ime_reply_is_composing(const struct aik_ime_reply *reply)
{
	return reply && reply->composing && (reply->preedit[0] || reply->count);
}

const char *ime_reply_preedit(const struct aik_ime_reply *reply)
{
	return reply && reply->composing && reply->preedit[0] ? reply->preedit : "";
}

void ime_process_close(struct ime_process *p)
{
	if (p->fd >= 0)
		close(p->fd);
	p->fd = -1;
	if (p->pid <= 0)
		return;
	for (int i = 0; i < 10; ++i) {
		pid_t rc = waitpid(p->pid, NULL, WNOHANG);

		if (rc == p->pid || (rc < 0 && errno == ECHILD)) {
			p->pid = -1;
			return;
		}
		nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
	}
	kill(p->pid, SIGKILL);
	while (waitpid(p->pid, NULL, 0) < 0 && errno == EINTR)
		;
	p->pid = -1;
}
