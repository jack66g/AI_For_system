/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_X11_PROCESS_H
#define AIK_DESKTOP_X11_PROCESS_H

#include "app_catalog.h"
#include "x11_wire.h"
#include <sys/types.h>

struct x11_process {
	int fd;
	pid_t pid;
	int extended_input, release_pending;
	const unsigned char *pixels;
};

int x11_process_start(struct x11_process *, const char *worker, const char *server,
		      const struct app_item *);
int x11_process_frame(struct x11_process *);
int x11_process_input(struct x11_process *, enum aik_x11_event, unsigned x, unsigned y);
int x11_process_pointer(struct x11_process *, unsigned x, unsigned y, unsigned buttons);
void x11_process_release(struct x11_process *);
void x11_process_close(struct x11_process *);

#endif
