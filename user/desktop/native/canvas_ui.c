/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "canvas_ui.h"
#include "file_browser.h"
#include "x11_wire.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
	WIDTH = DESKTOP_WIDTH, HEIGHT = DESKTOP_HEIGHT, APP_MOUSE = 256, APP_PIN_MOUSE = APP_MOUSE + APP_PAGE, CANVAS_PIN_MOUSE = 320, DESKTOP_COPY_MOUSE = 400, FILE_PATH_MOUSE = 512, APPS_COLUMNS = 4,
	THUMB_WIDTH = 320, THUMB_HEIGHT = 192,
	FILE_WINDOW_WIDTH = 1100, FILE_WINDOW_HEIGHT = 714, FILE_TITLE_HEIGHT = 54,
	FILE_MINIMIZE_X = 825,
	X11_LEFT = 382, X11_TOP = 174, X11_BORDER = 18, X11_HEADER = 64,
	X11_CONTROLS = 116, X11_GRIP = 26, X11_DOCK_MOUSE = 640,
	X11_MIN_WIDTH = 384, X11_MAX_WIDTH = 1024, X11_BOTTOM = 774,
	GRID_LEFT = 54, GRID_TOP = 170, GRID_WIDTH = 1332, GRID_STEP = 58,
	NIGHT = 0x253138, DARK = 0x20292e, PANEL = 0xf6f7f2, INK = 0x24352f,
	WHITE = 0xf2f4ef, SUBTLE = 0xc7d6d2, FOCUS = 0xdcebe6, MUTE = 0x485c54,
	WARN = 0xf4d2a7, DOCK = 0x34454a,
};

struct canvas_file_window {
	struct canvas_file_window *next;
	struct file_browser browser;
	int64_t canvas_id;
	enum canvas_mode back;
	int x, y, moving, drag_x, drag_y;
};

static struct canvas_file_window **file_window_slot(struct canvas_ui *ui)
{
	struct canvas_file_window **slot = &ui->file_windows;

	while (*slot && (*slot)->canvas_id != ui->current.id)
		slot = &(*slot)->next;
	return slot;
}

static void close_file_window(struct canvas_file_window **slot)
{
	struct canvas_file_window *window = *slot;

	*slot = window->next;
	file_browser_close(&window->browser);
	free(window);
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
	return window->item.id[0] ? window->item.name : "时钟";
}

static void desktop_dock(struct canvas_ui *ui, struct surface *s)
{
	panel(s, 532, 784, 376, 70, 15, DARK);
	panel(s, 544, 794, 173, 50, 8, FOCUS);
	for (int row = 0; row < 2; ++row)
		for (int column = 0; column < 2; ++column)
			panel(s, 563 + column * 13, 807 + row * 13, 9, 9, 2, INK);
	writing(s, 603, 808, 107, 18, 1, INK, "应用");
	hot(ui, 544, 794, 173, 50, 'm');
	panel(s, 727, 794, 169, 50, 8, DOCK);
	folder_icon(s, 740, 801, 35);
	writing(s, 786, 808, 105, 18, 1, WHITE, "文件");
	if (*file_window_slot(ui))
		panel(s, 794, 836, 37, 3, 1, FOCUS);
	hot(ui, 727, 794, 169, 50, 'f');
	if (ui->mode != CANVAS_DESKTOP && ui->mode != CANVAS_X11)
		return;
	int count = 0;

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i)
		count += x11_on_canvas(ui, &ui->x11[i]);
	if (!count)
		return;
	int step = count <= 2 ? 208 : 124;
	int left = 915;

	panel(s, left - 8, 784, count * step + 10, 70, 15, DARK);
	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i) {
		const struct canvas_x11_window *window = &ui->x11[i];

		if (!x11_on_canvas(ui, window))
			continue;
		int focused = ui->mode == CANVAS_X11 && i == ui->x11_active;

		panel(s, left, 794, step - 8, 50, 8, focused ? FOCUS : DOCK);
		writing(s, left + 12, 808, step - 32, 18, 1, focused ? INK : WHITE, x11_title(window));
		if (!window->minimized)
			panel(s, left + 14, 836, 33, 3, 1, focused ? INK : FOCUS);
		hot(ui, left, 794, step - 8, 50, X11_DOCK_MOUSE + (int)i);
		left += step;
	}
}

static void draw_manage(struct canvas_ui *ui, struct surface *s)
{
	panel(s, 782, 60, 265, 334, 12, DARK);
	writing(s, 800, 75, 229, 17, 1, SUBTLE, ui->current.title);
	button(ui, s, 798, 111, 233, "外观  W", 'w', 0);
	button(ui, s, 798, 166, 233, "组件  G", 'g', 0);
	button(ui, s, 798, 221, 233, "版本历史  H", 'h', 0);
	button(ui, s, 798, 276, 233, "更换布局  L", 'l', 0);
	button(ui, s, 798, 331, 233, "画布改名  T", 't', 0);
}

static const char *error_text(enum canvas_result result)
{
	switch (result) {
	case CANVAS_OK: return "";
	case CANVAS_STALE: return "此画布有更新。先回桌面列表重开，再预览。";
	case CANVAS_MISSING: return "未找到这张画布或所选版本。";
	case CANVAS_INVALID: return "名称、布局或版本超出支持范围。";
	case CANVAS_UNCHANGED: return "当前布局已与此版本一致。";
	default: return "无法读取或提交画布。已保存的版本保留。";
	}
}

static const char *origin_text(enum canvas_origin origin)
{
	switch (origin) {
	case CANVAS_TEMPLATE: return "从出厂模板新建";
	case CANVAS_COPY: return "从另一画布新建";
	case CANVAS_APPLY: return "应用布局";
	case CANVAS_RESTORE: return "恢复旧版本";
	case CANVAS_RESET: return "恢复出厂布局";
	}
	return "未知来源";
}

static void format_time(char *out, size_t capacity, time_t seconds, const char *format)
{
	struct tm local;

	if (!localtime_r(&seconds, &local) || !strftime(out, capacity, format, &local))
		snprintf(out, capacity, "%s", "时间不可用");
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
	if (ui->mode == CANVAS_SWITCHER)
		for (size_t i = 0; i < ui->count; ++i)
			ui->overview_loaded[i] = canvas_load(ui->store, ui->list[i].id, ui->list[i].revision,
							     &ui->overview_layout[i]) == CANVAS_OK;
}

int canvas_ui_open(struct canvas_ui *ui, const char *directory)
{
	ui->x11_active = CANVAS_X11_LIMIT;
	ui->store = canvas_open(directory);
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
	clear_app_icons(ui);
	clear_pins(ui);
	wallpaper_clear(&ui->wallpaper);
	for (size_t i = 0; i < CANVAS_WALLPAPERS; ++i) {
		free(ui->overview_art[i]);
		ui->overview_art[i] = NULL;
	}
	app_catalog_close(&ui->apps);
	canvas_close(ui->store);
	ui->store = NULL;
}

void canvas_ui_switcher(struct canvas_ui *ui)
{
	if (ui->mode == CANVAS_SWITCHER) {
		ui->mode = ui->overview_back;
		return;
	}
	ui->overview_back = ui->mode == CANVAS_HIDDEN || ui->mode == CANVAS_X11 ?
		ui->mode : CANVAS_DESKTOP;
	ui->overview_active = ui->overview_back == CANVAS_HIDDEN ? 0 : ui->current.id;
	ui->app_notice[0] = 0;
	ui->mode = CANVAS_SWITCHER;
	int64_t recent = ui->overview_active, offset = 0;

	if (!recent)
		canvas_current(ui->store, &recent);
	if (recent > 0)
		canvas_position(ui->store, recent, &offset);
	set_list(ui, offset / CANVAS_PAGE * CANVAS_PAGE);
	for (size_t i = 0; i < ui->count; ++i)
		if (ui->list[i].id == recent)
			ui->selected = i;
	puts("Desktop switcher opened.");
}

