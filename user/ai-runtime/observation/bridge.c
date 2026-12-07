/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "occ_core/task.h"
#include "desktop/component_lease.h"
#include "wire.h"
#include "sqlite3.h"

#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wchar.h>

#define PEER_FD STDIN_FILENO
#define TASK_WINDOW 50
#define ACTIVITY_PAGE_SIZE 64

struct task_replay {
	int enabled;
	long long cursor;
};

struct task_view {
	occ_task_summary rows[TASK_WINDOW + 1];
	size_t limit, count;
	int truncated;
};

struct pin_view {
	char sid[DSK_WORKSPACE_SID], task[DSK_WORKSPACE_SID];
	char previous[4096];
};

struct history_view {
	int enabled;
	uint64_t last_request;
	occ_history_cursor next;
	char token[DSK_HISTORY_TOKEN_SIZE];
	const char *path;
	const char *database;
};

static const char *text(const aik_json *object, const char *key)
{
	return aik_json_str(aik_json_get(object, key));
}

static int equal(const char *left, const char *right)
{
	return left && !strcmp(left, right);
}

/* Always consumes value. */
static int put(aik_json *object, const char *key, aik_json *value)
{
	if (!value || aik_json_obj_put(object, key, value) != 0) {
		aik_json_free(value);
		return -1;
	}
	return 0;
}

static aik_json *literal_object(const char *json)
{
	return aik_json_parse_strict_object(json, strlen(json), NULL, 0);
}

/* Always consumes message. */
static int output(aik_json *message)
{
	char *bytes = NULL;
	size_t length;
	int rc = -1;

	if (message && aik_json_dump(message, &bytes, &length) == 0 &&
	    length <= DSK_LINE_LIMIT &&
	    dsk_wire_write(PEER_FD, bytes, length) == 0)
		rc = dsk_wire_write(PEER_FD, "\n", 1);
	free(bytes);
	aik_json_free(message);
	return rc;
}

static int reply(const char *id, const char *key, aik_json *result)
{
	aik_json *message = aik_json_new_obj();

	if (put(message, key, result) || put(message, "id", aik_json_new_str(id))) {
		aik_json_free(message);
		return -1;
	}
	return output(message);
}

static int error_reply(const char *id, const char *code, const char *message)
{
	aik_json *body = literal_object("{\"details\":{},\"retryable\":false}");

	if (put(body, "code", aik_json_new_str(code)) ||
	    put(body, "message", aik_json_new_str(message))) {
		aik_json_free(body);
		return -1;
	}
	return reply(id, "error", body);
}

static int ascii_id(const char *id)
{
	size_t n = id ? strlen(id) : 0;
	if (!n || n > 64)
		return 0;
	for (size_t i = 0; i < n; ++i)
		if (id[i] < 0x20 || id[i] > 0x7e)
			return 0;
	return 1;
}

static int has_version(const aik_json *versions)
{
	if (aik_json_typeof(versions) != AIK_JSON_ARR)
		return 0;
	for (size_t i = 0; i < aik_json_count(versions); ++i) {
		const aik_json *v = aik_json_at(versions, i);
		if (aik_json_typeof(v) == AIK_JSON_INT && aik_json_int(v) == 0)
			return 1;
	}
	return 0;
}

static int watch_capability(const aik_json *caps, const char *name)
{
	if (aik_json_typeof(caps) != AIK_JSON_ARR)
		return 0;
	for (size_t i = 0; i < aik_json_count(caps); ++i)
		if (equal(aik_json_str(aik_json_at(caps, i)), name))
			return 1;
	return 0;
}

static aik_json *open_result(const occ_session_row *row)
{
	aik_json *session = aik_json_new_obj();
	aik_json *result;

	if (put(session, "sid", aik_json_new_str(row->id)) ||
	    put(session, "title", aik_json_new_str(row->title)) ||
	    put(session, "status", aik_json_new_str(row->status))) {
		aik_json_free(session);
		return NULL;
	}
	result = literal_object("{\"driver\":null,\"head_mid\":null}");
	if (put(result, "session", session)) {
		aik_json_free(result);
		return NULL;
	}
	return result;
}

static int read_task_view(occ_db *db, const char *sid, struct task_view *view)
{
	size_t count;

	if (occ_task_read_summaries(db, sid, view->rows, view->limit + 1, &count))
		return -1;
	view->truncated = count > view->limit;
	view->count = view->truncated ? view->limit : count;
	return 0;
}

static aik_json *task_json(const occ_task_summary *row, const char *sid)
{
	aik_json *task = aik_json_new_obj();
	aik_json *budget = aik_json_new_obj();

	if (put(budget, "input", aik_json_new_int(row->budget_in)) ||
	    put(budget, "output", aik_json_new_int(row->budget_out))) {
		aik_json_free(budget);
		aik_json_free(task);
		return NULL;
	}
	if (put(task, "budget", budget) ||
	    put(task, "sid", aik_json_new_str(sid)) ||
	    put(task, "task_id", aik_json_new_str(row->id)) ||
	    put(task, "title", aik_json_new_str(row->title)) ||
	    put(task, "state", aik_json_new_str(row->status)) ||
	    (row->child_session[0] &&
	     put(task, "child_sid", aik_json_new_str(row->child_session)))) {
		aik_json_free(task);
		return NULL;
	}
	return task;
}

