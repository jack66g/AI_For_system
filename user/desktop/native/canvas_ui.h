/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_CANVAS_UI_H
#define AIK_NATIVE_CANVAS_UI_H
#include "app_catalog.h"
#include "canvas_store.h"
#include "surface.h"
#include "wallpaper.h"
#include <limits.h>

enum { CANVAS_PAGE = 6, CANVAS_HITS = 64, CANVAS_X11_LIMIT = 4 };
enum canvas_mode { CANVAS_HIDDEN, CANVAS_SWITCHER, CANVAS_DRAFT_TARGET, CANVAS_DRAFT_REVIEW, CANVAS_DESKTOP, CANVAS_FILES, CANVAS_APPS, CANVAS_X11, CANVAS_APPEARANCE, CANVAS_MANAGE, CANVAS_TIMER_PANEL, CANVAS_HISTORY, CANVAS_PREVIEW, CANVAS_RENAME };
/* CANVAS_TOGGLE_IME: the dock's 中/英 pill was clicked. The shell runs the same
 * switch as the workspace button (the composer's WORK_IME action). */
enum canvas_control { CANVAS_STAY, CANVAS_BACK_AI, CANVAS_EXIT, CANVAS_OPEN_NOTICES, CANVAS_OPEN_SETTINGS, CANVAS_OPEN_STATUS, CANVAS_OPEN_X11, CANVAS_CLOSE_X11, CANVAS_TOGGLE_IME };

struct sqlite3;

enum canvas_arrow { CANVAS_UP, CANVAS_DOWN, CANVAS_LEFT, CANVAS_RIGHT };

enum canvas_review { CANVAS_REVIEW_AI, CANVAS_REVIEW_PIN, CANVAS_REVIEW_TIMER };

struct canvas_hotspot {
	int x, y, width, height, key;
};

struct canvas_app_pin {
	char id[CANVAS_APP_ID_BYTES];
	struct app_item item;
	struct app_icon icon;
	int available;
};

struct canvas_file_window;
struct files_ui;

/* A text box of the canvas that has the keyboard focus, as the desktop's
 * input method needs to know it: where the box was in the last frame and the
 * state of its text. It carries the members of the struct aik_input_field
 * that describe a box (workspace.h), so the shell fills the one from the
 * other: flags 0, changed canvas_ui_text_changed and context the canvas. */
struct canvas_text_field {
	int x, y, width, height;	/* the box, logical pixels */
	char *buf;			/* NUL-terminated text, cap bytes including the NUL */
	size_t cap;
	size_t *length;			/* text length in bytes */
	size_t *cursor, *anchor;	/* the caret, and the other end of the selection */
};

struct canvas_window_box {
	int x, y, width;
};

struct canvas_window_binding {
	struct canvas_window_box previous;
	enum canvas_anchor anchor;
	enum canvas_window_size size;
	int set;
};

struct canvas_x11_window {
	int64_t owner;
	uint64_t order;
	enum canvas_mode back;
	struct app_item item;
	const unsigned char *pixels;
	struct canvas_window_box box, preview;
	struct canvas_window_binding layout_binding;
	int dragging, minimized;
};

