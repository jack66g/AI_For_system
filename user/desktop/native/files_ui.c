/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "files_ui.h"
#include "desktop_lang.h"
#include "wallpaper_pick.h"

/* The eject call's own includes: the window spawns the mount helper with
 * posix_spawn (the same way the desktop's other children are started), and
 * waits for its one answer under a limit. */
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>

/* The test-only hooks (the mount table a test feeds, and the eject call a
 * test records): only a test build asks for them — the factory binary
 * carries neither. */
#ifdef AIK_FILE_BROWSER_TEST
#include "../../../tests/desktop/native/file_browser_test.h"
#endif

#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

/* The window below its title bar, in logical pixels from the window's corner. */
enum {
	FW_WIDTH = 1100, FW_HEIGHT = 714, FW_TITLE = 54,
	FW_TOOLBAR_Y = 58, FW_TOOLBAR_H = 40,
	FW_PATH_Y = 108, FW_PATH_H = 32,
	FW_BODY_Y = 152, FW_PLACE_X = 12, FW_PLACE_W = 168, FW_PLACE_STEP = 44,
	FW_LIST_X = 188, FW_LIST_W = 900, FW_HEADER_H = 30, FW_ROW_H = 40, FW_ROWS = 12,
	FW_STATUS_Y = FW_BODY_Y + FW_HEADER_H + FW_ROWS * FW_ROW_H + 12,
	FW_MENU_W = 248, FW_MENU_ROW = 34, FW_MENU_GAP = 9,
	FW_DIALOG_W = 560, FW_DIALOG_H = 240, FW_BUTTON_W = 124, FW_BUTTON_H = 44,
	/* The words of a dialog's buttons, in the factory tier: 16 logical px
	 * fall to 11 device px on the 1024x768 machine, and there this face
	 * drops the interior strokes of hanzi - on the one button that sets
	 * light ink on the dark fill the lower half of the characters goes
	 * with them, and the word reads as its top half. 19 logical px keeps
	 * the strokes whole there (13 device px); the English words, whose
	 * long ones already fill the button ("Delete forever"), stay at the
	 * size that fits them. */
	FW_DIALOG_LABEL = 19,
	/* The search box's working width: under it the layout gives the box
	 * more room by moving the right row towards the window's edge (as far
	 * as the edge allows), because a box drawn over a button steals that
	 * button's clicks. */
	FW_SEARCH_MIN = 120,
	FW_DEVICE_MAX = 16, FW_DEVICE_ROW = 26, FW_DEVICE_H = 24,
	FW_NAME_W = 470, FW_CLICK_MS = 450,
};

enum {
	PANEL = 0xf6f7f2, INK = 0x24352f, FOCUS = 0xdcebe6, MUTE = 0x485c54, ACCENT = 0x356b5b,
	DIM = 0xa3b2ad, SIDE = 0xecefe8, HOVER = 0xe8eee9, MENU = 0xfbfcf8,
	WARN = 0x924525, SELECTED = 0x1b6e5d, RING = 0x356b5b, IDLE = 0xb9c9c3, SHADOW = 0xd5ddd8,
	BLANK = 0xf2f4ef, RULE = 0xd9e2dc, THUMB = 0x9fb5ae,
};

/* The toolbar, from the left. The x and width are the layout a word that
 * fits its slot keeps; a wider word takes a wider button, and the row closes
 * up again around the search box (see toolbar_layout). */
static const struct { int x, width; const char *label; } tools[TOOL_COUNT] = {
	[TOOL_BACK] = { 14, 44, NULL }, [TOOL_FORWARD] = { 62, 44, NULL }, [TOOL_UP] = { 110, 44, NULL },
	[TOOL_NEW] = { 174, 128, "新建文件夹" }, [TOOL_COPY] = { 310, 56, "复制" }, [TOOL_CUT] = { 374, 56, "剪切" },
	[TOOL_PASTE] = { 438, 56, "粘贴" }, [TOOL_DELETE] = { 502, 56, "删除" }, [TOOL_EJECT] = { 566, 56, "弹出" },
	[TOOL_USE] = { 174, 128, "设为壁纸" },
	/* The search box takes what the row leaves between the eject tool and
	 * the sort tool (see toolbar_layout); the table holds the factory
	 * tier's place, which a click before the first draw falls back to. */
	[TOOL_SEARCH] = { 638, 220, NULL }, [TOOL_SORT] = { 866, 60, "排序" }, [TOOL_REFRESH] = { 932, 56, "刷新" },
	[TOOL_HIDDEN] = { 994, 94, "隐藏文件" },
};

static struct files_rect rect(int x, int y, int width, int height)
{
	return (struct files_rect){ x, y, width, height };
}

