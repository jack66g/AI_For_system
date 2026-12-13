/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_FILES_UI_H
#define AIK_NATIVE_FILES_UI_H
#include "canvas_ui.h"
#include "file_browser.h"
#include "files_ui_text.h"

/* What inside the Files window has the keyboard: the list, the search box,
 * the name box of a new folder or of a rename, the menu on show or the dialog
 * on show. */
enum files_ui_focus { FILES_FOCUS_LIST, FILES_FOCUS_SEARCH, FILES_FOCUS_NAME, FILES_FOCUS_MENU, FILES_FOCUS_DIALOG };

enum files_ui_dialog { FILES_DIALOG_NONE, FILES_DIALOG_PASTE, FILES_DIALOG_MERGE, FILES_DIALOG_MERGE_ASK,
		       FILES_DIALOG_RESTORE, FILES_DIALOG_RENAME, FILES_DIALOG_DELETE, FILES_DIALOG_EMPTY,
		       FILES_DIALOG_EJECT_BUSY };
enum files_ui_menu { FILES_MENU_NONE, FILES_MENU_CONTEXT, FILES_MENU_SORT };
enum files_ui_arrow { FILES_ARROW_UP, FILES_ARROW_DOWN, FILES_ARROW_LEFT, FILES_ARROW_RIGHT };
/* The tools of the toolbar, from the left. The window lays them out where
 * their words fit the face on show (a wider word takes a wider button) and
 * keeps the rects it drew in the view, so a click finds what was drawn. */
enum files_tool { TOOL_BACK, TOOL_FORWARD, TOOL_UP, TOOL_NEW, TOOL_COPY, TOOL_CUT, TOOL_PASTE, TOOL_DELETE,
		  TOOL_EJECT, TOOL_USE, TOOL_SEARCH, TOOL_SORT, TOOL_REFRESH, TOOL_HIDDEN, TOOL_COUNT };
/* What an interaction did: nothing, something to paint, or something to paint
 * and the window is done (FILES_UI_CLOSE). */
enum files_ui_result { FILES_UI_IGNORED, FILES_UI_HANDLED, FILES_UI_CLOSE };

enum files_action { ACT_OPEN, ACT_RENAME, ACT_COPY, ACT_CUT, ACT_PASTE, ACT_TRASH, ACT_DELETE, ACT_RESTORE,
		    ACT_EMPTY, ACT_NEW, ACT_ALL, ACT_REFRESH, ACT_HIDDEN, ACT_USE, ACT_EJECT, ACT_SORT_NAME,
		    ACT_SORT_SIZE, ACT_SORT_MTIME, ACT_SORT_DESC, ACT_SORT_DIRS, ACT_COUNT };

struct files_rect { int x, y, width, height; };

struct files_item {
	enum files_action action;
	int enabled, checked, separator;	/* a separator is drawn above the row */
	char label[48], hint[20];
};

/* The Files window: the file engine on screen, in logical pixels from the
 * window's own corner. The owner (canvas_ui.c) draws the title bar around it,
 * keeps the window's place and gives every key and pointer event to it. */
