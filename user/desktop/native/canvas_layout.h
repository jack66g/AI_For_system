/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_CANVAS_LAYOUT_H
#define AIK_NATIVE_CANVAS_LAYOUT_H
#include <stddef.h>
#include <stdint.h>

enum { CANVAS_TILES = 24, CANVAS_ROWS = 8, CANVAS_TEXT = 256, CANVAS_LAYOUT_BYTES = 16384 };
enum { CANVAS_DRAFT_BYTES = 512, CANVAS_APP_ID_BYTES = 192, CANVAS_WINDOW_PLANS = 5 };
#define CANVAS_DRAFT_FENCE "```aik-canvas"

/* Component grid: cells of 48 logical pixels, 24 columns by 14 rows. Saved
 * layouts keep their own columns and CANVAS_ROWS; the grid places components
 * taken from the personal library. */
enum { CANVAS_GRID_CELL = 48, CANVAS_GRID_COLS = 24, CANVAS_GRID_ROWS = 14,
       CANVAS_GRID_SLOTS = CANVAS_GRID_COLS * CANVAS_GRID_ROWS };

enum { CANVAS_FACTORY = 0, CANVAS_WORK, CANVAS_FOCUS, CANVAS_TEMPLATE_COUNT };

enum canvas_wallpaper { CANVAS_FJORD, CANVAS_BASALT, CANVAS_PLAIN, CANVAS_WALLPAPERS };

enum canvas_value { CANVAS_LITERAL, CANVAS_CLOCK, CANVAS_RAM, CANVAS_DISK, CANVAS_TIMER, CANVAS_APP_FILES, CANVAS_APP_EXTERNAL };

struct canvas_tile {
	int x, y, width, height, accent;
	enum canvas_value value;
	char id[40], title[CANVAS_TEXT], text[CANVAS_TEXT];
	char app_id[CANVAS_APP_ID_BYTES];
};

/* Cells of one component; (col, row) is its top-left cell. */
struct canvas_grid_rect {
	int col, row, w_cells, h_cells;
};

enum canvas_theme { CANVAS_GRAPHITE, CANVAS_LIGHT };
enum canvas_dock { CANVAS_BOTTOM, CANVAS_TOP, CANVAS_DOCK_HIDDEN };
enum canvas_notice { CANVAS_NOTICE_RIGHT, CANVAS_NOTICE_LEFT, CANVAS_NOTICE_HIDDEN };
enum canvas_cursor { CANVAS_CURSOR_CLASSIC, CANVAS_CURSOR_AMBER };
enum canvas_anchor { CANVAS_ANCHOR_CENTER, CANVAS_ANCHOR_LEFT, CANVAS_ANCHOR_RIGHT };
enum canvas_window_size { CANVAS_WINDOW_NORMAL, CANVAS_WINDOW_COMPACT, CANVAS_WINDOW_WIDE };

struct canvas_window_plan {
	char app[CANVAS_APP_ID_BYTES];
	enum canvas_anchor anchor;
	enum canvas_window_size size;
};

enum canvas_section {
	CANVAS_EDIT_WALLPAPER = 1 << 0,
	CANVAS_EDIT_DOCK = 1 << 1,
	CANVAS_EDIT_STYLE = 1 << 2,
	CANVAS_EDIT_ITEMS = 1 << 3,
	CANVAS_EDIT_WINDOWS = 1 << 4,
	CANVAS_EDIT_ALL = (1 << 5) - 1,
};

struct canvas_change {
	int64_t id, revision;
	unsigned sections;
};

struct canvas_diff {
	size_t added, removed, changed;
	int grid, wallpaper, dock, style, windows;
};

struct canvas_layout {
	int columns;
	enum canvas_wallpaper wallpaper;
	int wallpaper_set;
	enum canvas_theme theme;
	enum canvas_dock dock;
	enum canvas_notice notice;
	enum canvas_cursor cursor;
	size_t window_count;
	struct canvas_window_plan windows[CANVAS_WINDOW_PLANS];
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
int canvas_layout_set_appearance(const char *body, const struct canvas_layout *style,
				 char out[CANVAS_LAYOUT_BYTES + 1]);

enum canvas_draft_kind { CANVAS_DRAFT_INVALID = -1, CANVAS_DRAFT_LAYOUT, CANVAS_DRAFT_TIMER_ADD, CANVAS_DRAFT_CHANGE };
enum canvas_draft_kind canvas_draft_read(const char *reply, char body[CANVAS_DRAFT_BYTES + 1],
					struct canvas_layout *out, struct canvas_change *change);
int canvas_layout_project(const char *base, const char *draft, unsigned sections,
			  char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout);
int canvas_layout_replace_tiles(const char *base, const char *draft, char out[CANVAS_LAYOUT_BYTES + 1],
			       struct canvas_layout *layout);
const struct canvas_window_plan *canvas_window_find(const struct canvas_layout *, const char *app);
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

/* Component grid helpers. They are pure: no allocation, no layout access. */
int canvas_grid_valid(const struct canvas_grid_rect *);
/* Snaps a pixel rectangle in component-area coordinates to whole cells: its
 * origin moves to the nearest cell and its size becomes the nearest count of
 * cells, at least one. The result may lie outside the grid until
 * canvas_grid_clip() narrows it. */
struct canvas_grid_rect canvas_grid_snap(int x, int y, int width, int height);
/* Narrows a rectangle to the grid. Returns 0 and empties it when no cell remains. */
int canvas_grid_clip(struct canvas_grid_rect *);
int canvas_grid_overlaps(const struct canvas_grid_rect *, const struct canvas_grid_rect *);
/* Whether a valid rectangle shares a cell with any placed rectangle. */
int canvas_grid_collides(const struct canvas_grid_rect *occupied, size_t count,
			 const struct canvas_grid_rect *);
/* Finds the first free position, in reading order, for a w_cells by h_cells
 * rectangle. Returns 0 when none fits. */
int canvas_grid_find_slot(const struct canvas_grid_rect *occupied, size_t count, int w_cells, int h_cells,
			  struct canvas_grid_rect *out);
#endif
