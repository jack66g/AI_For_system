/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "canvas_ui.h"
#include "file_browser.h"
#include "files_ui.h"
#include "wallpaper_pick.h"
#include "x11_wire.h"
#include "desktop_lang.h"	/* 界面语言（L_/显示点查表） */
#include "sqlite3.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
	WIDTH = DESKTOP_WIDTH, HEIGHT = DESKTOP_HEIGHT, APP_MOUSE = 256, APP_PIN_MOUSE = APP_MOUSE + APP_PAGE, CANVAS_PIN_MOUSE = 320, OVERVIEW_PICK = 400, DOCK_SOUND = 450, APPS_COLUMNS = 4,
	THUMB_WIDTH = 320, THUMB_HEIGHT = 192,
	FILE_WINDOW_WIDTH = 1100, FILE_WINDOW_HEIGHT = 714, FILE_TITLE_HEIGHT = 54,
	FILE_MINIMIZE_X = 825,
	X11_LEFT = 382, X11_TOP = 174, X11_BORDER = 18, X11_HEADER = 64,
	X11_CONTROLS = 116, X11_GRIP = 26, X11_DOCK_MOUSE = 640,
	X11_MIN_WIDTH = 384, X11_MAX_WIDTH = 1024, X11_BOTTOM = 774,
	GRID_LEFT = 54, GRID_TOP = 170, GRID_WIDTH = 1332, GRID_STEP = 58,
	/* The line of words on show under the dock (the state of the canvas, or
	 * what the last action said), the way canvas_frame draws it. */
	CANVAS_LINE_X = 54, CANVAS_LINE_Y = 805, CANVAS_LINE_SIZE = 16, CANVAS_LINE_UNDER = 8,
	NIGHT = 0x253138, DARK = 0x20292e, PANEL = 0xf6f7f2, INK = 0x24352f,
	WHITE = 0xf2f4ef, SUBTLE = 0xc7d6d2, FOCUS = 0xdcebe6, MUTE = 0x485c54,
	WARN = 0xf4d2a7, DOCK = 0x34454a,
};

/* Bottom dock: system entries on the left, running items centred in the task
 * area, tray on the right. The task area pages horizontally once it overflows. */
enum {
	DOCK_ITEM = 48, DOCK_STEP = 54, DOCK_TASK_LEFT = 160, DOCK_TASK_WIDTH = 828, DOCK_ARROW = 28,
	DOCK_TASKS = 1 + CANVAS_X11_LIMIT, DOCK_MOUSE = 720,
	DOCK_HOVER_DARK = 0x314651, DOCK_ACTIVE_DARK = 0x405966, DOCK_HOVER_LIGHT = 0xc5d9d9,
	DOCK_RUNNING = 0xa3d8e7, DOCK_MENU = 0x14242c,
};

struct canvas_file_window {
	struct canvas_file_window *next;
	struct files_ui *view;	/* the window below its title bar */
	int64_t canvas_id;
	enum canvas_mode back;
	int picking;		/* the window picks a picture for the wallpaper */
	int x, y, moving, drag_x, drag_y, minimized;
	struct canvas_window_binding layout_binding;
};

struct dock_task {
	int key, x, left, right;	/* logical edges; left..right is the visible part */
	const char *name;
	const struct app_icon *art;	/* the application's own icon, when it has one */
	int active, running;
};

static struct canvas_file_window **file_window_at(struct canvas_ui *ui, int64_t owner)
{
	struct canvas_file_window **slot = &ui->file_windows;

	while (*slot && (*slot)->canvas_id != owner)
		slot = &(*slot)->next;
	return slot;
}

static struct canvas_file_window **file_window_slot(struct canvas_ui *ui)
{
	return file_window_at(ui, ui->current.id);
}

static void close_file_window(struct canvas_file_window **slot)
{
	struct canvas_file_window *window = *slot;

	*slot = window->next;
	files_ui_close(window->view);
	free(window);
}

/* The Files window on show: the picker of a wallpaper picture, or the window
 * of the canvas on show. NULL when there is none. */
static struct canvas_file_window *files_shown(struct canvas_ui *ui)
{
	if (ui->mode != CANVAS_FILES)
		return NULL;
	return ui->picker ? ui->picker : *file_window_slot(ui);
}

/* The same, putting the canvas back in order when the Files mode has no
 * window to show (it was closed while the canvas was elsewhere). */
static struct canvas_file_window *files_window(struct canvas_ui *ui)
{
	struct canvas_file_window *window = files_shown(ui);

	if (!window && ui->mode == CANVAS_FILES)
		ui->mode = CANVAS_DESKTOP;
	return window;
}

static struct files_ui_host files_host(struct canvas_ui *ui, const struct canvas_file_window *window)
{
	return (struct files_ui_host){ ui, window->x, window->y };
}

/* What became of an interaction with a Files window: its message for the log
 * and, when the picker has its picture, its closing. */
static enum canvas_control files_after(struct canvas_ui *ui, struct canvas_file_window *window, enum files_ui_result result)
{
	if (window->view->entered) {
		window->view->entered = 0;
		puts("File manager entered a folder.");
	}
	if (result != FILES_UI_CLOSE || !window->picking)
		return CANVAS_STAY;
	close_file_window(&ui->picker);
	ui->mode = CANVAS_APPEARANCE;
	return CANVAS_STAY;
}

/* Esc and the close button end the window: the picker goes back to the
 * appearance panel it came from, a Files window closes. */
static void files_dismiss(struct canvas_ui *ui, struct canvas_file_window *window)
{
	if (window->picking) {
		close_file_window(&ui->picker);
		ui->mode = CANVAS_APPEARANCE;
		puts("Wallpaper picker closed.");
		return;
	}
	ui->mode = window->back;
	close_file_window(file_window_slot(ui));
	puts("File manager closed.");
}

static void panel(struct surface *s, int x, int y, int w, int h, int r, uint32_t color)
{
	int left = x * s->width / WIDTH;
	int top = y * s->height / HEIGHT;

	box(s, left, top, (x + w) * s->width / WIDTH - left,
	    (y + h) * s->height / HEIGHT - top, r * s->width / WIDTH, color);
}

static void writing(struct surface *s, int x, int y, int w, int size, int lines, uint32_t color, const char *value)
{
	int actual = (size * s->width + WIDTH / 2) / WIDTH;

	label(s, x * s->width / WIDTH, y * s->height / HEIGHT, w * s->width / WIDTH,
	      actual < 1 ? 1 : actual, lines, color, value);
}

/* The width a button takes: the one it was given, or what its words need in
 * the tier on show -- the room of its text (surface_text_room) and the 12
 * pixels of air on each side of it. */
static int button_room(struct surface *s, int width, const char *text)
{
	return surface_text_room(s, 18, width - 24, text) + 24;
}

/* Whether a picture of the user's own is the wallpaper on show (as under
 * the appearance panel: while another built-in one is on preview, it is not). */
static int own_wallpaper(const struct canvas_ui *ui, const struct canvas_layout *layout)
{
	return ui->local_picture.rgb && layout->wallpaper == ui->layout.wallpaper;
}

/* The shade the title of a page stands on while a picture of the user's own
 * is the wallpaper, bright or busy as it may be: darkest from the top edge
 * to under the title and its line, then fading out. The built-in wallpapers
 * are dark enough by themselves and get none. */
static void title_shade(struct surface *s)
{
	static const unsigned char ink[3] = { 12, 22, 30 };
	enum { SHADE_TOP = 148, SHADE_BOTTOM = 196, SHADE_ALPHA = 214 };
	int top = SHADE_TOP * s->height / HEIGHT, bottom = SHADE_BOTTOM * s->height / HEIGHT;

	for (int y = 0; y < bottom; ++y) {
		int alpha = y < top || bottom <= top ? SHADE_ALPHA : SHADE_ALPHA * (bottom - y) / (bottom - top);
		unsigned char *line = s->rgb + 3 * (size_t)y * s->width;

		for (int x = 0; x < s->width; ++x)
			for (int c = 0; c < 3; ++c)
				line[3 * x + c] = (unsigned char)((ink[c] * alpha + line[3 * x + c] * (255 - alpha) + 127) / 255);
	}
}

static void hot(struct canvas_ui *ui, int x, int y, int w, int h, int key)
{
	if (ui->hit_count < CANVAS_HITS)
		ui->hits[ui->hit_count++] = (struct canvas_hotspot){ x, y, w, h, key };
}

static void button(struct canvas_ui *ui, struct surface *s, int x, int y, int w,
		   const char *text, int key, int primary)
{
	panel(s, x, y, w, 46, 7, primary ? FOCUS : DOCK);
	writing(s, x + 12, y + 13, w - 24, 18, 1, primary ? INK : WHITE, text);
	if (key)
		hot(ui, x, y, w, 46, key);
}

/* A button that has nothing to do right now: it still answers, with a notice,
 * but its label is dimmed. */
static void dim_button(struct canvas_ui *ui, struct surface *s, int x, int y, int w,
		       const char *text, int key)
{
	panel(s, x, y, w, 46, 7, DOCK);
	writing(s, x + 12, y + 13, w - 24, 18, 1, 0x8a9fa9, text);
	if (key)
		hot(ui, x, y, w, 46, key);
}

static void bar_action(struct canvas_ui *ui, struct surface *s, int x, int w,
		       const char *text, int key, int active)
{
	surface_bar_item(s, x, w, text, active);
	if (key)
		hot(ui, x, DESKTOP_BAR_Y, w, DESKTOP_BAR_ITEM_HEIGHT, key);
}

static void folder_icon(struct surface *s, int x, int y, int size)
{
	panel(s, x, y, size, size, 10, 0xfbdb8e);
	panel(s, x + size / 5, y + size / 4, size * 2 / 7, size / 4, 3, 0xa15a30);
	panel(s, x + size / 5, y + size * 2 / 5, size * 3 / 5, size * 2 / 5, 3, 0xb37342);
	panel(s, x + size / 4, y + size * 3 / 5, size / 2, size / 10, 2, 0xe2a25d);
}

static int x11_on_canvas(const struct canvas_ui *ui, const struct canvas_x11_window *window)
{
	return window->owner && window->owner == ui->current.id;
}

static const char *x11_title(const struct canvas_x11_window *window)
{
	return window->item.id[0] ? window->item.name : L_("时钟");
}

static int uses_dock(enum canvas_mode mode)
{
	return mode == CANVAS_DESKTOP || mode == CANVAS_FILES || mode == CANVAS_X11 ||
	       mode == CANVAS_MANAGE;
}

static const struct canvas_layout *visible_layout(const struct canvas_ui *ui)
{
	return ((ui->mode == CANVAS_DRAFT_REVIEW && !ui->show_base) || ui->mode == CANVAS_APPEARANCE) ?
		&ui->draft : &ui->layout;
}

int canvas_ui_dock_y(const struct canvas_ui *ui)
{
	(void)ui;
	return DESKTOP_DOCK_Y;
}

int canvas_ui_notice_left(const struct canvas_ui *ui)
{
	(void)ui;
	return 0;
}

int canvas_ui_pointer_amber(const struct canvas_ui *ui)
{
	return (uses_dock(ui->mode) || ui->mode == CANVAS_DRAFT_REVIEW || ui->mode == CANVAS_PREVIEW ||
		ui->mode == CANVAS_APPEARANCE) && visible_layout(ui)->cursor == CANVAS_CURSOR_AMBER;
}

/* Files keeps its drawn folder when the original artwork is unavailable. */
static void file_art(struct surface *s, int x, int y, int size)
{
	if (!surface_icon(s, DESKTOP_ICON_FILES, x, y, size, 0))
		folder_icon(s, x, y, size);
}

static void dock_pill(struct surface *s, int x, int y, int width, int active, int hovered, int light)
{
	if (active > 0 || hovered)
		panel(s, x, y + 4, width, 44, 9, light ? DOCK_HOVER_LIGHT : active > 0 ? DOCK_ACTIVE_DARK : DOCK_HOVER_DARK);
}

static const char *error_text(enum canvas_result result);

/* The sentence the frame keeps on the line under the dock (canvas_frame draws
 * it there): which words are on show is the frame's own knowledge, and the
 * tips of the dock keep clear of them with it. Empty when the line is blank. */
static const char *canvas_line_text(const struct canvas_ui *ui)
{
	if (ui->mode == CANVAS_RENAME && ui->name_overflow)
		return L_("名称超过长度限制，请删减。");
	if (ui->app_notice[0])
		return ui->app_notice;
	if (ui->mode == CANVAS_DRAFT_REVIEW && ui->result == CANVAS_STALE) {
		if (ui->review == CANVAS_REVIEW_PIN)
			return L_("画布已更新。按 Esc 返回应用列表重新预览。");
		if (ui->review == CANVAS_REVIEW_TIMER)
			return L_("画布已更新。按 Esc 重开组件面板。");
		return L_("目标画布已更新。按 Esc 重新选择目标并预览。");
	}
	return error_text(ui->result);
}

/* The panel of a tip above a hovered dock icon: as wide as its text needs,
 * measured with the face that draws the row (surface_text_width), so the long
 * words of the input method pill open the panel instead of ending in an
 * ellipsis. Short tips keep the width they have always shown; only a name
 * longer than the cap is still cut. A tip of an icon whose panel would lie
 * over the line of words on show under the dock rises whole above the line
 * instead — the tips of the tray never reach it and keep their place. */
static void dock_tip(const struct canvas_ui *ui, struct surface *s, int x, int y, const char *name)
{
	const char *said = canvas_line_text(ui);
	struct tip_block line = { 0, 0, 0, 0 };
	struct tip_panel tip;

	if (said[0]) {
		int wide = surface_text_width(s, CANVAS_LINE_SIZE, said);

		line.left = CANVAS_LINE_X;
		line.top = CANVAS_LINE_Y;
		line.right = CANVAS_LINE_X + (wide * WIDTH + s->width - 1) / s->width;
		if (line.right > CANVAS_LINE_X + GRID_WIDTH + CANVAS_LINE_SIZE)
			line.right = CANVAS_LINE_X + GRID_WIDTH + CANVAS_LINE_SIZE;
		line.bottom = CANVAS_LINE_Y + CANVAS_LINE_SIZE + CANVAS_LINE_UNDER;
	}
	tip = surface_dock_tip_panel(x, y, surface_text_width(s, 16, name), s->width, said[0] ? &line : NULL);
	panel(s, tip.left, tip.top, tip.width, DOCK_TIP_HEIGHT, 8, 0x182830);
	writing(s, tip.left + DOCK_TIP_BEFORE, tip.top + 9, tip.width - DOCK_TIP_PAD, 16, 1, WHITE, name);
}

static uint32_t dock_ink(const struct canvas_ui *ui, int dim)
{
	int light = visible_layout(ui)->theme == CANVAS_LIGHT;

	return light ? (dim ? 0x70868d : 0x29444c) : (dim ? 0x8a9fa9 : 0xecf3f4);
}

/* A system entry or tray button of the dock. */
static void dock_entry(struct canvas_ui *ui, struct surface *s, int x, int width, int key,
		       enum desktop_icon icon, const char *name, int active, int dim)
{
	int y = DESKTOP_DOCK_Y, light = visible_layout(ui)->theme == CANVAS_LIGHT;
	int live = uses_dock(ui->mode);
	int hovered = live && !ui->dock_menu && ui->dock_hover == key;
	int size = icon == DESKTOP_ICON_SPACES ? 28 : icon == DESKTOP_ICON_SETTINGS ? 26 : 24;

	dock_pill(s, x, y, width, active, hovered, light);
	surface_icon(s, icon, x + (width - size) / 2, y + (DESKTOP_DOCK_HEIGHT - size) / 2, size, dock_ink(ui, dim));
	if (live)
		hot(ui, x, y + 4, width, 44, key);
	if (hovered)
		dock_tip(ui, s, x, y, name);
}

/* The theme icon of a running X11 application, looked up once per slot. */
static const struct app_icon *x11_dock_art(struct canvas_ui *ui, size_t slot, const struct app_item *item)
{
	struct app_icon *icon = &ui->dock_icons[slot];

	if (item->id[0] && !icon->rgba && !ui->dock_art_tried[slot]) {
		ui->dock_art_tried[slot] = 1;
		app_catalog_icon(&ui->apps, item, icon);
	}
	return icon->rgba ? icon : NULL;
}

/* Pinned entries first, then the windows of this canvas in launch order. */
static int dock_tasks(struct canvas_ui *ui, struct dock_task tasks[DOCK_TASKS])
{
	/* The picker of a wallpaper picture is a Files window to the task area as well. */
	struct canvas_file_window *files = ui->picker ? ui->picker : *file_window_slot(ui);
	int count = 0;

	if (ui->files_pinned || files)
		tasks[count++] = (struct dock_task){ .key = 'f', .name = L_("文件 · F"),
			.running = files != NULL, .active = ui->mode == CANVAS_FILES };
	if (ui->mode != CANVAS_MANAGE)
		for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
			const struct canvas_x11_window *window = &ui->x11[i];

			if (!x11_on_canvas(ui, window))
				continue;
			tasks[count++] = (struct dock_task){ .key = X11_DOCK_MOUSE + (int)i, .name = x11_title(window),
				.art = x11_dock_art(ui, i, &window->item), .running = 1,
				.active = ui->mode == CANVAS_X11 && i == ui->x11_active };
		}
	return count;
}

struct dock_view {
	int left, right;	/* visible span of the task area */
	int start;		/* logical left edge of the first task */
	int max_scroll;
};

static int dock_span(void)
{
	return DOCK_TASK_WIDTH - 2 * (DOCK_ARROW + 4);
}

/* Centre the tasks, or page them between two arrows once they overflow. Keeps dock_scroll in range. */
static struct dock_view dock_view_get(struct canvas_ui *ui, int count)
{
	struct dock_view view = { DOCK_TASK_LEFT, DOCK_TASK_LEFT + DOCK_TASK_WIDTH, 0, 0 };
	int width = count * DOCK_STEP - (count ? DOCK_STEP - DOCK_ITEM : 0);

	if (width > DOCK_TASK_WIDTH) {
		view.max_scroll = width - dock_span();
		if (ui->dock_scroll > view.max_scroll)
			ui->dock_scroll = view.max_scroll;
		if (ui->dock_scroll < 0)
			ui->dock_scroll = 0;
		view.left += DOCK_ARROW + 4;
		view.right -= DOCK_ARROW + 4;
		view.start = view.left - ui->dock_scroll;
	} else {
		ui->dock_scroll = 0;
		view.start = DOCK_TASK_LEFT + (DOCK_TASK_WIDTH - width) / 2;
	}
	return view;
}

static struct dock_view dock_task_items(struct canvas_ui *ui, struct surface *s, struct dock_task *tasks, int count)
{
	struct dock_view view = dock_view_get(ui, count);
	int y = DESKTOP_DOCK_Y, light = visible_layout(ui)->theme == CANVAS_LIGHT;
	int live = uses_dock(ui->mode);

	for (int i = 0; i < count; ++i) {
		struct dock_task *task = &tasks[i];
		int x = view.start + i * DOCK_STEP;
		int right = x + DOCK_ITEM < view.right ? x + DOCK_ITEM : view.right;
		int hovered = live && !ui->dock_menu && ui->dock_hover == task->key;

		task->x = x;
		task->left = x > view.left ? x : view.left;
		task->right = right;
		if (task->left >= right)
			continue;
		dock_pill(s, x, y, DOCK_ITEM, task->active, hovered || (ui->dock_menu && task->key == 'f'), light);
		if (task->art)
			surface_rgba_icon(s, x + 10, y + 10, 28, task->art->rgba,
					  (int)task->art->width, (int)task->art->height);
		else if (task->key == 'f')
			file_art(s, x + 10, y + 10, 28);
		else
			surface_icon(s, DESKTOP_ICON_WINDOW, x + 10, y + 10, 28, dock_ink(ui, 0));
		if (task->running)
			panel(s, x + (task->active ? 12 : 18), y + 43, task->active ? 24 : 12, 3, 1, DOCK_RUNNING);
		if (live)
			hot(ui, task->left, y + 4, task->right - task->left, 44, task->key);
		if (hovered)
			dock_tip(ui, s, task->left, y, task->name);
	}
	return view;
}

static void dock_arrow(struct canvas_ui *ui, struct surface *s, int x, int key, const char *glyph, int enabled)
{
	int y = DESKTOP_DOCK_Y, light = visible_layout(ui)->theme == CANVAS_LIGHT;
	int live = uses_dock(ui->mode);
	int hovered = live && enabled && !ui->dock_menu && ui->dock_hover == key;

	if (hovered)
		panel(s, x, y + 4, DOCK_ARROW, 44, 9, light ? DOCK_HOVER_LIGHT : DOCK_HOVER_DARK);
	writing(s, x + 8, y + 16, 14, 18, 1, dock_ink(ui, !enabled), glyph);
	if (live && enabled)
		hot(ui, x, y + 4, DOCK_ARROW, 44, key);
}

/* The input method indicator: keyboard glyph and the script in use now. The
 * shell keeps ui->ime in step with the composer's 中/英 switch, so the pill
 * says what the workspace button says. Without a pinyin service every field
 * takes English directly; the pill then says so dimmed, and, while the shell
 * can still start the engine again (ui->ime_retry), offers that relaunch. */
