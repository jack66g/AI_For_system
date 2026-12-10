/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "canvas_store.h"
#include "desktop_lang.h"	/* 存储标题的显示点 */
#include "occ_tools/sha256.h"
#include "sqlite3.h"
#include "store/store_json.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define CANVAS_DB "workspaces.db"
#define CANVAS_APP_ID 1095320407

struct canvas_store {
	sqlite3 *db;
	int created;
};

static const char schema[] =
	"CREATE TABLE canvas(id INTEGER PRIMARY KEY,title TEXT NOT NULL,head INTEGER NOT NULL CHECK(head>=1),"
	" FOREIGN KEY(id,head) REFERENCES revision(canvas_id,number) DEFERRABLE INITIALLY DEFERRED);"
	"CREATE TABLE layout(hash TEXT PRIMARY KEY CHECK(length(hash)=64),"
	" body TEXT NOT NULL CHECK(length(CAST(body AS BLOB)) BETWEEN 1 AND 16384)) WITHOUT ROWID;"
	"CREATE TABLE revision(canvas_id INTEGER NOT NULL REFERENCES canvas(id),number INTEGER NOT NULL,"
	" hash TEXT NOT NULL REFERENCES layout(hash),when_ms INTEGER NOT NULL,"
	" origin INTEGER NOT NULL CHECK(origin BETWEEN 0 AND 4), source_id INTEGER NOT NULL,"
	" source_revision INTEGER NOT NULL, PRIMARY KEY(canvas_id,number)) WITHOUT ROWID;"
	"CREATE TABLE settings(one INTEGER PRIMARY KEY CHECK(one=1),last_canvas INTEGER NOT NULL REFERENCES canvas(id));"
	"PRAGMA application_id=1095320407;PRAGMA user_version=1;";

static const char timer_schema[] =
	"CREATE TABLE IF NOT EXISTS timer(canvas_id INTEGER PRIMARY KEY REFERENCES canvas(id),"
	" generation INTEGER NOT NULL CHECK(generation>0), deadline INTEGER NOT NULL CHECK(deadline>=0));"
	"CREATE INDEX IF NOT EXISTS timer_due ON timer(deadline,canvas_id) WHERE deadline>0;";

static const char order_schema[] =
	"CREATE TABLE IF NOT EXISTS canvas_rank(canvas_id INTEGER PRIMARY KEY REFERENCES canvas(id),"
	" position INTEGER NOT NULL CHECK(position>0));";

/* Personal component library. AUTOINCREMENT keeps an ID from returning
 * after its record was deleted. */
static const char component_schema[] =
	"CREATE TABLE IF NOT EXISTS component(id INTEGER PRIMARY KEY AUTOINCREMENT,"
	"name TEXT NOT NULL CHECK(length(CAST(name AS BLOB)) BETWEEN 1 AND 96),"
	"version INTEGER NOT NULL CHECK(version BETWEEN 1 AND 2147483647),"
	"w_cells INTEGER NOT NULL CHECK(w_cells BETWEEN 1 AND 24),"
	"h_cells INTEGER NOT NULL CHECK(h_cells BETWEEN 1 AND 14),"
	"definition TEXT NOT NULL CHECK(length(CAST(definition AS BLOB)) BETWEEN 1 AND 4096),"
	"created_ms INTEGER NOT NULL,updated_ms INTEGER NOT NULL);";

/* The CHECK limits repeat the limits that the code enforces. */
_Static_assert(CANVAS_GRID_COLS == 24 && CANVAS_GRID_ROWS == 14 && CANVAS_NAME == 97 &&
	       CANVAS_COMPONENT_BYTES == 4096, "component_schema repeats the grid and text limits");

#define CANVAS_COMPONENT_COLUMNS "id,name,version,w_cells,h_cells,definition,created_ms,updated_ms"

/* Stored positions only exist for canvases the user rearranged. Older
 * databases and new canvases naturally read in their original ID order. */
#define CANVAS_ORDERED "SELECT c.id,c.title,c.head,COALESCE(r.position,c.id) AS position" \
	" FROM canvas AS c LEFT JOIN canvas_rank AS r ON c.id=r.canvas_id"
#define CANVAS_POSITION "COALESCE((SELECT position FROM canvas_rank WHERE canvas_id=?1),?1)"

/* Additive schema, also usable by workspaces opened with an older shell. */
#define EDGE_KEY_COLUMN "hotkey INTEGER NOT NULL DEFAULT 11 CHECK(hotkey BETWEEN 1 AND 4 OR hotkey=11)"
static const char edge_schema[] =
	"CREATE TABLE IF NOT EXISTS edge_settings(one INTEGER PRIMARY KEY CHECK(one=1),"
	" items INTEGER NOT NULL CHECK(items BETWEEN 0 AND 3)," EDGE_KEY_COLUMN ");"
	"CREATE TABLE IF NOT EXISTS edge_target(one INTEGER PRIMARY KEY CHECK(one=1),"
	" sid TEXT NOT NULL, task_id TEXT NOT NULL);"
	"CREATE TABLE IF NOT EXISTS edge_behavior(one INTEGER PRIMARY KEY CHECK(one=1),"
	" quiet INTEGER NOT NULL CHECK(quiet IN (0,1)));";

static int execute(struct canvas_store *s, const char *sql)
{
	return sqlite3_exec(s->db, sql, NULL, NULL, NULL);
}

static sqlite3_stmt *statement(struct canvas_store *s, const char *sql)
{
	sqlite3_stmt *q = NULL;

	return sqlite3_prepare_v2(s->db, sql, -1, &q, NULL) == SQLITE_OK ? q : NULL;
}

static int done(sqlite3_stmt *q)
{
	int rc = sqlite3_step(q);

	sqlite3_finalize(q);
	return rc == SQLITE_DONE ? 0 : -1;
}

