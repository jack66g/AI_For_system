/* SPDX-License-Identifier: GPL-2.0 */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "workspace.h"
#include "chat_process.h"
#include "ime_process.h"
#include "desktop_lang.h"	/* the Settings language row and the L_() labels */
#include "ui_lang.h"		/* UI_LANG_OK and the reason codes of the row */

#include <ctype.h>
#include <dirent.h>
#include <ifaddrs.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <net/if.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/statvfs.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

enum {
	PAPER = 0xf1f2ef, PANEL = 0xfdfefa, INK = 0x1f302a, MUTED = 0x4f6259,
	HEADER = 0x20292e, LIGHT = 0xf2f7ef, FOCUS = 0xe1eee6, LINE = 0xdadfd3,
	TEAL = 0x145647, AMBER = 0x79501c, WARN = 0x944524, SOFT = 0xf7f4eb,
	SIDEBAR_BG = 0xedf2f0, SIDEBAR_EDGE = 0xd4deda, SIDEBAR_ACTIVE = 0xd6eae4,
	INPUT_BG = 0xffffff, INPUT_BORDER = 0xb5c5c1, INPUT_FOCUS_BG = 0xf3faf8,
	INPUT_FOCUS_RING = 0xa9dbd1, INPUT_CARET = 0x0d584e, INPUT_SEL_BG = 0x1b6e5d,
	INPUT_SEL_INK = 0xffffff, INPUT_PREEDIT_BG = 0xdceee9,
	INPUT_RO_BG = 0xedf2f0, INPUT_RO_BORDER = 0xd1dad6, INPUT_RO_INK = 0x42554e,
	INPUT_RO_TAG_BG = 0xdfe7e4, INPUT_RO_TAG_INK = 0x546860,
	INPUT_DIS_BG = 0xe5eae7, INPUT_DIS_BORDER = 0xdce2de, INPUT_DIS_INK = 0x83938d,
	INPUT_PLACEHOLDER = 0x6f827b,
};
enum {
	LEFT = 28, LEFT_W = 882, TOP = 151, CONTENT_H = 710, INSET = 22, ROW_Y = 218, ROW_H = 60,
	SETTINGS_X = 160, SETTINGS_Y = 58, SETTINGS_W = 1120, SETTINGS_H = 770,
	SETTINGS_HEADER_H = 56, SETTINGS_SIDEBAR_W = 268,
	SETTINGS_CONTENT_X = SETTINGS_X + SETTINGS_SIDEBAR_W + 32,
	SETTINGS_CONTENT_W = SETTINGS_W - SETTINGS_SIDEBAR_W - 64,
};
/* Composer. The text box is as wide as the conversation column and grows
 * upwards from COMPOSER_BOTTOM while its content needs the rows, then scrolls
 * inside COMPOSER_MAX_ROWS. The action bar underneath holds the secondary
 * buttons on the left and, right-aligned, dictation, the context ring and the
 * send/stop button. */
enum {
	COMPOSER_FONT = 20, COMPOSER_LINE = 27, COMPOSER_PAD = 13,
	COMPOSER_MIN_ROWS = 2, COMPOSER_MAX_ROWS = 8,
	COMPOSER_BOTTOM = 767, COMPOSER_BAR_Y = 773, COMPOSER_BAR_H = 44,
	COMPOSER_SEND_W = 114, COMPOSER_VOICE_W = 121, COMPOSER_CANDIDATES_W = 838,
	/* The strip over the text box: 65 for the IME candidates, 4 clear. While a
	 * turn runs the strip only holds the notice, so the panel may come closer. */
	COMPOSER_STRIP = 69, COMPOSER_STRIP_H = 65, COMPOSER_NOTICE_Y = 27, COMPOSER_PANEL_GAP = 34,
	CONTEXT_RING = 42, CONTEXT_CARD_W = 400, CONTEXT_CARD_H = 260,
};

/* Layout uses a fixed aspect ratio. Rasterize at the device's fitted size. */
static void paint_box(struct surface *s, int x, int y, int width, int height,
		      int radius, uint32_t color)
{
	int left = x * s->width / FRAME_WIDTH;
	int top = y * s->height / FRAME_HEIGHT;
	int w = (x + width) * s->width / FRAME_WIDTH - left;
	int h = (y + height) * s->height / FRAME_HEIGHT - top;

	box(s, left, top, w > 0 ? w : 1, h > 0 ? h : 1, radius * s->width / FRAME_WIDTH, color);
}

static void paint_label(struct surface *s, int x, int y, int width, int size,
			int lines, uint32_t color, const char *value)
{
	int pixels = (size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;

	label(s, x * s->width / FRAME_WIDTH, y * s->height / FRAME_HEIGHT,
	      width * s->width / FRAME_WIDTH, pixels > 0 ? pixels : 1, lines, color, value);
}

/* ---------------- Shared UTF-8 text input control ---------------- */

static int is_utf8_cont(unsigned char c)
{
	return (c & 0xc0) == 0x80;
}

static size_t utf8_snap_back(const char *text, size_t len, size_t offset)
{
	if (!text || !len)
		return 0;
	if (offset > len)
		offset = len;
	while (offset > 0 && offset < len && is_utf8_cont((unsigned char)text[offset]))
		--offset;
	return offset;
}

static size_t utf8_prev(const char *text, size_t offset)
{
	if (!text || !offset)
		return 0;
	--offset;
	while (offset > 0 && is_utf8_cont((unsigned char)text[offset]))
		--offset;
	return offset;
}

static size_t utf8_next(const char *text, size_t len, size_t offset)
{
	if (!text || offset >= len)
		return len;
	++offset;
	while (offset < len && is_utf8_cont((unsigned char)text[offset]))
		++offset;
	return offset;
}

static size_t utf8_count_chars(const char *text, size_t len)
{
	size_t count = 0, pos = 0;

	if (!text)
		return 0;
	while (pos < len) {
		pos = utf8_next(text, len, pos);
		++count;
	}
	return count;
}

static wchar_t input_read_rune(const char *text, size_t len, size_t *offset, mbstate_t *state)
{
	wchar_t rune = L'?';
	size_t rem = len - *offset;
	size_t n = mbrtowc(&rune, text + *offset, rem, state);

	if (!n || n == (size_t)-1 || n == (size_t)-2) {
		n = 1;
		rune = L'?';
		*state = (mbstate_t){0};
	}
	*offset += n;
	return rune;
}

static wchar_t input_visible_rune(wchar_t rune)
{
	if (rune < 0x20 || (rune >= 0x7f && rune <= 0x9f) ||
	    (rune >= 0x2028 && rune <= 0x202e) || (rune >= 0x2066 && rune <= 0x2069))
		return L' ';
	return rune;
}

static int valid_input_codepoint(wchar_t point)
{
	return point >= L' ' && point <= 0x10ffff &&
	       !(point >= 0x7f && point <= 0x9f) && !(point >= 0xd800 && point <= 0xdfff);
}

static void blend_glyph_clipped(struct surface *s, int x, int baseline, uint32_t rgb,
				int clip_l, int clip_t, int clip_r, int clip_b)
{
	FT_GlyphSlot slot = s->face->glyph;
	const FT_Bitmap *bm = &slot->bitmap;
	int left = x + slot->bitmap_left;
	int top = baseline - slot->bitmap_top;
	const unsigned char fg[] = { (unsigned char)(rgb >> 16),
				     (unsigned char)(rgb >> 8), (unsigned char)rgb };

	if (bm->pixel_mode != FT_PIXEL_MODE_GRAY)
		return;
	if (clip_l < 0)
		clip_l = 0;
	if (clip_t < 0)
		clip_t = 0;
	if (clip_r > s->width)
		clip_r = s->width;
	if (clip_b > s->height)
		clip_b = s->height;
	for (unsigned row = 0; row < bm->rows; ++row) {
		int py = top + (int)row;
		const unsigned char *alpha = bm->pitch >= 0 ?
			bm->buffer + (size_t)row * bm->pitch :
			bm->buffer + (size_t)(bm->rows - 1 - row) * (size_t)-bm->pitch;

		if (py < clip_t || py >= clip_b)
			continue;
		for (unsigned col = 0; col < bm->width; ++col) {
			int px = left + (int)col;
			unsigned int coverage = alpha[col];
			unsigned char *out;

			if (px < clip_l || px >= clip_r || !coverage)
				continue;
			out = s->rgb + 3 * ((size_t)py * s->width + px);
			for (size_t channel = 0; channel < 3; ++channel)
				out[channel] = (unsigned char)((fg[channel] * coverage +
					out[channel] * (255 - coverage) + 127) / 255);
		}
	}
}

static void fill_rect_clipped(struct surface *s, int x, int y, int w, int h, uint32_t rgb,
			      int clip_l, int clip_t, int clip_r, int clip_b)
{
	int l = x > clip_l ? x : clip_l;
	int t = y > clip_t ? y : clip_t;
	int r = x + w < clip_r ? x + w : clip_r;
	int b = y + h < clip_b ? y + h : clip_b;

	if (l < 0) l = 0;
	if (t < 0) t = 0;
	if (r > s->width) r = s->width;
	if (b > s->height) b = s->height;
	if (l < r && t < b)
		box(s, l, t, r - l, b - t, 0, rgb);
}

static int16_t clamp_i16(int v)
{
	if (v < SHRT_MIN) return SHRT_MIN;
	if (v > SHRT_MAX) return SHRT_MAX;
	return (int16_t)v;
}

static int px_to_logical_x(const struct surface *s, int px)
{
	return s->width > 0 ? (px * FRAME_WIDTH + s->width / 2) / s->width : px;
}

static int px_to_logical_y(const struct surface *s, int py)
{
	return s->height > 0 ? (py * FRAME_HEIGHT + s->height / 2) / s->height : py;
}

static void record_glyph(struct aik_input_layout *layout, const struct surface *s,
			 size_t b0, size_t b1, int gx0, int gx1, int gy0, int gy1)
{
	if (!layout || b0 > UINT16_MAX || b1 > UINT16_MAX)
		return;
	if (layout->glyph_count == 0)
		layout->first_byte = b0;
	layout->last_byte = b1;
	if (layout->glyph_count >= AIK_INPUT_GLYPH_CACHE)
		return;
	layout->glyphs[layout->glyph_count++] = (struct aik_input_glyph){
		.byte_start = (uint16_t)b0,
		.byte_end = (uint16_t)b1,
		.x0 = clamp_i16(px_to_logical_x(s, gx0)),
		.x1 = clamp_i16(px_to_logical_x(s, gx1)),
		.y0 = clamp_i16(px_to_logical_y(s, gy0)),
		.y1 = clamp_i16(px_to_logical_y(s, gy1)),
	};
}

static int measure_rune_advance(struct surface *s, wchar_t rune)
{
	if (FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_DEFAULT))
		return 0;
	return (int)(s->face->glyph->advance.x >> 6);
}

/* Rows the text of `v` fills when wrapped the way aik_input_draw() wraps it,
 * and the row holding the caret. An IME preedit is laid out before the caret.
 * The composer asks for the row count to size its box; the draw asks for the
 * caret row to keep it in view. */
static int input_rows(struct surface *s, const struct aik_input_view *v, int *caret_row)
{
	int px_font = (v->font_size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;
	int tw = v->width - 24, px_w, line = 0, pen = 0, caret = 0, caret_done = 0;
	const char *text = v->text ? v->text : "";
	const char *nul = memchr(text, 0, v->length);
	const char *preedit = (v->state == AIK_INPUT_FOCUSED && v->preedit && v->preedit[0]) ? v->preedit : NULL;
	size_t len = nul ? (size_t)(nul - text) : v->length;
	size_t preedit_len = preedit ? strlen(preedit) : 0;
	size_t cursor = utf8_snap_back(text, len, v->cursor), pos = 0;
	mbstate_t st = {0};

	if (tw < 8)
		tw = 8;
	px_w = tw * s->width / FRAME_WIDTH;
	if (px_font < 1)
		px_font = 1;
	if (px_w < 1)
		px_w = 1;
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)px_font))
		return 1;
	while (pos <= len) {
		if (!caret_done && pos == cursor) {
			if (preedit) {
				mbstate_t pst = {0};
				size_t ppos = 0;

				while (ppos < preedit_len) {
					int adv = measure_rune_advance(s, input_visible_rune(
						input_read_rune(preedit, preedit_len, &ppos, &pst)));

					if (pen > 0 && pen + adv > px_w) {
						++line;
						pen = 0;
					}
					pen += adv;
				}
			}
			caret = line;
			caret_done = 1;
		}
		if (pos >= len)
			break;
		wchar_t rune = input_read_rune(text, len, &pos, &st);

		if (rune == L'\n') {
			++line;
			pen = 0;
			continue;
		}
		int adv = measure_rune_advance(s, input_visible_rune(rune));

		if (pen > 0 && pen + adv > px_w) {
			++line;
			pen = 0;
		}
		pen += adv;
	}
	if (!caret_done)
		caret = line;
	if (caret_row)
		*caret_row = caret;
	return line + 1;
}

/* Width of a one-line text at a logical font size, in device pixels. */
static int text_extent(struct surface *s, int size, const char *text)
{
	int px_font = (size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH, pen = 0;
	size_t pos = 0, len = strlen(text);
	mbstate_t state = {0};

	if (px_font < 1)
		px_font = 1;
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)px_font))
		return 0;
	while (pos < len)
		pen += measure_rune_advance(s, input_visible_rune(input_read_rune(text, len, &pos, &state)));
	return pen;
}

void aik_input_clamp(const char *text, size_t cap, size_t *length, size_t *cursor, size_t *anchor)
{
	size_t actual = 0;

	if (text && cap) {
		const char *nul = memchr(text, 0, cap);

		actual = nul ? (size_t)(nul - text) : cap - 1;
	}
	if (length)
		*length = actual;
	if (cursor)
		*cursor = utf8_snap_back(text, actual, *cursor);
	if (anchor)
		*anchor = utf8_snap_back(text, actual, *anchor);
}

static int aik_input_delete_sel_internal(char *buf, size_t cap, size_t *length,
					 size_t *cursor, size_t *anchor, int secure)
{
	size_t len = 0, a, b, removed;

	aik_input_clamp(buf, cap, &len, cursor, anchor);
	if (!cursor || !anchor || *cursor == *anchor) {
		if (length)
			*length = len;
		return 0;
	}
	a = *anchor < *cursor ? *anchor : *cursor;
	b = *anchor < *cursor ? *cursor : *anchor;
	removed = b - a;
	memmove(buf + a, buf + b, len - b + 1);
	len -= removed;
	if (secure && len < cap)
		explicit_bzero(buf + len, cap - len);
	*cursor = *anchor = a;
	if (length)
		*length = len;
	return 1;
}

int aik_input_accepts(unsigned flags, unsigned char value)
{
	if (flags & AIK_INPUT_FLAG_ASCII_NO_SPACE)
		return value > 32 && value < 127;
	return value >= 0x20 && value != 127;
}

int aik_input_insert(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor,
		     const char *bytes, size_t size, int secure, int *overflow)
{
	size_t len = 0, sel = 0, cur = 0, anc = 0;

	if (!buf || cap < 2 || !bytes)
		return 0;
	if (cursor) cur = *cursor;
	if (anchor) anc = *anchor;
	aik_input_clamp(buf, cap, &len, &cur, &anc);
	sel = anc > cur ? anc - cur : cur - anc;
	if (!size) {
		if (length) *length = len;
		if (cursor) *cursor = cur;
		if (anchor) *anchor = anc;
		return 0;
	}
	if (len - sel + size >= cap) {
		if (overflow)
			*overflow = 1;
		return 0;
	}
	if (sel)
		aik_input_delete_sel_internal(buf, cap, &len, &cur, &anc, secure);
	memmove(buf + cur + size, buf + cur, len - cur + 1);
	memcpy(buf + cur, bytes, size);
	len += size;
	cur += size;
	anc = cur;
	if (secure)
		explicit_bzero(buf + len, cap - len);
	if (length) *length = len;
	if (cursor) *cursor = cur;
	if (anchor) *anchor = anc;
	if (overflow) *overflow = 0;
	return 1;
}

int aik_input_backspace(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor, int secure)
{
	size_t len = 0, cur = 0, anc = 0, prev;

	if (!buf || !cap)
		return 0;
	if (cursor) cur = *cursor;
	if (anchor) anc = *anchor;
	aik_input_clamp(buf, cap, &len, &cur, &anc);
	if (cur != anc) {
		int rc = aik_input_delete_sel_internal(buf, cap, &len, &cur, &anc, secure);

		if (length) *length = len;
		if (cursor) *cursor = cur;
		if (anchor) *anchor = anc;
		return rc;
	}
	if (!cur) {
		if (length) *length = len;
		if (cursor) *cursor = cur;
		if (anchor) *anchor = anc;
		return 0;
	}
	prev = utf8_prev(buf, cur);
	memmove(buf + prev, buf + cur, len - cur + 1);
	len -= (cur - prev);
	if (secure && len < cap)
		explicit_bzero(buf + len, cap - len);
	cur = anc = prev;
	if (length) *length = len;
	if (cursor) *cursor = cur;
	if (anchor) *anchor = anc;
	return 1;
}

/* The ends of the line the caret is on. A multi-line buffer starts and ends
 * its lines at '\n'; in a single-line field both are the ends of the text. */
static size_t line_start(const char *text, size_t offset)
{
	while (offset && text[offset - 1] != '\n')
		--offset;
	return offset;
}

static size_t line_end(const char *text, size_t length, size_t offset)
{
	while (offset < length && text[offset] != '\n')
		++offset;
	return offset;
}

int aik_input_edit_key(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor,
		       enum workspace_edit_key key, int secure)
{
	size_t len = 0, cur = 0, anc = 0;

	if (!buf || !cap || !cursor || !anchor)
		return 0;
	cur = *cursor;
	anc = *anchor;
	aik_input_clamp(buf, cap, &len, &cur, &anc);
	switch (key) {
	case WORK_KEY_LEFT:
		if (cur != anc)
			cur = anc = (cur < anc ? cur : anc);
		else
			cur = anc = utf8_prev(buf, cur);
		break;
	case WORK_KEY_RIGHT:
		if (cur != anc)
			cur = anc = (cur > anc ? cur : anc);
		else
			cur = anc = utf8_next(buf, len, cur);
		break;
	case WORK_KEY_HOME:
		cur = anc = line_start(buf, cur);
		break;
	case WORK_KEY_END:
		cur = anc = line_end(buf, len, cur);
		break;
	case WORK_KEY_SHIFT_LEFT:
		cur = utf8_prev(buf, cur);
		break;
	case WORK_KEY_SHIFT_RIGHT:
		cur = utf8_next(buf, len, cur);
		break;
	case WORK_KEY_SHIFT_HOME:
		cur = line_start(buf, cur);
		break;
	case WORK_KEY_SHIFT_END:
		cur = line_end(buf, len, cur);
		break;
	case WORK_KEY_SELECT_ALL:
		anc = 0;
		cur = len;
		break;
	case WORK_KEY_DELETE:
		if (cur != anc) {
			aik_input_delete_sel_internal(buf, cap, &len, &cur, &anc, secure);
		} else if (cur < len) {
			size_t next = utf8_next(buf, len, cur);

			memmove(buf + cur, buf + next, len - next + 1);
			len -= (next - cur);
			if (secure && len < cap)
				explicit_bzero(buf + len, cap - len);
			anc = cur;
		}
		break;
	default:
		return 0;
	}
	if (length) *length = len;
	*cursor = cur;
	*anchor = anc;
	return 1;
}

/* Value of the modifier digits of a key sequence; 0 when they are not a
 * small decimal number. */
static int sequence_modifier(const unsigned char *digits, size_t count)
{
	int value = 0;

	if (!count || count > 2)
		return 0;
	for (size_t i = 0; i < count; ++i) {
		if (digits[i] < '0' || digits[i] > '9')
			return 0;
		value = value * 10 + digits[i] - '0';
	}
	return value;
}

/* Enter reported with a modifier: the parameter is 1 plus one bit each for
 * Shift (1), Alt (2) and Ctrl (4). */
static enum workspace_edit_key enter_key(int modifier)
{
	switch (modifier) {
	case 1: return WORK_KEY_ENTER;
	case 2: return WORK_KEY_SHIFT_ENTER;
	case 5: return WORK_KEY_CTRL_ENTER;
	default: return WORK_KEY_NONE;
	}
}

enum workspace_edit_key aik_input_parse_sequence(const unsigned char *seq, size_t len)
{
	if (!seq || len < 3 || seq[0] != 27)
		return WORK_KEY_NONE;
	if (len == 3 && (seq[1] == '[' || seq[1] == 'O')) {
		switch (seq[2]) {
		case 'A': return WORK_KEY_UP;
		case 'B': return WORK_KEY_DOWN;
		case 'C': return WORK_KEY_RIGHT;
		case 'D': return WORK_KEY_LEFT;
		case 'H': return WORK_KEY_HOME;
		case 'F': return WORK_KEY_END;
		case 'Z': return WORK_KEY_BACKTAB;
		default: return WORK_KEY_NONE;
		}
	}
	if (len == 4 && seq[1] == '[' && seq[3] == '~') {
		switch (seq[2]) {
		case '1': case '7': return WORK_KEY_HOME;
		case '3': return WORK_KEY_DELETE;
		case '4': case '8': return WORK_KEY_END;
		default: return WORK_KEY_NONE;
		}
	}
	if (len == 4 && seq[1] == '[' && seq[2] == '2') {
		switch (seq[3]) {
		case 'C': return WORK_KEY_SHIFT_RIGHT;
		case 'D': return WORK_KEY_SHIFT_LEFT;
		case 'H': return WORK_KEY_SHIFT_HOME;
		case 'F': return WORK_KEY_SHIFT_END;
		default: return WORK_KEY_NONE;
		}
	}
	if (len == 6 && !memcmp(seq, "\x1b[1;2", 5)) {
		switch (seq[5]) {
		case 'C': return WORK_KEY_SHIFT_RIGHT;
		case 'D': return WORK_KEY_SHIFT_LEFT;
		case 'H': return WORK_KEY_SHIFT_HOME;
		case 'F': return WORK_KEY_SHIFT_END;
		default: return WORK_KEY_NONE;
		}
	}
	if (len == 6 && seq[1] == '[' && !memcmp(seq + 3, ";2~", 3)) {
		if (seq[2] == '1' || seq[2] == '7')
			return WORK_KEY_SHIFT_HOME;
		if (seq[2] == '4' || seq[2] == '8')
			return WORK_KEY_SHIFT_END;
	}
	/* Enter with a modifier, as terminals that tell the chords apart report
	 * it: CSI u (ESC [ 13 ; modifier u, the modifier left out for a plain
	 * Enter) and xterm's modifyOtherKeys (ESC [ 27 ; modifier ; 13 ~). */
	if (len == 5 && !memcmp(seq, "\x1b[13u", 5))
		return WORK_KEY_ENTER;
	if (len > 6 && seq[len - 1] == 'u' && !memcmp(seq, "\x1b[13;", 5))
		return enter_key(sequence_modifier(seq + 5, len - 6));
	if (len > 9 && seq[len - 1] == '~' && !memcmp(seq, "\x1b[27;", 5) &&
	    !memcmp(seq + len - 4, ";13~", 4))
		return enter_key(sequence_modifier(seq + 5, len - 9));
	return WORK_KEY_NONE;
}

enum desktop_pointer aik_input_pointer(int x, int y, int box_x, int box_y, int box_w, int box_h,
				       enum aik_input_state state)
{
	if (state != AIK_INPUT_EDITABLE && state != AIK_INPUT_FOCUSED)
		return DESKTOP_POINTER_ARROW;
	return (x >= box_x && x < box_x + box_w && y >= box_y && y < box_y + box_h) ?
		DESKTOP_POINTER_TEXT : DESKTOP_POINTER_ARROW;
}

size_t aik_input_hit_offset(const struct aik_input_layout *layout, const char *text, size_t length,
			    int x, int y)
{
	size_t len = 0;

	if (text && length) {
		const char *nul = memchr(text, 0, length);

		len = nul ? (size_t)(nul - text) : length;
	}
	if (!len)
		return 0;
	if (!layout || !layout->valid) {
		int start_x = layout ? layout->text_x : 0;
		int fsize = (layout && layout->font_size > 0) ? layout->font_size : 17;
		int pen = start_x;
		size_t pos = 0;

		if (x <= pen)
			return 0;
		while (pos < len) {
			size_t next = utf8_next(text, len, pos);
			int adv = (next - pos > 1) ? fsize : (fsize * 55 + 50) / 100;

			if (x < pen + adv / 2)
				return pos;
			pen += adv;
			pos = next;
		}
		return len;
	}
	if (!layout->glyph_count)
		return utf8_snap_back(text, len, layout->first_byte);

	size_t row_begin = 0, row_end = layout->glyph_count;

	if (layout->lines > 1) {
		int best_y0 = layout->glyphs[0].y0;
		int best_dist = INT_MAX;

		for (size_t i = 0; i < layout->glyph_count; ++i) {
			int gy0 = layout->glyphs[i].y0;
			int gy1 = layout->glyphs[i].y1;
			int dist = y < gy0 ? gy0 - y : y >= gy1 ? y - gy1 + 1 : 0;

			if (dist < best_dist) {
				best_dist = dist;
				best_y0 = gy0;
			}
		}
		size_t first = layout->glyph_count, last = 0;

		for (size_t i = 0; i < layout->glyph_count; ++i) {
			if (layout->glyphs[i].y0 == best_y0) {
				if (first == layout->glyph_count)
					first = i;
				last = i + 1;
			}
		}
		if (first < last) {
			row_begin = first;
			row_end = last;
		}
	}
	if (x <= layout->glyphs[row_begin].x0)
		return utf8_snap_back(text, len, layout->glyphs[row_begin].byte_start);
	for (size_t i = row_begin; i < row_end; ++i) {
		const struct aik_input_glyph *g = &layout->glyphs[i];
		int mid = (g->x0 + g->x1) / 2;

		if (x < mid)
			return utf8_snap_back(text, len, g->byte_start);
		if (x <= g->x1)
			return utf8_snap_back(text, len, g->byte_end);
	}
	return utf8_snap_back(text, len, layout->glyphs[row_end - 1].byte_end);
}

