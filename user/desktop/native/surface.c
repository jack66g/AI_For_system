/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "surface.h"

#include <inttypes.h>
#include <limits.h>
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

void label(struct surface *s, int x, int y, int width, int size,
	   int lines, uint32_t color, const char *value)
{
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
		snprintf(text, 48, "通知 · 99+");
	else if (count)
		snprintf(text, 48, "通知 · %" PRId64, count);
	else
		snprintf(text, 48, "通知");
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

void surface_desktop_dock_at(struct surface *s, int y, int light)
{
	dock_rect(s, 29, y + 2, 1382, 55, 16, 0x101c23);
	dock_rect(s, 29, y, 1382, 53, 16, light ? 0xb6c9cb : 0x394e59);
	dock_rect(s, 30, y + 1, 1380, 51, 15, light ? 0xebf2ef : 0x1c2c35);
	dock_rect(s, 1078, y + 13, 1, 27, 0, light ? 0xa5b9ba : 0x425763);
}

void surface_desktop_dock(struct surface *s)
{
	surface_desktop_dock_at(s, DESKTOP_DOCK_Y, 0);
}

void surface_desktop_icon(struct surface *s, enum desktop_icon icon, int x, int y,
			  uint32_t color)
{
	switch (icon) {
	case DESKTOP_ICON_APPS:
		for (int row = 0; row < 2; ++row)
			for (int col = 0; col < 2; ++col)
				dock_rect(s, x + 2 + col * 12, y + 3 + row * 12, 8, 8, 2, color);
		break;
	case DESKTOP_ICON_SPACES:
		dock_rect(s, x + 1, y + 5, 10, 17, 2, color);
		dock_rect(s, x + 14, y + 5, 10, 17, 2, color);
		break;
	case DESKTOP_ICON_LAYOUT:
		dock_rect(s, x + 2, y + 3, 22, 5, 2, color);
		dock_rect(s, x + 2, y + 11, 9, 11, 2, color);
		dock_rect(s, x + 14, y + 11, 10, 11, 2, color);
		break;
	case DESKTOP_ICON_SETTINGS:
		for (int row = 0; row < 3; ++row) {
			dock_rect(s, x + 2, y + 5 + row * 7, 21, 2, 1, color);
			dock_rect(s, x + 4 + (row % 2) * 8, y + 3 + row * 7, 5, 6, 1, color);
		}
		break;
	case DESKTOP_ICON_BELL:
		dock_rect(s, x + 11, y + 2, 3, 4, 1, color);
		dock_rect(s, x + 5, y + 5, 15, 14, 7, color);
		dock_rect(s, x + 3, y + 15, 19, 5, 2, color);
		dock_rect(s, x + 10, y + 22, 5, 3, 1, color);
		break;
	case DESKTOP_ICON_WINDOW:
		dock_rect(s, x + 1, y + 4, 23, 18, 4, color);
		dock_rect(s, x + 4, y + 10, 17, 9, 1, 0x335766);
		break;
	case DESKTOP_ICON_NETWORK:
		for (int i = 0; i < 4; ++i)
			dock_rect(s, x + 3 + i * 5, y + 20 - i * 4, 3, 3 + i * 4, 1, color);
		break;
	case DESKTOP_ICON_SOUND:
		dock_rect(s, x + 3, y + 9, 8, 9, 2, color);
		dock_rect(s, x + 10, y + 5, 5, 17, 2, color);
		dock_rect(s, x + 18, y + 8, 2, 11, 1, color);
		dock_rect(s, x + 22, y + 5, 2, 17, 1, color);
		break;
	case DESKTOP_ICON_FILES:
		break;
	}
}

void surface_dock_clock_at(struct surface *s, int y, int light)
{
	char clock[16];
	time_t now = time(NULL);
	struct tm local;
	int size = (17 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	if (localtime_r(&now, &local) && strftime(clock, sizeof(clock), "%H:%M", &local))
		label(s, 1321 * s->width / DESKTOP_WIDTH, (y + 16) * s->height / DESKTOP_HEIGHT,
		      72 * s->width / DESKTOP_WIDTH, size > 0 ? size : 1, 1, light ? 0x29434a : 0xe6eef1, clock);
}

void surface_dock_clock(struct surface *s)
{
	surface_dock_clock_at(s, DESKTOP_DOCK_Y, 0);
}