static enum canvas_result finish(struct canvas_store *s, enum canvas_result result)
{
	if (result == CANVAS_OK && execute(s, "COMMIT") == SQLITE_OK)
		return CANVAS_OK;
	execute(s, "ROLLBACK");
	return result == CANVAS_OK ? CANVAS_IO : result;
}

static int64_t number(struct canvas_store *s, const char *sql)
{
	sqlite3_stmt *q = statement(s, sql);
	int64_t value = -1;

	if (q && sqlite3_step(q) == SQLITE_ROW)
		value = sqlite3_column_int64(q, 0);
	sqlite3_finalize(q);
	return value;
}

static int mode_ok(const struct stat *st)
{
	return S_ISREG(st->st_mode) && st->st_uid == geteuid() && st->st_nlink == 1 && !(st->st_mode & 0077);
}

static int check_database(int dir, struct stat *out)
{
	const char *const sidecars[] = { CANVAS_DB "-journal", CANVAS_DB "-wal", CANVAS_DB "-shm" };

	if (fstatat(dir, CANVAS_DB, out, AT_SYMLINK_NOFOLLOW) || !mode_ok(out))
		return 0;
	for (size_t i = 0; i < sizeof(sidecars) / sizeof(sidecars[0]); ++i) {
		struct stat st;

		if (!fstatat(dir, sidecars[i], &st, AT_SYMLINK_NOFOLLOW)) {
			if (!mode_ok(&st))
				return 0;
		} else if (errno != ENOENT) {
			return 0;
		}
	}
	return 1;
}

static int64_t wall_ms(void)
{
	struct timespec now;

	return clock_gettime(CLOCK_REALTIME, &now) ? 0 : (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static int add_revision(struct canvas_store *s, int64_t id, int64_t revision, const char *hash,
		       enum canvas_origin origin, int64_t from_id, int64_t from_rev)
{
	sqlite3_stmt *q = statement(s, "INSERT INTO revision VALUES(?,?,?,?,?,?,?)");

	if (!q)
		return -1;
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, revision);
	sqlite3_bind_text(q, 3, hash, -1, SQLITE_STATIC);
	sqlite3_bind_int64(q, 4, wall_ms());
	sqlite3_bind_int(q, 5, origin);
	sqlite3_bind_int64(q, 6, from_id);
	sqlite3_bind_int64(q, 7, from_rev);
	return done(q);
}

static int put_layout(struct canvas_store *s, const char *body, char hash[65])
{
	struct canvas_layout layout;
	size_t size = strlen(body);
	sqlite3_stmt *q;

	if (canvas_layout_read(body, size, &layout) || occ_sha256_hex(body, size, hash))
		return -1;
	q = statement(s, "INSERT INTO layout VALUES(?,?) ON CONFLICT(hash) DO NOTHING");
	if (!q)
		return -1;
	sqlite3_bind_text(q, 1, hash, -1, SQLITE_STATIC);
	sqlite3_bind_text(q, 2, body, (int)size, SQLITE_STATIC);
	if (done(q))
		return -1;
	q = statement(s, "SELECT body FROM layout WHERE hash=?");
	if (!q)
		return -1;
	sqlite3_bind_text(q, 1, hash, -1, SQLITE_STATIC);
	int match = 0;

	if (sqlite3_step(q) == SQLITE_ROW) {
		const void *stored = sqlite3_column_blob(q, 0);

		match = stored && (size_t)sqlite3_column_bytes(q, 0) == size && !memcmp(stored, body, size);
	}
	sqlite3_finalize(q);
	return match ? 0 : -1;
}

static enum canvas_result fetch_layout(struct canvas_store *s, int64_t id, int64_t revision,
					struct canvas_layout *out, char hash[65], char *body_out, size_t capacity)
{
	sqlite3_stmt *q = statement(s, "SELECT l.hash,l.body FROM canvas c JOIN revision r ON r.canvas_id=c.id"
		" JOIN layout l ON r.hash=l.hash WHERE c.id=? AND r.number=CASE ? WHEN 0 THEN c.head ELSE ? END");
	struct canvas_layout decoded;
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, revision);
	sqlite3_bind_int64(q, 3, revision);
	int rc = sqlite3_step(q);

	if (rc == SQLITE_ROW) {
		const char *expected = (const char *)sqlite3_column_text(q, 0);
		const char *body = (const char *)sqlite3_column_text(q, 1);
		size_t size = (size_t)sqlite3_column_bytes(q, 1);
		char actual[65];

		if (expected && body && size <= CANVAS_LAYOUT_BYTES &&
		    !occ_sha256_hex(body, size, actual) && !strcmp(expected, actual) &&
		    !canvas_layout_read(body, size, out ? out : &decoded)) {
			if (hash)
				strcpy(hash, actual);
			result = CANVAS_OK;
			if (body_out) {
				if (size < capacity)
					memcpy(body_out, body, size + 1);
				else
					result = CANVAS_INVALID;
			}
		}
	} else if (rc == SQLITE_DONE) {
		result = CANVAS_MISSING;
	}
	sqlite3_finalize(q);
	return result;
}

static int settings_set(struct canvas_store *s, int64_t id)
{
	sqlite3_stmt *q = statement(s, "INSERT INTO settings VALUES(1,?)"
		" ON CONFLICT(one) DO UPDATE SET last_canvas=excluded.last_canvas");

	if (!q)
		return -1;
	sqlite3_bind_int64(q, 1, id);
	return done(q);
}

/* 存储默认标题「画布 <id>」的格式：这份 zh 字节同时是表键
 * （build/i18n/strings，键「画布 %」，尾部 % 在这里接 PRId64）和写入点
 * 格式——写入点（create_canvas）恒存中文字节，显示点
 * （canvas_title_display）查同一键；两处共用这一份字面量，中文字面量
 * 多重集才与基线持平（C5）。 */