void aik_input_draw(struct surface *s, const struct aik_input_view *v, struct aik_input_layout *layout)
{
	if (!s || !s->rgb || !s->face || s->width <= 0 || s->height <= 0 ||
	    !v || v->width <= 0 || v->height <= 0)
		return;

	int font_size = v->font_size > 0 ? v->font_size : 17;
	int lines = v->lines > 0 ? v->lines : 1;
	int radius = v->radius >= 0 ? v->radius : 7;
	int show_badge = (v->flags & AIK_INPUT_FLAG_BADGE) && lines <= 1 &&
			 (v->state == AIK_INPUT_READONLY || v->state == AIK_INPUT_DISABLED) &&
			 v->width >= 180 && v->height >= 34;
	int badge_reserve = show_badge ? 58 : 0;
	uint32_t border_col, bg_col, ink_col, ph_col;

	switch (v->state) {
	case AIK_INPUT_FOCUSED:
		border_col = TEAL;
		bg_col = INPUT_FOCUS_BG;
		ink_col = INK;
		ph_col = INPUT_PLACEHOLDER;
		paint_box(s, v->x - 2, v->y - 2, v->width + 4, v->height + 4, radius + 2, INPUT_FOCUS_RING);
		paint_box(s, v->x, v->y, v->width, v->height, radius, border_col);
		paint_box(s, v->x + 2, v->y + 2, v->width - 4, v->height - 4,
			  radius > 2 ? radius - 2 : 0, bg_col);
		break;
	case AIK_INPUT_READONLY:
		border_col = INPUT_RO_BORDER;
		bg_col = INPUT_RO_BG;
		ink_col = INPUT_RO_INK;
		ph_col = INPUT_RO_TAG_INK;
		paint_box(s, v->x, v->y, v->width, v->height, radius, border_col);
		paint_box(s, v->x + 1, v->y + 1, v->width - 2, v->height - 2,
			  radius > 1 ? radius - 1 : 0, bg_col);
		break;
	case AIK_INPUT_DISABLED:
		border_col = INPUT_DIS_BORDER;
		bg_col = INPUT_DIS_BG;
		ink_col = INPUT_DIS_INK;
		ph_col = INPUT_DIS_INK;
		paint_box(s, v->x, v->y, v->width, v->height, radius, border_col);
		paint_box(s, v->x + 1, v->y + 1, v->width - 2, v->height - 2,
			  radius > 1 ? radius - 1 : 0, bg_col);
		break;
	case AIK_INPUT_EDITABLE:
	default:
		border_col = INPUT_BORDER;
		bg_col = INPUT_BG;
		ink_col = INK;
		ph_col = INPUT_PLACEHOLDER;
		paint_box(s, v->x, v->y, v->width, v->height, radius, border_col);
		paint_box(s, v->x + 1, v->y + 1, v->width - 2, v->height - 2,
			  radius > 1 ? radius - 1 : 0, bg_col);
		break;
	}
	if (show_badge) {
		const char *badge = v->state == AIK_INPUT_READONLY ? L_("只读") : L_("禁用");
		int pill = surface_text_room(s, 13, 30, badge) + 14;

		int bx = v->x + v->width - pill - 10;
		int by = v->y + (v->height - 22) / 2;
		uint32_t pill_bg = v->state == AIK_INPUT_READONLY ? INPUT_RO_TAG_BG : 0xd8dfdb;
		uint32_t pill_ink = v->state == AIK_INPUT_READONLY ? INPUT_RO_TAG_INK : 0x73837d;

		paint_box(s, bx, by, pill, 22, 5, pill_bg);
		paint_label(s, bx + 8, by + 3, pill - 14, 13, 1, pill_ink, badge);
	}

	int pad_x = 12;
	int line_step = font_size + 7;
	int content_h = lines * font_size + (lines - 1) * 7;
	int pad_y = (v->height - content_h) / 2;

	if (pad_y < 6)
		pad_y = 6;
	int tx = v->x + pad_x;
	int ty = v->y + pad_y;
	int tw = v->width - 2 * pad_x - badge_reserve;

	if (tw < 8)
		tw = 8;
	int px_font = (font_size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;
	int px_left = tx * s->width / FRAME_WIDTH;
	int px_top = ty * s->height / FRAME_HEIGHT;
	int px_w = tw * s->width / FRAME_WIDTH;
	int px_line_step = (line_step * s->height + FRAME_HEIGHT / 2) / FRAME_HEIGHT;
	int clip_l = px_left - 2;
	int clip_r = px_left + px_w + 3;
	int clip_t = (v->y + 3) * s->height / FRAME_HEIGHT;
	int clip_b = (v->y + v->height - 3) * s->height / FRAME_HEIGHT;

	if (px_font < 1) px_font = 1;
	if (px_w < 1) px_w = 1;
	if (px_line_step < px_font + 2) px_line_step = px_font + 2;

	const char *text = v->text ? v->text : "";
	size_t len = v->length;
	const char *nul = memchr(text, 0, len);

	if (nul)
		len = (size_t)(nul - text);
	size_t cursor = utf8_snap_back(text, len, v->cursor);
	size_t anchor = utf8_snap_back(text, len, v->anchor);
	size_t sel_a = anchor < cursor ? anchor : cursor;
	size_t sel_b = anchor < cursor ? cursor : anchor;
	int focused = v->state == AIK_INPUT_FOCUSED;
	int has_sel = focused && sel_a < sel_b;
	const char *preedit = (focused && v->preedit && v->preedit[0]) ? v->preedit : NULL;
	size_t preedit_len = preedit ? strlen(preedit) : 0;
	int masked = (v->flags & AIK_INPUT_FLAG_MASKED) != 0;
	wchar_t mask_rune = FT_Get_Char_Index(s->face, 0x2022) ? (wchar_t)0x2022 : L'*';
	/* The horizontal scroll lives in device pixels so it never drifts. */
	int scroll_px = (layout && layout->valid) ? layout->scroll_px : 0;

	if (layout) {
		layout->valid = 1;
		layout->drawn = 1;
		layout->box_x = v->x;
		layout->box_y = v->y;
		layout->box_w = v->width;
		layout->box_h = v->height;
		layout->text_x = tx;
		layout->text_y = ty;
		layout->text_w = tw;
		layout->font_size = font_size;
		layout->lines = lines;
		layout->glyph_count = 0;
		layout->first_byte = 0;
		layout->last_byte = len;
	}
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)px_font)) {
		if (layout)
			layout->drawn = 0;
		return;
	}

	int caret_px_x = px_left;
	int caret_px_y = px_top - 1;
	int caret_px_h = px_font + 5;

	if (!len && !preedit) {
		scroll_px = 0;
		if (v->placeholder && v->placeholder[0])
			paint_label(s, tx, ty, tw, font_size, lines, ph_col, v->placeholder);
	} else if (lines <= 1) {
		/* Single-line pass 1: measure total width & exact caret x. */
		mbstate_t st = {0};
		size_t pos = 0;
		int pen = 0, caret_pen = 0, caret_done = 0;

		while (pos < len) {
			if (!caret_done && pos == cursor) {
				if (preedit) {
					mbstate_t pst = {0};
					size_t ppos = 0;

					while (ppos < preedit_len)
						pen += measure_rune_advance(s, input_visible_rune(
							input_read_rune(preedit, preedit_len, &ppos, &pst)));
				}
				caret_pen = pen;
				caret_done = 1;
			}
			wchar_t rune = input_read_rune(text, len, &pos, &st);
			wchar_t disp = masked ? mask_rune : input_visible_rune(rune);

			pen += measure_rune_advance(s, disp);
		}
		if (!caret_done) {
			if (preedit) {
				mbstate_t pst = {0};
				size_t ppos = 0;

				while (ppos < preedit_len)
					pen += measure_rune_advance(s, input_visible_rune(
						input_read_rune(preedit, preedit_len, &ppos, &pst)));
			}
			caret_pen = pen;
		}
		int total_px = pen;
		int pad_edge = px_font > 8 ? 8 : px_font;

		if (total_px <= px_w - 4) {
			scroll_px = 0;
		} else {
			if (scroll_px < 0)
				scroll_px = 0;
			if (caret_pen - scroll_px > px_w - pad_edge)
				scroll_px = caret_pen - (px_w - pad_edge);
			if (caret_pen - scroll_px < pad_edge)
				scroll_px = caret_pen > pad_edge ? caret_pen - pad_edge : 0;
			if (scroll_px > total_px - (px_w - pad_edge))
				scroll_px = total_px - (px_w - pad_edge);
			if (scroll_px < 0)
				scroll_px = 0;
		}

		/* Single-line pass 2: draw selection, preedit, glyphs and cache geometry. */
		st = (mbstate_t){0};
		pos = 0;
		pen = 0;
		caret_done = 0;
		int baseline = px_top + px_font;

		while (pos <= len) {
			if (!caret_done && pos == cursor) {
				if (preedit) {
					mbstate_t pst = {0};
					size_t ppos = 0;

					while (ppos < preedit_len) {
						wchar_t pr = input_visible_rune(
							input_read_rune(preedit, preedit_len, &ppos, &pst));
						int adv = measure_rune_advance(s, pr);
						int gx = px_left + pen - scroll_px;

						fill_rect_clipped(s, gx, px_top - 1, adv, px_font + 4,
								  INPUT_PREEDIT_BG, clip_l, clip_t, clip_r, clip_b);
						fill_rect_clipped(s, gx, baseline + 2, adv, 2,
								  TEAL, clip_l, clip_t, clip_r, clip_b);
						if (!FT_Load_Char(s->face, (FT_ULong)pr, FT_LOAD_RENDER))
							blend_glyph_clipped(s, gx, baseline, TEAL,
									    clip_l, clip_t, clip_r, clip_b);
						pen += adv;
					}
				}
				caret_px_x = px_left + pen - scroll_px;
				caret_done = 1;
			}
			if (pos >= len)
				break;
			size_t b0 = pos;
			wchar_t rune = input_read_rune(text, len, &pos, &st);
			size_t b1 = pos;
			wchar_t disp = masked ? mask_rune : input_visible_rune(rune);
			int adv = measure_rune_advance(s, disp);
			int gx = px_left + pen - scroll_px;
			int selected = has_sel && b0 >= sel_a && b1 <= sel_b;

			if (gx + adv >= clip_l && gx <= clip_r) {
				record_glyph(layout, s, b0, b1, gx, gx + adv, px_top, px_top + px_line_step);
				if (selected)
					fill_rect_clipped(s, gx, px_top - 1, adv > 0 ? adv : 1, px_font + 5,
							  INPUT_SEL_BG, clip_l, clip_t, clip_r, clip_b);
				if (!FT_Load_Char(s->face, (FT_ULong)disp, FT_LOAD_RENDER))
					blend_glyph_clipped(s, gx, baseline, selected ? INPUT_SEL_INK : ink_col,
							    clip_l, clip_t, clip_r, clip_b);
			}
			pen += adv;
		}
	} else {
		/* Multi-line pass 1: wrap text + inline preedit and locate caret line. */
		int caret_line = 0, total_lines = input_rows(s, v, &caret_line);
		int first_line = 0;

		if (total_lines > lines && caret_line >= lines)
			first_line = caret_line - (lines - 1);
		scroll_px = 0;

		/* Multi-line pass 2: render visible lines [first_line, first_line + lines). */
		mbstate_t st = {0};
		size_t pos = 0;
		int cur_line = 0, pen = 0, caret_done = 0;

		while (pos <= len) {
			if (!caret_done && pos == cursor) {
				if (preedit) {
					mbstate_t pst = {0};
					size_t ppos = 0;

					while (ppos < preedit_len) {
						wchar_t pr = input_visible_rune(
							input_read_rune(preedit, preedit_len, &ppos, &pst));
						int adv = measure_rune_advance(s, pr);

						if (pen > 0 && pen + adv > px_w) {
							++cur_line;
							pen = 0;
						}
						if (cur_line >= first_line && cur_line < first_line + lines) {
							int gy = px_top + (cur_line - first_line) * px_line_step;
							int gx = px_left + pen;

							fill_rect_clipped(s, gx, gy - 1, adv, px_font + 4,
									  INPUT_PREEDIT_BG, clip_l, clip_t, clip_r, clip_b);
							fill_rect_clipped(s, gx, gy + px_font + 2, adv, 2,
									  TEAL, clip_l, clip_t, clip_r, clip_b);
							if (!FT_Load_Char(s->face, (FT_ULong)pr, FT_LOAD_RENDER))
								blend_glyph_clipped(s, gx, gy + px_font, TEAL,
										    clip_l, clip_t, clip_r, clip_b);
						}
						pen += adv;
					}
				}
				caret_px_x = px_left + pen;
				caret_px_y = px_top + (cur_line - first_line) * px_line_step - 1;
				caret_done = 1;
			}
			if (pos >= len)
				break;
			size_t b0 = pos;
			wchar_t rune = input_read_rune(text, len, &pos, &st);
			size_t b1 = pos;

			if (rune == L'\n') {
				++cur_line;
				pen = 0;
				continue;
			}
			wchar_t disp = masked ? mask_rune : input_visible_rune(rune);
			int adv = measure_rune_advance(s, disp);

			if (pen > 0 && pen + adv > px_w) {
				++cur_line;
				pen = 0;
			}
			if (cur_line >= first_line && cur_line < first_line + lines) {
				int gy = px_top + (cur_line - first_line) * px_line_step;
				int gx = px_left + pen;
				int selected = has_sel && b0 >= sel_a && b1 <= sel_b;

				record_glyph(layout, s, b0, b1, gx, gx + adv, gy, gy + px_line_step);
				if (selected)
					fill_rect_clipped(s, gx, gy - 1, adv > 0 ? adv : 1, px_font + 5,
							  INPUT_SEL_BG, clip_l, clip_t, clip_r, clip_b);
				if (!FT_Load_Char(s->face, (FT_ULong)disp, FT_LOAD_RENDER))
					blend_glyph_clipped(s, gx, gy + px_font,
							    selected ? INPUT_SEL_INK : ink_col,
							    clip_l, clip_t, clip_r, clip_b);
			}
			pen += adv;
		}
	}

	if (focused) {
		int cw = (2 * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;

		if (cw < 2) cw = 2;
		if (caret_px_x < px_left) caret_px_x = px_left;
		if (caret_px_x > px_left + px_w - cw) caret_px_x = px_left + px_w - cw;
		fill_rect_clipped(s, caret_px_x, caret_px_y, cw, caret_px_h, INPUT_CARET,
				  clip_l, clip_t, clip_r + cw, clip_b);
		if (layout) {
			layout->caret_x = px_to_logical_x(s, caret_px_x);
			layout->caret_y = px_to_logical_y(s, caret_px_y);
			layout->caret_h = px_to_logical_y(s, caret_px_h);
		}
	}
	if (layout) {
		layout->scroll_px = scroll_px;
		layout->scroll_x = px_to_logical_x(s, scroll_px);
	}
}

/* ---------------- Workspace state & system sampling ---------------- */

const char *workspace_state_text(const char *state)
{
	if (!strcmp(state, "active")) return L_("空闲");
	if (!strcmp(state, "running")) return L_("运行中");
	if (!strcmp(state, "pending")) return L_("待派发");
	if (!strcmp(state, "dispatched")) return L_("已派发");
	if (!strcmp(state, "in_review")) return L_("待审阅");
	if (!strcmp(state, "rework")) return L_("待返工");
	if (!strcmp(state, "done")) return L_("已完成");
	if (!strcmp(state, "archived")) return L_("已归档");
	if (!strcmp(state, "escalated")) return L_("已转人工");
	if (!strcmp(state, "interrupted") || !strcmp(state, "cancelled")) return L_("已中断");
	if (!strcmp(state, "error") || !strcmp(state, "failed")) return L_("出错");
	return state[0] ? state : L_("待同步");
}

static uint32_t task_color(const char *state)
{
	if (!strcmp(state, "done") || !strcmp(state, "running") || !strcmp(state, "dispatched"))
		return TEAL;
	if (!strcmp(state, "in_review") || !strcmp(state, "pending"))
		return AMBER;
	if (!strcmp(state, "error") || !strcmp(state, "failed"))
		return WARN;
	return MUTED;
}

static size_t selected_index(const struct workspace *w)
{
	for (size_t i = 0; i < w->task_count; ++i)
		if (!strcmp(w->selection, w->tasks[i].id))
			return i;
	return w->task_start;
}

static int seek_task(struct workspace *w, size_t index)
{
	if (index >= w->task_count)
		return 0;
	strcpy(w->selection, w->tasks[index].id);
	w->task_start = index / TASK_PAGE * TASK_PAGE;
	w->history_open = 0;
	w->panel = WORKSPACE_MAIN;
	return 1;
}

static const struct task_row *current_task(const struct workspace *w)
{
	if (!w->connected || !w->tasks_ready || !w->task_count)
		return NULL;
	size_t index = selected_index(w);

	return &w->tasks[index < w->task_count ? index : 0];
}

static const struct task_row *find_task(const struct task_row *rows, size_t count, const char *id)
{
	for (size_t i = 0; i < count; ++i)
		if (!strcmp(rows[i].id, id))
			return &rows[i];
	return NULL;
}

struct workspace_task_ref workspace_side_task(const struct workspace *w)
{
	const struct canvas_edge_target *pin = &w->edge_target;
	struct workspace_task_ref target = { .sid = w->sid };

	if (!w->connected)
		return target;
	if (!pin->sid[0]) {
		target.task = current_task(w);
		return target;
	}
	target.sid = pin->sid;
	if (!strcmp(w->edge_snapshot.sid, pin->sid) && !strcmp(w->edge_snapshot.task, pin->task)) {
		target.task = w->edge_snapshot_task.id[0] ? &w->edge_snapshot_task : NULL;
		return target;
	}
	if (!strcmp(pin->sid, w->sid) && w->tasks_ready)
		target.task = find_task(w->tasks, w->task_count, pin->task);
	if (!target.task && w->overview_ready)
		for (size_t i = 0; i < w->session_count; ++i)
			if (!strcmp(w->sessions[i].sid, pin->sid)) {
				target.task = find_task(w->sessions[i].tasks, w->sessions[i].task_count, pin->task);
				break;
			}
	return target;
}

int workspace_focus_task(struct workspace *w, const char *id)
{
	for (size_t i = 0; i < w->task_count; ++i)
		if (!strcmp(w->tasks[i].id, id))
			return seek_task(w, i);
	if (w->connected && !strcmp(w->edge_snapshot.sid, w->sid) &&
	    !strcmp(w->edge_target.task, id) && !strcmp(w->edge_snapshot_task.id, id)) {
		size_t kept = w->task_count < TASK_WINDOW ? w->task_count++ : TASK_WINDOW - 1;

		memmove(w->tasks + 1, w->tasks, kept * sizeof(w->tasks[0]));
		w->tasks[0] = w->edge_snapshot_task;
		return seek_task(w, 0);
	}
	return 0;
}

void workspace_record(struct workspace *w, const char *sid, const char *title,
		      const struct task_row *task)
{
	size_t slot = 0;
	struct workspace_activity incoming = { .task = *task };

	while (slot < w->activity_count) {
		const struct workspace_activity *entry = &w->activity[slot];

		if (!strcmp(entry->sid, sid) && !strcmp(entry->task.id, task->id)) {
			if (!strcmp(entry->task.state, task->state) && !strcmp(entry->task.title, task->title))
				return;
			break;
		}
		++slot;
	}
	if (slot == w->activity_count && w->activity_count < ACTIVITY_WINDOW)
		++w->activity_count;
	if (slot == ACTIVITY_WINDOW)
		--slot;
	snprintf(incoming.sid, sizeof(incoming.sid), "%s", sid);
	snprintf(incoming.session_title, sizeof(incoming.session_title), "%s", title);
	memmove(w->activity + 1, w->activity, slot * sizeof(*w->activity));
	memmove(w->unread + 1, w->unread, slot * sizeof(*w->unread));
	w->activity[0] = incoming;
	w->unread[0] = strcmp(task->state, "pending") && strcmp(task->state, "running") &&
			 strcmp(task->state, "dispatched");
}

static int read_cpu(unsigned long long *ticks, unsigned long long *idle)
{
	FILE *input = fopen("/proc/stat", "r");
	unsigned long long fields[8] = {0};
	unsigned long long total = 0;
	char line[256];
	int count = 0;

	if (!input)
		return -1;
	if (fgets(line, sizeof(line), input))
		count = sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
			      &fields[0], &fields[1], &fields[2], &fields[3],
			      &fields[4], &fields[5], &fields[6], &fields[7]);
	fclose(input);
	if (count < 4)
		return -1;
	for (int i = 0; i < count; ++i) {
		if (ULLONG_MAX - total < fields[i])
			return -1;
		total += fields[i];
	}
	*ticks = total;
	*idle = fields[3] + fields[4];
	return 0;
}

static void sample_cpu(struct workspace *w)
{
	unsigned long long ticks, idle;

	if (read_cpu(&ticks, &idle)) {
		strcpy(w->cpu, L_("不可用"));
		w->cpu_seen = 0;
		return;
	}
	if (!w->cpu_seen || ticks < w->cpu_ticks || idle < w->cpu_idle) {
		strcpy(w->cpu, L_("采样中"));
	} else if (ticks > w->cpu_ticks) {
		unsigned long long all = ticks - w->cpu_ticks;
		unsigned long long unused = idle - w->cpu_idle;

		if (unused <= all)
			snprintf(w->cpu, sizeof(w->cpu), "%.1f%%", 100.0 * (all - unused) / all);
		else
			strcpy(w->cpu, L_("采样中"));
	}
	w->cpu_ticks = ticks;
	w->cpu_idle = idle;
	w->cpu_seen = 1;
}

static int sample_network(char *detail, size_t cap)
{
	struct ifaddrs *list;
	int ready = 0;
	size_t used = 0;

	if (detail && cap)
		detail[0] = 0;
	if (getifaddrs(&list))
		return 0;
	for (const struct ifaddrs *p = list; p; p = p->ifa_next) {
		if (!p->ifa_addr ||
		    (p->ifa_addr->sa_family != AF_INET && p->ifa_addr->sa_family != AF_INET6) ||
		    (p->ifa_flags & (IFF_UP | IFF_RUNNING | IFF_LOOPBACK)) != (IFF_UP | IFF_RUNNING))
			continue;
		ready = 1;
		if (detail && cap && p->ifa_name && !strstr(detail, p->ifa_name)) {
			int n = snprintf(detail + used, cap - used, "%s%s (%s)",
					 used ? " · " : "", p->ifa_name,
					 p->ifa_addr->sa_family == AF_INET ? "IPv4" : "IPv6");

			if (n > 0 && (size_t)n < cap - used)
				used += (size_t)n;
		}
	}
	freeifaddrs(list);
	if (detail && cap && !detail[0])
		snprintf(detail, cap, "%s", L_("暂无活动的非回环网络接口"));
	return ready;
}

static int audio_ready(void)
{
	DIR *audio = opendir("/dev/snd");
	int ready = 0;

	if (!audio)
		return 0;
	for (const struct dirent *p; (p = readdir(audio));)
		if (!strncmp(p->d_name, "controlC", 8) && !faccessat(dirfd(audio), p->d_name, R_OK, 0)) {
			ready = 1;
			break;
		}
	closedir(audio);
	return ready;
}

/* Bring the context usage of the open session up to date. Without a verified
 * chat source there is nothing to read; with one, chat_process_context()
 * decides from its cache whether the backend ledger is read again. */
static void context_sync(struct workspace *w)
{
	if (!w->chat.source || !w->sid[0])
		w->usage = (struct chat_context){0};
	else
		chat_process_context(&w->usage, w->sid, w->model.enabled ? w->model.current.model : "");
}

void workspace_sample(struct workspace *w)
{
	const double kib_per_gib = 1024.0 * 1024;
	struct statvfs root;
	struct tm local;
	time_t now = time(NULL);
	unsigned long long total = 0, available = 0;
	int have_available = 0;
	double average;
	char line[256];
	FILE *mem = fopen("/proc/meminfo", "r");

	sample_cpu(w);
	w->network_ready = sample_network(w->net_detail, sizeof(w->net_detail));
	w->audio_ready = audio_ready();
	strcpy(w->ram, L_("不可用"));
	strcpy(w->disk, L_("不可用"));
	strcpy(w->load, L_("不可用"));
	if (mem) {
		while (fgets(line, sizeof(line), mem)) {
			if (sscanf(line, "MemTotal: %llu", &total) == 1)
				continue;
			if (sscanf(line, "MemAvailable: %llu", &available) == 1)
				have_available = 1;
		}
		fclose(mem);
	}
	if (total && have_available && available <= total)
		snprintf(w->ram, sizeof(w->ram), "%.2f / %.2f GiB",
			 (total - available) / kib_per_gib, total / kib_per_gib);
	if (!statvfs("/", &root))
		snprintf(w->disk, sizeof(w->disk), L_("可用 %.2f GiB"),
			 (double)root.f_bavail * root.f_frsize / (1024 * kib_per_gib));
	FILE *cpu = fopen("/proc/loadavg", "r");
	if (cpu) {
		if (fscanf(cpu, "%lf", &average) == 1 && average >= 0)
			snprintf(w->load, sizeof(w->load), "%.2f", average);
		fclose(cpu);
	}
	if (!localtime_r(&now, &local) ||
	    !strftime(w->sampled_at, sizeof(w->sampled_at), "%H:%M:%S", &local))
		strcpy(w->sampled_at, L_("未知"));
	/* The two-second tick also follows a compaction another front end ran. */
	context_sync(w);
}

/* ---------------- Hit targets & common controls ---------------- */

static void target_with_pointer(struct workspace *w, int x, int y, int width, int height,
				enum workspace_action action, size_t index, enum desktop_pointer pointer)
{
	if (w->target_count >= sizeof(w->targets) / sizeof(w->targets[0]))
		return;
	w->targets[w->target_count++] = (struct workspace_target){
		.x = x, .y = y, .width = width, .height = height,
		.action = action, .index = index, .pointer = pointer,
	};
}

static void target(struct workspace *w, int x, int y, int width, int height,
		   enum workspace_action action, size_t index)
{
	target_with_pointer(w, x, y, width, height, action, index, DESKTOP_POINTER_ARROW);
}

static void text_target(struct workspace *w, int x, int y, int width, int height,
			enum workspace_action action, size_t index)
{
	target_with_pointer(w, x, y, width, height, action, index, DESKTOP_POINTER_TEXT);
}

static void button_sized(struct workspace *w, struct surface *s, int x, int y, int width, int height,
			 int font_size, const char *text, enum workspace_action action, size_t index, int theme)
{
	int ty = y + (height - font_size) / 2 - 2;

	if (ty < y + 3)
		ty = y + 3;
	paint_box(s, x, y, width, height, 7, theme < 0 ? SOFT : theme ? TEAL : FOCUS);
	paint_label(s, x + 12, ty, width - 24, font_size, 1, theme < 0 ? MUTED : theme ? LIGHT : TEAL, text);
	if (theme >= 0)
		target(w, x, y, width, height, action, index);
}

static void button(struct workspace *w, struct surface *s, int x, int y, int width,
		   const char *text, enum workspace_action action, int theme)
{
	button_sized(w, s, x, y, width, 44, 17, text, action, 0, theme);
}

/* The width a button takes: the one it was given, or what its words need in
 * the tier on show -- the room of its text (surface_text_room) and the 12
 * pixels of air on each side of it. */
static int button_room(struct surface *s, int font_size, int width, const char *text)
{
	return surface_text_room(s, font_size, width - 24, text) + 24;
}

static void bar_action(struct workspace *w, struct surface *s, int x, int width,
		       const char *text, enum workspace_action action, int state)
{
	surface_bar_item(s, x, width, text, state);
	if (state >= 0)
		target(w, x, DESKTOP_BAR_Y, width, DESKTOP_BAR_ITEM_HEIGHT, action, 0);
}

static void top_bar(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	char notices[48];

	surface_notice_label(notices, count);
	surface_desktop_bar(s);
	if (w->canvases)
		bar_action(w, s, 28, 111, L_("桌面 D"), WORK_DESKTOP, 0);
	bar_action(w, s, w->canvases ? 156 : 28, 119, L_("会话 V"), WORK_SESSIONS,
		   w->session_count ? w->panel == WORKSPACE_SESSIONS : -1);
	bar_action(w, s, 837, 143, notices, WORK_NOTICES, notices_open || count > 0);
	bar_action(w, s, DESKTOP_SETTINGS_X, DESKTOP_SETTINGS_W, L_("设置"), WORK_SETTINGS, w->settings != SETTINGS_CLOSED);
	bar_action(w, s, 1222, 101, L_("退出 Q"), WORK_QUIT, 0);
	surface_bar_clock(s);
}

static void task_counts(const struct task_row *tasks, size_t count,
			size_t *running, size_t *waiting)
{
	for (size_t i = 0; i < count; ++i) {
		*running += !strcmp(tasks[i].state, "dispatched");
		*waiting += !strcmp(tasks[i].state, "in_review");
	}
}

static void header(struct workspace *w, struct surface *s)
{
	char subtitle[152], counters[100];
	size_t running = 0, waiting = 0;
	const char *state = w->connected ? L_("观察连接在线") : L_("连接已断开");

	if (w->wanted_sid[0])
		state = L_("正在切换会话");
	else if (w->feedback == WORK_SWITCH_FAILED)
		state = L_("目标会话不可用，已保留原会话");
	else if (w->feedback == WORK_TASK_MISSING)
		state = L_("关联任务已离开近期窗口");
	snprintf(subtitle, sizeof(subtitle), "%s  ·  %s", state, w->chat.source ? L_("可对话") : L_("只读"));
	task_counts(w->tasks, w->task_count, &running, &waiting);
	for (size_t i = 0; i < w->session_count; ++i) {
		const struct workspace_session *session = &w->sessions[i];

		if (strcmp(session->sid, w->sid))
			task_counts(session->tasks, session->task_count, &running, &waiting);
	}
	if (w->session_count)
		snprintf(counters, sizeof(counters), LN_("近期 %zu 会话  %zu 派发  %zu 待审", (long)w->session_count),
			 w->session_count, running, waiting);
	else
		snprintf(counters, sizeof(counters), L_("近期 %zu 项已派发  %zu 项待审阅"), running, waiting);
	paint_label(s, LEFT, 67, 930, 29, 1, INK,
		    w->title[0] ? workspace_session_title(w->title) : L_("AI 会话"));
	paint_label(s, LEFT + 1, 112, 880, 17, 1, MUTED, subtitle);
	if (w->tasks_ready && w->connected)
		paint_label(s, 1035, 115, 377, 18, 1, TEAL, counters);
}

static void systems(const struct workspace *w, struct surface *s, int x, int y, int width)
{
	char stamp[96];
	const char *labels[] = { L_("CPU 使用率"), L_("系统 RAM"), L_("根分区"), L_("1 分钟系统负载") };
	const char *values[] = { w->cpu, w->ram, w->disk, w->load };

	paint_label(s, x, y, width, 20, 1, INK, L_("本机资源"));
	for (size_t i = 0; i < sizeof(labels) / sizeof(labels[0]); ++i) {
		int row = y + 36 + 32 * (int)i;

		paint_label(s, x, row, width - 220, 16, 1, MUTED, labels[i]);
		paint_label(s, x + width - 210, row, 210, 16, 1, INK, values[i]);
	}
	snprintf(stamp, sizeof(stamp), L_("本机采样  %s%s"), w->sampled_at,
		 w->periodic_sample ? L_("  ·  每 2 秒自动刷新") : "");
	paint_label(s, x, y + 170, width, 15, 1, MUTED, stamp);
}

static void conversation_preview(struct workspace *w, struct surface *s, int y, int width)
{
	if (!w->history_ready || w->history_stale || w->earlier || !w->message_count)
		return;
	size_t count = w->message_count > 2 ? 2 : w->message_count;
	int line_top = y + 53;

	paint_box(s, LEFT, y, width, 60 + (int)count * 62, 12, PANEL);
	paint_label(s, LEFT + INSET, y + 13, 270, 23, 1, INK, L_("最近对话"));
	for (size_t i = 0; i < count; ++i) {
		const struct message_row *message = &w->messages[w->message_count - count + i];
		int top = line_top + (int)i * 62;
		const char *text = message->assistant && !strncmp(message->body, CANVAS_DRAFT_FENCE,
								    sizeof(CANVAS_DRAFT_FENCE) - 1) ?
			L_("AI 生成了画布草稿") : message->body;

		paint_box(s, LEFT + INSET, top, width - 2 * INSET, 1, 0, LINE);
		paint_label(s, LEFT + INSET, top + 10, 50, 17, 1, TEAL, message->assistant ? "AI" : L_("你"));
		paint_label(s, LEFT + INSET + 62, top + 9, width - 127, 18, 2, INK, text);
	}
	target(w, LEFT, y, width, 60 + (int)count * 62, WORK_HISTORY, 0);
}