static aik_json *list_result(const struct task_view *view, const char *sid)
{
	aik_json *items = aik_json_new_arr();
	aik_json *result;

	for (size_t i = 0; i < view->count; ++i) {
		aik_json *task = task_json(&view->rows[i], sid);
		if (!task || aik_json_arr_push(items, task) != 0) {
			aik_json_free(task);
			aik_json_free(items);
			return NULL;
		}
	}
	result = literal_object("{\"next\":null}");
	if (put(result, "items", items) ||
	    put(result, "truncated", aik_json_new_bool(view->truncated))) {
		aik_json_free(result);
		return NULL;
	}
	return result;
}

static int send_event(const char *kind, unsigned long long seq, aik_json *body)
{
	aik_json *message = literal_object("{\"sub\":\"watch\"}");
	char sequence[32];

	snprintf(sequence, sizeof(sequence), "%llu", seq);
	if (put(message, "body", body) ||
	    put(message, "seq", aik_json_new_str(sequence)) ||
	    put(message, "event", aik_json_new_str(kind))) {
		aik_json_free(message);
		return -1;
	}
	return output(message);
}

static int send_state(const char *kind, unsigned long long seq, const char *sid,
		      const char *key, const char *value)
{
	aik_json *body = aik_json_new_obj();

	if (put(body, "sid", aik_json_new_str(sid)) ||
	    put(body, key, aik_json_new_str(value))) {
		aik_json_free(body);
		return -1;
	}
	return send_event(kind, seq, body);
}

static int send_activity(const occ_task_activity *row, const char *sid,
			 unsigned long long sequence)
{
	aik_json *body = aik_json_new_obj();
	char cursor[32];

	snprintf(cursor, sizeof(cursor), "%lld", row->id);
	if (put(body, "sid", aik_json_new_str(sid)) ||
	    put(body, "task_id", aik_json_new_str(row->task_id)) ||
	    put(body, "kind", aik_json_new_str(row->kind)) ||
	    put(body, "created_ms", aik_json_new_int(row->created)) ||
	    put(body, "task_event_cursor", aik_json_new_str(cursor))) {
		aik_json_free(body);
		return -1;
	}
	return send_event("task.activity", sequence, body);
}

static int send_activity_page(occ_db *db, const char *sid,
			      struct task_replay *replay, unsigned long long *sequence)
{
	occ_task_activity page[ACTIVITY_PAGE_SIZE];
	size_t count;

	if (occ_task_read_activity(db, sid, replay->cursor, page, ACTIVITY_PAGE_SIZE, &count)) {
		(void)send_state("stream.gap", ++*sequence, sid, "reason", "task_activity_unavailable");
		return -1;
	}
	for (size_t i = 0; i < count; ++i) {
		if (send_activity(&page[i], sid, ++*sequence))
			return -1;
		replay->cursor = page[i].id;
	}
	return count == ACTIVITY_PAGE_SIZE;
}

static int task_unchanged(const struct task_view *previous, const occ_task_summary *row)
{
	for (size_t i = 0; i < previous->count; ++i) {
		const occ_task_summary *old = &previous->rows[i];
		if (equal(row->id, old->id))
			return equal(row->status, old->status) &&
				equal(row->title, old->title) &&
				equal(row->child_session, old->child_session) &&
				row->budget_in == old->budget_in && row->budget_out == old->budget_out;
	}
	return 0;
}

static int push(aik_json *items, aik_json *item)
{
	if (!item || aik_json_arr_push(items, item)) {
		aik_json_free(item);
		return -1;
	}
	return 0;
}

/* Copy only complete UTF-8 characters, replacing damaged legacy bytes.
 * ASCII controls are escaped by the JSON writer. */
static int history_excerpt(char *out, const char *input, size_t remaining)
{
	size_t used = 0;
	mbstate_t state = {0};

	while (remaining && used < DSK_HISTORY_TEXT_BYTES) {
		wchar_t value;
		size_t length = mbrtowc(&value, input, remaining, &state);

		if (length == (size_t)-1 || length == (size_t)-2 || !length ||
		    value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
			state = (mbstate_t){0};
			out[used++] = '?';
			length = 1;
		} else {
			if (length > DSK_HISTORY_TEXT_BYTES - used)
				break;
			memcpy(out + used, input, length);
			used += length;
		}
		input += length;
		remaining -= length;
	}
	out[used] = 0;
	return remaining != 0;
}

/* Read the first visible text part. The core row's convenience text may
 * also represent a tool result in legacy data, so select by part type. */
