/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "x11_process.h"
#include "chat_process.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int x11_process_start(struct x11_process *p, const char *worker, const char *server,
		      const struct app_item *item)
{
	static const char *const keep[] = {
		"HOME", "USER", "LOGNAME", "LANG", "LANGUAGE", "LC_ALL", "LC_CTYPE",
		"XDG_RUNTIME_DIR", "XDG_DATA_HOME", "XDG_DATA_DIRS", "XDG_CONFIG_HOME",
		"XDG_CACHE_HOME", "XDG_CURRENT_DESKTOP",
	};
	char stamp[APP_STAMP_BYTES];
	char *const argv[] = { (char *)worker, item ? "desktop" : "clock",
		(char *)(server ? server : "/usr/bin/Xvfb"), item ? (char *)item->id : NULL, stamp, NULL };
	char *environment[sizeof(keep) / sizeof(keep[0]) + 2] = { AIK_X11_INPUT_ENV "=1" };
	size_t count = 1;
	int endpoints[2], result = -1;
	pid_t pid;

	if (p->pid > 0 || (item && app_catalog_stamp(item, stamp)))
		return -1;
	for (size_t i = 0; item && i < sizeof(keep) / sizeof(keep[0]); ++i) {
		const char *value = getenv(keep[i]);

		if (value) {
			if (asprintf(&environment[count], "%s=%s", keep[i], value) < 0)
				goto done;
			++count;
		}
	}
	if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, endpoints))
		goto done;
	if (endpoints[0] >= 3 && endpoints[1] >= 3 &&
	    !desktop_spawn_socket_env(endpoints[1], endpoints[0], &pid, argv, environment)) {
		p->fd = endpoints[0];
		p->pid = pid;
		result = 0;
	} else {
		close(endpoints[0]);
	}
	close(endpoints[1]);
done:
	while (count > 1)
		free(environment[--count]);
	return result;
}

static int frame_fd(struct msghdr *message)
{
	int fd = -1, count = 0;

	for (struct cmsghdr *entry = CMSG_FIRSTHDR(message); entry; entry = CMSG_NXTHDR(message, entry)) {
		if (entry->cmsg_level != SOL_SOCKET || entry->cmsg_type != SCM_RIGHTS ||
		    entry->cmsg_len < CMSG_LEN(0))
			continue;
		size_t bytes = entry->cmsg_len - CMSG_LEN(0);

		for (size_t i = 0; i + sizeof(int) <= bytes; i += sizeof(int)) {
			int received;

			memcpy(&received, CMSG_DATA(entry) + i, sizeof(received));
			if (!count++)
				fd = received;
			else
				close(received);
		}
	}
	if (count == 1)
		return fd;
	if (fd >= 0)
		close(fd);
	return -1;
}

int x11_process_frame(struct x11_process *p)
{
	const int required = F_SEAL_WRITE | F_SEAL_GROW | F_SEAL_SHRINK | F_SEAL_SEAL;
	struct aik_x11_message update = {0};
	struct iovec iov = { &update, sizeof(update) };
	union {
		struct cmsghdr align;
		char data[CMSG_SPACE(4 * sizeof(int))];
	} control = {0};
	struct msghdr message = { .msg_iov = &iov, .msg_iovlen = 1,
		.msg_control = control.data, .msg_controllen = sizeof(control.data) };
	struct stat info;
	ssize_t n = recvmsg(p->fd, &message, MSG_DONTWAIT | MSG_CMSG_CLOEXEC);

	if (n < 0)
		return errno == EAGAIN || errno == EINTR ? 0 : -1;
	int fd = frame_fd(&message);

	if (fd < 0)
		return -1;
	int seals = fcntl(fd, F_GET_SEALS);
	void *mapped = MAP_FAILED;

	if (n == sizeof(update) && !(message.msg_flags & (MSG_TRUNC | MSG_CTRUNC)) &&
	    update.version == AIK_X11_VERSION &&
	    (update.event == AIK_X11_FRAME || update.event == AIK_X11_FRAME_INPUT) &&
	    update.x == AIK_X11_WIDTH && update.y == AIK_X11_HEIGHT &&
	    seals >= 0 && (seals & required) == required && !fstat(fd, &info) &&
	    S_ISREG(info.st_mode) && info.st_size == AIK_X11_BYTES)
		mapped = mmap(NULL, AIK_X11_BYTES, PROT_READ, MAP_SHARED, fd, 0);
	close(fd);
	if (mapped == MAP_FAILED)
		return -1;
	if (p->pixels)
		munmap((void *)p->pixels, AIK_X11_BYTES);
	p->pixels = mapped;
	p->extended_input = update.event == AIK_X11_FRAME_INPUT;
	return 1;
}

static int send_input(const struct x11_process *p, enum aik_x11_event event, unsigned x, unsigned y)
{
	const struct aik_x11_message message = { AIK_X11_VERSION, event, x, y };

	return p->fd >= 0 && send(p->fd, &message, sizeof(message), MSG_DONTWAIT | MSG_NOSIGNAL) == sizeof(message) ? 0 : -1;
}

void x11_process_release(struct x11_process *p)
{
	if (p->extended_input)
		p->release_pending = send_input(p, AIK_X11_RELEASE, 0, 0) != 0;
}

int x11_process_input(struct x11_process *p, enum aik_x11_event event, unsigned x, unsigned y)
{
	if (p->release_pending) {
		x11_process_release(p);
		if (p->release_pending)
			return -1;
	}
	return send_input(p, event, x, y);
}

int x11_process_pointer(struct x11_process *p, unsigned x, unsigned y, unsigned buttons)
{
	return x11_process_input(p, AIK_X11_POINTER, x | (buttons << AIK_X11_BUTTON_SHIFT), y);
}

void x11_process_close(struct x11_process *p)
{
	if (p->fd >= 0)
		close(p->fd);
	if (p->pixels)
		munmap((void *)p->pixels, AIK_X11_BYTES);
	if (p->pid > 0) {
		int waited = 0;

		/* Closing the channel lets the supervisor reap both clients first. */
		for (int i = 0; i < 220 && !waited; ++i) {
			if (i == 35)
				kill(p->pid, SIGTERM);
			pid_t child = waitpid(p->pid, NULL, WNOHANG);

			waited = child == p->pid || (child < 0 && errno != EINTR);
			if (!waited)
				nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
		}
		if (!waited) {
			kill(p->pid, SIGKILL);
			while (waitpid(p->pid, NULL, 0) < 0 && errno == EINTR)
				;
		}
	}
	*p = (struct x11_process){ .fd = -1, .pid = -1 };
}