static void task_queue(struct workspace *w, struct surface *s)
{
	size_t pick = selected_index(w), end = w->task_start + TASK_PAGE;
	int detail_y, action_y, width = FRAME_WIDTH - 2 * LEFT;
	int edge = LEFT + width - INSET;
	char info[128];

	if (end > w->task_count)
		end = w->task_count;
	detail_y = ROW_Y + (int)(end - w->task_start) * ROW_H;
	action_y = detail_y + (w->task_count > TASK_PAGE ? 60 : 0);
	action_y += end == w->task_start ? 56 : 16;
	paint_box(s, LEFT, TOP, width, action_y + 64 - TOP, 12, PANEL);
	paint_label(s, LEFT + INSET, 170, 240, 23, 1, INK, L_("任务"));
	paint_label(s, edge - 372, 177, 372, 16, 1, MUTED, L_("J / K 选择任务"));
	for (size_t i = w->task_start; i < end; ++i) {
		const struct task_row *task = &w->tasks[i];
		int y = ROW_Y + (int)(i - w->task_start) * ROW_H;
		uint32_t tone = task_color(task->state);

		if (i == pick) {
			paint_box(s, LEFT + 1, y, width - 2, ROW_H, 0, FOCUS);
			paint_box(s, LEFT + 1, y, 4, ROW_H, 0, TEAL);
		}
		paint_box(s, LEFT + INSET, y, width - 2 * INSET, 1, 0, LINE);
		paint_box(s, LEFT + INSET + 2, y + 25, 9, 9, 4, tone);
		paint_label(s, LEFT + INSET + 27, y + 14, width - 239, 21, 1, INK,
		      task->title[0] ? task->title : L_("未命名任务"));
		paint_label(s, edge - 148, y + 17, 148, 18, 1, tone, workspace_state_text(task->state));
		target(w, LEFT, y, width, ROW_H, WORK_TASK, i);
	}
	if (!w->task_count)
		paint_label(s, LEFT + INSET, ROW_Y + 17, width - 2 * INSET, 19, 1, MUTED,
		      w->tasks_ready ? L_("本会话暂无任务") : L_("等待任务快照"));
	if (w->task_count > TASK_PAGE) {
		snprintf(info, sizeof(info), L_("近期 %zu 项 · %zu–%zu"), w->task_count, w->task_start + 1, end);
		paint_label(s, LEFT + INSET, detail_y + 20, 500, 17, 1, MUTED, info);
		button(w, s, edge - 253, detail_y + 8, 120, L_("上一组"), WORK_PREV, w->task_start ? 0 : -1);
		button(w, s, edge - 120, detail_y + 8, 120, L_("下一组"), WORK_NEXT,
		       end < w->task_count ? 0 : -1);
	}
	button(w, s, LEFT + INSET, action_y, 187, L_("打开会话 C"), WORK_HISTORY, 0);
	conversation_preview(w, s, action_y + 80, width);
}

int workspace_can_compose(const struct workspace *w)
{
	return w->chat.enabled && w->chat.source && w->connected && w->history_ready &&
	       !w->chat.sending && !w->history_unavailable;
}

static enum aik_input_state composer_input_state(const struct workspace *w)
{
	if (workspace_can_compose(w))
		return w->chat.editing ? AIK_INPUT_FOCUSED : AIK_INPUT_EDITABLE;
	if (!w->chat.source && w->connected && !w->chat.sending)
		return AIK_INPUT_READONLY;
	return AIK_INPUT_DISABLED;
}

const char *workspace_canvas_reply(const struct workspace *w)
{
	if (!w->canvases || !w->connected || w->history_stale || !w->history_ready ||
	    w->earlier || w->chat.sending || !w->message_count)
		return NULL;
	const struct message_row *row = &w->messages[w->message_count - 1];

	return row->assistant && row->complete &&
	       !strncmp(row->body, CANVAS_DRAFT_FENCE, sizeof(CANVAS_DRAFT_FENCE) - 1) ? row->body : NULL;
}

/* ---------------- The input method over the text boxes ---------------- */

/* The desktop's one input method (struct aik_ime, workspace.h). It belongs to
 * no text box: the shell feeds it the keys of whichever box has the focus, and
 * every box that is not a secret composes through it. There is one for the
 * whole desktop, as there is one 中/英 switch, so a text box drawn outside
 * this file asks about its own text and needs nothing else. */
static struct aik_ime desktop_ime;

struct aik_ime *workspace_ime(void)
{
	return &desktop_ime;
}

/* The text boxes of the workspace and of Settings that take text. */
enum input_box { BOX_NONE, BOX_CHAT, BOX_SEARCH, BOX_KB_TEST, BOX_MODEL };

/* The box of Settings that has the keyboard focus, if any. */
static enum input_box settings_box(const struct workspace *w)
{
	if (!w || w->settings == SETTINGS_CLOSED)
		return BOX_NONE;
	if (w->settings == SETTINGS_MODEL && w->model.phase == MODEL_EDIT)
		return BOX_MODEL;
	if (!workspace_model_grabs(w) && w->settings_search_focused)
		return BOX_SEARCH;
	return w->settings == SETTINGS_KEYBOARD && w->kb_test_focused ? BOX_KB_TEST : BOX_NONE;
}

/* The box that holds the keyboard focus. A box of Settings comes first; the
 * composer comes when none does, for it keeps its focus while Settings or the
 * notice drawer is shown over the AI workspace. */
static enum input_box focus_box(const struct workspace *w)
{
	enum input_box box = settings_box(w);

	if (box == BOX_NONE && w && w->chat.editing && workspace_can_compose(w))
		return BOX_CHAT;
	return box;
}

/* The box the keys go to in the window in front: the composer's while the AI
 * workspace is shown, that of Settings while Settings is open. Under Settings
 * the composer keeps its composition, out of sight and out of the keys. */
static enum input_box front_box(const struct workspace *w)
{
	return w && w->settings == SETTINGS_CLOSED ? focus_box(w) : settings_box(w);
}

/* 1 while the composition on show was started in the box whose text is `buf`.
 * A composition belongs to the box it was typed into and to no other. */
static int composing_into(const char *buf)
{
	return buf && desktop_ime.owner == buf && ime_reply_is_composing(&desktop_ime.reply);
}

/* The text of the box of the custom connection form that has the focus. */
static char *model_field_text(struct model_settings *m)
{
	char *const boxes[] = { m->form.url, m->form.model, m->form.key };

	return boxes[m->field < 3 ? m->field : 0];
}

/* 1 while a composition is on show in the box the keys of the window in front
 * go to. */
static int front_composing(struct workspace *w)
{
	const char *text = NULL;

	switch (front_box(w)) {
	case BOX_CHAT: text = w->chat.draft; break;
	case BOX_SEARCH: text = w->settings_search; break;
	case BOX_KB_TEST: text = w->kb_test; break;
	case BOX_MODEL: text = model_field_text(&w->model); break;
	default: break;
	}
	return composing_into(text);
}

/* ---------------- Composer and context usage ---------------- */

static enum dsk_control apply(struct workspace *w, enum workspace_action action, size_t index);

/* The dictation button of the frame on screen (see workspace.h). Every frame
 * starts without one; the composer sets it when it draws the button. */
static struct workspace_rect voice_rect;

const struct workspace_rect *workspace_voice_rect(void)
{
	return &voice_rect;
}

/* Where the composer's parts go in the frame. Pure measurement: the text box
 * is as tall as the rows of the draft, from two to eight, and the bar under
 * it keeps the same order at every width of the conversation column. */
struct composer_layout {
	int left, right, rows, box_y, box_h, send_x, ring_x, voice_x;
};

static void composer_measure(struct workspace *w, struct surface *s, int left, int right,
			     struct composer_layout *l)
{
	struct composer *chat = &w->chat;
	struct aik_input_view view;
	int rows;

	aik_input_clamp(chat->draft, sizeof(chat->draft), &chat->length, &chat->cursor, &chat->anchor);
	view = (struct aik_input_view){
		.x = left, .y = 0, .width = right - left, .height = 0,
		.font_size = COMPOSER_FONT, .lines = COMPOSER_MAX_ROWS, .radius = 10,
		.state = chat->editing ? AIK_INPUT_FOCUSED : AIK_INPUT_EDITABLE,
		.flags = AIK_INPUT_FLAG_MULTILINE,
		.text = chat->sending ? "" : chat->draft,
		.length = chat->sending ? 0 : chat->length,
		.cursor = chat->cursor, .anchor = chat->anchor,
		.preedit = workspace_can_compose(w) && chat->editing ? aik_ime_preedit(chat->draft) : NULL,
	};
	rows = input_rows(s, &view, NULL);
	memset(l, 0, sizeof(*l));
	l->left = left;
	l->right = right;
	l->rows = rows < COMPOSER_MIN_ROWS ? COMPOSER_MIN_ROWS : rows > COMPOSER_MAX_ROWS ? COMPOSER_MAX_ROWS : rows;
	l->box_h = COMPOSER_LINE * l->rows + COMPOSER_PAD;
	l->box_y = COMPOSER_BOTTOM + 1 - l->box_h;
	l->send_x = right - COMPOSER_SEND_W;
	l->ring_x = l->send_x - 10 - CONTEXT_RING;
	l->voice_x = l->ring_x - 10 - COMPOSER_VOICE_W;
}

/* A draft can go out once it holds something other than white space. */
static int composer_filled(const struct composer *chat)
{
	return chat->length != strspn(chat->draft, " \t\r\n");
}

static int composer_can_send(const struct workspace *w)
{
	return workspace_can_compose(w) && !composing_into(w->chat.draft) &&
	       !w->chat.full && composer_filled(&w->chat);
}

/* Drop the white space at the end of the draft, so a line break typed just
 * before sending does not travel with the prompt. */
static void composer_trim(struct composer *chat)
{
	while (chat->length && strchr(" \t\r\n", chat->draft[chat->length - 1]))
		chat->draft[--chat->length] = 0;
	if (chat->cursor > chat->length)
		chat->cursor = chat->length;
	if (chat->anchor > chat->length)
		chat->anchor = chat->length;
	chat->full = 0;
}

/* A line break at the caret, within the draft's 4 KiB cap. */
static void composer_newline(struct composer *chat)
{
	int overflow = 0;

	if (aik_input_insert(chat->draft, sizeof(chat->draft), &chat->length, &chat->cursor,
			     &chat->anchor, "\n", 1, 0, &overflow)) {
		chat->notice[0] = 0;
		chat->full = 0;
	} else if (overflow) {
		chat->full = 1;
	}
}

/* True when the terminal hands Enter over as a newline byte (ICRNL), which
 * also folds Ctrl+Enter into it. LF is then Enter itself; where CR and LF stay
 * apart, LF is the send chord. */
static int enter_translated(void)
{
	struct termios input;

	return !isatty(STDIN_FILENO) || tcgetattr(STDIN_FILENO, &input) || (input.c_iflag & ICRNL) != 0;
}

/* Enter and Ctrl+Enter are one key on a terminal that folds CR into NL
 * (ICRNL, a terminal's default): the Enter key sends CR, Ctrl+Enter sends LF.
 * While Ctrl+Enter is the send key, the fold is turned off, as occ's own
 * console turns it off, so the two keys stay apart; while Enter is the send
 * key, or there is no composer, the terminal is left as it was found. Every
 * other control of the desktop takes CR and LF alike. */
static void composer_terminal(struct workspace *w)
{
	static int settled = -1, folded;
	struct termios input;
	int want = w->send_on_enter || !w->chat.enabled;

	if (settled == want)
		return;
	if (!tcgetattr(STDIN_FILENO, &input)) {
		if (settled < 0)
			folded = (input.c_iflag & ICRNL) != 0;
		if (((input.c_iflag & ICRNL) != 0) != (want ? folded : 0)) {
			if (want)
				input.c_iflag |= ICRNL;
			else
				input.c_iflag &= ~ICRNL;
			(void)tcsetattr(STDIN_FILENO, TCSANOW, &input);
		}
	}
	settled = want;
}

/* Enter in the composer. `chord` is the send chord: Ctrl+Enter, or the LF a
 * terminal that keeps CR and LF apart delivers for it. While an IME has
 * candidates up, Enter belongs to the IME whichever chord it is: it commits
 * the highlighted candidate instead of breaking the line or sending. */
static enum dsk_control composer_enter(struct workspace *w, int chord)
{
	struct composer *chat = &w->chat;

	chat->pending = 0;
	if (composing_into(chat->draft)) {
		if (desktop_ime.chinese && desktop_ime.state == IME_READY)
			desktop_ime.pick = '\r'; /* the shell hands this key to the IME */
		return DSK_CONTROL_NONE;
	}
	if (chord || w->send_on_enter)
		return apply(w, WORK_SEND, 0);
	composer_newline(chat);
	return DSK_CONTROL_NONE;
}

/* 18420 → "18,420" */
static void tokens_count(long long value, char *out, size_t cap)
{
	char digits[24];
	int length = snprintf(digits, sizeof(digits), "%lld", value > 0 ? value : 0);
	size_t used = 0;

	if (!cap)
		return;
	for (int i = 0; i < length; ++i) {
		if (i && (length - i) % 3 == 0 && used + 1 < cap)
			out[used++] = ',';
		if (used + 1 >= cap)
			break;
		out[used++] = digits[i];
	}
	out[used] = 0;
}

/* The short form occ prints a watermark in: 18000 → "18k", 18420 → "18.4k". */
static void tokens_short(long long value, char *out, size_t cap)
{
	if (value >= 1000000)
		snprintf(out, cap, "%.1fM", (double)value / 1000000.0);
	else if (value >= 1000 && value % 1000)
		snprintf(out, cap, "%.1fk", (double)value / 1000.0);
	else if (value >= 1000)
		snprintf(out, cap, "%lldk", value / 1000);
	else
		snprintf(out, cap, "%lld", value > 0 ? value : 0);
}

/* Share of the window in percent, rounded the way occ rounds it (halfway
 * cases go up); -1 without a known window. */
static int usage_percent(long long used, long long limit)
{
	if (limit <= 0 || used <= 0)
		return used > 0 ? -1 : 0;
	return (int)((used * 100 + limit / 2) / limit);
}

/* The headline of the context card, in the three forms the ring tells apart:
 *   "18,420 / 64,000 · 29%"  values the backend measured,
 *   "约 18k / 64k · 28%"     values the backend marks as estimated,
 *   "18,420 / 上限未知"      a model whose window is not on record. */
static void context_headline(const struct chat_context *usage, char *out, size_t cap)
{
	char used[24], limit[24];
	int exact = usage->quality == CHAT_CONTEXT_EXACT;

	if (exact) {
		tokens_count(usage->used, used, sizeof(used));
		tokens_count(usage->limit, limit, sizeof(limit));
	} else {
		tokens_short(usage->used, used, sizeof(used));
		tokens_short(usage->limit, limit, sizeof(limit));
	}
	if (usage->quality == CHAT_CONTEXT_NONE)
		snprintf(out, cap, "%s", usage->limit > 0 ? L_("暂无后端计量") : L_("暂无后端计量 · 上限未知"));
	else if (usage->limit <= 0)
		snprintf(out, cap, L_("%s%s / 上限未知"), exact ? "" : L_("约 "), used);
	else
		snprintf(out, cap, L_("%s%s / %s · %d%%"), exact ? "" : L_("约 "), used, limit,
			 usage_percent(usage->used, usage->limit));
}

/* Where the model's window comes from, or why there is none on record. The
 * reason leads, so that a long model name cut short never hides it. */
static void context_source(const struct workspace *w, char *out, size_t cap)
{
	const char *model = w->model.current.model;

	if (!model[0])
		snprintf(out, cap, "%s", L_("上限未知：未获知当前模型"));
	else if (w->usage.limit > 0)
		snprintf(out, cap, L_("上限取自 models.dev 目录 · %.40s"), model);
	else
		snprintf(out, cap, L_("上限未知 · %.40s 未收录于 models.dev"), model);
}

/* Ring colour of a watermark at occ's own steps: 70 % amber, 90 % red. */
static uint32_t context_tone(const struct chat_context *usage)
{
	int percent = usage_percent(usage->used, usage->limit);

	if (usage->quality == CHAT_CONTEXT_NONE || percent < 0)
		return 0xb9c4c0;
	if (percent >= 90)
		return 0xb5432a;
	if (percent >= 70)
		return 0xc07a16;
	return TEAL;
}

static uint32_t tone_mix(uint32_t from, uint32_t to, double share)
{
	uint32_t mixed = 0;

	for (int shift = 16; shift >= 0; shift -= 8) {
		int start = (int)((from >> shift) & 255), end = (int)((to >> shift) & 255);

		mixed |= (uint32_t)(start + (end - start) * share + 0.5) << shift;
	}
	return mixed;
}

/* The context ring: the used share of the window as a clockwise arc from the
 * top, coloured by the watermark, with the share written inside. Without a
 * measured usage or a known window it is a plain neutral circle and says so.
 * Clicking it folds the detail card out and in. */
static void context_ring(struct workspace *w, struct surface *s, const struct composer_layout *l)
{
	static const double circle = 6.283185307179586;
	const struct chat_context *usage = &w->usage;
	int known = usage->quality != CHAT_CONTEXT_NONE && usage->limit > 0;
	int percent = usage_percent(usage->used, usage->limit);
	int top = (COMPOSER_BAR_Y + 1) * s->height / FRAME_HEIGHT;
	int bottom = (COMPOSER_BAR_Y + 1 + CONTEXT_RING) * s->height / FRAME_HEIGHT;
	int left = l->ring_x * s->width / FRAME_WIDTH;
	int right = (l->ring_x + CONTEXT_RING) * s->width / FRAME_WIDTH;
	double center_x = (left + right) / 2.0, center_y = (top + bottom) / 2.0;
	double stroke = 4.0 * s->width / FRAME_WIDTH, progress = known ? (double)usage->used / (double)usage->limit : 1.0;
	double radius = (right - left) / 2.0 - stroke / 2.0;
	uint32_t tone = context_tone(usage), track = known ? 0xdbe3e0 : tone;
	char text[16];
	int size, width;

	if (left < 0)
		left = 0;
	if (right > s->width)
		right = s->width;
	if (top < 0)
		top = 0;
	if (bottom > s->height)
		bottom = s->height;
	if (stroke < 1.5)
		stroke = 1.5;
	for (int py = top; py < bottom; ++py)
		for (int px = left; px < right; ++px) {
			double dx = px + 0.5 - center_x, dy = py + 0.5 - center_y;
			double distance = sqrt(dx * dx + dy * dy);
			double cover = stroke / 2.0 + 0.5 - fabs(distance - radius), share = 0;
			unsigned char *out = s->rgb + 3 * ((size_t)py * s->width + px);
			uint32_t rgb = track;

			if (cover <= 0)
				continue;
			if (known) {
				double angle = atan2(dx, -dy);

				if (angle < 0)
					angle += circle;
				/* The end of the arc fades over one pixel of travel. */
				share = (progress - angle / circle) * circle * radius + 0.5;
				rgb = tone_mix(track, tone, share < 0 ? 0 : share > 1 ? 1 : share);
			}
			if (cover > 1)
				cover = 1;
			for (int channel = 0; channel < 3; ++channel)
				out[channel] = (unsigned char)((((rgb >> (16 - 8 * channel)) & 255) * cover +
								out[channel] * (1 - cover)) + 0.5);
		}
	if (known)
		snprintf(text, sizeof(text), "%d%%", percent);
	else
		snprintf(text, sizeof(text), "%s", usage->limit > 0 ? L_("暂无") : L_("未知"));
	size = 12 * s->width / FRAME_WIDTH;
	if (size < 7)
		size = 7;
	width = text_extent(s, 12, text);
	label(s, (int)(center_x - width / 2.0), (int)(center_y - 0.58 * size), width + size + 2, size, 1,
	      known ? INK : MUTED, text);
	target(w, l->ring_x - 4, COMPOSER_BAR_Y, CONTEXT_RING + 8, COMPOSER_BAR_H, WORK_CONTEXT, 0);
}

/* The ring's detail card: what is used of what, and where each number comes
 * from. A part the backend does not account on its own says so rather than
 * show a made-up share. */
/* Where a part of the context is accounted, or why it is not on record. */
static const char *context_note(const struct chat_context *usage, size_t i)
{
	int known = usage->quality != CHAT_CONTEXT_NONE, exact = usage->quality == CHAT_CONTEXT_EXACT;

	return i == 1 || i == 2 ? L_("后端未单列，已计入消息") : i == 3 ? L_("桌面入口只发送文字") :
		!known ? L_("后端尚未记录用量") : usage->baseline ? L_("后端账本 · 压缩后的基线") :
		exact ? L_("后端账本 · 最近一条回复") : L_("后端账本 · 含估算成分");
}

/* The room of the names of the parts: the one they have, or what the
 * longest of them needs in the tier on show. */
static int context_name_room(struct surface *s, const char *const names[])
{
	int room = 76;

	for (size_t i = 0; i < 4; ++i)
		room = surface_text_room(s, 15, room, names[i]);
	return room;
}

/* The card is as wide as the longest of its rows needs -- the headline,
 * or a note behind its name -- and never narrower than where every row
 * fits, as in Chinese. */
static int context_card_width(struct surface *s, const struct chat_context *usage, int name_room)
{
	char headline[112];
	int card_w = CONTEXT_CARD_W, headline_room;

	context_headline(usage, headline, sizeof(headline));
	headline_room = surface_text_room(s, 21, card_w - 32, headline) + 32;
	if (card_w < headline_room)
		card_w = headline_room;
	for (size_t i = 0; i < 4; ++i) {
		int note_room = 124 + name_room + surface_text_room(s, 13, CONTEXT_CARD_W - 216, context_note(usage, i)) + 16;

		if (card_w < note_room)
			card_w = note_room;
	}
	return card_w;
}

static void context_card(struct workspace *w, struct surface *s, const struct composer_layout *l)
{
	const char *const names[] = { L_("消息"), L_("系统提示"), L_("工具"), L_("附件") };
	const struct chat_context *usage = &w->usage;
	int known = usage->quality != CHAT_CONTEXT_NONE, exact = usage->quality == CHAT_CONTEXT_EXACT;
	const char *pill = !known ? L_("暂无数据") : usage->limit > 0 ? (exact ? L_("精确值") : L_("估算值")) : L_("上限未知");
	uint32_t pill_bg = known && usage->limit > 0 ? (exact ? FOCUS : 0xf6ead6) : INPUT_RO_TAG_BG;
	uint32_t pill_ink = known && usage->limit > 0 ? (exact ? TEAL : AMBER) : INPUT_RO_TAG_INK;
	char headline[112], value[48], short_form[24], line[160];
	int name_room = context_name_room(s, names), card_w = context_card_width(s, usage, name_room);
	int x = l->right - card_w, y = l->box_y - 8 - CONTEXT_CARD_H, pill_width;

	if (x < l->left)
		x = l->left;
	w->context_rect[0] = x;
	w->context_rect[1] = y;
	w->context_rect[2] = card_w;
	w->context_rect[3] = CONTEXT_CARD_H;
	paint_box(s, x + 3, y + 4, card_w, CONTEXT_CARD_H, 15, 0xc9d3cf);
	paint_box(s, x, y, card_w, CONTEXT_CARD_H, 14, INPUT_BORDER);
	paint_box(s, x + 1, y + 1, card_w - 2, CONTEXT_CARD_H - 2, 13, PANEL);
	paint_label(s, x + 16, y + 13, 240, 17, 1, INK, L_("上下文用量"));
	pill_width = text_extent(s, 14, pill) * FRAME_WIDTH / s->width + 20;
	paint_box(s, x + card_w - 16 - pill_width, y + 11, pill_width, 24, 6, pill_bg);
	paint_label(s, x + card_w - 6 - pill_width, y + 16, pill_width - 6, 14, 1, pill_ink, pill);
	context_headline(usage, headline, sizeof(headline));
	paint_label(s, x + 16, y + 42, card_w - 32, 21, 1, INK, headline);
	if (!known) {
		snprintf(line, sizeof(line), "%s", L_("后端尚未记录带用量的回复"));
	} else if (usage->baseline) {
		snprintf(line, sizeof(line), "%s", L_("上下文压缩后的估算基线（系统提示与摘要）"));
	} else {
		char input[24], output[24], cache[24];

		tokens_count(usage->input, input, sizeof(input));
		tokens_count(usage->output, output, sizeof(output));
		tokens_count(usage->cache, cache, sizeof(cache));
		snprintf(line, sizeof(line), L_("输入 %s · 输出 %s · 缓存 %s"), input, output, cache);
	}
	paint_label(s, x + 16, y + 74, card_w - 32, 14, 1, MUTED, line);
	paint_box(s, x + 16, y + 100, card_w - 32, 1, 0, LINE);
	for (size_t i = 0; i < 4; ++i) {
		int row = y + 112 + (int)i * 26;
		const char *note = context_note(usage, i);

		if (!i && known && exact) {
			tokens_count(usage->used, value, sizeof(value));
		} else if (!i && known) {
			tokens_short(usage->used, short_form, sizeof(short_form));
			snprintf(value, sizeof(value), L_("约 %s"), short_form);
		} else {
			snprintf(value, sizeof(value), "%s", i == 3 ? "0" : "—");
		}
		paint_label(s, x + 16, row, name_room, 15, 1, MUTED, names[i]);
		paint_label(s, x + 20 + name_room, row - 1, 96, 16, 1, INK, value);
		paint_label(s, x + 124 + name_room, row + 1, card_w - 140 - name_room, 13, 1, MUTED, note);
	}
	paint_box(s, x + 16, y + 218, card_w - 32, 1, 0, LINE);
	context_source(w, line, sizeof(line));
	paint_label(s, x + 16, y + 226, card_w - 32, 13, 1, MUTED, line);
	paint_label(s, x + 16, y + 244, card_w - 32, 13, 1, MUTED, L_("点击圆环或卡片收起"));
}

/* The candidate strip: the pinyin typed so far, the page and up to five
 * candidates, the selected one highlighted. Where it went is kept for a click
 * on a candidate (candidate_at()). */
static void candidate_strip(struct surface *s, int x, int y, int width)
{
	const struct aik_ime_reply *reply = &desktop_ime.reply;
	char text[180];
	int pitch = (width - 23) / AIK_IME_CANDIDATES;

	paint_box(s, x, y, width, COMPOSER_STRIP_H, 7, HEADER);
	paint_label(s, x + 13, y + 5, width - 372, 17, 1, LIGHT, reply->preedit);
	snprintf(text, sizeof(text), L_("第 %u 页  ·  - / = 翻页  ·  空格或数字选字"), reply->page + 1);
	paint_label(s, x + width - 355, y + 6, 340, 15, 1, LIGHT, text);
	for (size_t i = 0; i < reply->count; ++i) {
		int cx = x + 12 + (int)i * pitch, cell = pitch - 9;

		snprintf(text, sizeof(text), "%zu  %s", i + 1, reply->candidate[i]);
		if (i == reply->selected)
			paint_box(s, cx, y + 29, cell, 28, 5, FOCUS);
		paint_label(s, cx + 8, y + 33, cell - 16, 17, 1, i == reply->selected ? TEAL : LIGHT, text);
	}
	desktop_ime.strip_x = x;
	desktop_ime.strip_y = y;
	desktop_ime.strip_w = width;
}

void workspace_ime_candidates(struct workspace *w, struct surface *s, const struct aik_input_field *field)
{
	int settings = w->settings != SETTINGS_CLOSED;

	aik_ime_candidates(s, field, settings ? SETTINGS_X + 20 : 20,
			   settings ? SETTINGS_X + SETTINGS_W - 20 : FRAME_WIDTH - 20,
			   settings ? SETTINGS_Y + SETTINGS_H - 10 : DESKTOP_DOCK_Y - 10);
}

void aik_ime_candidates(struct surface *s, const struct aik_input_field *field, int left, int right, int bottom)
{
	int x = field->x, y = field->y + field->height + 4;
	/* As wide as the box where it has room for five candidates, else as wide
	 * as the composer's strip (a narrow box such as the search box). */
	int width = field->width * 4 >= COMPOSER_CANDIDATES_W * 3 ? field->width : COMPOSER_CANDIDATES_W;

	desktop_ime.strip_w = 0; /* nothing is on show until this draws it */
	if (!aik_ime_composing(field->buf))
		return;
	/* Inside the window of the box: under it, or over it where the window ends. */
	if (x + width > right)
		x = right - width;
	if (x < left) {
		x = left;
		if (x + width > right)
			width = right - x;
	}
	if (y + COMPOSER_STRIP_H > bottom)
		y = field->y - 4 - COMPOSER_STRIP_H;
	candidate_strip(s, x, y, width);
}

/* The chat composer: a text box across the conversation column that grows
 * with its content, the strip for the notice or the IME candidates above it,
 * and the action bar underneath with the send/stop button at the right end. */