struct canvas_ui {
	struct canvas_store *store;
	const char *files_root;
	struct canvas_file_window *file_windows;
	struct app_catalog apps;
	struct canvas_x11_window x11[CANVAS_X11_LIMIT];
	uint64_t x11_order;
	size_t x11_active, x11_requested;
	int x11_available, x11_clock;
	int surface_width, surface_height;
	enum canvas_mode apps_back;
	const struct app_item *app_page[APP_PAGE];
	struct app_icon app_icons[APP_PAGE];
	size_t app_offset, app_total, app_count, app_selected, app_input;
	char app_query[96], app_notice[132];
	struct canvas_app_pin pins[CANVAS_TILES];
	struct app_item pin_registration;
	size_t pin_selected;
	int drag_visible, drag_valid, drag_x, drag_y, drag_width, drag_height;
	enum canvas_review review;
	enum canvas_draft_kind draft_kind;
	struct canvas_change change;
	unsigned change_selected;
	char original_draft[CANVAS_DRAFT_BYTES + 1];
	struct canvas_timer timer_expected;
	int64_t timer_proposed;
	char timer_digits[5];
	size_t timer_length;
	enum canvas_mode mode, preview_back, overview_back;
	int64_t overview_active;
	struct canvas_layout overview_layout[CANVAS_PAGE];
	int overview_loaded[CANVAS_PAGE];
	unsigned char *overview_art[CANVAS_WALLPAPERS];
	enum canvas_result reminders_result;
	int64_t reminders_total, reminders_offset;
	size_t reminders_count;
	struct canvas_reminder reminders[CANVAS_PAGE];
	enum canvas_origin preview_kind;
	struct wallpaper_canvas wallpaper;
	enum canvas_result result;
	int64_t list_offset, history_offset, preview_revision;
	size_t count, selected, preview_template, hit_count;
	int more, show_base, dock_hover;
	size_t overview_focus, overview_menu, overview_move, overview_drop;
	int overview_drag;
	int64_t overview_move_owner;
	struct canvas_diff diff;
	struct canvas_summary current, list[CANVAS_PAGE + 1];
	struct canvas_revision history[CANVAS_PAGE + 1];
	struct canvas_layout layout, draft;
	char draft_body[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_hotspot hits[CANVAS_HITS];
	char name[CANVAS_NAME];
	size_t name_len;
	int name_overflow;
	/* Bottom dock task area. */
	/* Files stays in the task area without an open window. Kept per user in the
	 * canvas store's database (workspaces.db, table dock_settings). */
	int files_pinned;
	struct sqlite3 *dock;	/* the shell's second connection to that database */
	int ime;	/* input method the dock shows: 1 Chinese pinyin, 0 English, -1 no pinyin service */
	int ime_retry;	/* the pinyin engine was lost this session but the pill can still start it again; 0 otherwise (the shell sets it every frame) */
	int dock_scroll;	/* horizontal scroll of the task area, in logical pixels */
	int dock_menu;		/* the Files pin menu is open */
	unsigned char dock_art_tried[CANVAS_X11_LIMIT];	/* X11 slots whose theme icon was looked up */
	struct app_icon dock_icons[CANVAS_X11_LIMIT];	/* theme icons of running X11 apps */
	/* The Files window picking a picture for the wallpaper, NULL when none. */
	struct canvas_file_window *picker;
	/* The picture of the user's own that is the wallpaper of the canvas on show. */
	struct wallpaper_picture local_picture;
	int64_t local_canvas;		/* the canvas local_picture was read for, 0 when there is none */
	char local_name[NAME_MAX + 1];	/* the file it came from */
	struct wallpaper_picture thumbnail;	/* its small copy in the appearance panel */
	/* What the input method composes in the canvas text box that has the keys;
	 * the shell points it at its text before it draws a frame. */
	const char *preedit;
	char state_dir[PATH_MAX];	/* where the canvas state is kept */
};

int canvas_ui_open(struct canvas_ui *, const char *directory);
void canvas_ui_close(struct canvas_ui *);
void canvas_ui_switcher(struct canvas_ui *);
void canvas_ui_step(struct canvas_ui *, int direction);
void canvas_ui_hide(struct canvas_ui *);
int canvas_ui_resume(struct canvas_ui *);
void canvas_ui_refresh_reminders(struct canvas_ui *, int show_list);
enum canvas_result canvas_ui_visit_reminder(struct canvas_ui *, size_t index);
int canvas_ui_offer(struct canvas_ui *, const char *reply);
void canvas_ui_draw(struct canvas_ui *, struct surface *, const struct desktop_readings *, int64_t notice_count, int notices_open, int settings_open);
void canvas_ui_x11_opened(struct canvas_ui *, size_t slot);
void canvas_ui_x11_closed(struct canvas_ui *, size_t slot, const char *feedback);
void canvas_ui_x11_toggle(struct canvas_ui *);
int canvas_ui_x11_visible(const struct canvas_ui *, size_t slot);
size_t canvas_ui_x11_hit(const struct canvas_ui *, int x, int y);
int canvas_ui_x11_point(struct canvas_ui *, int x, int y, int focus, unsigned *app_x, unsigned *app_y);
void canvas_ui_x11_grab_point(const struct canvas_ui *, size_t slot, int x, int y, unsigned *app_x, unsigned *app_y);
void canvas_ui_arrow(struct canvas_ui *, enum canvas_arrow);
enum canvas_control canvas_ui_key(struct canvas_ui *, unsigned char key);
void canvas_ui_context(struct canvas_ui *, int x, int y);
void canvas_ui_drop(struct canvas_ui *, int from_x, int from_y, int x, int y);
int canvas_ui_drag_hint(struct canvas_ui *, int from_x, int from_y, int x, int y);
int canvas_ui_drag_clear(struct canvas_ui *);
enum desktop_pointer canvas_ui_pointer(struct canvas_ui *, int x, int y, int pressed);
int canvas_ui_dock_hover(struct canvas_ui *, int x, int y);
int canvas_ui_dock_y(const struct canvas_ui *);
int canvas_ui_notice_left(const struct canvas_ui *);
int canvas_ui_pointer_amber(const struct canvas_ui *);
/* Mouse wheel over the dock task area: pages dock_scroll while the running
 * items overflow it. Returns 1 when the frame must be redrawn. The shell
 * forwards report->wheel from its pointer path. */
int canvas_ui_wheel(struct canvas_ui *, int x, int y, int wheel);
enum canvas_control canvas_ui_click(struct canvas_ui *, int x, int y);

/* ---- What the shell wires for the Files window and for a canvas text box ---- */
/* A left click with the modifiers the keyboard had when it was made: in the
 * Files list Ctrl toggles the entry and Shift extends the selection. Without
 * modifiers it is canvas_ui_click(). */
enum canvas_control canvas_ui_click_modifiers(struct canvas_ui *, int x, int y, int ctrl, int shift);
/* An escape sequence for the canvas: the cursor keys with their modifiers,
 * Home, End, Delete, F2 and Ctrl+Enter. Returns 1 when the canvas took it; the
 * sequences the canvas does not know are left to the shell. */
int canvas_ui_sequence(struct canvas_ui *, const unsigned char *seq, size_t len);
/* The text box of the canvas that has the keyboard (the search box or the
 * name box of the Files window), for the desktop's input method: 1 and
 * `field` filled in while one has it, 0 otherwise. The shell answers with it
 * from canvas_field(), before any box of the workspace. */
int canvas_ui_focus_field(struct canvas_ui *, struct canvas_text_field *);
/* The Files window on show, in frame pixels: 1 and its place and size in the
 * out parameters, 0 when none is (a minimized one counts as none). The shell
 * keeps the candidates of its text boxes inside it. */
int canvas_ui_files_bounds(struct canvas_ui *, int *x, int *y, int *width, int *height);
/* The changed callback of that box's struct aik_input_field: the input method
 * put text into it through the field, or could not (overflow). Pass the canvas
 * as the context of the field. */
void canvas_ui_text_changed(void *context, int overflow);
/* What the input method is composing in the box that has the keys (what
 * aik_ime_preedit() answers for the box's buf): drawn before its caret in the
 * next frame. The text is kept by pointer, not copied. */
void canvas_ui_set_preedit(struct canvas_ui *, const char *text);
/* The folder icon of the Files list. */
void canvas_ui_folder_art(struct surface *, int x, int y, int size);
#endif
