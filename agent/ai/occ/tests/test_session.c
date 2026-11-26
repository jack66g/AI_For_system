/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_session.c - occ_core/session 单测（T9a3）
 *
 * 覆盖：DB open/schema、会话 CRUD、消息落库/读回、五项 usage 列、
 * tokens_total 累计、标题 UTF-8 截断、**崩溃安全事务回滚注入**
 * （fault bit0/1：INSERT 后 COMMIT 前失败 → 库无半条、状态不脏）、
 * 级联删除。库文件用 mkdtemp 临时目录，结束清理。
 *
 * schema 外部验证：测试另开 sqlite3 连接（独立观察者）直查
 * sqlite_master/PRAGMA——证明 occ_db_open 的产物对任何标准工具可见。
 *
 * B2（T9B2 §8-4 → 波次 B）：写锁竞态钉——另一连接持 RESERVED 时
 * occ 单语句写（set_status）必须经 IMMEDIATE+busy_timeout 等待后
 * 成功（修前 deferred 隐式写升级瞬时 SQLITE_BUSY，不进 busy
 * handler）。多进程面由 tests/bllm_conc_drill.sh 压测钉。
 *
 * O-12：occ_session_delete——delete-new（删后 get=0）、delete-cascade
 * （消息/toolcall/window/revert 行 SQL COUNT 全归零）、delete-nonexist
 * （-1+「不存在」）、delete-current-active（list 不再列出）、transcript
 * 文件删除（OCC_SESSIONS_DIR 注入 tmpdir 子目录实测）。
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <sqlite3.h>

#include "occ_core/occ_session.h"

static int n_fail;
static int n_ok;

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("ok %s\n", name); } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static int history_seed(occ_db *db, const char *sid)
{
	static const char sql[] =
		"WITH RECURSIVE n(i) AS (VALUES(1) UNION ALL SELECT i+1 FROM n WHERE i<301)"
		" INSERT INTO occ_message(id,session_id,role,content_json,created,reverted)"
		" SELECT printf('fixture-%03d',i),?1,"
		" CASE WHEN i%11=0 THEN 'system' WHEN i%7=0 THEN 'tool'"
		" WHEN i%2=0 THEN 'user' ELSE 'assistant' END,"
		" '[{\"type\":\"text\",\"text\":\"历史正文\"}]',"
		" CASE WHEN i<=201 THEN 4000 ELSE 3000 END,i%13=0 FROM n";
	sqlite3_stmt *st = NULL;
	sqlite3 *handle = occ_db_sqlite(db);
	int rc = sqlite3_prepare_v2(handle, sql, -1, &st, NULL);

	if (rc == SQLITE_OK)
		rc = sqlite3_bind_text(st, 1, sid, -1, SQLITE_STATIC);
	if (rc == SQLITE_OK)
		rc = sqlite3_step(st);
	sqlite3_finalize(st);
	return rc == SQLITE_DONE;
}

