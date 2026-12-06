/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_OBSERVER_H
#define AIK_DESKTOP_OBSERVER_H

#include "store/store_json.h"

enum dsk_view_update {
	DSK_VIEW_SESSION,
	DSK_VIEW_SOURCE,
	DSK_VIEW_OVERVIEW,
	DSK_VIEW_PINNED_TASK,
	DSK_VIEW_SWITCH_FAILED,
	DSK_VIEW_TASKS,
	DSK_VIEW_HISTORY,
	DSK_VIEW_HISTORY_STALE,
	DSK_VIEW_HISTORY_UNAVAILABLE,
	DSK_VIEW_STATE,
	DSK_VIEW_TASK_CHANGED,
	DSK_VIEW_DISCONNECTED,
};

enum dsk_control {
	DSK_CONTROL_ERROR = -1,
	DSK_CONTROL_NONE,
	DSK_CONTROL_OLDER,
	DSK_CONTROL_REFRESH,
	DSK_CONTROL_QUIT,
	DSK_CONTROL_SWITCH,
	DSK_CONTROL_SEND,
	DSK_CONTROL_STOP,
	DSK_CONTROL_MODEL_STATUS,
	DSK_CONTROL_MODEL_TEST,
	DSK_CONTROL_MODEL_APPLY,
	DSK_CONTROL_MODEL_CANCEL,
	DSK_CONTROL_DESKTOP_SWITCHER,
	DSK_CONTROL_CANVAS_REVIEW,
	DSK_CONTROL_NOTICES,
	DSK_CONTROL_SETTINGS,
	DSK_CONTROL_STATUS,
	DSK_CONTROL_X11_OPEN,
	DSK_CONTROL_X11_CLOSE,
};

#define DSK_CONTROL_LIMIT 11

/* A borrowed, validated snapshot or change, valid until update returns. */
struct dsk_observer {
	void *context;
	int (*update)(void *context, enum dsk_view_update kind,
		      const aik_json *data, int earlier);
	size_t history_limit;
	/* Called only in response to an explicit SWITCH action. */
	const char *(*next_session)(void *context);
	/* Borrowed identifiers for the currently pinned task, or two empty strings. */
	void (*pinned_task)(void *context, const char **sid, const char **id);
	/* Optional private bridge. The receive loop owns the returned socket. */
	int (*open_connection)(void *context);
	enum dsk_control (*key)(void *context, int command);
	/* Optional byte input from a frontend-managed terminal. */
	enum dsk_control (*input)(void *context, const unsigned char *bytes, size_t size);
	int control_fds[DSK_CONTROL_LIMIT];
	size_t control_count;
	enum dsk_control (*control)(void *context, size_t source);
};

int dsk_preview_run(int argc, char **argv, int first,
		    const struct dsk_observer *observer);

#endif
