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

enum settings_page {
	SETTINGS_CLOSED = 0,
	/* System group */
	SETTINGS_APPEARANCE,
	SETTINGS_KEYBOARD,
	SETTINGS_STATUS,        /* 显示与本机状态 */
	SETTINGS_SOUND,
	SETTINGS_NETWORK,
	SETTINGS_ACCOUNT,
	SETTINGS_LANG,          /* 界面语言 */
	/* AI group */
	SETTINGS_MODEL,         /* AI · 模型与连接 */
	SETTINGS_DEFAULT_MODEL, /* AI · 默认模型 */
	SETTINGS_EDGE,          /* AI · 侧边助手 */
	SETTINGS_MEMORY,        /* AI · AI 记忆 */
	SETTINGS_CHAT,          /* AI · 对话输入 */
};

enum workspace_feedback { WORK_FEEDBACK_NONE, WORK_SWITCH_FAILED, WORK_TASK_MISSING };

enum workspace_action {
	WORK_SETTINGS, WORK_NOTICES, WORK_QUIT, WORK_HISTORY, WORK_OLDER,
	WORK_REFRESH, WORK_TASK, WORK_NEXT, WORK_PREV,
	WORK_SESSIONS, WORK_SESSION, WORK_EDIT, WORK_SEND, WORK_STOP, WORK_IME, WORK_CANDIDATE,
	WORK_MODEL_EDIT, WORK_MODEL_FIELD, WORK_MODEL_PROTOCOL, WORK_MODEL_TEST, WORK_MODEL_APPLY, WORK_MODEL_CANCEL,
	WORK_MODEL_PRESET, WORK_MODEL_PRESET_MODEL, WORK_MODEL_QUICK_PRESET, WORK_DESKTOP,
	WORK_CANVAS_DESIGN, WORK_CANVAS_REVIEW, WORK_STATUS,
	WORK_SETTINGS_MODEL, WORK_SETTINGS_STATUS, WORK_SETTINGS_EDGE, WORK_SETTINGS_CLOSE,
	WORK_SETTINGS_PAGE, WORK_SETTINGS_SEARCH, WORK_SETTINGS_KB_TEST, WORK_SETTINGS_IME_TOGGLE,
	WORK_EDGE_TASK, WORK_EDGE_RECENT, WORK_EDGE_PIN, WORK_EDGE_SESSION, WORK_EDGE_QUIET, WORK_EDGE_KEY,
	WORK_NAV_TOGGLE, WORK_TASKS, WORK_DETAIL_CLOSE, WORK_DRAFT_DETAIL, WORK_VOICE_TURN, WORK_VOICE_SPEAK,
	WORK_CONTEXT, WORK_SETTINGS_SEND_KEY, WORK_SETTINGS_LANG,
};

struct workspace_target {
	int x, y, width, height;
	enum workspace_action action;
	size_t index;
	enum desktop_pointer pointer;
};

enum workspace_ime { IME_ABSENT, IME_STARTING, IME_READY, IME_UNAVAILABLE };

/* Shared native text input control (composer, settings forms, search boxes).
 * Every editable field of the desktop is drawn through aik_input_draw() so the
 * focus ring, the caret at the real byte position, the selection highlight and
 * the read-only/disabled looks stay identical everywhere. */
enum aik_input_state {
	AIK_INPUT_EDITABLE = 0, /* accepts a click; not the active field */
	AIK_INPUT_FOCUSED,      /* active field: focus ring, caret and selection */
	AIK_INPUT_READONLY,     /* shows text, never accepts input */
	AIK_INPUT_DISABLED,     /* greyed out, never accepts input */
};

enum aik_input_flags {
	AIK_INPUT_FLAG_NONE = 0,
	AIK_INPUT_FLAG_MASKED = 1 << 0,        /* draw one bullet per code point (secrets) */
	AIK_INPUT_FLAG_ASCII_NO_SPACE = 1 << 1, /* accept printable ASCII only */
	AIK_INPUT_FLAG_MULTILINE = 1 << 2,      /* wrap inside a lines > 1 box; '\n' starts a row */
	AIK_INPUT_FLAG_BADGE = 1 << 3,          /* read-only/disabled pill at the right edge */
};

