/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_IME_PROCESS_H
#define AIK_DESKTOP_IME_PROCESS_H

#include "desktop/ime_protocol.h"
#include <sys/types.h>

struct ime_process {
	int fd;
	pid_t pid;
};

int ime_process_start(struct ime_process *p, const char *binary);
int ime_process_receive(const struct ime_process *p, struct aik_ime_reply *reply);
int ime_process_key(const struct ime_process *p, unsigned key, struct aik_ime_reply *reply);
int ime_process_reset(const struct ime_process *p, struct aik_ime_reply *reply);
void ime_process_close(struct ime_process *p);
int ime_reply_is_composing(const struct aik_ime_reply *reply);
const char *ime_reply_preedit(const struct aik_ime_reply *reply);

#endif
