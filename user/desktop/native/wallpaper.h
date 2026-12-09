/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_WALLPAPER_H
#define AIK_NATIVE_WALLPAPER_H
#include "canvas_layout.h"
#include "surface.h"

/* A decoded picture: width by height pixels of RGB. */
struct wallpaper_picture {
	int width, height;
	unsigned char *rgb;
};

struct wallpaper_canvas {
	unsigned char *rgb;
	int width, height;
	enum canvas_wallpaper current;
	const unsigned char *local;	/* the user's own picture when one was read, NULL for the built-in one */
	unsigned char local_probe[3 * 48];	/* sample rows of that picture, to tell it back by content */
	int local_width, local_height;
	int attempted;
};

void wallpaper_clear(struct wallpaper_canvas *);
int wallpaper_draw(struct wallpaper_canvas *, enum canvas_wallpaper, struct surface *);
int wallpaper_draw_fit_rect(struct wallpaper_canvas *, enum canvas_wallpaper, struct surface *,
			    int rx, int ry, int rw, int rh);
/* The same, with a picture of the user's own where the built-in wallpaper
 * would be. A picture without pixels counts as missing. */
int wallpaper_draw_source(struct wallpaper_canvas *, enum canvas_wallpaper, const struct wallpaper_picture *,
			  struct surface *);
int wallpaper_draw_fit_source(struct wallpaper_canvas *, enum canvas_wallpaper, const struct wallpaper_picture *,
			      struct surface *, int rx, int ry, int rw, int rh);
#endif
