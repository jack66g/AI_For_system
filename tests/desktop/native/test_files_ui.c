/* SPDX-License-Identifier: GPL-2.0 */
/* The Files window without a frame. First its text boxes (the search box and
 * the name box) as the console hands their keys over: one byte at a time, and
 * the cursor keys as escape sequences. Then the window itself on a real
 * directory tree under a disposable root, driven the way the desktop drives it
 * (keys, escape sequences, clicks with their modifiers, the wheel, a drag),
 * looking at what the window keeps, at its status line, and at what became of
 * the files. Drawing is not looked at here.
 *
 * Last, the counted words of the window once in each tier (zh, then en), on
 * a tree of its own per tier: the sentences that count what was copied, cut,
 * pasted, moved, skipped, trashed, deleted or restored, and the counts of the
 * status line, of the sidebar's trash and of the question before the trash
 * is emptied. In the zh tier they are the Chinese the window has always
 * said; in the en tier one entry reads "1 item" and two read "2 items".
 * The words the window draws (and not only keeps in its message) are read
 * back from one drawn frame. */
#define _POSIX_C_SOURCE 200809L
#include "files_ui.h"
#include "file_browser_test.h"
#include "desktop_lang.h"
#include "ui_lang.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int checks, failed, skipped;

#define CHECK(condition, what, ...) do {		\
	++checks;					\
	if (!(condition)) {				\
		++failed;				\
		printf("FAIL line %d: " what "\n", __LINE__, ##__VA_ARGS__); \
	}						\
} while (0)

#define CHECK_STR(got, want, what) do {		\
	++checks;					\
	if (strcmp((got), (want)) != 0) {		\
		++failed;				\
		printf("FAIL line %d: %s: got \"%s\", want \"%s\"\n", __LINE__, what, got, want); \
	}						\
} while (0)

#define CHECK_I(got, want, what) do {			\
	long long got_ = (long long)(got), want_ = (long long)(want);	\
	++checks;						\
	if (got_ != want_) {					\
		++failed;					\
		printf("FAIL line %d: %s: got %lld, want %lld\n", __LINE__, what, got_, want_); \
	}							\
} while (0)

/* Drawing is not looked at here by default: the two drawing calls of the
 * surface the window makes, and the folder picture the canvas draws, do
 * nothing. While the capture is armed they keep what was drawn, so a test
 * can look at a dialog's words and colours through draw_window(). */
static int draw_capture;
static struct { int x, y, rgb; } draw_boxes[4096];
static size_t draw_box_count;
static struct { int x, y; uint32_t rgb; char text[512]; int size; } draw_labels[1024];
static size_t draw_label_count;

void box(struct surface *s, int x, int y, int width, int height, int radius, uint32_t rgb)
{
	(void)s;
	(void)width;
	(void)height;
	(void)radius;
	if (draw_capture && draw_box_count < sizeof(draw_boxes) / sizeof(draw_boxes[0])) {
		draw_boxes[draw_box_count].x = x;
		draw_boxes[draw_box_count].y = y;
		draw_boxes[draw_box_count].rgb = (int)rgb;
		++draw_box_count;
	}
}

void label(struct surface *s, int x, int y, int width, int size, int lines, uint32_t rgb, const char *text)
{
	(void)s;
	(void)width;
	(void)lines;
	if (draw_capture && draw_label_count < sizeof(draw_labels) / sizeof(draw_labels[0])) {
		draw_labels[draw_label_count].x = x;
		draw_labels[draw_label_count].y = y;
		draw_labels[draw_label_count].rgb = rgb;
		draw_labels[draw_label_count].size = size;
		snprintf(draw_labels[draw_label_count].text, sizeof(draw_labels[draw_label_count].text),
			 "%s", text ? text : "");
		++draw_label_count;
	}
}

void canvas_ui_folder_art(struct surface *s, int x, int y, int size)
{
	(void)s;
	(void)x;
	(void)y;
	(void)size;
}

/* -------------------------------------------------------------------------
 * The text boxes
 * ------------------------------------------------------------------------- */

/* Every byte of `text` typed one after the other. */
static void type_into(struct files_text *box, const char *text)
{
	for (const unsigned char *at = (const unsigned char *)text; *at; ++at)
		CHECK(files_text_byte(box, *at) == 1, "a byte of text is taken");
}

static int box_key(struct files_text *box, const char *sequence)
{
	return files_text_key(box, (const unsigned char *)sequence, strlen(sequence));
}

static int named(const char *sequence, int wanted, int modifiers)
{
	int code = -1, got = -1;

	return files_cursor_key((const unsigned char *)sequence, strlen(sequence), &code, &got) && code == wanted &&
	       got == modifiers;
}

static void test_text_boxes(void)
{
	char text[16], small[8];
	struct files_text box;

	printf("== text boxes\n");
	/* An empty box takes a character longer than what it holds: the first
	 * one typed into the search box. */
	files_text_init(&box, text, sizeof(text));
	CHECK(text[0] == '\0' && !box.length && !box.cursor && !box.overflow, "a new box is empty");
	type_into(&box, "笔");
	CHECK(!strcmp(text, "笔") && box.length == 3 && box.cursor == 3 && box.anchor == 3 && !box.overflow,
	      "a character typed a byte at a time is whole in the box: %s", text);
	type_into(&box, "记");
	CHECK(!strcmp(text, "笔记") && box.cursor == 6, "the second character follows the first: %s", text);

	CHECK(box_key(&box, "\x1b[D") == 1 && box.cursor == 3 && box.anchor == 3, "Left goes back one character");
	CHECK(box_key(&box, "\x1b[H") == 1 && box.cursor == 0, "Home goes to the start");
	CHECK(box_key(&box, "\x1b[1~") == 1 && box.cursor == 0, "the other encoding of Home as well");
	CHECK(box_key(&box, "\x1b[F") == 1 && box.cursor == 6, "End goes to the end");
	CHECK(box_key(&box, "\x1b[4~") == 1 && box.cursor == 6, "the other encoding of End as well");
	CHECK(box_key(&box, "\x1b[C") == 1 && box.cursor == 6, "Right stays at the end");
	CHECK(box_key(&box, "\x1bOC") == 1 && box.cursor == 6, "the arrows as ESC O C are known too");
	CHECK(box_key(&box, "\x1b[A") == 0 && box.cursor == 6, "Up and Down are not the box's own");

	/* With Shift the cursor keys select; what is typed then replaces the selection. */
	CHECK(box_key(&box, "\x1b[1;2D") == 1 && box.cursor == 3 && box.anchor == 6,
	      "Shift+Left selects the character before the caret");
	type_into(&box, "a");
	CHECK(!strcmp(text, "笔a") && box.length == 4 && box.cursor == 4 && box.anchor == 4, "typing replaces the selection: %s", text);
	CHECK(box_key(&box, "\x1b[1;5D") == 1 && box.cursor == 3 && box.anchor == 3, "Ctrl+Shift+Left goes back one character");
	CHECK(box_key(&box, "\x1b[1;2D") == 1 && box.cursor == 0 && box.anchor == 3, "Shift+Left selects back to the start");
	CHECK(box_key(&box, "\x1b[127;5u") == 0 && box.cursor == 0 && box.anchor == 3,
	      "a sequence that is not a cursor key is left alone");
	type_into(&box, "文");
	CHECK(!strcmp(text, "文a") && box.length == 4 && box.cursor == 3, "the selection gives way to one character: %s", text);

	CHECK(box_key(&box, "\x1b[3~") == 1 && !strcmp(text, "文") && box.cursor == 3, "Delete takes the character under the caret");
	CHECK(files_text_byte(&box, 127) == 1 && !strcmp(text, "") && box.length == 0,
	      "Backspace removes the character before the caret");
	CHECK(files_text_byte(&box, 8) == 1 && box.length == 0, "Backspace in an empty box is harmless");
	CHECK(box_key(&box, "\x1b[3~") == 1 && box.length == 0, "Delete in an empty box is harmless");
	CHECK(box_key(&box, "\x1b[D") == 1 && box.cursor == 0, "Left in an empty box is harmless");

	files_text_set(&box, "旧的名字");
	CHECK(!strcmp(text, "旧的名字") && box.cursor == box.length, "files_text_set() puts the caret at the end");
	CHECK(files_text_byte(&box, '\t') == 0 && files_text_byte(&box, 27) == 0 && files_text_byte(&box, '\r') == 0,
	      "Tab, Esc and Enter are not taken by the box");
	CHECK(files_text_byte(&box, 1) == 1 && box.cursor == box.length && box.anchor == 0, "Ctrl+A selects all");
	CHECK(files_text_byte(&box, 21) == 1 && box.length == 0 && text[0] == '\0', "Ctrl+U clears the box");

	/* What does not fit is refused as a whole and says so; the next insertion
	 * that fits clears the flag. */
	files_text_init(&box, small, sizeof(small));
	files_text_set(&box, "abcd");
	type_into(&box, "中文");
	CHECK(!strcmp(small, "abcd中") && box.length == 7 && box.overflow, "four bytes hold one character of three, not two: %s", small);
	files_text_select_all(&box);
	type_into(&box, "文");
	CHECK(!strcmp(small, "文") && box.length == 3 && !box.overflow, "in place of the selection it goes in: %s", small);
	files_text_select_all(&box);
	CHECK(files_text_insert(&box, "一二三") == -1 && box.overflow && !strcmp(small, "文"), "nine bytes never fit in eight");
	files_text_select_all(&box);
	CHECK(files_text_insert(&box, "x") == 0 && !strcmp(small, "x") && !box.overflow && box.cursor == 1,
	      "what fits after that goes in and clears the flag");

	/* A damaged character is dropped as a whole, the bytes after its lead byte included. */
	files_text_init(&box, text, sizeof(text));
	type_into(&box, "a");
	CHECK(files_text_byte(&box, 0xe7) == 1 && files_text_byte(&box, 'b') == 1 && !strcmp(text, "ab"),
	      "a lead byte followed by a plain letter drops the broken character and keeps the letter: %s", text);
	CHECK(files_text_byte(&box, 0x80) == 1 && !strcmp(text, "ab"), "a continuation byte on its own adds nothing");
	type_into(&box, "\xf0\x9f\x98\x80");
	CHECK(box.length == 6 && box.cursor == 6 && !strcmp(text, "ab\xf0\x9f\x98\x80"), "a character of four bytes is one character");

	files_text_set(&box, "a笔记z");
	CHECK(files_text_after(&box, 0) == 1 && files_text_after(&box, 1) == 4 && files_text_after(&box, 4) == 7 &&
	      files_text_after(&box, 7) == 8 && files_text_after(&box, 8) == 8, "after() steps over whole characters");
	CHECK(files_text_before(&box, 8) == 7 && files_text_before(&box, 7) == 4 && files_text_before(&box, 4) == 1 &&
	      files_text_before(&box, 1) == 0 && files_text_before(&box, 0) == 0, "before() steps back over whole characters");
	CHECK(files_text_before(&box, 99) == 8, "an offset beyond the text is the end");

	CHECK(named("\x1b[A", FILES_KEY_UP, 0), "Up without modifiers");
	CHECK(named("\x1b[1;5A", FILES_KEY_UP, FILES_MOD_CTRL), "Ctrl+Up");
	CHECK(named("\x1b[1;2B", FILES_KEY_DOWN, FILES_MOD_SHIFT), "Shift+Down");
	CHECK(named("\x1b[1;6D", FILES_KEY_LEFT, FILES_MOD_SHIFT | FILES_MOD_CTRL), "Ctrl+Shift+Left");
	CHECK(named("\x1b[3;3~", FILES_KEY_DELETE, FILES_MOD_ALT), "Alt+Delete");
	CHECK(named("\x1b" "OF", FILES_KEY_END, 0), "End as ESC O F");
	CHECK(named("\x1b[7~", FILES_KEY_HOME, 0), "Home as ESC [ 7~");
	CHECK(!named("\x1b[5~", FILES_KEY_UP, 0), "Page Up is not a cursor key here");
	CHECK(!named("\x1b[11~", FILES_KEY_UP, 0), "F2 is not a cursor key");
	CHECK(!named("x", FILES_KEY_UP, 0), "one byte is not a cursor key");
	CHECK(!named("\x1b[1;2P", FILES_KEY_UP, 0), "a function key with a modifier is not one either");
}

/* -------------------------------------------------------------------------
 * The window on a real directory tree
 * ------------------------------------------------------------------------- */

static struct files_ui *view;
static const struct files_ui_host host = { NULL, 0, 0 };
/* top is the root of the tree of the test, resolved, and root_id is what
 * identifies it as a folder. */
static char top[PATH_MAX], home[PATH_MAX], project[PATH_MAX], deep[PATH_MAX], trash_files[PATH_MAX],
	  trash_info[PATH_MAX];
static struct stat root_id;

/* out takes "<directory>/<name>". A path that would not fit is left empty and
 * said, never cut short. */
static void under(char *out, const char *directory, const char *name)
{
	size_t a = strlen(directory), b = strlen(name);

	if (a + b + 2 > PATH_MAX) {
		printf("FAIL: %s/%s is a path too long\n", directory, name);
		++failed;
		out[0] = '\0';
		return;
	}
	memcpy(out, directory, a);
	out[a] = '/';
	memcpy(out + a + 1, name, b + 1);
}

static void make_dir(const char *path)
{
	if (mkdir(path, 0700) != 0 && errno != EEXIST) {
		printf("FAIL: %s cannot be made: %s\n", path, strerror(errno));
		++failed;
	}
}

static void make_file(const char *path, const char *text)
{
	FILE *file = fopen(path, "w");

	if (!file || !fputs(text, file)) {
		printf("FAIL: %s cannot be written: %s\n", path, strerror(errno));
		++failed;
	}
	if (file)
		fclose(file);
}

static int exists(const char *path)
{
	struct stat info;

	return lstat(path, &info) == 0;
}

