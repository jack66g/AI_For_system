/* SPDX-License-Identifier: GPL-2.0 */
#include "wallpaper.h"
#include <png.h>
#include <stdlib.h>
#include <string.h>

extern const unsigned char canvas_fjord_png[], canvas_fjord_png_end[];
extern const unsigned char canvas_basalt_png[], canvas_basalt_png_end[];

void wallpaper_clear(struct wallpaper_canvas *cache)
{
	free(cache->rgb);
	*cache = (struct wallpaper_canvas){0};
}

/* Three sample rows of the user's picture, kept so the canvas can tell "the
 * same picture again" by content instead of by the pointer alone: the
 * address of a freed picture is often handed out again for the next one. */
#define WALLPAPER_PROBE_PIXELS 16

static void wallpaper_probe_rows(int height, int rows[3])
{
	rows[0] = 0;
	rows[1] = height / 2 < 0 ? 0 : height / 2 >= height ? height - 1 : height / 2;
	rows[2] = height - 1 < 0 ? 0 : height - 1;
}

static void wallpaper_note_local(struct wallpaper_canvas *cache, const struct wallpaper_picture *local)
{
	int rows[3];
	size_t span = (size_t)local->width < WALLPAPER_PROBE_PIXELS ?
		      3 * (size_t)local->width : sizeof(cache->local_probe) / 3;

	wallpaper_probe_rows(local->height, rows);
	cache->local_width = local->width;
	cache->local_height = local->height;
	for (int i = 0; i < 3; ++i)
		memcpy(cache->local_probe + (size_t)i * (sizeof(cache->local_probe) / 3),
		       local->rgb + 3 * ((size_t)rows[i] * (size_t)local->width), span);
}

/* Reads what is shown for `choice`: the picture of the user's own while one
 * is set, else the built-in wallpaper. A picture that cannot be read leaves
 * no pixels, and the plain colour is shown instead. */
static void wallpaper_read(struct wallpaper_canvas *cache, enum canvas_wallpaper choice,
			   const struct wallpaper_picture *local)
{
	wallpaper_clear(cache);
	cache->current = choice;
	cache->attempted = 1;
	if (local) {
		cache->local = local->rgb;
		if (local->rgb && local->width > 0 && local->height > 0) {
			size_t size = 3 * (size_t)local->width * (size_t)local->height;

			wallpaper_note_local(cache, local);
			cache->rgb = malloc(size);
			if (cache->rgb) {
				memcpy(cache->rgb, local->rgb, size);
				cache->width = local->width;
				cache->height = local->height;
			}
		}
		return;
	}
	if (choice == CANVAS_PLAIN)
		return;

	const unsigned char *start = choice == CANVAS_BASALT ? canvas_basalt_png : canvas_fjord_png;
	const unsigned char *end = choice == CANVAS_BASALT ? canvas_basalt_png_end : canvas_fjord_png_end;
	png_image png = { .version = PNG_IMAGE_VERSION };

	if (png_image_begin_read_from_memory(&png, start, (uintptr_t)end - (uintptr_t)start) &&
	    png.width && png.width <= 1280 && png.height && png.height <= 800) {
		png.format = PNG_FORMAT_RGB;
		unsigned char *rgb = malloc(PNG_IMAGE_SIZE(png));

		if (rgb && png_image_finish_read(&png, NULL, rgb, 0, NULL)) {
			cache->width = (int)png.width;
			cache->height = (int)png.height;
			cache->rgb = rgb;
		} else {
			free(rgb);
		}
	}
	png_image_free(&png);
}

/* Whether the picture offered is the one already on show: its size and its
 * three sample rows are compared against what was read, since a pointer
 * alone cannot be trusted — a freed picture's address is often handed out
 * again for the next one. A picture without pixels matches only the "no
 * picture" state, whose sample rows are zeroed. */
static int wallpaper_is_current(const struct wallpaper_canvas *cache,
				const struct wallpaper_picture *local)
{
	int width = local && local->rgb && local->width > 0 ? local->width : 0;
	int height = local && local->rgb && local->height > 0 ? local->height : 0;
	int rows[3];
	size_t span;

	if (cache->local_width != width || cache->local_height != height)
		return 0;
	if (!width)
		return 1;	/* both sides hold no picture */
	span = (size_t)width < WALLPAPER_PROBE_PIXELS ?
	       3 * (size_t)width : sizeof(cache->local_probe) / 3;
	wallpaper_probe_rows(height, rows);
	for (int i = 0; i < 3; ++i)
		if (memcmp(cache->local_probe + (size_t)i * (sizeof(cache->local_probe) / 3),
			   local->rgb + 3 * ((size_t)rows[i] * (size_t)width), span) != 0)
			return 0;
	return 1;
}