static int inside(struct files_rect r, int x, int y)
{
	return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

/* The rect of a tool as the window drew it last; before the first draw, the
   fixed table's place (the tests that click without a surface). */
static struct files_rect tool_rect(const struct files_ui *view, int tool)
{
	if (view && view->tool_rects[tool].width > 0)
		return view->tool_rects[tool];
	return rect(tools[tool].x, FW_TOOLBAR_Y, tools[tool].width, FW_TOOLBAR_H);
}

static struct files_rect search_rect(const struct files_ui *view)
{
	struct files_rect box = tool_rect(view, TOOL_SEARCH);

	return rect(box.x + 2, FW_TOOLBAR_Y + 2, box.width - 4, FW_TOOLBAR_H - 4);
}

static struct files_rect place_rect(int place)
{
	return rect(FW_PLACE_X + 6, 180 + place * FW_PLACE_STEP, FW_PLACE_W - 12, 38);
}

static struct files_rect list_rect(void)
{
	return rect(FW_LIST_X, FW_BODY_Y, FW_LIST_W, FW_HEADER_H + FW_ROWS * FW_ROW_H);
}

static struct files_rect row_rect(int row)
{
	return rect(FW_LIST_X + 6, FW_BODY_Y + FW_HEADER_H + row * FW_ROW_H + 2, FW_LIST_W - 18, FW_ROW_H - 4);
}

/* -------------------------------------------------------------------------
 * Painting: the surface and the window's corner
 * ------------------------------------------------------------------------- */

struct paint { struct surface *s; int x, y; };

static void fill(const struct paint *p, struct files_rect r, int radius, uint32_t color)
{
	struct surface *s = p->s;
	int left = (p->x + r.x) * s->width / DESKTOP_WIDTH, top = (p->y + r.y) * s->height / DESKTOP_HEIGHT;

	box(s, left, top, (p->x + r.x + r.width) * s->width / DESKTOP_WIDTH - left,
	    (p->y + r.y + r.height) * s->height / DESKTOP_HEIGHT - top,
	    radius * s->width / DESKTOP_WIDTH, color);
}

static void lines(const struct paint *p, int x, int y, int width, int size, int count, uint32_t color, const char *value)
{
	int pixels = size * p->s->width / DESKTOP_WIDTH;

	label(p->s, (p->x + x) * p->s->width / DESKTOP_WIDTH, (p->y + y) * p->s->height / DESKTOP_HEIGHT,
	      width * p->s->width / DESKTOP_WIDTH, pixels < 1 ? 1 : pixels, count, color, value);
}

static void text(const struct paint *p, int x, int y, int width, int size, uint32_t color, const char *value)
{
	lines(p, x, y, width, size, 1, color, value);
}

/* The width of a line of text, in logical pixels. */
static int measure(const struct paint *p, int size, const char *value)
{
	int pixels = size * p->s->width / DESKTOP_WIDTH;

	return (int)((int64_t)files_text_width(p->s, pixels < 1 ? 1 : pixels, value, 0, strlen(value)) *
		     DESKTOP_WIDTH / (p->s->width ? p->s->width : 1));
}

/* The room on one row that label() needs to show `value` whole here: the
 * width of the text itself plus the glyph of room it keeps behind the text
 * for the ellipsis it would draw otherwise -- a room the last glyph covers
 * by itself when it is as wide as that (a CJK glyph is, an ASCII one is
 * not), so the width alone is what fits there. In logical pixels. */
static int label_room(const struct paint *p, int size, const char *value)
{
	size_t len = strlen(value), at = len;
	int pixels = size * p->s->width / DESKTOP_WIDTH;
	int whole, prev, last, width;

	if (pixels < 1)
		pixels = 1;
	whole = files_text_width(p->s, pixels, value, 0, len);
	width = (int)((int64_t)whole * DESKTOP_WIDTH / (p->s->width ? p->s->width : 1));
	if (!len)
		return width;
	--at;		/* the last byte belongs to the last rune */
	while (at > 0 && ((unsigned char)value[at] & 0xC0) == 0x80)
		--at;	/* back to that rune's first byte */
	prev = files_text_width(p->s, pixels, value, 0, at);
	last = whole - prev;
	return width + (size > last ? size - last : 0);
}

static void text_right(const struct paint *p, int right, int y, int size, uint32_t color, const char *value)
{
	int width = measure(p, size, value);

	/* The room is a glyph wider than the text: label() keeps that much for
	 * an ellipsis and gives it up only when the text does not fit. */
	text(p, right - width - 2, y, width + size + 2, size, color, value);
}

static int absolute(int value)
{
	return value < 0 ? -value : value;
}

/* A stroke of the colour, in the manner of the dock's icons: round ends and
 * a width given in logical pixels. */
static void stroke(const struct paint *p, int x0, int y0, int x1, int y1, int width, uint32_t color)
{
	struct surface *s = p->s;
	int ax = (p->x + x0) * s->width / DESKTOP_WIDTH, ay = (p->y + y0) * s->height / DESKTOP_HEIGHT;
	int bx = (p->x + x1) * s->width / DESKTOP_WIDTH, by = (p->y + y1) * s->height / DESKTOP_HEIGHT;
	int radius = width * s->width / DESKTOP_WIDTH / 2;
	int travel = absolute(bx - ax) > absolute(by - ay) ? absolute(bx - ax) : absolute(by - ay);
	int steps = travel * 2 + 1;

	if (radius < 1)
		radius = 1;
	for (int i = 0; i <= steps; ++i)
		/* A dot of two pixels has no corner to round off: as a rounded
		 * box, nothing of it would remain. */
		box(s, ax + (bx - ax) * i / steps - radius, ay + (by - ay) * i / steps - radius,
		    2 * radius, 2 * radius, radius > 1 ? radius : 0, color);
}

/* A filled disc; a ring of `color` when `inner` is above zero. */
static void disc(const struct paint *p, int cx, int cy, int outer, int inner, uint32_t color, uint32_t paper)
{
	struct surface *s = p->s;
	int x = (p->x + cx) * s->width / DESKTOP_WIDTH, y = (p->y + cy) * s->height / DESKTOP_HEIGHT;
	int a = outer * s->width / DESKTOP_WIDTH, b = inner * s->width / DESKTOP_WIDTH;

	if (a < 2)
		a = 2;
	box(s, x - a / 2, y - a / 2, a, a, a / 2, color);
	if (inner > 0) {
		if (b < 1)
			b = 1;
		box(s, x - b / 2, y - b / 2, b, b, b / 2, paper);
	}
}

/* A rounded outline `unit` thick: the shape in `color`, its inside back in `paper`. */
static void outline(const struct paint *p, int x, int y, int width, int height, int radius, int unit,
		    uint32_t color, uint32_t paper)
{
	fill(p, rect(x, y, width, height), radius, color);
	if (width > 2 * unit && height > 2 * unit)
		fill(p, rect(x + unit, y + unit, width - 2 * unit, height - 2 * unit),
		     radius > unit ? radius - unit : 0, paper);
}

enum files_glyph { GLYPH_BACK, GLYPH_FORWARD, GLYPH_UP, GLYPH_DOWN, GLYPH_FOLDER, GLYPH_NEW, GLYPH_COPY, GLYPH_CUT,
		   GLYPH_PASTE, GLYPH_TRASH, GLYPH_SORT, GLYPH_REFRESH, GLYPH_SEARCH, GLYPH_PICTURE, GLYPH_HOME,
		   GLYPH_DOWNLOAD, GLYPH_DEVICE, GLYPH_FILE, GLYPH_CHECK, GLYPH_EJECT };

/* Line icons of the original 24-unit box. `paper` is the colour behind the
 * icon: it clears the inside of an outline. */
static void glyph(const struct paint *p, int kind, int x, int y, int size, uint32_t color, uint32_t paper)
{
	const int t = 2 * size / 24 < 2 ? 2 : 2 * size / 24;
#define X(v) (x + (v) * size / 24)
#define Y(v) (y + (v) * size / 24)
#define U(v) ((v) * size / 24)
	switch (kind) {
	case GLYPH_BACK:
		stroke(p, X(20), Y(12), X(5), Y(12), t, color);
		stroke(p, X(10), Y(6), X(4), Y(12), t, color);
		stroke(p, X(10), Y(18), X(4), Y(12), t, color);
		break;
	case GLYPH_FORWARD:
		stroke(p, X(4), Y(12), X(19), Y(12), t, color);
		stroke(p, X(14), Y(6), X(20), Y(12), t, color);
		stroke(p, X(14), Y(18), X(20), Y(12), t, color);
		break;
	case GLYPH_UP:
		stroke(p, X(12), Y(20), X(12), Y(5), t, color);
		stroke(p, X(6), Y(10), X(12), Y(4), t, color);
		stroke(p, X(18), Y(10), X(12), Y(4), t, color);
		break;
	case GLYPH_DOWN:
		stroke(p, X(12), Y(4), X(12), Y(19), t, color);
		stroke(p, X(6), Y(14), X(12), Y(20), t, color);
		stroke(p, X(18), Y(14), X(12), Y(20), t, color);
		break;
	case GLYPH_FOLDER:
		outline(p, X(2), Y(7), U(20), U(14), U(3), t, color, paper);
		fill(p, rect(X(2), Y(4), U(8), U(4)), U(2), color);
		break;
	case GLYPH_NEW:
		outline(p, X(2), Y(9), U(17), U(13), U(3), t, color, paper);
		stroke(p, X(19), Y(1), X(19), Y(8), t, color);
		stroke(p, X(15), Y(4), X(23), Y(4), t, color);
		break;
	case GLYPH_COPY:
		outline(p, X(8), Y(3), U(13), U(15), U(2), t, color, paper);
		outline(p, X(3), Y(7), U(13), U(14), U(2), t, color, paper);
		break;
	case GLYPH_CUT:
		stroke(p, X(7), Y(3), X(18), Y(16), t, color);
		stroke(p, X(17), Y(3), X(6), Y(16), t, color);
		disc(p, X(5), Y(19), U(7), U(3), color, paper);
		disc(p, X(19), Y(19), U(7), U(3), color, paper);
		break;
	case GLYPH_PASTE:
		outline(p, X(5), Y(5), U(14), U(17), U(3), t, color, paper);
		fill(p, rect(X(9), Y(2), U(6), U(5)), U(2), color);
		stroke(p, X(9), Y(12), X(15), Y(12), t, color);
		stroke(p, X(9), Y(16), X(15), Y(16), t, color);
		break;
	case GLYPH_TRASH:
		stroke(p, X(4), Y(7), X(20), Y(7), t, color);
		stroke(p, X(10), Y(4), X(14), Y(4), t, color);
		outline(p, X(6), Y(8), U(12), U(13), U(2), t, color, paper);
		stroke(p, X(10), Y(11), X(10), Y(18), t, color);
		stroke(p, X(14), Y(11), X(14), Y(18), t, color);
		break;
	case GLYPH_SORT:
		stroke(p, X(4), Y(7), X(17), Y(7), t, color);
		stroke(p, X(4), Y(12), X(13), Y(12), t, color);
		stroke(p, X(4), Y(17), X(9), Y(17), t, color);
		stroke(p, X(19), Y(5), X(19), Y(19), t, color);
		stroke(p, X(15), Y(15), X(19), Y(20), t, color);
		break;
	case GLYPH_REFRESH:
		disc(p, X(12), Y(12), U(17), U(12), color, paper);
		fill(p, rect(X(13), Y(3), U(10), U(5)), 0, paper);
		stroke(p, X(16), Y(2), X(20), Y(6), t, color);
		stroke(p, X(20), Y(6), X(22), Y(1), t, color);
		break;
	case GLYPH_SEARCH:
		disc(p, X(10), Y(10), U(14), U(10), color, paper);
		stroke(p, X(15), Y(15), X(21), Y(21), t, color);
		break;
	case GLYPH_PICTURE:
		outline(p, X(3), Y(4), U(18), U(16), U(2), t, color, paper);
		disc(p, X(8), Y(9), U(4), 0, color, paper);
		stroke(p, X(5), Y(17), X(11), Y(11), t, color);
		stroke(p, X(11), Y(11), X(15), Y(15), t, color);
		stroke(p, X(15), Y(15), X(20), Y(11), t, color);
		break;
	case GLYPH_HOME:
		stroke(p, X(3), Y(12), X(12), Y(4), t, color);
		stroke(p, X(12), Y(4), X(21), Y(12), t, color);
		outline(p, X(6), Y(11), U(12), U(10), U(1), t, color, paper);
		break;
	case GLYPH_DOWNLOAD:
		outline(p, X(3), Y(13), U(18), U(8), U(2), t, color, paper);
		stroke(p, X(12), Y(3), X(12), Y(13), t, color);
		stroke(p, X(7), Y(9), X(12), Y(14), t, color);
		stroke(p, X(17), Y(9), X(12), Y(14), t, color);
		break;
	case GLYPH_DEVICE:
		outline(p, X(3), Y(4), U(18), U(12), U(2), t, color, paper);
		stroke(p, X(12), Y(16), X(12), Y(20), t, color);
		stroke(p, X(8), Y(20), X(16), Y(20), t, color);
		break;
	case GLYPH_FILE:
		outline(p, X(6), Y(3), U(12), U(18), U(2), t, color, paper);
		stroke(p, X(9), Y(10), X(15), Y(10), t, color);
		stroke(p, X(9), Y(14), X(15), Y(14), t, color);
		break;
	case GLYPH_CHECK:
		stroke(p, X(5), Y(12), X(10), Y(17), t, color);
		stroke(p, X(10), Y(17), X(19), Y(6), t, color);
		break;
	case GLYPH_EJECT:
		/* The tray with the triangle rising out of it. */
		stroke(p, X(12), Y(4), X(5), Y(12), t, color);
		stroke(p, X(5), Y(12), X(19), Y(12), t, color);
		stroke(p, X(19), Y(12), X(12), Y(4), t, color);
		stroke(p, X(5), Y(18), X(19), Y(18), t, color);
		break;
	default:
		break;
	}
#undef X
#undef Y
#undef U
}

/* A button: an icon, or an icon with a label, or a label alone. */
static void button(const struct paint *p, struct files_rect r, const char *label, int kind, int enabled,
		   int active, int primary)
{
	uint32_t colour = primary ? ACCENT : active ? FOCUS : HOVER;
	uint32_t ink = !enabled ? DIM : primary ? BLANK : active ? ACCENT : INK;
	uint32_t behind = enabled ? colour : PANEL;
	/* The solid button's word is light ink on the dark fill: at 11 device
	 * px on the machine's small screen the thin strokes of hanzi drop
	 * below visibility - the same loss the dialog's buttons had - so the
	 * factory tier takes the size whose strokes keep whole. The English
	 * words show no such loss at their size and keep the size that fits
	 * them. */
	int label_size = primary && !desktop_lang_is_en() ? FW_DIALOG_LABEL : 16;

	if (enabled)
		fill(p, r, 8, colour);
	if (label) {
		if (kind >= 0) {
			glyph(p, kind, r.x + 10, r.y + (r.height - 22) / 2, 22, ink, behind);
			text(p, r.x + 40, r.y + (r.height - label_size) / 2, r.width - 48, label_size, ink, label);
		} else {
			text(p, r.x + 10, r.y + (r.height - label_size) / 2, r.width - 20, label_size, ink, label);
		}
	} else if (kind >= 0) {
		glyph(p, kind, r.x + (r.width - 22) / 2, r.y + (r.height - 22) / 2, 22, ink, behind);
	}
}

/* -------------------------------------------------------------------------
 * State
 * ------------------------------------------------------------------------- */

static int focused(const struct files_ui *view)
{
	const struct file_browser *b = &view->browser;

	return b->total_count ? (int)(b->offset + b->selected) : -1;
}

/* How many entries the next operation takes: the selection, or the entry
 * under the keyboard focus when nothing is selected. */
static size_t targets(const struct files_ui *view)
{
	size_t selected = file_browser_selected_count(&view->browser);

	return selected ? selected : (view->browser.total_count ? 1 : 0);
}

/* The name of entry `at` of those targets. */
static const char *target_name(const struct files_ui *view, size_t at)
{
	const struct file_browser *b = &view->browser;
	const struct file_entry *entry;
	size_t seen = 0;

	if (!file_browser_selected_count(b)) {
		entry = at ? NULL : file_browser_entry(b, (size_t)(focused(view) < 0 ? 0 : focused(view)));
		return entry ? entry->name : NULL;
	}
	for (size_t i = 0; i < b->total_count; ++i) {
		entry = file_browser_entry(b, i);
		if (entry && file_browser_is_selected(b, i) && seen++ == at)
			return entry->name;
	}
	return NULL;
}

/* Scrolls the list so the row of entry `index` is shown. Returns 1 when it moved. */
static int shown(struct files_ui *view, int index)
{
	if (index < 0)
		return 0;
	if (index < (int)view->scroll) {
		view->scroll = (size_t)index;
		return 1;
	}
	if (index >= (int)view->scroll + FW_ROWS) {
		view->scroll = (size_t)index - FW_ROWS + 1;
		return 1;
	}
	return 0;
}

void files_ui_settle(struct files_ui *view)
{
	size_t total = view->browser.total_count;

	/* The engine empties the search of its own when the folder changes, and
	 * the search box's buffer is the engine's: the box follows it. */
	files_text_resync(&view->search_box);
	if (view->scroll + FW_ROWS > total)
		view->scroll = total > FW_ROWS ? total - FW_ROWS : 0;
	(void)shown(view, focused(view));
}

static int64_t now_ms(void)
{
	struct timespec now;

	return clock_gettime(CLOCK_MONOTONIC, &now) ? 0 : (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static const char *base_name(const char *path)
{
	const char *slash = strrchr(path, '/');

	return slash ? slash + 1 : path;
}

static void size_text(char *out, size_t size, uintmax_t bytes)
{
	static const char *const units[] = { "B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB" };
	double value = (double)bytes;
	size_t unit = 0;

	while (value >= 1024 && unit + 1 < sizeof(units) / sizeof(units[0])) {
		value /= 1024;
		++unit;
	}
	if (unit)
		snprintf(out, size, "%.1f %s", value, units[unit]);
	else
		snprintf(out, size, "%ju B", bytes);
}

/* The text into a buffer of the window's own: when it does not fit, the end
 * is left out on the edge of a whole character and "…" says so. */
static void copy_short(char *out, size_t cap, const char *value)
{
	size_t length = strlen(value), keep;

	if (length < cap) {
		memcpy(out, value, length + 1);
		return;
	}
	if (cap < 5) {
		if (cap)
			out[0] = '\0';
		return;
	}
	keep = cap - 4;
	while (keep && ((unsigned char)value[keep] & 0xc0) == 0x80)
		--keep;
	memcpy(out, value, keep);
	memcpy(out + keep, "…", 4);
}

static void say(struct files_ui *view, int error, const char *format, ...)
{
	va_list ap;

	va_start(ap, format);
	vsnprintf(view->message, sizeof(view->message), format, ap);
	va_end(ap);
	view->message_error = error;
}

/* What an errno means to the person at the desk. */
const char *files_ui_errno_text(int err)
{
	switch (err) {
	case EACCES: return L_("没有权限访问");
	case EPERM: return L_("系统不允许这样做");
	case ENOENT: return L_("它已经不在原来的位置");
	case ENAMETOOLONG: return L_("名字太长");
	case EEXIST: return L_("已经有同名的项目");
	case ENOTDIR: return L_("它不是文件夹");
	case EISDIR: return L_("它是一个文件夹");
	case ENOTEMPTY: return L_("文件夹不是空的");
	case EBUSY: return L_("它正被使用");
	case EROFS: return L_("所在的文件系统是只读的");
	case ENOSPC: return L_("存储空间已满");
	case EDQUOT: return L_("超过了磁盘配额");
	case EXDEV: return L_("不能跨设备移动");
	case ELOOP: return L_("链接层级太深");
	case ESTALE: return L_("项目已经变化，请刷新");
	case EINVAL: return L_("这个名字或操作无效");
	case ENOMEM: return L_("内存不足");
	case EIO: return L_("读写时出错");
	case ENOTSUP: return L_("不支持这种操作");
	case ETXTBSY: return L_("文件正被执行");
	case EMFILE: case ENFILE: return L_("打开的文件太多");
	case EAGAIN: return L_("请稍后再试");
	default: return L_("操作没有完成");
	}
}

/* The engine's last error as one Chinese sentence: what was tried, why it
 * failed and which entry, never the number of the error. The engine words
 * its errors as "操作失败: 路径 (原因, errno=N)"; the operation is kept, the
 * rest is said in Chinese. */
void files_ui_engine_error(struct files_ui *view, const char *fallback, const struct file_op_result *result)
{
	const struct file_browser *b = &view->browser;
	const char *message = file_browser_last_error(b), *path = file_browser_last_error_path(b);
	const char *colon = strchr(message, ':'), *what = fallback;
	char operation[96], subject[NAME_MAX + 12];
	size_t length = colon && colon > message ? (size_t)(colon - message) : 0;
	int err = file_browser_last_errno(b);

	if (!err && result)
		err = result->err_no;
	if (length) {
		if (length >= sizeof(operation))
			length = sizeof(operation) - 1;
		memcpy(operation, message, length);
		operation[length] = '\0';
		what = operation;
	}
	subject[0] = '\0';
	if (path && path[0] && strcmp(path, b->current_path))
		snprintf(subject, sizeof(subject), L_("「%s」"), base_name(path));
	if (result && result->failed > 1)
		say(view, 1, L_("有 %zu 项没有完成。%s：%s%s。"), result->failed, what, files_ui_errno_text(err), subject);
	else
		say(view, 1, L_("%s：%s%s。"), what, files_ui_errno_text(err), subject);
}

/* The first crumb: the name of the place the path starts from. */
static void root_label(const struct files_ui *view, char *out, size_t cap)
{
	const struct file_browser *b = &view->browser;
	struct file_place_info info;
	const char *base;

	if (b->depth == 1 && b->active_place >= 0 &&
	    file_browser_place_info(b, (enum file_place)b->active_place, &info) == 0) {
		snprintf(out, cap, "%s", info.label);
		return;
	}
	if (!strcmp(b->root_path, "/")) {
		snprintf(out, cap, "/");
		return;
	}
	if (b->home_path[0] && !strcmp(b->root_path, b->home_path)) {
		snprintf(out, cap, "%s", L_("主目录"));
		return;
	}
	if (view->root[0] && !strcmp(b->root_path, view->root)) {
		snprintf(out, cap, "%s", view->rooted ? L_("工作目录") : L_("主目录"));
		return;
	}
	base = strrchr(b->root_path, '/');
	copy_short(out, cap, base ? base + 1 : b->root_path);
}

static struct files_rect dialog_button_rect(const struct files_ui *view, int item);

static int dialog_count(const struct files_ui *view)
{
	if (view->dialog == FILES_DIALOG_NONE)
		return 0;
	if (view->dialog == FILES_DIALOG_MERGE)
		return 3;
	if (view->dialog == FILES_DIALOG_EJECT_BUSY)
		return 1;
	/* A question whose every answer keeps the destination — the merge's
	 * question about a name a folder holds, and the paste, rename and
	 * restore questions about a file meeting a folder — has no 替换: a
	 * file never replaces a folder. */
	if (view->dialog == FILES_DIALOG_MERGE_ASK || view->dialog == FILES_DIALOG_PASTE ||
	    view->dialog == FILES_DIALOG_RENAME || view->dialog == FILES_DIALOG_RESTORE)
		return view->dialog_no_replace ? 3 : 4;
	return view->dialog == FILES_DIALOG_DELETE || view->dialog == FILES_DIALOG_EMPTY ? 2 : 4;
}

static const char *dialog_label(const struct files_ui *view, int item)
{
	static const char *const conflict[] = { "替换", "跳过", "自动重命名", "取消" };
	static const char *const merge[] = { "合并", "替换", "取消" };
	static const char *const keep[] = { "跳过", "自动重命名", "取消" };

	if (view->dialog == FILES_DIALOG_EJECT_BUSY)
		return item == 0 ? L_("好") : "";
	if (view->dialog == FILES_DIALOG_DELETE)
		return item ? L_("取消") : L_("彻底删除");
	if (view->dialog == FILES_DIALOG_EMPTY)
		return item ? L_("取消") : L_("清空回收站");
	if (view->dialog == FILES_DIALOG_MERGE)
		return item >= 0 && item < 3 ? merge[item] : "";
	if (view->dialog_no_replace &&
	    (view->dialog == FILES_DIALOG_MERGE_ASK || view->dialog == FILES_DIALOG_PASTE ||
	     view->dialog == FILES_DIALOG_RENAME || view->dialog == FILES_DIALOG_RESTORE))
		return item >= 0 && item < 3 ? keep[item] : "";
	return item >= 0 && item < 4 ? conflict[item] : "";
}

/* -------------------------------------------------------------------------
 * Actions
 * ------------------------------------------------------------------------- */

static enum files_ui_result enter(struct files_ui *view, const struct files_ui_host host, int index);
static void paste_apply(struct files_ui *view, enum file_conflict_policy policy);
static void rename_apply(struct files_ui *view, enum file_conflict_policy policy);
static void restore_apply(struct files_ui *view, enum file_conflict_policy policy);
static enum files_ui_result act(struct files_ui *view, const struct files_ui_host host, enum files_action action);
static void new_folder(struct files_ui *view);
static void rename_start(struct files_ui *view);
static void ask_delete(struct files_ui *view);

static void dialog_open(struct files_ui *view, enum files_ui_dialog dialog, const char *name, size_t count)
{
	view->dialog = dialog;
	snprintf(view->dialog_name, sizeof(view->dialog_name), "%s", name ? name : "");
	view->dialog_count = count;
	view->dialog_path[0] = '\0';
	view->dialog_reason[0] = '\0';
	view->dialog_mismatch = 0;
	/* A question that destroys starts on 取消; one about a name starts on
	 * 自动重命名; the merge starts on 合并, and a question whose answers
	 * all keep the destination starts on 跳过, the answer that goes on. */
	view->dialog_item = dialog_count(view) - 1;
	if (dialog_count(view) == 4)
		view->dialog_item = 2;
	if (dialog == FILES_DIALOG_MERGE)
		view->dialog_item = 0;
	if (view->dialog_no_replace && dialog_count(view) == 3)
		view->dialog_item = 0;
	view->focus = FILES_FOCUS_DIALOG;
}

/* After the engine moved elsewhere: report a failure, else follow the listing. */
static void moved(struct files_ui *view, int rc, const char *what)
{
	if (rc != 0)
		files_ui_engine_error(view, what, NULL);
	files_ui_settle(view);
}

static void up(struct files_ui *view)
{
	if (!file_browser_can_up(&view->browser))
		return;
	moved(view, file_browser_up(&view->browser), L_("回到上一级失败"));
}

static void move(struct files_ui *view, int step, int shift)
{
	struct file_browser *b = &view->browser;
	int index = focused(view), target;

	if (index < 0)
		return;
	target = index + step;
	if (target < 0)
		target = 0;
	if (target >= (int)b->total_count)
		target = (int)b->total_count - 1;
	(void)(shift ? file_browser_select_to(b, (size_t)target) : file_browser_select_single(b, (size_t)target));
	(void)shown(view, target);
}

static void pick(struct files_ui *view, int index, int shift)
{
	struct file_browser *b = &view->browser;

	if (index < 0 || index >= (int)b->total_count)
		return;
	(void)(shift ? file_browser_select_to(b, (size_t)index) : file_browser_select_single(b, (size_t)index));
	(void)shown(view, index);
}

static void select_row(struct files_ui *view, int index, int ctrl, int shift)
{
	struct file_browser *b = &view->browser;

	if (index < 0) {
		file_browser_select_clear(b);
		return;
	}
	/* Ctrl+Shift is the range ADD of the GTK habit: from the anchor to the
	 * row, joining what is selected already. Ctrl alone toggles the row,
	 * Shift alone replaces with the range, plain clicks pick one. */
	(void)(ctrl && shift ? file_browser_select_range_add(b, (size_t)index) :
	       ctrl ? file_browser_select_toggle(b, (size_t)index) :
	       shift ? file_browser_select_to(b, (size_t)index) : file_browser_select_single(b, (size_t)index));
	(void)shown(view, index);
}

static enum files_ui_result choose(struct files_ui *view, const struct files_ui_host host, const struct file_entry *entry)
{
	char path[PATH_MAX], reason[256];

	if (snprintf(path, sizeof(path), "%s/%s", file_browser_path(&view->browser), entry->name) >= (int)sizeof(path)) {
		say(view, 1, L_("这张图片的路径太长。"));
		return FILES_UI_HANDLED;
	}
	if (wallpaper_pick_choose(host.ui, path, reason, sizeof(reason)) != 0) {
		say(view, 1, "%s", reason);
		return FILES_UI_HANDLED;
	}
	return FILES_UI_CLOSE;
}

/* Enter on an entry: a folder is entered, a picture is chosen in the picker,
 * any other file is described in the status line. */
static enum files_ui_result enter(struct files_ui *view, const struct files_ui_host host, int index)
{
	const struct file_entry *entry = index >= 0 ? file_browser_entry(&view->browser, (size_t)index) : NULL;
	char size[32], when[48];
	struct tm local;

	if (!entry)
		return FILES_UI_HANDLED;
	if (S_ISDIR(entry->info.st_mode)) {
		if (file_browser_open_entry(&view->browser, (size_t)index) != 0)
			files_ui_engine_error(view, L_("打开文件夹失败"), NULL);
		else
			view->entered = 1;
		files_ui_settle(view);
		return FILES_UI_HANDLED;
	}
	if (view->wallpaper)
		return choose(view, host, entry);
	size_text(size, sizeof(size), (uintmax_t)entry->info.st_size);
	if (!localtime_r(&entry->info.st_mtime, &local) || !strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &local))
		snprintf(when, sizeof(when), "%s", L_("时间未知"));
	say(view, 0, L_("「%s」是文件：%s，修改于 %s。"), entry->name, size, when);
	return FILES_UI_HANDLED;
}

static void refresh(struct files_ui *view)
{
	if (file_browser_refresh(&view->browser) != 0)
		files_ui_engine_error(view, L_("刷新失败"), NULL);
	else if (view->message_error)
		view->message[0] = '\0';
	files_ui_settle(view);
}

static void hidden(struct files_ui *view)
{
	(void)file_browser_set_show_hidden(&view->browser, !view->browser.show_hidden);
	refresh(view);
}

/* The column is sorted by; the same column again turns the order around. */
static void sort(struct files_ui *view, enum file_sort_field field)
{
	struct file_browser *b = &view->browser;
	int descending = b->sort_field == field ? !b->sort_desc : 0;

	file_browser_set_sort(b, field, descending, b->dirs_first);
	say(view, 0, L_("已按%s%s。"), field == FILE_SORT_NAME ? L_("名称") : field == FILE_SORT_SIZE ? L_("大小") : L_("修改时间"),
	    descending ? L_("降序排列") : L_("升序排列"));
	files_ui_settle(view);
}

static void resort(struct files_ui *view, int descending, int dirs_first)
{
	struct file_browser *b = &view->browser;

	file_browser_set_sort(b, b->sort_field, descending, dirs_first);
	files_ui_settle(view);
}

static void copy_out(struct files_ui *view, int cut)
{
	struct file_browser *b = &view->browser;

	if (!targets(view))
		return;
	if ((cut ? file_browser_clipboard_cut(b) : file_browser_clipboard_copy(b)) != 0)
		files_ui_engine_error(view, cut ? L_("剪切失败") : L_("复制失败"), NULL);
	else
		say(view, 0, cut ? LN_("已剪切 %zu 项，粘贴时会把它们移动过去。", (long)file_browser_clipboard_count(b)) :
		       LN_("已复制 %zu 项。", (long)file_browser_clipboard_count(b)), file_browser_clipboard_count(b));
}

static void paste(struct files_ui *view)
{
	struct file_browser *b = &view->browser;
	char first[NAME_MAX + 1];
	size_t conflicts;

	/* A new paste counts its own work; what an earlier one moved before
	   it stopped to ask is over. */
	view->paste_done_moved = 0;
	view->paste_done_skipped = 0;
	view->paste_done_replaced = 0;
	if (!file_browser_clipboard_count(b)) {
		say(view, 1, L_("剪贴板是空的：先复制或剪切一些项目。"));
		return;
	}
	if (b->in_trash) {
		say(view, 1, L_("回收站里不能粘贴；要把项目放回原处，请用「还原」。"));
		return;
	}
	conflicts = file_browser_paste_conflicts(b, first);
	if (conflicts) {
		char folder[NAME_MAX + 1];
		char file_on_folder[NAME_MAX + 1];
		size_t folders;

		/* A move or a copy onto a same-name folder asks the same
		 * question: pour it in (asking about the files met on the
		 * way), swap the old folder out whole, or leave everything
		 * be. The question counts the folder pairs alone — an entry
		 * meeting a plain file is the file question the merge asks on
		 * its way. */
		folders = file_browser_paste_folder_conflict(b, folder);
		if (folders > 0) {
			view->paste_merge = 1;
			dialog_open(view, FILES_DIALOG_MERGE, folder, folders);
			return;
		}
		/* When every conflict of the paste is a plain file meeting a
		 * folder — the pairs a file can never win — the question has
		 * no 替换 to offer. A mix keeps the plain question, and the
		 * engine's rule guards the pairs. */
		view->dialog_no_replace =
			file_browser_paste_file_on_folder_conflicts(b, file_on_folder) == conflicts;
		view->paste_merge = 0;
		dialog_open(view, FILES_DIALOG_PASTE, first, conflicts);
		return;
	}
	view->dialog_no_replace = 0;
	view->paste_merge = 0;
	paste_apply(view, FILE_CONFLICT_OVERWRITE);
}

static void paste_apply(struct files_ui *view, enum file_conflict_policy policy)
{
	struct file_browser *b = &view->browser;
	struct file_op_result result;
	size_t moved, skipped, replaced;
	/* How many entries this paste was given: the clipboard shrinks as a
	 * cut entry leaves it, and a single-entry paste shows the engine's
	 * own line for a merge as the whole story. */
	size_t paste_size = file_browser_clipboard_count(b);
	int cut = file_browser_clipboard_op(b) == FILE_CLIPBOARD_CUT;
	int merge = view->paste_merge;
	int rc;

	if (merge)
		rc = file_browser_clipboard_paste_merge(b, policy, &result);
	else
		rc = file_browser_clipboard_paste(b, policy, &result);
	if (result.needs_decision) {
		/* The merge met a same-name entry nobody has decided about:
		 * the question says which name is taken where, and the answer
		 * carries the rest of this paste. The engine stops the paste
		 * without a loss and returns 0 for it, so only the flag tells
		 * it. When the name at the destination belongs to a folder,
		 * there is no 替换: a file never replaces a folder. A hard
		 * failure that came before the question is said now, and the
		 * status line keeps saying it while the question stands. */
		char name[NAME_MAX + 1];

		if (result.ask_failed > 0)
			say(view, 1, LN_("有 %zu 项没有移动，第一条失败在「%s」：%s。", (long)result.ask_failed),
			    result.ask_failed, base_name(result.ask_fail_path),
			    files_ui_errno_text(result.err_no));
		view->paste_merge = 1;
		view->dialog_no_replace = result.ask_dst_is_dir ? 1 : 0;
		view->paste_done_moved += result.succeeded;
		view->paste_done_skipped += result.skipped;
		view->paste_done_replaced += result.replaced;
		copy_short(name, sizeof(name), base_name(result.path));
		dialog_open(view, FILES_DIALOG_MERGE_ASK, name, 1);
		snprintf(view->dialog_reason, sizeof(view->dialog_reason), "%s", result.message);
		return;
	}
	view->paste_merge = 0;
	/* The paste is over: what it moved and skipped across all its stops
	   makes one story, the user's. */
	moved = result.succeeded + view->paste_done_moved;
	skipped = result.skipped + view->paste_done_skipped;
	replaced = result.replaced + view->paste_done_replaced;
	view->paste_done_moved = 0;
	view->paste_done_skipped = 0;
	view->paste_done_replaced = 0;
	if (rc != 0) {
		if (merge && (moved || result.remaining))
			say(view, 1, L_("合并没有完成：已移入 %zu 项，还有 %zu 项留在原处；失败在「%s」：%s。"),
			    moved, result.remaining, base_name(result.path),
			    files_ui_errno_text(result.err_no));
		else
			files_ui_engine_error(view, L_("粘贴失败"), &result);
	} else if (result.message[0] && moved) {
		/* The finished merge of the one entry is its own story, with
		   what the passes before the question carried counted in. A
		   word of the engine's — a spared pair, or where the old
		   entries of a replace went — says more than the plain
		   counting. When every entry that came took the place of an
		   old one, and nothing was skipped, that word is the whole
		   story: the engine's line for one entry, a count for more. */
		if (merge && paste_size == 1 && base_name(result.path)[0]) {
			char note[64];

			note[0] = '\0';
			if (skipped)
				snprintf(note, sizeof(note),
					 LN_("，同名的项目跳过了 %zu 项", (long)skipped), skipped);
			/* The English wording counts neutrally (the nouns do
			   not follow the numbers), so one form serves every
			   count and L_() carries it. */
			say(view, 0,
			    cut ? L_("已把「%s」合并进这里的同名文件夹：移入 %zu 项%s。") :
			      L_("已把「%s」合并进这里的同名文件夹：复制了 %zu 项%s。"),
			    base_name(result.path), moved, note);
		} else if (replaced == moved && !skipped) {
			if (moved == 1)
				say(view, 0, "%s", result.message);
			else
				say(view, 0, L_("已替换 %zu 项，原来的项目在回收站里。"), moved);
		} else {
			say(view, 0, LN_("%s %zu 项：%s", (long)moved), cut ? L_("已移动") : L_("已粘贴"), moved, result.message);
		}
	} else if (!moved) {
		if (result.message[0])
			say(view, 0, "%s", result.message);
		else
			say(view, 0, L_("%s：同名的项目都跳过了。"), cut ? L_("没有移动任何项目") : L_("没有粘贴任何项目"));
	} else {
		char note[64];

		note[0] = '\0';
		if (skipped)
			snprintf(note, sizeof(note), LN_("，同名的项目跳过了 %zu 项", (long)skipped), skipped);
		say(view, 0, LN_("%s %zu 项%s。", (long)moved), cut ? L_("已移动") : L_("已粘贴"), moved, note);
	}
	files_ui_settle(view);
}

static void trash(struct files_ui *view)
{
	struct file_op_result result;
	size_t count = targets(view);
	/* The name is kept in a buffer of the window's: the listing is read again
	 * once the entry is in the trash, and a name inside the old listing
	 * would then be the name of whichever entry took its place. */
	char name[NAME_MAX + 1] = "";
	const char *first = target_name(view, 0);

	if (!count)
		return;
	if (first)
		snprintf(name, sizeof(name), "%s", first);
	if (file_browser_trash_selected(&view->browser, &result) != 0)
		files_ui_engine_error(view, L_("移到回收站失败"), &result);
	else if (count == 1 && name[0])
		say(view, 0, L_("已把「%s」移到回收站。"), name);
	else
		say(view, 0, LN_("已把 %zu 项移到回收站。", (long)count), count);
	files_ui_settle(view);
}

static void ask_delete(struct files_ui *view)
{
	const char *name = target_name(view, 0);

	if (targets(view))
		dialog_open(view, FILES_DIALOG_DELETE, name ? name : "", targets(view));
}

static void delete_forever(struct files_ui *view)
{
	struct file_op_result result;
	size_t count = targets(view);

	if (!count)
		return;
	if (file_browser_delete_selected(&view->browser, &result) != 0)
		files_ui_engine_error(view, L_("彻底删除失败"), &result);
	else
		say(view, 0, LN_("已彻底删除 %zu 项。", (long)count), count);
	files_ui_settle(view);
}

static void empty_trash(struct files_ui *view)
{
	struct file_op_result result;

	if (file_browser_empty_trash(&view->browser, &result) != 0)
		files_ui_engine_error(view, L_("清空回收站失败"), &result);
	else
		say(view, 0, L_("回收站已清空。"));
	files_ui_settle(view);
}

static void restore(struct files_ui *view)
{
	struct file_browser *b = &view->browser;
	size_t count = targets(view), at;
	const char *name;

	if (b->depth != 1 || !b->in_trash) {
		say(view, 1, L_("只能在回收站的顶层还原项目。"));
		return;
	}
	if (!count)
		return;
	/* The first entry whose old place is taken again names the question. */
	for (at = 0; at < count; ++at) {
		name = target_name(view, at);
	if (name && file_browser_restore_conflict(b, name) == 1) {
		struct file_trash_info info;
		const char *slash;

		/* A restore that would put a plain file where a folder sits
		 * now asks without 替换: the pair a file can never win. */
		view->dialog_no_replace =
			file_browser_restore_file_on_folder(b, name) == 1 ? 1 : 0;
		dialog_open(view, FILES_DIALOG_RESTORE, name, 0);
			/* The record's own way home, shown so the window names what a
			 * replace would take, and whether the record still points at
			 * the entry it sits with (only a forged or hand-edited one does
			 * not). Filled after the dialog opened, which clears the fields. */
			if (file_browser_trash_info(b, name, &info) == 0) {
				snprintf(view->dialog_path, sizeof(view->dialog_path), "%s", info.original_path);
				slash = strrchr(info.original_path, '/');
				view->dialog_mismatch = !slash || strcmp(slash + 1, name) != 0;
			}
			return;
		}
	}
	restore_apply(view, FILE_CONFLICT_OVERWRITE);
}

static void restore_apply(struct files_ui *view, enum file_conflict_policy policy)
{
	struct file_op_result result;

	if (file_browser_restore_selected(&view->browser, policy, &result) != 0)
		files_ui_engine_error(view, L_("从回收站还原失败"), &result);
	else if (!result.succeeded && result.message[0])
		say(view, 0, "%s", result.message);
	else if (!result.succeeded)
		say(view, 0, L_("没有还原任何项目：原位置被占用的都跳过了。"));
	else if (result.message[0])
		/* The engine's own word — a replace put what was in the way
		   into the Trash — goes with the count. */
		say(view, 0, LN_("已还原 %zu 项：%s", (long)result.succeeded), result.succeeded, result.message);
	else
		say(view, 0, LN_("已把 %zu 项还原到原来的位置。", (long)result.succeeded), result.succeeded);
	files_ui_settle(view);
}

/* A place of the sidebar. */
static void goto_place(struct files_ui *view, enum file_place place)
{
	struct file_place_info info;

	memset(&info, 0, sizeof(info));
	if (file_browser_place_info(&view->browser, place, &info) != 0 || !info.available) {
		say(view, 1, L_("「%s」现在不可用。"), info.label[0] ? info.label : L_("这个位置"));
		return;
	}
	moved(view, file_browser_goto_place(&view->browser, place), L_("打开位置失败"));
}

/* A crumb of the path: the folder `level` levels below the first. */
static void crumb(struct files_ui *view, int level)
{
	struct file_browser *b = &view->browser;

	if (level < 0 || level + 1 >= (int)b->depth)
		return;
	file_browser_level(b, (size_t)level);
	if (b->error)
		files_ui_engine_error(view, L_("打开位置失败"), NULL);
	else if (view->message_error)
		view->message[0] = '\0';
	files_ui_settle(view);
}

/* -------------------------------------------------------------------------
 * The devices of the sidebar, and the eject
 * -------------------------------------------------------------------------
 * The window reads the device list once per frame and every interaction
 * reads what the last frame drew - the rows the user points at are the rows
 * the user sees, to the pixel. */

static struct file_device_info device_cache[FW_DEVICE_MAX];
static size_t device_count;
static int device_current = -1;	/* the device the open folder lies in, -1 none */

/* Whether `path` is `dir` itself or something inside it. */
static int path_within(const char *dir, const char *path)
{
	size_t len = strlen(dir);

	return len && strncmp(path, dir, len) == 0 && (path[len] == '\0' || path[len] == '/');
}

/* The device list as this frame shows it: the mounts of the kernel now. */
static void devices_refresh(const struct file_browser *b)
{
	device_count = file_browser_device_list(device_cache, FW_DEVICE_MAX);
	device_current = -1;
	for (size_t i = 0; i < device_count; ++i)
		if (path_within(device_cache[i].path, b->current_path))
			device_current = (int)i;
}

/* The sidebar's row of device `index`, below the places and above the hints. */
static int device_row_top(int index)
{
	return 180 + FILE_PLACE_COUNT * FW_PLACE_STEP + 14 + 12 + index * FW_DEVICE_ROW;
}

static struct files_rect device_rect(int index)
{
	return rect(FW_PLACE_X + 6, device_row_top(index), FW_PLACE_W - 12, FW_DEVICE_H);
}

/* The device row at a point of the window, -1 when the point is on none. */
static int device_row_at(int x, int y)
{
	int index;

	if (x < FW_PLACE_X + 6 || x >= FW_PLACE_X + FW_PLACE_W - 6 || !device_count)
		return -1;
	index = (y - device_row_top(0)) / FW_DEVICE_ROW;
	if (index < 0 || index >= (int)device_count)
		return -1;
	if (!inside(device_rect(index), x, y))
		return -1;
	return index;
}

/* The device the open folder lies in, -1 when the folder is on no device. */
static int eject_device_of(void)
{
	return device_current;
}

/* Into the device the row stands for: the way in runs the same navigation
   the places and the crumbs run (the history keeps the step back out). */
static void goto_device(struct files_ui *view, int device)
{
	char path[PATH_MAX];

	if (device < 0 || device >= (int)device_count)
		return;
	snprintf(path, sizeof(path), "%s", device_cache[device].path);
	moved(view, file_browser_navigate(&view->browser, path), L_("打开位置失败"));
}

/* The eject call into the mount helper, under a limit.
 *
 * The helper runs as root (a setuid program) and answers on stdout with one
 * ASCII code, never a sentence: the language it could read is root's own.
 * The window spawns it directly - no shell in between, and the mount point's
 * bare name is the whole argument - keeps a limit on the wait (a helper that
 * never answers is killed, and the window says the plain eject failure), and
 * never shows more than the words that file_eject_result_text() makes of the
 * code. The sentence the user reads follows the desktop's language, not the
 * helper's. */
enum { FILES_EJECT_LIMIT_MS = 10000, FILES_EJECT_CODE_MAX = 32, FILES_EJECT_OUT_MAX = 512 };

#ifdef AIK_FILE_BROWSER_TEST
static files_eject_call_fn files_eject_hook;

void files_ui_test_eject_call(files_eject_call_fn fn)
{
	files_eject_hook = fn;
}
#endif

static int files_eject_spawn(const char *helper, const char *mount_name, char *code, size_t cap,
			     int *timed_out)
{
	posix_spawn_file_actions_t actions;
	posix_spawnattr_t attributes;
	sigset_t empty;
	pid_t pid = -1;
	int fds[2] = { -1, -1 }, rc, status = 0, reaped = 0;
	char *const argv[] = { (char *)helper, (char *)"eject", (char *)mount_name, NULL };
	/* The helper is started by its own path and reads a configuration of
	 * its own: a child of the window needs no more of an environment. */
	char *const envp[] = { (char *)"PATH=/usr/bin:/bin", NULL };
	char out[FILES_EJECT_OUT_MAX];
	size_t used = 0;
	int eof = 0, drain = 0;
	int64_t deadline = now_ms() + FILES_EJECT_LIMIT_MS;

	code[0] = '\0';
	*timed_out = 0;
	if (pipe(fds) != 0)
		return -1;
	if (posix_spawn_file_actions_init(&actions)) {
		close(fds[0]);
		close(fds[1]);
		return -1;
	}
	/* The child takes an empty signal mask of its own: the window may have
	 * signals blocked, and a helper that inherited the block would never
	 * see them (the same start the desktop's other children get). */
	if (posix_spawnattr_init(&attributes)) {
		posix_spawn_file_actions_destroy(&actions);
		close(fds[0]);
		close(fds[1]);
		return -1;
	}
	sigemptyset(&empty);
	if (posix_spawn_file_actions_addclose(&actions, fds[0]) ||
	    posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO) ||
	    posix_spawn_file_actions_addclose(&actions, fds[1]) ||
	    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0) ||
	    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0) ||
	    posix_spawnattr_setsigmask(&attributes, &empty) ||
	    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK))
		rc = -1;
	else
		rc = posix_spawn(&pid, helper, &actions, &attributes, argv, envp);
	posix_spawnattr_destroy(&attributes);
	posix_spawn_file_actions_destroy(&actions);
	close(fds[1]);
	if (rc != 0) {
		close(fds[0]);
		return -1;
	}
	/* The answer is one short line: read to the end of the stream or to
	 * the limit, whichever comes first; what runs past the room of the
	 * buffer is drained and thrown away - it would say nothing the user
	 * may read anyway. */
	while (!eof) {
		struct pollfd wait = { fds[0], POLLIN, 0 };
		int64_t left = deadline - now_ms();
		ssize_t got;
		char sink[256];
		int pret;

		if (left <= 0) {
			*timed_out = 1;
			break;
		}
		pret = poll(&wait, 1, left > INT32_MAX ? INT32_MAX : (int)left);
		if (pret < 0 && errno == EINTR)
			continue;
		if (pret <= 0) {
			if (pret == 0)
				*timed_out = 1;
			break;
		}
		got = read(fds[0], drain ? sink : out + used,
			   drain ? sizeof(sink) : sizeof(out) - 1 - used);
		if (got < 0 && errno == EINTR)
			continue;
		if (got <= 0) {
			if (!got)
				eof = 1;
			break;
		}
		if (used + 1 >= sizeof(out))
			drain = 1;
		used += drain ? 0 : (size_t)got;
	}
	close(fds[0]);
	/* The exit, bounded by the same limit: the helper that printed its
	   line is gone in the moment; the one that is not is killed. */
	while (!reaped) {
		pid_t gone = waitpid(pid, &status, WNOHANG);
		struct timespec tick = { 0, 2000000 };

		if (gone == pid) {
			reaped = 1;
			break;
		}
		if (gone < 0 && errno != EINTR)
			break;
		if (now_ms() >= deadline) {
			kill(pid, SIGKILL);
			while (waitpid(pid, &status, 0) < 0 && errno == EINTR)
				;
			*timed_out = 1;
			return -1;
		}
		nanosleep(&tick, NULL);
	}
	if (*timed_out || WIFSIGNALED(status))
		return -1;
	/* The code is one line, and the whole answer: bytes of the helper's
	   alphabet (OK, E_BUSY, ...), ended by the stream itself. Anything
	   else - two lines, an empty one, a word with strange bytes in it -
	   is not an answer the window will translate. */
	{
		const char *end = memchr(out, '\n', used);
		size_t len = end ? (size_t)(end - out) : used;

		if (!end || end != out + used - 1 || !len || len >= cap || len >= FILES_EJECT_CODE_MAX)
			return -1;
		for (size_t i = 0; i < len; ++i) {
			unsigned char c = (unsigned char)out[i];

			if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
			      (c >= '0' && c <= '9') || c == '_'))
				return -1;
		}
		memcpy(code, out, len);
		code[len] = '\0';
	}
	return 0;
}