static void composer(struct workspace *w, struct surface *s, const struct composer_layout *l)
{
	struct composer *chat = &w->chat;
	int enabled = workspace_can_compose(w), width = l->right - l->left, x = l->left, room, composing;
	/* The engine is gone and the shell may still launch it again: the switch
	 * asks for that from here as from anywhere else. */
	int retry = desktop_ime.state == IME_UNAVAILABLE && desktop_ime.relaunch;
	enum aik_input_state state = composer_input_state(w);
	const char *placeholder = chat->sending ? L_("本轮已发送") :
		enabled ? (chat->canvas_design ? L_("描述你想要的画布") :
			   w->send_on_enter ? L_("输入消息，Enter 发送") : L_("输入消息，Enter 换行，Ctrl+Enter 发送")) :
		state == AIK_INPUT_READONLY ? L_("当前会话为只读观察模式") : L_("等待会话接入");
	const char *notice = chat->full ? L_("草稿已达 4 KiB，请删减后发送。") : chat->notice[0] ? chat->notice : NULL;
	const char *keys = w->send_on_enter ? L_("Enter 发送") : L_("Enter 换行 · Ctrl+Enter 发送");
	struct aik_input_view view = {
		.x = l->left, .y = l->box_y, .width = width, .height = l->box_h,
		.font_size = COMPOSER_FONT, .lines = l->rows, .radius = 10,
		.state = state, .flags = AIK_INPUT_FLAG_MULTILINE,
		.text = chat->sending ? "" : chat->draft,
		.length = chat->sending ? 0 : chat->length,
		.cursor = chat->cursor, .anchor = chat->anchor,
		.placeholder = placeholder,
		.preedit = enabled && chat->editing ? aik_ime_preedit(chat->draft) : NULL,
	};

	if (!chat->enabled)
		return;
	context_sync(w);
	aik_input_draw(s, &view, &w->chat_layout);
	if (enabled)
		text_target(w, l->left, l->box_y, width, l->box_h, WORK_EDIT, 0);
	composing = enabled && chat->editing && composing_into(chat->draft);
	if (composing) {
		candidate_strip(s, l->left, l->box_y - COMPOSER_STRIP,
			       width > COMPOSER_CANDIDATES_W ? COMPOSER_CANDIDATES_W : width);
	} else if (notice) {
		paint_box(s, l->left + 12, l->box_y - COMPOSER_NOTICE_Y, width - 24, 22, 6, SOFT);
		paint_label(s, l->left + 16, l->box_y - (COMPOSER_NOTICE_Y - 2), width - 32, 16, 1, MUTED, notice);
	} else if (enabled && chat->editing && !w->context_open) {
		/* The keys of the field, the way the single-line composer listed them. */
		char hint[160];

		if (desktop_ime.state == IME_READY)
			snprintf(hint, sizeof(hint), L_("%s · Ctrl+空格切中英 · Shift+方向键/Ctrl+A 选区 · Ctrl+U 清空"), keys);
		else if (retry)
			snprintf(hint, sizeof(hint), L_("%s · Ctrl+空格重试拼音 · Shift+方向键/Ctrl+A 选区 · Ctrl+U 清空"), keys);
		else
			snprintf(hint, sizeof(hint), L_("%s · Esc 结束编辑 · Shift+方向键/Ctrl+A 选区 · Ctrl+U 清空"), keys);
		paint_label(s, l->left + 1, l->box_y - (COMPOSER_NOTICE_Y - 2) - 1, width - 2, 16, 1, MUTED, hint);
	}
	/* Over the strip line, inside the panel's bottom edge; the candidates
	 * cover it while they are up and a running turn needs the room. */
	if (w->excerpt && !chat->sending)
		paint_label(s, l->left + 1, l->box_y - 54, 265, 15, 1, MUTED, L_("较长消息显示摘要"));

	if (w->canvases) {
		const char *design = chat->canvas_design ? L_("设计画布 · 已开启") : L_("设计画布");
		int design_room = button_room(s, 17, 180, design);

		button(w, s, x, COMPOSER_BAR_Y, design_room, design,
		       WORK_CANVAS_DESIGN, enabled ? chat->canvas_design : -1);
		x += design_room + 12;
	} else {
		button(w, s, x, COMPOSER_BAR_Y, 140, L_("回到任务 C"), WORK_HISTORY, 0);
		button(w, s, x + 154, COMPOSER_BAR_Y, 142, L_("更早记录 P"), WORK_OLDER,
		       w->more && w->connected && !chat->sending ? 0 : -1);
		button(w, s, x + 308, COMPOSER_BAR_Y, 110, L_("刷新 R"), WORK_REFRESH,
		       w->connected && !w->history_unavailable && !chat->sending ? 0 : -1);
		x += 430;
	}
	if (desktop_ime.state != IME_ABSENT) {
		const char *name = desktop_ime.state == IME_STARTING ? L_("输入法加载中") :
			desktop_ime.state == IME_UNAVAILABLE ? (retry ? L_("英 · 重试拼音") : L_("拼音不可用")) :
			desktop_ime.chinese ? L_("中 · 拼音") : L_("英 · 切换拼音");

		button(w, s, x, COMPOSER_BAR_Y, button_room(s, 17, 147, name), name, WORK_IME,
		       desktop_ime.state == IME_READY ? (enabled ? desktop_ime.chinese : -1) :
		       retry && enabled ? 0 : -1);
		x += button_room(s, 17, 147, name) + 12;
	}
	if (w->voice_present) {
		voice_rect = (struct workspace_rect){ l->voice_x, COMPOSER_BAR_Y, COMPOSER_VOICE_W, COMPOSER_BAR_H };
		paint_box(s, l->voice_x, COMPOSER_BAR_Y, COMPOSER_VOICE_W, COMPOSER_BAR_H, 10, 0xdce8ed);
		paint_label(s, l->voice_x + 11, COMPOSER_BAR_Y + 13, COMPOSER_VOICE_W - 18, 17, 1, 0x243942,
			    w->voice_status ? w->voice_status : L_("按住听写"));
	}
	context_ring(w, s, l);
	room = (w->voice_present ? l->voice_x : l->ring_x) - 32 - x;
	if (enabled && room >= 250)
		paint_label(s, x + 16, COMPOSER_BAR_Y + 14, room, 15, 1, INPUT_PLACEHOLDER, keys);
	button(w, s, l->send_x, COMPOSER_BAR_Y, COMPOSER_SEND_W, chat->sending ? L_("停止") : L_("发送"),
	       chat->sending ? WORK_STOP : WORK_SEND, chat->sending || composer_can_send(w) ? 1 : -1);
	if (w->context_open)
		context_card(w, s, l);
}

static void history(struct workspace *w, struct surface *s)
{
	char count[72];
	struct composer_layout layout;
	int width = FRAME_WIDTH - 2 * LEFT, right = LEFT + width - INSET, bottom, fit;
	const char *draft = workspace_canvas_reply(w);
	size_t begin = w->chat.sending && w->message_count > 2 ? w->message_count - 2 : 0;
	int stride = w->chat.enabled ? 96 : 122;

	/* The composer's box grows upwards and keeps the strip for the notice and
	 * the IME candidates above it; the list keeps the newest rows that stay
	 * above that, or above the block a running turn is streamed in. */
	composer_measure(w, s, LEFT + INSET, right, &layout);
	bottom = w->chat.enabled ? layout.box_y - (w->chat.sending ? 238 : COMPOSER_STRIP) : TOP + CONTENT_H;
	fit = (bottom - 223) / stride;
	if (fit < 1)
		fit = 1;
	if (w->message_count - begin > (size_t)fit)
		begin = w->message_count - (size_t)fit;
	paint_box(s, LEFT, TOP, width, bottom - TOP, 12, PANEL);
	paint_label(s, LEFT + INSET, 169, 249, 23, 1, INK, L_("会话记录"));
	if (draft)
		button(w, s, 427, 159, 232, L_("预览最新草稿  G"), WORK_CANVAS_REVIEW, 1);
	snprintf(count, sizeof(count), LN_("%s · %zu 条", (long)w->message_count), w->earlier ? L_("更早") : L_("最近"), w->message_count);
	if (w->history_ready && !w->history_stale)
		paint_label(s, LEFT + width - 209, 174, 180, 17, 1, MUTED, count);
	paint_box(s, LEFT + INSET, 213, width - 2 * INSET, 1, 0, LINE);
	if (w->history_unavailable)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED, L_("当前服务未启用历史分页。"));
	else if (w->history_stale)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED, L_("历史已经变化，按 R 刷新。"));
	else if (!w->history_ready || !w->message_count)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED,
			      w->history_ready ? L_("此会话暂无可见消息。") : L_("正在读取会话历史。"));

	for (size_t i = begin; i < w->message_count; ++i) {
		const struct message_row *row = &w->messages[i];
		int y = 227 + (int)(i - begin) * stride;

		paint_box(s, LEFT + INSET, y, width - 2 * INSET, stride - 8, 8, row->assistant ? SOFT : FOCUS);
		paint_label(s, LEFT + INSET + 12, y + 13, 46, 18, 1, TEAL, row->assistant ? "AI" : L_("你"));
		paint_label(s, LEFT + INSET + 62, y + 13, width - 125, 21, w->chat.enabled ? 2 : 3, INK,
			    row->body == draft ? L_("AI 生成了画布布局草稿") : row->body[0] ? row->body : L_("无正文"));
	}
	if (w->chat.enabled) {
		/* A running turn shows the text that was sent and the reply so far. */
		if (w->chat.sending) {
			int top = layout.box_y - 230, inset = LEFT + INSET;

			paint_box(s, inset, top, width - 2 * INSET, 192, 8, FOCUS);
			paint_label(s, inset + 15, top + 11, 790, 19, 1, TEAL, L_("你  ·  本轮输入"));
			paint_label(s, inset + 15, top + 39, width - 2 * INSET - 30, 17, 1, INK, w->chat.draft);
			paint_label(s, inset + 15, top + 69, 790, 19, 1, TEAL, L_("AI  ·  正在回复"));
			paint_label(s, inset + 15, top + 100, width - 2 * INSET - 30, 19, 3, INK,
				    w->chat.live[0] ? w->chat.live : L_("等待回复…"));
		}
		composer(w, s, &layout);
		return;
	}
	button(w, s, LEFT + INSET, COMPOSER_BAR_Y, 140, L_("回到任务 C"), WORK_HISTORY, 0);
	button(w, s, 204, COMPOSER_BAR_Y, 142, L_("更早记录 P"), WORK_OLDER, w->more && w->connected ? 0 : -1);
	button(w, s, 358, COMPOSER_BAR_Y, 110, L_("刷新 R"), WORK_REFRESH, w->connected && !w->history_unavailable ? 0 : -1);
	if (w->excerpt)
		paint_label(s, 701, 800, 175, 16, 1, MUTED, L_("长消息显示预览"));
}

static void sessions(struct workspace *w, struct surface *s)
{
	enum { SESSION_ROW = 60 };
	int bottom = ROW_Y + (int)w->session_count * SESSION_ROW;

	paint_box(s, LEFT, TOP, LEFT_W, bottom + 77 - TOP, 12, PANEL);
	paint_label(s, LEFT + INSET, 169, 270, 23, 1, INK, L_("会话总览"));
	paint_label(s, 485, 177, 380, 17, 1, MUTED,
		    w->overview_truncated ? L_("最近 8 个会话 · 数字键打开") : L_("数字键 1–8 打开会话"));
	for (size_t i = 0; i < w->session_count; ++i) {
		const struct workspace_session *row = &w->sessions[i];
		int y = ROW_Y + (int)i * SESSION_ROW;
		int current = !strcmp(row->sid, w->sid);
		size_t running = 0, waiting = 0;
		char state[96];

		task_counts(row->tasks, row->task_count, &running, &waiting);
		snprintf(state, sizeof(state), L_("%s  ·  %zu 派发  %zu 待审%s"),
			 current ? L_("当前") : workspace_state_text(row->status), running, waiting,
			 row->truncated ? L_("  · 近期") : "");
		if (current)
			paint_box(s, LEFT + 1, y, LEFT_W - 2, SESSION_ROW, 0, FOCUS);
		paint_box(s, LEFT + INSET, y, LEFT_W - 2 * INSET, 1, 0, LINE);
		paint_label(s, LEFT + INSET, y + 17, 463, 20, 1, INK,
			    row->title[0] ? workspace_session_title(row->title) : L_("未命名会话"));
		paint_label(s, 556, y + 19, 314, 17, 1, current ? TEAL : MUTED, state);
		target(w, LEFT, y, LEFT_W, SESSION_ROW, WORK_SESSION, i);
	}
	button(w, s, LEFT + INSET, bottom + 13, 171, L_("回到工作台 V"), WORK_SESSIONS, 0);
}

/* ---------------- Standalone Native Settings + Provider Presets ---------------- */

struct model_preset_spec {
	enum model_preset id;
	const char *name;
	const char *tagline;
	unsigned protocol;
	const char *url;
	const char *models[2];
};

static const struct model_preset_spec MODEL_PRESETS[] = {
	{
		.id = MODEL_PRESET_DEEPSEEK,
		.name = "DeepSeek",
		.tagline = "OpenAI 兼容 · deepseek-chat / reasoner",
		.protocol = AIK_SETUP_OPENAI,
		.url = "https://api.deepseek.com",
		.models = { "deepseek-chat", "deepseek-reasoner" },
	},
	{
		.id = MODEL_PRESET_OPENAI,
		.name = "OpenAI",
		.tagline = "OpenAI 兼容 · gpt-4o / gpt-4.1-mini",
		.protocol = AIK_SETUP_OPENAI,
		.url = "https://api.openai.com/v1",
		.models = { "gpt-4o", "gpt-4.1-mini" },
	},
	{
		.id = MODEL_PRESET_ANTHROPIC,
		.name = "Anthropic",
		.tagline = "Anthropic Messages · Claude 4 / Haiku",
		.protocol = AIK_SETUP_ANTHROPIC,
		.url = "https://api.anthropic.com/v1",
		.models = { "claude-sonnet-4-20250514", "claude-3-5-haiku-latest" },
	},
	{
		.id = MODEL_PRESET_MOONSHOT,
		.name = "Moonshot",
		.tagline = "OpenAI 兼容 · Kimi / moonshot-v1",
		.protocol = AIK_SETUP_OPENAI,
		.url = "https://api.moonshot.cn/v1",
		.models = { "moonshot-v1-8k", "moonshot-v1-32k" },
	},
	{
		.id = MODEL_PRESET_CUSTOM,
		.name = "自定义接口",
		.tagline = "任意 OpenAI 兼容或 Anthropic 接口",
		.protocol = AIK_SETUP_OPENAI,
		.url = "",
		.models = { "", "" },
	},
};

static const struct model_preset_spec *find_preset(enum model_preset id)
{
	for (size_t i = 0; i < sizeof(MODEL_PRESETS) / sizeof(MODEL_PRESETS[0]); ++i)
		if (MODEL_PRESETS[i].id == id)
			return &MODEL_PRESETS[i];
	return &MODEL_PRESETS[sizeof(MODEL_PRESETS) / sizeof(MODEL_PRESETS[0]) - 1];
}

struct settings_category {
	enum settings_page page;
	int is_ai;
	const char *title;
	const char *subtitle;
	const char *keywords;
};

static const struct settings_category SETTINGS_CATEGORIES[] = {
	{ SETTINGS_APPEARANCE, 0, "外观", "当前主题、壁纸风格与桌面视觉",
	  "外观 主题 壁纸 浅色 石墨 指针 appearance theme wallpaper" },
	{ SETTINGS_KEYBOARD, 0, "键盘", "输入法、快捷键与文本编辑交互反馈",
	  "键盘 拼音 输入法 快捷键 光标 选区 keyboard ime pinyin shortcut" },
	{ SETTINGS_STATUS, 0, "显示", "分辨率、缩放与本机实时资源状态",
	  "显示 分辨率 缩放 系统状态 cpu ram 内存 磁盘 负载 display status" },
	{ SETTINGS_SOUND, 0, "声音", "本机音频设备、语音听写与播报开关",
	  "声音 音频 麦克风 语音 听写 播报 sound audio voice" },
	{ SETTINGS_NETWORK, 0, "网络", "本地网络接口状态与远端安全边界",
	  "网络 接口 连接 https ipv4 ipv6 network" },
	{ SETTINGS_ACCOUNT, 0, "账号", "当前登录席位、会话隔离与配置边界",
	  "账号 用户 席位 权限 会话 account user uid home" },
	{ SETTINGS_LANG, 0, "语言", "切换桌面界面语言（中文 / English），立即生效",
	  "语言 language 中文 英文 english" },
	{ SETTINGS_MODEL, 1, "模型与连接", "常用供应商预设（含 DeepSeek）、自定义接口、测试与保存",
	  "ai 模型 连接 供应商 预设 deepseek openai anthropic moonshot 密钥 key base url 自定义 model" },
	{ SETTINGS_DEFAULT_MODEL, 1, "默认模型", "查看当前生效默认模型与快捷切换入口",
	  "ai 默认模型 当前模型 deepseek-chat deepseek-reasoner default model" },
	{ SETTINGS_EDGE, 1, "侧边助手", "悬浮入口、固定任务/会话、静默模式与快捷键",
	  "ai 侧边助手 悬浮 固定 静默 快捷键 edge assistant" },
	{ SETTINGS_MEMORY, 1, "AI 记忆", "席位长期记忆授权状态与隐私隔离边界",
	  "ai 记忆 长期记忆 隐私 授权 memory" },
	{ SETTINGS_CHAT, 1, "对话输入", "发送按键（Enter / Ctrl+Enter）与上下文用量圆环",
	  "ai 对话 输入 发送 按键 回车 enter 换行 多行 上下文 用量 圆环 send chat composer context" },
};

static int contains_icase(const char *haystack, const char *needle)
{
	if (!needle || !needle[0])
		return 1;
	if (!haystack || !haystack[0])
		return 0;
	size_t nlen = strlen(needle);

	for (const char *p = haystack; *p; ++p) {
		size_t i = 0;

		while (i < nlen && p[i]) {
			unsigned char a = (unsigned char)p[i];
			unsigned char b = (unsigned char)needle[i];

			if (a < 128) a = (unsigned char)tolower(a);
			if (b < 128) b = (unsigned char)tolower(b);
			if (a != b)
				break;
			++i;
		}
		if (i == nlen)
			return 1;
	}
	return 0;
}

static const struct settings_category *find_category(enum settings_page page)
{
	for (size_t i = 0; i < sizeof(SETTINGS_CATEGORIES) / sizeof(SETTINGS_CATEGORIES[0]); ++i)
		if (SETTINGS_CATEGORIES[i].page == page)
			return &SETTINGS_CATEGORIES[i];
	return &SETTINGS_CATEGORIES[0];
}

static const char *protocol_name(unsigned protocol)
{
	return protocol == AIK_SETUP_ANTHROPIC ? "Anthropic Messages" : L_("OpenAI 兼容");
}

static const char *setup_error(unsigned result)
{
	switch (result) {
	case AIK_SETUP_INVALID: return L_("填写有效地址、模型和密钥后重试。远端接口需使用 HTTPS。");
	case AIK_SETUP_PROBE_FAILED: return L_("连接测试未通过。请核对地址、模型 ID 与 API 密钥。");
	case AIK_SETUP_STALE: return L_("配置在测试后发生变化。请重新测试后再保存。");
	case AIK_SETUP_UNSAFE: return L_("当前用户配置目录或文件权限不允许写入（需本用户 0700/0600）。");
	case AIK_SETUP_WRITE_FAILED: return L_("保存失败。请检查用户配置目录空间与权限后重试。");
	default: return "";
	}
}

static void settings_page_header(struct surface *s, const struct settings_category *cat)
{
	paint_label(s, SETTINGS_CONTENT_X, 132, SETTINGS_CONTENT_W, 24, 1, INK, L_(cat->title));
	paint_label(s, SETTINGS_CONTENT_X, 166, SETTINGS_CONTENT_W, 15, 1, MUTED, L_(cat->subtitle));
	paint_box(s, SETTINGS_CONTENT_X, 194, SETTINGS_CONTENT_W, 1, 0, LINE);
}

static void model_editor(struct workspace *w, struct surface *s)
{
	struct model_settings *m = &w->model;
	const struct model_preset_spec *spec = find_preset(m->preset);
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	const int editable = m->phase == MODEL_EDIT;

	paint_label(s, x, 206, width, 15, 1, MUTED, L_("常用供应商预设"));
	/* Each chip takes the room of its name; the next one starts behind it. */
	int chip_x = x;

	for (size_t i = 0; i < sizeof(MODEL_PRESETS) / sizeof(MODEL_PRESETS[0]); ++i) {
		const struct model_preset_spec *p = &MODEL_PRESETS[i];
		int bx = chip_x;
		int active = m->preset == p->id;

		int chip = button_room(s, 15, 148, L_(p->name));

		button_sized(w, s, bx, 230, chip, 40, 15, L_(p->name), WORK_MODEL_PRESET, (size_t)p->id,
			     editable ? (active ? 1 : 0) : -1);

		chip_x += chip + 12;
	}

	char proto_label[48];

	snprintf(proto_label, sizeof(proto_label), L_("协议 · %s"),
		 m->form.protocol == AIK_SETUP_ANTHROPIC ? "Anthropic" : L_("OpenAI 兼容"));
	/* The protocol takes the room of its words; what follows it moves along. */
	int proto_w = button_room(s, 15, 236, proto_label);

	button_sized(w, s, x, 284, proto_w, 40, 15, proto_label, WORK_MODEL_PROTOCOL, 0, editable ? 0 : -1);
	if (spec->models[0][0]) {
		paint_label(s, x + 16 + proto_w, 295, 76, 15, 1, MUTED, L_("可选模型"));
		for (size_t i = 0; i < 2; ++i) {
			if (!spec->models[i][0])
				continue;
			int mx = x + 96 + proto_w + (int)i * 232;
			int chosen = !strcmp(m->form.model, spec->models[i]);

			button_sized(w, s, mx, 284, 224, 40, 15, spec->models[i],
				     WORK_MODEL_PRESET_MODEL, i, editable ? (chosen ? 1 : 0) : -1);
		}
	} else {
		/* What the custom endpoint takes: a second row where the protocol
		 * button leaves too little of this one. */
		const char *mode = L_("自定义兼容模式：可填写任意远端 HTTPS 或 127.0.0.1 本地接口");
		int mode_room = width - 16 - proto_w;

		paint_label(s, x + 16 + proto_w, 295, mode_room, 15,
			    surface_text_room(s, 15, mode_room, mode) > mode_room ? 2 : 1, MUTED, mode);
	}

	const char *const names[] = { "Base URL", L_("模型 ID"), L_("API 密钥") };
	const char *const hints[] = {
		L_("远端需 HTTPS（如 https://api.deepseek.com）"),
		L_("如 deepseek-chat / deepseek-reasoner"),
		L_("掩码显示 · 不写日志 · 测试后自动清理明文"),
	};
	const char *const placeholders[] = {
		"https://api.deepseek.com",
		"deepseek-chat",
		L_("输入 API 密钥（掩码显示）"),
	};
	char *const buffers[] = { m->form.url, m->form.model, m->form.key };
	const size_t caps[] = { sizeof(m->form.url), sizeof(m->form.model), sizeof(m->form.key) };

	for (size_t i = 0; i < 3; ++i) {
		int y = 342 + (int)i * 84;
		size_t flen = 0;

		aik_input_clamp(buffers[i], caps[i], &flen, &m->cursor[i], &m->anchor[i]);
		paint_label(s, x, y, 220, 15, 1, MUTED, L_(names[i]));
		paint_label(s, x + 240, y + 1, width - 240, 13, 1, MUTED, L_(hints[i]));

		enum aik_input_state st = editable ?
			(m->field == i ? AIK_INPUT_FOCUSED : AIK_INPUT_EDITABLE) :
			(m->phase == MODEL_APPLYING ? AIK_INPUT_DISABLED : AIK_INPUT_READONLY);
		int is_key = (i == 2);
		const char *text = (!editable && is_key) ? "" : buffers[i];
		size_t tlen = (!editable && is_key) ? 0 : flen;
		const char *ph = (!editable && is_key) ? L_("已提交验证（密钥已保护）") : L_(placeholders[i]);
		struct aik_input_view view = {
			.x = x, .y = y + 24, .width = width, .height = 44,
			.font_size = 17, .lines = 1, .radius = 7,
			.state = st,
			.flags = AIK_INPUT_FLAG_ASCII_NO_SPACE | AIK_INPUT_FLAG_BADGE |
				 (is_key ? AIK_INPUT_FLAG_MASKED : 0),
			.text = text, .length = tlen,
			.cursor = m->cursor[i], .anchor = m->anchor[i],
			.placeholder = ph,
			.preedit = aik_ime_preedit(buffers[i]),
		};

		aik_input_draw(s, &view, &w->model_layouts[i]);
		if (editable)
			text_target(w, x, y + 24, width, 44, WORK_MODEL_FIELD, i);
	}

	const char *notice = m->phase == MODEL_TESTING ? L_("正在向接口发送最短探测请求…") :
		m->phase == MODEL_TESTED ? L_("连接测试通过。点击「保存并设默认」写入 ~/.aikernel/model.toml 并设为默认模型。") :
		m->phase == MODEL_APPLYING ? L_("正在原子保存用户配置并设为默认…") :
		m->overflow ? L_("输入超过长度上限，请删减。") :
		m->error ? setup_error(m->error) :
		L_("Tab 切换输入项 · Shift+方向键/Ctrl+A 选区 · 先测试连接，再保存并设默认");
	uint32_t banner_bg = m->error ? 0xf9ebe6 : m->phase == MODEL_TESTED ? FOCUS : SOFT;

	paint_box(s, x, 600, width, 48, 8, banner_bg);
	paint_label(s, x + 14, 612, width - 28, 16, 2, m->error ? WARN : TEAL, notice);
	button_sized(w, s, x, 666, 240, 44, 17,
		     m->phase == MODEL_TESTED ? L_("保存并设默认  Ctrl+S") : L_("测试连接  Ctrl+T"),
		     m->phase == MODEL_TESTED ? WORK_MODEL_APPLY : WORK_MODEL_TEST, 0,
		     m->phase == MODEL_TESTED || (editable && !m->overflow) ? 1 : -1);
	button_sized(w, s, x + 256, 666, 156, 44, 17, L_("取消  Esc"), WORK_MODEL_CANCEL, 0,
		     m->phase == MODEL_APPLYING ? -1 : 0);
	paint_label(s, x + 432, 678, width - 432, 14, 1, MUTED,
		    L_("Ctrl+P 切协议 · Ctrl+U 清空当前项"));
}

static const char *model_status_summary(const struct model_settings *m)
{
	unsigned flags = m->current.flags;

	if (!m->enabled) return L_("沿用文字控制台配置");
	if (m->phase == MODEL_LOADING) return L_("正在读取模型状态…");
	if (m->saved) return L_("已保存并设为默认，下一轮生效");
	if (flags & AIK_SETUP_MANAGED) return L_("由运行环境指定配置（只读）");
	if (flags & AIK_SETUP_HAS_KEY) return L_("密钥已配置 · 默认模型就绪");
	if (flags & AIK_SETUP_CONFIGURED) return L_("已选择模型 · 未配置密钥");
	if (flags & AIK_SETUP_WRITABLE) return L_("尚未配置默认模型");
	return L_("当前配置入口不可用");
}

static void settings_model_view(struct workspace *w, struct surface *s)
{
	const struct model_settings *m = &w->model;
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	unsigned flags = m->current.flags;
	int can_edit = (flags & AIK_SETUP_WRITABLE) && !w->chat.sending;
	const char *status = model_status_summary(m);
	char detail[160];

	paint_box(s, x, 208, width, 92, 10, SOFT);
	paint_label(s, x + 16, 218, 220, 14, 1, MUTED, L_("当前连接状态"));
	paint_label(s, x + 16, 240, width - 220, 21, 1, INK,
		    m->current.model[0] ? m->current.model : status);
	snprintf(detail, sizeof(detail), "%s  ·  %s",
		 m->current.protocol ? protocol_name(m->current.protocol) : L_("未指定协议"), status);
	paint_label(s, x + 16, 270, width - 220, 15, 1, MUTED, detail);
	if (flags & AIK_SETUP_WRITABLE)
		button_sized(w, s, x + width - 196, 232, 180, 44, 16, L_("自定义连接  E"),
			     WORK_MODEL_EDIT, 0, can_edit ? 1 : -1);

	paint_label(s, x, 318, width, 18, 1, INK, L_("常用供应商预设"));
	/* The words of the English tier need a second row above the presets:
	 * what is under them takes the room of it. */
	const char *hint = L_("点击供应商自动预填协议、官方地址与可选模型；填写掩码密钥并测试后即可保存并设为默认。");
	int drop = surface_text_room(s, 14, width, hint) > width ? 21 : 0;

	paint_label(s, x, 344, width, 14, drop ? 2 : 1, MUTED,
		    hint);

	for (size_t i = 0; i < 4; ++i) {
		const struct model_preset_spec *p = &MODEL_PRESETS[i];
		int col = (int)(i % 2), row = (int)(i / 2);
		int cx = x + col * 404, cy = 374 + row * 98 + drop, cw = 384, ch = 84;
		int featured = (p->id == MODEL_PRESET_DEEPSEEK);

		paint_box(s, cx, cy, cw, ch, 10, featured ? TEAL : LINE);
		paint_box(s, cx + 1, cy + 1, cw - 2, ch - 2, 9, featured ? 0xf3faf8 : PANEL);
		/* The pill of the recommended preset is as wide as its words, and the
		 * name beside it gives it the room. */
		const char *recommended = featured ? L_("推荐预设") : NULL;
		int pill = featured ? surface_text_room(s, 13, 60, recommended) - 60 : 0;

		paint_label(s, cx + 16, cy + 12, cw - 116 - pill, 19, 1, featured ? TEAL : INK, L_(p->name));
		if (featured) {
			paint_box(s, cx + cw - 92 - pill, cy + 12, 76 + pill, 22, 5, SIDEBAR_ACTIVE);
			paint_label(s, cx + cw - 82 - pill, cy + 15, 60 + pill, 13, 1, TEAL, recommended);
		}
		paint_label(s, cx + 16, cy + 38, cw - 32, 14, 1, MUTED, p->url);
		paint_label(s, cx + 16, cy + 58, cw - 32, 13, 1, TEAL, L_(p->tagline));
		if (can_edit)
			target(w, cx, cy, cw, ch, WORK_MODEL_PRESET, (size_t)p->id);
	}

	/* Custom compatible endpoint bar */
	/* The bar of the custom endpoint grows by the second row its second
	 * line needs, as the page above it grew. */
	const char *works = L_("支持任意 OpenAI 兼容或 Anthropic Messages 端点（含本地 127.0.0.1 服务）");
	int grown = surface_text_room(s, 14, width - 220, works) > width - 220 ? 21 : 0;

	paint_box(s, x, 576 + drop, width, 60 + grown, 10, LINE);
	paint_box(s, x + 1, 577 + drop, width - 2, 58 + grown, 9, PANEL);
	paint_label(s, x + 16, 587 + drop, width - 220, 18, 1, INK, L_("自定义兼容接口"));
	paint_label(s, x + 16, 612 + drop, width - 220, 14, grown ? 2 : 1, MUTED,
		    works);
	button_sized(w, s, x + width - 178, 586 + drop, 162, 40, 15, L_("打开自定义  E"),
		     WORK_MODEL_EDIT, 0, can_edit ? 0 : -1);

	if (!(flags & AIK_SETUP_WRITABLE)) {
		struct aik_input_view ro = {
			.x = x, .y = 656 + drop + grown, .width = width, .height = 44,
			.font_size = 16, .lines = 1, .radius = 7,
			.state = (flags & AIK_SETUP_MANAGED) ? AIK_INPUT_READONLY : AIK_INPUT_DISABLED,
			.flags = AIK_INPUT_FLAG_BADGE,
			.text = m->current.model[0] ? m->current.model : status,
			.length = strlen(m->current.model[0] ? m->current.model : status),
			.placeholder = status,
		};

		aik_input_draw(s, &ro, NULL);
	} else {
		const char *written = L_("配置写入 ~/.aikernel/model.toml（0600 权限），先通过探测再更新默认模型，密钥不落审计日志。");
		int file_rows = surface_text_room(s, 14, width, written) > width ? 2 : 1;

		paint_label(s, x, 658 + drop + grown, width, 14, file_rows, MUTED,
			    written);
	}
}

