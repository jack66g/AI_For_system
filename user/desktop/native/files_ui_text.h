/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_FILES_UI_TEXT_H
#define AIK_NATIVE_FILES_UI_TEXT_H
#include <stddef.h>
#include <stdint.h>

struct surface;

/* The cursor keys a terminal reports, and the modifiers reported with them. */
enum { FILES_KEY_UP, FILES_KEY_DOWN, FILES_KEY_LEFT, FILES_KEY_RIGHT, FILES_KEY_HOME, FILES_KEY_END, FILES_KEY_DELETE };
enum { FILES_MOD_SHIFT = 1, FILES_MOD_ALT = 2, FILES_MOD_CTRL = 4 };
/* Whether an escape sequence is a cursor key (arrows, Home, End, Delete, with
 * or without modifiers). Returns 1 and fills the key and its modifiers. */
int files_cursor_key(const unsigned char *seq, size_t len, int *code, int *modifiers);

/* One text box of the Files window (the search box and the name box). buf,
 * cap, length, cursor and anchor are what the desktop's input method needs to
 * know about a box: the caret is at byte `cursor`, the selection runs from
 * `anchor` to `cursor` and is empty when the two are equal. */
struct files_text {
	char *buf;		/* NUL-terminated text */
	size_t cap;		/* size of buf, the NUL included */
	size_t length;		/* text length in bytes */
	size_t cursor, anchor;
	unsigned char part[5];	/* the UTF-8 character being typed, byte by byte; five, not four: a character can be all four UTF-8 bytes long, and files_text_byte ends the held character with a NUL before it goes in, so the terminator needs a byte of its own */
	size_t pending, have;	/* continuation bytes still expected, bytes held */
	int overflow;		/* the last insertion did not fit */
};

struct files_text_style {
	uint32_t ink, paper, border, selection, guide, preedit;
	int size;		/* font size in logical pixels */
};

void files_text_init(struct files_text *, char *buf, size_t cap);
void files_text_set(struct files_text *, const char *text);
/* The buffer shortened behind the box's back (the engine clears the search
 * when the folder changes): the box follows what the buffer now holds. */
void files_text_resync(struct files_text *);
/* Text goes in at the caret, replacing the selection. Returns 0, or -1 and
 * sets overflow when it does not fit. */
int files_text_insert(struct files_text *, const char *text);
/* Removes the selection, or one character before (0) or after (1) the caret. */
void files_text_delete(struct files_text *, int forward);
void files_text_select_all(struct files_text *);
size_t files_text_before(const struct files_text *, size_t offset);
size_t files_text_after(const struct files_text *, size_t offset);
/* One key for the box: a byte when length is 1, or an escape sequence
 * (arrows, Home, End, Delete; with Shift they select). Returns 1 when the box
 * took it. */
int files_text_key(struct files_text *, const unsigned char *input, size_t length);
/* The same keys given separately: a byte, and an escape sequence. */
int files_text_byte(struct files_text *, unsigned char key);
int files_text_sequence(struct files_text *, const unsigned char *seq, size_t len);
/* The byte offset whose drawn position is nearest to pixel x. */
size_t files_text_offset_at(struct surface *, const struct files_text *, int pixels, int x, int origin);
/* Width in surface pixels of the text from `from` to `to`. */
int files_text_width(struct surface *, int pixels, const char *text, size_t from, size_t to);
/* Where one draw of the box puts text, caret and the input method's
 * composition, decided from measured widths alone (no font here): the widths
 * of buf up to the caret, up to the selection's two ends and up to its end,
 * the width of the composition, and the room and pad of the box. The
 * composition goes in where committing it would put it: at the start of a
 * selection it will replace, and that selection stays out of the line while
 * it lasts, so the two never draw over each other. Without a selection, or
 * without a composition, the line is the text around the caret as ever. */
struct files_text_plan {
	size_t head, tail;	/* buf[0,head) is drawn before the composition, buf[tail,length) after it */
	int hidden;		/* the selection between them is left out while it composes */
	int scroll, caret_x;	/* pixels the line starts left of its pad by, and where the caret then sits */
	int total;		/* pixels of everything drawn, composition included */
};
struct files_text_plan files_text_plan(const struct files_text *, int composing, int caret_width,
				       int sel_from, int sel_to, int text_width, int composed, int room, int pad);
/* The box at a logical rectangle: border, focus ring, selection, text, caret
 * and what the input method composes where it will be committed: from the
 * start of a selection it replaces, which is left out of the line meanwhile
 * (files_text_plan decides the layout). */
void files_text_draw(struct surface *, const struct files_text *, int x, int y, int width, int height,
		     const struct files_text_style *, int focused, const char *guide, const char *preedit);
#endif