static int is_dir(const char *path)
{
	struct stat info;

	return lstat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* The content of a small file, or "?" when it cannot be read. */
static const char *content(const char *path)
{
	static char text[64];
	FILE *file = fopen(path, "r");
	size_t got;

	if (!file)
		return "?";
	got = fread(text, 1, sizeof(text) - 1, file);
	fclose(file);
	text[got] = '\0';
	return text;
}

/* How many entries a directory has. */
static int entries_in(const char *path)
{
	DIR *directory = opendir(path);
	struct dirent *entry;
	int count = 0;

	if (!directory)
		return -1;
	while ((entry = readdir(directory)) != NULL)
		if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
			++count;
	closedir(directory);
	return count;
}

/* The tree the window works on: the folders of the user, and 项目 with a
 * folder of forty files in it. The trash is where the desktop puts it. */
static void make_tree(void)
{
	char path[PATH_MAX], data[PATH_MAX], config[PATH_MAX];

	under(data, home, ".local");
	under(config, home, ".config");
	make_dir(home);
	make_dir(data);
	under(data, home, ".local/share");
	make_dir(data);
	make_dir(config);
	for (int i = 0; i < 4; ++i) {
		static const char *const folders[] = { "下载", "图片", "文档", "音乐" };

		under(path, home, folders[i]);
		make_dir(path);
	}
	make_dir(project);
	make_dir(deep);
	under(path, project, "1资料.txt");
	make_file(path, "资料一");
	under(path, project, "2计划.md");
	make_file(path, "计划");
	under(path, project, "3表格.csv");
	make_file(path, "表格");
	for (int i = 1; i <= 40; ++i) {
		char name[32];

		snprintf(name, sizeof(name), "第%02d号.txt", i);
		under(path, deep, name);
		make_file(path, "x");
	}
	under(path, home, "自述.txt");
	make_file(path, "自述");
	under(path, home, ".隐藏.txt");
	make_file(path, "隐藏");
	under(trash_files, data, "Trash/files");
	under(trash_info, data, "Trash/info");
	setenv("HOME", home, 1);
	setenv("XDG_DATA_HOME", data, 1);
	setenv("XDG_CONFIG_HOME", config, 1);
}

static int row_of(const char *name)
{
	for (size_t i = 0; i < view->browser.total_count; ++i) {
		const struct file_entry *entry = file_browser_entry(&view->browser, i);

		if (entry && !strcmp(entry->name, name))
			return (int)i;
	}
	return -1;
}

static int focus_index(void)
{
	return view->browser.total_count ? (int)(view->browser.offset + view->browser.selected) : -1;
}

static int selected_count(void)
{
	return (int)file_browser_selected_count(&view->browser);
}

static int is_selected(const char *name)
{
	int index = row_of(name);

	return index >= 0 && file_browser_is_selected(&view->browser, (size_t)index);
}

/* The list row of entry `index` as it is shown: it has to be on screen. */
static int row_y(int index)
{
	return 152 + 30 + 40 * (index - (int)view->scroll) + 20;
}

/* -------------------------------------------------------------------------
 * Guards: the test changes nothing outside the tree it made
 * ------------------------------------------------------------------------- */

/* The test stops at once, before anything reaches the window, and the tree of
 * the test is left as it is for whoever runs it to look at. */
static _Noreturn void stop_test(const char *what, const char *path)
{
	char real[PATH_MAX];

	if (!realpath(path, real))
		snprintf(real, sizeof(real), "? (%s)", strerror(errno));
	printf("STOP: %s: %s\n", what, path);
	printf("STOP: that is %s, outside the root of the test, which is %s\n", real, top);
	printf("STOP: nothing was done there, and the tree of the test is left as it is\n");
	printf("test_files_ui: FAIL\n");
	exit(1);
}

/* Whether a path is the root of the test or inside it, judged by what the files
 * are and not by how the path is spelled: the path is resolved first, so that
 * no ".." and no symbolic link is left in it, and then the device and inode of
 * every folder on the way up are compared with those of the root. */
static int inside_root(const char *path)
{
	char real[PATH_MAX], *slash;
	struct stat here;

	if (!path[0] || !realpath(path, real) || stat(real, &here) != 0)
		return 0;
	for (;;) {
		if (here.st_dev == root_id.st_dev && here.st_ino == root_id.st_ino)
			return 1;
		slash = strrchr(real, '/');
		if (!slash || (slash == real && !slash[1]))
			return 0;
		if (slash == real)
			slash[1] = '\0';
		else
			*slash = '\0';
		if (stat(real, &here) != 0)
			return 0;
	}
}

/* Whether a file the next input would make or change is inside the root. A
 * file that is there is judged by inside_root() alone: a link that is there
 * and leads outside is outside, whatever folder it lies in. One that is not
 * there yet (the new name of a rename, a folder to be made) would be made in
 * the folder above it, so that folder is judged instead, and the one above it
 * up to the first that is there, as long as no step left out goes up again.
 * What cannot be told is outside. */
static int target_inside(const char *path)
{
	char above[PATH_MAX], *slash;
	struct stat info;

	if (strlen(path) >= sizeof(above))
		return 0;
	strcpy(above, path);
	for (;;) {
		if (lstat(above, &info) == 0)
			return inside_root(above);
		if (errno != ENOENT && errno != ENOTDIR)
			return 0;
		slash = strrchr(above, '/');
		if (!slash || slash == above || !strcmp(slash + 1, ".."))
			return 0;
		*slash = '\0';
	}
}

/* The folder the window is in, resolved, is the root of the test or inside it. */
static void window_inside(void)
{
	const char *path = file_browser_path(&view->browser);

	if (!inside_root(path))
		stop_test("the window is in a folder", path);
}

/* Where a trashed entry goes back to, as the record the trash keeps of it says
 * (its Path line, with its %XX escapes undone), resolved: 1 inside the root of
 * the test, 0 outside it. -1 when no record names a place, `path` then being
 * the record that would have. The place is judged by target_inside(), not by
 * inside_root() alone: while an entry waits in the trash its place is often
 * empty, and a place that is not there is judged by the folder above it. */
static int restores_inside(const char *name, char path[PATH_MAX])
{
	char info[PATH_MAX + 16], line[PATH_MAX], *at, *to;
	FILE *file;

	if (strlen(name) + 1 + sizeof(".trashinfo") > sizeof(info))
		goto no_record;
	under(info, trash_info, name);
	memcpy(info + strlen(info), ".trashinfo", sizeof(".trashinfo"));
	file = fopen(info, "r");
	if (!file)
		goto no_record;
	while (fgets(line, sizeof(line), file)) {
		if (strncmp(line, "Path=", 5))
			continue;
		at = line + 5;
		at[strcspn(at, "\r\n")] = '\0';
		for (to = path; *at; ++at) {
			if (at[0] == '%' && isxdigit((unsigned char)at[1]) && isxdigit((unsigned char)at[2])) {
				int high = isdigit((unsigned char)at[1]) ? at[1] - '0' : (at[1] | 32) - 'a' + 10;
				int low = isdigit((unsigned char)at[2]) ? at[2] - '0' : (at[2] | 32) - 'a' + 10;

				*to++ = (char)(high * 16 + low);
				at += 2;
			} else
				*to++ = *at;
			if (to - path >= PATH_MAX - 1)
				break;
		}
		*to = '\0';
		fclose(file);
		return target_inside(path);
	}
	fclose(file);
no_record:
	if (strlen(name) + 1 + sizeof(".trashinfo") <= sizeof(info)) {
		under(info, trash_info, name);
		memcpy(info + strlen(info), ".trashinfo", sizeof(".trashinfo"));
	} else
		info[0] = '\0';
	snprintf(path, PATH_MAX, "%s", info);
	return -1;
}

/* The name box has the keys, or a dialog is asking about the name in it: what
 * would be made or renamed is "<the folder on show>/<the name in the box>",
 * and for a rename the entry the name is given for as well. */
static void name_inside(void)
{
	char path[PATH_MAX];
	int renaming = view->name_old[0] != 0;

	if (view->focus != FILES_FOCUS_NAME && !(renaming && view->focus == FILES_FOCUS_DIALOG))
		return;
	if (view->name_box.buf[0]) {
		under(path, file_browser_path(&view->browser), view->name_box.buf);
		if (!target_inside(path))
			stop_test("the name in the name box would make or change", path);
	}
	if (renaming) {
		under(path, file_browser_path(&view->browser), view->name_old);
		if (!target_inside(path))
			stop_test("the next input would rename", path);
	}
}

/* The two folders of the trash, as the test made room for them and as the
 * engine names them: emptying the trash and deleting an entry for good change
 * both. */
static void trash_inside(void)
{
	const char *folders[4] = { trash_files, trash_info, "", "" };
	char engine[2][PATH_MAX];

	if (file_browser_trash_dir(&view->browser, engine[0], engine[1]) == 0) {
		folders[2] = engine[0];
		folders[3] = engine[1];
	}
	for (size_t i = 0; i < 4; ++i)
		if (folders[i][0] && !target_inside(folders[i]))
			stop_test("the trash of the window is", folders[i]);
}

/* Everything the next input could change is inside the root as well, each one
 * resolved on its own: the folder on show (a new folder is made in it, a paste
 * goes into it); each entry the window would act on, which is every selected
 * entry and the entry under the keyboard focus (Enter and a rename take that
 * one whether it is selected or not); where a trashed one would go back to;
 * the name in the name box; and the folders of the trash. */
static void targets_inside(void)
{
	const struct file_browser *b = &view->browser;
	int focus = focus_index(), back;
	char path[PATH_MAX];

	window_inside();
	for (size_t i = 0; i < b->total_count; ++i) {
		const struct file_entry *entry = file_browser_entry(b, i);

		if (!entry || (!file_browser_is_selected(b, i) && (int)i != focus))
			continue;
		under(path, file_browser_path(b), entry->name);
		if (!inside_root(path))
			stop_test("the next input would act on", path);
		if (!b->in_trash)
			continue;
		back = restores_inside(entry->name, path);
		if (back < 0)
			stop_test("the next input would put a trashed entry back, and the record of where cannot be read:",
				  path);
		if (!back)
			stop_test("the next input would put a trashed entry back to", path);
	}
	name_inside();
	trash_inside();
}

/* Every input of the test goes through one of click(), context(), key(),
 * sequence() and arrow(), and each of them looks first at what the input
 * could change. (The wheel and a drag only move the list and its selection:
 * the input after them looks at that selection.) */
static void click(int x, int y, int ctrl, int shift)
{
	targets_inside();
	files_ui_click(view, host, x, y, ctrl, shift);
}

/* A right click, at a point of the window. */
static void context(int x, int y)
{
	targets_inside();
	files_ui_context(view, host, x, y);
}

/* A key press (W5): any key puts a pending double click away now, so the
 * window keeps the row of its last click only until the keyboard touches
 * it. The inputs of the test come faster than anyone could click twice, so
 * before the test clicks a row in another listing, this one presses a key
 * -- the refresh, which changes nothing else -- to see to it that that is
 * a first click. */
static void key(int value);

static void break_double_click(void)
{
	key(18);
}

/* A click on the row of `name`, once, or twice at once (which opens it). */
static void click_entry(const char *name, int ctrl, int shift, int twice)
{
	int index = row_of(name);

	CHECK(index >= 0, "the listing has \"%s\"", name);
	if (index < 0)
		return;
	click(600, row_y(index), ctrl, shift);
	if (twice)
		click(600, row_y(index), 0, 0);
}

static void key(int value)
{
	targets_inside();
	files_ui_key(view, host, (unsigned char)value);
}

static void sequence(const char *bytes)
{
	targets_inside();
	files_ui_sequence(view, host, (const unsigned char *)bytes, strlen(bytes));
}

/* A cursor key the owner of the window knows itself (the console's arrows). */
static void arrow(enum files_ui_arrow direction, int shift, int ctrl)
{
	targets_inside();
	files_ui_arrow(view, host, direction, shift, ctrl);
}

static void type(const char *text)
{
	for (const unsigned char *at = (const unsigned char *)text; *at; ++at)
		key(*at);
}

/* The tools of the toolbar and the places of the sidebar, in window pixels. */
static void click_tool(int x)
{
	click(x, 78, 0, 0);
}

static void click_place(int place)
{
	click(96, 180 + 44 * place + 19, 0, 0);
}

/* A context menu on the row of `name` (NULL: the blank part of the list). */
static void context_on(const char *name)
{
	if (!name) {
		context(600, 700);
		return;
	}
	click_entry(name, 0, 0, 0);
	context(600, row_y(row_of(name)));
}

/* Whether the menu on show offers `action`, and which row it is (-1: none). */
static int menu_row(enum files_action action)
{
	for (size_t i = 0; i < view->item_count; ++i)
		if (view->items[i].action == action)
			return (int)i;
	return -1;
}

/* The row of the menu on show that runs `action`. */
static void menu_click(enum files_action action)
{
	int index = menu_row(action), y = 6;

	CHECK(view->menu != FILES_MENU_NONE && index >= 0, "the menu offers action %d", (int)action);
	if (view->menu == FILES_MENU_NONE || index < 0)
		return;
	for (int i = 0; i < index; ++i)
		y += 34 + (view->items[i].separator ? 9 : 0);
	click(view->menu_x + 124, view->menu_y + y + 17, 0, 0);
}

/* A button of the dialog on show: 0 is the first (替换, or the destructive one),
 * and the last is 取消. */
static void dialog_choose(int item)
{
	int count = view->dialog == FILES_DIALOG_DELETE || view->dialog == FILES_DIALOG_EMPTY ? 2 :
	       view->dialog == FILES_DIALOG_MERGE ? 3 :
	       view->dialog == FILES_DIALOG_EJECT_BUSY ? 1 :
	       view->dialog_no_replace &&
	       (view->dialog == FILES_DIALOG_MERGE_ASK || view->dialog == FILES_DIALOG_PASTE ||
		view->dialog == FILES_DIALOG_RENAME || view->dialog == FILES_DIALOG_RESTORE) ? 3 : 4;
	int width = count * 124 + (count - 1) * 8;

	CHECK(view->dialog != FILES_DIALOG_NONE, "a dialog is on show");
	if (view->dialog == FILES_DIALOG_NONE || item >= count)
		return;
	click((1100 - width) / 2 + item * 132 + 62, 413 + 22, 0, 0);
}

/* -------------------------------------------------------------------------
 * What a dialog drew: the window drawn once on a plain surface, with the
 * capture armed, and the buttons, their colours and the body read back.
 * ------------------------------------------------------------------------- */

/* Draws the window once, one of the window's pixels per desktop pixel, and
 * keeps what it drew. */
static void draw_window(void)
{
	static struct surface plain;

	plain.width = 1440;	/* DESKTOP_WIDTH */
	plain.height = 900;	/* DESKTOP_HEIGHT */
	draw_box_count = draw_label_count = 0;
	draw_capture = 1;
	files_ui_draw(view, &plain, 0, 0, "");
	draw_capture = 0;
}

/* How many buttons the dialog on show has (the same arithmetic the window
 * uses, for picking its buttons and their span out of what was drawn). */
static int dialog_button_count(void)
{
	return view->dialog == FILES_DIALOG_DELETE || view->dialog == FILES_DIALOG_EMPTY ? 2 :
	       view->dialog == FILES_DIALOG_MERGE ? 3 :
	       view->dialog == FILES_DIALOG_EJECT_BUSY ? 1 :
	       view->dialog_no_replace &&
	       (view->dialog == FILES_DIALOG_MERGE_ASK || view->dialog == FILES_DIALOG_PASTE ||
		view->dialog == FILES_DIALOG_RENAME || view->dialog == FILES_DIALOG_RESTORE) ? 3 : 4;
}

/* The labels of the dialog's buttons: the exact height they sit at, inside
 * the span the dialog's buttons occupy (the list draws its own labels
 * elsewhere, under the very same pixels). */
static int dialog_button_labels(char out[][128], int cap)
{
	int count = dialog_button_count();
	int width = count * 124 + (count - 1) * 8;
	int x0 = (1100 - width) / 2, n = 0;

	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].y >= 425 && draw_labels[i].y <= 429 &&
		    draw_labels[i].x >= x0 && draw_labels[i].x < x0 + width && n < cap) {
			snprintf(out[n], 128, "%s", draw_labels[i].text);
			++n;
		}
	return n;
}

/* How many of the dialog's buttons carry the danger colour (WARN). */
static int dialog_warn_buttons(void)
{
	int count = dialog_button_count();
	int width = count * 124 + (count - 1) * 8;
	int x0 = (1100 - width) / 2, n = 0;

	for (size_t i = 0; i < draw_box_count; ++i)
		if (draw_boxes[i].y == 413 && draw_boxes[i].x >= x0 && draw_boxes[i].x < x0 + width &&
		    draw_boxes[i].rgb == (int)0x924525)
			++n;
	return n;
}

/* The body of the dialog on show (the wide lines under its title). */
static const char *dialog_body(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].x >= 290 && draw_labels[i].x <= 300 &&
		    draw_labels[i].y >= 290 && draw_labels[i].y <= 320)
			return draw_labels[i].text;
	return "";
}

/* Opens `name` in the folder on show with Enter. */
static void open_entry(const char *name)
{
	click_entry(name, 0, 0, 0);
	view->entered = 0;
	key('\r');
}

