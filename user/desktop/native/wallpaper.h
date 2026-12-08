/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_WALLPAPER_H
#define AIK_NATIVE_WALLPAPER_H
#include "canvas_layout.h"
#include "surface.h"

struct wallpaper_canvas {
	unsigned char *rgb;
	int width, height;
	enum canvas_wallpaper current;
	int attempted;
};

void wallpaper_clear(struct wallpaper_canvas *);
int wallpaper_draw(struct wallpaper_canvas *, enum canvas_wallpaper, struct surface *);
int wallpaper_draw_fit_rect(struct wallpaper_canvas *, enum canvas_wallpaper, struct surface *,
			    int rx, int ry, int rw, int rh);
#endif
