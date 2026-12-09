/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_WALLPAPER_PICK_H
#define AIK_NATIVE_WALLPAPER_PICK_H
#include "canvas_ui.h"
#include "wallpaper.h"

/* A picture of the user's own as the wallpaper of one canvas. PNG, BMP and
 * JPEG are decoded here; WebP through the WebP library of the system when it
 * has one. The picture is scaled to the size of the built-in wallpapers and
 * kept as a PNG in the canvas state (table canvas_wallpaper of workspaces.db),
 * so it stays with the canvas when the file it came from is moved or deleted,
 * and it is shown in place of the built-in wallpaper of the canvas. */

enum {
	WALLPAPER_PICK_WIDTH = 1280, WALLPAPER_PICK_HEIGHT = 800,
	WALLPAPER_PICK_PIXELS = 32u * 1000u * 1000u,	/* larger pictures are refused */
	WALLPAPER_THUMB_WIDTH = 160, WALLPAPER_THUMB_HEIGHT = 100,	/* the small copy in the appearance panel */
};

void wallpaper_picture_clear(struct wallpaper_picture *);
/* Reads an image file into RGB. Returns 0, or -1 and a Chinese sentence in
 * `reason` saying why the file cannot be a wallpaper. */
int wallpaper_pick_read(const char *path, struct wallpaper_picture *out, char *reason, size_t cap);
/* The decoders, one per format; the same contract as wallpaper_pick_read(). */
int wallpaper_pick_read_png(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap);
int wallpaper_pick_read_bmp(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap);
int wallpaper_pick_read_jpeg(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap);
int wallpaper_pick_read_webp(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap);
/* Scales the picture down until it fits in max_width by max_height: each
 * pixel of the result is the mean of the pixels it covers. A picture that
 * already fits is left as it is. Returns 0, or -1 when memory ran out (the
 * picture is then left as it was). */
int wallpaper_picture_shrink(struct wallpaper_picture *, int max_width, int max_height);
/* The picture as a PNG in memory. Returns 0 and sets *png and *size. */
int wallpaper_pick_encode(const struct wallpaper_picture *, unsigned char **png, size_t *size);

/* The file becomes the wallpaper of the current canvas: read, scaled, kept
 * in the canvas state and shown from now on. Returns 0, or -1 and a Chinese
 * sentence in `reason` when the file cannot be a wallpaper; nothing changes
 * then. */
int wallpaper_pick_choose(struct canvas_ui *, const char *path, char *reason, size_t cap);
/* The canvas goes back to its built-in wallpaper, for good. Returns 0, or -1
 * when the canvas state cannot be written (the change holds for this run). */
int wallpaper_pick_restore(struct canvas_ui *, char *reason, size_t cap);
/* The picture the canvas was left with: read when a canvas is opened. */
void wallpaper_pick_load(struct canvas_ui *);
/* The name of the picture, or the title of the built-in wallpaper on show. */
void wallpaper_pick_title(const struct canvas_ui *, enum canvas_wallpaper builtin, char *out, size_t cap);
#endif