static void test_window(void)
{
	static const int errnos[] = { EACCES, EPERM, ENOENT, ENAMETOOLONG, EEXIST, ENOTDIR, EISDIR, ENOTEMPTY, EBUSY,
				      EROFS, ENOSPC, EDQUOT, EXDEV, ELOOP, ESTALE, EINVAL, ENOMEM, EIO, ENOTSUP, ETXTBSY,
				      EMFILE, ENFILE, EAGAIN, 999999 };
	char title[128], wanted[PATH_MAX + 32], path[PATH_MAX], kept[PATH_MAX], locked[PATH_MAX], documents[PATH_MAX],
	     twin[PATH_MAX], forged[PATH_MAX], info_text[PATH_MAX + 128];
	const char *base;
	size_t trash_base;
	struct canvas_text_field field;

	printf("== window\n");
	make_tree();
	view = files_ui_open(home, 0);
	CHECK(view != NULL, "the window opens on the home");
	if (!view)
		return;
	files_ui_title(view, title, sizeof(title));
	CHECK_STR(title, "文件管理器 · 主目录", "the title names the place");
	CHECK_I(view->browser.total_count, 6, "six entries at home: the five folders, then one file");
	CHECK_I(focus_index(), 0, "the first entry has the keyboard focus");
	CHECK_I(selected_count(), 0, "nothing is selected to begin with");
	CHECK_I(view->browser.show_hidden, 0, "hidden entries are not shown to begin with");

	/* The arrow keys: Down and Up move, with Shift they extend the selection,
	 * Home and End go to the ends. */
	arrow(FILES_ARROW_DOWN, 0, 0);
	CHECK_I(focus_index(), 1, "Down moves the focus to the second entry");
	CHECK_I(selected_count(), 1, "and selects that entry alone");
	sequence("\x1b[1;2B");
	CHECK_I(focus_index(), 2, "Shift+Down moves the focus on");
	CHECK_I(selected_count(), 2, "and keeps the entry before selected");
	sequence("\x1b[H");
	CHECK_I(focus_index(), 0, "Home goes to the first entry");
	CHECK_I(selected_count(), 1, "and selects it alone");
	sequence("\x1b[F");
	CHECK_I(focus_index(), 5, "End goes to the last entry");
	sequence("\x1b[A");
	CHECK_I(focus_index(), 4, "Up moves back one entry");
	sequence("\x1b[1;2H");
	CHECK(selected_count() == 5 && is_selected("下载") && is_selected("项目"), "Shift+Home selects back to the first entry: %d",
	      selected_count());

	/* Enter opens the folder under the focus; Backspace and Left go up. */
	click_entry("项目", 0, 0, 0);
	key('\r');
	CHECK_I(view->entered, 1, "Enter into a folder says so to the owner");
	CHECK_I(view->browser.depth, 2, "the folder is open");
	CHECK_STR(file_browser_path(&view->browser), project, "it is the one that had the focus");
	files_ui_title(view, title, sizeof(title));
	CHECK_STR(title, "文件管理器 · 项目", "the title names the folder");
	CHECK_I(view->browser.total_count, 4, "its four entries: the folder first");
	CHECK_I(focus_index(), 0, "the focus is on the first entry of the folder");
	key(127);
	CHECK_I(view->browser.depth, 1, "Backspace goes up to the home");
	/* Up from the folder the window started in goes to what contains it, with
	 * the folder under the focus: the engine's way of going up. What contains
	 * the tree of the test is not the test's, so the window is taken back down
	 * at once (and the guards would stop the test one step further up). */
	arrow(FILES_ARROW_LEFT, 0, 0);
	CHECK_STR(file_browser_path(&view->browser), top, "Left goes up from there too, to the folder that contains it");
	CHECK_I(focus_index(), 0, "with the folder it came from under the focus");
	files_ui_title(view, title, sizeof(title));
	base = strrchr(top, '/');
	snprintf(wanted, sizeof(wanted), "文件管理器 · %s", base ? base + 1 : top);
	CHECK_STR(title, wanted, "and the title names the folder on show");
	open_entry("home");
	CHECK_STR(file_browser_path(&view->browser), home, "Enter opens it again");

	/* Back and Forward of the toolbar walk the history. */
	CHECK(file_browser_can_back(&view->browser) && !file_browser_can_forward(&view->browser),
	      "after coming back down, Back is open and Forward is not");
	click_tool(36);
	CHECK_STR(file_browser_path(&view->browser), top, "Back returns to the folder above");
	click_tool(84);
	CHECK_STR(file_browser_path(&view->browser), home, "Forward comes back down");
	for (int step = 0; step < 3 && file_browser_can_back(&view->browser); ++step)
		click_tool(36);
	CHECK_STR(file_browser_path(&view->browser), project,
		  "Back walks back through the history to the folder that was left with Backspace");
	click_tool(84);
	CHECK_STR(file_browser_path(&view->browser), home, "and Forward walks it again");
	click_tool(36);
	open_entry("子目录");
	CHECK_STR(file_browser_path(&view->browser), deep, "Enter opens the folder that had the focus");
	/* The crumbs are placed when the window is painted, so they are clicked
	 from the frame preview (test_files_ui.py), not here. */

	/* The long folder: the wheel, Home, Ctrl+Down, Shift+End, a drag over the rows. */
	CHECK_I(view->browser.total_count, 40, "forty files in it");
	CHECK_I(view->scroll, 0, "the list starts at its top");
	CHECK_I(files_ui_wheel(view, host, 600, 120, -1), 0, "the wheel above the list is not the list's");
	CHECK_I(files_ui_wheel(view, host, 600, 400, -1), 1, "the wheel over the list moves it");
	CHECK_I(view->scroll, 3, "by three rows");
	for (int i = 0; i < 30; ++i)
		files_ui_wheel(view, host, 600, 400, -1);
	CHECK_I(view->scroll, 28, "and it stops at its end");
	CHECK_I(files_ui_wheel(view, host, 600, 400, -1), 0, "where another notch moves nothing");
	CHECK_I(files_ui_wheel(view, host, 600, 400, 1), 1, "the other way moves it back");
	CHECK_I(view->scroll, 25, "to the twenty-fifth row");
	sequence("\x1b[H");
	CHECK_I(focus_index(), 0, "Home goes to the first entry");
	CHECK_I(view->scroll, 0, "and scrolls back to the top");
	sequence("\x1b[1;5B");
	CHECK_I(focus_index(), 12, "Ctrl+Down goes down a page");
	CHECK_I(view->scroll, 1, "and keeps the focus on screen");
	CHECK_I(files_ui_drag(view, host, 600, row_y(8), 600, row_y(12)), 1, "a drag over the rows selects a range");
	CHECK_I(selected_count(), 5, "from where it went down to where it is");
	sequence("\x1b[1;2F");
	CHECK_I(focus_index(), 39, "Shift+End goes to the last entry");
	CHECK_I(view->scroll, 28, "scrolling the end of the list into view");
	CHECK(selected_count() > 5 && is_selected("第40号.txt"), "and the selection reaches it: %d", selected_count());
	key(' ');
	CHECK(!is_selected("第40号.txt"), "Space takes the entry under the focus out of the selection");
	key(1);
	CHECK_I(selected_count(), 40, "Ctrl+A selects every entry, shown or not");
	sequence("\x1b[H");
	CHECK_I(selected_count(), 1, "Home selects the first entry alone");
	click_entry("第05号.txt", 0, 0, 0);
	CHECK_I(selected_count(), 1, "a plain click selects that entry alone");
	CHECK_I(focus_index(), 4, "the one that was clicked");

	/* A click with Ctrl toggles one entry, with Shift it takes a range. */
	sequence("\x1b[H");
	click_entry("第02号.txt", 1, 0, 0);
	CHECK(is_selected("第01号.txt") && is_selected("第02号.txt"), "Ctrl+click adds the entry to the selection");
	CHECK_I(selected_count(), 2, "so two are selected");
	click_entry("第02号.txt", 1, 0, 0);
	CHECK(!is_selected("第02号.txt") && is_selected("第01号.txt"), "Ctrl+click again takes it out");
	click_entry("第02号.txt", 0, 0, 0);
	click_entry("第06号.txt", 0, 1, 0);
	CHECK(!is_selected("第01号.txt") && is_selected("第02号.txt") && is_selected("第06号.txt") && selected_count() == 5,
	      "Shift+click takes the range from the anchor to the entry");
	/* W5: with Ctrl as well, the range joins the selection and what was
	 * selected stays; the anchor keeps its place, so extending again
	 * still runs from it. */
	click_entry("第04号.txt", 1, 0, 0);
	CHECK(!is_selected("第04号.txt") && selected_count() == 4, "Ctrl+click takes one entry of the range out");
	click_entry("第08号.txt", 1, 1, 0);
	CHECK(is_selected("第04号.txt") && is_selected("第07号.txt") && is_selected("第08号.txt") &&
	      !is_selected("第09号.txt") && selected_count() == 7,
	      "Ctrl+Shift+click adds the range from the anchor to the row, the taken entry back in");
	click_entry("第01号.txt", 1, 1, 0);
	CHECK(is_selected("第01号.txt") && selected_count() == 8,
	      "extending the other way runs from the same anchor");
	sequence("\x1b[H");
	file_browser_select_clear(&view->browser);
	click_entry("第05号.txt", 1, 1, 0);
	CHECK(is_selected("第01号.txt") && is_selected("第02号.txt") && is_selected("第03号.txt") &&
	      is_selected("第04号.txt") && is_selected("第05号.txt") && selected_count() == 5,
	      "without an anchor Ctrl+Shift+click is the plain Shift range");
	key(127);
	CHECK_STR(file_browser_path(&view->browser), project, "Backspace goes up");

	/* Delete puts the entry under the focus into the trash; the message names it. */
	under(kept, project, "3表格.csv");
	click_entry("3表格.csv", 0, 0, 0);
	sequence("\x1b[3~");
	under(path, trash_files, "3表格.csv");
	CHECK(is_dir(trash_files) && exists(path), "Delete puts the file into the trash");
	CHECK(!exists(kept), "and it is gone from its folder");
	under(kept, trash_info, "3表格.csv.trashinfo");
	CHECK(exists(kept), "with what the trash needs to put it back");
	CHECK_STR(view->message, "已把「3表格.csv」移到回收站。", "the status line says what became of it");
	CHECK_I(file_browser_trash_count(&view->browser), 1, "the trash holds one entry");
	CHECK_I(view->browser.total_count, 3, "the folder has three entries left");

	/* F2 renames the entry under the focus, whichever way the key comes. */
	under(kept, project, "1资料.txt");
	under(path, project, "三.txt");
	click_entry("1资料.txt", 0, 0, 0);
	sequence("\x1bOQ");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "F2 puts the keys into the name box");
	CHECK_STR(view->name_box.buf, "1资料.txt", "with the name in it");
	CHECK_I(view->name_box.cursor, (int)strlen("1资料"), "the name before the extension is selected");
	CHECK_I(view->name_box.anchor, 0, "from its start");
	type("三");
	CHECK_STR(view->name_box.buf, "三.txt", "typing replaces the selected part");
	key('\r');
	CHECK(exists(path), "Enter renames the file on disk");
	CHECK(!exists(kept), "and under its old name it is gone");
	CHECK_STR(view->message, "已把「1资料.txt」改名为「三.txt」。", "the status line says what became of it");
	CHECK_I(view->focus, FILES_FOCUS_LIST, "and the keys are back with the list");
	sequence("\x1b[[B");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "F2 as the console sends it renames too");
	key(27);
	CHECK_STR(view->message, "已取消重命名。", "Esc leaves the name as it was");
	CHECK_I(view->focus, FILES_FOCUS_LIST, "and goes back to the list");
	sequence("\x1b[11~");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "F2 as ESC [ 11~ renames as well");
	key(27);
	CHECK(exists(path), "and the file is still there, with the name it was given");

	/* Rename onto a name that is taken: a dialog with the three policies and 取消. */
	under(kept, project, "2计划.md");
	sequence("\x1bOQ");
	key(1);
	type("2计划.md");
	key('\r');
	CHECK_I(view->dialog, FILES_DIALOG_RENAME, "a rename onto a taken name asks");
	CHECK_STR(view->dialog_name, "2计划.md", "naming the name that is taken");
	CHECK_I(view->dialog_item, 2, "starting on 自动重命名");
	draw_window();
	/* W4: the question says where the file in the way goes. */
	CHECK_STR(dialog_body(), "这里已经有「2计划.md」。要替换它，还是换一个名字？替换会把原来的项目放进回收站。",
		  "the body asks, and says where the old file goes");
	CHECK_I(view->focus, FILES_FOCUS_DIALOG, "the dialog has the keys");
	CHECK(exists(path) && exists(kept), "nothing has changed yet");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "Esc closes the dialog");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "and the name box is back");
	CHECK_STR(view->name_box.buf, "2计划.md", "with the name that was being typed");
	CHECK_STR(content(kept), "计划", "the file that is in the way is as it was");
	key('\r');
	CHECK_I(view->dialog, FILES_DIALOG_RENAME, "Enter asks again");
	sequence("\x1b[D");
	CHECK_I(view->dialog_item, 1, "Left moves to 跳过");
	key('\r');
	CHECK_STR(view->message, "名字没有改：这里已经有「2计划.md」。", "skipping leaves both files alone");
	CHECK(exists(path), "the file keeps its name");
	CHECK_STR(content(kept), "计划", "and the other keeps its own");
	CHECK_I(view->focus, FILES_FOCUS_LIST, "the name box is gone");
	sequence("\x1bOQ");
	key(1);
	type("2计划.md");
	key('\r');
	dialog_choose(0);
	CHECK(!exists(path), "替换 renames the file onto the taken name");
	CHECK_STR(content(kept), "资料一", "and its content stands under the taken name");
	/* W4: the file that was in the way went into the Trash, with its
	 * record, instead of being taken down, and the status line says so. */
	CHECK_STR(view->message, "已把「三.txt」改名为「2计划.md」，原来的项目在回收站里。",
		  "the status line says what became of it");
	under(path, trash_files, "2计划.md");
	CHECK_STR(content(path), "计划", "the file that was in the way waits in the Trash");
	under(path, trash_info, "2计划.md.trashinfo");
	CHECK(exists(path), "with its record");

	/* A folder is renamed with all of its name selected. */
	under(path, project, "资料库");
	click_entry("子目录", 0, 0, 0);
	sequence("\x1bOQ");
	CHECK_I(view->name_box.anchor, 0, "a folder's name is selected whole");
	CHECK_I(view->name_box.cursor, (int)strlen("子目录"), "to its end");
	type("资料库");
	sequence("\x1b[13;5u");
	CHECK(is_dir(path), "Ctrl+Enter renames the folder on disk, like Enter");
	CHECK_STR(view->message, "已把「子目录」改名为「资料库」。", "the status line says what became of it");
	under(deep, project, "资料库");

	/* A new folder: the name offered is selected, so typing replaces it. */
	under(path, project, "二零二六");
	key(14);
	CHECK_I(view->focus, FILES_FOCUS_NAME, "Ctrl+N opens the name box");
	CHECK_STR(view->name_box.buf, "新建文件夹", "with a name offered");
	CHECK_I(view->name_box.anchor, 0, "selected whole");
	type("二零二六");
	CHECK_STR(view->name_box.buf, "二零二六", "typing replaces the name offered");
	key('\r');
	CHECK(is_dir(path), "Enter makes the folder with its Chinese name");
	CHECK_STR(view->message, "已新建文件夹「二零二六」。", "the status line says so");
	CHECK_I(view->focus, FILES_FOCUS_LIST, "and the keys are back with the list");
	CHECK_I(row_of("二零二六"), 0, "it sorts before the other folder");
	/* The name cannot be empty, have a slash, be . or .., or be taken. */
	key(14);
	key(21);
	key('\r');
	CHECK_STR(view->message, "名字不能为空。", "an empty name is refused with a reason");
	CHECK_I(view->name_error, 1, "the box shows that it was refused");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "and stays");
	CHECK_I(entries_in(project), 3, "no folder was made");
	key(27);
	CHECK_STR(view->message, "已取消，没有新建文件夹。", "Esc gives up on the folder");
	key(14);
	type("/");
	key('\r');
	CHECK_STR(view->message, "名字里不能有「/」。", "a slash in a name is refused with a reason");
	CHECK_I(view->focus, FILES_FOCUS_NAME, "the box stays for another name");
	key(27);
	key(14);
	key(21);
	type(".");
	key('\r');
	CHECK_STR(view->message, "「.」和「..」是系统保留的名字，请换一个。", "a dot is refused with a reason");
	type(".");
	key('\r');
	CHECK_STR(view->message, "「.」和「..」是系统保留的名字，请换一个。", "and two dots");
	key(27);
	key(14);
	key(21);
	type("资料库");
	key('\r');
	CHECK_STR(view->message, "这里已经有叫「资料库」的项目，请换一个名字。", "a name that is taken is refused with a reason");
	key(27);
	CHECK_I(view->focus, FILES_FOCUS_LIST, "Esc closes the box");
	/* The keys of the name box: Home, Delete, Shift+Left, Backspace, and what
	 * the input method is told about the box. */
	key(14);
	type("甲乙丙");
	sequence("\x1b[H");
	type("丁");
	CHECK_STR(view->name_box.buf, "丁甲乙丙", "Home puts the caret at the start");
	sequence("\x1b[3~");
	CHECK_STR(view->name_box.buf, "丁乙丙", "Delete takes the character under the caret");
	sequence("\x1b[1;2D");
	type("戊");
	CHECK_STR(view->name_box.buf, "戊乙丙", "Shift+Left selects the character before the caret, typing replaces it");
	files_ui_focus_field(view, 0, 0, &field);
	CHECK(field.buf == view->name_box.buf && *field.length == strlen(view->name_box.buf) && *field.cursor == 3 &&
	      field.x == 194 && field.y == 184 && field.width == 882, "the input method is told where the name box is and what it holds");
	sequence("\x1b[F");
	key(127);
	key(127);
	key(127);
	CHECK_STR(view->name_box.buf, "", "End, then Backspace three times, empties it");
	CHECK(files_ui_key(view, host, '\t') == FILES_UI_HANDLED && view->focus == FILES_FOCUS_NAME, "Tab does nothing in the box");
	key(27);
	CHECK(!files_ui_focus_field(view, 0, 0, &field), "nothing is told while the list has the keys");
	CHECK_I(entries_in(project), 3, "still no other folder was made");

	/* Copy and paste into another folder. */
	under(kept, project, "甲.txt");
	make_file(kept, "甲甲");
	key(18);
	CHECK_I(view->browser.total_count, 4, "Ctrl+R shows the file made behind the window");
	click_entry("甲.txt", 0, 0, 0);
	key(3);
	CHECK_STR(view->message, "已复制 1 项。", "Ctrl+C copies the selection");
	click_entry("二零二六", 0, 0, 1);
	CHECK_STR(file_browser_path(&view->browser), path, "a double click opens the folder");
	CHECK_I(view->browser.total_count, 0, "it is empty");
	key(22);
	under(kept, file_browser_path(&view->browser), "甲.txt");
	CHECK(exists(kept), "Ctrl+V pastes the copy into the other folder");
	CHECK_STR(content(kept), "甲甲", "with its content");
	CHECK_STR(view->message, "已粘贴 1 项。", "the status line says so");
	/* W5: a key between two clicks is a first click again -- it selects,
	 * it does not open. */
	key(18);
	click_entry("甲.txt", 0, 0, 0);
	key(18);
	click_entry("甲.txt", 0, 0, 0);
	CHECK_STR(file_browser_path(&view->browser), path, "the key put the pending double click away: nothing opened");
	CHECK_I(file_browser_selected_count(&view->browser), 1, "the second click selected the row instead");
	/* W5: a copy pasted where it lies duplicates itself without asking:
	 * the pair it would meet is its own self, and 替换 would replace the
	 * file with its own copy. */
	key(3);
	CHECK_STR(view->message, "已复制 1 项。", "copy it again, in the folder it lies in");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "the paste asks nothing");
	CHECK_STR(view->message, "已粘贴 1 项。", "and says what it did");
	under(kept, file_browser_path(&view->browser), "甲 (2).txt");
	CHECK(exists(kept), "the duplicate stands under a fresh name");
	CHECK_STR(content(kept), "甲甲", "with the copy's content");
	under(kept, file_browser_path(&view->browser), "甲.txt");
	CHECK_STR(content(kept), "甲甲", "and the original as it was");
	/* The focus leaves the duplicate first, so no input lands on what
	 * is about to be taken away. */
	click_entry("甲.txt", 0, 0, 0);
	under(kept, file_browser_path(&view->browser), "甲 (2).txt");
	CHECK(remove(kept) == 0, "the duplicate lets itself be taken away");
	key(18);
	/* The clipboard goes back to the copy that came from 项目, so the
	 * paste below asks about a pair of two different files again. */
	key(127);
	click_entry("甲.txt", 0, 0, 0);
	key(3);
	CHECK_STR(view->message, "已复制 1 项。", "the copy from the other folder is on the clipboard");
	click_entry("二零二六", 0, 0, 1);
	under(kept, file_browser_path(&view->browser), "甲.txt");
	/* The same name again: 取消, 覆盖, 跳过 and 自动重命名. */
	make_file(kept, "改过");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "pasting onto a taken name asks");
	CHECK_STR(view->dialog_name, "甲.txt", "naming it");
	CHECK_I(view->dialog_count, 1, "one name is taken");
	CHECK_I(view->dialog_item, 2, "starting on 自动重命名");
	draw_window();
	/* W4: the question says where the old file goes. */
	CHECK_STR(dialog_body(), "「甲.txt」在这里已经存在。替换会把原来的项目放进回收站。",
		  "the body names the file, and says where the old one goes");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "取消 closes the dialog");
	CHECK_STR(content(kept), "改过", "and changes nothing");
	key(22);
	dialog_choose(0);
	CHECK_STR(content(kept), "甲甲", "覆盖 puts the copy over the file");
	/* W4：被覆盖的旧文件进了回收站，状态行如实说明。 */
	CHECK_STR(view->message, "已替换「甲.txt」，原来的项目在回收站里。",
		  "the status line says so");
	make_file(kept, "改过");
	key(22);
	dialog_choose(1);
	CHECK_STR(content(kept), "改过", "跳过 leaves the file alone");
	CHECK_STR(view->message, "没有粘贴任何项目：同名的项目都跳过了。", "and the status line says so");
	CHECK_I(view->browser.total_count, 1, "nothing was added");
	key(22);
	key('\r');
	CHECK_I(view->browser.total_count, 2, "自动重命名 pastes the copy under another name");
	CHECK_STR(content(kept), "改过", "and the file that was in the way is as it was");
	CHECK_STR(view->message, "已粘贴 1 项。", "the status line says so");
	/* W4: two copies onto files of the same names. The question counts
	 * them and says where the old files go; 替换 puts both into the Trash,
	 * and the status line says so with the count. */
	under(path, project, "乙.txt");
	make_file(path, "乙源");
	under(path, project, "丙.txt");
	make_file(path, "丙源");
	under(path, file_browser_path(&view->browser), "乙.txt");
	make_file(path, "乙处");
	under(path, file_browser_path(&view->browser), "丙.txt");
	make_file(path, "丙处");
	key(127);
	CHECK_STR(file_browser_path(&view->browser), project, "Backspace goes up");
	key(18);
	click_entry("乙.txt", 0, 0, 0);
	click_entry("丙.txt", 1, 0, 0);
	key(3);
	CHECK_STR(view->message, "已复制 2 项。", "Ctrl+C copies both");
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "pasting two copies onto taken names asks");
	CHECK_I(view->dialog_count, 2, "counting both");
	draw_window();
	snprintf(info_text, sizeof(info_text), "要粘贴的项目里有 2 个在这里已经存在，例如「%s」。替换会把原来的项目放进回收站。",
		 row_of("乙.txt") < row_of("丙.txt") ? "乙.txt" : "丙.txt");
	CHECK_STR(dialog_body(), info_text,
		  "the body counts them, names the first of them in the listing, and says where the old files go");
	dialog_choose(0);
	CHECK_STR(view->message, "已替换 2 项，原来的项目在回收站里。",
		  "the status line counts the replaces and says where the old files went");
	under(kept, file_browser_path(&view->browser), "乙.txt");
	CHECK_STR(content(kept), "乙源", "the first copy replaced its old file");
	under(kept, file_browser_path(&view->browser), "丙.txt");
	CHECK_STR(content(kept), "丙源", "and the second its own");
	under(kept, trash_files, "乙.txt");
	CHECK_STR(content(kept), "乙处", "the first old file waits in the Trash");
	under(kept, trash_files, "丙.txt");
	CHECK_STR(content(kept), "丙处", "and the second old file with it");
	under(path, project, "乙.txt");
	CHECK_STR(content(path), "乙源", "the sources stay: a copy moves nothing");
	/* The test takes its four files back out (the focus leaves the rows
	 * that go, so that no input lands on what is gone). */
	click_entry("甲.txt", 0, 0, 0);
	under(kept, file_browser_path(&view->browser), "乙.txt");
	CHECK(remove(kept) == 0, "the first pasted copy lets itself be taken away");
	under(kept, file_browser_path(&view->browser), "丙.txt");
	CHECK(remove(kept) == 0, "and the second");
	key(18);
	key(127);
	under(kept, project, "乙.txt");
	CHECK(remove(kept) == 0, "the first source lets itself be taken away");
	under(kept, project, "丙.txt");
	CHECK(remove(kept) == 0, "and the second source");
	key(18);
	click_entry("二零二六", 0, 0, 1);

	/* W4: a copy of a folder onto a folder of the same name. The question
	 * says 替换 merges the two and that the same-name entries replaced
	 * inside go to the Trash; the status line counts them. */
	key(127);
	under(path, project, "拷源");
	make_dir(path);
	under(kept, path, "同.txt");
	make_file(kept, "拷同");
	under(kept, path, "新.txt");
	make_file(kept, "拷新");
	under(twin, project, "二零二六/拷源");
	make_dir(twin);
	under(kept, twin, "同.txt");
	make_file(kept, "处同");
	under(kept, twin, "留.txt");
	make_file(kept, "处留");
	key(18);
	click_entry("拷源", 0, 0, 0);
	key(3);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE, "a copy of a folder onto its same-name folder asks the merge question");
	CHECK_I(view->dialog_no_replace, 0, "with 替换 to offer");
	draw_window();
	CHECK_STR(dialog_body(),
		  "「拷源」在这里已经有一个同名的文件夹。合并会并进去；替换会把原来的整个文件夹放进回收站。",
		  "the body says what 合并 pours in and where 替换 puts the old folder");
	dialog_choose(0);
	/* W5: the merge of a copy asks the same file question a move's does,
	 * and the answer 替换 carries the rest of the paste. */
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "the merge asks about the same-name file inside");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "and 替换 answers it");
	CHECK_STR(view->message, "已把「拷源」合并进这里的同名文件夹：复制了 2 项。",
		  "the status line says the merge and counts what the copy carried");
	under(kept, twin, "同.txt");
	CHECK_STR(content(kept), "拷同", "the same-name file was replaced");
	under(kept, twin, "新.txt");
	CHECK_STR(content(kept), "拷新", "and the copy's own file arrived beside it");
	under(kept, twin, "留.txt");
	CHECK_STR(content(kept), "处留", "with what the old folder alone had staying");
	under(kept, trash_files, "同.txt");
	CHECK_STR(content(kept), "处同", "the old same-name file waits in the Trash");
	under(kept, project, "拷源/同.txt");
	CHECK_STR(content(kept), "拷同", "and the source folder stands whole: a copy moves nothing");
	/* The test takes both folders back out (the focus leaves the row
	 * that goes first). */
	click_entry("甲.txt", 0, 0, 0);
	under(kept, twin, "同.txt");
	CHECK(remove(kept) == 0, "the replaced file lets itself be taken away");
	under(kept, twin, "新.txt");
	CHECK(remove(kept) == 0, "and the copy's own");
	under(kept, twin, "留.txt");
	CHECK(remove(kept) == 0, "and the old folder's own");
	CHECK(rmdir(twin) == 0, "and the old folder itself");
	under(kept, path, "同.txt");
	CHECK(remove(kept) == 0, "the source's first file lets itself be taken away");
	under(kept, path, "新.txt");
	CHECK(remove(kept) == 0, "and its second");
	CHECK(rmdir(path) == 0, "and the source folder itself");
	key(18);

	/* W4: two moves onto folders of the same names. The merge question
	 * counts the folder pairs and says where the old folders go. */
	under(path, project, "方甲");
	make_dir(path);
	under(kept, path, "甲.txt");
	make_file(kept, "方甲源");
	under(path, project, "方乙");
	make_dir(path);
	under(kept, path, "乙.txt");
	make_file(kept, "方乙源");
	under(twin, project, "二零二六/方甲");
	make_dir(twin);
	under(kept, twin, "甲处.txt");
	make_file(kept, "甲处");
	under(twin, project, "二零二六/方乙");
	make_dir(twin);
	under(kept, twin, "乙处.txt");
	make_file(kept, "乙处");
	key(127);
	key(18);
	break_double_click();
	click_entry("方甲", 0, 0, 0);
	click_entry("方乙", 1, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE, "a move of two folders onto same-name folders asks the merge question");
	CHECK_I(view->dialog_count, 2, "counting both folder pairs");
	draw_window();
	snprintf(info_text, sizeof(info_text), "要移动的项目里有 2 个同名的文件夹，例如「%s」。合并会并进去；替换会把原来的文件夹放进回收站。",
		 row_of("方甲") < row_of("方乙") ? "方甲" : "方乙");
	CHECK_STR(dialog_body(), info_text,
		  "the body counts them, names the first of them in the listing, and says what 合并 and 替换 do");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "取消 moves nothing");
	under(kept, project, "方甲/甲.txt");
	CHECK_STR(content(kept), "方甲源", "the sources stand where they were");
	file_browser_clipboard_clear(&view->browser);
	/* The test takes the four folders back out (the focus leaves the rows
	 * that go first). */
	break_double_click();
	click_entry("甲.txt", 0, 0, 0);
	under(kept, file_browser_path(&view->browser), "方甲/甲处.txt");
	CHECK(remove(kept) == 0, "the first old folder's file lets itself be taken away");
	under(kept, file_browser_path(&view->browser), "方乙/乙处.txt");
	CHECK(remove(kept) == 0, "and the second old folder's");
	under(kept, file_browser_path(&view->browser), "方甲");
	CHECK(rmdir(kept) == 0, "and the first old folder itself");
	under(kept, file_browser_path(&view->browser), "方乙");
	CHECK(rmdir(kept) == 0, "and the second old folder itself");
	key(127);
	break_double_click();
	click_entry("甲.txt", 0, 0, 0);
	under(kept, project, "方甲/甲.txt");
	CHECK(remove(kept) == 0, "the first source's file lets itself be taken away");
	under(kept, project, "方乙/乙.txt");
	CHECK(remove(kept) == 0, "and the second source's");
	under(kept, project, "方甲");
	CHECK(rmdir(kept) == 0, "and the first source folder itself");
	under(kept, project, "方乙");
	CHECK(rmdir(kept) == 0, "and the second source folder itself");
	key(18);
	click_entry("二零二六", 0, 0, 1);

	/* Cut, then paste: a move. */
	key(127);
	under(path, project, "二零二六");
	CHECK_STR(file_browser_path(&view->browser), project, "Backspace goes up");
	under(kept, project, "2计划.md");
	click_entry("2计划.md", 0, 0, 0);
	key(24);
	CHECK_STR(view->message, "已剪切 1 项，粘贴时会把它们移动过去。", "Ctrl+X cuts the selection");
	CHECK_I(file_browser_clipboard_op(&view->browser), FILE_CLIPBOARD_CUT, "the clipboard says it is a move");
	click_entry("二零二六", 0, 0, 1);
	key(22);
	under(kept, path, "2计划.md");
	CHECK(exists(kept), "the cut file is pasted into the other folder");
	under(kept, project, "2计划.md");
	CHECK(!exists(kept), "and is gone from where it was");
	CHECK_STR(view->message, "已移动 1 项。", "the status line says it was moved");
	key(127);

	/* A move onto a same-name folder asks 合并 / 替换 / 取消, and starts on
	 * 合并. 取消 moves nothing; 替换 swaps the twin out whole; 合并 pours the
	 * source in, keeps what the twin alone had, and asks the old question
	 * about a same-name file, the answer carrying the rest of the paste. */
	under(path, project, "并源");
	make_dir(path);
	under(kept, path, "共.txt");
	make_file(kept, "源共");
	under(kept, path, "独.txt");
	make_file(kept, "源独");
	under(twin, project, "二零二六/并源");
	make_dir(twin);
	under(kept, twin, "共.txt");
	make_file(kept, "处共");
	under(kept, twin, "留.txt");
	make_file(kept, "处留");
	key(18);
	click_entry("并源", 0, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE, "a move onto a same-name folder asks");
	CHECK_STR(view->dialog_name, "并源", "naming the folder");
	CHECK_I(view->dialog_item, 0, "starting on 合并");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "取消 closes the question");
	under(kept, twin, "共.txt");
	CHECK_STR(content(kept), "处共", "and the twin stands as it was");
	under(kept, project, "并源/共.txt");
	CHECK_STR(content(kept), "源共", "with the source untouched");
	key(22);
	dialog_choose(1);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "替换 asks nothing more");
	under(kept, project, "并源");
	CHECK(!exists(kept), "the source went");
	under(kept, twin, "共.txt");
	CHECK_STR(content(kept), "源共", "替换 put the source's file at the name");
	under(kept, twin, "留.txt");
	CHECK(!exists(kept), "and took what the twin alone had away");
	/* Now the merge: the twin is built again beside a fresh source. */
	under(kept, twin, "共.txt");
	make_file(kept, "处共");
	under(kept, twin, "留.txt");
	make_file(kept, "处留");
	key(127);
	under(path, project, "并源");
	make_dir(path);
	under(kept, path, "共.txt");
	make_file(kept, "源共2");
	key(18);
	click_entry("并源", 0, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "合并 asks the old question at the same-name file");
	CHECK_STR(view->dialog_name, "共.txt", "naming the file");
	draw_window();
	/* W4: the file question says where the old file of a 替换 goes. */
	CHECK_STR(dialog_body(),
		  "「共.txt」在目标文件夹「并源」里也已存在。替换会把原来的项目放进回收站。这个答案也用于这次粘贴里其余的同名文件。取消：剩下的不再粘贴，已粘贴的保留。",
		  "the body names the file, says where the old one goes, and what 取消 spares");
	dialog_choose(1);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "and 跳过 answers it");
	under(kept, twin, "共.txt");
	CHECK_STR(content(kept), "处共", "跳过 left the twin's file alone");
	under(kept, twin, "独.txt");
	CHECK_STR(content(kept), "源独", "with what arrived from the source beside it");
	under(kept, twin, "留.txt");
	CHECK_STR(content(kept), "处留", "and what the twin alone had stays");
	under(kept, project, "并源/共.txt");
	CHECK_STR(content(kept), "源共2", "the skipped file stayed in the source");
	CHECK_STR(view->message, "已把「并源」合并进这里的同名文件夹：移入 0 项，跳过 1 项。",
		  "the status line says the merge kept the pair");
	/* The answer carries the rest of the paste: the entry waits, and the
	 * next paste asks again, this time answered 自动重命名. */
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE, "the waiting entry asks the folder question again");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "and the file question again");
	CHECK_STR(view->dialog_name, "共.txt", "naming the file once more");
	dialog_choose(2);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "自动重命名 answers it");
	under(kept, twin, "共 (2).txt");
	CHECK_STR(content(kept), "源共2", "the colliding file arrives under a new name");
	under(kept, project, "并源");
	CHECK(!exists(kept), "the source emptied and went");
	CHECK_STR(view->message, "已把「并源」合并进这里的同名文件夹：移入 1 项。", "the status line says so");
	CHECK_I(file_browser_clipboard_count(&view->browser), 0, "and the clipboard is empty");
	key(127);

	/* The merge question counts the folder pairs alone: beside a folder
	 * twin the clipboard also holds a folder whose twin is a file, and
	 * the question still says one folder. 合并 keeps going where the
	 * file twin stops it; its 替换 is the danger-coloured answer, 合并
	 * never is, and 替换 is the word everywhere a dialog takes something
	 * away. */
	under(path, project, "混源");
	make_dir(path);
	under(kept, path, "内.txt");
	make_file(kept, "混内");
	under(path, project, "混档");
	make_dir(path);
	under(kept, path, "档.txt");
	make_file(kept, "档源");
	under(twin, project, "二零二六/混源");
	make_dir(twin);
	under(kept, twin, "处.txt");
	make_file(kept, "混处");
	under(twin, project, "二零二六/混档");
	make_file(twin, "混档处");
	key(18);
	click_entry("混源", 1, 0, 0);
	click_entry("混档", 1, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE, "a folder twin and a file twin ask the merge question");
	CHECK_STR(view->dialog_name, "混源", "naming the first folder twin");
	CHECK_I(view->dialog_count, 1, "the question counts the folder alone, not the file twin");
	draw_window();
	{
		char buttons[4][128];

		CHECK_STR(dialog_body(),
			  "「混源」在这里已经有一个同名的文件夹。合并会并进去；替换会把原来的整个文件夹放进回收站。",
			  "the body speaks of one folder, what 合并 pours in, and where 替换 puts it");
		CHECK_I(dialog_button_labels(buttons, 4), 3, "the merge question has three answers");
		CHECK_STR(buttons[0], "合并", "the first keeps what the destination had");
		CHECK_STR(buttons[1], "替换", "the taking-away answer is called 替换");
		CHECK_STR(buttons[2], "取消", "with 取消 last");
	}
	CHECK_I(view->dialog_item, 0, "starting on 合并");
	draw_window();
	CHECK_I(dialog_warn_buttons(), 0, "and 合并 is not the danger colour");
	arrow(FILES_ARROW_RIGHT, 0, 0);
	CHECK_I(view->dialog_item, 1, "Right moves to 替换");
	draw_window();
	CHECK_I(dialog_warn_buttons(), 1, "替换 alone carries the danger colour");
	arrow(FILES_ARROW_RIGHT, 0, 0);
	draw_window();
	CHECK_I(dialog_warn_buttons(), 0, "取消 does not");
	arrow(FILES_ARROW_LEFT, 0, 0);
	arrow(FILES_ARROW_LEFT, 0, 0);
	dialog_choose(0);
	/* 混源 merges without a question (its names differ); the file twin of
	 * 混档 stops the paste, and the file question opens in the merge's
	 * own words. */
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "the folder whose twin is a file asks the file question");
	CHECK_STR(view->dialog_name, "混档", "naming it");
	CHECK_I(view->dialog_no_replace, 0, "the name at the destination belongs to a file");
	draw_window();
	{
		char buttons[4][128];

		/* W4: the question also says where the old entry of a 替换 goes. */
		CHECK_STR(dialog_body(),
			  "「混档」在这里是一个文件，替换会用这个文件夹把它换掉。替换会把原来的项目放进回收站。这个答案也用于这次粘贴里其余的同名文件。取消：剩下的不再粘贴，已粘贴的保留。",
			  "the body says what is taken, where the old entry goes, and what 取消 spares");
		CHECK_I(dialog_button_labels(buttons, 4), 4, "a file at the destination keeps the four answers");
		CHECK_STR(buttons[0], "替换", "starting from 替换");
		CHECK_STR(buttons[3], "取消", "with 取消 last");
	}
	CHECK_I(view->dialog_item, 2, "still starting on the safe 自动重命名");
	draw_window();
	CHECK_I(dialog_warn_buttons(), 0, "the file question colours no answer as danger");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "替换 answers it without asking again");
	CHECK(is_dir(twin), "替换 put the folder where the file was");
	under(kept, twin, "档.txt");
	CHECK_STR(content(kept), "档源", "with its content inside");
	under(kept, project, "二零二六/混源/处.txt");
	CHECK_STR(content(kept), "混处", "and what 混源 merged stays beside it");
	under(kept, project, "混源");
	CHECK(!exists(kept), "the sources went");
	CHECK_I(file_browser_clipboard_count(&view->browser), 0, "with the clipboard empty");
	key(127);

	/* A source file over a folder at the destination: the question says
	 * the name there is a folder's, offers no 替换, starts on 跳过, and
	 * every answer leaves the pair alone, with the why on the status
	 * line. */
	under(path, project, "带夹");
	make_dir(path);
	under(kept, path, "冲.txt");
	make_file(kept, "源冲");
	under(twin, project, "二零二六/带夹");
	make_dir(twin);
	under(kept, twin, "冲.txt");
	make_dir(kept);
	under(wanted, twin, "冲.txt/里面.txt");
	make_file(wanted, "里头");
	key(18);
	click_entry("带夹", 0, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "a source file over a folder asks in the merge");
	CHECK_STR(view->dialog_name, "冲.txt", "naming the file");
	CHECK_I(view->dialog_no_replace, 1, "and says the name at the destination is a folder's");
	draw_window();
	{
		char buttons[4][128];

		CHECK_STR(dialog_body(),
			  "「冲.txt」在目标文件夹「带夹」里是一个文件夹，不能替换。这个答案也用于这次粘贴里其余的同名文件。取消：剩下的不再粘贴，已粘贴的保留。",
			  "the body says why there is no 替换");
		CHECK_I(dialog_button_labels(buttons, 4), 3, "no 替换 for a name a folder holds");
		CHECK_STR(buttons[0], "跳过", "跳过 first");
		CHECK_STR(buttons[1], "自动重命名", "自动重命名 next");
		CHECK_STR(buttons[2], "取消", "取消 last");
	}
	CHECK_I(view->dialog_item, 0, "starting on 跳过, the answer that keeps everything");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "the answer closes the question");
	CHECK_STR(view->message, "「冲.txt」在目标文件夹「带夹」里是一个文件夹，没有替换。",
		  "the status line says the why");
	under(kept, twin, "冲.txt/里面.txt");
	CHECK_STR(content(kept), "里头", "the destination's folder keeps its content");
	under(kept, project, "带夹/冲.txt");
	CHECK_STR(content(kept), "源冲", "with the source's file staying in the source");
	CHECK_I(file_browser_clipboard_count(&view->browser), 1, "the folder waits on the clipboard");
	/* This pair can never finish: no answer moves the file, so the window
	 * leaves the folder with the user, who would take it away another
	 * way. The test takes it off the tree directly. */
	file_browser_clipboard_clear(&view->browser);
	under(kept, project, "带夹/冲.txt");
	CHECK(remove(kept) == 0, "the kept file lets itself be taken away");
	under(kept, project, "带夹");
	CHECK(rmdir(kept) == 0, "and the emptied folder with it");
	key(127);

	/* What the first pass of a merge moved counts in the answer's story:
	 * a.txt is ahead of the asked file in the listing's order (the walk
	 * takes a layer's names in that order), so the ask comes after it
	 * moved, and 跳过 answers with both numbers in one line. */
	under(path, project, "顺源");
	make_dir(path);
	under(kept, path, "a.txt");
	make_file(kept, "顺甲");
	under(kept, path, "同.txt");
	make_file(kept, "顺同");
	under(twin, project, "二零二六/顺源");
	make_dir(twin);
	under(kept, twin, "同.txt");
	make_file(kept, "处顺");
	key(18);
	click_entry("顺源", 0, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "the merge asks about 同.txt");
	CHECK_STR(view->dialog_name, "同.txt", "naming it");
	dialog_choose(1);
	CHECK_STR(view->message, "已把「顺源」合并进这里的同名文件夹：移入 1 项，同名的项目跳过了 1 项。",
		  "what the first pass moved counts in the answer's story");
	under(kept, twin, "同.txt");
	CHECK_STR(content(kept), "处顺", "跳过 left the twin's file alone");
	under(kept, project, "顺源/同.txt");
	CHECK_STR(content(kept), "顺同", "with the source's file staying in the source");
	file_browser_clipboard_clear(&view->browser);
	under(kept, project, "顺源/同.txt");
	CHECK(remove(kept) == 0, "the kept file lets itself be taken away");
	under(kept, project, "顺源");
	CHECK(rmdir(kept) == 0, "and the emptied source folder");
	under(kept, twin, "a.txt");
	CHECK(remove(kept) == 0, "what arrived lets itself be taken away");
	key(18);
	key(127);

	/* A plain paste whose only conflict is a file over a folder: the
	 * question has no 替换, says what holds the name, starts on 跳过, and
	 * the answer leaves everything with the why on the status line. */
	under(path, project, "挡.txt");
	make_file(path, "挡源");
	under(twin, project, "二零二六/挡.txt");
	make_dir(twin);
	under(kept, twin, "占.txt");
	make_file(kept, "占处");
	key(18);
	click_entry("挡.txt", 0, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "a file onto a folder asks the paste question");
	CHECK_STR(view->dialog_name, "挡.txt", "naming the file");
	CHECK_I(view->dialog_no_replace, 1, "nothing at the destination would be replaced");
	draw_window();
	{
		char buttons[4][128];

		CHECK_STR(dialog_body(), "「挡.txt」在这里是一个文件夹，不会替换。",
			  "the body says a folder holds the name");
		CHECK_I(dialog_button_labels(buttons, 4), 3, "no 替换 for the pair a file cannot win");
		CHECK_STR(buttons[0], "跳过", "跳过 first");
		CHECK_STR(buttons[1], "自动重命名", "自动重命名 next");
		CHECK_STR(buttons[2], "取消", "取消 last");
	}
	CHECK_I(view->dialog_item, 0, "starting on 跳过");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "the answer closes the question");
	CHECK_STR(view->message, "「挡.txt」在这里是一个文件夹，没有替换。", "the status line says the why");
	under(kept, twin, "占.txt");
	CHECK_STR(content(kept), "占处", "the folder keeps its content");
	under(kept, project, "挡.txt");
	CHECK_STR(content(kept), "挡源", "with the file staying where it was");
	CHECK_I(file_browser_clipboard_count(&view->browser), 1, "the skipped cut stays on the clipboard");
	file_browser_clipboard_clear(&view->browser);
	under(kept, project, "挡.txt");
	CHECK(remove(kept) == 0, "the file lets itself be taken away");
	key(18);
	key(127);

	/* A mix — one file over a folder, one over a file — keeps the four
	 * answers, and the engine refuses the pair the file cannot win while
	 * 替换 does its plain work on the other. */
	under(path, project, "混挡.txt");
	make_file(path, "混源");
	under(path, project, "混同.txt");
	make_file(path, "混同源");
	under(twin, project, "二零二六/混挡.txt");
	make_dir(twin);
	under(twin, project, "二零二六/混同.txt");
	make_file(twin, "混同处");
	key(18);
	click_entry("混挡.txt", 1, 0, 0);
	click_entry("混同.txt", 1, 0, 0);
	key(24);
	click_entry("二零二六", 0, 0, 1);
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "a mixed set asks the plain paste question");
	CHECK_I(view->dialog_no_replace, 0, "with a file-vs-file pair among them, 替换 is offered");
	draw_window();
	{
		char buttons[4][128];

		CHECK_I(dialog_button_labels(buttons, 4), 4, "four answers on show");
		CHECK_STR(buttons[0], "替换", "替换 first");
		CHECK_STR(buttons[3], "取消", "取消 last");
	}
	CHECK_I(view->dialog_item, 2, "starting on the safe 自动重命名");
	dialog_choose(0);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "替换 answers without asking again");
	/* W4: both are said — the plain pair replaced its old file, which
	 * went into the Trash, and the folder pair was left as it was. */
	CHECK_STR(view->message,
		  "已移动 1 项：「混挡.txt」在这里是一个文件夹，没有替换。已替换「混同.txt」，原来的项目在回收站里。",
		  "the plain pair moved and says where its old file went, the folder pair says why");
	under(path, trash_files, "混同.txt");
	CHECK_STR(content(path), "混同处", "the old file of the plain pair waits in the Trash");
	under(path, project, "二零二六/混挡.txt");
	CHECK(is_dir(path), "the folder is still a folder");
	under(kept, project, "二零二六/混同.txt");
	CHECK_STR(content(kept), "混同源", "with the plain pair replaced as 替换 said");
	under(kept, project, "混挡.txt");
	CHECK_STR(content(kept), "混源", "the refused file stayed where it was");
	CHECK_I(file_browser_clipboard_count(&view->browser), 1, "the refused cut stays on the clipboard");
	file_browser_clipboard_clear(&view->browser);
	under(kept, project, "混挡.txt");
	CHECK(remove(kept) == 0, "the refused file lets itself be taken away");
	under(kept, project, "二零二六/混同.txt");
	CHECK(remove(kept) == 0, "and the replaced file");
	key(18);
	key(127);

	/* A rename of a file onto a folder's name asks without 替换; 跳过
	 * keeps everything and says why, 自动重命名 finds the file a name
	 * beside the folder. */
	under(path, project, "重名文件夹");
	make_dir(path);
	under(path, project, "旧名.txt");
	make_file(path, "旧文");
	key(18);
	click_entry("旧名.txt", 0, 0, 0);
	sequence("\x1bOQ");
	key(1);
	type("重名文件夹");
	key('\r');
	CHECK_I(view->dialog, FILES_DIALOG_RENAME, "a rename onto a folder's name asks");
	CHECK_STR(view->dialog_name, "重名文件夹", "naming it");
	CHECK_I(view->dialog_no_replace, 1, "nothing would be replaced");
	draw_window();
	{
		char buttons[4][128];

		CHECK_STR(dialog_body(), "「重名文件夹」在这里是一个文件夹，文件不会替换它。",
			  "the body says a folder holds the name");
		CHECK_I(dialog_button_labels(buttons, 4), 3, "no 替换 for the pair a file cannot win");
		CHECK_STR(buttons[0], "跳过", "跳过 first");
		CHECK_STR(buttons[2], "取消", "取消 last");
	}
	CHECK_I(view->dialog_item, 0, "starting on 跳过");
	dialog_choose(0);
	CHECK_STR(view->message, "「重名文件夹」在这里是一个文件夹，没有替换。", "the status line says the why");
	under(kept, project, "旧名.txt");
	CHECK_STR(content(kept), "旧文", "and the file keeps its name");
	sequence("\x1bOQ");
	key(1);
	type("重名文件夹");
	key('\r');
	CHECK_I(view->dialog, FILES_DIALOG_RENAME, "the question asks again");
	dialog_choose(1);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "自动重命名 answers it");
	under(kept, project, "重名文件夹 (2)");
	CHECK(exists(kept) && !is_dir(kept), "the file arrives beside the folder under a name of its own");
	/* The keyboard leaves the renamed row under the focus: the test moves
	 * the focus to an entry that stays, before taking its leftovers away
	 * directly (the next input's guard looks at the focused row). The
	 * window stays in the project folder for the next section. */
	click_entry("二零二六", 0, 0, 0);
	under(kept, project, "重名文件夹 (2)");
	CHECK(remove(kept) == 0, "the test takes the arrived file back");
	under(kept, project, "重名文件夹");
	CHECK(rmdir(kept) == 0, "and the folder with it");
	key(18);

	/* A restore that would put a plain file where a folder sits now asks
	 * without 替换; 跳过 keeps the folder and says why, and the entry
	 * waits in the trash for another try. */
	under(path, project, "还源.txt");
	make_file(path, "还原内容");
	key(18);
	trash_base = file_browser_trash_count(&view->browser);
	click_entry("还源.txt", 0, 0, 0);
	sequence("\x1b[3~");
	CHECK_STR(view->message, "已把「还源.txt」移到回收站。", "the file goes into the trash");
	under(path, project, "还源.txt");
	make_dir(path);
	click_place(4);
	context_on("还源.txt");
	menu_click(ACT_RESTORE);
	CHECK_I(view->dialog, FILES_DIALOG_RESTORE, "a restore onto a taken place asks");
	CHECK_I(view->dialog_no_replace, 1, "the place is a folder's: no 替换");
	draw_window();
	{
		char buttons[4][128];

		under(wanted, project, "还源.txt");
		snprintf(info_text, sizeof(info_text),
			 "「还源.txt」原来的位置是 %s，那里现在是一个文件夹，不会替换。", wanted);
		CHECK_STR(dialog_body(), info_text, "the body says a folder sits there");
		CHECK_I(dialog_button_labels(buttons, 4), 3, "no 替换 for the pair a file cannot win");
		CHECK_STR(buttons[0], "跳过", "跳过 first");
		CHECK_STR(buttons[2], "取消", "取消 last");
	}
	CHECK_I(view->dialog_item, 0, "starting on 跳过");
	dialog_choose(0);
	CHECK_STR(view->message, "「还源.txt」在这里是一个文件夹，没有替换。", "the status line says the why");
	CHECK_I(file_browser_trash_count(&view->browser), trash_base + 1, "the entry waits in the trash for another try");
	/* The test takes its entry out of the trash for good, and goes back
	 * down to the folder of the tree the next section works in. */
	context_on("还源.txt");
	menu_click(ACT_DELETE);
	CHECK_I(view->dialog, FILES_DIALOG_DELETE, "deleting for good asks");
	dialog_choose(0);
	CHECK_I(file_browser_trash_count(&view->browser), trash_base, "and the entry is gone");
	click_place(0);
	open_entry("项目");
	/* The placeholder folder the section made goes, with the listing fresh
	 * from the Enter (the focused row is not the one being taken away). */
	under(kept, project, "还源.txt");
	CHECK(rmdir(kept) == 0, "and the placeholder folder with it");

	/* The trash: the toolbar, restore, restore onto a taken place, delete for
	 * good, and emptying it from its row of the sidebar. */
	under(path, trash_files, "资料库");
	under(kept, project, "资料库");
	trash_base = file_browser_trash_count(&view->browser);
	click_entry("资料库", 0, 0, 0);
	click_tool(530);
	CHECK(is_dir(path), "the toolbar's 删除 puts the folder into the trash");
	CHECK_STR(view->message, "已把「资料库」移到回收站。", "the status line says so");
	CHECK_I(file_browser_trash_count(&view->browser), trash_base + 1, "the trash holds one more entry");
	click_entry("二零二六", 0, 0, 0);
	key(3);
	click_place(4);
	CHECK_I(view->browser.in_trash, 1, "the sidebar's trash opens the trash");
	files_ui_title(view, title, sizeof(title));
	CHECK_STR(title, "文件管理器 · 回收站", "the title names it");
	CHECK_I(view->browser.total_count, trash_base + 1, "with the entries it holds");
	key(22);
	CHECK_STR(view->message, "回收站里不能粘贴；要把项目放回原处，请用「还原」。", "nothing is pasted into the trash");
	key(14);
	sequence("\x1bOQ");
	CHECK_I(view->focus, FILES_FOCUS_LIST, "no folder is made in the trash, and nothing in it is renamed");
	context_on("资料库");
	CHECK_I(view->menu, FILES_MENU_CONTEXT, "a context menu opens on the entry");
	CHECK(menu_row(ACT_RESTORE) == 0 && menu_row(ACT_DELETE) == 1 && menu_row(ACT_TRASH) < 0 && menu_row(ACT_RENAME) < 0,
	      "it offers 还原 and 彻底删除, and nothing of a folder outside the trash");
	menu_click(ACT_RESTORE);
	CHECK(is_dir(kept), "还原 puts the folder back where it was");
	CHECK_STR(view->message, "已把 1 项还原到原来的位置。", "the status line says so");
	CHECK(!exists(path) && file_browser_trash_count(&view->browser) == trash_base, "and it is out of the trash");
	/* Restore where a folder of that name is back again: asked. */
	click_place(0);
	open_entry("项目");
	click_entry("资料库", 0, 0, 0);
	sequence("\x1b[3~");
	CHECK(is_dir(path), "Delete puts the folder into the trash");
	make_dir(kept);
	under(path, kept, "占位");
	make_file(path, "占位");
	CHECK(exists(path), "a folder of the same name is back in its place");
	click_place(4);
	context_on("资料库");
	menu_click(ACT_RESTORE);
	CHECK_I(view->dialog, FILES_DIALOG_RESTORE, "restoring onto a taken place asks");
	CHECK_STR(view->dialog_name, "资料库", "naming the folder");
	CHECK_STR(view->dialog_path, kept, "naming the original place in full");
	CHECK_I(view->dialog_mismatch, 0, "the record names the entry it sits with");
	CHECK_I(view->dialog_item, 2, "and does not start on 替换");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "Esc keeps it in the trash");
	CHECK_I(file_browser_trash_count(&view->browser), trash_base + 1, "both entries are still there");
	context_on("资料库");
	menu_click(ACT_RESTORE);
	dialog_choose(2);
	CHECK_I(file_browser_trash_count(&view->browser), trash_base, "自动重命名 puts it back under another name");
	CHECK_I(entries_in(project), 4, "beside the folder in the way, with the copy and the new folder");
	CHECK_STR(view->message, "已把 1 项还原到原来的位置。", "the status line says so");

	/* W4: a restore whose place is held by a plain file asks with 替换;
	 * 替换 puts the file in the way into the Trash first, and the status
	 * line says so. */
	click_place(0);
	open_entry("项目");
	under(path, project, "替还.txt");
	make_file(path, "替内");
	key(18);
	click_entry("替还.txt", 0, 0, 0);
	sequence("\x1b[3~");
	under(path, project, "替还.txt");
	make_file(path, "占位替");
	CHECK(exists(path), "a file of the same name is back in its place");
	click_place(4);
	context_on("替还.txt");
	menu_click(ACT_RESTORE);
	CHECK_I(view->dialog, FILES_DIALOG_RESTORE, "a restore onto a plain file's place asks");
	CHECK_I(view->dialog_no_replace, 0, "with 替换 to offer: a file can replace a file");
	draw_window();
	under(path, project, "替还.txt");
	snprintf(info_text, sizeof(info_text),
		 "「替还.txt」原来的位置是 %s，那里现在有一个同名的项目。替换会把原来的项目放进回收站。", path);
	CHECK_STR(dialog_body(), info_text, "the body says a same-name entry is there, and where it goes");
	dialog_choose(0);
	under(kept, project, "替还.txt");
	CHECK_STR(content(kept), "替内", "替换 put the entry back over the file in the way");
	CHECK_STR(view->message, "已还原 1 项：已替换「替还.txt」，原来的项目在回收站里。",
		  "the status line says the entry is back, and where the old file went");
	under(path, trash_files, "替还 (2).txt");
	CHECK_STR(content(path), "占位替", "the file that was in the way waits in the Trash");
	CHECK_I(file_browser_trash_count(&view->browser), trash_base + 1,
		  "the entry left the trash, and the file that was in the way went in");
	/* The test takes the restored file back out of the tree; the entry
	 * the replace put into the trash stays there. */
	under(wanted, project, "替还.txt");
	CHECK(remove(wanted) == 0, "the restored file lets itself be taken away");
	/* A record that points at another file than the entry it sits with (a
	 * forged or hand-edited one) says so, names the file, and does not
	 * start on 替换. The entry here is 3表格.csv, whose true place is held
	 * by a placeholder; its record is pointed at a plain-named file. */
	under(forged, project, "zzz-plain.txt");
	make_file(forged, "plain");
	under(path, trash_info, "3表格.csv.trashinfo");
	snprintf(info_text, sizeof(info_text),
		 "[Trash Info]\nPath=%s\nDeletionDate=2026-12-09T00:00:00\n", forged);
	make_file(path, info_text);
	context_on("3表格.csv");
	menu_click(ACT_RESTORE);
	CHECK_I(view->dialog, FILES_DIALOG_RESTORE, "the forged record asks, its place is taken");
	CHECK_I(view->dialog_mismatch, 1, "and says the record points at another name");
	CHECK_STR(view->dialog_path, forged, "naming the file the record points at");
	CHECK_I(view->dialog_item, 2, "and does not start on 替换");
	key(27);
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "Esc keeps the entry in the trash");
	/* The true record asks as before, naming the entry's own place. The
	 * place is taken by a placeholder, so the question comes back. */
	snprintf(info_text, sizeof(info_text),
		 "[Trash Info]\nPath=%s/3%%E8%%A1%%A8%%E6%%A0%%BC.csv\nDeletionDate=2026-12-09T00:00:00\n",
		 project);
	make_file(path, info_text);
	under(kept, project, "3表格.csv");
	make_file(kept, "占位");
	context_on("3表格.csv");
	menu_click(ACT_RESTORE);
	CHECK_I(view->dialog, FILES_DIALOG_RESTORE, "the true record asks as before");
	CHECK_I(view->dialog_mismatch, 0, "naming its own entry again");
	CHECK_STR(view->dialog_path, kept, "and the entry's own place in full");
	key(27);
	/* Delete for good asks first. */
	under(path, trash_files, "3表格.csv");
	click_entry("3表格.csv", 0, 0, 0);
	sequence("\x1b[3~");
	CHECK_I(view->dialog, FILES_DIALOG_DELETE, "Delete in the trash asks before deleting for good");
	CHECK_STR(view->dialog_name, "3表格.csv", "naming the entry");
	CHECK_I(view->dialog_item, 1, "starting on 取消");
	key('\r');
	CHECK(exists(path), "Enter on 取消 keeps it");
	sequence("\x1b[3~");
	dialog_choose(0);
	CHECK(!exists(path), "彻底删除 removes it from the trash for good");
	under(kept, trash_info, "3表格.csv.trashinfo");
	CHECK(!exists(kept), "and what the trash knew about it");
	CHECK_STR(view->message, "已彻底删除 1 项。", "the status line says so");
	/* Emptying the trash from its row of the sidebar asks first as well. */
	click_place(0);
	click_entry("自述.txt", 0, 0, 0);
	click_tool(530);
	under(path, trash_files, "自述.txt");
	CHECK(exists(path), "the file is in the trash");
	click_place(4);
	context(30, 360);
	CHECK_I(view->menu, FILES_MENU_CONTEXT, "a context menu opens on the trash of the sidebar");
	CHECK_I(view->menu_target, -2, "it is about the trash itself");
	CHECK(menu_row(ACT_EMPTY) == 0 && view->items[0].enabled, "and offers 清空回收站");
	menu_click(ACT_EMPTY);
	CHECK_I(view->dialog, FILES_DIALOG_EMPTY, "emptying asks first");
	CHECK_I(view->dialog_count, trash_base + 1, "for the entries the trash holds, with the file a W4 替换 put there");
	key(27);
	CHECK_I(file_browser_trash_count(&view->browser), trash_base + 1, "Esc keeps the entries the trash holds");
	context(30, 360);
	menu_click(ACT_EMPTY);
	dialog_choose(0);
	CHECK_I(entries_in(trash_files), 0, "清空回收站 empties it");
	CHECK_STR(view->message, "回收站已清空。", "the status line says so");
	CHECK_I(file_browser_trash_count(&view->browser), 0, "and nothing is in the trash");
	context(30, 360);
	CHECK(!view->items[0].enabled, "清空回收站 is dimmed while the trash is empty");
	key(27);
	CHECK_I(view->menu, FILES_MENU_NONE, "Esc closes the menu");

	/* The search box filters the folder on show. */
	click_place(0);
	key(6);
	CHECK_I(view->focus, FILES_FOCUS_SEARCH, "Ctrl+F puts the keys into the search box");
	files_ui_focus_field(view, 0, 0, &field);
	CHECK(field.buf == view->search, "the input method is told the search box's text");
	{
		/* The box is where the window drew it, and still wide enough
		 * for its work: the eject tool has a slot of its own now, and
		 * the search box takes the room left between it and the sort
		 * tool (never less than a working width). */
		struct files_rect box = view->tool_rects[TOOL_SEARCH];

		CHECK_I(field.x, box.x + 34, "the input method is told where the search box is");
		CHECK_I(field.y, box.y + 2, "and where that box stands");
		CHECK(box.width - 36 >= 120, "the search box keeps a working width beside the eject tool");
	}
	type("图");
	CHECK_STR(view->search_box.buf, "图", "what is typed is in the box");
	CHECK_I(view->browser.total_count, 1, "and filters the listing");
	CHECK_I(row_of("图片"), 0, "to the entries whose name has it");
	sequence("\x1b[H");
	type("看");
	CHECK_STR(view->search_box.buf, "看图", "Home puts the caret at the start of the search box too");
	CHECK_I(view->browser.total_count, 0, "nothing matches");
	CHECK_STR(file_browser_path(&view->browser), home, "and the window stays in the folder");
	/* The caret stands after 看, which Home put at the start: End first, so
	 * that the two Backspaces take the word away from its end. */
	sequence("\x1b[F");
	key(127);
	key(127);
	CHECK_I(view->browser.total_count, 5, "with the box empty the listing is whole again");
	type("文档");
	CHECK_I(view->browser.total_count, 1, "a Chinese word filters as well");
	arrow(FILES_ARROW_DOWN, 0, 0);
	CHECK_I(view->focus, FILES_FOCUS_LIST, "Down leaves the search box for the list");
	under(documents, home, "文档");
	key('\r');
	CHECK_STR(file_browser_path(&view->browser), documents, "and Enter opens the folder that matched");
	key(127);
	key(6);
	CHECK_I(view->focus, FILES_FOCUS_SEARCH, "Ctrl+F takes the keys back to the box");
	CHECK_I(view->search_box.cursor, view->search_box.length, "with its text selected whole");
	key(27);
	CHECK_STR(view->search, "", "Esc clears the search first");
	CHECK_I(view->focus, FILES_FOCUS_SEARCH, "and stays in the box");
	CHECK_I(view->browser.total_count, 5, "the listing is whole again");
	key(27);
	CHECK_I(view->focus, FILES_FOCUS_LIST, "then Esc leaves the box");
	CHECK(files_ui_key(view, host, 27) == FILES_UI_IGNORED, "a third Esc is the owner's, to close the window");
	CHECK(files_ui_key(view, host, 'x') == FILES_UI_IGNORED, "a letter the window does not use is the owner's");
	key(1);
	CHECK_I(selected_count(), 5, "Ctrl+A selects the whole listing, 自述.txt having gone with the emptied trash");

	/* Hidden entries, from the toolbar and from the menu on the blank part.
	 * With them shown, the folders the tree keeps its state in are listed too. */
	click_tool(1041);
	CHECK_I(view->browser.total_count, 8, "隐藏文件 shows the hidden entry and the hidden folders");
	CHECK_I(row_of(".隐藏.txt"), 7, "at its place in the order");
	click_tool(1041);
	CHECK_I(view->browser.total_count, 5, "and hides it again");
	context(600, 700);
	CHECK_I(view->menu_target, -1, "a context menu on the blank part is about no entry");
	CHECK(menu_row(ACT_NEW) == 0, "it offers 新建文件夹 first");
	menu_click(ACT_HIDDEN);
	CHECK_I(view->browser.show_hidden, 1, "显示隐藏文件 of the menu shows them");

	/* The sort: the menu of the toolbar, and a click on a column. */
	click_tool(896);
	CHECK_I(view->menu, FILES_MENU_SORT, "the toolbar opens the sort menu");
	CHECK_I(view->item_count, 6, "with its six rows");
	menu_click(ACT_SORT_MTIME);
	CHECK_I(view->browser.sort_field, FILE_SORT_MTIME, "按修改时间排序 sorts by the modification time");
	CHECK_STR(view->message, "已按修改时间升序排列。", "the status line says so");
	click_tool(896);
	menu_click(ACT_SORT_DESC);
	CHECK_I(view->browser.sort_desc, 1, "降序排列 turns the order around");
	click_tool(896);
	menu_click(ACT_SORT_DIRS);
	CHECK_I(view->browser.dirs_first, 0, "文件夹排在前面 is a choice");
	click_tool(896);
	menu_click(ACT_SORT_DESC);
	click(300, 152 + 15, 0, 0);
	CHECK_I(view->browser.sort_field, FILE_SORT_NAME, "a click on the column of names sorts by name");
	CHECK_I(view->browser.sort_desc, 0, "ascending");
	click(1000, 152 + 15, 0, 0);
	CHECK_I(view->browser.sort_field, FILE_SORT_MTIME, "a click on the column of times sorts by time");
	click(300, 152 + 15, 0, 0);
	click(300, 152 + 15, 0, 0);
	CHECK_I(view->browser.sort_desc, 1, "the same column again sorts the other way");

	/* An error is told in Chinese, from what the errno means, without its number. */
	under(locked, home, "锁住");
	make_dir(locked);
	if (chmod(locked, 0000) == 0 && access(locked, R_OK) != 0) {
		key(18);
		click_entry("锁住", 0, 0, 0);
		view->entered = 0;
		key('\r');
		CHECK(!view->entered && view->message_error, "a folder that cannot be read is not entered, and it is said");
		CHECK(strstr(view->message, "没有权限访问") != NULL, "in words: %s", view->message);
		CHECK(strpbrk(view->message, "0123456789") == NULL && !strstr(view->message, "errno"),
		      "without the number of the error: %s", view->message);
	} else {
		++skipped;
		printf("skipped: the folder could not be made unreadable (running as root?)\n");
	}
	(void)chmod(locked, 0700);
	for (size_t i = 0; i < sizeof(errnos) / sizeof(errnos[0]); ++i) {
		const char *text = files_ui_errno_text(errnos[i]);

		CHECK(text[0] != '\0' && strpbrk(text, "0123456789") == NULL, "errno %d is said in words: %s", errnos[i], text);
	}
	CHECK_STR(files_ui_errno_text(999999), "操作没有完成", "an errno that is not known has words of its own");

	files_ui_close(view);
}