int canvas_ui_offer(struct canvas_ui *ui, const char *reply)
{
	ui->draft_kind = canvas_draft_read(reply, ui->draft_body, &ui->draft);
	if (ui->draft_kind == CANVAS_DRAFT_INVALID)
		return -1;
	ui->review = CANVAS_REVIEW_AI;
	ui->app_notice[0] = 0;
	ui->mode = CANVAS_DRAFT_TARGET;
	set_list(ui, 0);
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
	ui->mode = CANVAS_HIDDEN;
	wallpaper_clear(&ui->wallpaper);
}

static void adopt_canvas(struct canvas_ui *ui, const struct canvas_summary *row, const struct canvas_layout *layout)
{
	if (ui->mode == CANVAS_FILES)
		clear_app_icons(ui);
	ui->current = *row;
	ui->layout = *layout;
	ui->app_notice[0] = 0;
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

static void review_draft(struct canvas_ui *ui, int64_t id)
{
	use_canvas(ui, id, 0);
	if (ui->result != CANVAS_OK)
		return;
	if (ui->draft_kind == CANVAS_DRAFT_TIMER_ADD) {
		char body[CANVAS_LAYOUT_BYTES + 1];

		ui->result = canvas_copy_body(ui->store, id, ui->current.revision, body, sizeof(body));
		if (ui->result != CANVAS_OK) {
			ui->mode = CANVAS_DRAFT_TARGET;
			return;
		}
		enum canvas_pin_result added = canvas_layout_add_timer(body, ui->draft_body, &ui->draft);

		if (added != CANVAS_PIN_OK) {
			ui->mode = CANVAS_DRAFT_TARGET;
			strcpy(ui->app_notice, added == CANVAS_PIN_EXISTS ? "这张画布已有提醒卡片。" :
			       added == CANVAS_PIN_FULL ? "这张画布放不下提醒卡片。" : "无法预览提醒卡片。");
			puts("Canvas draft timer unavailable.");
			return;
		}
	} else if (canvas_layout_read(ui->draft_body, strlen(ui->draft_body), &ui->draft)) {
		ui->mode = CANVAS_DRAFT_TARGET;
		ui->result = CANVAS_INVALID;
		return;
	}
	if (!canvas_draft_keeps_registered_apps(&ui->layout, &ui->draft)) {
		ui->mode = CANVAS_DRAFT_TARGET;
		strcpy(ui->app_notice, "草稿包含新的应用快捷方式。请先在应用列表固定。");
		puts("Canvas draft contains an unpinned app.");
		return;
	}
	if (!ui->draft.wallpaper_set)
		ui->draft.wallpaper = ui->layout.wallpaper;
	ui->diff = canvas_layout_diff(&ui->layout, &ui->draft);
	ui->show_base = 0;
	ui->mode = CANVAS_DRAFT_REVIEW;
	puts("Canvas draft review opened.");
}

static int draft_changed(const struct canvas_ui *ui)
{
	return ui->diff.added || ui->diff.removed || ui->diff.changed || ui->diff.grid || ui->diff.wallpaper;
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
			strcpy(ui->app_notice, "应用登记已变化。返回应用列表刷新后再固定。");
			puts("Canvas pin registration changed.");
			return;
		}
	}
	const char *body = ui->draft_body;
	char inherited[CANVAS_LAYOUT_BYTES + 1];

	if (!ui->draft.wallpaper_set && ui->draft.wallpaper != CANVAS_FJORD) {
		if (canvas_layout_set_wallpaper(body, ui->draft.wallpaper, inherited)) {
			ui->result = CANVAS_INVALID;
			return;
		}
		body = inherited;
	}
	ui->result = canvas_apply(ui->store, ui->current.id, ui->current.revision, body);
	if (ui->result == CANVAS_OK) {
		puts(ui->review == CANVAS_REVIEW_PIN ? "Canvas app pinned." :
		     ui->review == CANVAS_REVIEW_TIMER ? "Canvas timer layout applied." : "Canvas draft applied.");
		if (ui->review == CANVAS_REVIEW_PIN)
			clear_app_icons(ui);
		ui->review = CANVAS_REVIEW_AI;
		use_canvas(ui, ui->current.id, 0);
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
	enum canvas_wallpaper wallpaper = ui->layout.wallpaper;

	if (!body || canvas_layout_read(body, strlen(body), &ui->layout)) {
		ui->result = CANVAS_INVALID;
		return;
	}
	if (origin == CANVAS_APPLY)
		ui->layout.wallpaper = wallpaper;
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
	default: {
		const char *body = canvas_template_body(ui->preview_template);
		char styled[CANVAS_LAYOUT_BYTES + 1];

		if (ui->layout.wallpaper != CANVAS_FJORD) {
			if (canvas_layout_set_wallpaper(body, ui->layout.wallpaper, styled)) {
				ui->result = CANVAS_INVALID;
				return;
			}
			body = styled;
		}
		ui->result = canvas_apply(ui->store, current->id, current->revision, body);
		break;
	}
	}
	if (ui->result == CANVAS_OK) {
		puts("Canvas version committed.");
		use_canvas(ui, current->id, 0);
	}
}

static void apply_wallpaper(struct canvas_ui *ui)
{
	char current[CANVAS_LAYOUT_BYTES + 1], styled[CANVAS_LAYOUT_BYTES + 1];

	if (ui->wallpaper_choice == ui->layout.wallpaper)
		return;
	ui->result = canvas_copy_body(ui->store, ui->current.id, ui->current.revision, current, sizeof(current));
	if (ui->result != CANVAS_OK)
		return;
	if (canvas_layout_set_wallpaper(current, ui->wallpaper_choice, styled)) {
		ui->result = CANVAS_INVALID;
		return;
	}
	ui->result = canvas_apply(ui->store, ui->current.id, ui->current.revision, styled);
	if (ui->result == CANVAS_OK) {
		use_canvas(ui, ui->current.id, 0);
		strcpy(ui->app_notice, "壁纸已保存，可从版本历史恢复。");
		puts("Canvas wallpaper applied.");
	}
}

