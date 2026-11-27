/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_CANVAS_LAYOUT_H
#define AIK_NATIVE_CANVAS_LAYOUT_H
#include <stddef.h>

enum { CANVAS_TILES = 24, CANVAS_ROWS = 8, CANVAS_TEXT = 256, CANVAS_LAYOUT_BYTES = 16384 };
enum { CANVAS_DRAFT_BYTES = 512 };
#define CANVAS_DRAFT_FENCE "```aik-canvas"

enum { CANVAS_FACTORY = 0, CANVAS_WORK, CANVAS_FOCUS, CANVAS_TEMPLATE_COUNT };

enum canvas_value { CANVAS_LITERAL, CANVAS_CLOCK, CANVAS_RAM, CANVAS_DISK, CANVAS_APP_FILES };

struct canvas_tile {
	int x, y, width, height, accent;
	enum canvas_value value;
	char id[40], title[CANVAS_TEXT], text[CANVAS_TEXT];
};

struct canvas_diff {
	size_t added, removed, changed;
	int grid;
};

struct canvas_layout {
	int columns;
	size_t count;
	struct canvas_tile tiles[CANVAS_TILES];
};

const char *canvas_template_title(size_t index);
const char *canvas_template_body(size_t index);
int canvas_text_valid(const char *text, size_t capacity);
int canvas_layout_read(const char *body, size_t size, struct canvas_layout *out);

int canvas_draft_read(const char *reply, char body[CANVAS_DRAFT_BYTES + 1], struct canvas_layout *out);
struct canvas_diff canvas_layout_diff(const struct canvas_layout *base, const struct canvas_layout *draft);
#endif