static void dock_ime(struct canvas_ui *ui, struct surface *s)
{
	int x = DESKTOP_DOCK_IME_X, y = DESKTOP_DOCK_Y, live = uses_dock(ui->mode);
	int light = visible_layout(ui)->theme == CANVAS_LIGHT;
	int hovered = live && !ui->dock_menu && ui->dock_hover == 'i';
	int chinese = ui->ime > 0, absent = ui->ime < 0;
	int text = x + 27, room;
	uint32_t ink = chinese ? WHITE : dock_ink(ui, absent);

	panel(s, x, y + 9, DESKTOP_DOCK_IME_W, 34, 7,
	      chinese ? 0x145647 :
	      light ? (hovered ? 0xb3cccc : DOCK_HOVER_LIGHT) : (hovered ? DOCK_HOVER_DARK : 0x263a45));
	if (!surface_icon(s, DESKTOP_ICON_KEYBOARD, x + 6, y + 17, 18, ink))
		text = x + 17;
	room = DESKTOP_DOCK_IME_W - (text - x) - 1;
	/* One ideograph is as wide as the font: centre it in the room after the glyph. */
	writing(s, text + room / 2 - 8, y + 17, room / 2 + 8, 16, 1, ink, chinese ? L_("中") : L_("英"));
	if (live)
		hot(ui, x, y + 4, DESKTOP_DOCK_IME_W, 44, 'i');
	if (hovered)
		dock_tip(ui, s, x, y, absent ? (ui->ime_retry ? L_("英文直接输入 · 拼音不可用 · 点击或 Ctrl+空格重新启动") :
					   L_("英文直接输入 · 拼音输入法不可用")) :
			 chinese ? L_("中文 · 拼音 · 点击或 Ctrl+空格切到英文") :
			 L_("英文直接输入 · 点击或 Ctrl+空格切到拼音"));
}

/* Files stays in the task area across restarts: its row lives in the canvas
 * store's database beside the edge preferences. The table is additive, so a
 * workspace written here still opens with an older shell. */
#define CANVAS_DATABASE "workspaces.db"
#define DOCK_SCHEMA "CREATE TABLE IF NOT EXISTS dock_settings(one INTEGER PRIMARY KEY CHECK(one=1)," \
	" files_pinned INTEGER NOT NULL CHECK(files_pinned IN (0,1)))"

static void files_pinned_load(struct canvas_ui *ui, const char *directory)
{
	char path[PATH_MAX];
	sqlite3_stmt *q;

	/* Pinned is what a workspace without a row means. */
	ui->files_pinned = 1;
	if (snprintf(path, sizeof(path), "%s/" CANVAS_DATABASE, directory) >= (int)sizeof(path) ||
	    sqlite3_open_v2(path, &ui->dock, SQLITE_OPEN_READWRITE | SQLITE_OPEN_NOFOLLOW, NULL)) {
		if (ui->dock)
			sqlite3_close(ui->dock);
		ui->dock = NULL;
		return;
	}
	sqlite3_busy_timeout(ui->dock, 600);
	if (sqlite3_exec(ui->dock, DOCK_SCHEMA, NULL, NULL, NULL) != SQLITE_OK)
		return;
	q = NULL;
	if (sqlite3_prepare_v2(ui->dock, "SELECT files_pinned FROM dock_settings WHERE one=1", -1, &q, NULL) == SQLITE_OK &&
	    sqlite3_step(q) == SQLITE_ROW)
		ui->files_pinned = sqlite3_column_int(q, 0) == 1;
	sqlite3_finalize(q);
}

static void files_pinned_set(struct canvas_ui *ui, int pinned)
{
	sqlite3_stmt *q;
	size_t used;
	int saved = 0;

	ui->files_pinned = pinned;
	snprintf(ui->app_notice, sizeof(ui->app_notice), "%s", pinned ? L_("已把「文件」固定到任务栏。") :
		 L_("已取消固定「文件」。文件窗口打开时它仍会出现在任务栏。"));
	if (ui->dock) {
		q = NULL;
		if (sqlite3_prepare_v2(ui->dock, "INSERT INTO dock_settings(one,files_pinned) VALUES(1,?1)"
					" ON CONFLICT(one) DO UPDATE SET files_pinned=excluded.files_pinned",
					-1, &q, NULL) == SQLITE_OK) {
			sqlite3_bind_int(q, 1, pinned);
			saved = sqlite3_step(q) == SQLITE_DONE;
		}
		sqlite3_finalize(q);
	}
	if (!saved) {
		used = strlen(ui->app_notice);
		snprintf(ui->app_notice + used, sizeof(ui->app_notice) - used, "%s",
			 L_("本次有效，但没能写入画布状态。"));
	}
	puts(pinned ? "File manager pinned to the taskbar." : "File manager unpinned from the taskbar.");
}

static int dock_page(void)
{
	return dock_span() / DOCK_STEP * DOCK_STEP;
}

static void dock_scroll_by(struct canvas_ui *ui, int delta)
{
	struct dock_task tasks[DOCK_TASKS];
	int count = dock_tasks(ui, tasks);

	(void)dock_view_get(ui, count);
	ui->dock_scroll += delta;
	(void)dock_view_get(ui, count);
}

int canvas_ui_wheel(struct canvas_ui *ui, int x, int y, int wheel)
{
	int before = ui->dock_scroll;

	if (!wheel)
		return 0;
	if (uses_dock(ui->mode) && x >= DOCK_TASK_LEFT && x < DOCK_TASK_LEFT + DOCK_TASK_WIDTH &&
	    y >= canvas_ui_dock_y(ui) && y < HEIGHT)
		dock_scroll_by(ui, -wheel * DOCK_STEP);
	else if (ui->mode == CANVAS_FILES) {
		/* Over the list of the Files window the wheel scrolls the list. */
		struct canvas_file_window *window = files_shown(ui);

		if (window)
			return files_ui_wheel(window->view, files_host(ui, window), x, y, wheel);
	}
	return ui->dock_scroll != before;
}

static enum canvas_control dock_control(struct canvas_ui *ui, int key, int menu)
{
	if (key == DOCK_MOUSE)
		dock_scroll_by(ui, -dock_page());
	else if (key == DOCK_MOUSE + 1)
		dock_scroll_by(ui, dock_page());
	else if (menu && key == DOCK_MOUSE + 2)
		files_pinned_set(ui, 0);
	else if (menu && key == DOCK_MOUSE + 3)
		files_pinned_set(ui, 1);
	return CANVAS_STAY;
}

/* Right click menu of the Files task: keep it in the task area with or without a window. */
static void dock_pin_menu(struct canvas_ui *ui, struct surface *s, int anchor_x, int present)
{
	int x = anchor_x - 74;
	int y = DESKTOP_DOCK_Y - 58;

	if (x < 8)
		x = 8;
	if (x > WIDTH - 156)
		x = WIDTH - 156;
	panel(s, x, y, 148, 58, 10, DOCK_MENU);
	button(ui, s, x + 6, y + 6, 136,
	       ui->files_pinned ? L_("取消固定") : present ? L_("固定到任务栏") : L_("固定「文件」"),
	       DOCK_MOUSE + (ui->files_pinned ? 2 : 3), 0);
}

static void desktop_dock(struct canvas_ui *ui, struct surface *s, const struct desktop_readings *status,
			 int64_t count, int notices_open, int settings_open)
{
	struct dock_task tasks[DOCK_TASKS];
	int task_count = dock_tasks(ui, tasks);
	int y = DESKTOP_DOCK_Y, light = visible_layout(ui)->theme == CANVAS_LIGHT;
	struct dock_view view;

	surface_dock_bar(s, 0, WIDTH, y, light);
	view = dock_task_items(ui, s, tasks, task_count);
	/* Repaint outside the task area: running items never reach the system entries or the tray. */
	surface_dock_bar(s, 0, view.left, y, light);
	surface_dock_bar(s, view.right, WIDTH - view.right, y, light);
	surface_dock_divider(s, 140, y, light);
	surface_dock_divider(s, DESKTOP_DOCK_TRAY_X, y, light);
	/* Left system entries */
	dock_entry(ui, s, 18, DOCK_ITEM, 'm', DESKTOP_ICON_APPS, L_("应用 · M"), 0, 0);
	dock_entry(ui, s, 74, DOCK_ITEM, 'd', DESKTOP_ICON_SPACES, L_("画布总览 · D"), 0, 0);
	if (view.max_scroll) {
		dock_arrow(ui, s, DOCK_TASK_LEFT, DOCK_MOUSE, "<", ui->dock_scroll > 0);
		dock_arrow(ui, s, DOCK_TASK_LEFT + DOCK_TASK_WIDTH - DOCK_ARROW, DOCK_MOUSE + 1, ">",
			   ui->dock_scroll < view.max_scroll);
	}
	/* Right system tray: input method, network, sound, settings, notification bell, clock */
	dock_ime(ui, s);
	dock_entry(ui, s, DESKTOP_DOCK_NET_X, DOCK_ITEM, 'z', DESKTOP_ICON_NETWORK,
		   status->network_ready ? L_("本地网络已连接") : L_("暂无网络连接"), 0, !status->network_ready);
	dock_entry(ui, s, DESKTOP_DOCK_SOUND_X, DOCK_ITEM, DOCK_SOUND, DESKTOP_ICON_SOUND,
		   status->audio_ready ? L_("音频设备已检测到") : L_("暂无音频设备"), 0, !status->audio_ready);
	dock_entry(ui, s, DESKTOP_DOCK_SETTINGS_X, DOCK_ITEM, 's', DESKTOP_ICON_SETTINGS, L_("设置 · F10"), settings_open, 0);
	dock_entry(ui, s, DESKTOP_DOCK_NOTICE_X, DOCK_ITEM, 'n', DESKTOP_ICON_BELL, L_("通知 · F9"), notices_open, 0);
	if (count > 0)
		panel(s, DESKTOP_DOCK_NOTICE_X + 30, y + 11, 8, 8, 4, 0xffc37d);
	surface_dock_clock_at(s, y, light);
	if (uses_dock(ui->mode) && ui->dock_menu) {
		int found = 0;

		for (int i = 0; i < task_count; ++i)
			if (tasks[i].key == 'f') {
				dock_pin_menu(ui, s, tasks[i].x + DOCK_ITEM / 2, 1);
				found = 1;
				break;
			}
		if (!found && !ui->files_pinned)
			dock_pin_menu(ui, s, DOCK_TASK_LEFT + DOCK_TASK_WIDTH / 2, 0);
	}
}

/* The dock button under the pointer, or 0 when the pointer is elsewhere. */
static int dock_item_at(const struct canvas_ui *ui, int x, int y)
{
	int top = canvas_ui_dock_y(ui);

	if (!uses_dock(ui->mode))
		return 0;
	for (size_t i = 0; i < ui->hit_count; ++i) {
		const struct canvas_hotspot *hit = &ui->hits[i];

		if (hit->y == top + 4 && x >= hit->x && x < hit->x + hit->width &&
		    y >= top + 4 && y < top + 48)
			return hit->key;
	}
	return 0;
}

int canvas_ui_dock_hover(struct canvas_ui *ui, int x, int y)
{
	int key = x >= 0 ? dock_item_at(ui, x, y) : 0;

	if (ui->dock_hover == key)
		return 0;
	ui->dock_hover = key;
	return 1;
}

static void draw_manage(struct canvas_ui *ui, struct surface *s)
{
	char title[CANVAS_NAME];

	panel(s, 42, 474, 259, 342, 14, DARK);
	canvas_title_display(ui->current.title, title, sizeof(title));
	writing(s, 60, 488, 223, 17, 1, SUBTLE, title);
	button(ui, s, 58, 522, 227, L_("外观"), 'w', 0);
	button(ui, s, 58, 569, 227, L_("组件"), 'g', 0);
	button(ui, s, 58, 616, 227, L_("版本历史"), 'h', 0);
	button(ui, s, 58, 663, 227, L_("更换布局"), 'l', 0);
	button(ui, s, 58, 710, 227, L_("画布改名"), 't', 0);
	button(ui, s, 58, 757, 227, L_("返回文字控制台"), 'q', 0);
}

static const char *error_text(enum canvas_result result)
{
	switch (result) {
	case CANVAS_OK: return "";
	case CANVAS_STALE: return L_("此画布有更新。先回桌面列表重开，再预览。");
	case CANVAS_MISSING: return L_("未找到这张画布或所选版本。");
	case CANVAS_INVALID: return L_("名称、布局或版本超出支持范围。");
	case CANVAS_UNCHANGED: return L_("当前布局已与此版本一致。");
	default: return L_("无法读取或提交画布。已保存的版本保留。");
	}
}

static const char *origin_text(enum canvas_origin origin)
{
	switch (origin) {
	case CANVAS_TEMPLATE: return L_("从出厂模板新建");
	case CANVAS_COPY: return L_("从另一画布新建");
	case CANVAS_APPLY: return L_("应用布局");
	case CANVAS_RESTORE: return L_("恢复旧版本");
	case CANVAS_RESET: return L_("恢复出厂布局");
	}
	return L_("未知来源");
}

static void format_time(char *out, size_t capacity, time_t seconds, const char *format)
{
	struct tm local;

	if (!localtime_r(&seconds, &local) || !strftime(out, capacity, format, &local))
		snprintf(out, capacity, "%s", L_("时间不可用"));
}

static void time_text(char *out, size_t capacity, int64_t ms, const char *format)
{
	format_time(out, capacity, ms < 0 ? time(NULL) : (time_t)(ms / 1000), format);
}

static void set_list(struct canvas_ui *ui, int64_t offset)
{
	size_t count = 0;

	ui->result = canvas_list(ui->store, offset, ui->list, CANVAS_PAGE + 1, &count);
	ui->count = count > CANVAS_PAGE ? CANVAS_PAGE : count;
	ui->more = count > CANVAS_PAGE;
	if (ui->result != CANVAS_OK)
		ui->count = ui->more = 0;
	ui->list_offset = offset;
	ui->selected = 0;
	ui->overview_focus = 0;
	ui->overview_menu = 0;
	if (ui->mode == CANVAS_SWITCHER)
		for (size_t i = 0; i < ui->count; ++i)
			ui->overview_loaded[i] = canvas_load(ui->store, ui->list[i].id, ui->list[i].revision,
							     &ui->overview_layout[i]) == CANVAS_OK;
}

int canvas_ui_open(struct canvas_ui *ui, const char *directory)
{
	ui->x11_active = CANVAS_X11_LIMIT;
	ui->files_pinned = 1;
	ui->dock_scroll = 0;
	ui->dock_menu = 0;
	memset(ui->dock_art_tried, 0, sizeof(ui->dock_art_tried));
	snprintf(ui->state_dir, sizeof(ui->state_dir), "%s", directory ? directory : "");
	ui->store = canvas_open(directory);
	if (ui->store)
		files_pinned_load(ui, directory);
	return ui->store ? 0 : -1;
}

static void clear_app_icons(struct canvas_ui *ui)
{
	for (size_t i = 0; i < APP_PAGE; ++i) {
		app_icon_clear(&ui->app_icons[i]);
		ui->app_page[i] = NULL;
	}
}

static void clear_pins(struct canvas_ui *ui)
{
	for (size_t i = 0; i < CANVAS_TILES; ++i) {
		app_icon_clear(&ui->pins[i].icon);
		ui->pins[i].id[0] = 0;
	}
	ui->pin_selected = CANVAS_TILES;
}

void canvas_ui_close(struct canvas_ui *ui)
{
	while (ui->file_windows)
		close_file_window(&ui->file_windows);
	if (ui->picker)
		close_file_window(&ui->picker);
	clear_app_icons(ui);
	clear_pins(ui);
	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i)
		app_icon_clear(&ui->dock_icons[i]);
	wallpaper_clear(&ui->wallpaper);
	for (size_t i = 0; i < CANVAS_WALLPAPERS; ++i) {
		free(ui->overview_art[i]);
		ui->overview_art[i] = NULL;
	}
	wallpaper_picture_clear(&ui->local_picture);
	wallpaper_picture_clear(&ui->thumbnail);
	app_catalog_close(&ui->apps);
	if (ui->dock)
		sqlite3_close(ui->dock);
	ui->dock = NULL;
	canvas_close(ui->store);
	ui->store = NULL;
}

void canvas_ui_switcher(struct canvas_ui *ui)
{
	ui->dock_menu = 0;
	if (ui->mode == CANVAS_SWITCHER) {
		ui->mode = ui->overview_back;
		return;
	}
	ui->overview_back = ui->mode == CANVAS_HIDDEN || ui->mode == CANVAS_X11 || ui->mode == CANVAS_FILES ?
		ui->mode : CANVAS_DESKTOP;
	ui->overview_active = ui->overview_back == CANVAS_HIDDEN ? 0 : ui->current.id;
	ui->app_notice[0] = 0;
	ui->mode = CANVAS_SWITCHER;
	ui->overview_move = 0;
	ui->overview_drag = 0;
	int64_t recent = ui->overview_active, offset = 0;

	if (!recent)
		canvas_current(ui->store, &recent);
	if (recent > 0)
		canvas_position(ui->store, recent, &offset);
	set_list(ui, offset / CANVAS_PAGE * CANVAS_PAGE);
	for (size_t i = 0; i < ui->count; ++i)
		if (ui->list[i].id == recent)
			ui->overview_focus = i + 1;
	puts("Desktop switcher opened.");
}

int canvas_ui_offer(struct canvas_ui *ui, const char *reply)
{
	ui->draft_kind = canvas_draft_read(reply, ui->original_draft, &ui->draft, &ui->change);
	if (ui->draft_kind == CANVAS_DRAFT_INVALID)
		return -1;
	ui->review = CANVAS_REVIEW_AI;
	ui->app_notice[0] = 0;
	ui->mode = CANVAS_DRAFT_TARGET;
	int64_t offset = 0;

	if (ui->draft_kind == CANVAS_DRAFT_CHANGE)
		canvas_position(ui->store, ui->change.id, &offset);
	set_list(ui, offset / CANVAS_PAGE * CANVAS_PAGE);
	if (ui->draft_kind == CANVAS_DRAFT_CHANGE)
		for (size_t i = 0; i < ui->count; ++i)
			if (ui->list[i].id == ui->change.id)
				ui->selected = i;
	puts("Canvas draft target requested.");
	return 0;
}

static void start_history(struct canvas_ui *ui, int64_t offset)
{
	size_t count = 0;

	ui->mode = CANVAS_HISTORY;
	ui->app_notice[0] = 0;
	ui->result = canvas_history(ui->store, ui->current.id, offset, ui->history, CANVAS_PAGE + 1, &count);
	ui->count = count > CANVAS_PAGE ? CANVAS_PAGE : count;
	ui->more = count > CANVAS_PAGE;
	if (ui->result != CANVAS_OK)
		ui->count = ui->more = 0;
	ui->history_offset = offset;
	ui->selected = 0;
}

void canvas_ui_refresh_reminders(struct canvas_ui *ui, int show_list)
{
	int64_t now = (int64_t)time(NULL);

	if (!ui->store)
		return;
	ui->reminders_result = canvas_reminder_count(ui->store, now, &ui->reminders_total);
	ui->reminders_count = 0;
	if (ui->reminders_result != CANVAS_OK) {
		ui->reminders_total = 0;
		return;
	}
	if (!show_list || !ui->reminders_total)
		return;
	if (ui->reminders_offset >= ui->reminders_total)
		ui->reminders_offset = (ui->reminders_total - 1) / CANVAS_PAGE * CANVAS_PAGE;
	ui->reminders_result = canvas_reminder_list(ui->store, now, ui->reminders_offset, ui->reminders,
						  CANVAS_PAGE, &ui->reminders_count);
	if (ui->reminders_result != CANVAS_OK)
		ui->reminders_count = 0;
}

void canvas_ui_hide(struct canvas_ui *ui)
{
	if (ui->mode == CANVAS_FILES || ui->mode == CANVAS_APPS)
		clear_app_icons(ui);
	/* The picker belongs to the appearance panel of the canvas on show. */
	if (ui->picker)
		close_file_window(&ui->picker);
	ui->dock_menu = 0;
	ui->mode = CANVAS_HIDDEN;
	wallpaper_clear(&ui->wallpaper);
}

static void adopt_canvas(struct canvas_ui *ui, const struct canvas_summary *row, const struct canvas_layout *layout)
{
	if (ui->mode == CANVAS_FILES)
		clear_app_icons(ui);
	ui->current = *row;
	/* Each canvas keeps the wallpaper of its own. */
	wallpaper_pick_load(ui);
	ui->layout = *layout;
	ui->app_notice[0] = 0;
	ui->dock_menu = 0;
	ui->dock_scroll = 0;
	clear_pins(ui);
	ui->mode = CANVAS_DESKTOP;
}

static void use_canvas(struct canvas_ui *ui, int64_t id, int select)
{
	struct canvas_summary row;
	struct canvas_layout layout;

	ui->result = canvas_find(ui->store, id, &row);
	if (ui->result == CANVAS_OK)
		ui->result = canvas_load(ui->store, id, row.revision, &layout);
	if (ui->result == CANVAS_OK && select)
		ui->result = canvas_select(ui->store, id);
	if (ui->result != CANVAS_OK)
		return;
	adopt_canvas(ui, &row, &layout);
	puts("Canvas opened.");
}

int canvas_ui_resume(struct canvas_ui *ui)
{
	int64_t id;

	if (!ui->store)
		return 0;
	if (canvas_current(ui->store, &id) == CANVAS_OK) {
		use_canvas(ui, id, 0);
		if (ui->result == CANVAS_OK)
			return 1;
	}
	if (canvas_neighbor(ui->store, 0, 1, &id) != CANVAS_OK)
		return 0;
	use_canvas(ui, id, 1);
	return ui->result == CANVAS_OK;
}

void canvas_ui_step(struct canvas_ui *ui, int direction)
{
	if (!ui->store ||
	    (ui->mode != CANVAS_HIDDEN && ui->mode != CANVAS_DESKTOP && ui->mode != CANVAS_FILES &&
	     ui->mode != CANVAS_SWITCHER && ui->mode != CANVAS_X11))
		return;
	int64_t current = ui->mode == CANVAS_SWITCHER ? ui->overview_active :
			  ui->mode == CANVAS_HIDDEN ? 0 : ui->current.id;
	int64_t neighbor;

	if (!current && direction < 0)
		return;
	enum canvas_result result = canvas_neighbor(ui->store, current, direction, &neighbor);

	if (result == CANVAS_OK) {
		use_canvas(ui, neighbor, 1);
	} else if (result == CANVAS_MISSING && current && direction < 0) {
		canvas_ui_hide(ui);
		puts("AI workspace opened.");
	} else if (result != CANVAS_MISSING) {
		ui->result = result;
	}
}