static void settings_default_model(struct workspace *w, struct surface *s)
{
	const struct model_settings *m = &w->model;
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	const char *status = model_status_summary(m);
	const char *model_name = m->current.model[0] ? m->current.model : L_("尚未配置默认模型");
	const char *proto = m->current.protocol ? protocol_name(m->current.protocol) : L_("待配置");
	int can_edit = (m->current.flags & AIK_SETUP_WRITABLE) && !w->chat.sending;

	paint_label(s, x, 210, width, 15, 1, MUTED, L_("当前默认模型（只读概览）"));
	struct aik_input_view ro_model = {
		.x = x, .y = 234, .width = width, .height = 44,
		.font_size = 17, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = model_name, .length = strlen(model_name),
	};

	aik_input_draw(s, &ro_model, NULL);

	paint_label(s, x, 294, 380, 15, 1, MUTED, L_("协议类型"));
	paint_label(s, x + 404, 294, 384, 15, 1, MUTED, L_("配置槽位"));
	struct aik_input_view ro_proto = {
		.x = x, .y = 318, .width = 384, .height = 42,
		.font_size = 16, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = proto, .length = strlen(proto),
	};
	static const char slot_info[] = "aik_desktop (~/.aikernel/model.toml)";
	struct aik_input_view ro_slot = {
		.x = x + 404, .y = 318, .width = 384, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = slot_info, .length = sizeof(slot_info) - 1,
	};

	aik_input_draw(s, &ro_proto, NULL);
	aik_input_draw(s, &ro_slot, NULL);

	paint_box(s, x, 382, width, 54, 8, SOFT);
	paint_label(s, x + 16, 398, width - 32, 16, 1, INK, status);

	paint_label(s, x, 460, width, 17, 1, INK, L_("快捷配置默认模型"));
	const char *quick = L_("选择以下入口跳转到「模型与连接」，填入密钥并测试通过后自动设为默认模型。");
	int drop = surface_text_room(s, 14, width, quick) > width ? 21 : 0;

	paint_label(s, x, 488, width, 14, drop ? 2 : 1, MUTED,
		    quick);
	button_sized(w, s, x, 522 + drop, 248, 44, 16, L_("配置 DeepSeek 对话"),
		     WORK_MODEL_QUICK_PRESET, 0, can_edit || !m->current.flags ? 1 : -1);
	button_sized(w, s, x + 264, 522 + drop, 256, 44, 16, L_("配置 DeepSeek 推理"),
		     WORK_MODEL_QUICK_PRESET, 1, can_edit || !m->current.flags ? 0 : -1);
	/* The last of the three keeps its right edge and takes the room of its words. */
	const char *go_text = L_("前往模型与连接  1");
	int go = button_room(s, 16, 252, go_text);

	button_sized(w, s, x + 788 - go, 522 + drop, go, 44, 16, go_text,
		     WORK_SETTINGS_MODEL, 0, 0);
}

static void settings_appearance(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	const char *theme_text = L_("石墨（默认）");
	const char *wallpaper_text = L_("峡湾 (Fjord)");
	const char *dock_text = L_("底部居中");
	const char *pointer_text = L_("经典高对比（文本区自动 I 形指针）");

	if (w->edge_store) {
		int64_t id = 0;
		struct canvas_layout layout;

		if (canvas_current(w->edge_store, &id) == CANVAS_OK &&
		    canvas_load(w->edge_store, id, 0, &layout) == CANVAS_OK) {
			theme_text = layout.theme == CANVAS_LIGHT ? L_("浅色明净") : L_("石墨深色");
			wallpaper_text = desktop_lang_display(canvas_wallpaper_title(layout.wallpaper));
			dock_text = layout.dock == CANVAS_TOP ? L_("顶部") :
				layout.dock == CANVAS_DOCK_HIDDEN ? L_("自动隐藏") : L_("底部居中");
			pointer_text = layout.cursor == CANVAS_CURSOR_AMBER ?
				L_("琥珀高亮（文本区自动 I 形指针）") : L_("经典高对比（文本区自动 I 形指针）");
		}
	}

	paint_box(s, x, 212, width, 212, 10, SOFT);
	paint_label(s, x + 18, 228, 300, 18, 1, INK, L_("当前桌面视觉参数"));
	const char *labels[] = { L_("界面主题"), L_("画布壁纸"), L_("底栏位置"), L_("鼠标指针") };
	const char *values[] = { theme_text, wallpaper_text, dock_text, pointer_text };

	for (size_t i = 0; i < 4; ++i) {
		int row = 266 + (int)i * 36;

		paint_label(s, x + 18, row, 180, 16, 1, MUTED, labels[i]);
		paint_label(s, x + 210, row, width - 228, 16, 1, INK, values[i]);
	}

	paint_label(s, x, 448, width, 18, 1, INK, L_("输入控件状态视觉规范"));
	paint_label(s, x, 476, width, 14, 1, MUTED,
		    L_("全桌面统一共用输入控件：焦点高亮环、精确竖线光标、选区高亮以及只读/禁用明确区分。"));

	struct aik_input_view sample_ro = {
		.x = x, .y = 510, .width = 384, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = L_("只读字段样式"), .length = strlen(L_("只读字段样式")),
	};
	struct aik_input_view sample_dis = {
		.x = x + 404, .y = 510, .width = 384, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_DISABLED, .flags = AIK_INPUT_FLAG_BADGE,
		.text = L_("禁用字段样式"), .length = strlen(L_("禁用字段样式")),
	};

	aik_input_draw(s, &sample_ro, NULL);
	aik_input_draw(s, &sample_dis, NULL);
	paint_label(s, x, 580, width, 15, 2, MUTED,
		    L_("如需切换壁纸与主题，可在超级画布桌面按 A 或右键画布打开「外观预览」即时保存。"));
}

static void settings_keyboard(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	/* With the engine gone the page says whether the shell may still launch it
	 * again; its button asks for that as the other entries of the switch do. */
	int retry = desktop_ime.state == IME_UNAVAILABLE && desktop_ime.relaunch;
	const char *ime_state = desktop_ime.state == IME_READY ?
		(desktop_ime.chinese ? L_("已就绪 · 当前为中文拼音") : L_("已就绪 · 当前为英文直接输入")) :
		desktop_ime.state == IME_STARTING ? L_("拼音输入法正在后台加载…") :
		retry ? L_("拼音输入法不可用（已回退英文直接输入），可重新启动") :
		desktop_ime.state == IME_UNAVAILABLE ? L_("拼音输入法多次启动失败，本次登录内不再重试，请退出重新登录") :
		L_("未挂载拼音输入法进程");
	const char *ime_button = desktop_ime.state == IME_READY ?
		(desktop_ime.chinese ? L_("当前：中 · 拼音") : L_("切换为中文拼音")) :
		desktop_ime.state == IME_STARTING ? L_("拼音启动中…") :
		desktop_ime.state == IME_UNAVAILABLE ? (retry ? L_("重新启动拼音") : L_("拼音不可用")) :
		desktop_ime.chinese ? L_("当前：中 · 拼音") : L_("切换为中文拼音");

	aik_input_clamp(w->kb_test, sizeof(w->kb_test), &w->kb_test_len,
			&w->kb_test_cursor, &w->kb_test_anchor);

	paint_box(s, x, 212, width, 86, 10, SOFT);
	paint_label(s, x + 16, 224, 240, 17, 1, INK, L_("中文输入法 (Rime)"));
	paint_label(s, x + 16, 254, width - 50 - button_room(s, 15, 180, ime_button), 15, 1, MUTED, ime_state);
	button_sized(w, s, x + width - 16 - button_room(s, 15, 180, ime_button), 232, button_room(s, 15, 180, ime_button), 44, 15, ime_button,
		     WORK_SETTINGS_IME_TOGGLE, 0,
		     desktop_ime.state == IME_READY ? desktop_ime.chinese : retry ? 0 : -1);

	paint_label(s, x, 318, width, 17, 1, INK, L_("输入交互测试区（悬停 I 形指针 · 点击/拖选/Shift+方向键/Ctrl+A）"));
	struct aik_input_view test_view = {
		.x = x, .y = 348, .width = width, .height = 46,
		.font_size = 17, .lines = 1, .radius = 7,
		.state = w->kb_test_focused ? AIK_INPUT_FOCUSED : AIK_INPUT_EDITABLE,
		.text = w->kb_test, .length = w->kb_test_len,
		.cursor = w->kb_test_cursor, .anchor = w->kb_test_anchor,
		.placeholder = L_("点击此处输入，支持方向键/Home/End 移动光标与鼠标拖选/Ctrl+A 选区高亮…"),
		.preedit = aik_ime_preedit(w->kb_test),
	};

	aik_input_draw(s, &test_view, &w->kb_test_layout);
	text_target(w, x, 348, width, 46, WORK_SETTINGS_KB_TEST, 0);

	size_t sel_a = w->kb_test_anchor < w->kb_test_cursor ? w->kb_test_anchor : w->kb_test_cursor;
	size_t sel_b = w->kb_test_anchor < w->kb_test_cursor ? w->kb_test_cursor : w->kb_test_anchor;
	char ro_status[160];

	snprintf(ro_status, sizeof(ro_status), L_("字符 %zu  ·  光标字节 %zu  ·  已选字节 %zu"),
		 utf8_count_chars(w->kb_test, w->kb_test_len), w->kb_test_cursor, sel_b - sel_a);
	struct aik_input_view ro_view = {
		.x = x, .y = 408, .width = width, .height = 40,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = ro_status, .length = strlen(ro_status),
	};

	aik_input_draw(s, &ro_view, NULL);

	paint_box(s, x, 468, width, 210, 10, SOFT);
	const char *shortcuts = L_("常用系统与编辑快捷键");

	paint_label(s, x + 16, 482, surface_text_room(s, 17, 300, shortcuts), 17, 1, INK, shortcuts);
	char edge_key[40];

	snprintf(edge_key, sizeof(edge_key), "F%u", w->edge_key ? w->edge_key : CANVAS_EDGE_DEFAULT_KEY);
	const char *klabels[] = { L_("中英切换"), L_("移动光标 / 选区"), L_("全选 / 清空"), L_("通知 / 设置"), L_("收起与恢复 AI 工作台") };
	const char *kvals[] = {
		"Ctrl + Space",
		L_("← / → / Home / End · Shift+方向键 · 鼠标拖选"),
		L_("Ctrl + A 全选  ·  Ctrl + U 清空"),
		L_("F9 通知抽屉  ·  F10 系统设置"),
		edge_key,
	};

	int label_room = 210;

	for (size_t i = 0; i < 5; ++i)
		label_room = surface_text_room(s, 15, label_room, klabels[i]);
	for (size_t i = 0; i < 5; ++i) {
		int row = 516 + (int)i * 31;

		paint_label(s, x + 16, row, label_room, 15, 1, MUTED, klabels[i]);
		paint_label(s, x + 26 + label_room, row, width - 42 - label_room, 15, 1, INK, kvals[i]);
	}
}

static void settings_status(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	char display_res[128];

	snprintf(display_res, sizeof(display_res), L_("逻辑画布 %d × %d  ·  当前输出 %d × %d"),
		 FRAME_WIDTH, FRAME_HEIGHT, s->width, s->height);
	paint_box(s, x, 210, width, 114, 10, SOFT);
	paint_label(s, x + 18, 224, 240, 18, 1, INK, L_("显示输出与缩放"));
	paint_label(s, x + 18, 256, width - 36, 16, 1, INK, display_res);
	paint_label(s, x + 18, 286, width - 36, 14, 1, MUTED,
		    L_("按纵横比等比光栅化，文本输入区自动切换 I 形光标并保持像素清晰对齐。"));

	paint_box(s, x, 342, width, 212, 10, SOFT);
	systems(w, s, x + 18, 358, width - 36);

	paint_box(s, x, 572, width, 96, 10, SOFT);
	const char *summary_text = L_("当前会话与设备摘要");

	paint_label(s, x + 18, 586, surface_text_room(s, 18, 200, summary_text), 18, 1, INK, summary_text);
	paint_label(s, x + 18, 616, width - 36, 15, 1, w->connected ? TEAL : MUTED,
		    w->chat.sending ? L_("对话回复中") :
		    w->connected ? workspace_state_text(w->status) : L_("观察连接已断开"));
	char hw[128];

	snprintf(hw, sizeof(hw), "%s  ·  %s",
		 w->network_ready ? L_("网络在线") : L_("无可用网络"),
		 w->audio_ready ? L_("已检测到音频设备") : L_("暂无音频设备"));
	paint_label(s, x + 18, 640, width - 36, 14, 1, MUTED, hw);
}

/* Why there is no voice on this seat, said when the Sound page is drawn. The
 * shell fixes the reason when the process starts and keeps it as its key: a
 * sentence translated at the start would stay in the language the desktop
 * started with after the language was switched at runtime. Exported for the
 * unit test. */
const char *workspace_voice_setup_text(int setup)
{
	switch (setup) {
	case VOICE_SETUP_MODEL: return L_("语音需要本地转写模型");
	case VOICE_SETUP_RUNTIME: return L_("语音需要录音和转写组件");
	default: return NULL;
	}
}

/* The name of a session on show. A session without a title is stored under
 * the placeholder, as zh bytes like a stored value (shell.c, where the
 * session and the overview arrive), so every page asks here: the placeholder
 * then follows a language switched at runtime, where a translation kept with
 * the session would stay in the language the desktop had when it arrived. A
 * title of the user's own is not in the table and comes back as it is.
 * Exported for the shell's edge panel and the notice drawer. */
const char *workspace_session_title(const char *stored)
{
	return desktop_lang_display(stored);
}

static void settings_sound(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;

	paint_box(s, x, 212, width, 104, 10, SOFT);
	paint_label(s, x + 18, 226, 260, 18, 1, INK, L_("本机音频硬件"));
	paint_label(s, x + 18, 260, width - 36, 16, 1, w->audio_ready ? TEAL : MUTED,
		    w->audio_ready ? L_("已检测到本机音频控制设备 (/dev/snd/controlC*)") :
		    L_("本席位暂未检测到可用音频设备"));
	paint_label(s, x + 18, 286, width - 36, 14, 1, MUTED,
		    L_("语音听写与朗读播报仅在本地运行，不上传原始音频流。"));

	paint_box(s, x, 336, width, 188, 10, SOFT);
	const char *voice_text = L_("本地语音听写与播报");

	paint_label(s, x + 18, 352, surface_text_room(s, 18, 260, voice_text), 18, 1, INK, voice_text);
	if (w->voice_configured) {
		paint_label(s, x + 18, 386, width - 36, 15, 1, MUTED,
			    L_("开启「语音对话」后松手自动发送；已有文字草稿时仍保留手动发送。"));
		button_sized(w, s, x + 18, 424, 240, 44, 16,
			     w->voice_turn ? L_("语音对话已开 · V") : L_("语音对话已关 · V"),
			     WORK_VOICE_TURN, 0, w->voice_turn);
		button_sized(w, s, x + 274, 424, 240, 44, 16,
			     w->voice_speak ? L_("语音播报已开 · Y") : L_("语音播报已关 · Y"),
			     WORK_VOICE_SPEAK, 0, w->voice_speaker_available ? w->voice_speak : -1);
	} else if (w->voice_setup) {
		paint_label(s, x + 18, 386, width - 36, 16, 1, INK,
			    workspace_voice_setup_text(w->voice_setup));
		paint_label(s, x + 18, 418, width - 36, 15, 1, MUTED,
			    L_("在文字终端运行 aik-voice-model download 准备本地模型后重新登录桌面。"));
	} else {
		paint_label(s, x + 18, 388, width - 36, 15, 1, MUTED,
			    L_("当前席位未挂载语音录音/转写参数，语音交互开关处于未启用状态。"));
	}
}

static void settings_network(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	const char *detail = w->net_detail[0] ? w->net_detail :
		(w->network_ready ? L_("本地网络接口在线") : L_("暂无活动的非回环网络接口"));

	paint_box(s, x, 212, width, 146, 10, SOFT);
	paint_label(s, x + 18, 226, 260, 18, 1, INK, L_("本地网络连接"));
	paint_label(s, x + 18, 260, width - 36, 17, 1, w->network_ready ? TEAL : WARN,
		    w->network_ready ? L_("在线 · 已检测到可用网络接口") : L_("离线 · 暂无可用外部连接"));
	struct aik_input_view ro_if = {
		.x = x + 18, .y = 296, .width = width - 36, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = detail, .length = strlen(detail),
	};

	aik_input_draw(s, &ro_if, NULL);

	paint_box(s, x, 378, width, 168, 10, SOFT);
	const char *boundary_text = L_("AI 模型连接安全边界");

	paint_label(s, x + 18, 394, surface_text_room(s, 18, 300, boundary_text), 18, 1, INK, boundary_text);
	paint_label(s, x + 18, 428, width - 36, 15, 2, MUTED,
		    L_("远端模型供应商（如 https://api.deepseek.com）强制校验 HTTPS；本地调试仅放行 http://127.0.0.1。"));
	paint_label(s, x + 18, 480, width - 36, 15, 2, MUTED,
		    L_("模型连接探测在独立同用户子进程执行，测试失败不会改写现有 ~/.aikernel/model.toml。"));
}

static void settings_account(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	struct passwd *pw = getpwuid(getuid());
	const char *user = (pw && pw->pw_name) ? pw->pw_name : (getenv("USER") ? getenv("USER") : "local-user");
	const char *home = getenv("HOME");
	char seat_line[160];

	snprintf(seat_line, sizeof(seat_line), "%s (UID %u)  ·  %s",
		 user, (unsigned)getuid(), w->chat.source ? L_("可对话授权席位") : L_("只读观察席位"));
	paint_label(s, x, 210, width, 15, 1, MUTED, L_("当前登录席位"));
	struct aik_input_view ro_seat = {
		.x = x, .y = 234, .width = width, .height = 44,
		.font_size = 16, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = seat_line, .length = strlen(seat_line),
	};

	aik_input_draw(s, &ro_seat, NULL);

	const char *home_str = (home && home[0]) ? home : L_("未设置 HOME");

	paint_label(s, x, 294, width, 15, 1, MUTED, L_("用户主目录与私有配置根目录"));
	struct aik_input_view ro_home = {
		.x = x, .y = 318, .width = width, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = home_str, .length = strlen(home_str),
	};

	aik_input_draw(s, &ro_home, NULL);

	paint_box(s, x, 382, width, 142, 10, SOFT);
	paint_label(s, x + 18, 398, 280, 18, 1, INK, L_("当前关联会话"));
	paint_label(s, x + 18, 432, width - 36, 16, 1, INK,
		    w->title[0] ? workspace_session_title(w->title) : L_("未命名会话"));
	paint_label(s, x + 18, 462, width - 36, 14, 1, MUTED, w->sid[0] ? w->sid : L_("暂无活跃会话 ID"));
	paint_label(s, x + 18, 488, width - 36, 14, 1, MUTED,
		    L_("模型配置与审计日志均严格限制在当前 UID 私有目录（~/.aikernel，0700/0600）。"));
}

int workspace_edge_height(const struct workspace *w)
{
	enum { HEADER_AND_BUTTON = 98, RECENT_ROWS = 110 };

	if (w->edge_quiet)
		return HEADER_AND_BUTTON + WORKSPACE_EDGE_TASK_HEIGHT;
	return HEADER_AND_BUTTON + ((w->edge_items & CANVAS_EDGE_TASK) ? WORKSPACE_EDGE_TASK_HEIGHT : 0) +
	       ((w->edge_items & CANVAS_EDGE_RECENT) ? RECENT_ROWS : 0);
}

static void settings_edge(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, col_w = 436;
	const int active = w->edge_store != NULL;
	const int task = !!(w->edge_items & CANVAS_EDGE_TASK);
	const int recent = !!(w->edge_items & CANVAS_EDGE_RECENT);

	paint_label(s, x, 222, 260, 17, 1, INK, L_("任务状态"));
	button_sized(w, s, x + col_w - 122, 212, 122, 40, 15,
		     task ? L_("已显示 T") : L_("已隐藏 T"), WORK_EDGE_TASK, 0, active ? task : -1);

	paint_label(s, x, 280, 260, 17, 1, INK, L_("近期对话"));
	button_sized(w, s, x + col_w - 122, 270, 122, 40, 15,
		     recent ? L_("已显示 C") : L_("已隐藏 C"), WORK_EDGE_RECENT, 0, active ? recent : -1);

	const struct workspace_task_ref side = workspace_side_task(w);
	int pinned_task = w->edge_target.task[0] != 0;
	int pinned_session = w->edge_target.sid[0] && !pinned_task;

	/* The buttons of the row stand behind the name of what is followed:
	 * its words go on to a second row when they need one. */
	const char *followed = pinned_task ? L_("跟踪固定任务") : pinned_session ? L_("跟踪固定会话") : L_("跟随当前会话");
	int follow_rows = surface_text_room(s, 17, 200, followed) > 200 ? 2 : 1;

	paint_label(s, x, 336, 200, 17, follow_rows, INK, followed);
	if (pinned_task || pinned_session)
		paint_label(s, x, 360 + 24 * (follow_rows - 1), 196, 13, 1, MUTED, pinned_task ?
			    (side.task ? side.task->title : L_("固定任务暂不可见")) :
			    (w->edge_session_available ? w->edge_session_title : L_("固定会话暂不可见")));
	button_sized(w, s, x + col_w - 252, 330, 120, 40, 14,
		     pinned_task ? L_("取消任务 P") : L_("固定任务 P"), WORK_EDGE_PIN, 0,
		     active ? (pinned_task ? 1 : current_task(w) ? 0 : -1) : -1);
	button_sized(w, s, x + col_w - 122, 330, 122, 40, 14,
		     pinned_session ? L_("取消会话 J") : L_("固定会话 J"), WORK_EDGE_SESSION, 0,
		     active ? (pinned_session ? 1 : w->connected ? 0 : -1) : -1);

	paint_label(s, x, 404, 260, 17, 1, INK, L_("只显示更新通知"));
	button_sized(w, s, x + col_w - 122, 394, 122, 40, 15,
		     w->edge_quiet ? L_("已开启 U") : L_("已关闭 U"), WORK_EDGE_QUIET, 0, active ? w->edge_quiet : -1);

	char shortcut[40];

	snprintf(shortcut, sizeof(shortcut), L_("F%u · 更改 K"),
		 w->edge_key ? w->edge_key : CANVAS_EDGE_DEFAULT_KEY);
	paint_label(s, x, 462, 260, 17, 1, INK, L_("收起与恢复快捷键"));
	button_sized(w, s, x + col_w - button_room(s, 15, 142, shortcut), 452, button_room(s, 15, 142, shortcut), 40, 15, shortcut, WORK_EDGE_KEY, 0, active ? 0 : -1);

	paint_label(s, x, 524, col_w, 15, 2, w->edge_save_error ? WARN : MUTED,
		    !active ? L_("当前未启用超级画布存储，侧边助手偏好为只读。") :
		    w->edge_save_error ? L_("保存失败，请重试。") :
		    L_("修改立即持久化至本机画布设置库，右侧实时预览同步更新。"));

	/* Right-hand live preview card framing shell.c's edge_panel_draw() */
	int prev_h = workspace_edge_height(w) + 64;

	if (prev_h < 220) prev_h = 220;
	paint_box(s, WORKSPACE_EDGE_PREVIEW_X - 14, 206, 332, prev_h, 12, SOFT);
	paint_label(s, WORKSPACE_EDGE_PREVIEW_X, 212, 200, 14, 1, MUTED, L_("实时预览"));
}

static void settings_memory(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	const char *mem_status = L_("本席位的长期记忆授权读口待接入");
	const char *mem_scope = L_("私有数据目录独立隔离 · 永不提交至代码仓库");
	char session_ctx[256];

	paint_box(s, x, 212, width, 112, 10, SOFT);
	paint_label(s, x + 18, 226, 260, 18, 1, INK, L_("AI 长期记忆状态"));
	struct aik_input_view ro_mem = {
		.x = x + 18, .y = 262, .width = width - 36, .height = 42,
		.font_size = 16, .lines = 1, .radius = 7,
		.state = AIK_INPUT_READONLY, .flags = AIK_INPUT_FLAG_BADGE,
		.text = mem_status, .length = strlen(mem_status),
	};

	aik_input_draw(s, &ro_mem, NULL);

	paint_label(s, x, 344, width, 15, 1, MUTED, L_("记忆隐私与隔离策略"));
	struct aik_input_view dis_mem = {
		.x = x, .y = 368, .width = width, .height = 42,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = AIK_INPUT_DISABLED, .flags = AIK_INPUT_FLAG_BADGE,
		.text = mem_scope, .length = strlen(mem_scope),
	};

	aik_input_draw(s, &dis_mem, NULL);

	snprintf(session_ctx, sizeof(session_ctx), LN_("当前会话「%s」· 近期缓存 %zu 条消息", (long)w->message_count),
		 w->title[0] ? workspace_session_title(w->title) : L_("未命名会话"), w->message_count);
	paint_box(s, x, 434, width, 116, 10, SOFT);
	paint_label(s, x + 18, 450, 260, 18, 1, INK, L_("短期会话上下文"));
	paint_label(s, x + 18, 484, width - 36, 15, 1, INK, session_ctx);
	paint_label(s, x + 18, 512, width - 36, 14, 1, MUTED,
		    L_("待本席位长期记忆授权通道就绪后，可在此统一管理记忆检索、清理与权限策略。"));
}

/* A rune the way label() sees it: what it draws for the control runes is a
 * space. Keep this the same as visible_rune() of surface.c. */
static wchar_t settings_visible_rune(wchar_t rune)
{
	if (rune < 0x20 || (rune >= 0x7f && rune <= 0x9f) ||
	    (rune >= 0x2028 && rune <= 0x202e) || (rune >= 0x2066 && rune <= 0x2069))
		return L' ';
	return rune;
}

/* The advances of the glyphs of length bytes at the pixel size the face has:
 * what a run of one row takes. Keep this the same as run_advance() of
 * surface.c. */
static int settings_run_advance(struct surface *s, const char *text, size_t length)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = length;
	int used = 0;

	while (remaining) {
		wchar_t rune;
		size_t count = mbrtowc(&rune, cursor, remaining, &state);

		if (!count || count == (size_t)-1 || count == (size_t)-2) {
			count = 1;
			rune = L'?';
			state = (mbstate_t){0};
		}
		cursor += count;
		remaining -= count;
		if (FT_Load_Char(s->face, (FT_ULong)settings_visible_rune(rune), FT_LOAD_DEFAULT))
			continue;
		used += (int)(s->face->glyph->advance.x >> 6);
	}
	return used;
}

/* How many bytes of a run fit on the row at *pen, and how far the pen moves
 * with them: what draw_run() of surface.c draws, as a measurement. */
static size_t settings_drawn_run(struct surface *s, const char *text, size_t length,
				 int *pen, int right, int pixels, int last, int more)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = length;

	while (remaining) {
		const char *at = cursor;
		wchar_t rune;
		size_t count = mbrtowc(&rune, cursor, remaining, &state);
		int advance;

		if (!count || count == (size_t)-1 || count == (size_t)-2) {
			count = 1;
			rune = L'?';
			state = (mbstate_t){0};
		}
		cursor += count;
		remaining -= count;
		if (FT_Load_Char(s->face, (FT_ULong)settings_visible_rune(rune), FT_LOAD_DEFAULT))
			continue;
		advance = (int)(s->face->glyph->advance.x >> 6);
		if (*pen + advance + (last && more ? pixels : 0) > right)
			return (size_t)(at - text);
		*pen += advance;
	}
	return length;
}