struct files_ui {
	struct file_browser browser;
	int wallpaper;			/* 1: the window picks a picture for the wallpaper */
	int rooted;			/* the owner named the directory the window started in */
	char root[PATH_MAX];		/* where the window started */
	char message[FILE_ERROR_MAX];	/* the status line's message */
	int message_error;		/* the message is a refusal or a failure */
	enum files_ui_focus focus;
	size_t scroll;			/* index of the first row shown */
	char search[FILE_SEARCH_MAX];
	struct files_text search_box;
	char name[NAME_MAX + 1];
	struct files_text name_box;
	char name_old[NAME_MAX + 1];	/* the entry being renamed; empty: a new folder */
	int name_error;			/* the name in the box was refused */
	int entered;			/* the last interaction went into a folder */
	enum files_ui_menu menu;
	int menu_x, menu_y;		/* the menu's corner */
	int menu_target;		/* the entry the context menu is about: its index, -1 none, -2 the trash place */
	int menu_item;			/* the highlighted row of the menu, -1 none */
	struct files_item items[14];
	size_t item_count;
	enum files_ui_dialog dialog;
	char dialog_name[NAME_MAX + 1];
	size_t dialog_count;
	int dialog_item;
	char dialog_path[PATH_MAX];	/* the full way of what the dialog replaces: a restore's original place */
	char dialog_reason[FILE_ERROR_MAX];	/* what a merge's file question is about, in the engine's words */
	int dialog_mismatch;		/* the trash record names another file than the entry it sits with */
	int dialog_no_replace;		/* every answer of the dialog keeps the destination: no 替换 button */
	int paste_merge;		/* the paste on the way merges same-name folders (the 合并 answer) */
	size_t paste_done_moved;	/* what the paste moved before it stopped to ask */
	size_t paste_done_skipped;	/* and what it skipped on the way there */
	size_t paste_done_replaced;	/* and how many old entries it put into the Trash for a replace */
	int drag_row;			/* the row a range is being dragged to, -1 none */
	int last_row;			/* the row of the last click, for the next click to open it */
	int64_t last_click;		/* when the last click happened, milliseconds */
	struct files_rect crumbs[FILE_DEPTH];	/* the crumbs of the path, the current one first */
	unsigned char crumb_level[FILE_DEPTH];
	size_t crumb_count;
	struct files_rect tool_rects[TOOL_COUNT];	/* the toolbar as it was drawn last; width 0: not drawn yet */
};

/* The window's owner and the window's corner on the desktop. */
struct files_ui_host { struct canvas_ui *ui; int left, top; };

struct files_ui *files_ui_open(const char *root, int wallpaper);
void files_ui_close(struct files_ui *);
/* The window below its title bar. The preedit is what the input method composes
 * in the box that has the keys; it is drawn before the caret. */
void files_ui_draw(struct files_ui *, struct surface *, int left, int top, const char *preedit);
void files_ui_title(const struct files_ui *, char *out, size_t cap);
/* 1 over a text box, where the pointer is the I-beam. */
int files_ui_text_at(const struct files_ui *, int left, int top, int x, int y);
/* A left click, with Ctrl and Shift as the keyboard had them. */
enum files_ui_result files_ui_click(struct files_ui *, struct files_ui_host , int x, int y, int ctrl, int shift);
enum files_ui_result files_ui_context(struct files_ui *, struct files_ui_host , int x, int y);
/* The wheel over the list: 1 when the list moved. */
int files_ui_wheel(struct files_ui *, struct files_ui_host , int x, int y, int wheel);
/* A key for the window. FILES_UI_IGNORED hands it on to the owner (Esc closes
 * the window, the dock's letters stay the dock's). */
enum files_ui_result files_ui_key(struct files_ui *, struct files_ui_host , unsigned char key);
/* An escape sequence (cursor keys, Home, End, Delete, F2, Ctrl+Enter). */
enum files_ui_result files_ui_sequence(struct files_ui *, struct files_ui_host , const unsigned char *seq, size_t len);
/* A cursor key the owner already knows: the arrows of the console. */
enum files_ui_result files_ui_arrow(struct files_ui *, struct files_ui_host , enum files_ui_arrow, int shift, int ctrl);
/* The left button held from one point to another inside the list: a range
 * from the row it went down on to the row it is over. Returns 1 when the
 * selection moved. */
int files_ui_drag(struct files_ui *, struct files_ui_host , int from_x, int from_y, int x, int y);
void files_ui_drag_clear(struct files_ui *);
/* The box that has the keyboard, for the input method. Returns 1 and fills it. */
int files_ui_focus_field(struct files_ui *, int left, int top, struct canvas_text_field *);
/* The engine's listing changed behind the window (the owner's view of it). */
void files_ui_settle(struct files_ui *);
/* What an errno means to the person at the desk: Chinese words, never the
 * number of the error. */
const char *files_ui_errno_text(int err);
/* The engine's last error as one sentence for the status line: what was tried
 * (`fallback` names it when the engine does not), why it failed, and of which
 * entry. The number of the error is not in it either. */
void files_ui_engine_error(struct files_ui *, const char *fallback, const struct file_op_result *result);
#endif