static int project_change(struct canvas_ui *ui, unsigned mask)
{
	char base[CANVAS_LAYOUT_BYTES + 1], projected[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_layout next;

	if (canvas_copy_body(ui->store, ui->current.id, ui->current.revision, base, sizeof(base)) != CANVAS_OK ||
	    canvas_layout_project(base, ui->original_draft, mask, projected, &next) ||
	    !canvas_draft_keeps_registered_apps(&ui->layout, &next)) {
		strcpy(ui->app_notice, L_("这组改动不能应用。请检查位置、组件和已固定应用。"));
		return -1;
	}
	strcpy(ui->draft_body, projected);
	ui->draft = next;
	ui->change_selected = mask;
	ui->diff = canvas_layout_diff(&ui->layout, &ui->draft);
	ui->app_notice[0] = 0;
	return 0;
}

static void review_draft(struct canvas_ui *ui, int64_t id)
{
	if (ui->draft_kind == CANVAS_DRAFT_CHANGE && id != ui->change.id) {
		strcpy(ui->app_notice, L_("这份草稿绑定了另一张画布。请打开原目标。"));
		puts("Canvas draft target does not match.");
		return;
	}
	use_canvas(ui, id, 0);
	if (ui->result != CANVAS_OK) {
		ui->mode = CANVAS_DRAFT_TARGET;
		return;
	}
	if (ui->draft_kind == CANVAS_DRAFT_CHANGE) {
		if (ui->current.revision != ui->change.revision) {
			ui->mode = CANVAS_DRAFT_TARGET;
			strcpy(ui->app_notice, L_("画布版本已经变化。请基于当前版生成一份新草稿。"));
			puts("Canvas draft base changed.");
			return;
		}
		if (project_change(ui, ui->change.sections)) {
			ui->mode = CANVAS_DRAFT_TARGET;
			puts("Canvas changes rejected.");
			return;
		}
	} else {
		char base[CANVAS_LAYOUT_BYTES + 1];

		ui->result = canvas_copy_body(ui->store, id, ui->current.revision, base, sizeof(base));
		if (ui->result != CANVAS_OK) {
			ui->mode = CANVAS_DRAFT_TARGET;
			return;
		}
		if (ui->draft_kind == CANVAS_DRAFT_TIMER_ADD) {
			enum canvas_pin_result added = canvas_layout_add_timer(base, ui->draft_body, &ui->draft);

			if (added != CANVAS_PIN_OK) {
				ui->mode = CANVAS_DRAFT_TARGET;
				strcpy(ui->app_notice, added == CANVAS_PIN_EXISTS ? L_("这张画布已有提醒卡片。") :
				       added == CANVAS_PIN_FULL ? L_("这张画布放不下提醒卡片。") : L_("无法预览提醒卡片。"));
				puts("Canvas draft timer unavailable.");
				return;
			}
		} else if (canvas_layout_replace_tiles(base, ui->original_draft, ui->draft_body, &ui->draft)) {
			ui->mode = CANVAS_DRAFT_TARGET;
			ui->result = CANVAS_INVALID;
			return;
		}
		if (!canvas_draft_keeps_registered_apps(&ui->layout, &ui->draft)) {
			ui->mode = CANVAS_DRAFT_TARGET;
			strcpy(ui->app_notice, L_("草稿包含新的应用快捷方式。请先在应用列表固定。"));
			puts("Canvas draft contains an unpinned app.");
			return;
		}
	}
	ui->diff = canvas_layout_diff(&ui->layout, &ui->draft);
	ui->show_base = 0;
	ui->mode = CANVAS_DRAFT_REVIEW;
	puts("Canvas draft review opened.");
}

static int draft_changed(const struct canvas_ui *ui)
{
	return ui->diff.added || ui->diff.removed || ui->diff.changed || ui->diff.grid ||
	       ui->diff.wallpaper || ui->diff.dock || ui->diff.style || ui->diff.windows;
}

static void apply_draft(struct canvas_ui *ui)
{
	if (!draft_changed(ui)) {
		ui->result = CANVAS_UNCHANGED;
		return;
	}
	if (ui->review == CANVAS_REVIEW_PIN) {
		struct app_item current;

		if (app_catalog_resolve(&ui->apps, ui->pin_registration.id, &current) ||
		    !app_catalog_registration_matches(&current, &ui->pin_registration)) {
			ui->result = CANVAS_STALE;
			strcpy(ui->app_notice, L_("应用登记已变化。返回应用列表刷新后再固定。"));
			puts("Canvas pin registration changed.");
			return;
		}
	}
	ui->result = canvas_apply(ui->store, ui->current.id, ui->current.revision, ui->draft_body);
	if (ui->result == CANVAS_OK) {
		puts(ui->review == CANVAS_REVIEW_PIN ? "Canvas app pinned." :
		     ui->review == CANVAS_REVIEW_TIMER ? "Canvas timer layout applied." : "Canvas draft applied.");
		if (ui->review == CANVAS_REVIEW_PIN)
			clear_app_icons(ui);
		ui->review = CANVAS_REVIEW_AI;
		use_canvas(ui, ui->current.id, 0);
		if (ui->result == CANVAS_OK)
			strcpy(ui->app_notice, L_("已应用。按 H 查看历史，可恢复此前的版本。"));
	} else if (ui->result == CANVAS_STALE) {
		puts("Canvas draft base changed.");
	}
}

static void create(struct canvas_ui *ui, int64_t source, int64_t revision)
{
	int64_t id;

	ui->result = canvas_create(ui->store, source, revision, &id);
	if (ui->result == CANVAS_OK) {
		puts("Canvas created.");
		use_canvas(ui, id, 0);
	}
}

static void preview_template(struct canvas_ui *ui, size_t index, enum canvas_origin origin)
{
	const char *body = canvas_template_body(index);
	char base[CANVAS_LAYOUT_BYTES + 1];

	if (!body ||
	    (origin == CANVAS_APPLY ?
	     canvas_copy_body(ui->store, ui->current.id, ui->current.revision, base, sizeof(base)) != CANVAS_OK ||
	     canvas_layout_replace_tiles(base, body, ui->draft_body, &ui->layout) :
	     canvas_layout_read(body, strlen(body), &ui->layout))) {
		ui->result = CANVAS_INVALID;
		return;
	}
	if (ui->mode != CANVAS_PREVIEW)
		ui->preview_back = ui->mode;
	ui->preview_template = index;
	ui->preview_kind = origin;
	ui->mode = CANVAS_PREVIEW;
	ui->result = CANVAS_OK;
	puts("Canvas layout preview.");
}

static void preview_history(struct canvas_ui *ui, int64_t revision)
{
	ui->result = canvas_load(ui->store, ui->current.id, revision, &ui->layout);
	if (ui->result != CANVAS_OK)
		return;
	ui->preview_back = CANVAS_HISTORY;
	ui->preview_kind = CANVAS_RESTORE;
	ui->preview_revision = revision;
	ui->mode = CANVAS_PREVIEW;
	puts("Canvas revision preview.");
}

static void commit_preview(struct canvas_ui *ui)
{
	const struct canvas_summary *current = &ui->current;

	switch (ui->preview_kind) {
	case CANVAS_RESTORE:
		ui->result = canvas_restore(ui->store, current->id, current->revision, ui->preview_revision);
		break;
	case CANVAS_RESET:
		ui->result = canvas_reset(ui->store, current->id, current->revision);
		break;
	default:
		ui->result = canvas_apply(ui->store, current->id, current->revision, ui->draft_body);
		break;
	}
	if (ui->result == CANVAS_OK) {
		puts("Canvas version committed.");
		use_canvas(ui, current->id, 0);
	}
}

static void apply_appearance(struct canvas_ui *ui)
{
	char current[CANVAS_LAYOUT_BYTES + 1], styled[CANVAS_LAYOUT_BYTES + 1], reason[160];
	struct canvas_diff diff = canvas_layout_diff(&ui->layout, &ui->draft);

	if (!diff.wallpaper && !diff.style && !diff.dock)
		return;
	ui->result = canvas_copy_body(ui->store, ui->current.id, ui->current.revision, current, sizeof(current));
	if (ui->result != CANVAS_OK)
		return;
	if (canvas_layout_set_appearance(current, &ui->draft, styled)) {
		ui->result = CANVAS_INVALID;
		return;
	}
	ui->result = canvas_apply(ui->store, ui->current.id, ui->current.revision, styled);
	if (ui->result == CANVAS_OK) {
		/* Another built-in wallpaper applied for good ends the picture of the
		 * user's own that stood in for the old one. */
		int own = diff.wallpaper && ui->local_picture.rgb;
		int kept = own && wallpaper_pick_restore(ui, reason, sizeof(reason)) != 0;

		use_canvas(ui, ui->current.id, 0);
		strcpy(ui->app_notice, kept ? L_("壁纸已保存。本地壁纸这次不再显示，但没能从画布状态里去掉。") :
			own ? L_("壁纸已保存，本地壁纸已去掉。") : L_("外观已保存，可从版本历史恢复。"));
		puts(diff.style || diff.dock ? "Canvas appearance applied." : "Canvas wallpaper applied.");
	}
}

/* The built-in wallpaper as a small picture, decoded once. NULL for the plain
 * colour and when the picture cannot be read. */
static const unsigned char *thumbnail_pixels(struct canvas_ui *ui, enum canvas_wallpaper choice)
{
	if (choice == CANVAS_PLAIN)
		return NULL;
	if (!ui->overview_art[choice]) {
		struct wallpaper_canvas decoded = {0};
		struct surface thumbnail = {
			.width = THUMB_WIDTH, .height = THUMB_HEIGHT,
			.rgb = malloc((size_t)THUMB_WIDTH * THUMB_HEIGHT * 3),
		};

		if (thumbnail.rgb && !wallpaper_draw(&decoded, choice, &thumbnail))
			ui->overview_art[choice] = thumbnail.rgb;
		else
			free(thumbnail.rgb);
		wallpaper_clear(&decoded);
	}
	return ui->overview_art[choice];
}

static void thumbnail_art(struct canvas_ui *ui, struct surface *s, enum canvas_wallpaper choice,
			  int x, int y, int width, int height)
{
	const unsigned char *pixels = thumbnail_pixels(ui, choice);

	if (!pixels)
		return;
	int left = x * s->width / WIDTH, top = y * s->height / HEIGHT;
	int span = (x + width) * s->width / WIDTH - left;
	int rows = (y + height) * s->height / HEIGHT - top;

	for (int row = 0; row < rows; ++row) {
		unsigned char *dst = s->rgb + 3 * ((size_t)(top + row) * s->width + left);
		const unsigned char *src = pixels + 3 * (size_t)(row * THUMB_HEIGHT / rows) * THUMB_WIDTH;

		for (int col = 0; col < span; ++col)
			memcpy(dst + 3 * col, src + 3 * (col * THUMB_WIDTH / span), 3);
	}
}

/* The wallpaper the canvas shows, as a small rounded picture in the appearance
 * panel: the picture of the user's own when one is set, else the built-in
 * wallpaper. It fills the rectangle the way the wallpaper fills the desktop. */
static void wallpaper_thumb(struct canvas_ui *ui, struct surface *s, int x, int y, int width, int height)
{
	const unsigned char *pixels = ui->thumbnail.rgb;
	static const unsigned char paper[3] = { 0x20, 0x29, 0x2e };
	int source_w = ui->thumbnail.width, source_h = ui->thumbnail.height;
	int left = x * s->width / WIDTH, top = y * s->height / HEIGHT;
	int span = (x + width) * s->width / WIDTH - left, rows = (y + height) * s->height / HEIGHT - top;
	int radius = 8 * s->width / WIDTH, crop_x, crop_y, crop_w, crop_h;

	if (!pixels) {
		pixels = thumbnail_pixels(ui, ui->layout.wallpaper);
		source_w = THUMB_WIDTH;
		source_h = THUMB_HEIGHT;
	}
	if (!pixels) {
		panel(s, x, y, width, height, 8, 0x173239);
		return;
	}
	/* The middle of the picture that has the proportions of the rectangle. */
	if ((int64_t)source_w * rows > (int64_t)source_h * span) {
		crop_w = (int)((int64_t)source_h * span / rows);
		crop_h = source_h;
	} else {
		crop_w = source_w;
		crop_h = (int)((int64_t)source_w * rows / span);
	}
	crop_x = (source_w - crop_w) / 2;
	crop_y = (source_h - crop_h) / 2;
	for (int row = 0; row < rows; ++row) {
		unsigned char *dst = s->rgb + 3 * ((size_t)(top + row) * s->width + left);
		const unsigned char *line =
			pixels + 3 * (size_t)(crop_y + (2 * row + 1) * crop_h / (2 * rows)) * source_w;

		for (int col = 0; col < span; ++col, dst += 3) {
			/* Outside the rounded corners the panel shows through. */
			int dx = col < radius ? radius - col : col >= span - radius ? col - (span - radius - 1) : 0;
			int dy = row < radius ? radius - row : row >= rows - radius ? row - (rows - radius - 1) : 0;
			const unsigned char *src = dx * dx + dy * dy > radius * radius ? paper :
				line + 3 * (size_t)(crop_x + (2 * col + 1) * crop_w / (2 * span));

			memcpy(dst, src, 3);
		}
	}
}

static void thumbnail_layout(struct canvas_ui *ui, struct surface *s, size_t index,
			      int x, int y, int width, int height)
{
	panel(s, x, y, width, height, 0, 0x294249);
	if (!ui->overview_loaded[index]) {
		writing(s, x + 12, y + 14, width - 24, 16, 1, WHITE, L_("预览暂不可用"));
		return;
	}
	const struct canvas_layout *layout = &ui->overview_layout[index];

	thumbnail_art(ui, s, layout->wallpaper, x, y, width, height);
	for (size_t i = 0; i < layout->count; ++i) {
		const struct canvas_tile *tile = &layout->tiles[i];
		int left = x + (GRID_LEFT + tile->x * GRID_WIDTH / layout->columns) * width / WIDTH;
		int right = x + (GRID_LEFT + (tile->x + tile->width) * GRID_WIDTH / layout->columns - 18) * width / WIDTH;
		int top = y + (GRID_TOP + tile->y * GRID_STEP) * height / HEIGHT;

		if (canvas_tile_is_shortcut(tile)) {
			panel(s, (left + right - 10) / 2, top + 1, 10, 10, 2,
			      tile->value == CANVAS_APP_FILES ? 0xfbdb8e : 0xa5c3cb);
		} else {
			int h = (tile->height * GRID_STEP - 12) * height / HEIGHT;

			panel(s, left, top, right - left, h, 3, tile->accent ? FOCUS : PANEL);
		}
	}
	panel(s, x + 8, y + height - 12, width - 16, 7, 3, DARK);
}

enum { OVERVIEW_FILE = CANVAS_X11_LIMIT + 1 };
struct overview_box { int x, y, w, h; };

static struct overview_box overview_card(const struct canvas_ui *ui, size_t index)
{
	int columns = ui->count < 2 ? (int)ui->count + 2 : 4;
	int width = columns == 3 ? 392 : columns == 2 ? 442 : 320;
	int height = columns == 4 ? 224 : 278;
	int start = (WIDTH - columns * width - (columns - 1) * 18) / 2;

	return (struct overview_box){ start + (int)(index % columns) * (width + 18),
		157 + (int)(index / columns) * (height + 22), width, height };
}

static int in_box(struct overview_box box, int x, int y)
{
	return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
}

static size_t overview_at(const struct canvas_ui *ui, int x, int y)
{
	for (size_t i = 0; i <= ui->count + 1; ++i)
		if (in_box(overview_card(ui, i), x, y))
			return i;
	return CANVAS_PAGE + 2;
}

static struct overview_box overview_window_box(struct overview_box card, int x, int y, int w, int h)
{
	int width = card.w - 14, height = card.h - 55;

	return (struct overview_box){ card.x + 7 + x * width / WIDTH, card.y + 7 + y * height / HEIGHT,
		w * width / WIDTH, h * height / HEIGHT };
}

static int x11_outer_height(const struct canvas_ui *, int width);

static struct overview_box overview_x11_box(const struct canvas_ui *ui, struct overview_box card,
					   const struct canvas_x11_window *w)
{
	return overview_window_box(card, w->box.x, w->box.y, w->box.width + 2 * X11_BORDER,
				   x11_outer_height(ui, w->box.width));
}

static struct overview_box overview_file_box(struct overview_box card, const struct canvas_file_window *w)
{
	return overview_window_box(card, w->x, w->y, FILE_WINDOW_WIDTH, FILE_WINDOW_HEIGHT);
}

static size_t overview_windows(const struct canvas_ui *ui, int64_t owner, size_t slots[CANVAS_X11_LIMIT])
{
	size_t count = 0;

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		const struct canvas_x11_window *window = &ui->x11[i];
		size_t slot = count;

		if (window->owner != owner || window->minimized)
			continue;
		while (slot && ui->x11[slots[slot - 1]].order > window->order) {
			slots[slot] = slots[slot - 1];
			--slot;
		}
		slots[slot] = i;
		++count;
	}
	return count;
}

static void thumbnail_window(struct surface *s, struct overview_box box, const unsigned char *pixels)
{
	int x = box.x + 3, y = box.y + 9, w = box.w - 6, h = box.h - 12;

	panel(s, box.x, box.y, box.w, box.h, 4, 0x243942);
	panel(s, x, y, w, h, 1, 0xdde9e8);
	if (!pixels || w <= 0 || h <= 0)
		return;
	int left = x * s->width / WIDTH, top = y * s->height / HEIGHT;
	int span = (x + w) * s->width / WIDTH - left;
	int rows = (y + h) * s->height / HEIGHT - top;

	for (int row = 0; row < rows; ++row) {
		unsigned char *dst = s->rgb + 3 * ((size_t)(top + row) * s->width + left);
		const unsigned char *src = pixels + 3 * (size_t)(row * AIK_X11_HEIGHT / rows) * AIK_X11_WIDTH;

		for (int col = 0; col < span; ++col)
			memcpy(dst + 3 * col, src + 3 * (col * AIK_X11_WIDTH / span), 3);
	}
}

static void draw_canvas_thumbnail(struct canvas_ui *ui, struct surface *s, size_t index,
				  struct overview_box card)
{
	int64_t owner = ui->list[index].id;
	size_t slots[CANVAS_X11_LIMIT];
	size_t count = overview_windows(ui, owner, slots);
	struct canvas_file_window *files = *file_window_at(ui, owner);

	thumbnail_layout(ui, s, index, card.x + 7, card.y + 7, card.w - 14, card.h - 55);
	for (size_t i = 0; i < count; ++i) {
		const struct canvas_x11_window *window = &ui->x11[slots[i]];

		thumbnail_window(s, overview_x11_box(ui, card, window), window->pixels);
	}
	if (files && !files->minimized) {
		struct overview_box box = overview_file_box(card, files);

		thumbnail_window(s, box, NULL);
		for (int i = 0; i < 3; ++i)
			panel(s, box.x + 8, box.y + 15 + i * 6, box.w / 2, 2, 1, 0x798f91);
	}
}

static size_t overview_window_at(struct canvas_ui *ui, size_t card, int x, int y)
{
	if (!card || card > ui->count)
		return 0;
	int64_t owner = ui->list[card - 1].id;
	struct overview_box box = overview_card(ui, card);
	struct canvas_file_window *files = *file_window_at(ui, owner);
	size_t slots[CANVAS_X11_LIMIT], count = overview_windows(ui, owner, slots);

	if (files && !files->minimized && in_box(overview_file_box(box, files), x, y))
		return OVERVIEW_FILE;
	while (count) {
		size_t slot = slots[--count];

		if (in_box(overview_x11_box(ui, box, &ui->x11[slot]), x, y))
			return slot + 1;
	}
	return 0;
}

static void draw_overview(struct canvas_ui *ui, struct surface *s)
{
	writing(s, 55, 64, 850, 33, 1, WHITE, L_("画布总览"));
	button(ui, s, 1231, 59, 155, L_("返回"), 27, 0);
	for (size_t i = 0; i <= ui->count + 1; ++i) {
		struct overview_box card = overview_card(ui, i);
		int x = card.x, y = card.y, width = card.w;
		int title_y = y + card.h - 36;
		const struct canvas_summary *row = i && i <= ui->count ? &ui->list[i - 1] : NULL;
		int active = i <= ui->count && ui->overview_active == (row ? row->id : 0);
		int selected = i == ui->overview_focus || (ui->overview_drag && i == ui->overview_drop);

		panel(s, x, y, width, card.h, 13, selected ? 0xa3d8e7 : active ? 0x72b2ab : 0x4b5b65);
		panel(s, x + 2, y + 2, width - 4, card.h - 4, 11, 0x263842);
		if (!i) {
			panel(s, x + 7, y + 7, width - 14, card.h - 55, 6, 0xdce8e7);
			panel(s, x + 14, y + 15, width / 4, card.h - 71, 4, 0x758d92);
			for (int j = 0; j < 4; ++j)
				panel(s, x + width / 3, y + 26 + j * 17, width * (j + 4) / 14, 4, 2, 0x7e9396);
			writing(s, x + 15, title_y, width - 103, 20, 1, WHITE, L_("专业 AI 桌面"));
		} else if (row) {
			char row_title[CANVAS_NAME];

			draw_canvas_thumbnail(ui, s, i - 1, card);
			canvas_title_display(row->title, row_title, sizeof(row_title));
			writing(s, x + 15, title_y, width - 103, 20, 1, WHITE, row_title);
		} else {
			int center = x + width / 2, mid = y + card.h / 2 - 19;

			panel(s, center - 23, mid - 23, 46, 46, 13, 0x3b5360);
			panel(s, center - 10, mid - 1, 20, 2, 1, WHITE);
			panel(s, center - 1, mid - 10, 2, 20, 1, WHITE);
			/* The name stays in the middle of the square it names, whatever its width. */
			const char *add = L_("新建画布");
			int room = surface_text_room(s, 21, 95, add);

			writing(s, center - 43 - (room - 95) / 2, mid + 42, room, 21, 1, WHITE, add);
		}
		const char *current_text = L_("当前");
		int current = surface_text_room(s, 16, 56, current_text);

		if (active)
			writing(s, x + width - 72 - current + 56, title_y + 2, current, 16, 1, 0xa3d8e7, current_text);
		hot(ui, x, y, width, card.h, OVERVIEW_PICK + (int)i);
	}
	if (ui->overview_menu && ui->overview_menu <= ui->count) {
		struct overview_box card = overview_card(ui, ui->overview_menu);
		const char *const labels[] = { L_("重命名"), L_("复制画布"), L_("移动窗口"), L_("前移画布"), L_("后移画布") };
		static const int keys[] = { 't', 'c', 'w', 'h', 'l' };
		static const int down[] = { 6, 56, 103, 151, 199 };
		int menu = 148, x, y = card.y + 20;

		for (size_t i = 0; i < 5; ++i)
			menu = button_room(s, menu - 12, labels[i]) + 12;
		x = card.x + card.w - menu - 8;
		panel(s, x, y, menu, 255, 10, 0x14242c);
		for (size_t i = 0; i < 5; ++i)
			button(ui, s, x + 6, y + down[i], menu - 12, labels[i], keys[i], 0);
	}
	if (ui->list_offset)
		button(ui, s, 54, 755, 129, L_("上一页"), 'p', 0);
	if (ui->more)
		button(ui, s, 196, 755, 129, L_("下一页"), ']', 0);
	if (ui->overview_move)
		writing(s, 440, 762, 700, 19, 1, 0xa3d8e7, L_("选择目标画布。回车移动，Esc 取消"));
}