/* The eject the window asks for: the device the open folder lies in (the
   tool), or the one whose row was pointed at (the menu). */
static void eject_run(struct files_ui *view, int device)
{
	struct file_browser *b = &view->browser;
	char code[FILES_EJECT_CODE_MAX];
	int timed_out = 0, rc, optical;
	const char *mount;

	if (device < 0 || device >= (int)device_count)
		return;
	optical = !strcmp(device_cache[device].fstype, "iso9660") ||
		  !strcmp(device_cache[device].fstype, "udf");
	mount = base_name(device_cache[device].path);
	{
		/* The helper takes the mount point's bare name, the purified
		 * label it mounted by. A name with a control byte in it (a
		 * newline among them), or one longer than a file name can
		 * hold, is not a name the helper could have registered: the
		 * window refuses without calling, and says the plain
		 * failure. */
		size_t length = strlen(mount);
		int clean = length && length <= NAME_MAX && !strchr(mount, '/');

		for (const unsigned char *at = (const unsigned char *)mount; clean && *at; ++at)
			if (*at < 0x20 || *at == 0x7f)
				clean = 0;
		if (!clean) {
			say(view, 1, "%s", L_("弹出失败。"));
			device_current = -1;
			files_ui_settle(view);
			return;
		}
	}
#ifdef AIK_FILE_BROWSER_TEST
	rc = files_eject_hook ? files_eject_hook("/usr/local/bin/aik-automount", mount, code, sizeof(code),
						 &timed_out)
			      : files_eject_spawn("/usr/local/bin/aik-automount", mount, code, sizeof(code),
						  &timed_out);
#else
	rc = files_eject_spawn("/usr/local/bin/aik-automount", mount, code, sizeof(code), &timed_out);
#endif
	if (rc != 0 || timed_out)
		say(view, 1, "%s", L_("弹出失败。"));
	else if (!strcmp(code, "OK")) {
		say(view, 0, "%s", file_eject_result_text_for("OK", optical));
		/* The folder the user was in is gone with the device: out to
		 * /media, or to the home when /media will not open. */
		if (path_within(device_cache[device].path, b->current_path)) {
			if (file_browser_navigate(b, "/media") != 0 &&
			    (!b->home_path[0] || file_browser_navigate(b, b->home_path) != 0))
				files_ui_engine_error(view, L_("打开位置失败"), NULL);
		}
	} else if (!strcmp(code, "E_BUSY")) {
		/* The device is in use: the question of the design, with the
		 * result text's own sentence. */
		dialog_open(view, FILES_DIALOG_EJECT_BUSY, "", 0);
	} else {
		say(view, 1, "%s", file_eject_result_text(code));
	}
	/* The mounts changed (a mount point left): the next frame reads the
	 * list again. */
	device_current = -1;
	files_ui_settle(view);
}

