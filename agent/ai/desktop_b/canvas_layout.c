/* SPDX-License-Identifier: GPL-2.0 */
#include "canvas_layout.h"
#include "occ_utf8.h"
#include "store/store_json.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct {
	const char *title, *body;
} templates[CANVAS_TEMPLATE_COUNT] = {
	{ "出厂布局",
	  "{\"columns\":12,\"items\":["
	  "{\"id\":\"now\",\"type\":\"card\",\"rect\":[0,0,4,3],\"label\":\"本地时间\",\"style\":\"accent\",\"value\":{\"bind\":\"clock\"}},"
	  "{\"id\":\"ram\",\"type\":\"card\",\"rect\":[4,0,4,3],\"label\":\"系统内存\",\"value\":{\"bind\":\"ram\"}},"
	  "{\"id\":\"disk\",\"type\":\"card\",\"rect\":[8,0,4,3],\"label\":\"根分区余量\",\"value\":{\"bind\":\"disk\"}},"
	  "{\"id\":\"files\",\"type\":\"app\",\"rect\":[0,4,2,2],\"label\":\"文件管理器\",\"value\":{\"app\":\"files\"}}]}" },
	{ "工作布局",
	  "{\"columns\":12,\"items\":["
	  "{\"id\":\"ram\",\"type\":\"card\",\"rect\":[0,0,7,3],\"label\":\"系统内存\",\"style\":\"accent\",\"value\":{\"bind\":\"ram\"}},"
	  "{\"id\":\"disk\",\"type\":\"card\",\"rect\":[0,3,7,3],\"label\":\"根分区余量\",\"value\":{\"bind\":\"disk\"}},"
	  "{\"id\":\"now\",\"type\":\"card\",\"rect\":[8,0,4,3],\"label\":\"本地时间\",\"value\":{\"bind\":\"clock\"}}]}" },
	{ "专注布局",
	  "{\"columns\":12,\"items\":["
	  "{\"id\":\"now\",\"type\":\"card\",\"rect\":[0,0,5,3],\"label\":\"本地时间\",\"style\":\"accent\",\"value\":{\"bind\":\"clock\"}}]}" }
};

const char *canvas_template_title(size_t index)
{
	return index < CANVAS_TEMPLATE_COUNT ? templates[index].title : NULL;
}

const char *canvas_template_body(size_t index)
{
	return index < CANVAS_TEMPLATE_COUNT ? templates[index].body : NULL;
}

int canvas_text_valid(const char *text, size_t capacity)
{
	if (!text)
		return 0;
	size_t n = strlen(text);

	if (!n || n >= capacity || !occ_utf8_valid(text, n) || strspn(text, " ") == n)
		return 0;
	for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
		if (*p < 32 || *p == 127 || (*p == 0xc2 && p[1] >= 0x80 && p[1] <= 0x9f))
			return 0;
	return 1;
}

int canvas_external_app_id(const char *id)
{
	static const char permitted[] =
		"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-";
	size_t n = id ? strlen(id) : 0;

	return n > 8 && n < CANVAS_APP_ID_BYTES && id[0] != '.' &&
	       strspn(id, permitted) == n && !strcmp(id + n - 8, ".desktop");
}

static int overlaps(const struct canvas_tile *a, const struct canvas_tile *b)
{
	return a->x < b->x + b->width && b->x < a->x + a->width &&
	       a->y < b->y + b->height && b->y < a->y + a->height;
}

static int fields(const aik_json *object, const char *const *names, size_t count)
{
	if (aik_json_typeof(object) != AIK_JSON_OBJ)
		return 0;
	for (size_t i = 0; i < aik_json_count(object); ++i) {
		size_t k = 0;

		while (k < count && strcmp(aik_json_key_at(object, i), names[k]))
			++k;
		if (k == count)
			return 0;
	}
	return 1;
}

static int integer(const aik_json *value, int low, int high)
{
	long long n = aik_json_int(value);

	return aik_json_typeof(value) == AIK_JSON_INT && n >= low && n <= high ? (int)n : -1;
}

