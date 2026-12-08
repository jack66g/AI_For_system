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

static void wallpaper_read(struct wallpaper_canvas *cache, enum canvas_wallpaper choice)
{
	wallpaper_clear(cache);
	cache->current = choice;
	cache->attempted = 1;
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

int wallpaper_draw(struct wallpaper_canvas *cache, enum canvas_wallpaper choice, struct surface *surface)
{
	if (!cache->attempted || cache->current != choice)
		wallpaper_read(cache, choice);
	if (!cache->rgb)
		return -1;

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

int wallpaper_draw_fit_rect(struct wallpaper_canvas *cache, enum canvas_wallpaper choice,
			    struct surface *surface, int rx, int ry, int rw, int rh)
{
	if (!cache->attempted || cache->current != choice)
		wallpaper_read(cache, choice);
	if (!cache->rgb || rw <= 0 || rh <= 0)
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