static enum files_ui_result act(struct files_ui *view, const struct files_ui_host host, enum files_action action)
{
	struct file_browser *b = &view->browser;
	int index = focused(view);
	const struct file_entry *entry = index >= 0 ? file_browser_entry(b, (size_t)index) : NULL;

	switch (action) {
	case ACT_OPEN: return enter(view, host, index);
	case ACT_USE: return entry && !S_ISDIR(entry->info.st_mode) ? choose(view, host, entry) : FILES_UI_HANDLED;
	case ACT_RENAME: rename_start(view); break;
	case ACT_COPY: copy_out(view, 0); break;
	case ACT_CUT: copy_out(view, 1); break;
	case ACT_PASTE: paste(view); break;
	case ACT_TRASH: trash(view); break;
	case ACT_DELETE: ask_delete(view); break;
	case ACT_RESTORE: restore(view); break;
	case ACT_EMPTY:
		if (file_browser_trash_count(b))
			dialog_open(view, FILES_DIALOG_EMPTY, "", file_browser_trash_count(b));
		break;
	case ACT_NEW: new_folder(view); break;
	case ACT_ALL: file_browser_select_all(b); files_ui_settle(view); break;
	case ACT_REFRESH: refresh(view); break;
	case ACT_HIDDEN: hidden(view); break;
	case ACT_SORT_NAME: sort(view, FILE_SORT_NAME); break;
	case ACT_SORT_SIZE: sort(view, FILE_SORT_SIZE); break;
	case ACT_SORT_MTIME: sort(view, FILE_SORT_MTIME); break;
	case ACT_SORT_DESC: resort(view, !b->sort_desc, b->dirs_first); break;
	case ACT_SORT_DIRS: resort(view, b->sort_desc, !b->dirs_first); break;
	default: break;
	}
	return FILES_UI_HANDLED;
}

/* -------------------------------------------------------------------------
 * The name box of a new folder or of a rename
 * ------------------------------------------------------------------------- */

/* Why the name cannot be used, or NULL when it can. A name that is taken is
 * left to the caller: a new folder is told, a rename is asked. */
static const char *name_problem(const char *name)
{
	size_t length = strlen(name);

	if (!length || strspn(name, " ") == length)
		return L_("名字不能为空。");
	if (!strcmp(name, ".") || !strcmp(name, ".."))
		return L_("「.」和「..」是系统保留的名字，请换一个。");
	if (strchr(name, '/'))
		return L_("名字里不能有「/」。");
	if (!canvas_text_valid(name, NAME_MAX + 1))
		return L_("名字里有这里不能用的字符。");
	return NULL;
}

static struct files_rect name_rect(const struct files_ui *view)
{
	int row;

	if (!view->name_old[0])
		return rect(FW_LIST_X + 6, FW_BODY_Y + FW_HEADER_H + 2, FW_LIST_W - 18, FW_ROW_H - 4);
	row = focused(view) - (int)view->scroll;
	if (row < 0)
		row = 0;
	if (row >= FW_ROWS)
		row = FW_ROWS - 1;
	return rect(FW_LIST_X + 6 + 46, FW_BODY_Y + FW_HEADER_H + row * FW_ROW_H + 1, FW_NAME_W, FW_ROW_H - 2);
}

static void new_folder(struct files_ui *view)
{
	struct file_browser *b = &view->browser;
	char name[NAME_MAX + 1];

	if (b->in_trash)
		return;
	/* The first free name of the series. */
	for (int n = 1; n < 1000; ++n) {
		snprintf(name, sizeof(name), n == 1 ? L_("新建文件夹") : L_("新建文件夹 (%d)"), n);
		if (file_browser_name_exists(b, name) != 1)
			break;
	}
	files_text_set(&view->name_box, name);
	/* The name offered is selected whole: what is typed replaces it. */
	files_text_select_all(&view->name_box);
	view->name_old[0] = '\0';
	view->name_error = 0;
	view->focus = FILES_FOCUS_NAME;
	say(view, 0, L_("输入文件夹的名称：Enter 确认，Esc 取消。"));
}

static void rename_start(struct files_ui *view)
{
	int index = focused(view);
	const struct file_entry *entry = index >= 0 ? file_browser_entry(&view->browser, (size_t)index) : NULL;
	const char *dot;

	if (!entry || view->browser.in_trash)
		return;
	(void)shown(view, index);
	strcpy(view->name_old, entry->name);
	files_text_set(&view->name_box, entry->name);
	view->name_error = 0;
	/* A file keeps its extension: the name before the last dot is selected
	 * and what is typed replaces it. A folder has none to keep: all of its
	 * name is selected, as with a file that has no extension. */
	dot = S_ISDIR(entry->info.st_mode) ? NULL : strrchr(entry->name, '.');
	if (dot && dot > entry->name) {
		view->name_box.cursor = (size_t)(dot - entry->name);
		view->name_box.anchor = 0;
	} else {
		files_text_select_all(&view->name_box);
	}
	view->focus = FILES_FOCUS_NAME;
	say(view, 0, L_("输入新的名称：Enter 确认，Esc 取消。"));
}

/* The name was refused: the box stays and says why, or closes and says why
 * (when the click that caused it was elsewhere). */
static void name_refused(struct files_ui *view, const char *problem, int leaving)
{
	say(view, 1, "%s", problem);
	view->name_error = !leaving;
	if (leaving)
		view->focus = FILES_FOCUS_LIST;
}

/* Enter in the name box, or a click elsewhere (which closes the box either
 * way). A rename onto a taken name asks; a new folder is told. */
static void name_confirm(struct files_ui *view, int leaving)
{
	struct file_browser *b = &view->browser;
	struct file_op_result result;
	const char *name = view->name_box.buf, *problem;
	char message[NAME_MAX + 96];

	if (view->name_box.overflow) {
		snprintf(message, sizeof(message), L_("名字太长：最多 %d 个字节（一个汉字占 3 个字节）。"), NAME_MAX);
		name_refused(view, message, leaving);
		return;
	}
	problem = name_problem(name);
	if (problem) {
		name_refused(view, problem, leaving);
		return;
	}
	if (!view->name_old[0]) {
		if (file_browser_name_exists(b, name) == 1) {
			snprintf(message, sizeof(message), L_("这里已经有叫「%s」的项目，请换一个名字。"), name);
			name_refused(view, message, leaving);
			return;
		}
		if (file_browser_mkdir(b, name, FILE_CONFLICT_SKIP, &result) != 0)
			files_ui_engine_error(view, L_("新建文件夹失败"), &result);
		else
			say(view, 0, L_("已新建文件夹「%s」。"), base_name(result.path));
		view->focus = FILES_FOCUS_LIST;
		files_ui_settle(view);
		return;
	}
	if (!strcmp(name, view->name_old)) {
		view->focus = FILES_FOCUS_LIST;
		view->name_old[0] = '\0';
		return;
	}
	if (file_browser_name_exists(b, name) == 1) {
		/* A file renamed onto a folder asks without 替换: the pair a
		 * file can never win. */
		view->dialog_no_replace =
			file_browser_name_is_dir(b, name) == 1 &&
			file_browser_name_is_dir(b, view->name_old) == 0;
		dialog_open(view, FILES_DIALOG_RENAME, name, 1);
		return;
	}
	rename_apply(view, FILE_CONFLICT_OVERWRITE);
}

static void rename_apply(struct files_ui *view, enum file_conflict_policy policy)
{
	struct file_op_result result;
	char old[NAME_MAX + 1];

	strcpy(old, view->name_old);
	if (file_browser_rename(&view->browser, view->name_old, view->name_box.buf, policy, &result) != 0)
		files_ui_engine_error(view, L_("重命名失败"), &result);
	else if (result.skipped && result.message[0])
		say(view, 0, "%s", result.message);
	else if (result.skipped)
		say(view, 0, L_("名字没有改：这里已经有「%s」。"), view->name_box.buf);
	else if (result.replaced)
		say(view, 0, L_("已把「%s」改名为「%s」，原来的项目在回收站里。"), old, base_name(result.path));
	else
		say(view, 0, L_("已把「%s」改名为「%s」。"), old, base_name(result.path));
	view->name_old[0] = '\0';
	view->name_error = 0;
	view->focus = FILES_FOCUS_LIST;
	files_ui_settle(view);
}

/* Every key of the name box comes through here, a byte (length 1) or an
 * escape sequence. It is the one place the desktop's input method deals with
 * as well: what it commits goes into view->name_box and canvas_ui_text_changed()
 * is told. */
