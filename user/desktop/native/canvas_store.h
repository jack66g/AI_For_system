/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_CANVAS_STORE_H
#define AIK_NATIVE_CANVAS_STORE_H

#include "canvas_layout.h"
#include <stdint.h>

enum { CANVAS_NAME = 97 };

enum canvas_result { CANVAS_OK, CANVAS_IO, CANVAS_INVALID, CANVAS_MISSING, CANVAS_STALE, CANVAS_UNCHANGED };
enum canvas_origin { CANVAS_TEMPLATE, CANVAS_COPY, CANVAS_APPLY, CANVAS_RESTORE, CANVAS_RESET };

enum canvas_edge_item {
	CANVAS_EDGE_TASK = 1, CANVAS_EDGE_RECENT = 2,
	CANVAS_EDGE_DEFAULT = CANVAS_EDGE_TASK | CANVAS_EDGE_RECENT,
};

enum { CANVAS_EDGE_ID_SIZE = 37, CANVAS_EDGE_DEFAULT_KEY = 11 };
struct canvas_edge_target {
	char sid[CANVAS_EDGE_ID_SIZE], task[CANVAS_EDGE_ID_SIZE];
};

struct canvas_store;
struct canvas_summary {
	int64_t id, revision;
	char title[CANVAS_NAME];
};
struct canvas_revision {
	int64_t number, when_ms, source_id, source_revision;
	enum canvas_origin origin;
};

struct canvas_reminder {
	int64_t id, generation, deadline;
	char title[CANVAS_NAME];
};

struct canvas_timer {
	int64_t generation, deadline;
};

/* Personal component library (「我的组件」). A record keeps a stable ID and
 * a version across canvases and restarts. The definition is a bounded
 * declarative JSON object; the default size counts cells of the component
 * grid. */
enum { CANVAS_COMPONENT_BYTES = 4096 };

struct canvas_component {
	int64_t id, version;
	int w_cells, h_cells;
	int64_t created_ms, updated_ms;
	char name[CANVAS_NAME];
	char definition[CANVAS_COMPONENT_BYTES + 1];
};

enum canvas_result canvas_timer_get(struct canvas_store *, int64_t id, struct canvas_timer *);
enum canvas_result canvas_timer_set(struct canvas_store *, int64_t id, int64_t revision,
				   int64_t generation, int64_t deadline);

enum canvas_result canvas_reminder_count(struct canvas_store *, int64_t now, int64_t *total);
enum canvas_result canvas_reminder_list(struct canvas_store *, int64_t now, int64_t offset,
				       struct canvas_reminder *, size_t limit, size_t *count);
enum canvas_result canvas_reminder_open(struct canvas_store *, const struct canvas_reminder *,
				       struct canvas_summary *, struct canvas_layout *);

int canvas_store_created(const struct canvas_store *);
struct canvas_store *canvas_open(const char *directory);
void canvas_close(struct canvas_store *store);
unsigned canvas_edge_items(struct canvas_store *);
enum canvas_result canvas_edge_set(struct canvas_store *, enum canvas_edge_item, int visible);
int canvas_edge_quiet(struct canvas_store *);
enum canvas_result canvas_edge_quiet_set(struct canvas_store *, int quiet);
unsigned canvas_edge_key(struct canvas_store *);
enum canvas_result canvas_edge_key_set(struct canvas_store *, unsigned key);
enum canvas_result canvas_edge_target_get(struct canvas_store *, struct canvas_edge_target *);
enum canvas_result canvas_edge_target_set(struct canvas_store *, const struct canvas_edge_target *);

enum canvas_result canvas_list(struct canvas_store *, int64_t offset, struct canvas_summary *, size_t limit, size_t *count);
enum canvas_result canvas_find(struct canvas_store *, int64_t id, struct canvas_summary *);
enum canvas_result canvas_current(struct canvas_store *, int64_t *id);
enum canvas_result canvas_position(struct canvas_store *, int64_t id, int64_t *offset);
enum canvas_result canvas_reorder(struct canvas_store *, int64_t id, int direction);
enum canvas_result canvas_neighbor(struct canvas_store *, int64_t id, int direction, int64_t *neighbor);
enum canvas_result canvas_select(struct canvas_store *, int64_t id);
enum canvas_result canvas_create(struct canvas_store *, int64_t source_id, int64_t revision, int64_t *id);
enum canvas_result canvas_rename(struct canvas_store *, int64_t id, const char *title);

/* Revision 0 is current. The layout is verified and only loaded on demand. */
enum canvas_result canvas_load(struct canvas_store *, int64_t id, int64_t revision, struct canvas_layout *);
enum canvas_result canvas_copy_body(struct canvas_store *, int64_t id, int64_t revision, char *body, size_t capacity);
enum canvas_result canvas_history(struct canvas_store *, int64_t id, int64_t offset,
				  struct canvas_revision *, size_t limit, size_t *count);
enum canvas_result canvas_apply(struct canvas_store *, int64_t id, int64_t expected, const char *layout);
enum canvas_result canvas_restore(struct canvas_store *, int64_t id, int64_t expected, int64_t revision);
enum canvas_result canvas_reset(struct canvas_store *, int64_t id, int64_t expected);

/* Personal component library. id 0 saves a new record as version 1. An
 * existing id must carry the version that was read (CANVAS_STALE otherwise);
 * a changed name, size or definition advances it. Identical content is
 * CANVAS_UNCHANGED and leaves the record alone. *saved receives the stored
 * record and may be NULL.
 * The list fills rows in creation order and reports *count only on CANVAS_OK. */
enum canvas_result canvas_store_save_component(struct canvas_store *, const struct canvas_component *,
					       struct canvas_component *saved);
enum canvas_result canvas_store_find_component(struct canvas_store *, int64_t id, struct canvas_component *);
enum canvas_result canvas_store_list_components(struct canvas_store *, int64_t offset,
						struct canvas_component *, size_t limit, size_t *count);
enum canvas_result canvas_store_delete_component(struct canvas_store *, int64_t id);

/* Display text of a stored canvas title. Stored titles are always
 * zh bytes; the default pattern「画布 <decimal digits>」 is rebuilt
 * from the translated key, anything else goes through
 * desktop_lang_display and unknown names show as stored. buf receives
 * at most capacity bytes including the NUL. */
void canvas_title_display(const char *stored, char *buf, size_t capacity);
#endif
