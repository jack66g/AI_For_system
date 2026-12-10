/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_wallpaper_cache.c - the wallpaper canvas of the desktop keeps the
 * picture of the user's own by its content, not by its address.
 *
 * A picture that changes while it keeps its address (a new decode into a
 * freed-and-reused buffer behaves the same way) must be shown on the next
 * draw, and a picture whose address is handed out again for another picture
 * must not be mistaken for the old one. Every case runs, on memory alone:
 * nothing here can be skipped for the lack of a filesystem or a screen.
 *
 * Usage: test_wallpaper_cache [<root>]
 * (an optional root is accepted the way the other tests take one, and not
 * written to: the whole test lives in memory)
 */
#include "wallpaper.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t g_pass, g_fail;

/* The built-in wallpapers are not read here: empty ranges keep the symbols
 * the canvas expects, and every case draws a picture of the user's own. */
const unsigned char canvas_fjord_png[1] = { 0 };
const unsigned char canvas_fjord_png_end[1] = { 0 };
const unsigned char canvas_basalt_png[1] = { 0 };
const unsigned char canvas_basalt_png_end[1] = { 0 };

/* The one function of surface.c the fit drawing calls; a mark that fills
 * nothing is enough, since the test only reads the pixels the wallpaper
 * itself writes. */
void box(struct surface *s, int x, int y, int width, int height, int radius, uint32_t rgb)
{
	(void)s; (void)x; (void)y; (void)width; (void)height; (void)radius; (void)rgb;
}

static void check_line(int ok, const char *file, int line, const char *fmt, ...)
{
	va_list ap;

	if (ok) {
		++g_pass;
		return;
	}
	++g_fail;
	printf("FAIL %s:%d: ", file, line);
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	putchar('\n');
	fflush(stdout);
}

#define CHECK(cond, ...) check_line(!!(cond), __FILE__, __LINE__, __VA_ARGS__)

static int all_pixels(const struct surface *s, unsigned char v)
{
	size_t n = (size_t)s->width * (size_t)s->height * 3;

	for (size_t i = 0; i < n; ++i)
		if (s->rgb[i] != v)
			return 0;
	return 1;
}

/* A picture of width by height, every pixel the same value. */
static unsigned char *solid_picture(int width, int height, unsigned char v)
{
	unsigned char *rgb = malloc((size_t)width * (size_t)height * 3);

	if (rgb)
		memset(rgb, v, (size_t)width * (size_t)height * 3);
	return rgb;
}

int main(int argc, char **argv)
{
	struct wallpaper_canvas cache = { 0 };
	struct wallpaper_picture pic;
	struct surface s = { 0, 0, NULL, NULL, NULL };
	int fails = 0;

	(void)argc;
	(void)argv;
	s.width = 4;
	s.height = 4;
	s.rgb = malloc(4 * 4 * 3);
	if (!s.rgb) {
		fputs("test_wallpaper_cache: out of memory\n", stderr);
		return 2;
	}

	/* The first draw shows the picture. */
	pic.width = 4;
	pic.height = 4;
	pic.rgb = solid_picture(4, 4, 250);
	CHECK(pic.rgb != NULL, "the first picture is allocated");
	if (pic.rgb) {
		CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
		      "the first draw succeeds");
		CHECK(all_pixels(&s, 250), "the first picture is shown");
	}

	/* The picture changes while it keeps its address: the canvas must
	 * notice the content, not the pointer. */
	if (pic.rgb) {
		memset(pic.rgb, 5, 4 * 4 * 3);
		CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
		      "the draw of the changed picture succeeds");
		CHECK(all_pixels(&s, 5), "the changed picture is shown, not the stale one");
	}

	/* And again across a free: the allocator usually hands the same block
	 * back, which is the case the pointer identity used to miss. */
	free(pic.rgb);
	pic.rgb = solid_picture(4, 4, 200);
	CHECK(pic.rgb != NULL, "the reallocated picture is allocated");
	if (pic.rgb) {
		CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
		      "the draw after the free succeeds");
		CHECK(all_pixels(&s, 200), "the reallocated picture is shown");
	}

	/* The very same picture again: shown once more, whatever the canvas
	 * decides about its cache. */
	if (pic.rgb) {
		CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
		      "the draw of the same picture again succeeds");
		CHECK(all_pixels(&s, 200), "the same picture is shown again");
	}

	/* A picture of another size at the same address: the size is part of
	 * what tells the pictures apart. */
	if (pic.rgb) {
		free(pic.rgb);
		pic.rgb = solid_picture(8, 2, 77);
		CHECK(pic.rgb != NULL, "the wider picture is allocated");
		memset(s.rgb, 0, 4 * 4 * 3);
		CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
		      "the draw of the wider picture succeeds");
		CHECK(all_pixels(&s, 77), "the wider picture is shown");
	}

	/* A picture without pixels counts as missing: nothing is drawn, and
	 * the canvas is back to empty, so the next real picture shows. */
	free(pic.rgb);
	pic.rgb = NULL;
	pic.width = 4;
	pic.height = 4;
	CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == -1,
	      "a picture without pixels is not drawn");
	CHECK(wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == -1,
	      "and not drawn twice, either");
	pic.rgb = solid_picture(4, 4, 90);
	CHECK(pic.rgb != NULL && wallpaper_draw_source(&cache, CANVAS_PLAIN, &pic, &s) == 0,
	      "the picture after the empty one draws");
	CHECK(pic.rgb && all_pixels(&s, 90), "the picture after the empty one is shown");

	/* The fit drawing of the user's picture: the same content rule, over
	 * a piece of the surface. */
	if (pic.rgb) {
		memset(s.rgb, 1, 4 * 4 * 3);
		CHECK(wallpaper_draw_fit_source(&cache, CANVAS_PLAIN, &pic, &s, 0, 0, 4, 4) == 0,
		      "the fit draw succeeds");
		CHECK(all_pixels(&s, 90), "the fit draw shows the picture over its rect");
		memset(pic.rgb, 40, 4 * 4 * 3);
		CHECK(wallpaper_draw_fit_source(&cache, CANVAS_PLAIN, &pic, &s, 0, 0, 4, 4) == 0,
		      "the fit draw of the changed picture succeeds");
		CHECK(all_pixels(&s, 40), "the fit draw shows the changed picture too");
	}

	free(pic.rgb);
	free(s.rgb);
	wallpaper_clear(&cache);
	fails = (int)g_fail;
	printf("\ntest_wallpaper_cache: %zu checks, %zu passed, %zu failed, 0 skipped\n",
	       g_pass + g_fail, g_pass, g_fail);
	printf("test_wallpaper_cache: %s\n", g_fail ? "FAIL" : "PASS");
	return fails ? 1 : 0;
}
