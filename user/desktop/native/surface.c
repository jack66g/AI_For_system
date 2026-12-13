/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "surface.h"
#include "desktop_lang.h"

#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

int surface_open(struct surface *s, int width, int height,
		 const char *font, long face_index)
{
	*s = (struct surface){ .width = width, .height = height };
	s->rgb = malloc((size_t)width * height * 3);
	if (!s->rgb || FT_Init_FreeType(&s->fonts) ||
	    FT_New_Face(s->fonts, font, face_index, &s->face) ||
	    FT_Select_Charmap(s->face, FT_ENCODING_UNICODE)) {
		surface_close(s);
		return -1;
	}
	return 0;
}

void surface_close(struct surface *s)
{
	if (s->face)
		FT_Done_Face(s->face);
	if (s->fonts)
		FT_Done_FreeType(s->fonts);
	free(s->rgb);
	*s = (struct surface){0};
}

void box(struct surface *s, int x, int y, int width, int height,
	 int radius, uint32_t rgb)
{
	int left = x < 0 ? 0 : x;
	int top = y < 0 ? 0 : y;
	int right = x + width < s->width ? x + width : s->width;
	int bottom = y + height < s->height ? y + height : s->height;

	for (int py = top; py < bottom; ++py) {
		int dy = py < y + radius ? y + radius - py :
			 py >= y + height - radius ? py - (y + height - radius - 1) : 0;

		for (int px = left; px < right; ++px) {
			int dx = px < x + radius ? x + radius - px :
				 px >= x + width - radius ? px - (x + width - radius - 1) : 0;
			unsigned char *out = s->rgb + 3 * ((size_t)py * s->width + px);

			if (dx * dx + dy * dy > radius * radius)
				continue;
			out[0] = (unsigned char)(rgb >> 16);
			out[1] = (unsigned char)(rgb >> 8);
			out[2] = (unsigned char)rgb;
		}
	}
}

static void blend_glyph(struct surface *s, int x, int baseline, uint32_t rgb)
{
	FT_GlyphSlot slot = s->face->glyph;
	const FT_Bitmap *bm = &slot->bitmap;
	int left = x + slot->bitmap_left;
	int top = baseline - slot->bitmap_top;
	const unsigned char fg[] = { (unsigned char)(rgb >> 16),
				    (unsigned char)(rgb >> 8), (unsigned char)rgb };

	if (bm->pixel_mode != FT_PIXEL_MODE_GRAY)
		return;
	for (unsigned row = 0; row < bm->rows; ++row) {
		int py = top + (int)row;
		const unsigned char *alpha = bm->pitch >= 0 ?
			bm->buffer + (size_t)row * bm->pitch :
			bm->buffer + (size_t)(bm->rows - 1 - row) * (size_t)-bm->pitch;

		if (py < 0 || py >= s->height)
			continue;
		for (unsigned col = 0; col < bm->width; ++col) {
			int px = left + (int)col;
			unsigned int coverage = alpha[col];
			unsigned char *out;

			if (px < 0 || px >= s->width || !coverage)
				continue;
			out = s->rgb + 3 * ((size_t)py * s->width + px);
			for (size_t channel = 0; channel < 3; ++channel)
				out[channel] = (unsigned char)((fg[channel] * coverage +
					out[channel] * (255 - coverage) + 127) / 255);
		}
	}
}

static wchar_t read_rune(const char **cursor, size_t *remaining, mbstate_t *state)
{
	wchar_t rune;
	size_t count = mbrtowc(&rune, *cursor, *remaining, state);

	if (!count || count == (size_t)-1 || count == (size_t)-2) {
		count = 1;
		rune = L'?';
		*state = (mbstate_t){0};
	}
	*cursor += count;
	*remaining -= count;
	return rune;
}

static wchar_t visible_rune(wchar_t rune)
{
	if (rune < 0x20 || (rune >= 0x7f && rune <= 0x9f) ||
	    (rune >= 0x2028 && rune <= 0x202e) || (rune >= 0x2066 && rune <= 0x2069))
		return L' ';
	return rune;
}

/* The glyphs of length bytes at *pen on one row, as far as before right;
 * on the last row, when more of the text is left that this row cannot
 * hold (more), the room of an ellipsis (a glyph of the size) stays free
 * behind them. The bytes drawn. */