static aik_json *history_message(const char *sid, const occ_msg_row *row,
				 int *truncated)
{
	aik_json *message = aik_json_new_obj();
	aik_json *visible = aik_json_new_arr();
	aik_json *content = row->content_json ? aik_json_parse(row->content_json,
						 strlen(row->content_json), NULL, 0) : NULL;
	int clipped = 0;

	for (size_t i = 0; aik_json_typeof(content) == AIK_JSON_ARR &&
	     i < aik_json_count(content); ++i) {
		const aik_json *part = aik_json_at(content, i);
		const aik_json *type = aik_json_get(part, "type");
		const aik_json *body = aik_json_get(part, "text");
		char excerpt[DSK_HISTORY_TEXT_BYTES + 1];
		aik_json *item;

		if (aik_json_strlen(type) != 4 || !equal(aik_json_str(type), "text") ||
		    aik_json_typeof(body) != AIK_JSON_STR)
			continue;
		clipped = history_excerpt(excerpt, aik_json_str(body), aik_json_strlen(body));
		item = aik_json_new_obj();
		if (put(item, "type", aik_json_new_str("text")) ||
		    put(item, "text", aik_json_new_str(excerpt))) {
			aik_json_free(item);
			goto fail;
		}
		if (push(visible, item))
			goto fail;
		break;
	}
	if (!visible || !ascii_id(row->id) ||
	    put(message, "sid", aik_json_new_str(sid)) ||
	    put(message, "mid", aik_json_new_str(row->id)) ||
	    put(message, "role", aik_json_new_str(row->role)) ||
	    put(message, "created_ms", aik_json_new_int(row->created)) ||
	    put(message, "reverted", aik_json_new_bool(row->reverted)) ||
	    put(message, "text_truncated", aik_json_new_bool(clipped)))
		goto fail;
	if (put(message, "parts", visible)) {
		visible = NULL;
		goto fail;
	}
	aik_json_free(content);
	*truncated |= clipped;
	return message;
fail:
	aik_json_free(content);
	aik_json_free(visible);
	aik_json_free(message);
	return NULL;
}

static int new_history_token(char token[DSK_HISTORY_TOKEN_SIZE])
{
	unsigned char bytes[16];
	static const char hex[] = "0123456789abcdef";

	if (getrandom(bytes, sizeof(bytes), 0) != (ssize_t)sizeof(bytes))
		return -1;
	for (size_t i = 0; i < sizeof(bytes); ++i) {
		token[2 * i] = hex[bytes[i] >> 4];
		token[2 * i + 1] = hex[bytes[i] & 15];
	}
	token[32] = 0;
	return 0;
}

static int same_history_database(const struct history_view *view)
{
	struct stat current;
	char identity[DSK_TASK_DB_ID_CAPACITY];

	if (lstat(view->path, &current) || !S_ISREG(current.st_mode) ||
	    current.st_uid != getuid())
		return 0;
	snprintf(identity, sizeof(identity), "%jx:%jx",
		 (uintmax_t)current.st_dev, (uintmax_t)current.st_ino);
	return equal(identity, view->database);
}

static int show_history_page(occ_db *db, const char *sid, struct history_view *view,
			     const char *id, const aik_json *params)
{
	const aik_json *position = aik_json_get(params, "before");
	const aik_json *limit = aik_json_get(params, "limit");
	const aik_json *reverted = aik_json_get(params, "include_reverted");
	const char *before = aik_json_str(position);
	long long requested = limit ? aik_json_int(limit) : DSK_HISTORY_LIMIT;
	occ_history_page page;
	occ_history_status status;
	char token[DSK_HISTORY_TOKEN_SIZE] = "";
	char head[32];
	aik_json *result = NULL, *items = NULL;
	int clipped = 0, rc = -1;

	if (!equal(text(params, "sid"), sid) ||
	    aik_json_count(params) != (size_t)(1 + !!position + !!limit + !!reverted) ||
	    (position && (!before || !*before)) ||
	    (limit && aik_json_typeof(limit) != AIK_JSON_INT) ||
	    (reverted && aik_json_typeof(reverted) != AIK_JSON_BOOL) ||
	    requested < 1 || requested > DSK_HISTORY_LIMIT)
		return error_reply(id, "E_BAD_PARAMS", "Use the open session and a history limit from 1 to 16");
	if (!same_history_database(view)) {
		(void)error_reply(id, "E_EVENT_GAP", "The source database changed. Reopen the preview");
		return -1;
	}
	if (before && (!view->token[0] || !equal(view->token, before)))
		return error_reply(id, "E_CURSOR_STALE", "Open a fresh history page");
	status = occ_history_read_page(db, sid, before ? &view->next : NULL,
				      (size_t)requested, aik_json_bool(reverted),
				      &page, NULL, 0);
	if (status == OCC_HISTORY_STALE) {
		view->token[0] = 0;
		return error_reply(id, "E_CURSOR_STALE", "Open a fresh history page");
	}
	if (status != OCC_HISTORY_OK)
		return error_reply(id, status == OCC_HISTORY_NOT_FOUND ? "E_NOT_FOUND" : "E_STORAGE",
				   "Session history is unavailable");

	items = aik_json_new_arr();
	for (size_t i = 0; items && i < page.count; ++i) {
		if (push(items, history_message(sid, &page.rows[i], &clipped)))
			goto done;
	}
	if (!items || (page.has_more && new_history_token(token)))
		goto done;
	result = aik_json_new_obj();
	snprintf(head, sizeof(head), "%lld", page.snapshot_head);
	if (put(result, "snapshot_head", aik_json_new_str(head)) ||
	    put(result, "truncated", aik_json_new_bool(clipped)) ||
	    put(result, "next", page.has_more ? aik_json_new_str(token) : aik_json_new_null()))
		goto done;
	rc = put(result, "items", items);
	items = NULL;
	if (rc)
		goto done;
	rc = reply(id, "result", result);
	result = NULL;
	if (!rc) {
		strcpy(view->token, token);
		view->next = page.next;
	}

done:
	aik_json_free(items);
	aik_json_free(result);
	occ_history_page_free(&page);
	return rc;
}

