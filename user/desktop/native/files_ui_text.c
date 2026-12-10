/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "files_ui_text.h"
#include "surface.h"

#include <stdlib.h>
#include <string.h>

enum { TEXT_PAD = 10, TEXT_RADIUS = 7, TEXT_CARET = 2, TEXT_EDGE = 2 };

static size_t lowest(size_t a, size_t b)
{
	return a < b ? a : b;
}

static size_t highest(size_t a, size_t b)
{
	return a > b ? a : b;
}

static int absolute(int value)
{
	return value < 0 ? -value : value;
}

/* The next character of a UTF-8 string. A damaged sequence counts as one
 * replacement character per byte, so the caret can always move on. */
static size_t utf8_next(const char *text, size_t remaining, uint32_t *rune)
{
	const unsigned char *p = (const unsigned char *)text;
	uint32_t value;
	size_t count, i;

	if (!remaining)
		return 0;
	if (p[0] < 0x80) {
		*rune = p[0];
		return 1;
	}
	if (p[0] >= 0xc2 && p[0] <= 0xdf) {
		value = p[0] & 0x1f;
		count = 1;
	} else if (p[0] >= 0xe0 && p[0] <= 0xef) {
		value = p[0] & 0x0f;
		count = 2;
	} else if (p[0] >= 0xf0 && p[0] <= 0xf4) {
		value = p[0] & 0x07;
		count = 3;
	} else {
		*rune = 0xfffd;
		return 1;
	}
	if (remaining < count + 1) {
		*rune = 0xfffd;
		return 1;
	}
	for (i = 1; i <= count; ++i) {
		if ((p[i] & 0xc0) != 0x80) {
			*rune = 0xfffd;
			return 1;
		}
		value = (value << 6) | (p[i] & 0x3f);
	}
	*rune = value;
	return count + 1;
}

void files_text_init(struct files_text *box, char *buf, size_t cap)
{
	memset(box, 0, sizeof(*box));
	box->buf = buf;
	box->cap = cap;
	buf[0] = '\0';
}

void files_text_set(struct files_text *box, const char *text)
{
	size_t length = strlen(text);

	if (length >= box->cap)
		length = box->cap - 1;
	memcpy(box->buf, text, length);
	box->buf[length] = '\0';
	box->length = box->cursor = box->anchor = length;
	box->pending = box->have = 0;
	box->overflow = length != strlen(text);
}

void files_text_resync(struct files_text *box)
{
	size_t length = strlen(box->buf);

	if (length >= box->cap)
		length = box->cap - 1;
	box->length = length;
	box->buf[length] = '\0';
	if (box->cursor > length)
		box->cursor = length;
	if (box->anchor > length)
		box->anchor = length;
	box->overflow = 0;
}

int files_text_insert(struct files_text *box, const char *text)
{
	size_t n = strlen(text), a = lowest(box->cursor, box->anchor), b = highest(box->cursor, box->anchor);

	/* The selection is never more than the text, whatever the caret says. */
	if (a > box->length)
		a = box->length;
	if (b > box->length)
		b = box->length;
	/* The text with the insertion, its NUL included, has to fit. */
	if (box->length - (b - a) + n + 1 > box->cap) {
		box->overflow = 1;
		return -1;
	}
	memmove(box->buf + a + n, box->buf + b, box->length - b);
	memcpy(box->buf + a, text, n);
	box->length = box->length - (b - a) + n;
	box->buf[box->length] = '\0';
	box->cursor = box->anchor = a + n;
	box->overflow = 0;
	box->pending = box->have = 0;
	return 0;
}

void files_text_delete(struct files_text *box, int forward)
{
	size_t a = lowest(box->cursor, box->anchor), b = highest(box->cursor, box->anchor);

	if (a == b) {
		if (forward)
			b = files_text_after(box, box->cursor);
		else
			a = files_text_before(box, box->cursor);
	}
	if (a == b)
		return;
	memmove(box->buf + a, box->buf + b, box->length - b);
	box->length -= b - a;
	box->buf[box->length] = '\0';
	box->cursor = box->anchor = a;
	box->overflow = 0;
}

void files_text_select_all(struct files_text *box)
{
	box->anchor = 0;
	box->cursor = box->length;
}

size_t files_text_before(const struct files_text *box, size_t offset)
{
	if (!offset)
		return 0;
	if (offset > box->length)
		return box->length;
	while (--offset && ((unsigned char)box->buf[offset] & 0xc0) == 0x80)
		;
	return offset;
}

