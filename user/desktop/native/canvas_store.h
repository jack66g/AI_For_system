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
#endif