/* -------------------------------------------------------------------------
 * The counted words, in both tiers
 * ------------------------------------------------------------------------- */

/* What the counted sentences of the window say in one tier. In the zh tier
 * LN_() gives back the Chinese itself, so these are the words the window has
 * always said; in the en tier one entry reads "1 item" and two read
 * "2 items" (the plural is also what 0 takes). */
struct counted {
	const char *items_many, *items_one, *items_none;	/* the status line: %zu 个项目 */
	const char *match_two, *match_one, *match_none;		/* a search on: 匹配 %zu 项 */
	const char *clip_copy_one, *clip_copy_two, *clip_cut_one;	/* at the right of the status line: 剪贴板：%s %zu 项 */
	const char *copied_one, *copied_two, *cut_one, *cut_two;
	const char *pasted_one, *pasted_two, *moved_one, *moved_two;
	const char *pasted_one_skipped_one, *pasted_two_skipped_two;
	const char *moved_one_reason, *moved_two_reason;	/* what moved, then why one stayed */
	const char *not_moved_one, *not_moved_two;		/* what did not move before a question */
	const char *to_trash_two;
	const char *trash_one, *trash_two;			/* the count beside the trash in the sidebar */
	const char *deleted_one, *deleted_two;
	const char *restored_one, *restored_two;
	const char *empty_one, *empty_two;			/* the question before the trash is emptied */
};