size_t files_text_after(const struct files_text *box, size_t offset)
{
	uint32_t rune;
	size_t n;

	if (offset >= box->length)
		return box->length;
	n = utf8_next(box->buf + offset, box->length - offset, &rune);
	return offset + (n ? n : 1);
}

/* A cursor key as a terminal sends it: ESC [ D, ESC O D, ESC [ 1;2D,
 * ESC [ 3~ and ESC [ 1;5H. Returns 1 and fills the key and its modifiers
 * (bit 0 Shift, bit 1 Alt, bit 2 Ctrl) when the sequence is one of them. */
int files_cursor_key(const unsigned char *seq, size_t len, int *code, int *modifiers)
{
	int number = 0, parameter = 0;
	size_t at = 2, last = len - 1;

	*modifiers = 0;
	if (len < 3 || seq[0] != 27 || seq[last] < 0x40 || seq[last] > 0x7e)
		return 0;
	if (seq[1] == 'O') {
		if (len != 3)
			return 0;
	} else if (seq[1] == '[') {
		while (at < last && seq[at] >= '0' && seq[at] <= '9') {
			number = number * 10 + seq[at] - '0';
			++at;
		}
		if (at < last && seq[at] == ';') {
			++at;
			while (at < last && seq[at] >= '0' && seq[at] <= '9') {
				parameter = parameter * 10 + seq[at] - '0';
				++at;
			}
		}
		if (at != last)
			return 0;
	} else {
		return 0;
	}
	if (seq[last] == '~') {
		if (number == 1 || number == 7)
			*code = FILES_KEY_HOME;
		else if (number == 4 || number == 8)
			*code = FILES_KEY_END;
		else if (number == 3)
			*code = FILES_KEY_DELETE;
		else
			return 0;
	} else {
		if (number > 1)
			return 0;
		switch (seq[last]) {
		case 'A': *code = FILES_KEY_UP; break;
		case 'B': *code = FILES_KEY_DOWN; break;
		case 'C': *code = FILES_KEY_RIGHT; break;
		case 'D': *code = FILES_KEY_LEFT; break;
		case 'H': *code = FILES_KEY_HOME; break;
		case 'F': *code = FILES_KEY_END; break;
		default: return 0;
		}
	}
	if (parameter > 1)
		*modifiers = parameter - 1;
	return 1;
}

int files_text_sequence(struct files_text *box, const unsigned char *seq, size_t len)
{
	int code, modifiers;

	if (!files_cursor_key(seq, len, &code, &modifiers))
		return 0;
	switch (code) {
	case FILES_KEY_LEFT: box->cursor = files_text_before(box, box->cursor); break;
	case FILES_KEY_RIGHT: box->cursor = files_text_after(box, box->cursor); break;
	case FILES_KEY_HOME: box->cursor = 0; break;
	case FILES_KEY_END: box->cursor = box->length; break;
	case FILES_KEY_DELETE: files_text_delete(box, 1); return 1;
	default: return 0;
	}
	if (!(modifiers & FILES_MOD_SHIFT))
		box->anchor = box->cursor;
	return 1;
}

int files_text_byte(struct files_text *box, unsigned char key)
{
	unsigned char one[2] = { key, 0 };

	switch (key) {
	case 1:
		files_text_select_all(box);
		return 1;
	case 21:
		box->length = box->cursor = box->anchor = 0;
		box->buf[0] = '\0';
		box->pending = box->have = box->overflow = 0;
		return 1;
	case 8:
	case 127:
		files_text_delete(box, 0);
		return 1;
	}
	if (key < 32)
		return 0;
	if (key < 128) {
		box->pending = box->have = 0;
		(void)files_text_insert(box, (const char *)one);
		return 1;
	}
	/* The console and the terminal hand a character of several bytes over
	 * one byte at a time: the character is held back until it is whole. */
	if (box->pending) {
		if (key < 0x80 || key >= 0xc0) {
			box->pending = box->have = 0;
			return 1;
		}
		box->part[box->have++] = key;
		if (--box->pending)
			return 1;
		box->part[box->have] = '\0';
		(void)files_text_insert(box, (const char *)box->part);
		box->have = 0;
		return 1;
	}
	if (key >= 0xc2 && key <= 0xdf)
		box->pending = 1;
	else if (key >= 0xe0 && key <= 0xef)
		box->pending = 2;
	else if (key >= 0xf0 && key <= 0xf4)
		box->pending = 3;
	else
		return 1;
	box->part[0] = key;
	box->have = 1;
	return 1;
}