static int tile_read(const aik_json *object, int columns, struct canvas_tile *tile)
{
	static const char *const names[] = { "id", "type", "rect", "label", "style", "value" };
	const char *id = aik_json_str(aik_json_get(object, "id"));
	const char *title = aik_json_str(aik_json_get(object, "label"));
	const char *type = aik_json_str(aik_json_get(object, "type"));
	const aik_json *style_node = aik_json_get(object, "style");
	const char *style = aik_json_str(style_node);
	const aik_json *rect = aik_json_get(object, "rect");
	const aik_json *value = aik_json_get(object, "value");
	int x, y, width, height;

	if (!fields(object, names, sizeof(names) / sizeof(names[0])) || !id || !*id ||
	    strlen(id) >= sizeof(tile->id) || *id < 'a' || *id > 'z' ||
	    strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-") != strlen(id) ||
	    !canvas_text_valid(title, sizeof(tile->title)) ||
	    !type || (strcmp(type, "card") && strcmp(type, "text") && strcmp(type, "app") && strcmp(type, "timer")) ||
	    (style_node && (!style || (strcmp(style, "accent") && strcmp(style, "normal")))) ||
	    aik_json_typeof(rect) != AIK_JSON_ARR || aik_json_count(rect) != 4 ||
	    aik_json_typeof(value) != AIK_JSON_OBJ || aik_json_count(value) != 1)
		return 0;
	x = integer(aik_json_at(rect, 0), 0, columns - 1);
	y = integer(aik_json_at(rect, 1), 0, CANVAS_ROWS - 1);
	width = integer(aik_json_at(rect, 2), 1, columns);
	height = integer(aik_json_at(rect, 3), 1, CANVAS_ROWS);
	if (x < 0 || y < 0 || width < 0 || height < 0 || x + width > columns || y + height > CANVAS_ROWS)
		return 0;
	const char *literal = aik_json_str(aik_json_get(value, "literal"));
	const char *binding = aik_json_str(aik_json_get(value, "bind"));

	if (!strcmp(type, "timer")) {
		if (width < 3 || height < 3 || !binding || strcmp(binding, "timer"))
			return 0;
		tile->value = CANVAS_TIMER;
	} else if (!strcmp(type, "app")) {
		const char *app = aik_json_str(aik_json_get(value, "app"));

		if (!app || height < 2)
			return 0;
		if (!strcmp(app, "files"))
			tile->value = CANVAS_APP_FILES;
		else if (canvas_external_app_id(app)) {
			tile->value = CANVAS_APP_EXTERNAL;
			strcpy(tile->app_id, app);
		} else {
			return 0;
		}
	} else if (canvas_text_valid(literal, sizeof(tile->text))) {
		tile->value = CANVAS_LITERAL;
		strcpy(tile->text, literal);
	} else if (binding && !strcmp(binding, "clock")) {
		tile->value = CANVAS_CLOCK;
	} else if (binding && !strcmp(binding, "ram")) {
		tile->value = CANVAS_RAM;
	} else if (binding && !strcmp(binding, "disk")) {
		tile->value = CANVAS_DISK;
	} else {
		return 0;
	}
	strcpy(tile->id, id);
	strcpy(tile->title, title);
	tile->x = x;
	tile->y = y;
	tile->width = width;
	tile->height = height;
	tile->accent = style && !strcmp(style, "accent");
	return 1;
}

static const struct {
	const char *id, *title;
} wallpapers[CANVAS_WALLPAPERS] = {
	[CANVAS_FJORD] = { "fjord", "峡湾晨光" },
	[CANVAS_BASALT] = { "basalt", "赤岩暮色" },
	[CANVAS_PLAIN] = { "plain", "素色" },
};

const char *canvas_wallpaper_title(enum canvas_wallpaper wallpaper)
{
	return wallpapers[wallpaper].title;
}

