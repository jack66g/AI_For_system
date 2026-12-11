/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
/* english_words_probe.c - the words a preview cut with an ellipsis, named.
 *
 * Linked into a preview of the tests only (never into the one a package
 * ships): the link is given -Wl,--wrap for the three ways the desktop draws
 * words that may end in an ellipsis -- label(), surface_caption() and
 * surface_bar_item(), all of surface.c -- and for FT_Load_Char. The wrappers
 * draw exactly what the desktop always drew (they only call the real
 * function), so a frame is the same with the probe as without it, and they
 * write one line to the file named by AIK_LABEL_LOG for every word that was
 * cut, once for each place on each stop of the walk of the test (the number
 * the file named by AIK_LABEL_EPOCH holds; 0 without one):
 *
 *   kind  stop  x  y  width  size  lines  colour  needed  surface  text  tongue
 *
 * with x, y, width, size and needed in the pixels of the surface (needed: the
 * width the longest line of the word takes complete on one row, the room
 * label() asks of a row), surface as WIDTHxHEIGHT, colour as six hex digits,
 * the word with its backslashes, tabs and newlines escaped, and tongue en or
 * zh: the language the desktop spoke when the word was drawn. A word the
 * desktop has English for in its table (desktop_lang_tab.h) and drew in
 * Chinese while it speaks English is written the same way, with the kind
 * untranslated-label or untranslated-caption. With no AIK_LABEL_LOG the
 * probe writes nothing.
 *
 * How a cut is told from a word that has an ellipsis of its own ("Search
 * settings..." is a complete word): while a watched draw runs, the wrapper of
 * FT_Load_Char counts the ellipsis glyphs rendered. None: nothing was cut,
 * which is nearly every word, and nothing more is done. Some: label() is run
 * again, on memory of its own, with the width and the number of lines it was
 * given and then with many more lines to run on to, and the rows of the two
 * are compared: the same with nothing below is the complete word, anything
 * else is one that ended in the ellipsis. For a caption (surface_caption
 * keeps its own rows) the count is the verdict, and a caption whose own text
 * holds an ellipsis is said to be cut.
 */
#include "surface.h"
#include "desktop_lang.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

void __real_label(struct surface *s, int x, int y, int width, int size, int lines, uint32_t color,
		  const char *value);
void __real_surface_caption(struct surface *s, int x, int y, int width, int size, int lines,
			    uint32_t ink, uint32_t background, const char *text);
void __real_surface_bar_item(struct surface *s, int x, int width, const char *text, int state);
FT_Error __real_FT_Load_Char(FT_Face face, FT_ULong charcode, FT_Int32 load_flags);

static int watching;		/* a watched draw is running */
static unsigned ellipses;	/* the ellipsis glyphs rendered inside it */
static int log = -2;		/* AIK_LABEL_LOG: -2 not opened yet, -1 wanted by none */

static unsigned char *rows[2];	/* memory of the probe: the rows of the two runs */
static size_t room[2];

static void *memory(int which, size_t bytes)
{
	if (room[which] < bytes) {
		free(rows[which]);
		rows[which] = malloc(bytes);
		room[which] = rows[which] ? bytes : 0;
	}
	return rows[which];
}

/* Whether label() ends this word in an ellipsis at this width: the rows it
 * draws are compared with what it draws when it may run on for many more
 * lines at the same width. */
static int label_cuts(struct surface *s, int width, int size, int lines, uint32_t color, const char *text)
{
	int used = lines > 0 ? lines : 1, more = used + 32, size_pixels = size > 0 ? size : 1;
	size_t stride = 3 * (size_t)(width > 0 ? width : 1);
	size_t heights[2] = { (size_t)used * (size_t)(size_pixels + 7) + 8,
			      (size_t)more * (size_t)(size_pixels + 7) + 8 };
	unsigned char *first = memory(0, stride * heights[0]);
	unsigned char *second = memory(1, stride * heights[1]);
	struct surface one = *s, many = *s;
	int cut;

	if (!first || !second)
		return 0;
	memset(first, 0, stride * heights[0]);
	memset(second, 0, stride * heights[1]);
	one.rgb = first;
	one.width = many.width = (int)(stride / 3);
	one.height = (int)heights[0];
	many.rgb = second;
	many.height = (int)heights[1];
	__real_label(&one, 0, 0, width, size, used, color, text);
	__real_label(&many, 0, 0, width, size, more, color, text);
	cut = memcmp(first, second, stride * heights[0]) != 0;
	for (size_t at = stride * heights[0]; !cut && at < stride * heights[1]; ++at)
		cut = second[at] != 0;
	return cut;
}