static void thumbnail_art(struct canvas_ui *ui, struct surface *s, enum canvas_wallpaper choice,
			  int x, int y, int width, int height)
{
	if (choice == CANVAS_PLAIN)
		return;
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
	const unsigned char *pixels = ui->overview_art[choice];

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

static void thumbnail_layout(struct canvas_ui *ui, struct surface *s, size_t index,
			      int x, int y, int width, int height)
{
	panel(s, x, y, width, height, 0, 0x294249);
	if (!ui->overview_loaded[index]) {
		writing(s, x + 12, y + 14, width - 24, 16, 1, WHITE, "预览暂不可用");
		return;
	}
	const struct canvas_layout *layout = &ui->overview_layout[index];

	thumbnail_art(ui, s, layout->wallpaper, x, y, width, height);
	panel(s, x, y, width, 9, 0, DARK);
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
	panel(s, x + width / 3, y + height - 20, width / 3, 11, 3, DARK);
}

static void draw_overview(struct canvas_ui *ui, struct surface *s)
{
	size_t total = ui->count + 1;
	int columns = total < 4 ? (int)total : 4;
	int width = columns < 3 ? 455 : columns == 3 ? 410 : 318;
	int image_height = columns < 3 ? 248 : columns == 3 ? 202 : 163;
	int left = (WIDTH - columns * width - (columns - 1) * 18) / 2;
	int row_height = image_height + 65;

	writing(s, 54, 72, 970, 28, 1, WHITE, "桌面总览");
	button(ui, s, 1068, 68, 147, "新建桌面  N", 'n', 1);
	button(ui, s, 1231, 68, 155, "返回  Esc", 27, 0);
	for (size_t i = 0; i < total; ++i) {
		int x = left + (int)(i % columns) * (width + 18);
		int y = 149 + (int)(i / columns) * (row_height + 23);
		const struct canvas_summary *row = i ? &ui->list[i - 1] : NULL;
		int active = ui->overview_active == (row ? row->id : 0);
		int selected = row && i - 1 == ui->selected;
		char note[70];

		panel(s, x, y, width, row_height, 10, active ? 0x74bba5 : selected ? 0xa3b9b2 : 0x425259);
		panel(s, x + 3, y + 3, width - 6, row_height - 6, 8, active ? FOCUS : PANEL);
		if (row) {
			thumbnail_layout(ui, s, i - 1, x + 7, y + 7, width - 14, image_height - 4);
			snprintf(note, sizeof(note), "%s版本 %" PRId64, active ? "当前  ·  " : "", row->revision);
			writing(s, x + 13, y + image_height + 8, width - 103, 19, 1, INK, row->title);
			writing(s, x + 13, y + image_height + 36, width - 100, 16, 1, MUTE, note);
			button(ui, s, x + width - 85, y + image_height + 10, 72, "复制", DESKTOP_COPY_MOUSE + (int)i - 1, 0);
			hot(ui, x, y, width, row_height, '1' + (int)i - 1);
		} else {
			panel(s, x + 7, y + 7, width - 14, image_height - 4, 0, 0xe9ede9);
			panel(s, x + 7, y + 7, width - 14, 12, 0, DARK);
			panel(s, x + 22, y + 34, width * 5 / 9, 11, 3, 0x526762);
			panel(s, x + 22, y + 59, width - 44, image_height - 74, 6, PANEL);
			for (int j = 0; j < 3; ++j)
				panel(s, x + 37, y + 72 + j * 19, width * (j + 3) / 8, 6, 2, 0xc2d5ce);
			writing(s, x + 13, y + image_height + 8, width - 26, 19, 1, INK, "AI 操作台");
			writing(s, x + 13, y + image_height + 36, width - 26, 16, 1, MUTE,
				active ? "当前  ·  固定桌面" : "固定桌面");
			hot(ui, x, y, width, row_height, 'a');
		}
	}
	if (ui->list_offset)
		button(ui, s, 54, 756, 153, "上一页  P", 'p', 0);
	if (ui->more)
		button(ui, s, 226, 756, 155, "下一页  ]", ']', 0);
	button(ui, s, 401, 756, 178, "最近画布  R", 'r', 0);
	writing(s, 940, 770, 433, 18, 1, SUBTLE, "F7 上一桌面  ·  F8 下一桌面");
}

static void draw_switcher(struct canvas_ui *ui, struct surface *s)
{
	char line[150];

	writing(s, 54, 119, 980, 35, 1, WHITE, "选择画布以预览 AI 草稿");
	panel(s, 54, 187, 1332, 64, 10, FOCUS);
	writing(s, 78, 208, 1014, 24, 1, INK, "桌面 1   AI 操作台");
	writing(s, 1110, 211, 230, 17, 1, INK, "固定入口   A");
	hot(ui, 54, 187, 1332, 64, 'a');
	for (size_t i = 0; i < ui->count; ++i) {
		const struct canvas_summary *row = &ui->list[i];
		int y = 266 + (int)i * 68;

		snprintf(line, sizeof(line), "桌面 %" PRId64 "   %s", ui->list_offset + (int64_t)i + 2, row->title);
		panel(s, 54, y, 1332, 58, 8, i == ui->selected ? FOCUS : PANEL);
		writing(s, 78, y + 17, 1012, 22, 1, INK, line);
		snprintf(line, sizeof(line), "版本 %" PRId64, row->revision);
		writing(s, 1144, y + 19, 214, 17, 1, MUTE, line);
		hot(ui, 54, y, 1332, 58, '0' + (int)i + 1);
	}
	button(ui, s, 54, 756, 269, "预览所选  Enter", ui->count ? '\r' : 0, 1);
	button(ui, s, 527, 756, 152, "上一页  P", ui->list_offset ? 'p' : 0, 0);
	button(ui, s, 694, 756, 152, "下一页  ]", ui->more ? ']' : 0, 0);
	button(ui, s, 861, 756, 201, "最近画布  R", 'r', 0);
}

static void draw_history(struct canvas_ui *ui, struct surface *s)
{
	char line[160], when[64];

	writing(s, 54, 121, 1030, 31, 1, WHITE, ui->current.title);
	writing(s, 54, 168, 1030, 18, 1, SUBTLE, "版本历史");
	for (size_t i = 0; i < ui->count; ++i) {
		const struct canvas_revision *row = &ui->history[i];
		int y = 216 + (int)i * 72;

		if (row->source_id)
			snprintf(line, sizeof(line), "版本 %" PRId64 "   %s  ·  源版本 %" PRId64,
				 row->number, origin_text(row->origin), row->source_revision);
		else
			snprintf(line, sizeof(line), "版本 %" PRId64 "   %s", row->number, origin_text(row->origin));
		panel(s, 54, y, 1332, 60, 8, i == ui->selected ? FOCUS : PANEL);
		writing(s, 76, y + 17, 930, 22, 1, INK, line);
		time_text(when, sizeof(when), row->when_ms, "%m-%d %H:%M");
		writing(s, 1030, y + 19, 320, 17, 1, MUTE, when);
		hot(ui, 54, y, 1332, 60, '0' + (int)i + 1);
	}
	button(ui, s, 54, 756, 212, "预览所选版本  Enter", ui->count ? '\r' : 0, 1);
	button(ui, s, 281, 756, 216, "恢复出厂预览  F", 'f', 0);
	button(ui, s, 512, 756, 151, "上一页  P", ui->history_offset ? 'p' : 0, 0);
	button(ui, s, 678, 756, 151, "下一页  ]", ui->more ? ']' : 0, 0);
	button(ui, s, 844, 756, 172, "回到画布  Esc", 27, 0);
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
		centered_caption(s, left, y + 79, caption_width, 14, 1, WARN, DARK, "暂不可用");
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
	shortcut_caption(s, x, y, width, pin->available ? pin->item.name : tile->title, pin->available);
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
	writing(s, x + 15, y + 9, width - 30, 19, 1, MUTE, tile->title);
	if (!live)
		snprintf(value, sizeof(value), "%s", "一次性提醒");
	else if (timer.deadline)
		format_time(value, sizeof(value), (time_t)timer.deadline, "%m-%d %H:%M");
	else
		snprintf(value, sizeof(value), "%s", result == CANVAS_OK ? "尚未设置" : "读取失败");
	writing(s, x + 15, y + 51, width - 30, 29, 1, INK, value);
	if (!live)
		writing(s, x + 15, y + 112, width - 30, 17, 1, MUTE, "定时提醒组件预览");
	else if (ui->mode == CANVAS_DESKTOP) {
		button(ui, s, x + 15, y + 101, width - 30,
		       due ? "提醒已到  ·  打开 J" : "打开提醒设置  J", 'j', due);
		hot(ui, x, y, width, height, 'j');
	}
}

static void draw_cards(struct canvas_ui *ui, struct surface *s, const char *ram, const char *disk)
{
	char clock[64], heading[165], review_line[190];
	const struct canvas_layout *layout = &ui->layout;
	const char *subtitle = NULL;

	if (ui->mode == CANVAS_DRAFT_REVIEW) {
		if (!ui->show_base)
			layout = &ui->draft;
		snprintf(heading, sizeof(heading), "%s   ·   %s",
			 ui->show_base ? "当前布局" : ui->review == CANVAS_REVIEW_PIN ? "固定到画布" :
			 ui->review == CANVAS_REVIEW_TIMER ? (ui->diff.added ? "添加提醒组件" : "移出提醒组件") : "AI 草稿",
			 ui->current.title);
		snprintf(review_line, sizeof(review_line),
			 "基础版本 %" PRId64 "   ·   新增 %zu   移除 %zu   修改 %zu%s%s",
			 ui->current.revision, ui->diff.added, ui->diff.removed, ui->diff.changed,
			 ui->diff.grid ? "   ·   网格变化" : "", ui->diff.wallpaper ? "   ·   壁纸变化" : "");
		subtitle = review_line;
	} else if (ui->mode == CANVAS_PREVIEW) {
		if (ui->preview_kind == CANVAS_RESTORE)
			snprintf(heading, sizeof(heading), "预览旧版本 %" PRId64 "   %s", ui->preview_revision, ui->current.title);
		else
			snprintf(heading, sizeof(heading), "预览%s   %s",
				 canvas_template_title(ui->preview_template), ui->current.title);
		snprintf(review_line, sizeof(review_line), "壁纸  %s   ·   %s", canvas_wallpaper_title(layout->wallpaper),
			 ui->preview_kind == CANVAS_RESTORE ? "恢复后会追加一条版本" : "确认后才保存");
		subtitle = review_line;
	} else if (ui->mode == CANVAS_APPEARANCE) {
		snprintf(heading, sizeof(heading), "%s   ·   外观", ui->current.title);
		snprintf(review_line, sizeof(review_line), "当前  %s   ·   预览  %s",
			 canvas_wallpaper_title(layout->wallpaper), canvas_wallpaper_title(ui->wallpaper_choice));
		subtitle = review_line;
	} else {
		heading[0] = 0;
	}
	if (heading[0])
		writing(s, 54, 66, 1332, 27, 1, WHITE, heading);
	if (subtitle)
		writing(s, 54, 109, 1250, 18, 1, SUBTLE, subtitle);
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
			folder_icon(s, x + (width - 50) / 2, y + 4, 50);
			shortcut_caption(s, x, y, width, tile->title, 1);
			if (ui->mode == CANVAS_DESKTOP)
				hot(ui, x, y, width, height, 'f');
			continue;
		}
		const char *value = tile->value == CANVAS_CLOCK ? clock :
			tile->value == CANVAS_RAM ? ram : tile->value == CANVAS_DISK ? disk : tile->text;

		panel(s, x, y, width, height, 13, tile->accent ? FOCUS : PANEL);
		writing(s, x + 15, y + 9, width - 30, compact ? 13 : 19, 1, MUTE, tile->title);
		writing(s, x + 15, y + (compact ? 25 : 55), width - 30, compact ? 14 : 32, 1, INK,
			value[0] ? value : "等待本机采样");
	}
	if (ui->mode == CANVAS_DRAFT_REVIEW) {
		if (!ui->show_base && ui->result != CANVAS_STALE && draft_changed(ui))
			button(ui, s, 54, 756, 190, ui->review == CANVAS_REVIEW_PIN ? "确认固定  Enter" :
			       ui->review == CANVAS_REVIEW_TIMER ? "确认布局  Enter" : "应用草稿  Enter", '\r', 1);
		button(ui, s, 260, 756, 210, ui->show_base ? "查看草稿  V" : "对照原版  V", 'v', 0);
		button(ui, s, 486, 756, 151, "返回  Esc", 27, 0);
	} else if (ui->mode == CANVAS_PREVIEW) {
		button(ui, s, 54, 756, 155, "应用  Enter", '\r', 1);
		if (ui->preview_kind == CANVAS_RESTORE)
			button(ui, s, 224, 756, 238, "从这版新建  N", 'n', 0);
		else if (ui->preview_kind == CANVAS_APPLY) {
			for (size_t i = 0; i < CANVAS_TEMPLATE_COUNT; ++i)
				button(ui, s, 224 + (int)i * 198, 756, 185, canvas_template_title(i),
				       '1' + (int)i, ui->preview_template == i);
		}
		button(ui, s, 1020, 756, 186, "取消  Esc", 27, 0);
	} else if (ui->mode == CANVAS_APPEARANCE) {
		panel(s, 54, 743, 1332, 74, 14, DARK);
		for (int i = 0; i < CANVAS_WALLPAPERS; ++i) {
			char choice[70];

			snprintf(choice, sizeof(choice), "%s  %d", canvas_wallpaper_title((enum canvas_wallpaper)i), i + 1);
			button(ui, s, 70 + i * 216, 757, 200, choice, '1' + i, ui->wallpaper_choice == (enum canvas_wallpaper)i);
		}
		if (ui->wallpaper_choice != layout->wallpaper && ui->result != CANVAS_STALE)
			button(ui, s, 888, 757, 226, "应用壁纸  Enter", '\r', 1);
		button(ui, s, 1130, 757, 224, "返回画布  Esc", 27, 0);
	} else if (ui->mode == CANVAS_RENAME) {
		panel(s, 54, 725, 790, 77, 10, PANEL);
		writing(s, 70, 734, 754, 15, 1, MUTE, "为当前画布命名");
		writing(s, 70, 759, 754, 20, 1, INK, ui->name[0] ? ui->name : "输入名称");
		button(ui, s, 859, 756, 145, "确认  Enter", '\r', 1);
		button(ui, s, 1018, 756, 180, "取消  Esc", 27, 0);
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
		desktop_dock(ui, s);
		if (ui->pin_selected < ui->layout.count)
			button(ui, s, 1118, 825, 246, "移出快捷方式  U", 'u', 0);
	}
}

