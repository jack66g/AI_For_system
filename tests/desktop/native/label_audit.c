/* SPDX-License-Identifier: GPL-2.0 */
/*
 * label_audit.c - what the desktop cut short, written to a file.
 *
 * Linked into the audit build of the desktop alone (user/desktop/native/
 * Makefile, target audit). The linker's --wrap hands this file the calls
 * that go to label(), surface_caption() and surface_bar_item() of surface.c
 * and every glyph FreeType is asked to render. A row that ends in the
 * ellipsis label() and surface_caption() draw for a text that did not fit is
 * written down with the box it had, the pixel size, the lines it was given,
 * the width its whole text takes on one row in the same glyphs, and the text
 * itself, as one line:
 *
 *   cut<TAB>WIDTHxHEIGHT<TAB>en|zh<TAB>label|caption|bar<TAB>x<TAB>y<TAB>box
 *       <TAB>size<TAB>lines<TAB>need<TAB>text
 *
 * A row drawn in English with the very words of the table -- a word that was
 * translated somewhere and kept, or a stored name that missed the display
 * lookup -- is written down the same way, as "raw", with a box of 0:
 *
 *   raw<TAB>WIDTHxHEIGHT<TAB>en<TAB>label|caption|bar<TAB>x<TAB>y<TAB>0
 *       <TAB>size<TAB>lines<TAB>0<TAB>text
 *
 * The numbers are pixels of the surface; the text has its tab, newline,
 * carriage return and backslash escaped. The file is the one AIK_LABEL_TRACE
 * names, opened for each row alone: a script may empty it between two frames
 * and read what the frame in between cut. Nothing is written without it.
 *
 * AIK_FRAME_SIZE=WIDTHxHEIGHT opens the surface of the preview at that size
 * instead of the frame's own 1440x900: what a screen of that size shows,
 * through the code the framebuffer seat runs (shell.c opens the surface with
 * the size of the seat's mode there).
 *
 * With AIK_LABEL_ALL set in the environment every row is written down as it
 * was asked for, cut or not ("all", with a need of 0): for a walk that holds
 * the rows of one build against those of another, tier by tier.
 *
 * A cut is recognised by the end of its row: the ellipsis of a cut is the
 * last glyph the row asks for before it returns. A text that holds an
 * ellipsis of its own goes on after it, or returns whole without one, and is
 * no cut. The one caller of label() outside this audit is the dock's clock
 * (surface_dock_clock_at), which draws no words.
 */
#define _POSIX_C_SOURCE 200809L
#include <ft2build.h>
#include FT_FREETYPE_H

#include "desktop_lang.h"
#include "surface.h"

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

struct row {
	const char *text;
	int x, y, width, size, lines;
	char kind;		/* L label(), C surface_caption(), B a bar item */
};

enum { ROWS = 4 };

/* The rows being drawn, the innermost last. */
static struct row rows[ROWS];
static int depth;
static int ellipsis;		/* an ellipsis was the last glyph asked for */

int __real_label(struct surface *s, int x, int y, int width, int size, int lines,
		 uint32_t color, const char *text);
void __real_surface_caption(struct surface *s, int x, int y, int width, int size, int lines,
			    uint32_t ink, uint32_t background, const char *text);
void __real_surface_bar_item(struct surface *s, int x, int width, const char *text, int state);
int __real_surface_open(struct surface *s, int width, int height, const char *font, long face_index);
FT_Error __real_FT_Load_Char(FT_Face face, FT_ULong char_code, FT_Int32 load_flags);

static void enter(char kind, const char *text, int x, int y, int width, int size, int lines)
{
	if (depth < ROWS)
		rows[depth] = (struct row){ text, x, y, width, size, lines, kind };
	++depth;
}

/* The width label() needs to show `text` whole on one row at the pixel size
 * the face has now: the advances of its glyphs, each with the room label()
 * keeps behind it for the ellipsis while bytes remain. */
static int one_row(FT_Face face, const char *text, int size)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = strlen(text);
	int pen = 0, need = 0;

	while (remaining) {
		wchar_t rune = L'?';
		size_t count = mbrtowc(&rune, cursor, remaining, &state);

		if (!count || count == (size_t)-1 || count == (size_t)-2) {
			count = 1;
			rune = L'?';
			state = (mbstate_t){0};
		}
		cursor += count;
		remaining -= count;
		if (rune < 0x20 || (rune >= 0x7f && rune <= 0x9f) ||
		    (rune >= 0x2028 && rune <= 0x202e) || (rune >= 0x2066 && rune <= 0x2069))
			rune = L' ';
		if (__real_FT_Load_Char(face, (FT_ULong)rune, FT_LOAD_DEFAULT))
			continue;
		pen += (int)(face->glyph->advance.x >> 6);
		if (pen + (remaining ? size : 0) > need)
			need = pen + (remaining ? size : 0);
	}
	return need;
}