/* The rows label() fills with a paragraph of this page at this width: what
 * it wraps, measured with the face that draws it -- the Chinese tier and a
 * single row take the runes one behind another, the English tier with a row
 * to go on to breaks after a space and never inside a word. The rows under a
 * paragraph follow this count instead of a guess about the language: English
 * fills a row more than Chinese, a wider screen a row less, and the guess
 * let the third row of the ring paragraph land on the row under it. Keep the
 * counting the same as label() and label_words() of surface.c: when the
 * wrapping there changes, change it here. */
static int settings_paragraph_rows(struct surface *s, int width, int size,
				   int lines, const char *text)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = text ? strlen(text) : 0;
	int pixels = (size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;
	int right = width * s->width / FRAME_WIDTH;
	int pen = 0, line = 1;

	if (pixels < 1)
		pixels = 1;
	if (right < 1)
		right = 1;
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)pixels))
		return 1;
	if (lines > 1 && desktop_lang_is_en()) {
		int space = 0, fresh = 1;

		if (!FT_Load_Char(s->face, L' ', FT_LOAD_DEFAULT))
			space = (int)(s->face->glyph->advance.x >> 6);
		while (remaining) {
			size_t length = 0, drawn = 0;
			int gap = 0, more, used, takes, room;

			while (remaining && (*cursor == ' ' || *cursor == '\n')) {
				if (*cursor == '\n' && line < lines) {
					++line;
					pen = 0;
					fresh = 1;
				} else if (!fresh) {
					gap = space;
				}
				++cursor;
				--remaining;
			}
			if (!remaining)
				break;
			while (length < remaining && cursor[length] != ' ' && cursor[length] != '\n')
				++length;
			used = settings_run_advance(s, cursor, length);
			takes = (gap ? space : 0) + used;
			room = takes + (line == lines && length < remaining ? pixels : 0);
			more = length < remaining || pen + takes > right;
			if (used <= right && pen + room > right &&
			    !(line == lines && pen + takes <= right)) {
				if (line == lines)
					return line;
				++line;
				pen = 0;
				fresh = 1;
				gap = 0;
			}
			pen += gap;
			while (!(drawn = settings_drawn_run(s, cursor, length, &pen, right, pixels,
							    line == lines, more))) {
				if (line == lines || pen <= 0)
					return line;
				++line;
				pen = 0;
			}
			cursor += drawn;
			remaining -= drawn;
			fresh = 0;
		}
		return line;
	}
	while (remaining) {
		wchar_t rune;
		size_t count = mbrtowc(&rune, cursor, remaining, &state);
		int advance, reserve;

		if (!count || count == (size_t)-1 || count == (size_t)-2) {
			count = 1;
			rune = L'?';
			state = (mbstate_t){0};
		}
		cursor += count;
		remaining -= count;
		if (rune == L'\n' && line < lines) {
			++line;
			pen = 0;
			continue;
		}
		if (FT_Load_Char(s->face, (FT_ULong)settings_visible_rune(rune), FT_LOAD_DEFAULT))
			continue;
		advance = (int)(s->face->glyph->advance.x >> 6);
		reserve = line == lines && remaining ? pixels : 0;
		if (pen + advance + reserve > right) {
			if (line == lines)
				return line;
			++line;
			pen = 0;
			if (advance + (line == lines && remaining ? pixels : 0) > right)
				return line;
		}
		pen += advance;
	}
	return line;
}

/* AI · 对话输入: which key sends, and what the context ring is showing. */
static void settings_chat(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	char headline[112], source[160], desc[512];
	int lines = desktop_lang_is_en() ? 3 : 2, rows, drop, base;

	context_sync(w);
	snprintf(desc, sizeof(desc), L_("%s%s"),
		 L_("输入框支持多行。中文输入法选字时，Enter 先把候选词上屏，两个选项都保留这一规则。"),
		 L_("Ctrl+Enter 在终端里与 Ctrl+J 是同一个键；其余界面里 Enter 与 Ctrl+Enter 仍然等效。"));
	rows = settings_paragraph_rows(s, width - 36, 15, lines, desc);
	drop = rows > 2 ? 22 * (rows - 2) : 0;
	paint_box(s, x, 212, width, 150 + drop, 10, SOFT);
	paint_label(s, x + 18, 226, 300, 18, 1, INK, L_("发送按键  F"));
	paint_label(s, x + 18, 254, width - 36, 15, lines, MUTED, desc);
	const char *send = L_("Ctrl+Enter 发送 · Enter 换行");

	button_sized(w, s, x + 18, 298 + drop, button_room(s, 16, 330, send), 44, 16, send, WORK_SETTINGS_SEND_KEY, 0,
		     w->send_on_enter ? 0 : 1);
	button_sized(w, s, x + 32 + button_room(s, 16, 330, send), 298 + drop, 180, 44, 16, L_("Enter 发送"), WORK_SETTINGS_SEND_KEY, 1, w->send_on_enter);

	snprintf(desc, sizeof(desc), L_("%s%s"),
		 L_("输入框右侧的圆环显示当前会话占模型上下文窗口的比例：低于 70% 为青色，70% 起为琥珀色，90% 起为红色。"),
		 L_("用量取自后端会话账本：估算值标「约」，模型上限没有记录时显示「上限未知」。"));
	rows = settings_paragraph_rows(s, width - 36, 15, lines, desc);
	/* The rows of the ring follow the paragraph: 22 a row, as label() draws
	 * it, plus the gap the page has always had; the base is where the row
	 * under the paragraph starts, and the panel keeps 140 past it -- the
	 * last row of the page and the room under it the Chinese page has
	 * always kept. The Chinese paragraph measures two rows, so the Chinese
	 * page draws as it always drew. */
	base = 424 + drop + 22 * rows + 4;
	paint_box(s, x, 382 + drop, width, base + 140 - (382 + drop), 10, SOFT);
	paint_label(s, x + 18, 396 + drop, 300, 18, 1, INK, L_("上下文用量圆环"));
	paint_label(s, x + 18, 424 + drop, width - 36, 15, lines, MUTED, desc);
	context_headline(&w->usage, headline, sizeof(headline));
	paint_label(s, x + 18, base, 160, 15, 1, MUTED, L_("当前会话"));
	paint_label(s, x + 184, base - 2, width - 202, 17, 1, INK, headline);
	context_source(w, source, sizeof(source));
	paint_label(s, x + 18, base + 28, width - 36, 14, 1, MUTED, source);
	paint_label(s, x + 18, base + 58, width - 36, 14, 1, MUTED, L_("点击圆环展开分项：消息、系统提示、工具与附件。"));
}

/* The language row of the Settings window: the interface language of the
 * whole desktop, shown and switched in the row itself with the hand of the
 * send-key row (two options, the current one highlighted; the page's L key
 * flips them as its F key does). `pick` is 0 for Chinese, 1 for English and
 * 2 for flipping; a click on either option and the key land here. The switch
 * takes effect at once (every label goes through L_() on the next draw);
 * remembering it in the user's file can fail, and the row's status line then
 * carries the reason, written in the language the desktop just went to.
 * Exported for its unit test. */
static char settings_lang_notice[512];

int workspace_settings_lang_pick(size_t pick)
{
	char err[512];
	int to_en = pick == 2 ? !desktop_lang_is_en() : pick == 1;
	int rc = desktop_lang_set(to_en ? UI_LANG_EN : UI_LANG_ZH, err, sizeof(err));

	if (rc == UI_LANG_OK) {
		settings_lang_notice[0] = 0;
	} else if (rc != UI_LANG_ERR_VALUE) {
		snprintf(settings_lang_notice, sizeof(settings_lang_notice),
			 desktop_lang_is_en() ?
			 "The interface language switched, but it was not remembered: %s. "
			 "The next start uses the previous language. The system default needs "
			 "the administrator: aikctl lang set en." :
			 L_("界面语言已切换，但没能记住：%s。下次启动仍用原来的语言。系统级默认需要管理员：aikctl lang set zh。"),
			 err);
	}
	return rc;
}

/* Why the last switch was not remembered, for the row's status line; empty
 * once a switch (or a fresh pick of the running language) is remembered. */
const char *workspace_settings_lang_notice(void)
{
	return settings_lang_notice;
}

static void settings_lang(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_CONTENT_X, width = SETTINGS_CONTENT_W;
	int en = desktop_lang_is_en();

	(void)w;
	paint_box(s, x, 212, width, 140, 10, SOFT);
	paint_label(s, x + 18, 228, 300, 18, 1, INK, L_("语言"));
	/* 中文 is the language's own name; its table row reads Chinese so the
	 * en tier keeps a name for the option without tripping the en != zh
	 * discipline of test_desktop_lang (identical literals merge to one
	 * address, which E1 reads as a fallback). English needs no entry. */
	button_sized(w, s, x + 18, 260, 200, 44, 16, L_("中文"), WORK_SETTINGS_LANG, 0, en ? 0 : 1);
	button_sized(w, s, x + 234, 260, 200, 44, 16, "English", WORK_SETTINGS_LANG, 1, en ? 1 : 0);
	if (settings_lang_notice[0])
		paint_label(s, x + 18, 312, width - 36, 14, 2, WARN, settings_lang_notice);
}

static void settings_sidebar(struct workspace *w, struct surface *s, int editing)
{
	const int sx = SETTINGS_X + 16, sw = SETTINGS_SIDEBAR_W - 32;

	aik_input_clamp(w->settings_search, sizeof(w->settings_search),
			&w->settings_search_len, &w->settings_search_cursor, &w->settings_search_anchor);
	paint_box(s, SETTINGS_X + 1, SETTINGS_Y + SETTINGS_HEADER_H + 1,
		  SETTINGS_SIDEBAR_W - 1, SETTINGS_H - SETTINGS_HEADER_H - 2, 0, SIDEBAR_BG);
	paint_box(s, SETTINGS_X + SETTINGS_SIDEBAR_W, SETTINGS_Y + SETTINGS_HEADER_H + 1,
		  1, SETTINGS_H - SETTINGS_HEADER_H - 2, 0, SIDEBAR_EDGE);

	struct aik_input_view search = {
		.x = sx, .y = SETTINGS_Y + SETTINGS_HEADER_H + 14, .width = sw, .height = 38,
		.font_size = 15, .lines = 1, .radius = 7,
		.state = editing ? AIK_INPUT_DISABLED :
			 w->settings_search_focused ? AIK_INPUT_FOCUSED : AIK_INPUT_EDITABLE,
		.text = w->settings_search, .length = w->settings_search_len,
		.cursor = w->settings_search_cursor, .anchor = w->settings_search_anchor,
		.placeholder = L_("搜索设置项…"),
		.preedit = aik_ime_preedit(w->settings_search),
	};

	aik_input_draw(s, &search, &w->search_layout);
	if (!editing)
		text_target(w, sx, SETTINGS_Y + SETTINGS_HEADER_H + 14, sw, 38, WORK_SETTINGS_SEARCH, 0);

	int y = SETTINGS_Y + SETTINGS_HEADER_H + 66;
	int shown_any = 0;

	for (int group = 0; group < 2; ++group) {
		int group_matches = 0;

		for (size_t i = 0; i < sizeof(SETTINGS_CATEGORIES) / sizeof(SETTINGS_CATEGORIES[0]); ++i) {
			const struct settings_category *c = &SETTINGS_CATEGORIES[i];

			if (c->is_ai == group && contains_icase(c->keywords, w->settings_search))
				++group_matches;
		}
		if (!group_matches)
			continue;
		shown_any = 1;
		if (group == 1) {
			y += 14;
			paint_box(s, sx + 4, y + 6, 8, 8, 4, TEAL);
			paint_label(s, sx + 18, y, sw - 24, 15, 1, TEAL, "AI");
			paint_box(s, sx + 4, y + 22, sw - 8, 1, 0, 0xc3d8d2);
		} else {
			paint_label(s, sx + 6, y, sw - 12, 14, 1, MUTED, L_("系统"));
			paint_box(s, sx + 4, y + 21, sw - 8, 1, 0, SIDEBAR_EDGE);
		}
		y += 28;
		for (size_t i = 0; i < sizeof(SETTINGS_CATEGORIES) / sizeof(SETTINGS_CATEGORIES[0]); ++i) {
			const struct settings_category *c = &SETTINGS_CATEGORIES[i];

			if (c->is_ai != group || !contains_icase(c->keywords, w->settings_search))
				continue;
			int active = (w->settings == c->page);

			if (active) {
				paint_box(s, sx, y, sw, 36, 7, SIDEBAR_ACTIVE);
				paint_box(s, sx, y + 6, 4, 24, 2, TEAL);
			}
			paint_label(s, sx + 14, y + 8, sw - 22, 16, 1,
				    editing ? INPUT_DIS_INK : active ? TEAL : INK, L_(c->title));
			if (!editing)
				target(w, sx, y, sw, 36, WORK_SETTINGS_PAGE, (size_t)c->page);
			y += 40;
		}
	}
	if (!shown_any)
		paint_label(s, sx + 8, y + 12, sw - 16, 15, 2, MUTED, L_("没有匹配的设置项"));

	const char *hint_keys = L_("Tab 切换 · / 搜索 · Esc 关闭");
	int hint_room = surface_text_room(s, 13, sw - 12, hint_keys);

	paint_label(s, sx + 6, SETTINGS_Y + SETTINGS_H - 34, hint_room, 13, 1, MUTED,
		    hint_keys);
}

static void clear_input_drawn(struct workspace *w)
{
	w->chat_layout.drawn = 0;
	for (size_t i = 0; i < 3; ++i)
		w->model_layouts[i].drawn = 0;
	w->search_layout.drawn = 0;
	w->kb_test_layout.drawn = 0;
	desktop_ime.strip_w = 0;
}

/* The candidates of a composition in a box of Settings, drawn after the page:
 * the strip lies over it. */
static void settings_candidates(struct workspace *w, struct surface *s)
{
	struct aik_input_field field;

	if (settings_box(w) != BOX_NONE && workspace_focus_field(w, &field))
		workspace_ime_candidates(w, s, &field);
}

void workspace_settings_draw(struct workspace *w, struct surface *s)
{
	const struct settings_category *cat = find_category(w->settings);
	int editing = workspace_model_grabs(w);
	char crumb[96];

	/* Hit targets below the standalone Settings window stay inactive until it closes. */
	w->target_count = 0;
	clear_input_drawn(w);
	paint_box(s, SETTINGS_X + 4, SETTINGS_Y + 6, SETTINGS_W, SETTINGS_H, 15, 0x162228);
	paint_box(s, SETTINGS_X, SETTINGS_Y, SETTINGS_W, SETTINGS_H, 14, 0xc3d0cc);
	paint_box(s, SETTINGS_X + 1, SETTINGS_Y + 1, SETTINGS_W - 2, SETTINGS_H - 2, 13, PANEL);

	/* Header bar */
	paint_box(s, SETTINGS_X + 1, SETTINGS_Y + 1, SETTINGS_W - 2, SETTINGS_HEADER_H, 12, INPUT_BG);
	paint_box(s, SETTINGS_X + 1, SETTINGS_Y + SETTINGS_HEADER_H, SETTINGS_W - 2, 1, 0, LINE);
	(void)surface_icon(s, DESKTOP_ICON_SETTINGS, SETTINGS_X + 20, SETTINGS_Y + 15, 26, TEAL);
	/* The title takes the room of its word; the trail behind it starts after it. */
	const char *settings_title = L_("设置");
	int title_room = surface_text_room(s, 23, 84, settings_title);

	paint_label(s, SETTINGS_X + 54, SETTINGS_Y + 15, title_room, 23, 1, INK, settings_title);
	snprintf(crumb, sizeof(crumb), "%s  ›  %s", cat->is_ai ? "AI" : L_("系统"), L_(cat->title));
	paint_label(s, SETTINGS_X + 48 + title_room, SETTINGS_Y + 20, 504 - title_room, 16, 1, MUTED, crumb);
	if (!editing)
		button_sized(w, s, SETTINGS_X + SETTINGS_W - 134, SETTINGS_Y + 9, 114, 38, 15,
			     L_("关闭  Esc"), WORK_SETTINGS_CLOSE, 0, 0);

	settings_sidebar(w, s, editing);
	settings_page_header(s, cat);

	if (editing) {
		model_editor(w, s);
	} else {
		switch (w->settings) {
		case SETTINGS_APPEARANCE: settings_appearance(w, s); break;
		case SETTINGS_KEYBOARD: settings_keyboard(w, s); break;
		case SETTINGS_STATUS: settings_status(w, s); break;
		case SETTINGS_SOUND: settings_sound(w, s); break;
		case SETTINGS_NETWORK: settings_network(w, s); break;
		case SETTINGS_ACCOUNT: settings_account(w, s); break;
		case SETTINGS_LANG: settings_lang(w, s); break;
		case SETTINGS_MODEL: settings_model_view(w, s); break;
		case SETTINGS_DEFAULT_MODEL: settings_default_model(w, s); break;
		case SETTINGS_EDGE: settings_edge(w, s); break;
		case SETTINGS_MEMORY: settings_memory(w, s); break;
		case SETTINGS_CHAT: settings_chat(w, s); break;
		case SETTINGS_CLOSED:
		default: break;
		}
	}
	settings_candidates(w, s);
}

/* ---------------- Professional workspace layout ---------------- */

static void professional_navigation(struct workspace *w, struct surface *s)
{
	if (w->navigation_hidden)
		return;

	paint_box(s, 24, 94, 261, 717, 15, 0xe6ebee);
	button(w, s, 38, 111, 106, L_("会话"), WORK_SESSIONS, w->panel == WORKSPACE_SESSIONS);
	button(w, s, 151, 111, 114, L_("任务"), WORK_TASKS, w->panel == WORKSPACE_MAIN);
	if (w->panel == WORKSPACE_SESSIONS) {
		for (size_t i = 0; i < w->session_count; ++i) {
			const struct workspace_session *row = &w->sessions[i];
			int y = 175 + (int)i * 65;
			int current = !strcmp(row->sid, w->sid);

			paint_box(s, 38, y, 231, 56, 7, current ? PANEL : 0xe6ebee);
			paint_label(s, 48, y + 6, 203, 18, 1, INK, workspace_session_title(row->title));
			paint_label(s, 48, y + 30, 203, 14, 1, MUTED,
				    current ? L_("当前会话") : workspace_state_text(row->status));
			target(w, 38, y, 231, 56, WORK_SESSION, i);
		}
		if (!w->session_count)
			paint_label(s, 48, 193, 205, 17, 2, MUTED, L_("暂无其他会话"));
		return;
	}
	size_t end = w->task_start + TASK_PAGE;
	if (end > w->task_count)
		end = w->task_count;
	for (size_t i = w->task_start; i < end; ++i) {
		const struct task_row *row = &w->tasks[i];
		int y = 176 + (int)(i - w->task_start) * 86;
		uint32_t tone = task_color(row->state);

		paint_box(s, 38, y, 231, 76, 8, w->detail_open && i == selected_index(w) ?
			  PANEL : 0xe6ebee);
		paint_label(s, 49, y + 7, 206, 18, 2, INK, row->title[0] ? row->title : L_("未命名任务"));
		paint_box(s, 49, y + 54, 7, 7, 3, tone);
		paint_label(s, 65, y + 48, 188, 15, 1, tone, workspace_state_text(row->state));
		target(w, 38, y, 231, 76, WORK_TASK, i);
	}
	if (!w->task_count)
		paint_label(s, 48, 191, 200, 16, 2, MUTED,
			    w->tasks_ready ? L_("本会话暂无任务") : L_("正在读取任务"));
	if (w->task_count > TASK_PAGE) {
		button(w, s, 39, 724, 102, L_("上一页"), WORK_PREV, w->task_start ? 0 : -1);
		button(w, s, 152, 724, 111, L_("下一页"), WORK_NEXT, end < w->task_count ? 0 : -1);
	}
}

static void professional_history(struct workspace *w, struct surface *s, int left, int right, int bottom)
{
	const struct composer *chat = &w->chat;
	const char *draft = workspace_canvas_reply(w);
	int width = right - left, room;
	size_t count = w->message_count;
	size_t first = chat->sending && count > 2 ? count - 2 : 0;

	/* Message rows are 100 apart from y=179, and a running turn adds a block
	 * underneath, with the tool note below that when there is room. The composer
	 * grows with the draft, so drop the oldest rows that no longer fit above
	 * it, clear of the strip over the text box. */
	room = bottom - (chat->sending ? 0 : COMPOSER_STRIP + 8 - COMPOSER_PANEL_GAP) - 8 - 179;
	while (count - first > 1 && room < (int)(count - first) * 100 + (chat->sending ? 180 : 0))
		++first;
	paint_box(s, left, 94, width, bottom - 94, 15, PANEL);
	paint_label(s, left + 26, 116, width - 64, 18, 1, MUTED, w->earlier ? L_("更早的消息") : L_("会话"));
	const char *older_text = L_("更早消息");
	int older = button_room(s, 17, 134, older_text);

	button(w, s, right - older - 26, 104, older, older_text, WORK_OLDER,
	       w->connected && w->more && !chat->sending ? 0 : -1);
	if (draft)
		button(w, s, left + 106, 104, 191, L_("查看画布草稿"), WORK_DRAFT_DETAIL, 1);
	if (!w->history_ready || !count || w->history_stale)
		paint_label(s, left + 26, 202, width - 58, 19, 2, MUTED,
			    w->history_unavailable ? L_("历史服务暂不可用") : w->history_stale ? L_("历史已更新，按 R 刷新") :
			    w->history_ready ? L_("此会话还没有消息。") : L_("正在打开会话…"));
	for (size_t i = first; i < count; ++i) {
		const struct message_row *row = &w->messages[i];
		int y = 179 + (int)(i - first) * 100;

		if (!row->assistant)
			paint_box(s, left + 24, y - 3, width - 48, 85, 10, 0xeef4f4);
		paint_label(s, left + 38, y + 4, 50, 16, 1, TEAL, row->assistant ? "AI" : L_("你"));
		paint_label(s, left + 99, y + 2, width - 132, 21, 3, INK,
			    row->body == draft ? L_("AI 生成了画布布局草稿") : row->body);
	}
	if (chat->sending) {
		int y = 185 + (int)(count - first) * 100;

		paint_label(s, left + 38, y, 60, 16, 1, TEAL, L_("你"));
		paint_label(s, left + 99, y, width - 132, 20, 2, INK, chat->draft);
		paint_label(s, left + 38, y + 67, 53, 16, 1, TEAL, "AI");
		paint_label(s, left + 99, y + 67, width - 132, 21, 4, INK,
			    chat->live[0] ? chat->live : L_("正在回复…"));
	}
	if (chat->sending && w->tool && w->tool->id && bottom >= 662) {
		paint_label(s, left + 26, 596, width - 52, 18, 1, TEAL, w->tool->title);
		paint_label(s, left + 26, 625, width - 52, 16, 2, MUTED, w->tool->note);
	}
}