/* The width the longest line of the word takes to be shown complete on one
 * row, in the pixels of the surface: what label() asks of a row, figured the
 * way surface_text_width() figures it -- the advances of the glyphs of the
 * line, and behind them the room label() keeps for an ellipsis while
 * characters remain (none behind the last glyph of the text). */
static int needed(struct surface *s, int size, const char *text)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = strlen(text);
	int pen = 0, before = 0, line = 0, widest = 0, glyphs = 0;

	if (size < 1 || FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return 0;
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
		if (rune == L'\n') {
			line = glyphs ? (pen > before + size ? pen : before + size) : 0;
			widest = line > widest ? line : widest;
			pen = glyphs = 0;
			continue;
		}
		if (rune < 0x20 || (rune >= 0x7f && rune <= 0x9f) || (rune >= 0x2028 && rune <= 0x202e) ||
		    (rune >= 0x2066 && rune <= 0x2069))
			rune = L' ';
		if (!FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_RENDER)) {
			before = pen;
			pen += (int)(s->face->glyph->advance.x >> 6);
			++glyphs;
		}
	}
	line = glyphs ? (pen > before + size ? pen : before + size) : 0;
	return line > widest ? line : widest;
}

/* The number the file named by AIK_LABEL_EPOCH holds (0 with no such file):
 * the walk of the test counts its stops in it, so that every line says on
 * which stop of the walk its word was drawn. */
static int turn(void)
{
	static char path[4096];
	static int asked;
	char buffer[16];
	int fd, at;

	if (!asked) {
		const char *given = getenv("AIK_LABEL_EPOCH");

		asked = 1;
		if (given && *given && strlen(given) < sizeof(path))
			snprintf(path, sizeof(path), "%s", given);
	}
	if (!path[0] || (fd = open(path, O_RDONLY)) < 0)
		return 0;
	at = (int)read(fd, buffer, sizeof(buffer) - 1);
	close(fd);
	if (at <= 0)
		return 0;
	buffer[at] = 0;
	return atoi(buffer);
}

/* One line in the log, once for each place on each stop of the walk: 64
 * places to a bucket, and a place already in its bucket is not written
 * again. */
static void note(const char *kind, struct surface *s, int x, int y, int width, int size, int lines,
		 uint32_t color, const char *text)
{
	static struct { unsigned long hash; } seen[4096];
	static char line[4096];
	unsigned long hash = 5381;
	size_t used;
	int stop = turn(), fd;

	for (const char *at = kind; *at; ++at)
		hash = hash * 33 + (unsigned char)*at;
	for (const char *at = text; *at; ++at)
		hash = hash * 33 + (unsigned char)*at;
	hash = hash * 33 + (unsigned long)(x * 131 + y * 17 + width * 3 + size + lines * 7 + (int)color + stop * 977);
	if (seen[hash % 4096].hash == hash + 1)
		return;
	seen[hash % 4096].hash = hash + 1;
	if (log == -2) {
		const char *path = getenv("AIK_LABEL_LOG");

		log = path && *path ? open(path, O_WRONLY | O_APPEND | O_CREAT, 0644) : -1;
	}
	if ((fd = log) < 0)
		return;
	used = (size_t)snprintf(line, sizeof(line), "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%06x\t%d\t%dx%d\t", kind, stop, x, y,
				width, size, lines, color, needed(s, size, text), s->width, s->height);
	for (const char *at = text; *at && used < sizeof(line) - 8; ++at) {
		if (*at == '\\' || *at == '\t' || *at == '\n' || *at == '\r') {
			line[used++] = '\\';
			line[used++] = *at == '\\' ? '\\' : *at == '\t' ? 't' : *at == '\n' ? 'n' : 'r';
		} else {
			line[used++] = *at;
		}
	}
	/* The tongue the desktop spoke when the word was drawn: a desktop switched
	 * while it runs drew in the other one before the switch, on the stop 0 of
	 * the walk as well as after it. */
	line[used++] = '\t';
	line[used++] = desktop_lang_is_en() ? 'e' : 'z';
	line[used++] = desktop_lang_is_en() ? 'n' : 'h';
	line[used++] = '\n';
	(void)!write(fd, line, used);
}

/* The glyph of the ellipsis itself, as the face of the desktop renders it, at
 * every pixel size from 6 to 64: written once, on the first word drawn, to the
 * file named by AIK_LABEL_GLYPHS, one row to a size,
 *
 *   size  width  rows  left  top  advance  ink
 *
 * with left and top those of the glyph slot and ink two hex digits of coverage
 * to a pixel of its bitmap, row by row from the top. The test looks for this
 * ink in the frames it keeps, so that a word the probe says is cut is shown to
 * be cut where the eye sees it. The pixel size of the face is the desktop's to
 * set again before it draws: every way it draws words begins with that. */
