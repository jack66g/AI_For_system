/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "chat_process.h"
#include "wire.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int desktop_spawn_socket_env(int child_fd, int parent_fd, pid_t *pid,
			     char *const argv[], char *const env[])
{
	posix_spawn_file_actions_t actions;
	posix_spawnattr_t attributes;
	sigset_t empty;
	int rc = -1;

	if (posix_spawn_file_actions_init(&actions))
		return -1;
	if (posix_spawnattr_init(&attributes))
		goto files;
	sigemptyset(&empty);
	if (posix_spawn_file_actions_addclose(&actions, parent_fd) ||
	    posix_spawn_file_actions_adddup2(&actions, child_fd, STDIN_FILENO) ||
	    posix_spawn_file_actions_adddup2(&actions, child_fd, STDOUT_FILENO) ||
	    posix_spawn_file_actions_addclose(&actions, child_fd) ||
	    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0) ||
	    posix_spawnattr_setsigmask(&attributes, &empty) ||
	    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK))
		goto done;
	rc = posix_spawn(pid, argv[0], &actions, &attributes, argv, env);
done:
	posix_spawnattr_destroy(&attributes);
files:
	posix_spawn_file_actions_destroy(&actions);
	return rc;
}

int desktop_spawn_socket(int child_fd, int parent_fd, pid_t *pid, char *const argv[])
{
	return desktop_spawn_socket_env(child_fd, parent_fd, pid, argv, environ);
}

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt)
{
	int endpoints[2], flags;
	const size_t size = strlen(prompt);
	char *const argv[] = {
		(char *)occ, "--desktop-chat", (char *)db, (char *)sid, (char *)source, NULL,
	};
	pid_t pid;

	if (p->pid > 0 || !source[0] || !size || size > AIK_CHAT_PROMPT_BYTES ||
	    socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, endpoints))
		return -1;
	flags = fcntl(endpoints[0], F_GETFL);
	if (endpoints[0] < 3 || endpoints[1] < 3 || flags < 0 ||
	    fcntl(endpoints[0], F_SETFL, flags | O_NONBLOCK) ||
	    dsk_wire_write(endpoints[0], prompt, size) ||
	    shutdown(endpoints[0], SHUT_WR) ||
	    desktop_spawn_socket(endpoints[1], endpoints[0], &pid, argv)) {
		close(endpoints[0]);
		close(endpoints[1]);
		return -1;
	}
	close(endpoints[1]);
	*p = (struct chat_process){ .fd = endpoints[0], .pid = pid };
	return 0;
}

static int process_frames(struct chat_process *p)
{
	size_t used = 0;

	while (p->used - used >= 3) {
		const unsigned char *frame = p->bytes + used;
		size_t size = ((size_t)frame[1] << 8) | frame[2];

		if ((frame[0] == AIK_CHAT_RESET && size) ||
		    (frame[0] == AIK_CHAT_TEXT && (!size || size > AIK_CHAT_CHUNK_BYTES)) ||
		    (frame[0] != AIK_CHAT_RESET && frame[0] != AIK_CHAT_TEXT))
			return -1;
		if (p->used - used < size + 3)
			break;
		if (frame[0] == AIK_CHAT_RESET) {
			p->live_size = 0;
		} else {
			size_t copy = size < CHAT_LIVE_BYTES - p->live_size ?
				size : CHAT_LIVE_BYTES - p->live_size;
			for (size_t i = 0; i < copy; ++i)
				p->live[p->live_size++] = frame[3 + i] ? (char)frame[3 + i] : ' ';
		}
		p->live[p->live_size] = 0;
		used += size + 3;
	}
	memmove(p->bytes, p->bytes + used, p->used - used);
	p->used -= used;
	return 0;
}

static void read_output(struct chat_process *p)
{
	for (int batch = 0; p->fd >= 0 && batch < 8; ++batch) {
		ssize_t read_size = read(p->fd, p->bytes + p->used, sizeof(p->bytes) - p->used);

		if (read_size > 0) {
			p->used += (size_t)read_size;
			if (!process_frames(p))
				continue;
			p->invalid = 1;
		} else if (read_size < 0 && (errno == EAGAIN || errno == EINTR)) {
			return;
		} else if (read_size < 0 || p->used) {
			p->invalid = 1;
		}
		close(p->fd);
		p->fd = -1;
		if (p->invalid)
			chat_process_stop(p);
	}
}

enum chat_result chat_process_update(struct chat_process *p)
{
	int status;
	pid_t waited;

	read_output(p);
	if (p->fd >= 0)
		return CHAT_ACTIVE;
	waited = waitpid(p->pid, &status, WNOHANG);
	if (!waited || (waited < 0 && errno == EINTR))
		return CHAT_ACTIVE;
	p->pid = -1;
	if (waited < 0 || !WIFEXITED(status) || p->invalid)
		return CHAT_FAILED;
	switch (WEXITSTATUS(status)) {
	case 0: return CHAT_COMPLETE;
	case 2: return CHAT_SOURCE_CHANGED;
	case AIK_CHAT_UNCONFIGURED: return CHAT_NO_MODEL;
	case AIK_CHAT_BUSY: return CHAT_SESSION_BUSY;
	case 130: return CHAT_STOPPED;
	default: return CHAT_FAILED;
	}
}

void chat_process_stop(struct chat_process *p)
{
	if (p->pid > 0 && !p->stopping) {
		p->stopping = 1;
		(void)kill(p->pid, SIGINT);
	}
}

void chat_process_close(struct chat_process *p)
{
	if (p->fd >= 0)
		close(p->fd);
	p->fd = -1;
	if (p->pid <= 0)
		return;
	chat_process_stop(p);
	for (int i = 0; i < 20; ++i) {
		pid_t rc = waitpid(p->pid, NULL, WNOHANG);

		if (rc == p->pid || (rc < 0 && errno == ECHILD)) {
			p->pid = -1;
			return;
		}
		struct timespec pause = { .tv_nsec = 50000000 };
		nanosleep(&pause, NULL);
	}
	(void)kill(p->pid, SIGTERM);
	while (waitpid(p->pid, NULL, 0) < 0 && errno == EINTR)
		;
	p->pid = -1;
}