static void test_history_pages(occ_db *db, const char *path)
{
	char err[256];
	occ_session_row session, empty;
	occ_history_cursor start, next;
	occ_history_page page;
	occ_db *reader;
	long long head;
	size_t pages = 0, records = 0;
	int expected = 301, ordered = 1;
	int status, reverted = 0;

	if (occ_session_create(db, "m", &session, err, sizeof(err)) ||
	    occ_session_create(db, "m", &empty, err, sizeof(err)) ||
	    !history_seed(db, session.id)) {
		OK(0, "history-seed-v4");
		return;
	}
	OK(1, "history-seed-v4");
	reader = occ_db_open_readonly(path, err, sizeof(err));
	OK(reader != NULL, "history-readonly");
	if (!reader)
		return;

	OK(occ_history_read_page(reader, "ses_missing_history", NULL, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_NOT_FOUND &&
	   !page.rows, "history-missing-session");
	OK(occ_history_read_page(reader, empty.id, NULL, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK &&
	   page.count == 0 && page.snapshot_head == 0 && !page.has_more,
	   "history-empty-session");
	occ_history_page_free(&page);
	OK(occ_history_read_page(reader, session.id, NULL, OCC_HISTORY_MAX_PAGE + 1, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_ERROR &&
	   !page.rows, "history-limit");
	status = occ_history_read_page(reader, session.id, NULL, 17, 0,
				       &page, err, sizeof(err));
	OK(status == OCC_HISTORY_OK && page.count == 17 && page.has_more,
	   "history-first-page");
	if (status != OCC_HISTORY_OK || !page.has_more) {
		occ_history_page_free(&page);
		occ_db_close(reader);
		return;
	}
	start = page.next;
	head = page.snapshot_head;
	OK(occ_msg_add_user(db, session.id, "后来提交", NULL, 0, err, sizeof(err)) == 0,
	   "history-append-between-pages");

	while (status == OCC_HISTORY_OK && pages < 30) {
		if (page.snapshot_head != head)
			ordered = 0;
		for (size_t i = page.count; i > 0; --i) {
			char id[OCC_ID_LEN];
			occ_msg_row *row = &page.rows[i - 1];

			while (expected > 0 &&
			       (expected % 7 == 0 || expected % 11 == 0 || expected % 13 == 0))
				--expected;
			snprintf(id, sizeof(id), "fixture-%03d", expected--);
			if (strcmp(row->id, id) || row->reverted ||
			    !row->text || strcmp(row->text, "历史正文"))
				ordered = 0;
			++records;
		}
		++pages;
		next = page.next;
		occ_history_page_free(&page);
		if (!next.before)
			break;
		status = occ_history_read_page(reader, session.id, &next, 17, 0,
					       &page, err, sizeof(err));
	}
	OK(status == OCC_HISTORY_OK && pages > 10 && pages < 30 &&
	   records > 200 && expected == 0 && ordered,
	   "history-pages-fixed-head-insertion-order-no-gaps");
	occ_history_page_free(&page);

	OK(occ_history_read_page(reader, empty.id, &start, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-foreign-cursor");
	OK(occ_history_read_page(reader, session.id, &start, 17, 1,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE,
	   "history-filter-bound-to-cursor");
	OK(occ_history_read_page(reader, session.id, NULL, 2, 1,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK &&
	   page.count == 2 && page.snapshot_head > head &&
	   page.rows[1].text && !strcmp(page.rows[1].text, "后来提交"),
	   "history-new-head-sees-append");
	occ_history_page_free(&page);

	OK(occ_history_read_page(reader, session.id, NULL, 30, 1,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK,
	   "history-include-reverted");
	for (size_t i = 0; i < page.count; ++i)
		reverted += page.rows[i].reverted;
	OK(reverted > 0, "history-optional-reverted-visible");
	occ_history_page_free(&page);

	OK(occ_revert_put(db, session.id, "fixture-001", "fixture-undo-stage",
			  NULL, NULL, NULL, err, sizeof(err)) == 0,
	   "history-persist-undo-marker");
	OK(occ_history_read_page(reader, session.id, &start, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-undo-stale");
	OK(occ_history_read_page(reader, session.id, NULL, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK && page.has_more,
	   "history-reopen-after-undo");
	next = page.next;
	occ_history_page_free(&page);
	OK(occ_revert_clear(db, session.id, err, sizeof(err)) == 0 &&
	   occ_history_read_page(reader, session.id, &next, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-redo-stale");
	OK(occ_msg_delete(db, start.before_id, err, sizeof(err)) == 0 &&
	   occ_history_read_page(reader, session.id, &start, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-deleted-anchor-stale");
	OK(occ_history_read_page(reader, session.id, NULL, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK && page.has_more,
	   "history-reopen-after-anchor-delete");
	next = page.next;
	occ_history_page_free(&page);
	/* Delete the latest row and write a normal message. SQLite reuses the
	 * last rowid, so position alone must fail to identify the old snapshot. */
	OK(occ_msg_delete(db, next.head_id, err, sizeof(err)) == 0 &&
	   occ_msg_add_user(db, session.id, "替换尾条", NULL, 0, err, sizeof(err)) == 0,
	   "history-replace-latest");
	OK(occ_history_read_page(reader, session.id, NULL, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_OK &&
	   page.has_more && page.snapshot_head == next.head &&
	   strcmp(page.next.head_id, next.head_id),
	   "history-rowid-reused-with-new-message-id");
	start = page.next;
	occ_history_page_free(&page);
	OK(occ_history_read_page(reader, session.id, &next, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-reused-rowid-stale");
	OK(occ_session_delete(db, session.id, err, sizeof(err)) == 0 &&
	   occ_history_read_page(reader, session.id, &start, 17, 0,
				 &page, err, sizeof(err)) == OCC_HISTORY_STALE &&
	   !page.rows, "history-deleted-session-stale");
	occ_history_page_free(&page);
	occ_db_close(reader);
}

static char tmpdir[128];

/* ---- B2 写锁竞态钉 ---- */
static const char *g_b2_path;
static volatile int g_b2_held;

/* ms 睡（nanosleep——POSIX.1-2008 无 usleep 严格面） */
static void b2_msleep(int ms)
{
	struct timespec ts;

	ts.tv_sec = 0;
	ts.tv_nsec = (long)ms * 1000 * 1000;
	nanosleep(&ts, NULL);
}

/* 独立连接持 RESERVED（BEGIN IMMEDIATE+UPDATE 未提交）150ms 后释放 */
static void *b2_hold_reserved_thread(void *unused)
{
	sqlite3 *h = NULL;
	char sql[128];

	(void)unused;
	if (sqlite3_open_v2(g_b2_path, &h, SQLITE_OPEN_READWRITE, NULL)
	    != SQLITE_OK) {
		if (h)
			sqlite3_close(h);
		return NULL;
	}
	sqlite3_exec(h, "PRAGMA busy_timeout=2000;", NULL, NULL, NULL);
	snprintf(sql, sizeof(sql),
		 "BEGIN IMMEDIATE; UPDATE occ_session SET title='b2hold'"
		 " WHERE rowid=1;");
	if (sqlite3_exec(h, sql, NULL, NULL, NULL) == SQLITE_OK)
		g_b2_held = 1;
	b2_msleep(150);
	sqlite3_exec(h, "COMMIT;", NULL, NULL, NULL);
	sqlite3_close(h);
	return NULL;
}

/* 完整 UTF-8 序列校验（leading→continuation 链；孤立续字节=非法） */
static int utf8_valid(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;
	int need = 0;

	if (!s)
		return 0;
	while (*p) {
		if (need) {
			if ((*p & 0xC0) != 0x80)
				return 0;
			need--;
		} else if (*p < 0x80) {
			/* ASCII */
		} else if ((*p & 0xE0) == 0xC0) {
			need = 1;
		} else if ((*p & 0xF0) == 0xE0) {
			need = 2;
		} else if ((*p & 0xF8) == 0xF0) {
			need = 3;
		} else {
			return 0;	/* 孤立续字节/非法 leading */
		}
		p++;
	}
	return need == 0;		/* 截断的多字节尾巴=非法 */
}

static occ_db *g_db;

/* 独立连接查表存在性（外部观察者视角） */
static int table_exists(const char *name)
{
	sqlite3 *h;
	char path[256];
	char sql[128];
	sqlite3_stmt *st;
	int found = 0;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return 0;
	snprintf(sql, sizeof(sql),
		 "SELECT 1 FROM sqlite_master WHERE type='table' AND name='%s'",
		 name);
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK) {
		if (sqlite3_step(st) == SQLITE_ROW)
			found = 1;
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return found;
}

/* b2：列存在性（PRAGMA table_info；表/列名为测试内固定字面量） */
static int col_exists(const char *table, const char *col)
{
	sqlite3 *h;
	char path[256];
	char sql[160];
	sqlite3_stmt *st;
	int found = 0;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return 0;
	snprintf(sql, sizeof(sql), "PRAGMA table_info(%s)", table);
	if (sqlite3_prepare_v2(h, sql, -1, &st, NULL) == SQLITE_OK) {
		while (sqlite3_step(st) == SQLITE_ROW) {
			const unsigned char *name = sqlite3_column_text(st, 1);

			if (name && !strcmp((const char *)name, col)) {
				found = 1;
				break;
			}
		}
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return found;
}

static int user_version(void)
{
	sqlite3 *h;
	char path[256];
	sqlite3_stmt *st;
	int v = -1;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, "PRAGMA user_version", -1, &st, NULL) ==
	    SQLITE_OK) {
		if (sqlite3_step(st) == SQLITE_ROW)
			v = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return v;
}

static int count_msgs(const char *sid)
{
	sqlite3 *h;
	char path[256];
	sqlite3_stmt *st;
	int n = -1;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, "SELECT COUNT(*) FROM occ_message WHERE"
				 " session_id=?1", -1, &st, NULL) == SQLITE_OK) {
		sqlite3_bind_text(st, 1, sid, -1, SQLITE_TRANSIENT);
		if (sqlite3_step(st) == SQLITE_ROW)
			n = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return n;
}

/* O-12：独立连接计数（occ_toolcall 无 session_id 列——JOIN occ_message；
 * occ_window 直查。计数从 SQL COUNT 解析器出，不经 occ API 视图） */
static int count_toolcalls(const char *sid)
{
	sqlite3 *h;
	char path[256];
	sqlite3_stmt *st;
	int n = -1;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, "SELECT COUNT(*) FROM occ_toolcall t"
				 " JOIN occ_message m ON m.id=t.message_id"
				 " WHERE m.session_id=?1", -1, &st,
			       NULL) == SQLITE_OK) {
		sqlite3_bind_text(st, 1, sid, -1, SQLITE_TRANSIENT);
		if (sqlite3_step(st) == SQLITE_ROW)
			n = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return n;
}

static int count_windows(const char *sid)
{
	sqlite3 *h;
	char path[256];
	sqlite3_stmt *st;
	int n = -1;

	snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
	if (sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
		return -1;
	if (sqlite3_prepare_v2(h, "SELECT COUNT(*) FROM occ_window WHERE"
				 " session_id=?1", -1, &st, NULL) == SQLITE_OK) {
		sqlite3_bind_text(st, 1, sid, -1, SQLITE_TRANSIENT);
		if (sqlite3_step(st) == SQLITE_ROW)
			n = sqlite3_column_int(st, 0);
		sqlite3_finalize(st);
	}
	sqlite3_close(h);
	return n;
}

int main(void)
{
	char err[256] = "";
	char dbpath[256];
	occ_session_row s, s2;
	occ_msg_row *msgs = NULL;
	size_t n = 0;
	occ_usage u;
	char mid[OCC_ID_LEN];

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/occ_sess_t_%d", (int)getpid());
	mkdir(tmpdir, 0755);			/* 已存在则忽略 */
	snprintf(dbpath, sizeof(dbpath), "%s/sessions.db", tmpdir);

	/* ---- open + schema ---- */
	g_db = occ_db_open(dbpath, err, sizeof(err));
	OK(g_db != NULL, "db-open");
	OK(table_exists("occ_session"), "schema-occ_session");
	OK(table_exists("occ_message"), "schema-occ_message");
	OK(table_exists("occ_toolcall"), "schema-occ_toolcall-empty");
	OK(table_exists("occ_window"), "schema-occ_window");
	/* b2 schema v2：occ_revert 表 + 两处新列；
	 * E1 schema v3：occ_task/occ_task_event 表 + occ_session.kind 列
	 * P-50 schema v4：user_version 4 + occ_revert.redo_json 列 +
	 * occ_snap manifest 表（版本断言随迁移升位对齐——详见 test_task） */
	OK(user_version() == 4, "schema-user_version=4");
	OK(table_exists("occ_revert"), "schema-occ_revert");
	OK(col_exists("occ_message", "reverted"), "schema-msg-reverted");
	OK(col_exists("occ_session", "workdir"), "schema-session-workdir");
	OK(table_exists("occ_task"), "schema-occ_task");
	OK(table_exists("occ_task_event"), "schema-occ_task_event");
	OK(col_exists("occ_session", "kind"), "schema-session-kind");
	OK(col_exists("occ_revert", "redo_json"), "schema-revert-redo_json");
	OK(table_exists("occ_snap"), "schema-occ_snap");

	/* 重复 open 幂等（DDL IF NOT EXISTS） */
	occ_db_close(g_db);
	g_db = occ_db_open(dbpath, err, sizeof(err));
	OK(g_db != NULL, "db-reopen-idempotent");

	/* ---- 会话 CRUD ---- */
	OK(occ_session_create(g_db, "deepseek-flash", &s, err, sizeof(err)) == 0,
	   "session-create");
	OK(!strncmp(s.id, "ses_", 4), "session-id-prefix");
	OK(!strcmp(s.status, "active"), "session-initial-active");
	OK(occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1,
	   "session-get");
	/* b2：workdir 落库/读回（undo 相对路径解析与执行同口径） */
	OK(s2.workdir[0] == '\0', "session-workdir-initial-empty");
	OK(occ_session_set_workdir(g_db, s.id, "/tmp/occ_wd_probe", err,
				   sizeof(err)) == 0, "session-set-workdir");
	OK(occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1 &&
	   !strcmp(s2.workdir, "/tmp/occ_wd_probe"), "session-workdir-roundtrip");
	OK(!strcmp(s2.model, "deepseek-flash"), "session-model");
	OK(s2.created > 1700000000000LL, "session-created-ms");

	/* window native 行 */
	{
		sqlite3 *h;
		char path[256];
		sqlite3_stmt *st;
		int nat = 0;

		snprintf(path, sizeof(path), "%s/sessions.db", tmpdir);
		sqlite3_open_v2(path, &h, SQLITE_OPEN_READONLY, NULL);
		if (sqlite3_prepare_v2(h, "SELECT COUNT(*) FROM occ_window"
					 " WHERE session_id=?1 AND"
					 " base_kind='native'", -1, &st,
				       NULL) == SQLITE_OK) {
			sqlite3_bind_text(st, 1, s.id, -1, SQLITE_TRANSIENT);
			if (sqlite3_step(st) == SQLITE_ROW)
				nat = sqlite3_column_int(st, 0);
			sqlite3_finalize(st);
		}
		sqlite3_close(h);
		OK(nat == 1, "window-native-row");
	}

	/* 不存在的会话 */
	OK(occ_session_get(g_db, "ses_nope", &s2, err, sizeof(err)) == 0,
	   "session-get-miss");

	/* ---- 消息落库/读回 ---- */
	OK(occ_msg_add_user(g_db, s.id, "你好，帮我看看这段代码", mid,
			    sizeof(mid), err, sizeof(err)) == 0,
	   "msg-add-user");
	OK(!strncmp(mid, "msg_", 4), "msg-id-prefix");
	OK(occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1 &&
	   !strcmp(s2.status, "running"), "user-msg-sets-running");

	memset(&u, 0, sizeof(u));
	u.present = 1;
	u.input = 55;
	u.output = 6;
	u.cache_read = 10;
	u.cache_write = 0;
	OK(occ_msg_add_assistant(g_db, s.id, "好的，我看下。", "思考中…",
				 NULL, 0, &u, 0, "stop", NULL, 0,
				 err, sizeof(err)) == 0,
	   "msg-add-assistant");
	OK(occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1 &&
	   !strcmp(s2.status, "active"), "assistant-msg-resets-active");
	OK(s2.tokens_total == 61, "tokens-total-61");

	OK(occ_msg_list(g_db, s.id, &msgs, &n, err, sizeof(err)) == 0 && n == 2,
	   "msg-list-2");
	if (n == 2) {
		OK(!strcmp(msgs[0].role, "user"), "msg0-role-user");
		OK(msgs[0].text && !strcmp(msgs[0].text,
					   "你好，帮我看看这段代码"),
		   "msg0-text");
		OK(!strcmp(msgs[1].role, "assistant"), "msg1-role-assistant");
		OK(msgs[1].text && !strcmp(msgs[1].text, "好的，我看下。"),
		   "msg1-text");
		OK(msgs[1].reasoning && !strcmp(msgs[1].reasoning, "思考中…"),
		   "msg1-reasoning");
		OK(msgs[1].usage_in == 55 && msgs[1].usage_out == 6 &&
		   msgs[1].usage_cache_read == 10,
		   "msg1-usage-cols");
		OK(!strcmp(msgs[1].finish, "stop"), "msg1-finish");
		/* content_json 原文含 opencode 同构 part 键 */
		OK(msgs[1].content_json &&
		   strstr(msgs[1].content_json, "\"type\":\"text\"") &&
		   strstr(msgs[1].content_json, "\"type\":\"reasoning\""),
		   "msg1-parts-shape");
	} else {
		OK(0, "msg0-role-user");
		OK(0, "msg0-text");
		OK(0, "msg1-role-assistant");
		OK(0, "msg1-text");
		OK(0, "msg1-reasoning");
		OK(0, "msg1-usage-cols");
		OK(0, "msg1-finish");
		OK(0, "msg1-parts-shape");
	}
	occ_msg_rows_free(msgs, n);
	msgs = NULL;
	n = 0;

	/* 标题：首条 user 消息截断（中文 UTF-8 不切断） */
	{
		occ_session_row s3;
		size_t tl;

		occ_session_create(g_db, "m", &s3, err, sizeof(err));
		occ_msg_add_user(g_db, s3.id,
				 "这是一个非常非常长的中文标题测试句子"
				 "用来验证UTF8安全截断逻辑不会把多字节"
				 "字符切成两半导致乱码出现"
				 "继续加长继续加长继续加长继续加长",
				 NULL, 0, err, sizeof(err));
		occ_session_get(g_db, s3.id, &s3, err, sizeof(err));
		tl = strlen(s3.title);
		OK(tl > 0 && utf8_valid(s3.title), "title-utf8-safe");
		OK(tl >= 3 && !strncmp(s3.title + tl - 3, "\xE2\x80\xA6", 3),
		   "title-ellipsis");
	}

	/* occ_msg_last */
	{
		occ_msg_row last;

		OK(occ_msg_last(g_db, s.id, &last, err, sizeof(err)) == 1 &&
		   !strcmp(last.role, "assistant"), "msg-last-assistant");
		occ_msg_row_free(&last);
	}

	/* ---- 崩溃安全：事务回滚注入 ---- */
	/* bit0：add_user 的 INSERT 后 COMMIT 前失败 */
	occ_db_test_fault(0x1);
	{
		int before = count_msgs(s.id);

		OK(occ_msg_add_user(g_db, s.id, "这条不该落库", NULL, 0,
				    err, sizeof(err)) != 0,
		   "fault-add-user-fails");
		OK(count_msgs(s.id) == before, "fault-add-user-no-partial");
		/* 事务回滚：session 状态保持注入前的 active（UPDATE 与
		 * INSERT 同事务，一并回滚） */
		occ_session_get(g_db, s.id, &s2, err, sizeof(err));
		OK(!strcmp(s2.status, "active"), "fault-add-user-status-kept");
	}
	occ_db_test_fault(0);
	/* bit1：add_assistant 的 INSERT 后 COMMIT 前失败 */
	occ_db_test_fault(0x2);
	{
		long long tok_before;
		int before = count_msgs(s.id);

		occ_session_get(g_db, s.id, &s2, err, sizeof(err));
		tok_before = s2.tokens_total;
		OK(occ_msg_add_assistant(g_db, s.id, "半条", NULL, NULL, 0,
					 &u, 0, "stop", NULL, 0,
					 err, sizeof(err)) != 0,
		   "fault-add-assistant-fails");
		OK(count_msgs(s.id) == before, "fault-add-assistant-no-partial");
		occ_session_get(g_db, s.id, &s2, err, sizeof(err));
		OK(s2.tokens_total == tok_before,
		   "fault-tokens-unchanged");
	}
	occ_db_test_fault(0);

	/* 重复主键（真实约束失败路径）：直接插同 id user 消息 → 事务拒 */
	{
		occ_session_row s4;

		occ_session_create(g_db, "m", &s4, err, sizeof(err));
		occ_msg_add_user(g_db, s4.id, "one", mid, sizeof(mid), err,
				 sizeof(err));
		/* 同一 msg id 再插：绕过 API 层——用 sqlite 直插模拟并发/竞态
		 * 下 UNIQUE 冲突路径走 ROLLBACK（fault 之外的天然失败） */
		{
			sqlite3 *h;
			char path[256];
			char sql[256];
			char *perr = NULL;

			snprintf(path, sizeof(path), "%s/sessions.db",
				 tmpdir);
			sqlite3_open_v2(path, &h, SQLITE_OPEN_READWRITE, NULL);
			snprintf(sql, sizeof(sql),
				 "INSERT INTO occ_message(id,session_id,role,"
				 "content_json,created) VALUES('%s','%s',"
				 "'user','[]',1)", mid, s4.id);
			/* 注：此直插不在 occ 事务内，预期 SQLITE_CONSTRAINT
			 * 失败（主键冲突）——证明约束真实存在 */
			if (sqlite3_exec(h, sql, NULL, NULL, &perr) !=
			    SQLITE_OK) {
				OK(strstr(perr ? perr : "", "UNIQUE") !=
				   NULL, "pk-constraint-real");
			} else {
				OK(0, "pk-constraint-real");
			}
			sqlite3_free(perr);
			sqlite3_close(h);
		}
	}

	/* ---- set_status / set_title / list ---- */
	OK(occ_session_set_status(g_db, s.id, "error", err, sizeof(err)) == 0 &&
	   occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1 &&
	   !strcmp(s2.status, "error"), "set-status");
	OK(occ_session_set_title(g_db, s.id, "title'with\"quotes",
				 err, sizeof(err)) == 0 &&
	   occ_session_get(g_db, s.id, &s2, err, sizeof(err)) == 1 &&
	   !strcmp(s2.title, "title'with\"quotes"), "set-title-quoted");

	{
		occ_session_row *rows = NULL;
		size_t nr = 0;

		OK(occ_session_list(g_db, &rows, &nr, err, sizeof(err)) == 0 &&
		   nr >= 3, "session-list");
		OK(nr >= 2 && strcmp(rows[0].id, rows[nr - 1].id) != 0,
		   "session-list-desc");
		free(rows);
	}

	/* ---- 级联删除（外键生效；FK 是 per-connection PRAGMA——外部
	 * 连接须自开 foreign_keys，occ 自有连接 open 时已开） ---- */
	{
		occ_session_row s5;

		occ_session_create(g_db, "m", &s5, err, sizeof(err));
		occ_msg_add_user(g_db, s5.id, "x", NULL, 0, err, sizeof(err));
		{
			sqlite3 *h;
			char path[256];
			char sql[160];

			snprintf(path, sizeof(path), "%s/sessions.db",
				 tmpdir);
			sqlite3_open_v2(path, &h, SQLITE_OPEN_READWRITE, NULL);
			sqlite3_exec(h, "PRAGMA foreign_keys=ON", NULL, NULL,
				     NULL);
			snprintf(sql, sizeof(sql),
				 "DELETE FROM occ_session WHERE id='%s'",
				 s5.id);
			sqlite3_exec(h, sql, NULL, NULL, NULL);
			sqlite3_close(h);
		}
		OK(count_msgs(s5.id) == 0, "fk-cascade-delete");
	}

	/* ---- O-12：occ_session_delete（/delete 与 /sessions d 键库层） ---- */
	{
		occ_session_row sd;
		occ_revert_row rrow;
		occ_tool_call tc;
		occ_session_row *srows = NULL;
		size_t ns = 0, i2;
		char amid[OCC_ID_LEN], tcid[OCC_ID_LEN];
		char sdir[160], jp[224], qp[224];
		FILE *f;
		int listed;

		/* 会话侧目录可控（OCC_SESSIONS_DIR → tmpdir 子目录）：
		 * transcript 文件删除可测；结束还原 env */
		snprintf(sdir, sizeof(sdir), "%s/sdir", tmpdir);
		mkdir(sdir, 0755);
		setenv("OCC_SESSIONS_DIR", sdir, 1);

		/* delete-new：创建→加消息→delete→get 返回 0（不存在） */
		OK(occ_session_create(g_db, "m", &sd, err, sizeof(err)) == 0,
		   "del-create");
		OK(occ_msg_add_user(g_db, sd.id, "待删", NULL, 0, err,
				    sizeof(err)) == 0, "del-add-user");
		/* 预置运行痕迹：<sid>.jsonl transcript + <sid>.smeq 配额 */
		snprintf(jp, sizeof(jp), "%s/%s.jsonl", sdir, sd.id);
		snprintf(qp, sizeof(qp), "%s/%s.smeq", sdir, sd.id);
		f = fopen(jp, "w");
		if (f)
			fclose(f);
		f = fopen(qp, "w");
		if (f)
			fclose(f);
		OK(access(jp, F_OK) == 0 && access(qp, F_OK) == 0,
		   "del-transcript-prepared");
		OK(occ_session_delete(g_db, sd.id, err, sizeof(err)) == 0,
		   "delete-new");
		OK(occ_session_get(g_db, sd.id, &s2, err, sizeof(err)) == 0,
		   "delete-get-miss");
		OK(count_msgs(sd.id) == 0, "delete-msgs-gone");
		OK(access(jp, F_OK) != 0, "delete-transcript-jsonl-gone");
		OK(access(qp, F_OK) != 0, "delete-transcript-smeq-gone");

		/* delete-cascade：消息+toolcall+window+revert 行全删 */
		memset(&tc, 0, sizeof(tc));
		tc.id = "call_del1";
		tc.name = "bash";
		tc.arguments = "{\"cmd\":\"true\"}";
		OK(occ_session_create(g_db, "m", &sd, err, sizeof(err)) == 0,
		   "del-cascade-create");
		occ_msg_add_user(g_db, sd.id, "x", NULL, 0, err, sizeof(err));
		OK(occ_msg_add_assistant(g_db, sd.id, "调工具", NULL, &tc, 1,
					 &u, 0, "tool_calls", amid,
					 sizeof(amid), err, sizeof(err)) == 0,
		   "del-cascade-add-asst");
		OK(occ_tool_record(g_db, sd.id, amid, "bash",
				   "{\"cmd\":\"true\"}", "ok", 0, 3,
				   "call_del1", NULL, 0, tcid, sizeof(tcid),
				   err, sizeof(err)) == 0,
		   "del-cascade-tool-record");
		OK(occ_revert_put(g_db, sd.id, amid, amid, "[]", "[]", NULL,
				  err, sizeof(err)) == 0, "del-cascade-revert-put");
		/* 计数从 SQL COUNT 出：user+assistant+tool=3 消息、
		 * 1 toolcall、1 window 行 */
		OK(count_msgs(sd.id) == 3 && count_toolcalls(sd.id) == 1 &&
		   count_windows(sd.id) == 1, "del-cascade-setup-counts");
		OK(occ_revert_get(g_db, sd.id, &rrow, err, sizeof(err)) == 1,
		   "del-cascade-revert-present");
		occ_revert_row_free(&rrow);
		OK(occ_session_delete(g_db, sd.id, err, sizeof(err)) == 0,
		   "delete-cascade");
		OK(count_msgs(sd.id) == 0, "del-cascade-msgs-0");
		OK(count_toolcalls(sd.id) == 0, "del-cascade-toolcalls-0");
		OK(count_windows(sd.id) == 0, "del-cascade-window-0");
		OK(occ_revert_get(g_db, sd.id, &rrow, err, sizeof(err)) == 0,
		   "del-cascade-revert-0");

		/* delete-nonexist：-1 + err 含「不存在」 */
		err[0] = '\0';
		OK(occ_session_delete(g_db, "ses_nope", err, sizeof(err)) == -1,
		   "delete-nonexist-fails");
		OK(strstr(err, "不存在") != NULL, "delete-nonexist-msg");

		/* delete-current-active：list 不再列出（其余会话不受扰） */
		OK(occ_session_create(g_db, "m", &sd, err, sizeof(err)) == 0,
		   "del-list-create");
		OK(occ_session_delete(g_db, sd.id, err, sizeof(err)) == 0,
		   "del-list-delete");
		OK(occ_session_list(g_db, &srows, &ns, err, sizeof(err)) == 0 &&
		   ns >= 1, "del-list-listable");
		listed = 0;
		for (i2 = 0; i2 < ns; i2++)
			if (!strcmp(srows[i2].id, sd.id))
				listed = 1;
		free(srows);
		OK(ns >= 1 && !listed, "delete-not-in-list");

		unsetenv("OCC_SESSIONS_DIR");
	}

	/* ---- B2：写锁竞态钉（RESERVED 持有者 + occ 单语句写） ---- */
	{
		pthread_t th;
		char dbpath[256];
		struct timeval t0, t1;
		long el;
		int rc, spin;

		snprintf(dbpath, sizeof(dbpath), "%s/sessions.db", tmpdir);
		g_b2_path = dbpath;
		if (pthread_create(&th, NULL, b2_hold_reserved_thread, NULL)) {
			OK(0, "b2-thread-create");
		} else {
			/* 等 RESERVED 真正到手（上限 2s） */
			for (spin = 0; spin < 2000 && !g_b2_held; spin++)
				b2_msleep(1);
			OK(g_b2_held, "b2-reserved-held");
			gettimeofday(&t0, NULL);
			rc = occ_session_set_status(g_db, s.id, "running",
						    err, sizeof(err));
			gettimeofday(&t1, NULL);
			pthread_join(th, NULL);
			el = (t1.tv_sec - t0.tv_sec) * 1000 +
			     (t1.tv_usec - t0.tv_usec) / 1000;
			OK(rc == 0, "b2-set-status-waits-and-succeeds");
			OK(el >= 100 && el < 4500,
			   "b2-waited-not-instant-not-timeout");
		}
	}

	{
		char dbpath[256];

		snprintf(dbpath, sizeof(dbpath), "%s/sessions.db", tmpdir);
		test_history_pages(g_db, dbpath);
	}

	/* ---- 收尾：半开事务由 close 回滚（fault 后库仍可用） ---- */
	OK(occ_msg_add_user(g_db, s.id, "fault 后库仍可写", NULL, 0,
			    err, sizeof(err)) == 0, "db-usable-after-fault");

	occ_db_close(g_db);
	{
		char cmd[192];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpdir);
		if (system(cmd)) {
			/* 清理失败不影响判定 */
		}
	}

	printf("test_session: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