static int history_request(occ_db *db, const char *sid, struct history_view *view,
			   const aik_json *input)
{
	const char *id = text(input, "id");
	const aik_json *params = aik_json_get(input, "params");
	uint64_t ordinal;

	if (!ascii_id(id))
		return -1;
	if (!view->enabled || !equal(text(input, "method"), "history.list")) {
		(void)error_reply(id, "E_UNSUPPORTED", "Method unavailable in the observation stream");
		return -1;
	}
	if (strncmp(id, DSK_HISTORY_REQUEST_PREFIX, sizeof(DSK_HISTORY_REQUEST_PREFIX) - 1) ||
	    !dsk_wire_sequence(id + sizeof(DSK_HISTORY_REQUEST_PREFIX) - 1, &ordinal) ||
	    ordinal <= view->last_request) {
		(void)error_reply(id, "E_BAD_PARAMS", "Use a new increasing history request ID");
		return -1;
	}
	view->last_request = ordinal;
	if (aik_json_count(input) != 3 || aik_json_typeof(params) != AIK_JSON_OBJ)
		return error_reply(id, "E_BAD_PARAMS", "Invalid history request envelope");
	return show_history_page(db, sid, view, id, params);
}

static aik_json *overview_task(const occ_task_summary *row)
{
	aik_json *task = aik_json_new_obj();
	char title[DSK_HISTORY_TEXT_BYTES + 1];

	history_excerpt(title, row->title, strlen(row->title));
	if (put(task, "task_id", aik_json_new_str(row->id)) ||
	    put(task, "title", aik_json_new_str(title)) ||
	    put(task, "state", aik_json_new_str(row->status))) {
		aik_json_free(task);
		return NULL;
	}
	return task;
}

static aik_json *overview_session(occ_db *db, sqlite3_stmt *session)
{
	const char *id = (const char *)sqlite3_column_text(session, 0);
	const char *title = (const char *)sqlite3_column_text(session, 1);
	const char *status = (const char *)sqlite3_column_text(session, 2);
	occ_task_summary rows[DSK_WORKSPACE_TASKS + 1];
	char visible[DSK_HISTORY_TEXT_BYTES + 1];
	size_t count;
	aik_json *value, *tasks;

	if (!dsk_wire_session_id(id) || !title || !status ||
	    occ_task_read_summaries(db, id, rows, DSK_WORKSPACE_TASKS + 1, &count))
		return NULL;
	history_excerpt(visible, title, strnlen(title, 127));
	value = aik_json_new_obj();
	tasks = aik_json_new_arr();
	if (put(value, "tasks", tasks))
		goto fail;
	for (size_t i = 0; i < count && i < DSK_WORKSPACE_TASKS; ++i)
		if (push(tasks, overview_task(&rows[i])))
			goto fail;
	if (put(value, "sid", aik_json_new_str(id)) ||
	    put(value, "title", aik_json_new_str(visible)) ||
	    put(value, "status", aik_json_new_str(status)) ||
	    put(value, "tasks_truncated", aik_json_new_bool(count > DSK_WORKSPACE_TASKS)))
		goto fail;
	return value;
fail:
	aik_json_free(value);
	return NULL;
}

static aik_json *overview_snapshot(occ_db *db, const char *sid)
{
	static const char query[] =
		"SELECT id,title,status FROM occ_session WHERE id=?1"
		" UNION ALL SELECT id,title,status FROM ("
		" SELECT id,title,status FROM occ_session WHERE id<>?1"
		" ORDER BY rowid DESC LIMIT ?2)";
	sqlite3_stmt *stmt = NULL;
	aik_json *body = aik_json_new_obj();
	aik_json *items = aik_json_new_arr();
	size_t seen = 0;
	int step;

	/* The active statement pins the read view for all scoped lookups. */
	if (put(body, "sessions", items) ||
	    sqlite3_prepare_v2(occ_db_sqlite(db), query, -1, &stmt, NULL) != SQLITE_OK ||
	    sqlite3_bind_text(stmt, 1, sid, -1, SQLITE_TRANSIENT) != SQLITE_OK ||
	    sqlite3_bind_int(stmt, 2, DSK_WORKSPACE_SESSIONS) != SQLITE_OK)
		goto fail;
	while ((step = sqlite3_step(stmt)) == SQLITE_ROW) {
		if (++seen <= DSK_WORKSPACE_SESSIONS && push(items, overview_session(db, stmt)))
			goto fail;
	}
	if (step != SQLITE_DONE || !seen ||
	    put(body, "sid", aik_json_new_str(sid)) ||
	    put(body, "truncated", aik_json_new_bool(seen > DSK_WORKSPACE_SESSIONS)))
		goto fail;
	sqlite3_finalize(stmt);
	return body;
fail:
	sqlite3_finalize(stmt);
	aik_json_free(body);
	return NULL;
}