static void write_all(int fd, const char *text, size_t bytes)
{
	while (bytes) {
		ssize_t written = write(fd, text, bytes);

		if (written <= 0)
			return;
		text += written;
		bytes -= (size_t)written;
	}
}

static void write_text(int fd, const char *text)
{
	while (*text) {
		const char *escape = *text == '\\' ? "\\\\" : *text == '\t' ? "\\t" :
			*text == '\n' ? "\\n" : *text == '\r' ? "\\r" : NULL;

		if (escape) {
			write_all(fd, escape, 2);
			++text;
			continue;
		}
		size_t run = strcspn(text, "\\\t\n\r");

		write_all(fd, text, run);
		text += run;
	}
}

static void note(struct surface *s, const struct row *row, const char *what, int need)
{
	const char *path = getenv("AIK_LABEL_TRACE");
	char line[160];
	int fd, n;

	if (!path || !path[0])
		return;
	fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (fd < 0)
		return;
	n = snprintf(line, sizeof(line), "%s\t%dx%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t", what,
		     s->width, s->height, desktop_lang_is_en() ? "en" : "zh",
		     row->kind == 'B' ? "bar" : row->kind == 'C' ? "caption" : "label",
		     row->x, row->y, !strcmp(what, "raw") ? 0 : row->width, row->size, row->lines, need);
	if (n > 0 && (size_t)n < sizeof(line)) {
		write_all(fd, line, (size_t)n);
		write_text(fd, row->text);
		write_all(fd, "\n", 1);
	}
	close(fd);
}

/* Whether every row is to be written down (AIK_LABEL_ALL). */
static int all(void)
{
	static int asked = -1;

	if (asked < 0)
		asked = getenv("AIK_LABEL_ALL") != NULL;
	return asked;
}

static void leave(struct surface *s)
{
	int cut = ellipsis;

	ellipsis = 0;
	if (depth <= 0)
		return;
	--depth;
	if (depth >= ROWS)
		return;
	if (all())
		note(s, &rows[depth], "all", 0);
	/* The words of the table, drawn as they are while the desktop speaks
	 * English: on a hit the lookup answers with another pointer. */
	if (desktop_lang_is_en() && rows[depth].text[0] &&
	    desktop_lang_get(rows[depth].text) != rows[depth].text)
		note(s, &rows[depth], "raw", 0);
	if (cut)
		note(s, &rows[depth], "cut", one_row(s->face, rows[depth].text, rows[depth].size));
}

void __wrap_label(struct surface *s, int x, int y, int width, int size, int lines,
		  uint32_t color, const char *text)
{
	enter('L', text, x, y, width, size, lines);
	__real_label(s, x, y, width, size, lines, color, text);
	leave(s);
}

void __wrap_surface_caption(struct surface *s, int x, int y, int width, int size, int lines,
			    uint32_t ink, uint32_t background, const char *text)
{
	enter('C', text, x, y, width, size, lines);
	__real_surface_caption(s, x, y, width, size, lines, ink, background, text);
	leave(s);
}

/* The row of a bar item is drawn by label() inside surface.c, where the wrap
 * cannot see it: it is the row surface_bar_item gives it. */
void __wrap_surface_bar_item(struct surface *s, int x, int width, const char *text, int state)
{
	int pixels = (17 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	enter('B', text, (x + 11) * s->width / DESKTOP_WIDTH, 13 * s->height / DESKTOP_HEIGHT,
	      (width - 22) * s->width / DESKTOP_WIDTH, pixels > 0 ? pixels : 1, 1);
	__real_surface_bar_item(s, x, width, text, state);
	leave(s);
}

FT_Error __wrap_FT_Load_Char(FT_Face face, FT_ULong char_code, FT_Int32 load_flags)
{
	if (load_flags & FT_LOAD_RENDER)
		ellipsis = char_code == 0x2026;
	return __real_FT_Load_Char(face, char_code, load_flags);
}

int __wrap_surface_open(struct surface *s, int width, int height, const char *font, long face_index)
{
	const char *size = getenv("AIK_FRAME_SIZE");
	int w, h;

	if (size && sscanf(size, "%dx%d", &w, &h) == 2 && w >= 640 && h >= 480 && w <= 7680 && h <= 4320) {
		width = w;
		height = h;
	}
	return __real_surface_open(s, width, height, font, face_index);
}
