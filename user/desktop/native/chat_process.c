/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "chat_process.h"
#include "wire.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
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

static int write_interactive(int fd, unsigned char opcode, const char *text, size_t size)
{
	char frame[AIK_CHAT_PROMPT_BYTES + 3];

	if (size > AIK_CHAT_PROMPT_BYTES)
		return -1;
	frame[0] = opcode;
	frame[1] = (unsigned char)(size >> 8);
	frame[2] = (unsigned char)size;
	memcpy(frame + 3, text, size);
	return dsk_wire_write(fd, frame, size + 3);
}

static int spawn_chat(int child, int parent, pid_t *pid, char *const argv[], int interactive)
{
	static const char *const skip[] = {
		"OCC_DESKTOP_CONFIRM=", "OCC_DESKTOP_EVENTS=", "OCC_DESKTOP_SES_ALLOW=",
		"OCC_DESKTOP_CONFIRM_TIMEOUT_MS=",
	};
	size_t count = 0, used = 0;

	while (environ[count])
		++count;
	char **env = calloc(count + 3, sizeof(*env));

	if (!env)
		return -1;
	for (size_t i = 0; i < count; ++i) {
		size_t k;

		for (k = 0; k < sizeof(skip) / sizeof(skip[0]); ++k)
			if (!strncmp(environ[i], skip[k], strlen(skip[k])))
				break;
		if (k == sizeof(skip) / sizeof(skip[0]))
			env[used++] = environ[i];
	}
	if (interactive) {
		env[used++] = "OCC_DESKTOP_CONFIRM=1";
		env[used++] = "OCC_DESKTOP_EVENTS=1";
	}
	int rc = desktop_spawn_socket_env(child, parent, pid, argv, env);

	free(env);
	return rc;
}

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt, int interactive)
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
	int rc = interactive ? write_interactive(endpoints[0], AIK_CHAT_PROMPT, prompt, size) :
			       dsk_wire_write(endpoints[0], prompt, size);
	if (endpoints[0] < 3 || endpoints[1] < 3 || flags < 0 || rc ||
	    fcntl(endpoints[0], F_SETFL, flags | O_NONBLOCK) ||
	    (!interactive && shutdown(endpoints[0], SHUT_WR)) ||
	    spawn_chat(endpoints[1], endpoints[0], &pid, argv, interactive)) {
		close(endpoints[0]);
		close(endpoints[1]);
		return -1;
	}
	close(endpoints[1]);
	*p = (struct chat_process){ .fd = endpoints[0], .pid = pid };
	return 0;
}

int chat_process_answer(struct chat_process *p, unsigned id, int allow)
{
	char answer[16];
	int n = snprintf(answer, sizeof(answer), "%u %c", id, allow ? 'y' : 'n');

	if (!id || id != p->confirmation.id || p->fd < 0 || p->stopping ||
	    n < 3 || n >= (int)sizeof(answer) ||
	    write_interactive(p->fd, AIK_CHAT_ANSWER, answer, (size_t)n))
		return -1;
	p->confirmation = (struct chat_confirmation){0};
	return 0;
}

static unsigned decimal_id(const char *text)
{
	size_t length = strlen(text);
	unsigned id = 0;

	if (!length || length > 6)
		return 0;
	for (size_t i = 0; i < length; ++i) {
		if (text[i] < '0' || text[i] > '9')
			return 0;
		id = id * 10 + (unsigned)(text[i] - '0');
	}
	return id;
}

static int split_fields(char *text, char **fields, size_t count)
{
	for (size_t i = 0; i < count; ++i) {
		fields[i] = text;
		char *tab = strchr(text, '\t');

		if (i == count - 1)
			return tab ? -1 : 0;
		if (!tab)
			return -1;
		*tab = 0;
		text = tab + 1;
	}
	return -1;
}

static int parse_interactive(struct chat_process *p, unsigned opcode, const unsigned char *payload, size_t length)
{
	char value[AIK_CHAT_CHUNK_BYTES + 1];
	char *fields[7];

	for (size_t i = 0; i < length; ++i)
		if ((payload[i] < 32 && payload[i] != '\t') || payload[i] == 127)
			return -1;
	memcpy(value, payload, length);
	value[length] = 0;
	if (split_fields(value, fields, opcode == AIK_CHAT_CONFIRM ? 7 : 5))
		return -1;
	unsigned id = decimal_id(fields[0]);

	if (!id)
		return -1;
	if (opcode == AIK_CHAT_CONFIRM) {
		struct chat_confirmation *c = &p->confirmation;

		if (c->id || id <= p->confirmation_sequence || !fields[1][0] ||
		    strlen(fields[1]) >= sizeof(c->tool) || strlen(fields[2]) >= sizeof(c->risk) ||
		    strlen(fields[4]) >= sizeof(c->scope) || strlen(fields[5]) >= sizeof(c->reason) ||
		    (strcmp(fields[3], "0") && strcmp(fields[3], "1")))
			return -1;
		c->id = p->confirmation_sequence = id;
		strcpy(c->tool, fields[1]);
		strcpy(c->risk, fields[2]);
		strcpy(c->scope, fields[4]);
		strcpy(c->reason, fields[5]);
		strcpy(c->summary, fields[6]);
	} else if (opcode == AIK_CHAT_TOOL_DESC) {
		p->tool = (struct chat_tool_event){ .id = id };
		snprintf(p->tool.title, sizeof(p->tool.title), "%s", fields[3]);
		snprintf(p->tool.note, sizeof(p->tool.note), "%s", fields[4]);
	} else if (p->tool.id == id) {
		snprintf(p->tool.note, sizeof(p->tool.note), "%s", fields[4]);
	}
	return 0;
}

static int process_frames(struct chat_process *p)
{
	size_t used = 0;

	while (p->used - used >= 3) {
		const unsigned char *frame = p->bytes + used;
		size_t size = ((size_t)frame[1] << 8) | frame[2];

		unsigned opcode = frame[0];
		int details = opcode == AIK_CHAT_CONFIRM || opcode == AIK_CHAT_TOOL_DESC ||
			      opcode == AIK_CHAT_PROGRESS;

		if ((opcode == AIK_CHAT_RESET && size) ||
		    (opcode != AIK_CHAT_RESET && (!size || size > AIK_CHAT_CHUNK_BYTES)) ||
		    (!details && opcode != AIK_CHAT_TEXT && opcode != AIK_CHAT_RESET))
			return -1;
		if (p->used - used < size + 3)
			break;
		if (details) {
			if (parse_interactive(p, opcode, frame + 3, size))
				return -1;
		} else if (opcode == AIK_CHAT_RESET) {
			p->confirmation = (struct chat_confirmation){0};
			p->live_size = 0;
		} else {
			p->confirmation = (struct chat_confirmation){0};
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
	p->confirmation = (struct chat_confirmation){0};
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