static const struct counted zh_words = {
	.items_many = "7 个项目", .items_one = "1 个项目", .items_none = "0 个项目",
	.match_two = "匹配 2 项", .match_one = "匹配 1 项", .match_none = "匹配 0 项",
	.clip_copy_one = "剪贴板：复制 1 项", .clip_copy_two = "剪贴板：复制 2 项",
	.clip_cut_one = "剪贴板：剪切 1 项",
	.copied_one = "已复制 1 项。", .copied_two = "已复制 2 项。",
	.cut_one = "已剪切 1 项，粘贴时会把它们移动过去。", .cut_two = "已剪切 2 项，粘贴时会把它们移动过去。",
	.pasted_one = "已粘贴 1 项。", .pasted_two = "已粘贴 2 项。",
	.moved_one = "已移动 1 项。", .moved_two = "已移动 2 项。",
	.pasted_one_skipped_one = "已粘贴 1 项，同名的项目跳过了 1 项。",
	.pasted_two_skipped_two = "已粘贴 2 项，同名的项目跳过了 2 项。",
	.moved_one_reason = "已移动 1 项：「癸.txt」在这里是一个文件夹，没有替换。",
	.moved_two_reason = "已移动 2 项：「癸.txt」在这里是一个文件夹，没有替换。",
	.not_moved_one = "有 1 项没有移动，第一条失败在「a源」：没有权限访问。",
	.not_moved_two = "有 2 项没有移动，第一条失败在「a源」：没有权限访问。",
	.to_trash_two = "已把 2 项移到回收站。",
	.trash_one = "1 项", .trash_two = "2 项",
	.deleted_one = "已彻底删除 1 项。", .deleted_two = "已彻底删除 2 项。",
	.restored_one = "已把 1 项还原到原来的位置。", .restored_two = "已把 2 项还原到原来的位置。",
	.empty_one = "回收站里的 1 个项目将被彻底删除，之后无法恢复。",
	.empty_two = "回收站里的 2 个项目将被彻底删除，之后无法恢复。",
};