static void file_chip(struct canvas_ui *ui, struct surface *s, int x, int y, int width,
		      const char *text, int key)
{
	panel(s, x, y, width, 36, 6, key ? 0xe8eee9 : FOCUS);
	writing(s, x + 12, y + 8, width - 24, 17, 1, INK, text);
	if (key)
		hot(ui, x, y, width, 36, key);
}

static void file_path(struct canvas_ui *ui, struct surface *s, const struct file_browser *b, int left, int top)
{
	size_t first = b->depth > 4 ? b->depth - 3 : 1;
	int x = left + 222;

	file_chip(ui, s, left + 87, top + 66, 118, ui->files_root ? "工作目录" : "个人目录",
		  b->depth > 1 ? FILE_PATH_MOUSE : 0);
	if (first > 1) {
		writing(s, x, top + 74, 31, 18, 1, MUTE, "…");
		x += 34;
	}
	for (size_t level = first; level < b->depth; ++level) {
		writing(s, x - 13, top + 73, 13, 18, 1, MUTE, "›");
		file_chip(ui, s, x + 3, top + 66, 211, b->folder[level],
			  level + 1 < b->depth ? FILE_PATH_MOUSE + (int)level : 0);
		x += 228;
	}
}

static void file_size(char *out, size_t size, uintmax_t bytes)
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

