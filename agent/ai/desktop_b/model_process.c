/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "model_process.h"
#include "chat_process.h"

#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Old occ versions fell through to opening a session database for unknown
 * flags. The private configuration endpoint has no use for a database. */
static int launch_model(const int fds[2], pid_t *pid, char *const argv[])
{
	size_t size = 0, out = 0;

	while (environ[size])
		++size;
	char **env = calloc(size + 2, sizeof(*env));

	if (!env)
		return -1;
	for (size_t i = 0; i < size; ++i)
		if (strncmp(environ[i], "OCC_DB=", 7))
			env[out++] = environ[i];
	env[out] = "OCC_DB=/proc/self/aik-no-session-db";
	int rc = desktop_spawn_socket_env(fds[1], fds[0], pid, argv, env);

	free(env);
	return rc;
}

int model_process_start(struct model_process *p, const char *occ, const struct aik_setup_request *request)
{
	char *const argv[] = { (char *)occ, "--desktop-model", NULL };
	int fds[2];

	if (p->pid > 0 || socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0, fds))
		return -1;
	if (fds[0] < 3 || fds[1] < 3 ||
	    send(fds[0], request, sizeof(*request), MSG_NOSIGNAL | MSG_DONTWAIT) != sizeof(*request) ||
	    launch_model(fds, &p->pid, argv)) {
		close(fds[0]);
		close(fds[1]);
		return -1;
	}
	close(fds[1]);
	p->fd = fds[0];
	return 0;
}

int model_process_receive(const struct model_process *p, struct aik_setup_reply *reply)
{
	return recv(p->fd, reply, sizeof(*reply), MSG_TRUNC | MSG_DONTWAIT) == sizeof(*reply) &&
	       reply->version == AIK_SETUP_VERSION &&
	       reply->result >= AIK_SETUP_VIEW && reply->result <= AIK_SETUP_WRITE_FAILED &&
	       memchr(reply->model, 0, sizeof(reply->model)) ? 0 : -1;
}

int model_process_apply(const struct model_process *p)
{
	const struct aik_setup_request request = { .version = AIK_SETUP_VERSION, .operation = AIK_SETUP_APPLY };

	return send(p->fd, &request, sizeof(request), MSG_NOSIGNAL | MSG_DONTWAIT) == sizeof(request) ? 0 : -1;
}

void model_process_close(struct model_process *p)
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
