/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_WALLPAPER_PICK_JPEG_H
#define AIK_NATIVE_WALLPAPER_PICK_JPEG_H
#include <stddef.h>

/* Between the files of the wallpaper decoder. */
/* Says why a picture cannot be used, in `reason`, and returns -1. */
int wallpaper_pick_refuse(char *reason, size_t cap, const char *format, ...);
#endif