static void draw_file_window(struct canvas_ui *ui, struct surface *s)
{
	const struct canvas_file_window *window = *file_window_slot(ui);
	const struct file_browser *b = &window->browser;
	int left = window->moving ? window->drag_x : window->x;
	int top = window->moving ? window->drag_y : window->y;
	char line[128];

	panel(s, left + 8, top + 8, FILE_WINDOW_WIDTH, FILE_WINDOW_HEIGHT, 15, 0x122d31);
	panel(s, left, top, FILE_WINDOW_WIDTH, FILE_WINDOW_HEIGHT, 15, PANEL);
	panel(s, left + 1, top + 1, FILE_WINDOW_WIDTH - 2, FILE_TITLE_HEIGHT, 13, DARK);
	folder_icon(s, left + 22, top + 14, 27);
	writing(s, left + 63, top + 13, 745, 24, 1, WHITE, "文件管理器");
	panel(s, left + FILE_MINIMIZE_X, top + 10, 120, 35, 6, DOCK);
	writing(s, left + FILE_MINIMIZE_X + 12, top + 17, 96, 17, 1, WHITE, "最小化  -");
	hot(ui, left + FILE_MINIMIZE_X, top + 10, 120, 35, '-');
	panel(s, left + 963, top + 10, 114, 35, 6, DOCK);
	writing(s, left + 975, top + 17, 95, 17, 1, WHITE, "关闭 Esc");
	hot(ui, left + 963, top + 10, 114, 35, 27);
	if (b->depth > 1)
		file_chip(ui, s, left + 24, top + 66, 55, "↑", 'u');
	file_path(ui, s, b, left, top);
	file_chip(ui, s, left + 971, top + 66, 106, "刷新 R", 'r');
	panel(s, left + 25, top + 114, 1050, 1, 0, FOCUS);
	if (b->count) {
		writing(s, left + 39, top + 128, 670, 16, 1, MUTE, "名称");
		writing(s, left + 774, top + 128, 135, 16, 1, MUTE, "类型");
		writing(s, left + 925, top + 128, 146, 16, 1, MUTE, "大小");
	}
	for (size_t i = 0; i < b->count; ++i) {
		const struct file_entry *row = &b->rows[i];
		int folder = S_ISDIR(row->info.st_mode);
		int y = top + 157 + (int)i * 47;

		if (i == b->selected) {
			panel(s, left + 24, y, 1053, 42, 6, FOCUS);
			panel(s, left + 26, y + 8, 3, 26, 1, 0x356b5b);
		} else {
			panel(s, left + 35, y + 42, 1032, 1, 0, 0xe5eae4);
		}
		if (folder)
			folder_icon(s, left + 40, y + 7, 27);
		else {
			panel(s, left + 46, y + 8, 16, 23, 2, 0x90aaa0);
			panel(s, left + 49, y + 15, 10, 2, 1, WHITE);
			panel(s, left + 49, y + 21, 10, 2, 1, WHITE);
		}
		writing(s, left + 85, y + 9, 650, 19, 1, INK, row->name);
		writing(s, left + 774, y + 11, 137, 17, 1, MUTE, folder ? "文件夹" : "文件");
		if (!folder) {
			file_size(line, sizeof(line), (uintmax_t)row->info.st_size);
			writing(s, left + 925, y + 11, 147, 17, 1, MUTE, line);
		}
		hot(ui, left + 24, y, 1053, 42, '1' + (int)i);
	}
	if (!b->count) {
		folder_icon(s, left + 517, top + 232, 56);
		centered_caption(s, left + 277, top + 312, 540, 24, 1, INK, PANEL,
				 b->offset ? "这一页已变化" : "这个文件夹没有可显示的项目");
		centered_caption(s, left + 249, top + 354, 596, 17, 1, MUTE, PANEL,
				 b->offset ? "可刷新目录或回上一页" : "隐藏项和符号链接已略过");
	}
	panel(s, left + 24, top + 540, 1053, 1, 0, FOCUS);
	if (b->error) {
		writing(s, left + 37, top + 562, 988, 18, 1, 0x924525, "目录或条目已变化，按 R 刷新。");
	} else if (b->details && b->selected < b->count) {
		const struct file_entry *row = &b->rows[b->selected];
		char when[48];

		writing(s, left + 37, top + 551, 1016, 18, 2, INK, row->name);
		format_time(when, sizeof(when), row->info.st_mtime, "%Y-%m-%d %H:%M");
		snprintf(line, sizeof(line), "%ju 字节   ·   修改于 %s", (uintmax_t)row->info.st_size, when);
		writing(s, left + 37, top + 609, 1016, 17, 1, MUTE, line);
	} else if (b->count) {
		writing(s, left + 37, top + 565, 1016, 17, 1, MUTE,
			"↑ ↓ 选择   Enter 进入文件夹或查看文件信息");
	}
	snprintf(line, sizeof(line), "第 %zu 页   ·   本页 %zu 项", b->offset / FILE_PAGE + 1, b->count);
	writing(s, left + 37, top + 659, 556, 17, 1, MUTE, line);
	if (b->offset)
		file_chip(ui, s, left + 789, top + 649, 132, "上一页 P", 'p');
	if (b->more)
		file_chip(ui, s, left + 936, top + 649, 141, "下一页 ]", ']');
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

	writing(s, 71, 113, 814, 28, 1, WHITE, "应用");
	button(ui, s, 1189, 108, 168, "返回 Esc", 27, 0);
	panel(s, 71, 177, 1286, 58, 9, PANEL);
	writing(s, 94, 191, 1074, 22, 1, ui->app_query[0] ? INK : MUTE,
		ui->app_query[0] ? ui->app_query : "搜索应用名称");
	if (ui->app_query[0])
		button(ui, s, 1199, 183, 145, "清空", 21, 0);
	for (size_t i = 0; i < ui->app_count; ++i) {
		const struct app_item *item = ui->app_page[i];
		int x = 71 + (int)(i % APPS_COLUMNS) * 326;
		int y = 264 + (int)(i / APPS_COLUMNS) * 192;
		int native = !strcmp(item->id, "files");
		int selected = i == ui->app_selected;
		uint32_t color = selected ? FOCUS : PANEL;
		const char *description = native ? "内置应用" : item->terminal ? "终端应用" :
			item->dbus ? "需要桌面启动服务" : ui->x11_available ? "在画布内打开" :
			ui->apps.local_display ? "本机图形应用" : "需要图形会话";

		panel(s, x, y, 308, 173, 12, color);
		if (selected)
			panel(s, x + 2, y + 26, 3, 120, 1, 0x356b5b);
		if (native)
			folder_icon(s, x + 129, y + 16, 50);
		else if (ui->app_icons[i].rgba)
			app_icon_draw(s, x + 129, y + 16, &ui->app_icons[i]);
		else
			app_icon_fallback(s, x + 130, y + 16);
		if (!native)
			button(ui, s, x + 214, y + 12, 82, "固定", APP_PIN_MOUSE + (int)i, 0);
		centered_caption(s, x + 16, y + 79, 276, 20, 2, INK, color, item->name);
		centered_caption(s, x + 16, y + 139, 276, 16, 1, MUTE, color, description);
		hot(ui, x, y, 308, 173, APP_MOUSE + (int)i);
	}
	if (!ui->app_count) {
		panel(s, 438, 305, 562, 221, 13, DARK);
		centered_caption(s, 481, 349, 476, 26, 1, WHITE, DARK, "没有匹配的应用");
		button(ui, s, 625, 416, 188, "清空搜索", 21, 1);
	}
	if (ui->app_total > APP_PAGE)
		snprintf(pages, sizeof(pages), "%zu 项   ·   %zu / %zu 页", ui->app_total,
			 ui->app_offset / APP_PAGE + 1, (ui->app_total + APP_PAGE - 1) / APP_PAGE);
	else
		snprintf(pages, sizeof(pages), "%zu 项", ui->app_total);
	writing(s, 78, 681, 450, 18, 1, SUBTLE, pages);
	if (ui->app_offset)
		button(ui, s, 71, 731, 190, "上一页 Ctrl+P", 16, 0);
	if (ui->app_offset + APP_PAGE < ui->app_total)
		button(ui, s, 279, 731, 190, "下一页 Ctrl+N", 14, 0);
	if (ui->x11_clock)
		button(ui, s, 839, 731, 284, "X11 时钟 Ctrl+W", 23, 0);
	button(ui, s, 1148, 731, 210, "刷新 Ctrl+R", 18, 0);
	if (ui->app_notice[0] || ui->app_count)
		writing(s, 75, 806, 1290, 18, 1, ui->app_notice[0] ? WARN : SUBTLE,
			ui->app_notice[0] ? ui->app_notice :
			ui->apps.gio ? "方向键选择   Enter 打开   Ctrl+G 固定" : "此席位可以打开内置应用");
}

static int x11_content_height(int width)
{
	return width * AIK_X11_HEIGHT / AIK_X11_WIDTH;
}

static int x11_outer_height(int width)
{
	return X11_HEADER + x11_content_height(width) + X11_BORDER;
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

	for (size_t i = 0; i < CANVAS_X11_LIMIT; ++i)
		count += x11_on_canvas(ui, &ui->x11[i]);
	window->owner = ui->current.id;
	window->box = (struct canvas_window_box){ X11_LEFT + count * 70, X11_TOP + count * 34, AIK_X11_WIDTH };
	x11_raise(ui, slot);
	ui->mode = CANVAS_X11;
}