static void name_input(struct files_ui *view, const unsigned char *input, size_t length)
{
	int renaming = view->name_old[0] != 0;

	if (length == 1 && input[0] == 27) {
		view->name_old[0] = '\0';
		view->name_error = 0;
		view->focus = FILES_FOCUS_LIST;
		say(view, 0, renaming ? L_("已取消重命名。") : L_("已取消，没有新建文件夹。"));
	} else if ((length == 1 && (input[0] == '\r' || input[0] == '\n')) ||
		   (length >= 7 && !memcmp(input, "\x1b[13;", 5) && input[length - 1] == 'u')) {
		name_confirm(view, 0);
	} else if (length == 1 && input[0] == '\t') {
		;
	} else if (files_text_key(&view->name_box, input, length)) {
		view->name_error = 0;
		if (view->message_error)
			view->message[0] = '\0';
	}
}

/* -------------------------------------------------------------------------
 * Menus
 * ------------------------------------------------------------------------- */

static void item_add(struct files_ui *view, enum files_action action, const char *label, const char *hint,
		     int enabled, int checked, int separator)
{
	struct files_item *item;

	if (view->item_count >= sizeof(view->items) / sizeof(view->items[0]))
		return;
	item = &view->items[view->item_count++];
	item->action = action;
	item->enabled = enabled;
	item->checked = checked;
	item->separator = separator;
	snprintf(item->label, sizeof(item->label), "%s", label);
	snprintf(item->hint, sizeof(item->hint), "%s", hint ? hint : "");
}

/* What the menu on show offers, from the top. */
static void menu_build(struct files_ui *view)
{
	const struct file_browser *b = &view->browser;
	int target = view->menu_target, count = (int)targets(view);
	int clipboard = file_browser_clipboard_count(b) > 0;
	const struct file_entry *entry = target >= 0 ? file_browser_entry(b, (size_t)target) : NULL;
	int folder = entry && S_ISDIR(entry->info.st_mode);
	/* The tools that write into the open folder are out where the folder
	 * takes no writes from the user (a place of root's, a read-only
	 * medium); the menu says so the same way, by graying the row out. */
	int writable = file_browser_dir_writable(b);

	view->item_count = 0;
	if (view->menu == FILES_MENU_SORT) {
		item_add(view, ACT_SORT_NAME, L_("按名称排序"), NULL, 1, b->sort_field == FILE_SORT_NAME, 0);
		item_add(view, ACT_SORT_SIZE, L_("按大小排序"), NULL, 1, b->sort_field == FILE_SORT_SIZE, 0);
		item_add(view, ACT_SORT_MTIME, L_("按修改时间排序"), NULL, 1, b->sort_field == FILE_SORT_MTIME, 0);
		item_add(view, ACT_SORT_DESC, L_("降序排列"), NULL, 1, b->sort_desc, 1);
		item_add(view, ACT_SORT_DIRS, L_("文件夹排在前面"), NULL, 1, b->dirs_first, 0);
		item_add(view, ACT_HIDDEN, L_("显示隐藏文件"), NULL, 1, b->show_hidden, 1);
		return;
	}
	if (target == -2) {
		item_add(view, ACT_EMPTY, L_("清空回收站"), NULL, file_browser_trash_count(b) > 0, 0, 0);
		return;
	}
	if (target <= -3) {
		/* A device row: the device is not the user's to rename or to
		 * throw away - the menu offers its way in and its eject, and
		 * nothing else. */
		item_add(view, ACT_OPEN, L_("打开"), "Enter", 1, 0, 0);
		item_add(view, ACT_EJECT, L_("弹出"), NULL, 1, 0, 0);
		return;
	}
	if (b->in_trash) {
		if (entry) {
			item_add(view, ACT_RESTORE, L_("还原"), "Enter", count > 0, 0, 0);
			item_add(view, ACT_DELETE, L_("彻底删除"), "Delete", count > 0, 0, 0);
		} else {
			item_add(view, ACT_EMPTY, L_("清空回收站"), NULL, file_browser_trash_count(b) > 0, 0, 0);
			item_add(view, ACT_ALL, L_("全选"), "Ctrl+A", b->total_count > 0, 0, 1);
			item_add(view, ACT_REFRESH, L_("刷新"), "Ctrl+R", 1, 0, 0);
		}
		return;
	}
	if (entry) {
		if (view->wallpaper) {
			item_add(view, ACT_USE, L_("设为壁纸"), "Enter", !folder && count > 0, 0, 0);
			item_add(view, ACT_OPEN, L_("打开"), "Enter", folder, 0, 0);
		} else {
			item_add(view, ACT_OPEN, L_("打开"), "Enter", folder, 0, 0);
			/* A rename writes into the open folder: out where the
			   folder takes no writes. */
			item_add(view, ACT_RENAME, L_("重命名"), "F2", count > 0 && writable, 0, 0);
			item_add(view, ACT_COPY, L_("复制"), "Ctrl+C", count > 0, 0, 0);
			item_add(view, ACT_CUT, L_("剪切"), "Ctrl+X", count > 0, 0, 0);
			item_add(view, ACT_PASTE, L_("粘贴"), "Ctrl+V", clipboard && writable, 0, 0);
			/* Taking an entry out of the open folder writes there
			   too: out where the folder takes no writes. */
			item_add(view, ACT_TRASH, L_("移到回收站"), "Delete", count > 0 && writable, 0, 0);
		}
		item_add(view, ACT_ALL, L_("全选"), "Ctrl+A", b->total_count > 0, 0, 1);
		return;
	}
	if (!view->wallpaper)
		item_add(view, ACT_NEW, L_("新建文件夹"), "Ctrl+N", writable, 0, 0);
	item_add(view, ACT_HIDDEN, L_("显示隐藏文件"), NULL, 1, b->show_hidden, 0);
	item_add(view, ACT_ALL, L_("全选"), "Ctrl+A", b->total_count > 0, 0, 0);
	item_add(view, ACT_REFRESH, L_("刷新"), "Ctrl+R", 1, 0, 0);
}

/* The top of menu row `index` from the menu's own top edge. */
static int menu_row_y(const struct files_ui *view, int index)
{
	int y = 6;

	for (int i = 0; i < index && i < (int)view->item_count; ++i)
		y += (view->items[i].separator ? FW_MENU_GAP : 0) + FW_MENU_ROW;
	return y;
}

static int menu_height(const struct files_ui *view)
{
	return menu_row_y(view, (int)view->item_count) + 6;
}

static struct files_rect menu_rect(const struct files_ui *view)
{
	return rect(view->menu_x, view->menu_y, FW_MENU_W, menu_height(view));
}

static struct files_rect menu_row_rect(const struct files_ui *view, int index)
{
	return rect(view->menu_x + 4, view->menu_y + menu_row_y(view, index), FW_MENU_W - 8, FW_MENU_ROW);
}

/* The menu opens with its corner at (x, y), kept inside the window. */
static void menu_open(struct files_ui *view, enum files_ui_menu menu, int target, int x, int y)
{
	int left = 8, top = FW_TITLE + 4, bottom = FW_HEIGHT - 8, right = FW_WIDTH - 8;

	view->menu = menu;
	view->menu_target = target;
	menu_build(view);
	if (x + FW_MENU_W > right)
		x = right - FW_MENU_W;
	if (x < left)
		x = left;
	if (y + menu_height(view) > bottom)
		y = bottom - menu_height(view);
	if (y < top)
		y = top;
	view->menu_x = x;
	view->menu_y = y;
	view->menu_item = -1;
	for (size_t i = 0; i < view->item_count; ++i)
		if (view->items[i].enabled) {
			view->menu_item = (int)i;
			break;
		}
	view->focus = FILES_FOCUS_MENU;
}

static void menu_close(struct files_ui *view)
{
	view->menu = FILES_MENU_NONE;
	view->menu_item = -1;
	if (view->focus == FILES_FOCUS_MENU)
		view->focus = FILES_FOCUS_LIST;
}

static void menu_move(struct files_ui *view, int step)
{
	int index = view->menu_item;

	if (index < 0)
		index = step > 0 ? -1 : 0;
	for (int tries = 0; tries < (int)view->item_count; ++tries) {
		index += step;
		if (index < 0)
			index = (int)view->item_count - 1;
		if (index >= (int)view->item_count)
			index = 0;
		if (view->items[index].enabled) {
			view->menu_item = index;
			return;
		}
	}
}

static enum files_ui_result menu_run(struct files_ui *view, const struct files_ui_host host, int index)
{
	enum files_action action;

	if (index < 0 || index >= (int)view->item_count || !view->items[index].enabled)
		return FILES_UI_HANDLED;
	action = view->items[index].action;
	/* A device row's menu: its two answers go to the device the row
	   stands for, not to the folder the window has open. */
	if (view->menu_target <= -3) {
		int device = -3 - view->menu_target;

		menu_close(view);
		if (action == ACT_EJECT)
			eject_run(view, device);
		else if (action == ACT_OPEN)
			goto_device(view, device);
		return FILES_UI_HANDLED;
	}
	menu_close(view);
	return act(view, host, action);
}

/* -------------------------------------------------------------------------
 * The dialog: a name that is taken, or a question before deleting for good
 * ------------------------------------------------------------------------- */

static struct files_rect dialog_button_rect(const struct files_ui *view, int item)
{
	int count = dialog_count(view), width = count * FW_BUTTON_W + (count - 1) * 8;

	return rect((FW_WIDTH - width) / 2 + item * (FW_BUTTON_W + 8),
		    (FW_HEIGHT + FW_DIALOG_H) / 2 - FW_BUTTON_H - 20, FW_BUTTON_W, FW_BUTTON_H);
}

static enum files_ui_result dialog_run(struct files_ui *view, const struct files_ui_host host, int item)
{
	enum files_ui_dialog dialog = view->dialog;
	int count = dialog_count(view);

	(void)host;
	if (item < 0 || item >= count)
		return FILES_UI_HANDLED;
	view->dialog = FILES_DIALOG_NONE;
	view->dialog_no_replace = 0;
	/* 取消: back to the name box when a rename asked, else to the list. */
	if (item == count - 1) {
		view->paste_merge = 0;
		view->focus = view->name_old[0] ? FILES_FOCUS_NAME : FILES_FOCUS_LIST;
		return FILES_UI_HANDLED;
	}
	switch (dialog) {
	case FILES_DIALOG_PASTE:
		/* The plain answers of any paste, minus 替换 when every
		 * conflict of the paste is a file meeting a folder — the
		 * engine refuses that pair whatever the answer. */
		if (count == 4)
			paste_apply(view, (enum file_conflict_policy)item);
		else
			paste_apply(view, item == 1 ? FILE_CONFLICT_AUTORENAME : FILE_CONFLICT_SKIP);
		break;
	case FILES_DIALOG_MERGE:
		/* 合并 pours the folder into its same-name twin, entry by
		 * entry, and asks the old question when an entry meets one;
		 * 替换 swaps the old folder out whole -- into the Trash, and
		 * a move or a copy alike. */
		if (item == 0) {
			view->paste_merge = 1;
			paste_apply(view, FILE_CONFLICT_MERGE);
		} else if (item == 1) {
			view->paste_merge = 0;
			paste_apply(view, FILE_CONFLICT_REPLACE);
		}
		break;
	case FILES_DIALOG_MERGE_ASK:
		/* The file question in the middle of a merging paste: the
		 * plain answers of any paste, minus 替换 when the name at the
		 * destination belongs to a folder — the pair cannot destroy
		 * it, whatever the answer. (The dialog is already closed
		 * here, so the button count is the one taken at the top.) */
		if (count == 4)
			paste_apply(view, (enum file_conflict_policy)item);
		else
			paste_apply(view, item == 1 ? FILE_CONFLICT_AUTORENAME : FILE_CONFLICT_SKIP);
		break;
	case FILES_DIALOG_RENAME:
		/* A file renamed onto a folder has no 替换 answer either. */
		if (count == 4)
			rename_apply(view, (enum file_conflict_policy)item);
		else
			rename_apply(view, item == 1 ? FILE_CONFLICT_AUTORENAME : FILE_CONFLICT_SKIP);
		break;
	case FILES_DIALOG_RESTORE:
		/* Nor has a restore that would put a file where a folder sits. */
		if (count == 4)
			restore_apply(view, (enum file_conflict_policy)item);
		else
			restore_apply(view, item == 1 ? FILE_CONFLICT_AUTORENAME : FILE_CONFLICT_SKIP);
		break;
	case FILES_DIALOG_DELETE: delete_forever(view); break;
	case FILES_DIALOG_EMPTY: empty_trash(view); break;
	default: break;
	}
	/* A dialog on show keeps the keyboard: a merging paste that asked
	 * about a same-name file opened the next question on its way out. */
	if (view->focus == FILES_FOCUS_DIALOG && view->dialog == FILES_DIALOG_NONE)
		view->focus = FILES_FOCUS_LIST;
	return FILES_UI_HANDLED;
}

static enum files_ui_result dialog_click(struct files_ui *view, const struct files_ui_host host, int x, int y)
{
	for (int item = 0; item < dialog_count(view); ++item)
		if (inside(dialog_button_rect(view, item), x, y))
			return dialog_run(view, host, item);
	return FILES_UI_HANDLED;
}

/* -------------------------------------------------------------------------
 * Drawing
 * ------------------------------------------------------------------------- */

static int tool_shown(const struct files_ui *view, int tool)
{
	if (tool == TOOL_USE)
		return view->wallpaper;
	if (view->wallpaper && (tool == TOOL_NEW || tool == TOOL_COPY || tool == TOOL_CUT ||
				tool == TOOL_PASTE || tool == TOOL_DELETE || tool == TOOL_EJECT))
		return 0;
	return 1;
}

static int tool_enabled(const struct files_ui *view, int tool)
{
	const struct file_browser *b = &view->browser;
	const struct file_entry *entry;
	int index = focused(view);

	switch (tool) {
	case TOOL_BACK: return file_browser_can_back(b);
	case TOOL_FORWARD: return file_browser_can_forward(b);
	case TOOL_UP: return file_browser_can_up(b);
	/* The tools that write into the open folder are out where the folder
	 * takes no writes (a place of root's, a read-only medium). */
	case TOOL_NEW: return !b->in_trash && file_browser_dir_writable(b);
	case TOOL_COPY: case TOOL_CUT: return (int)targets(view) > 0 && !b->in_trash;
	case TOOL_PASTE: return file_browser_clipboard_count(b) > 0 && !b->in_trash &&
			      file_browser_dir_writable(b);
	case TOOL_DELETE: return (int)targets(view) > 0 && file_browser_dir_writable(b);
	case TOOL_EJECT: return eject_device_of() >= 0;
	case TOOL_USE:
		entry = index >= 0 ? file_browser_entry(b, (size_t)index) : NULL;
		return entry && !S_ISDIR(entry->info.st_mode);
	default: return 1;
	}
}

static int tool_glyph(int tool)
{
	switch (tool) {
	case TOOL_BACK: return GLYPH_BACK;
	case TOOL_FORWARD: return GLYPH_FORWARD;
	case TOOL_UP: return GLYPH_UP;
	case TOOL_NEW: return GLYPH_NEW;
	case TOOL_EJECT: return GLYPH_EJECT;
	case TOOL_USE: return GLYPH_PICTURE;
	case TOOL_SORT: return -1;
	default: return -1;
	}
}

/* The toolbar's layout, by the room the words take in the face on show. A
 * word that fits its fixed slot keeps that slot and the row is the table's
 * own, to the pixel; a wider word (the English one) takes a wider button,
 * the left row runs on from where it starts, the right row keeps its right
 * edge, and the search box takes what is left between them. The rects go
 * into the view, so a click finds what was drawn. */