static int publish_overview(occ_db *db, const char *sid, unsigned long long *seq,
			    char previous[DSK_LINE_LIMIT + 1])
{
	aik_json *snapshot = overview_snapshot(db, sid);
	char *bytes = NULL;
	size_t length;
	int rc = -1;

	if (!snapshot || aik_json_dump(snapshot, &bytes, &length) || length > DSK_LINE_LIMIT)
		goto done;
	if (!strcmp(bytes, previous)) {
		rc = 0;
		goto done;
	}
	memcpy(previous, bytes, length + 1);
	rc = send_event("workspace.snapshot", ++*seq, snapshot);
	snapshot = NULL;
done:
	aik_json_free(snapshot);
	free(bytes);
	return rc;
}

static int select_pin(struct pin_view *pin, const aik_json *input, int session_supported)
{
	const char *id = text(input, "id");
	const aik_json *params = aik_json_get(input, "params");
	const char *sid = text(params, "sid"), *task = text(params, "task_id");

	if (!equal(id, DSK_PIN_CAP) || aik_json_count(input) != 3 ||
	    aik_json_typeof(params) != AIK_JSON_OBJ)
		return -1;
	if (aik_json_count(params) == 0) {
		*pin = (struct pin_view){0};
	} else if (aik_json_count(params) == 2 && dsk_wire_session_id(sid) && task &&
		   (dsk_wire_task_id(task) || (!*task && session_supported)) &&
		   strlen(sid) == aik_json_strlen(aik_json_get(params, "sid")) &&
		   strlen(task) == aik_json_strlen(aik_json_get(params, "task_id"))) {
		strcpy(pin->sid, sid);
		strcpy(pin->task, task);
		pin->previous[0] = 0;
	} else {
		return error_reply(id, "E_BAD_PARAMS", "Use a scoped session or task pin");
	}
	return reply(id, "result", aik_json_new_obj());
}

static int pin_history(occ_db *db, const char *sid, aik_json *value)
{
	occ_history_page page;
	int clipped = 0;

	if (occ_history_read_page(db, sid, NULL, DSK_SESSION_PIN_MESSAGES, 0, &page, NULL, 0) != OCC_HISTORY_OK)
		return -1;
	aik_json *items = aik_json_new_arr();
	int rc = 0;

	for (size_t i = 0; items && i < page.count; ++i)
		if (push(items, history_message(sid, &page.rows[i], &clipped))) {
			rc = -1;
			break;
		}
	occ_history_page_free(&page);
	if (rc) {
		aik_json_free(items);
		return -1;
	}
	return put(value, "items", items);
}

static int publish_pin(occ_db *db, const char *sid, unsigned long long *seq, struct pin_view *pin)
{
	static const char query[] =
		"SELECT t.title,t.status FROM occ_task t JOIN occ_session s ON t.parent_session=s.id"
		" WHERE t.id=?1 AND s.id=?2";
	static const char session[] = "SELECT title,status FROM occ_session WHERE id=?2";
	int pinned_session = !pin->task[0];
	sqlite3_stmt *stmt = NULL;
	aik_json *value = aik_json_new_obj();
	char *bytes = NULL;
	size_t length;
	int rc = -1;

	if (!value || sqlite3_prepare_v2(occ_db_sqlite(db), pinned_session ? session : query, -1, &stmt, NULL) != SQLITE_OK ||
	    (!pinned_session && sqlite3_bind_text(stmt, 1, pin->task, -1, SQLITE_STATIC) != SQLITE_OK) ||
	    sqlite3_bind_text(stmt, 2, pin->sid, -1, SQLITE_STATIC) != SQLITE_OK)
		goto done;
	int step = sqlite3_step(stmt);
	if (step == SQLITE_ROW) {
		const char *title = (const char *)sqlite3_column_text(stmt, 0);
		const char *state = (const char *)sqlite3_column_text(stmt, 1);
		char visible[DSK_HISTORY_TEXT_BYTES + 1];

		if (!title && pinned_session)
			title = "";
		if (!title || !state || strlen(state) > 15)
			goto done;
		history_excerpt(visible, title, strnlen(title, 159));
		if (put(value, "title", aik_json_new_str(visible)) || put(value, "state", aik_json_new_str(state)) ||
		    (pinned_session && pin_history(db, pin->sid, value)))
			goto done;
	} else if (step != SQLITE_DONE) {
		goto done;
	}
	if (put(value, "sid", aik_json_new_str(sid)) ||
	    put(value, "task_sid", aik_json_new_str(pin->sid)) ||
	    put(value, "task_id", aik_json_new_str(pin->task)) ||
	    put(value, "available", aik_json_new_bool(step == SQLITE_ROW)) ||
	    aik_json_dump(value, &bytes, &length) || length >= sizeof(pin->previous))
		goto done;
	if (!strcmp(bytes, pin->previous)) {
		rc = 0;
		goto done;
	}
	memcpy(pin->previous, bytes, length + 1);
	rc = send_event(DSK_PIN_METHOD, ++*seq, value);
	value = NULL;
done:
	sqlite3_finalize(stmt);
	aik_json_free(value);
	free(bytes);
	return rc;
}

