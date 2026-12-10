/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "canvas_store.h"
#include "desktop_lang.h"	/* 标题显示点 */
#include "sqlite3.h"
#include "ui_lang.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define LEGACY_FACTORY "{\"columns\":12,\"items\":[{\"id\":\"files\",\"type\":\"app\"," \
	"\"rect\":[0,0,2,2],\"label\":\"文件管理器\",\"value\":{\"app\":\"files\"}}]}"
#define WORK "{\"columns\":2,\"items\":[{\"id\":\"today\",\"type\":\"text\",\"rect\":[0,0,2,1]," \
	"\"label\":\"便笺\",\"value\":{\"literal\":\"会议前备份\"}}]}"

static int64_t integer(sqlite3 *db, const char *sql)
{
	sqlite3_stmt *q;
	int64_t value;

	assert(sqlite3_prepare_v2(db, sql, -1, &q, NULL) == SQLITE_OK);
	assert(sqlite3_step(q) == SQLITE_ROW);
	value = sqlite3_column_int64(q, 0);
	assert(sqlite3_finalize(q) == SQLITE_OK);
	return value;
}

static void draft_cases(void)
{
	const char work[] = CANVAS_DRAFT_FENCE "\r\n" WORK "\r\n```";
	struct canvas_layout base, draft;
	struct canvas_diff diff;
	struct canvas_change change;
	char parsed[CANVAS_DRAFT_BYTES + 1];
	const char *factory = canvas_template_body(CANVAS_FACTORY);

	assert(!canvas_layout_read(factory, strlen(factory), &base));
	assert(!canvas_draft_read(work, parsed, &draft, &change));
	diff = canvas_layout_diff(&base, &draft);
	assert(diff.grid && diff.added == 1 && !diff.removed && diff.changed == 0);
	diff = canvas_layout_diff(&draft, &draft);
	assert(!diff.grid && !diff.added && !diff.removed && !diff.changed);
	assert(!base.count);
	assert(!canvas_layout_read(LEGACY_FACTORY, strlen(LEGACY_FACTORY), &base));
	assert(base.count == 1 && base.tiles[0].value == CANVAS_APP_FILES && !strcmp(base.tiles[0].id, "files"));
	const char unknown[] = "{\"columns\":2,\"items\":[{\"id\":\"bad\",\"type\":\"app\","
		"\"rect\":[0,0,2,2],\"label\":\"unknown\",\"value\":{\"app\":\"arbitrary\"}}]}";

	assert(canvas_layout_read(unknown, strlen(unknown), &draft));
	assert(canvas_draft_read("", parsed, &draft, &change));
	assert(canvas_draft_read(CANVAS_DRAFT_FENCE, parsed, &draft, &change));
	assert(canvas_draft_read(CANVAS_DRAFT_FENCE "\n" WORK "\n``` extra", parsed, &draft, &change));
	assert(canvas_draft_read(CANVAS_DRAFT_FENCE "\n" WORK "\n```\n" CANVAS_DRAFT_FENCE
				 "\n" WORK "\n```", parsed, &draft, &change));
	assert(canvas_draft_read(CANVAS_DRAFT_FENCE "\n{\"columns\":4,\"items\":[],\"action\":3}\n```", parsed, &draft, &change));
	const char bound[] = CANVAS_DRAFT_FENCE "\n"
		"{\"canvas\":12,\"base\":9,\"changes\":{\"dock\":\"top\",\"notice\":\"left\","
		"\"windows\":[{\"app\":\"files\",\"anchor\":\"left\"}]}}\n```";
	char projected[CANVAS_LAYOUT_BYTES + 1];

	assert(canvas_draft_read(bound, parsed, &draft, &change) == CANVAS_DRAFT_CHANGE);
	assert(change.id == 12 && change.revision == 9 && change.sections == (CANVAS_EDIT_DOCK | CANVAS_EDIT_WINDOWS));
	assert(!canvas_layout_project(canvas_template_body(CANVAS_FACTORY), parsed, CANVAS_EDIT_ALL, projected, &draft));
	assert(draft.dock == CANVAS_TOP && draft.notice == CANVAS_NOTICE_LEFT && draft.window_count == 1);
	assert(canvas_window_find(&draft, "files")->anchor == CANVAS_ANCHOR_LEFT);
	assert(!canvas_layout_project(canvas_template_body(CANVAS_FACTORY), parsed, CANVAS_EDIT_WINDOWS, projected, &draft));
	assert(draft.dock == CANVAS_BOTTOM && draft.notice == CANVAS_NOTICE_RIGHT && draft.window_count == 1);
	assert(canvas_draft_read(CANVAS_DRAFT_FENCE "\n{\"canvas\":12,\"base\":9,\"changes\":{\"command\":\"example\"}}\n```",
				 parsed, &draft, &change) == CANVAS_DRAFT_INVALID);
}