void canvas_ui_x11_closed(struct canvas_ui *ui, size_t slot, const char *feedback)
{
	struct canvas_x11_window *window = &ui->x11[slot];
	int here = x11_on_canvas(ui, window);
	enum canvas_mode back = window->back;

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
		    x < box->x + box->width + 2 * X11_BORDER && y < box->y + x11_outer_height(box->width) &&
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
	int width = box->width, height = x11_content_height(width);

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
	int width = box->width, height = x11_content_height(width);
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
	int right = left + box->width, bottom = top + x11_content_height(box->width);

	int active = slot == ui->x11_active;

	panel(s, box->x, box->y, box->width + 2 * X11_BORDER, x11_outer_height(box->width), 13,
	      active ? DARK : NIGHT);
	writing(s, left, box->y + 20, box->width - X11_CONTROLS - 12, 23, 1, active ? WHITE : SUBTLE,
		x11_title(window));
	button(ui, s, right - X11_CONTROLS, box->y + 9, 52, "−", 0, 0);
	button(ui, s, right - 54, box->y + 9, 54, "×", 0, 0);
	for (int i = 0; i < 3; ++i)
		panel(s, right + 1 - i * 4, bottom + 5 + i * 3, 3, 2, 1, SUBTLE);

	if (!window->pixels) {
		panel(s, left, top, box->width, bottom - top, 0, 0x10191d);
		writing(s, left + 23, top + 22, box->width - 46, 19, 1, SUBTLE, "正在启动 X11 应用…");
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

static void draw_timer_panel(struct canvas_ui *ui, struct surface *s)
{
	char local[80], digits[12], summary[140];
	struct canvas_timer timer;
	int installed = canvas_layout_has_timer(&ui->layout);
	enum canvas_result status = canvas_timer_get(ui->store, ui->current.id, &timer);
	int due = status == CANVAS_OK && timer.deadline && timer.deadline <= (int64_t)time(NULL);

	ui->hit_count = 0;
	panel(s, 378, 141, 684, 604, 15, DARK);
	panel(s, 392, 155, 656, 576, 14, PANEL);
	writing(s, 420, 181, 410, 32, 1, INK, "定时提醒");
	button(ui, s, 835, 170, 178, ui->timer_proposed ? "继续编辑  Esc" : "返回  Esc", 27, 0);
	writing(s, 420, 229, 594, 17, 1, MUTE, ui->current.title);

	if (status != CANVAS_OK)
		snprintf(summary, sizeof(summary), "%s", "无法读取提醒");
	else if (timer.deadline) {
		format_time(local, sizeof(local), (time_t)timer.deadline, "%Y-%m-%d %H:%M %Z");
		snprintf(summary, sizeof(summary), "%s   %s", due ? "提醒已到" : "已设提醒", local);
	} else {
		snprintf(summary, sizeof(summary), "%s", "尚未设置提醒");
	}
	panel(s, 419, 273, 601, 66, 8, due ? WARN : FOCUS);
	writing(s, 436, 294, 565, 22, 1, INK, summary);

	if (ui->timer_proposed) {
		format_time(local, sizeof(local), (time_t)ui->timer_proposed, "%Y-%m-%d %H:%M %Z");
		writing(s, 420, 370, 593, 24, 1, INK, local);
		writing(s, 420, 418, 593, 17, 1, MUTE,
			ui->timer_expected.deadline ? "确认后替换这张画布的提醒。" : "确认后创建这张画布的提醒。");
		button(ui, s, 420, 526, 251, "确认提醒  Enter", '\r', 1);
	} else if (installed) {
		char slots[4] = { '_', '_', '_', '_' };

		memcpy(slots, ui->timer_digits, ui->timer_length);
		snprintf(digits, sizeof(digits), "%c%c:%c%c", slots[0], slots[1], slots[2], slots[3]);
		writing(s, 420, 369, 592, 17, 1, MUTE, "输入本地时间（四位数字，24 小时制）");
		panel(s, 420, 405, 240, 73, 8, FOCUS);
		writing(s, 440, 420, 210, 32, 1, INK, digits);
		button(ui, s, 420, 526, 207, "预览时间  Enter", ui->timer_length == 4 ? '\r' : 0, ui->timer_length == 4);
		button(ui, s, 645, 526, 182, "移出卡片  U", 'u', 0);
	} else {
		writing(s, 420, 371, 589, 19, 2, INK, "将一次性提醒卡片放到当前画布。");
		button(ui, s, 420, 526, 257, "预览添加  N", 'n', 1);
	}
	if (status == CANVAS_OK && timer.deadline && !ui->timer_proposed)
		button(ui, s, 420, 590, 251, due ? "关闭已到提醒  C" : "取消已设提醒  C", 'c', 0);
	writing(s, 420, 673, 595, 16, 1, MUTE, "当前画布打开时显示到期提示。");
}

void canvas_ui_draw(struct canvas_ui *ui, struct surface *s, const struct desktop_readings *readings,
		    int64_t notice_count, int notices_open, int settings_open)
{
	ui->hit_count = 0;
	const struct canvas_layout *layout = &ui->layout;
	int show_wallpaper = ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_FILES || ui->mode == CANVAS_X11 ||
			     ui->mode == CANVAS_DRAFT_REVIEW || ui->mode == CANVAS_PREVIEW ||
			     ui->mode == CANVAS_RENAME || ui->mode == CANVAS_APPEARANCE || ui->mode == CANVAS_TIMER_PANEL ||
			     ui->mode == CANVAS_MANAGE;

	if (ui->mode == CANVAS_DRAFT_REVIEW && !ui->show_base)
		layout = &ui->draft;
	enum canvas_wallpaper choice = ui->mode == CANVAS_APPEARANCE ? ui->wallpaper_choice : layout->wallpaper;

	if (!show_wallpaper)
		wallpaper_clear(&ui->wallpaper);
	if (!show_wallpaper || wallpaper_draw(&ui->wallpaper, choice, s))
		panel(s, 0, 0, WIDTH, HEIGHT, 0, show_wallpaper || ui->mode == CANVAS_APPS ? 0x173239 : NIGHT);
	surface_desktop_bar(s);
	surface_bar_clock(s);
	if (ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_MANAGE) {
		bar_action(ui, s, 28, 115, "桌面 D", 'd', 0);
		surface_bar_item(s, 157, 547, ui->current.title, 0);
		bar_action(ui, s, 700, 118, "AI 操作台", 'a', 0);
		char notices[50];

		surface_notice_label(notices, notice_count);
		bar_action(ui, s, 829, 113, "布置 E", 'e', ui->mode == CANVAS_MANAGE);
		bar_action(ui, s, 948, 144, notices, 'n', notices_open || notice_count > 0);
		bar_action(ui, s, DESKTOP_SETTINGS_X, DESKTOP_SETTINGS_W, "设置", 's', settings_open);
		bar_action(ui, s, 1222, 101, "退出 Q", 'q', 0);
	} else if (ui->mode != CANVAS_APPS && ui->mode != CANVAS_RENAME &&
		   ui->mode != CANVAS_TIMER_PANEL && ui->mode != CANVAS_X11) {
		bar_action(ui, s, 28, 115, "桌面 D", 'd', 0);
		bar_action(ui, s, 1100, 113, "AI 操作台", 'a', 0);
		bar_action(ui, s, 1222, 101, "退出 Q", 'q', 0);
	}
	if (ui->mode == CANVAS_APPS || ui->mode == CANVAS_X11) {
		if (ui->mode == CANVAS_APPS)
			draw_apps(ui, s);
		else {
			draw_cards(ui, s, readings->ram, readings->disk);
			bar_action(ui, s, 28, 115, "桌面 D", 'd', 0);
			surface_bar_item(s, 157, 547, ui->current.title, 0);
			bar_action(ui, s, 948, 144, "应用 F12", 'm', 0);
			bar_action(ui, s, 1100, 113, "AI 操作台", 'a', 0);
			draw_x11_stack(ui, s);
			desktop_dock(ui, s);
		}
		return;
	}
	switch (ui->mode) {
	case CANVAS_DRAFT_TARGET: draw_switcher(ui, s); break;
	case CANVAS_SWITCHER: draw_overview(ui, s); break;
	case CANVAS_HISTORY: draw_history(ui, s); break;
	case CANVAS_MANAGE:
		draw_cards(ui, s, readings->ram, readings->disk);
		desktop_dock(ui, s);
		draw_manage(ui, s);
		break;
	case CANVAS_TIMER_PANEL:
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_timer_panel(ui, s);
		break;
	case CANVAS_FILES:
		draw_cards(ui, s, readings->ram, readings->disk);
		draw_file_window(ui, s);
		break;
	default: draw_cards(ui, s, readings->ram, readings->disk); break;
	}
	writing(s, 54, 831, ui->mode == CANVAS_DESKTOP && ui->pin_selected < ui->layout.count ? 1030 : 1332,
		16, 1, WARN,
		ui->mode == CANVAS_RENAME && ui->name_overflow ? "名称超过长度限制，请删减。" :
		ui->app_notice[0] ? ui->app_notice :
		ui->mode == CANVAS_DRAFT_REVIEW && ui->result == CANVAS_STALE ?
		(ui->review == CANVAS_REVIEW_PIN ? "画布已更新。按 Esc 返回应用列表重新预览。" :
		 ui->review == CANVAS_REVIEW_TIMER ? "画布已更新。按 Esc 重开组件面板。" :
		 "目标画布已更新。按 Esc 重新选择目标并预览。") : error_text(ui->result));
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
		window = calloc(1, sizeof(*window));
		if (!window || file_browser_open(&window->browser, ui->files_root)) {
			free(window);
			ui->result = CANVAS_OK;
			strcpy(ui->app_notice, "打不开当前目录。请检查目录是否可读。");
			puts("File manager could not open the directory.");
			return;
		}
		window->canvas_id = ui->current.id;
		window->x = (WIDTH - FILE_WINDOW_WIDTH) / 2 - 5;
		window->y = 97;
		*slot = window;
	}
	window->back = ui->mode == CANVAS_APPS ? CANVAS_APPS : CANVAS_DESKTOP;
	ui->mode = CANVAS_FILES;
	ui->app_notice[0] = 0;
	ui->result = CANVAS_OK;
	puts(reopening ? "File manager restored." : "File manager opened.");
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
		notice = "文件管理器打不开当前目录。";
		break;
	case APP_EMBED_X11:
		return result;
	case APP_LAUNCHED:
		notice = "启动请求已交给当前图形会话。";
		puts("Desktop app launch dispatched.");
		break;
	case APP_NEEDS_DISPLAY:
		notice = "这个应用需要已运行的本地图形会话。";
		puts("Desktop app needs an X11 session.");
		break;
	case APP_NEEDS_TERMINAL:
		notice = "这是终端程序，请从文字终端打开。";
		puts("Desktop app needs a terminal.");
		break;
	case APP_NEEDS_BUS:
		notice = "这个应用需要桌面会话的 D-Bus 启动服务。";
		puts("Desktop app needs D-Bus activation.");
		break;
	case APP_CHANGED:
		notice = "应用登记已变化。请刷新目录后重试。";
		puts("Desktop app entry changed.");
		break;
	default:
		notice = "应用启动失败。";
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
		snprintf(ui->app_notice, sizeof(ui->app_notice), "已打开 %d 个 X11 应用。关闭一个后可继续。", CANVAS_X11_LIMIT);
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
		strcpy(ui->app_notice, "应用暂不可用。重新安装或按 R 刷新。");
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
		strcpy(ui->app_notice, rc == CANVAS_PIN_FULL ? "当前画布放不下提醒卡片。" : "无法预览这次组件改动。");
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
		strcpy(ui->app_notice, deadline ? "提醒已设置。" : "提醒已关闭。");
		puts(deadline ? "Canvas reminder armed." : "Canvas reminder cleared.");
	} else if (result == CANVAS_STALE) {
		use_canvas(ui, ui->current.id, 0);
		strcpy(ui->app_notice, "提醒或画布已有更新。请重新打开组件面板。");
	} else if (result != CANVAS_UNCHANGED) {
		ui->timer_proposed = 0;
		strcpy(ui->app_notice, "提醒未保存。请重新核对时间。");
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
				strcpy(ui->app_notice, "请输入有效的本地时间。");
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
		strcpy(ui->app_notice, "应用登记已变化。请刷新目录后重试。");
		puts("Canvas pin registration changed.");
		return;
	}
	if (canvas_find(ui->store, ui->current.id, &current) != CANVAS_OK ||
	    canvas_copy_body(ui->store, current.id, current.revision, current_body, sizeof(current_body)) != CANVAS_OK ||
	    canvas_layout_read(current_body, strlen(current_body), &ui->layout)) {
		strcpy(ui->app_notice, "当前画布不可用。请返回桌面列表重开。");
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
		strcpy(ui->app_notice, "此应用已固定在当前画布。");
		puts("Canvas app already pinned.");
		break;
	case CANVAS_PIN_FULL:
		strcpy(ui->app_notice, "当前画布没有可放置快捷方式的空位。");
		puts("Canvas pin has no space.");
		break;
	default:
		strcpy(ui->app_notice, "当前画布无法生成快捷方式预览。");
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
		if (arrow == CANVAS_UP || arrow == CANVAS_DOWN || arrow == CANVAS_LEFT)
			file_browser_key(&(*file_window_slot(ui))->browser,
					 arrow == CANVAS_UP ? 'k' : arrow == CANVAS_DOWN ? 'j' : 'u');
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

static int x11_window_position(const struct canvas_window_box *box, int from_x, int from_y,
			       int x, int y, struct canvas_window_box *target)
{
	int right = box->x + box->width + 2 * X11_BORDER;
	int bottom = box->y + x11_outer_height(box->width);
	int dx = x - from_x, dy = y - from_y;

	*target = *box;
	if (from_x >= box->x && from_x < right - X11_BORDER - X11_CONTROLS &&
	    from_y >= box->y && from_y < box->y + X11_HEADER) {
		target->x = limit_coordinate(box->x + dx, 14, WIDTH - 14 - 2 * X11_BORDER - box->width);
		target->y = limit_coordinate(box->y + dy, DESKTOP_BAR_HEIGHT + 10, X11_BOTTOM - x11_outer_height(box->width));
		return 1;
	}
	if (from_x < right - X11_GRIP || from_x >= right ||
	    from_y < bottom - X11_BORDER || from_y >= bottom)
		return 0;
	int by_height = dy * AIK_X11_WIDTH / AIK_X11_HEIGHT;
	int max_width = WIDTH - 14 - box->x - 2 * X11_BORDER;
	int max_height = (X11_BOTTOM - box->y - X11_HEADER - X11_BORDER) * AIK_X11_WIDTH / AIK_X11_HEIGHT;
	int upper = max_width < max_height ? max_width : max_height;
	int delta = abs(dx) >= abs(by_height) ? dx : by_height;

	target->width = limit_coordinate(box->width + delta, X11_MIN_WIDTH,
					 upper < X11_MAX_WIDTH ? upper : X11_MAX_WIDTH);
	return 1;
}

int canvas_ui_drag_clear(struct canvas_ui *ui)
{
	int visible = ui->drag_visible;

	ui->drag_visible = 0;
	if (ui->x11_active < CANVAS_X11_LIMIT) {
		visible |= ui->x11[ui->x11_active].dragging;
		ui->x11[ui->x11_active].dragging = 0;
	}
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window *window = *file_window_slot(ui);

		visible |= window->moving;
		window->moving = 0;
	}
	return visible;
}

int canvas_ui_drag_hint(struct canvas_ui *ui, int from_x, int from_y, int x, int y)
{
	if (ui->mode == CANVAS_X11) {
		size_t slot = canvas_ui_x11_hit(ui, from_x, from_y);
		struct canvas_window_box target;

		if (slot == CANVAS_X11_LIMIT || !x11_window_position(&ui->x11[slot].box, from_x, from_y, x, y, &target))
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
		struct canvas_file_window *window = *file_window_slot(ui);
		int left, top;

		if (!file_window_position(window, from_x, from_y, x, y, &left, &top))
			return canvas_ui_drag_clear(ui);
		if (window->moving && left == window->drag_x && top == window->drag_y)
			return 0;
		window->moving = 1;
		window->drag_x = left;
		window->drag_y = top;
		return 1;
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
		strcpy(ui->app_notice, "无法读取当前布局。");
		return;
	}
	enum canvas_edit_result candidate = canvas_layout_edit_shortcut(body, ui->layout.tiles[index].id,
						remove, x, y, ui->draft_body, &ui->draft);

	if (candidate == CANVAS_EDIT_BLOCKED) {
		strcpy(ui->app_notice, "此位置放不下快捷方式，已保留原位置。");
		puts("Canvas shortcut destination blocked.");
		return;
	}
	if (candidate != CANVAS_EDIT_OK) {
		if (candidate != CANVAS_EDIT_SAME)
			strcpy(ui->app_notice, "无法编辑选中的快捷方式。");
		return;
	}
	enum canvas_result result = canvas_apply(ui->store, ui->current.id, ui->current.revision, ui->draft_body);

	if (result == CANVAS_OK || result == CANVAS_STALE)
		use_canvas(ui, ui->current.id, 0);
	if (result == CANVAS_OK) {
		strcpy(ui->app_notice, remove ? "已移出快捷方式，可从版本历史恢复。" : "快捷方式位置已保存，可从版本历史恢复。");
		puts(remove ? "Canvas shortcut removed." : "Canvas shortcut moved.");
	} else if (result == CANVAS_STALE) {
		strcpy(ui->app_notice, "画布已有其他改动，请在更新后的画布上重试。");
		puts("Canvas shortcut revision changed.");
	} else {
		strcpy(ui->app_notice, "无法保存快捷方式改动。");
	}
}

void canvas_ui_context(struct canvas_ui *ui, int x, int y)
{
	ui->pin_selected = shortcut_at(ui, x, y);
	ui->app_notice[0] = 0;
}

void canvas_ui_drop(struct canvas_ui *ui, int from_x, int from_y, int x, int y)
{
	if (ui->mode == CANVAS_X11) {
		size_t slot = canvas_ui_x11_hit(ui, from_x, from_y);

		if (slot == CANVAS_X11_LIMIT)
			return;
		struct canvas_window_box target, *box = &ui->x11[slot].box;

		if (x11_window_position(box, from_x, from_y, x, y, &target)) {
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
		struct canvas_file_window *window = *file_window_slot(ui);
		int left, top;

		if (file_window_position(window, from_x, from_y, x, y, &left, &top)) {
			window->x = left;
			window->y = top;
			puts("File manager window moved.");
		}
		return;
	}
	if (ui->mode != CANVAS_DESKTOP)
		return;
	size_t index = shortcut_at(ui, from_x, from_y);
	int gx, gy;

	if (index >= ui->layout.count)
		return;
	if (x < GRID_LEFT || x >= GRID_LEFT + GRID_WIDTH || y < GRID_TOP || y >= GRID_TOP + GRID_STEP * CANVAS_ROWS) {
		strcpy(ui->app_notice, "请把快捷方式放在画布上。");
		return;
	}
	shortcut_destination(ui, index, x - from_x, y - from_y, &gx, &gy);
	edit_shortcut(ui, index, 0, gx, gy);
}

enum canvas_control canvas_ui_key(struct canvas_ui *ui, unsigned char key)
{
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
		else if (key == 'a') {
			canvas_ui_hide(ui);
			return CANVAS_BACK_AI;
		}
		return CANVAS_STAY;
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
	if (ui->mode == CANVAS_FILES) {
		struct canvas_file_window **slot = file_window_slot(ui);
		struct canvas_file_window *window = *slot;

		if (key == 27) {
			ui->mode = window->back;
			close_file_window(slot);
			puts("File manager closed.");
			return CANVAS_STAY;
		}
		if (key == '-' || key == 'a' || key == 'd' || key == 'q') {
			ui->mode = CANVAS_DESKTOP;
			clear_app_icons(ui);
			if (key == '-') {
				puts("File manager minimized.");
				return CANVAS_STAY;
			}
		} else {
			size_t depth = window->browser.depth;

			file_browser_key(&window->browser, key);
			if (window->browser.depth > depth)
				puts("File manager entered a folder.");
			return CANVAS_STAY;
		}
	}
	if (key == 'q')
		return CANVAS_EXIT;
	if (key == 27 && ui->mode == CANVAS_SWITCHER) {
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
		if (key == 'v')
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
	case CANVAS_SWITCHER:
		if (key == 'r') {
			int64_t recent;

			ui->result = canvas_current(ui->store, &recent);
			if (ui->result == CANVAS_OK)
				use_canvas(ui, recent, 0);
		} else if (key == 'n')
			create(ui, 0, 0);
		else if (pick < ui->count && key == 'c')
			create(ui, ui->list[pick].id, ui->list[pick].revision);
		else if (pick < ui->count && activate)
			use_canvas(ui, ui->list[pick].id, 1);
		else
			navigation(ui, key);
		break;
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
			ui->wallpaper_choice = ui->layout.wallpaper;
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
			ui->wallpaper_choice = (enum canvas_wallpaper)(key - '1');
		else if ((key == '\r' || key == '\n') && ui->result != CANVAS_STALE)
			apply_wallpaper(ui);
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

enum canvas_control canvas_ui_click(struct canvas_ui *ui, int x, int y)
{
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
		const struct canvas_hotspot *hit = &ui->hits[i];

		if (x >= hit->x && x < hit->x + hit->width && y >= hit->y && y < hit->y + hit->height) {
			if ((ui->mode == CANVAS_DESKTOP || ui->mode == CANVAS_X11) &&
			    hit->key >= X11_DOCK_MOUSE && hit->key < X11_DOCK_MOUSE + CANVAS_X11_LIMIT) {
				size_t dock = (size_t)(hit->key - X11_DOCK_MOUSE);

				if (x11_on_canvas(ui, &ui->x11[dock]))
					x11_restore(ui, dock);
				return CANVAS_STAY;
			}
			if (ui->mode == CANVAS_FILES && hit->key >= FILE_PATH_MOUSE) {
				file_browser_level(&(*file_window_slot(ui))->browser,
						   (size_t)(hit->key - FILE_PATH_MOUSE));
				return CANVAS_STAY;
			}
			if (ui->mode == CANVAS_APPS && hit->key >= APP_MOUSE) {
				if (hit->key >= APP_PIN_MOUSE)
					begin_pin(ui, (size_t)(hit->key - APP_PIN_MOUSE));
				else
					return run_app(ui, (size_t)(hit->key - APP_MOUSE));
				return CANVAS_STAY;
			}
			if (ui->mode == CANVAS_SWITCHER && hit->key >= DESKTOP_COPY_MOUSE) {
				const struct canvas_summary *row = &ui->list[hit->key - DESKTOP_COPY_MOUSE];

				create(ui, row->id, row->revision);
				return CANVAS_STAY;
			}
			if (ui->mode == CANVAS_DESKTOP && hit->key >= CANVAS_PIN_MOUSE)
				return run_pin(ui, (size_t)(hit->key - CANVAS_PIN_MOUSE));
			return canvas_ui_key(ui, (unsigned char)hit->key);
		}
	}
	return CANVAS_STAY;
}