int files_text_key(struct files_text *box, const unsigned char *input, size_t length)
{
	return length == 1 ? files_text_byte(box, input[0]) : files_text_sequence(box, input, length);
}

/* The advance of one character at the size the face is set to. */
static int advance(struct surface *s, uint32_t rune)
{
	if (FT_Load_Char(s->face, (FT_ULong)(rune < 0x20 || (rune >= 0x7f && rune < 0xa0) ? ' ' : rune),
			  FT_LOAD_DEFAULT))
		return 0;
	return (int)(s->face->glyph->advance.x >> 6);
}

int files_text_width(struct surface *s, int pixels, const char *text, size_t from, size_t to)
{
	uint32_t rune;
	size_t at = from, n, length = strlen(text);
	int width = 0;

	if (to > length)
		to = length;
	if (from >= to || pixels < 1 || FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)pixels))
		return 0;
	while (at < to && (n = utf8_next(text + at, to - at, &rune))) {
		width += advance(s, rune);
		at += n;
	}
	return width;
}

/* One glyph over the surface, blended as label() blends, kept inside a
 * horizontal clip. */
static void blend(struct surface *s, int pen, int baseline, int clip_a, int clip_b, uint32_t ink)
{
	const FT_Bitmap *bitmap = &s->face->glyph->bitmap;
	const unsigned char colour[] = { (unsigned char)(ink >> 16), (unsigned char)(ink >> 8),
					 (unsigned char)ink };
	int left = pen + s->face->glyph->bitmap_left, top = baseline - s->face->glyph->bitmap_top;

	if (bitmap->pixel_mode != FT_PIXEL_MODE_GRAY)
		return;
	for (unsigned row = 0; row < bitmap->rows; ++row) {
		int y = top + (int)row;
		const unsigned char *alpha = bitmap->pitch >= 0 ? bitmap->buffer + (size_t)row * bitmap->pitch :
			bitmap->buffer + (size_t)(bitmap->rows - 1 - row) * (size_t)-bitmap->pitch;

		if (y < 0 || y >= s->height)
			continue;
		for (unsigned column = 0; column < bitmap->width; ++column) {
			int x = left + (int)column;
			unsigned coverage = alpha[column];
			unsigned char *out;

			if (x < clip_a || x >= clip_b || !coverage)
				continue;
			out = s->rgb + 3 * ((size_t)y * s->width + x);
			for (size_t channel = 0; channel < 3; ++channel)
				out[channel] = (unsigned char)((colour[channel] * coverage +
					out[channel] * (255 - coverage) + 127) / 255);
		}
	}
}

static void blit(struct surface *s, int clip_a, int clip_b, int pen, int baseline, uint32_t ink,
		 const char *text, size_t from, size_t to)
{
	uint32_t rune;
	size_t at = from, n, length = strlen(text);

	if (to > length)
		to = length;
	while (at < to && (n = utf8_next(text + at, to - at, &rune))) {
		if (!FT_Load_Char(s->face, (FT_ULong)(rune < 0x20 || (rune >= 0x7f && rune < 0xa0) ? ' ' : rune),
				   FT_LOAD_RENDER))
			blend(s, pen, baseline, clip_a, clip_b, ink);
		pen += advance(s, rune);
		at += n;
	}
}

size_t files_text_offset_at(struct surface *s, const struct files_text *box, int pixels, int x, int origin)
{
	size_t at = 0, best = 0, n;
	uint32_t rune;
	int pen = 0, distance = x - origin, best_distance = absolute(distance);

	if (distance <= 0 || FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)pixels))
		return 0;
	while (at < box->length && (n = utf8_next(box->buf + at, box->length - at, &rune))) {
		int gap;

		pen += advance(s, rune);
		at += n;
		gap = absolute(distance - pen);
		if (gap < best_distance) {
			best = at;
			best_distance = gap;
		}
	}
	return best;
}