int canvas_layout_read(const char *body, size_t size, struct canvas_layout *out)
{
	static const char *const names[] = { "columns", "items", "wallpaper" };
	aik_json *root;
	int rc = -1;

	if (!body || !size || size > CANVAS_LAYOUT_BYTES)
		return -1;
	root = aik_json_parse_strict_object(body, size, NULL, 0);
	memset(out, 0, sizeof(*out));
	if (!root || !fields(root, names, sizeof(names) / sizeof(names[0])))
		goto done;
	const aik_json *wallpaper = aik_json_get(root, "wallpaper");

	if (wallpaper) {
		const char *id = aik_json_str(wallpaper);

		if (!id)
			goto done;
		while (out->wallpaper < CANVAS_WALLPAPERS && strcmp(wallpapers[out->wallpaper].id, id))
			++out->wallpaper;
		if (out->wallpaper == CANVAS_WALLPAPERS)
			goto done;
		out->wallpaper_set = 1;
	}
	out->columns = integer(aik_json_get(root, "columns"), 1, 12);
	const aik_json *items = aik_json_get(root, "items");

	if (out->columns < 1 || aik_json_typeof(items) != AIK_JSON_ARR || aik_json_count(items) > CANVAS_TILES)
		goto done;
	for (size_t i = 0; i < aik_json_count(items); ++i) {
		struct canvas_tile *tile = &out->tiles[i];

		if (!tile_read(aik_json_at(items, i), out->columns, tile))
			goto done;
		for (size_t j = 0; j < i; ++j) {
			const struct canvas_tile *previous = &out->tiles[j];

			if (!strcmp(tile->id, previous->id) || overlaps(tile, previous) ||
			    (tile->value == CANVAS_TIMER && previous->value == CANVAS_TIMER) ||
			    (tile->value == CANVAS_APP_EXTERNAL && previous->value == CANVAS_APP_EXTERNAL &&
			     !strcmp(tile->app_id, previous->app_id)))
				goto done;
		}
	}
	out->count = aik_json_count(items);
	rc = 0;
done:
	aik_json_free(root);
	return rc;
}

int canvas_layout_set_wallpaper(const char *body, enum canvas_wallpaper wallpaper,
				char out[CANVAS_LAYOUT_BYTES + 1])
{
	struct canvas_layout layout;
	size_t length = body ? strlen(body) : 0;

	if ((unsigned)wallpaper >= CANVAS_WALLPAPERS || canvas_layout_read(body, length, &layout))
		return -1;
	aik_json *root = aik_json_parse_strict_object(body, length, NULL, 0);
	char *items = NULL;
	size_t size;
	int written = -1;

	if (root && !aik_json_dump(aik_json_get(root, "items"), &items, &size)) {
		if (wallpaper == CANVAS_FJORD)
			written = snprintf(out, CANVAS_LAYOUT_BYTES + 1, "{\"columns\":%d,\"items\":%s}",
					   layout.columns, items);
		else
			written = snprintf(out, CANVAS_LAYOUT_BYTES + 1, "{\"columns\":%d,\"wallpaper\":\"%s\",\"items\":%s}",
					   layout.columns, wallpapers[wallpaper].id, items);
	}
	free(items);
	aik_json_free(root);
	return written >= 0 && written <= CANVAS_LAYOUT_BYTES ? 0 : -1;
}

enum canvas_draft_kind canvas_draft_read(const char *reply, char body[CANVAS_DRAFT_BYTES + 1], struct canvas_layout *out)
{
	static const char fence[] = CANVAS_DRAFT_FENCE;
	size_t size = strlen(reply);

	if (size > CANVAS_DRAFT_BYTES || strncmp(reply, fence, sizeof(fence) - 1))
		return CANVAS_DRAFT_INVALID;
	const char *begin = reply + sizeof(fence) - 1;
	const char *end = reply + size;

	if (*begin == '\r')
		++begin;
	if (*begin != '\n')
		return CANVAS_DRAFT_INVALID;
	++begin;
	while (end > begin && strchr(" \t\r\n", end[-1]))
		--end;
	if (end - begin < 4 || memcmp(end - 4, "\n```", 4))
		return CANVAS_DRAFT_INVALID;
	end -= 4;
	size_t length = (size_t)(end - begin);

	if (canvas_layout_read(begin, length, out)) {
		aik_json *root = aik_json_parse_strict_object(begin, length, NULL, 0);
		const char *operation = aik_json_str(aik_json_get(root, "operation"));
		int add_timer = operation && !strcmp(operation, "timer.add") && aik_json_count(root) == 1;

		aik_json_free(root);
		return add_timer ? CANVAS_DRAFT_TIMER_ADD : CANVAS_DRAFT_INVALID;
	}
	memcpy(body, begin, (size_t)(end - begin));
	body[end - begin] = 0;
	return CANVAS_DRAFT_LAYOUT;
}