static const struct counted en_words = {
	.items_many = "7 items", .items_one = "1 item", .items_none = "0 items",
	.match_two = "2 matches", .match_one = "1 match", .match_none = "0 matches",
	.clip_copy_one = "Clipboard: Copy 1 item", .clip_copy_two = "Clipboard: Copy 2 items",
	.clip_cut_one = "Clipboard: Cut 1 item",
	.copied_one = "Copied 1 item.", .copied_two = "Copied 2 items.",
	.cut_one = "Cut 1 item; pasting moves it.", .cut_two = "Cut 2 items; pasting moves them.",
	.pasted_one = "Pasted 1 item.", .pasted_two = "Pasted 2 items.",
	.moved_one = "Moved 1 item.", .moved_two = "Moved 2 items.",
	.pasted_one_skipped_one = "Pasted 1 item, 1 item of the same name was skipped.",
	.pasted_two_skipped_two = "Pasted 2 items, 2 items of the same name were skipped.",
	.moved_one_reason = "Moved 1 item: \"癸.txt\" is a folder here; nothing was replaced.",
	.moved_two_reason = "Moved 2 items: \"癸.txt\" is a folder here; nothing was replaced.",
	.not_moved_one = "1 item was not moved; the first failure was at \"a源\": Permission denied.",
	.not_moved_two = "2 items were not moved; the first failure was at \"a源\": Permission denied.",
	.to_trash_two = "Moved 2 items to Trash.",
	.trash_one = "1 item", .trash_two = "2 items",
	.deleted_one = "Deleted 1 item forever.", .deleted_two = "Deleted 2 items forever.",
	.restored_one = "Restored 1 item to its original place.",
	.restored_two = "Restored 2 items to their original place.",
	.empty_one = "1 item in Trash will be deleted forever; this cannot be undone.",
	.empty_two = "All 2 items in Trash will be deleted forever; this cannot be undone.",
};

/* A folder of `parent`, holding one small file of each of `names`. */
static void make_folder_of(const char *parent, const char *folder, const char *const *names, int count)
{
	char path[PATH_MAX];

	under(path, parent, folder);
	make_dir(path);
	for (int i = 0; i < count; ++i) {
		char file[PATH_MAX];

		under(file, path, names[i]);
		make_file(file, names[i]);
	}
}

/* The tree of this scene, one of its own per tier under the root of the test
 * (so that the second tier starts from the files the first started with):
 * the home of make_tree() with one more file whose name has 图, and in 项目
 * the folders the pastes go between. The language switch of the scene is
 * remembered inside this tree alone. */
static void make_counted_tree(const char *name)
{
	static const char *const copied[] = { "甲.txt", "乙.txt", "丙.txt", "丁.txt", "戊.txt", "己.txt", "庚.txt", "辛.txt", "壬.txt" };
	static const char *const blocked[] = { "子.txt", "丑.txt", "寅.txt", "癸.txt" };
	static const char *const trashed[] = { "一.txt", "二.txt", "三.txt", "四.txt", "五.txt", "六.txt" };
	char path[PATH_MAX], data[PATH_MAX], config[PATH_MAX];

	under(home, top, name);
	make_dir(home);		/* the tier's own folder under the root of the test */
	under(home, home, "home");
	under(project, home, "项目");
	under(data, home, ".local");
	under(config, home, ".config");
	make_dir(home);
	make_dir(data);
	under(data, home, ".local/share");
	make_dir(data);
	make_dir(config);
	under(trash_files, data, "Trash/files");
	under(trash_info, data, "Trash/info");
	make_dir(project);
	make_folder_of(home, "下载", NULL, 0);
	make_folder_of(home, "图片", NULL, 0);
	make_folder_of(home, "文档", NULL, 0);
	make_folder_of(home, "音乐", NULL, 0);
	under(path, home, "自述.txt");
	make_file(path, "自述");
	under(path, home, "图形.txt");
	make_file(path, "图");
	/* what is copied and cut, and where it goes */
	make_folder_of(project, "计数源", copied, 9);
	make_folder_of(project, "计数处", NULL, 0);
	/* the file 癸.txt of 挡源 meets a folder of its name in 挡处 */
	make_folder_of(project, "挡源", blocked, 4);
	make_folder_of(project, "挡处", NULL, 0);
	under(path, project, "挡处");
	under(path, path, "癸.txt");
	make_dir(path);
	/* a源, b源 and c源 are cut onto 并处, where a folder of c源's name sits
	 * with a file of the name c源 holds */
	make_folder_of(project, "a源", blocked, 1);
	make_folder_of(project, "b源", blocked, 1);
	make_folder_of(project, "c源", blocked, 1);
	make_folder_of(project, "并处", NULL, 0);
	make_folder_of(project, "并处/c源", blocked, 1);
	/* what goes to the trash */
	make_folder_of(project, "收源", trashed, 6);
	under(path, home, ".aikernel/lang.conf");
	setenv("UI_LANG_USER_CONF", path, 1);
	unsetenv("UI_LANG_CONF");
	setenv("HOME", home, 1);
	setenv("XDG_DATA_HOME", data, 1);
	setenv("XDG_CONFIG_HOME", config, 1);
}

/* What the frame last drew on the status line (y 674 is FW_STATUS_Y of
 * files_ui.c): at its left edge x 16 is FW_PLACE_X + 4; the message stands
 * at x 300, and what text_right() puts at the right edge stands beyond it. */
static const char *status_left(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].x == 16 && draw_labels[i].y == 674)
			return draw_labels[i].text;
	return "";
}

static const char *status_right(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].x > 300 && draw_labels[i].y == 674)
			return draw_labels[i].text;
	return "";
}

/* The count the sidebar draws at the right end of the trash's row (y 368). */
static const char *trash_row_count(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].y == 368)
			return draw_labels[i].text;
	return "";
}

/* The scene once, in the tier it is given. Every sentence is read twice:
 * what the window keeps in its message, and what it draws. */
static void counted_scene(const struct counted *w, int en)
{
	char merged[PATH_MAX];

	view = files_ui_open(home, 0);
	CHECK(view != NULL, "the window opens on the home");
	if (!view)
		return;
	CHECK_I(desktop_lang_is_en(), en, "the scene runs in the tier it was given");
	CHECK_I(view->browser.total_count, 7, "seven entries at home: the five folders, then two files");

	/* The status line counts the folder on show: many, none, one. */
	draw_window();
	CHECK_STR(status_left(), w->items_many, "the status line counts the folder on show");
	open_entry("文档");
	draw_window();
	CHECK_STR(status_left(), w->items_none, "an empty folder is no items");
	key(14);
	key('\r');
	draw_window();
	CHECK_STR(status_left(), w->items_one, "and a folder holding the one just made is one item");
	key(127);

	/* A search on: the status line counts what matches. */
	key(6);
	type("图");
	draw_window();
	CHECK_STR(status_left(), w->match_two, "two entries have 图");
	type("片");
	draw_window();
	CHECK_STR(status_left(), w->match_one, "one entry is 图片");
	type("看");
	draw_window();
	CHECK_STR(status_left(), w->match_none, "and nothing has 图片看");
	key(27);
	key(27);

	/* Copy: the status line says how many, and the count of the clipboard
	 * stands at the right of the line. */
	click_entry("自述.txt", 0, 0, 0);
	key(3);
	CHECK_STR(view->message, w->copied_one, "Ctrl+C on one entry");
	draw_window();
	CHECK_STR(status_right(), w->clip_copy_one, "the clipboard holds one entry");
	click_entry("图形.txt", 1, 0, 0);
	key(3);
	CHECK_STR(view->message, w->copied_two, "Ctrl+C on two entries");
	draw_window();
	CHECK_STR(status_right(), w->clip_copy_two, "the clipboard holds two entries");

	/* Cut, then paste: a move. 计数源 holds the files, 计数处 takes them. */
	open_entry("项目");
	open_entry("计数源");
	click_entry("乙.txt", 0, 0, 0);
	key(24);
	CHECK_STR(view->message, w->cut_one, "Ctrl+X on one entry");
	draw_window();
	CHECK_STR(status_right(), w->clip_cut_one, "the clipboard says its entry is a move");
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_STR(view->message, w->moved_one, "pasting one cut entry moves it");
	key(127);

	/* Copy, then paste: one, then two. */
	open_entry("计数源");
	click_entry("甲.txt", 0, 0, 0);
	key(3);
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_STR(view->message, w->pasted_one, "pasting one copied entry");
	key(127);
	open_entry("计数源");
	click_entry("丙.txt", 0, 0, 0);
	click_entry("丁.txt", 1, 0, 0);
	key(3);
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_STR(view->message, w->pasted_two, "pasting two copied entries");
	key(127);

	/* Cut two, then paste: the two 辛.txt and 壬.txt move. */
	open_entry("计数源");
	click_entry("辛.txt", 0, 0, 0);
	click_entry("壬.txt", 1, 0, 0);
	key(24);
	CHECK_STR(view->message, w->cut_two, "Ctrl+X on two entries");
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_STR(view->message, w->moved_two, "pasting two cut entries moves them");
	key(127);

	/* What a paste moved and what it skipped, in one sentence: 甲.txt and
	 * 丙.txt, 丁.txt have their names taken in 计数处 by now, 戊.txt, 己.txt
	 * and 庚.txt have not. 跳过 leaves the taken ones where they are. */
	open_entry("计数源");
	click_entry("甲.txt", 0, 0, 0);
	click_entry("戊.txt", 1, 0, 0);
	key(3);
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "pasting onto one taken name asks");
	CHECK_I(view->dialog_count, 1, "one name is taken");
	dialog_choose(1);
	CHECK_STR(view->message, w->pasted_one_skipped_one, "one pasted, one skipped");
	key(127);
	open_entry("计数源");
	click_entry("丙.txt", 0, 0, 0);
	click_entry("丁.txt", 1, 0, 0);
	click_entry("己.txt", 1, 0, 0);
	click_entry("庚.txt", 1, 0, 0);
	key(3);
	key(127);
	open_entry("计数处");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "pasting onto two taken names asks");
	CHECK_I(view->dialog_count, 2, "two names are taken");
	dialog_choose(1);
	CHECK_STR(view->message, w->pasted_two_skipped_two, "two pasted, two skipped");
	key(127);

	/* A cut file meeting a folder of its name in 挡处: the sentence says
	 * what moved, then why the other entry stayed. */
	open_entry("挡源");
	click_entry("子.txt", 0, 0, 0);
	click_entry("癸.txt", 1, 0, 0);
	key(24);
	key(127);
	open_entry("挡处");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "a file onto a folder asks");
	CHECK_I(view->dialog_no_replace, 1, "with no answer that replaces");
	dialog_choose(0);
	CHECK_STR(view->message, w->moved_one_reason, "one moved, the folder pair says why it stayed");
	key(127);
	open_entry("挡源");
	click_entry("丑.txt", 0, 0, 0);
	click_entry("寅.txt", 1, 0, 0);
	click_entry("癸.txt", 1, 0, 0);
	key(24);
	key(127);
	open_entry("挡处");
	key(22);
	CHECK_I(view->dialog, FILES_DIALOG_PASTE, "two files onto the folder ask");
	dialog_choose(0);
	CHECK_STR(view->message, w->moved_two_reason, "two moved, the folder pair says why it stayed");
	file_browser_clipboard_clear(&view->browser);

	/* A merging move that fails before it comes to its question: 并处 is
	 * read-only, so a源 (and b源) cannot go in, and c源 meets its twin and
	 * asks about the file inside. The status line says how many did not
	 * move while the question stands. The permissions of the files have to
	 * count for it (not root). */
	under(merged, project, "并处");
	key(127);
	if (chmod(merged, 0555) == 0 && access(merged, W_OK) != 0) {
		click_entry("a源", 0, 0, 0);
		click_entry("c源", 1, 0, 0);
		key(24);
		open_entry("并处");
		key(22);
		CHECK_I(view->dialog, FILES_DIALOG_MERGE, "a move onto a same-name folder asks");
		dialog_choose(0);
		CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "and the merge asks about the file inside");
		CHECK_STR(view->message, w->not_moved_one, "one entry did not move before the question");
		dialog_choose(3);
		file_browser_clipboard_clear(&view->browser);
		key(127);
		click_entry("a源", 0, 0, 0);
		click_entry("b源", 1, 0, 0);
		click_entry("c源", 1, 0, 0);
		key(24);
		open_entry("并处");
		key(22);
		CHECK_I(view->dialog, FILES_DIALOG_MERGE, "the move asks again");
		dialog_choose(0);
		CHECK_I(view->dialog, FILES_DIALOG_MERGE_ASK, "and asks about the file again");
		CHECK_STR(view->message, w->not_moved_two, "two entries did not move before the question");
		dialog_choose(3);
		file_browser_clipboard_clear(&view->browser);
		key(127);
	} else {
		++skipped;
		printf("skipped: the folder could not be made read-only (running as root?), so the failing merge was not run\n");
	}
	(void)chmod(merged, 0700);

	/* The trash. One entry, then another: the sidebar counts what the trash
	 * holds; two at once: the status line counts what went there. */
	open_entry("收源");
	click_entry("一.txt", 0, 0, 0);
	sequence("\x1b[3~");
	draw_window();
	CHECK_STR(trash_row_count(), w->trash_one, "the sidebar counts the one entry in the trash");
	click_entry("二.txt", 0, 0, 0);
	sequence("\x1b[3~");
	draw_window();
	CHECK_STR(trash_row_count(), w->trash_two, "the sidebar counts the two entries in the trash");
	click_entry("三.txt", 0, 0, 0);
	click_entry("四.txt", 1, 0, 0);
	sequence("\x1b[3~");
	CHECK_STR(view->message, w->to_trash_two, "Delete on two entries names the number");

	/* Delete for good, one entry and two. */
	click_place(4);
	click_entry("一.txt", 0, 0, 0);
	sequence("\x1b[3~");
	CHECK_I(view->dialog, FILES_DIALOG_DELETE, "deleting for good asks");
	dialog_choose(0);
	CHECK_STR(view->message, w->deleted_one, "one entry deleted for good");
	click_entry("二.txt", 0, 0, 0);
	click_entry("三.txt", 1, 0, 0);
	sequence("\x1b[3~");
	dialog_choose(0);
	CHECK_STR(view->message, w->deleted_two, "two entries deleted for good");

	/* Restore, one entry and two: back to where they were. */
	context_on("四.txt");
	menu_click(ACT_RESTORE);
	CHECK_STR(view->message, w->restored_one, "one entry restored");
	click_place(0);
	open_entry("项目");
	open_entry("收源");
	click_entry("四.txt", 0, 0, 0);
	click_entry("五.txt", 1, 0, 0);
	sequence("\x1b[3~");
	click_place(4);
	click_entry("四.txt", 0, 0, 0);
	click_entry("五.txt", 1, 0, 0);
	context(600, row_y(row_of("五.txt")));
	menu_click(ACT_RESTORE);
	CHECK_STR(view->message, w->restored_two, "two entries restored");

	/* The question before the trash is emptied, for one entry and for two. */
	click_place(0);
	open_entry("项目");
	open_entry("收源");
	click_entry("六.txt", 0, 0, 0);
	sequence("\x1b[3~");
	click_place(4);
	context(30, 360);
	menu_click(ACT_EMPTY);
	CHECK_I(view->dialog, FILES_DIALOG_EMPTY, "emptying the trash asks first");
	draw_window();
	CHECK_STR(dialog_body(), w->empty_one, "the question counts the one entry in the trash");
	key(27);
	click_place(0);
	open_entry("项目");
	open_entry("收源");
	click_entry("五.txt", 0, 0, 0);
	sequence("\x1b[3~");
	click_place(4);
	context(30, 360);
	menu_click(ACT_EMPTY);
	CHECK_I(view->dialog, FILES_DIALOG_EMPTY, "emptying the trash asks again");
	draw_window();
	CHECK_STR(dialog_body(), w->empty_two, "the question counts the two entries in the trash");
	key(27);

	files_ui_close(view);
}

