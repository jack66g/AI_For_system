/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_SURFACE_H
#define AIK_DESKTOP_SURFACE_H

#include <ft2build.h>
#include FT_FREETYPE_H

#include <stdint.h>

struct surface {
	int width, height;
	unsigned char *rgb;
	FT_Library fonts;
	FT_Face face;
};

int surface_open(struct surface *s, int width, int height,
		 const char *font, long face_index);
void surface_close(struct surface *s);
void box(struct surface *s, int x, int y, int width, int height,
	 int radius, uint32_t rgb);
void label(struct surface *s, int x, int y, int width, int size,
	   int lines, uint32_t color, const char *text);
int surface_publish(const struct surface *s, const char *path);

#endif