static const char canvas_title_fmt[] = "画布 %" PRId64;

static int create_canvas(struct canvas_store *s, const char *hash, int64_t from_id, int64_t from_rev,
			 int64_t *id)
{
	sqlite3_stmt *q = statement(s, "INSERT INTO canvas(title,head) VALUES('',1)");
	char title[CANVAS_NAME];

	if (!q || done(q))
		return -1;
	*id = sqlite3_last_insert_rowid(s->db);
	if (*id == 1 && !from_id)
		strcpy(title, "超级画布");
	else
		snprintf(title, sizeof(title), canvas_title_fmt, *id);
	q = statement(s, "UPDATE canvas SET title=? WHERE id=?");
	if (!q)
		return -1;
	sqlite3_bind_text(q, 1, title, -1, SQLITE_STATIC);
	sqlite3_bind_int64(q, 2, *id);
	if (done(q) || add_revision(s, *id, 1, hash, from_id ? CANVAS_COPY : CANVAS_TEMPLATE, from_id, from_rev))
		return -1;
	return settings_set(s, *id);
}

static int initialize_edge_settings(struct canvas_store *s)
{
	if (execute(s, edge_schema) != SQLITE_OK)
		return -1;
	int64_t columns = number(s, "SELECT count(*) FROM pragma_table_info('edge_settings') WHERE name='hotkey'");

	if (columns == 0)
		return execute(s, "ALTER TABLE edge_settings ADD COLUMN " EDGE_KEY_COLUMN);
	return columns == 1 ? 0 : -1;
}

static int initialize(struct canvas_store *s, int empty_file)
{
	int64_t id, app, version;
	char hash[65];

	if (execute(s, "BEGIN IMMEDIATE") != SQLITE_OK)
		return -1;
	app = number(s, "PRAGMA application_id");
	version = number(s, "PRAGMA user_version");
	if (app == CANVAS_APP_ID && version == 1) {
		enum canvas_result result = execute(s, timer_schema) || execute(s, order_schema) ||
			execute(s, component_schema) || initialize_edge_settings(s) ? CANVAS_IO : CANVAS_OK;

		return finish(s, result) != CANVAS_OK;
	}
	if (app || version || !empty_file || number(s, "SELECT count(*) FROM sqlite_schema") ||
	    execute(s, schema) || execute(s, timer_schema) || execute(s, order_schema) || execute(s, component_schema) ||
	    initialize_edge_settings(s) || put_layout(s, canvas_template_body(CANVAS_FACTORY), hash) ||
	    create_canvas(s, hash, 0, 0, &id))
		return finish(s, CANVAS_IO) != CANVAS_OK;
	if (finish(s, CANVAS_OK) != CANVAS_OK)
		return -1;
	s->created = 1;
	return 0;
}

int canvas_store_created(const struct canvas_store *s)
{
	return s && s->created;
}

struct canvas_store *canvas_open(const char *directory)
{
	char canonical[PATH_MAX], path[PATH_MAX];
	struct stat before, after;
	int dir, fd, length;
	struct canvas_store *s = calloc(1, sizeof(*s));