static size_t draw_run(struct surface *s, int *pen, int baseline, int right, int size,
		       int last, int more, uint32_t color, const char *text, size_t length)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = length;

	while (remaining) {
		const char *at = cursor;
		wchar_t rune = visible_rune(read_rune(&cursor, &remaining, &state));
		int advance;

		if (FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_RENDER))
			continue;
		advance = (int)(s->face->glyph->advance.x >> 6);
		if (*pen + advance + (last && more ? size : 0) > right)
			return (size_t)(at - text);
		blend_glyph(s, *pen, baseline, color);
		*pen += advance;
	}
	return length;
}

/* The pixels length bytes take on one row. */
static int run_advance(FT_Face face, const char *text, size_t length)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = length;
	int used = 0;

	while (remaining) {
		wchar_t rune = visible_rune(read_rune(&cursor, &remaining, &state));

		if (FT_Load_Char(face, (FT_ULong)rune, FT_LOAD_DEFAULT))
			continue;
		used += (int)(face->glyph->advance.x >> 6);
	}
	return used;
}

/* label() where the English tier has more than one row to fill: the rows
 * break after a space and never inside a word; the space a row breaks at
 * is neither carried to the start of the next row nor lost between two
 * words of one row. A run wider than a whole row -- a path, an address, a
 * line of Chinese -- is cut where the row ends, as label() cuts every row
 * when it does not break at spaces; the last row ends in the ellipsis
 * when words are left after it. */