static void toolbar_layout(const struct paint *p, struct files_ui *view)
{
	int width[TOOL_COUNT], x, right, search_x, search_w;

	for (int tool = 0; tool < TOOL_COUNT; ++tool) {
		width[tool] = tools[tool].width;
		if (tools[tool].label) {
			int need = label_room(p, 16, L_(tools[tool].label));

			need += tool_glyph(tool) >= 0 ? 48 : 20;
			if (need > width[tool])
				width[tool] = need;
		}
	}
	/* The left row: back, forward, up where they stand, then the labeled
	 * tools from the table's starting place, 8 px apart. */
	for (int tool = TOOL_BACK; tool <= TOOL_UP; ++tool)
		view->tool_rects[tool] = rect(tools[tool].x, FW_TOOLBAR_Y, width[tool], FW_TOOLBAR_H);
	x = tools[TOOL_NEW].x;
	for (int tool = TOOL_NEW; tool <= TOOL_EJECT; ++tool) {
		if (tool == TOOL_USE)
			continue;
		if (!tool_shown(view, tool))
			continue;
		view->tool_rects[tool] = rect(x, FW_TOOLBAR_Y, width[tool], FW_TOOLBAR_H);
		x += width[tool] + 8;
	}
	if (tool_shown(view, TOOL_USE))
		view->tool_rects[TOOL_USE] = rect(x, FW_TOOLBAR_Y, width[TOOL_USE], FW_TOOLBAR_H);
	/* The right row: hidden files, refresh, sort, 6 px apart, ending at
	 * the table's right edge. */
	right = tools[TOOL_HIDDEN].x + tools[TOOL_HIDDEN].width;
	for (int tool = TOOL_HIDDEN; tool >= TOOL_SORT; --tool) {
		view->tool_rects[tool] = rect(right - width[tool], FW_TOOLBAR_Y, width[tool], FW_TOOLBAR_H);
		right -= width[tool] + 6;
	}
	/* The search box between them: from the table's place when the left
	   row is short of it, else just past the row. When the room left for
	   it falls under the working width, the right row gives way - as far
	   as the window's edge allows - so the box never lies over a button
	   (a box over a button steals that button's clicks); what is left
	   after that is the box's own, even when it is under the working
	   width. The English words of the widest buttons keep short forms, so
	   at the two sizes the shift never has to reach the edge. */
	search_x = x - 8 + 16 > tools[TOOL_SEARCH].x ? x - 8 + 16 : tools[TOOL_SEARCH].x;
	search_w = view->tool_rects[TOOL_SORT].x - 8 - search_x;
	if (search_w < FW_SEARCH_MIN) {
		int shift = FW_SEARCH_MIN - search_w;
		int edge_room = FW_WIDTH - (view->tool_rects[TOOL_HIDDEN].x +
					    view->tool_rects[TOOL_HIDDEN].width);

		if (shift > edge_room)
			shift = edge_room > 0 ? edge_room : 0;
		for (int tool = TOOL_HIDDEN; tool >= TOOL_SORT; --tool)
			view->tool_rects[tool].x += shift;
		search_w = view->tool_rects[TOOL_SORT].x - 8 - search_x;
	}
	view->tool_rects[TOOL_SEARCH] = rect(search_x, FW_TOOLBAR_Y, search_w > 0 ? search_w : 0, FW_TOOLBAR_H);
}

static void toolbar_draw(const struct paint *p, struct files_ui *view, const char *preedit)
{
	struct files_rect search;
	struct files_text_style style = { INK, BLANK, view->focus == FILES_FOCUS_SEARCH ? RING : IDLE,
					  SELECTED, DIM, ACCENT, 16 };

	toolbar_layout(p, view);
	for (int tool = 0; tool < TOOL_COUNT; ++tool) {
		if (!tool_shown(view, tool))
			continue;
		if (tool == TOOL_SEARCH)
			continue;
		button(p, view->tool_rects[tool], L_(tools[tool].label), tool_glyph(tool), tool_enabled(view, tool),
		       tool == TOOL_HIDDEN && view->browser.show_hidden, tool == TOOL_USE);
	}
	search = search_rect(view);
	glyph(p, GLYPH_SEARCH, search.x + 9, search.y + (search.height - 20) / 2, 20,
	      view->search_box.length ? MUTE : DIM, PANEL);
	files_text_draw(p->s, &view->search_box, p->x + search.x + 32, p->y + search.y, search.width - 36, search.height,
			&style, view->focus == FILES_FOCUS_SEARCH, view->focus == FILES_FOCUS_SEARCH ? NULL : L_("搜索当前文件夹  Ctrl+F"),
			view->focus == FILES_FOCUS_SEARCH ? preedit : NULL);
}

/* The path as crumbs, the current folder last; the deepest ones that fit. */
static void path_draw(struct paint *p, struct files_ui *view)
{
	const struct file_browser *b = &view->browser;
	struct files_rect bar = rect(FW_PLACE_X, FW_PATH_Y, FW_WIDTH - 24, FW_PATH_H);
	char root[NAME_MAX + 1];
	int right = bar.x + bar.width - 4;

	fill(p, bar, 8, SIDE);
	root_label(view, root, sizeof(root));
	view->crumb_count = 0;
	for (size_t level = b->depth; level-- > 0;) {
		const char *label = level ? b->folder[level] : root;
		/* label() keeps a glyph of room behind the text for the
		 * ellipsis it would draw: the English tier, whose words run
		 * longer, gives the chip that much more, and the Chinese chip
		 * keeps the width it has always had. */
		int width = measure(p, 16, label) + (desktop_lang_is_en() ? 32 : 22), x = right - width;
		struct files_rect chip;

		if (width > 240)
			width = 240;
		x = right - width;
		if (x < bar.x + 6)
			break;
		chip = rect(x, FW_PATH_Y + 3, width, FW_PATH_H - 6);
		view->crumbs[view->crumb_count] = chip;
		view->crumb_level[view->crumb_count] = (unsigned char)level;
		++view->crumb_count;
		if (level + 1 == b->depth)
			fill(p, chip, 7, FOCUS);
		text(p, chip.x + 10, chip.y + (chip.height - 16) / 2, chip.width - 16, 16,
		     level + 1 == b->depth ? INK : MUTE, label);
		right = chip.x;
		if (level) {
			text(p, right - 16, chip.y + (chip.height - 16) / 2, 16, 16, DIM, "›");
			right -= 16;
		}
	}
	if (view->crumb_count < b->depth)
		text(p, bar.x + 6, FW_PATH_Y + (FW_PATH_H - 16) / 2, 16, 16, DIM, "…");
}

static void sidebar_draw(struct paint *p, struct files_ui *view)
{
	const struct file_browser *b = &view->browser;
	static const int glyphs[FILE_PLACE_COUNT] = { GLYPH_HOME, GLYPH_DOWNLOAD, GLYPH_PICTURE, GLYPH_DEVICE, GLYPH_TRASH };
	static const char *const hints[] = {
		"Enter 打开", "Backspace 上一级", "空格 增选 · Ctrl+A 全选", "Ctrl+C / X / V", "复制、剪切、粘贴",
		"Delete 移到回收站", "F2 重命名", "Ctrl+F 搜索", "Ctrl+N 新建文件夹",
	};
	static const char *const picking[] = {
		"Enter 或「设为壁纸」", "使用选中的图片。", "支持 JPG、PNG、", "BMP 和 WebP。"
	};
	struct file_place_info places[FILE_PLACE_COUNT];
	size_t trashed = file_browser_trash_count(b);
	int y = 180 + FILE_PLACE_COUNT * FW_PLACE_STEP + 14;

	file_browser_list_places(b, places);
	fill(p, rect(FW_PLACE_X, FW_BODY_Y, FW_PLACE_W, FW_HEADER_H + FW_ROWS * FW_ROW_H), 10, SIDE);
	text(p, FW_PLACE_X + 14, FW_BODY_Y + 6, 100, 13, MUTE, L_("位置"));
	for (int place = 0; place < FILE_PLACE_COUNT; ++place) {
		struct files_rect r = place_rect(place);
		const struct file_place_info *info = &places[place];
		int current = b->active_place == place;
		uint32_t ink = !info->available ? DIM : current ? ACCENT : INK, paper = SIDE;
		char count[32];

		if (current) {
			fill(p, r, 8, FOCUS);
			fill(p, rect(r.x, r.y + 8, 3, r.height - 16), 1, ACCENT);
			paper = FOCUS;
		}
		glyph(p, glyphs[place], r.x + 9, r.y + (r.height - 22) / 2, 22, ink, paper);
		{
			int room = 76;

			if (desktop_lang_is_en() && measure(p, 16, info->label) + 16 > room)
				room = measure(p, 16, info->label) + 16;
			text(p, r.x + 42, r.y + (r.height - 16) / 2, room, 16, ink, info->label);
		}
		/* The sidebar says whether the trash holds anything. */
		if (place == FILE_PLACE_TRASH) {
			if (trashed)
				snprintf(count, sizeof(count), LN_("%zu 项", (long)trashed), trashed);
			else
				snprintf(count, sizeof(count), "%s", L_("空"));
			text_right(p, r.x + r.width - 8, r.y + (r.height - 14) / 2, 13, trashed ? MUTE : DIM, count);
		}
	}
	fill(p, rect(FW_PLACE_X + 14, y, FW_PLACE_W - 28, 1), 0, RULE);
	y += 12;
	/* A row per device the kernel has mounted under /media, under the
	 * places and over the hints of the keys; the hints follow the devices
	 * down and yield when the devices reach the bottom of the sidebar.
	 * The wallpaper picker keeps the sidebar it has always had. */
	if (!view->wallpaper) {
		for (size_t i = 0; i < device_count; ++i) {
			struct files_rect r = rect(FW_PLACE_X + 6, y + (int)i * FW_DEVICE_ROW,
						   FW_PLACE_W - 12, FW_DEVICE_H);
			const struct file_device_info *dev = &device_cache[i];
			int current = (int)i == device_current;
			uint32_t ink = current ? ACCENT : INK, paper = SIDE;

			if (current) {
				fill(p, r, 8, FOCUS);
				fill(p, rect(r.x, r.y + 6, 3, r.height - 12), 1, ACCENT);
				paper = FOCUS;
			}
			glyph(p, GLYPH_DEVICE, r.x + 8, r.y + (FW_DEVICE_H - 20) / 2, 20,
			      current ? ACCENT : MUTE, paper);
			{
				/* The label is the mount point's own name, cut with the
				 * ellipsis where it will not fit; a read-only medium
				 * says so at the right edge, and the label keeps the
				 * room that mark needs. */
				int room = r.width - 40;

				if (dev->readonly) {
					const char *mark = L_("只读");
					int mark_room = measure(p, 12, mark) + (desktop_lang_is_en() ? 12 : 6);

					text_right(p, r.x + r.width - 8, r.y + (FW_DEVICE_H - 12) / 2, 12, DIM, mark);
					room -= mark_room;
				}
				text(p, r.x + 34, r.y + (FW_DEVICE_H - 14) / 2, room, 14, ink, dev->label);
			}
		}
		/* the hints follow the devices down; with no device the
		 * sidebar is the one it has always been, to the pixel */
		if (device_count)
			y += (int)device_count * FW_DEVICE_ROW + 8;
	}
	{
		/* The English words of the wider hints break at spaces and the
		 * rows that follow follow them down; the Chinese rows keep
		 * their step. A hint that would run past the bottom of the
		 * sidebar is left out rather than drawn over what sits under
		 * it (the English tier only; the Chinese rows all fit). */
		int bottom = FW_BODY_Y + FW_HEADER_H + FW_ROWS * FW_ROW_H, at = y;

		for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); ++i) {
			const char *line = view->wallpaper ? (i < sizeof(picking) / sizeof(picking[0]) ? picking[i] : NULL) : hints[i];
			int room = FW_PLACE_W - 28, need, rows_of;

			if (!line)
				continue;
			need = desktop_lang_is_en() ? label_room(p, 13, L_(line)) : 0;
			rows_of = need > 2 * room - 12 ? 3 : need > room ? 2 : 1;
			if (at + (rows_of - 1) * 20 + 13 > bottom)
				break;		/* the English tier only; the Chinese rows all fit */
			lines(p, FW_PLACE_X + 14, at, room, 13, rows_of, MUTE, L_(line));
			at += 22 + (rows_of - 1) * 20;
		}
	}
}

/* The entry is on the clipboard to be moved: it is shown dimmed. */
static int is_cut(const struct files_ui *view, const struct file_entry *entry)
{
	const struct file_browser *b = &view->browser;
	size_t length;
	char path[PATH_MAX];

	if (file_browser_clipboard_op(b) != FILE_CLIPBOARD_CUT)
		return 0;
	length = (size_t)snprintf(path, sizeof(path), "%s/%s", b->current_path, entry->name);
	if (length >= sizeof(path))
		return 0;
	for (size_t i = 0; i < b->clipboard_count; ++i)
		if (b->clipboard[i] && !strcmp(b->clipboard[i], path))
			return 1;
	return 0;
}

static int picture(const char *name)
{
	const char *dot = strrchr(name, '.');

	return dot && (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg") || !strcasecmp(dot, ".png") ||
		       !strcasecmp(dot, ".bmp") || !strcasecmp(dot, ".webp") || !strcasecmp(dot, ".gif"));
}

static void list_draw(struct paint *p, struct files_ui *view)
{
	const struct file_browser *b = &view->browser;
	struct files_rect list = list_rect(), track, thumb;
	size_t total = b->total_count;
	int focus = focused(view), height;
	char size[32], when[48];
	struct tm local;
	const char *empty = b->search[0] ? L_("没有找到匹配的项目。") : view->wallpaper ? L_("这个文件夹里没有图片。") : L_("这个文件夹是空的。");

	fill(p, list, 10, BLANK);
	text(p, list.x + 52, list.y + 7, 300, 14, b->sort_field == FILE_SORT_NAME ? ACCENT : MUTE, L_("名称"));
	if (b->sort_field == FILE_SORT_NAME)
		glyph(p, b->sort_desc ? GLYPH_DOWN : GLYPH_UP, list.x + 88, list.y + 4, 20, ACCENT, BLANK);
	text_right(p, list.x + 566, list.y + 7, 14, b->sort_field == FILE_SORT_SIZE ? ACCENT : MUTE, L_("大小"));
	if (b->sort_field == FILE_SORT_SIZE)
		glyph(p, b->sort_desc ? GLYPH_DOWN : GLYPH_UP, list.x + 420, list.y + 4, 20, ACCENT, BLANK);
	text(p, list.x + 590, list.y + 7, 200, 14, b->sort_field == FILE_SORT_MTIME ? ACCENT : MUTE, L_("修改时间"));
	if (b->sort_field == FILE_SORT_MTIME)
		glyph(p, b->sort_desc ? GLYPH_DOWN : GLYPH_UP, list.x + 670, list.y + 4, 20, ACCENT, BLANK);
	fill(p, rect(list.x + 4, list.y + FW_HEADER_H - 1, list.width - 8, 1), 0, RULE);
	for (int row = 0; row < FW_ROWS; ++row) {
		size_t index = view->scroll + (size_t)row;
		const struct file_entry *entry = file_browser_entry(b, index);
		struct files_rect r = row_rect(row);
		int selected, is_focus, folder, faint;
		uint32_t ink, paper;

		if (!entry)
			break;
		folder = S_ISDIR(entry->info.st_mode);
		selected = file_browser_is_selected(b, index);
		is_focus = (int)index == focus;
		paper = selected ? FOCUS : BLANK;
		if (is_focus) {
			fill(p, r, 7, ACCENT);
			fill(p, rect(r.x + 1, r.y + 1, r.width - 2, r.height - 2), 6, paper);
		} else if (selected) {
			fill(p, r, 7, paper);
		}
		if (selected)
			fill(p, rect(r.x, r.y + 8, 3, r.height - 16), 1, ACCENT);
		if (folder)
			canvas_ui_folder_art(p->s, p->x + r.x + 10, p->y + r.y + 5, 26);
		else
			glyph(p, picture(entry->name) ? GLYPH_PICTURE : GLYPH_FILE, r.x + 12, r.y + 7, 24, MUTE, paper);
		faint = entry->name[0] == '.' || is_cut(view, entry);
		ink = faint ? DIM : INK;
		text(p, r.x + 46, r.y + (r.height - 17) / 2, 400, 17, ink, entry->name);
		if (!folder) {
			size_text(size, sizeof(size), (uintmax_t)entry->info.st_size);
			text_right(p, list.x + 566, r.y + (r.height - 15) / 2, 15, faint ? DIM : MUTE, size);
		}
		if (localtime_r(&entry->info.st_mtime, &local))
			strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &local);
		else
			snprintf(when, sizeof(when), "%s", L_("时间未知"));
		text(p, list.x + 590, r.y + (r.height - 15) / 2, 230, 15, faint ? DIM : MUTE, when);
	}
	if (total > FW_ROWS) {
		track = rect(list.x + list.width - 10, list.y + FW_HEADER_H + 4, 6, FW_ROWS * FW_ROW_H - 8);
		height = track.height * FW_ROWS / (int)total;
		if (height < 24)
			height = 24;
		thumb = rect(track.x, track.y + (track.height - height) * (int)view->scroll / ((int)total - FW_ROWS),
			     track.width, height);
		fill(p, track, 3, RULE);
		fill(p, thumb, 3, THUMB);
	}
	if (!total) {
		int width = measure(p, 18, empty);
		int room = desktop_lang_is_en() ? width + 22 : width + 4;

		text(p, list.x + (list.width - width) / 2, list.y + 190, room, 18, b->error ? WARN : MUTE, empty);
		if (b->error) {
			const char *reason = files_ui_errno_text(file_browser_last_errno(b));

			width = measure(p, 15, reason);
			text(p, list.x + (list.width - width) / 2, list.y + 222, width + 4, 15, WARN, reason);
		}
	}
}

static void name_draw(struct paint *p, struct files_ui *view, const char *preedit)
{
	struct files_rect r = name_rect(view);
	struct files_text_style style = { INK, BLANK, view->name_error ? WARN : RING, SELECTED, DIM, ACCENT, 17 };

	if (!view->name_old[0]) {
		/* A new folder is named in a row of its own above the list. */
		fill(p, rect(FW_LIST_X + 6, FW_BODY_Y + FW_HEADER_H + 2, FW_LIST_W - 18, FW_ROW_H - 4), 7, FOCUS);
		canvas_ui_folder_art(p->s, p->x + FW_LIST_X + 16, p->y + FW_BODY_Y + FW_HEADER_H + 7, 26);
	}
	files_text_draw(p->s, &view->name_box, p->x + r.x, p->y + r.y, r.width, r.height, &style, 1, NULL, preedit);
}

