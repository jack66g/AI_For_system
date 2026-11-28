/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_NOTICE_DRAWER_H
#define AIK_DESKTOP_NOTICE_DRAWER_H

#include <stddef.h>

struct surface;
struct workspace;
struct canvas_ui;

enum notice_tab { NOTICE_CLOSED, NOTICE_TASKS, NOTICE_REMINDERS };

struct notice_drawer {
	enum notice_tab tab;
	const char *feedback;
};

void notice_draw(const struct notice_drawer *, const struct workspace *,
		 const struct canvas_ui *, struct surface *);
int notice_click(const struct notice_drawer *, const struct workspace *,
		 const struct canvas_ui *, int x, int y);

#endif