static void label_words(struct surface *s, int x, int y, int width, int size,
			 int lines, uint32_t color, const char *value)
{
	const char *cursor = value;
	size_t remaining = strlen(value);
	int pen = x, line = 1, baseline = y + size, space = 0, fresh = 1;

	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return;
	if (!FT_Load_Char(s->face, L' ', FT_LOAD_RENDER))
		space = (int)(s->face->glyph->advance.x >> 6);
	while (remaining) {
		size_t length = 0, drawn;
		int gap = 0, right = x + width, more;

		/* What comes in front of the word: a space is a gap behind the word
		 * before it on the row and nothing at the start of a row; a line
		 * feed ends the row while rows are left (on the last it is a space,
		 * as label() shows it). */
		while (remaining && (*cursor == ' ' || *cursor == '\n')) {
			if (*cursor == '\n' && line < lines) {
				++line;
				pen = x;
				baseline += size + 7;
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
		/* What the word takes on the row: its gap, and on the last row,
		 * while words are left after it, the room of the ellipsis. */
		{
			int used = run_advance(s->face, cursor, length);
			int takes = (gap ? space : 0) + used;
			int room = takes + (line == lines && length < remaining ? size : 0);

			/* What this row cannot hold goes on past it, to the next row or
			 * to the ellipsis: on the last row it keeps the room of one. */
			more = length < remaining || pen + takes > right;

			/* A word that has a row of its own goes to the next row when it
			 * does not fit here; with none left it is drawn as far as the room
			 * goes, as a run wider than a row is. */
			if (used <= width && pen + room > right && !(line == lines && pen + takes <= right)) {
				if (line == lines) {
					if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
						blend_glyph(s, pen, baseline, color);
					return;
				}
				++line;
				pen = x;
				baseline += size + 7;
				fresh = 1;
				gap = 0;
			}
		}
		pen += gap;
		/* A run wider than a row fills this row first, and each row after
		 * that, until its end has a row to itself. */
		while (!(drawn = draw_run(s, &pen, baseline, right, size, line == lines,
					      more, color, cursor, length))) {
			if (line == lines || pen <= x) {
				if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
					blend_glyph(s, pen, baseline, color);
				return;
			}
			++line;
			pen = x;
			baseline += size + 7;
		}
		cursor += drawn;
		remaining -= drawn;
		fresh = 0;
	}
}

void label(struct surface *s, int x, int y, int width, int size,
	   int lines, uint32_t color, const char *value)
{
	/* English words break at spaces when there is a row to go on to. */
	if (lines > 1 && desktop_lang_is_en()) {
		label_words(s, x, y, width, size, lines, color, value);
		return;
	}
	mbstate_t state = {0};
	const char *cursor = value;
	size_t remaining = strlen(value);
	int pen = x, line = 1, baseline = y + size;

	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return;
	while (remaining) {
		wchar_t rune = read_rune(&cursor, &remaining, &state);
		int advance;

		if (rune == L'\n' && line < lines) {
			++line;
			pen = x;
			baseline += size + 7;
			continue;
		}
		rune = visible_rune(rune);
		if (FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_RENDER))
			continue;
		advance = (int)(s->face->glyph->advance.x >> 6);
		int reserve = line == lines && remaining ? size : 0;

		if (pen + advance + reserve > x + width) {
			if (line == lines) {
				if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
					blend_glyph(s, pen, baseline, color);
				return;
			}
			++line;
			pen = x;
			baseline += size + 7;
			if (advance + (line == lines && remaining ? size : 0) > width) {
				if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
					blend_glyph(s, pen, baseline, color);
				return;
			}
		}
		blend_glyph(s, pen, baseline, color);
		pen += advance;
	}
}

/* The width in pixels that label() needs to show this text complete on one row
 * here: the advances of its glyphs at the pixel size label() would draw them
 * with on this surface, each with the room of a glyph label keeps behind it for
 * the ellipsis it would draw there — a glyph that consumed the last bytes has
 * nothing behind it to cut, so that one asks for its advance alone, and a row
 * of one glyph is exactly that wide. A panel that must fit its text measures
 * the text with the face that draws it. */
int surface_text_width(struct surface *s, int size, const char *value)
{
	mbstate_t state = {0};
	const char *cursor = value;
	size_t remaining = strlen(value);
	int pen = 0, needed = 0;

	size = (size * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;
	if (size < 1)
		size = 1;
	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return 0;
	while (remaining) {
		wchar_t rune = read_rune(&cursor, &remaining, &state);
		int room;

		rune = visible_rune(rune);
		if (FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_RENDER))
			continue;
		pen += (int)(s->face->glyph->advance.x >> 6);
		room = remaining ? size : 0;
		if (pen + room > needed)
			needed = pen + room;
	}
	return needed;
}

int surface_text_room(struct surface *s, int size, int room, const char *text)
{
	long long need = (long long)surface_text_width(s, size, text) * DESKTOP_WIDTH;

	need = (need + s->width - 1) / s->width;
	return need > room ? (int)need : room;
}

/* The panel of a tip above the icon at x, y: as wide as its text needs — the
 * text measured in the pixels of the surface that draws it (surface_text_width),
 * so every screen ratio gets the room its own glyphs take — never below the
 * width the short tips have always had, capped when a name is too long for any
 * panel (the label then cuts it with …, and only then), above the icon, and
 * inside the screen: a margin from the right edge, where the tray runs, and
 * past neither of the other three. `line` is the row of words the frame keeps
 * on show under the dock: a panel that would lie over its ink rises whole
 * above it, a panel its words never reach keeps the place it has always drawn
 * at. */
struct tip_panel surface_dock_tip_panel(int x, int y, int text, int surface_width,
					const struct tip_block *line)
{
	struct tip_panel tip;
	long long room;

	if (surface_width < 1)
		surface_width = 1;
	/* A measured row times the logical screen does not stay inside an int
	 * for a measurement in the thousands of pixels: wide enough here, and
	 * capped before it comes back down. */
	room = ((long long)text * DESKTOP_WIDTH + surface_width - 1) / surface_width;
	if (room > DOCK_TIP_MAX - DOCK_TIP_PAD)
		room = DOCK_TIP_MAX - DOCK_TIP_PAD;
	if (room < 0)
		room = 0;
	tip.width = (int)room + DOCK_TIP_PAD;
	if (tip.width < DOCK_TIP_MIN)
		tip.width = DOCK_TIP_MIN;
	tip.left = x;
	if (tip.left + tip.width > DESKTOP_WIDTH - DOCK_TIP_EDGE)
		tip.left = DESKTOP_WIDTH - DOCK_TIP_EDGE - tip.width;
	if (tip.left < 0)
		tip.left = 0;
	tip.top = y - DOCK_TIP_ABOVE;
	/* The words of the line and the words of the tip are each read on their
	 * own row: where the panel would lie over the ink of the line, the
	 * panel rises whole above it, with a breath of air under it. */
	if (line && line->left < tip.left + tip.width && tip.left < line->right &&
	    line->top < tip.top + DOCK_TIP_HEIGHT && tip.top < line->bottom)
		tip.top = line->top - DOCK_TIP_CLEAR - DOCK_TIP_HEIGHT;
	if (tip.top < 0)
		tip.top = 0;
	return tip;
}

void surface_caption(struct surface *s, int x, int y, int width, int size, int lines,
		     uint32_t ink, uint32_t background, const char *text)
{
	enum { CAPTION_LIMIT = 192, PADDING = 4 };
	struct {
		wchar_t rune;
		int advance;
	} glyphs[CAPTION_LIMIT];
	mbstate_t state = {0};
	size_t remaining = strlen(text), count = 0, start = 0;
	const int limit = width - 2 * PADDING;
	int ellipse = size;

	if (limit < 1 || FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return;
	if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_DEFAULT))
		ellipse = (int)(s->face->glyph->advance.x >> 6);
	while (remaining && count < CAPTION_LIMIT) {
		wchar_t rune = visible_rune(read_rune(&text, &remaining, &state));

		if (!FT_Load_Char(s->face, (FT_ULong)rune, FT_LOAD_DEFAULT)) {
			glyphs[count].rune = rune;
			glyphs[count++].advance = (int)(s->face->glyph->advance.x >> 6);
		}
	}
	for (int line = 0; line < lines && start < count; ++line, y += size + 6) {
		size_t end = start, gap = start;
		int used = 0, gap_width = 0, cut = 0;

		while (end < count && used + glyphs[end].advance <= limit) {
			if (glyphs[end].rune == L' ') {
				gap = end;
				gap_width = used;
			}
			used += glyphs[end++].advance;
		}
		if (line + 1 < lines && gap > start && end < count) {
			end = gap;
			used = gap_width;
		}
		if ((line + 1 == lines && (end < count || remaining)) || end == start) {
			if (ellipse > limit)
				break;
			while (end > start && used + ellipse > limit)
				used -= glyphs[--end].advance;
			used += ellipse;
			cut = 1;
		}
		int pen = x + (width - used) / 2;

		box(s, pen - PADDING, y + 1, used + 2 * PADDING, size + 4, 3, background);
		for (size_t i = start; i < end; ++i) {
			if (!FT_Load_Char(s->face, (FT_ULong)glyphs[i].rune, FT_LOAD_RENDER))
				blend_glyph(s, pen, y + size, ink);
			pen += glyphs[i].advance;
		}
		if (cut) {
			if (!FT_Load_Char(s->face, 0x2026, FT_LOAD_RENDER))
				blend_glyph(s, pen, y + size, ink);
			break;
		}
		start = end;
		while (start < count && glyphs[start].rune == L' ')
			++start;
	}
}

