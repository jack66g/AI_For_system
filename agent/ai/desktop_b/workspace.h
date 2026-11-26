/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_WORKSPACE_H
#define AIK_DESKTOP_WORKSPACE_H

#include "observer.h"
#include "surface.h"
#include "wire.h"

enum {
	FRAME_WIDTH = 1440, FRAME_HEIGHT = 900, PAGE_SIZE = 4,
	TASK_WINDOW = 50, TASK_PAGE = 5, ACTIVITY_WINDOW = 3,
};

struct message_row {
	char body[DSK_HISTORY_TEXT_BYTES + 1];
	int assistant;
};

struct task_row {
	char id[65], title[160], state[24];
};

enum workspace_panel { WORKSPACE_MAIN, WORKSPACE_SETTINGS, WORKSPACE_NOTICES };
enum workspace_action {
	WORK_SETTINGS, WORK_NOTICES, WORK_QUIT, WORK_HISTORY, WORK_OLDER,
	WORK_REFRESH, WORK_TASK, WORK_NEXT, WORK_PREV, WORK_ACTIVITY,
};

struct workspace_target {
	int x, y, width, height;
	enum workspace_action action;
	size_t index;
};

struct workspace {
	char sid[65], title[160], status[24], selection[65];
	struct message_row messages[PAGE_SIZE];
	struct task_row tasks[TASK_WINDOW], activity[ACTIVITY_WINDOW];
	size_t message_count, task_count, task_start, activity_count;
	int connected, tasks_ready, history_ready, history_stale, history_unavailable;
	int earlier, more, excerpt, history_open;
	int unread[ACTIVITY_WINDOW];
	enum workspace_panel panel;
	char ram[56], disk[56], load[24], sampled_at[16];
	struct workspace_target targets[24];
	size_t target_count;
};

void workspace_draw(struct workspace *w, struct surface *s);
void workspace_sample(struct workspace *w);
void workspace_record(struct workspace *w, const struct task_row *task);
enum dsk_control workspace_click(struct workspace *w, int x, int y);
enum dsk_control workspace_key(struct workspace *w, int command);

#endif