static void status_draw(struct paint *p, struct files_ui *view)
{
	const struct file_browser *b = &view->browser;
	size_t selected = file_browser_selected_count(b), clip = file_browser_clipboard_count(b);
	char left[96], right[96];

	if (b->search[0])
		snprintf(left, sizeof(left), LN_("匹配 %zu 项", (long)b->total_count), b->total_count);
	else
		snprintf(left, sizeof(left), LN_("%zu 个项目", (long)b->total_count), b->total_count);
	if (selected)
		snprintf(left + strlen(left), sizeof(left) - strlen(left), L_("   已选 %zu 项"), selected);
	text(p, FW_PLACE_X + 4, FW_STATUS_Y, 270, 15, MUTE, left);
	if (view->message[0])
		text(p, 300, FW_STATUS_Y, 540, 15, view->message_error ? WARN : INK, view->message);
	else if (view->wallpaper)
		text(p, 300, FW_STATUS_Y, 540, 15, MUTE, L_("选中图片后按 Enter，或点「设为壁纸」。"));
	right[0] = '\0';
	if (clip)
		snprintf(right, sizeof(right), LN_("剪贴板：%s %zu 项", (long)clip),
			 file_browser_clipboard_op(b) == FILE_CLIPBOARD_CUT ? L_("剪切") : L_("复制"), clip);
	else if (b->total_count > FW_ROWS)
		snprintf(right, sizeof(right), "%zu / %zu", view->scroll + 1, b->total_count);
	if (right[0])
		text_right(p, FW_WIDTH - 16, FW_STATUS_Y, 15, MUTE, right);
}

static void menu_draw(struct paint *p, struct files_ui *view)
{
	struct files_rect menu = menu_rect(view);

	fill(p, rect(menu.x + 4, menu.y + 5, menu.width, menu.height), 10, SHADOW);
	fill(p, menu, 10, MENU);
	for (size_t i = 0; i < view->item_count; ++i) {
		const struct files_item *item = &view->items[i];
		struct files_rect row = menu_row_rect(view, (int)i);
		uint32_t ink = item->enabled ? INK : DIM, paper = MENU;

		if (item->separator)
			fill(p, rect(row.x + 8, row.y - FW_MENU_GAP / 2 - 1, row.width - 16, 1), 0, RULE);
		if ((int)i == view->menu_item && item->enabled) {
			fill(p, row, 6, FOCUS);
			ink = ACCENT;
			paper = FOCUS;
		}
		if (item->checked)
			glyph(p, GLYPH_CHECK, row.x + 12, row.y + (row.height - 20) / 2, 20, ACCENT, paper);
		{
			int room = row.width - (item->hint[0] ? 132 : 52);

			if (desktop_lang_is_en() && measure(p, 16, item->label) + 16 > room)
				room = measure(p, 16, item->label) + 16;
			text(p, row.x + 40, row.y + (row.height - 16) / 2, room, 16, ink, item->label);
		}
		if (item->hint[0])
			text_right(p, row.x + row.width - 10, row.y + (row.height - 14) / 2, 14, MUTE, item->hint);
	}
}

static void dialog_draw(struct paint *p, struct files_ui *view)
{
	struct files_rect r = rect((FW_WIDTH - FW_DIALOG_W) / 2, (FW_HEIGHT - FW_DIALOG_H) / 2, FW_DIALOG_W, FW_DIALOG_H);
	const char *title = "";
	char body[PATH_MAX + NAME_MAX + 192];
	const char *name = view->dialog_name;

	switch (view->dialog) {
	case FILES_DIALOG_PASTE:
		title = L_("替换同名项目");
		if (view->dialog_no_replace) {
			/* Every conflict of this paste is a file meeting a
			 * folder: none of the answers replaces anything. */
			title = L_("这里是一个文件夹");
			if (view->dialog_count == 1)
				snprintf(body, sizeof(body), L_("「%s」在这里是一个文件夹，不会替换。"), name);
			else
				snprintf(body, sizeof(body), L_("要粘贴的项目里有 %zu 个在这里是文件夹，不会替换。"),
					 view->dialog_count);
		} else if (view->dialog_count == 1) {
			snprintf(body, sizeof(body), L_("「%s」在这里已经存在。替换会把原来的项目放进回收站。"), name);
		} else {
			snprintf(body, sizeof(body),
				 L_("要粘贴的项目里有 %zu 个在这里已经存在，例如「%s」。替换会把原来的项目放进回收站。"),
				 view->dialog_count, name);
		}
		break;
	case FILES_DIALOG_MERGE:
		/* A move and a copy ask the same question at a same-name
		 * folder. 合并 pours the entries in one by one (and asks the
		 * old question at a same-name file); 替换 swaps the old folder
		 * out whole: it goes into the Trash, and can be restored from
		 * there. */
		title = file_browser_clipboard_op(&view->browser) == FILE_CLIPBOARD_COPY ?
			L_("复制到同名文件夹") : L_("移动到同名文件夹");
		if (view->dialog_count == 1)
			snprintf(body, sizeof(body),
				 L_("「%s」在这里已经有一个同名的文件夹。合并会并进去；替换会把原来的整个文件夹放进回收站。"), name);
		else if (file_browser_clipboard_op(&view->browser) == FILE_CLIPBOARD_COPY)
			snprintf(body, sizeof(body),
				 L_("要复制的项目里有 %zu 个在这里已经有同名的文件夹，例如「%s」。合并会并进去；替换会把原来的文件夹放进回收站。"),
				 view->dialog_count, name);
		else
			snprintf(body, sizeof(body),
				 L_("要移动的项目里有 %zu 个同名的文件夹，例如「%s」。合并会并进去；替换会把原来的文件夹放进回收站。"),
				 view->dialog_count, name);
		break;
	case FILES_DIALOG_MERGE_ASK:
		/* The file question of a merging paste: which name is taken
		 * where (the engine says it), that the answer decides this
		 * entry and every same-name entry still to come in this move,
		 * and what 取消 of the question spares. When the name belongs
		 * to a folder, the body also says why there is no 替换; when
		 * there is one, it says where the old entry goes. */
		title = file_browser_clipboard_op(&view->browser) == FILE_CLIPBOARD_COPY ?
			L_("复制到同名文件夹") : L_("移动到同名文件夹");
		if (view->dialog_reason[0])
			snprintf(body, sizeof(body),
				 L_("%s%s这个答案也用于这次粘贴里其余的同名文件。取消：剩下的不再粘贴，已粘贴的保留。"),
				 view->dialog_reason, view->dialog_no_replace ? "" : L_("替换会把原来的项目放进回收站。"));
		else
			snprintf(body, sizeof(body),
				 L_("「%s」在这里已存在。%s这个答案也用于这次粘贴里其余的同名文件。取消：剩下的不再粘贴，已粘贴的保留。"),
				 name, view->dialog_no_replace ? "" : L_("替换会把原来的项目放进回收站。"));
		break;
	case FILES_DIALOG_RENAME:
		title = L_("名称已被使用");
		if (view->dialog_no_replace)
			snprintf(body, sizeof(body), L_("「%s」在这里是一个文件夹，文件不会替换它。"), name);
		else
			snprintf(body, sizeof(body),
				 L_("这里已经有「%s」。要替换它，还是换一个名字？替换会把原来的项目放进回收站。"), name);
		break;
	case FILES_DIALOG_RESTORE:
		title = L_("原来的位置已被占用");
		if (view->dialog_mismatch)
			snprintf(body, sizeof(body), L_("这个条目的记录指向另一个名字的文件：%s。"),
				 view->dialog_path[0] ? view->dialog_path : name);
		else if (view->dialog_no_replace)
			snprintf(body, sizeof(body), L_("「%s」原来的位置是 %s，那里现在是一个文件夹，不会替换。"),
				 name, view->dialog_path);
		else
			snprintf(body, sizeof(body),
				 L_("「%s」原来的位置是 %s，那里现在有一个同名的项目。替换会把原来的项目放进回收站。"),
				 name, view->dialog_path);
		break;
	case FILES_DIALOG_DELETE:
		title = L_("彻底删除");
		if (view->dialog_count == 1)
			snprintf(body, sizeof(body), L_("将彻底删除「%s」，之后无法恢复。"), name);
		else
			snprintf(body, sizeof(body), L_("将彻底删除 %zu 个项目，之后无法恢复。"), view->dialog_count);
		break;
	case FILES_DIALOG_EMPTY:
		title = L_("清空回收站");
		snprintf(body, sizeof(body), LN_("回收站里的 %zu 个项目将被彻底删除，之后无法恢复。", (long)view->dialog_count), view->dialog_count);
		break;
	case FILES_DIALOG_EJECT_BUSY:
		/* The helper said the device is in use. The sentence is the
		 * eject result's own - one source of the words about ejecting
		 * - and the question offers one way out. */
		title = L_("设备正在使用");
		snprintf(body, sizeof(body), "%s", file_eject_result_text("E_BUSY"));
		break;
	default:
		body[0] = '\0';
		break;
	}
	fill(p, rect(r.x + 5, r.y + 6, r.width, r.height), 14, SHADOW);
	fill(p, r, 14, ACCENT);
	fill(p, rect(r.x + 2, r.y + 2, r.width - 4, r.height - 4), 12, BLANK);
	text(p, r.x + 24, r.y + 20, r.width - 48, 20, INK, title);
	lines(p, r.x + 24, r.y + 62, r.width - 48, 17, 2, MUTE, body);
	for (int item = 0; item < dialog_count(view); ++item) {
		struct files_rect b = dialog_button_rect(view, item);
		int current = item == view->dialog_item;
		/* The answer that takes something away for good is the danger:
		 * the first of 删除 and 清空回收站 and of the rename question,
		 * and the merge's 替换 (its second button — 合并, the first,
		 * keeps what the destination had). A question whose answers
		 * all keep the destination has none. */
		int danger = (item == 0 && !view->dialog_no_replace &&
			      view->dialog != FILES_DIALOG_PASTE &&
			      view->dialog != FILES_DIALOG_RESTORE &&
			      view->dialog != FILES_DIALOG_MERGE &&
			      view->dialog != FILES_DIALOG_MERGE_ASK &&
			      view->dialog != FILES_DIALOG_EJECT_BUSY) ||
			     (item == 1 && view->dialog == FILES_DIALOG_MERGE);
		/* The label of a button, in the tier on show: the factory tier
		 * takes the size whose strokes stay whole (see
		 * FW_DIALOG_LABEL); the English words keep the size that fits
		 * their longest one on the button. */
		int label_size = desktop_lang_is_en() ? 16 : FW_DIALOG_LABEL;

		fill(p, b, 8, current ? (danger ? WARN : ACCENT) : HOVER);
		text(p, b.x, b.y + (b.height - label_size) / 2, b.width, label_size,
		     current ? BLANK : INK, L_(dialog_label(view, item)));
	}
}

void files_ui_draw(struct files_ui *view, struct surface *s, int left, int top, const char *preedit)
{
	struct paint paint = { s, left, top };

	devices_refresh(&view->browser);
	toolbar_draw(&paint, view, preedit);
	path_draw(&paint, view);
	sidebar_draw(&paint, view);
	list_draw(&paint, view);
	if (view->focus == FILES_FOCUS_NAME)
		name_draw(&paint, view, preedit);
	status_draw(&paint, view);
	if (view->menu != FILES_MENU_NONE)
		menu_draw(&paint, view);
	if (view->dialog != FILES_DIALOG_NONE)
		dialog_draw(&paint, view);
}

void files_ui_title(const struct files_ui *view, char *out, size_t cap)
{
	const struct file_browser *b = &view->browser;
	char root[NAME_MAX + 1];

	if (view->wallpaper) {
		snprintf(out, cap, "%s", L_("选择壁纸图片"));
		return;
	}
	if (b->depth > 1) {
		snprintf(out, cap, L_("文件管理器 · %s"), b->folder[b->depth - 1]);
		return;
	}
	root_label(view, root, sizeof(root));
	snprintf(out, cap, L_("文件管理器 · %s"), root);
}

int files_ui_text_at(const struct files_ui *view, int left, int top, int x, int y)
{
	if (view->focus == FILES_FOCUS_DIALOG || view->focus == FILES_FOCUS_MENU)
		return 0;
	if (view->focus == FILES_FOCUS_NAME)
		return inside(name_rect(view), x - left, y - top);
	return inside(search_rect(view), x - left, y - top);
}

int files_ui_focus_field(struct files_ui *view, int left, int top, struct canvas_text_field *field)
{
	struct files_rect r;
	struct files_text *box;

	if (view->focus == FILES_FOCUS_NAME) {
		r = name_rect(view);
		box = &view->name_box;
	} else if (view->focus == FILES_FOCUS_SEARCH) {
		r = search_rect(view);
		r.x += 32;
		r.width -= 36;
		box = &view->search_box;
	} else {
		return 0;
	}
	*field = (struct canvas_text_field){ left + r.x, top + r.y, r.width, r.height, box->buf, box->cap,
					     &box->length, &box->cursor, &box->anchor };
	return 1;
}

/* -------------------------------------------------------------------------
 * Pointer
 * ------------------------------------------------------------------------- */

static int row_at(const struct files_ui *view, int x, int y)
{
	struct files_rect list = list_rect();
	int row, index;

	if (!inside(list, x, y) || y < list.y + FW_HEADER_H)
		return -1;
	row = (y - list.y - FW_HEADER_H) / FW_ROW_H;
	if (row >= FW_ROWS)
		return -1;
	index = (int)view->scroll + row;
	return index < (int)view->browser.total_count ? index : -1;
}

static enum files_ui_result tool_run(struct files_ui *view, const struct files_ui_host host, int tool)
{
	struct file_browser *b = &view->browser;
	const struct file_entry *entry;
	int index = focused(view);

	if (!tool_enabled(view, tool)) {
		/* A tool that writes into the open folder says why it is out
		 * here, in one line of the status line (a place of root's, a
		 * read-only medium); the rest stays quiet, as before. */
		if ((tool == TOOL_NEW || tool == TOOL_PASTE) && !b->in_trash &&
		    !file_browser_dir_writable(b))
			say(view, 1, "%s", L_("这个文件夹不能写入，不能在这里新建或粘贴。"));
		return FILES_UI_HANDLED;
	}
	switch (tool) {
	case TOOL_BACK: moved(view, file_browser_back(b), L_("后退失败")); break;
	case TOOL_FORWARD: moved(view, file_browser_forward(b), L_("前进失败")); break;
	case TOOL_UP: up(view); break;
	case TOOL_NEW: new_folder(view); break;
	case TOOL_COPY: copy_out(view, 0); break;
	case TOOL_CUT: copy_out(view, 1); break;
	case TOOL_PASTE: paste(view); break;
	case TOOL_DELETE:
		if (b->in_trash)
			ask_delete(view);
		else
			trash(view);
		break;
	case TOOL_EJECT: eject_run(view, eject_device_of()); break;
	case TOOL_USE:
		entry = index >= 0 ? file_browser_entry(b, (size_t)index) : NULL;
		return entry && !S_ISDIR(entry->info.st_mode) ? choose(view, host, entry) : FILES_UI_HANDLED;
	case TOOL_SORT:
		menu_open(view, FILES_MENU_SORT, -1, tool_rect(view, TOOL_SORT).x, FW_TOOLBAR_Y + FW_TOOLBAR_H + 4);
		break;
	case TOOL_REFRESH: refresh(view); break;
	case TOOL_HIDDEN: hidden(view); break;
	default: break;
	}
	return FILES_UI_HANDLED;
}