/* How the composer answers Enter. The default inserts a line break and leaves
 * sending to Ctrl+Enter (the LF key, which is Ctrl+J as well); AI · 对话输入
 * switches Enter back to sending. While a Chinese IME has candidates up, Enter
 * always commits the candidate first. */

enum workspace_edit_key {
	WORK_KEY_NONE = 0,
	WORK_KEY_LEFT,
	WORK_KEY_RIGHT,
	WORK_KEY_UP,
	WORK_KEY_DOWN,
	WORK_KEY_HOME,
	WORK_KEY_END,
	WORK_KEY_DELETE,
	WORK_KEY_SHIFT_LEFT,
	WORK_KEY_SHIFT_RIGHT,
	WORK_KEY_SHIFT_HOME,
	WORK_KEY_SHIFT_END,
	WORK_KEY_SELECT_ALL,
	WORK_KEY_BACKTAB,
	/* Enter as a terminal that tells the chords apart reports it; see
	 * aik_input_parse_sequence(). */
	WORK_KEY_ENTER,
	WORK_KEY_SHIFT_ENTER,
	WORK_KEY_CTRL_ENTER,
};

enum { AIK_INPUT_GLYPH_CACHE = 384 };

/* One visible glyph: the byte range it represents and its logical cell. */
struct aik_input_glyph {
	uint16_t byte_start, byte_end;
	int16_t x0, x1;
	int16_t y0, y1;
};

/* Geometry of the last aik_input_draw() call, in 1440x900 logical pixels.
 * It is what maps a click or a drag onto a byte offset. `drawn` is cleared at
 * the start of every frame, so a stale layout never answers for a field that
 * is currently hidden; `valid` and scroll_* keep the horizontal scroll. */
struct aik_input_layout {
	int valid, drawn;
	int box_x, box_y, box_w, box_h;
	int text_x, text_y, text_w, font_size, lines;
	int scroll_x, scroll_px;
	int caret_x, caret_y, caret_h;
	size_t glyph_count;
	size_t first_byte, last_byte;
	struct aik_input_glyph glyphs[AIK_INPUT_GLYPH_CACHE];
};

struct aik_input_view {
	int x, y, width, height;
	int font_size, lines, radius;
	enum aik_input_state state;
	unsigned flags;
	const char *text;
	size_t length;
	size_t cursor;   /* caret, in bytes, always on a UTF-8 lead byte or the end */
	size_t anchor;   /* selection start; equal to cursor when nothing is selected */
	const char *placeholder;
	const char *preedit; /* IME composition drawn inline just before the caret */
};

/* What the input method needs to know about one text box, and so how a box
 * joins it. The composer, the search box and the test field of Settings and
 * the two text boxes of the custom connection form are joined this way, and a
 * canvas text field joins the same way later:
 *
 *   1. Describe the box. buf and cap are its NUL-terminated text; length,
 *      cursor and anchor point at its caret state, as the box hands them to
 *      aik_input_draw(). A box that only appends and keeps no caret leaves the
 *      three NULL: committed text then goes to its end. flags are the
 *      AIK_INPUT_FLAG_* the box draws with; a secret (AIK_INPUT_FLAG_MASKED)
 *      never composes, see aik_ime_active(). x, y, width and height are the
 *      box of the last frame, where the candidate strip goes.
 *   2. Give it the keys. While the box has the keyboard focus the shell's
 *      key_field() answers with its struct; once the box loses the focus, with
 *      another box or nothing. For the boxes of the workspace and of Settings
 *      that is workspace_focus_field(). The shell drops a composition by
 *      itself when its box is no longer the answer, so nothing has to be told
 *      that the focus moved.
 *   3. Draw what is composed. The keys go to the input method first whenever
 *      aik_ime_active() says so, the text it commits arrives through
 *      aik_input_commit(), and the box draws the pinyin typed so far itself:
 *      aik_ime_preedit() with its buf, as the .preedit of its aik_input_view
 *      or wherever a box of its own puts it. The candidates are drawn by the
 *      shell (workspace_ime_candidates()) for a box outside workspace.c;
 *      Settings draws its own. */