static void draw_switcher(struct canvas_ui *ui, struct surface *s)
{
	char line[150];

	writing(s, 54, 119, 980, 35, 1, WHITE, L_("选择画布以预览 AI 草稿"));
	panel(s, 54, 187, 1332, 64, 10, FOCUS);
	writing(s, 78, 208, 1014, 24, 1, INK, L_("桌面 1   AI 操作台"));
	writing(s, 1110, 211, 230, 17, 1, INK, L_("固定入口   A"));
	hot(ui, 54, 187, 1332, 64, 'a');
	for (size_t i = 0; i < ui->count; ++i) {
		const struct canvas_summary *row = &ui->list[i];
		int y = 266 + (int)i * 68;
		char row_title[CANVAS_NAME];

		canvas_title_display(row->title, row_title, sizeof(row_title));
		snprintf(line, sizeof(line), "%s%" PRId64 "   %s", L_("桌面 %"),
			 ui->list_offset + (int64_t)i + 2, row_title);
		panel(s, 54, y, 1332, 58, 8, i == ui->selected ? FOCUS : PANEL);
		writing(s, 78, y + 17, 1012, 22, 1, INK, line);
		snprintf(line, sizeof(line), "%s%" PRId64 "%s", L_("版本 %"), row->revision,
			 ui->draft_kind == CANVAS_DRAFT_CHANGE && row->id == ui->change.id ?
			 L_("  ·  草稿目标") : "");
		writing(s, 1144, y + 19, 214, 17, 1, MUTE, line);
		hot(ui, 54, y, 1332, 58, '0' + (int)i + 1);
	}
	button(ui, s, 54, 756, 269, L_("预览所选  Enter"), ui->count ? '\r' : 0, 1);
	button(ui, s, 527, 756, 152, L_("上一页  P"), ui->list_offset ? 'p' : 0, 0);
	button(ui, s, 694, 756, 152, L_("下一页  ]"), ui->more ? ']' : 0, 0);
	button(ui, s, 861, 756, 201, L_("最近画布  R"), 'r', 0);
}

static void draw_history(struct canvas_ui *ui, struct surface *s)
{
	char line[160], when[64], fmt[192], title[CANVAS_NAME];

	canvas_title_display(ui->current.title, title, sizeof(title));
	writing(s, 54, 121, 1030, 31, 1, WHITE, title);
	writing(s, 54, 168, 1030, 18, 1, SUBTLE, L_("版本历史"));
	for (size_t i = 0; i < ui->count; ++i) {
		const struct canvas_revision *row = &ui->history[i];
		int y = 216 + (int)i * 72;

		if (row->source_id) {
			snprintf(fmt, sizeof(fmt), "%s%s%s%s", L_("版本 %"), PRId64,
				 L_("   %s  ·  源版本 %"), PRId64);
			snprintf(line, sizeof(line), fmt, row->number, origin_text(row->origin),
				 row->source_revision);
		} else
			snprintf(line, sizeof(line), "%s%" PRId64 "   %s", L_("版本 %"),
				 row->number, origin_text(row->origin));
		panel(s, 54, y, 1332, 60, 8, i == ui->selected ? FOCUS : PANEL);
		writing(s, 76, y + 17, 930, 22, 1, INK, line);
		time_text(when, sizeof(when), row->when_ms, "%m-%d %H:%M");
		writing(s, 1030, y + 19, 320, 17, 1, MUTE, when);
		hot(ui, 54, y, 1332, 60, '0' + (int)i + 1);
	}
	/* Each button takes the room of its words; the next one starts behind it. */
	const char *text;
	int bx = 54, room;

	text = L_("预览所选版本  Enter");
	room = button_room(s, 212, text);
	button(ui, s, bx, 756, room, text, ui->count ? '\r' : 0, 1);
	bx += room + 15;
	text = L_("恢复出厂预览  F");
	room = button_room(s, 216, text);
	button(ui, s, bx, 756, room, text, 'f', 0);
	bx += room + 15;
	text = L_("上一页  P");
	room = button_room(s, 151, text);
	button(ui, s, bx, 756, room, text, ui->history_offset ? 'p' : 0, 0);
	bx += room + 15;
	text = L_("下一页  ]");
	room = button_room(s, 151, text);
	button(ui, s, bx, 756, room, text, ui->more ? ']' : 0, 0);
	bx += room + 15;
	text = L_("回到画布  Esc");
	room = button_room(s, 172, text);
	button(ui, s, bx, 756, room, text, 27, 0);
	bx += room + 15;
}

static void app_icon_draw(struct surface *s, int x, int y, const struct app_icon *icon);

static void app_icon_fallback(struct surface *s, int x, int y)
{
	panel(s, x, y, 48, 48, 10, 0xa5c3cb);
	panel(s, x + 10, y + 10, 28, 27, 4, 0x325260);
	panel(s, x + 14, y + 17, 20, 15, 2, 0xd4e4e6);
}

static struct canvas_app_pin *resolve_pin(struct canvas_ui *ui, size_t index, const char *id)
{
	struct canvas_app_pin *cached = &ui->pins[index];

	if (strcmp(cached->id, id)) {
		app_icon_clear(&cached->icon);
		strcpy(cached->id, id);
		cached->available = !app_catalog_resolve(&ui->apps, id, &cached->item);
		if (cached->available)
			app_catalog_icon(&ui->apps, &cached->item, &cached->icon);
	}
	return cached;
}

static void centered_caption(struct surface *s, int x, int y, int width, int size, int lines,
			     uint32_t ink, uint32_t background, const char *name)
{
	surface_caption(s, x * s->width / WIDTH, y * s->height / HEIGHT, width * s->width / WIDTH,
			(size * s->width + WIDTH / 2) / WIDTH, lines, ink, background, name);
}

static void shortcut_caption(struct surface *s, int x, int y, int width, const char *name, int available)
{
	int caption_width = width > 180 ? 172 : width - 8;
	int left = x + (width - caption_width) / 2;

	centered_caption(s, left, y + 55, caption_width, 17, available ? 2 : 1, WHITE, DARK, name);
	if (!available)
		centered_caption(s, left, y + 79, caption_width, 14, 1, WARN, DARK, L_("暂不可用"));
}

static void draw_pin(struct canvas_ui *ui, struct surface *s, const struct canvas_tile *tile,
		     size_t index, int x, int y, int width, int height)
{
	const struct canvas_app_pin *pin = resolve_pin(ui, index, tile->app_id);

	if (ui->mode == CANVAS_DESKTOP && ui->pin_selected == index)
		panel(s, x, y, width, height, 10, DOCK);
	if (pin->icon.rgba)
		app_icon_draw(s, x + (width - 50) / 2, y + 4, &pin->icon);
	else
		app_icon_fallback(s, x + (width - 48) / 2, y + 4);
	shortcut_caption(s, x, y, width, desktop_lang_display(pin->available ? pin->item.name : tile->title),
			 pin->available);
	if (ui->mode == CANVAS_DESKTOP)
		hot(ui, x, y, width, height, CANVAS_PIN_MOUSE + (int)index);
}

static void draw_timer_card(struct canvas_ui *ui, struct surface *s, const struct canvas_tile *tile,
			    int x, int y, int width, int height)
{
	char value[64];
	struct canvas_timer timer = {0};
	int live = ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_TIMER_PANEL ||
		   ui->mode == CANVAS_MANAGE;
	enum canvas_result result = live ? canvas_timer_get(ui->store, ui->current.id, &timer) : CANVAS_OK;
	int due = timer.deadline && timer.deadline <= (int64_t)time(NULL);

	panel(s, x, y, width, height, 13, due ? WARN : tile->accent ? FOCUS : PANEL);
	writing(s, x + 15, y + 9, width - 30, 19, 1, MUTE, desktop_lang_display(tile->title));
	if (!live)
		snprintf(value, sizeof(value), "%s", L_("一次性提醒"));
	else if (timer.deadline)
		format_time(value, sizeof(value), (time_t)timer.deadline, "%m-%d %H:%M");
	else
		snprintf(value, sizeof(value), "%s", result == CANVAS_OK ? L_("尚未设置") : L_("读取失败"));
	writing(s, x + 15, y + 51, width - 30, 29, 1, INK, value);
	if (!live)
		writing(s, x + 15, y + 112, width - 30, 17, 1, MUTE, L_("定时提醒组件预览"));
	else if (ui->mode == CANVAS_DESKTOP) {
		button(ui, s, x + 15, y + 101, width - 30,
		       due ? L_("提醒已到  ·  打开 J") : L_("打开提醒设置  J"), 'j', due);
		hot(ui, x, y, width, height, 'j');
	}
}

static void draw_window_plans(struct canvas_ui *ui, struct surface *s, const struct canvas_layout *layout);

static void draw_cards(struct canvas_ui *ui, struct surface *s, const char *ram, const char *disk)
{
	char clock[64], heading[165], review_line[240], title[CANVAS_NAME], fmt[192];
	const struct canvas_layout *layout = visible_layout(ui);
	const char *subtitle = NULL;

	if (ui->mode == CANVAS_DRAFT_REVIEW) {
		canvas_title_display(ui->current.title, title, sizeof(title));
		snprintf(heading, sizeof(heading), "%s   ·   %s",
			 ui->show_base ? L_("当前布局") : ui->review == CANVAS_REVIEW_PIN ? L_("固定到画布") :
			 ui->review == CANVAS_REVIEW_TIMER ? (ui->diff.added ? L_("添加提醒组件") : L_("移出提醒组件")) :
			 L_("AI 草稿"),
			 title);
		snprintf(fmt, sizeof(fmt), "%s%s%s", L_("基础版本 %"), PRId64,
			 L_("   ·   新增 %zu   移除 %zu   修改 %zu%s%s%s%s%s"));
		snprintf(review_line, sizeof(review_line), fmt,
			 ui->current.revision, ui->diff.added, ui->diff.removed, ui->diff.changed,
			 ui->diff.grid ? L_("   ·   网格") : "", ui->diff.wallpaper ? L_("   ·   壁纸") : "",
			 ui->diff.dock ? L_("   ·   底栏") : "", ui->diff.style ? L_("   ·   样式") : "",
			 ui->diff.windows ? L_("   ·   窗口") : "");
		subtitle = review_line;
	} else if (ui->mode == CANVAS_PREVIEW) {
		canvas_title_display(ui->current.title, title, sizeof(title));
		if (ui->preview_kind == CANVAS_RESTORE)
			snprintf(heading, sizeof(heading), "%s%" PRId64 "   %s", L_("预览旧版本 %"),
				 ui->preview_revision, title);
		else
			snprintf(heading, sizeof(heading), L_("预览%s   %s"),
				 canvas_template_title(ui->preview_template), title);
		snprintf(review_line, sizeof(review_line), L_("壁纸  %s   ·   %s"),
			 desktop_lang_display(canvas_wallpaper_title(layout->wallpaper)),
			 ui->preview_kind == CANVAS_RESTORE ? L_("恢复后会追加一条版本") : L_("确认后才保存"));
		subtitle = review_line;
	} else if (ui->mode == CANVAS_APPEARANCE) {
		char current[88], preview[88];

		canvas_title_display(ui->current.title, title, sizeof(title));
		snprintf(heading, sizeof(heading), L_("%s   ·   外观"), title);
		/* A picture of the user's own stands in for the built-in wallpaper it
		 * was chosen over; a built-in on preview is named as itself. */
		wallpaper_pick_title(ui, ui->layout.wallpaper, current, sizeof(current));
		wallpaper_pick_title(ui, layout->wallpaper, preview, sizeof(preview));
		snprintf(review_line, sizeof(review_line), L_("当前  %s   ·   预览  %s"),
			 desktop_lang_display(current), desktop_lang_display(preview));
		subtitle = review_line;
	} else {
		heading[0] = 0;
	}
	/* Over a picture of the user's own, bright or busy, the title and its
	 * line get a shade to stand on; the built-in wallpapers need none. */
	if (heading[0] && own_wallpaper(ui, layout))
		title_shade(s);
	if (heading[0])
		writing(s, 54, 78, 1332, 27, 1, WHITE, heading);
	if (subtitle)
		writing(s, 54, 121, 1250, 18, 1, SUBTLE, subtitle);
	if (ui->mode == CANVAS_DRAFT_REVIEW || ui->mode == CANVAS_PREVIEW)
		draw_window_plans(ui, s, layout);
	time_text(clock, sizeof(clock), -1, "%H:%M");
	for (size_t i = 0; i < layout->count; ++i) {
		const struct canvas_tile *tile = &layout->tiles[i];
		int x = GRID_LEFT + tile->x * GRID_WIDTH / layout->columns;
		int y = GRID_TOP + tile->y * GRID_STEP;
		int width = (tile->x + tile->width) * GRID_WIDTH / layout->columns - (x - GRID_LEFT) - 18;
		int height = tile->height * GRID_STEP - 12;
		int compact = height < 75;

		if (tile->value == CANVAS_TIMER) {
			draw_timer_card(ui, s, tile, x, y, width, height);
			continue;
		}
		if (tile->value == CANVAS_APP_EXTERNAL) {
			draw_pin(ui, s, tile, i, x, y, width, height);
			continue;
		}
		if (tile->value == CANVAS_APP_FILES) {
			if (ui->mode == CANVAS_DESKTOP && ui->pin_selected == i)
				panel(s, x, y, width, height, 10, DOCK);
			file_art(s, x + (width - 50) / 2, y + 4, 50);
			shortcut_caption(s, x, y, width, desktop_lang_display(tile->title), 1);
			if (ui->mode == CANVAS_DESKTOP)
				hot(ui, x, y, width, height, 'f');
			continue;
		}
		const char *value = tile->value == CANVAS_CLOCK ? clock :
			tile->value == CANVAS_RAM ? ram : tile->value == CANVAS_DISK ? disk : tile->text;

		int light = layout->theme == CANVAS_LIGHT;

		panel(s, x, y, width, height, 13, light ? (tile->accent ? 0xe4eee0 : 0xfffdf5) :
		      (tile->accent ? FOCUS : PANEL));
		writing(s, x + 15, y + 9, width - 30, compact ? 13 : 19, 1, MUTE,
			desktop_lang_display(tile->title));
		writing(s, x + 15, y + (compact ? 25 : 55), width - 30, compact ? 14 : 32, 1, INK,
			value[0] ? value : L_("等待本机采样"));
	}
	if (ui->mode == CANVAS_DRAFT_REVIEW) {
		if (ui->review == CANVAS_REVIEW_AI && ui->draft_kind == CANVAS_DRAFT_CHANGE && !ui->show_base &&
		    ui->result != CANVAS_STALE) {
			/* 逐帧取词：语言可在运行中切换，static 初始化会留住旧档位。 */
			const char *const included[] = { L_("1 壁纸 · 保留"), L_("2 底栏 · 保留"), L_("3 样式 · 保留"),
							       L_("4 组件 · 保留"), L_("5 窗口 · 保留") };
			const char *const excluded[] = { L_("1 壁纸 · 跳过"), L_("2 底栏 · 跳过"), L_("3 样式 · 跳过"),
							       L_("4 组件 · 跳过"), L_("5 窗口 · 跳过") };

			for (size_t i = 0; i < sizeof(included) / sizeof(included[0]); ++i) {
				unsigned bit = 1u << i;

				if (ui->change.sections & bit)
					button(ui, s, 54 + (int)i * 184, 698, 170,
					       ui->change_selected & bit ? included[i] : excluded[i], '1' + (int)i,
					       (ui->change_selected & bit) != 0);
			}
		}
		if (!ui->show_base && ui->result != CANVAS_STALE && draft_changed(ui))
			button(ui, s, 54, 756, 190, ui->review == CANVAS_REVIEW_PIN ? L_("确认固定  Enter") :
			       ui->review == CANVAS_REVIEW_TIMER ? L_("确认布局  Enter") : L_("应用草稿  Enter"), '\r', 1);
		button(ui, s, 260, 756, 210, ui->show_base ? L_("查看草稿  V") : L_("对照原版  V"), 'v', 0);
		button(ui, s, 486, 756, 151, L_("返回  Esc"), 27, 0);
	} else if (ui->mode == CANVAS_PREVIEW) {
		button(ui, s, 54, 756, 155, L_("应用  Enter"), '\r', 1);
		if (ui->preview_kind == CANVAS_RESTORE)
			button(ui, s, 224, 756, 238, L_("从这版新建  N"), 'n', 0);
		else if (ui->preview_kind == CANVAS_APPLY) {
			for (size_t i = 0; i < CANVAS_TEMPLATE_COUNT; ++i)
				button(ui, s, 224 + (int)i * 198, 756, 185, canvas_template_title(i),
				       '1' + (int)i, ui->preview_template == i);
		}
		button(ui, s, 1020, 756, 186, L_("取消  Esc"), 27, 0);
	} else if (ui->mode == CANVAS_APPEARANCE) {
		const char *const dock_labels[] = { L_("6 底栏 · 底部"), L_("6 底栏 · 顶部"), L_("6 底栏 · 隐藏") };
		const char *const notice_labels[] = { L_("7 通知 · 右侧"), L_("7 通知 · 左侧"), L_("7 通知 · 隐藏") };
		struct canvas_diff diff = canvas_layout_diff(&ui->layout, layout);
		/* While a picture of the user's own is on show, none of the built-in
		 * wallpapers is the one in use, unless another is on preview. */
		int own = own_wallpaper(ui, layout);
		const char *pick = L_("8 选择本地图片…"), *restore = L_("9 恢复内置壁纸");
		const char *back_text = L_("返回画布  Esc"), *shown_text = L_("当前壁纸");
		/* The bar has two rows. The words of the English tier are longer and
		 * need three there: the bar then grows upward, over the wallpaper, and
		 * keeps its bottom edge. The rows are the wallpapers with what is done
		 * to them, the look of the desktop, and the two ways out. */
		int english = desktop_lang_is_en();
		int top = english ? 621 : 683, height = english ? 184 : 122;
		int last = top + 65 + (english ? 54 : 0);
		int thumb_x = english ? 70 : 712, thumb_y = top + 11 + (english ? 54 : 0);
		int look_x = english ? thumb_x + 228 : 70;
		int w8 = button_room(s, 194, pick), w9 = button_room(s, 198, L_("9 恢复内置壁纸"));
		int w7 = button_room(s, 200, notice_labels[layout->notice]);
		int wback = button_room(s, 198, back_text);
		int shown_room = surface_text_room(s, 13, 116, shown_text);
		int x8 = english ? 718 : 940, x9 = english ? x8 + w8 + 16 : 1150;
		int xback = english ? 280 : 1150;

		panel(s, 54, top, 1332, height, 14, DARK);
		for (int i = 0; i < CANVAS_WALLPAPERS; ++i) {
			char choice[70];

			snprintf(choice, sizeof(choice), "%d %s", i + 1,
				 desktop_lang_display(canvas_wallpaper_title((enum canvas_wallpaper)i)));
			button(ui, s, 70 + i * 216, top + 11, 200, choice, '1' + i,
				!own && layout->wallpaper == (enum canvas_wallpaper)i);
		}
		/* In the place of a fourth choice: the wallpaper on show as a small
		 * picture, and the file it came from. */
		if (own)
			panel(s, thumb_x, thumb_y - 6, 212, 58, 12, FOCUS);
		wallpaper_thumb(ui, s, thumb_x + 6, thumb_y, 74, 46);
		writing(s, thumb_x + 90, thumb_y + 5, shown_room, 13, 1, own ? MUTE : SUBTLE, shown_text);
		writing(s, thumb_x + 90, thumb_y + 23, 116, 15, 1, own ? INK : WHITE,
			ui->local_picture.rgb ? desktop_lang_display(ui->local_name) :
			desktop_lang_display(canvas_wallpaper_title(ui->layout.wallpaper)));
		button(ui, s, x8, top + 11, w8, pick, '8', 0);
		if (ui->local_picture.rgb)
			button(ui, s, x9, top + 11, w9, restore, '9', 0);
		else
			dim_button(ui, s, x9, top + 11, w9, restore, '9');
		button(ui, s, look_x, top + 65, 200, layout->theme == CANVAS_LIGHT ? L_("4 主题 · 浅色") : L_("4 主题 · 石墨"), '4', 0);
		button(ui, s, look_x + 216, top + 65, 200, layout->cursor == CANVAS_CURSOR_AMBER ? L_("5 指针 · 琥珀") : L_("5 指针 · 经典"), '5', 0);
		button(ui, s, look_x + 432, top + 65, 200, dock_labels[layout->dock], '6', 0);
		button(ui, s, look_x + 648, top + 65, w7, notice_labels[layout->notice], '7', 0);
		if ((diff.wallpaper || diff.dock || diff.style) && ui->result != CANVAS_STALE)
			button(ui, s, xback - 210, last, 194, L_("应用  Enter"), '\r', 1);
		button(ui, s, xback, last, wback, back_text, 27, 0);
	} else if (ui->mode == CANVAS_RENAME) {
		char shown[CANVAS_NAME];

		panel(s, 54, 725, 790, 77, 10, PANEL);
		writing(s, 70, 734, 754, 15, 1, MUTE, L_("为当前画布命名"));
		/* The name on show goes through the display lookup, as a title does
		 * elsewhere: a canvas that still has its default name is named in
		 * the language on show, not in the bytes it is stored as. */
		canvas_title_display(ui->name, shown, sizeof(shown));
		writing(s, 70, 759, 754, 20, 1, INK, ui->name[0] ? shown : L_("输入名称"));
		const char *confirm_text = L_("确认  Enter");
		int confirm_room = button_room(s, 145, confirm_text);

		button(ui, s, 859, 756, confirm_room, confirm_text, '\r', 1);
		button(ui, s, 1018 + confirm_room - 145, 756, 180, L_("取消  Esc"), 27, 0);
	} else if (ui->mode == CANVAS_DESKTOP) {
		if (ui->drag_visible) {
			int left = GRID_LEFT + ui->drag_x * GRID_WIDTH / layout->columns;
			int top = GRID_TOP + ui->drag_y * GRID_STEP;
			int width = (ui->drag_x + ui->drag_width) * GRID_WIDTH / layout->columns - (left - GRID_LEFT) - 18;
			int height = ui->drag_height * GRID_STEP - 12;
			uint32_t color = ui->drag_valid ? FOCUS : WARN;

			panel(s, left, top, width, 3, 0, color);
			panel(s, left, top + height - 3, width, 3, 0, color);
			panel(s, left, top, 3, height, 0, color);
			panel(s, left + width - 3, top, 3, height, 0, color);
		}
		if (ui->pin_selected < ui->layout.count)
			button(ui, s, 1118, 764, 246, L_("移出快捷方式"), 'u', 0);
	}
}