static int stream(struct dsk_reader *reader, occ_db *db, const char *sid,
		  const char *initial_status, struct task_view *initial_tasks,
		  struct task_replay replay, struct history_view *history, int overview, int pin_supported, int session_pin_supported)
{
	struct pin_view pin = {0};
	unsigned long long sequence = 0;
	char previous[DSK_LINE_LIMIT + 1] = "";
	occ_session_row row;
	char status[sizeof(row.status)];
	struct task_view next = { .limit = initial_tasks->limit };
	int observed = 0, version = 0;
	int pending = replay.enabled;

	strcpy(status, initial_status);
	for (;;) {
		aik_json *input = NULL;
		int rc = dsk_wire_read(PEER_FD, reader, pending ? 1 : 200, &input);
		int current, changed;

		if (rc == DSK_EOF)
			return 0;
		if (rc == DSK_FRAME) {
			int handled = pin_supported && equal(text(input, "method"), DSK_PIN_METHOD) ?
				select_pin(&pin, input, session_pin_supported) : history_request(db, sid, history, input);

			aik_json_free(input);
			if (handled)
				return 1;
		} else if (rc != DSK_TIMEOUT) {
			return 1;
		}
		if ((overview && !same_history_database(history)) ||
		    occ_db_data_version(db, &current)) {
			(void)send_state("stream.gap", ++sequence, sid, "reason", "storage_unavailable");
			return 1;
		}
		changed = !observed || current != version;
		if (pin.sid[0] && (changed || !pin.previous[0]) && publish_pin(db, sid, &sequence, &pin))
			return 1;
		if (!changed && !pending)
			continue;
		/* Read after sampling the version so a racing commit is seen again. */
		observed = 1;
		version = current;
		if (changed) {
			if (occ_session_get(db, sid, &row, NULL, 0) != 1) {
				(void)send_state("stream.gap", ++sequence, sid, "reason",
						 "session_unavailable");
				return 1;
			}
			if (!equal(row.status, status)) {
				if (send_state("session.state", ++sequence, sid, "status", row.status))
					return 1;
				strcpy(status, row.status);
			}
			if (next.limit) {
				if (read_task_view(db, sid, &next)) {
					(void)send_state("stream.gap", ++sequence, sid, "reason",
							 "tasks_unavailable");
					return 1;
				}
				for (size_t i = 0; i < next.count; ++i)
					if (!task_unchanged(initial_tasks, &next.rows[i]) &&
					    send_event("task.changed", ++sequence, task_json(&next.rows[i], sid)))
						return 1;
				*initial_tasks = next;
			}
			if (overview && publish_overview(db, sid, &sequence, previous))
				return 1;
		}
		if (replay.enabled) {
			pending = send_activity_page(db, sid, &replay, &sequence);
			if (pending < 0)
				return 1;
		}
	}
}

static const char *select_cursor(occ_db *db, const char *sid, const char *database,
				 const aik_json *params, struct task_replay *replay)
{
	const char *after = text(params, "after_task_event");
	const char *requested_db = text(params, "task_db_id");
	uint64_t requested;
	int found;

	if (aik_json_count(params) == 1)
		return equal(text(params, "sid"), sid) ? NULL : "E_BAD_PARAMS";
	if (!replay->enabled || aik_json_count(params) != 3 || !equal(text(params, "sid"), sid) ||
	    !requested_db || !dsk_wire_sequence(after, &requested) || requested > LLONG_MAX)
		return "E_BAD_PARAMS";
	if (!equal(requested_db, database))
		return "E_EVENT_GAP";
	found = occ_task_activity_has(db, sid, (long long)requested);
	if (found != 1)
		return found == 0 ? "E_EVENT_GAP" : "E_STORAGE";
	replay->cursor = (long long)requested;
	return NULL;
}