static void wallpaper_cases(void)
{
	const char *factory = canvas_template_body(CANVAS_FACTORY);
	char body[CANVAS_LAYOUT_BYTES + 1], reverted[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_layout base, styled;
	struct canvas_diff diff;

	assert(!canvas_layout_read(factory, strlen(factory), &base));
	assert(!base.wallpaper_set && base.wallpaper == CANVAS_FJORD);
	assert(!canvas_layout_set_wallpaper(factory, CANVAS_BASALT, body));
	assert(!canvas_layout_read(body, strlen(body), &styled));
	assert(styled.wallpaper_set && styled.wallpaper == CANVAS_BASALT);
	diff = canvas_layout_diff(&base, &styled);
	assert(diff.wallpaper && !diff.grid && !diff.added && !diff.removed && !diff.changed);
	assert(!canvas_layout_set_wallpaper(body, CANVAS_FJORD, reverted));
	assert(!strcmp(reverted, factory));
	assert(canvas_layout_set_wallpaper(factory, CANVAS_WALLPAPERS, reverted));
	assert(canvas_layout_pin(body, "Clock.desktop", "Clock", reverted, &styled) == CANVAS_PIN_OK);
	assert(styled.wallpaper == CANVAS_BASALT);
	assert(canvas_layout_edit_shortcut(reverted, "app-1", 0, 6, 5, body, &styled) == CANVAS_EDIT_OK);
	assert(styled.wallpaper == CANVAS_BASALT);
}

static void pin_cases(void)
{
	static const char *const name = "时钟 \"工作\"";
	const char *factory = LEGACY_FACTORY;
	struct canvas_layout base, pinned, moved;
	char body[CANVAS_LAYOUT_BYTES + 1], duplicate[CANVAS_LAYOUT_BYTES + 1];
	const char *clock = "org.example.Clock.desktop";

	assert(!canvas_layout_read(factory, strlen(factory), &base));
	assert(canvas_layout_pin(factory, clock, name, body, &pinned) == CANVAS_PIN_OK);
	assert(pinned.count == base.count + 1);
	const struct canvas_tile *shortcut = &pinned.tiles[base.count];

	assert(shortcut->x == 2 && shortcut->y == 0 && shortcut->width == 2 && shortcut->height == 2);
	assert(shortcut->value == CANVAS_APP_EXTERNAL && !strcmp(shortcut->app_id, clock));
	assert(!strcmp(shortcut->title, name));
	assert(!canvas_draft_keeps_registered_apps(&base, &pinned));
	moved = pinned;
	moved.tiles[base.count].x = 5;
	assert(canvas_draft_keeps_registered_apps(&pinned, &moved));
	assert(canvas_layout_diff(&pinned, &moved).changed == 1);
	strcpy(moved.tiles[base.count].app_id, "org.example.Other.desktop");
	assert(!canvas_draft_keeps_registered_apps(&pinned, &moved));
	assert(canvas_layout_diff(&pinned, &moved).changed == 1);
	assert(canvas_layout_pin(body, clock, name, duplicate, &moved) == CANVAS_PIN_EXISTS);
	assert(canvas_layout_pin(factory, "../bad.desktop", name, duplicate, &moved) == CANVAS_PIN_BAD);
	assert(canvas_layout_pin("{\"columns\":1,\"items\":[]}", clock, name, duplicate, &moved) == CANVAS_PIN_OK);
	assert(moved.tiles[0].width == 1);
	assert(canvas_layout_edit_shortcut(body, "app-1", 0, 2, 0, duplicate, &moved) == CANVAS_EDIT_SAME);
	assert(canvas_layout_edit_shortcut(body, "app-1", 0, 0, 0, duplicate, &moved) == CANVAS_EDIT_BLOCKED);
	assert(canvas_layout_edit_shortcut(body, "app-1", 0, 11, 7, duplicate, &moved) == CANVAS_EDIT_BLOCKED);
	assert(canvas_layout_edit_shortcut(body, "now", 1, 0, 0, duplicate, &moved) == CANVAS_EDIT_BAD);
	assert(canvas_layout_edit_shortcut(body, "app-1", 0, 6, 5, duplicate, &moved) == CANVAS_EDIT_OK);
	assert(moved.tiles[base.count].x == 6 && moved.tiles[base.count].y == 5);
	assert(canvas_layout_diff(&pinned, &moved).changed == 1);
	assert(!strcmp(moved.tiles[base.count].app_id, clock));
	assert(canvas_layout_edit_shortcut(body, "app-1", 1, 0, 0, duplicate, &moved) == CANVAS_EDIT_OK);
	assert(!strcmp(duplicate, factory));
	assert(canvas_layout_edit_shortcut(factory, "files", 0, 4, 4, duplicate, &moved) == CANVAS_EDIT_OK);
	assert(moved.tiles[0].x == 4 && moved.tiles[0].value == CANVAS_APP_FILES);
	assert(canvas_layout_pin("{\"columns\":1,\"items\":[{\"id\":\"occupied\",\"type\":\"card\","
				 "\"rect\":[0,0,1,8],\"label\":\"空间\",\"value\":{\"bind\":\"clock\"}}]}",
				 clock, name, duplicate, &moved) == CANVAS_PIN_FULL);
}

static void timer_cases(struct canvas_store *s, struct canvas_store *other, const char *path)
{
	struct canvas_timer timer;
	struct canvas_layout layout;
	char installed[CANVAS_LAYOUT_BYTES + 1], removed[CANVAS_LAYOUT_BYTES + 1];
	const char *factory = canvas_template_body(CANVAS_FACTORY);
	int64_t deadline = (int64_t)time(NULL) + 900, clone;

	assert(canvas_timer_get(s, 1, &timer) == CANVAS_OK && !timer.generation && !timer.deadline);
	assert(canvas_timer_set(s, 1, 1, 0, deadline) == CANVAS_INVALID);
	assert(canvas_layout_add_timer(factory, installed, &layout) == CANVAS_PIN_OK);
	assert(canvas_layout_has_timer(&layout) && layout.tiles[0].value == CANVAS_TIMER);
	assert(canvas_layout_add_timer(installed, removed, &layout) == CANVAS_PIN_EXISTS);
	assert(canvas_layout_add_timer(WORK, removed, &layout) == CANVAS_PIN_FULL);
	assert(canvas_layout_remove_timer(installed, removed, &layout) == 0);
	assert(!strcmp(factory, removed) && !canvas_layout_has_timer(&layout));
	assert(canvas_apply(s, 1, 1, installed) == CANVAS_OK);
	assert(canvas_timer_set(s, 1, 1, 0, deadline) == CANVAS_STALE);
	assert(canvas_timer_set(s, 1, 2, 0, deadline - 1000) == CANVAS_INVALID);
	assert(canvas_timer_set(s, 1, 2, 0, deadline) == CANVAS_OK);
	assert(canvas_timer_get(other, 1, &timer) == CANVAS_OK && timer.generation == 1 && timer.deadline == deadline);
	assert(canvas_timer_set(other, 1, 2, 0, deadline + 60) == CANVAS_STALE);
	assert(canvas_create(s, 1, 2, &clone) == CANVAS_OK);
	assert(canvas_load(s, clone, 1, &layout) == CANVAS_OK && canvas_layout_has_timer(&layout));
	assert(canvas_timer_get(s, clone, &timer) == CANVAS_OK && !timer.generation && !timer.deadline);
	assert(canvas_apply(s, 1, 2, removed) == CANVAS_OK);
	assert(canvas_timer_get(s, 1, &timer) == CANVAS_OK && timer.generation == 1 && timer.deadline == deadline);
	assert(canvas_timer_set(other, 1, 3, 1, 0) == CANVAS_OK);
	assert(canvas_restore(s, 1, 3, 2) == CANVAS_OK);
	assert(canvas_timer_get(s, 1, &timer) == CANVAS_OK && timer.generation == 2 && !timer.deadline);
	assert(canvas_timer_set(s, 1, 4, 2, 0) == CANVAS_UNCHANGED);
	puts("Canvas timer: typed card, stale layout and action, independent clone, removal and recovery passed.");

	struct canvas_reminder reminders[2], observed;
	struct canvas_summary row;
	int64_t total, recent;
	size_t listed;
	sqlite3 *db;
	const int64_t now = (int64_t)time(NULL);

	assert(canvas_timer_set(s, 1, 4, 2, deadline) == CANVAS_OK);
	assert(canvas_timer_set(s, clone, 1, 0, deadline) == CANVAS_OK);
	assert(canvas_reminder_count(s, now, &total) == CANVAS_OK && total == 0);
	assert(canvas_reminder_count(s, deadline, &total) == CANVAS_OK && total == 2);
	assert(canvas_reminder_list(s, deadline, 0, reminders, 2, &listed) == CANVAS_OK && listed == 2);
	assert(reminders[0].id == 1 && reminders[1].id == clone && reminders[1].deadline == deadline);
	assert(!strcmp(reminders[0].title, "超级画布"));
	assert(canvas_reminder_list(s, deadline, 1, reminders, 1, &listed) == CANVAS_OK && listed == 1);
	assert(reminders[0].id == clone);
	assert(canvas_reminder_open(s, &reminders[0], &row, &layout) == CANVAS_STALE);
	assert(canvas_reminder_list(s, deadline, -1, reminders, 1, &listed) == CANVAS_INVALID);

	/* Give both reminders past deadlines, then exercise actual-time navigation. */
	assert(sqlite3_open(path, &db) == SQLITE_OK);
	assert(sqlite3_exec(db, "UPDATE timer SET deadline=1 WHERE deadline>0", NULL, NULL, NULL) == SQLITE_OK);
	assert(sqlite3_close(db) == SQLITE_OK);
	assert(canvas_apply(s, 1, 4, removed) == CANVAS_OK);
	assert(canvas_reminder_count(s, now, &total) == CANVAS_OK && total == 2);
	assert(canvas_reminder_list(s, now, 0, reminders, 2, &listed) == CANVAS_OK && listed == 2);
	observed = reminders[0];
	assert(observed.id == 1 && observed.generation == 3);
	assert(canvas_reminder_open(s, &observed, &row, &layout) == CANVAS_OK && row.id == 1);
	assert(!canvas_layout_has_timer(&layout) && row.revision == 5);
	assert(canvas_current(s, &recent) == CANVAS_OK && recent == 1);
	assert(canvas_timer_set(other, 1, 5, observed.generation, 0) == CANVAS_OK);
	assert(canvas_select(other, clone) == CANVAS_OK);
	assert(canvas_reminder_open(s, &observed, &row, &layout) == CANVAS_STALE);
	assert(canvas_current(s, &recent) == CANVAS_OK && recent == clone);
	assert(canvas_reminder_count(s, now, &total) == CANVAS_OK && total == 1);
	assert(canvas_reminder_list(s, now, 0, reminders, 2, &listed) == CANVAS_OK && listed == 1 && reminders[0].id == clone);
	puts("Reminder inbox: due count, ties, paging, hidden card, navigation and stale selection passed.");
}

/* 画布标题显示点（canvas_title_display）。语言档的隔离与切换照
 * test_desktop_lang.c 的做法：OCC_LANG 显式清空，UI_LANG_USER_CONF 指
 * 到本进程的临时文件，ui_lang_test_reset() 复位后 desktop_lang_init()；
 * 英文档经 desktop_lang_set 翻转，测完切回 zh。 */
static void title_display_cases(void)
{
	char root[96], userconf[192], cmd[256], err[512], out[CANVAS_NAME + 64];

	snprintf(root, sizeof(root), "/tmp/canvas-title-%ld", (long)getpid());
	snprintf(cmd, sizeof(cmd), "mkdir -p %s/home/.aikernel", root);
	assert(system(cmd) == 0);
	snprintf(userconf, sizeof(userconf), "%s/home/.aikernel/lang.conf", root);
	setenv("UI_LANG_USER_CONF", userconf, 1);
	unsetenv("OCC_LANG");
	ui_lang_test_reset();

	/* zh 档：默认样式原样、专名原样、用户起名原样（查不到即回落） */
	desktop_lang_init();
	assert(!desktop_lang_is_en());
	canvas_title_display("画布 5", out, sizeof(out));
	assert(!strcmp(out, "画布 5"));
	canvas_title_display("超级画布", out, sizeof(out));
	assert(!strcmp(out, "超级画布"));
	canvas_title_display("工作画布", out, sizeof(out));
	assert(!strcmp(out, "工作画布"));
	canvas_title_display(NULL, out, sizeof(out));
	assert(!out[0]);

	/* en 档：默认样式重排为翻译键去 % 的前缀 + 原数字尾巴；专名查表；
	 * 用户起名与「画布 12abc」（非默认样式）原样。 */
	assert(desktop_lang_set("en", err, sizeof(err)) == 0);
	assert(desktop_lang_is_en());
	canvas_title_display("画布 5", out, sizeof(out));
	assert(!strcmp(out, "Canvas 5"));
	/* 组件面板标题下那一行（draw_timer_panel）画的就是这个转译：
	 * 存储默认标题经同一入口，英文档必须显示 Canvas N。 */
	canvas_title_display("画布 7", out, sizeof(out));
	assert(!strcmp(out, "Canvas 7"));
	canvas_title_display("超级画布", out, sizeof(out));
	assert(!strcmp(out, "Super Canvas"));
	canvas_title_display("工作画布", out, sizeof(out));
	assert(!strcmp(out, "工作画布"));
	canvas_title_display("画布 12abc", out, sizeof(out));
	assert(!strcmp(out, "画布 12abc"));

	/* 测完切回 zh，临时目录清场（conf 路径留着，不影响后续用例） */
	assert(desktop_lang_set("zh", err, sizeof(err)) == 0);
	assert(!desktop_lang_is_en());
	snprintf(cmd, sizeof(cmd), "rm -rf %s", root);
	assert(system(cmd) == 0);
	setenv("UI_LANG_USER_CONF", userconf, 1);
}

int main(int argc, char **argv)
{
	static const char *const invalid[] = {
		"{\"columns\":12,\"columns\":8,\"items\":[]}",
		"{\"columns\":12,\"items\":[],\"commands\":[]}",
		"{\"columns\":12,\"items\":[{\"id\":\"time\",\"type\":\"timer\",\"rect\":[0,0,3,3],"
			"\"label\":\"时间\",\"value\":{\"bind\":\"timer\",\"deadline\":123}}]}",
		"{\"columns\":12,\"items\":[{\"id\":\"time\",\"type\":\"timer\",\"rect\":[0,0,2,3],"
			"\"label\":\"时间\",\"value\":{\"bind\":\"timer\"}}]}",
		"{\"columns\":12,\"items\":[{\"id\":\"time\",\"type\":\"timer\",\"rect\":[0,0,3,3],"
			"\"label\":\"时间\",\"value\":{\"bind\":\"timer\"}},"
			"{\"id\":\"time2\",\"type\":\"timer\",\"rect\":[3,0,3,3],"
			"\"label\":\"时间2\",\"value\":{\"bind\":\"timer\"}}]}",
		"{\"columns\":12,\"items\":[],\"wallpaper\":null}",
		"{\"columns\":12,\"items\":[],\"wallpaper\":\"file:///wall.jpg\"}",
		"{\"columns\":12,\"items\":[],\"wallpaper\":\"fjord\",\"wallpaper\":\"basalt\"}",
		"{\"columns\":2,\"items\":[{\"id\":\"clock\",\"type\":\"card\",\"rect\":[0,0,2,1],"
			"\"label\":\"本地时间\",\"value\":{\"bind\":\"unknown\"}}]}",
		"{\"columns\":2,\"items\":[{\"id\":\"clock\",\"type\":\"card\",\"rect\":[0,0,2,1],"
			"\"label\":\"本地时间\",\"value\":{\"bind\":\"clock\"}},"
			"{\"id\":\"ram\",\"type\":\"card\",\"rect\":[1,0,1,1],"
			"\"label\":\"内存\",\"value\":{\"bind\":\"ram\"}}]}",
	};
	struct canvas_summary rows[6], row;
	struct canvas_revision revisions[6];
	struct canvas_layout layout;
	struct canvas_store *s, *other;
	struct stat st;
	sqlite3 *db;
	size_t count;
	int64_t id, clone;
	char path[4096], unsafe[4096];
	const char sample[] = "keep the foreign file";

	assert(argc == 2);
	title_display_cases();
	draft_cases();
	wallpaper_cases();
	pin_cases();
	assert(snprintf(path, sizeof(path), "%s/workspaces.db", argv[1]) > 0);
	assert(snprintf(unsafe, sizeof(unsafe), "%s/alias", argv[1]) > 0);
	assert(!symlink(argv[1], unsafe));
	assert(!canvas_open(unsafe));
	assert(!unlink(unsafe));
	assert(!chmod(argv[1], 0755));
	assert(!canvas_open(argv[1]));
	assert(access(path, F_OK) != 0);
	assert(!chmod(argv[1], 0700));

	FILE *file = fopen(path, "wb");

	assert(file && !fchmod(fileno(file), 0600));
	assert(fwrite(sample, sizeof(sample), 1, file) == 1 && !fclose(file));
	assert(!canvas_open(argv[1]));
	file = fopen(path, "rb");
	char saved[sizeof(sample)];

	assert(file && fread(saved, sizeof(saved), 1, file) == 1);
	assert(!memcmp(sample, saved, sizeof(sample)) && fgetc(file) == EOF);
	assert(!fclose(file) && !unlink(path));
	s = canvas_open(argv[1]);
	assert(s && !stat(path, &st) && (st.st_mode & 0777) == 0600);
	assert(canvas_list(s, 0, rows, 6, &count) == CANVAS_OK && count == 1);
	assert(rows[0].id == 1 && rows[0].revision == 1 && !strcmp(rows[0].title, "超级画布"));
	assert(canvas_current(s, &id) == CANVAS_OK && id == 1);
	char body[1500];

	assert(canvas_copy_body(s, id, 0, body, sizeof(body)) == CANVAS_OK);
	assert(!strcmp(body, canvas_template_body(CANVAS_FACTORY)));
	assert(canvas_copy_body(s, id, 0, body, 5) == CANVAS_INVALID);
	assert(canvas_create(s, 1, 99, &id) == CANVAS_MISSING);
	assert(canvas_create(s, 0, 2, &id) == CANVAS_INVALID);
	assert(canvas_create(s, 0, 0, &id) == CANVAS_OK && id == 2);
	assert(canvas_rename(s, 2, "工作画布") == CANVAS_OK);
	assert(canvas_rename(s, 2, " \t") == CANVAS_INVALID);
	assert(canvas_rename(s, 2, "\xe8\xbf") == CANVAS_INVALID);
	for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
		assert(canvas_apply(s, 2, 1, invalid[i]) == CANVAS_INVALID);
	assert(canvas_reset(s, 2, 1) == CANVAS_UNCHANGED);
	assert(canvas_apply(s, 2, 1, WORK) == CANVAS_OK);

	other = canvas_open(argv[1]);
	assert(other);
	assert(canvas_apply(other, 2, 1, canvas_template_body(CANVAS_FOCUS)) == CANVAS_STALE);
	assert(canvas_apply(s, 2, 2, canvas_template_body(CANVAS_FOCUS)) == CANVAS_OK);
	assert(canvas_create(s, 2, 2, &clone) == CANVAS_OK && clone == 3);
	assert(canvas_load(other, clone, 0, &layout) == CANVAS_OK && layout.count == 1);
	assert(!strcmp(layout.tiles[0].text, "会议前备份"));
	assert(canvas_restore(other, 2, 3, 2) == CANVAS_OK);
	assert(canvas_reset(s, 2, 4) == CANVAS_OK);
	assert(canvas_reset(s, 2, 5) == CANVAS_UNCHANGED);
	assert(canvas_history(s, 2, 0, revisions, 6, &count) == CANVAS_OK && count == 5);
	assert(revisions[0].number == 5 && revisions[0].origin == CANVAS_RESET);
	assert(revisions[1].number == 4 && revisions[1].source_id == 2 &&
	       revisions[1].source_revision == 2 && revisions[1].origin == CANVAS_RESTORE);
	assert(canvas_history(s, clone, 0, revisions, 6, &count) == CANVAS_OK && count == 1);
	assert(revisions[0].origin == CANVAS_COPY && revisions[0].source_id == 2 && revisions[0].source_revision == 2);

	assert(sqlite3_open(path, &db) == SQLITE_OK);
	assert(sqlite3_exec(db, "BEGIN IMMEDIATE", NULL, NULL, NULL) == SQLITE_OK);
	assert(canvas_create(s, 0, 0, &id) == CANVAS_IO);
	assert(sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL) == SQLITE_OK);
	assert(canvas_list(s, 0, rows, 6, &count) == CANVAS_OK && count == 3);
	for (int64_t expected = 4; expected <= 101; ++expected)
		assert(canvas_create(s, 2, 0, &id) == CANVAS_OK && id == expected);
	for (int64_t expected = 5; expected < 105; ++expected) {
		const char *body = expected % 2 ? WORK : canvas_template_body(CANVAS_FACTORY);

		assert(canvas_apply(s, 2, expected, body) == CANVAS_OK);
	}
	assert(canvas_list(s, 96, rows, 6, &count) == CANVAS_OK && count == 5 && rows[4].id == 101);
	assert(canvas_history(s, 2, 100, revisions, 6, &count) == CANVAS_OK && count == 5 &&
	       revisions[0].number == 5 && revisions[4].number == 1);
	int64_t offset, neighbor;

	assert(canvas_position(s, 101, &offset) == CANVAS_OK && offset == 100);
	assert(canvas_neighbor(s, 0, 1, &neighbor) == CANVAS_OK && neighbor == 1);
	assert(canvas_neighbor(s, 1, -1, &neighbor) == CANVAS_MISSING);
	assert(canvas_neighbor(s, 101, 1, &neighbor) == CANVAS_MISSING);
	assert(canvas_neighbor(s, 101, -1, &neighbor) == CANVAS_OK && neighbor == 100);
	assert(canvas_select(s, 222) == CANVAS_IO);
	assert(integer(db, "SELECT count(*) FROM revision") == 205);
	assert(integer(db, "SELECT count(*) FROM layout") == 3);
	assert(integer(db, "SELECT count(*) FROM pragma_foreign_key_check") == 0);
	assert(sqlite3_close(db) == SQLITE_OK);
	canvas_close(other);
	canvas_close(s);

	s = canvas_open(argv[1]);
	assert(s && canvas_current(s, &id) == CANVAS_OK && id == 101);
	assert(canvas_find(s, 2, &row) == CANVAS_OK && row.revision == 105);
	assert(!strcmp(row.title, "工作画布"));
	assert(canvas_load(s, clone, 1, &layout) == CANVAS_OK && !strcmp(layout.tiles[0].text, "会议前备份"));
	assert(!stat(path, &st) && st.st_size < 128 * 1024);
	printf("Canvas store: 101 canvases, 205 revisions, 3 layout bodies, %lld bytes. Validation, lock, reopen and isolation passed.\n",
	       (long long)st.st_size);
	assert(sqlite3_open(path, &db) == SQLITE_OK);
	assert(sqlite3_exec(db, "UPDATE layout SET body='{}' WHERE hash IN"
			   " (SELECT hash FROM revision WHERE canvas_id=2 AND number=3)", NULL, NULL, NULL) == SQLITE_OK);
	assert(canvas_load(s, 2, 3, &layout) == CANVAS_IO);
	assert(canvas_apply(s, 2, 105, canvas_template_body(CANVAS_FOCUS)) == CANVAS_IO);
	assert(canvas_find(s, 2, &row) == CANVAS_OK && row.revision == 105);
	assert(canvas_load(s, 2, 0, &layout) == CANVAS_OK);
	assert(integer(db, "SELECT count(*) FROM revision") == 205);
	assert(sqlite3_close(db) == SQLITE_OK);
	puts("Corrupted historical body rejected without advancing the current revision.");
	/* Emulate an existing v1 file written before this optional table existed. */
	assert(sqlite3_open(path, &db) == SQLITE_OK);
	assert(sqlite3_exec(db, "DROP TABLE timer; DROP TABLE edge_settings; DROP TABLE edge_target", NULL, NULL, NULL) == SQLITE_OK);
	assert(sqlite3_close(db) == SQLITE_OK);
	canvas_close(s);
	s = canvas_open(argv[1]);
	other = canvas_open(argv[1]);
	assert(s && other);
	assert(canvas_edge_items(s) == CANVAS_EDGE_DEFAULT);
	assert(canvas_edge_set(s, CANVAS_EDGE_TASK, 0) == CANVAS_OK);
	assert(canvas_edge_set(other, CANVAS_EDGE_RECENT, 0) == CANVAS_OK);
	assert(canvas_edge_items(s) == 0);
	assert(canvas_edge_set(s, CANVAS_EDGE_TASK, 1) == CANVAS_OK);
	assert(canvas_edge_items(other) == CANVAS_EDGE_TASK);
	assert(canvas_edge_set(other, CANVAS_EDGE_DEFAULT, 1) == CANVAS_INVALID);
	assert(canvas_edge_items(other) == CANVAS_EDGE_TASK);
	struct canvas_edge_target pinned = {
		"ses_0123456789abcdef0123456789abcdef", "tsk_0123456789abcdef0123456789abcdef",
	}, loaded;
	assert(canvas_edge_target_get(s, &loaded) == CANVAS_OK && !loaded.sid[0]);
	assert(canvas_edge_target_set(s, &pinned) == CANVAS_OK);
	assert(canvas_edge_target_get(other, &loaded) == CANVAS_OK && !strcmp(loaded.sid, pinned.sid) &&
	       !strcmp(loaded.task, pinned.task));
	strcpy(loaded.task, "not-a-task");
	assert(canvas_edge_target_set(other, &loaded) == CANVAS_INVALID);
	assert(canvas_edge_target_get(other, &loaded) == CANVAS_OK && !strcmp(loaded.task, pinned.task));
	assert(canvas_edge_target_set(other, NULL) == CANVAS_OK);
	assert(canvas_edge_target_get(s, &loaded) == CANVAS_OK && !loaded.sid[0]);
	assert(canvas_edge_key(s) == CANVAS_EDGE_DEFAULT_KEY);
	assert(canvas_edge_key_set(s, 3) == CANVAS_OK);
	assert(canvas_edge_key(other) == 3 && canvas_edge_items(other) == CANVAS_EDGE_TASK);
	assert(canvas_edge_set(other, CANVAS_EDGE_RECENT, 1) == CANVAS_OK);
	assert(canvas_edge_key(s) == 3 && canvas_edge_items(s) == CANVAS_EDGE_DEFAULT);
	assert(canvas_edge_key_set(s, 9) == CANVAS_INVALID && canvas_edge_key(s) == 3);
	assert(sqlite3_open(path, &db) == SQLITE_OK);
	assert(sqlite3_exec(db, "ALTER TABLE edge_settings DROP COLUMN hotkey", NULL, NULL, NULL) == SQLITE_OK);
	assert(sqlite3_close(db) == SQLITE_OK);
	canvas_close(other);
	other = canvas_open(argv[1]);
	assert(other && canvas_edge_key(other) == CANVAS_EDGE_DEFAULT_KEY);
	assert(canvas_edge_items(other) == CANVAS_EDGE_DEFAULT);
	puts("Edge preferences: v1 defaults, independent updates and shared user store passed.");
	timer_cases(s, other, path);
	canvas_close(other);
	canvas_close(s);
	return 0;
}
