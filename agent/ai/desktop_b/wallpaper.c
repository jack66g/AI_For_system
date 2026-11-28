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