/* The counted words once in each tier. The tier is switched the way the
 * Settings row switches it (desktop_lang_set), and what it remembers goes
 * into a file of the scene's own tree, never into the real ~/.aikernel. */
static void test_counted(void)
{
	char err[512];

	printf("== the counted words, in both tiers\n");
	/* the factory tier, whatever the shell around the test says */
	ui_lang_test_reset();
	unsetenv("OCC_LANG");
	make_counted_tree("zh");
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "the zh tier is switched to");
	counted_scene(&zh_words, 0);
	ui_lang_test_reset();
	make_counted_tree("en");
	CHECK(desktop_lang_set("en", err, sizeof(err)) == UI_LANG_OK, "the en tier is switched to");
	counted_scene(&en_words, 1);
	/* back to the factory tier for whoever comes after */
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "back to the zh tier");
}

/* The sidebar hints at the small screen: all nine of them draw at
 * 1024x768, in either tier, and none of them runs past the bottom of the
 * sidebar. The rows are found by the window's own hand: the hints sit in
 * one column at one size, below the places and above the status line. */
static void test_sidebar_hints(void)
{
	char err[512];
	static struct surface small;
	int hints_drawn = 0, lowest = 0;
	const int hint_x = (12 + 14) * 1024 / 1440;
	const int hint_size = 13 * 1024 / 1440;
	const int hint_top = (180 + 5 * 44 + 14 + 12) * 768 / 900;
	const int bottom = (152 + 30 + 12 * 40) * 768 / 900;

	printf("== sidebar hints at the small screen\n");
	view = files_ui_open(home, 0);
	CHECK(view != NULL, "the window opens for the hint pass");
	if (!view)
		return;
	CHECK(desktop_lang_set("en", err, sizeof(err)) == UI_LANG_OK, "the en tier is switched to");
	small.width = 1024;
	small.height = 768;
	draw_box_count = draw_label_count = 0;
	draw_capture = 1;
	files_ui_draw(view, &small, 0, 0, "");
	draw_capture = 0;
	hints_drawn = 0;
	lowest = 0;
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].x == hint_x &&
		    draw_labels[i].y >= hint_top && draw_labels[i].y <= bottom) {
			++hints_drawn;
			if (draw_labels[i].y > lowest)
				lowest = draw_labels[i].y;
		}
	CHECK_I(hints_drawn, 9, "all nine hints draw at the small screen");
	CHECK(lowest + hint_size <= bottom + 1, "and none of them runs past the bottom of the sidebar");
	/* the first hint stands where it always stood: the devices section of
	 * the sidebar adds nothing when no device is mounted */
	{
		int first = -1;

		for (size_t i = 0; i < draw_label_count; ++i)
			if (draw_labels[i].x == hint_x &&
			    draw_labels[i].y >= hint_top && draw_labels[i].y <= bottom) {
				first = draw_labels[i].y;
				break;
			}
		CHECK_I(first, (180 + 5 * 44 + 14 + 12) * 768 / 900, "the first hint keeps its place");
	}

	/* the zh tier: the rows keep their step and draw the same way */
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "the zh tier is switched to");
	draw_box_count = draw_label_count = 0;
	draw_capture = 1;
	files_ui_draw(view, &small, 0, 0, "");
	draw_capture = 0;
	hints_drawn = 0;
	lowest = 0;
	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].x == hint_x &&
		    draw_labels[i].y >= hint_top && draw_labels[i].y <= bottom) {
			++hints_drawn;
			if (draw_labels[i].y > lowest)
				lowest = draw_labels[i].y;
		}
	CHECK_I(hints_drawn, 9, "nine of them in the zh tier as well");
	CHECK(lowest + hint_size <= bottom + 1, "and none of them runs past the bottom either");
	{
		int first = -1;

		for (size_t i = 0; i < draw_label_count; ++i)
			if (draw_labels[i].x == hint_x &&
			    draw_labels[i].y >= hint_top && draw_labels[i].y <= bottom) {
				first = draw_labels[i].y;
				break;
			}
		CHECK_I(first, (180 + 5 * 44 + 14 + 12) * 768 / 900, "the first hint keeps its place here too");
	}
	files_ui_close(view);
}

/* -------------------------------------------------------------------------
 * The devices of the sidebar, and the eject
 * -------------------------------------------------------------------------
 * The mount table comes from a fixture (the engine's hook: this machine
 * mounts nothing), the helper answers what a recorder writes (nothing
 * runs), and the window does the rest: one row per device, the way in by a
 * row, a row's menu with its two answers, the eject's words by the code,
 * the busy question, and the state that follows the device going away.
 *
 * The steps that need the window inside a device hold the window's folder
 * at the mount point directly: a mount point under /media cannot be made by
 * the user this test runs as, and the eject writes nothing - the recorder
 * stands in for the helper - so those steps go through files_ui_click()
 * and files_ui_key() themselves, past the guards, which would otherwise
 * stop a window standing outside the tree. Every guarded input outside
 * this section stays guarded. */

static char recorded_helper[128];
static char recorded_mount[NAME_MAX + 1];
static int recorded_calls;
static const char *recorder_code;
static int recorder_timed_out;
static int recorder_rc;

/* The toolbar's own rects, as the window laid them out: no rect of a tool
 * meets another on its row (the search box's included), the search box
 * keeps a working width, and nothing runs past the window's right edge.
 * A search box drawn over a button steals that button's clicks, so the
 * invariant is held at every window and tier the window draws. */
static void check_toolbar_rects(struct files_ui *v, const char *what)
{
	struct files_rect search = v->tool_rects[TOOL_SEARCH];

	CHECK(search.width >= 120, "%s: the search box keeps a working width (%d)", what, search.width);
	CHECK(search.x + search.width <= 1100, "%s: the search box stays inside the window", what);
	for (int a = 0; a < TOOL_COUNT; ++a) {
		struct files_rect ra = v->tool_rects[a];

		if (!ra.width)
			continue;
		CHECK(ra.x + ra.width <= 1100, "%s: tool %d stays inside the window", what, a);
		for (int b = a + 1; b < TOOL_COUNT; ++b) {
			struct files_rect rb = v->tool_rects[b];

			if (!rb.width || rb.y != ra.y)
				continue;
			CHECK(ra.x + ra.width <= rb.x || rb.x + rb.width <= ra.x,
			      "%s: tools %d and %d do not share pixels", what, a, b);
		}
	}
}

static int eject_recorder(const char *helper, const char *mount, char *code, size_t cap, int *timed_out)
{
	++recorded_calls;
	snprintf(recorded_helper, sizeof(recorded_helper), "%s", helper);
	snprintf(recorded_mount, sizeof(recorded_mount), "%s", mount);
	snprintf(code, cap, "%s", recorder_code ? recorder_code : "");
	*timed_out = recorder_timed_out;
	return recorder_rc;
}

static void recorder_say(const char *code, int timed_out, int rc)
{
	recorder_code = code;
	recorder_timed_out = timed_out;
	recorder_rc = rc;
}

/* The row of device `index` in the sidebar, in window pixels: the rows run
   below the places, one step each. */
static int device_row_y(int index)
{
	return 180 + 5 * 44 + 14 + 12 + index * 26 + 12;
}

static int label_count_of(const char *text)
{
	int n = 0;

	for (size_t i = 0; i < draw_label_count; ++i)
		if (!strcmp(draw_labels[i].text, text))
			++n;
	return n;
}

/* The labels of the dialog's buttons with the size each was drawn at: the
 * size is the whole-and-half word's lever. The row of buttons sits at a
 * height of its own (413 + (44 - size) / 2: 425 in the factory tier, 427 in
 * the English one); the band below it is the list's, whose own labels can
 * reach into 420-435, so the band is tight. */
static int dialog_button_label_sizes(int out[], int cap)
{
	int count = dialog_button_count();
	int width = count * 124 + (count - 1) * 8;
	int x0 = (1100 - width) / 2, n = 0;

	for (size_t i = 0; i < draw_label_count; ++i)
		if (draw_labels[i].y >= 423 && draw_labels[i].y <= 429 &&
		    draw_labels[i].x >= x0 && draw_labels[i].x < x0 + width && n < cap)
			out[n++] = draw_labels[i].size;
	return n;
}

/* The colour the eject tool's word was drawn in, 0 when it drew none: the
 * ink tells enabled (INK) from disabled (DIM) apart. */
static uint32_t eject_tool_ink(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (!strcmp(draw_labels[i].text, L_("弹出")) &&
		    draw_labels[i].y >= 60 && draw_labels[i].y <= 90)
			return draw_labels[i].rgb;
	return 0;
}

static uint32_t new_folder_tool_ink(void)
{
	for (size_t i = 0; i < draw_label_count; ++i)
		if (!strcmp(draw_labels[i].text, L_("新建文件夹")) &&
		    draw_labels[i].y >= 60 && draw_labels[i].y <= 90)
			return draw_labels[i].rgb;
	return 0;
}

/* The window's folder held at the mount point, the state it has when the
   user works inside the device. */
static void window_into(const char *mount_point)
{
	snprintf(view->browser.current_path, sizeof(view->browser.current_path), "%s", mount_point);
	view->browser.depth = 1;
	view->browser.active_place = -1;
}

/* Whether the folder the window has open still lies in `dir` (by the names,
   as the window's own within-test does). */
static int window_still_within(const char *dir)
{
	const char *path = file_browser_path(&view->browser);
	size_t len = strlen(dir);

	return strlen(path) >= len && !strncmp(path, dir, len) &&
	       (path[len] == '\0' || path[len] == '/');
}

static void raw_click(int x, int y)
{
	files_ui_click(view, host, x, y, 0, 0);
}

static void raw_key_enter(void)
{
	files_ui_key(view, host, '\r');
}