void canvas_ui_folder_art(struct surface *s, int x, int y, int size)
{
	file_art(s, x, y, size);
}

/* The Files window: its title bar, and below it the view of files_ui.c. The
 * title bar keeps its two buttons as hit targets; everything below is found
 * by the view itself. */
static void draw_file_window(struct canvas_ui *ui, struct surface *s, struct canvas_file_window *window)
{
	char title[NAME_MAX + 48];
	int left = window->moving ? window->drag_x : window->x;
	int top = window->moving ? window->drag_y : window->y;

	files_ui_title(window->view, title, sizeof(title));
	panel(s, left + 8, top + 8, FILE_WINDOW_WIDTH, FILE_WINDOW_HEIGHT, 15, 0x122d31);
	panel(s, left, top, FILE_WINDOW_WIDTH, FILE_WINDOW_HEIGHT, 15, PANEL);
	panel(s, left + 1, top + 1, FILE_WINDOW_WIDTH - 2, FILE_TITLE_HEIGHT, 13, DARK);
	file_art(s, left + 22, top + 14, 27);
	writing(s, left + 63, top + 13, 745, 24, 1, WHITE, title);
	/* The picker has nothing to minimize to: it returns or is cancelled. */
	if (!window->picking) {
		panel(s, left + FILE_MINIMIZE_X, top + 10, 120, 35, 6, DOCK);
		/* The room the word takes in the face on show: the Chinese
		   keeps the fixed slot, the English word takes what it needs
		   (it still fits the button, which keeps its place and size).
		   writing() keeps a glyph of room behind the text for the
		   ellipsis it would otherwise draw there. */
		writing(s, left + FILE_MINIMIZE_X + 12, top + 17,
			surface_text_room(s, 17, 96, L_("最小化  -")), 17, 1, WHITE, L_("最小化  -"));
		hot(ui, left + FILE_MINIMIZE_X, top + 10, 120, 35, '-');
	}
	panel(s, left + 963, top + 10, 114, 35, 6, DOCK);
	writing(s, left + 975, top + 17, 95, 17, 1, WHITE, window->picking ? L_("取消 Esc") : L_("关闭 Esc"));
	hot(ui, left + 963, top + 10, 114, 35, 27);
	files_ui_draw(window->view, s, left, top, ui->preedit);
}

static void app_icon_draw(struct surface *s, int x, int y, const struct app_icon *icon)
{
	int left = x * s->width / WIDTH, top = y * s->height / HEIGHT;
	unsigned side = (unsigned)(50 * s->width / WIDTH);
	unsigned width = icon->width >= icon->height ? side : side * icon->width / icon->height;
	unsigned height = icon->height >= icon->width ? side : side * icon->height / icon->width;

	left += (int)((side - width) / 2);
	top += (int)((side - height) / 2);
	for (unsigned y = 0; y < height; ++y) {
		for (unsigned x = 0; x < width; ++x) {
			const unsigned char *src = icon->rgba + 4 * ((size_t)(y * icon->height / height) *
				icon->width + (x * icon->width / width));
			unsigned char *dst = s->rgb + 3 * ((size_t)(top + (int)y) * s->width + left + x);
			unsigned alpha = src[3];

			for (unsigned channel = 0; channel < 3; ++channel)
				dst[channel] = (unsigned char)((src[channel] * alpha + dst[channel] * (255 - alpha) + 127) / 255);
		}
	}
}

static void draw_apps(struct canvas_ui *ui, struct surface *s)
{
	char pages[96];

	writing(s, 71, 113, 814, 28, 1, WHITE, L_("应用"));
	button(ui, s, 1189, 108, 168, L_("返回 Esc"), 27, 0);
	panel(s, 71, 177, 1286, 58, 9, PANEL);
	writing(s, 94, 191, 1074, 22, 1, ui->app_query[0] ? INK : MUTE,
		ui->app_query[0] ? ui->app_query : L_("搜索应用名称"));
	if (ui->app_query[0])
		button(ui, s, 1199, 183, 145, L_("清空"), 21, 0);
	for (size_t i = 0; i < ui->app_count; ++i) {
		const struct app_item *item = ui->app_page[i];
		int x = 71 + (int)(i % APPS_COLUMNS) * 326;
		int y = 264 + (int)(i / APPS_COLUMNS) * 192;
		int native = !strcmp(item->id, "files");
		int selected = i == ui->app_selected;
		uint32_t color = selected ? FOCUS : PANEL;
		const char *description = native ? L_("内置应用") : item->terminal ? L_("终端应用") :
			item->dbus ? L_("需要桌面启动服务") : ui->x11_available ? L_("在画布内打开") :
			ui->apps.local_display ? L_("本机图形应用") : L_("需要图形会话");

		panel(s, x, y, 308, 173, 12, color);
		if (selected)
			panel(s, x + 2, y + 26, 3, 120, 1, 0x356b5b);
		if (native)
			file_art(s, x + 129, y + 16, 50);
		else if (ui->app_icons[i].rgba)
			app_icon_draw(s, x + 129, y + 16, &ui->app_icons[i]);
		else if (item->terminal && surface_icon(s, DESKTOP_ICON_TERMINAL, x + 129, y + 16, 50, 0))
			;
		else
			app_icon_fallback(s, x + 130, y + 16);
		if (!native)
			button(ui, s, x + 214, y + 12, 82, L_("固定"), APP_PIN_MOUSE + (int)i, 0);
		/* item->name：内置 Files 项是存储式常量（app_catalog.c 静态初始化
		 * 不能带 L_），在显示点查表；GIO 应用名查不到原样。 */
		centered_caption(s, x + 16, y + 79, 276, 20, 2, INK, color,
				 desktop_lang_display(item->name));
		centered_caption(s, x + 16, y + 139, 276, 16, 1, MUTE, color, description);
		hot(ui, x, y, 308, 173, APP_MOUSE + (int)i);
	}
	if (!ui->app_count) {
		panel(s, 438, 305, 562, 221, 13, DARK);
		centered_caption(s, 481, 349, 476, 26, 1, WHITE, DARK, L_("没有匹配的应用"));
		button(ui, s, 625, 416, 188, L_("清空搜索"), 21, 1);
	}
	if (ui->app_total > APP_PAGE)
		snprintf(pages, sizeof(pages), L_("%zu 项   ·   %zu / %zu 页"), ui->app_total,
			 ui->app_offset / APP_PAGE + 1, (ui->app_total + APP_PAGE - 1) / APP_PAGE);
	else
		snprintf(pages, sizeof(pages), LN_("%zu 项", (long)ui->app_total), ui->app_total);
	writing(s, 78, 681, 450, 18, 1, SUBTLE, pages);
	/* The page buttons: the one on show takes the room its words need
	 * (English says Previous page Ctrl+P, longer than its Chinese), and
	 * the one after it keeps its 18 pixels of air from it. */
	int back_room = 190;

	if (ui->app_offset) {
		const char *back = L_("上一页 Ctrl+P");

		back_room = button_room(s, 190, back);
		button(ui, s, 71, 731, back_room, back, 16, 0);
	}
	if (ui->app_offset + APP_PAGE < ui->app_total)
		button(ui, s, 71 + back_room + 18, 731, 190, L_("下一页 Ctrl+N"), 14, 0);
	if (ui->x11_clock)
		button(ui, s, 839, 731, 284, L_("X11 时钟 Ctrl+W"), 23, 0);
	button(ui, s, 1148, 731, 210, L_("刷新 Ctrl+R"), 18, 0);
	if (ui->app_notice[0] || ui->app_count)
		writing(s, 75, 806, 1290, 18, 1, ui->app_notice[0] ? WARN : SUBTLE,
			ui->app_notice[0] ? ui->app_notice :
			ui->apps.gio ? L_("方向键选择   Enter 打开   Ctrl+G 固定") : L_("此席位可以打开内置应用"));
}

static int x11_content_height(const struct canvas_ui *ui, int width)
{
	int64_t numerator = (int64_t)AIK_X11_HEIGHT * ui->surface_width * HEIGHT;
	int64_t denominator = (int64_t)AIK_X11_WIDTH * ui->surface_height * WIDTH;

	if (!denominator || !numerator)
		return width * AIK_X11_HEIGHT / AIK_X11_WIDTH;
	return (int)((width * numerator + denominator - 1) / denominator);
}

static int x11_width_for_height(const struct canvas_ui *ui, int height)
{
	int unit = x11_content_height(ui, AIK_X11_WIDTH);

	return height * AIK_X11_WIDTH / unit;
}

static int x11_outer_height(const struct canvas_ui *ui, int width)
{
	return X11_HEADER + x11_content_height(ui, width) + X11_BORDER;
}

static size_t x11_top(const struct canvas_ui *ui, int include_minimized)
{
	size_t top = CANVAS_X11_LIMIT;

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		const struct canvas_x11_window *window = &ui->x11[i];

		if (x11_on_canvas(ui, window) && (include_minimized || !window->minimized) &&
		    (top == CANVAS_X11_LIMIT || window->order > ui->x11[top].order))
			top = i;
	}
	return top;
}

static void x11_raise(struct canvas_ui *ui, size_t slot)
{
	ui->x11[slot].order = ++ui->x11_order;
	ui->x11_active = slot;
}

static void x11_restore(struct canvas_ui *ui, size_t slot)
{
	struct canvas_x11_window *window = &ui->x11[slot];

	if (ui->mode != CANVAS_X11)
		window->back = ui->mode;
	window->minimized = 0;
	x11_raise(ui, slot);
	ui->mode = CANVAS_X11;
	puts("X11 application restored.");
}

void canvas_ui_x11_opened(struct canvas_ui *ui, size_t slot)
{
	struct canvas_x11_window *window = &ui->x11[slot];
	int count = 0;

	app_icon_clear(&ui->dock_icons[slot]);
	ui->dock_art_tried[slot] = 0;
	ui->dock_menu = 0;
	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i)
		count += x11_on_canvas(ui, &ui->x11[i]);
	window->owner = ui->current.id;
	window->box = (struct canvas_window_box){ X11_LEFT + count * 70, X11_TOP + count * 34, AIK_X11_WIDTH };
	int max_width = x11_width_for_height(ui, X11_BOTTOM - window->box.y - X11_HEADER - X11_BORDER);

	if (window->box.width > max_width)
		window->box.width = max_width;
	x11_raise(ui, slot);
	ui->mode = CANVAS_X11;
}

void canvas_ui_x11_closed(struct canvas_ui *ui, size_t slot, const char *feedback)
{
	struct canvas_x11_window *window = &ui->x11[slot];
	int here = x11_on_canvas(ui, window);
	enum canvas_mode back = window->back;

	app_icon_clear(&ui->dock_icons[slot]);
	ui->dock_art_tried[slot] = 0;
	*window = (struct canvas_x11_window){0};
	if (ui->x11_active == slot) {
		ui->x11_active = x11_top(ui, 0);
		if (ui->x11_active == CANVAS_X11_LIMIT) {
			if (ui->mode == CANVAS_X11)
				ui->mode = back;
			if (ui->overview_back == CANVAS_X11)
				ui->overview_back = CANVAS_DESKTOP;
			if (ui->apps_back == CANVAS_X11)
				ui->apps_back = CANVAS_DESKTOP;
		}
	}
	if (here && (ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_APPS))
		snprintf(ui->app_notice, sizeof(ui->app_notice), "%s", feedback);
}

void canvas_ui_x11_toggle(struct canvas_ui *ui)
{
	if (ui->mode == CANVAS_X11) {
		struct canvas_x11_window *window = &ui->x11[ui->x11_active];

		window->dragging = 0;
		window->minimized = 1;
		ui->x11_active = x11_top(ui, 0);
		if (ui->x11_active == CANVAS_X11_LIMIT)
			ui->mode = CANVAS_DESKTOP;
		puts("X11 application minimized.");
	} else if (ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_APPS) {
		size_t top = x11_top(ui, 1);

		if (top < CANVAS_X11_LIMIT)
			x11_restore(ui, top);
	}
}

int canvas_ui_x11_visible(const struct canvas_ui *ui, size_t slot)
{
	const struct canvas_x11_window *window = &ui->x11[slot];

	return ui->mode == CANVAS_X11 && x11_on_canvas(ui, window) && !window->minimized;
}

size_t canvas_ui_x11_hit(const struct canvas_ui *ui, int x, int y)
{
	size_t hit = CANVAS_X11_LIMIT;

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		const struct canvas_x11_window *window = &ui->x11[i];
		const struct canvas_window_box *box = &window->box;

		if (canvas_ui_x11_visible(ui, i) && x >= box->x && y >= box->y &&
		    x < box->x + box->width + 2 * X11_BORDER && y < box->y + x11_outer_height(ui, box->width) &&
		    (hit == CANVAS_X11_LIMIT || window->order > ui->x11[hit].order))
			hit = i;
	}
	return hit;
}

static void x11_focus(struct canvas_ui *ui, size_t slot)
{
	if (slot != ui->x11_active) {
		x11_raise(ui, slot);
		puts("X11 window focused.");
	}
}

int canvas_ui_x11_point(struct canvas_ui *ui, int x, int y, int focus, unsigned *app_x, unsigned *app_y)
{
	size_t hit = canvas_ui_x11_hit(ui, x, y);

	if (hit == CANVAS_X11_LIMIT || (!focus && hit != ui->x11_active))
		return 0;
	const struct canvas_window_box *box = &ui->x11[hit].box;
	int width = box->width, height = x11_content_height(ui, width);

	x -= box->x + X11_BORDER;
	y -= box->y + X11_HEADER;
	if (x < 0 || x >= width || y < 0 || y >= height)
		return 0;
	*app_x = (unsigned)(x * AIK_X11_WIDTH / width);
	*app_y = (unsigned)(y * AIK_X11_HEIGHT / height);
	if (focus)
		x11_focus(ui, hit);
	return 1;
}

void canvas_ui_x11_grab_point(const struct canvas_ui *ui, size_t slot, int x, int y, unsigned *app_x, unsigned *app_y)
{
	const struct canvas_window_box *box = &ui->x11[slot].box;
	int width = box->width, height = x11_content_height(ui, width);
	int local_x = x - box->x - X11_BORDER, local_y = y - box->y - X11_HEADER;

	local_x = local_x < 0 ? 0 : local_x >= width ? width - 1 : local_x;
	local_y = local_y < 0 ? 0 : local_y >= height ? height - 1 : local_y;
	*app_x = (unsigned)(local_x * AIK_X11_WIDTH / width);
	*app_y = (unsigned)(local_y * AIK_X11_HEIGHT / height);
}

static void draw_x11(struct canvas_ui *ui, struct surface *s, size_t slot)
{
	const struct canvas_x11_window *window = &ui->x11[slot];
	const struct canvas_window_box *box = window->dragging ? &window->preview : &window->box;
	int left = box->x + X11_BORDER, top = box->y + X11_HEADER;
	int right = left + box->width, bottom = top + x11_content_height(ui, box->width);

	int active = slot == ui->x11_active;

	panel(s, box->x, box->y, box->width + 2 * X11_BORDER, x11_outer_height(ui, box->width), 13,
	      active ? DARK : NIGHT);
	writing(s, left, box->y + 20, box->width - X11_CONTROLS - 12, 23, 1, active ? WHITE : SUBTLE,
		x11_title(window));
	button(ui, s, right - X11_CONTROLS, box->y + 9, 52, "−", 0, 0);
	button(ui, s, right - 54, box->y + 9, 54, "×", 0, 0);
	for (int i = 0; i < 3; ++i)
		panel(s, right + 1 - i * 4, bottom + 5 + i * 3, 3, 2, 1, SUBTLE);

	if (!window->pixels) {
		panel(s, left, top, box->width, bottom - top, 0, 0x10191d);
		writing(s, left + 23, top + 22, box->width - 46, 19, 1, SUBTLE, L_("正在启动 X11 应用…"));
		return;
	}
	left = left * s->width / WIDTH;
	top = top * s->height / HEIGHT;
	int w = right * s->width / WIDTH - left;
	int h = bottom * s->height / HEIGHT - top;

	for (int row = 0; row < h; ++row)
		for (int col = 0; col < w; ++col) {
			size_t source = ((size_t)(row * AIK_X11_HEIGHT / h) * AIK_X11_WIDTH +
					 col * AIK_X11_WIDTH / w) * 3;
			size_t destination = ((size_t)(top + row) * s->width + left + col) * 3;

			memcpy(s->rgb + destination, window->pixels + source, 3);
		}
}

static void draw_x11_stack(struct canvas_ui *ui, struct surface *s)
{
	size_t sorted[CANVAS_X11_LIMIT], count = 0;

	for (size_t slot = 0; slot < CANVAS_X11_LIMIT; ++slot) {
		if (!canvas_ui_x11_visible(ui, slot))
			continue;
		size_t position = count++;

		while (position && ui->x11[sorted[position - 1]].order > ui->x11[slot].order) {
			sorted[position] = sorted[position - 1];
			--position;
		}
		sorted[position] = slot;
	}
	for (size_t i = 0; i < count; ++i)
		draw_x11(ui, s, sorted[i]);
}

static int anchored_x(enum canvas_anchor anchor, int outer_width)
{
	switch (anchor) {
	case CANVAS_ANCHOR_LEFT: return 50;
	case CANVAS_ANCHOR_RIGHT: return WIDTH - 50 - outer_width;
	default: return (WIDTH - outer_width) / 2;
	}
}

static struct canvas_window_box planned_window(const struct canvas_ui *ui, const struct canvas_window_plan *plan)
{
	if (!strcmp(plan->app, "files"))
		return (struct canvas_window_box){ anchored_x(plan->anchor, FILE_WINDOW_WIDTH), 97, FILE_WINDOW_WIDTH };
	int width = plan->size == CANVAS_WINDOW_COMPACT ? X11_MIN_WIDTH :
		plan->size == CANVAS_WINDOW_WIDE ? X11_MAX_WIDTH : AIK_X11_WIDTH;
	int max_width = x11_width_for_height(ui, X11_BOTTOM - X11_TOP - X11_HEADER - X11_BORDER);

	if (width > max_width)
		width = max_width;
	return (struct canvas_window_box){ anchored_x(plan->anchor, width + 2 * X11_BORDER), X11_TOP, width };
}

static struct canvas_window_box apply_window_plan(const struct canvas_ui *ui, const struct canvas_window_plan *plan,
						 struct canvas_window_binding *binding, struct canvas_window_box box)
{
	if (!plan) {
		if (binding->set)
			box = binding->previous;
		binding->set = 0;
		return box;
	}
	if (binding->set && binding->anchor == plan->anchor && binding->size == plan->size)
		return box;
	if (!binding->set)
		binding->previous = box;
	binding->anchor = plan->anchor;
	binding->size = plan->size;
	binding->set = 1;
	return planned_window(ui, plan);
}

static void sync_window_plans(struct canvas_ui *ui)
{
	struct canvas_file_window *files = *file_window_slot(ui);

	if (files && !files->moving) {
		struct canvas_window_box box = { files->x, files->y, FILE_WINDOW_WIDTH };

		box = apply_window_plan(ui, canvas_window_find(&ui->layout, "files"), &files->layout_binding, box);
		files->x = box.x;
		files->y = box.y;
	}
	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		struct canvas_x11_window *window = &ui->x11[i];

		if (x11_on_canvas(ui, window) && !window->dragging && window->item.id[0])
			window->box = apply_window_plan(ui, canvas_window_find(&ui->layout, window->item.id),
							&window->layout_binding, window->box);
	}
}