static int serve(occ_db *db, const char *path, const char *database)
{
	struct dsk_reader reader = {0};
	struct task_view tasks = {0};
	struct task_replay replay = {0};
	struct history_view history = { .path = path, .database = database };
	char ids[4][65];
	char sid[OCC_ID_LEN];
	char boot[48];
	occ_session_row row;
	int overview = 0, pin_supported = 0, session_pin_supported = 0;

	snprintf(boot, sizeof(boot), "watch-%ld", (long)getpid());
	for (size_t phase = 0; phase < sizeof(ids) / sizeof(ids[0]); ++phase) {
		aik_json *input = NULL, *result = NULL;
		const char *id, *method, *error = NULL, *description = NULL;
		const aik_json *params;
		int received = dsk_wire_read(PEER_FD, &reader, 10000, &input);

		if (received != DSK_FRAME)
			return received == DSK_EOF ? 0 : 1;
		id = text(input, "id");
		method = text(input, "method");
		params = aik_json_get(input, "params");
		if (!ascii_id(id)) {
			aik_json_free(input);
			return 1;
		}
		uint64_t ordinal;
		const size_t prefix = sizeof(DSK_HISTORY_REQUEST_PREFIX) - 1;

		if (!strncmp(id, DSK_HISTORY_REQUEST_PREFIX, prefix) &&
		    dsk_wire_sequence(id + prefix, &ordinal) && ordinal > history.last_request)
			history.last_request = ordinal;
		strcpy(ids[phase], id);
		for (size_t prev = 0; prev < phase; ++prev)
			if (equal(id, ids[prev]))
				error = "E_BAD_PARAMS";
		if (!method || !*method || aik_json_typeof(params) != AIK_JSON_OBJ ||
		    aik_json_count(input) != 3)
			error = "E_BAD_PARAMS";
		if (error) {
			description = "Invalid request envelope";
		} else if ((phase == 0 && !equal(method, "hello")) ||
			   (phase == 1 && !equal(method, "session.open")) ||
			   (phase >= 2 && !equal(method, "subscribe") &&
			    !(phase == 2 && tasks.limit && equal(method, "task.list")))) {
			error = phase ? "E_UNSUPPORTED" : "E_HELLO_REQUIRED";
			description = "Method unavailable in the current read-only phase";
		} else if (phase == 0) {
			const aik_json *max_line = aik_json_get(params, "max_line");
			const char *lang = text(params, "lang");
			const aik_json *caps = aik_json_get(params, "caps");
			if (!has_version(aik_json_get(params, "versions"))) {
				error = "E_VERSION";
				description = "Only protocol v0 is available";
			} else if (!watch_capability(caps, "sessions") || !watch_capability(caps, "watch-state") ||
			    (!equal(lang, "zh") && !equal(lang, "en")) ||
			    aik_json_count(params) != (max_line ? 4 : 3) ||
			    (max_line && (aik_json_typeof(max_line) != AIK_JSON_INT ||
			     aik_json_int(max_line) < DSK_LINE_LIMIT))) {
				error = "E_UNSUPPORTED";
				description = "Read-only v0 caps and 64 KiB framing are required";
			} else {
				const char *supported = "[\"sessions\",\"watch-state\"]";
				if (watch_capability(caps, "watch-tasks")) {
					tasks.limit = TASK_WINDOW;
					replay.enabled = watch_capability(caps, "task-replay");
					supported = replay.enabled
						? "[\"sessions\",\"watch-state\",\"watch-tasks\",\"task-replay\"]"
						: "[\"sessions\",\"watch-state\",\"watch-tasks\"]";
				}
				history.enabled = watch_capability(caps, "history-page");
				overview = watch_capability(caps, DSK_WORKSPACE_CAP);
				if ((history.enabled || overview) && !setlocale(LC_CTYPE, "C.UTF-8"))
					history.enabled = overview = 0;
				pin_supported = overview && watch_capability(caps, DSK_PIN_CAP);
				session_pin_supported = pin_supported && watch_capability(caps, DSK_SESSION_PIN_CAP);
				aik_json *chosen = aik_json_parse(supported, strlen(supported), NULL, 0);

				if (!chosen || (history.enabled &&
				    push(chosen, aik_json_new_str("history-page"))) ||
				    (overview && push(chosen, aik_json_new_str(DSK_WORKSPACE_CAP))) ||
				    (pin_supported && push(chosen, aik_json_new_str(DSK_PIN_CAP))) ||
				    (session_pin_supported && push(chosen, aik_json_new_str(DSK_SESSION_PIN_CAP)))) {
					aik_json_free(chosen);
					aik_json_free(input);
					return 1;
				}
				result = literal_object("{\"version\":0,"
					"\"max_line\":65536,\"connection\":\"watch\",\"role\":\"headless\","
					"\"base_tier\":\"user\"}");
				if (put(result, "caps", chosen) ||
				    put(result, "uid", aik_json_new_int((long long)getuid())) ||
				    put(result, "boot_id", aik_json_new_str(boot))) {
					aik_json_free(result);
					result = NULL;
				}
			}
		} else if (phase == 1) {
			const char *requested = text(params, "sid");
			if (aik_json_count(params) != 2 || !dsk_wire_session_id(requested) ||
			    !equal(text(params, "mode"), "watch")) {
				error = "E_BAD_PARAMS";
				description = "A real session ID and watch mode are required";
			} else if (replay.enabled && occ_task_activity_head(db, requested, &replay.cursor)) {
				error = "E_STORAGE";
				description = "Task activity is unavailable";
			} else {
				int rc = occ_session_get(db, requested, &row, NULL, 0);
				if (rc != 1) {
					error = rc == 0 ? "E_NOT_FOUND" : "E_STORAGE";
					description = "Session is unavailable";
				} else {
					strcpy(sid, requested);
					result = open_result(&row);
				}
			}
		} else if (equal(method, "task.list")) {
			const aik_json *limit = aik_json_get(params, "limit");
			long long requested = limit ? aik_json_int(limit) : TASK_WINDOW;
			if (!equal(text(params, "sid"), sid) ||
			    aik_json_count(params) != (limit ? 2 : 1) ||
			    (limit && aik_json_typeof(limit) != AIK_JSON_INT) ||
			    requested < 1 || requested > TASK_WINDOW) {
				error = "E_BAD_PARAMS";
				description = "Use the open session and a recent limit from 1 to 50";
			} else {
				tasks.limit = (size_t)requested;
				if (read_task_view(db, sid, &tasks)) {
					error = "E_STORAGE";
					description = "Task list is unavailable";
				} else {
					result = list_result(&tasks, sid);
				}
			}
		} else {
			error = select_cursor(db, sid, database, params, &replay);
			if (error) {
				description = equal(error, "E_EVENT_GAP")
					? "Task history cursor is no longer available"
					: "Cannot subscribe to the requested session or cursor";
			} else {
				char cursor[32];
				snprintf(cursor, sizeof(cursor), "%lld", replay.cursor);
				result = literal_object("{\"sub\":\"watch\",\"seq\":\"0\",\"snapshot_head\":null}");
				if (put(result, "boot_id", aik_json_new_str(boot)) ||
				    (replay.enabled &&
				     (put(result, "task_event_cursor", aik_json_new_str(cursor)) ||
				      put(result, "task_db_id", aik_json_new_str(database))))) {
					aik_json_free(result);
					result = NULL;
				}
			}
		}
		int subscribed = equal(method, "subscribe");
		aik_json_free(input);
		if (error) {
			error_reply(ids[phase], error, description);
			return 1;
		}
		if (!result || reply(ids[phase], "result", result))
			return 1;
		if (subscribed)
			return stream(&reader, db, sid, row.status, &tasks, replay, &history, overview, pin_supported, session_pin_supported);
	}
	return 1;
}