static void draft_detail(struct workspace *w, struct surface *s)
{
	const char *reply = workspace_canvas_reply(w);
	struct canvas_layout plan;
	char body[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_change change;
	int kind = reply ? canvas_draft_read(reply, body, &plan, &change) : CANVAS_DRAFT_INVALID;

	paint_label(s, 1114, 120, 204, 22, 1, INK, L_("画布草稿"));
	if (kind == CANVAS_DRAFT_INVALID) {
		paint_label(s, 1114, 194, 270, 18, 2, MUTED, L_("草稿暂不可用。"));
		return;
	}
	if (kind == CANVAS_DRAFT_TIMER_ADD) {
		paint_label(s, 1114, 185, 270, 19, 3, INK, L_("添加一个定时提醒。其他布局继续沿用。"));
	} else if (kind == CANVAS_DRAFT_CHANGE) {
		paint_label(s, 1114, 185, 270, 19, 3, INK, L_("这份改动基于指定画布的已保存版本。"));
		paint_label(s, 1114, 255, 270, 17, 3, MUTED, L_("可先看整张画布，再选择要应用的改动。"));
	} else {
		const int x = 1115, y = 180, width = 275, height = 172;

		paint_box(s, x, y, width, height, 9, 0x263e48);
		for (size_t i = 0; i < plan.count; ++i) {
			const struct canvas_tile *tile = &plan.tiles[i];
			int left = tile->x * (width - 18) / plan.columns;
			int right = (tile->x + tile->width) * (width - 18) / plan.columns;
			int top = tile->y * (height - 24) / CANVAS_ROWS;
			int bottom = (tile->y + tile->height) * (height - 24) / CANVAS_ROWS;

			paint_box(s, x + 9 + left, y + 8 + top, right - left - 3, bottom - top - 4, 3,
				  canvas_tile_is_shortcut(tile) ? 0xf4d393 : tile->accent ? 0xa9d3ce : 0xe0e9ed);
		}
		paint_label(s, x, 375, width, 17, 3, MUTED, L_("打开整屏后，可选目标画布并对照当前布局。"));
	}
	button(w, s, 1114, 430, 217, L_("打开整屏对照"), WORK_CANVAS_REVIEW, 1);
}

static void professional_detail(struct workspace *w, struct surface *s)
{
	const struct task_row *task = current_task(w);

	paint_box(s, 1091, 94, 324, 602, 15, 0xd4e0e5);
	paint_box(s, 1093, 96, 320, 598, 13, 0xf4f8f8);
	button(w, s, 1321, 109, 75, L_("关闭"), WORK_DETAIL_CLOSE, 0);
	if (w->detail_open == 2) {
		draft_detail(w, s);
		return;
	}
	paint_label(s, 1114, 120, 204, 22, 1, INK, L_("任务详情"));
	if (task) {
		paint_label(s, 1114, 195, 275, 23, 3, INK, task->title);
		paint_label(s, 1114, 286, 275, 18, 1, task_color(task->state), workspace_state_text(task->state));
		if (!strcmp(task->state, "in_review"))
			paint_label(s, 1114, 334, 275, 17, 3, MUTED, L_("子智能体已交回，等待主会话验收。"));
	} else {
		paint_label(s, 1114, 195, 275, 18, 3, MUTED,
			    w->feedback == WORK_TASK_MISSING ? L_("原任务暂不在当前可见范围。") : L_("在左侧选择任务。"));
	}
}

enum { CONFIRM_LEFT = 746, CONFIRM_TOP = 124, CONFIRM_WIDTH = 653,
       CONFIRM_BUTTON_Y = 736, CONFIRM_DENY_X = 988, CONFIRM_ALLOW_X = 1174,
       CONFIRM_BUTTON_W = 174 };

static void confirm_button(struct surface *s, int x, const char *text, int focused, int approve)
{
	paint_box(s, x, CONFIRM_BUTTON_Y, CONFIRM_BUTTON_W, 53, 9,
		  focused ? 0x0d584e : approve ? 0xd8e8e7 : 0xeee8dd);
	paint_label(s, x + 16, CONFIRM_BUTTON_Y + 14, CONFIRM_BUTTON_W - 32, 19, 1,
		    focused ? 0xffffff : INK, text);
}

void workspace_confirm_draw(struct surface *s, const struct chat_confirmation *confirmation, int focus)
{
	char line[170];
	int left = CONFIRM_LEFT + 25, width = CONFIRM_WIDTH - 50;

	paint_box(s, CONFIRM_LEFT, CONFIRM_TOP, CONFIRM_WIDTH, 686, 16, 0x465e66);
	paint_box(s, CONFIRM_LEFT + 2, CONFIRM_TOP + 2, CONFIRM_WIDTH - 4, 682, 14, PANEL);
	paint_label(s, left, 149, width, 28, 1, INK, L_("等待你的确认"));
	snprintf(line, sizeof(line), "%s  ·  %s", confirmation->tool, confirmation->risk);
	paint_label(s, left, 201, width, 22, 1, TEAL, line);
	if (confirmation->scope[0]) {
		snprintf(line, sizeof(line), L_("操作范围  %s"), confirmation->scope);
		paint_label(s, left, 240, width, 17, 1, MUTED, line);
	}
	paint_label(s, left, 275, width, 19, 5, INK, confirmation->reason);
	paint_box(s, left, 410, width, 1, 0, LINE);
	paint_label(s, left, 435, width, 18, 10, INK, confirmation->summary);
	paint_label(s, left, 699, width, 16, 1, MUTED, L_("Tab 选择 · 回车确认选择 · Esc 拒绝"));
	confirm_button(s, CONFIRM_DENY_X, L_("拒绝"), focus == 1, 0);
	confirm_button(s, CONFIRM_ALLOW_X, L_("仅这次允许"), focus == 2, 1);
}

int workspace_confirm_action(int x, int y)
{
	if (y < CONFIRM_BUTTON_Y || y >= CONFIRM_BUTTON_Y + 53)
		return 0;
	if (x >= CONFIRM_DENY_X && x < CONFIRM_DENY_X + CONFIRM_BUTTON_W)
		return -1;
	return x >= CONFIRM_ALLOW_X && x < CONFIRM_ALLOW_X + CONFIRM_BUTTON_W ? 1 : 0;
}

static void professional_footer(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	surface_desktop_dock(s);
	surface_desktop_icon(s, DESKTOP_ICON_SPACES, 51, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, 40, DESKTOP_DOCK_Y + 4, 50, 44, WORK_DESKTOP, 0);
	paint_label(s, WORK_HIDE_X, WORK_HIDE_Y + 11, WORK_HIDE_W, 16, 1, LIGHT, L_("收起 AI"));
	surface_desktop_icon(s, DESKTOP_ICON_NETWORK, DESKTOP_DOCK_NET_X + 12, DESKTOP_DOCK_Y + 10,
			     w->network_ready ? LIGHT : 0x8a9fa9);
	target(w, DESKTOP_DOCK_NET_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_STATUS, 0);
	surface_desktop_icon(s, DESKTOP_ICON_SOUND, DESKTOP_DOCK_SOUND_X + 12, DESKTOP_DOCK_Y + 10,
			     w->audio_ready ? LIGHT : 0x8a9fa9);
	target(w, DESKTOP_DOCK_SOUND_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_STATUS, 0);
	surface_desktop_icon(s, DESKTOP_ICON_SETTINGS, DESKTOP_DOCK_SETTINGS_X + 12, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, DESKTOP_DOCK_SETTINGS_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_SETTINGS, 0);
	if (notices_open)
		paint_box(s, DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y + 4, 48, 44, 8, 0x405966);
	surface_desktop_icon(s, DESKTOP_ICON_BELL, DESKTOP_DOCK_NOTICE_X + 12, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_NOTICES, 0);
	if (count > 0)
		paint_box(s, DESKTOP_DOCK_NOTICE_X + 32, DESKTOP_DOCK_Y + 9, 8, 8, 4, 0xffc37d);
	surface_dock_clock(s);
}

static void professional(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	int left = w->navigation_hidden ? 46 : 303;
	int right = w->detail_open ? 1077 : 1415;
	struct composer_layout layout;

	paint_box(s, 0, 0, FRAME_WIDTH, FRAME_HEIGHT, 0, 0xedf1f3);
	const char *fold_text = w->navigation_hidden ? L_("展开导航") : L_("收起导航");
	int fold = button_room(s, 17, 115, fold_text);

	button(w, s, 31, 19, fold, fold_text, WORK_NAV_TOGGLE, 0);
	paint_label(s, 54 + fold, 24, 1195 - fold, 30, 1, INK,
		    w->title[0] ? workspace_session_title(w->title) : L_("专业 AI 桌面"));
	if (!w->connected || w->wanted_sid[0] || w->feedback == WORK_SWITCH_FAILED)
		paint_label(s, 171, 65, 712, 16, 1, WARN, w->wanted_sid[0] ? L_("正在切换会话") :
			    w->connected ? L_("目标会话不可用，仍在原会话") : L_("观察连接暂不可用"));
	professional_navigation(w, s);
	/* The composer spans the conversation column and gives it its bottom edge:
	 * both follow the navigation and the detail column. */
	composer_measure(w, s, left, right, &layout);
	/* The panel ends just above the composer's strip; what is listed inside it
	 * stays clear of the strip, or of less while a turn runs (see there). */
	professional_history(w, s, left, right, w->chat.enabled ? layout.box_y - COMPOSER_PANEL_GAP : 696);
	composer(w, s, &layout);
	if (w->detail_open)
		professional_detail(w, s);
	professional_footer(w, s, count, notices_open);
}

void workspace_draw(struct workspace *w, struct surface *s, int64_t notice_count, int notices_open)
{
	size_t selected;

	if (w->task_start >= w->task_count)
		w->task_start = 0;
	selected = selected_index(w);
	if (selected < w->task_count)
		w->task_start = selected / TASK_PAGE * TASK_PAGE;
	w->target_count = 0;
	voice_rect = (struct workspace_rect){0};
	clear_input_drawn(w);
	composer_terminal(w);
	if (w->canvases) {
		professional(w, s, notice_count, notices_open);
		return;
	}
	paint_box(s, 0, 0, FRAME_WIDTH, FRAME_HEIGHT, 0, PAPER);
	top_bar(w, s, notice_count, notices_open);
	header(w, s);
	if (w->panel == WORKSPACE_SESSIONS)
		sessions(w, s);
	else if (w->history_open)
		history(w, s);
	else
		task_queue(w, s);
}

/* ---------------- Actions, navigation & text editing ---------------- */

enum dsk_control workspace_open_task(struct workspace *w, const char *sid,
				     const char *task)
{
	if (!w->connected || !dsk_wire_session_id(sid))
		return DSK_CONTROL_NONE;
	if (strcmp(sid, w->sid) && (w->chat.length || w->chat.sending)) {
		strcpy(w->chat.notice, L_("请先完成当前回复，或清空草稿后再切换会话。"));
		w->panel = WORKSPACE_MAIN;
		w->history_open = 1;
		return DSK_CONTROL_NONE;
	}
	w->feedback = WORK_FEEDBACK_NONE;
	if (!strcmp(sid, w->sid)) {
		w->panel = WORKSPACE_MAIN;
		w->history_open = 0;
		w->detail_open = task != NULL;
		if (task && !workspace_focus_task(w, task))
			w->feedback = WORK_TASK_MISSING;
		return DSK_CONTROL_NONE;
	}
	strcpy(w->wanted_sid, sid);
	snprintf(w->wanted_task, sizeof(w->wanted_task), "%s", task ? task : "");
	return DSK_CONTROL_SWITCH;
}

enum dsk_control workspace_open_activity(struct workspace *w, size_t index)
{
	if (!w->canvases)
		w->chat.editing = 0;
	return workspace_open_task(w, w->activity[index].sid, w->activity[index].task.id);
}

static enum dsk_control select_settings(struct workspace *w, enum settings_page page)
{
	if (workspace_model_grabs(w) || w->settings == page)
		return DSK_CONTROL_NONE;
	w->settings_search_focused = 0;
	w->kb_test_focused = 0;
	if (page == SETTINGS_CLOSED) {
		w->settings_search[0] = 0;
		w->settings_search_len = w->settings_search_cursor = w->settings_search_anchor = 0;
		w->settings_search_pending = 0;
	}
	if (page == SETTINGS_EDGE && w->edge_store) {
		w->edge_items = canvas_edge_items(w->edge_store);
		w->edge_key = canvas_edge_key(w->edge_store);
		w->edge_quiet = canvas_edge_quiet(w->edge_store);
		w->edge_save_error = canvas_edge_target_get(w->edge_store, &w->edge_target) != CANVAS_OK;
	}
	w->settings = page;
	if (page == SETTINGS_STATUS || page == SETTINGS_NETWORK || page == SETTINGS_SOUND)
		workspace_sample(w);
	if (page == SETTINGS_MODEL && w->model.enabled && w->model.phase == MODEL_VIEW) {
		w->model.saved = 0;
		return DSK_CONTROL_MODEL_STATUS;
	}
	return DSK_CONTROL_NONE;
}

void workspace_open_edge_settings(struct workspace *w)
{
	(void)select_settings(w, SETTINGS_EDGE);
}

static void toggle_edge_item(struct workspace *w, enum canvas_edge_item item)
{
	if (w->settings != SETTINGS_EDGE || !w->edge_store)
		return;
	int visible = !(w->edge_items & item);

	w->edge_save_error = canvas_edge_set(w->edge_store, item, visible) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_items = canvas_edge_items(w->edge_store);
		puts("AI edge preferences saved.");
	}
}

static void toggle_edge_pin(struct workspace *w, int session)
{
	if (w->settings != SETTINGS_EDGE || !w->edge_store)
		return;
	struct canvas_edge_target pin = {0};
	int clear = w->edge_target.sid[0] && (session == !w->edge_target.task[0]);

	if (!clear) {
		const struct task_row *task = current_task(w);

		if (!w->connected || !dsk_wire_session_id(w->sid) ||
		    (!session && (!task || !dsk_wire_task_id(task->id))))
			return;
		if (!session)
			strcpy(pin.task, task->id);
		strcpy(pin.sid, w->sid);
	}
	w->edge_save_error = canvas_edge_target_set(w->edge_store, clear ? NULL : &pin) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_target = pin;
		w->edge_snapshot = (struct canvas_edge_target){0};
		w->edge_session_available = 0;
		w->edge_message_count = 0;
		puts(session ? (clear ? "AI edge session unpinned." : "AI edge session pinned.") :
		     (clear ? "AI edge task unpinned." : "AI edge task pinned."));
	}
}

static void toggle_edge_quiet(struct workspace *w)
{
	if (w->settings != SETTINGS_EDGE || !w->edge_store)
		return;
	w->edge_save_error = canvas_edge_quiet_set(w->edge_store, !w->edge_quiet) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_quiet = !w->edge_quiet;
		puts(w->edge_quiet ? "AI edge notifications only." : "AI edge previews enabled.");
	}
}

static void cycle_edge_key(struct workspace *w)
{
	if (w->settings != SETTINGS_EDGE || !w->edge_store)
		return;
	unsigned next = w->edge_key == CANVAS_EDGE_DEFAULT_KEY ? 1 :
		w->edge_key == 4 ? CANVAS_EDGE_DEFAULT_KEY : w->edge_key + 1;

	w->edge_save_error = canvas_edge_key_set(w->edge_store, next) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_key = next;
		printf("AI edge shortcut saved: F%u.\n", next);
	}
}

enum dsk_control workspace_settings_toggle(struct workspace *w, int status)
{
	enum settings_page page = status ? SETTINGS_STATUS : SETTINGS_MODEL;

	return select_settings(w, (status ? w->settings == page : w->settings != SETTINGS_CLOSED) ?
				SETTINGS_CLOSED : page);
}

static void model_reset_cursors(struct model_settings *m)
{
	m->cursor[0] = m->anchor[0] = strlen(m->form.url);
	m->cursor[1] = m->anchor[1] = strlen(m->form.model);
	m->cursor[2] = m->anchor[2] = strlen(m->form.key);
}

static int model_begin_edit(struct workspace *w, enum model_preset preset, size_t model_choice)
{
	struct model_settings *m = &w->model;
	const struct model_preset_spec *spec = find_preset(preset);

	if (w->settings != SETTINGS_MODEL || m->phase != MODEL_VIEW ||
	    !(m->current.flags & AIK_SETUP_WRITABLE) || w->chat.sending ||
	    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0))
		return 0;
	m->phase = MODEL_EDIT;
	m->saved = 0;
	m->error = m->overflow = 0;
	m->preset = spec->id;
	m->form = (struct aik_setup_request){
		.version = AIK_SETUP_VERSION,
		.operation = AIK_SETUP_TEST,
		.protocol = spec->id == MODEL_PRESET_CUSTOM ?
			(m->current.protocol == AIK_SETUP_ANTHROPIC ? AIK_SETUP_ANTHROPIC : AIK_SETUP_OPENAI) :
			spec->protocol,
	};
	if (spec->id != MODEL_PRESET_CUSTOM) {
		size_t pick = model_choice < 2 && spec->models[model_choice][0] ? model_choice : 0;

		snprintf(m->form.url, sizeof(m->form.url), "%s", spec->url);
		snprintf(m->form.model, sizeof(m->form.model), "%s", spec->models[pick]);
		m->field = 2; /* Focus API key input immediately */
	} else {
		m->field = 0;
	}
	model_reset_cursors(m);
	return 1;
}

static void model_apply_preset_in_edit(struct workspace *w, enum model_preset preset)
{
	struct model_settings *m = &w->model;
	const struct model_preset_spec *spec = find_preset(preset);

	if (m->phase != MODEL_EDIT)
		return;
	m->preset = spec->id;
	m->error = 0;
	m->overflow &= ~(3u);
	if (spec->id == MODEL_PRESET_CUSTOM) {
		m->form.url[0] = 0;
		m->form.model[0] = 0;
		m->field = 0;
	} else {
		m->form.protocol = spec->protocol;
		snprintf(m->form.url, sizeof(m->form.url), "%s", spec->url);
		snprintf(m->form.model, sizeof(m->form.model), "%s", spec->models[0]);
		m->field = 2;
	}
	model_reset_cursors(m);
}

static enum dsk_control cycle_settings_category(struct workspace *w, int delta)
{
	const size_t total = sizeof(SETTINGS_CATEGORIES) / sizeof(SETTINGS_CATEGORIES[0]);
	size_t idx = 0;

	for (size_t i = 0; i < total; ++i)
		if (SETTINGS_CATEGORIES[i].page == w->settings) {
			idx = i;
			break;
		}
	idx = delta >= 0 ? (idx + 1) % total : (idx + total - 1) % total;
	return select_settings(w, SETTINGS_CATEGORIES[idx].page);
}

static enum dsk_control apply(struct workspace *w, enum workspace_action action, size_t index)
{
	if (w->settings == SETTINGS_CLOSED && action != WORK_EDIT && action != WORK_SEND &&
	    action != WORK_IME && action != WORK_CANDIDATE && action != WORK_NOTICES &&
	    action != WORK_SETTINGS && action != WORK_STATUS && action != WORK_CONTEXT &&
	    (!w->canvases || (action != WORK_TASK && action != WORK_DETAIL_CLOSE &&
			      action != WORK_NAV_TOGGLE && action != WORK_TASKS && action != WORK_DRAFT_DETAIL)))
		w->chat.editing = 0;
	/* The context card is transient: any other control folds it away. The
	 * overlays that keep it do not redraw the workspace underneath them. */
	if (w->context_open && action != WORK_CONTEXT && action != WORK_EDIT && action != WORK_SEND &&
	    action != WORK_STOP && action != WORK_SETTINGS && action != WORK_STATUS && action != WORK_NOTICES)
		w->context_open = 0;
	/* A click on a candidate goes on in the box that is composing, so it keeps
	 * the focus; any other control of Settings takes it from the boxes, the
	 * keyboard page's own 中/英 button included, as before. */
	int keeps_focus = action == WORK_CANDIDATE;

	if (w->settings != SETTINGS_CLOSED && action != WORK_SETTINGS_SEARCH && !keeps_focus)
		w->settings_search_focused = 0;
	if (w->settings != SETTINGS_CLOSED && action != WORK_SETTINGS_KB_TEST && !keeps_focus)
		w->kb_test_focused = 0;

	switch (action) {
	case WORK_EDIT:
		if (workspace_can_compose(w)) {
			w->panel = WORKSPACE_MAIN;
			w->history_open = 1;
			w->chat.editing = 1;
			w->chat.notice[0] = 0;
			aik_input_clamp(w->chat.draft, sizeof(w->chat.draft),
					&w->chat.length, &w->chat.cursor, &w->chat.anchor);
			w->chat.anchor = w->chat.cursor;
		}
		break;
	case WORK_IME:
	case WORK_SETTINGS_IME_TOGGLE:
		workspace_ime_toggle(w);
		break;
	case WORK_CANDIDATE:
		if (front_composing(w) && index < desktop_ime.reply.count)
			desktop_ime.pick = (int)index + AIK_IME_PICK_FIRST;
		break;
	case WORK_CANVAS_DESIGN:
		if (w->canvases && workspace_can_compose(w)) {
			w->chat.canvas_design = !w->chat.canvas_design;
			return apply(w, WORK_EDIT, 0);
		}
		break;
	case WORK_CANVAS_REVIEW:
		if (workspace_canvas_reply(w))
			return DSK_CONTROL_CANVAS_REVIEW;
		break;
	case WORK_SEND:
		if (composer_can_send(w)) {
			composer_trim(&w->chat);
			if (composer_filled(&w->chat))
				return DSK_CONTROL_SEND;
		}
		break;
	case WORK_CONTEXT:
		w->context_open = !w->context_open;
		break;
	case WORK_SETTINGS_SEND_KEY:
		w->send_on_enter = index == 2 ? !w->send_on_enter : index == 1;
		composer_terminal(w);
		break;
	case WORK_SETTINGS_LANG:
		if (w->settings == SETTINGS_LANG)
			(void)workspace_settings_lang_pick(index);
		break;
	case WORK_STOP:
		if (w->chat.sending)
			return DSK_CONTROL_STOP;
		break;
	case WORK_STATUS:
	case WORK_SETTINGS:
		return workspace_settings_toggle(w, action == WORK_STATUS);
	case WORK_SETTINGS_MODEL:
	case WORK_SETTINGS_STATUS:
		return select_settings(w, action == WORK_SETTINGS_MODEL ? SETTINGS_MODEL : SETTINGS_STATUS);
	case WORK_SETTINGS_EDGE:
		return select_settings(w, SETTINGS_EDGE);
	case WORK_SETTINGS_PAGE:
		if (index >= (size_t)SETTINGS_APPEARANCE && index <= (size_t)SETTINGS_CHAT)
			return select_settings(w, (enum settings_page)index);
		break;
	case WORK_SETTINGS_SEARCH:
		if (!workspace_model_grabs(w)) {
			w->settings_search_focused = 1;
			aik_input_clamp(w->settings_search, sizeof(w->settings_search),
					&w->settings_search_len, &w->settings_search_cursor,
					&w->settings_search_anchor);
		}
		break;
	case WORK_SETTINGS_KB_TEST:
		if (w->settings == SETTINGS_KEYBOARD) {
			w->kb_test_focused = 1;
			aik_input_clamp(w->kb_test, sizeof(w->kb_test),
					&w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor);
		}
		break;
	case WORK_EDGE_TASK:
	case WORK_EDGE_RECENT:
		toggle_edge_item(w, action == WORK_EDGE_TASK ? CANVAS_EDGE_TASK : CANVAS_EDGE_RECENT);
		break;
	case WORK_EDGE_PIN:
	case WORK_EDGE_SESSION:
		toggle_edge_pin(w, action == WORK_EDGE_SESSION);
		break;
	case WORK_EDGE_QUIET:
		toggle_edge_quiet(w);
		break;
	case WORK_VOICE_TURN:
		if ((w->settings == SETTINGS_STATUS || w->settings == SETTINGS_SOUND) && w->voice_configured) {
			w->voice_turn = !w->voice_turn;
			puts(w->voice_turn ? "Voice turn mode enabled." : "Voice turn mode disabled.");
		}
		break;
	case WORK_VOICE_SPEAK:
		if ((w->settings == SETTINGS_STATUS || w->settings == SETTINGS_SOUND) && w->voice_speaker_available) {
			w->voice_speak = !w->voice_speak;
			puts(w->voice_speak ? "Voice playback enabled." : "Voice playback disabled.");
		}
		break;
	case WORK_EDGE_KEY:
		cycle_edge_key(w);
		break;
	case WORK_SETTINGS_CLOSE:
		return select_settings(w, SETTINGS_CLOSED);
	case WORK_DESKTOP:
		if (w->canvases)
			return DSK_CONTROL_DESKTOP_SWITCHER;
		break;
	case WORK_MODEL_EDIT:
		if (w->settings == SETTINGS_DEFAULT_MODEL) {
			if (w->model.phase == MODEL_VIEW && (w->model.current.flags & AIK_SETUP_WRITABLE)) {
				w->settings = SETTINGS_MODEL;
				(void)model_begin_edit(w, MODEL_PRESET_CUSTOM, 0);
				return DSK_CONTROL_NONE;
			}
			return select_settings(w, SETTINGS_MODEL);
		}
		(void)model_begin_edit(w, MODEL_PRESET_CUSTOM, 0);
		break;
	case WORK_MODEL_PRESET:
		if (index < (size_t)MODEL_PRESET_COUNT) {
			if (w->model.phase == MODEL_EDIT)
				model_apply_preset_in_edit(w, (enum model_preset)index);
			else
				(void)model_begin_edit(w, (enum model_preset)index, 0);
		}
		break;
	case WORK_MODEL_QUICK_PRESET:
		if (w->model.phase == MODEL_VIEW && (w->model.current.flags & AIK_SETUP_WRITABLE)) {
			w->settings = SETTINGS_MODEL;
			(void)model_begin_edit(w, MODEL_PRESET_DEEPSEEK, index);
			return DSK_CONTROL_NONE;
		}
		return select_settings(w, SETTINGS_MODEL);
	case WORK_MODEL_PRESET_MODEL:
		if (w->model.phase == MODEL_EDIT && index < 2) {
			const struct model_preset_spec *spec = find_preset(w->model.preset);

			if (spec->models[index][0]) {
				snprintf(w->model.form.model, sizeof(w->model.form.model), "%s",
					 spec->models[index]);
				w->model.cursor[1] = w->model.anchor[1] = strlen(w->model.form.model);
				w->model.overflow &= ~2u;
				w->model.error = 0;
				if (!w->model.form.key[0])
					w->model.field = 2;
			}
		}
		break;
	case WORK_MODEL_FIELD:
		if (w->model.phase == MODEL_EDIT && index < 3)
			w->model.field = index;
		break;
	case WORK_MODEL_PROTOCOL:
		if (w->model.phase == MODEL_EDIT)
			w->model.form.protocol = w->model.form.protocol == AIK_SETUP_OPENAI ?
				AIK_SETUP_ANTHROPIC : AIK_SETUP_OPENAI;
		break;
	case WORK_MODEL_TEST:
		if (w->model.phase == MODEL_EDIT && !w->model.overflow)
			return DSK_CONTROL_MODEL_TEST;
		break;
	case WORK_MODEL_APPLY:
		if (w->model.phase == MODEL_TESTED)
			return DSK_CONTROL_MODEL_APPLY;
		break;
	case WORK_MODEL_CANCEL:
		if (w->model.phase != MODEL_APPLYING)
			return DSK_CONTROL_MODEL_CANCEL;
		break;
	case WORK_NOTICES:
		return DSK_CONTROL_NOTICES;
	case WORK_QUIT:
		return DSK_CONTROL_QUIT;
	case WORK_NAV_TOGGLE:
		w->navigation_hidden = !w->navigation_hidden;
		break;
	case WORK_TASKS:
		w->panel = WORKSPACE_MAIN;
		break;
	case WORK_DETAIL_CLOSE:
		w->detail_open = 0;
		break;
	case WORK_DRAFT_DETAIL:
		w->detail_open = workspace_canvas_reply(w) ? 2 : 0;
		break;
	case WORK_HISTORY:
		if (w->canvases) {
			w->detail_open = !w->detail_open;
			break;
		}
		w->panel = WORKSPACE_MAIN;
		w->history_open = !w->history_open;
		break;
	case WORK_OLDER:
	case WORK_REFRESH:
		if (w->chat.sending)
			break;
		w->panel = WORKSPACE_MAIN;
		w->history_open = 1;
		if (w->connected && !w->history_unavailable &&
		    (action == WORK_REFRESH || w->more))
			return action == WORK_OLDER ? DSK_CONTROL_OLDER : DSK_CONTROL_REFRESH;
		break;
	case WORK_TASK:
		if (seek_task(w, index) && w->canvases)
			w->detail_open = 1;
		break;
	case WORK_NEXT:
		seek_task(w, w->task_start + TASK_PAGE);
		break;
	case WORK_PREV:
		seek_task(w, w->task_start ? w->task_start - TASK_PAGE : 0);
		break;
	case WORK_SESSIONS:
		if (w->session_count)
			w->panel = w->panel == WORKSPACE_SESSIONS ? WORKSPACE_MAIN : WORKSPACE_SESSIONS;
		break;
	case WORK_SESSION:
		if (index < w->session_count)
			return workspace_open_task(w, w->sessions[index].sid, NULL);
		break;
	}
	return DSK_CONTROL_NONE;
}

static int point_in_layout(const struct aik_input_layout *layout, int x, int y)
{
	return layout && layout->valid && layout->drawn &&
	       x >= layout->box_x && x < layout->box_x + layout->box_w &&
	       y >= layout->box_y && y < layout->box_y + layout->box_h;
}

enum desktop_pointer workspace_pointer(const struct workspace *w, int x, int y)
{
	if (!w)
		return DESKTOP_POINTER_ARROW;
	for (size_t i = 0; i < w->target_count; ++i) {
		const struct workspace_target *hit = &w->targets[i];

		if (x >= hit->x && x < hit->x + hit->width &&
		    y >= hit->y && y < hit->y + hit->height)
			return hit->pointer;
	}
	return DESKTOP_POINTER_ARROW;
}

int workspace_drag_select(struct workspace *w, int from_x, int from_y, int x, int y)
{
	if (!w)
		return 0;
	if (w->settings != SETTINGS_CLOSED) {
		if (w->settings == SETTINGS_MODEL && w->model.phase == MODEL_EDIT) {
			char *const fields[] = { w->model.form.url, w->model.form.model, w->model.form.key };
			const size_t caps[] = { sizeof(w->model.form.url), sizeof(w->model.form.model), sizeof(w->model.form.key) };

			for (size_t i = 0; i < 3; ++i) {
				if (!point_in_layout(&w->model_layouts[i], from_x, from_y) ||
				    composing_into(fields[i]))
					continue;
				size_t len = 0;

				aik_input_clamp(fields[i], caps[i], &len, &w->model.cursor[i], &w->model.anchor[i]);
				w->model.field = i;
				w->model.anchor[i] = aik_input_hit_offset(&w->model_layouts[i], fields[i], len, from_x, from_y);
				w->model.cursor[i] = aik_input_hit_offset(&w->model_layouts[i], fields[i], len, x, y);
				return 1;
			}
			return 0;
		}
		if (!workspace_model_grabs(w) && !composing_into(w->settings_search) &&
		    point_in_layout(&w->search_layout, from_x, from_y)) {
			aik_input_clamp(w->settings_search, sizeof(w->settings_search),
					&w->settings_search_len, &w->settings_search_cursor, &w->settings_search_anchor);
			w->settings_search_focused = 1;
			w->kb_test_focused = 0;
			w->settings_search_anchor = aik_input_hit_offset(&w->search_layout, w->settings_search,
									 w->settings_search_len, from_x, from_y);
			w->settings_search_cursor = aik_input_hit_offset(&w->search_layout, w->settings_search,
									 w->settings_search_len, x, y);
			return 1;
		}
		if (w->settings == SETTINGS_KEYBOARD && !composing_into(w->kb_test) &&
		    point_in_layout(&w->kb_test_layout, from_x, from_y)) {
			aik_input_clamp(w->kb_test, sizeof(w->kb_test),
					&w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor);
			w->kb_test_focused = 1;
			w->settings_search_focused = 0;
			w->kb_test_anchor = aik_input_hit_offset(&w->kb_test_layout, w->kb_test,
								 w->kb_test_len, from_x, from_y);
			w->kb_test_cursor = aik_input_hit_offset(&w->kb_test_layout, w->kb_test,
								 w->kb_test_len, x, y);
			return 1;
		}
		return 0;
	}
	if (workspace_can_compose(w) && !composing_into(w->chat.draft) &&
	    point_in_layout(&w->chat_layout, from_x, from_y)) {
		aik_input_clamp(w->chat.draft, sizeof(w->chat.draft),
				&w->chat.length, &w->chat.cursor, &w->chat.anchor);
		w->panel = WORKSPACE_MAIN;
		w->history_open = 1;
		w->chat.editing = 1;
		w->chat.anchor = aik_input_hit_offset(&w->chat_layout, w->chat.draft, w->chat.length, from_x, from_y);
		w->chat.cursor = aik_input_hit_offset(&w->chat_layout, w->chat.draft, w->chat.length, x, y);
		return 1;
	}
	return 0;
}

/* The candidate a point lies on, or `count` when on none. The strip lies over
 * the page, so a click on it is answered before the targets it covers. */
static size_t candidate_at(int x, int y)
{
	int first, pitch, at;
	size_t index, count = desktop_ime.reply.count;

	if (!desktop_ime.strip_w)
		return count;
	first = desktop_ime.strip_x + 12;
	pitch = (desktop_ime.strip_w - 23) / AIK_IME_CANDIDATES;
	if (pitch <= 9 || y < desktop_ime.strip_y + 29 || y >= desktop_ime.strip_y + 57 || x < first)
		return count;
	index = (size_t)(x - first) / (size_t)pitch;
	at = x - first - (int)index * pitch;
	return index < count && at < pitch - 9 ? index : count;
}

int aik_ime_candidate_click(const struct aik_input_field *field, int x, int y)
{
	size_t candidate = candidate_at(x, y);

	if (!field || field->buf != desktop_ime.owner || candidate >= desktop_ime.reply.count)
		return 0;
	desktop_ime.pick = (int)candidate + AIK_IME_PICK_FIRST;
	return 1;
}

enum dsk_control workspace_click(struct workspace *w, int x, int y)
{
	size_t candidate = candidate_at(x, y);