static void draw_window_plans(struct canvas_ui *ui, struct surface *s, const struct canvas_layout *layout)
{
	for (size_t i = 0; i < layout->window_count; ++i) {
		const struct canvas_window_plan *plan = &layout->windows[i];
		struct canvas_window_box box = planned_window(ui, plan);
		int files = !strcmp(plan->app, "files");
		int width = files ? box.width : box.width + 2 * X11_BORDER;
		int height = files ? FILE_WINDOW_HEIGHT : x11_outer_height(ui, box.width);
		int bottom = box.y + height;
		const char *title = files ? L_("文件管理器") : plan->app;

		/* Keep the preview decisions above the window schematic. */
		int top = box.y < 155 ? 155 : box.y;

		if (bottom > 677)
			bottom = 677;
		panel(s, box.x, top, width, 39, 8, 0x365864);
		panel(s, box.x, top + 39, 2, bottom - top - 39, 0, 0x84adba);
		panel(s, box.x + width - 2, top + 39, 2, bottom - top - 39, 0, 0x84adba);
		panel(s, box.x, bottom - 2, width, 2, 0, 0x84adba);
		writing(s, box.x + 13, top + 10, width - 25, 17, 1, WHITE, title);
	}
}

static void overview_open(struct canvas_ui *ui, size_t index)
{
	use_canvas(ui, ui->list[index - 1].id, 1);
	if (ui->result != CANVAS_OK)
		return;
	struct canvas_file_window *files = *file_window_slot(ui);
	size_t slot = x11_top(ui, 0);

	if (files && !files->minimized)
		ui->mode = CANVAS_FILES;
	else if (slot < CANVAS_X11_LIMIT)
		x11_restore(ui, slot);
}

static int overview_move_window(struct canvas_ui *ui, size_t window, int64_t source, size_t target)
{
	struct canvas_summary row;

	if (!target || target > ui->count || ui->list[target - 1].id == source ||
	    canvas_find(ui->store, ui->list[target - 1].id, &row) != CANVAS_OK)
		return 0;
	if (window == OVERVIEW_FILE) {
		struct canvas_file_window *files = *file_window_at(ui, source);

		if (!files || *file_window_at(ui, row.id)) {
			strcpy(ui->app_notice, L_("目标画布已有文件窗口，或来源窗口已关闭。"));
			return 0;
		}
		files->canvas_id = row.id;
		files->layout_binding.set = 0;
		files->back = CANVAS_DESKTOP;
		if (ui->overview_active == source && ui->overview_back == CANVAS_FILES)
			ui->overview_back = CANVAS_DESKTOP;
	} else if (window && window <= CANVAS_X11_LIMIT) {
		size_t slot = window - 1;

		if (ui->x11[slot].owner != source)
			return 0;
		ui->x11[slot].owner = row.id;
		ui->x11[slot].layout_binding.set = 0;
		ui->x11[slot].back = CANVAS_DESKTOP;
		if (ui->current.id == source && ui->x11_active == slot) {
			ui->x11_active = x11_top(ui, 0);
			if (ui->x11_active == CANVAS_X11_LIMIT && ui->overview_back == CANVAS_X11)
				ui->overview_back = CANVAS_DESKTOP;
		}
	} else {
		return 0;
	}
	ui->overview_focus = target;
	ui->overview_menu = 0;
	ui->overview_move = 0;
	strcpy(ui->app_notice, L_("窗口已移动。"));
	puts("Window moved across canvases.");
	return 1;
}

static void overview_pick_window(struct canvas_ui *ui, size_t index)
{
	if (!index || index > ui->count)
		return;
	int64_t owner = ui->list[index - 1].id;
	struct canvas_file_window *files = *file_window_at(ui, owner);
	size_t slots[CANVAS_X11_LIMIT], count = overview_windows(ui, owner, slots);

	ui->overview_menu = 0;
	ui->overview_move = files && !files->minimized ? OVERVIEW_FILE : count ? slots[count - 1] + 1 : 0;
	ui->overview_move_owner = owner;
	if (!ui->overview_move)
		strcpy(ui->app_notice, L_("这张画布没有可移动的窗口。"));
}

static enum canvas_control overview_choose(struct canvas_ui *ui, size_t index)
{
	if (ui->overview_move) {
		overview_move_window(ui, ui->overview_move, ui->overview_move_owner, index);
		return CANVAS_STAY;
	}
	if (!index) {
		canvas_ui_hide(ui);
		return CANVAS_BACK_AI;
	}
	if (index == ui->count + 1)
		create(ui, 0, 0);
	else if (index <= ui->count)
		overview_open(ui, index);
	return CANVAS_STAY;
}

static void draw_timer_panel(struct canvas_ui *ui, struct surface *s)
{
	char local[80], digits[12], summary[140], title[CANVAS_NAME];
	struct canvas_timer timer;
	int installed = canvas_layout_has_timer(&ui->layout);
	enum canvas_result status = canvas_timer_get(ui->store, ui->current.id, &timer);
	int due = status == CANVAS_OK && timer.deadline && timer.deadline <= (int64_t)time(NULL);

	ui->hit_count = 0;
	panel(s, 378, 141, 684, 604, 15, DARK);
	panel(s, 392, 155, 656, 576, 14, PANEL);
	writing(s, 420, 181, 410, 32, 1, INK, L_("定时提醒"));
	button(ui, s, 835, 170, 178, ui->timer_proposed ? L_("继续编辑  Esc") : L_("返回  Esc"), 27, 0);
	canvas_title_display(ui->current.title, title, sizeof(title));
	writing(s, 420, 229, 594, 17, 1, MUTE, title);

	if (status != CANVAS_OK)
		snprintf(summary, sizeof(summary), "%s", L_("无法读取提醒"));
	else if (timer.deadline) {
		format_time(local, sizeof(local), (time_t)timer.deadline, "%Y-%m-%d %H:%M %Z");
		snprintf(summary, sizeof(summary), "%s   %s", due ? L_("提醒已到") : L_("已设提醒"), local);
	} else {
		snprintf(summary, sizeof(summary), "%s", L_("尚未设置提醒"));
	}
	panel(s, 419, 273, 601, 66, 8, due ? WARN : FOCUS);
	writing(s, 436, 294, 565, 22, 1, INK, summary);

	if (ui->timer_proposed) {
		format_time(local, sizeof(local), (time_t)ui->timer_proposed, "%Y-%m-%d %H:%M %Z");
		writing(s, 420, 370, 593, 24, 1, INK, local);
		writing(s, 420, 418, 593, 17, 1, MUTE,
			ui->timer_expected.deadline ? L_("确认后替换这张画布的提醒。") : L_("确认后创建这张画布的提醒。"));
		button(ui, s, 420, 526, 251, L_("确认提醒  Enter"), '\r', 1);
	} else if (installed) {
		char slots[4] = { '_', '_', '_', '_' };

		memcpy(slots, ui->timer_digits, ui->timer_length);
		snprintf(digits, sizeof(digits), "%c%c:%c%c", slots[0], slots[1], slots[2], slots[3]);
		writing(s, 420, 369, 592, 17, 1, MUTE, L_("输入本地时间（四位数字，24 小时制）"));
		panel(s, 420, 405, 240, 73, 8, FOCUS);
		writing(s, 440, 420, 210, 32, 1, INK, digits);
		button(ui, s, 420, 526, 207, L_("预览时间  Enter"), ui->timer_length == 4 ? '\r' : 0, ui->timer_length == 4);
		button(ui, s, 645, 526, 182, L_("移出卡片  U"), 'u', 0);
	} else {
		writing(s, 420, 371, 589, 19, 2, INK, L_("将一次性提醒卡片放到当前画布。"));
		button(ui, s, 420, 526, 257, L_("预览添加  N"), 'n', 1);
	}
	if (status == CANVAS_OK && timer.deadline && !ui->timer_proposed)
		button(ui, s, 420, 590, 251, due ? L_("关闭已到提醒  C") : L_("取消已设提醒  C"), 'c', 0);
	writing(s, 420, 673, 595, 16, 1, MUTE, L_("当前画布打开时显示到期提示。"));
}

void canvas_ui_draw(struct canvas_ui *ui, struct surface *s, const struct desktop_readings *readings,
		    int64_t notice_count, int notices_open, int settings_open)
{
	ui->hit_count = 0;
	const struct canvas_layout *layout = visible_layout(ui);
	int show_dock = uses_dock(ui->mode) || ui->mode == CANVAS_DRAFT_REVIEW ||
			ui->mode == CANVAS_PREVIEW || ui->mode == CANVAS_APPEARANCE;
	int show_wallpaper = ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_FILES || ui->mode == CANVAS_X11 ||
			     ui->mode == CANVAS_DRAFT_REVIEW || ui->mode == CANVAS_PREVIEW ||
			     ui->mode == CANVAS_RENAME || ui->mode == CANVAS_APPEARANCE || ui->mode == CANVAS_TIMER_PANEL ||
			     ui->mode == CANVAS_MANAGE;

	enum canvas_wallpaper choice = layout->wallpaper;
	/* A picture of the user's own stands in for the built-in wallpaper while
	 * the layout on show keeps the wallpaper of the canvas. Under the
	 * appearance panel and in a preview another built-in one is shown. */
	const struct wallpaper_picture *own =
		layout->wallpaper == ui->layout.wallpaper && ui->local_picture.rgb ? &ui->local_picture : NULL;
	/* The picker belongs to the appearance panel: a canvas that turned
	 * elsewhere while it was open has closed it. */
	if (ui->picker && ui->mode != CANVAS_FILES)
		close_file_window(&ui->picker);
	struct canvas_file_window *files = files_window(ui);

	if (!show_wallpaper)
		wallpaper_clear(&ui->wallpaper);
	int wp_failed = 1;
	if (show_wallpaper) {
		if (notices_open) {
			int wp_w = (DESKTOP_WIDTH - DESKTOP_NOTICE_WIDTH) * s->width / DESKTOP_WIDTH;
			int wp_h = DESKTOP_DOCK_Y * s->height / DESKTOP_HEIGHT;
			wp_failed = wallpaper_draw_fit_source(&ui->wallpaper, choice, own, s, 0, 0, wp_w, wp_h);
		} else {
			wp_failed = wallpaper_draw_source(&ui->wallpaper, choice, own, s);
		}
	}
	if (wp_failed)
		panel(s, 0, 0, WIDTH, HEIGHT, 0, show_wallpaper || ui->mode == CANVAS_APPS ? 0x173239 : NIGHT);
	if (!show_dock && ui->mode != CANVAS_SWITCHER) {
		surface_desktop_bar(s);
		surface_bar_clock(s);
		if (ui->mode != CANVAS_APPS && ui->mode != CANVAS_RENAME && ui->mode != CANVAS_TIMER_PANEL) {
			bar_action(ui, s, 28, 115, L_("画布总览"), 'd', 0);
			/* The cell takes the room its words need: Professional AI is
			 * longer than its Chinese. It grows into the free bar before the
			 * clock; a tier whose words fit keeps its 113. */
			const char *pro = L_("专业 AI");

			bar_action(ui, s, 1100, surface_text_room(s, 17, 113 - 22, pro) + 22,
				   pro, 'a', 0);
		}
	}
	if (uses_dock(ui->mode))
		sync_window_plans(ui);
	if (ui->mode == CANVAS_APPS) {
		draw_apps(ui, s);
		return;
	}
	if (ui->mode == CANVAS_X11) {
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_x11_stack(ui, s);
		desktop_dock(ui, s, readings, notice_count, notices_open, settings_open);
		return;
	}
	switch (ui->mode) {
	case CANVAS_DRAFT_TARGET: draw_switcher(ui, s); break;
	case CANVAS_SWITCHER: draw_overview(ui, s); break;
	case CANVAS_HISTORY: draw_history(ui, s); break;
	case CANVAS_MANAGE:
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_manage(ui, s);
		break;
	case CANVAS_TIMER_PANEL:
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_timer_panel(ui, s);
		break;
	case CANVAS_FILES:
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_file_window(ui, s, files);
		break;
	default: draw_cards(ui, s, readings->ram, readings->disk); break;
	}
	if (show_dock)
		desktop_dock(ui, s, readings, notice_count, notices_open, settings_open);
	/* Under the appearance bar the line keeps its distance from it: the bar
	 * ends at 805, and a line set right there loses the top of its glyphs
	 * with a face taller than the one of the build machine. The words are
	 * the ones canvas_line_text() names, so the tips of the dock keep clear
	 * of them. */
	writing(s, CANVAS_LINE_X, show_dock ? (ui->mode == CANVAS_APPEARANCE ? 815 : CANVAS_LINE_Y) : 831, ui->mode == CANVAS_DESKTOP && ui->pin_selected < ui->layout.count ? 1030 : 1332,
		CANVAS_LINE_SIZE, 1, WARN, canvas_line_text(ui));
}

static void rename_input(struct canvas_ui *ui, unsigned char key)
{
	switch (key) {
	case 27:
		ui->mode = CANVAS_DESKTOP;
		ui->result = CANVAS_OK;
		return;
	case '\n':
	case '\r':
		if (!ui->name_overflow) {
			ui->result = canvas_rename(ui->store, ui->current.id, ui->name);
			if (ui->result == CANVAS_OK)
				use_canvas(ui, ui->current.id, 0);
		}
		return;
	case 21:
		ui->name_len = ui->name_overflow = 0;
		break;
	case 8:
	case 127:
		if (ui->name_len)
			do {
				--ui->name_len;
			} while (ui->name_len && ((unsigned char)ui->name[ui->name_len] & 0xc0) == 0x80);
		ui->name_overflow = 0;
		break;
	default:
		if (key >= 32) {
			if (ui->name_len + 1 < sizeof(ui->name))
				ui->name[ui->name_len++] = (char)key;
			else
				ui->name_overflow = 1;
		}
		break;
	}
	ui->name[ui->name_len] = 0;
}

static void navigation(struct canvas_ui *ui, unsigned char key)
{
	int history = ui->mode == CANVAS_HISTORY;
	int64_t offset = history ? ui->history_offset : ui->list_offset;

	if (key == 'j' && ui->selected + 1 < ui->count)
		++ui->selected;
	else if (key == 'k' && ui->selected)
		--ui->selected;
	else if ((key == 'p' && offset) || (key == ']' && ui->more)) {
		offset += key == 'p' ? -CANVAS_PAGE : CANVAS_PAGE;
		if (history)
			start_history(ui, offset);
		else
			set_list(ui, offset);
	}
}

static void open_files(struct canvas_ui *ui)
{
	struct canvas_file_window **slot = file_window_slot(ui);
	struct canvas_file_window *window = *slot;
	int reopening = window != NULL;

	if (!reopening) {
		/* The view brings the engine of files_ui.c up on the canvas's directory. */
		window = calloc(1, sizeof(*window));
		if (window)
			window->view = files_ui_open(ui->files_root, 0);
		if (!window || !window->view) {
			files_ui_close(window ? window->view : NULL);
			free(window);
			ui->result = CANVAS_OK;
			strcpy(ui->app_notice, L_("打不开当前目录。请检查目录是否可读。"));
			puts("File manager could not open the directory.");
			return;
		}
		window->canvas_id = ui->current.id;
		window->x = (WIDTH - FILE_WINDOW_WIDTH) / 2 - 5;
		window->y = 97;
		*slot = window;
	}
	window->back = ui->mode == CANVAS_APPS ? CANVAS_APPS : CANVAS_DESKTOP;
	window->minimized = 0;
	ui->mode = CANVAS_FILES;
	ui->app_notice[0] = 0;
	ui->result = CANVAS_OK;
	puts(reopening ? "File manager restored." : "File manager opened.");
}

/* The Files window as the picker of a wallpaper picture: it opens on the
 * pictures of the user, shows images only, and goes back to the appearance
 * panel once it has a picture or is cancelled. */
static void open_picker(struct canvas_ui *ui)
{
	struct canvas_file_window *window = calloc(1, sizeof(*window));

	if (window)
		window->view = files_ui_open(NULL, 1);
	if (!window || !window->view) {
		files_ui_close(window ? window->view : NULL);
		free(window);
		strcpy(ui->app_notice, L_("打不开图片文件夹。请检查主目录是否可读。"));
		puts("Wallpaper picker could not open.");
		return;
	}
	window->picking = 1;
	window->canvas_id = ui->current.id;
	window->x = (WIDTH - FILE_WINDOW_WIDTH) / 2 - 5;
	window->y = 97;
	ui->picker = window;
	ui->mode = CANVAS_FILES;
	ui->app_notice[0] = 0;
	puts("Wallpaper picker opened.");
}

/* The canvas goes back to its built-in wallpaper, for good. */
static void restore_wallpaper(struct canvas_ui *ui)
{
	char reason[120];

	if (!ui->local_picture.rgb) {
		strcpy(ui->app_notice, L_("这张画布现在用的就是内置壁纸。"));
		return;
	}
	if (wallpaper_pick_restore(ui, reason, sizeof(reason)) != 0) {
		snprintf(ui->app_notice, sizeof(ui->app_notice), "%s", reason);
		puts("Local wallpaper dropped for this run only.");
	} else {
		strcpy(ui->app_notice, L_("已恢复内置壁纸。"));
		puts("Local wallpaper removed.");
	}
}

static void pick_app_page(struct canvas_ui *ui, size_t offset)
{
	const struct app_item *page[APP_PAGE] = {0};

	ui->app_offset = offset;
	ui->app_selected = 0;
	ui->app_total = app_catalog_filter(&ui->apps, ui->app_query, offset, page, &ui->app_count);
	for (size_t i = 0; i < APP_PAGE; ++i) {
		if (ui->app_page[i] == page[i])
			continue;
		app_icon_clear(&ui->app_icons[i]);
		ui->app_page[i] = page[i];
		if (page[i])
			app_catalog_icon(&ui->apps, page[i], &ui->app_icons[i]);
	}
}

static void open_apps(struct canvas_ui *ui)
{
	clear_app_icons(ui);
	app_catalog_refresh(&ui->apps);
	ui->app_input = 0;
	ui->app_notice[0] = ui->app_query[0] = 0;
	pick_app_page(ui, 0);
	ui->apps_back = ui->mode;
	ui->mode = CANVAS_APPS;
	puts("Application picker opened.");
}

static enum app_launch run_app_item(struct canvas_ui *ui, const struct app_item *item)
{
	const char *notice;
	enum app_launch result = app_catalog_launch(&ui->apps, item, ui->x11_available);

	switch (result) {
	case APP_OPEN_FILES:
		open_files(ui);
		if (ui->mode == CANVAS_FILES)
			return result;
		notice = L_("文件管理器打不开当前目录。");
		break;
	case APP_EMBED_X11:
		return result;
	case APP_LAUNCHED:
		notice = L_("启动请求已交给当前图形会话。");
		puts("Desktop app launch dispatched.");
		break;
	case APP_NEEDS_DISPLAY:
		notice = L_("这个应用需要已运行的本地图形会话。");
		puts("Desktop app needs an X11 session.");
		break;
	case APP_NEEDS_TERMINAL:
		notice = L_("这是终端程序，请从文字终端打开。");
		puts("Desktop app needs a terminal.");
		break;
	case APP_NEEDS_BUS:
		notice = L_("这个应用需要桌面会话的 D-Bus 启动服务。");
		puts("Desktop app needs D-Bus activation.");
		break;
	case APP_CHANGED:
		notice = L_("应用登记已变化。请刷新目录后重试。");
		puts("Desktop app entry changed.");
		break;
	default:
		notice = L_("应用启动失败。");
		break;
	}
	snprintf(ui->app_notice, sizeof(ui->app_notice), "%s", notice);
	return result;
}

static enum canvas_control request_x11(struct canvas_ui *ui, const struct app_item *item)
{
	const char *id = item ? item->id : "";

	size_t free_slot = CANVAS_X11_LIMIT;

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		struct canvas_x11_window *window = &ui->x11[i];

		if (x11_on_canvas(ui, window) && !strcmp(window->item.id, id)) {
			x11_restore(ui, i);
			return CANVAS_STAY;
		}
		if (!window->owner && free_slot == CANVAS_X11_LIMIT)
			free_slot = i;
	}
	if (free_slot == CANVAS_X11_LIMIT) {
		snprintf(ui->app_notice, sizeof(ui->app_notice), L_("已打开 %d 个 X11 应用。关闭一个后可继续。"), CANVAS_X11_LIMIT);
		puts("X11 window limit reached.");
		return CANVAS_STAY;
	}
	ui->app_notice[0] = 0;
	ui->x11_requested = free_slot;
	ui->x11[free_slot] = (struct canvas_x11_window){
		.back = ui->mode,
	};
	if (item)
		ui->x11[free_slot].item = *item;
	return CANVAS_OPEN_X11;
}

static enum canvas_control run_app(struct canvas_ui *ui, size_t row)
{
	if (row >= ui->app_count)
		return CANVAS_STAY;
	ui->app_selected = row;
	const struct app_item *item = ui->app_page[row];

	return run_app_item(ui, item) == APP_EMBED_X11 ? request_x11(ui, item) : CANVAS_STAY;
}

static enum canvas_control run_pin(struct canvas_ui *ui, size_t index)
{
	if (index >= ui->layout.count)
		return CANVAS_STAY;
	const struct canvas_tile *tile = &ui->layout.tiles[index];

	if (tile->value == CANVAS_APP_FILES) {
		open_files(ui);
		return CANVAS_STAY;
	}
	if (tile->value != CANVAS_APP_EXTERNAL)
		return CANVAS_STAY;
	struct canvas_app_pin *cached = resolve_pin(ui, index, tile->app_id);

	ui->pin_selected = index;
	if (!cached->available) {
		strcpy(ui->app_notice, L_("应用暂不可用。重新安装或按 R 刷新。"));
		puts("Pinned application unavailable.");
		cached->id[0] = 0;
		return CANVAS_STAY;
	}
	enum app_launch result = run_app_item(ui, &cached->item);