static int authorized_socket(void)
{
	struct sockaddr_storage address;
	struct ucred peer;
	socklen_t length = sizeof(address);
	int type;

	if (getuid() != geteuid() ||
	    getpeername(PEER_FD, (struct sockaddr *)&address, &length) != 0 ||
	    address.ss_family != AF_UNIX)
		return 0;
	length = sizeof(type);
	if (getsockopt(PEER_FD, SOL_SOCKET, SO_TYPE, &type, &length) != 0 ||
	    type != SOCK_STREAM)
		return 0;
	length = sizeof(peer);
	return getsockopt(PEER_FD, SOL_SOCKET, SO_PEERCRED, &peer, &length) == 0 &&
		length == sizeof(peer) && peer.uid == getuid();
}

static int print_latest(occ_db *db)
{
	static const char sql[] =
		"SELECT id FROM occ_session ORDER BY status IN ('active','running') DESC,updated DESC,rowid DESC LIMIT 1";
	sqlite3_stmt *stmt = NULL;
	int rc = 1;

	if (sqlite3_prepare_v2(occ_db_sqlite(db), sql, -1, &stmt, NULL) != SQLITE_OK)
		return rc;
	int result = sqlite3_step(stmt);

	if (result == SQLITE_ROW) {
		const char *sid = (const char *)sqlite3_column_text(stmt, 0);

		if (dsk_wire_session_id(sid) && puts(sid) >= 0 && !fflush(stdout))
			rc = 0;
	} else if (result == SQLITE_DONE) {
		rc = 3;
	}
	sqlite3_finalize(stmt);
	return rc;
}

int main(int argc, char **argv)
{
	struct stat file, opened;
	char error[128], database[DSK_TASK_DB_ID_CAPACITY];
	occ_db *db;
	int rc;

	if (desktop_component_lease("aik-occ-watch")) {
		fputs("Desktop package is changing or unavailable.\n", stderr);
		return 1;
	}
	int latest = argc == 3 && !strcmp(argv[1], "--latest");
	if ((!latest && (argc != 2 || !authorized_socket())) || getuid() != geteuid()) {
		fputs("Usage: aik-occ-watch /absolute/sessions.db (same-user Unix socket on stdin)\n"
		      "       aik-occ-watch --latest /absolute/sessions.db\n", stderr);
		return 2;
	}
	const char *path = argv[latest ? 2 : 1];

	if (path[0] != '/' || lstat(path, &file) || !S_ISREG(file.st_mode) ||
	    file.st_uid != getuid()) {
		fputs("Provide an existing database owned by the current user.\n", stderr);
		return 1;
	}
	db = occ_db_open_readonly(path, error, sizeof(error));
	if (!db) {
		fprintf(stderr, "%s\n", error);
		return 1;
	}
	if (lstat(path, &opened) || opened.st_dev != file.st_dev ||
	    opened.st_ino != file.st_ino) {
		fputs("Database changed while opening.\n", stderr);
		occ_db_close(db);
		return 1;
	}
	snprintf(database, sizeof(database), "%jx:%jx",
		 (uintmax_t)file.st_dev, (uintmax_t)file.st_ino);
	rc = latest ? print_latest(db) : serve(db, path, database);
	occ_db_close(db);
	return rc;
}