int surface_publish(const struct surface *s, const char *path)
{
	char temporary[PATH_MAX];
	png_image image = {0};
	int written = snprintf(temporary, sizeof(temporary), "%s.XXXXXX", path);
	int ok, fd;
	FILE *out;

	if (written < 0 || (size_t)written >= sizeof(temporary))
		return -1;
	fd = mkstemp(temporary);
	if (fd < 0)
		return -1;
	out = fdopen(fd, "wb");
	if (!out) {
		close(fd);
		unlink(temporary);
		return -1;
	}

	image.version = PNG_IMAGE_VERSION;
	image.width = (png_uint_32)s->width;
	image.height = (png_uint_32)s->height;
	image.format = PNG_FORMAT_RGB;
	ok = png_image_write_to_stdio(&image, out, 0, s->rgb, 0, NULL);
	if (!ok)
		fprintf(stderr, "PNG: %s\n", image.message);
	png_image_free(&image);
	if (fclose(out))
		ok = 0;
	if (ok && rename(temporary, path) == 0)
		return 0;
	unlink(temporary);
	return -1;
}

void surface_desktop_bar(struct surface *s)
{
	int bottom = DESKTOP_BAR_HEIGHT * s->height / DESKTOP_HEIGHT;

	box(s, 0, 0, s->width, bottom, 0, 0x20292e);
	box(s, 0, bottom - 1, s->width, 1, 0, 0x3b474d);
}