	if (result == APP_CHANGED)
		cached->id[0] = 0;
	return result == APP_EMBED_X11 ? request_x11(ui, &cached->item) : CANVAS_STAY;
}

static void open_timer_panel(struct canvas_ui *ui)
{
	ui->timer_proposed = 0;
	ui->timer_length = 0;
	ui->timer_expected = (struct canvas_timer){0};
	ui->app_notice[0] = 0;
	ui->result = canvas_timer_get(ui->store, ui->current.id, &ui->timer_expected);
	ui->mode = CANVAS_TIMER_PANEL;
	puts("Canvas timer panel opened.");
}

enum canvas_result canvas_ui_visit_reminder(struct canvas_ui *ui, size_t index)
{
	struct canvas_summary row;
	struct canvas_layout layout;

	if (index >= ui->reminders_count)
		return CANVAS_MISSING;
	enum canvas_result rc = canvas_reminder_open(ui->store, &ui->reminders[index], &row, &layout);

	if (rc != CANVAS_OK) {
		puts("Canvas reminder changed before opening.");
		return rc;
	}
	if (ui->mode == CANVAS_FILES || ui->mode == CANVAS_APPS)
		clear_app_icons(ui);
	adopt_canvas(ui, &row, &layout);
	open_timer_panel(ui);
	puts("Canvas reminder destination opened.");
	return CANVAS_OK;
}

static void preview_timer_card(struct canvas_ui *ui, int remove)
{
	char body[CANVAS_LAYOUT_BYTES + 1];

	ui->result = canvas_copy_body(ui->store, ui->current.id, ui->current.revision, body, sizeof(body));
	if (ui->result != CANVAS_OK)
		return;
	int rc = remove ? canvas_layout_remove_timer(body, ui->draft_body, &ui->draft) :
		(int)canvas_layout_add_timer(body, ui->draft_body, &ui->draft);

	if (rc) {
		strcpy(ui->app_notice, rc == CANVAS_PIN_FULL ? L_("当前画布放不下提醒卡片。") : L_("无法预览这次组件改动。"));
		return;
	}
	ui->review = CANVAS_REVIEW_TIMER;
	ui->diff = canvas_layout_diff(&ui->layout, &ui->draft);
	ui->show_base = 0;
	ui->mode = CANVAS_DRAFT_REVIEW;
	puts("Canvas timer layout preview.");
}

static int64_t next_local_minute(const char digits[5])
{
	int hour = (digits[0] - '0') * 10 + digits[1] - '0';
	int minute = (digits[2] - '0') * 10 + digits[3] - '0';
	time_t now = time(NULL);
	struct tm date;

	if (hour > 23 || minute > 59 || now < 0)
		return 0;
	/* Walk actual instants so skipped or repeated civil times are handled correctly. */
	time_t candidate = now - now % 60 + 60;

	for (int step = 0; step < 48 * 60; ++step, candidate += 60)
		if (localtime_r(&candidate, &date) && date.tm_hour == hour && date.tm_min == minute)
			return (int64_t)candidate;
	return 0;
}

static void save_timer(struct canvas_ui *ui, int64_t deadline)
{
	if (ui->result != CANVAS_OK)
		return;
	enum canvas_result result = canvas_timer_set(ui->store, ui->current.id, ui->current.revision,
						    ui->timer_expected.generation, deadline);

	if (result == CANVAS_OK) {
		use_canvas(ui, ui->current.id, 0);
		strcpy(ui->app_notice, deadline ? L_("提醒已设置。") : L_("提醒已关闭。"));
		puts(deadline ? "Canvas reminder armed." : "Canvas reminder cleared.");
	} else if (result == CANVAS_STALE) {
		use_canvas(ui, ui->current.id, 0);
		strcpy(ui->app_notice, L_("提醒或画布已有更新。请重新打开组件面板。"));
	} else if (result != CANVAS_UNCHANGED) {
		ui->timer_proposed = 0;
		strcpy(ui->app_notice, L_("提醒未保存。请重新核对时间。"));
	}
}

static void timer_input(struct canvas_ui *ui, unsigned char key)
{
	int installed = canvas_layout_has_timer(&ui->layout);

	switch (key) {
	case 27:
		if (ui->timer_proposed)
			ui->timer_proposed = 0;
		else
			use_canvas(ui, ui->current.id, 0);
		break;
	case 'n':
		if (!installed)
			preview_timer_card(ui, 0);
		break;
	case 'u':
		if (installed && !ui->timer_proposed)
			preview_timer_card(ui, 1);
		break;
	case 'c':
		if (ui->timer_expected.deadline && !ui->timer_proposed)
			save_timer(ui, 0);
		break;
	case '\r':
	case '\n':
		if (ui->timer_proposed) {
			save_timer(ui, ui->timer_proposed);
		} else if (installed && ui->timer_length == 4) {
			ui->timer_proposed = next_local_minute(ui->timer_digits);
			if (ui->timer_proposed) {
				ui->app_notice[0] = 0;
				puts("Canvas reminder time preview.");
			} else {
				strcpy(ui->app_notice, L_("请输入有效的本地时间。"));
				puts("Canvas reminder time invalid.");
			}
		}
		break;
	case 8:
	case 127:
		if (ui->timer_length && !ui->timer_proposed)
			--ui->timer_length;
		break;
	default:
		if (installed && !ui->timer_proposed && key >= '0' && key <= '9' && ui->timer_length < 4) {
			ui->timer_digits[ui->timer_length++] = (char)key;
			ui->app_notice[0] = 0;
		}
		break;
	}
}

static void select_next_pin(struct canvas_ui *ui)
{
	size_t count = ui->layout.count;

	for (size_t i = 0; i < count; ++i) {
		size_t index = (i + (ui->pin_selected < count ? ui->pin_selected + 1 : 0)) % count;

		if (canvas_tile_is_shortcut(&ui->layout.tiles[index])) {
			ui->pin_selected = index;
			return;
		}
	}
}