static const struct canvas_tile *tile_by_id(const struct canvas_layout *layout, const char *id)
{
	for (size_t i = 0; i < layout->count; ++i)
		if (!strcmp(layout->tiles[i].id, id))
			return &layout->tiles[i];
	return NULL;
}

static int tile_changed(const struct canvas_tile *a, const struct canvas_tile *b)
{
	return a->x != b->x || a->y != b->y || a->width != b->width || a->height != b->height ||
	       a->accent != b->accent || a->value != b->value || strcmp(a->title, b->title) ||
	       strcmp(a->text, b->text) || strcmp(a->app_id, b->app_id);
}

struct canvas_diff canvas_layout_diff(const struct canvas_layout *base, const struct canvas_layout *draft)
{
	struct canvas_diff diff = {
		.grid = base->columns != draft->columns,
		.wallpaper = base->wallpaper != draft->wallpaper,
	};

	for (size_t i = 0; i < draft->count; ++i) {
		const struct canvas_tile *tile = &draft->tiles[i];
		const struct canvas_tile *previous = tile_by_id(base, tile->id);

		if (!previous)
			++diff.added;
		else if (tile_changed(previous, tile))
			++diff.changed;
	}
	for (size_t i = 0; i < base->count; ++i)
		if (!tile_by_id(draft, base->tiles[i].id))
			++diff.removed;
	return diff;
}

int canvas_draft_keeps_registered_apps(const struct canvas_layout *base, const struct canvas_layout *draft)
{
	for (size_t i = 0; i < draft->count; ++i) {
		const struct canvas_tile *tile = &draft->tiles[i];

		if (tile->value == CANVAS_APP_EXTERNAL) {
			const struct canvas_tile *previous = tile_by_id(base, tile->id);

			if (!previous || previous->value != CANVAS_APP_EXTERNAL ||
			    strcmp(tile->app_id, previous->app_id))
				return 0;
		}
	}
	return 1;
}

int canvas_tile_is_shortcut(const struct canvas_tile *tile)
{
	return tile->value == CANVAS_APP_FILES || tile->value == CANVAS_APP_EXTERNAL;
}

static int rect_fits(const struct canvas_layout *layout, size_t skip, const struct canvas_tile *candidate)
{
	if (candidate->x < 0 || candidate->y < 0 ||
	    candidate->x > layout->columns - candidate->width || candidate->y > CANVAS_ROWS - candidate->height)
		return 0;
	for (size_t i = 0; i < layout->count; ++i)
		if (i != skip && overlaps(candidate, &layout->tiles[i]))
			return 0;
	return 1;
}

int canvas_shortcut_fits(const struct canvas_layout *layout, size_t index, int x, int y)
{
	if (index >= layout->count || !canvas_tile_is_shortcut(&layout->tiles[index]))
		return 0;
	struct canvas_tile candidate = layout->tiles[index];

	candidate.x = x;
	candidate.y = y;
	return rect_fits(layout, index, &candidate);
}

static int try_pin_rect(const struct canvas_layout *layout, struct canvas_tile *pin)
{
	int rows = CANVAS_ROWS - pin->height + 1;
	int preferred = 4;

	for (size_t i = 0; i < layout->count; ++i)
		if (canvas_tile_is_shortcut(&layout->tiles[i])) {
			preferred = layout->tiles[i].y;
			break;
		}
	for (int width = layout->columns < 2 ? 1 : 2; width > 0; --width) {
		pin->width = width;
		for (int row = 0; row < rows; ++row) {
			pin->y = (preferred + row) % rows;
			for (pin->x = 0; pin->x + width <= layout->columns; ++pin->x)
				if (rect_fits(layout, layout->count, pin))
					return 1;
		}
	}
	return 0;
}

/* Consumes the new property even on failure. */
static int pin_field(aik_json *object, const char *key, aik_json *value)
{
	if (!value || aik_json_obj_put(object, key, value)) {
		aik_json_free(value);
		return -1;
	}
	return 0;
}