static void glyphs(struct surface *s)
{
	static int asked;
	char line[8192];
	const char *path;
	int fd, size;

	if (asked)
		return;
	asked = 1;
	path = getenv("AIK_LABEL_GLYPHS");
	if (!path || !*path || strlen(path) >= sizeof(line))
		return;
	fd = open(path, O_WRONLY | O_APPEND | O_CREAT, 0644);
	if (fd < 0)
		return;
	for (size = 6; size <= 64; ++size) {
		FT_GlyphSlot slot;
		size_t used;
		unsigned row, col;

		if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size) || FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
			continue;
		slot = s->face->glyph;
		if (slot->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || !slot->bitmap.width || !slot->bitmap.rows)
			continue;
		used = (size_t)snprintf(line, sizeof(line), "%d\t%d\t%d\t%d\t%d\t%d\t", size, slot->bitmap.width,
					slot->bitmap.rows, slot->bitmap_left, slot->bitmap_top, (int)(slot->advance.x >> 6));
		if (used + 2 * (size_t)slot->bitmap.width * slot->bitmap.rows + 2 > sizeof(line))
			continue;
		for (row = 0; row < slot->bitmap.rows; ++row) {
			const unsigned char *alpha = slot->bitmap.pitch >= 0 ?
				slot->bitmap.buffer + (size_t)row * slot->bitmap.pitch :
				slot->bitmap.buffer + (size_t)(slot->bitmap.rows - 1 - row) * (size_t)-slot->bitmap.pitch;

			for (col = 0; col < slot->bitmap.width; ++col)
				used += (size_t)snprintf(line + used, sizeof(line) - used, "%02x", alpha[col]);
		}
		used += (size_t)snprintf(line + used, sizeof(line) - used, "\n");
		(void)!write(fd, line, used);
	}
	close(fd);
}

static void watch(void)
{
	watching = 1;
	ellipses = 0;
}

/* A word the desktop has English for in its table (a key of
 * desktop_lang_tab.h), drawn in Chinese while the desktop speaks English: a
 * place that asked for its words before the switch was turned, or keeps what
 * it was given when the desktop started. Words with no byte above 7 bits
 * are not looked at. */
static void untranslated(const char *way, struct surface *s, int x, int y, int width, int size, int lines,
			 uint32_t color, const char *value)
{
	const unsigned char *at = (const unsigned char *)value;

	if (!desktop_lang_is_en())
		return;
	while (*at && *at < 0x80)
		++at;
	if (*at && desktop_lang_get(value) != value)
		note(way, s, x, y, width, size, lines, color, value);
}

static unsigned done(void)
{
	watching = 0;
	return ellipses;
}

FT_Error __wrap_FT_Load_Char(FT_Face face, FT_ULong charcode, FT_Int32 load_flags)
{
	if (watching && charcode == 0x2026 && (load_flags & FT_LOAD_RENDER))
		++ellipses;
	return __real_FT_Load_Char(face, charcode, load_flags);
}

void __wrap_label(struct surface *s, int x, int y, int width, int size, int lines, uint32_t color,
		  const char *value)
{
	unsigned cut;

	glyphs(s);
	untranslated("untranslated-label", s, x, y, width, size, lines, color, value);
	watch();
	__real_label(s, x, y, width, size, lines, color, value);
	cut = done();
	if (cut && label_cuts(s, width, size, lines, color, value))
		note("label", s, x, y, width, size, lines, color, value);
}

void __wrap_surface_caption(struct surface *s, int x, int y, int width, int size, int lines,
			    uint32_t ink, uint32_t background, const char *text)
{
	unsigned cut;

	glyphs(s);
	untranslated("untranslated-caption", s, x, y, width, size, lines, ink, text);
	watch();
	__real_surface_caption(s, x, y, width, size, lines, ink, background, text);
	cut = done();
	if (cut)
		note("caption", s, x, y, width, size, lines, ink, text);
}

void __wrap_surface_bar_item(struct surface *s, int x, int width, const char *text, int state)
{
	unsigned cut;
	int size = (17 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH, room = (width - 22) * s->width / DESKTOP_WIDTH;
	uint32_t ink = state > 0 ? 0x202e2b : state < 0 ? 0x82908f : 0xe6eeeb;

	/* The label surface_bar_item draws, at the place and the size it gives it. */
	if (size > 0)
		untranslated("untranslated-label", s, (x + 11) * s->width / DESKTOP_WIDTH,
			     13 * s->height / DESKTOP_HEIGHT, room, size, 1, ink, text);
	watch();
	__real_surface_bar_item(s, x, width, text, state);
	cut = done();
	if (cut && size > 0 && label_cuts(s, room, size, 1, ink, text))
		note("label", s, (x + 11) * s->width / DESKTOP_WIDTH, 13 * s->height / DESKTOP_HEIGHT, room, size, 1, ink,
		     text);
}