	if (!s)
		return NULL;
	if (!directory || directory[0] != '/' || !realpath(directory, canonical) || strcmp(directory, canonical))
		goto free_store;
	dir = open(directory, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (dir < 0)
		goto free_store;
	if (fstat(dir, &before) || before.st_uid != geteuid() || (before.st_mode & 0777) != 0700)
		goto close_dir;
	fd = openat(dir, CANVAS_DB, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
	if (fd >= 0)
		close(fd);
	else if (errno != EEXIST)
		goto close_dir;
	if (!check_database(dir, &before))
		goto close_dir;
	length = snprintf(path, sizeof(path), "%s/" CANVAS_DB, canonical);
	if (length <= 0 || (size_t)length >= sizeof(path) ||
	    sqlite3_open_v2(path, &s->db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_NOFOLLOW, NULL))
		goto close_dir;
	if (!check_database(dir, &after) || before.st_dev != after.st_dev || before.st_ino != after.st_ino)
		goto close_dir;
	sqlite3_busy_timeout(s->db, 600);
	if (sqlite3_db_config(s->db, SQLITE_DBCONFIG_DEFENSIVE, 1, NULL) ||
	    execute(s, "PRAGMA foreign_keys=ON; PRAGMA trusted_schema=OFF; PRAGMA synchronous=FULL;") ||
	    initialize(s, before.st_size == 0))
		goto close_dir;
	close(dir);
	return s;
close_dir:
	close(dir);
free_store:
	canvas_close(s);
	return NULL;
}

void canvas_close(struct canvas_store *s)
{
	if (s) {
		sqlite3_close(s->db);
		free(s);
	}
}

static int summary_read(sqlite3_stmt *q, struct canvas_summary *row)
{
	const char *title = (const char *)sqlite3_column_text(q, 1);

	if (!canvas_text_valid(title, sizeof(row->title)) ||
	    (size_t)sqlite3_column_bytes(q, 1) != strlen(title))
		return -1;
	row->id = sqlite3_column_int64(q, 0);
	row->revision = sqlite3_column_int64(q, 2);
	strcpy(row->title, title);
	return 0;
}

enum canvas_result canvas_list(struct canvas_store *s, int64_t offset, struct canvas_summary *rows, size_t limit, size_t *count)
{
	sqlite3_stmt *q = statement(s, "SELECT id,title,head FROM (" CANVAS_ORDERED ") ORDER BY position,id LIMIT ? OFFSET ?");
	int rc;

	*count = 0;
	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int64(q, 1, (int64_t)limit);
	sqlite3_bind_int64(q, 2, offset);
	while ((rc = sqlite3_step(q)) == SQLITE_ROW) {
		if (summary_read(q, &rows[*count])) {
			rc = SQLITE_ERROR;
			break;
		}
		++*count;
	}
	sqlite3_finalize(q);
	return rc == SQLITE_DONE ? CANVAS_OK : CANVAS_IO;
}

enum canvas_result canvas_find(struct canvas_store *s, int64_t id, struct canvas_summary *row)
{
	sqlite3_stmt *q = statement(s, "SELECT id,title,head FROM canvas WHERE id=?");
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	int rc = sqlite3_step(q);

	if (rc == SQLITE_DONE)
		result = CANVAS_MISSING;
	else if (rc == SQLITE_ROW && !summary_read(q, row))
		result = CANVAS_OK;
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_current(struct canvas_store *s, int64_t *id)
{
	*id = number(s, "SELECT last_canvas FROM settings WHERE one=1");
	return *id > 0 ? CANVAS_OK : CANVAS_IO;
}

unsigned canvas_edge_items(struct canvas_store *s)
{
	sqlite3_stmt *q = statement(s, "SELECT items FROM edge_settings WHERE one=1");
	unsigned items = 0;

	if (!q)
		return items;
	int rc = sqlite3_step(q);
	if (rc == SQLITE_DONE) {
		items = CANVAS_EDGE_DEFAULT;
	} else if (rc == SQLITE_ROW && sqlite3_column_type(q, 0) == SQLITE_INTEGER) {
		int64_t value = sqlite3_column_int64(q, 0);

		if (value >= 0 && value <= CANVAS_EDGE_DEFAULT)
			items = (unsigned)value;
	}
	sqlite3_finalize(q);
	return items;
}

enum canvas_result canvas_edge_set(struct canvas_store *s, enum canvas_edge_item item, int visible)
{
	if (item != CANVAS_EDGE_TASK && item != CANVAS_EDGE_RECENT)
		return CANVAS_INVALID;
	unsigned mask = CANVAS_EDGE_DEFAULT & ~(unsigned)item;
	unsigned value = visible ? (unsigned)item : 0;
	sqlite3_stmt *q = statement(s, "INSERT INTO edge_settings(one,items) VALUES(1,?1 | ?2)"
		" ON CONFLICT(one) DO UPDATE SET items=(edge_settings.items & ?1) | ?2");

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int(q, 1, (int)mask);
	sqlite3_bind_int(q, 2, (int)value);
	return done(q) ? CANVAS_IO : CANVAS_OK;
}

int canvas_edge_quiet(struct canvas_store *s)
{
	return number(s, "SELECT quiet FROM edge_behavior WHERE one=1") == 1;
}

enum canvas_result canvas_edge_quiet_set(struct canvas_store *s, int quiet)
{
	sqlite3_stmt *q = statement(s, "INSERT INTO edge_behavior(one,quiet) VALUES(1,?1)"
				     " ON CONFLICT(one) DO UPDATE SET quiet=excluded.quiet");

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int(q, 1, !!quiet);
	return done(q) ? CANVAS_IO : CANVAS_OK;
}

static int edge_key_valid(int64_t key)
{
	return (key >= 1 && key <= 4) || key == CANVAS_EDGE_DEFAULT_KEY;
}

unsigned canvas_edge_key(struct canvas_store *s)
{
	int64_t key = number(s, "SELECT hotkey FROM edge_settings WHERE one=1");

	return edge_key_valid(key) ? (unsigned)key : CANVAS_EDGE_DEFAULT_KEY;
}

enum canvas_result canvas_edge_key_set(struct canvas_store *s, unsigned key)
{
	if (!edge_key_valid(key))
		return CANVAS_INVALID;
	sqlite3_stmt *q = statement(s, "INSERT INTO edge_settings(one,items,hotkey) VALUES(1,?1,?2)"
		" ON CONFLICT(one) DO UPDATE SET hotkey=excluded.hotkey");

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int(q, 1, CANVAS_EDGE_DEFAULT);
	sqlite3_bind_int(q, 2, (int)key);
	return done(q) ? CANVAS_IO : CANVAS_OK;
}

static int edge_id(const char *id, const char *prefix)
{
	return id && strnlen(id, CANVAS_EDGE_ID_SIZE) == CANVAS_EDGE_ID_SIZE - 1 &&
	       !strncmp(id, prefix, 4) && strspn(id + 4, "0123456789abcdef") == 32;
}

enum canvas_result canvas_edge_target_get(struct canvas_store *s, struct canvas_edge_target *target)
{
	sqlite3_stmt *q = statement(s, "SELECT sid,task_id FROM edge_target WHERE one=1");
	enum canvas_result result = CANVAS_IO;

	*target = (struct canvas_edge_target){0};
	if (!q)
		return result;
	int rc = sqlite3_step(q);
	if (rc == SQLITE_DONE) {
		result = CANVAS_OK;
	} else if (rc == SQLITE_ROW) {
		const char *sid = (const char *)sqlite3_column_text(q, 0);
		const char *task = (const char *)sqlite3_column_text(q, 1);

		int bytes = sqlite3_column_bytes(q, 1);

		if (sqlite3_column_bytes(q, 0) == CANVAS_EDGE_ID_SIZE - 1 && edge_id(sid, "ses_") &&
		    task && ((bytes == 0 && !*task) ||
			     (bytes == CANVAS_EDGE_ID_SIZE - 1 && edge_id(task, "tsk_")))) {
			strcpy(target->sid, sid);
			strcpy(target->task, task);
			result = CANVAS_OK;
		}
	}
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_edge_target_set(struct canvas_store *s, const struct canvas_edge_target *target)
{
	if (!target)
		return execute(s, "DELETE FROM edge_target WHERE one=1") == SQLITE_OK ? CANVAS_OK : CANVAS_IO;
	if (!edge_id(target->sid, "ses_") || (target->task[0] && !edge_id(target->task, "tsk_")))
		return CANVAS_INVALID;
	sqlite3_stmt *q = statement(s, "INSERT INTO edge_target(one,sid,task_id) VALUES(1,?1,?2)"
		" ON CONFLICT(one) DO UPDATE SET sid=excluded.sid,task_id=excluded.task_id");

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_text(q, 1, target->sid, -1, SQLITE_STATIC);
	sqlite3_bind_text(q, 2, target->task, -1, SQLITE_STATIC);
	return done(q) ? CANVAS_IO : CANVAS_OK;
}

enum canvas_result canvas_position(struct canvas_store *s, int64_t id, int64_t *offset)
{
	sqlite3_stmt *q = statement(s, "SELECT count(*) FROM (" CANVAS_ORDERED ") WHERE position<" CANVAS_POSITION);
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	if (sqlite3_step(q) == SQLITE_ROW) {
		*offset = sqlite3_column_int64(q, 0);
		result = CANVAS_OK;
	}
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_neighbor(struct canvas_store *s, int64_t id, int direction, int64_t *neighbor)
{
	sqlite3_stmt *q = statement(s, direction < 0 ?
		"SELECT id FROM (" CANVAS_ORDERED ") WHERE position<" CANVAS_POSITION " ORDER BY position DESC,id DESC LIMIT 1" :
		"SELECT id FROM (" CANVAS_ORDERED ") WHERE position>" CANVAS_POSITION " ORDER BY position,id LIMIT 1");
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	int rc = sqlite3_step(q);

	if (rc == SQLITE_DONE) {
		result = CANVAS_MISSING;
	} else if (rc == SQLITE_ROW) {
		*neighbor = sqlite3_column_int64(q, 0);
		result = CANVAS_OK;
	}
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_reorder(struct canvas_store *s, int64_t id, int direction)
{
	int64_t neighbor;
	struct canvas_summary row;

	if (id <= 0 || (direction != -1 && direction != 1))
		return CANVAS_INVALID;
	if (execute(s, "BEGIN IMMEDIATE"))
		return CANVAS_IO;
	enum canvas_result result = canvas_find(s, id, &row);

	if (result == CANVAS_OK)
		result = canvas_neighbor(s, id, direction, &neighbor);
	if (result != CANVAS_OK)
		return finish(s, result);
	sqlite3_stmt *q = statement(s, "SELECT " CANVAS_POSITION
		",COALESCE((SELECT position FROM canvas_rank WHERE canvas_id=?2),?2)");

	if (!q)
		return finish(s, CANVAS_IO);
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, neighbor);
	if (sqlite3_step(q) != SQLITE_ROW) {
		sqlite3_finalize(q);
		return finish(s, CANVAS_IO);
	}
	int64_t own = sqlite3_column_int64(q, 0), next = sqlite3_column_int64(q, 1);

	sqlite3_finalize(q);
	q = statement(s, "INSERT INTO canvas_rank(canvas_id,position) VALUES(?1,?2),(?3,?4)"
		      " ON CONFLICT(canvas_id) DO UPDATE SET position=excluded.position");
	if (!q)
		return finish(s, CANVAS_IO);
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, next);
	sqlite3_bind_int64(q, 3, neighbor);
	sqlite3_bind_int64(q, 4, own);
	return finish(s, done(q) ? CANVAS_IO : CANVAS_OK);
}

enum canvas_result canvas_select(struct canvas_store *s, int64_t id)
{
	return settings_set(s, id) ? CANVAS_IO : CANVAS_OK;
}

enum canvas_result canvas_create(struct canvas_store *s, int64_t source_id, int64_t revision, int64_t *id)
{
	char hash[65];
	struct canvas_summary source;
	enum canvas_result result = CANVAS_IO;

	if (source_id < 0 || revision < 0 || (!source_id && revision))
		return CANVAS_INVALID;
	if (execute(s, "BEGIN IMMEDIATE"))
		return result;
	if (source_id) {
		result = canvas_find(s, source_id, &source);
		if (result != CANVAS_OK)
			return finish(s, result);
		if (!revision)
			revision = source.revision;
		result = fetch_layout(s, source_id, revision, NULL, hash, NULL, 0);
		if (result != CANVAS_OK)
			return finish(s, result);
	} else if (put_layout(s, canvas_template_body(CANVAS_FACTORY), hash)) {
		return finish(s, CANVAS_IO);
	}
	return finish(s, create_canvas(s, hash, source_id, revision, id) ? CANVAS_IO : CANVAS_OK);
}

enum canvas_result canvas_rename(struct canvas_store *s, int64_t id, const char *title)
{
	if (!canvas_text_valid(title, CANVAS_NAME))
		return CANVAS_INVALID;
	sqlite3_stmt *q = statement(s, "UPDATE canvas SET title=? WHERE id=?");

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_text(q, 1, title, -1, SQLITE_STATIC);
	sqlite3_bind_int64(q, 2, id);
	if (done(q))
		return CANVAS_IO;
	return sqlite3_changes(s->db) == 1 ? CANVAS_OK : CANVAS_MISSING;
}

enum canvas_result canvas_load(struct canvas_store *s, int64_t id, int64_t revision, struct canvas_layout *out)
{
	return fetch_layout(s, id, revision, out, NULL, NULL, 0);
}

enum canvas_result canvas_copy_body(struct canvas_store *s, int64_t id, int64_t revision, char *body, size_t capacity)
{
	return fetch_layout(s, id, revision, NULL, NULL, body, capacity);
}

enum canvas_result canvas_history(struct canvas_store *s, int64_t id, int64_t offset,
				  struct canvas_revision *rows, size_t limit, size_t *count)
{
	sqlite3_stmt *q = statement(s, "SELECT number,when_ms,origin,source_id,source_revision FROM revision"
		" WHERE canvas_id=? ORDER BY number DESC LIMIT ? OFFSET ?");
	int rc;

	*count = 0;
	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, (int64_t)limit);
	sqlite3_bind_int64(q, 3, offset);
	while ((rc = sqlite3_step(q)) == SQLITE_ROW) {
		rows[(*count)++] = (struct canvas_revision){
			.number = sqlite3_column_int64(q, 0), .when_ms = sqlite3_column_int64(q, 1),
			.origin = sqlite3_column_int(q, 2), .source_id = sqlite3_column_int64(q, 3),
			.source_revision = sqlite3_column_int64(q, 4),
		};
	}
	sqlite3_finalize(q);
	return rc == SQLITE_DONE ? CANVAS_OK : CANVAS_IO;
}

static enum canvas_result change_head(struct canvas_store *s, int64_t id, int64_t expected,
				     int64_t target, enum canvas_origin origin, const char *body)
{
	struct canvas_summary row;
	char current[65], next[65];
	enum canvas_result result;

	if (execute(s, "BEGIN IMMEDIATE"))
		return CANVAS_IO;
	result = canvas_find(s, id, &row);
	if (result != CANVAS_OK)
		return finish(s, result);
	if (row.revision != expected)
		return finish(s, CANVAS_STALE);
	if (expected >= 2147483647)
		return finish(s, CANVAS_INVALID);
	result = fetch_layout(s, id, expected, NULL, current, NULL, 0);
	if (result != CANVAS_OK)
		return finish(s, result);
	if (target) {
		result = fetch_layout(s, id, target, NULL, next, NULL, 0);
		if (result != CANVAS_OK)
			return finish(s, result);
	} else if (put_layout(s, body, next)) {
		return finish(s, CANVAS_IO);
	}
	if (!strcmp(current, next))
		return finish(s, CANVAS_UNCHANGED);
	if (add_revision(s, id, expected + 1, next, origin, target ? id : 0, target))
		return finish(s, CANVAS_IO);
	sqlite3_stmt *q = statement(s, "UPDATE canvas SET head=? WHERE id=?");

	if (!q)
		return finish(s, CANVAS_IO);
	sqlite3_bind_int64(q, 1, expected + 1);
	sqlite3_bind_int64(q, 2, id);
	return finish(s, done(q) ? CANVAS_IO : CANVAS_OK);
}

enum canvas_result canvas_apply(struct canvas_store *s, int64_t id, int64_t expected, const char *body)
{
	struct canvas_layout layout;

	if (!body || canvas_layout_read(body, strlen(body), &layout))
		return CANVAS_INVALID;
	return change_head(s, id, expected, 0, CANVAS_APPLY, body);
}

enum canvas_result canvas_restore(struct canvas_store *s, int64_t id, int64_t expected, int64_t revision)
{
	return revision > 0 ? change_head(s, id, expected, revision, CANVAS_RESTORE, NULL) : CANVAS_INVALID;
}

enum canvas_result canvas_reset(struct canvas_store *s, int64_t id, int64_t expected)
{
	return change_head(s, id, expected, 0, CANVAS_RESET, canvas_template_body(CANVAS_FACTORY));
}

enum canvas_result canvas_timer_get(struct canvas_store *s, int64_t id, struct canvas_timer *out)
{
	sqlite3_stmt *q = statement(s, "SELECT coalesce(t.generation,0),coalesce(t.deadline,0)"
				    " FROM canvas c LEFT JOIN timer t ON t.canvas_id=c.id WHERE c.id=?");
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	int rc = sqlite3_step(q);

	if (rc == SQLITE_ROW) {
		*out = (struct canvas_timer){ sqlite3_column_int64(q, 0), sqlite3_column_int64(q, 1) };
		result = CANVAS_OK;
	} else if (rc == SQLITE_DONE) {
		result = CANVAS_MISSING;
	}
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_timer_set(struct canvas_store *s, int64_t id, int64_t revision,
				   int64_t generation, int64_t deadline)
{
	struct canvas_summary row;
	struct canvas_layout layout;
	struct canvas_timer current;
	enum canvas_result result;
	time_t now = time(NULL);

	if (deadline && (now < 0 || deadline <= (int64_t)now || deadline - (int64_t)now > 48 * 3600))
		return CANVAS_INVALID;
	if (execute(s, "BEGIN IMMEDIATE"))
		return CANVAS_IO;
	result = canvas_find(s, id, &row);
	if (result != CANVAS_OK)
		return finish(s, result);
	if (row.revision != revision)
		return finish(s, CANVAS_STALE);
	result = canvas_load(s, id, revision, &layout);
	if (result != CANVAS_OK)
		return finish(s, result);
	/* A hidden card's reminder can be cleared from the component panel. */
	if (deadline && !canvas_layout_has_timer(&layout))
		return finish(s, CANVAS_INVALID);
	result = canvas_timer_get(s, id, &current);
	if (result != CANVAS_OK)
		return finish(s, result);
	if (current.generation != generation)
		return finish(s, CANVAS_STALE);
	if (current.deadline == deadline)
		return finish(s, CANVAS_UNCHANGED);
	if (generation == INT64_MAX)
		return finish(s, CANVAS_INVALID);
	sqlite3_stmt *q = statement(s, "INSERT INTO timer VALUES(?,?,?) ON CONFLICT(canvas_id)"
				    " DO UPDATE SET generation=excluded.generation,deadline=excluded.deadline");

	if (!q)
		return finish(s, CANVAS_IO);
	sqlite3_bind_int64(q, 1, id);
	sqlite3_bind_int64(q, 2, generation + 1);
	sqlite3_bind_int64(q, 3, deadline);
	return finish(s, done(q) ? CANVAS_IO : CANVAS_OK);
}

enum canvas_result canvas_reminder_count(struct canvas_store *s, int64_t now, int64_t *total)
{
	sqlite3_stmt *q = statement(s, "SELECT count(*) FROM timer WHERE deadline>0 AND deadline<=?");
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, now);
	if (sqlite3_step(q) == SQLITE_ROW) {
		*total = sqlite3_column_int64(q, 0);
		result = CANVAS_OK;
	}
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_reminder_list(struct canvas_store *s, int64_t now, int64_t offset,
				       struct canvas_reminder *rows, size_t limit, size_t *count)
{
	*count = 0;
	if (offset < 0 || limit > INT64_MAX)
		return CANVAS_INVALID;
	sqlite3_stmt *q = statement(s, "SELECT t.canvas_id,t.generation,t.deadline,c.title"
				    " FROM timer t JOIN canvas c ON c.id=t.canvas_id WHERE t.deadline>0"
				    " AND t.deadline<=? ORDER BY t.deadline,t.canvas_id LIMIT ? OFFSET ?");
	int rc;

	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int64(q, 1, now);
	sqlite3_bind_int64(q, 2, (int64_t)limit);
	sqlite3_bind_int64(q, 3, offset);
	while ((rc = sqlite3_step(q)) == SQLITE_ROW) {
		struct canvas_reminder *row = &rows[(*count)++];
		const unsigned char *title = sqlite3_column_text(q, 3);

		*row = (struct canvas_reminder){
			.id = sqlite3_column_int64(q, 0), .generation = sqlite3_column_int64(q, 1),
			.deadline = sqlite3_column_int64(q, 2),
		};
		snprintf(row->title, sizeof(row->title), "%s", title ? (const char *)title : "");
	}
	sqlite3_finalize(q);
	return rc == SQLITE_DONE ? CANVAS_OK : CANVAS_IO;
}

enum canvas_result canvas_reminder_open(struct canvas_store *s, const struct canvas_reminder *notice,
				       struct canvas_summary *row, struct canvas_layout *layout)
{
	struct canvas_timer current;
	enum canvas_result result;

	if (execute(s, "BEGIN IMMEDIATE"))
		return CANVAS_IO;
	result = canvas_timer_get(s, notice->id, &current);
	if (result != CANVAS_OK)
		return finish(s, result);
	if (!current.deadline || current.deadline > (int64_t)time(NULL) ||
	    current.generation != notice->generation || current.deadline != notice->deadline)
		return finish(s, CANVAS_STALE);
	result = canvas_find(s, notice->id, row);
	if (result == CANVAS_OK)
		result = canvas_load(s, row->id, row->revision, layout);
	if (result == CANVAS_OK && settings_set(s, row->id))
		result = CANVAS_IO;
	return finish(s, result);
}

/* Checks that definition is one JSON object and writes its compact form. The
 * compact form has to parse again: a stored definition that the reader
 * rejects would make the whole library unreadable. */
static int definition_compact(const char *definition, char out[CANVAS_COMPONENT_BYTES + 1])
{
	aik_json *root, *again;
	char *compact = NULL;
	size_t size = 0;
	int failed = -1;

	if (!definition || strlen(definition) > CANVAS_COMPONENT_BYTES)
		return -1;
	root = aik_json_parse_strict_object(definition, strlen(definition), NULL, 0);
	if (root && aik_json_count(root) && !aik_json_dump(root, &compact, &size) &&
	    size <= CANVAS_COMPONENT_BYTES) {
		again = aik_json_parse_strict_object(compact, size, NULL, 0);
		if (again) {
			memcpy(out, compact, size + 1);
			failed = 0;
		}
		aik_json_free(again);
	}
	free(compact);
	aik_json_free(root);
	return failed;
}

static int component_read(sqlite3_stmt *q, struct canvas_component *row)
{
	const char *name = (const char *)sqlite3_column_text(q, 1);
	const char *stored = (const char *)sqlite3_column_text(q, 5);
	char definition[CANVAS_COMPONENT_BYTES + 1];

	if (!canvas_text_valid(name, sizeof(row->name)) ||
	    (size_t)sqlite3_column_bytes(q, 1) != strlen(name) ||
	    !stored || (size_t)sqlite3_column_bytes(q, 5) != strlen(stored) ||
	    definition_compact(stored, definition))
		return -1;
	row->id = sqlite3_column_int64(q, 0);
	strcpy(row->name, name);
	row->version = sqlite3_column_int64(q, 2);
	row->w_cells = sqlite3_column_int(q, 3);
	row->h_cells = sqlite3_column_int(q, 4);
	strcpy(row->definition, definition);
	row->created_ms = sqlite3_column_int64(q, 6);
	row->updated_ms = sqlite3_column_int64(q, 7);
	return 0;
}

static enum canvas_result component_fetch(struct canvas_store *s, int64_t id, struct canvas_component *out)
{
	sqlite3_stmt *q = statement(s, "SELECT " CANVAS_COMPONENT_COLUMNS " FROM component WHERE id=?");
	enum canvas_result result = CANVAS_IO;

	if (!q)
		return result;
	sqlite3_bind_int64(q, 1, id);
	int rc = sqlite3_step(q);

	if (rc == SQLITE_DONE)
		result = CANVAS_MISSING;
	else if (rc == SQLITE_ROW && !component_read(q, out))
		result = CANVAS_OK;
	sqlite3_finalize(q);
	return result;
}

enum canvas_result canvas_store_save_component(struct canvas_store *s, const struct canvas_component *component,
					       struct canvas_component *saved)
{
	struct canvas_component current;
	char definition[CANVAS_COMPONENT_BYTES + 1];
	enum canvas_result result = CANVAS_IO;
	sqlite3_stmt *q;
	int64_t id, now = wall_ms();

	if (!component || component->id < 0 ||
	    !canvas_text_valid(component->name, sizeof(component->name)) ||
	    component->w_cells < 1 || component->w_cells > CANVAS_GRID_COLS ||
	    component->h_cells < 1 || component->h_cells > CANVAS_GRID_ROWS ||
	    definition_compact(component->definition, definition))
		return CANVAS_INVALID;
	if (execute(s, "BEGIN IMMEDIATE"))
		return result;
	id = component->id;
	if (id) {
		result = component_fetch(s, id, &current);
		if (result != CANVAS_OK)
			return finish(s, result);
		if (current.version != component->version)
			return finish(s, CANVAS_STALE);
		if (!strcmp(current.name, component->name) && current.w_cells == component->w_cells &&
		    current.h_cells == component->h_cells && !strcmp(current.definition, definition)) {
			if (saved)
				*saved = current;
			return finish(s, CANVAS_UNCHANGED);
		}
		if (current.version >= 2147483647)
			return finish(s, CANVAS_INVALID);
		q = statement(s, "UPDATE component SET name=?1,version=version+1,w_cells=?2,h_cells=?3,definition=?4,"
				"updated_ms=?5 WHERE id=?6");
	} else {
		q = statement(s, "INSERT INTO component(name,version,w_cells,h_cells,definition,created_ms,updated_ms)"
				" VALUES(?1,1,?2,?3,?4,?5,?5)");
	}
	if (!q)
		return finish(s, CANVAS_IO);
	sqlite3_bind_text(q, 1, component->name, -1, SQLITE_STATIC);
	sqlite3_bind_int(q, 2, component->w_cells);
	sqlite3_bind_int(q, 3, component->h_cells);
	sqlite3_bind_text(q, 4, definition, -1, SQLITE_STATIC);
	sqlite3_bind_int64(q, 5, now);
	if (component->id)
		sqlite3_bind_int64(q, 6, component->id);
	if (done(q))
		return finish(s, CANVAS_IO);
	if (!component->id)
		id = sqlite3_last_insert_rowid(s->db);
	result = saved ? component_fetch(s, id, saved) : CANVAS_OK;
	return finish(s, result);
}

/* Reads one record. */
enum canvas_result canvas_store_find_component(struct canvas_store *s, int64_t id, struct canvas_component *out)
{
	return (id < 1 || !out) ? CANVAS_INVALID : component_fetch(s, id, out);
}

enum canvas_result canvas_store_list_components(struct canvas_store *s, int64_t offset,
						struct canvas_component *rows, size_t limit, size_t *count)
{
	sqlite3_stmt *q;
	int rc;

	*count = 0;
	if (!rows || offset < 0 || limit > INT64_MAX)
		return CANVAS_INVALID;
	q = statement(s, "SELECT " CANVAS_COMPONENT_COLUMNS " FROM component ORDER BY id LIMIT ? OFFSET ?");
	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int64(q, 1, (int64_t)limit);
	sqlite3_bind_int64(q, 2, offset);
	while ((rc = sqlite3_step(q)) == SQLITE_ROW) {
		if (component_read(q, &rows[*count])) {
			rc = SQLITE_ERROR;
			break;
		}
		++*count;
	}
	sqlite3_finalize(q);
	if (rc != SQLITE_DONE) {
		*count = 0;
		return CANVAS_IO;
	}
	return CANVAS_OK;
}

/* 显示点：把存储的画布标题翻译成界面语言。写入点恒存中文字
 * 节（超级画布 / canvas_title_fmt，见 create_canvas），这里只管显示：
 * 存储值恰为默认样式「画布 <十进制数字>」时，用表键（zh 档
 * 「画布 %」/en 档「Canvas %」）去掉尾 % 的前缀拼上原样的数字尾巴；
 * 否则交 desktop_lang_display 精确查表（用户改名、AI 起名查不到，
 * 原样显示）。键与前缀都从共用的 canvas_title_fmt 现算，不再添
 * 第二份字面量。 */
void canvas_title_display(const char *stored, char *buf, size_t capacity)
{
	const char *percent = strrchr(canvas_title_fmt, '%');
	const char *translated;
	char key[16];
	size_t head, rest, i;

	if (!capacity)
		return;
	buf[0] = 0;
	if (!stored || !percent)
		return;
	head = (size_t)(percent - canvas_title_fmt);
	if (head + 2 >= sizeof(key))
		return;
	memcpy(key, canvas_title_fmt, head + 1);	/* 键含尾 %：表键「画布 %」 */
	key[head + 1] = 0;
	translated = desktop_lang_display(key);	/* zh 档恒等；en 档查表 */
	if (strncmp(stored, canvas_title_fmt, head))
		goto fallback;
	rest = strlen(stored) - head;
	if (!rest)
		goto fallback;
	for (i = 0; i < rest; ++i)
		if (stored[head + i] < '0' || stored[head + i] > '9')
			goto fallback;
	if (translated && *translated && translated[strlen(translated) - 1] == '%') {
		snprintf(buf, capacity, "%.*s%s", (int)strlen(translated) - 1, translated,
			 stored + head);
		return;
	}
fallback:
	snprintf(buf, capacity, "%s", desktop_lang_display(stored));
}

enum canvas_result canvas_store_delete_component(struct canvas_store *s, int64_t id)
{
	sqlite3_stmt *q;

	if (id < 1)
		return CANVAS_INVALID;
	q = statement(s, "DELETE FROM component WHERE id=?");
	if (!q)
		return CANVAS_IO;
	sqlite3_bind_int64(q, 1, id);
	if (done(q))
		return CANVAS_IO;
	return sqlite3_changes(s->db) == 1 ? CANVAS_OK : CANVAS_MISSING;
}
