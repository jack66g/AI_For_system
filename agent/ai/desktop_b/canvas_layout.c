/* SPDX-License-Identifier: GPL-2.0 */
#include "canvas_layout.h"
#include "occ_utf8.h"
#include "store/store_json.h"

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
	    !type || (strcmp(type, "card") && strcmp(type, "text") && strcmp(type, "app")) ||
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

	if (!strcmp(type, "app")) {
		const char *app = aik_json_str(aik_json_get(value, "app"));

		if (!app || strcmp(app, "files") || height < 2)
			return 0;
		tile->value = CANVAS_APP_FILES;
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

int canvas_layout_read(const char *body, size_t size, struct canvas_layout *out)
{
	static const char *const names[] = { "columns", "items" };
	aik_json *root;
	int rc = -1;

	if (!body || !size || size > CANVAS_LAYOUT_BYTES)
		return -1;
	root = aik_json_parse_strict_object(body, size, NULL, 0);
	memset(out, 0, sizeof(*out));
	if (!root || !fields(root, names, sizeof(names) / sizeof(names[0])))
		goto done;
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

			if (!strcmp(tile->id, previous->id) ||
			    (tile->x < previous->x + previous->width && previous->x < tile->x + tile->width &&
			     tile->y < previous->y + previous->height && previous->y < tile->y + tile->height))
				goto done;
		}
	}
	out->count = aik_json_count(items);
	rc = 0;
done:
	aik_json_free(root);
	return rc;
}

int canvas_draft_read(const char *reply, char body[CANVAS_DRAFT_BYTES + 1], struct canvas_layout *out)
{
	static const char fence[] = CANVAS_DRAFT_FENCE;
	size_t size = strlen(reply);

	if (size > CANVAS_DRAFT_BYTES || strncmp(reply, fence, sizeof(fence) - 1))
		return -1;
	const char *begin = reply + sizeof(fence) - 1;
	const char *end = reply + size;

	if (*begin == '\r')
		++begin;
	if (*begin != '\n')
		return -1;
	++begin;
	while (end > begin && strchr(" \t\r\n", end[-1]))
		--end;
	if (end - begin < 4 || memcmp(end - 4, "\n```", 4))
		return -1;
	end -= 4;
	if (canvas_layout_read(begin, (size_t)(end - begin), out))
		return -1;
	memcpy(body, begin, (size_t)(end - begin));
	body[end - begin] = 0;
	return 0;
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
	       strcmp(a->text, b->text);
}

struct canvas_diff canvas_layout_diff(const struct canvas_layout *base, const struct canvas_layout *draft)
{
	struct canvas_diff diff = { .grid = base->columns != draft->columns };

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