static aik_json *rect_value(const struct canvas_tile *tile)
{
	const int dimensions[] = { tile->x, tile->y, tile->width, tile->height };
	aik_json *rect = aik_json_new_arr();

	if (!rect)
		return NULL;
	for (size_t i = 0; i < sizeof(dimensions) / sizeof(dimensions[0]); ++i) {
		aik_json *number = aik_json_new_int(dimensions[i]);

		if (!number || aik_json_arr_push(rect, number)) {
			aik_json_free(number);
			aik_json_free(rect);
			return NULL;
		}
	}
	return rect;
}

static aik_json *tile_value(const struct canvas_tile *pin, const char *label)
{
	aik_json *tile = aik_json_new_obj();
	aik_json *value = aik_json_new_obj();
	aik_json *rect = rect_value(pin);
	int timer = pin->value == CANVAS_TIMER;

	if (!tile || !value || !rect)
		goto fail;
	if (pin_field(tile, "id", aik_json_new_str(pin->id)) || pin_field(tile, "type", aik_json_new_str(timer ? "timer" : "app")) ||
	    pin_field(tile, "label", aik_json_new_str(label)) ||
	    pin_field(value, timer ? "bind" : "app", aik_json_new_str(timer ? "timer" : pin->app_id)) ||
	    aik_json_obj_put(tile, "rect", rect))
		goto fail;
	rect = NULL;
	if (aik_json_obj_put(tile, "value", value))
		goto fail;
	return tile;
fail:
	aik_json_free(rect);
	aik_json_free(tile);
	aik_json_free(value);
	return NULL;
}

static int export_layout(aik_json *root, char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout)
{
	char *updated = NULL;
	size_t size;
	int failed = aik_json_dump(root, &updated, &size) || size > CANVAS_LAYOUT_BYTES ||
		     canvas_layout_read(updated, size, layout);

	if (!failed)
		memcpy(out, updated, size + 1);
	free(updated);
	return failed ? -1 : 0;
}

static int append_tile(const char *body, const struct canvas_tile *tile, const char *label,
		       char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout)
{
	aik_json *root = aik_json_parse_strict_object(body, strlen(body), NULL, 0);
	if (!root)
		return -1;
	aik_json *entry = tile_value(tile, label);
	aik_json *items = (aik_json *)aik_json_get(root, "items");
	int result = -1;

	if (!entry || aik_json_arr_push(items, entry))
		aik_json_free(entry);
	else
		result = export_layout(root, out, layout);
	aik_json_free(root);
	return result;
}

int canvas_layout_has_timer(const struct canvas_layout *layout)
{
	for (size_t i = 0; i < layout->count; ++i)
		if (layout->tiles[i].value == CANVAS_TIMER)
			return 1;
	return 0;
}

enum canvas_pin_result canvas_layout_add_timer(const char *body, char out[CANVAS_LAYOUT_BYTES + 1],
					       struct canvas_layout *layout)
{
	struct canvas_tile timer = { .height = 3, .value = CANVAS_TIMER };
	const int preferred = 4;
	const int rows = CANVAS_ROWS - timer.height + 1;

	if (!body || canvas_layout_read(body, strlen(body), layout))
		return CANVAS_PIN_BAD;
	if (canvas_layout_has_timer(layout))
		return CANVAS_PIN_EXISTS;
	if (layout->count == CANVAS_TILES)
		return CANVAS_PIN_FULL;
	for (size_t i = 1; i <= layout->count + 1; ++i) {
		snprintf(timer.id, sizeof(timer.id), "timer-%zu", i);
		if (!tile_by_id(layout, timer.id))
			break;
	}
	for (timer.width = layout->columns < 4 ? layout->columns : 4; timer.width >= 3; --timer.width)
		for (int row = 0; row < rows; ++row) {
			timer.y = (preferred + row) % rows;
			for (timer.x = layout->columns - timer.width; timer.x >= 0; --timer.x)
				if (rect_fits(layout, layout->count, &timer))
					return append_tile(body, &timer, "定时提醒", out, layout) ?
						CANVAS_PIN_BAD : CANVAS_PIN_OK;
		}
	return CANVAS_PIN_FULL;
}