enum files_ui_result files_ui_click(struct files_ui *view, const struct files_ui_host host, int x, int y,
				    int ctrl, int shift)
{
	struct file_browser *b = &view->browser;
	int at_x = x - host.left, at_y = y - host.top, row, tool;
	int64_t now = now_ms();

	/* A pointer press that the list's row path does not finish (a menu, a
	 * dialog, a tool, a place, a crumb, the header, the boxes) breaks a
	 * pending double click: click, right click, click again must not open. */
	if (view->focus == FILES_FOCUS_DIALOG) {
		view->last_row = -1;
		return dialog_click(view, host, at_x, at_y);
	}
	if (view->menu != FILES_MENU_NONE) {
		view->last_row = -1;
		/* A click outside closes the menu and is spent on that. */
		for (int i = 0; i < (int)view->item_count; ++i)
			if (inside(menu_row_rect(view, i), at_x, at_y))
				return menu_run(view, host, i);
		menu_close(view);
		return FILES_UI_HANDLED;
	}
	if (view->focus == FILES_FOCUS_NAME) {
		view->last_row = -1;
		if (!inside(name_rect(view), at_x, at_y))
			name_confirm(view, 1);
		return FILES_UI_HANDLED;
	}
	if (inside(search_rect(view), at_x, at_y)) {
		view->last_row = -1;
		view->focus = FILES_FOCUS_SEARCH;
		view->search_box.cursor = view->search_box.anchor = view->search_box.length;
		return FILES_UI_HANDLED;
	}
	for (tool = 0; tool < TOOL_COUNT; ++tool)
		if (tool != TOOL_SEARCH && tool_shown(view, tool) && inside(tool_rect(view, tool), at_x, at_y)) {
			view->last_row = -1;
			return tool_run(view, host, tool);
		}
	for (int place = 0; place < FILE_PLACE_COUNT; ++place)
		if (inside(place_rect(place), at_x, at_y)) {
			view->last_row = -1;
			goto_place(view, (enum file_place)place);
			return FILES_UI_HANDLED;
		}
	{
		int device = device_row_at(at_x, at_y);

		if (device >= 0) {
			view->last_row = -1;
			goto_device(view, device);
			return FILES_UI_HANDLED;
		}
	}
	for (size_t i = 0; i < view->crumb_count; ++i)
		if (inside(view->crumbs[i], at_x, at_y)) {
			view->last_row = -1;
			crumb(view, view->crumb_level[i]);
			return FILES_UI_HANDLED;
		}
	if (at_y >= FW_BODY_Y && at_y < FW_BODY_Y + FW_HEADER_H && at_x >= FW_LIST_X && at_x < FW_LIST_X + FW_LIST_W) {
		view->last_row = -1;
		sort(view, at_x < FW_LIST_X + 520 ? FILE_SORT_NAME : at_x < FW_LIST_X + 578 ? FILE_SORT_SIZE : FILE_SORT_MTIME);
		return FILES_UI_HANDLED;
	}
	if (inside(list_rect(), at_x, at_y)) {
		row = row_at(view, at_x, at_y);
		if (row < 0) {
			file_browser_select_clear(b);
			view->last_row = -1;
		} else if (row == view->last_row && now - view->last_click < FW_CLICK_MS && !ctrl && !shift) {
			/* The second click of a double click opens the entry. */
			view->last_row = -1;
			return enter(view, host, row);
		} else {
			select_row(view, row, ctrl, shift);
			/* A click with a modifier is not the first click of a double click. */
			view->last_row = ctrl || shift ? -1 : row;
			view->last_click = now;
		}
	} else {
		view->last_row = -1;
	}
	/* Any other click, on the window or on the canvas behind it, leaves the
	 * search box; its text keeps filtering. */
	view->focus = FILES_FOCUS_LIST;
	return FILES_UI_HANDLED;
}

enum files_ui_result files_ui_context(struct files_ui *view, const struct files_ui_host host, int x, int y)
{
	struct file_browser *b = &view->browser;
	int at_x = x - host.left, at_y = y - host.top, row;

	/* Another button between two left ones breaks a pending double click. */
	view->last_row = -1;
	/* Only the window itself has a context menu; the canvas around it keeps its own. */
	if (at_x < 0 || at_y < 0 || at_x >= FW_WIDTH || at_y >= FW_HEIGHT)
		return FILES_UI_IGNORED;
	if (view->focus == FILES_FOCUS_DIALOG || view->focus == FILES_FOCUS_NAME)
		return FILES_UI_HANDLED;
	if (inside(place_rect(FILE_PLACE_TRASH), at_x, at_y)) {
		menu_open(view, FILES_MENU_CONTEXT, -2, at_x, at_y);
		return FILES_UI_HANDLED;
	}
	{
		int device = device_row_at(at_x, at_y);

		if (device >= 0) {
			menu_open(view, FILES_MENU_CONTEXT, -3 - device, at_x, at_y);
			return FILES_UI_HANDLED;
		}
	}
	row = row_at(view, at_x, at_y);
	if (row >= 0 && !file_browser_is_selected(b, (size_t)row))
		(void)file_browser_select_single(b, (size_t)row);
	if (row < 0 && inside(list_rect(), at_x, at_y))
		file_browser_select_clear(b);
	if (row >= 0 || inside(list_rect(), at_x, at_y))
		view->focus = FILES_FOCUS_LIST;
	menu_open(view, FILES_MENU_CONTEXT, row, at_x, at_y);
	return FILES_UI_HANDLED;
}

int files_ui_wheel(struct files_ui *view, const struct files_ui_host host, int x, int y, int wheel)
{
	size_t total = view->browser.total_count, limit = total > FW_ROWS ? total - FW_ROWS : 0, scroll = view->scroll;
	int64_t moved_to = (int64_t)view->scroll - wheel * 3;

	if (!wheel || !inside(list_rect(), x - host.left, y - host.top))
		return 0;
	/* The rows moved under the pointer: the next click is a first click. */
	view->last_row = -1;
	if (moved_to < 0)
		moved_to = 0;
	if (moved_to > (int64_t)limit)
		moved_to = (int64_t)limit;
	view->scroll = (size_t)moved_to;
	return view->scroll != scroll;
}

int files_ui_drag(struct files_ui *view, const struct files_ui_host host, int from_x, int from_y, int x, int y)
{
	struct file_browser *b = &view->browser;
	struct files_rect list = list_rect();
	int at_x = x - host.left, at_y = y - host.top;
	int from = row_at(view, from_x - host.left, from_y - host.top);
	int row = row_at(view, at_x, at_y);

	if (from < 0 || view->focus == FILES_FOCUS_NAME || view->focus == FILES_FOCUS_DIALOG || view->menu != FILES_MENU_NONE)
		return 0;
	/* Above or below the list, still across its width, the range ends at the
	 * first or the last row shown. */
	if (row < 0 && at_x >= list.x && at_x < list.x + list.width) {
		if (at_y < list.y + FW_HEADER_H)
			row = (int)view->scroll;
		else if (at_y >= list.y + list.height)
			row = (int)view->scroll + FW_ROWS - 1;
	}
	if (row < 0 || row >= (int)b->total_count || row == view->drag_row)
		return 0;
	view->drag_row = row;
	view->focus = FILES_FOCUS_LIST;
	(void)file_browser_select_range(b, (size_t)from, (size_t)row);
	return 1;
}

void files_ui_drag_clear(struct files_ui *view)
{
	view->drag_row = -1;
}

/* -------------------------------------------------------------------------
 * Keys
 * ------------------------------------------------------------------------- */

static enum files_ui_result cursor(struct files_ui *view, const struct files_ui_host host, int code, int modifiers)
{
	struct file_browser *b = &view->browser;
	/* The cursor keys without modifiers, and the letter each ends with when
	 * the terminal adds a modifier: ESC [ 1;2D is Shift+Left. */
	static const char *const bare[] = { "\x1b[A", "\x1b[B", "\x1b[D", "\x1b[C", "\x1b[H", "\x1b[F", "\x1b[3~" };
	static const char final[] = { 'A', 'B', 'D', 'C', 'H', 'F', 0 };
	int shift = modifiers & FILES_MOD_SHIFT, step = modifiers & FILES_MOD_CTRL ? FW_ROWS : 1;
	int index = focused(view), total = (int)b->total_count;
	struct files_text *box = view->focus == FILES_FOCUS_NAME ? &view->name_box : &view->search_box;
	char sequence[8];
	size_t length;

	/* A text box has the cursor keys: with Shift they select. */
	if (view->focus == FILES_FOCUS_NAME || view->focus == FILES_FOCUS_SEARCH) {
		length = modifiers && final[code] ?
			(size_t)snprintf(sequence, sizeof(sequence), "\x1b[1;%d%c", 1 + modifiers, final[code]) :
			strlen(bare[code]);
		if (!modifiers)
			memcpy(sequence, bare[code], length + 1);
		if (files_text_sequence(box, (const unsigned char *)sequence, length)) {
			if (box == &view->name_box) {
				view->name_error = 0;
				if (view->message_error)
					view->message[0] = '\0';
			}
			return FILES_UI_HANDLED;
		}
		/* Up and Down leave the search box for the list. */
		if (box == &view->name_box || (code != FILES_KEY_UP && code != FILES_KEY_DOWN))
			return FILES_UI_HANDLED;
		view->focus = FILES_FOCUS_LIST;
	}
	if (view->focus == FILES_FOCUS_DIALOG) {
		int count = dialog_count(view);

		if (!shift && (code == FILES_KEY_LEFT || code == FILES_KEY_RIGHT) && count)
			view->dialog_item = (view->dialog_item + count + (code == FILES_KEY_LEFT ? -1 : 1)) % count;
		return FILES_UI_HANDLED;
	}
	if (view->focus == FILES_FOCUS_MENU) {
		if (code == FILES_KEY_UP || code == FILES_KEY_DOWN)
			menu_move(view, code == FILES_KEY_DOWN ? 1 : -1);
		return FILES_UI_HANDLED;
	}
	if (code == FILES_KEY_LEFT) {
		up(view);
		return FILES_UI_HANDLED;
	}
	if (code == FILES_KEY_RIGHT)
		return total ? enter(view, host, index) : FILES_UI_HANDLED;
	if (!total)
		return FILES_UI_HANDLED;
	switch (code) {
	case FILES_KEY_UP: move(view, -step, shift); break;
	case FILES_KEY_DOWN: move(view, step, shift); break;
	case FILES_KEY_HOME: pick(view, 0, shift); break;
	case FILES_KEY_END: pick(view, total - 1, shift); break;
	case FILES_KEY_DELETE:
		if (shift || b->in_trash)
			ask_delete(view);
		else
			trash(view);
		break;
	default: break;
	}
	return FILES_UI_HANDLED;
}

enum files_ui_result files_ui_arrow(struct files_ui *view, const struct files_ui_host host, enum files_ui_arrow arrow,
				    int shift, int ctrl)
{
	static const int codes[4] = { FILES_KEY_UP, FILES_KEY_DOWN, FILES_KEY_LEFT, FILES_KEY_RIGHT };

	/* A key press puts a pending double click away, as a click anywhere
	   but the same row does: click a row, walk away with the keys, and
	   the next click on that row is a first click again. */
	view->last_row = -1;
	if ((unsigned)arrow < 4)
		return cursor(view, host, codes[arrow], (shift ? FILES_MOD_SHIFT : 0) | (ctrl ? FILES_MOD_CTRL : 0));
	return FILES_UI_HANDLED;
}

enum files_ui_result files_ui_sequence(struct files_ui *view, const struct files_ui_host host, const unsigned char *seq,
				       size_t len)
{
	int code, modifiers;
	/* F2 as the console (ESC [ [ B), xterm (ESC O Q) and a terminal with
	 * functional keys (ESC [ 11~) send it; Ctrl+Enter as ESC [ 13;5u. */
	int f2 = (len == 3 && !memcmp(seq, "\x1bOQ", 3)) || (len == 4 && !memcmp(seq, "\x1b[[B", 4)) ||
		 (len == 5 && !memcmp(seq, "\x1b[11~", 5));
	int confirm = len >= 7 && !memcmp(seq, "\x1b[13;", 5) && seq[len - 1] == 'u';

	/* Any key press puts a pending double click away. */
	view->last_row = -1;

	if (f2 || confirm) {
		if (view->focus == FILES_FOCUS_NAME) {
			if (confirm)
				name_confirm(view, 0);
		} else if (view->focus == FILES_FOCUS_SEARCH) {
			if (confirm)
				view->focus = FILES_FOCUS_LIST;
		} else if (view->focus == FILES_FOCUS_LIST && view->menu == FILES_MENU_NONE) {
			if (f2 && !view->wallpaper)
				rename_start(view);
			else if (confirm)
				return enter(view, host, focused(view));
		}
		return FILES_UI_HANDLED;
	}
	if (!files_cursor_key(seq, len, &code, &modifiers))
		return FILES_UI_IGNORED;
	return cursor(view, host, code, modifiers);
}

enum files_ui_result files_ui_key(struct files_ui *view, const struct files_ui_host host, unsigned char key)
{
	struct file_browser *b = &view->browser;
	int total = (int)b->total_count, index = focused(view);

	/* Any key press puts a pending double click away: click a row, go up
	   a level with the keys, and a click on the same row number within
	   the double click's time is not its second click. */
	view->last_row = -1;

	switch (view->focus) {
	case FILES_FOCUS_NAME:
		name_input(view, &key, 1);
		return FILES_UI_HANDLED;
	case FILES_FOCUS_DIALOG:
		if (key == 27)
			(void)dialog_run(view, host, dialog_count(view) - 1);
		else if (key == '\r' || key == '\n')
			(void)dialog_run(view, host, view->dialog_item);
		else if (key == '\t')
			(void)cursor(view, host, FILES_KEY_RIGHT, 0);
		return FILES_UI_HANDLED;
	case FILES_FOCUS_MENU:
		if (key == 27)
			menu_close(view);
		else if (key == '\r' || key == '\n')
			return menu_run(view, host, view->menu_item);
		return FILES_UI_HANDLED;
	case FILES_FOCUS_SEARCH:
		if (key == 27) {
			if (view->search_box.length) {
				files_text_set(&view->search_box, "");
				(void)file_browser_set_search(b, "");
				files_ui_settle(view);
			} else {
				view->focus = FILES_FOCUS_LIST;
			}
		} else if (key == '\r' || key == '\n') {
			view->focus = FILES_FOCUS_LIST;
		} else {
			(void)files_text_byte(&view->search_box, key);
			if (file_browser_set_search(b, view->search) != 0)
				files_ui_engine_error(view, L_("搜索失败"), NULL);
			files_ui_settle(view);
		}
		return FILES_UI_HANDLED;
	default:
		break;
	}
	switch (key) {
	case 27: return FILES_UI_IGNORED;
	case '\r': case '\n': return total ? enter(view, host, index) : FILES_UI_HANDLED;
	case 8: case 127: up(view); return FILES_UI_HANDLED;
	case ' ':
		if (index >= 0)
			(void)file_browser_select_toggle(b, (size_t)index);
		return FILES_UI_HANDLED;
	case 1: file_browser_select_all(b); return FILES_UI_HANDLED;
	case 3: copy_out(view, 0); return FILES_UI_HANDLED;
	case 24: copy_out(view, 1); return FILES_UI_HANDLED;
	case 22: paste(view); return FILES_UI_HANDLED;
	case 6:
		/* Ctrl+F: the keys go to the search box; typing replaces its text. */
		view->focus = FILES_FOCUS_SEARCH;
		files_text_select_all(&view->search_box);
		return FILES_UI_HANDLED;
	case 14:
		if (!view->wallpaper)
			new_folder(view);
		return FILES_UI_HANDLED;
	case 18: case 'r': refresh(view); return FILES_UI_HANDLED;
	case 'j': move(view, 1, 0); return FILES_UI_HANDLED;
	case 'k': move(view, -1, 0); return FILES_UI_HANDLED;
	case 'u': up(view); return FILES_UI_HANDLED;
	case 'p': move(view, -FW_ROWS, 0); return FILES_UI_HANDLED;
	case ']': move(view, FW_ROWS, 0); return FILES_UI_HANDLED;
	default: break;
	}
	if (key >= '1' && key <= '9') {
		select_row(view, (int)view->scroll + key - '1', 0, 0);
		return FILES_UI_HANDLED;
	}
	return FILES_UI_IGNORED;
}

/* -------------------------------------------------------------------------
 * Life
 * ------------------------------------------------------------------------- */

struct files_ui *files_ui_open(const char *root, int wallpaper)
{
	struct files_ui *view = calloc(1, sizeof(*view));
	struct file_place_info pictures;

	if (!view)
		return NULL;
	if (file_browser_open(&view->browser, root) != 0) {
		files_ui_close(view);
		return NULL;
	}
	snprintf(view->root, sizeof(view->root), "%s", view->browser.root_path);
	view->rooted = root != NULL;
	files_text_init(&view->search_box, view->search, sizeof(view->search));
	files_text_init(&view->name_box, view->name, sizeof(view->name));
	view->menu_target = -1;
	view->menu_item = -1;
	view->drag_row = -1;
	view->last_row = -1;
	view->last_click = -(FW_CLICK_MS + 1);
	if (wallpaper) {
		view->wallpaper = 1;
		(void)file_browser_set_suffixes(&view->browser, ".jpg,.jpeg,.png,.bmp,.webp");
		/* The pictures of the user come first; without that folder, where the window starts. */
		if (file_browser_place_info(&view->browser, FILE_PLACE_PICTURES, &pictures) == 0 && pictures.available)
			(void)file_browser_goto_place(&view->browser, FILE_PLACE_PICTURES);
		(void)file_browser_refresh(&view->browser);
	}
	return view;
}

void files_ui_close(struct files_ui *view)
{
	if (!view)
		return;
	file_browser_close(&view->browser);
	free(view);
}