static int wallpaper_ready(struct wallpaper_canvas *cache, enum canvas_wallpaper choice,
			   const struct wallpaper_picture *local)
{
	if (!cache->attempted || cache->current != choice || !wallpaper_is_current(cache, local))
		wallpaper_read(cache, choice, local);
	return cache->rgb ? 0 : -1;
}

/* The wallpaper over the whole surface, filling it: the picture is scaled to
 * cover the surface and what lies beyond is cut off, half on each side. */
static int wallpaper_cover(struct wallpaper_canvas *cache, struct surface *surface)
{
	int width = cache->width, height = cache->height;

	if ((int64_t)width * surface->height > (int64_t)height * surface->width)
		width = (int)((int64_t)height * surface->width / surface->height);
	else
		height = (int)((int64_t)width * surface->height / surface->width);
	const int left = (cache->width - width) / 2;
	const int top = (cache->height - height) / 2;
	const unsigned x_step = ((unsigned)width << 16) / surface->width;
	const unsigned y_step = ((unsigned)height << 16) / surface->height;
	unsigned row = 0;

	for (int y = 0; y < surface->height; ++y, row += y_step) {
		const unsigned char *src = cache->rgb + 3 * ((size_t)(top + (row >> 16)) * cache->width + left);
		unsigned char *dst = surface->rgb + (size_t)y * surface->width * 3;
		unsigned column = 0;

		for (int x = 0; x < surface->width; ++x, column += x_step, dst += 3)
			memcpy(dst, src + (size_t)(column >> 16) * 3, 3);
	}
	return 0;
}

int wallpaper_draw_source(struct wallpaper_canvas *cache, enum canvas_wallpaper choice,
			  const struct wallpaper_picture *local, struct surface *surface)
{
	if (wallpaper_ready(cache, choice, local))
		return -1;
	return wallpaper_cover(cache, surface);
}

int wallpaper_draw(struct wallpaper_canvas *cache, enum canvas_wallpaper choice, struct surface *surface)
{
	return wallpaper_draw_source(cache, choice, NULL, surface);
}

int wallpaper_draw_fit_source(struct wallpaper_canvas *cache, enum canvas_wallpaper choice,
			      const struct wallpaper_picture *local, struct surface *surface,
			      int rx, int ry, int rw, int rh)
{
	if (wallpaper_ready(cache, choice, local))
		return -1;
	if (rw <= 0 || rh <= 0)
		return -1;
	if (rx < 0) {
		rw += rx;
		rx = 0;
	}
	if (ry < 0) {
		rh += ry;
		ry = 0;
	}
	if (rx + rw > surface->width)
		rw = surface->width - rx;
	if (ry + rh > surface->height)
		rh = surface->height - ry;
	if (rw <= 0 || rh <= 0)
		return -1;

	/* Fill viewport letterbox background cleanly without dimming the wallpaper */
	box(surface, rx, ry, rw, rh, 0, 0x0f1920);

	int draw_w = rw, draw_h = rh;
	if ((int64_t)cache->width * rh > (int64_t)cache->height * rw)
		draw_h = (int)((int64_t)rw * cache->height / cache->width);
	else
		draw_w = (int)((int64_t)rh * cache->width / cache->height);
	if (draw_w < 1) draw_w = 1;
	if (draw_h < 1) draw_h = 1;
	int ox = rx + (rw - draw_w) / 2;
	int oy = ry + (rh - draw_h) / 2;

	const unsigned x_step = ((unsigned)cache->width << 16) / (unsigned)draw_w;
	const unsigned y_step = ((unsigned)cache->height << 16) / (unsigned)draw_h;
	unsigned row = 0;

	for (int y = 0; y < draw_h; ++y, row += y_step) {
		const unsigned char *src = cache->rgb + 3 * ((size_t)(row >> 16) * cache->width);
		unsigned char *dst = surface->rgb + ((size_t)(oy + y) * surface->width + (size_t)ox) * 3;
		unsigned column = 0;

		for (int x = 0; x < draw_w; ++x, column += x_step, dst += 3)
			memcpy(dst, src + (size_t)(column >> 16) * 3, 3);
	}
	return 0;
}

int wallpaper_draw_fit_rect(struct wallpaper_canvas *cache, enum canvas_wallpaper choice, struct surface *surface,
			    int rx, int ry, int rw, int rh)
{
	return wallpaper_draw_fit_source(cache, choice, NULL, surface, rx, ry, rw, rh);
}