struct aik_input_field {
	int x, y, width, height; /* the box in the last frame, logical pixels */
	unsigned flags;          /* AIK_INPUT_FLAG_* of the box */
	char *buf;               /* NUL-terminated text, cap bytes including the NUL */
	size_t cap;
	size_t *length;          /* text length in bytes, or NULL */
	size_t *cursor, *anchor; /* caret and selection, or NULL for a box that appends */
	/* Text of the input method went in, or did not fit (overflow). */
	void (*changed)(void *context, int overflow);
	void *context;
};

/* The desktop's one input method. 中/英 is a state of the desktop, not of one
 * text box: the workspace button, the dock's pill and the keyboard page of
 * Settings all show `chinese`, and every box that is not a secret composes
 * through the same engine. A composition belongs to the box it was started in
 * (`owner`, its text buffer) and goes on only while that box keeps the focus. */
struct aik_ime {
	enum workspace_ime state;
	int chinese;    /* 1: the keys of a text box compose pinyin once the engine is ready; 0: they go in as typed */
	int pick;       /* a key the shell still owes the engine (a clicked candidate) */
	/* With the engine gone (IME_UNAVAILABLE): `relaunch` is 1 while the shell
	 * may still launch the engine again, and the switch asks for it by setting
	 * `restart`, which the shell answers with a launch or with the message that
	 * it has run out of them. */
	int relaunch, restart;
	char *owner;    /* buf of the box the composition in `reply` belongs to, NULL when none */
	int strip_x, strip_y, strip_w; /* the candidate strip of the last frame; strip_w is 0 without one */
	struct aik_ime_reply reply;    /* what the engine last answered: preedit, candidates, page */
};

struct composer {
	char draft[AIK_CHAT_PROMPT_BYTES + 1];
	char live[CHAT_LIVE_BYTES + 1];
	char notice[136];
	size_t length, pending;
	size_t cursor, anchor;
	unsigned char utf8[4];
	int enabled, source, editing, sending, full, canvas_design;
};

enum model_phase { MODEL_VIEW, MODEL_LOADING, MODEL_EDIT, MODEL_TESTING, MODEL_TESTED, MODEL_APPLYING };

enum model_preset {
	MODEL_PRESET_CUSTOM = 0,
	MODEL_PRESET_DEEPSEEK,
	MODEL_PRESET_OPENAI,
	MODEL_PRESET_ANTHROPIC,
	MODEL_PRESET_MOONSHOT,
	MODEL_PRESET_COUNT,
};

struct model_settings {
	struct aik_setup_request form;
	struct aik_setup_reply current;
	int enabled, saved;
	enum model_phase phase;
	enum model_preset preset;
	size_t field;
	size_t cursor[3], anchor[3];
	unsigned error, overflow;
};

struct chat_confirmation;
struct chat_tool_event;

/* Why a seat has no voice (shell.c, --voice-setup). The reason is fixed when
 * the process starts, so it is kept as this key and said when the Sound page
 * is drawn (workspace_voice_setup_text): a sentence translated at the start
 * would stay in the language the desktop started with after a switch. */
enum voice_setup { VOICE_SETUP_NONE, VOICE_SETUP_MODEL, VOICE_SETUP_RUNTIME };

struct workspace {
	char sid[65], title[160], status[24], selection[65];
	struct composer chat;
	struct chat_context usage; /* backend context usage behind the composer's ring */
	int send_on_enter;         /* Enter sends instead of inserting a line break */
	int context_open;          /* the context ring's detail card is expanded */
	int context_rect[4];       /* x, y, width, height of that card in the last frame */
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
	const char *voice_status;
	int voice_setup;	/* enum voice_setup: why there is no voice, kept as its key */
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
	char ram[56], disk[56], load[24], cpu[24], sampled_at[16], net_detail[128];
	unsigned long long cpu_ticks, cpu_idle;
	int cpu_seen, periodic_sample, network_ready, audio_ready;
	char settings_search[96];
	size_t settings_search_len, settings_search_cursor, settings_search_anchor, settings_search_pending;
	unsigned char settings_search_utf8[4];
	int settings_search_focused;
	char kb_test[192];
	size_t kb_test_len, kb_test_cursor, kb_test_anchor, kb_test_pending;
	unsigned char kb_test_utf8[4];
	int kb_test_focused;
	struct aik_input_layout chat_layout;
	struct aik_input_layout model_layouts[3];
	struct aik_input_layout search_layout;
	struct aik_input_layout kb_test_layout;
	struct workspace_target targets[96];
	size_t target_count;
};

