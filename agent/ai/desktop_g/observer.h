/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_OBSERVER_H
#define AIK_DESKTOP_OBSERVER_H

#include "store/store_json.h"

enum dsk_view_update {
	DSK_VIEW_SESSION,
	DSK_VIEW_TASKS,
	DSK_VIEW_HISTORY,
	DSK_VIEW_HISTORY_STALE,
	DSK_VIEW_HISTORY_UNAVAILABLE,
	DSK_VIEW_STATE,
	DSK_VIEW_TASK_CHANGED,
	DSK_VIEW_DISCONNECTED,
};

/* A borrowed, validated snapshot or change, valid until update returns. */
struct dsk_observer {
	void *context;
	int (*update)(void *context, enum dsk_view_update kind,
		      const aik_json *data, int earlier);
	size_t history_limit;
};

int dsk_preview_run(int argc, char **argv, int first,
		    const struct dsk_observer *observer);

#endif
