/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_CANVAS_LAYOUT_H
#define AIK_NATIVE_CANVAS_LAYOUT_H
#include <stddef.h>

enum { CANVAS_TILES = 24, CANVAS_ROWS = 8, CANVAS_TEXT = 256, CANVAS_LAYOUT_BYTES = 16384 };
enum { CANVAS_DRAFT_BYTES = 512, CANVAS_APP_ID_BYTES = 192 };
#define CANVAS_DRAFT_FENCE "```aik-canvas"

enum { CANVAS_FACTORY = 0, CANVAS_WORK, CANVAS_FOCUS, CANVAS_TEMPLATE_COUNT };

enum canvas_wallpaper { CANVAS_FJORD, CANVAS_BASALT, CANVAS_PLAIN, CANVAS_WALLPAPERS };

enum canvas_value { CANVAS_LITERAL, CANVAS_CLOCK, CANVAS_RAM, CANVAS_DISK, CANVAS_TIMER, CANVAS_APP_FILES, CANVAS_APP_EXTERNAL };

struct canvas_tile {
	int x, y, width, height, accent;
	enum canvas_value value;
	char id[40], title[CANVAS_TEXT], text[CANVAS_TEXT];
	char app_id[CANVAS_APP_ID_BYTES];
};

struct canvas_diff {
	size_t added, removed, changed;
	int grid, wallpaper;
};

struct canvas_layout {
	int columns;
	enum canvas_wallpaper wallpaper;
	int wallpaper_set;
	size_t count;
	struct canvas_tile tiles[CANVAS_TILES];
};

enum canvas_pin_result { CANVAS_PIN_OK, CANVAS_PIN_BAD, CANVAS_PIN_EXISTS, CANVAS_PIN_FULL };
enum canvas_edit_result { CANVAS_EDIT_OK, CANVAS_EDIT_BAD, CANVAS_EDIT_BLOCKED, CANVAS_EDIT_SAME };

int canvas_external_app_id(const char *id);
const char *canvas_template_title(size_t index);
const char *canvas_template_body(size_t index);
int canvas_text_valid(const char *text, size_t capacity);
int canvas_layout_read(const char *body, size_t size, struct canvas_layout *out);

const char *canvas_wallpaper_title(enum canvas_wallpaper);
int canvas_layout_set_wallpaper(const char *body, enum canvas_wallpaper, char out[CANVAS_LAYOUT_BYTES + 1]);

enum canvas_draft_kind { CANVAS_DRAFT_INVALID = -1, CANVAS_DRAFT_LAYOUT, CANVAS_DRAFT_TIMER_ADD };
enum canvas_draft_kind canvas_draft_read(const char *reply, char body[CANVAS_DRAFT_BYTES + 1], struct canvas_layout *out);
struct canvas_diff canvas_layout_diff(const struct canvas_layout *base, const struct canvas_layout *draft);
enum canvas_pin_result canvas_layout_pin(const char *body, const char *app, const char *label,
					char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout);
int canvas_layout_has_timer(const struct canvas_layout *);
enum canvas_pin_result canvas_layout_add_timer(const char *body, char out[CANVAS_LAYOUT_BYTES + 1],
					       struct canvas_layout *);
int canvas_layout_remove_timer(const char *body, char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *);
int canvas_tile_is_shortcut(const struct canvas_tile *);
int canvas_shortcut_fits(const struct canvas_layout *, size_t index, int x, int y);
enum canvas_edit_result canvas_layout_edit_shortcut(const char *body, const char *id, int remove, int x, int y,
					       char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *);
int canvas_draft_keeps_registered_apps(const struct canvas_layout *base, const struct canvas_layout *draft);
#endif
