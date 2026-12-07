/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_WORKSPACE_H
#define AIK_DESKTOP_WORKSPACE_H

#include "chat_process.h"
#include "desktop/ime_protocol.h"
#include "desktop/occ_setup.h"
#include "observer.h"
#include "canvas_store.h"
#include "surface.h"
#include "wire.h"

enum {
	FRAME_WIDTH = DESKTOP_WIDTH, FRAME_HEIGHT = DESKTOP_HEIGHT, PAGE_SIZE = 4,
	TASK_WINDOW = 50, TASK_PAGE = 5, ACTIVITY_WINDOW = 5,
};

struct message_row {
	char body[DSK_HISTORY_TEXT_BYTES + 1];
	int assistant, complete;
};

struct task_row {
	char id[65], title[160], state[24];
};

struct workspace_task_ref {
	const char *sid;
	const struct task_row *task;
};

struct workspace_session {
	char sid[DSK_WORKSPACE_SID], title[160], status[24];
	struct task_row tasks[DSK_WORKSPACE_TASKS];
	size_t task_count;
	int truncated;
};

struct workspace_activity {
	char sid[65], session_title[160];
	struct task_row task;
};

enum workspace_panel {
	WORKSPACE_MAIN, WORKSPACE_SESSIONS,
};
enum settings_page { SETTINGS_CLOSED, SETTINGS_MODEL, SETTINGS_STATUS, SETTINGS_EDGE };
enum workspace_feedback { WORK_FEEDBACK_NONE, WORK_SWITCH_FAILED, WORK_TASK_MISSING };

enum workspace_action {
	WORK_SETTINGS, WORK_NOTICES, WORK_QUIT, WORK_HISTORY, WORK_OLDER,
	WORK_REFRESH, WORK_TASK, WORK_NEXT, WORK_PREV,
	WORK_SESSIONS, WORK_SESSION, WORK_EDIT, WORK_SEND, WORK_STOP, WORK_IME, WORK_CANDIDATE,
	WORK_MODEL_EDIT, WORK_MODEL_FIELD, WORK_MODEL_PROTOCOL, WORK_MODEL_TEST, WORK_MODEL_APPLY, WORK_MODEL_CANCEL, WORK_DESKTOP,
	WORK_CANVAS_DESIGN, WORK_CANVAS_REVIEW, WORK_STATUS,
	WORK_SETTINGS_MODEL, WORK_SETTINGS_STATUS, WORK_SETTINGS_EDGE, WORK_SETTINGS_CLOSE,
	WORK_EDGE_TASK, WORK_EDGE_RECENT, WORK_EDGE_PIN, WORK_EDGE_SESSION, WORK_EDGE_QUIET, WORK_EDGE_KEY,
	WORK_NAV_TOGGLE, WORK_TASKS, WORK_DETAIL_CLOSE, WORK_DRAFT_DETAIL, WORK_VOICE_TURN, WORK_VOICE_SPEAK,
};

struct workspace_target {
	int x, y, width, height;
	enum workspace_action action;
	size_t index;
};

enum workspace_ime { IME_ABSENT, IME_STARTING, IME_READY, IME_UNAVAILABLE };

struct composer {
	char draft[AIK_CHAT_PROMPT_BYTES + 1];
	char live[CHAT_LIVE_BYTES + 1];
	char notice[136];
	size_t length, pending;
	unsigned char utf8[4];
	int enabled, source, editing, sending, full, canvas_design;
	enum workspace_ime ime;
	int pinyin, ime_pick;
	struct aik_ime_reply composition;
};

enum model_phase { MODEL_VIEW, MODEL_LOADING, MODEL_EDIT, MODEL_TESTING, MODEL_TESTED, MODEL_APPLYING };

struct model_settings {
	struct aik_setup_request form;
	struct aik_setup_reply current;
	int enabled, saved;
	enum model_phase phase;
	size_t field;
	unsigned error, overflow;
};