enum { WORK_HIDE_X = 124, WORK_HIDE_Y = DESKTOP_DOCK_Y + 4, WORK_HIDE_W = 112, WORK_HIDE_H = 44 };

/* Hold-to-dictate button. The composer is laid out when it is drawn, because
 * it follows the navigation and detail columns, so the shell reads the
 * rectangle of the frame on screen through WORK_VOICE_X/Y/W/H. The rectangle
 * is empty while no dictation button is on screen. */
struct workspace_rect { int x, y, width, height; };
const struct workspace_rect *workspace_voice_rect(void);
#define WORK_VOICE_X (workspace_voice_rect()->x)
#define WORK_VOICE_Y (workspace_voice_rect()->y)
#define WORK_VOICE_W (workspace_voice_rect()->width)
#define WORK_VOICE_H (workspace_voice_rect()->height)
void workspace_confirm_draw(struct surface *, const struct chat_confirmation *, int focus);
int workspace_confirm_action(int x, int y);
void workspace_draw(struct workspace *w, struct surface *s, int64_t notice_count, int notices_open);
enum {
	WORKSPACE_EDGE_PREVIEW_X = 934, WORKSPACE_EDGE_PREVIEW_Y = 232,
	WORKSPACE_EDGE_TASK_HEIGHT = 58,
};

/* ---- Shared text input control (reusable by settings, composer and any
 * later canvas text field). All offsets are UTF-8 byte offsets; every helper
 * keeps cursor/anchor on a code point boundary and inside the buffer. ---- */

/* Draw one field and, with `layout`, remember where its glyphs went. */
void aik_input_draw(struct surface *s, const struct aik_input_view *view, struct aik_input_layout *layout);
/* Pointer shape over a field box: I-beam only where text can be entered. */
enum desktop_pointer aik_input_pointer(int x, int y, int box_x, int box_y, int box_w, int box_h,
				       enum aik_input_state state);
/* Byte offset a point maps to (the nearest glyph boundary, snapped to a
 * code point). Uses the layout of the last draw; falls back to an estimate. */
size_t aik_input_hit_offset(const struct aik_input_layout *layout, const char *text, size_t length,
			    int x, int y);
/* Re-derive length from the NUL terminator and pull cursor/anchor back into range. */
void aik_input_clamp(const char *text, size_t cap, size_t *length, size_t *cursor, size_t *anchor);
/* 1 when a byte may be inserted under these flags. */
int aik_input_accepts(unsigned flags, unsigned char value);
/* Insert at the cursor, replacing the selection. 0 (and *overflow = 1) when
 * the text would not fit. `secure` wipes the bytes that fall behind the text. */
int aik_input_insert(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor,
		     const char *bytes, size_t size, int secure, int *overflow);
int aik_input_backspace(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor, int secure);
int aik_input_edit_key(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor,
		       enum workspace_edit_key key, int secure);
/* Decode the terminal bytes of arrows, Home/End, Delete, Shift+arrows and Shift+Tab. */
enum workspace_edit_key aik_input_parse_sequence(const unsigned char *seq, size_t len);

void workspace_settings_draw(struct workspace *w, struct surface *s);
void workspace_open_edge_settings(struct workspace *w);
int workspace_edge_height(const struct workspace *w);
enum dsk_control workspace_settings_toggle(struct workspace *w, int status);
enum dsk_control workspace_settings_input(struct workspace *w, int key);
/* The Settings language row: pick 0 for Chinese, 1 for English, 2 to flip.
 * The switch takes effect at once and returns what desktop_lang_set
 * returned; when it could not be remembered the reason sits on the row's
 * status line (workspace_settings_lang_notice), in the language the switch
 * went to. Exported for its unit test. */
int workspace_settings_lang_pick(size_t pick);
const char *workspace_settings_lang_notice(void);
/* Why there is no voice on this seat (enum voice_setup), in the language on
 * show; NULL without a reason. */
const char *workspace_voice_setup_text(int setup);
/* The name of a session on show: its title, or the placeholder a session
 * without a title is stored under, in the language on show. */