void surface_bar_item(struct surface *s, int x, int width, const char *text, int state)
{
	int left = x * s->width / DESKTOP_WIDTH;
	int right = (x + width) * s->width / DESKTOP_WIDTH;
	int top = DESKTOP_BAR_Y * s->height / DESKTOP_HEIGHT;
	int bottom = (DESKTOP_BAR_Y + DESKTOP_BAR_ITEM_HEIGHT) * s->height / DESKTOP_HEIGHT;
	int pixels = (17 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	if (state > 0)
		box(s, left, top, right - left, bottom - top, 6 * s->width / DESKTOP_WIDTH, 0xdcebe6);
	label(s, (x + 11) * s->width / DESKTOP_WIDTH, 13 * s->height / DESKTOP_HEIGHT,
	      (width - 22) * s->width / DESKTOP_WIDTH, pixels > 0 ? pixels : 1, 1,
	      state > 0 ? 0x202e2b : state < 0 ? 0x82908f : 0xe6eeeb, text);
}

void surface_notice_label(char text[48], int64_t count)
{
	if (count > 99)
		snprintf(text, 48, "%s", L_("通知 · 99+"));
	else if (count)
		snprintf(text, 48, L_("通知 · %" PRId64), count);
	else
		snprintf(text, 48, "%s", L_("通知"));
}

void surface_bar_clock(struct surface *s)
{
	char clock[16];
	time_t now = time(NULL);
	struct tm local;

	if (localtime_r(&now, &local) && strftime(clock, sizeof(clock), "%H:%M", &local))
		surface_bar_item(s, 1332, 85, clock, 0);
}

static void dock_rect(struct surface *s, int x, int y, int width, int height,
		      int radius, uint32_t color)
{
	int left = x * s->width / DESKTOP_WIDTH;
	int top = y * s->height / DESKTOP_HEIGHT;

	box(s, left, top, (x + width) * s->width / DESKTOP_WIDTH - left,
	    (y + height) * s->height / DESKTOP_HEIGHT - top,
	    radius * s->width / DESKTOP_WIDTH, color);
}

enum {
	DOCK_DARK = 0x16232b, DOCK_LIGHT = 0xebf2ef, DOCK_EDGE_DARK = 0x394e59,
	DOCK_EDGE_LIGHT = 0xb6c9cb, DOCK_SPLIT_DARK = 0x425763, DOCK_SPLIT_LIGHT = 0xa5b9ba,
};

void surface_dock_bar(struct surface *s, int x, int width, int y, int light)
{
	dock_rect(s, x, y, width, DESKTOP_HEIGHT - y, 0, light ? DOCK_LIGHT : DOCK_DARK);
	dock_rect(s, x, y, width, 1, 0, light ? DOCK_EDGE_LIGHT : DOCK_EDGE_DARK);
}

void surface_dock_divider(struct surface *s, int x, int y, int light)
{
	dock_rect(s, x, y + 12, 1, 28, 0, light ? DOCK_SPLIT_LIGHT : DOCK_SPLIT_DARK);
}

void surface_desktop_dock_at(struct surface *s, int y, int light)
{
	surface_dock_bar(s, 0, DESKTOP_WIDTH, y, light);
	surface_dock_divider(s, DESKTOP_DOCK_TRAY_X, y, light);
}

void surface_desktop_dock(struct surface *s)
{
	surface_desktop_dock_at(s, DESKTOP_DOCK_Y, 0);
}

/* Original artwork from assets/refresh-2026-12. The Makefile emits one symbol
 * pair per icon; a missing file leaves an empty range between the two. */
#define ICON_RANGE(name) \
	extern const unsigned char aik_icon_##name##_png[], aik_icon_##name##_png_end[]
ICON_RANGE(files);
ICON_RANGE(settings);
ICON_RANGE(terminal);
ICON_RANGE(ai_workspace);
ICON_RANGE(workspaces);
ICON_RANGE(pictures);
ICON_RANGE(launcher);
ICON_RANGE(keyboard);
ICON_RANGE(network);
ICON_RANGE(volume);
ICON_RANGE(notifications);
ICON_RANGE(send);
ICON_RANGE(microphone);

static const struct icon_art {
	enum desktop_icon icon;
	const unsigned char *begin, *end;
	int monochrome;
} icon_art[] = {
	{ DESKTOP_ICON_APPS, aik_icon_launcher_png, aik_icon_launcher_png_end, 1 },
	{ DESKTOP_ICON_SPACES, aik_icon_workspaces_png, aik_icon_workspaces_png_end, 0 },
	{ DESKTOP_ICON_FILES, aik_icon_files_png, aik_icon_files_png_end, 0 },
	{ DESKTOP_ICON_SETTINGS, aik_icon_settings_png, aik_icon_settings_png_end, 0 },
	{ DESKTOP_ICON_BELL, aik_icon_notifications_png, aik_icon_notifications_png_end, 1 },
	{ DESKTOP_ICON_NETWORK, aik_icon_network_png, aik_icon_network_png_end, 1 },
	{ DESKTOP_ICON_SOUND, aik_icon_volume_png, aik_icon_volume_png_end, 1 },
	{ DESKTOP_ICON_KEYBOARD, aik_icon_keyboard_png, aik_icon_keyboard_png_end, 1 },
	{ DESKTOP_ICON_AI, aik_icon_ai_workspace_png, aik_icon_ai_workspace_png_end, 0 },
	{ DESKTOP_ICON_TERMINAL, aik_icon_terminal_png, aik_icon_terminal_png_end, 0 },
	{ DESKTOP_ICON_PICTURES, aik_icon_pictures_png, aik_icon_pictures_png_end, 0 },
	{ DESKTOP_ICON_SEND, aik_icon_send_png, aik_icon_send_png_end, 1 },
	{ DESKTOP_ICON_MICROPHONE, aik_icon_microphone_png, aik_icon_microphone_png_end, 1 },
};

static struct {
	unsigned char *source;
	int width, height;
	unsigned char *scaled;
	int side, out_width, out_height, monochrome, tried;
} icon_slots[DESKTOP_ICON_COUNT];

/* Decode once. An empty or damaged range leaves the slot empty and the caller
 * keeps the built-in vector glyph. */
static void icon_decode(enum desktop_icon icon)
{
	const struct icon_art *art = NULL;
	png_image image = { .version = PNG_IMAGE_VERSION };
	size_t bytes = 0;

	icon_slots[icon].tried = 1;
	for (size_t i = 0; i < sizeof(icon_art) / sizeof(icon_art[0]); ++i)
		if (icon_art[i].icon == icon)
			art = &icon_art[i];
	if (art)
		bytes = (size_t)(art->end - art->begin);
	if (bytes && png_image_begin_read_from_memory(&image, art->begin, bytes) &&
	    image.width && image.height && image.width <= 256 && image.height <= 256) {
		image.format = PNG_FORMAT_RGBA;
		icon_slots[icon].source = malloc(PNG_IMAGE_SIZE(image));
		if (icon_slots[icon].source &&
		    png_image_finish_read(&image, NULL, icon_slots[icon].source, 0, NULL)) {
			icon_slots[icon].width = (int)image.width;
			icon_slots[icon].height = (int)image.height;
			icon_slots[icon].monochrome = art->monochrome;
		} else {
			free(icon_slots[icon].source);
			icon_slots[icon].source = NULL;
		}
	}
	png_image_free(&image);
}

struct resample_taps {
	int first, count;
	float weight[48];
};

/* Triangle filter of one output sample: a box radius wide, so downscaled icons
 * keep their outlines instead of dropping every other source pixel. */
static void resample_taps(struct resample_taps *taps, int source, int target, int index)
{
	double centre = (index + 0.5) * source / target;
	double radius = (double)source / target, total = 0;

	if (radius < 1)
		radius = 1;
	if (radius > 23)
		radius = 23;
	taps->first = (int)(centre - radius);
	if (taps->first < 0)
		taps->first = 0;
	taps->count = (int)ceil(centre + radius) - taps->first;
	if (taps->count > source - taps->first)
		taps->count = source - taps->first;
	for (int i = 0; i < taps->count; ++i) {
		double distance = taps->first + i + 0.5 - centre;

		taps->weight[i] = (float)(fabs(distance) > radius ? 0 : 1 - fabs(distance) / radius);
		total += taps->weight[i];
	}
	for (int i = 0; i < taps->count; ++i)
		taps->weight[i] = (float)(taps->weight[i] / total);
}

/* Straight alpha in, premultiplied alpha out, fitted inside a side by side square. */
static unsigned char *resample(const unsigned char *rgba, int width, int height, int side,
			       int *out_width, int *out_height)
{
	int w = side, h = side;
	unsigned char *out;
	float *rows;
	struct resample_taps *plans;

	if (width > height)
		h = side * height / width;
	else if (height > width)
		w = side * width / height;
	if (w < 1)
		w = 1;
	if (h < 1)
		h = 1;
	rows = malloc(4 * sizeof(float) * (size_t)w * height);
	plans = malloc(2 * sizeof(*plans) * (size_t)(w > h ? w : h));
	out = malloc(4 * (size_t)w * h);
	if (!rows || !plans || !out) {
		free(rows);
		free(plans);
		free(out);
		return NULL;
	}
	for (int x = 0; x < w; ++x)
		resample_taps(&plans[x], width, w, x);
	for (int y = 0; y < h; ++y)
		resample_taps(&plans[w + y], height, h, y);
	for (int y = 0; y < height; ++y) {
		const unsigned char *line = rgba + 4 * (size_t)y * width;
		float *out_row = rows + 4 * (size_t)y * w;

		for (int x = 0; x < w; ++x, out_row += 4) {
			const struct resample_taps *taps = &plans[x];
			float sum[4] = { 0, 0, 0, 0 };

			for (int t = 0; t < taps->count; ++t) {
				const unsigned char *pixel = line + 4 * (size_t)(taps->first + t);
				float alpha = taps->weight[t] * pixel[3] / 255;

				sum[0] += alpha * pixel[0];
				sum[1] += alpha * pixel[1];
				sum[2] += alpha * pixel[2];
				sum[3] += taps->weight[t] * pixel[3];
			}
			memcpy(out_row, sum, sizeof(sum));
		}
	}
	for (int y = 0; y < h; ++y) {
		const struct resample_taps *taps = &plans[w + y];

		for (int x = 0; x < w; ++x) {
			float sum[4] = { 0, 0, 0, 0 };
			unsigned char *pixel = out + 4 * ((size_t)y * w + x);

			for (int t = 0; t < taps->count; ++t) {
				const float *row = rows + 4 * ((size_t)(taps->first + t) * w + x);

				for (int c = 0; c < 4; ++c)
					sum[c] += taps->weight[t] * row[c];
			}
			for (int c = 0; c < 4; ++c) {
				int value = (int)(sum[c] + 0.5f);

				pixel[c] = (unsigned char)(value < 0 ? 0 : value > 255 ? 255 : value);
			}
		}
	}
	free(rows);
	free(plans);
	*out_width = w;
	*out_height = h;
	return out;
}

/* Premultiplied artwork over the surface, centred in a logical square box. The
 * box height sets the side, so icons stay square on a 4:3 screen as well. */
static void blit_icon(struct surface *s, int x, int y, int size, const unsigned char *pixels,
		      int width, int height, int monochrome, uint32_t tint)
{
	int left = x * s->width / DESKTOP_WIDTH, top = y * s->height / DESKTOP_HEIGHT;
	int box_width = size * s->width / DESKTOP_WIDTH, box_height = size * s->height / DESKTOP_HEIGHT;
	const uint32_t ink[] = { tint >> 16, (tint >> 8) & 255, tint & 255 };

	left += (box_width - width) / 2;
	top += (box_height - height) / 2;
	for (int row = 0; row < height; ++row) {
		int py = top + row;
		const unsigned char *src = pixels + 4 * (size_t)row * width;

		if (py < 0 || py >= s->height)
			continue;
		for (int col = 0; col < width; ++col, src += 4) {
			int px = left + col, alpha = src[3];
			unsigned char *dst;

			if (px < 0 || px >= s->width || !alpha)
				continue;
			dst = s->rgb + 3 * ((size_t)py * s->width + px);
			for (int c = 0; c < 3; ++c) {
				int color = monochrome ? ((int)ink[c] * alpha + 127) / 255 : src[c];

				dst[c] = (unsigned char)((color * 255 + dst[c] * (255 - alpha) + 127) / 255);
			}
		}
	}
}

/* Built-in vector glyphs of the original 24-unit box: the fallback for absent artwork. */
static int vector_icon(struct surface *s, enum desktop_icon icon, int x, int y, uint32_t color)
{
	switch (icon) {
	case DESKTOP_ICON_APPS:
		for (int row = 0; row < 2; ++row)
			for (int col = 0; col < 2; ++col)
				dock_rect(s, x + 2 + col * 12, y + 3 + row * 12, 8, 8, 2, color);
		return 1;
	case DESKTOP_ICON_SPACES:
		dock_rect(s, x + 1, y + 5, 10, 17, 2, color);
		dock_rect(s, x + 14, y + 5, 10, 17, 2, color);
		return 1;
	case DESKTOP_ICON_LAYOUT:
		dock_rect(s, x + 2, y + 3, 22, 5, 2, color);
		dock_rect(s, x + 2, y + 11, 9, 11, 2, color);
		dock_rect(s, x + 14, y + 11, 10, 11, 2, color);
		return 1;
	case DESKTOP_ICON_SETTINGS:
		for (int row = 0; row < 3; ++row) {
			dock_rect(s, x + 2, y + 5 + row * 7, 21, 2, 1, color);
			dock_rect(s, x + 4 + (row % 2) * 8, y + 3 + row * 7, 5, 6, 1, color);
		}
		return 1;
	case DESKTOP_ICON_BELL:
		dock_rect(s, x + 11, y + 2, 3, 4, 1, color);
		dock_rect(s, x + 5, y + 5, 15, 14, 7, color);
		dock_rect(s, x + 3, y + 15, 19, 5, 2, color);
		dock_rect(s, x + 10, y + 22, 5, 3, 1, color);
		return 1;
	case DESKTOP_ICON_WINDOW:
		dock_rect(s, x + 1, y + 4, 23, 18, 4, color);
		dock_rect(s, x + 4, y + 10, 17, 9, 1, 0x335766);
		return 1;
	case DESKTOP_ICON_NETWORK:
		for (int i = 0; i < 4; ++i)
			dock_rect(s, x + 3 + i * 5, y + 20 - i * 4, 3, 3 + i * 4, 1, color);
		return 1;
	case DESKTOP_ICON_SOUND:
		dock_rect(s, x + 3, y + 9, 8, 9, 2, color);
		dock_rect(s, x + 10, y + 5, 5, 17, 2, color);
		dock_rect(s, x + 18, y + 8, 2, 11, 1, color);
		dock_rect(s, x + 22, y + 5, 2, 17, 1, color);
		return 1;
	default:
		return 0;
	}
}

void surface_rgba_icon(struct surface *s, int x, int y, int size,
		       const unsigned char *rgba, int width, int height)
{
	int side = size * s->height / DESKTOP_HEIGHT, w, h;
	unsigned char *scaled;

	if (!rgba || width < 1 || height < 1)
		return;
	if (side < 1)
		side = 1;
	scaled = resample(rgba, width, height, side, &w, &h);
	if (scaled) {
		blit_icon(s, x, y, size, scaled, w, h, 0, 0);
		free(scaled);
	}
}

int surface_icon(struct surface *s, enum desktop_icon icon, int x, int y, int size, uint32_t tint)
{
	int side = size * s->height / DESKTOP_HEIGHT;

	if ((unsigned)icon >= DESKTOP_ICON_COUNT || size < 1)
		return 0;
	if (!icon_slots[icon].tried)
		icon_decode(icon);
	if (icon_slots[icon].source) {
		if (side < 1)
			side = 1;
		if (!icon_slots[icon].scaled || icon_slots[icon].side != side) {
			free(icon_slots[icon].scaled);
			icon_slots[icon].scaled = resample(icon_slots[icon].source, icon_slots[icon].width,
							   icon_slots[icon].height, side, &icon_slots[icon].out_width,
							   &icon_slots[icon].out_height);
			icon_slots[icon].side = side;
		}
		if (icon_slots[icon].scaled) {
			blit_icon(s, x, y, size, icon_slots[icon].scaled, icon_slots[icon].out_width,
				  icon_slots[icon].out_height, icon_slots[icon].monochrome, tint);
			return 1;
		}
	}
	return vector_icon(s, icon, x + (size - 24) / 2, y + (size - 24) / 2, tint);
}

void surface_desktop_icon(struct surface *s, enum desktop_icon icon, int x, int y,
			  uint32_t color)
{
	(void)surface_icon(s, icon, x, y, 24, color);
}

static int text_width(struct surface *s, int size, const char *text)
{
	mbstate_t state = {0};
	const char *cursor = text;
	size_t remaining = strlen(text);
	int pen = 0;

	if (FT_Set_Pixel_Sizes(s->face, 0, (FT_UInt)size))
		return 0;
	while (remaining)
		if (!FT_Load_Char(s->face, (FT_ULong)visible_rune(read_rune(&cursor, &remaining, &state)),
				  FT_LOAD_DEFAULT))
			pen += (int)(s->face->glyph->advance.x >> 6);
	return pen;
}

void surface_dock_clock_at(struct surface *s, int y, int light)
{
	char clock[16];
	time_t now = time(NULL);
	struct tm local;
	int size = (17 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	if (size < 1)
		size = 1;
	if (localtime_r(&now, &local) && strftime(clock, sizeof(clock), "%H:%M", &local)) {
		int width = text_width(s, size, clock);

		/* label() holds back room for an ellipsis while characters remain. */
		label(s, DESKTOP_DOCK_CLOCK_RIGHT * s->width / DESKTOP_WIDTH - width,
		      (y + 16) * s->height / DESKTOP_HEIGHT, width + size, size, 1,
		      light ? 0x29434a : 0xe6eef1, clock);
	}
}

void surface_dock_clock(struct surface *s)
{
	surface_dock_clock_at(s, DESKTOP_DOCK_Y, 0);
}