struct files_text_plan files_text_plan(const struct files_text *field, int composing, int caret_width,
				       int sel_from, int sel_to, int text_width, int composed, int room, int pad)
{
	struct files_text_plan plan;
	size_t a = lowest(field->cursor, field->anchor), b = highest(field->cursor, field->anchor);

	/* The selection is never more than the text, whatever the caret says. */
	if (a > field->length)
		a = field->length;
	if (b > field->length)
		b = field->length;
	/* A composition is drawn where committing it would put it: at the
	 * start of the selection it replaces, and that selection stays out of
	 * the line for as long as the composition lasts, so the two never
	 * draw over each other. */
	plan.hidden = composing && a < b;
	plan.head = plan.hidden ? a : field->cursor;
	plan.tail = plan.hidden ? b : field->cursor;
	plan.caret_x = (plan.hidden ? sel_from : caret_width) + composed;
	plan.total = (plan.hidden ? sel_from + text_width - sel_to : text_width) + composed;
	/* The text follows the caret: what is composed before it stays in view. */
	plan.scroll = plan.caret_x + pad - room;
	if (plan.scroll > plan.total - room)
		plan.scroll = plan.total - room;
	if (plan.scroll < 0)
		plan.scroll = 0;
	return plan;
}

void files_text_draw(struct surface *s, const struct files_text *field, int x, int y, int width, int height,
		     const struct files_text_style *style, int focused, const char *guide, const char *preedit)
{
	int left = x * s->width / DESKTOP_WIDTH, top = y * s->height / DESKTOP_HEIGHT;
	int right = (x + width) * s->width / DESKTOP_WIDTH, bottom = (y + height) * s->height / DESKTOP_HEIGHT;
	int pad = TEXT_PAD * s->width / DESKTOP_WIDTH, edge = TEXT_EDGE * s->width / DESKTOP_WIDTH;
	int radius = TEXT_RADIUS * s->width / DESKTOP_WIDTH, caret = TEXT_CARET * s->width / DESKTOP_WIDTH;
	int pixels = style->size * s->width / DESKTOP_WIDTH;
	int room, text, caret_width, composed = 0, start, baseline, mark, a, b, composing;
	struct files_text_plan plan;

	if (right - left < 4 * pad || bottom - top < pixels + 2 || pixels < 1)
		return;
	box(s, left, top, right - left, bottom - top, radius, style->border);
	box(s, left + edge, top + edge, right - left - 2 * edge, bottom - top - 2 * edge,
	    radius > edge ? radius - edge : 0, style->paper);
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)pixels))
		return;
	baseline = top + (bottom - top - pixels) / 2 + pixels * 7 / 8;
	if (!field->length) {
		if (guide)
			blit(s, left + pad, right - pad, left + pad, baseline, style->guide, guide, 0, strlen(guide));
		if (!focused)
			return;
	}
	room = right - left - 2 * pad;
	text = files_text_width(s, pixels, field->buf, 0, field->length);
	caret_width = files_text_width(s, pixels, field->buf, 0, field->cursor);
	a = files_text_width(s, pixels, field->buf, 0, lowest(field->cursor, field->anchor));
	b = files_text_width(s, pixels, field->buf, 0, highest(field->cursor, field->anchor));
	composing = focused && preedit && *preedit;
	if (composing)
		composed = files_text_width(s, pixels, preedit, 0, strlen(preedit));
	plan = files_text_plan(field, composing, caret_width, a, b, text, composed, room, pad);
	start = left + pad - plan.scroll;
	/* No bar where the hidden selection was: over the composition it
	 * would read as the composition being picked, and the bar comes back
	 * with the selection as soon as the composition is gone. */
	if (!plan.hidden && a != b) {
		int from = start + a, to = start + b;

		if (from < left + edge)
			from = left + edge;
		if (to > right - edge)
			to = right - edge;
		if (to > from)
			box(s, from, top + edge + 2, to - from, bottom - top - 2 * edge - 4, 3 * s->width / DESKTOP_WIDTH,
			    style->selection);
	}
	blit(s, left + pad, right - pad, start, baseline, style->ink, field->buf, 0, plan.head);
	if (composed)
		blit(s, left + pad, right - pad, start + plan.caret_x - composed, baseline, style->preedit, preedit,
		     0, strlen(preedit));
	blit(s, left + pad, right - pad, start + plan.caret_x, baseline, style->ink, field->buf, plan.tail,
	     field->length);
	if (!focused)
		return;
	mark = start + plan.caret_x;
	if (mark > right - pad - caret)
		mark = right - pad - caret;
	if (mark < left + pad)
		mark = left + pad;
	if (caret < 1)
		caret = 1;
	box(s, mark, top + edge + 3, caret, bottom - top - 2 * edge - 6, 0, style->ink);
}