	/* The context card lies over other controls; a click on it only folds it away. */
	if (w->context_open && x >= w->context_rect[0] && x < w->context_rect[0] + w->context_rect[2] &&
	    y >= w->context_rect[1] && y < w->context_rect[1] + w->context_rect[3]) {
		w->context_open = 0;
		return DSK_CONTROL_NONE;
	}
	if (candidate < desktop_ime.reply.count)
		return apply(w, WORK_CANDIDATE, candidate);
	for (size_t i = 0; i < w->target_count; ++i) {
		const struct workspace_target *hit = &w->targets[i];

		if (x >= hit->x && x < hit->x + hit->width && y >= hit->y && y < hit->y + hit->height) {
			enum dsk_control rc = apply(w, hit->action, hit->index);

			if (hit->action == WORK_EDIT && w->chat.editing && !composing_into(w->chat.draft)) {
				size_t off = aik_input_hit_offset(&w->chat_layout, w->chat.draft,
								  w->chat.length, x, y);
				w->chat.cursor = w->chat.anchor = off;
			} else if (hit->action == WORK_MODEL_FIELD && w->model.phase == MODEL_EDIT && hit->index < 3) {
				char *const fields[] = { w->model.form.url, w->model.form.model, w->model.form.key };
				const size_t caps[] = { sizeof(w->model.form.url), sizeof(w->model.form.model), sizeof(w->model.form.key) };
				size_t len = 0;

				aik_input_clamp(fields[hit->index], caps[hit->index], &len,
						&w->model.cursor[hit->index], &w->model.anchor[hit->index]);
				size_t off = aik_input_hit_offset(&w->model_layouts[hit->index],
								  fields[hit->index], len, x, y);
				/* The caret of a box waits while its candidates are up. */
				if (!composing_into(fields[hit->index]))
					w->model.cursor[hit->index] = w->model.anchor[hit->index] = off;
			} else if (hit->action == WORK_SETTINGS_SEARCH && w->settings_search_focused) {
				size_t off = aik_input_hit_offset(&w->search_layout, w->settings_search,
								  w->settings_search_len, x, y);
				if (!composing_into(w->settings_search))
					w->settings_search_cursor = w->settings_search_anchor = off;
			} else if (hit->action == WORK_SETTINGS_KB_TEST && w->kb_test_focused) {
				size_t off = aik_input_hit_offset(&w->kb_test_layout, w->kb_test,
								  w->kb_test_len, x, y);
				if (!composing_into(w->kb_test))
					w->kb_test_cursor = w->kb_test_anchor = off;
			}
			return rc;
		}
	}
	if (w->settings != SETTINGS_CLOSED) {
		w->settings_search_focused = 0;
		w->kb_test_focused = 0;
		if (x < SETTINGS_X || x >= SETTINGS_X + SETTINGS_W ||
		    y < SETTINGS_Y || y >= SETTINGS_Y + SETTINGS_H)
			return apply(w, WORK_SETTINGS_CLOSE, 0);
	}
	return DSK_CONTROL_NONE;
}

enum dsk_control workspace_key(struct workspace *w, int command)
{
	size_t pick = selected_index(w);

	if (command >= 'A' && command <= 'Z')
		command += 'a' - 'A';
	if (command >= '1' && command <= '8') {
		size_t index = (size_t)(command - '1');

		if (w->panel == WORKSPACE_SESSIONS)
			return apply(w, WORK_SESSION, index);
	}
	switch (command) {
	case 'd': return apply(w, WORK_DESKTOP, 0);
	case 'b': return apply(w, WORK_CANVAS_DESIGN, 0);
	case 'g': return apply(w, WORK_CANVAS_REVIEW, 0);
	case 'e': return apply(w, WORK_MODEL_EDIT, 0);
	case 'i': return apply(w, WORK_EDIT, 0);
	case 'x': return apply(w, WORK_STOP, 0);
	case 'v': return apply(w, WORK_SESSIONS, 0);
	case 'c': return apply(w, WORK_HISTORY, 0);
	case 's': return apply(w, WORK_SETTINGS, 0);
	case 'z': return apply(w, WORK_STATUS, 0);
	case 'n': return apply(w, WORK_NOTICES, 0);
	case 'p': return apply(w, WORK_OLDER, 0);
	case 'r': return apply(w, WORK_REFRESH, 0);
	case 'q': return DSK_CONTROL_QUIT;
	case 'j':
		if (w->panel == WORKSPACE_MAIN && (w->canvases || !w->history_open))
			seek_task(w, pick + 1);
		break;
	case 'k':
		if (w->panel == WORKSPACE_MAIN && (w->canvases || !w->history_open) && pick)
			seek_task(w, pick - 1);
		break;
	}
	return DSK_CONTROL_NONE;
}

static int feed_utf8_byte(char *buf, size_t cap, size_t *length, size_t *cursor, size_t *anchor,
			  unsigned char utf8[4], size_t *pending, unsigned char value, int *overflow)
{
	wchar_t point;
	mbstate_t state = {0};

	if (*pending && !is_utf8_cont(value))
		*pending = 0;
	utf8[(*pending)++] = value;
	size_t decoded = mbrtowc(&point, (const char *)utf8, *pending, &state);

	if (decoded == (size_t)-2 && *pending < 4)
		return 0;
	int inserted = 0;

	if (decoded == *pending && valid_input_codepoint(point))
		inserted = aik_input_insert(buf, cap, length, cursor, anchor,
					    (const char *)utf8, decoded, 0, overflow);
	*pending = 0;
	return inserted;
}

static void append_input(struct composer *chat, unsigned char value)
{
	int overflow = 0;

	if (feed_utf8_byte(chat->draft, sizeof(chat->draft), &chat->length,
			   &chat->cursor, &chat->anchor, chat->utf8, &chat->pending, value, &overflow)) {
		chat->notice[0] = 0;
		chat->full = 0;
	} else if (overflow) {
		chat->full = 1;
	}
}

/* The composer takes text the desktop committed for it: a candidate the input
 * method chose, or a dictation. */
static void composer_committed(void *context, int overflow)
{
	struct composer *chat = context;

	if (overflow) {
		strcpy(chat->notice, L_("候选文字超过草稿上限。草稿已保留。"));
		return;
	}
	chat->notice[0] = 0;
	chat->pending = 0;
	chat->full = 0;
}

/* A half-typed UTF-8 sequence of the box is dropped with the text that went in. */
static void search_committed(void *context, int overflow)
{
	(void)overflow;
	((struct workspace *)context)->settings_search_pending = 0;
}

static void kb_test_committed(void *context, int overflow)
{
	(void)overflow;
	((struct workspace *)context)->kb_test_pending = 0;
}

/* Text of the input method went into the box of the custom connection form
 * that has the focus; the form shows that it is in order again. */
static void model_committed(void *context, int overflow)
{
	struct workspace *w = context;
	struct model_settings *m = &w->model;
	unsigned bit = 1u << (m->field < 3 ? m->field : 0);

	if (overflow)
		m->overflow |= bit;
	else
		m->overflow &= ~bit;
	m->error = 0;
}

static void composer_field(struct workspace *w, struct aik_input_field *field)
{
	*field = (struct aik_input_field){
		.x = w->chat_layout.box_x, .y = w->chat_layout.box_y,
		.width = w->chat_layout.box_w, .height = w->chat_layout.box_h,
		.flags = AIK_INPUT_FLAG_MULTILINE,
		.buf = w->chat.draft, .cap = sizeof(w->chat.draft),
		.length = &w->chat.length, .cursor = &w->chat.cursor, .anchor = &w->chat.anchor,
		.changed = composer_committed, .context = &w->chat,
	};
}

int aik_input_commit(const struct aik_input_field *field, const char *text)
{
	const char *start = text;
	size_t size, left, len = 0, end;
	size_t *length = field->length ? field->length : &len;
	/* A box without a caret of its own takes the text at its end. */
	size_t *cursor = field->cursor ? field->cursor : &end;
	size_t *anchor = field->anchor ? field->anchor : &end;
	mbstate_t state = {0};
	int overflow = 0, inserted;

	if (!text)
		return 0;
	size = strlen(text);
	left = size;
	aik_input_clamp(field->buf, field->cap, length, field->cursor, field->anchor);
	end = *length;
	while (left) {
		wchar_t point;
		size_t n = mbrtowc(&point, text, left, &state);

		if (!n || n > left || !valid_input_codepoint(point))
			return 0;
		text += n;
		left -= n;
	}
	inserted = aik_input_insert(field->buf, field->cap, length, cursor, anchor,
				    start, size, 0, &overflow);
	if (field->changed)
		field->changed(field->context, overflow);
	return inserted;
}

int workspace_dictation(struct workspace *w, const char *text)
{
	struct composer *chat = &w->chat;
	size_t before, size = strlen(text);
	int space;
	char input[AIK_CHAT_PROMPT_BYTES + 1];
	struct aik_input_field field;

	aik_input_clamp(chat->draft, sizeof(chat->draft), &chat->length, &chat->cursor, &chat->anchor);
	before = chat->length;
	space = before && chat->draft[before - 1] != ' ';
	if (!workspace_can_compose(w) || !size || size + space > AIK_CHAT_PROMPT_BYTES - before)
		return 0;
	if (space)
		input[0] = ' ';
	memcpy(input + space, text, size + 1);
	chat->cursor = chat->anchor = chat->length;
	composer_field(w, &field);
	(void)aik_input_commit(&field, input);
	if (chat->length == before)
		return 0;
	w->panel = WORKSPACE_MAIN;
	w->history_open = 1;
	chat->editing = 1;
	return 1;
}

int workspace_model_grabs(const struct workspace *w)
{
	return w->settings == SETTINGS_MODEL && w->model.phase >= MODEL_EDIT;
}

int workspace_has_text_focus(const struct workspace *w)
{
	return w && front_box(w) != BOX_NONE;
}

int aik_ime_active(const struct aik_input_field *field)
{
	/* A secret never composes. Its bytes are an API key: the input method is
	 * another process that keeps what is typed into it (the pinyin it learns
	 * in its own user directory), and its strip would show the preedit in
	 * clear text next to a box that exists to mask them. The key is also
	 * always plain ASCII, which pinyin has nothing to compose. So the box
	 * keeps every key as it was typed, masked as before, in either language. */
	return field && desktop_ime.state == IME_READY && desktop_ime.chinese &&
	       !(field->flags & AIK_INPUT_FLAG_MASKED);
}

int aik_ime_composing(const char *buf)
{
	return composing_into(buf);
}

const char *aik_ime_preedit(const char *buf)
{
	const char *preedit = composing_into(buf) ? ime_reply_preedit(&desktop_ime.reply) : "";

	return preedit[0] ? preedit : NULL;
}

int workspace_focus_field(struct workspace *w, struct aik_input_field *field)
{
	const struct aik_input_layout *layout;
	enum input_box box;

	*field = (struct aik_input_field){0};
	if (!w)
		return 0;
	struct model_settings *m = &w->model;
	char *const boxes[] = { m->form.url, m->form.model, m->form.key };
	const size_t caps[] = { sizeof(m->form.url), sizeof(m->form.model), sizeof(m->form.key) };
	size_t i = m->field < 3 ? m->field : 0;

	box = focus_box(w);
	switch (box) {
	case BOX_CHAT:
		composer_field(w, field);
		layout = &w->chat_layout;
		break;
	case BOX_SEARCH:
		*field = (struct aik_input_field){
			.buf = w->settings_search, .cap = sizeof(w->settings_search),
			.length = &w->settings_search_len, .cursor = &w->settings_search_cursor,
			.anchor = &w->settings_search_anchor,
			.changed = search_committed, .context = w,
		};
		layout = &w->search_layout;
		break;
	case BOX_KB_TEST:
		*field = (struct aik_input_field){
			.buf = w->kb_test, .cap = sizeof(w->kb_test),
			.length = &w->kb_test_len, .cursor = &w->kb_test_cursor, .anchor = &w->kb_test_anchor,
			.changed = kb_test_committed, .context = w,
		};
		layout = &w->kb_test_layout;
		break;
	case BOX_MODEL:
		*field = (struct aik_input_field){
			.buf = boxes[i], .cap = caps[i],
			.cursor = &m->cursor[i], .anchor = &m->anchor[i],
			.flags = AIK_INPUT_FLAG_ASCII_NO_SPACE |
				 (i == 2 ? AIK_INPUT_FLAG_MASKED : AIK_INPUT_FLAG_NONE),
			.changed = model_committed, .context = w,
		};
		layout = &w->model_layouts[i];
		break;
	default:
		return 0;
	}
	if (layout->drawn) {
		field->x = layout->box_x;
		field->y = layout->box_y;
		field->width = layout->box_w;
		field->height = layout->box_h;
	}
	return 1;
}

void workspace_ime_toggle(struct workspace *w)
{
	if (desktop_ime.state == IME_READY)
		desktop_ime.chinese = !desktop_ime.chinese;
	else if (desktop_ime.state == IME_UNAVAILABLE)
		/* The switch towards Chinese with the engine gone: the shell launches
		 * the engine again, or has the composer say that it has run out of
		 * launches. */
		desktop_ime.restart = 1;
	else
		return; /* no input method, or its engine is starting */
	/* The switch sits on the composer: turned over the AI workspace, it gives
	 * the composer the keys, as it always did. */
	if (w->settings == SETTINGS_CLOSED && workspace_can_compose(w))
		(void)apply(w, WORK_EDIT, 0);
}

static enum dsk_control model_input(struct workspace *w, unsigned char value)
{
	struct model_settings *m = &w->model;

	if (value == 27)
		return apply(w, WORK_MODEL_CANCEL, 0);
	if (m->phase == MODEL_TESTED && value == 19) /* Ctrl+S */
		return apply(w, WORK_MODEL_APPLY, 0);
	if (m->phase != MODEL_EDIT)
		return DSK_CONTROL_NONE;
	if (value == 20) /* Ctrl+T */
		return apply(w, WORK_MODEL_TEST, 0);
	if (value == 16) /* Ctrl+P */
		return apply(w, WORK_MODEL_PROTOCOL, 0);

	char *const fields[] = { m->form.url, m->form.model, m->form.key };
	const size_t sizes[] = { sizeof(m->form.url), sizeof(m->form.model), sizeof(m->form.key) };

	if (value == '\t' || value == '\r' || value == '\n') {
		m->field = (m->field + 1) % 3;
		size_t flen = 0;

		aik_input_clamp(fields[m->field], sizes[m->field], &flen, NULL, NULL);
		m->cursor[m->field] = m->anchor[m->field] = flen;
		return DSK_CONTROL_NONE;
	}

	size_t idx = m->field < 3 ? m->field : 0;
	char *field = fields[idx];
	size_t cap = sizes[idx];
	size_t len = 0;
	int secure = (idx == 2);
	unsigned bit = 1u << idx;

	aik_input_clamp(field, cap, &len, &m->cursor[idx], &m->anchor[idx]);
	if (value == 1) { /* Ctrl+A */
		aik_input_edit_key(field, cap, &len, &m->cursor[idx], &m->anchor[idx], WORK_KEY_SELECT_ALL, secure);
		return DSK_CONTROL_NONE;
	}
	if (value == 2) { /* Ctrl+B */
		aik_input_edit_key(field, cap, &len, &m->cursor[idx], &m->anchor[idx], WORK_KEY_LEFT, secure);
		return DSK_CONTROL_NONE;
	}
	if (value == 4) { /* Ctrl+D */
		aik_input_edit_key(field, cap, &len, &m->cursor[idx], &m->anchor[idx], WORK_KEY_DELETE, secure);
		m->overflow &= ~bit;
		m->error = 0;
		return DSK_CONTROL_NONE;
	}
	if (value == 5) { /* Ctrl+E */
		aik_input_edit_key(field, cap, &len, &m->cursor[idx], &m->anchor[idx], WORK_KEY_END, secure);
		return DSK_CONTROL_NONE;
	}
	if (value == 6) { /* Ctrl+F */
		aik_input_edit_key(field, cap, &len, &m->cursor[idx], &m->anchor[idx], WORK_KEY_RIGHT, secure);
		return DSK_CONTROL_NONE;
	}
	if (value == 21) { /* Ctrl+U */
		explicit_bzero(field, cap);
		m->cursor[idx] = m->anchor[idx] = 0;
		m->overflow &= ~bit;
	} else if (value == 8 || value == 127) {
		aik_input_backspace(field, cap, &len, &m->cursor[idx], &m->anchor[idx], secure);
		m->overflow &= ~bit;
	} else if (aik_input_accepts(AIK_INPUT_FLAG_ASCII_NO_SPACE, value)) {
		char ch = (char)value;
		int overflow = 0;

		if (aik_input_insert(field, cap, &len, &m->cursor[idx], &m->anchor[idx], &ch, 1, secure, &overflow))
			m->overflow &= ~bit;
		else if (overflow)
			m->overflow |= bit;
	}
	m->error = 0;
	return DSK_CONTROL_NONE;
}

static enum dsk_control settings_search_input(struct workspace *w, unsigned char value)
{
	aik_input_clamp(w->settings_search, sizeof(w->settings_search),
			&w->settings_search_len, &w->settings_search_cursor, &w->settings_search_anchor);
	if (value == 27) {
		if (w->settings_search_len) {
			w->settings_search[0] = 0;
			w->settings_search_len = w->settings_search_cursor = w->settings_search_anchor = 0;
		}
		w->settings_search_pending = 0;
		w->settings_search_focused = 0;
		return DSK_CONTROL_NONE;
	}
	if (value == '\r' || value == '\n') {
		w->settings_search_focused = 0;
		w->settings_search_pending = 0;
		for (size_t i = 0; i < sizeof(SETTINGS_CATEGORIES) / sizeof(SETTINGS_CATEGORIES[0]); ++i)
			if (contains_icase(SETTINGS_CATEGORIES[i].keywords, w->settings_search))
				return select_settings(w, SETTINGS_CATEGORIES[i].page);
		return DSK_CONTROL_NONE;
	}
	if (value == '\t') {
		w->settings_search_focused = 0;
		w->settings_search_pending = 0;
		return DSK_CONTROL_NONE;
	}
	if (value == 1) {
		aik_input_edit_key(w->settings_search, sizeof(w->settings_search),
				   &w->settings_search_len, &w->settings_search_cursor,
				   &w->settings_search_anchor, WORK_KEY_SELECT_ALL, 0);
	} else if (value == 21) {
		w->settings_search[0] = 0;
		w->settings_search_len = w->settings_search_cursor = w->settings_search_anchor = 0;
		w->settings_search_pending = 0;
	} else if (value == 8 || value == 127) {
		if (w->settings_search_pending)
			w->settings_search_pending = 0;
		else
			aik_input_backspace(w->settings_search, sizeof(w->settings_search),
					    &w->settings_search_len, &w->settings_search_cursor,
					    &w->settings_search_anchor, 0);
	} else if (value >= 0x20) {
		int overflow = 0;

		(void)feed_utf8_byte(w->settings_search, sizeof(w->settings_search),
				     &w->settings_search_len, &w->settings_search_cursor,
				     &w->settings_search_anchor, w->settings_search_utf8,
				     &w->settings_search_pending, value, &overflow);
	}
	return DSK_CONTROL_NONE;
}

static enum dsk_control kb_test_input(struct workspace *w, unsigned char value)
{
	aik_input_clamp(w->kb_test, sizeof(w->kb_test),
			&w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor);
	if (value == 27 || value == '\t') {
		w->kb_test_pending = 0;
		w->kb_test_focused = 0;
		return DSK_CONTROL_NONE;
	}
	if (value == 1) {
		aik_input_edit_key(w->kb_test, sizeof(w->kb_test),
				   &w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor,
				   WORK_KEY_SELECT_ALL, 0);
	} else if (value == 21) {
		w->kb_test[0] = 0;
		w->kb_test_len = w->kb_test_cursor = w->kb_test_anchor = 0;
		w->kb_test_pending = 0;
	} else if (value == 8 || value == 127) {
		if (w->kb_test_pending)
			w->kb_test_pending = 0;
		else
			aik_input_backspace(w->kb_test, sizeof(w->kb_test),
					    &w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor, 0);
	} else if (value >= 0x20) {
		int overflow = 0;

		(void)feed_utf8_byte(w->kb_test, sizeof(w->kb_test),
				     &w->kb_test_len, &w->kb_test_cursor, &w->kb_test_anchor,
				     w->kb_test_utf8, &w->kb_test_pending, value, &overflow);
	}
	return DSK_CONTROL_NONE;
}

enum dsk_control workspace_edit_key(struct workspace *w, enum workspace_edit_key key)
{
	if (!w || key == WORK_KEY_NONE)
		return DSK_CONTROL_NONE;
	if (w->settings != SETTINGS_CLOSED) {
		if (w->settings == SETTINGS_MODEL && w->model.phase == MODEL_EDIT) {
			char *const fields[] = { w->model.form.url, w->model.form.model, w->model.form.key };
			const size_t sizes[] = { sizeof(w->model.form.url), sizeof(w->model.form.model), sizeof(w->model.form.key) };

			if (key == WORK_KEY_BACKTAB || key == WORK_KEY_UP) {
				w->model.field = (w->model.field + 2) % 3;
				size_t flen = 0;

				aik_input_clamp(fields[w->model.field], sizes[w->model.field], &flen, NULL, NULL);
				w->model.cursor[w->model.field] = w->model.anchor[w->model.field] = flen;
				return DSK_CONTROL_NONE;
			}
			if (key == WORK_KEY_DOWN) {
				w->model.field = (w->model.field + 1) % 3;
				size_t flen = 0;

				aik_input_clamp(fields[w->model.field], sizes[w->model.field], &flen, NULL, NULL);
				w->model.cursor[w->model.field] = w->model.anchor[w->model.field] = flen;
				return DSK_CONTROL_NONE;
			}
			size_t idx = w->model.field < 3 ? w->model.field : 0;
			size_t len = 0;

			if (aik_input_edit_key(fields[idx], sizes[idx], &len,
					       &w->model.cursor[idx], &w->model.anchor[idx],
					       key, idx == 2) && key == WORK_KEY_DELETE) {
				w->model.overflow &= ~(1u << idx);
				w->model.error = 0;
			}
			return DSK_CONTROL_NONE;
		}
		if (!workspace_model_grabs(w) && w->settings_search_focused) {
			if (key == WORK_KEY_BACKTAB) {
				w->settings_search_focused = 0;
				return DSK_CONTROL_NONE;
			}
			(void)aik_input_edit_key(w->settings_search, sizeof(w->settings_search),
						 &w->settings_search_len, &w->settings_search_cursor,
						 &w->settings_search_anchor, key, 0);
			return DSK_CONTROL_NONE;
		}
		if (w->settings == SETTINGS_KEYBOARD && w->kb_test_focused) {
			if (key == WORK_KEY_BACKTAB) {
				w->kb_test_focused = 0;
				return DSK_CONTROL_NONE;
			}
			(void)aik_input_edit_key(w->kb_test, sizeof(w->kb_test),
						 &w->kb_test_len, &w->kb_test_cursor,
						 &w->kb_test_anchor, key, 0);
			return DSK_CONTROL_NONE;
		}
		if (!workspace_model_grabs(w)) {
			if (key == WORK_KEY_UP || key == WORK_KEY_BACKTAB)
				return cycle_settings_category(w, -1);
			if (key == WORK_KEY_DOWN)
				return cycle_settings_category(w, 1);
		}
		return DSK_CONTROL_NONE;
	}
	int composing = composing_into(w->chat.draft);

	if (w->chat.editing && workspace_can_compose(w) && !composing &&
	    (key == WORK_KEY_CTRL_ENTER || (key == WORK_KEY_ENTER && w->send_on_enter)))
		return apply(w, WORK_SEND, 0);
	if (w->chat.editing && workspace_can_compose(w) && !composing &&
	    (key == WORK_KEY_ENTER || key == WORK_KEY_SHIFT_ENTER)) {
		w->chat.pending = 0;
		composer_newline(&w->chat);
		return DSK_CONTROL_NONE;
	}
	if (w->chat.editing && workspace_can_compose(w) && !composing) {
		w->chat.pending = 0;
		if (aik_input_edit_key(w->chat.draft, sizeof(w->chat.draft),
				       &w->chat.length, &w->chat.cursor, &w->chat.anchor,
				       key, 0) && key == WORK_KEY_DELETE)
			w->chat.full = 0;
	}
	return DSK_CONTROL_NONE;
}

int workspace_sequence(struct workspace *w, const unsigned char *seq, size_t len,
		       enum dsk_control *action)
{
	enum workspace_edit_key key = aik_input_parse_sequence(seq, len);

	if (action)
		*action = DSK_CONTROL_NONE;
	if (!w || key == WORK_KEY_NONE)
		return 0;
	if (w->settings == SETTINGS_CLOSED && !workspace_has_text_focus(w))
		return 0;
	/* Candidates up in the box that has the keys: the edit keys wait until they
	 * are gone, as they always did in the composer. Enter is the one that does
	 * not wait, in every form the terminal reports it: like the Enter byte it
	 * commits the highlighted candidate. */
	if (front_composing(w)) {
		if (key == WORK_KEY_ENTER || key == WORK_KEY_SHIFT_ENTER || key == WORK_KEY_CTRL_ENTER)
			desktop_ime.pick = '\r'; /* the shell hands this key to the IME */
		return 1;
	}
	enum dsk_control rc = workspace_edit_key(w, key);

	if (action)
		*action = rc;
	return 1;
}

enum dsk_control workspace_settings_input(struct workspace *w, int key)
{
	if (workspace_model_grabs(w))
		return model_input(w, (unsigned char)key);
	if (w->settings_search_focused)
		return settings_search_input(w, (unsigned char)key);
	if (w->settings == SETTINGS_KEYBOARD && w->kb_test_focused)
		return kb_test_input(w, (unsigned char)key);
	if (key == '/')
		return apply(w, WORK_SETTINGS_SEARCH, 0);
	if (key >= 'A' && key <= 'Z')
		key += 'a' - 'A';
	switch (key) {
	case 27:
	case 's': return select_settings(w, SETTINGS_CLOSED);
	case 'z': return workspace_settings_toggle(w, 1);
	case '1': return select_settings(w, SETTINGS_MODEL);
	case '2': return select_settings(w, SETTINGS_STATUS);
	case '3': return select_settings(w, SETTINGS_EDGE);
	case '4': return select_settings(w, SETTINGS_APPEARANCE);
	case '5': return select_settings(w, SETTINGS_KEYBOARD);
	case '6': return select_settings(w, SETTINGS_SOUND);
	case '7': return select_settings(w, SETTINGS_NETWORK);
	case '8': return select_settings(w, SETTINGS_ACCOUNT);
	case '9': return select_settings(w, SETTINGS_DEFAULT_MODEL);
	case '0': return select_settings(w, SETTINGS_MEMORY);
	case 't': return apply(w, WORK_EDGE_TASK, 0);
	case 'c': return apply(w, WORK_EDGE_RECENT, 0);
	case 'p': return apply(w, WORK_EDGE_PIN, 0);
	case 'j': return apply(w, WORK_EDGE_SESSION, 0);
	case 'u': return apply(w, WORK_EDGE_QUIET, 0);
	case 'v': return apply(w, WORK_VOICE_TURN, 0);
	case 'y': return apply(w, WORK_VOICE_SPEAK, 0);
	case 'k': return apply(w, WORK_EDGE_KEY, 0);
	case 'f':
		if (w->settings == SETTINGS_CHAT)
			return apply(w, WORK_SETTINGS_SEND_KEY, 2);
		return DSK_CONTROL_NONE;
	case 'l':
		if (w->settings == SETTINGS_LANG)
			return apply(w, WORK_SETTINGS_LANG, 2);
		return DSK_CONTROL_NONE;
	case '\t': return cycle_settings_category(w, 1);
	case 'e': return apply(w, WORK_MODEL_EDIT, 0);
	default: return DSK_CONTROL_NONE;
	}
}

enum dsk_control workspace_input(struct workspace *w, unsigned char value)
{
	struct composer *chat = &w->chat;

	if (w->settings != SETTINGS_CLOSED)
		return workspace_settings_input(w, value);
	if (value == 27) {
		if (w->context_open) {
			w->context_open = 0;
			return DSK_CONTROL_NONE;
		}
		chat->editing = 0;
		chat->pending = 0;
		aik_input_clamp(chat->draft, sizeof(chat->draft), &chat->length, &chat->cursor, &chat->anchor);
		chat->anchor = chat->cursor;
		return DSK_CONTROL_NONE;
	}
	if (!value)
		return apply(w, WORK_IME, 0);
	if (!chat->editing) {
		if (value == '\t' && workspace_can_compose(w))
			return apply(w, WORK_EDIT, 0);
		return workspace_key(w, value);
	}
	aik_input_clamp(chat->draft, sizeof(chat->draft), &chat->length, &chat->cursor, &chat->anchor);
	switch (value) {
	case '\r':
	case '\n':
		/* Enter reaches the composer as CR, or as LF where the terminal
		 * folds CR into NL (ICRNL). An LF that is not that fold is the
		 * send chord; see composer_enter(). */
		return composer_enter(w, value == '\n' && !enter_translated());
	case 1: /* Ctrl+A */
		chat->pending = 0;
		aik_input_edit_key(chat->draft, sizeof(chat->draft), &chat->length,
				   &chat->cursor, &chat->anchor, WORK_KEY_SELECT_ALL, 0);
		break;
	case 2: /* Ctrl+B */
		chat->pending = 0;
		aik_input_edit_key(chat->draft, sizeof(chat->draft), &chat->length,
				   &chat->cursor, &chat->anchor, WORK_KEY_LEFT, 0);
		break;
	case 4: /* Ctrl+D */
		chat->pending = 0;
		if (aik_input_edit_key(chat->draft, sizeof(chat->draft), &chat->length,
				       &chat->cursor, &chat->anchor, WORK_KEY_DELETE, 0))
			chat->full = 0;
		break;
	case 5: /* Ctrl+E */
		chat->pending = 0;
		aik_input_edit_key(chat->draft, sizeof(chat->draft), &chat->length,
				   &chat->cursor, &chat->anchor, WORK_KEY_END, 0);
		break;
	case 6: /* Ctrl+F */
		chat->pending = 0;
		aik_input_edit_key(chat->draft, sizeof(chat->draft), &chat->length,
				   &chat->cursor, &chat->anchor, WORK_KEY_RIGHT, 0);
		break;
	case 21: /* Ctrl+U */
		chat->length = chat->cursor = chat->anchor = 0;
		chat->draft[0] = 0;
		chat->pending = chat->full = 0;
		break;
	case 8:
	case 127:
		if (chat->pending) {
			chat->pending = 0;
		} else if (aik_input_backspace(chat->draft, sizeof(chat->draft), &chat->length,
					       &chat->cursor, &chat->anchor, 0)) {
			chat->full = 0;
		}
		break;
	default:
		if (value >= 0x20)
			append_input(chat, value);
		break;
	}
	return DSK_CONTROL_NONE;
}
