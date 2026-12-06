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

struct chat_confirmation {
	unsigned id;
	char tool[48], risk[8], scope[48], reason[201], summary[AIK_CHAT_CHUNK_BYTES + 1];
};

struct chat_tool_event {
	unsigned id;
	char title[AIK_CHAT_EVENT_TITLE_BYTES + 1];
	char note[AIK_CHAT_EVENT_NOTE_BYTES + 1];
};

struct chat_process {
	int fd;
	pid_t pid;
	unsigned char bytes[AIK_CHAT_CHUNK_BYTES + 3];
	size_t used, live_size;
	int invalid, stopping;
	unsigned confirmation_sequence;
	struct chat_confirmation confirmation;
	struct chat_tool_event tool;
	char live[CHAT_LIVE_BYTES + 1];
};

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt, int interactive);
int chat_process_answer(struct chat_process *, unsigned id, int allow);
enum chat_result chat_process_update(struct chat_process *p);
void chat_process_stop(struct chat_process *p);
int desktop_spawn_socket(int child_fd, int parent_fd, pid_t *pid, char *const argv[]);
int desktop_spawn_socket_env(int child_fd, int parent_fd, pid_t *pid,
			     char *const argv[], char *const env[]);
void chat_process_close(struct chat_process *p);

#endif