struct chat_confirmation;
struct chat_tool_event;

struct workspace {
	char sid[65], title[160], status[24], selection[65];
	struct composer chat;
	struct model_settings model;
	struct message_row messages[PAGE_SIZE];
	struct task_row tasks[TASK_WINDOW];
	struct workspace_activity activity[ACTIVITY_WINDOW];
	struct workspace_session sessions[DSK_WORKSPACE_SESSIONS];
	char wanted_sid[DSK_WORKSPACE_SID], wanted_task[65];
	size_t message_count, task_count, task_start, activity_count, session_count;
	int overview_truncated, overview_ready;
	enum workspace_feedback feedback;
	int canvases;
	int connected, tasks_ready, history_ready, history_stale, history_unavailable;
	int earlier, more, excerpt, history_open;
	int navigation_hidden, detail_open;
	int voice_present, voice_configured, voice_turn, voice_speak, voice_speaker_available;
	const char *voice_status, *voice_setup;
	const struct chat_tool_event *tool;
	int unread[ACTIVITY_WINDOW];
	enum workspace_panel panel;
	enum settings_page settings;
	struct canvas_store *edge_store;
	unsigned edge_items, edge_key;
	struct canvas_edge_target edge_target, edge_snapshot;
	struct task_row edge_snapshot_task;
	struct message_row edge_messages[DSK_SESSION_PIN_MESSAGES];
	size_t edge_message_count;
	char edge_session_title[160], edge_session_state[24];
	int edge_quiet, edge_session_available, edge_save_error;
	char ram[56], disk[56], load[24], cpu[24], sampled_at[16];
	unsigned long long cpu_ticks, cpu_idle;
	int cpu_seen, periodic_sample, network_ready, audio_ready;
	struct workspace_target targets[40];
	size_t target_count;
};

enum { WORK_VOICE_X = 978, WORK_VOICE_Y = 709, WORK_VOICE_W = 121, WORK_VOICE_H = 57,
       WORK_HIDE_X = 124, WORK_HIDE_Y = DESKTOP_DOCK_Y + 4, WORK_HIDE_W = 112, WORK_HIDE_H = 44 };
void workspace_confirm_draw(struct surface *, const struct chat_confirmation *, int focus);
int workspace_confirm_action(int x, int y);
void workspace_draw(struct workspace *w, struct surface *s, int64_t notice_count, int notices_open);
enum {
	WORKSPACE_EDGE_PREVIEW_X = 995, WORKSPACE_EDGE_PREVIEW_Y = 475,
	WORKSPACE_EDGE_TASK_HEIGHT = 58,
};

void workspace_settings_draw(struct workspace *w, struct surface *s);
void workspace_open_edge_settings(struct workspace *w);
int workspace_edge_height(const struct workspace *w);
enum dsk_control workspace_settings_toggle(struct workspace *w, int status);
enum dsk_control workspace_settings_input(struct workspace *w, int key);
const char *workspace_state_text(const char *state);
struct workspace_task_ref workspace_side_task(const struct workspace *w);
enum dsk_control workspace_open_task(struct workspace *w, const char *sid, const char *id);
int workspace_focus_task(struct workspace *w, const char *id);
enum dsk_control workspace_open_activity(struct workspace *w, size_t index);
const char *workspace_canvas_reply(const struct workspace *w);
void workspace_sample(struct workspace *w);
void workspace_record(struct workspace *w, const char *sid, const char *title,
		      const struct task_row *task);
enum dsk_control workspace_click(struct workspace *w, int x, int y);
int workspace_can_compose(const struct workspace *w);
void workspace_commit(struct composer *chat, const char *text);
int workspace_dictation(struct workspace *w, const char *text);
int workspace_model_grabs(const struct workspace *w);
enum dsk_control workspace_input(struct workspace *w, unsigned char value);
enum dsk_control workspace_key(struct workspace *w, int command);

#endif