static void begin_pin(struct canvas_ui *ui, size_t index)
{
	char current_body[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_summary current;
	struct app_item resolved;

	if (index >= ui->app_count || !canvas_external_app_id(ui->app_page[index]->id))
		return;
	const struct app_item *selection = ui->app_page[index];

	ui->app_selected = index;
	ui->app_notice[0] = 0;
	if (app_catalog_resolve(&ui->apps, selection->id, &resolved) ||
	    !app_catalog_registration_matches(selection, &resolved)) {
		strcpy(ui->app_notice, L_("应用登记已变化。请刷新目录后重试。"));
		puts("Canvas pin registration changed.");
		return;
	}
	if (canvas_find(ui->store, ui->current.id, &current) != CANVAS_OK ||
	    canvas_copy_body(ui->store, current.id, current.revision, current_body, sizeof(current_body)) != CANVAS_OK ||
	    canvas_layout_read(current_body, strlen(current_body), &ui->layout)) {
		strcpy(ui->app_notice, L_("当前画布不可用。请返回桌面列表重开。"));
		return;
	}
	ui->current = current;
	switch (canvas_layout_pin(current_body, resolved.id, resolved.name, ui->draft_body, &ui->draft)) {
	case CANVAS_PIN_OK:
		clear_pins(ui);
		ui->pin_registration = resolved;
		ui->review = CANVAS_REVIEW_PIN;
		ui->diff = canvas_layout_diff(&ui->layout, &ui->draft);
		ui->show_base = 0;
		ui->result = CANVAS_OK;
		ui->mode = CANVAS_DRAFT_REVIEW;
		puts("Canvas pin preview opened.");
		break;
	case CANVAS_PIN_EXISTS:
		strcpy(ui->app_notice, L_("此应用已固定在当前画布。"));
		puts("Canvas app already pinned.");
		break;
	case CANVAS_PIN_FULL:
		strcpy(ui->app_notice, L_("当前画布没有可放置快捷方式的空位。"));
		puts("Canvas pin has no space.");
		break;
	default:
		strcpy(ui->app_notice, L_("当前画布无法生成快捷方式预览。"));
		break;
	}
}

static enum canvas_control app_input(struct canvas_ui *ui, unsigned char key)
{
	if (key == 27) {
		clear_app_icons(ui);
		ui->app_notice[0] = 0;
		ui->mode = ui->apps_back;
	} else if (key == 7) { /* Ctrl+G */
		begin_pin(ui, ui->app_selected);
	} else if (key == '\r' || key == '\n') {
		return run_app(ui, ui->app_selected);
	} else if (key == '\t' && ui->app_count) {
		ui->app_selected = (ui->app_selected + 1) % ui->app_count;
		ui->app_notice[0] = 0;
	} else if (key == 18) { /* Ctrl+R */
		clear_app_icons(ui);
		app_catalog_refresh(&ui->apps);
		ui->app_notice[0] = 0;
		pick_app_page(ui, 0);
	} else if ((key == 16 && ui->app_offset) || (key == 14 && ui->app_offset + APP_PAGE < ui->app_total)) {
		ui->app_notice[0] = 0;
		pick_app_page(ui, key == 16 ? ui->app_offset - APP_PAGE : ui->app_offset + APP_PAGE);
	} else if (key == 21 || key == 8 || key == 127 || key >= 32) {
		if (key == 21) {
			ui->app_input = 0;
		} else if (key == 8 || key == 127) {
			if (ui->app_input)
				do {
					--ui->app_input;
				} while (ui->app_input && ((unsigned char)ui->app_query[ui->app_input] & 0xc0) == 0x80);
		} else if (ui->app_input + 1 < sizeof(ui->app_query)) {
			ui->app_query[ui->app_input++] = (char)key;
		}
		ui->app_query[ui->app_input] = ui->app_notice[0] = 0;
		pick_app_page(ui, 0);
	}
	return CANVAS_STAY;
}

void canvas_ui_arrow(struct canvas_ui *ui, enum canvas_arrow arrow)
{
	if (ui->mode == CANVAS_FILES) {
		/* The console's cursor keys reach the window; Up and Down are its
		 * list, Left goes up a level and Right opens the entry. */
		static const enum files_ui_arrow arrows[4] = { FILES_ARROW_UP, FILES_ARROW_DOWN, FILES_ARROW_LEFT, FILES_ARROW_RIGHT };
		struct canvas_file_window *window = files_window(ui);

		if (window)
			(void)files_after(ui, window, files_ui_arrow(window->view, files_host(ui, window), arrows[arrow], 0, 0));
		return;
	}
	if (ui->mode == CANVAS_SWITCHER) {
		size_t columns = ui->count < 2 ? ui->count + 2 : 4;
		int delta = arrow == CANVAS_RIGHT ? 1 : arrow == CANVAS_LEFT ? -1 :
			arrow == CANVAS_DOWN ? (int)columns : -(int)columns;
		int next = (int)ui->overview_focus + delta;

		ui->overview_menu = 0;
		if (next >= 0 && next <= (int)ui->count + 1)
			ui->overview_focus = (size_t)next;
		return;
	}
	if (ui->mode != CANVAS_APPS || !ui->app_count)
		return;

	size_t selected = ui->app_selected;
	size_t column = selected % APPS_COLUMNS;

	switch (arrow) {
	case CANVAS_UP:
		if (selected >= APPS_COLUMNS)
			selected -= APPS_COLUMNS;
		break;
	case CANVAS_DOWN:
		if (selected / APPS_COLUMNS < (ui->app_count - 1) / APPS_COLUMNS)
			selected = selected + APPS_COLUMNS < ui->app_count ? selected + APPS_COLUMNS : ui->app_count - 1;
		break;
	case CANVAS_LEFT:
		if (column)
			--selected;
		break;
	case CANVAS_RIGHT:
		if (column + 1 < APPS_COLUMNS && selected + 1 < ui->app_count)
			++selected;
		break;
	}
	if (selected != ui->app_selected) {
		ui->app_selected = selected;
		ui->app_notice[0] = 0;
	}
}

static size_t shortcut_at(const struct canvas_ui *ui, int x, int y)
{
	const struct canvas_layout *layout = &ui->layout;

	for (size_t i = 0; i < layout->count; ++i) {
		const struct canvas_tile *tile = &layout->tiles[i];
		int left = GRID_LEFT + tile->x * GRID_WIDTH / layout->columns;
		int top = GRID_TOP + tile->y * GRID_STEP;
		int right = GRID_LEFT + (tile->x + tile->width) * GRID_WIDTH / layout->columns - 18;

		if (canvas_tile_is_shortcut(tile) && x >= left && x < right &&
		    y >= top && y < top + tile->height * GRID_STEP - 12)
			return i;
	}
	return CANVAS_TILES;
}

static int grid_delta(int value, int step)
{
	return (value >= 0 ? value + step / 2 : value - step / 2) / step;
}

static void shortcut_destination(const struct canvas_ui *ui, size_t index, int dx, int dy, int *x, int *y)
{
	const struct canvas_tile *tile = &ui->layout.tiles[index];

	*x = tile->x + grid_delta(dx * ui->layout.columns, GRID_WIDTH);
	*y = tile->y + grid_delta(dy, GRID_STEP);
}

static int limit_coordinate(int value, int low, int high)
{
	return value < low ? low : value > high ? high : value;
}

static int file_window_position(const struct canvas_file_window *window, int from_x, int from_y,
				int x, int y, int *left, int *top)
{
	if (from_x < window->x || from_x >= window->x + FILE_MINIMIZE_X ||
	    from_y < window->y || from_y >= window->y + FILE_TITLE_HEIGHT)
		return 0;
	*left = limit_coordinate(window->x + x - from_x, 14, WIDTH - FILE_WINDOW_WIDTH - 14);
	*top = limit_coordinate(window->y + y - from_y, DESKTOP_BAR_HEIGHT + 10, HEIGHT - FILE_WINDOW_HEIGHT - 18);
	return 1;
}

static int x11_window_position(const struct canvas_ui *ui, const struct canvas_window_box *box, int from_x, int from_y,
			       int x, int y, struct canvas_window_box *target)
{
	int right = box->x + box->width + 2 * X11_BORDER;
	int bottom = box->y + x11_outer_height(ui, box->width);
	int dx = x - from_x, dy = y - from_y;

	*target = *box;
	if (from_x >= box->x && from_x < right - X11_BORDER - X11_CONTROLS &&
	    from_y >= box->y && from_y < box->y + X11_HEADER) {
		target->x = limit_coordinate(box->x + dx, 14, WIDTH - 14 - 2 * X11_BORDER - box->width);
		target->y = limit_coordinate(box->y + dy, DESKTOP_BAR_HEIGHT + 10, X11_BOTTOM - x11_outer_height(ui, box->width));
		return 1;
	}
	if (from_x < right - X11_GRIP || from_x >= right ||
	    from_y < bottom - X11_BORDER || from_y >= bottom)
		return 0;
	int by_height = x11_width_for_height(ui, dy);
	int max_width = WIDTH - 14 - box->x - 2 * X11_BORDER;
	int max_height = x11_width_for_height(ui, X11_BOTTOM - box->y - X11_HEADER - X11_BORDER);
	int upper = max_width < max_height ? max_width : max_height;
	int delta = abs(dx) >= abs(by_height) ? dx : by_height;

	target->width = limit_coordinate(box->width + delta, upper < X11_MIN_WIDTH ? upper : X11_MIN_WIDTH,
					 upper < X11_MAX_WIDTH ? upper : X11_MAX_WIDTH);
	return 1;
}

int canvas_ui_drag_clear(struct canvas_ui *ui)
{
	int visible = ui->drag_visible || ui->overview_drag;

	ui->drag_visible = 0;
	ui->overview_drag = 0;
	if (ui->x11_active < CANVAS_X11_LIMIT) {
		visible |= ui->x11[ui->x11_active].dragging;
		ui->x11[ui->x11_active].dragging = 0;
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = files_window(ui);

		if (window) {
			visible |= window->moving;
			window->moving = 0;
			files_ui_drag_clear(window->view);
		}
	}
	return visible;
}

int canvas_ui_drag_hint(struct canvas_ui *ui, int from_x, int from_y, int x, int y)
{
	if (ui->mode == CANVAS_SWITCHER) {
		size_t source = overview_at(ui, from_x, from_y);
		size_t dest = overview_at(ui, x, y);

		if (!overview_window_at(ui, source, from_x, from_y))
			return canvas_ui_drag_clear(ui);
		if (ui->overview_drag && dest == ui->overview_drop)
			return 0;
		ui->overview_drag = 1;
		ui->overview_drop = dest != source && dest > 0 && dest <= ui->count ? dest : CANVAS_PAGE + 2;
		return 1;
	}
	if (ui->mode == CANVAS_X11) {
		size_t slot = canvas_ui_x11_hit(ui, from_x, from_y);
		struct canvas_window_box target;

		if (slot == CANVAS_X11_LIMIT || !x11_window_position(ui, &ui->x11[slot].box, from_x, from_y, x, y, &target))
			return canvas_ui_drag_clear(ui);
		struct canvas_x11_window *window = &ui->x11[slot];
		struct canvas_window_box *preview = &window->preview;

		if (window->dragging && target.x == preview->x && target.y == preview->y &&
		    target.width == preview->width)
			return 0;
		x11_focus(ui, slot);
		window->dragging = 1;
		*preview = target;
		return 1;
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = files_window(ui);
		int left, top;

		if (!window)
			return 0;
		if (file_window_position(window, from_x, from_y, x, y, &left, &top)) {
			if (window->moving && left == window->drag_x && top == window->drag_y)
				return 0;
			window->moving = 1;
			window->drag_x = left;
			window->drag_y = top;
			return 1;
		}
		if (window->moving)
			return canvas_ui_drag_clear(ui);
		/* Held elsewhere in the window, the button draws a selection from the
		 * row it went down on to the row it is over. */
		return files_ui_drag(window->view, files_host(ui, window), from_x, from_y, x, y);
	}
	if (ui->mode != CANVAS_DESKTOP)
		return canvas_ui_drag_clear(ui);
	size_t index = shortcut_at(ui, from_x, from_y);

	if (index >= ui->layout.count)
		return canvas_ui_drag_clear(ui);
	const struct canvas_tile *tile = &ui->layout.tiles[index];
	int gx, gy;

	shortcut_destination(ui, index, x - from_x, y - from_y, &gx, &gy);
	if (gx < 0 || gy < 0 || gx + tile->width > ui->layout.columns || gy + tile->height > CANVAS_ROWS)
		return canvas_ui_drag_clear(ui);
	int fits = canvas_shortcut_fits(&ui->layout, index, gx, gy);

	if (ui->drag_visible && ui->drag_x == gx && ui->drag_y == gy && ui->drag_valid == fits)
		return 0;
	if (!ui->drag_visible)
		ui->app_notice[0] = 0;
	ui->drag_visible = 1;
	ui->drag_valid = fits;
	ui->drag_x = gx;
	ui->drag_y = gy;
	ui->drag_width = tile->width;
	ui->drag_height = tile->height;
	return 1;
}

static void edit_shortcut(struct canvas_ui *ui, size_t index, int remove, int x, int y)
{
	char body[CANVAS_LAYOUT_BYTES + 1];

	if (index >= ui->layout.count || !canvas_tile_is_shortcut(&ui->layout.tiles[index]))
		return;
	if (canvas_copy_body(ui->store, ui->current.id, ui->current.revision, body, sizeof(body)) != CANVAS_OK) {
		strcpy(ui->app_notice, L_("无法读取当前布局。"));
		return;
	}
	enum canvas_edit_result candidate = canvas_layout_edit_shortcut(body, ui->layout.tiles[index].id,
						remove, x, y, ui->draft_body, &ui->draft);

	if (candidate == CANVAS_EDIT_BLOCKED) {
		strcpy(ui->app_notice, L_("此位置放不下快捷方式，已保留原位置。"));
		puts("Canvas shortcut destination blocked.");
		return;
	}
	if (candidate != CANVAS_EDIT_OK) {
		if (candidate != CANVAS_EDIT_SAME)
			strcpy(ui->app_notice, L_("无法编辑选中的快捷方式。"));
		return;
	}
	enum canvas_result result = canvas_apply(ui->store, ui->current.id, ui->current.revision, ui->draft_body);

	if (result == CANVAS_OK || result == CANVAS_STALE)
		use_canvas(ui, ui->current.id, 0);
	if (result == CANVAS_OK) {
		strcpy(ui->app_notice, remove ? L_("已移出快捷方式，可从版本历史恢复。") : L_("快捷方式位置已保存，可从版本历史恢复。"));
		puts(remove ? "Canvas shortcut removed." : "Canvas shortcut moved.");
	} else if (result == CANVAS_STALE) {
		strcpy(ui->app_notice, L_("画布已有其他改动，请在更新后的画布上重试。"));
		puts("Canvas shortcut revision changed.");
	} else {
		strcpy(ui->app_notice, L_("无法保存快捷方式改动。"));
	}
}

enum desktop_pointer canvas_ui_pointer(struct canvas_ui *ui, int x, int y, int pressed)
{
	if ((ui->drag_visible && !ui->drag_valid) ||
	    (ui->overview_drag && ui->overview_drop > ui->count))
		return DESKTOP_POINTER_BLOCKED;
	if (ui->drag_visible || ui->overview_drag)
		return DESKTOP_POINTER_GRABBING;
	if (ui->mode == CANVAS_SWITCHER &&
	    overview_window_at(ui, overview_at(ui, x, y), x, y))
		return pressed ? DESKTOP_POINTER_GRABBING : DESKTOP_POINTER_GRAB;
	if (ui->mode == CANVAS_X11) {
		size_t slot = canvas_ui_x11_hit(ui, x, y);

		if (slot < CANVAS_X11_LIMIT) {
			const struct canvas_window_box *box = &ui->x11[slot].box;
			int right = box->x + box->width + 2 * X11_BORDER;
			int bottom = box->y + x11_outer_height(ui, box->width);

			if (x >= right - X11_GRIP && y >= bottom - X11_BORDER)
				return DESKTOP_POINTER_RESIZE;
			if (y < box->y + X11_HEADER && x < right - X11_BORDER - X11_CONTROLS)
				return pressed ? DESKTOP_POINTER_GRABBING : DESKTOP_POINTER_GRAB;
		}
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = files_shown(ui);

		if (!window)
			return DESKTOP_POINTER_ARROW;
		if (window->moving ||
		    (x >= window->x && x < window->x + FILE_MINIMIZE_X &&
		     y >= window->y && y < window->y + FILE_TITLE_HEIGHT))
			return pressed ? DESKTOP_POINTER_GRABBING : DESKTOP_POINTER_GRAB;
		/* Over the search box and the name box the pointer is the I-beam. */
		if (files_ui_text_at(window->view, window->x, window->y, x, y))
			return DESKTOP_POINTER_TEXT;
	}
	return DESKTOP_POINTER_ARROW;
}

void canvas_ui_context(struct canvas_ui *ui, int x, int y)
{
	int menu = ui->dock_menu;

	ui->dock_menu = 0;
	if (uses_dock(ui->mode) && y >= canvas_ui_dock_y(ui) && y < HEIGHT) {
		int key = dock_item_at(ui, x, y);

		/* Right click on Files (or on the empty task area once unpinned) toggles its pin menu. */
		if (key == 'f' || (!key && !ui->files_pinned && !*file_window_slot(ui) &&
				   x >= DOCK_TASK_LEFT && x < DOCK_TASK_LEFT + DOCK_TASK_WIDTH)) {
			ui->dock_menu = !menu;
			ui->pin_selected = CANVAS_TILES;
			ui->app_notice[0] = 0;
			return;
		}
	}
	if (ui->mode == CANVAS_FILES) {
		/* Inside the window the right button opens the menu of the place it is
		 * over; the canvas behind the window has none. */
		struct canvas_file_window *window = files_window(ui);

		if (window)
			(void)files_after(ui, window, files_ui_context(window->view, files_host(ui, window), x, y));
		return;
	}
	if (ui->mode == CANVAS_SWITCHER) {
		size_t index = overview_at(ui, x, y);

		ui->overview_menu = 0;
		if (index && index <= ui->count) {
			ui->overview_focus = index;
			ui->overview_menu = index;
		}
		return;
	}
	ui->pin_selected = shortcut_at(ui, x, y);
	ui->app_notice[0] = 0;
}

void canvas_ui_drop(struct canvas_ui *ui, int from_x, int from_y, int x, int y)
{
	if (ui->mode == CANVAS_SWITCHER) {
		size_t source = overview_at(ui, from_x, from_y);
		size_t window = overview_window_at(ui, source, from_x, from_y);

		if (window)
			overview_move_window(ui, window, ui->list[source - 1].id, overview_at(ui, x, y));
		return;
	}
	if (ui->mode == CANVAS_X11) {
		size_t slot = canvas_ui_x11_hit(ui, from_x, from_y);

		if (slot == CANVAS_X11_LIMIT)
			return;
		struct canvas_window_box target, *box = &ui->x11[slot].box;

		if (x11_window_position(ui, box, from_x, from_y, x, y, &target)) {
			x11_focus(ui, slot);
			if (target.width != box->width)
				puts("X11 window resized.");
			else if (target.x != box->x || target.y != box->y)
				puts("X11 window moved.");
			*box = target;
		}
		return;
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = files_window(ui);
		int left, top;

		if (!window)
			return;
		if (file_window_position(window, from_x, from_y, x, y, &left, &top)) {
			window->x = left;
			window->y = top;
			puts("File manager window moved.");
		}
		files_ui_drag_clear(window->view);
		return;
	}
	if (ui->mode != CANVAS_DESKTOP)
		return;
	size_t index = shortcut_at(ui, from_x, from_y);
	int gx, gy;

	if (index >= ui->layout.count)
		return;
	if (x < GRID_LEFT || x >= GRID_LEFT + GRID_WIDTH || y < GRID_TOP || y >= GRID_TOP + GRID_STEP * CANVAS_ROWS) {
		strcpy(ui->app_notice, L_("请把快捷方式放在画布上。"));
		return;
	}
	shortcut_destination(ui, index, x - from_x, y - from_y, &gx, &gy);
	edit_shortcut(ui, index, 0, gx, gy);
}

enum canvas_control canvas_ui_key(struct canvas_ui *ui, unsigned char key)
{
	if (ui->dock_menu) {
		ui->dock_menu = 0;
		if (key == 27)
			return CANVAS_STAY;
	}
	if (ui->mode == CANVAS_APPS) {
		if (key == 23 && ui->x11_clock)
			return request_x11(ui, NULL);
		return app_input(ui, key);
	}
	if (ui->mode == CANVAS_X11) {
		if (key == 27)
			return CANVAS_CLOSE_X11;
		if (key == 6)
			canvas_ui_x11_toggle(ui);
		else if (key == 'd')
			canvas_ui_switcher(ui);
		else if (key == 'm')
			open_apps(ui);
		else if (key == 'f')
			open_files(ui);
		else if (key == 'n')
			return CANVAS_OPEN_NOTICES;
		else if (key == 's')
			return CANVAS_OPEN_SETTINGS;
		else if (key == 'e')
			ui->mode = CANVAS_MANAGE;
		else if (key == 'a') {
			canvas_ui_hide(ui);
			return CANVAS_BACK_AI;
		}
		return CANVAS_STAY;
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = files_window(ui);
		unsigned char lower = key >= 'A' && key <= 'Z' ? (unsigned char)(key + 'a' - 'A') : key;
		enum files_ui_result result;
		int picker;

		if (!window)
			return CANVAS_STAY;
		picker = window->picking;
		/* The window has the key first: a text box, a menu or a dialog on
		 * show takes every key as it was typed. */
		result = files_ui_key(window->view, files_host(ui, window),
				      window->view->focus == FILES_FOCUS_NAME || window->view->focus == FILES_FOCUS_SEARCH ?
				      key : lower);
		(void)files_after(ui, window, result);
		if (result != FILES_UI_IGNORED)
			return CANVAS_STAY;
		if (picker && !ui->picker)
			return CANVAS_STAY;
		if (key == 27) {
			files_dismiss(ui, picker ? ui->picker : window);
			return CANVAS_STAY;
		}
		if (key == 'n')
			return CANVAS_OPEN_NOTICES;
		if (key == 's')
			return CANVAS_OPEN_SETTINGS;
		if (key == 'f')
			return CANVAS_STAY;
		if ((key == '-' && !picker) || key == 'a' || key == 'd' || key == 'q' || key == 'm' || key == 'e') {
			/* The canvas keeps its own letters: the window stays open on it. */
			ui->mode = CANVAS_DESKTOP;
			clear_app_icons(ui);
			if (key == '-') {
				window->minimized = 1;
				puts("File manager minimized.");
				return CANVAS_STAY;
			}
		} else {
			return CANVAS_STAY;
		}
	}
	if (ui->mode == CANVAS_RENAME) {
		rename_input(ui, key);
		return CANVAS_STAY;
	}
	if (key >= 'A' && key <= 'Z')
		key = (unsigned char)(key + 'a' - 'A');
	if (ui->mode == CANVAS_TIMER_PANEL) {
		timer_input(ui, key);
		return CANVAS_STAY;
	}
	if (ui->mode == CANVAS_FILES)
		return CANVAS_STAY;
	if (key == 'q')
		return CANVAS_EXIT;
	if (key == 27 && ui->mode == CANVAS_SWITCHER) {
		if (ui->overview_menu || ui->overview_move) {
			ui->overview_menu = ui->overview_move = 0;
			return CANVAS_STAY;
		}
		ui->mode = ui->overview_back;
		ui->result = CANVAS_OK;
		puts("Desktop switcher closed.");
		return CANVAS_STAY;
	}
	if (key == 'a' || (key == 27 && ui->mode == CANVAS_DRAFT_TARGET)) {
		canvas_ui_hide(ui);
		return CANVAS_BACK_AI;
	}
	if (ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_MANAGE) {
		if (key == 'n')
			return CANVAS_OPEN_NOTICES;
		if (key == 's')
			return CANVAS_OPEN_SETTINGS;
		if (key == 'z')
			return CANVAS_OPEN_STATUS;
	}
	if (ui->mode == CANVAS_MANAGE) {
		ui->mode = CANVAS_DESKTOP;
		if (key == 27 || key == 'e')
			return CANVAS_STAY;
	}
	if (key == 'd') {
		canvas_ui_switcher(ui);
		return CANVAS_STAY;
	}
	size_t pick = key >= '1' && key <= '6' ? (size_t)(key - '1') : ui->selected;
	int activate = key == '\n' || key == '\r' || (key >= '1' && key <= '6');

	switch (ui->mode) {
	case CANVAS_DRAFT_REVIEW:
		if (key >= '1' && key <= '5' && !ui->show_base && ui->result != CANVAS_STALE &&
		    ui->review == CANVAS_REVIEW_AI && ui->draft_kind == CANVAS_DRAFT_CHANGE &&
		    (ui->change.sections & (1u << (key - '1')))) {
			if (!project_change(ui, ui->change_selected ^ (1u << (key - '1'))))
				puts("Canvas change selection updated.");
		} else if (key == 'v')
			ui->show_base = !ui->show_base;
		else if (key == 27) {
			if (ui->review == CANVAS_REVIEW_PIN) {
				ui->mode = CANVAS_APPS;
				ui->review = CANVAS_REVIEW_AI;
				ui->result = CANVAS_OK;
			} else if (ui->review == CANVAS_REVIEW_TIMER) {
				use_canvas(ui, ui->current.id, 0);
				if (ui->result == CANVAS_OK)
					open_timer_panel(ui);
			} else {
				ui->mode = CANVAS_DRAFT_TARGET;
				set_list(ui, ui->list_offset);
			}
		} else if (!ui->show_base && ui->result != CANVAS_STALE && (key == '\r' || key == '\n')) {
			apply_draft(ui);
		}
		break;
	case CANVAS_DRAFT_TARGET:
		if (key == 'r') {
			int64_t recent;

			ui->result = canvas_current(ui->store, &recent);
			if (ui->result == CANVAS_OK)
				review_draft(ui, recent);
		} else if (pick < ui->count && activate) {
			review_draft(ui, ui->list[pick].id);
		} else {
			navigation(ui, key);
		}
		break;
	case CANVAS_SWITCHER: {
		size_t focus = ui->overview_focus;

		if ((key == 'h' || key == 'l') && focus && focus <= ui->count && !ui->overview_move) {
			int64_t id = ui->list[focus - 1].id;
			int64_t offset = 0;
			enum canvas_result result = canvas_reorder(ui->store, id, key == 'h' ? -1 : 1);

			ui->overview_menu = 0;
			if (result == CANVAS_OK && canvas_position(ui->store, id, &offset) == CANVAS_OK) {
				set_list(ui, offset / CANVAS_PAGE * CANVAS_PAGE);
				ui->overview_focus = (size_t)(offset % CANVAS_PAGE) + 1;
				strcpy(ui->app_notice, L_("画布顺序已保存。"));
				puts("Canvas order saved.");
			} else {
				strcpy(ui->app_notice, result == CANVAS_MISSING ? L_("画布已在这一端。") : L_("无法保存画布顺序。"));
			}
		} else if ((key == 'c' || key == 't' || key == 'w') && focus && focus <= ui->count) {
			if (key == 'w') {
				overview_pick_window(ui, focus);
			} else if (key == 'c') {
				create(ui, ui->list[focus - 1].id, ui->list[focus - 1].revision);
			} else {
				overview_open(ui, focus);
				if (ui->result == CANVAS_OK && ui->mode != CANVAS_DESKTOP)
					ui->mode = CANVAS_DESKTOP;
				if (ui->result == CANVAS_OK)
					return canvas_ui_key(ui, 't');
			}
		} else if (key == '\t') {
			ui->overview_menu = 0;
			ui->overview_focus = (focus + 1) % (ui->count + 2);
		} else if (key == 'r' && !ui->overview_move) {
			int64_t recent;

			ui->result = canvas_current(ui->store, &recent);
			if (ui->result == CANVAS_OK)
				use_canvas(ui, recent, 0);
		} else if (key == 'n' && !ui->overview_move) {
			create(ui, 0, 0);
		} else if (activate) {
			return overview_choose(ui, key >= '1' && key <= '6' ? pick + 1 : focus);
		} else if (key == 'j' || key == 'k') {
			canvas_ui_arrow(ui, key == 'j' ? CANVAS_RIGHT : CANVAS_LEFT);
		} else {
			navigation(ui, key);
		}
		break;
	}
	case CANVAS_DESKTOP:
		if (key == 6)
			canvas_ui_x11_toggle(ui);
		else if (key == 'f')
			open_files(ui);
		else if (key == 'm')
			open_apps(ui);
		else if (key == '\t')
			select_next_pin(ui);
		else if (key == '\r' || key == '\n')
			return run_pin(ui, ui->pin_selected);
		else if (key == 'e') {
			ui->mode = CANVAS_MANAGE;
			puts("Canvas arrangement opened.");
		} else if (key == 'u')
			edit_shortcut(ui, ui->pin_selected, 1, 0, 0);
		else if (key == 'r') {
			clear_pins(ui);
			ui->app_notice[0] = 0;
		} else if (key == 'h')
			start_history(ui, 0);
		else if (key == 'l')
			preview_template(ui, CANVAS_WORK, CANVAS_APPLY);
		else if (key == 'g' || (key == 'j' && canvas_layout_has_timer(&ui->layout)))
			open_timer_panel(ui);
		else if (key == 'w') {
			ui->app_notice[0] = 0;
			ui->result = CANVAS_OK;
			ui->draft = ui->layout;
			ui->mode = CANVAS_APPEARANCE;
			puts("Canvas appearance opened.");
		} else if (key == 't') {
			ui->mode = CANVAS_RENAME;
			strcpy(ui->name, ui->current.title);
			ui->name_len = strlen(ui->name);
			ui->name_overflow = 0;
			ui->result = CANVAS_OK;
		}
		break;
	case CANVAS_APPEARANCE:
		if (key == 27)
			use_canvas(ui, ui->current.id, 0);
		else if (key >= '1' && key < '1' + CANVAS_WALLPAPERS)
			ui->draft.wallpaper = (enum canvas_wallpaper)(key - '1');
		else if (key == '4')
			ui->draft.theme = ui->draft.theme == CANVAS_LIGHT ? CANVAS_GRAPHITE : CANVAS_LIGHT;
		else if (key == '5')
			ui->draft.cursor = ui->draft.cursor == CANVAS_CURSOR_AMBER ? CANVAS_CURSOR_CLASSIC : CANVAS_CURSOR_AMBER;
		else if (key == '6')
			ui->draft.dock = (ui->draft.dock + 1) % 3;
		else if (key == '7')
			ui->draft.notice = (ui->draft.notice + 1) % 3;
		else if (key == '8')
			open_picker(ui);
		else if (key == '9')
			restore_wallpaper(ui);
		else if ((key == '\r' || key == '\n') && ui->result != CANVAS_STALE)
			apply_appearance(ui);
		break;
	case CANVAS_HISTORY:
		if (key == 27)
			use_canvas(ui, ui->current.id, 0);
		else if (key == 'f')
			preview_template(ui, CANVAS_FACTORY, CANVAS_RESET);
		else if (pick < ui->count && activate)
			preview_history(ui, ui->history[pick].number);
		else
			navigation(ui, key);
		break;
	case CANVAS_PREVIEW:
		if (key == 27) {
			if (ui->preview_back == CANVAS_HISTORY)
				start_history(ui, ui->history_offset);
			else
				use_canvas(ui, ui->current.id, 0);
		} else if (key == '\n' || key == '\r') {
			commit_preview(ui);
		} else if (ui->preview_kind == CANVAS_APPLY &&
			   key >= '1' && key < '1' + CANVAS_TEMPLATE_COUNT) {
			preview_template(ui, (size_t)(key - '1'), CANVAS_APPLY);
		} else if (key == 'n' && ui->preview_kind == CANVAS_RESTORE) {
			create(ui, ui->current.id, ui->preview_revision);
		}
		break;
	default:
		break;
	}
	return CANVAS_STAY;
}

enum canvas_control canvas_ui_click_modifiers(struct canvas_ui *ui, int x, int y, int ctrl, int shift)
{
	struct canvas_file_window *files = files_shown(ui);

	if (ui->dock_menu) {
		ui->dock_menu = 0;
		for (size_t i = ui->hit_count; i > 0; --i) {
			const struct canvas_hotspot *hit = &ui->hits[i - 1];

			if ((hit->key == DOCK_MOUSE + 2 || hit->key == DOCK_MOUSE + 3) &&
			    x >= hit->x && x < hit->x + hit->width && y >= hit->y && y < hit->y + hit->height)
				return dock_control(ui, hit->key, 1);
		}
		return CANVAS_STAY;
	}
	size_t slot = canvas_ui_x11_hit(ui, x, y);

	if (slot < CANVAS_X11_LIMIT) {
		x11_focus(ui, slot);
		const struct canvas_window_box *box = &ui->x11[slot].box;
		int right = box->x + X11_BORDER + box->width;

		if (y >= box->y + 9 && y < box->y + 55) {
			if (x >= right - 54 && x < right)
				return CANVAS_CLOSE_X11;
			if (x >= right - X11_CONTROLS && x < right - X11_CONTROLS + 52)
				canvas_ui_x11_toggle(ui);
		}
		return CANVAS_STAY;
	}
	for (size_t i = 0; i < ui->hit_count; ++i) {
		const struct canvas_hotspot *hit = &ui->hits[ui->mode == CANVAS_SWITCHER ? ui->hit_count - 1 - i : i];

		if (x >= hit->x && x < hit->x + hit->width && y >= hit->y && y < hit->y + hit->height) {
			if (hit->key >= DOCK_MOUSE)
				return dock_control(ui, hit->key, 0);
			if (uses_dock(ui->mode) && (hit->key == 'z' || hit->key == DOCK_SOUND))
				return CANVAS_OPEN_STATUS;
			if ((ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_X11 || ui->mode == CANVAS_FILES) &&
			    hit->key >= X11_DOCK_MOUSE && hit->key < X11_DOCK_MOUSE + CANVAS_X11_LIMIT) {
				size_t dock = (size_t)(hit->key - X11_DOCK_MOUSE);

				if (x11_on_canvas(ui, &ui->x11[dock]))
					x11_restore(ui, dock);
				return CANVAS_STAY;
			}
			/* The two buttons of the title bar are the canvas's own: they act
			 * as the Esc and the - keys, so a name box or a dialog on show
			 * ends first. Below the bar the window finds the place of the
			 * click itself. */
			if (files && (hit->key == 27 || hit->key == '-'))
				return canvas_ui_key(ui, (unsigned char)hit->key);
			if (ui->mode == CANVAS_APPS && hit->key >= APP_MOUSE) {
				if (hit->key >= APP_PIN_MOUSE)
					begin_pin(ui, (size_t)(hit->key - APP_PIN_MOUSE));
				else
					return run_app(ui, (size_t)(hit->key - APP_MOUSE));
				return CANVAS_STAY;
			}
			if (ui->mode == CANVAS_SWITCHER && hit->key >= OVERVIEW_PICK) {
				if (ui->overview_menu) {
					ui->overview_menu = 0;
					return CANVAS_STAY;
				}
				return overview_choose(ui, (size_t)(hit->key - OVERVIEW_PICK));
			}
			if (ui->mode == CANVAS_DESKTOP && hit->key >= CANVAS_PIN_MOUSE)
				return run_pin(ui, (size_t)(hit->key - CANVAS_PIN_MOUSE));
			if (hit->key == 'i' && uses_dock(ui->mode))
				return CANVAS_TOGGLE_IME;
			return canvas_ui_key(ui, (unsigned char)hit->key);
		}
	}
	if (files) {
		/* Below its title bar the Files window is one surface without hit
		 * targets of the canvas: it looks the place up itself. */
		(void)files_after(ui, files, files_ui_click(files->view, files_host(ui, files), x, y, ctrl, shift));
	}
	return CANVAS_STAY;
}

enum canvas_control canvas_ui_click(struct canvas_ui *ui, int x, int y)
{
	return canvas_ui_click_modifiers(ui, x, y, 0, 0);
}

int canvas_ui_sequence(struct canvas_ui *ui, const unsigned char *seq, size_t len)
{
	struct canvas_file_window *window = files_window(ui);

	/* Only the Files window knows escape sequences today; the others are left
	 * to the shell. */
	if (!window || !len)
		return 0;
	return files_ui_sequence(window->view, files_host(ui, window), seq, len) != FILES_UI_IGNORED;
}

int canvas_ui_focus_field(struct canvas_ui *ui, struct canvas_text_field *field)
{
	struct canvas_file_window *window = files_shown(ui);

	if (!window)
		return 0;
	return files_ui_focus_field(window->view, window->x, window->y, field);
}

int canvas_ui_files_bounds(struct canvas_ui *ui, int *x, int *y, int *width, int *height)
{
	struct canvas_file_window *window = files_shown(ui);

	if (!window || window->minimized)
		return 0;
	*x = window->x;
	*y = window->y;
	*width = FILE_WINDOW_WIDTH;
	*height = FILE_WINDOW_HEIGHT;
	return 1;
}

void canvas_ui_text_changed(void *context, int overflow)
{
	struct canvas_ui *ui = context;
	struct canvas_file_window *window = files_shown(ui);
	struct files_ui *view;

	/* The box knows its text; what the input method left is shown as it is. */
	(void)overflow;
	if (!window)
		return;
	view = window->view;
	/* A word the input method puts into the search box filters the listing
	 * as the typed keys do. */
	if (view->focus == FILES_FOCUS_SEARCH && file_browser_set_search(&view->browser, view->search) != 0)
		files_ui_engine_error(view, L_("搜索失败"), NULL);
	files_ui_settle(view);
}

void canvas_ui_set_preedit(struct canvas_ui *ui, const char *text)
{
	ui->preedit = text;
}
