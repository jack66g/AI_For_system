/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_MODEL_PROCESS_H
#define AIK_DESKTOP_MODEL_PROCESS_H
#include "desktop/occ_setup.h"
#include <sys/types.h>

struct model_process {
	int fd;
	pid_t pid;
};
int model_process_start(struct model_process *p, const char *occ, const struct aik_setup_request *request);
int model_process_receive(const struct model_process *p, struct aik_setup_reply *reply);
int model_process_apply(const struct model_process *p);
void model_process_close(struct model_process *p);
#endif