enum canvas_pin_result canvas_layout_pin(const char *body, const char *app, const char *label,
					char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout)
{
	struct canvas_tile pin = { .height = 2, .value = CANVAS_APP_EXTERNAL };

	if (!body || !canvas_external_app_id(app) || !canvas_text_valid(label, CANVAS_TEXT) ||
	    canvas_layout_read(body, strlen(body), layout))
		return CANVAS_PIN_BAD;
	for (size_t i = 0; i < layout->count; ++i)
		if (!strcmp(layout->tiles[i].app_id, app))
			return CANVAS_PIN_EXISTS;
	if (layout->count == CANVAS_TILES || !try_pin_rect(layout, &pin))
		return CANVAS_PIN_FULL;
	for (size_t i = 1; i <= layout->count + 1; ++i) {
		snprintf(pin.id, sizeof(pin.id), "app-%zu", i);
		if (!tile_by_id(layout, pin.id))
			break;
	}
	strcpy(pin.app_id, app);
	return append_tile(body, &pin, label, out, layout) ? CANVAS_PIN_BAD : CANVAS_PIN_OK;
}

static int remove_item(aik_json *root, const aik_json *items, size_t skip)
{
	aik_json *remaining = aik_json_new_arr();

	if (!remaining)
		return -1;
	for (size_t i = 0; i < aik_json_count(items); ++i) {
		char *serialized = NULL;
		size_t size;
		aik_json *copy;

		if (i == skip)
			continue;
		if (aik_json_dump(aik_json_at(items, i), &serialized, &size))
			goto fail;
		copy = aik_json_parse_strict_object(serialized, size, NULL, 0);
		free(serialized);
		if (!copy || aik_json_arr_push(remaining, copy)) {
			aik_json_free(copy);
			goto fail;
		}
	}
	if (!aik_json_obj_set(root, "items", remaining))
		return 0;
fail:
	aik_json_free(remaining);
	return -1;
}

int canvas_layout_remove_timer(const char *body, char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout)
{
	if (!body || canvas_layout_read(body, strlen(body), layout))
		return -1;
	for (size_t i = 0; i < layout->count; ++i) {
		if (layout->tiles[i].value != CANVAS_TIMER)
			continue;
		aik_json *root = aik_json_parse_strict_object(body, strlen(body), NULL, 0);
		if (!root)
			return -1;
		int failed = remove_item(root, aik_json_get(root, "items"), i) || export_layout(root, out, layout);
		aik_json_free(root);
		return failed ? -1 : 0;
	}
	return -1;
}

enum canvas_edit_result canvas_layout_edit_shortcut(const char *body, const char *id, int remove, int x, int y,
					       char out[CANVAS_LAYOUT_BYTES + 1], struct canvas_layout *layout)
{
	if (!body || !id || canvas_layout_read(body, strlen(body), layout))
		return CANVAS_EDIT_BAD;
	const struct canvas_tile *tile = tile_by_id(layout, id);

	if (!tile || !canvas_tile_is_shortcut(tile))
		return CANVAS_EDIT_BAD;
	size_t index = (size_t)(tile - layout->tiles);

	if (!remove && tile->x == x && tile->y == y)
		return CANVAS_EDIT_SAME;
	if (!remove && !canvas_shortcut_fits(layout, index, x, y))
		return CANVAS_EDIT_BLOCKED;
	aik_json *root = aik_json_parse_strict_object(body, strlen(body), NULL, 0);

	if (!root)
		return CANVAS_EDIT_BAD;
	const aik_json *items = aik_json_get(root, "items");
	int failed;

	if (remove) {
		failed = remove_item(root, items, index);
	} else {
		struct canvas_tile position = *tile;

		position.x = x;
		position.y = y;
		aik_json *rect = rect_value(&position);

		failed = !rect || aik_json_obj_set((aik_json *)aik_json_at(items, index), "rect", rect);
		if (failed)
			aik_json_free(rect);
	}
	if (!failed)
		failed = export_layout(root, out, layout);
	aik_json_free(root);
	return failed ? CANVAS_EDIT_BAD : CANVAS_EDIT_OK;
}
