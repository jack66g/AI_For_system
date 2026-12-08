/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_SURFACE_H
#define AIK_DESKTOP_SURFACE_H

#include <ft2build.h>
#include FT_FREETYPE_H

#include <stdint.h>

enum {
	DESKTOP_WIDTH = 1440, DESKTOP_HEIGHT = 900, DESKTOP_BAR_HEIGHT = 48,
	DESKTOP_DOCK_Y = 848, DESKTOP_DOCK_HEIGHT = 52, DESKTOP_NOTICE_WIDTH = 420,
	/* Bottom dock: system entries on the left, tasks centred, tray from DESKTOP_DOCK_TRAY_X. */
	DESKTOP_DOCK_TRAY_X = 1008,
	DESKTOP_DOCK_IME_X = 1020, DESKTOP_DOCK_IME_W = 74, DESKTOP_DOCK_NET_X = 1100,
	DESKTOP_DOCK_SOUND_X = 1154, DESKTOP_DOCK_SETTINGS_X = 1208, DESKTOP_DOCK_NOTICE_X = 1262,
	DESKTOP_DOCK_CLOCK_RIGHT = 1422,
	DESKTOP_BAR_Y = 6, DESKTOP_BAR_ITEM_HEIGHT = 35, DESKTOP_SETTINGS_X = 1104, DESKTOP_SETTINGS_W = 107,
};

enum desktop_icon {
	DESKTOP_ICON_APPS, DESKTOP_ICON_SPACES, DESKTOP_ICON_LAYOUT, DESKTOP_ICON_FILES,
	DESKTOP_ICON_SETTINGS, DESKTOP_ICON_BELL, DESKTOP_ICON_WINDOW,
	DESKTOP_ICON_NETWORK, DESKTOP_ICON_SOUND,
	DESKTOP_ICON_KEYBOARD, DESKTOP_ICON_AI, DESKTOP_ICON_TERMINAL, DESKTOP_ICON_PICTURES,
	DESKTOP_ICON_SEND, DESKTOP_ICON_MICROPHONE, DESKTOP_ICON_COUNT,
};

enum desktop_pointer {
	DESKTOP_POINTER_ARROW, DESKTOP_POINTER_TEXT, DESKTOP_POINTER_GRAB,
	DESKTOP_POINTER_GRABBING, DESKTOP_POINTER_RESIZE, DESKTOP_POINTER_BLOCKED,
};

struct desktop_readings {
	const char *ram, *disk;
	int network_ready, audio_ready;
};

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
/* Original artwork from assets/refresh-2026-12, embedded when it is present.
 * The icon is centred in a logical square box and keeps its height on every
 * screen ratio. Colour artwork keeps its palette, monochrome artwork takes the
 * tint. Missing or unreadable artwork falls back to the built-in vector glyph
 * of the same 24-unit box. Returns 0 when the icon has neither. */
int surface_icon(struct surface *, enum desktop_icon, int x, int y, int size, uint32_t tint);
void surface_desktop_icon(struct surface *, enum desktop_icon, int x, int y, uint32_t color);
/* Draw straight-alpha RGBA artwork centred in a logical square box. */
void surface_rgba_icon(struct surface *, int x, int y, int size,
		       const unsigned char *rgba, int width, int height);
void surface_dock_bar(struct surface *, int x, int width, int y, int light);
void surface_dock_divider(struct surface *, int x, int y, int light);
void surface_desktop_dock(struct surface *);
void surface_dock_clock(struct surface *);
void surface_desktop_dock_at(struct surface *, int y, int light);
void surface_dock_clock_at(struct surface *, int y, int light);
void surface_desktop_bar(struct surface *);
void surface_bar_item(struct surface *, int x, int width, const char *text, int state);
void surface_bar_clock(struct surface *);
void surface_notice_label(char text[48], int64_t count);
void surface_caption(struct surface *, int x, int y, int width, int size, int lines,
		     uint32_t ink, uint32_t background, const char *);
int surface_publish(const struct surface *s, const char *path);

#endif