const char *workspace_session_title(const char *stored);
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
/* Pointer shape for a logical point of the current frame, over the hit targets
 * of the last draw (workspace_draw / workspace_settings_draw). Editable text
 * fields answer DESKTOP_POINTER_TEXT; everything else is the arrow. */
enum desktop_pointer workspace_pointer(const struct workspace *w, int x, int y);
/* Mouse selection over a text field of the AI workspace or of Settings.
 * Returns 1 when the selection changed and the frame must be redrawn; call it
 * for every pointer motion while the left button is down (and once more on
 * release) while the AI workspace or the Settings window is the active view. */
int workspace_drag_select(struct workspace *w, int from_x, int from_y, int x, int y);
/* 1 while a text field owns the keyboard, i.e. edit keys belong to it. */
int workspace_has_text_focus(const struct workspace *w);
enum dsk_control workspace_edit_key(struct workspace *w, enum workspace_edit_key key);
/* Terminal edit sequence for the focused text field. Returns 1 when it was
 * consumed by the field (the caller then repaints with *action); returns 0
 * when no text field took it and the caller keeps its own key handling. */
int workspace_sequence(struct workspace *w, const unsigned char *seq, size_t len,
		       enum dsk_control *action);
int workspace_can_compose(const struct workspace *w);
int workspace_dictation(struct workspace *w, const char *text);

/* ---- The input method over every text box (see struct aik_input_field) ---- */

/* The desktop's one input method. The shell owns it: it starts the engine and
 * feeds it the keys of the box that has the focus. */
struct aik_ime *workspace_ime(void);
/* The box of the workspace or of Settings that holds the keyboard focus,
 * described for the input method: 1 and `field` filled in when there is one.
 * A box of Settings comes first; the composer comes when none does, for it
 * keeps its focus while Settings or the notice drawer is shown over the AI
 * workspace. */
int workspace_focus_field(struct workspace *w, struct aik_input_field *field);
/* Turn the one 中/英 switch. Nothing happens without an input method
 * (IME_ABSENT) or while its engine is starting. With the engine gone
 * (IME_UNAVAILABLE) the switch asks for Chinese and for the engine again: it
 * sets `restart`, and the shell launches the engine while it still may, or
 * has the composer say why it does not. */
void workspace_ime_toggle(struct workspace *w);
/* 1 when the keys of `field` go to the input method now: Chinese, the engine
 * ready, and the box not a secret. */
int aik_ime_active(const struct aik_input_field *field);
/* 1 while the composition on show was started in the box whose text is `buf`. */
int aik_ime_composing(const char *buf);
/* The pinyin typed so far in the box whose text is `buf`, to draw inline
 * before its caret; NULL when nothing is composed there. A box asks with its
 * own buffer and needs nothing else. */
const char *aik_ime_preedit(const char *buf);
/* Text the input method committed goes into the box at its caret, replacing
 * its selection, as the composer always took a candidate. Returns 1 when it
 * went in; 0, with changed(..., 1) when it did not fit. */
int aik_input_commit(const struct aik_input_field *field, const char *text);
/* A click at (x, y) on a candidate of the composition in the box `field`
 * describes: the candidate is picked for the shell to hand to the input method
 * before its next frame, and 1 is returned. 0 when the point is on none or the
 * composition on show is another box's. The strip lies over the page, so a
 * click on it is answered before the targets it covers. */
int aik_ime_candidate_click(const struct aik_input_field *field, int x, int y);
/* The candidates of the composition in the box `field` describes, in the strip
 * the composer uses: under the box, as wide as the box or as the composer's
 * strip, kept inside the Settings window while it is open and above the dock
 * otherwise, and over the box when the window ends right under it. The
 * composer and Settings draw theirs where they are. */
void workspace_ime_candidates(struct workspace *w, struct surface *s, const struct aik_input_field *field);
/* The same strip for a box outside workspace.c and Settings, kept inside the
 * frame from `left` to `right` and above `bottom`: the shell uses it for the
 * text boxes of the Files window, so that their candidates stay in it. */
void aik_ime_candidates(struct surface *s, const struct aik_input_field *field, int left, int right, int bottom);
int workspace_model_grabs(const struct workspace *w);
enum dsk_control workspace_input(struct workspace *w, unsigned char value);
enum dsk_control workspace_key(struct workspace *w, int command);

#endif