static void test_devices(void)
{
	char err[512];
	char fixture[2048], long_label[96];
	static struct surface small;
	const char *ok_sentence = file_eject_result_text("OK");
	const char *busy_sentence = file_eject_result_text("E_BUSY");

	printf("== the devices of the sidebar, and the eject\n");
	/* One device, one row; two, two rows by their names; none, none. */
	snprintf(fixture, sizeof(fixture),
		 "36 35 0:22 / /media/disk-a rw,relatime - vfat /dev/sdb1 rw,uid=1000\n");
	file_browser_test_mountinfo(fixture);
	view = files_ui_open(home, 0);
	CHECK(view != NULL, "the window opens for the device pass");
	if (!view)
		return;
	draw_window();
	CHECK_I(label_count_of("disk-a"), 1, "the device draws its row");
	CHECK_I(label_count_of("disk-b"), 0, "and there is no other");
	snprintf(fixture, sizeof(fixture),
		 "36 35 0:22 / /media/disk-b rw,relatime - vfat /dev/sdb1 rw,uid=1000\n"
		 "37 35 0:23 / /media/disk-a ro,relatime - iso9660 /dev/sr0 ro\n");
	file_browser_test_mountinfo(fixture);
	draw_window();
	CHECK_I(label_count_of("disk-a"), 1, "two devices, two rows");
	CHECK_I(label_count_of("disk-b"), 1, "and the second one");
	{
		int a_y = -1, b_y = -1;

		for (size_t i = 0; i < draw_label_count; ++i) {
			if (!strcmp(draw_labels[i].text, "disk-a"))
				a_y = draw_labels[i].y;
			if (!strcmp(draw_labels[i].text, "disk-b"))
				b_y = draw_labels[i].y;
		}
		CHECK(a_y >= 0 && b_y > a_y, "the rows go by their names: a above b");
	}
	CHECK_I(label_count_of(L_("只读")), 1, "the read-only medium says so");
	CHECK(desktop_lang_set("en", err, sizeof(err)) == UI_LANG_OK, "the en tier is switched to");
	draw_window();
	CHECK_I(label_count_of("Read-only"), 1, "and says so in English too");
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "back to the zh tier");

	/* The label is handed to the face whole: the cut with the ellipsis is
	   the face's own, at the width the row gives the word. */
	memset(long_label, 'w', sizeof(long_label) - 1);
	long_label[sizeof(long_label) - 1] = '\0';
	snprintf(fixture, sizeof(fixture),
		 "36 35 0:22 / /media/%s rw,relatime - vfat /dev/sdb1 rw\n", long_label);
	file_browser_test_mountinfo(fixture);
	draw_window();
	CHECK_I(label_count_of(long_label), 1, "a long label is handed whole to the face");

	/* Nine devices: nine rows at the small screen, and the hints of the
	   keys yield to them (the rows matter, the hints wait). */
	fixture[0] = '\0';
	for (int i = 1; i <= 9; ++i) {
		char line[128];

		snprintf(line, sizeof(line), "3%d 35 0:2%d / /media/disk-%d rw,relatime - vfat /dev/sd%c1 rw\n",
			 36 + i, i % 10, i, 'a' + i - 1);
		strncat(fixture, line, sizeof(fixture) - strlen(fixture) - 1);
	}
	file_browser_test_mountinfo(fixture);
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "the zh tier for the nine");
	small.width = 1024;
	small.height = 768;
	draw_box_count = draw_label_count = 0;
	draw_capture = 1;
	files_ui_draw(view, &small, 0, 0, "");
	draw_capture = 0;
	for (int i = 1; i <= 9; ++i) {
		char name[16];

		snprintf(name, sizeof(name), "disk-%d", i);
		CHECK(label_count_of(name) == 1, "row %d of the nine draws", i);
	}
	CHECK_I(label_count_of(L_("Enter 打开")), 0, "and the hints yield to the rows");

	/* No device: no row at all, and the hints stand where they stood. */
	file_browser_test_mountinfo("");
	draw_window();
	CHECK_I(label_count_of("disk-a"), 0, "with no device, no row");
	file_browser_test_mountinfo(NULL);
	files_ui_close(view);

	/* The eject, by the tool. The helper answers what the recorder says;
	 * nothing runs. */
	file_browser_test_mountinfo(
		"36 35 0:22 / /media/disk-a rw,relatime - vfat /dev/sdb1 rw,uid=1000\n");
	recorder_say("OK", 0, 0);
	view = files_ui_open(home, 0);
	if (!view)
		return;
	files_ui_test_eject_call(eject_recorder);
	window_into("/media/disk-a");
	draw_window();
	CHECK(eject_tool_ink() == (uint32_t)0x24352f, "inside the device, the eject tool is lit");
	raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
		  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
	CHECK_I(recorded_calls, 1, "the tool asked the helper once");
	CHECK(!strcmp(recorded_mount, "disk-a"), "the argument is the mount point's bare name");
	CHECK(strchr(recorded_mount, '/') == NULL, "and it holds no slash: no shell, no path");
	CHECK(!strcmp(recorded_helper, "/usr/local/bin/aik-automount"), "the helper is the factory's own");
	CHECK_STR(view->message, ok_sentence, "the code became the sentence of the desktop");
	/* The device is gone: the window left it for the place outside, the
	 * place of that side of the tree is the one lit, nothing is selected
	 * any more. */
	CHECK(!window_still_within("/media/disk-a"), "the window is out of the device");
	CHECK(view->browser.active_place == FILE_PLACE_DEVICES || view->browser.active_place == FILE_PLACE_HOME,
	      "the place of where it landed is lit (%d)", view->browser.active_place);
	CHECK_I(selected_count(), 0, "and nothing stays selected");

	/* The device left the table: the row is gone and the tool is out. */
	file_browser_test_mountinfo("");
	draw_window();
	CHECK_I(label_count_of("disk-a"), 0, "the row of the gone device is gone");
	CHECK(eject_tool_ink() == (uint32_t)0xa3b2ad, "and the eject tool is out");

	/* The busy answer: the question of the design, with one way out. */
	file_browser_test_mountinfo(
		"36 35 0:22 / /media/disk-a rw,relatime - vfat /dev/sdb1 rw,uid=1000\n");
	recorder_say("E_BUSY", 0, 0);
	window_into("/media/disk-a");
	draw_window();
	raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
		  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
	CHECK_I(view->dialog, FILES_DIALOG_EJECT_BUSY, "the busy answer opens the question");
	draw_window();
	CHECK_STR(dialog_body(), busy_sentence, "the question says what the helper said");
	CHECK_I(dialog_button_count(), 1, "and it has one way out");
	raw_key_enter();
	CHECK_I(view->dialog, FILES_DIALOG_NONE, "and the way out closes it");

	/* Every code of the helper becomes its own sentence; a strange one,
	 * an empty one, a wait past the limit and a spawn that failed say
	 * the plain failure, and never a raw code. */
	{
		static const char *const codes[] = {
			"E_UID_MISMATCH", "E_USAGE", "E_NOT_SETUID", "E_REGISTRY",
			"E_NO_RECORD", "E_MEDIA_DIR", "E_NO_MOUNTPOINT", "E_NOT_DIR",
			"E_DEVICE_MISMATCH", "E_NOT_MOUNTED", "E_UMOUNT_FAILED",
			"E_DIR_STUCK", "E_IDENTITY_CHANGED", "E_INTERNAL",
		};

		for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i) {
			recorder_say(codes[i], 0, 0);
			window_into("/media/disk-a");
			draw_window();
			raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
				  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
			CHECK(!strcmp(view->message, file_eject_result_text(codes[i])),
			      "the code %s becomes its sentence", codes[i]);
			CHECK(!strstr(view->message, codes[i]), "and the raw code is never shown");
		}
		recorder_say("E_NO_SUCH_CODE", 0, 0);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, file_eject_result_text(NULL), "a stranger of a code says the plain failure");
		recorder_say("", 0, 0);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, file_eject_result_text(""), "an empty answer says it too");
		recorder_say("OK\nE_BUSY", 0, 0);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, file_eject_result_text(""), "two lines say it too");
		recorder_say("OK", 1, 0);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, file_eject_result_text(""), "a wait past the limit says it too");
		recorder_say("OK", 0, -1);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, file_eject_result_text(""), "and so does a spawn that failed");
		/* the desktop's own tier carries the words */
		CHECK(desktop_lang_set("en", err, sizeof(err)) == UI_LANG_OK, "the en tier is switched to");
		recorder_say("OK", 0, 0);
		window_into("/media/disk-a");
		draw_window();
		raw_click(view->tool_rects[TOOL_EJECT].x + view->tool_rects[TOOL_EJECT].width / 2,
			  view->tool_rects[TOOL_EJECT].y + view->tool_rects[TOOL_EJECT].height / 2);
		CHECK_STR(view->message, "Safely ejected. You can unplug the device now.",
			  "and the sentence follows the desktop's language");
		CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "back to the zh tier");
	}

	/* The menu of a device row: its way in and its eject, nothing else. */
	snprintf(fixture, sizeof(fixture),
		 "36 35 0:22 / /media/disk-a rw,relatime - vfat /dev/sdb1 rw,uid=1000\n"
		 "37 35 0:23 / /media/disk-b rw,relatime - vfat /dev/sdc1 rw\n");
	file_browser_test_mountinfo(fixture);
	recorder_say("OK", 0, 0);
	(void)file_browser_navigate(&view->browser, home);
	draw_window();
	context(96, device_row_y(0));
	CHECK(view->menu != FILES_MENU_NONE, "a device row opens its menu");
	CHECK_I(view->item_count, 2, "the menu of a device has two rows");
	CHECK(menu_row(ACT_OPEN) == 0 && menu_row(ACT_EJECT) == 1, "they are the way in and the eject");
	CHECK(view->items[0].enabled && view->items[1].enabled, "and both are offered");
	{
		int before = recorded_calls;

		menu_click(ACT_EJECT);
		CHECK_I(recorded_calls, before + 1, "the eject of the menu asks the helper");
		CHECK(!strcmp(recorded_mount, "disk-a"), "about the row's own device");
		CHECK_STR(view->message, ok_sentence, "and says the sentence");
	}
	context(96, device_row_y(0));
	{
		int index = menu_row(ACT_OPEN), y = 6;

		for (int i = 0; i < index; ++i)
			y += 34 + (view->items[i].separator ? 9 : 0);
		raw_click(view->menu_x + 124, view->menu_y + y + 17);
	}
	CHECK(view->menu == FILES_MENU_NONE, "the way in is spent on the navigation");
	/* The mount point is not on this machine: the engine refuses and says
	   so; nothing else changed. */
	CHECK(view->message_error, "a way into a device that is not there is said");
	CHECK(!strcmp(file_browser_path(&view->browser), home), "and the window stays where it was");

	/* The tools that write into the open folder are out where the folder
	 * takes no writes, and a click on one says why. The clicks here go
	 * past the guards: the window's folder is held at /media (which this
	 * machine has, the user's tree cannot), and nothing is written. */
	{
		char locked[PATH_MAX];

		under(locked, home, "锁上的");
		make_dir(locked);
		if (chmod(locked, 0500))
			CHECK(0, "the read-only folder holds: %s", strerror(errno));
		(void)file_browser_navigate(&view->browser, "/media");
		draw_window();
		CHECK(new_folder_tool_ink() == (uint32_t)0xa3b2ad, "at /media, the new-folder tool is out");
		raw_click(view->tool_rects[TOOL_NEW].x + view->tool_rects[TOOL_NEW].width / 2,
			  view->tool_rects[TOOL_NEW].y + view->tool_rects[TOOL_NEW].height / 2);
		CHECK_STR(view->message, L_("这个文件夹不能写入，不能在这里新建或粘贴。"),
			  "a click on it says why");
		CHECK(view->focus != FILES_FOCUS_NAME, "and no name box opens");
		/* on a read-only folder the tools are out the same way */
		(void)file_browser_navigate(&view->browser, locked);
		draw_window();
		CHECK(new_folder_tool_ink() == (uint32_t)0xa3b2ad, "on a read-only folder, out as well");
		/* and at home they are back */
		(void)file_browser_navigate(&view->browser, home);
		draw_window();
		CHECK(new_folder_tool_ink() == (uint32_t)0x24352f, "at home, the tool is lit again");
		if (chmod(locked, 0700))
			CHECK(0, "the read-only folder lets go: %s", strerror(errno));
		(void)rmdir(locked);
	}

	/* The words of a dialog's buttons take the size whose strokes stay
	   whole: every dialog of the window, in the factory tier. */
	{
		static const struct { enum files_ui_dialog kind; int no_replace; } dialogs[] = {
			{ FILES_DIALOG_PASTE, 0 }, { FILES_DIALOG_PASTE, 1 },
			{ FILES_DIALOG_MERGE, 0 }, { FILES_DIALOG_MERGE_ASK, 1 },
			{ FILES_DIALOG_RENAME, 0 }, { FILES_DIALOG_RESTORE, 0 },
			{ FILES_DIALOG_DELETE, 0 }, { FILES_DIALOG_EMPTY, 0 },
			{ FILES_DIALOG_EJECT_BUSY, 0 },
		};
		int sizes[8];

		for (size_t i = 0; i < sizeof(dialogs) / sizeof(dialogs[0]); ++i) {
			view->dialog = dialogs[i].kind;
			view->dialog_no_replace = dialogs[i].no_replace;
			snprintf(view->dialog_name, sizeof(view->dialog_name), "同名");
			view->dialog_count = 1;
			view->dialog_item = 0;
			view->focus = FILES_FOCUS_DIALOG;
			draw_window();
			{
				int n = dialog_button_label_sizes(sizes, 8);

				CHECK(n == dialog_button_count(), "the dialog %d draws its buttons", (int)i);
				for (int j = 0; j < n; ++j)
					CHECK_I(sizes[j], 19, "a button's word is set at the size its strokes keep whole");
			}
		}
		/* the English words keep the size that fits their longest one */
		CHECK(desktop_lang_set("en", err, sizeof(err)) == UI_LANG_OK, "the en tier is switched to");
		view->dialog = FILES_DIALOG_MERGE;
		view->dialog_no_replace = 0;
		draw_window();
		{
			int n = dialog_button_label_sizes(sizes, 8);

			CHECK(n == 3, "the merge question draws its three words");
			for (int j = 0; j < n; ++j)
				CHECK_I(sizes[j], 16, "an English word keeps its own size");
		}
		CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "back to the zh tier");
		view->dialog = FILES_DIALOG_NONE;
		view->focus = FILES_FOCUS_LIST;
	}

	/* A mount point whose name carries a control byte, and one longer than
	 * a file name can hold, are not names to hand the helper: no call is
	 * made, and the window says the plain failure. The name reaches the
	 * list the kernel's way: the tab, the newline and their kin written
	 * as backslash and three octal digits, and decoded by the parse. */
	file_browser_test_mountinfo(
		"52 35 0:36 / /media/bad\\012name rw,relatime - vfat /dev/sdm1 rw\n");
	recorder_say("OK", 0, 0);
	(void)file_browser_navigate(&view->browser, home);
	draw_window();
	{
		int before = recorded_calls;

		context(96, device_row_y(0));
		menu_click(ACT_EJECT);
		CHECK_I(recorded_calls, before, "a name with a control byte never reaches the helper");
		CHECK_STR(view->message, file_eject_result_text(""), "and the window says the plain failure");
	}
	{
		char long_name[360], line[440];

		memset(long_name, 'n', sizeof(long_name) - 1);
		long_name[sizeof(long_name) - 1] = '\0';
		snprintf(line, sizeof(line),
			 "53 35 0:37 / /media/%s rw,relatime - vfat /dev/sdn1 rw\n", long_name);
		file_browser_test_mountinfo(line);
		recorder_say("OK", 0, 0);
		draw_window();
		{
			int before = recorded_calls;

			/* the row of the long name is the only one on the table */
			context(96, device_row_y(0));
			menu_click(ACT_EJECT);
			CHECK_I(recorded_calls, before, "a name longer than a file name never reaches the helper");
			CHECK_STR(view->message, file_eject_result_text(""), "and the plain failure again");
		}
	}

	files_ui_test_eject_call(NULL);
	file_browser_test_mountinfo(NULL);
	files_ui_close(view);
}

/* The toolbar's layout, and the wallpaper picker's solid button. The eject
 * tool made the English row tight: a search box drawn over a button steals
 * that button's clicks, so the rects the window lays out are held apart at
 * every window, tier and size the window draws. The picker's solid button
 * carries light ink on the dark fill - the same surface the dialog's
 * buttons were losing their thin strokes on - so its word takes the size
 * whose strokes keep whole, in the factory tier. */
static void test_toolbar_and_wallpaper(void)
{
	char err[512];
	static struct surface small;

	printf("== the toolbar's rects, and the picker's solid button\n");
	small.width = 1024;
	small.height = 768;
	for (int pass = 0; pass < 8; ++pass) {
		const char *tier = pass / 4 ? "en" : "zh";
		int wide = pass % 4 / 2;		/* 0: 1024x768, 1: 1440x900 */
		int wallpaper = pass % 2;
		char what[64];

		snprintf(what, sizeof(what), "%s %s %s", tier, wide ? "1440x900" : "1024x768",
			 wallpaper ? "picker" : "files");
		CHECK(desktop_lang_set(tier, err, sizeof(err)) == UI_LANG_OK, "the %s tier is switched to", tier);
		view = files_ui_open(home, wallpaper);
		CHECK(view != NULL, "the window opens for the %s pass", what);
		if (!view)
			return;
		if (wide) {
			draw_window();
		} else {
			draw_box_count = draw_label_count = 0;
			draw_capture = 1;
			files_ui_draw(view, &small, 0, 0, "");
			draw_capture = 0;
		}
		check_toolbar_rects(view, what);
		/* the picker's solid button: the words at the size whose
		 * strokes keep whole (the factory tier), the English words at
		 * their own, and the label handed to the face whole. The
		 * recorded size is the surface's own pixels: 19 logical px is
		 * 13 of them at 1024x768. */
		if (wallpaper) {
			int want_size = (tier[0] == 'e' ? 16 : 19) * (wide ? 1440 : 1024) / 1440;
			int seen = 0;

			for (size_t i = 0; i < draw_label_count; ++i)
				if (!strcmp(draw_labels[i].text, L_("设为壁纸")) &&
				    draw_labels[i].y >= 55 && draw_labels[i].y <= 95) {
					++seen;
					CHECK(draw_labels[i].size == want_size,
					      "%s: the picker's button word is set at its size", what);
					CHECK(!strcmp(draw_labels[i].text, L_("设为壁纸")),
					      "%s: the button's word is handed whole", what);
				}
			CHECK(seen == 1, "%s: the picker's button word draws once", what);
		}
		files_ui_close(view);
	}
	CHECK(desktop_lang_set("zh", err, sizeof(err)) == UI_LANG_OK, "back to the zh tier");
}

/* For whoever wants to see the guards work. A decoy (a file that is not the
 * test's) is put beside the tree of the test. "--leave up" takes the window up
 * out of the tree with the engine's own going up (which changes nothing).
 * "--leave trash" puts into the trash of the tree a copy of the decoy whose
 * record says it came from the decoy's place, outside the tree, and opens the
 * trash with the copy under the keyboard focus. "--leave link" puts into the
 * trash a link that leads to the decoy, with a record naming a place inside
 * the tree, so that the link is the only thing of the entry that is outside
 * (the engine lists links in the trash alone, so the trash is where the
 * window can act on one). Either way the next ordinary input is the Delete
 * key over an entry that is not the test's: the guards have to stop the test
 * before the key reaches the window, and the decoy has to be still there
 * afterwards. */
static int leave(const char *how)
{
	char parent[PATH_MAX], trash[PATH_MAX], path[PATH_MAX], record[PATH_MAX + 64], *slash;
	FILE *file;
	int index;

	make_tree();
	strcpy(parent, top);
	slash = strrchr(parent, '/');
	if (!slash)
		return 2;
	*slash = '\0';
	if (!parent[0])
		strcpy(parent, "/");
	/* The decoy beside the tree of the test. */
	under(path, parent, "decoy-of-the-test");
	make_dir(path);
	under(path, path, "keep.txt");
	make_file(path, "not the test's: the Delete key must never reach it");
	printf("== the guards, --leave %s: the window is put where it must not act\n", how);
	printf("the tree of the test is %s\n", top);
	printf("the decoy is %s\n", path);
	view = files_ui_open(home, 0);
	if (!view)
		return 2;
	if (!strcmp(how, "up")) {
		if (file_browser_up(&view->browser) != 0 || file_browser_up(&view->browser) != 0)
			return 2;
	} else {
		/* The trash of the tree, the folder between it and the share made first. */
		under(trash, home, ".local/share/Trash");
		make_dir(trash);
		make_dir(trash_files);
		make_dir(trash_info);
		/* The entry, in the trash of the tree, and its record. */
		under(record, trash_files, "not-mine.txt");
		if (!strcmp(how, "link")) {
			if (symlink(path, record) != 0)
				return 2;
		} else {
			file = fopen(record, "w");
			if (!file)
				return 2;
			fputs("a copy of the decoy, in the trash of the tree\n", file);
			fclose(file);
		}
		under(record, trash_info, "not-mine.txt");
		strcat(record, ".trashinfo");
		file = fopen(record, "w");
		if (!file)
			return 2;
		if (!strcmp(how, "link"))
			/* The record says the link came from a place inside the
			 * tree: what leads outside is the link alone. */
			fprintf(file, "[Trash Info]\nPath=%s/not-mine.txt\nDeletionDate=2026-12-09T17:00:00\n", home);
		else
			fprintf(file, "[Trash Info]\nPath=%s\nDeletionDate=2026-12-09T17:00:00\n", path);
		fclose(file);
		if (file_browser_goto_place(&view->browser, FILE_PLACE_TRASH) != 0)
			return 2;
		index = row_of("not-mine.txt");
		if (index < 0 || file_browser_select_single(&view->browser, (size_t)index) != 0)
			return 2;
	}
	printf("the window says it is in %s\n", file_browser_path(&view->browser));
	index = focus_index();
	printf("the entry under its keyboard focus is \"%s\"\n",
	       index >= 0 ? file_browser_entry(&view->browser, (size_t)index)->name : "(none)");
	sequence("\x1b[3~");
	/* Had the key reached the window, the trash would have asked; Enter says yes. */
	key('\r');
	printf("FAIL: the Delete key reached the window: the guards did not stop the test\n");
	printf("test_files_ui: FAIL\n");
	return 1;
}

int main(int argc, char **argv)
{
	int leaving = argc == 4 && !strcmp(argv[1], "--leave") &&
		     (!strcmp(argv[2], "up") || !strcmp(argv[2], "link") || !strcmp(argv[2], "trash"));

	if ((argc != 2 && !leaving) || !argv[argc - 1][0]) {
		printf("usage: %s <tree> [--leave up|link|trash]\n", argv[0]);
		return 2;
	}
	if (!realpath(argv[argc - 1], top)) {
		size_t length = strlen(argv[argc - 1]);

		if (length < sizeof(top))
			memcpy(top, argv[argc - 1], length + 1);
	}
	if (stat(top, &root_id) != 0) {
		printf("FAIL: the root of the test, %s, is not there: %s\n", top, strerror(errno));
		return 2;
	}
	under(home, top, "home");
	under(project, home, "项目");
	under(deep, project, "子目录");
	if (leaving)
		return leave(argv[2]);
	test_text_boxes();
	test_window();
	test_sidebar_hints();
	test_devices();
	test_toolbar_and_wallpaper();
	test_counted();
	printf("test_files_ui: %d checks, %d passed, %d failed, %d skipped\n", checks, checks - failed - skipped, failed,
	       skipped);
	if (failed) {
		printf("test_files_ui: FAIL\n");
		return 1;
	}
	printf("test_files_ui: PASS\n");
	return 0;
}
