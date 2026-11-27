/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_CHAT_PROCESS_H
#define AIK_DESKTOP_CHAT_PROCESS_H

#include "desktop/occ_chat.h"

#include <stddef.h>
#include <sys/types.h>

enum { CHAT_LIVE_BYTES = 4096 };
enum chat_result {
	CHAT_ACTIVE, CHAT_COMPLETE, CHAT_FAILED, CHAT_STOPPED,
	CHAT_NO_MODEL, CHAT_SESSION_BUSY, CHAT_SOURCE_CHANGED,
};

struct chat_process {
	int fd;
	pid_t pid;
	unsigned char bytes[AIK_CHAT_CHUNK_BYTES + 3];
	size_t used, live_size;
	int invalid, stopping;
	char live[CHAT_LIVE_BYTES + 1];
};

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt);
enum chat_result chat_process_update(struct chat_process *p);
void chat_process_stop(struct chat_process *p);
int desktop_spawn_socket(int child_fd, int parent_fd, pid_t *pid, char *const argv[]);
int desktop_spawn_socket_env(int child_fd, int parent_fd, pid_t *pid,
			     char *const argv[], char *const env[]);
void chat_process_close(struct chat_process *p);

#endif
