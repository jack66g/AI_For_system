/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_X11_PROCESS_H
#define AIK_DESKTOP_X11_PROCESS_H

#include "app_catalog.h"
#include "x11_wire.h"
#include <sys/types.h>

struct x11_process {
	int fd;
	pid_t pid;
	const unsigned char *pixels;
};

int x11_process_start(struct x11_process *, const char *worker, const char *server,
		      const struct app_item *);
int x11_process_frame(struct x11_process *);
int x11_process_input(const struct x11_process *, enum aik_x11_event, unsigned x, unsigned y);
void x11_process_close(struct x11_process *);

#endif
