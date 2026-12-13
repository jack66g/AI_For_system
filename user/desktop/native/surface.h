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
/* The width in pixels that label() needs to show this text complete on one row
 * at the size label() would draw it with on this surface. Panels that must fit
 * their text measure it with the face that draws it. */
int surface_text_width(struct surface *s, int size, const char *text);
/* The room a row of text takes in the frame's own coordinates (1440 across):
 * what label() needs to show it whole on one row on this surface, and never
 * less than the room it was given -- a row that fits in Chinese keeps its
 * size there and grows only where the words of the English tier run past
 * it. */
int surface_text_room(struct surface *s, int size, int room, const char *text);

/* A dock tooltip: the panel that opens above a hovered icon. Its width follows
 * its text, measured in the pixels of the surface that draws it, so every
 * screen ratio gets the room its own glyphs take; short tips keep the width
 * they have always shown, a text too long even for the cap is the only one the
 * label cuts, and the panel stays above its icon and inside the screen, clear
 * of a line of words the frame keeps on show under the dock. */
enum {
	DOCK_TIP_BEFORE = 12,		/* the air before the text of a tip */
	DOCK_TIP_PAD = DOCK_TIP_BEFORE + 10,	/* and the air behind it */
	DOCK_TIP_MIN = 202,		/* the width the short tips have always shown */
	DOCK_TIP_MAX = 640,		/* past this the label cuts the text with … */
	DOCK_TIP_EDGE = 34,		/* the margin the panel keeps from the screen's right edge */
	DOCK_TIP_HEIGHT = 38,		/* one row of text and its air */
	DOCK_TIP_ABOVE = 48,		/* how far above the icon the panel sits */
	DOCK_TIP_CLEAR = 4,		/* the air a lifted panel keeps under the line it avoids */
};

struct tip_panel {
	int left, top, width;
};

/* A row of drawn words a tip has to keep clear of: the status line the canvas
 * frame keeps under the dock while it is on show, in logical pixels, the right
 * and the bottom one past the ink. Zeroed when the line is blank. */
struct tip_block {
	int left, top, right, bottom;
};

/* The panel for a tip over the icon at x, y: `text` is the width
 * surface_text_width() measured for it, in the pixels of the surface whose
 * width is `surface_width`. The place and width come back in logical pixels.
 * `line` only lifts the panel: a panel that would lie over the ink of those
 * words rises whole above them, a panel they never reach keeps the place it
 * has always drawn at. */
struct tip_panel surface_dock_tip_panel(int x, int y, int text, int surface_width,
					const struct tip_block *line);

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
