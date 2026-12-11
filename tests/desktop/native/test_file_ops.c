/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_file_ops.c - real-filesystem tests for the desktop "Files" engine
 * (user/desktop/native/file_browser.c).
 *
 * Usage: test_file_ops <root> [<second-filesystem-dir>]
 *
 * Every case creates its own sandbox below <root>. HOME, XDG_DATA_HOME and
 * XDG_CONFIG_HOME point into that sandbox, so sidebar places and the trash
 * never touch the account running the test. <root> is removed at exit.
 *
 * Cross-filesystem moves need a second filesystem. When the optional second
 * argument is missing the program looks for one below /dev/shm, /run/shm and
 * $XDG_RUNTIME_DIR; if none differs from <root> those cases are reported as
 * skipped instead of failed. The exit status is non-zero when any check fails.
 */
#define _POSIX_C_SOURCE 200809L
#include "file_browser.h"
#include "file_browser_test.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BASE_TIME 1700000000

static char root_dir[PATH_MAX];  /* canonical directory holding every sandbox */
static char cross_dir[PATH_MAX]; /* "" unless a second filesystem is available */
static size_t g_pass, g_fail, g_skip;

/* -------------------------------------------------------------------------
 * Check framework
 * ------------------------------------------------------------------------- */

static void die(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(2);
}

static void check_line(int ok, const char *file, int line, const char *fmt, ...)
{
	va_list ap;

	if (ok) {
		++g_pass;
		return;
	}
	++g_fail;
	printf("FAIL %s:%d: ", file, line);
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	putchar('\n');
	fflush(stdout);
}

#define CHECK(cond, ...) check_line(!!(cond), __FILE__, __LINE__, __VA_ARGS__)
#define CHECK_I(got, want, what) \
	check_line((long long)(got) == (long long)(want), __FILE__, __LINE__, \
		   "%s: got %lld, want %lld", (what), (long long)(got), (long long)(want))

static void check_str(const char *got, const char *want, const char *file, int line, const char *what)
{
	check_line(got && want && !strcmp(got, want), file, line, "%s: got \"%s\", want \"%s\"",
		   what, got ? got : "(null)", want ? want : "(null)");
}

#define CHECK_S(got, want, what) check_str((got), (want), __FILE__, __LINE__, (what))

/* A successful operation: rc 0, the given counters, no error left behind. */
static void expect_ok(int rc, const struct file_op_result *r, const struct file_browser *b,
		      size_t succeeded, size_t skipped, const char *path, const char *what)
{
	CHECK_I(rc, 0, what);
	CHECK_I(r->ok, 1, what);
	CHECK_I(r->failed, 0, what);
	CHECK_I(r->succeeded, succeeded, what);
	CHECK_I(r->skipped, skipped, what);
	CHECK_I(r->err_no, 0, what);
	if (path)
		CHECK_S(r->path, path, what);
	CHECK_I(r->message[0], 0, what);
	if (b) {
		CHECK_I(file_browser_last_errno(b), 0, what);
		CHECK_S(file_browser_last_error_path(b), "", what);
		CHECK_S(file_browser_last_error(b), "", what);
		CHECK_I(b->error, 0, what);
	}
}

/* 「替换 / 覆盖」成功：rc 0、计数如实、message 点明旧项去了回收站。 */
static void expect_replaced(int rc, const struct file_op_result *r, const struct file_browser *b,
			    const char *path, const char *what)
{
	CHECK_I(rc, 0, what);
	CHECK_I(r->ok, 1, what);
	CHECK_I(r->failed, 0, what);
	CHECK_I(r->succeeded, 1, what);
	CHECK_I(r->skipped, 0, what);
	CHECK_I(r->replaced, 1, what);
	CHECK(strstr(r->message, "已替换「") != NULL && strstr(r->message, "原来的项目在回收站里。") != NULL,
	      "%s: the result says the entry was replaced and the old one went to the Trash: %s",
	      what, r->message);
	if (path)
		CHECK_S(r->path, path, what);
	if (b) {
		CHECK_I(file_browser_last_errno(b), 0, what);
		CHECK_S(file_browser_last_error_path(b), "", what);
		CHECK_S(file_browser_last_error(b), "", what);
		CHECK_I(b->error, 0, what);
	}
}

/* A copied folder poured into its same-name folder (W4): a success, the
 * folder itself no replace (replaced stays 0), the same-name entries it
 * met inside replaced through the Trash and said with a count. */
static void expect_poured(int rc, const struct file_op_result *r, const struct file_browser *b,
			  const char *path, size_t replaced, const char *what)
{
	char want[64];

	CHECK_I(rc, 0, what);
	CHECK_I(r->ok, 1, what);
	CHECK_I(r->failed, 0, what);
	CHECK_I(r->succeeded, 1, what);
	CHECK_I(r->skipped, 0, what);
	CHECK_I(r->replaced, 0, what);
	snprintf(want, sizeof(want), "有 %zu 个同名项目被替换", replaced);
	CHECK(strstr(r->message, want) != NULL && strstr(r->message, "原来的项目在回收站里。") != NULL,
	      "%s: the result counts the entries replaced inside: %s", what, r->message);
	if (path)
		CHECK_S(r->path, path, what);
	if (b) {
		CHECK_I(file_browser_last_errno(b), 0, what);
		CHECK_S(file_browser_last_error_path(b), "", what);
		CHECK_S(file_browser_last_error(b), "", what);
		CHECK_I(b->error, 0, what);
	}
}

/* A failed operation: rc -1, errno and path in the result and in the browser. */
static void expect_fail(int rc, const struct file_op_result *r, const struct file_browser *b,
			int err, const char *path, const char *what)
{
	CHECK_I(rc, -1, what);
	CHECK_I(r->ok, 0, what);
	CHECK_I(r->failed, 1, what);
	CHECK_I(r->succeeded, 0, what);
	CHECK_I(r->skipped, 0, what);
	CHECK_I(r->err_no, err, what);
	if (path)
		CHECK_S(r->path, path, what);
	CHECK(r->message[0] != '\0' && strstr(r->message, strerror(err)) != NULL,
	      "%s: message \"%s\" does not mention \"%s\"", what, r->message, strerror(err));
	CHECK(r->path[0] == '\0' || strstr(r->message, r->path) != NULL,
	      "%s: message \"%s\" does not mention the path \"%s\"", what, r->message, r->path);
	if (b) {
		CHECK_I(file_browser_last_errno(b), err, what);
		CHECK_S(file_browser_last_error_path(b), path, what);
		CHECK_I(b->error, 1, what);
	}
}

/* 「替换」的前置检查拒收（W5，验收负责人 12-11 裁定的统一口径）：回收站
 * 收不下旧项——不管是回收站操作本身失败，还是 can_go_to_trash 在事前就
 * 拒了——这一对都按跳过计，双方原地不动；检查的 errno 与路径留在结果的
 * 结构体字段里（日志与排查用），但不再当成失败显示。 */
static void expect_skipped_by_trash(int rc, const struct file_op_result *r, const struct file_browser *b,
				    int err, const char *path, const char *what)
{
	CHECK_I(rc, 0, what);
	CHECK_I(r->ok, 1, what);
	CHECK_I(r->failed, 0, what);
	CHECK_I(r->succeeded, 0, what);
	CHECK_I(r->skipped, 1, what);
	CHECK_I(r->replaced, 0, what);
	CHECK_S(r->message, "没能把原来的项目移到回收站，没有替换。", what);
	CHECK_I(r->err_no, err, what);
	if (path)
		CHECK_S(r->path, path, what);
	if (b) {
		CHECK_I(file_browser_last_errno(b), 0, what);
		CHECK_S(file_browser_last_error_path(b), "", what);
		CHECK_S(file_browser_last_error(b), "", what);
		CHECK_I(b->error, 0, what);
	}
}

/* -------------------------------------------------------------------------
 * Filesystem helpers
 * ------------------------------------------------------------------------- */

static int write_all_fd(int fd, const void *buf, size_t len)
{
	const unsigned char *p = buf;

	while (len) {
		ssize_t w = write(fd, p, len);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		p += w;
		len -= (size_t)w;
	}
	return 0;
}

static int make_dirs(const char *path, mode_t mode)
{
	char buf[PATH_MAX];
	size_t n = strlen(path);

	if (n >= sizeof(buf)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(buf, path, n + 1);
	for (size_t i = 1; i <= n; ++i) {
		char saved;

		if (buf[i] != '/' && buf[i] != '\0')
			continue;
		saved = buf[i];
		buf[i] = '\0';
		if (mkdir(buf, mode) != 0 && errno != EEXIST) {
			buf[i] = saved;
			return -1;
		}
		buf[i] = saved;
	}
	return 0;
}

static void make_dir(const char *path, mode_t mode)
{
	if (make_dirs(path, mode) != 0)
		die("cannot create directory %s: %s", path, strerror(errno));
}

static int make_file_rc(const char *path, const void *data, size_t len, mode_t mode)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, mode);
	int rc;

	if (fd < 0)
		return -1;
	rc = write_all_fd(fd, data, len);
	if (rc == 0 && fchmod(fd, mode) != 0)
		rc = -1;
	if (close(fd) != 0 && rc == 0)
		rc = -1;
	return rc;
}

static void make_file(const char *path, const char *text, mode_t mode)
{
	if (make_file_rc(path, text, strlen(text), mode) != 0)
		die("cannot create %s: %s", path, strerror(errno));
}

static void make_blob(const char *path, size_t len, unsigned seed, mode_t mode)
{
	unsigned char *buf = malloc(len ? len : 1);
	unsigned x = seed * 2654435761u + 17u;

	if (!buf)
		die("out of memory");
	for (size_t i = 0; i < len; ++i) {
		x = x * 1103515245u + 12345u;
		buf[i] = (unsigned char)(x >> 16);
	}
	if (make_file_rc(path, buf, len, mode) != 0)
		die("cannot create %s: %s", path, strerror(errno));
	free(buf);
}

static void set_times(const char *path, time_t sec, long nsec)
{
	struct timespec t[2];

	t[0].tv_sec = sec;
	t[0].tv_nsec = nsec;
	t[1] = t[0];
	if (utimensat(AT_FDCWD, path, t, AT_SYMLINK_NOFOLLOW) != 0)
		die("cannot set times on %s: %s", path, strerror(errno));
}

static char *join(char *out, const char *a, const char *b)
{
	if (snprintf(out, PATH_MAX, "%s/%s", a, b) >= PATH_MAX)
		die("path too long: %s/%s", a, b);
	return out;
}

static int exists(const char *path)
{
	struct stat st;

	return lstat(path, &st) == 0;
}

static int is_dir(const char *path)
{
	struct stat st;

	return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static mode_t mode_of(const char *path)
{
	struct stat st;

	if (lstat(path, &st) != 0)
		die("cannot stat %s: %s", path, strerror(errno));
	return st.st_mode & 07777;
}

static int text_is(const char *path, const char *text)
{
	char buf[8192];
	ssize_t n;
	int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);

	if (fd < 0)
		return 0;
	n = read(fd, buf, sizeof(buf));
	close(fd);
	return n == (ssize_t)strlen(text) && memcmp(buf, text, strlen(text)) == 0;
}

static off_t size_of(const char *path)
{
	struct stat st;

	if (lstat(path, &st) != 0)
		die("cannot stat %s: %s", path, strerror(errno));
	return st.st_size;
}

static void rm_rf(const char *path)
{
	struct stat st;
	struct dirent *de;
	DIR *dir;
	char child[PATH_MAX];

	if (lstat(path, &st) != 0)
		return;
	if (!S_ISDIR(st.st_mode)) {
		unlink(path);
		return;
	}
	chmod(path, 0700);
	dir = opendir(path);
	if (dir) {
		while ((de = readdir(dir)) != NULL) {
			if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
				continue;
			join(child, path, de->d_name);
			rm_rf(child);
		}
		closedir(dir);
	}
	rmdir(path);
}

struct name_list {
	char (*items)[NAME_MAX + 1];
	size_t count;
};

static void free_names(struct name_list *l)
{
	free(l->items);
	l->items = NULL;
	l->count = 0;
}

static int cmp_name(const void *a, const void *b)
{
	return strcmp((const char *)a, (const char *)b);
}

/* Sorted names of every directory entry except "." and "..". */
static void list_dir(const char *path, struct name_list *out)
{
	DIR *dir = opendir(path);
	struct dirent *de;
	size_t cap = 0;

	memset(out, 0, sizeof(*out));
	if (!dir)
		die("cannot list %s: %s", path, strerror(errno));
	while ((de = readdir(dir)) != NULL) {
		char (*grown)[NAME_MAX + 1];

		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (out->count == cap) {
			cap = cap ? cap * 2 : 16;
			grown = realloc(out->items, cap * sizeof(*grown));
			if (!grown)
				die("out of memory");
			out->items = grown;
		}
		snprintf(out->items[out->count], NAME_MAX + 1, "%s", de->d_name);
		++out->count;
	}
	closedir(dir);
	if (out->count)
		qsort(out->items, out->count, sizeof(*out->items), cmp_name);
}

static int names_equal(const struct name_list *a, const struct name_list *b)
{
	if (a->count != b->count)
		return 0;
	for (size_t i = 0; i < a->count; ++i)
		if (strcmp(a->items[i], b->items[i]))
			return 0;
	return 1;
}

static size_t list_count_prefix(const struct name_list *l, const char *prefix)
{
	size_t n = 0;

	for (size_t i = 0; i < l->count; ++i)
		if (!strncmp(l->items[i], prefix, strlen(prefix)))
			++n;
	return n;
}

static void check_no_temp_files(const char *dir, const char *what)
{
	struct name_list l;

	list_dir(dir, &l);
	CHECK_I(list_count_prefix(&l, ".aik-"), 0, what);
	free_names(&l);
}

/* Independent recursive copy used to keep a reference of a tree. */
static int copy_tree_ref(const char *src, const char *dst)
{
	struct stat st;
	struct dirent *de;
	DIR *dir;
	char child_src[PATH_MAX], child_dst[PATH_MAX];

	if (lstat(src, &st) != 0)
		return -1;
	if (S_ISLNK(st.st_mode)) {
		char target[PATH_MAX];
		ssize_t n = readlink(src, target, sizeof(target) - 1);

		if (n < 0)
			return -1;
		target[n] = '\0';
		return symlink(target, dst);
	}
	if (S_ISREG(st.st_mode)) {
		char buf[65536];
		ssize_t r = 0;
		int fi = open(src, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
		int fo;

		if (fi < 0)
			return -1;
		fo = open(dst, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, st.st_mode & 07777);
		if (fo < 0) {
			close(fi);
			return -1;
		}
		while ((r = read(fi, buf, sizeof(buf))) > 0) {
			if (write_all_fd(fo, buf, (size_t)r) != 0) {
				r = -1;
				break;
			}
		}
		close(fi);
		close(fo);
		if (r < 0)
			return -1;
		set_times(dst, st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
		return 0;
	}
	if (!S_ISDIR(st.st_mode)) {
		errno = ENOTSUP;
		return -1;
	}
	if (mkdir(dst, (st.st_mode & 07777) | 0700) != 0)
		return -1;
	dir = opendir(src);
	if (!dir)
		return -1;
	while ((de = readdir(dir)) != NULL) {
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		join(child_src, src, de->d_name);
		join(child_dst, dst, de->d_name);
		if (copy_tree_ref(child_src, child_dst) != 0) {
			closedir(dir);
			return -1;
		}
	}
	closedir(dir);
	if (chmod(dst, st.st_mode & 07777) != 0)
		return -1;
	set_times(dst, st.st_mtim.tv_sec, st.st_mtim.tv_nsec);
	return 0;
}

static void keep_reference(const char *src, const char *dst)
{
	if (copy_tree_ref(src, dst) != 0)
		die("cannot copy %s to %s: %s", src, dst, strerror(errno));
}

static char g_diff[1024];

static void note(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(g_diff, sizeof(g_diff), fmt, ap);
	va_end(ap);
}

static int same_file_bytes(const char *a, const char *b, size_t size)
{
	char *ba = malloc(size + 1);
	char *bb = malloc(size + 1);
	int fa = open(a, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
	int fb = -1;
	int same = 0;

	if (!ba || !bb || fa < 0)
		goto out;
	fb = open(b, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
	if (fb < 0)
		goto out;
	same = read(fa, ba, size) == (ssize_t)size && read(fb, bb, size) == (ssize_t)size &&
	       memcmp(ba, bb, size) == 0;
out:
	free(ba);
	free(bb);
	if (fa >= 0)
		close(fa);
	if (fb >= 0)
		close(fb);
	return same;
}

/* 1 when dst is a faithful copy of src (type, mode, content, listing and,
 * when times is set, mtime; symlink mtimes are not required to match). */
static int snapshot_matches(const char *src, const char *dst, int times)
{
	struct stat sa, sb;

	if (lstat(src, &sa) != 0) {
		note("reference %s is missing", src);
		return 0;
	}
	if (lstat(dst, &sb) != 0) {
		note("%s is missing (%s)", dst, strerror(errno));
		return 0;
	}
	if ((sa.st_mode & S_IFMT) != (sb.st_mode & S_IFMT)) {
		note("%s: file type differs from the reference", dst);
		return 0;
	}
	if ((sa.st_mode & 07777) != (sb.st_mode & 07777)) {
		note("%s: mode is %04o, reference %04o", dst, (unsigned)(sb.st_mode & 07777),
		     (unsigned)(sa.st_mode & 07777));
		return 0;
	}
	if (S_ISREG(sa.st_mode)) {
		if (sa.st_size != sb.st_size) {
			note("%s: size is %lld, reference %lld", dst, (long long)sb.st_size,
			     (long long)sa.st_size);
			return 0;
		}
		if (!same_file_bytes(src, dst, (size_t)sa.st_size)) {
			note("%s: content differs from the reference", dst);
			return 0;
		}
	} else if (S_ISLNK(sa.st_mode)) {
		char ta[PATH_MAX], tb[PATH_MAX];
		ssize_t na = readlink(src, ta, sizeof(ta) - 1);
		ssize_t nb = readlink(dst, tb, sizeof(tb) - 1);

		if (na != nb || na < 0 || memcmp(ta, tb, (size_t)na) != 0) {
			ta[na > 0 ? na : 0] = '\0';
			tb[nb > 0 ? nb : 0] = '\0';
			note("%s: link target is \"%s\", reference \"%s\"", dst, tb, ta);
			return 0;
		}
		return 1;
	} else if (S_ISDIR(sa.st_mode)) {
		struct name_list la, lb;
		int same = 1;

		list_dir(src, &la);
		list_dir(dst, &lb);
		if (!names_equal(&la, &lb)) {
			note("%s: directory listing differs from the reference", dst);
			same = 0;
		}
		for (size_t i = 0; same && i < la.count; ++i) {
			char ca[PATH_MAX], cb[PATH_MAX];

			join(ca, src, la.items[i]);
			join(cb, dst, lb.items[i]);
			if (!snapshot_matches(ca, cb, times))
				same = 0;
		}
		free_names(&la);
		free_names(&lb);
		if (!same)
			return 0;
	} else {
		note("%s: unexpected file type", src);
		return 0;
	}
	if (times && (sa.st_mtim.tv_sec != sb.st_mtim.tv_sec ||
		      sa.st_mtim.tv_nsec != sb.st_mtim.tv_nsec)) {
		note("%s: mtime is %lld.%09ld, reference %lld.%09ld", dst,
		     (long long)sb.st_mtim.tv_sec, (long)sb.st_mtim.tv_nsec,
		     (long long)sa.st_mtim.tv_sec, (long)sa.st_mtim.tv_nsec);
		return 0;
	}
	return 1;
}

#define CHECK_TREE(ref, got, ctx) \
	check_line(snapshot_matches((ref), (got), 1), __FILE__, __LINE__, "%s: %s", (ctx), g_diff)
/* Same without mtimes: a merge that fails half-way renews the mtime of the target directory. */
#define CHECK_TREE_CONTENT(ref, got, ctx) \
	check_line(snapshot_matches((ref), (got), 0), __FILE__, __LINE__, "%s: %s", (ctx), g_diff)

/* -------------------------------------------------------------------------
 * Browser helpers
 * ------------------------------------------------------------------------- */

static size_t find_index(const struct file_browser *b, const char *name)
{
	for (size_t i = 0; i < file_browser_total(b); ++i)
		if (!strcmp(file_browser_entry(b, i)->name, name))
			return i;
	return (size_t)-1;
}

#define HAS(b, name) (find_index((b), (name)) != (size_t)-1)

static const char *focused_name(const struct file_browser *b)
{
	return b->count ? b->rows[b->selected].name : "";
}

static void check_order(const struct file_browser *b, const char *file, int line,
			const char *const *want, size_t n)
{
	if (file_browser_total(b) != n) {
		check_line(0, file, line, "listing has %zu entries, want %zu", file_browser_total(b), n);
		return;
	}
	for (size_t i = 0; i < n; ++i) {
		const struct file_entry *e = file_browser_entry(b, i);

		check_line(e && !strcmp(e->name, want[i]), file, line, "entry %zu is \"%s\", want \"%s\"",
			    i, e ? e->name : "(null)", want[i]);
	}
}

#define ORDER(b, ...) \
	check_order((b), __FILE__, __LINE__, (const char *[]){ __VA_ARGS__ }, \
		    sizeof((const char *[]){ __VA_ARGS__ }) / sizeof(const char *))
#define ORDER_ARRAY(b, array) \
	check_order((b), __FILE__, __LINE__, (array), sizeof(array) / sizeof((array)[0]))

static size_t selected_names(const struct file_browser *b, char out[][NAME_MAX + 1], size_t cap)
{
	size_t idx[512];
	size_t n = file_browser_get_selected(b, idx, sizeof(idx) / sizeof(idx[0]));
	size_t written = 0;

	CHECK_I(n, file_browser_selected_count(b), "get_selected agrees with selected_count");
	for (size_t i = 0; i < n && i < cap; ++i) {
		const struct file_entry *e = file_browser_entry(b, idx[i]);

		if (!e)
			break;
		snprintf(out[written++], NAME_MAX + 1, "%s", e->name);
	}
	return n == written || written == cap ? n : (size_t)-1;
}

/* 1 when exactly the listed names are selected, in whatever order. */
static int selection_is(const struct file_browser *b, ...)
{
	char names[32][NAME_MAX + 1];
	const char *want[32];
	size_t n = selected_names(b, names, 32);
	size_t m = 0;
	va_list ap;
	int ok = n <= 32;

	va_start(ap, b);
	for (const char *w = va_arg(ap, const char *); w; w = va_arg(ap, const char *)) {
		if (m < 32)
			want[m] = w;
		++m;
	}
	va_end(ap);
	ok = ok && n == m && m <= 32;
	for (size_t i = 0; ok && i < m; ++i) {
		int found = 0;

		for (size_t j = 0; j < n && !found; ++j)
			found = !strcmp(want[i], names[j]);
		ok = found;
	}
	return ok;
}

#define SELECTION_IS(b, ...) selection_is((b), __VA_ARGS__, (const char *)NULL)

/* -------------------------------------------------------------------------
 * Sandbox
 * ------------------------------------------------------------------------- */

struct sandbox {
	char dir[PATH_MAX];
	char home[PATH_MAX];
	char data[PATH_MAX];
	char config[PATH_MAX];
	char work[PATH_MAX];
};

static void sandbox(struct sandbox *s, const char *label)
{
	memset(s, 0, sizeof(*s));
	join(s->dir, root_dir, label);
	join(s->home, s->dir, "home");
	join(s->data, s->dir, "data");
	join(s->config, s->dir, "config");
	join(s->work, s->dir, "work");
	make_dir(s->home, 0755);
	make_dir(s->data, 0755);
	make_dir(s->config, 0755);
	make_dir(s->work, 0755);
	if (setenv("HOME", s->home, 1) != 0 || setenv("XDG_DATA_HOME", s->data, 1) != 0 ||
	    setenv("XDG_CONFIG_HOME", s->config, 1) != 0 || setenv("LC_ALL", "zh_CN.UTF-8", 1) != 0)
		die("cannot set the sandbox environment");
}

/* -------------------------------------------------------------------------
 * Sidebar places
 * ------------------------------------------------------------------------- */

static void test_places(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_place_info list[FILE_PLACE_COUNT], info;
	char path[PATH_MAX], real[PATH_MAX], text[PATH_MAX * 3];
	int rc;

	sandbox(&s, "01-places");
	memset(&b, 0, sizeof(b));

	CHECK(file_browser_open(&b, NULL) == 0, "open(NULL) opens the home directory");
	CHECK_S(file_browser_path(&b), s.home, "open(NULL) location");
	CHECK_I(b.active_place, FILE_PLACE_HOME, "active place after open(NULL)");
	CHECK_I(b.in_trash, 0, "the home directory is not the trash");
	CHECK_I(b.depth, 1, "the home directory is one level");

	file_browser_list_places(&b, list);
	for (int i = 0; i < FILE_PLACE_COUNT; ++i)
		CHECK_I(list[i].id, i, "list_places keeps the sidebar order");
	CHECK_S(list[FILE_PLACE_HOME].label, "主目录", "home label");
	CHECK_S(list[FILE_PLACE_HOME].path, s.home, "home path");
	CHECK_I(list[FILE_PLACE_HOME].available, 1, "home availability");
	CHECK_S(list[FILE_PLACE_DOWNLOADS].label, "下载", "downloads label");
	CHECK_S(list[FILE_PLACE_DOWNLOADS].path, join(path, s.home, "下载"),
		"downloads path while the directory is missing");
	CHECK_I(list[FILE_PLACE_DOWNLOADS].available, 0,
		"downloads must be unavailable while the directory is missing");
	CHECK_S(list[FILE_PLACE_PICTURES].label, "图片", "pictures label");
	CHECK_S(list[FILE_PLACE_PICTURES].path, join(path, s.home, "图片"),
		"pictures path while the directory is missing");
	CHECK_I(list[FILE_PLACE_PICTURES].available, 0,
		"pictures must be unavailable while the directory is missing");
	CHECK_S(list[FILE_PLACE_DEVICES].label, "设备", "devices label");
	if (list[FILE_PLACE_DEVICES].available) {
		CHECK(list[FILE_PLACE_DEVICES].path[0] == '/' &&
		      realpath(list[FILE_PLACE_DEVICES].path, real) != NULL &&
		      (!strcmp(real, "/media") || !strcmp(real, "/mnt")),
		      "the devices place points at /media or /mnt, got \"%s\"", list[FILE_PLACE_DEVICES].path);
	}
	CHECK_S(list[FILE_PLACE_TRASH].label, "回收站", "trash label");
	CHECK_S(list[FILE_PLACE_TRASH].path, join(path, s.data, "Trash/files"),
		"trash path before the trash exists");
	CHECK_I(list[FILE_PLACE_TRASH].available, 1, "trash availability with a writable XDG_DATA_HOME");
	CHECK(!is_dir(join(path, s.data, "Trash")), "listing the places must not create the trash");

	/* An unavailable place leaves the browser exactly where it was. */
	rc = file_browser_goto_place(&b, FILE_PLACE_DOWNLOADS);
	CHECK_I(rc, -1, "goto_place(downloads) without the directory");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for the missing downloads directory");
	CHECK_S(file_browser_last_error_path(&b), join(path, s.home, "下载"),
		"error path for the missing downloads directory");
	CHECK(strstr(file_browser_last_error(&b), strerror(ENOENT)) != NULL,
	      "error message names the reason: \"%s\"", file_browser_last_error(&b));
	CHECK_S(file_browser_path(&b), s.home, "the browser stays in the home directory");
	CHECK_I(b.depth, 1, "the directory stack is unchanged");
	CHECK_I(b.error, 1, "the error flag is raised");

	make_dir(join(path, s.home, "Downloads"), 0755);
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 1, "downloads availability once ~/Downloads exists");
	CHECK_S(info.path, join(real, s.home, "Downloads"), "downloads path with only ~/Downloads");

	make_dir(join(path, s.home, "下载"), 0755);
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 1, "downloads availability with ~/下载");
	CHECK_S(info.path, join(real, s.home, "下载"), "a Chinese desktop prefers ~/下载");
	if (setenv("LC_ALL", "C", 1) != 0)
		die("cannot switch LC_ALL");
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_S(info.path, join(real, s.home, "Downloads"), "an English desktop prefers ~/Downloads");
	if (setenv("LC_ALL", "zh_CN.UTF-8", 1) != 0)
		die("cannot restore LC_ALL");

	CHECK(file_browser_goto_place(&b, FILE_PLACE_DOWNLOADS) == 0, "goto_place(downloads)");
	CHECK_S(file_browser_path(&b), join(real, s.home, "下载"), "downloads location");
	CHECK_I(b.active_place, FILE_PLACE_DOWNLOADS, "active place in the downloads directory");
	rc = file_browser_goto_place(&b, FILE_PLACE_PICTURES);
	CHECK_I(rc, -1, "goto_place(pictures) without the directory");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for the missing pictures directory");
	CHECK_S(file_browser_path(&b), join(real, s.home, "下载"), "a failed goto_place keeps the location");

	/* user-dirs.dirs wins over the built-in names. */
	snprintf(text, sizeof(text),
		 "# This file is written by xdg-user-dirs\n"
		 "# Updated automatically by xdg-user-dirs-update\n"
		 "XDG_DESKTOP_DIR=\"$HOME/桌面\"\n"
		 "\tXDG_DOWNLOAD_DIR=\"$HOME/我的下载\"\n"
		 "XDG_PICTURES_DIR=\"%s/外置图片\"\n"
		 "XDG_DOCUMENTS_DIR=\"$HOME/文档\"\n",
		 s.dir);
	make_file(join(path, s.config, "user-dirs.dirs"), text, 0644);
	make_dir(join(path, s.home, "我的下载"), 0755);
	make_dir(join(path, s.dir, "外置图片"), 0755);
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 1, "downloads availability from user-dirs.dirs");
	CHECK_S(info.path, join(real, s.home, "我的下载"), "downloads path from user-dirs.dirs ($HOME/...)");
	CHECK(file_browser_place_info(&b, FILE_PLACE_PICTURES, &info) == 0, "place_info(pictures)");
	CHECK_I(info.available, 1, "pictures availability from user-dirs.dirs");
	CHECK_S(info.path, join(real, s.dir, "外置图片"), "pictures path from user-dirs.dirs (absolute)");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_PICTURES) == 0, "goto_place(pictures)");
	CHECK_S(file_browser_path(&b), join(real, s.dir, "外置图片"), "pictures location");
	CHECK_I(b.active_place, FILE_PLACE_PICTURES, "active place in the pictures directory");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_DOWNLOADS) == 0, "goto_place(downloads)");
	CHECK_S(file_browser_path(&b), join(real, s.home, "我的下载"), "downloads location");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_HOME) == 0, "goto_place(home)");
	CHECK_S(file_browser_path(&b), s.home, "home location");
	CHECK_I(b.active_place, FILE_PLACE_HOME, "active place in the home directory");

	/* The trash place creates Trash/files and Trash/info on first use. */
	{
		struct file_browser fresh;
		char files_dir[PATH_MAX], info_dir[PATH_MAX];

		memset(&fresh, 0, sizeof(fresh));
		CHECK(file_browser_trash_dir(&fresh, files_dir, info_dir) == 0,
		      "file_browser_trash_dir without an open directory");
		CHECK_S(files_dir, join(path, s.data, "Trash/files"), "trash files directory");
		CHECK_S(info_dir, join(path, s.data, "Trash/info"), "trash info directory");
	}
	CHECK(!is_dir(join(path, s.data, "Trash")), "asking for the trash location must not create it");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	CHECK_S(file_browser_path(&b), join(real, s.data, "Trash/files"), "trash location");
	CHECK_I(b.in_trash, 1, "in_trash is set in the trash");
	CHECK_I(b.active_place, FILE_PLACE_TRASH, "active place in the trash");
	CHECK_I(file_browser_total(&b), 0, "a new trash is empty");
	CHECK(is_dir(join(path, s.data, "Trash/files")), "Trash/files exists after goto_place");
	CHECK(is_dir(join(path, s.data, "Trash/info")), "Trash/info exists after goto_place");
	CHECK_I(mode_of(join(path, s.data, "Trash")), 0700, "Trash mode");
	CHECK_I(mode_of(join(path, s.data, "Trash/files")), 0700, "Trash/files mode");
	CHECK_I(mode_of(join(path, s.data, "Trash/info")), 0700, "Trash/info mode");
	CHECK(file_browser_place_info(&b, FILE_PLACE_TRASH, &info) == 0, "place_info(trash)");
	CHECK_I(info.available, 1, "trash availability after it was created");
	CHECK_S(info.path, join(real, s.data, "Trash/files"), "trash place path");

	/* The devices place depends on the machine: only invariants are checked. */
	CHECK(file_browser_place_info(&b, FILE_PLACE_DEVICES, &info) == 0, "place_info(devices)");
	if (info.available) {
		CHECK(file_browser_goto_place(&b, FILE_PLACE_DEVICES) == 0, "goto_place(devices)");
		CHECK(realpath(info.path, real) != NULL, "the devices path resolves");
		CHECK_S(file_browser_path(&b), real, "devices location");
		CHECK_I(b.active_place, FILE_PLACE_DEVICES, "active place in the devices directory");
	} else {
		rc = file_browser_goto_place(&b, FILE_PLACE_DEVICES);
		CHECK_I(rc, -1, "goto_place(devices) without /media and /mnt");
	}
	CHECK(file_browser_goto_place(&b, FILE_PLACE_HOME) == 0, "goto_place(home)");

	/* An XDG entry whose directory is gone falls back to an existing one. */
	make_file(join(path, s.config, "user-dirs.dirs"),
		  "XDG_DOWNLOAD_DIR=\"$HOME/不存在\"\nXDG_PICTURES_DIR=\"$HOME/不存在\"\n", 0644);
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 1, "downloads availability with a stale user-dirs.dirs entry");
	CHECK_S(info.path, join(real, s.home, "下载"), "a stale user-dirs.dirs entry is skipped");

	/* Without a config file the built-in names are used. */
	if (unlink(join(path, s.config, "user-dirs.dirs")) != 0 || rmdir(join(path, s.home, "下载")) != 0)
		die("cannot remove the download directories: %s", strerror(errno));
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_S(info.path, join(real, s.home, "Downloads"), "only ~/Downloads exists");
	if (setenv("LC_ALL", "C", 1) != 0)
		die("cannot switch LC_ALL");
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_S(info.path, join(real, s.home, "Downloads"), "only ~/Downloads exists (English locale)");
	if (setenv("LC_ALL", "zh_CN.UTF-8", 1) != 0)
		die("cannot restore LC_ALL");
	if (rmdir(join(path, s.home, "Downloads")) != 0)
		die("cannot remove ~/Downloads: %s", strerror(errno));
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 0, "downloads availability without any candidate");
	CHECK_S(info.path, join(real, s.home, "下载"), "the Chinese candidate is offered (Chinese locale)");
	if (setenv("LC_ALL", "C", 1) != 0)
		die("cannot switch LC_ALL");
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_S(info.path, join(real, s.home, "Downloads"), "the English candidate is offered (English locale)");
	if (setenv("LC_ALL", "zh_CN.UTF-8", 1) != 0)
		die("cannot restore LC_ALL");
	rc = file_browser_goto_place(&b, FILE_PLACE_DOWNLOADS);
	CHECK_I(rc, -1, "goto_place(downloads) after the directory was removed");
	CHECK_S(file_browser_path(&b), s.home, "the browser stays in the home directory");

	/* Without XDG_CONFIG_HOME the file is read from ~/.config. */
	make_dir(join(path, s.home, ".config"), 0755);
	make_file(join(path, s.home, ".config/user-dirs.dirs"), "XDG_DOWNLOAD_DIR=\"$HOME/配置下载\"\n", 0644);
	make_dir(join(path, s.home, "配置下载"), 0755);
	if (unsetenv("XDG_CONFIG_HOME") != 0)
		die("cannot unset XDG_CONFIG_HOME");
	CHECK(file_browser_place_info(&b, FILE_PLACE_DOWNLOADS, &info) == 0, "place_info(downloads)");
	CHECK_I(info.available, 1, "downloads availability from ~/.config/user-dirs.dirs");
	CHECK_S(info.path, join(real, s.home, "配置下载"), "downloads path from ~/.config/user-dirs.dirs");
	if (setenv("XDG_CONFIG_HOME", s.config, 1) != 0)
		die("cannot restore XDG_CONFIG_HOME");

	/* Unknown place ids are rejected without moving the browser. */
	rc = file_browser_goto_place(&b, (enum file_place)FILE_PLACE_COUNT);
	CHECK_I(rc, -1, "goto_place(FILE_PLACE_COUNT)");
	rc = file_browser_goto_place(&b, (enum file_place)-1);
	CHECK_I(rc, -1, "goto_place(-1)");
	CHECK_S(file_browser_path(&b), s.home, "an unknown place keeps the location");
	rc = file_browser_place_info(&b, (enum file_place)FILE_PLACE_COUNT, &info);
	CHECK_I(rc, -1, "place_info(FILE_PLACE_COUNT)");
	CHECK(file_browser_place_info(NULL, FILE_PLACE_HOME, &info) == 0, "place_info without a browser");
	CHECK_S(info.path, s.home, "place_info without a browser uses $HOME");
	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Path, up, back and forward navigation
 * ------------------------------------------------------------------------- */

static void test_navigation(void)
{
	struct sandbox s;
	struct file_browser b, b2;
	char p[PATH_MAX], q[PATH_MAX], here[PATH_MAX], last[PATH_MAX];
	size_t total, depth, steps;
	int rc, i;

	sandbox(&s, "02-nav");
	/* "~" resolves to $HOME: make it the directory under test. */
	if (setenv("HOME", s.work, 1) != 0)
		die("cannot point HOME at the work directory");

	make_dir(join(p, s.work, "a/b/c"), 0755);
	make_dir(join(p, s.work, "d"), 0755);
	make_dir(join(p, s.work, "locked/sub"), 0755);
	make_file(join(p, s.work, "locked/sub/inside.txt"), "inside\n", 0644);
	make_dir(join(p, s.work, "noread"), 0755);
	if (chmod(join(p, s.work, "noread"), 0100) != 0)
		die("cannot chmod noread: %s", strerror(errno));
	join(q, s.work, "a/b/c");
	for (i = 0; i < 12; ++i) {
		char name[NAME_MAX + 1], file[PATH_MAX];

		snprintf(name, sizeof(name), "f%02d.txt", i);
		make_file(join(file, q, name), "x\n", 0644);
	}
	for (i = 0; i < 70; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "h%02d", i);
		make_dir(join(p, s.work, name), 0755);
	}

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, NULL) == 0, "open(NULL)");
	CHECK_S(file_browser_path(&b), s.work, "opened in $HOME");
	CHECK_I(b.depth, 1, "depth of the top directory");
	CHECK(HAS(&b, "a") && HAS(&b, "d") && HAS(&b, "locked") && HAS(&b, "h00"),
	      "the top directory lists its subdirectories");
	CHECK_I(file_browser_total(&b), 74, "4 subdirectories plus 70 history directories");

	CHECK(file_browser_open_entry(&b, find_index(&b, "a")) == 0, "open_entry(a)");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a"), "entered a");
	CHECK_I(b.depth, 2, "depth in a");
	CHECK_I(file_browser_can_up(&b), 1, "can go up from a");
	CHECK(file_browser_open_entry(&b, find_index(&b, "b")) == 0, "open_entry(b)");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b"), "entered a/b");
	CHECK(file_browser_open_entry(&b, find_index(&b, "c")) == 0, "open_entry(c)");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b/c"), "entered a/b/c");
	CHECK_I(b.depth, 4, "depth in a/b/c");
	CHECK_I(file_browser_total(&b), 12, "12 files in a/b/c");
	CHECK_I(b.count, FILE_PAGE, "one page is filled");
	CHECK_I(b.more, 1, "more pages follow");
	CHECK(file_browser_open_entry(&b, file_browser_total(&b)) == -1, "open_entry past the end");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b/c"), "a bad index does not move the browser");

	CHECK(file_browser_up(&b) == 0, "up from a/b/c");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b"), "up lands in a/b");
	CHECK_I(b.depth, 3, "depth in a/b");
	CHECK_S(focused_name(&b), "c", "the cursor rests on the directory just left");
	CHECK(file_browser_up(&b) == 0, "up from a/b");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a"), "up lands in a");
	CHECK_S(focused_name(&b), "b", "the cursor rests on b");

	/* "up" is part of the history, so back walks down the same path again. */
	CHECK(file_browser_back(&b) == 0, "back from a");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b"), "back after two ups lands in a/b");
	CHECK(file_browser_back(&b) == 0, "back from a/b");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b/c"), "back lands in a/b/c");
	for (i = 0; i < 3; ++i)
		CHECK(file_browser_back(&b) == 0, "back step %d", i);
	CHECK_S(file_browser_path(&b), s.work, "back reaches the directory the browser started in");
	CHECK_I(file_browser_can_back(&b), 0, "no further back than the start");
	CHECK(file_browser_back(&b) == -1, "back at the start fails");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno when there is nothing to go back to");
	CHECK_S(file_browser_path(&b), s.work, "a failed back keeps the location");
	for (i = 0; i < 5; ++i)
		CHECK(file_browser_forward(&b) == 0, "forward step %d", i);
	CHECK_S(file_browser_path(&b), join(p, s.work, "a"), "forward returns to the newest location");
	CHECK_I(file_browser_can_forward(&b), 0, "no further forward from the newest entry");
	CHECK(file_browser_forward(&b) == -1, "forward at the newest entry fails");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a"), "a failed forward keeps the location");
	CHECK(file_browser_back(&b) == 0, "back from a");
	CHECK(file_browser_navigate(&b, join(p, s.work, "d")) == 0, "navigate(d)");
	CHECK_I(file_browser_can_forward(&b), 0, "a new navigation drops the forward history");
	CHECK(file_browser_forward(&b) == -1, "forward after a new navigation fails");
	CHECK_S(file_browser_path(&b), join(p, s.work, "d"), "the browser stays in d");

	CHECK(file_browser_navigate(&b, join(p, s.work, "a/b/c")) == 0, "navigate(a/b/c)");
	CHECK_I(b.depth, 4, "depth after navigate into the home directory");
	file_browser_level(&b, 0);
	CHECK_S(file_browser_path(&b), s.work, "level(0) returns to the anchor");
	CHECK_I(b.depth, 1, "depth after level(0)");
	file_browser_level(&b, 0);
	file_browser_level(&b, 5);
	CHECK_S(file_browser_path(&b), s.work, "level() cannot go below the anchor");
	CHECK_I(b.depth, 1, "depth after an out-of-range level()");

	CHECK(file_browser_navigate(&b, "~/a/b/c") == 0, "navigate(~)");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b/c"), "~/a/b/c");
	CHECK(file_browser_navigate(&b, "../../../d") == 0, "navigate(relative)");
	CHECK_S(file_browser_path(&b), join(p, s.work, "d"), "relative paths resolve against the current directory");
	CHECK(file_browser_navigate(&b, join(p, s.work, "a/")) == 0, "navigate with a trailing slash");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a"), "the trailing slash is dropped");
	CHECK(file_browser_navigate(&b, ".././a/b") == 0, "navigate with dot components");
	CHECK_S(file_browser_path(&b), join(p, s.work, "a/b"), "dot components are resolved");

	/* Failures report the path as given and leave everything else alone. */
	join(here, s.work, "a/b");
	total = file_browser_total(&b);
	depth = b.depth;
	rc = file_browser_navigate(&b, join(p, s.work, "missing"));
	CHECK_I(rc, -1, "navigate to a missing directory");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for a missing directory");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "missing"), "error path for a missing directory");
	CHECK_S(file_browser_path(&b), here, "a failed navigate keeps the location");
	CHECK_I(file_browser_total(&b), total, "a failed navigate keeps the listing");
	CHECK_I(b.depth, depth, "a failed navigate keeps the depth");
	CHECK_I(b.error, 1, "a failed navigate raises the error flag");
	rc = file_browser_navigate(&b, join(p, s.work, "a/b/c/f00.txt"));
	CHECK_I(rc, -1, "navigate to a file");
	CHECK_I(file_browser_last_errno(&b), ENOTDIR, "errno when the target is a file");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "a/b/c/f00.txt"), "error path for a file target");
	rc = file_browser_navigate(&b, "relative-missing");
	CHECK_I(rc, -1, "navigate to a missing relative path");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for a missing relative path");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "a/b/relative-missing"),
		"a relative path is reported against the current directory");
	rc = file_browser_navigate(&b, "~/nope");
	CHECK_I(rc, -1, "navigate(~) to a missing directory");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "nope"), "a ~ path is reported expanded");
	rc = file_browser_navigate(&b, join(p, s.work, "noread"));
	CHECK_I(rc, -1, "navigate to a directory without read permission");
	CHECK_I(file_browser_last_errno(&b), EACCES, "errno for a directory without read permission");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "noread"), "error path for an unreadable directory");
	CHECK_S(file_browser_path(&b), here, "an unreadable target keeps the location");
	rc = file_browser_navigate(&b, NULL);
	CHECK_I(rc, -1, "navigate(NULL)");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "errno for navigate(NULL)");
	rc = file_browser_navigate(&b, "");
	CHECK_I(rc, -1, "navigate(\"\")");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "errno for navigate(\"\")");
	CHECK(file_browser_refresh(&b) == 0, "refresh clears the error");
	CHECK_I(b.error, 0, "refresh lowers the error flag");
	CHECK_I(file_browser_last_errno(&b), 0, "refresh clears the last errno");

	/* Going up fails cleanly while the parent cannot be listed. */
	CHECK(file_browser_navigate(&b, join(p, s.work, "locked/sub")) == 0, "enter locked/sub");
	CHECK_I(b.depth, 3, "depth in locked/sub");
	if (chmod(join(p, s.work, "locked"), 0100) != 0)
		die("cannot chmod locked: %s", strerror(errno));
	rc = file_browser_up(&b);
	CHECK_I(rc, -1, "up from a directory whose parent lost read permission");
	CHECK_I(file_browser_last_errno(&b), EACCES, "errno when the parent cannot be listed");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "locked"), "the unreadable parent is reported");
	CHECK_S(file_browser_path(&b), join(p, s.work, "locked/sub"), "a failed up keeps the location");
	CHECK_I(b.depth, 3, "a failed up keeps the depth");
	CHECK_I(file_browser_total(&b), 1, "a failed up keeps the listing");
	if (chmod(join(p, s.work, "locked"), 0755) != 0)
		die("cannot restore locked: %s", strerror(errno));
	CHECK(file_browser_up(&b) == 0, "up once the parent is readable again");
	CHECK_S(file_browser_path(&b), join(p, s.work, "locked"), "up lands in locked");
	CHECK_S(focused_name(&b), "sub", "the cursor rests on sub");

	/* Fresh browsers, so the parent has no open descriptor. */
	file_browser_close(&b);
	memset(&b, 0, sizeof(b));
	rc = file_browser_open(&b, join(p, s.work, "noread"));
	CHECK_I(rc, -1, "open an unreadable directory");
	CHECK_I(file_browser_last_errno(&b), EACCES, "errno for an unreadable directory");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "noread"), "error path for an unreadable directory");
	CHECK_I(b.depth, 0, "a failed open leaves no open directory");
	CHECK_S(file_browser_path(&b), "", "a failed open leaves no path");
	rc = file_browser_open(&b, join(p, s.work, "missing"));
	CHECK_I(rc, -1, "open a missing directory");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for a missing directory on open");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "missing"), "error path for a missing directory on open");
	rc = file_browser_open(&b, join(p, s.work, "a/b/c/f00.txt"));
	CHECK_I(rc, -1, "open a file");
	CHECK_I(file_browser_last_errno(&b), ENOTDIR, "errno when opening a file");
	rc = file_browser_open(&b, "relative/path");
	CHECK_I(rc, -1, "open a relative path");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "errno for a relative path on open");
	rc = file_browser_open(&b, "");
	CHECK_I(rc, -1, "open(\"\")");
	CHECK(file_browser_open(NULL, s.work) == -1, "open without a browser");
	CHECK(file_browser_open(&b, join(p, s.work, "locked/sub")) == 0, "open locked/sub");
	if (chmod(join(p, s.work, "locked"), 0100) != 0)
		die("cannot chmod locked: %s", strerror(errno));
	rc = file_browser_up(&b);
	CHECK_I(rc, -1, "up into a directory that cannot be opened");
	CHECK_I(file_browser_last_errno(&b), EACCES, "errno when the parent cannot be opened");
	CHECK_S(file_browser_last_error_path(&b), join(p, s.work, "locked"), "the parent that cannot be opened is reported");
	CHECK_S(file_browser_path(&b), join(p, s.work, "locked/sub"), "a failed up keeps the location");
	CHECK_I(b.depth, 1, "a failed up keeps the depth");
	if (chmod(join(p, s.work, "locked"), 0755) != 0)
		die("cannot restore locked: %s", strerror(errno));

	/* Up keeps working until the filesystem root. */
	CHECK(file_browser_open(&b, NULL) == 0, "reopen $HOME");
	CHECK(file_browser_up(&b) == 0, "up from $HOME");
	CHECK_S(file_browser_path(&b), s.dir, "up from $HOME lands in its parent");
	CHECK_S(focused_name(&b), "work", "the cursor rests on the directory just left");
	{
		/* One level per component of the sandbox path leads up to "/". */
		size_t want_steps = 0;

		for (const char *c = s.dir; *c; ++c)
			if (*c == '/')
				++want_steps;
		steps = 0;
		while (file_browser_can_up(&b) && steps < 32) {
			snprintf(last, sizeof(last), "%s", file_browser_path(&b));
			CHECK(file_browser_up(&b) == 0, "up step %zu", steps);
			++steps;
		}
		CHECK_I(steps, want_steps, "levels between the parent of $HOME and /");
	}
	CHECK_S(file_browser_path(&b), "/", "up ends at the filesystem root");
	CHECK_I(file_browser_can_up(&b), 0, "nothing above the filesystem root");
	CHECK(file_browser_up(&b) == 0, "up at the filesystem root is a no-op");
	CHECK_S(file_browser_path(&b), "/", "the no-op up keeps the location");
	CHECK(file_browser_back(&b) == 0, "back from /");
	CHECK_S(file_browser_path(&b), last, "back lands on the previous directory");

	/* The trash root is a dead end for "up". */
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	CHECK_I(file_browser_can_up(&b), 0, "nothing above the trash root");
	CHECK(file_browser_up(&b) == 0, "up at the trash root is a no-op");
	CHECK_S(file_browser_path(&b), join(p, s.data, "Trash/files"), "the browser stays in the trash");

	/* The history is capped and still walks correctly once it is full. */
	memset(&b2, 0, sizeof(b2));
	{
		char name[NAME_MAX + 1], dir[PATH_MAX];

		snprintf(name, sizeof(name), "h00");
		CHECK(file_browser_open(&b2, join(dir, s.work, name)) == 0, "open h00");
		for (i = 1; i < 70; ++i) {
			snprintf(name, sizeof(name), "h%02d", i);
			CHECK(file_browser_navigate(&b2, join(dir, s.work, name)) == 0, "navigate to h%02d", i);
		}
		CHECK_I(b2.history_count, FILE_HISTORY_MAX, "the history is capped");
		steps = 0;
		while (file_browser_back(&b2) == 0 && steps < 100)
			++steps;
		CHECK_I(steps, FILE_HISTORY_MAX - 1, "back steps from the newest entry");
		snprintf(name, sizeof(name), "h%02d", 70 - (int)FILE_HISTORY_MAX);
		CHECK_S(file_browser_path(&b2), join(dir, s.work, name), "back ends at the oldest kept entry");
		CHECK_I(file_browser_can_back(&b2), 0, "nothing behind the oldest kept entry");
		CHECK(file_browser_back(&b2) == -1, "back past the oldest kept entry fails");
		steps = 0;
		while (file_browser_forward(&b2) == 0 && steps < 100)
			++steps;
		CHECK_I(steps, FILE_HISTORY_MAX - 1, "forward steps from the oldest kept entry");
		CHECK_S(file_browser_path(&b2), join(dir, s.work, "h69"), "forward ends at the newest entry");
		CHECK(file_browser_back(&b2) == 0, "back from h69");
		CHECK_S(file_browser_path(&b2), join(dir, s.work, "h68"), "back lands on h68");
		CHECK(file_browser_navigate(&b2, join(dir, s.work, "h00")) == 0, "navigate to h00");
		CHECK_I(file_browser_can_forward(&b2), 0, "a new navigation drops the forward history");
	}

	file_browser_close(&b2);
	CHECK_I(b2.depth, 0, "close releases every directory");
	CHECK_I(b2.history_count, 0, "close releases the history");
	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Search and sorting
 * ------------------------------------------------------------------------- */

static void test_search_sort(void)
{
	static const char *const dir_names[] = { "甲目录", "乙目录", "Adir" };
	static const time_t dir_times[] = { 900, 50, 700 };
	static const struct {
		const char *name;
		size_t size;
		time_t sec;
		long nsec;
	} files[] = {
		{ "报告-一季度.txt", 10000, 600, 0 },
		{ "alpha.txt", 6000, 200, 1 },
		{ "Gamma", 8000, 100, 0 },
		{ "年度报告.txt", 9000, 500, 0 },
		{ "beta.txt", 7000, 200, 2 },
		{ "Alpha.txt", 5000, 300, 0 },
		{ "报告-二季度.txt", 11000, 250, 0 },
		{ "delta.md", 7000, 400, 0 },
	};
	/*
	 * Names compare ASCII case-insensitively and otherwise by UTF-8 bytes,
	 * which is code point order: 乙 (U+4E59) < 年 (U+5E74) < 报 (U+62A5) < 甲 (U+7532).
	 */
	static const char *const by_name_asc[] = {
		"Adir", "乙目录", "甲目录", "Alpha.txt", "alpha.txt", "beta.txt", "delta.md", "Gamma",
		"年度报告.txt", "报告-一季度.txt", "报告-二季度.txt"
	};
	static const char *const by_name_desc[] = {
		"甲目录", "乙目录", "Adir", "报告-二季度.txt", "报告-一季度.txt", "年度报告.txt", "Gamma",
		"delta.md", "beta.txt", "alpha.txt", "Alpha.txt"
	};
	static const char *const by_name_asc_mixed[] = {
		"Adir", "Alpha.txt", "alpha.txt", "beta.txt", "delta.md", "Gamma", "乙目录",
		"年度报告.txt", "报告-一季度.txt", "报告-二季度.txt", "甲目录"
	};
	static const char *const by_name_desc_mixed[] = {
		"甲目录", "报告-二季度.txt", "报告-一季度.txt", "年度报告.txt", "乙目录", "Gamma",
		"delta.md", "beta.txt", "alpha.txt", "Alpha.txt", "Adir"
	};
	/* Directories report a small st_size, so they sort before 5000-byte files. */
	static const char *const by_size_asc[] = {
		"Adir", "乙目录", "甲目录", "Alpha.txt", "alpha.txt", "beta.txt", "delta.md", "Gamma",
		"年度报告.txt", "报告-一季度.txt", "报告-二季度.txt"
	};
	static const char *const by_size_desc[] = {
		"Adir", "乙目录", "甲目录", "报告-二季度.txt", "报告-一季度.txt", "年度报告.txt", "Gamma",
		"beta.txt", "delta.md", "alpha.txt", "Alpha.txt"
	};
	static const char *const by_size_desc_mixed[] = {
		"报告-二季度.txt", "报告-一季度.txt", "年度报告.txt", "Gamma", "beta.txt", "delta.md",
		"alpha.txt", "Alpha.txt", "Adir", "乙目录", "甲目录"
	};
	static const char *const by_time_asc[] = {
		"乙目录", "Adir", "甲目录", "Gamma", "alpha.txt", "beta.txt", "报告-二季度.txt", "Alpha.txt",
		"delta.md", "年度报告.txt", "报告-一季度.txt"
	};
	static const char *const by_time_desc[] = {
		"甲目录", "Adir", "乙目录", "报告-一季度.txt", "年度报告.txt", "delta.md", "Alpha.txt",
		"报告-二季度.txt", "beta.txt", "alpha.txt", "Gamma"
	};
	static const char *const by_time_desc_mixed[] = {
		"甲目录", "Adir", "报告-一季度.txt", "年度报告.txt", "delta.md", "Alpha.txt", "报告-二季度.txt",
		"beta.txt", "alpha.txt", "Gamma", "乙目录"
	};
	struct sandbox s;
	struct file_browser b;
	char p[PATH_MAX], query[FILE_SEARCH_MAX + 8];
	size_t i;

	sandbox(&s, "03-search-sort");
	for (i = 0; i < 3; ++i)
		make_dir(join(p, s.work, dir_names[i]), 0755);
	for (i = 0; i < 8; ++i)
		make_blob(join(p, s.work, files[i].name), files[i].size, (unsigned)i + 1, 0644);
	make_file(join(p, s.work, ".secret"), "hidden\n", 0600);
	make_dir(join(p, s.work, ".hdir"), 0755);
	for (i = 0; i < 3; ++i)
		set_times(join(p, s.work, dir_names[i]), BASE_TIME + dir_times[i], 0);
	for (i = 0; i < 8; ++i)
		set_times(join(p, s.work, files[i].name), BASE_TIME + files[i].sec, files[i].nsec);

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the sorting directory");
	CHECK_I(file_browser_total(&b), 11, "hidden entries stay hidden by default");
	ORDER_ARRAY(&b, by_name_asc);

	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 1);
	ORDER_ARRAY(&b, by_name_asc);
	file_browser_set_sort(&b, FILE_SORT_NAME, 1, 1);
	ORDER_ARRAY(&b, by_name_desc);
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 0);
	ORDER_ARRAY(&b, by_name_asc_mixed);
	file_browser_set_sort(&b, FILE_SORT_NAME, 1, 0);
	ORDER_ARRAY(&b, by_name_desc_mixed);
	file_browser_set_sort(&b, FILE_SORT_SIZE, 0, 1);
	ORDER_ARRAY(&b, by_size_asc);
	file_browser_set_sort(&b, FILE_SORT_SIZE, 1, 1);
	ORDER_ARRAY(&b, by_size_desc);
	file_browser_set_sort(&b, FILE_SORT_SIZE, 1, 0);
	ORDER_ARRAY(&b, by_size_desc_mixed);
	file_browser_set_sort(&b, FILE_SORT_MTIME, 0, 1);
	ORDER_ARRAY(&b, by_time_asc);
	file_browser_set_sort(&b, FILE_SORT_MTIME, 1, 1);
	ORDER_ARRAY(&b, by_time_desc);
	file_browser_set_sort(&b, FILE_SORT_MTIME, 1, 0);
	ORDER_ARRAY(&b, by_time_desc_mixed);

	/* An unknown field falls back to the name. */
	file_browser_set_sort(&b, (enum file_sort_field)99, 0, 1);
	ORDER_ARRAY(&b, by_name_asc);
	CHECK_I(b.sort_field, FILE_SORT_NAME, "an unknown sort field becomes FILE_SORT_NAME");

	/* The cursor stays on its entry when the order changes. */
	file_browser_select_single(&b, find_index(&b, "Gamma"));
	file_browser_select_clear(&b);
	CHECK_S(focused_name(&b), "Gamma", "cursor on Gamma");
	file_browser_set_sort(&b, FILE_SORT_SIZE, 1, 1);
	CHECK_S(focused_name(&b), "Gamma", "the cursor stays on Gamma after resorting");
	CHECK_I(b.offset + b.selected, find_index(&b, "Gamma"), "the cursor is on the page holding Gamma");
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 1);

	/* Hidden entries. */
	CHECK(file_browser_set_show_hidden(&b, 1) == 0, "show hidden entries");
	CHECK_I(file_browser_total(&b), 13, "hidden entries are listed when shown");
	ORDER(&b, ".hdir", "Adir", "乙目录", "甲目录", ".secret", "Alpha.txt", "alpha.txt", "beta.txt",
	      "delta.md", "Gamma", "年度报告.txt", "报告-一季度.txt", "报告-二季度.txt");
	CHECK(file_browser_set_show_hidden(&b, 0) == 0, "hide hidden entries");
	CHECK_I(file_browser_total(&b), 11, "hidden entries are gone again");

	/* Search: UTF-8 substrings and ASCII case-insensitive matches. */
	CHECK(file_browser_set_search(&b, "报告") == 0, "search 报告");
	CHECK_S(file_browser_search(&b), "报告", "the current query is returned");
	CHECK_I(file_browser_total(&b), 3, "three names contain 报告");
	ORDER(&b, "年度报告.txt", "报告-一季度.txt", "报告-二季度.txt");
	CHECK(file_browser_set_search(&b, "ALPHA") == 0, "search ALPHA");
	ORDER(&b, "Alpha.txt", "alpha.txt");
	CHECK(file_browser_set_search(&b, "alpha") == 0, "search alpha");
	ORDER(&b, "Alpha.txt", "alpha.txt");
	CHECK(file_browser_set_search(&b, "aLpHa") == 0, "search aLpHa");
	ORDER(&b, "Alpha.txt", "alpha.txt");
	CHECK(file_browser_set_search(&b, "a") == 0, "search a");
	ORDER(&b, "Adir", "Alpha.txt", "alpha.txt", "beta.txt", "delta.md", "Gamma");
	CHECK(file_browser_set_search(&b, "A.T") == 0, "search A.T");
	ORDER(&b, "Alpha.txt", "alpha.txt", "beta.txt");
	CHECK(file_browser_set_search(&b, "度") == 0, "search 度");
	CHECK_I(file_browser_total(&b), 3, "three names contain 度");
	CHECK(file_browser_set_search(&b, "季度") == 0, "search 季度");
	ORDER(&b, "报告-一季度.txt", "报告-二季度.txt");
	CHECK(file_browser_set_search(&b, "一季度.txt") == 0, "search across Chinese and ASCII");
	ORDER(&b, "报告-一季度.txt");
	CHECK(file_browser_set_search(&b, "报告-一季度.txt") == 0, "search for a whole name");
	ORDER(&b, "报告-一季度.txt");

	/* No match. */
	CHECK(file_browser_set_search(&b, "zzz") == 0, "search zzz");
	CHECK_I(file_browser_total(&b), 0, "nothing matches zzz");
	CHECK_I(b.count, 0, "no rows are shown for zzz");
	CHECK(file_browser_entry(&b, 0) == NULL, "no entry for zzz");
	CHECK(file_browser_entry(&b, 1000) == NULL, "no entry past the end");
	CHECK(file_browser_entry(NULL, 0) == NULL, "no entry without a browser");
	CHECK_I(file_browser_total(NULL), 0, "no total without a browser");
	CHECK(file_browser_open_entry(&b, 0) == -1, "nothing to open for zzz");
	CHECK_S(file_browser_path(&b), s.work, "an empty result keeps the location");

	/* Clearing and rejecting queries. */
	CHECK(file_browser_set_search(&b, "") == 0, "clear the query");
	CHECK_I(file_browser_total(&b), 11, "clearing the query shows everything");
	CHECK(file_browser_set_search(&b, "zzz") == 0, "search zzz again");
	CHECK(file_browser_set_search(&b, NULL) == 0, "clear the query with NULL");
	CHECK_S(file_browser_search(&b), "", "the query is empty after NULL");
	CHECK_I(file_browser_total(&b), 11, "clearing with NULL shows everything");
	CHECK(file_browser_set_search(&b, "\xff\xfe") == -1, "reject invalid UTF-8");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "errno for invalid UTF-8");
	CHECK_S(file_browser_search(&b), "", "a rejected query is not stored");
	CHECK_I(file_browser_total(&b), 11, "a rejected query keeps the listing");
	memset(query, 'a', FILE_SEARCH_MAX + 2);
	query[FILE_SEARCH_MAX + 2] = '\0';
	CHECK(file_browser_set_search(&b, query) == -1, "reject an over-long query");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "errno for an over-long query");
	CHECK(file_browser_set_search(NULL, "x") == -1, "search without a browser");

	/* Search combined with sorting. */
	CHECK(file_browser_set_search(&b, "报告") == 0, "search 报告");
	file_browser_set_sort(&b, FILE_SORT_SIZE, 1, 1);
	ORDER(&b, "报告-二季度.txt", "报告-一季度.txt", "年度报告.txt");
	file_browser_set_sort(&b, FILE_SORT_MTIME, 0, 1);
	ORDER(&b, "报告-二季度.txt", "年度报告.txt", "报告-一季度.txt");

	/* Hidden entries are not searched until they are shown. */
	CHECK(file_browser_set_search(&b, ".sec") == 0, "search .sec");
	CHECK_I(file_browser_total(&b), 0, "a hidden file is not found while hidden");
	CHECK(file_browser_set_show_hidden(&b, 1) == 0, "show hidden entries during a search");
	ORDER(&b, ".secret");
	CHECK(file_browser_set_show_hidden(&b, 0) == 0, "hide hidden entries during a search");
	CHECK_I(file_browser_total(&b), 0, "the hidden file is gone again");

	/* Refresh keeps the query and picks up new files. */
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 1);
	CHECK(file_browser_set_search(&b, "b") == 0, "search b");
	ORDER(&b, "beta.txt");
	make_file(join(p, s.work, "ab.new"), "new\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh during a search");
	ORDER(&b, "ab.new", "beta.txt");
	CHECK_S(file_browser_search(&b), "b", "refresh keeps the query");
	CHECK(file_browser_set_search(&b, "") == 0, "clear the query");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Multi-selection
 * ------------------------------------------------------------------------- */

static void test_selection(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX];
	char names[32][NAME_MAX + 1];
	size_t n, idx[4];

	sandbox(&s, "04-select");
	for (int i = 0; i < 17; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "f%02d", i);
		make_file(join(p, s.work, name), "x\n", 0644);
	}

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the selection directory");
	CHECK_I(file_browser_total(&b), 17, "17 files");
	CHECK_I(b.more, 1, "the listing spans three pages");
	CHECK_I(file_browser_selected_count(&b), 0, "nothing is selected after opening");
	CHECK_I(file_browser_get_selected(&b, idx, 4), 0, "no selected index after opening");
	CHECK_I(file_browser_is_selected(&b, 0), 0, "row 0 is not selected after opening");
	CHECK_I(file_browser_is_selected(&b, 17), 0, "a past-the-end row is never selected");

	/* Single selection. */
	CHECK(file_browser_select_single(&b, 3) == 0, "select_single(3)");
	CHECK_I(file_browser_selected_count(&b), 1, "one row after select_single");
	CHECK_I(file_browser_is_selected(&b, 3), 1, "row 3 is selected");
	CHECK_I(file_browser_is_selected(&b, 2), 0, "row 2 is not selected");
	CHECK_I(file_browser_is_selected(&b, 4), 0, "row 4 is not selected");
	CHECK_I(b.selected, 3, "select_single moves the cursor");
	CHECK_I(b.rows[3].selected, 1, "the visible row carries the selection flag");
	CHECK_I(b.has_anchor, 1, "select_single sets the anchor");
	CHECK_I(b.select_anchor, 3, "the anchor is row 3");

	/* Toggling adds and removes. */
	CHECK(file_browser_select_toggle(&b, 5) == 0, "select_toggle(5)");
	CHECK_I(file_browser_selected_count(&b), 2, "two rows after adding row 5");
	CHECK_I(file_browser_is_selected(&b, 3), 1, "row 3 stays selected");
	CHECK_I(file_browser_is_selected(&b, 5), 1, "row 5 is selected");
	CHECK_I(b.rows[5].selected, 1, "the toggled row is flagged on the page");
	CHECK_I(b.select_anchor, 5, "select_toggle moves the anchor");
	CHECK(file_browser_select_toggle(&b, 3) == 0, "select_toggle(3) again");
	CHECK_I(file_browser_selected_count(&b), 1, "one row after removing row 3");
	CHECK_I(file_browser_is_selected(&b, 3), 0, "row 3 is no longer selected");
	CHECK_I(file_browser_is_selected(&b, 5), 1, "row 5 is still selected");
	CHECK_I(b.select_anchor, 3, "the anchor follows the toggled row");

	/* A range replaces the selection. */
	CHECK(file_browser_select_range(&b, 2, 6) == 0, "select_range(2, 6)");
	CHECK_I(file_browser_selected_count(&b), 5, "five rows in the range");
	n = selected_names(&b, names, 32);
	CHECK_I(n, 5, "get_selected returns the range");
	CHECK(n == 5 && !strcmp(names[0], "f02") && !strcmp(names[4], "f06"), "the range runs f02..f06");
	CHECK_I(b.offset + b.selected, 6, "the range ends at the cursor");
	CHECK_I(b.select_anchor, 2, "the range anchors at its start");
	CHECK(file_browser_select_range(&b, 6, 2) == 0, "select_range(6, 2)");
	CHECK_I(file_browser_selected_count(&b), 5, "a reversed range selects the same rows");
	CHECK_I(b.offset + b.selected, 2, "the reversed range moves the cursor to its end");
	CHECK_I(b.select_anchor, 6, "the reversed range anchors at row 6");

	/* Anchor extension. */
	CHECK(file_browser_select_single(&b, 4) == 0, "select_single(4)");
	CHECK(file_browser_select_to(&b, 9) == 0, "select_to(9)");
	n = selected_names(&b, names, 32);
	CHECK(n == 6 && !strcmp(names[0], "f04") && !strcmp(names[5], "f09"), "extending down selects f04..f09");
	CHECK_I(b.offset, FILE_PAGE, "the cursor moved to the second page");
	CHECK_I(b.offset + b.selected, 9, "the cursor is on row 9");
	CHECK(file_browser_select_to(&b, 1) == 0, "select_to(1)");
	n = selected_names(&b, names, 32);
	CHECK(n == 4 && !strcmp(names[0], "f01") && !strcmp(names[3], "f04"), "extending up selects f01..f04");
	CHECK(file_browser_select_to(&b, 7) == 0, "select_to(7)");
	n = selected_names(&b, names, 32);
	CHECK(n == 4 && !strcmp(names[0], "f04") && !strcmp(names[3], "f07"),
	      "the anchor stays on f04: f04..f07");

	/* Without an anchor the extension starts at the cursor. */
	file_browser_select_clear(&b);
	CHECK_I(b.has_anchor, 0, "select_clear drops the anchor");
	CHECK_I(b.offset + b.selected, 7, "select_clear keeps the cursor");
	CHECK(file_browser_select_to(&b, 10) == 0, "select_to(10) without an anchor");
	n = selected_names(&b, names, 32);
	CHECK(n == 4 && !strcmp(names[0], "f07") && !strcmp(names[3], "f10"), "the range starts at the cursor");

	/* Selections across pages. */
	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, 0) == 0, "select_single(0)");
	CHECK(file_browser_select_toggle(&b, 12) == 0, "select_toggle(12)");
	CHECK_I(file_browser_selected_count(&b), 2, "two rows on different pages");
	n = selected_names(&b, names, 32);
	CHECK(n == 2 && !strcmp(names[0], "f00") && !strcmp(names[1], "f12"), "f00 and f12 are selected");
	CHECK_I(b.offset, FILE_PAGE, "the cursor jumped to the second page");
	CHECK_I(b.rows[12 - FILE_PAGE].selected, 1, "row 12 is flagged on its page");
	CHECK_I(file_browser_is_selected(&b, 0), 1, "row 0 stays selected on the hidden page");
	CHECK_I(file_browser_get_selected(&b, NULL, 0), 2, "get_selected can count without writing");

	/* All, invert, clear. */
	file_browser_select_all(&b);
	CHECK_I(file_browser_selected_count(&b), 17, "select_all selects every row");
	CHECK_I(file_browser_is_selected(&b, 16), 1, "the last row is selected");
	n = selected_names(&b, names, 32);
	CHECK_I(n, 17, "get_selected returns every row");
	CHECK_I(b.rows[7].selected, 1, "the visible page is flagged");
	file_browser_select_invert(&b);
	CHECK_I(file_browser_selected_count(&b), 0, "inverting a full selection empties it");
	CHECK_I(file_browser_is_selected(&b, 3), 0, "row 3 is not selected after the inversion");
	file_browser_select_invert(&b);
	CHECK_I(file_browser_selected_count(&b), 17, "inverting again selects every row");
	file_browser_select_clear(&b);
	CHECK_I(file_browser_selected_count(&b), 0, "select_clear empties the selection");
	CHECK_I(b.rows[0].selected, 0, "the visible page is not flagged");
	CHECK_I(b.has_anchor, 0, "select_clear drops the anchor");

	/* Invalid indices leave the selection alone. */
	CHECK(file_browser_select_range(&b, 2, 5) == 0, "select_range(2, 5)");
	CHECK(file_browser_select_single(&b, 17) == -1, "select_single past the end");
	CHECK(file_browser_select_toggle(&b, 17) == -1, "select_toggle past the end");
	CHECK(file_browser_select_range(&b, 0, 17) == -1, "select_range past the end");
	CHECK(file_browser_select_range(&b, (size_t)-1, 0) == -1, "select_range with SIZE_MAX");
	CHECK(file_browser_select_to(&b, 17) == -1, "select_to past the end");
	CHECK(file_browser_select_single(NULL, 0) == -1, "select_single without a browser");
	CHECK(file_browser_selected_count(NULL) == 0, "no count without a browser");
	CHECK(file_browser_is_selected(NULL, 0) == 0, "nothing selected without a browser");
	CHECK_I(file_browser_get_selected(NULL, idx, 4), 0, "no indices without a browser");
	n = selected_names(&b, names, 32);
	CHECK(n == 4 && !strcmp(names[0], "f02") && !strcmp(names[3], "f05"), "the rejected calls keep f02..f05");

	/* The selection survives resorting and refreshing. */
	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, 0) == 0, "select_single(0)");
	CHECK(file_browser_select_toggle(&b, 12) == 0, "select_toggle(12)");
	file_browser_set_sort(&b, FILE_SORT_NAME, 1, 1);
	CHECK(SELECTION_IS(&b, "f00", "f12"), "the selection survives a resort (got %zu rows)", file_browser_selected_count(&b));
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 1);
	CHECK(file_browser_refresh(&b) == 0, "refresh with a selection");
	CHECK(SELECTION_IS(&b, "f00", "f12"), "the selection survives a refresh (got %zu rows)", file_browser_selected_count(&b));

	/* The anchor follows its entry through a resort. */
	CHECK(file_browser_select_single(&b, find_index(&b, "f03")) == 0, "anchor on f03");
	file_browser_set_sort(&b, FILE_SORT_NAME, 1, 1);
	CHECK(file_browser_select_to(&b, find_index(&b, "f09")) == 0, "extend to f09 after a resort");
	CHECK(SELECTION_IS(&b, "f03", "f04", "f05", "f06", "f07", "f08", "f09"),
	      "after a resort the anchor is still f03: f03..f09 (got %zu rows)", file_browser_selected_count(&b));

	/* ... and through a refresh that drops an entry in front of it. */
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 1);
	CHECK(file_browser_select_single(&b, find_index(&b, "f03")) == 0, "anchor on f03");
	CHECK_I(b.select_anchor, 3, "f03 is row 3");
	CHECK(unlink(join(p, s.work, "f00")) == 0, "remove f00 behind the browser's back");
	CHECK(file_browser_refresh(&b) == 0, "refresh after f00 disappeared");
	CHECK_I(file_browser_total(&b), 16, "f00 is gone from the listing");
	CHECK(file_browser_select_to(&b, find_index(&b, "f09")) == 0, "extend to f09 after the refresh");
	CHECK(SELECTION_IS(&b, "f03", "f04", "f05", "f06", "f07", "f08", "f09"),
	      "after the refresh the anchor is still f03: f03..f09 (got %zu rows)", file_browser_selected_count(&b));
	/* ... and through a filter change that hides entries in front of it. */
	file_browser_select_clear(&b);
	CHECK(file_browser_set_search(&b, "f1") == 0, "filter to f1x before anchoring");
	CHECK(file_browser_select_single(&b, find_index(&b, "f13")) == 0, "anchor on f13 under the filter");
	CHECK_I(b.select_anchor, 3, "f13 is the fourth visible row");
	CHECK(file_browser_set_search(&b, "") == 0, "clear the filter");
	CHECK(file_browser_select_to(&b, find_index(&b, "f16")) == 0, "extend to f16 after the filter change");
	CHECK(SELECTION_IS(&b, "f13", "f14", "f15", "f16"),
	      "after the filter change the anchor is still f13: f13..f16 (got %zu rows)", file_browser_selected_count(&b));

	/* Only visible rows take part in a selection. */
	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, find_index(&b, "f01")) == 0, "select f01");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "f13")) == 0, "select f13");
	CHECK(file_browser_set_search(&b, "f1") == 0, "filter to f1x");
	CHECK_I(file_browser_selected_count(&b), 1, "only the visible f13 remains selected");
	CHECK_I(file_browser_is_selected(&b, find_index(&b, "f13")), 1, "f13 is selected under the filter");
	CHECK(file_browser_set_search(&b, "") == 0, "clear the filter");
	CHECK_I(file_browser_selected_count(&b), 1, "one row stays selected after the filter is cleared");
	n = selected_names(&b, names, 32);
	CHECK(n == 1 && !strcmp(names[0], "f13"), "f13 is the row that stays selected");

	/* Select all under a filter. */
	CHECK(file_browser_set_search(&b, "f1") == 0, "filter to f1x");
	file_browser_select_all(&b);
	CHECK_I(file_browser_selected_count(&b), 7, "seven rows match f1x");
	CHECK_I(file_browser_get_selected(&b, idx, 2), 7, "get_selected reports the total even when it cannot fit");
	CHECK_I(idx[0], 0, "the first written index is f10");
	CHECK_I(idx[1], 1, "the second written index is f11");
	CHECK(file_browser_set_search(&b, "") == 0, "clear the filter");
	CHECK_I(file_browser_selected_count(&b), 7, "the seven rows stay selected");
	n = selected_names(&b, names, 32);
	CHECK(n == 7 && !strcmp(names[0], "f10") && !strcmp(names[6], "f16"), "f10..f16 are selected");

	/* An operation acts on every selected row, whatever page it is on. */
	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, find_index(&b, "f02")) == 0, "select f02");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "f16")) == 0, "select f16");
	CHECK_I(file_browser_selected_count(&b), 2, "f02 and f16 are selected");
	CHECK(file_browser_trash_selected(&b, &r) == 0, "trash_selected across pages");
	expect_ok(0, &r, &b, 2, 0, NULL, "trash_selected across pages");
	CHECK(!exists(join(p, s.work, "f02")), "f02 was trashed");
	CHECK(!exists(join(p, s.work, "f16")), "f16 was trashed");
	CHECK(exists(join(p, s.work, "f03")), "f03 was left alone");
	CHECK_I(file_browser_selected_count(&b), 0, "nothing is selected after trashing");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * New directory and rename
 * ------------------------------------------------------------------------- */

static void test_mkdir_rename(void)
{
	static const char *const bad_names[] = {
		"", " ", "a/b", ".", "..", "/abs", "a/../b", "x\ny", "\xff"
	};
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], long_name[NAME_MAX + 16];
	struct name_list before, after;
	size_t total, i;
	int rc;

	sandbox(&s, "05-mkdir-rename");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the work directory");

	/* Chinese directory names. */
	rc = file_browser_mkdir(&b, "新建目录", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新建目录"), "mkdir 新建目录");
	CHECK(is_dir(join(p, s.work, "新建目录")), "新建目录 exists on disk");
	CHECK(HAS(&b, "新建目录"), "新建目录 is listed");
	CHECK_S(focused_name(&b), "新建目录", "mkdir moves the cursor to the new directory");
	CHECK_I(mode_of(join(p, s.work, "新建目录")), 0755, "mode of a new directory");

	rc = file_browser_mkdir(&b, "新建目录", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, s.work, "新建目录"), "mkdir over an existing directory with SKIP");
	CHECK_I(file_browser_total(&b), 1, "SKIP creates nothing");

	make_file(join(p, join(q, s.work, "新建目录"), "内容.txt"), "kept\n", 0644);
	rc = file_browser_mkdir(&b, "新建目录", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新建目录"), "mkdir over an existing directory with OVERWRITE");
	CHECK(text_is(join(p, join(q, s.work, "新建目录"), "内容.txt"), "kept\n"),
	      "an existing directory keeps its content");

	rc = file_browser_mkdir(&b, "新建目录", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新建目录 (2)"), "mkdir with AUTORENAME");
	CHECK(is_dir(join(p, s.work, "新建目录 (2)")), "新建目录 (2) exists on disk");
	rc = file_browser_mkdir(&b, "新建目录", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新建目录 (3)"), "mkdir with AUTORENAME twice");
	CHECK(is_dir(join(p, s.work, "新建目录 (3)")), "新建目录 (3) exists on disk");

	/* A file of the same name counts as a conflict. */
	make_file(join(p, s.work, "碰撞.txt"), "file\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating 碰撞.txt");
	rc = file_browser_mkdir(&b, "碰撞.txt", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, s.work, "碰撞.txt"), "mkdir over a file with SKIP");
	CHECK(text_is(join(p, s.work, "碰撞.txt"), "file\n"), "the file survives SKIP");
	rc = file_browser_mkdir(&b, "碰撞.txt", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "碰撞.txt (2)"), "mkdir over a file with AUTORENAME");
	CHECK(is_dir(join(p, s.work, "碰撞.txt (2)")), "碰撞.txt (2) is the new directory");
	CHECK(text_is(join(p, s.work, "碰撞.txt"), "file\n"), "the file survives AUTORENAME");

	/* Names a directory cannot have. */
	for (i = 0; i < sizeof(bad_names) / sizeof(bad_names[0]); ++i) {
		rc = file_browser_mkdir(&b, bad_names[i], FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &b, EINVAL, bad_names[i], "mkdir with an invalid name");
	}
	rc = file_browser_mkdir(&b, NULL, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "mkdir(NULL)");
	list_dir(s.work, &after);
	CHECK_I(after.count, 5, "the rejected names created nothing");
	free_names(&after);

	/* Name length: 255 bytes fit, more does not. */
	memset(long_name, 'a', NAME_MAX + 8);
	long_name[NAME_MAX + 8] = '\0';
	rc = file_browser_mkdir(&b, long_name, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, long_name, "mkdir with a 263-byte name");
	memset(long_name, 'a', NAME_MAX);
	long_name[NAME_MAX] = '\0';
	rc = file_browser_mkdir(&b, long_name, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, long_name), "mkdir with a 255-byte name");
	CHECK(is_dir(join(p, s.work, long_name)), "the 255-byte directory exists on disk");
	for (i = 0; i < 85; ++i)
		memcpy(long_name + i * 3, "文", 3);
	long_name[85 * 3] = '\0';
	rc = file_browser_mkdir(&b, long_name, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, long_name), "mkdir with a 255-byte Chinese name");
	CHECK(is_dir(join(p, s.work, long_name)), "the Chinese 255-byte directory exists on disk");

	/* Without an open directory nothing can be created or renamed. */
	{
		struct file_browser closed;

		memset(&closed, 0, sizeof(closed));
		rc = file_browser_mkdir(&closed, "x", FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &closed, EINVAL, "x", "mkdir without an open directory");
		rc = file_browser_rename(&closed, "a", "b", FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &closed, EINVAL, "b", "rename without an open directory");
		rc = file_browser_mkdir(NULL, "x", FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, NULL, EINVAL, "x", "mkdir without a browser");
	}

	/* A read-only directory: nothing changes and the target path is reported. */
	list_dir(s.work, &before);
	total = file_browser_total(&b);
	if (chmod(s.work, 0500) != 0)
		die("cannot make the work directory read-only: %s", strerror(errno));
	rc = file_browser_mkdir(&b, "禁止", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "禁止"), "mkdir in a read-only directory");
	CHECK(!exists(join(p, s.work, "禁止")), "nothing was created in the read-only directory");
	CHECK_I(file_browser_total(&b), total, "the listing is unchanged after the failed mkdir");
	list_dir(s.work, &after);
	CHECK(names_equal(&before, &after), "the directory on disk is unchanged after the failed mkdir");
	free_names(&after);
	rc = file_browser_rename(&b, "新建目录", "改名目录", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "改名目录"), "rename in a read-only directory");
	CHECK(is_dir(join(p, s.work, "新建目录")), "the directory kept its name");
	CHECK(!exists(join(p, s.work, "改名目录")), "the new name does not exist");
	if (chmod(s.work, 0755) != 0)
		die("cannot restore the work directory: %s", strerror(errno));
	CHECK(file_browser_refresh(&b) == 0, "refresh after restoring write permission");
	free_names(&before);

	/* Rename. */
	make_file(join(p, s.work, "旧名字.txt"), "content 旧\n", 0644);
	make_file(join(p, s.work, "目标.txt"), "content 目标\n", 0644);
	make_file(join(p, s.work, "第三个.txt"), "content 三\n", 0644);
	make_dir(join(p, s.work, "旧目录/子"), 0755);
	make_file(join(p, join(q, s.work, "旧目录/子"), "孙.txt"), "grandchild\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before renaming");

	rc = file_browser_rename(&b, "旧名字.txt", "新名字.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新名字.txt"), "rename 旧名字.txt to 新名字.txt");
	CHECK(!exists(join(p, s.work, "旧名字.txt")), "the old name is gone");
	CHECK(text_is(join(p, s.work, "新名字.txt"), "content 旧\n"), "the renamed file keeps its content");
	CHECK(!HAS(&b, "旧名字.txt") && HAS(&b, "新名字.txt"), "the listing shows the new name");
	CHECK_S(focused_name(&b), "新名字.txt", "rename moves the cursor to the new name");

	rc = file_browser_rename(&b, "新名字.txt", "新名字.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新名字.txt"), "rename to the same name");
	CHECK(text_is(join(p, s.work, "新名字.txt"), "content 旧\n"), "renaming to the same name keeps the file");

	rc = file_browser_rename(&b, "不存在.txt", "x.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, s.work, "不存在.txt"), "rename a missing entry");

	rc = file_browser_rename(&b, "旧目录", "新目录", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新目录"), "rename a directory");
	CHECK(text_is(join(p, join(q, s.work, "新目录/子"), "孙.txt"), "grandchild\n"),
	      "the renamed directory keeps its tree");
	CHECK(!exists(join(p, s.work, "旧目录")), "the old directory name is gone");

	for (i = 0; i < sizeof(bad_names) / sizeof(bad_names[0]); ++i) {
		rc = file_browser_rename(&b, "目标.txt", bad_names[i], FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &b, EINVAL, bad_names[i], "rename to an invalid name");
	}
	rc = file_browser_rename(&b, "目标.txt", NULL, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "rename to NULL");
	rc = file_browser_rename(&b, NULL, "y.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "y.txt", "rename NULL");
	CHECK(text_is(join(p, s.work, "目标.txt"), "content 目标\n"), "the rejected renames changed nothing");

	rc = file_browser_rename(&b, "目标.txt", "新名字.txt", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, s.work, "新名字.txt"), "rename onto an existing name with SKIP");
	CHECK(text_is(join(p, s.work, "目标.txt"), "content 目标\n"), "SKIP leaves the source alone");
	CHECK(text_is(join(p, s.work, "新名字.txt"), "content 旧\n"), "SKIP leaves the target alone");

	rc = file_browser_rename(&b, "目标.txt", "新名字.txt", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "新名字 (2).txt"), "rename onto an existing name with AUTORENAME");
	CHECK(text_is(join(p, s.work, "新名字 (2).txt"), "content 目标\n"), "the entry was renamed to 新名字 (2).txt");
	CHECK(!exists(join(p, s.work, "目标.txt")), "the source name is gone after AUTORENAME");
	CHECK(text_is(join(p, s.work, "新名字.txt"), "content 旧\n"), "the other entry is untouched after AUTORENAME");
	CHECK_S(focused_name(&b), "新名字 (2).txt", "the cursor follows the autorenamed entry");

	rc = file_browser_rename(&b, "第三个.txt", "新名字.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "新名字.txt"), "rename onto an existing name with OVERWRITE");
	CHECK(text_is(join(p, s.work, "新名字.txt"), "content 三\n"), "OVERWRITE replaces the target");
	CHECK(!exists(join(p, s.work, "第三个.txt")), "the source name is gone after OVERWRITE");

	make_file(join(p, s.work, "Case.txt"), "case\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before the case-only rename");
	rc = file_browser_rename(&b, "Case.txt", "case.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "case.txt"), "rename differing only in case");
	CHECK(exists(join(p, s.work, "case.txt")) && !exists(join(p, s.work, "Case.txt")),
	      "only the new spelling exists");

	/*
	 * Renaming over a directory that cannot be emptied. W4: the old
	 * directory no longer has to be taken down before the new one takes
	 * its name — it goes whole into the Trash with one rename, locked
	 * subfolder and all, and nothing of it is deleted.
	 */
	make_dir(join(p, s.work, "rename_new"), 0755);
	make_file(join(p, s.work, "rename_new/in.txt"), "in\n", 0644);
	make_dir(join(p, s.work, "rename_old/locked"), 0755);
	make_file(join(p, s.work, "rename_old/locked/b.txt"), "b\n", 0644);
	for (i = 0; i < 32; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "old%02zu.txt", i);
		make_file(join(p, join(q, s.work, "rename_old"), name), "keep\n", 0644);
	}
	if (chmod(join(p, s.work, "rename_old/locked"), 0000) != 0)
		die("cannot make rename_old/locked unreadable: %s", strerror(errno));
	CHECK(file_browser_refresh(&b) == 0, "refresh before renaming over a directory that cannot be emptied");
	{
		char files[PATH_MAX], info[PATH_MAX];
		int all_there;

		CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
		rc = file_browser_rename(&b, "rename_new", "rename_old", FILE_CONFLICT_OVERWRITE, &r);
		expect_replaced(rc, &r, &b, join(p, s.work, "rename_old"),
				"rename over a directory that cannot be emptied");
		CHECK(!exists(join(p, s.work, "rename_old/old00.txt")) &&
		      text_is(join(p, s.work, "rename_old/in.txt"), "in\n"),
		      "the new directory holds the name");
		join(q, files, "rename_old");
		all_there = is_dir(join(p, q, "locked")) ? 1 : 0;
		for (i = 0; i < 32; ++i) {
			char name[NAME_MAX + 1];

			snprintf(name, sizeof(name), "old%02zu.txt", i);
			if (!text_is(join(p, q, name), "keep\n"))
				all_there = 0;
		}
		CHECK(all_there, "the old directory waits whole in the Trash, locked subfolder and all");
		CHECK(exists(join(p, info, "rename_old.trashinfo")), "with its record");
		if (chmod(join(p, q, "locked"), 0755) != 0)
			die("cannot restore the locked subfolder in the Trash: %s", strerror(errno));
		CHECK(text_is(join(p, join(q, files, "rename_old"), "locked/b.txt"), "b\n"),
		      "the locked subfolder came along whole");
	}

	list_dir(s.work, &before);
	if (chmod(s.work, 0500) != 0)
		die("cannot make the work directory read-only: %s", strerror(errno));
	rc = file_browser_rename(&b, "case.txt", "renamed.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "renamed.txt"), "rename in a read-only directory");
	CHECK(text_is(join(p, s.work, "case.txt"), "case\n"), "the file is untouched");
	list_dir(s.work, &after);
	CHECK(names_equal(&before, &after), "the directory on disk is unchanged after the failed rename");
	free_names(&after);
	free_names(&before);
	if (chmod(s.work, 0755) != 0)
		die("cannot restore the work directory: %s", strerror(errno));

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Copy and move
 * ------------------------------------------------------------------------- */

static void test_copy_move(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char src[PATH_MAX], dst[PATH_MAX], dst2[PATH_MAX], ref[PATH_MAX];
	char p[PATH_MAX], q[PATH_MAX], u[PATH_MAX], v[PATH_MAX];
	struct name_list before, after;
	size_t total;
	int rc;

	sandbox(&s, "06-copy-move");
	join(src, s.dir, "src");
	join(dst, s.dir, "dst");
	join(dst2, s.dir, "dst2");
	join(ref, s.dir, "ref");
	make_dir(src, 0755);
	make_dir(dst, 0755);
	make_dir(dst2, 0755);
	make_dir(ref, 0755);

	make_file(join(p, src, "报告.txt"), "first version\n", 0640);
	set_times(p, BASE_TIME, 0);
	make_dir(join(p, src, "data"), 0750);
	make_dir(join(p, join(q, src, "data"), "sub"), 0700);
	make_dir(join(p, join(q, src, "data/sub"), "空"), 0755);
	make_blob(join(p, src, "data/a.bin"), 300 * 1024, 7, 0600);
	set_times(p, BASE_TIME + 5, 250000000);
	make_file(join(p, src, "data/.hidden"), "hidden inside\n", 0644);
	if (symlink("../报告.txt", join(p, src, "data/link")) != 0)
		die("cannot create a symbolic link: %s", strerror(errno));
	make_file(join(p, src, "only.txt"), "only\n", 0644);

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, src) == 0, "open the source directory");
	total = file_browser_total(&b);

	/* A single file: content, mode and mtime are preserved. */
	rc = file_browser_copy_path(&b, "报告.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "报告.txt"), "copy 报告.txt");
	CHECK_TREE(join(q, src, "报告.txt"), join(p, dst, "报告.txt"), "the copied file");
	CHECK_I(mode_of(join(p, dst, "报告.txt")), 0640, "mode of the copied file");
	CHECK_I(file_browser_total(&b), total, "a copy leaves the source listing unchanged");

	rc = file_browser_copy_path(&b, "报告.txt", dst, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, dst, "报告.txt"), "copy onto an existing name with SKIP");

	make_file(join(p, src, "报告.txt"), "second version\n", 0640);
	set_times(p, BASE_TIME + 100, 0);
	rc = file_browser_copy_path(&b, "报告.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, dst, "报告.txt"), "copy onto an existing name with OVERWRITE");
	CHECK(text_is(join(p, dst, "报告.txt"), "second version\n"), "OVERWRITE replaces the old copy");
	rc = file_browser_copy_path(&b, "报告.txt", dst, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "报告 (2).txt"), "copy onto an existing name with AUTORENAME");
	CHECK_TREE(join(q, src, "报告.txt"), join(p, dst, "报告 (2).txt"), "the autorenamed copy");
	CHECK(text_is(join(p, dst, "报告.txt"), "second version\n"), "AUTORENAME leaves the old copy alone");

	/* Recursive copy of a directory tree. */
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "data"), "copy a directory tree");
	CHECK_TREE(join(q, src, "data"), join(p, dst, "data"), "the copied tree");
	CHECK(exists(join(p, join(q, dst, "data"), "sub/空")), "the empty directory was copied");
	CHECK(exists(join(p, join(q, dst, "data"), ".hidden")), "the hidden file was copied");
	CHECK(exists(join(p, join(q, dst, "data"), "link")), "the symbolic link was copied");

	/* Copying over an existing directory merges the two. */
	make_file(join(p, join(q, dst, "data"), "extra.txt"), "extra\n", 0644);
	make_blob(join(p, src, "data/a.bin"), 300 * 1024, 8, 0600);
	set_times(p, BASE_TIME + 7, 0);
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_OVERWRITE, &r);
	/* W4: the folder merges as before, but the same-name entries of the
	 * old copy it meets (a.bin, .hidden and the link) each went into the
	 * Trash before the new one took the name. */
	expect_poured(rc, &r, &b, join(p, dst, "data"), 3, "copy over an existing directory with OVERWRITE");
	CHECK_TREE(join(q, src, "data/a.bin"), join(p, dst, "data/a.bin"), "the updated file inside the tree");
	CHECK(text_is(join(p, join(q, dst, "data"), "extra.txt"), "extra\n"),
	      "the file only present at the target survives");
	CHECK_TREE(join(q, src, "data/sub"), join(p, dst, "data/sub"), "the untouched subdirectory");
	{
		char files[PATH_MAX], info[PATH_MAX];

		CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
		CHECK(exists(join(p, files, "a.bin")) && exists(join(p, files, ".hidden")) &&
		      exists(join(p, files, "link")),
		      "the three old same-name entries wait in the Trash");
		CHECK(exists(join(p, info, "a.bin.trashinfo")) &&
		      exists(join(p, info, ".hidden.trashinfo")) &&
		      exists(join(p, info, "link.trashinfo")),
		      "each with its record");
		CHECK_I(file_browser_trash_count(&b), 4, "the replaced copy and the three entries are all the Trash holds");
	}

	make_blob(join(p, ref, "a8.bin"), 300 * 1024, 8, 0600);
	set_times(join(p, ref, "a8.bin"), BASE_TIME + 7, 0);
	make_blob(join(p, src, "data/a.bin"), 300 * 1024, 9, 0600);
	set_times(p, BASE_TIME + 8, 0);
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, dst, "data"), "copy over an existing directory with SKIP");
	CHECK_TREE(join(u, ref, "a8.bin"), join(p, dst, "data/a.bin"), "the old copy after SKIP");
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "data (2)"), "copy over an existing directory with AUTORENAME");
	CHECK_TREE(join(q, src, "data"), join(p, dst, "data (2)"), "the autorenamed tree");

	/* A directory cannot be copied into itself or below itself. */
	join(u, src, "data");
	join(v, src, "data/sub");
	list_dir(u, &before);
	rc = file_browser_copy_path(&b, "data", u, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, u, "copy a directory into itself");
	rc = file_browser_copy_path(&b, "data", v, FILE_CONFLICT_AUTORENAME, &r);
	expect_fail(rc, &r, &b, EINVAL, v, "copy a directory into its subdirectory");
	rc = file_browser_copy_path(&b, v, u, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, v, "copy a subdirectory onto itself");
	list_dir(u, &after);
	CHECK(names_equal(&before, &after), "the refused copies created nothing inside the directory");
	free_names(&after);
	free_names(&before);
	rc = file_browser_copy_path(&b, v, u, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "data/sub (2)"),
		  "copy a subdirectory next to itself with AUTORENAME");
	CHECK_TREE(v, join(p, src, "data/sub (2)"), "the copied subdirectory");
	rc = file_browser_copy_path(&b, v, u, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, v, "copy a subdirectory next to itself with SKIP");

	/* A file cannot be copied onto itself. */
	rc = file_browser_copy_path(&b, "only.txt", src, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, join(p, src, "only.txt"), "copy a file onto itself");
	CHECK(text_is(join(p, src, "only.txt"), "only\n"), "the file is intact after the refused copy");
	rc = file_browser_copy_path(&b, "only.txt", src, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, src, "only.txt"), "copy a file onto itself with SKIP");
	rc = file_browser_copy_path(&b, "only.txt", src, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "only (2).txt"), "copy a file next to itself with AUTORENAME");

	/* Bad arguments. */
	rc = file_browser_copy_path(&b, "不存在.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, src, "不存在.txt"), "copy a missing entry");
	rc = file_browser_copy_path(&b, "only.txt", join(p, dst, "报告.txt"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOTDIR, join(p, dst, "报告.txt"), "copy into a file");
	rc = file_browser_copy_path(&b, "only.txt", join(p, dst, "missing-dir"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, dst, "missing-dir"), "copy into a missing directory");
	rc = file_browser_copy_path(&b, "only.txt", NULL, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "copy with no destination");
	rc = file_browser_copy_path(&b, "only.txt", "", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "copy with an empty destination");
	rc = file_browser_copy_path(&b, NULL, dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "copy NULL");
	rc = file_browser_copy_path(&b, "", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "copy an empty name");

	/* Unreadable source directory. */
	make_dir(join(p, src, "secret"), 0750);
	make_file(join(p, join(q, src, "secret"), "s1.txt"), "s1\n", 0644);
	make_file(join(p, join(q, src, "secret"), "s2.txt"), "s2\n", 0644);
	keep_reference(join(p, src, "secret"), join(q, ref, "secret"));
	rc = file_browser_copy_path(&b, "secret", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "secret"), "copy the secret directory once");
	if (chmod(join(p, src, "secret"), 0000) != 0)
		die("cannot make the secret directory unreadable: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "secret", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, src, "secret"), "copy an unreadable directory over an old copy");
	CHECK_TREE(join(q, ref, "secret"), join(p, dst, "secret"), "the old copy after the refused overwrite");
	rc = file_browser_copy_path(&b, "secret", dst2, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, src, "secret"), "copy an unreadable directory to a new place");
	CHECK(!exists(join(p, dst2, "secret")), "nothing was left behind for the unreadable directory");
	if (chmod(join(p, src, "secret"), 0750) != 0)
		die("cannot restore the secret directory: %s", strerror(errno));

	/* Unreadable entries inside the source tree leave the old target alone. */
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_OVERWRITE, &r);
	/* W4: the same three same-name entries of the old copy go into the
	 * Trash again before the copy levels them with the source. */
	expect_poured(rc, &r, &b, join(p, dst, "data"), 3, "bring the old copy level with the source");
	keep_reference(join(p, dst, "data"), join(q, ref, "data_before"));
	if (chmod(join(p, src, "data/a.bin"), 0000) != 0)
		die("cannot make a.bin unreadable: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, src, "data/a.bin"), "copy a tree holding an unreadable file");
	CHECK_TREE_CONTENT(join(q, ref, "data_before"), join(p, dst, "data"), "the old target after the failed merge");
	CHECK_TREE(join(q, ref, "data_before/a.bin"), join(p, dst, "data/a.bin"), "the old file inside the old target");
	CHECK_TREE(join(q, ref, "data_before/extra.txt"), join(p, dst, "data/extra.txt"), "the extra file inside the old target");
	check_no_temp_files(dst, "temporary files left behind after a failed merge");
	if (chmod(join(p, src, "data/a.bin"), 0600) != 0)
		die("cannot restore a.bin: %s", strerror(errno));
	if (chmod(v, 0000) != 0)
		die("cannot make sub unreadable: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "data", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, v, "copy a tree holding an unreadable directory");
	CHECK_TREE_CONTENT(join(q, ref, "data_before"), join(p, dst, "data"), "the old target after the second failed merge");
	CHECK_TREE(join(q, ref, "data_before/extra.txt"), join(p, dst, "data/extra.txt"),
		   "the extra file inside the old target after the second failed merge");
	check_no_temp_files(dst, "temporary files left behind after the second failed merge");
	if (chmod(v, 0700) != 0)
		die("cannot restore sub: %s", strerror(errno));

	/* Read-only destination. */
	if (chmod(dst, 0500) != 0 || chmod(dst2, 0500) != 0)
		die("cannot make the destinations read-only: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "only.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, dst, "only.txt"), "copy into a read-only directory");
	CHECK(!exists(join(p, dst, "only.txt")), "nothing arrived in the read-only directory");
	rc = file_browser_copy_path(&b, "secret", dst2, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, dst2, "secret"), "copy a directory into a read-only directory");
	CHECK(!exists(join(p, dst2, "secret")), "nothing arrived in the read-only directory");
	if (chmod(dst, 0755) != 0 || chmod(dst2, 0755) != 0)
		die("cannot restore the destinations: %s", strerror(errno));
	/* Merging into an old copy that is itself read-only names the file it could not write. */
	make_dir(join(p, src, "solo"), 0750);
	make_file(join(p, join(q, src, "solo"), "only-one.txt"), "one\n", 0644);
	rc = file_browser_copy_path(&b, "solo", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "solo"), "copy the solo directory once");
	join(q, dst, "solo");
	if (chmod(q, 0500) != 0)
		die("cannot make the old copy read-only: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "solo", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, dst, "solo/only-one.txt"),
		    "merge into an old copy that is read-only");
	CHECK(text_is(join(p, dst, "solo/only-one.txt"), "one\n"), "the old copy is intact after the refused merge");
	check_no_temp_files(q, "temporary files left behind after the refused merge");
	if (chmod(q, 0750) != 0)
		die("cannot restore the old copy: %s", strerror(errno));
	CHECK_TREE(join(u, src, "solo"), q, "the old copy after the refused merge");

	/* Move a file. */
	rc = file_browser_move_path(&b, "only (2).txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "only (2).txt"), "move a file");
	CHECK(!exists(join(p, src, "only (2).txt")), "the source of the moved file is gone");
	CHECK(text_is(join(p, dst, "only (2).txt"), "only\n"), "the moved file keeps its content");
	CHECK(!HAS(&b, "only (2).txt"), "the moved file left the listing");

	/* Move a directory. */
	keep_reference(join(p, src, "data"), join(q, ref, "data_moved"));
	rc = file_browser_move_path(&b, "data", dst2, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst2, "data"), "move a directory");
	CHECK(!exists(join(p, src, "data")), "the source of the moved directory is gone");
	CHECK_TREE(join(q, ref, "data_moved"), join(p, dst2, "data"), "the moved directory");
	CHECK(!HAS(&b, "data"), "the moved directory left the listing");
	check_no_temp_files(dst2, "temporary files left behind after a move");

	/* Conflicts. */
	make_file(join(p, src, "m.txt"), "M\n", 0644);
	make_file(join(p, dst, "m.txt"), "OLD\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before moving with conflicts");
	rc = file_browser_move_path(&b, "m.txt", dst, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, dst, "m.txt"), "move onto an existing name with SKIP");
	CHECK(text_is(join(p, src, "m.txt"), "M\n"), "SKIP leaves the source alone");
	CHECK(text_is(join(p, dst, "m.txt"), "OLD\n"), "SKIP leaves the target alone");
	rc = file_browser_move_path(&b, "m.txt", dst, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dst, "m (2).txt"), "move onto an existing name with AUTORENAME");
	CHECK(text_is(join(p, dst, "m (2).txt"), "M\n"), "the moved file has the new name");
	CHECK(!exists(join(p, src, "m.txt")), "the source is gone after AUTORENAME");
	CHECK(text_is(join(p, dst, "m.txt"), "OLD\n"), "AUTORENAME leaves the target alone");
	make_file(join(p, src, "m.txt"), "NEW\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before moving with OVERWRITE");
	rc = file_browser_move_path(&b, "m.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, dst, "m.txt"), "move onto an existing name with OVERWRITE");
	CHECK(text_is(join(p, dst, "m.txt"), "NEW\n"), "OVERWRITE replaces the target");
	CHECK(text_is(join(p, dst, "m (2).txt"), "M\n"), "OVERWRITE leaves other entries alone");

	/* A directory cannot be moved into itself or below itself. */
	make_dir(join(p, src, "d/s"), 0755);
	make_file(join(p, join(q, src, "d/s"), "f.txt"), "f\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before the refused moves");
	total = file_browser_total(&b);
	list_dir(join(p, src, "d"), &before);
	rc = file_browser_move_path(&b, "d", join(p, src, "d"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, join(p, src, "d"), "move a directory into itself");
	rc = file_browser_move_path(&b, "d", join(q, src, "d/s"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, join(q, src, "d/s"), "move a directory into its subdirectory");
	rc = file_browser_move_path(&b, "d", join(q, src, "d/s"), FILE_CONFLICT_AUTORENAME, &r);
	expect_fail(rc, &r, &b, EINVAL, join(q, src, "d/s"), "move a directory into its subdirectory with AUTORENAME");
	rc = file_browser_move_path(&b, "d", join(q, src, "d/s"), FILE_CONFLICT_SKIP, &r);
	expect_fail(rc, &r, &b, EINVAL, join(q, src, "d/s"), "move a directory into its subdirectory with SKIP");
	list_dir(join(p, src, "d"), &after);
	CHECK(names_equal(&before, &after), "the refused moves left the directory alone");
	free_names(&after);
	free_names(&before);
	CHECK(text_is(join(p, join(q, src, "d/s"), "f.txt"), "f\n"), "the content of the directory is intact");
	CHECK_I(file_browser_total(&b), total, "the listing is unchanged after the refused moves");
	/* The other way round, upwards, is an ordinary move. */
	join(u, src, "d");
	rc = file_browser_move_path(&b, join(q, src, "d/s/f.txt"), u, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "d/f.txt"), "move a file out of a subdirectory");
	CHECK(exists(join(p, src, "d/f.txt")) && !exists(join(q, src, "d/s/f.txt")),
	      "the file moved up one level");

	/* Bad arguments. */
	rc = file_browser_move_path(&b, "不存在.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, src, "不存在.txt"), "move a missing entry");
	rc = file_browser_move_path(&b, "d", join(p, dst, "m.txt"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOTDIR, join(p, dst, "m.txt"), "move into a file");
	rc = file_browser_move_path(&b, "d", join(p, dst, "missing"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, dst, "missing"), "move into a missing directory");
	rc = file_browser_move_path(&b, "d", NULL, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "move with no destination");

	/* Moving onto itself is a no-op. */
	join(u, src, "d");
	rc = file_browser_move_path(&b, join(q, src, "d/f.txt"), u, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "d/f.txt"), "move a file onto itself with OVERWRITE");
	CHECK(text_is(join(p, src, "d/f.txt"), "f\n"), "the file is intact");
	rc = file_browser_move_path(&b, join(q, src, "d/f.txt"), u, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, src, "d/f.txt"), "move a file onto itself with SKIP");
	rc = file_browser_move_path(&b, join(q, src, "d/f.txt"), u, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "d/f (2).txt"),
		  "move a file next to itself with AUTORENAME");

	/* Read-only destination: nothing moves. */
	make_file(join(p, src, "rw.txt"), "RW\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before moving to a read-only destination");
	if (chmod(dst, 0500) != 0)
		die("cannot make the destination read-only: %s", strerror(errno));
	rc = file_browser_move_path(&b, "rw.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, dst, "rw.txt"), "move a file into a read-only directory");
	CHECK(text_is(join(p, src, "rw.txt"), "RW\n"), "the file stayed where it was");
	rc = file_browser_move_path(&b, "d", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, dst, "d"), "move a directory into a read-only directory");
	CHECK(text_is(join(p, src, "d/f (2).txt"), "f\n"), "the directory stayed where it was");
	CHECK(HAS(&b, "d"), "the directory is still listed");
	if (chmod(dst, 0755) != 0)
		die("cannot restore the destination: %s", strerror(errno));

	/*
	 * A move out of a read-only directory cannot succeed. It must be
	 * refused before anything happens, so that an entry already waiting
	 * at the destination is never destroyed for a move that fails.
	 */
	make_dir(join(p, src, "ro"), 0755);
	make_dir(join(p, join(q, src, "ro"), "tree"), 0750);
	make_file(join(p, join(q, src, "ro/tree"), "new.txt"), "NEW TREE\n", 0644);
	make_file(join(p, join(q, src, "ro"), "f.txt"), "NEW FILE\n", 0644);
	make_file(join(p, join(q, src, "ro"), "f2.txt"), "NEW FILE 2\n", 0644);
	make_dir(join(p, join(q, src, "ro"), "tree2"), 0755);
	make_file(join(p, join(q, src, "ro/tree2"), "x.txt"), "X\n", 0644);
	make_dir(join(p, dst, "tree"), 0755);
	make_file(join(p, join(q, dst, "tree"), "old.txt"), "OLD TREE\n", 0644);
	make_file(join(p, dst, "f.txt"), "OLD FILE\n", 0644);
	make_dir(join(p, dst, "f2.txt"), 0755);
	make_file(join(p, join(q, dst, "f2.txt"), "keep.txt"), "KEEP\n", 0644);
	make_file(join(p, dst, "tree2"), "OLD TREE2\n", 0644);
	keep_reference(join(p, dst, "tree"), join(q, ref, "tree_old"));
	keep_reference(join(p, dst, "f2.txt"), join(q, ref, "f2_old"));
	if (chmod(join(p, src, "ro"), 0500) != 0)
		die("cannot make ro read-only: %s", strerror(errno));
	rc = file_browser_move_path(&b, "ro/f.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(q, src, "ro/f.txt"), "move a file out of a read-only directory");
	CHECK(text_is(join(p, join(q, src, "ro"), "f.txt"), "NEW FILE\n"), "the source file stayed");
	CHECK(text_is(join(p, dst, "f.txt"), "OLD FILE\n"), "the old target file stayed");
	rc = file_browser_move_path(&b, "ro/tree", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(q, src, "ro/tree"), "move a directory out of a read-only directory");
	CHECK(text_is(join(p, join(q, src, "ro/tree"), "new.txt"), "NEW TREE\n"), "the source directory stayed");
	CHECK_TREE(join(q, ref, "tree_old"), join(p, dst, "tree"), "the old target directory");
	rc = file_browser_move_path(&b, "ro/f2.txt", dst, FILE_CONFLICT_OVERWRITE, &r);
	/* A file never replaces a folder, and no answer says otherwise: the
	 * pair is skipped before the move is even attempted (the read-only
	 * source of this case never comes into it), and the result says why. */
	CHECK_I(rc, 0, "move a file from a read-only directory over a directory skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK(strstr(r.message, "f2.txt") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	CHECK(text_is(join(p, join(q, src, "ro"), "f2.txt"), "NEW FILE 2\n"), "the source file stayed");
	CHECK_TREE(join(q, ref, "f2_old"), join(p, dst, "f2.txt"), "the old target directory (file onto directory)");
	rc = file_browser_move_path(&b, "ro/tree2", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(q, src, "ro/tree2"), "move a directory from a read-only directory over a file");
	CHECK(text_is(join(p, join(q, src, "ro/tree2"), "x.txt"), "X\n"), "the source directory stayed");
	CHECK(text_is(join(p, dst, "tree2"), "OLD TREE2\n"), "the old target file stayed");
	if (chmod(join(p, src, "ro"), 0755) != 0)
		die("cannot restore ro: %s", strerror(errno));
	/* With write permission the same move goes through and replaces the target. */
	rc = file_browser_move_path(&b, "ro/tree", dst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, dst, "tree"), "move a directory over an old one with OVERWRITE");
	CHECK(!exists(join(p, join(q, dst, "tree"), "old.txt")), "the old content of the target is gone");
	CHECK(text_is(join(p, join(q, dst, "tree"), "new.txt"), "NEW TREE\n"), "the new content is in place");

	/*
	 * An old target that cannot be emptied. W4: nothing of it is deleted
	 * for a move or copy that then fails — a file over it still replaces
	 * nothing (the pair is skipped, with the why), and a directory over it
	 * sends the old folder whole into the Trash with one rename, locked
	 * subfolder and all.
	 */
	make_dir(join(p, src, "old"), 0755);
	make_file(join(p, join(q, src, "old"), "new.txt"), "NEW\n", 0644);
	keep_reference(join(p, src, "old"), join(q, ref, "old_new"));
	make_file(join(p, src, "old_file"), "FILE\n", 0644);
	make_dir(join(p, join(q, dst, "old"), "locked"), 0755);
	make_file(join(p, join(q, dst, "old/locked"), "b.txt"), "B\n", 0644);
	for (int i = 0; i < 32; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "old%02d.txt", i);
		make_file(join(p, join(q, dst, "old"), name), "old\n", 0644);
	}
	make_dir(join(p, join(q, dst, "old_file"), "locked"), 0755);
	make_file(join(p, join(q, dst, "old_file/locked"), "b.txt"), "B\n", 0644);
	for (int i = 0; i < 32; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "old%02d.txt", i);
		make_file(join(p, join(q, dst, "old_file"), name), "old\n", 0644);
	}
	join(q, dst, "old/locked");
	if (chmod(q, 0000) != 0)
		die("cannot make locked unreadable: %s", strerror(errno));
	join(v, dst, "old_file/locked");
	if (chmod(v, 0000) != 0)
		die("cannot make old_file/locked unreadable: %s", strerror(errno));
	rc = file_browser_copy_path(&b, "old_file", dst, FILE_CONFLICT_OVERWRITE, &r);
	/* A copy of a file onto a same-name folder replaces nothing: the pair
	 * is skipped and the result says why, and the folder that cannot be
	 * emptied keeps every one of its files. */
	CHECK_I(rc, 0, "copy a file over a directory that cannot be emptied skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK(strstr(r.message, "old_file") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	{
		int all_there = 1;

		for (int i = 0; i < 32; ++i) {
			char name[NAME_MAX + 1];

			snprintf(name, sizeof(name), "old%02d.txt", i);
			if (!text_is(join(p, join(u, dst, "old_file"), name), "old\n"))
				all_there = 0;
		}
		CHECK(all_there, "no file of the old target was deleted by the skipped copy");
	}
	check_no_temp_files(dst, "temporary files left behind after the skipped copy");
	if (chmod(v, 0755) != 0)
		die("cannot restore old_file/locked: %s", strerror(errno));
	{
		char files[PATH_MAX], info[PATH_MAX], trashed[PATH_MAX];
		int all_there;

		CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
		join(trashed, files, "old");
		CHECK(!exists(trashed), "the Trash holds no entry called old yet");
		rc = file_browser_move_path(&b, "old", dst, FILE_CONFLICT_OVERWRITE, &r);
		expect_replaced(rc, &r, &b, join(p, dst, "old"), "move a directory over one that cannot be emptied");
		CHECK(!exists(join(p, src, "old")), "the source is gone after the move");
		CHECK(!exists(join(p, dst, "old/old00.txt")) && !exists(join(p, dst, "old/locked")),
		      "the old content left the name after the move");
		CHECK_TREE(join(u, ref, "old_new"), join(p, dst, "old"), "the directory after the overwriting move");
		all_there = is_dir(join(p, trashed, "locked")) ? 1 : 0;
		for (int i = 0; i < 32; ++i) {
			char name[NAME_MAX + 1];

			snprintf(name, sizeof(name), "old%02d.txt", i);
			if (!text_is(join(p, trashed, name), "old\n"))
				all_there = 0;
		}
		CHECK(all_there, "the old target waits whole in the Trash, locked subfolder and all");
		CHECK(exists(join(p, info, "old.trashinfo")), "and its record is there");
		if (chmod(join(p, trashed, "locked"), 0755) != 0)
			die("cannot restore the locked subfolder in the Trash: %s", strerror(errno));
		CHECK(text_is(join(p, trashed, "locked/b.txt"), "B\n"),
		      "the locked subfolder came along whole");
	}

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Cross-filesystem moves
 * ------------------------------------------------------------------------- */

static void build_tree(const char *root)
{
	char p[PATH_MAX];

	make_dir(root, 0750);
	make_dir(join(p, root, "deep"), 0700);
	make_dir(join(p, root, "empty"), 0755);
	make_file(join(p, root, "a.txt"), "alpha\n", 0644);
	make_blob(join(p, root, "deep/b.bin"), 200 * 1024, 11, 0600);
	if (symlink("../a.txt", join(p, root, "link")) != 0)
		die("cannot create a symbolic link in %s: %s", root, strerror(errno));
	set_times(join(p, root, "a.txt"), BASE_TIME + 10, 0);
	set_times(join(p, root, "deep/b.bin"), BASE_TIME + 20, 500000000);
	set_times(join(p, root, "deep"), BASE_TIME + 30, 0);
	set_times(join(p, root, "empty"), BASE_TIME + 40, 0);
	set_times(root, BASE_TIME + 50, 0);
}

static void test_cross_filesystem(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char src[PATH_MAX], xdst[PATH_MAX], xdata[PATH_MAX], ref[PATH_MAX];
	char p[PATH_MAX], q[PATH_MAX], u[PATH_MAX];
	struct name_list before, after;
	struct stat a, c;
	int rc;

	if (!cross_dir[0]) {
		++g_skip;
		puts("SKIP cross-filesystem cases: no second filesystem available");
		return;
	}

	sandbox(&s, "07-cross-fs");
	join(src, s.work, "src");
	join(xdst, cross_dir, "dst");
	join(xdata, cross_dir, "data");
	join(ref, s.dir, "ref");
	make_dir(src, 0755);
	make_dir(xdst, 0755);
	make_dir(ref, 0755);
	if (stat(src, &a) != 0 || stat(xdst, &c) != 0)
		die("cannot stat the source and destination: %s", strerror(errno));
	if (a.st_dev == c.st_dev) {
		++g_skip;
		printf("SKIP cross-filesystem cases: both directories are on filesystem %lu\n",
		       (unsigned long)a.st_dev);
		return;
	}
	printf("     cross-filesystem: source st_dev %lu, destination st_dev %lu\n",
	       (unsigned long)a.st_dev, (unsigned long)c.st_dev);

	build_tree(join(p, src, "tree"));
	keep_reference(join(p, src, "tree"), join(q, ref, "tree"));

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, src) == 0, "open the source directory");

	/* A directory move falls back to copy + delete. */
	rc = file_browser_move_path(&b, "tree", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, xdst, "tree"), "move a directory to another filesystem");
	CHECK(!exists(join(p, src, "tree")), "the source directory is gone");
	CHECK_TREE(join(q, ref, "tree"), join(p, xdst, "tree"), "the directory after the cross-filesystem move");
	CHECK(!HAS(&b, "tree"), "the moved directory left the listing");
	check_no_temp_files(xdst, "temporary directories left behind after the move");

	/* Conflicts. */
	make_file(join(p, src, "file.txt"), "F\n", 0644);
	make_file(join(p, xdst, "file.txt"), "OLD\n", 0644);
	rc = file_browser_move_path(&b, "file.txt", xdst, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, xdst, "file.txt"), "cross-filesystem move with SKIP");
	CHECK(text_is(join(p, src, "file.txt"), "F\n"), "SKIP leaves the source alone");
	rc = file_browser_move_path(&b, "file.txt", xdst, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, xdst, "file (2).txt"), "cross-filesystem move with AUTORENAME");
	CHECK(text_is(join(p, xdst, "file (2).txt"), "F\n"), "the moved file has the new name");
	CHECK(!exists(join(p, src, "file.txt")), "the source is gone");
	CHECK(text_is(join(p, xdst, "file.txt"), "OLD\n"), "AUTORENAME leaves the target alone");
	make_file(join(p, src, "file.txt"), "NEW\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before the overwriting move");
	rc = file_browser_move_path(&b, "file.txt", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, xdst, "file.txt"), "cross-filesystem move with OVERWRITE");
	CHECK(text_is(join(p, xdst, "file.txt"), "NEW\n"), "OVERWRITE replaced the old file");

	/* An old target directory is replaced as a whole. */
	build_tree(join(p, src, "tree"));
	keep_reference(join(p, src, "tree"), join(q, ref, "tree2"));
	make_file(join(p, join(q, xdst, "tree"), "stale.txt"), "STALE\n", 0644);
	rc = file_browser_move_path(&b, "tree", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, xdst, "tree"), "move a directory over an old one on another filesystem");
	CHECK_TREE(join(q, ref, "tree2"), join(p, xdst, "tree"), "the directory after the overwriting move");
	CHECK(!exists(join(p, join(q, xdst, "tree"), "stale.txt")), "the stale file of the old target is gone");

	/*
	 * The copy phase fails: an unreadable directory sits inside the
	 * source tree. Neither the source nor an old target may change.
	 */
	build_tree(join(p, src, "bad"));
	make_file(join(p, join(q, src, "bad"), "z.txt"), "z\n", 0644);
	make_dir(join(p, join(q, src, "bad"), "locked"), 0700);
	make_file(join(p, join(q, src, "bad/locked"), "y.txt"), "y\n", 0644);
	keep_reference(join(p, src, "bad"), join(q, ref, "bad"));
	copy_tree_ref(join(q, ref, "bad"), join(p, xdst, "bad"));
	join(q, src, "bad/locked");
	if (chmod(q, 0000) != 0)
		die("cannot make locked unreadable: %s", strerror(errno));
	rc = file_browser_move_path(&b, "bad", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, q, "cross-filesystem move of a tree with an unreadable directory");
	list_dir(join(p, src, "bad"), &after);
	list_dir(join(u, ref, "bad"), &before);
	CHECK(names_equal(&before, &after), "nothing was removed from the source tree");
	free_names(&after);
	free_names(&before);
	CHECK(text_is(join(p, src, "bad/z.txt"), "z\n") && text_is(join(p, src, "bad/a.txt"), "alpha\n"),
	      "the readable files of the source tree are intact");
	CHECK_TREE(join(u, ref, "bad"), join(p, xdst, "bad"), "the old target after the failed move");
	check_no_temp_files(xdst, "temporary directories left behind after the failed move");
	rm_rf(join(p, xdst, "bad"));
	rc = file_browser_move_path(&b, "bad", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, q,
		    "cross-filesystem move of a tree with an unreadable directory, no old target");
	CHECK(!exists(join(p, xdst, "bad")), "nothing was left at the destination");
	CHECK(text_is(join(p, src, "bad/z.txt"), "z\n"), "the source tree survived the second failed move");
	if (chmod(q, 0700) != 0)
		die("cannot restore locked: %s", strerror(errno));
	CHECK_TREE(join(u, ref, "bad"), join(p, src, "bad"), "the source tree after the two failed moves");

	/* The copy phase fails: an unreadable file with an old target. */
	make_file(join(p, src, "dark.txt"), "DARK\n", 0600);
	make_file(join(p, xdst, "dark.txt"), "OLD DARK\n", 0644);
	if (chmod(join(p, src, "dark.txt"), 0000) != 0)
		die("cannot make dark.txt unreadable: %s", strerror(errno));
	rc = file_browser_move_path(&b, "dark.txt", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, src, "dark.txt"), "cross-filesystem move of an unreadable file");
	CHECK(text_is(join(p, xdst, "dark.txt"), "OLD DARK\n"), "the old target after the failed move");
	CHECK_I(size_of(join(p, src, "dark.txt")), 5, "the source file after the failed move");
	if (chmod(join(p, src, "dark.txt"), 0600) != 0)
		die("cannot restore dark.txt: %s", strerror(errno));

	/* The destination cannot be written. */
	make_file(join(p, src, "rw.txt"), "RW\n", 0644);
	make_file(join(p, src, "rw2.txt"), "RW2\n", 0644);
	make_file(join(p, xdst, "rw2.txt"), "OLD RW2\n", 0644);
	build_tree(join(p, src, "rwdir"));
	make_dir(join(p, xdst, "rwdir"), 0755);
	make_file(join(p, join(q, xdst, "rwdir"), "old.txt"), "OLD DIR\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before moving to a read-only destination");
	if (chmod(xdst, 0500) != 0)
		die("cannot make the destination read-only: %s", strerror(errno));
	rc = file_browser_move_path(&b, "rw.txt", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, xdst, "rw.txt"), "cross-filesystem move into a read-only directory");
	CHECK(text_is(join(p, src, "rw.txt"), "RW\n"), "the file stayed where it was");
	rc = file_browser_move_path(&b, "bad", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, xdst, "bad"), "cross-filesystem move of a directory into a read-only directory");
	CHECK(!exists(join(p, xdst, "bad")), "nothing arrived in the read-only directory");
	CHECK(exists(join(p, join(q, src, "bad"), "z.txt")), "the source directory is intact");
	/* Old targets are replaced through temporary names; the entry itself is what gets reported. */
	/* W5: the front check of 「替换」 refusing (a destination the old
	 * entry cannot be renamed out of) skips the pair, it does not fail
	 * it, and both sides stay as they were. */
	rc = file_browser_move_path(&b, "rw2.txt", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_skipped_by_trash(rc, &r, &b, EACCES, join(p, xdst, "rw2.txt"),
					"cross-filesystem move of a file over an old one into a read-only directory");
	CHECK(text_is(join(p, xdst, "rw2.txt"), "OLD RW2\n"), "the old file stayed");
	rc = file_browser_move_path(&b, "rwdir", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_skipped_by_trash(rc, &r, &b, EACCES, join(p, xdst, "rwdir"),
					"cross-filesystem move of a directory over an old one into a read-only directory");
	CHECK(text_is(join(p, xdst, "rwdir/old.txt"), "OLD DIR\n"), "the old directory stayed");
	CHECK(text_is(join(p, src, "rw2.txt"), "RW2\n"), "and the source stayed");
	if (chmod(xdst, 0755) != 0)
		die("cannot restore the destination: %s", strerror(errno));

	/*
	 * The source cannot be removed once it is copied: a directory
	 * inside it is read-only. The move must fail before anything is
	 * copied or deleted, instead of deleting half of the source tree.
	 */
	build_tree(join(p, src, "stuck"));
	make_dir(join(p, join(q, src, "stuck"), "lock"), 0755);
	make_file(join(p, join(q, src, "stuck/lock"), "b.txt"), "b\n", 0644);
	keep_reference(join(p, src, "stuck"), join(q, ref, "stuck"));
	join(u, src, "stuck/lock");
	if (chmod(u, 0500) != 0)
		die("cannot make lock read-only: %s", strerror(errno));
	rc = file_browser_move_path(&b, "stuck", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, u, "cross-filesystem move of a tree that cannot be removed");
	list_dir(join(p, src, "stuck"), &after);
	list_dir(join(q, ref, "stuck"), &before);
	CHECK(names_equal(&before, &after), "the source tree kept every entry after the refused move");
	free_names(&after);
	free_names(&before);
	CHECK(exists(u) && text_is(join(p, src, "stuck/lock/b.txt"), "b\n"),
	      "the read-only part of the source is intact");
	CHECK(text_is(join(p, src, "stuck/a.txt"), "alpha\n"), "the readable part of the source is intact");
	CHECK(!exists(join(p, xdst, "stuck")), "nothing was copied to the destination");
	check_no_temp_files(xdst, "temporary directories left behind after the refused move");
	if (chmod(u, 0755) != 0)
		die("cannot restore lock: %s", strerror(errno));
	CHECK_TREE(join(q, ref, "stuck"), join(p, src, "stuck"), "the source tree after the refused move");
	rc = file_browser_move_path(&b, "stuck", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, xdst, "stuck"), "the same move once the tree can be removed");
	CHECK(!exists(join(p, src, "stuck")), "the source directory is gone");
	CHECK_TREE(join(q, ref, "stuck"), join(p, xdst, "stuck"), "the directory after the cross-filesystem move");

	/* A read-only source directory blocks the move before anything is copied. */
	make_dir(join(p, src, "ro"), 0755);
	make_file(join(p, join(q, src, "ro"), "x.txt"), "X\n", 0644);
	make_file(join(p, xdst, "x.txt"), "OLD X\n", 0644);
	if (chmod(join(p, src, "ro"), 0500) != 0)
		die("cannot make ro read-only: %s", strerror(errno));
	rc = file_browser_move_path(&b, join(q, src, "ro/x.txt"), xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EACCES, join(q, src, "ro/x.txt"), "cross-filesystem move out of a read-only directory");
	CHECK(text_is(join(p, xdst, "x.txt"), "OLD X\n"), "the old target stayed");
	CHECK(text_is(join(p, join(q, src, "ro"), "x.txt"), "X\n"), "the source stayed");
	if (chmod(join(p, src, "ro"), 0755) != 0)
		die("cannot restore ro: %s", strerror(errno));

	/* An old target that cannot be emptied is not deleted halfway either. */
	build_tree(join(p, src, "cold"));
	keep_reference(join(p, src, "cold"), join(q, ref, "cold_new"));
	make_dir(join(p, join(q, xdst, "cold"), "locked"), 0755);
	make_file(join(p, join(q, xdst, "cold/locked"), "b.txt"), "B\n", 0644);
	for (int i = 0; i < 32; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "old%02d.txt", i);
		make_file(join(p, join(q, xdst, "cold"), name), "old\n", 0644);
	}
	join(u, xdst, "cold/locked");
	if (chmod(u, 0000) != 0)
		die("cannot make locked unreadable: %s", strerror(errno));
	rc = file_browser_move_path(&b, "cold", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_skipped_by_trash(rc, &r, &b, EACCES, u,
					"cross-filesystem move over a directory that cannot be emptied");
	{
		int all_there = 1;

		for (int i = 0; i < 32; ++i) {
			char name[NAME_MAX + 1];

			snprintf(name, sizeof(name), "old%02d.txt", i);
			if (!text_is(join(p, join(q, xdst, "cold"), name), "old\n"))
				all_there = 0;
		}
		CHECK(all_there, "no file of the old target was deleted by the failed move");
	}
	CHECK(exists(join(p, src, "cold/a.txt")), "the source stayed where it was");
	check_no_temp_files(xdst, "temporary directories left behind after the refused move");
	if (chmod(u, 0755) != 0)
		die("cannot restore locked: %s", strerror(errno));
	rc = file_browser_move_path(&b, "cold", xdst, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, xdst, "cold"), "the same move once the old target can be emptied");
	CHECK(!exists(join(p, src, "cold")), "the source is gone after the move");
	CHECK(!exists(join(p, xdst, "cold/old00.txt")) && !exists(join(p, xdst, "cold/locked")),
	      "the old content is gone after the successful move");
	CHECK_TREE(join(q, ref, "cold_new"), join(p, xdst, "cold"),
		   "the directory after the cross-filesystem overwriting move");

	/* The trash on another filesystem: trashing and restoring both cross it. */
	if (setenv("XDG_DATA_HOME", xdata, 1) != 0)
		die("cannot move the trash to the other filesystem");
	make_file(join(p, src, "xf.txt"), "XF\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before trashing across filesystems");
	rc = file_browser_trash_entry(&b, "xf.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, join(q, xdata, "Trash/files"), "xf.txt"),
		  "trash a file onto another filesystem");
	CHECK(!exists(join(p, src, "xf.txt")), "the source left its directory");
	CHECK(text_is(join(p, join(q, xdata, "Trash/files"), "xf.txt"), "XF\n"), "the file is in the trash");
	CHECK(exists(join(p, join(q, xdata, "Trash/info"), "xf.txt.trashinfo")), "the .trashinfo file was written");
	rc = file_browser_restore_entry(&b, "xf.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, src, "xf.txt"), "restore a file from a trash on another filesystem");
	CHECK(text_is(join(p, src, "xf.txt"), "XF\n"), "the file is back at its original place");
	CHECK(!exists(join(p, join(q, xdata, "Trash/files"), "xf.txt")), "the trash entry is gone");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Trash: reading .trashinfo files
 * ------------------------------------------------------------------------- */

struct trashinfo_text {
	char header[64];
	char path_value[PATH_MAX * 3];
	char date[64];
};

static int read_trashinfo(const char *info_path, struct trashinfo_text *out)
{
	char *buf = malloc(PATH_MAX * 4);
	char *line, *next;
	ssize_t n;
	int fd = open(info_path, O_RDONLY | O_CLOEXEC);
	int lines = 0;

	memset(out, 0, sizeof(*out));
	if (!buf)
		die("out of memory");
	if (fd < 0) {
		free(buf);
		return -1;
	}
	n = read(fd, buf, PATH_MAX * 4 - 1);
	close(fd);
	if (n < 0) {
		free(buf);
		return -1;
	}
	buf[n] = '\0';
	for (line = buf; line; line = next) {
		next = strchr(line, '\n');
		if (next) {
			*next++ = '\0';
			if (!*next)
				next = NULL;
		}
		++lines;
		if (lines == 1)
			snprintf(out->header, sizeof(out->header), "%s", line);
		else if (lines == 2 && !strncmp(line, "Path=", 5))
			snprintf(out->path_value, sizeof(out->path_value), "%s", line + 5);
		else if (lines == 3 && !strncmp(line, "DeletionDate=", 13))
			snprintf(out->date, sizeof(out->date), "%s", line + 13);
	}
	free(buf);
	return lines == 3 ? 0 : -1;
}

static int hex_value(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

/* Decodes %XX escapes; flags lower-case hex digits, which the spec forbids. */
static int percent_decode(const char *in, char *out, size_t cap, int *lower_case_hex)
{
	size_t w = 0;

	*lower_case_hex = 0;
	for (const char *p = in; *p; ++p) {
		unsigned char ch;

		if (*p == '%') {
			int hi, lo;

			if (!p[1] || !p[2])
				return -1;
			hi = hex_value(p[1]);
			lo = hex_value(p[2]);
			if (hi < 0 || lo < 0)
				return -1;
			if ((isalpha((unsigned char)p[1]) && !isupper((unsigned char)p[1])) ||
			    (isalpha((unsigned char)p[2]) && !isupper((unsigned char)p[2])))
				*lower_case_hex = 1;
			ch = (unsigned char)(hi * 16 + lo);
			p += 2;
		} else {
			ch = (unsigned char)*p;
		}
		if (w + 1 >= cap)
			return -1;
		out[w++] = (char)ch;
	}
	out[w] = '\0';
	return 0;
}

static int path_value_has_raw_unsafe_char(const char *value)
{
	for (; *value; ++value) {
		unsigned char c = (unsigned char)*value;

		if (c >= 0x80 || c <= 0x20 || c == 0x7f || strchr("#?", c))
			return 1;
	}
	return 0;
}

/* DeletionDate is local time in the form YYYY-MM-DDTHH:MM:SS. */
static int date_is_plausible(const char *date, time_t lo, time_t hi)
{
	int y, mo, d, h, mi, s;
	char extra;
	struct tm tm;
	time_t t;

	if (strlen(date) != 19)
		return 0;
	if (sscanf(date, "%4d-%2d-%2dT%2d:%2d:%2d%c", &y, &mo, &d, &h, &mi, &s, &extra) != 6)
		return 0;
	if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 60)
		return 0;
	memset(&tm, 0, sizeof(tm));
	tm.tm_year = y - 1900;
	tm.tm_mon = mo - 1;
	tm.tm_mday = d;
	tm.tm_hour = h;
	tm.tm_min = mi;
	tm.tm_sec = s;
	tm.tm_isdst = -1;
	t = mktime(&tm);
	return t != (time_t)-1 && t >= lo - 1 && t <= hi + 1;
}

/* Checks the .trashinfo file of one trash entry and what the engine reports about it. */
static void check_trashed(struct file_browser *b, const char *info_dir,
			  const char *trash_name, const char *original_path, time_t lo, time_t hi,
			  const char *what)
{
	char info_path[PATH_MAX], decoded[PATH_MAX];
	struct trashinfo_text ti;
	struct file_trash_info tinfo;
	int lower_case_hex = 0;

	snprintf(info_path, sizeof(info_path), "%s/%s.trashinfo", info_dir, trash_name);
	if (!exists(info_path)) {
		CHECK(0, "%s: %s is missing", what, info_path);
		return;
	}
	if (read_trashinfo(info_path, &ti) != 0) {
		CHECK(0, "%s: %s is not a three-line file", what, info_path);
		return;
	}
	CHECK_S(ti.header, "[Trash Info]", what);
	CHECK(percent_decode(ti.path_value, decoded, sizeof(decoded), &lower_case_hex) == 0,
	      "%s: Path value \"%s\" is not valid percent-encoding", what, ti.path_value);
	CHECK_S(decoded, original_path, what);
	CHECK(!lower_case_hex, "%s: hex digits in \"%s\" must be upper case", what, ti.path_value);
	CHECK(!path_value_has_raw_unsafe_char(ti.path_value),
	      "%s: Path value \"%s\" leaves characters unescaped", what, ti.path_value);
	CHECK(date_is_plausible(ti.date, lo, hi), "%s: DeletionDate \"%s\" is not YYYY-MM-DDTHH:MM:SS near now",
	      what, ti.date);
	CHECK(file_browser_trash_info(b, trash_name, &tinfo) == 0, "%s: file_browser_trash_info", what);
	CHECK_S(tinfo.original_path, original_path, what);
	CHECK_S(tinfo.deletion_date, ti.date, what);
	CHECK_S(tinfo.trash_name, trash_name, what);
}

/* -------------------------------------------------------------------------
 * Clipboard: copy, cut, paste
 * ------------------------------------------------------------------------- */

static void test_clipboard(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char a[PATH_MAX], dest1[PATH_MAX], dest2[PATH_MAX], p[PATH_MAX], q[PATH_MAX];
	int rc;

	sandbox(&s, "08-clipboard");
	join(a, s.dir, "a");
	join(dest1, s.dir, "dest1");
	join(dest2, s.dir, "dest2");
	make_dir(a, 0755);
	make_dir(dest1, 0755);
	make_dir(dest2, 0755);
	make_file(join(p, a, "one.txt"), "one\n", 0644);
	make_file(join(p, a, "two.txt"), "two\n", 0644);
	make_file(join(p, a, "三.txt"), "三\n", 0644);
	make_dir(join(p, a, "dir"), 0755);
	make_file(join(p, join(q, a, "dir"), "child.txt"), "child\n", 0644);

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, a) == 0, "open the source directory");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard starts empty");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_NONE, "no clipboard operation at first");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, a, "paste with an empty clipboard");
	CHECK_I(file_browser_clipboard_count(NULL), 0, "no count without a browser");
	CHECK_I(file_browser_clipboard_op(NULL), FILE_CLIPBOARD_NONE, "no operation without a browser");

	/* Without a selection the focused row is used. */
	CHECK(file_browser_select_single(&b, find_index(&b, "三.txt")) == 0, "focus 三.txt");
	file_browser_select_clear(&b);
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy the focused row");
	CHECK_I(file_browser_clipboard_count(&b), 1, "one row copied from the focused row");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_COPY, "the clipboard holds a copy");
	file_browser_clipboard_clear(&b);
	CHECK_I(file_browser_clipboard_count(&b), 0, "clipboard_clear empties the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_NONE, "clipboard_clear resets the operation");

	/* Several rows, copied. */
	CHECK(file_browser_select_toggle(&b, find_index(&b, "one.txt")) == 0, "select one.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "two.txt")) == 0, "select two.txt");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy two rows");
	CHECK_I(file_browser_clipboard_count(&b), 2, "two rows on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_COPY, "the clipboard holds a copy");
	CHECK(exists(join(p, a, "one.txt")) && exists(join(p, a, "two.txt")), "copy leaves the sources in place");

	CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "paste two copied rows");
	CHECK(text_is(join(p, dest1, "one.txt"), "one\n"), "one.txt arrived");
	CHECK(text_is(join(p, dest1, "two.txt"), "two\n"), "two.txt arrived");
	CHECK(exists(join(p, a, "one.txt")) && exists(join(p, a, "two.txt")), "the sources are still in a");
	CHECK(HAS(&b, "one.txt") && HAS(&b, "two.txt"), "the pasted rows are listed");
	CHECK_I(file_browser_clipboard_count(&b), 2, "a copy stays on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_COPY, "the operation is still COPY");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 2, NULL, "paste copied rows with SKIP");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "paste copied rows with AUTORENAME");
	CHECK(exists(join(p, dest1, "one (2).txt")) && exists(join(p, dest1, "two (2).txt")),
	      "AUTORENAME pasted one (2).txt and two (2).txt");
	CHECK(text_is(join(p, dest1, "one.txt"), "one\n"), "AUTORENAME leaves the first copies alone");

	/* W4: the same copy pasted with 替换 lands on its own earlier copies:
	 * each old copy goes into the Trash first, and the sources stay in a —
	 * a copy moves nothing. */
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "paste two copied rows onto their own earlier copies");
	CHECK_I(r.ok, 1, "the replacing copy-paste is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 2, "both rows arrived");
	CHECK_I(r.skipped, 0, "nothing was skipped");
	CHECK_I(r.replaced, 2, "both arrived by replacing an old copy");
	CHECK(strstr(r.message, "已替换「one.txt」，原来的项目在回收站里。") != NULL,
	      "the result says where the old copies went: %s", r.message);
	CHECK(exists(join(p, a, "one.txt")) && exists(join(p, a, "two.txt")),
	      "the sources stay in a: a copy moves nothing");
	{
		char files[PATH_MAX], info[PATH_MAX];

		CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
		CHECK(text_is(join(p, files, "one.txt"), "one\n") && text_is(join(p, files, "two.txt"), "two\n") &&
		      exists(join(p, info, "one.txt.trashinfo")) && exists(join(p, info, "two.txt.trashinfo")),
		      "the two old copies wait in the Trash, each with its record");
		CHECK_I(file_browser_trash_count(&b), 2, "and they are all the Trash holds");
	}

	CHECK(file_browser_navigate(&b, dest2) == 0, "navigate to dest2");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "paste the same copy somewhere else");
	CHECK(text_is(join(p, dest2, "two.txt"), "two\n"), "two.txt arrived in dest2");
	CHECK_I(file_browser_clipboard_count(&b), 2, "the copy can be pasted again");
	file_browser_clipboard_clear(&b);

	/* What the window's question says about 替换 rests on
	 * file_browser_paste_pours_folder: a copied folder meeting a
	 * same-name folder pours into it — never a plain pair, never a move
	 * (it asks the merge question instead), and never an entry pasted
	 * where it already lies. */
	{
		char first[NAME_MAX + 1];

		CHECK_I(file_browser_paste_pours_folder(&b), 0, "with the clipboard empty nothing pours");
		CHECK_I(file_browser_paste_pours_folder(NULL), 0, "no browser, no pour");
		CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a for a folder copy");
		CHECK(file_browser_select_single(&b, find_index(&b, "dir")) == 0, "select dir");
		CHECK(file_browser_clipboard_copy(&b) == 0, "copy dir");
		CHECK_I(file_browser_paste_pours_folder(&b), 0,
			"pasted where it lies, the copy of dir would land on itself: no pour");
		CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
		CHECK_I(file_browser_paste_pours_folder(&b), 0, "no folder called dir waits there yet");
		rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
		expect_ok(rc, &r, &b, 1, 0, join(p, dest1, "dir"), "copy dir into dest1");
		CHECK_I(file_browser_paste_pours_folder(&b), 1, "a copy of dir onto the folder dir pours into it");
		CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a for a move");
		CHECK(file_browser_select_single(&b, find_index(&b, "dir")) == 0, "select dir again");
		CHECK(file_browser_clipboard_cut(&b) == 0, "cut dir");
		CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
		CHECK_I(file_browser_paste_pours_folder(&b), 0, "a move is no pour: it asks the merge question");
		CHECK_I(file_browser_paste_folder_conflict(&b, first), 1, "which does see the folder pair");
		file_browser_clipboard_clear(&b);
		file_browser_select_clear(&b);
		rm_rf(join(p, dest1, "dir"));
		CHECK(exists(join(p, join(q, a, "dir"), "child.txt")), "dir still stands in a for what follows");
	}

	/* Cut. */
	CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "one.txt")) == 0, "select one.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "三.txt")) == 0, "select 三.txt");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut two rows");
	CHECK_I(file_browser_clipboard_count(&b), 2, "two rows on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_CUT, "the clipboard holds a cut");
	CHECK(exists(join(p, a, "one.txt")), "cut alone does not move anything");

	CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	/* W4: one.txt lands on the copy pasted there before — that old copy
	 * goes into the Trash, the cut row takes its name; 三.txt is a plain
	 * move. The counters tell both, and the result says where the old
	 * copy went. */
	CHECK_I(rc, 0, "paste two cut rows");
	CHECK_I(r.ok, 1, "paste two cut rows");
	CHECK_I(r.failed, 0, "paste two cut rows");
	CHECK_I(r.succeeded, 2, "paste two cut rows");
	CHECK_I(r.skipped, 0, "paste two cut rows");
	CHECK_I(r.replaced, 1, "paste two cut rows");
	CHECK(strstr(r.message, "已替换「one.txt」，原来的项目在回收站里。") != NULL,
	      "paste two cut rows: %s", r.message);
	{
		char files[PATH_MAX], info[PATH_MAX];

		CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
		CHECK(text_is(join(p, files, "one (2).txt"), "one\n") && exists(join(p, info, "one (2).txt.trashinfo")),
		      "the copy that held one.txt's name waits in the Trash under the second name, with its record");
		CHECK_I(file_browser_trash_count(&b), 3, "beside the two old copies from before");
	}
	CHECK(!exists(join(p, a, "one.txt")) && !exists(join(p, a, "三.txt")), "the cut rows left a");
	CHECK(text_is(join(p, dest1, "one.txt"), "one\n"), "one.txt arrived");
	CHECK(text_is(join(p, dest1, "三.txt"), "三\n"), "三.txt arrived");
	CHECK(HAS(&b, "三.txt"), "三.txt is listed in dest1");
	CHECK_I(file_browser_clipboard_count(&b), 0, "a completed cut empties the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_NONE, "a completed cut resets the operation");

	/* A cut where one row is skipped: only that row stays on the clipboard. */
	CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "two.txt")) == 0, "select two.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "dir")) == 0, "select dir");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut two.txt and dir");
	CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 1, 1, NULL, "paste a cut with one conflicting row");
	CHECK(exists(join(p, a, "two.txt")), "the conflicting row two.txt stayed in a");
	CHECK(!exists(join(p, a, "dir")), "dir was moved");
	CHECK(text_is(join(p, join(q, dest1, "dir"), "child.txt"), "child\n"), "dir arrived with its content");
	CHECK_I(file_browser_clipboard_count(&b), 1, "only the skipped row stays on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_CUT, "the clipboard still holds a cut");
	if (b.clipboard_count == 1)
		CHECK_S(b.clipboard[0], join(p, a, "two.txt"), "the remaining clipboard entry");
	CHECK(unlink(join(p, dest2, "two.txt")) == 0, "remove the old two.txt from dest2");
	CHECK(file_browser_navigate(&b, dest2) == 0, "navigate to dest2");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, dest2, "two.txt"), "paste the remaining row elsewhere");
	CHECK(text_is(join(p, dest2, "two.txt"), "two\n"), "two.txt arrived in dest2");
	CHECK(!exists(join(p, a, "two.txt")), "two.txt left a");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty afterwards");

	/* A cut where every row is skipped keeps the clipboard for another folder. */
	CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a");
	make_file(join(p, a, "x.txt"), "x\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating x.txt");
	CHECK(file_browser_select_single(&b, find_index(&b, "x.txt")) == 0, "select x.txt");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut x.txt");
	make_file(join(p, dest1, "x.txt"), "OLD\n", 0644);
	CHECK(file_browser_navigate(&b, dest1) == 0, "navigate to dest1");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, NULL, "paste a cut with only a conflicting row");
	CHECK(text_is(join(p, a, "x.txt"), "x\n"), "x.txt stayed in a");
	CHECK(text_is(join(p, dest1, "x.txt"), "OLD\n"), "the conflicting x.txt was not touched");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the cut stays on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_CUT, "the operation is still CUT");

	/* Cut and paste in the same folder changes nothing and ends the cut. */
	CHECK(file_browser_navigate(&b, a) == 0, "navigate back to a");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, a, "x.txt"), "paste a cut into its own folder");
	CHECK(text_is(join(p, a, "x.txt"), "x\n"), "x.txt is unchanged");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty afterwards");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_NONE, "the operation is reset");

	/* A cut row that vanished before the paste is reported by path. */
	make_file(join(p, a, "y.txt"), "y\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating y.txt");
	CHECK(file_browser_select_single(&b, find_index(&b, "y.txt")) == 0, "select y.txt");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut y.txt");
	CHECK(unlink(join(p, a, "y.txt")) == 0, "y.txt vanishes");
	CHECK(file_browser_navigate(&b, dest2) == 0, "navigate to dest2");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, a, "y.txt"), "paste a cut row that no longer exists");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the failed row stays on the clipboard");
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_CUT, "a failed cut can be retried");
	file_browser_clipboard_clear(&b);

	/* An empty folder has nothing to copy or cut. */
	make_dir(join(p, dest2, "empty"), 0755);
	CHECK(file_browser_navigate(&b, join(p, dest2, "empty")) == 0, "navigate to an empty folder");
	rc = file_browser_clipboard_copy(&b);
	CHECK_I(rc, -1, "copy in an empty folder");
	CHECK_I(file_browser_last_errno(&b), ENOENT, "errno for copy in an empty folder");
	CHECK_S(file_browser_last_error_path(&b), join(p, dest2, "empty"), "error path for copy in an empty folder");
	rc = file_browser_clipboard_cut(&b);
	CHECK_I(rc, -1, "cut in an empty folder");
	CHECK(file_browser_clipboard_copy(NULL) == -1, "copy without a browser");

	file_browser_close(&b);
	CHECK_I(b.clipboard_count, 0, "close releases the clipboard");
}

/* -------------------------------------------------------------------------
 * The move that merges same-name folders (the 合并 / 替换 / 取消 question)
 * ------------------------------------------------------------------------- */

static void disarm_faults(void);

/* A merging paste stopped for the file question: not a failure, not a
 * success, the pair it asks about named by the tail of its path. */
static void expect_ask(int rc, const struct file_op_result *r, const struct file_browser *b,
		       const char *path_tail, const char *what)
{
	size_t tail = strlen(path_tail);

	CHECK_I(rc, 0, what);
	CHECK_I(r->ok, 0, what);
	CHECK_I(r->needs_decision, 1, what);
	CHECK_I(r->failed, 0, what);
	CHECK(r->path[0] && strlen(r->path) >= tail && !strcmp(r->path + strlen(r->path) - tail, path_tail),
	      "%s: the ask names \"%s\", want the tail \"%s\"", what, r->path, path_tail);
	if (b)
		CHECK_I(file_browser_last_errno(b), 0, what);
}

static void test_merge_move(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], dst[PATH_MAX], srcdir[PATH_MAX], xdst[PATH_MAX], xsrc[PATH_MAX];
	size_t moved_before;
	int rc;

	sandbox(&s, "14-merge-move");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	disarm_faults();

	/* --- 合并, with the file question answered 覆盖: what the destination
	 * alone had stays, everything of the source pours in, and the emptied
	 * source goes. --- */
	join(srcdir, s.dir, "msrc");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(p, dst, "common.txt");
	make_file(p, "NEW\n", 0644);
	join(p, dst, "fromsrc.txt");
	make_file(p, "S\n", 0644);
	join(q, dst, "nest");
	make_dir(q, 0755);
	join(p, q, "deep.txt");
	make_file(p, "D\n", 0644);
	join(dst, s.work, "mine");
	make_dir(dst, 0755);
	join(p, dst, "common.txt");
	make_file(p, "OLD\n", 0644);
	join(p, dst, "keep.txt");
	make_file(p, "KEPT\n", 0644);

	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the source folder");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder to move");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	CHECK_I(file_browser_paste_conflicts(&b, q), 1, "the paste sees the taken name");
	CHECK(file_browser_paste_folder_conflict(&b, p) == 1, "and sees the folder behind the name");
	CHECK_S(p, "mine", "naming the folder the question is about");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "common.txt", "the merging paste stops at the same-name file");
	moved_before = r.succeeded;
	CHECK_I(r.remaining + moved_before, 3, "what stayed and what moved make the whole source");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the entry waits on the clipboard");
	join(p, dst, "common.txt");
	CHECK(text_is(p, "OLD\n"), "the file that asked is not touched");
	join(p, dst, "keep.txt");
	CHECK(text_is(p, "KEPT\n"), "what the destination alone had stays");
	join(p, srcdir, "mine/common.txt");
	CHECK(text_is(p, "NEW\n"), "the source still holds the file that asked");
	check_no_temp_files(s.work, "the stopped merge leaves no temporary names");

	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the continuation with the answer 覆盖 succeeds");
	CHECK_I(r.ok, 1, "the continuation is a success");
	CHECK_I(r.succeeded + moved_before, 3, "the continuation moves what the ask left");
	join(p, dst, "common.txt");
	CHECK(text_is(p, "NEW\n"), "the answer overwrote the file");
	join(p, dst, "keep.txt");
	CHECK(text_is(p, "KEPT\n"), "and left what the destination alone had");
	join(q, dst, "nest");
	join(p, q, "deep.txt");
	CHECK(text_is(p, "D\n"), "the nested folder arrived whole");
	join(p, srcdir, "mine");
	CHECK(!exists(p), "the emptied source folder went");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty afterwards");

	/* --- The answer 跳过, then the answer 自动重命名: the skipped file
	 * stays in the source with the folder standing; the renamed answer
	 * empties it. --- */
	join(srcdir, s.dir, "mskip");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(p, dst, "common.txt");
	make_file(p, "NEW\n", 0644);
	join(p, dst, "fromsrc.txt");
	make_file(p, "S\n", 0644);
	join(dst, s.work, "mine");
	rm_rf(dst);
	make_dir(dst, 0755);
	join(p, dst, "common.txt");
	make_file(p, "OLD\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the second source folder");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder to move");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "common.txt", "the second merge asks as well");
	moved_before = r.succeeded;
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.skipped, 1, "one entry was skipped");
	CHECK_I(r.succeeded + moved_before, 1, "and the rest of the source moved");
	join(p, dst, "common.txt");
	CHECK(text_is(p, "OLD\n"), "the answer skipped the file");
	join(p, srcdir, "mine/common.txt");
	CHECK(text_is(p, "NEW\n"), "which stayed in the source");
	join(p, srcdir, "mine");
	CHECK(is_dir(p), "the source folder stands with what stayed");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the skipped entry stays on the clipboard");

	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.succeeded, 1, "the colliding file moved under its new name");
	join(p, dst, "common.txt");
	CHECK(text_is(p, "OLD\n"), "the file at the name stays");
	join(p, dst, "common (2).txt");
	CHECK(text_is(p, "NEW\n"), "the colliding file arrives renamed");
	join(p, srcdir, "mine");
	CHECK(!exists(p), "the source folder emptied and went");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty afterwards");

	/* --- 替换 keeps the whole-tree replace of a plain overwrite paste. --- */
	join(srcdir, s.dir, "mrep");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(p, dst, "fromsrc.txt");
	make_file(p, "S\n", 0644);
	join(dst, s.work, "mine");
	rm_rf(dst);
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEPT\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the source of the replace");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "mine"), "the replace answer is a plain overwrite paste");
	join(p, dst, "keep.txt");
	CHECK(!exists(p), "what the destination alone had is gone, as 替换 says");
	join(p, dst, "fromsrc.txt");
	CHECK(text_is(p, "S\n"), "the source's own content arrived");

	/* --- Nested same-name folders merge on the way, and a nested file
	 * collision asks about the nested file. --- */
	join(srcdir, s.dir, "mnest");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(q, dst, "a");
	make_dir(q, 0755);
	join(p, q, "conflict.txt");
	make_file(p, "NEW\n", 0644);
	join(p, q, "other.txt");
	make_file(p, "O\n", 0644);
	join(dst, s.work, "mine");
	rm_rf(dst);
	join(q, dst, "a");
	make_dir(q, 0755);
	join(p, q, "conflict.txt");
	make_file(p, "OLD\n", 0644);
	join(p, q, "keep.txt");
	make_file(p, "KEPT\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the nested source");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "a/conflict.txt", "a nested file collision asks about the nested file");
	moved_before = r.succeeded;
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with 跳过 succeeds");
	join(q, dst, "a");
	join(p, q, "keep.txt");
	CHECK(text_is(p, "KEPT\n"), "what the nested folder alone had stays");
	join(p, q, "conflict.txt");
	CHECK(text_is(p, "OLD\n"), "the nested file was skipped");
	join(p, srcdir, "mine/a/conflict.txt");
	CHECK(text_is(p, "NEW\n"), "and stayed in the nested source");
	join(p, srcdir, "mine");
	CHECK(is_dir(p), "the source folder stands with what stayed");

	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the retry with 覆盖 completes the nested merge");
	join(q, dst, "a");
	join(p, q, "conflict.txt");
	CHECK(text_is(p, "NEW\n"), "the retry replaced the nested file");
	join(p, srcdir, "mine");
	CHECK(!exists(p), "the retry emptied the source");

	/* --- The walk refused before it starts moves nothing. --- */
	join(srcdir, s.dir, "mrefuse");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(q, dst, "ro");
	make_dir(q, 0755);
	join(p, q, "x.txt");
	make_file(p, "X\n", 0644);
	if (chmod(q, 0555) != 0)
		die("cannot make ro read-only: %s", strerror(errno));
	join(dst, s.work, "mine");
	rm_rf(dst);
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEPT\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the refused source");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	CHECK_I(rc, -1, "a source that cannot be taken apart refuses the merge");
	CHECK_I(r.ok, 0, "the refusal is a failure");
	CHECK_I(r.needs_decision, 0, "and not a question");
	CHECK_I(r.err_no, EACCES, "it says the source cannot be taken apart");
	join(p, dst, "keep.txt");
	CHECK(text_is(p, "KEPT\n"), "the destination is untouched by the refusal");
	join(p, srcdir, "mine/ro/x.txt");
	CHECK(text_is(p, "X\n"), "the source stands whole");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the entry waits for another paste");
	join(q, srcdir, "mine/ro");
	if (chmod(q, 0755) != 0)
		die("cannot make ro writable again: %s", strerror(errno));
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the merge completes once the source can be taken apart");
	join(q, dst, "ro");
	join(p, q, "x.txt");
	CHECK(text_is(p, "X\n"), "the folder arrived");
	join(p, srcdir, "mine");
	CHECK(!exists(p), "and the source went");

	/* --- A removal that fails at the very end: everything sits at the
	 * destination, the empty source waits, the next paste finishes. --- */
	join(srcdir, s.dir, "mlast");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mine");
	make_dir(dst, 0755);
	join(p, dst, "fromsrc.txt");
	make_file(p, "S\n", 0644);
	join(dst, s.work, "mine");
	rm_rf(dst);
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEPT\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the last-removal source");
	CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 1);
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
	CHECK_I(rc, -1, "the removal of the emptied source can fail");
	CHECK_I(r.err_no, EIO, "and is reported as one");
	CHECK_S(r.path, join(p, srcdir, "mine"), "naming the source folder");
	join(q, dst, "fromsrc.txt");
	CHECK(text_is(q, "S\n"), "what moved stays moved");
	join(p, dst, "keep.txt");
	CHECK(text_is(p, "KEPT\n"), "and what the destination had stays");
	join(p, srcdir, "mine");
	CHECK(is_dir(p), "the source folder waits, emptied");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	/* The emptied source has nothing to carry: the paste succeeds and says
	 * so, instead of calling every entry skipped. */
	CHECK_I(rc, 0, "the next paste finishes the emptied source");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "with nothing left to move");
	CHECK_I(r.skipped, 0, "and nothing skipped");
	CHECK(r.message[0] != '\0', "the result says there was nothing to carry: %s", r.message);
	CHECK(!exists(p), "which then goes");
	CHECK_I(file_browser_clipboard_count(&b), 0, "and the clipboard is empty");

	/* --- Across filesystems the merge copies entry by entry and takes
	 * each out of the source. --- */
	if (cross_dir[0]) {
		join(xdst, cross_dir, "mine");
		make_dir(xdst, 0755);
		join(p, xdst, "keep.txt");
		make_file(p, "KEPT\n", 0644);
		join(srcdir, s.dir, "mcross");
		make_dir(srcdir, 0755);
		join(xsrc, srcdir, "mine");
		make_dir(xsrc, 0755);
		join(p, xsrc, "fromsrc.txt");
		make_file(p, "S\n", 0644);
		join(q, xsrc, "nest");
		make_dir(q, 0755);
		join(p, q, "deep.txt");
		make_file(p, "D\n", 0644);
		CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the cross source");
		CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
		CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
		CHECK(file_browser_navigate(&b, cross_dir) == 0, "navigate to the other filesystem");
		rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
		CHECK_I(rc, 0, "the cross merge succeeds");
		CHECK_I(r.ok, 1, "it is a success");
		CHECK_I(r.succeeded, 2, "both entries moved");
		join(p, xdst, "keep.txt");
		CHECK(text_is(p, "KEPT\n"), "what the other side had stays");
		join(q, xdst, "nest");
		join(p, q, "deep.txt");
		CHECK(text_is(p, "D\n"), "the nested folder arrived");
		CHECK(!exists(xsrc), "the source was taken down after the copy");
		check_no_temp_files(cross_dir, "the cross merge leaves no temporary names");

		/* A removal that fails after a copied entry arrived: what
		 * arrived stays, what did not move stays in the source, and
		 * the continuation finishes the work. */
		/* A removal that fails after a copied entry arrived: what
		 * arrived stays whole at the destination, and the entry stays
		 * in the source too, until the continuation takes it out. */
		join(srcdir, s.dir, "mcross2");
		make_dir(srcdir, 0755);
		join(xsrc, srcdir, "mine");
		make_dir(xsrc, 0755);
		join(p, xsrc, "f1.txt");
		make_file(p, "1\n", 0644);
		CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the second cross source");
		CHECK(file_browser_select_single(&b, find_index(&b, "mine")) == 0, "select the folder");
		CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
		CHECK(file_browser_navigate(&b, cross_dir) == 0, "navigate to the other filesystem");
		file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 1);
		rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
		file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
		CHECK_I(rc, -1, "a removal in the middle of a cross merge can fail");
		CHECK_I(r.err_no, EIO, "and is reported");
		CHECK_I(r.succeeded, 0, "the copy finished but the move did not");
		join(p, xdst, "keep.txt");
		CHECK(text_is(p, "KEPT\n"), "what the other side had still stands");
		join(p, xdst, "f1.txt");
		CHECK(text_is(p, "1\n"), "the entry whose removal failed arrived all the same");
		join(p, xsrc, "f1.txt");
		CHECK(exists(p), "and it stayed in the source too");
		CHECK_I(file_browser_clipboard_count(&b), 1, "the entry waits on the clipboard");
		rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
		CHECK_I(rc, 0, "the continuation finishes the cross merge");
		join(p, xdst, "f1.txt");
		CHECK(text_is(p, "1\n"), "the entry is at the destination");
		CHECK(!exists(xsrc), "and the source went");
		CHECK_I(file_browser_clipboard_count(&b), 0, "with the clipboard empty");
		rm_rf(xdst);
	} else {
		++g_skip;
		puts("SKIP the cross-filesystem merge cases: no second filesystem available");
	}

	/* --- The query asks for a move or a copy onto a same-name folder
	 * (W5: the copy asks 合并 / 替换 / 取消 the same way); a plain file
	 * of either clipboard never asks it. --- */
	join(srcdir, s.dir, "mq");
	make_dir(srcdir, 0755);
	join(p, srcdir, "file.txt");
	make_file(p, "F\n", 0644);
	join(q, srcdir, "fold");
	make_dir(q, 0755);
	join(p, q, "in.txt");
	make_file(p, "I\n", 0644);
	join(q, s.work, "fold");
	make_dir(q, 0755);
	join(p, s.work, "file.txt");
	make_file(p, "G\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the query source");
	CHECK(file_browser_select_single(&b, find_index(&b, "file.txt")) == 0, "select the colliding file");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	CHECK_I(file_browser_paste_conflicts(&b, q), 1, "a colliding file is still a conflict");
	CHECK_I(file_browser_paste_folder_conflict(&b, p), 0, "but no folder question");
	file_browser_clipboard_clear(&b);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate back");
	CHECK(file_browser_select_single(&b, find_index(&b, "fold")) == 0, "select the colliding folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	CHECK_I(file_browser_paste_folder_conflict(&b, p), 1, "a copy onto a same-name folder asks the question too");
	CHECK_S(p, "fold", "and the first such folder is named");
	file_browser_clipboard_clear(&b);

	/* --- A folder moved onto a same-name file: the file question decides
	 * it, and until the answer the merge asks. --- */
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the mixed source");
	CHECK(file_browser_select_single(&b, find_index(&b, "fold")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	join(q, s.work, "fold");
	rm_rf(q);
	make_file(q, "FOLD\n", 0644);
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "fold", "a folder over a same-name file asks the file question");
	CHECK_I(r.remaining, 1, "the source folder still holds its entry");
	CHECK(text_is(q, "FOLD\n"), "the file is not touched");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the entry waits");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the answer 覆盖 replaces the file with the folder");
	CHECK(is_dir(q), "which then is a folder");
	join(p, q, "in.txt");
	CHECK(text_is(p, "I\n"), "with its content");
	join(p, srcdir, "fold");
	CHECK(!exists(p), "and the source went");
	CHECK_I(file_browser_clipboard_count(&b), 0, "with the clipboard empty");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * W5: a COPY onto a same-name folder asks 合并 / 替换 / 取消 like a move,
 * with the question standing before anything is copied (取消 leaves the
 * disk byte for byte); the answers pour and ask, and 替换 swaps the old
 * folder out whole. A copy pasted where it lies duplicates itself without
 * asking. The engine's range-add behind Ctrl+Shift+click.
 * ------------------------------------------------------------------------- */

static size_t debris_count(const char *src_path, const char *dst_parent);
static void test_copy_merge(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX];
	char srcdir[PATH_MAX], dst[PATH_MAX], twin[PATH_MAX], trash[PATH_MAX];
	char name[32];
	int rc;

	sandbox(&s, "18-copy-merge");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the work directory");
	join(trash, s.data, "Trash/files");

	/* --- The queries: the copy asks the folder question a move asks. --- */
	join(srcdir, s.dir, "src");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "拷源");
	make_dir(dst, 0755);
	join(q, dst, "同.txt");
	make_file(q, "SRC-SAME\n", 0644);
	join(q, dst, "新.txt");
	make_file(q, "SRC-NEW\n", 0644);
	join(twin, s.work, "拷源");
	make_dir(twin, 0755);
	join(q, twin, "同.txt");
	make_file(q, "DST-SAME\n", 0644);
	join(q, twin, "留.txt");
	make_file(q, "DST-KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the copy source");
	CHECK(file_browser_select_single(&b, find_index(&b, "拷源")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	CHECK_I(file_browser_paste_conflicts(&b, q), 1, "the copy onto the taken name is a conflict");
	CHECK_S(q, "拷源", "naming the folder");
	CHECK_I(file_browser_paste_folder_conflict(&b, q), 1, "and it is the folder question");
	CHECK_I(file_browser_paste_pours_folder(&b), 1, "which a plain overwrite would pour into");

	/* --- 合并: the question stands before anything is copied, so 取消
	 * (the window never calling again) leaves the disk byte for byte. --- */
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "拷源/同.txt", "the merging copy stops at the same-name file");
	CHECK_I(r.succeeded, 0, "nothing was copied before the question");
	CHECK_I(r.remaining, 2, "both of the source's entries wait");
	join(q, twin, "同.txt");
	CHECK(text_is(q, "DST-SAME\n"), "the twin's file is not touched");
	join(q, twin, "新.txt");
	CHECK(!exists(q), "and nothing of the copy arrived");
	join(q, srcdir, "拷源/新.txt");
	CHECK(text_is(q, "SRC-NEW\n"), "the source stands whole");
	join(q, trash, "同.txt");
	CHECK(!exists(q), "and the Trash took nothing");

	/* The answer 替换: the pair is replaced through the Trash, the rest
	 * of the copy pours in, and the merge says what it carried. */
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the continuation with the answer 替换 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.succeeded, 2, "the replaced pair and the fresh entry both arrived");
	CHECK_I(r.skipped, 0, "with nothing skipped");
	join(q, twin, "同.txt");
	CHECK(text_is(q, "SRC-SAME\n"), "替换 put the copy over the twin's file");
	join(q, twin, "新.txt");
	CHECK(text_is(q, "SRC-NEW\n"), "with the copy's own file beside it");
	join(q, twin, "留.txt");
	CHECK(text_is(q, "DST-KEEP\n"), "and what the twin alone had stays");
	join(q, trash, "同.txt");
	CHECK(text_is(q, "DST-SAME\n"), "the old file waits in the Trash");
	CHECK(exists(join(p, s.data, "Trash/info/同.txt.trashinfo")), "with its record");
	join(q, srcdir, "拷源/同.txt");
	CHECK(text_is(q, "SRC-SAME\n"), "the source stands whole: a copy moves nothing");
	CHECK(strstr(r.message, "已把「拷源」合并进这里的同名文件夹：复制了 2 项，跳过 0 项。") == r.message,
	      "the finished merge says its own line: %s", r.message);
	rm_rf(join(p, trash, "同.txt"));
	(void)unlink(join(p, s.data, "Trash/info/同.txt.trashinfo"));
	rm_rf(twin);
	file_browser_clipboard_clear(&b);

	/* --- The answer 跳过: the pair stays as it is, the rest pours in. --- */
	make_dir(twin, 0755);
	join(q, twin, "同.txt");
	make_file(q, "DST-SAME2\n", 0644);
	join(q, twin, "留.txt");
	make_file(q, "DST-KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate back to the source");
	CHECK(file_browser_select_single(&b, find_index(&b, "拷源")) == 0, "select the folder again");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it again");
	CHECK(file_browser_navigate(&b, s.work) == 0, "and back to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "拷源/同.txt", "the question again");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.succeeded, 1, "only the fresh entry arrived");
	CHECK_I(r.skipped, 1, "and the pair was skipped");
	join(q, twin, "同.txt");
	CHECK(text_is(q, "DST-SAME2\n"), "跳过 left the twin's file alone");
	join(q, twin, "新.txt");
	CHECK(text_is(q, "SRC-NEW\n"), "with the copy's own file beside it");
	join(q, srcdir, "拷源/同.txt");
	CHECK(text_is(q, "SRC-SAME\n"), "the skipped file stays in the source: a copy empties nothing");
	CHECK(strstr(r.message, "已把「拷源」合并进这里的同名文件夹：复制了 1 项，跳过 1 项。") == r.message,
	      "the merge of the skipped pour says its own line: %s", r.message);
	file_browser_clipboard_clear(&b);
	rm_rf(twin);

	/* --- 替换 of the merge question: the old folder goes into the Trash
	 * whole, and the copy takes its name. --- */
	make_dir(twin, 0755);
	join(q, twin, "旧.txt");
	make_file(q, "OLD\n", 0644);
	join(q, twin, "nested");
	make_dir(q, 0755);
	join(q, twin, "nested/deep.txt");
	make_file(q, "DEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the source once more");
	CHECK(file_browser_select_single(&b, find_index(&b, "拷源")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "and to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_REPLACE, &r);
	expect_replaced(rc, &r, &b, twin, "替换 swaps the old folder out whole");
	join(q, twin, "同.txt");
	CHECK(text_is(q, "SRC-SAME\n"), "the copy sits at the name");
	join(q, twin, "旧.txt");
	CHECK(!exists(q), "with nothing of the old folder left beside it");
	join(q, trash, "拷源/旧.txt");
	CHECK(text_is(q, "OLD\n"), "the old folder waits whole in the Trash");
	join(q, trash, "拷源/nested/deep.txt");
	CHECK(text_is(q, "DEEP\n"), "its nested file with it");
	CHECK(exists(join(p, s.data, "Trash/info/拷源.trashinfo")), "with its record");
	join(q, srcdir, "拷源/同.txt");
	CHECK(text_is(q, "SRC-SAME\n"), "and the source stands as it was");
	rm_rf(join(p, trash, "拷源"));
	(void)unlink(join(p, s.data, "Trash/info/拷源.trashinfo"));
	file_browser_clipboard_clear(&b);
	rm_rf(twin);

	/* --- A copy pasted where it lies duplicates itself, no questions. --- */
	join(q, s.work, "自.txt");
	make_file(q, "SELF\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "the listing sees the file");
	CHECK(file_browser_select_single(&b, find_index(&b, "自.txt")) == 0, "select it");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it where it lies");
	CHECK_I(file_browser_paste_conflicts(&b, NULL), 0, "the self-pair is no conflict");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "自 (2).txt"), "the paste makes a copy under a fresh name");
	join(q, s.work, "自 (2).txt");
	CHECK(text_is(q, "SELF\n"), "the duplicate holds the content");
	join(q, s.work, "自.txt");
	CHECK(text_is(q, "SELF\n"), "and the original stands as it was");
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash took nothing");
	(void)unlink(join(p, s.work, "自 (2).txt"));

	/* --- A multi-select pasted where it lies: every entry meets its own
	 * self, so none of them asks and each one renames itself. --- */
	join(dst, s.work, "双");
	make_dir(dst, 0755);
	make_file(join(p, dst, "甲.txt"), "A\n", 0644);
	make_file(join(p, dst, "乙.txt"), "B\n", 0644);
	CHECK(file_browser_navigate(&b, dst) == 0, "open the folder of the two");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy both where they lie");
	CHECK_I(file_browser_paste_conflicts(&b, NULL), 0, "no conflict: both pairs are the entries' own selves");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the paste succeeds");
	CHECK_I(r.succeeded, 2, "both arrived");
	join(q, dst, "甲 (2).txt");
	CHECK(text_is(q, "A\n"), "the first under a fresh name");
	join(q, dst, "乙 (2).txt");
	CHECK(text_is(q, "B\n"), "and the second");
	join(q, dst, "甲.txt");
	CHECK(text_is(q, "A\n"), "with the originals standing");
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash took nothing");
	(void)unlink(join(p, dst, "甲 (2).txt"));
	(void)unlink(join(p, dst, "乙 (2).txt"));
	file_browser_clipboard_clear(&b);

	/* --- The engine's range-add behind Ctrl+Shift+click. --- */
	build_tree(join(p, s.work, "选树"));
	for (int i = 1; i <= 8; ++i) {
		snprintf(name, sizeof(name), "f%02d.txt", i);
		make_file(join(p, join(q, s.work, "选树"), name), "x\n", 0644);
	}
	CHECK(file_browser_navigate(&b, join(q, s.work, "选树")) == 0, "open the tree of eight files");
	CHECK(file_browser_select_single(&b, 2) == 0, "select f03: the anchor");
	CHECK(file_browser_select_range_add(&b, 5) == 0, "Ctrl+Shift at f06 adds the range 3..6");
	CHECK_I(file_browser_selected_count(&b), 4, "four entries selected");
	CHECK(file_browser_is_selected(&b, 2) && file_browser_is_selected(&b, 3) &&
	      file_browser_is_selected(&b, 4) && file_browser_is_selected(&b, 5), "and they are 03 to 06");
	CHECK(file_browser_select_range_add(&b, 0) == 0, "Ctrl+Shift at f01 extends the range to it");
	CHECK_I(file_browser_selected_count(&b), 6, "the range 1..6, the anchor having kept its place");
	CHECK(file_browser_is_selected(&b, 0) && file_browser_is_selected(&b, 2) && file_browser_is_selected(&b, 5),
	      "both ends and the anchor in");
	CHECK(file_browser_select_toggle(&b, 7) == 0, "a Ctrl+click toggles f08");
	CHECK_I(file_browser_selected_count(&b), 7, "seven selected");
	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, 4) == 0, "an anchor at f05");
	CHECK(file_browser_select_range_add(&b, 1) == 0, "and Ctrl+Shift at f02 runs backwards");
	CHECK_I(file_browser_selected_count(&b), 4, "the range 2..5 alone");
	CHECK(file_browser_is_selected(&b, 1) && file_browser_is_selected(&b, 4), "ends in");

	file_browser_close(&b);
}
/* -------------------------------------------------------------------------
 * The round-2 review's cases for the merging copy: a folder landing on a
 * plain entry takes the answer the way a merging move does (跳过 leaves
 * both sides, 自动重命名 finds the folder a fresh name and the plain entry
 * keeps the name it had); a multi-entry paste continues in front of the
 * entry its question is about instead of copying the batch again; a name
 * that got taken between the pre-scan and the pour stops the pour for a
 * question instead of being replaced in silence; the staged copy of a
 * failed replace answers for its own hook; and a staged copy holding
 * read-only folders goes back down whole, its removal bits given back
 * first.
 * ------------------------------------------------------------------------- */
static void test_copy_merge_answers(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], srcdir[PATH_MAX], dst[PATH_MAX];
	char other[PATH_MAX];
	size_t debris;
	int rc;

	sandbox(&s, "21-copy-merge-answers");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the work directory");

	/* --- 跳过 on a folder over a plain entry: both sides stay. (The old
	 * code replaced whatever the answer said, the old entry going to the
	 * Trash.) --- */
	join(srcdir, s.dir, "盖源");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "盖");
	make_dir(dst, 0755);
	make_file(join(p, dst, "同.txt"), "SRC-SAME\n", 0644);
	make_file(join(p, dst, "新.txt"), "SRC-NEW\n", 0644);
	join(dst, s.work, "盖");
	make_file(dst, "PLAIN\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the covering source");
	CHECK(file_browser_select_single(&b, find_index(&b, "盖")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "盖", "the copy stops in front of the folder over the plain entry");
	CHECK_I(r.ask_dst_is_dir, 0, "and says a plain entry holds the name");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.ok, 1, "and it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK_I(r.succeeded, 0, "and nothing was copied");
	CHECK(text_is(dst, "PLAIN\n"), "跳过 left the plain entry the name");
	CHECK(text_is(join(p, srcdir, "盖/同.txt"), "SRC-SAME\n"), "the folder stayed in the source");
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash took nothing");
	CHECK_I(debris_count(join(p, s.work, "no-such"), s.work), 0, "with no temporary names behind");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- 自动重命名 on the same pair: the plain entry keeps its name, the
	 * folder finds a fresh one beside it, nothing is replaced. --- */
	join(srcdir, s.dir, "盖2源");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "盖2");
	make_dir(dst, 0755);
	make_file(join(p, dst, "同.txt"), "SRC-SAME\n", 0644);
	join(dst, s.work, "盖2");
	make_file(dst, "PLAIN2\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the source again");
	CHECK(file_browser_select_single(&b, find_index(&b, "盖2")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "盖2", "the question again, over the second plain entry");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	CHECK_I(r.ok, 1, "and it is a success");
	CHECK_I(r.succeeded, 1, "the folder arrived under a fresh name");
	CHECK_I(r.skipped, 0, "and nothing was skipped");
	CHECK(text_is(dst, "PLAIN2\n"), "自动重命名 left the plain entry the name");
	join(other, s.work, "盖2 (2)");
	CHECK(is_dir(other), "the folder took the fresh name");
	CHECK(text_is(join(p, other, "同.txt"), "SRC-SAME\n"), "with the copy's content in it");
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash took nothing");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);
	rm_rf(other);

	/* --- B-2: the continuation of a two-entry merging copy starts in
	 * front of the entry its question is about. (The old code copied the
	 * batch again from the first entry: an 自动重命名 answer listed a
	 * fresh copy beside what the stopped pass had already copied.) aa
	 * holds no twin, bb's same-name file does; the listing orders aa
	 * first. --- */
	join(srcdir, s.dir, "multi-src");
	make_dir(srcdir, 0755);
	join(other, srcdir, "aa");
	make_dir(other, 0755);
	make_file(join(p, other, "x.txt"), "X\n", 0644);
	join(other, srcdir, "bb");
	make_dir(other, 0755);
	make_file(join(p, other, "y.txt"), "Y\n", 0644);
	join(dst, s.work, "bb");
	make_dir(dst, 0755);
	make_file(join(p, dst, "y.txt"), "DST-Y\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the two-folder source");
	CHECK(file_browser_select_single(&b, find_index(&b, "aa")) == 0, "select the folder without a twin");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "bb")) == 0, "and add the folder with one");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy both");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "bb/y.txt", "the paste stops at the same-name file inside bb");
	CHECK_I(r.succeeded, 1, "the entry without a twin was copied first");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	CHECK_I(r.ok, 1, "and it is a success");
	CHECK(text_is(join(p, s.work, "aa/x.txt"), "X\n"), "the folder without a twin is there once");
	CHECK(!exists(join(p, s.work, "aa/x (2).txt")), "and the continuation did not copy it again");
	CHECK(text_is(join(p, dst, "y.txt"), "DST-Y\n"), "the twin's file stands");
	CHECK(text_is(join(p, dst, "y (2).txt"), "Y\n"), "with the answer's fresh-named copy beside it");
	CHECK_I(file_browser_clipboard_count(&b), 2, "a copy keeps both entries on the clipboard");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- B-3: a name that got taken between the pre-scan and the pour
	 * stops the undecided pour for a question, the way a merging move's
	 * walk does, instead of being replaced in silence. The hook plants
	 * the twin the race would plant; against the old engine this test
	 * replaces it without asking, and ran red there. --- */
	join(srcdir, s.dir, "竞源");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "竞");
	make_dir(dst, 0755);
	make_file(join(p, dst, "a.txt"), "SRC-A\n", 0644);
	make_file(join(p, dst, "b.txt"), "SRC-B\n", 0644);
	join(dst, s.work, "竞");
	make_dir(dst, 0755);
	make_file(join(p, dst, "留.txt"), "KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the racing source");
	CHECK(file_browser_select_single(&b, find_index(&b, "竞")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	file_browser_test_arm_fault(FILE_TEST_FAULT_RACE_TWIN, 1);
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_RACE_TWIN, 0);
	CHECK_I(r.needs_decision, 1, "the undecided pour stops for the name that got taken");
	CHECK(r.path[0] != '\0' &&
	      (strstr(r.path, "竞/a.txt") != NULL || strstr(r.path, "竞/b.txt") != NULL),
	      "the ask names the pair that got taken: %s", r.path);
	join(q, dst, "a.txt");
	join(other, dst, "b.txt");
	if (strstr(r.path, "竞/a.txt") != NULL) {
		CHECK(text_is(q, "RACE\n"), "the planted twin was not replaced");
		CHECK(!exists(other), "and the pour took its own first copy back down");
	} else {
		CHECK(text_is(other, "RACE\n"), "the planted twin was not replaced");
		CHECK(!exists(q), "and the pour took its own first copy back down");
	}
	CHECK(text_is(join(p, dst, "留.txt"), "KEEP\n"), "what the destination alone had stays");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.ok, 1, "and it is a success");
	CHECK_I(r.skipped, 1, "the raced pair skipped");
	CHECK_I(r.succeeded, 1, "and the other entry poured in");
	if (strstr(r.path, "竞/a.txt") != NULL) {
		CHECK(text_is(q, "RACE\n"), "跳过 left the planted twin alone");
		CHECK(text_is(other, "SRC-B\n"), "and the other entry poured in");
	} else {
		CHECK(text_is(other, "RACE\n"), "跳过 left the planted twin alone");
		CHECK(text_is(q, "SRC-A\n"), "and the other entry poured in");
	}
	CHECK(text_is(join(p, srcdir, "竞/a.txt"), "SRC-A\n"), "the source stands whole");
	CHECK(text_is(join(p, srcdir, "竞/b.txt"), "SRC-B\n"), "and the source stands whole");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- I-1: the staged copy answers for its own hook: the step fails,
	 * the plain entry keeps the name, the source stands, and the fresh
	 * name goes back down. --- */
	join(srcdir, s.dir, "stage-src");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "stage");
	make_dir(dst, 0755);
	make_file(join(p, dst, "a.txt"), "SRC-A\n", 0644);
	join(dst, s.work, "stage");
	make_file(dst, "PLAIN\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the staged source");
	CHECK(file_browser_select_single(&b, find_index(&b, "stage")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	file_browser_test_arm_fault(FILE_TEST_FAULT_STAGE, 1);
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_REPLACE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_STAGE, 0);
	CHECK(rc == -1 && !r.ok && r.failed == 1, "the failed stage is a failure (rc %d)", rc);
	CHECK(text_is(dst, "PLAIN\n"), "the plain entry keeps the name");
	CHECK(text_is(join(p, srcdir, "stage/a.txt"), "SRC-A\n"), "the source stands whole");
	CHECK_I(debris_count(join(p, s.work, "no-such"), s.work), 0, "and the staged name went back down");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- A-1: the staged copy of a failed landing holds a read-only
	 * folder; taking it back down gives every folder its removal bits
	 * first, so nothing is left behind and the user's own bits are
	 * untouched. (The old removal died on the read-only folder and left
	 * the tree behind; this test ran red there.) --- */
	join(srcdir, s.dir, "lock-src");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "lock");
	make_dir(dst, 0755);
	make_dir(join(p, dst, "锁"), 0755);
	make_file(join(p, dst, "锁/inner.txt"), "IN\n", 0644);
	make_file(join(p, dst, "ok.txt"), "OK\n", 0644);
	join(q, dst, "锁");
	if (chmod(q, 0500) != 0)
		die("cannot make the locked folder read-only: %s", strerror(errno));
	join(dst, s.work, "lock");
	make_file(dst, "OLD\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the locked source");
	CHECK(file_browser_select_single(&b, find_index(&b, "lock")) == 0, "select the folder");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_REPLACE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	CHECK(rc == -1 && !r.ok, "the failed landing is a failure");
	CHECK(text_is(dst, "OLD\n"), "the old plain entry was put back");
	CHECK(text_is(join(p, srcdir, "lock/ok.txt"), "OK\n"), "the source stands whole");
	CHECK(text_is(join(p, srcdir, "lock/锁/inner.txt"), "IN\n"), "with its locked folder whole");
	debris = debris_count(join(p, s.work, "no-such"), s.work);
	CHECK_I(debris, 0, "and the staged copy went back down, read-only folder and all");
	if (debris != 0) {
		/* the red run leaves the tree behind; give it its bits and
		 * clear it, so the sandbox can go away */
		struct name_list l;

		list_dir(s.work, &l);
		for (size_t i = 0; i < l.count; ++i) {
			char deep[PATH_MAX], deeplock[PATH_MAX];

			if (strncmp(l.items[i], ".aik-dir-", 9) != 0)
				continue;
			join(deep, s.work, l.items[i]);
			join(deeplock, deep, "锁");
			(void)chmod(deep, 0700);
			(void)chmod(deeplock, 0700);
			rm_rf(deep);
		}
		free_names(&l);
	}
	if (chmod(join(p, srcdir, "lock/锁"), 0755) != 0)
		die("cannot restore the locked folder: %s", strerror(errno));
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	file_browser_close(&b);
}



/* -------------------------------------------------------------------------
 * The pairs a merging move meets besides folder-with-folder: a clipboard
 * folder over a plain file of the destination, and a file of the source
 * over a folder of the destination. The answer the window brings back
 * decides the first — 跳过 leaves both sides, 自动重命名 finds the folder
 * a fresh name, 替换 puts the folder where the file was — and no answer
 * ever replaces the second: the folder and what it holds stay, the file
 * stays in the source, and the result says why.
 * ------------------------------------------------------------------------- */

static void test_merge_pairs(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], dst[PATH_MAX], srcdir[PATH_MAX];
	size_t moved_before;
	int rc;

	sandbox(&s, "16-merge-pairs");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	disarm_faults();

	/* --- Two clipboard folders, the twins a folder (A) and a file (B):
	 * the first paste stops inside A, and the answer decides B's pair
	 * exactly as it decides the file A holds. --- */
	join(srcdir, s.dir, "m-src");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(p, dst, "a.txt");
	make_file(p, "SRC-A\n", 0644);
	join(p, dst, "same.txt");
	make_file(p, "SRC-SAME\n", 0644);
	join(dst, srcdir, "B");
	make_dir(dst, 0755);
	join(p, dst, "b.txt");
	make_file(p, "SRC-B\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "same.txt");
	make_file(p, "DST-SAME\n", 0644);
	join(p, s.work, "B");
	make_file(p, "DST-B\n", 0644);

	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the source of the two folders");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut both folders");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/same.txt", "the first paste stops at A's same-name file");
	CHECK_I(r.ask_dst_is_dir, 0, "the pair asked about holds a file at the destination");
	CHECK_I(file_browser_clipboard_count(&b), 2, "both folders wait on the clipboard");
	join(q, srcdir, "A");
	CHECK_S(b.clipboard[0], q, "folder A waits first");
	join(q, srcdir, "B");
	CHECK_S(b.clipboard[1], q, "and folder B after it");
	join(p, s.work, "B");
	CHECK(text_is(p, "DST-B\n"), "the file B is not touched before an answer");
	join(p, s.work, "A/same.txt");
	CHECK(text_is(p, "DST-SAME\n"), "nor the pair that asked");
	join(p, srcdir, "A/same.txt");
	CHECK(text_is(p, "SRC-SAME\n"), "which stays in the source too");
	/* 取消 of the question is the window never calling again: what the
	 * walk moved before the ask stays moved, the clipboard keeps both
	 * folders for another paste, and the ask counted the whole source. */
	CHECK_I(r.succeeded + r.remaining, 2, "what moved and what stayed make the whole of A");
	moved_before = r.succeeded;
	CHECK_I(file_browser_clipboard_op(&b), FILE_CLIPBOARD_CUT, "the clipboard is still a move");

	/* The answer 跳过: the pair of B is left alone like the pair in A.
	 * How much moved here depends on which of A's files the first pass
	 * carried before the ask, so the two passes are counted together. */
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and not a failure");
	CHECK_I(r.succeeded + moved_before, 1, "a.txt is at the destination across the two passes");
	CHECK_I(r.skipped, 2, "both same-name pairs were skipped");
	CHECK_I(r.err_no, 0, "with no error left");
	/* W5: a merge that finished says its own line. A carried nothing in
	 * this pass (its pair was skipped without a why), so its line is the
	 * story the first entry's result carries. */
	CHECK(strstr(r.message, "已把「A」合并进这里的同名文件夹") != NULL,
	      "the merge of A says its own line: %s", r.message);
	CHECK_I(file_browser_clipboard_count(&b), 2, "both folders stay on the clipboard");
	join(p, s.work, "B");
	CHECK(text_is(p, "DST-B\n"), "the answer 跳过 leaves the file B as it is");
	CHECK(!is_dir(p), "and no folder took its place");
	join(p, srcdir, "B/b.txt");
	CHECK(text_is(p, "SRC-B\n"), "with the source's folder B staying where it was");
	join(p, s.work, "A/same.txt");
	CHECK(text_is(p, "DST-SAME\n"), "the answer skips A's file as before");
	join(p, srcdir, "A/same.txt");
	CHECK(text_is(p, "SRC-SAME\n"), "which stayed in the source");
	join(p, s.work, "A/a.txt");
	CHECK(text_is(p, "SRC-A\n"), "a.txt is at the destination whatever order the walk took");
	join(p, srcdir, "A/a.txt");
	CHECK(!exists(p), "and only there");
	check_no_temp_files(s.work, "the skipped pairs leave no temporary names");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(join(p, s.work, "A"));

	/* The answer 自动重命名: folder B arrives under a fresh name, the
	 * file B staying where it was. */
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(p, dst, "a.txt");
	make_file(p, "SRC-A\n", 0644);
	join(p, dst, "same.txt");
	make_file(p, "SRC-SAME\n", 0644);
	join(dst, srcdir, "B");
	make_dir(dst, 0755);
	join(p, dst, "b.txt");
	make_file(p, "SRC-B\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "same.txt");
	make_file(p, "DST-SAME\n", 0644);
	join(p, s.work, "B");
	make_file(p, "DST-B\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate back for the answer 自动重命名");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut both folders again");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/same.txt", "the first paste stops as before");
	moved_before = r.succeeded;
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.succeeded + moved_before, 3, "a.txt, A's file (renamed) and folder B (renamed) arrived");
	CHECK_I(r.skipped, 0, "with nothing skipped");
	CHECK_I(file_browser_clipboard_count(&b), 0, "with the clipboard empty");
	join(p, s.work, "B");
	CHECK(text_is(p, "DST-B\n") && !is_dir(p), "the answer 自动重命名 leaves the file B as it is");
	join(p, s.work, "B (2)/b.txt");
	CHECK(text_is(p, "SRC-B\n"), "folder B arrives under a fresh name");
	join(p, srcdir, "B");
	CHECK(!exists(p), "and leaves the source");
	join(p, s.work, "A/same.txt");
	CHECK(text_is(p, "DST-SAME\n"), "A's file at the name stays");
	join(p, s.work, "A/same (2).txt");
	CHECK(text_is(p, "SRC-SAME\n"), "with A's colliding file beside it under a new name");
	join(p, srcdir, "A");
	CHECK(!exists(p), "the source emptied and went");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(join(p, s.work, "A"));
	rm_rf(join(p, s.work, "B (2)"));

	/* The answer 替换: folder B takes the file's place. */
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(p, dst, "a.txt");
	make_file(p, "SRC-A\n", 0644);
	join(p, dst, "same.txt");
	make_file(p, "SRC-SAME\n", 0644);
	join(dst, srcdir, "B");
	make_dir(dst, 0755);
	join(p, dst, "b.txt");
	make_file(p, "SRC-B\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "same.txt");
	make_file(p, "DST-SAME\n", 0644);
	join(p, s.work, "B");
	make_file(p, "DST-B\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate back for the answer 替换");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut both folders once more");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/same.txt", "the first paste stops as before");
	moved_before = r.succeeded;
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the continuation with the answer 替换 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.succeeded + moved_before, 3, "a.txt, A's file and folder B all arrived");
	CHECK_I(r.skipped, 0, "with nothing skipped");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty afterwards");
	join(p, s.work, "B/b.txt");
	CHECK(text_is(p, "SRC-B\n"), "替换 put folder B where the file was");
	CHECK(is_dir(join(q, s.work, "B")), "which then is a folder");
	join(p, s.work, "A/same.txt");
	CHECK(text_is(p, "SRC-SAME\n"), "and replaced A's file as 替换 says");
	join(p, srcdir, "A");
	CHECK(!exists(p), "with both sources gone");
	/* W4: nothing of the two old entries was destroyed. The file A's
	 * same.txt replaced went into the Trash on the walk (said with a
	 * count, not `replaced`), and the file folder B replaced went there
	 * as a whole (counted in replaced). Both wait there with records. */
	CHECK_I(r.replaced, 1, "folder B's own replace counts, the walk's does not");
	/* W5: the finished merge says its own line -- what moved in and what
	 * was skipped. The count of the walk's replaces rides in the moved
	 * count, and the Trash holds the old entries all the same. */
	/* The paste carried two folders: A's line leads, and B's own word
	 * (its replace went to the Trash) rides after it, as every note of
	 * a multi-entry paste does. */
	CHECK(strstr(r.message, "已把「A」合并进这里的同名文件夹：移入 1 项，跳过 0 项。") == r.message,
	      "the finished merge of the first entry leads the message: %s", r.message);
	join(q, s.data, "Trash/files");
	CHECK(text_is(join(p, q, "same.txt"), "DST-SAME\n") && text_is(join(p, q, "B"), "DST-B\n"),
	      "the old same.txt and the old file B wait in the Trash");
	CHECK(exists(join(p, s.data, "Trash/info/same.txt.trashinfo")) &&
	      exists(join(p, s.data, "Trash/info/B.trashinfo")),
	      "each with its record");
	CHECK_I(file_browser_trash_count(&b), 2, "and the Trash holds just those two");
	rm_rf(join(p, q, "same.txt"));
	rm_rf(join(p, q, "B"));
	(void)unlink(join(p, s.data, "Trash/info/same.txt.trashinfo"));
	(void)unlink(join(p, s.data, "Trash/info/B.trashinfo"));

	/* --- In the walk: a file of the source meets a folder of the
	 * destination. 替换 here cannot replace either: the pair skips with
	 * a why the result carries for the window to show. --- */
	join(srcdir, s.dir, "m-file");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(p, dst, "x");
	make_file(p, "SRC-X\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(q, dst, "x");
	make_dir(q, 0755);
	join(p, q, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	join(p, dst, "other.txt");
	make_file(p, "OTHER\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the file-over-folder source");
	CHECK(file_browser_select_single(&b, find_index(&b, "A")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/x", "the walk stops at the file over the folder");
	CHECK_I(r.ask_dst_is_dir, 1, "and says the name at the destination is a folder's");
	CHECK_I(r.succeeded + r.remaining, 1, "the source holds the one entry");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the folder waits");
	join(p, s.work, "A/x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "nothing taken down before an answer");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the continuation with the answer 替换 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and not a failure");
	CHECK_I(r.succeeded, 0, "nothing arrived for the pair");
	CHECK_I(r.skipped, 1, "the file skipped instead");
	CHECK(strstr(r.message, "x") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says the pair was not replaced: %s", r.message);
	CHECK_I(file_browser_last_errno(&b), 0, "no error is left behind");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the folder stays on the clipboard");
	join(p, s.work, "A/x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "the destination's folder keeps its content");
	CHECK(is_dir(join(q, s.work, "A/x")), "the destination's x is still a folder");
	join(p, s.work, "A/other.txt");
	CHECK(text_is(p, "OTHER\n"), "what the destination alone had stays");
	join(p, srcdir, "A/x");
	CHECK(text_is(p, "SRC-X\n"), "the source's file stayed in the source");
	CHECK(is_dir(join(q, srcdir, "A")), "the source folder stands, not taken for emptied");
	check_no_temp_files(s.work, "the spared folder leaves no temporary names");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(join(p, s.work, "A"));

	/* --- In the walk: a folder of the source meets a file of the
	 * destination; the answers 跳过 and 自动重命名 decide it. --- */
	join(srcdir, s.dir, "m-fold");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(q, dst, "sub");
	make_dir(q, 0755);
	join(p, q, "inner.txt");
	make_file(p, "INNER\n", 0644);
	join(p, dst, "plain.txt");
	make_file(p, "PLAIN\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "sub");
	make_file(p, "DST-SUB\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the folder-over-file source");
	CHECK(file_browser_select_single(&b, find_index(&b, "A")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/sub", "the walk stops at the folder over the file");
	CHECK_I(r.ask_dst_is_dir, 0, "the name at the destination is a file's");
	CHECK_I(r.succeeded + r.remaining, 2, "in whatever order the walk took, the source holds both entries");
	join(p, s.work, "A/sub");
	CHECK(text_is(p, "DST-SUB\n"), "the file is not touched before an answer");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.skipped, 1, "the pair of sub is skipped");
	join(p, s.work, "A/sub");
	CHECK(text_is(p, "DST-SUB\n") && !is_dir(p), "the file sub stands as it was");
	join(p, srcdir, "A/sub/inner.txt");
	CHECK(text_is(p, "INNER\n"), "the source's folder stayed with its content");
	join(p, s.work, "A/plain.txt");
	CHECK(text_is(p, "PLAIN\n"), "plain.txt arrived");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the folder stays on the clipboard");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(join(p, s.work, "A"));

	/* The answer 自动重命名: the folder arrives under a fresh name and
	 * the emptied source goes. */
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(q, dst, "sub");
	make_dir(q, 0755);
	join(p, q, "inner.txt");
	make_file(p, "INNER\n", 0644);
	join(p, dst, "plain.txt");
	make_file(p, "PLAIN\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "sub");
	make_file(p, "DST-SUB\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate back for the answer 自动重命名");
	CHECK(file_browser_select_single(&b, find_index(&b, "A")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/sub", "the walk stops as before");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	join(p, s.work, "A/sub");
	CHECK(text_is(p, "DST-SUB\n") && !is_dir(p), "the file sub stands as it was");
	join(p, s.work, "A/sub (2)/inner.txt");
	CHECK(text_is(p, "INNER\n"), "the folder arrives under a fresh name");
	join(p, s.work, "A/plain.txt");
	CHECK(text_is(p, "PLAIN\n"), "with plain.txt beside it");
	join(p, srcdir, "A");
	CHECK(!exists(p), "the source emptied and went");
	CHECK_I(file_browser_clipboard_count(&b), 0, "with the clipboard empty");

	/* --- A clipboard of three mixed entries — folder, file, folder —
	 * stopped by the first one's question: the continuation moves the
	 * other two and keeps the asked one, and the clipboard ends with
	 * exactly the entry that has work left. --- */
	join(srcdir, s.dir, "m-mix");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "mA");
	make_dir(dst, 0755);
	join(p, dst, "a.txt");
	make_file(p, "SRC-A\n", 0644);
	join(p, dst, "same.txt");
	make_file(p, "SRC-SAME\n", 0644);
	join(p, srcdir, "mB.txt");
	make_file(p, "MIX-FILE\n", 0644);
	join(dst, srcdir, "mC");
	make_dir(dst, 0755);
	join(p, dst, "c.txt");
	make_file(p, "SRC-C\n", 0644);
	join(dst, s.work, "mA");
	make_dir(dst, 0755);
	join(p, dst, "same.txt");
	make_file(p, "DST-SAME\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the mixed source");
	file_browser_set_sort(&b, FILE_SORT_NAME, 0, 0);
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut all three");
	CHECK_I(file_browser_clipboard_count(&b), 3, "the clipboard holds the three entries");
	join(q, srcdir, "mA");
	CHECK_S(b.clipboard[0], q, "folder mA first");
	join(q, srcdir, "mB.txt");
	CHECK_S(b.clipboard[1], q, "then the file");
	join(q, srcdir, "mC");
	CHECK_S(b.clipboard[2], q, "then folder mC");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "mA/same.txt", "the paste stops inside mA");
	CHECK_I(r.succeeded + r.remaining, 2, "in whatever order the walk took, they make the whole of mA");
	CHECK_I(file_browser_clipboard_count(&b), 3, "all three entries wait, the question unanswered");
	moved_before = r.succeeded;
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	/* W5: the merge of mA finished (what the ask left moved, the pair
	 * skipped), and its own line rides where an empty message used to. */
	CHECK_I(rc, 0, "the continuation moves what the ask left and skips the pair");
	CHECK_I(r.ok, 1, "and it is a success");
	CHECK_I(r.failed, 0, "and not a failure");
	CHECK_I(r.succeeded, 3 - moved_before, "what the ask left moved");
	CHECK_I(r.skipped, 1, "and the pair was skipped as the answer said");
	CHECK_I(r.err_no, 0, "with no error left");
	CHECK(strstr(r.message, "已把「mA」合并进这里的同名文件夹") != NULL,
	      "the merge of mA says its own line: %s", r.message);
	CHECK_I(file_browser_last_errno(&b), 0, "with no error left behind");
	CHECK_S(file_browser_last_error_path(&b), "", "and no error path");
	CHECK_I(b.error, 0, "and no error on the browser");
	CHECK_I(file_browser_clipboard_count(&b), 1, "only the entry with work left stays");
	join(q, srcdir, "mA");
	CHECK_S(b.clipboard[0], q, "and that is folder mA");
	join(p, s.work, "mA/a.txt");
	CHECK(text_is(p, "SRC-A\n"), "a.txt is at the destination");
	join(p, s.work, "mA/same.txt");
	CHECK(text_is(p, "DST-SAME\n"), "with the pair skipped as the answer said");
	join(p, s.work, "mB.txt");
	CHECK(text_is(p, "MIX-FILE\n"), "the file moved");
	join(p, s.work, "mC/c.txt");
	CHECK(text_is(p, "SRC-C\n"), "and the last folder poured in");
	join(p, srcdir, "mA/same.txt");
	CHECK(text_is(p, "SRC-SAME\n"), "the skipped file stayed in the source");
	join(p, srcdir, "mC");
	CHECK(!exists(p), "the second folder left the source");
	join(p, srcdir, "mB.txt");
	CHECK(!exists(p), "so did the file");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * A plain file never replaces a folder, on every path and with whatever
 * answer was already given: a paste (copy and cut), the continuation of a
 * merging paste, a rename, a restore. With 自动重命名 the file finds a name
 * beside the folder — in the walk as at the top. What a walk that fails
 * halfway moved and what it left is counted all the same.
 * ------------------------------------------------------------------------- */

static void test_file_on_folder_rules(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], dst[PATH_MAX], srcdir[PATH_MAX];
	int rc;

	sandbox(&s, "17-file-on-folder");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	disarm_faults();

	/* --- A copy of a file onto a same-name folder, answered 替换. --- */
	join(srcdir, s.dir, "fr-copy");
	make_dir(srcdir, 0755);
	join(p, srcdir, "x");
	make_file(p, "SRC-X\n", 0644);
	join(dst, s.work, "x");
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	join(p, dst, "more.txt");
	make_file(p, "MORE\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the copy source");
	CHECK(file_browser_select_single(&b, find_index(&b, "x")) == 0, "select the file");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the copy onto the folder is not a failure");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived for the pair");
	CHECK_I(r.skipped, 1, "the entry counts as skipped");
	CHECK(strstr(r.message, "x") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	join(p, s.work, "x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "the folder keeps its content");
	join(p, s.work, "x/more.txt");
	CHECK(text_is(p, "MORE\n"), "with both of its files");
	join(p, srcdir, "x");
	CHECK(text_is(p, "SRC-X\n"), "the source of a copy stays");
	CHECK_I(file_browser_clipboard_count(&b), 1, "a copy keeps its clipboard");
	join(q, srcdir, "x");
	CHECK_S(b.clipboard[0], q, "still holding the copied file");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- The same paste as a cut: the entry stays on the clipboard. --- */
	join(srcdir, s.dir, "fr-cut");
	make_dir(srcdir, 0755);
	join(p, srcdir, "x");
	make_file(p, "SRC-X\n", 0644);
	join(dst, s.work, "x");
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the cut source");
	CHECK(file_browser_select_single(&b, find_index(&b, "x")) == 0, "select the file");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the cut onto the folder is not a failure");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the entry counts as skipped");
	CHECK(strstr(r.message, "x") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	join(p, s.work, "x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "the folder keeps its content");
	join(p, srcdir, "x");
	CHECK(text_is(p, "SRC-X\n"), "the skipped cut stays where it was");
	CHECK_I(file_browser_clipboard_count(&b), 1, "and on the clipboard");
	join(q, srcdir, "x");
	CHECK_S(b.clipboard[0], q, "under its own name");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- The continuation of a merging paste: the clipboard's file over
	 * the folder, answered 替换, is refused like a plain paste's, while
	 * the entry beside it moved all the same. --- */
	join(srcdir, s.dir, "fr-mix");
	make_dir(srcdir, 0755);
	join(p, srcdir, "x");
	make_file(p, "SRC-X\n", 0644);
	join(p, srcdir, "other.txt");
	make_file(p, "OTHER\n", 0644);
	join(dst, s.work, "x");
	make_dir(dst, 0755);
	join(p, dst, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the mixed source");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut both entries");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "x", "the paste stops at the file over the folder");
	CHECK_I(r.ask_dst_is_dir, 1, "and says a folder holds the name");
	CHECK_I(r.succeeded, 1, "the entry beside it moved first (the walk takes names in listing order)");
	CHECK_I(r.remaining, 1, "the asking file itself is what still waits");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the continuation with the answer 替换 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived for the pair");
	CHECK_I(r.skipped, 1, "it counts as skipped");
	CHECK(strstr(r.message, "x") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	join(p, s.work, "x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "the folder keeps its content");
	join(p, s.work, "other.txt");
	CHECK(text_is(p, "OTHER\n"), "the entry beside arrived");
	join(p, srcdir, "x");
	CHECK(text_is(p, "SRC-X\n"), "the refused file stayed in the source");
	CHECK_I(file_browser_clipboard_count(&b), 1, "and waits on the clipboard");
	file_browser_clipboard_clear(&b);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- 自动重命名 in the walk: the file arrives beside the folder and
	 * the emptied source goes. --- */
	join(srcdir, s.dir, "fr-ren");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(p, dst, "x");
	make_file(p, "SRC-X\n", 0644);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(q, dst, "x");
	make_dir(q, 0755);
	join(p, q, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	join(p, dst, "other.txt");
	make_file(p, "OTHER\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the walk's source");
	CHECK(file_browser_select_single(&b, find_index(&b, "A")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "A/x", "the walk stops at the file over the folder");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_AUTORENAME, &r);
	CHECK_I(rc, 0, "the continuation with the answer 自动重命名 succeeds");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	join(p, s.work, "A/x (2)");
	CHECK(text_is(p, "SRC-X\n"), "the file arrives under a name of its own");
	join(p, s.work, "A/x/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "with the folder keeping its content");
	join(p, s.work, "A/other.txt");
	CHECK(text_is(p, "OTHER\n"), "and the destination's other entries standing");
	join(p, srcdir, "A");
	CHECK(!exists(p), "the emptied source went");
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- A rename of a file onto a folder's name. --- */
	join(p, s.work, "file.txt");
	make_file(p, "FILE\n", 0644);
	join(q, s.work, "fold");
	make_dir(q, 0755);
	join(p, q, "keep.txt");
	make_file(p, "KEEP\n", 0644);
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the rename folder");
	CHECK_I(file_browser_name_exists(&b, "fold"), 1, "the window sees the name is taken");
	rc = file_browser_rename(&b, "file.txt", "fold", FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the rename onto the folder is not a failure");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing was renamed");
	CHECK_I(r.skipped, 1, "the rename counts as skipped");
	CHECK(strstr(r.message, "fold") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	join(p, s.work, "fold/keep.txt");
	CHECK(text_is(p, "KEEP\n"), "the folder keeps its content");
	join(p, s.work, "file.txt");
	CHECK(text_is(p, "FILE\n"), "and the file keeps its name");
	rm_rf(q);
	rm_rf(join(p, s.work, "file.txt"));

	/* --- A restore of a file whose place a folder took. --- */
	join(p, s.work, "back.txt");
	make_file(p, "BACK\n", 0644);
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate back for the restore");
	CHECK(file_browser_select_single(&b, find_index(&b, "back.txt")) == 0, "select the file");
	rc = file_browser_trash_selected(&b, &r);
	CHECK_I(rc, 0, "the file goes into the trash");
	join(p, s.work, "back.txt");
	CHECK(!exists(p), "gone from its place");
	join(q, s.work, "back.txt");
	make_dir(q, 0755);
	join(p, q, "keep.txt");
	make_file(p, "KEPT\n", 0644);
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "open the trash");
	CHECK_I(file_browser_restore_conflict(&b, "back.txt"), 1, "the place is taken again");
	CHECK_I(file_browser_restore_file_on_folder(&b, "back.txt"), 1,
		"and it is a folder sitting there");
	rc = file_browser_restore_entry(&b, "back.txt", FILE_CONFLICT_OVERWRITE, &r);
	CHECK_I(rc, 0, "the restore onto the folder is not a failure");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing was restored");
	CHECK_I(r.skipped, 1, "the restore counts as skipped");
	CHECK(strstr(r.message, "back.txt") != NULL && strstr(r.message, "文件夹") != NULL,
	      "the result says why: %s", r.message);
	join(p, s.work, "back.txt/keep.txt");
	CHECK(text_is(p, "KEPT\n"), "the folder keeps its content");
	{
		char files[PATH_MAX], info[PATH_MAX], cmd[PATH_MAX * 2];
		int dumped;

		if (file_browser_trash_dir(&b, files, info) == 0) {
			snprintf(cmd, sizeof(cmd), "for f in '%s'/*.trashinfo; do echo \"$f\"; cat \"$f\" >&2; done >&2",
				 info);
			dumped = system(cmd);
			fprintf(stderr, "trash files dir: %s (rc %d)\n", files, dumped);
		}
	}
	CHECK_I(file_browser_trash_count(&b), 1, "the entry waits in the trash");

	/* --- The walk asks about the listing's first name of the layer, not
	 * the directory order's whim. --- */
	join(srcdir, s.dir, "fr-order");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "twin");
	make_dir(dst, 0755);
	for (int n = 5; n >= 1; --n) {
		char name[32];

		snprintf(name, sizeof(name), "%d.txt", n);
		join(p, dst, name);
		make_file(p, "SRC\n", 0644);
		join(q, s.work, "twin");
		make_dir(q, 0755);
		join(p, q, name);
		make_file(p, "DST\n", 0644);
	}
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the ordered source");
	CHECK(file_browser_select_single(&b, find_index(&b, "twin")) == 0, "select the folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	expect_ask(rc, &r, &b, "twin/1.txt", "the walk asks the listing's first name");
	CHECK_I(r.ask_dst_is_dir, 0, "which holds a file there");
	rc = file_browser_clipboard_paste_merge(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the continuation with the answer 跳过 succeeds");
	CHECK_I(r.skipped, 5, "every pair skipped");
	CHECK_I(r.succeeded, 0, "and nothing moved");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the folder stays on the clipboard");
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- An empty folder merges into its twin and says there was nothing
	 * to carry, instead of calling every entry skipped. --- */
	join(srcdir, s.dir, "fr-empty");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "A");
	make_dir(dst, 0755);
	join(dst, s.work, "A");
	make_dir(dst, 0755);
	join(p, dst, "there.txt");
	make_file(p, "THERE\n", 0644);
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the empty source");
	CHECK(file_browser_select_single(&b, find_index(&b, "A")) == 0, "select the empty folder");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	CHECK_I(rc, 0, "the merge is done");
	CHECK_I(r.needs_decision, 0, "and did not ask");
	CHECK_I(r.failed, 0, "and did not fail");
	join(p, srcdir, "A");
	CHECK(!exists(p), "the emptied source is gone");
	join(p, s.work, "A/there.txt");
	CHECK(text_is(p, "THERE\n"), "what the destination had is untouched");
	CHECK_I(file_browser_clipboard_count(&b), 0, "the clipboard is empty");
	CHECK(r.message[0] != '\0', "the result says there was nothing to carry: %s", r.message);
	CHECK(strstr(r.message, "A") != NULL, "naming the folder: %s", r.message);
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- A walk that fails halfway counts what moved and what stayed.
	 * The layer's names come in listing order, so the folder Q (before
	 * a.txt) fails first and a.txt waits behind it. --- */
	join(srcdir, s.dir, "fr-partial");
	make_dir(srcdir, 0755);
	join(dst, srcdir, "P");
	make_dir(dst, 0755);
	join(p, dst, "a.txt");
	make_file(p, "SRC-A\n", 0644);
	join(q, dst, "Q");
	make_dir(q, 0755);
	join(p, q, "leaf.txt");
	make_file(p, "SRC-LEAF\n", 0644);
	join(dst, s.work, "P");
	make_dir(dst, 0755);
	join(q, dst, "Q");
	make_dir(q, 0755);
	join(p, q, "old.txt");
	make_file(p, "OLD\n", 0644);
	join(q, s.work, "P/Q");
	if (chmod(q, 0500) != 0)
		die("cannot make Q refuse writes: %s", strerror(errno));
	CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the failing source");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut P");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_MERGE, &r);
	CHECK_I(rc, -1, "it is a failure, not a question");
	CHECK_I(r.needs_decision, 0, "and not a question");
	CHECK_I(r.failed, 1, "one entry failed");
	CHECK_I(r.err_no, EACCES, "the reason is the permission");
	CHECK(strstr(r.path, "leaf.txt") != NULL, "the failing entry is named: %s", r.path);
	CHECK_I(r.succeeded, 0, "nothing moved before the failing folder");
	CHECK_I(r.remaining, 2, "what stays is counted (a.txt and the folder Q)");
	CHECK_I(file_browser_clipboard_count(&b), 1, "the entry that failed stays on the clipboard");
	join(q, s.work, "P/Q");
	if (chmod(q, 0755) != 0)
		die("cannot let Q be taken apart again: %s", strerror(errno));
	join(p, q, "old.txt");
	CHECK(text_is(p, "OLD\n"), "the folder that refused is untouched");
	join(p, srcdir, "P/Q/leaf.txt");
	CHECK(text_is(p, "SRC-LEAF\n"), "what could not move stays in the source");
	rm_rf(srcdir);
	rm_rf(dst);

	/* --- Across filesystems the refusal travels with the paste. --- */
	if (cross_dir[0]) {
		join(dst, cross_dir, "x");
		make_dir(dst, 0755);
		join(p, dst, "keep.txt");
		make_file(p, "KEEP\n", 0644);
		join(srcdir, s.dir, "fr-cross");
		make_dir(srcdir, 0755);
		join(p, srcdir, "x");
		make_file(p, "SRC-X\n", 0644);
		CHECK(file_browser_navigate(&b, srcdir) == 0, "navigate to the cross source");
		CHECK(file_browser_select_single(&b, find_index(&b, "x")) == 0, "select the file");
		CHECK(file_browser_clipboard_cut(&b) == 0, "cut it");
		CHECK(file_browser_navigate(&b, cross_dir) == 0, "navigate to the other filesystem");
		rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_OVERWRITE, &r);
		CHECK_I(r.skipped, 1, "the entry counts as skipped");
		CHECK(strstr(r.message, "文件夹") != NULL, "the result says why: %s", r.message);
		join(p, dst, "keep.txt");
		CHECK(text_is(p, "KEEP\n"), "the folder keeps its content there too");
		join(p, srcdir, "x");
		CHECK(text_is(p, "SRC-X\n"), "and the file stayed at home");
		CHECK_I(file_browser_clipboard_count(&b), 1, "on the clipboard as well");
		rm_rf(dst);
		rm_rf(srcdir);
	} else {
		++g_skip;
		puts("SKIP the cross-filesystem file-over-folder cases: no second filesystem available");
	}

	file_browser_close(&b);
}
/* -------------------------------------------------------------------------
 * 「替换 / 覆盖」把旧项送进回收站：新项落名之前，旧项已带着记录进了
 * 回收站（可「还原」）；回收站拒收则整对按跳过计（结果里说明原因）；
 * 新项落名失败则把旧项放回原地，按失败计。同一文件系统与跨文件系统
 * 都一样。
 * ------------------------------------------------------------------------- */

static void test_replace_into_trash(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], srcdir[PATH_MAX], target[PATH_MAX], linkname[PATH_MAX];
	char xdst[PATH_MAX], xsrc[PATH_MAX], buf[PATH_MAX];
	char files[PATH_MAX], info[PATH_MAX];
	struct stat st;
	ssize_t n;
	time_t lo, hi;
	int rc;

	sandbox(&s, "15-replace-trash");
	join(srcdir, s.dir, "src");
	make_dir(srcdir, 0755);
	CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	disarm_faults();

	/* --- 同盘：目录替换同名文件。旧文件带着记录进回收站，新目录落到
	 * 名下；从回收站还原时名字被占着就按既有规则跳过，目录让开之后
	 * 旧文件能真的还原回来。 --- */
	join(q, srcdir, "odir");
	join(p, q, "f.txt");
	join(xdst, s.work, "odir");
	make_dir(q, 0755);
	make_file(p, "S\n", 0644);
	make_file(xdst, "OLD\n", 0644);
	lo = time(NULL);
	rc = file_browser_move_path(&b, q, s.work, FILE_CONFLICT_OVERWRITE, &r);
	hi = time(NULL);
	expect_replaced(rc, &r, &b, xdst, "a directory replaces a file, the file into the Trash");
	CHECK(is_dir(xdst), "the name is a folder now");
	join(p, xdst, "f.txt");
	CHECK(text_is(p, "S\n"), "with its content");
	CHECK_I(file_browser_trash_count(&b), 1, "the old file waits in the Trash");
	check_trashed(&b, info, "odir", xdst, lo, hi, "the old file's record");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "open the Trash");
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_SKIP, &r);
	CHECK_I(rc, 0, "the restore onto the taken name is not a failure");
	CHECK_I(r.skipped, 1, "the record's place is held: the restore skips");
	CHECK(is_dir(xdst), "the new directory stands untouched");
	CHECK_I(file_browser_trash_count(&b), 1, "the old file waits in the Trash still");
	rm_rf(xdst);
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, xdst, "with the folder gone the restore fills the place");
	CHECK(text_is(xdst, "OLD\n"), "the old file is really back");
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash is empty again");

	/* --- 新项落名失败（注入 PLACE 故障）：旧项从回收站放回原地，
	 * 整个按失败计。 --- */
	make_dir(q, 0755);
	join(p, q, "f.txt");
	make_file(p, "S\n", 0644);
	make_file(xdst, "OLD\n", 0644);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_move_path(&b, q, s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	expect_fail(rc, &r, &b, EIO, xdst, "the rename onto the name can fail");
	CHECK(text_is(xdst, "OLD\n"), "the old file was put back at its name");
	CHECK_I(file_browser_trash_count(&b), 0, "and it is not in the Trash any more");
	join(p, q, "f.txt");
	CHECK(text_is(p, "S\n"), "the source stands whole");
	rm_rf(q);
	rm_rf(xdst);

	/* --- 回收站拒收（回收站目录不可写）：整对按跳过计，双方原地
	 * 不动，结果说明原因。 --- */
	make_dir(q, 0755);
	make_file(p, "S\n", 0644);
	make_file(xdst, "OLD\n", 0644);
	if (chmod(files, 0500) != 0)
		die("cannot make the Trash refuse writes: %s", strerror(errno));
	rc = file_browser_move_path(&b, q, s.work, FILE_CONFLICT_OVERWRITE, &r);
	if (chmod(files, 0755) != 0)
		die("cannot let the Trash take entries again: %s", strerror(errno));
	CHECK_I(rc, 0, "the refused replace is not a failure");
	CHECK_I(r.ok, 1, "it is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK(strstr(r.message, "回收站") != NULL && strstr(r.message, "没有替换") != NULL,
	      "the result says why: %s", r.message);
	CHECK(text_is(xdst, "OLD\n"), "the old file stands as it was");
	CHECK(!is_dir(xdst), "still the old file, not a folder");
	join(p, q, "f.txt");
	CHECK(text_is(p, "S\n"), "and the source stands whole");
	rm_rf(q);
	rm_rf(xdst);

	/* --- 通过改名替换：文件夹换掉同名文件，旧文件进回收站。 --- */
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	join(q, s.work, "rdir");
	make_dir(q, 0755);
	join(p, q, "c.txt");
	make_file(p, "C\n", 0644);
	join(xdst, s.work, "rfile");
	make_file(xdst, "R\n", 0644);
	rc = file_browser_rename(&b, "rdir", "rfile", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, xdst, "a rename of a folder over a file");
	CHECK(is_dir(xdst), "the name is a folder");
	join(p, xdst, "c.txt");
	CHECK(text_is(p, "C\n"), "with its content");
	CHECK_I(file_browser_trash_count(&b), 1, "the renamed-over file waits in the Trash");
	check_trashed(&b, info, "rfile", xdst, lo - 30, hi + 30, "the renamed-over file's record");
	rm_rf(q);
	rm_rf(xdst);
	rm_rf(join(p, files, "rfile"));

	/* --- 跨文件系统：同样的去处（旧项可能要复制着进回收站）。 --- */
	if (cross_dir[0]) {
		join(xdst, cross_dir, "xodir");
		for (int round = 0; round < 3; ++round) {
			join(xsrc, srcdir, "xodir");
			rm_rf(xsrc);
			make_dir(xsrc, 0755);
			join(p, xsrc, "fx.txt");
			make_file(p, "X\n", 0644);
			rm_rf(xdst);
			make_file(xdst, "OLD\n", 0644);
			if (round == 0) {
				lo = time(NULL);
				rc = file_browser_move_path(&b, xsrc, cross_dir,
							    FILE_CONFLICT_OVERWRITE, &r);
				hi = time(NULL);
				expect_replaced(rc, &r, &b, xdst,
						"a directory takes a cross file's name, the file into the Trash");
				CHECK(is_dir(xdst), "the cross name is a folder");
				join(p, xdst, "fx.txt");
				CHECK(text_is(p, "X\n"), "with its content");
				CHECK_I(file_browser_trash_count(&b), 1, "the old cross file waits in the Trash");
				check_trashed(&b, info, "xodir", xdst, lo, hi, "the cross record");
				rm_rf(xdst);
				rm_rf(join(p, files, "xodir"));
				continue;
			}
			if (round == 1) {
				/* 新项落名失败：旧项从回收站放回原地（跨着
				 * 文件系统放回，一样整）。 */
				file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
				rc = file_browser_move_path(&b, xsrc, cross_dir,
							    FILE_CONFLICT_OVERWRITE, &r);
				file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
				expect_fail(rc, &r, &b, EIO, xdst,
					    "the cross rename onto the name can fail");
				CHECK(text_is(xdst, "OLD\n"), "the old cross file was put back");
				CHECK_I(file_browser_trash_count(&b), 0, "the Trash is empty again");
				join(p, xsrc, "fx.txt");
				CHECK(text_is(p, "X\n"), "the source stands whole");
				rm_rf(xdst);
				continue;
			}
			/* 回收站拒收：整对跳过。 */
			if (chmod(files, 0500) != 0)
				die("cannot make the Trash refuse writes: %s", strerror(errno));
			rc = file_browser_move_path(&b, xsrc, cross_dir,
						    FILE_CONFLICT_OVERWRITE, &r);
			if (chmod(files, 0755) != 0)
				die("cannot let the Trash take entries again: %s", strerror(errno));
			CHECK_I(rc, 0, "the refused cross replace is not a failure");
			CHECK_I(r.skipped, 1, "the pair counts as skipped");
			CHECK(strstr(r.message, "没有替换") != NULL, "the result says why: %s", r.message);
			CHECK(text_is(xdst, "OLD\n"), "the old cross file stands as it was");
			join(p, xsrc, "fx.txt");
			CHECK(text_is(p, "X\n"), "and the source stands whole");
		}
		rm_rf(xdst);

		/* --- 旧目标取不下来（里面有个上了锁的子文件夹），但回收站就在
		 * 目标自己的文件系统上：旧树照样一次 rename 整棵进回收站，只有
		 * 新内容跨文件系统过来。 --- */
		join(xsrc, cross_dir, "xlock");
		rm_rf(xsrc);
		make_dir(xsrc, 0755);
		make_file(join(p, xsrc, "in.txt"), "IN\n", 0644);
		join(xdst, s.work, "xlock");
		rm_rf(xdst);
		make_dir(xdst, 0755);
		make_dir(join(p, xdst, "locked"), 0755);
		make_file(join(p, join(q, xdst, "locked"), "b.txt"), "B\n", 0644);
		make_file(join(p, xdst, "keep.txt"), "KEEP\n", 0644);
		join(q, xdst, "locked");
		if (chmod(q, 0000) != 0)
			die("cannot make the locked subfolder unreadable: %s", strerror(errno));
		rc = file_browser_move_path(&b, xsrc, s.work, FILE_CONFLICT_OVERWRITE, &r);
		join(q, files, "xlock/locked");
		if (chmod(q, 0755) != 0)
			die("cannot make the locked subfolder readable again: %s", strerror(errno));
		CHECK(rc == 0 && r.ok == 1 && r.failed == 0 && r.skipped == 0 && r.replaced == 1,
		      "a cross-filesystem move onto a tree that cannot be emptied replaces it (rc %d): %s",
		      rc, r.message);
		CHECK(!exists(xsrc) && text_is(join(p, xdst, "in.txt"), "IN\n") &&
		      !exists(join(p, xdst, "keep.txt")),
		      "the new content sits at the name and the source is gone");
		join(q, files, "xlock");
		CHECK(text_is(join(p, q, "keep.txt"), "KEEP\n") && text_is(join(p, q, "locked/b.txt"), "B\n"),
		      "the old tree waits whole in the Trash, locked subfolder and all");
		CHECK(exists(join(p, info, "xlock.trashinfo")), "with its record");
		CHECK_I(file_browser_trash_count(&b), 1, "and it is all the Trash holds");
		rm_rf(q);
		(void)unlink(join(p, info, "xlock.trashinfo"));

		/* --- 在另一个文件系统里改名盖住一棵取不下来的树：回收站在别的
		 * 文件系统上，旧树得先复制进回收站、再在原地取下来——取不下来，
		 * 所以动任何东西之前就拒绝，errno 和路径指着上锁的子文件夹。 --- */
		join(xdst, cross_dir, "rn_new");
		rm_rf(xdst);
		make_dir(xdst, 0755);
		make_file(join(p, xdst, "in.txt"), "IN\n", 0644);
		join(xsrc, cross_dir, "rn_old");
		rm_rf(xsrc);
		make_dir(xsrc, 0755);
		make_dir(join(p, xsrc, "locked"), 0755);
		make_file(join(p, join(q, xsrc, "locked"), "b.txt"), "B\n", 0644);
		make_file(join(p, xsrc, "keep.txt"), "KEEP\n", 0644);
		join(q, xsrc, "locked");
		if (chmod(q, 0000) != 0)
			die("cannot make the cross locked subfolder unreadable: %s", strerror(errno));
		CHECK(file_browser_navigate(&b, cross_dir) == 0, "navigate to the other filesystem");
		rc = file_browser_rename(&b, "rn_new", "rn_old", FILE_CONFLICT_OVERWRITE, &r);
		expect_skipped_by_trash(rc, &r, &b, EACCES, xsrc,
					"a rename onto a tree that cannot be emptied, the Trash on another filesystem");
		CHECK(text_is(join(p, xdst, "in.txt"), "IN\n") && exists(join(p, xsrc, "keep.txt")),
		      "the source and the old target both stand where they were");
		if (chmod(q, 0755) != 0)
			die("cannot make the cross locked subfolder readable again: %s", strerror(errno));
		rc = file_browser_rename(&b, "rn_new", "rn_old", FILE_CONFLICT_OVERWRITE, &r);
		expect_replaced(rc, &r, &b, xsrc, "the same rename once the old target can be taken down");
		CHECK(text_is(join(p, xsrc, "in.txt"), "IN\n") && !exists(join(p, xsrc, "keep.txt")),
		      "the renamed folder holds the name");
		join(q, files, "rn_old");
		CHECK(text_is(join(p, q, "keep.txt"), "KEEP\n") && text_is(join(p, q, "locked/b.txt"), "B\n"),
		      "the old tree waits whole in the Trash, copied over from the other filesystem");
		CHECK(exists(join(p, info, "rn_old.trashinfo")), "with its record");
		CHECK_I(file_browser_trash_count(&b), 1, "and it is all the Trash holds");
		rm_rf(q);
		(void)unlink(join(p, info, "rn_old.trashinfo"));
		/* --- W5: 同盘移动（源与目的地都在另一个文件系统上、回收站在
		 * 这边）盖住一棵取不下来的树：前置检查拒收，按跳过计，双方
		 * 原地不动。 --- */
		join(xsrc, cross_dir, "sd_src");
		rm_rf(xsrc);
		make_dir(xsrc, 0755);
		make_dir(join(p, xsrc, "sd_new"), 0755);
		make_file(join(p, join(q, xsrc, "sd_new"), "in.txt"), "IN\n", 0644);
		join(xdst, cross_dir, "sd_new");
		rm_rf(xdst);
		make_dir(xdst, 0755);
		make_file(join(p, xdst, "keep.txt"), "KEEP\n", 0644);
		make_dir(join(p, xdst, "locked"), 0755);
		make_file(join(p, join(q, xdst, "locked"), "b.txt"), "B\n", 0644);
		join(q, xdst, "locked");
		if (chmod(q, 0000) != 0)
			die("cannot make the same-disk locked subfolder unreadable: %s", strerror(errno));
		CHECK(file_browser_navigate(&b, xsrc) == 0, "navigate to the same-disk source");
		rc = file_browser_move_path(&b, "sd_new", cross_dir, FILE_CONFLICT_OVERWRITE, &r);
		expect_skipped_by_trash(rc, &r, &b, EACCES, q,
					"a same-disk move onto a tree that cannot be emptied, the Trash on another filesystem");
		CHECK(text_is(join(p, xdst, "keep.txt"), "KEEP\n") && text_is(join(p, join(q, xsrc, "sd_new"), "in.txt"), "IN\n"),
		      "the old target and the source both stand where they were");
		check_no_temp_files(cross_dir, "temporary names left behind on the other filesystem");
		if (chmod(q, 0755) != 0)
			die("cannot restore the same-disk locked subfolder: %s", strerror(errno));
		rm_rf(xsrc);
		rm_rf(xdst);

		CHECK(file_browser_navigate(&b, s.work) == 0, "navigate back to the work directory");
		CHECK_I(file_browser_trash_count(&b), 0, "the Trash is empty for the copies that follow");
	} else {
		++g_skip;
		puts("SKIP the cross-filesystem replace cases: no second filesystem available");
	}

	/* --- 复制的几条路：目的地原来的条目同样先进回收站（带记录），
	 * 源只是被复制，原地不动。 --- */

	/* A copied link over a file: the old file goes into the Trash first,
	 * with its record; the link takes the name; the source link stands. */
	join(target, srcdir, "t.txt");
	make_file(target, "T\n", 0644);
	join(linkname, srcdir, "lnk");
	if (symlink(target, linkname) != 0)
		die("cannot make the link: %s", strerror(errno));
	join(xdst, s.work, "lnk");
	make_file(xdst, "OLD\n", 0644);
	lo = time(NULL);
	rc = file_browser_copy_path(&b, linkname, s.work, FILE_CONFLICT_OVERWRITE, &r);
	hi = time(NULL);
	expect_replaced(rc, &r, &b, xdst, "a copied link replaces a file, the file into the Trash");
	if (lstat(xdst, &st) != 0)
		die("cannot stat the placed link: %s", strerror(errno));
	CHECK(S_ISLNK(st.st_mode), "the name is a link now");
	n = readlink(xdst, buf, sizeof(buf) - 1);
	CHECK(n > 0 && (size_t)n == strlen(target) && !strncmp(buf, target, (size_t)n),
	      "and points where the source pointed");
	CHECK(lstat(linkname, &st) == 0 && S_ISLNK(st.st_mode), "the source link stands where it was");
	join(xsrc, files, "lnk");
	CHECK(text_is(xsrc, "OLD\n"), "the old file waits in the Trash");
	check_trashed(&b, info, "lnk", xdst, lo, hi, "the copied-over file's record");
	check_no_temp_files(s.work, "the placed link leaves no temporary names");

	/* The new link cannot be placed (a fault is put in its way): the old
	 * file comes back from the Trash to its name, and the copy counts as
	 * failed. */
	if (unlink(xdst) != 0)
		die("cannot drop the placed link: %s", strerror(errno));
	make_file(xdst, "OLD2\n", 0644);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_copy_path(&b, linkname, s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	expect_fail(rc, &r, &b, EIO, xdst, "a link copy whose new link cannot be placed");
	CHECK(text_is(xdst, "OLD2\n"), "the old file was put back at its name");
	CHECK_I(file_browser_trash_count(&b), 1, "and only the first old file is left in the Trash");
	CHECK(lstat(linkname, &st) == 0 && S_ISLNK(st.st_mode), "the source link stands");
	check_no_temp_files(s.work, "the refused link copy leaves no temporary names");

	/* A link over a link: the old link waits in the Trash, as the link it was. */
	if (unlink(xdst) != 0)
		die("cannot drop the file at the link's name: %s", strerror(errno));
	join(q, s.work, "other.txt");
	make_file(q, "OTH\n", 0644);
	if (symlink(q, xdst) != 0)
		die("cannot make the link in the way: %s", strerror(errno));
	rc = file_browser_copy_path(&b, linkname, s.work, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, xdst, "a copied link replaces a link, the old link into the Trash");
	if (lstat(xdst, &st) == 0 && S_ISLNK(st.st_mode)) {
		n = readlink(xdst, buf, sizeof(buf) - 1);
		CHECK(n > 0 && (size_t)n == strlen(target) && !strncmp(buf, target, (size_t)n),
		      "the link over the link points where the source pointed");
	} else {
		CHECK(0, "the name is a link after the copy");
	}
	join(xsrc, files, "lnk (2)");
	if (lstat(xsrc, &st) == 0 && S_ISLNK(st.st_mode)) {
		n = readlink(xsrc, buf, sizeof(buf) - 1);
		CHECK(n > 0 && strstr(buf, "other.txt") != NULL,
		      "the old link waits in the Trash, still pointing at its target");
	} else {
		CHECK(0, "the copied-over link is in the Trash as a link");
	}
	/* A copied file over a link: the old link goes into the Trash the same
	 * way, and the source file stays where it is. (A copy lands under its
	 * own name, so the source file is called lnk too, in a folder of its
	 * own.) */
	if (unlink(xdst) != 0)
		die("cannot drop the link at the name: %s", strerror(errno));
	if (symlink(target, xdst) != 0)
		die("cannot make the link in the way: %s", strerror(errno));
	join(xsrc, srcdir, "plain");
	make_dir(xsrc, 0755);
	join(q, xsrc, "lnk");
	make_file(q, "PLAIN\n", 0644);
	rc = file_browser_copy_path(&b, q, s.work, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, xdst, "a copied file replaces a link, the link into the Trash");
	CHECK(text_is(xdst, "PLAIN\n"), "the name is a plain file now");
	CHECK(text_is(q, "PLAIN\n"), "the source file stays where it was");
	join(q, files, "lnk (3)");
	if (lstat(q, &st) == 0 && S_ISLNK(st.st_mode)) {
		n = readlink(q, buf, sizeof(buf) - 1);
		CHECK(n > 0 && (size_t)n == strlen(target) && !strncmp(buf, target, (size_t)n),
		      "the old link waits in the Trash, pointing where it did");
	} else {
		CHECK(0, "the copied-over link is in the Trash as a link");
	}
	CHECK_I(file_browser_trash_count(&b), 3, "three copied-over entries wait in the Trash");

	/* The Trash refuses (its folder is not writable): the copy skips the
	 * pair with the why, and nothing on either side changes. */
	join(xsrc, srcdir, "refused");
	make_dir(xsrc, 0755);
	join(q, xsrc, "lnk");
	make_file(q, "REFUSED\n", 0644);
	if (chmod(files, 0500) != 0)
		die("cannot make the Trash refuse writes: %s", strerror(errno));
	rc = file_browser_copy_path(&b, q, s.work, FILE_CONFLICT_OVERWRITE, &r);
	if (chmod(files, 0755) != 0)
		die("cannot let the Trash take entries again: %s", strerror(errno));
	CHECK_I(rc, 0, "the refused copy is not a failure");
	CHECK_I(r.ok, 1, "the refused copy is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK_I(r.replaced, 0, "nothing was replaced");
	CHECK(strstr(r.message, "回收站") != NULL && strstr(r.message, "没有替换") != NULL,
	      "the result says why: %s", r.message);
	CHECK(text_is(xdst, "PLAIN\n"), "the entry at the name stands as it was");
	CHECK(text_is(q, "REFUSED\n"), "and the source stands");
	CHECK_I(file_browser_trash_count(&b), 3, "the Trash kept its three");
	check_no_temp_files(s.work, "the refused copy leaves no temporary names");

	/* A copied folder over the name of a plain entry: the entry goes into
	 * the Trash first, then the folder takes the name; the source folder
	 * stands. */
	rm_rf(xdst);
	join(xsrc, srcdir, "cfolder");
	make_dir(xsrc, 0755);
	make_file(join(p, xsrc, "in.txt"), "IN\n", 0644);
	join(xdst, s.work, "cfolder");
	make_file(xdst, "OLDFILE\n", 0644);
	lo = time(NULL);
	rc = file_browser_copy_path(&b, xsrc, s.work, FILE_CONFLICT_OVERWRITE, &r);
	hi = time(NULL);
	expect_replaced(rc, &r, &b, xdst, "a copied folder replaces a file, the file into the Trash");
	CHECK(text_is(join(p, xdst, "in.txt"), "IN\n"), "the folder is at the name");
	CHECK(text_is(join(p, xsrc, "in.txt"), "IN\n"), "and still stands in the source");
	join(xsrc, files, "cfolder");
	CHECK(text_is(xsrc, "OLDFILE\n"), "the old file waits in the Trash");
	check_trashed(&b, info, "cfolder", xdst, lo, hi, "the copied-over file's record");

	/* The copy cannot be made whole (a subfolder of the source cannot be
	 * read): the part of the folder that was made goes, the old entry
	 * comes back from the Trash, and the copy counts as failed. */
	rm_rf(xdst);
	join(xdst, s.work, "cfolder");
	make_file(xdst, "OLD2\n", 0644);
	join(xsrc, srcdir, "cfolder");
	join(q, xsrc, "dark");
	make_dir(q, 0700);
	make_file(join(p, q, "b.txt"), "B\n", 0644);
	if (chmod(q, 0000) != 0)
		die("cannot make the subfolder unreadable: %s", strerror(errno));
	rc = file_browser_copy_path(&b, xsrc, s.work, FILE_CONFLICT_OVERWRITE, &r);
	if (chmod(q, 0700) != 0)
		die("cannot make the subfolder readable again: %s", strerror(errno));
	expect_fail(rc, &r, &b, EACCES, join(p, xsrc, "dark"), "a copied folder that cannot be made whole fails");
	CHECK(text_is(xdst, "OLD2\n"), "the old file is back at its name");
	CHECK(!is_dir(xdst), "and no part of the folder is left at the name");
	CHECK_I(file_browser_trash_count(&b), 4, "the Trash holds what it held before the copy");
	check_no_temp_files(s.work, "the failed folder copy leaves no temporary names");
	CHECK(text_is(join(p, xsrc, "in.txt"), "IN\n"), "the source folder stands whole");

	/* Inside a copied folder that merges into its twin: its file replaces
	 * its same-name old copy, and its subfolder lands on the name of a
	 * plain entry of the old copy — both old entries go into the Trash
	 * first, and the walk's doings are said with a count. */
	rm_rf(xdst);
	join(xdst, s.work, "ctree");
	make_dir(xdst, 0755);
	make_file(join(p, xdst, "in.txt"), "OLD IN\n", 0644);
	make_file(join(p, xdst, "sub"), "OLD SUB\n", 0644);
	make_file(join(p, xdst, "keep.txt"), "KEEP\n", 0644);
	join(xsrc, srcdir, "ctree");
	make_dir(xsrc, 0755);
	make_file(join(p, xsrc, "in.txt"), "IN\n", 0644);
	join(q, xsrc, "sub");
	make_dir(q, 0755);
	make_file(join(p, q, "in.txt"), "IN\n", 0644);
	rc = file_browser_copy_path(&b, xsrc, s.work, FILE_CONFLICT_OVERWRITE, &r);
	expect_poured(rc, &r, &b, xdst, 2, "a copied folder merges into its twin");
	CHECK(text_is(join(p, xdst, "in.txt"), "IN\n"), "the file replaced its same-name old copy");
	CHECK(text_is(join(p, join(q, xdst, "sub"), "in.txt"), "IN\n"), "the subfolder holds the name a plain entry held");
	CHECK(text_is(join(p, xdst, "keep.txt"), "KEEP\n"), "the entry only the old copy had stays");
	CHECK(text_is(join(p, files, "in.txt"), "OLD IN\n") && text_is(join(p, files, "sub"), "OLD SUB\n"),
	      "the two old same-name entries wait in the Trash");
	CHECK_I(file_browser_trash_count(&b), 6, "the Trash holds the four from before and these two");
	CHECK(text_is(join(p, xsrc, "in.txt"), "IN\n") && text_is(join(p, join(q, xsrc, "sub"), "in.txt"), "IN\n"),
	      "the source folder stands whole");
	check_no_temp_files(s.work, "the merged copy leaves no temporary names in the folder");
	check_no_temp_files(xdst, "the merged copy leaves no temporary names inside");

	if (unlink(linkname) != 0)
		die("cannot drop the source link: %s", strerror(errno));
	rm_rf(xdst);
	rm_rf(xsrc);
	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Trash
 * ------------------------------------------------------------------------- */

static void test_trash(void)
{
	static const char *const bad_names[] = { "", "a/b", ".", ".." };
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	struct file_trash_info tinfo;
	struct name_list listing;
	char files[PATH_MAX], info[PATH_MAX], p[PATH_MAX], q[PATH_MAX], ref[PATH_MAX];
	time_t lo, hi;
	size_t before;
	int rc;

	sandbox(&s, "09-trash");
	join(files, s.data, "Trash/files");
	join(info, s.data, "Trash/info");
	join(ref, s.dir, "ref");
	make_dir(ref, 0755);

	/* A browser that was never opened can still go to the trash. */
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash) with a fresh browser");
	CHECK_S(file_browser_path(&b), files, "trash location");
	CHECK_I(b.in_trash, 1, "in_trash in the trash");
	CHECK_I(b.active_place, FILE_PLACE_TRASH, "the trash is the active place");
	CHECK_I(file_browser_total(&b), 0, "a new trash is empty");
	CHECK(is_dir(files) && is_dir(info), "the trash directories were created");
	CHECK_I(file_browser_can_up(&b), 0, "nothing above the trash root");
	CHECK(file_browser_up(&b) == 0, "up at the trash root is a no-op");
	CHECK_I(file_browser_can_back(&b), 0, "no history behind the first location");
	rc = file_browser_trash_selected(&b, &r);
	expect_fail(rc, &r, &b, ENOENT, files, "trash_selected in an empty folder");
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, files, "restore_selected in an empty trash");
	rc = file_browser_delete_selected(&b, &r);
	expect_fail(rc, &r, &b, ENOENT, files, "delete_selected in an empty folder");

	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");

	/* A file with a Chinese name and a space. */
	lo = time(NULL);
	make_file(join(p, s.work, "报告 最终.txt"), "hello 报告\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating 报告 最终.txt");
	CHECK(HAS(&b, "报告 最终.txt"), "报告 最终.txt is listed before trashing");
	rc = file_browser_trash_entry(&b, "报告 最终.txt", &r);
	hi = time(NULL);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "报告 最终.txt"), "trash 报告 最终.txt");
	CHECK(!exists(join(p, s.work, "报告 最终.txt")), "报告 最终.txt left its directory");
	CHECK(text_is(join(q, files, "报告 最终.txt"), "hello 报告\n"), "报告 最终.txt is in the trash");
	CHECK(!HAS(&b, "报告 最终.txt"), "the listing no longer shows 报告 最终.txt");
	CHECK_I(file_browser_total(&b), 0, "the work directory is empty now");
	check_trashed(&b, info, "报告 最终.txt", join(p, s.work, "报告 最终.txt"), lo, hi,
		      "报告 最终.txt");

	/* A directory tree keeps its content. */
	make_dir(join(p, join(q, s.work, "资料"), "子"), 0750);
	make_file(join(p, join(q, s.work, "资料/子"), "文档.txt"), "doc\n", 0644);
	make_dir(join(p, join(q, s.work, "资料"), "空"), 0755);
	keep_reference(join(p, s.work, "资料"), join(q, ref, "资料"));
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating 资料");
	lo = time(NULL);
	rc = file_browser_trash_entry(&b, "资料", &r);
	hi = time(NULL);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "资料"), "trash the directory 资料");
	CHECK(!exists(join(p, s.work, "资料")), "资料 left its directory");
	CHECK_TREE(join(q, ref, "资料"), join(p, files, "资料"), "the trashed directory");
	check_trashed(&b, info, "资料", join(p, s.work, "资料"), lo, hi, "资料");

	/* Trashing the same names again gives unique names. */
	make_file(join(p, s.work, "报告 最终.txt"), "second\n", 0644);
	make_file(join(p, s.work, "README"), "first readme\n", 0644);
	make_file(join(p, s.work, ".config"), "cfg\n", 0600);
	make_dir(join(p, s.work, "资料"), 0755);
	make_file(join(p, join(q, s.work, "资料"), "2.txt"), "2\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before trashing the same names");
	lo = time(NULL);
	rc = file_browser_trash_entry(&b, "报告 最终.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "报告 最终 (2).txt"), "trash 报告 最终.txt a second time");
	rc = file_browser_trash_entry(&b, "资料", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "资料 (2)"), "trash 资料 a second time");
	rc = file_browser_trash_entry(&b, "README", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "README"), "trash README");
	rc = file_browser_trash_entry(&b, ".config", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, ".config"), "trash the hidden file .config");
	hi = time(NULL);
	check_trashed(&b, info, "报告 最终 (2).txt", join(p, s.work, "报告 最终.txt"), lo, hi,
		      "报告 最终 (2).txt");
	check_trashed(&b, info, "资料 (2)", join(p, s.work, "资料"), lo, hi, "资料 (2)");
	CHECK(text_is(join(q, files, "报告 最终.txt"), "hello 报告\n"), "the first 报告 最终.txt is untouched");
	make_file(join(p, s.work, "报告 最终.txt"), "third\n", 0644);
	make_file(join(p, s.work, "README"), "second readme\n", 0644);
	make_file(join(p, s.work, ".config"), "cfg2\n", 0600);
	CHECK(file_browser_refresh(&b) == 0, "refresh before trashing the same names again");
	rc = file_browser_trash_entry(&b, "报告 最终.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "报告 最终 (3).txt"), "trash 报告 最终.txt a third time");
	rc = file_browser_trash_entry(&b, "README", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "README (2)"), "trash README a second time");
	rc = file_browser_trash_entry(&b, ".config", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, ".config (2)"), "trash .config a second time");
	make_dir(join(p, s.work, "资料"), 0755);
	make_file(join(p, join(q, s.work, "资料"), "3"), "3\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh before trashing 资料 a third time");
	rc = file_browser_trash_entry(&b, "资料", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "资料 (3)"), "trash 资料 a third time");
	CHECK(exists(join(p, info, "README.trashinfo")) && exists(join(p, info, "README (2).trashinfo")),
	      "each README has its own .trashinfo file");
	CHECK(exists(join(p, info, ".config.trashinfo")) && exists(join(p, info, ".config (2).trashinfo")),
	      "each .config has its own .trashinfo file");
	CHECK(text_is(join(q, files, "报告 最终 (2).txt"), "second\n"), "the second 报告 最终 entry is untouched");

	/* Several selected rows at once. */
	for (int i = 1; i <= 4; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "s%d.txt", i);
		make_file(join(p, s.work, name), "selected\n", 0644);
	}
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating s1..s4");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "s1.txt")) == 0, "select s1.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "s3.txt")) == 0, "select s3.txt");
	rc = file_browser_trash_selected(&b, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "trash_selected");
	CHECK(!exists(join(p, s.work, "s1.txt")) && !exists(join(p, s.work, "s3.txt")), "s1 and s3 left");
	CHECK(exists(join(p, s.work, "s2.txt")) && exists(join(p, s.work, "s4.txt")), "s2 and s4 stayed");
	CHECK(text_is(join(p, files, "s1.txt"), "selected\n") && text_is(join(p, files, "s3.txt"), "selected\n"),
	      "s1 and s3 are in the trash");
	CHECK(exists(join(p, info, "s1.txt.trashinfo")) && exists(join(p, info, "s3.txt.trashinfo")),
	      "s1 and s3 have .trashinfo files");
	CHECK_I(file_browser_selected_count(&b), 0, "nothing is selected after trashing");

	/* The trash is listed like a folder. */
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	CHECK_I(file_browser_total(&b), 12, "twelve entries are in the trash");
	/* Bytewise order: a space sorts before the dot of the extension. */
	ORDER(&b, "资料", "资料 (2)", "资料 (3)", ".config", ".config (2)", "README", "README (2)", "s1.txt",
	      "s3.txt", "报告 最终 (2).txt", "报告 最终 (3).txt", "报告 最终.txt");
	for (size_t i = 0; i < file_browser_total(&b); ++i)
		CHECK(file_browser_trash_info(&b, file_browser_entry(&b, i)->name, &tinfo) == 0,
		      "file_browser_trash_info for \"%s\"", file_browser_entry(&b, i)->name);
	errno = 0;
	rc = file_browser_trash_info(&b, "nope", &tinfo);
	CHECK(rc == -1 && errno == ENOENT, "trash_info for a name that is not in the trash (rc %d, errno %d)",
	      rc, errno);
	errno = 0;
	rc = file_browser_trash_info(&b, "a/b", &tinfo);
	CHECK(rc == -1 && errno == EINVAL, "trash_info rejects a name with a slash (rc %d, errno %d)", rc, errno);
	errno = 0;
	rc = file_browser_trash_info(&b, "..", &tinfo);
	CHECK(rc == -1 && errno == EINVAL, "trash_info rejects .. (rc %d, errno %d)", rc, errno);
	errno = 0;
	rc = file_browser_trash_info(&b, NULL, &tinfo);
	CHECK(rc == -1 && errno == EINVAL, "trash_info rejects NULL (rc %d, errno %d)", rc, errno);

	/* A trashed directory can be entered; the browser is still inside the trash. */
	CHECK(file_browser_open_entry(&b, find_index(&b, "资料")) == 0, "enter the trashed directory 资料");
	CHECK_S(file_browser_path(&b), join(p, files, "资料"), "inside the trashed directory");
	CHECK_I(b.in_trash, 1, "a trashed subdirectory still counts as the trash");
	CHECK_I(file_browser_can_up(&b), 1, "the trash root lies above a trashed directory");
	CHECK_I(file_browser_total(&b), 2, "资料 holds 子 and 空");
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, join(p, files, "资料"), "restore_selected inside a trashed directory");
	CHECK(file_browser_up(&b) == 0, "back up to the trash root");
	CHECK_S(file_browser_path(&b), files, "up from a trashed directory returns to the trash root");
	CHECK_S(focused_name(&b), "资料", "the cursor rests on 资料");
	CHECK_I(file_browser_can_up(&b), 0, "nothing above the trash root again");

	/* Restore to a free original path. */
	rc = file_browser_restore_entry(&b, "README", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "README"), "restore README");
	CHECK(text_is(join(p, s.work, "README"), "first readme\n"), "README is back with its content");
	CHECK(!exists(join(p, files, "README")), "README left the trash");
	CHECK(!exists(join(p, info, "README.trashinfo")), "the .trashinfo file of README is gone");
	CHECK(!HAS(&b, "README"), "the listing no longer shows README");
	rc = file_browser_restore_entry(&b, "资料", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "资料"), "restore the directory 资料");
	CHECK_TREE(join(q, ref, "资料"), join(p, s.work, "资料"), "the restored directory");
	CHECK(!exists(join(p, info, "资料.trashinfo")), "the .trashinfo file of 资料 is gone");

	/* Restore onto an occupied original path. */
	make_file(join(p, s.work, "README"), "OCCUPIER\n", 0644);
	rc = file_browser_restore_entry(&b, "README (2)", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, s.work, "README"), "restore with SKIP onto an occupied path");
	CHECK(text_is(join(p, s.work, "README"), "OCCUPIER\n"), "SKIP leaves the occupying file alone");
	CHECK(exists(join(p, files, "README (2)")) && exists(join(p, info, "README (2).trashinfo")),
	      "SKIP keeps the trash entry and its .trashinfo file");
	rc = file_browser_restore_entry(&b, "README (2)", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "README (2)"), "restore with AUTORENAME onto an occupied path");
	CHECK(text_is(join(p, s.work, "README (2)"), "second readme\n"), "the entry was restored as README (2)");
	CHECK(text_is(join(p, s.work, "README"), "OCCUPIER\n"), "AUTORENAME leaves the occupying file alone");
	CHECK(!exists(join(p, files, "README (2)")) && !exists(join(p, info, "README (2).trashinfo")),
	      "AUTORENAME empties the trash entry");
	make_file(join(p, s.work, "报告 最终.txt"), "OCCUPIER 2\n", 0644);
	rc = file_browser_restore_entry(&b, "报告 最终 (3).txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "报告 最终.txt"), "restore with OVERWRITE onto an occupied path");
	CHECK(text_is(join(p, s.work, "报告 最终.txt"), "third\n"), "OVERWRITE replaced the occupying file");
	/* W4: the occupying file itself went into the Trash, with its record
	 * (under the fourth name of its own: three 报告 最终 entries are in
	 * the Trash already). */
	CHECK(text_is(join(p, files, "报告 最终 (4).txt"), "OCCUPIER 2\n") &&
	      exists(join(p, info, "报告 最终 (4).txt.trashinfo")),
	      "the occupying file waits in the Trash, with its record");
	CHECK(!exists(join(p, files, "报告 最终 (3).txt")), "OVERWRITE empties the trash entry");

	/* The same for directories. */
	make_file(join(p, join(q, s.work, "资料"), "marker.txt"), "M\n", 0644);
	rc = file_browser_restore_entry(&b, "资料 (2)", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(p, s.work, "资料"), "restore a directory with SKIP");
	CHECK(exists(join(p, join(q, s.work, "资料"), "marker.txt")), "SKIP leaves the occupying directory alone");
	CHECK(exists(join(p, files, "资料 (2)")), "SKIP keeps the trash entry");
	rc = file_browser_restore_entry(&b, "资料 (2)", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "资料 (2)"), "restore a directory with AUTORENAME");
	CHECK(exists(join(p, join(q, s.work, "资料 (2)"), "2.txt")), "the directory was restored as 资料 (2)");
	CHECK(exists(join(p, join(q, s.work, "资料"), "marker.txt")), "AUTORENAME leaves the occupying directory alone");
	rc = file_browser_restore_entry(&b, "资料 (3)", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "资料"), "restore a directory with OVERWRITE replaces the occupying dir into the Trash");
	CHECK(exists(join(p, join(q, s.work, "资料"), "3")), "the content of the trash entry is in place");

	/* A missing original directory is rebuilt. */
	make_dir(join(p, s.work, "gone"), 0755);
	make_file(join(p, join(q, s.work, "gone"), "f.txt"), "f\n", 0644);
	rc = file_browser_trash_path(&b, join(p, s.work, "gone/f.txt"), &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "f.txt"), "trash gone/f.txt by absolute path");
	if (rmdir(join(p, s.work, "gone")) != 0)
		die("cannot remove gone: %s", strerror(errno));
	rc = file_browser_restore_entry(&b, "f.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "gone/f.txt"), "restore into a missing directory");
	CHECK(is_dir(join(p, s.work, "gone")), "the directory gone was rebuilt");
	CHECK(text_is(join(p, join(q, s.work, "gone"), "f.txt"), "f\n"), "f.txt is back inside it");
	make_dir(join(p, s.work, "x1/x2/x3"), 0755);
	make_file(join(p, join(q, s.work, "x1/x2/x3"), "deep.txt"), "deep\n", 0644);
	rc = file_browser_trash_path(&b, join(p, s.work, "x1/x2/x3/deep.txt"), &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "deep.txt"), "trash a deeply nested file");
	rm_rf(join(p, s.work, "x1"));
	rc = file_browser_restore_entry(&b, "deep.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "x1/x2/x3/deep.txt"), "restore into a missing chain of directories");
	CHECK(text_is(join(p, s.work, "x1/x2/x3/deep.txt"), "deep\n"), "deep.txt is back inside the rebuilt chain");

	/* The original directory exists but is a file now. */
	make_dir(join(p, s.work, "gone2"), 0755);
	make_file(join(p, join(q, s.work, "gone2"), "g.txt"), "g\n", 0644);
	rc = file_browser_trash_path(&b, join(p, s.work, "gone2/g.txt"), &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "g.txt"), "trash gone2/g.txt");
	if (rmdir(join(p, s.work, "gone2")) != 0)
		die("cannot remove gone2: %s", strerror(errno));
	make_file(join(p, s.work, "gone2"), "BLOCKER\n", 0644);
	rc = file_browser_restore_entry(&b, "g.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOTDIR, join(p, s.work, "gone2"), "restore below a path that is a file now");
	CHECK(exists(join(p, files, "g.txt")) && exists(join(p, info, "g.txt.trashinfo")),
	      "the trash entry survives the failed restore");
	CHECK(text_is(join(p, s.work, "gone2"), "BLOCKER\n"), "the blocking file is untouched");
	rm_rf(join(p, s.work, "gone2"));

	/* Several entries at once, and only from the trash root. */
	rc = file_browser_trash_path(&b, join(p, s.work, "gone/f.txt"), &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "f.txt"), "trash gone/f.txt again");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate out of the trash");
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, s.work, "restore_selected outside the trash");
	CHECK(exists(join(p, files, "f.txt")) && exists(join(p, files, "g.txt")), "nothing was restored");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "f.txt")) == 0, "select f.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "g.txt")) == 0, "select g.txt");
	rc = file_browser_restore_selected(&b, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "restore_selected");
	CHECK(text_is(join(p, join(q, s.work, "gone"), "f.txt"), "f\n"), "f.txt is back");
	CHECK(text_is(join(p, join(q, s.work, "gone2"), "g.txt"), "g\n"), "g.txt is back");
	CHECK(!exists(join(p, files, "f.txt")) && !exists(join(p, info, "f.txt.trashinfo")),
	      "f.txt left the trash");
	CHECK(!HAS(&b, "f.txt") && !HAS(&b, "g.txt"), "the listing no longer shows f.txt and g.txt");

	/* A missing trash entry. */
	rc = file_browser_restore_entry(&b, "nope", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, files, "nope"), "restore a name that is not in the trash");

	/* What is already in the trash cannot be trashed again. */
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	make_file(join(p, s.work, "t1.txt"), "t1\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating t1.txt");
	rc = file_browser_trash_entry(&b, "t1.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "t1.txt"), "trash t1.txt");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	rc = file_browser_trash_entry(&b, "t1.txt", &r);
	expect_fail(rc, &r, &b, EINVAL, join(p, files, "t1.txt"), "trash an entry that is already in the trash");
	CHECK(exists(join(p, files, "t1.txt")), "t1.txt is still in the trash");
	rc = file_browser_trash_path(&b, s.data, &r);
	expect_fail(rc, &r, &b, EINVAL, s.data, "trash the directory that holds the trash");
	CHECK(is_dir(s.data) && is_dir(files), "the trash itself is untouched");

	/* Bad names and missing entries. */
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	rc = file_browser_trash_entry(&b, "nope", &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, s.work, "nope"), "trash a missing entry");
	for (size_t i = 0; i < sizeof(bad_names) / sizeof(bad_names[0]); ++i) {
		rc = file_browser_trash_entry(&b, bad_names[i], &r);
		expect_fail(rc, &r, &b, EINVAL, bad_names[i], "trash_entry with an invalid name");
	}
	rc = file_browser_trash_entry(&b, NULL, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "trash_entry(NULL)");
	rc = file_browser_trash_path(&b, NULL, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "trash_path(NULL)");
	rc = file_browser_trash_path(&b, "", &r);
	expect_fail(rc, &r, &b, EINVAL, "", "trash_path(\"\")");

	/* Trashing from a read-only directory. */
	make_dir(join(p, s.work, "ro"), 0755);
	make_file(join(p, join(q, s.work, "ro"), "x.txt"), "x\n", 0644);
	make_file(join(p, join(q, s.work, "ro"), "y.txt"), "y\n", 0644);
	CHECK(file_browser_navigate(&b, join(p, s.work, "ro")) == 0, "navigate into ro");
	if (chmod(join(p, s.work, "ro"), 0500) != 0)
		die("cannot make ro read-only: %s", strerror(errno));
	list_dir(files, &listing);
	before = listing.count;
	free_names(&listing);
	rc = file_browser_trash_entry(&b, "x.txt", &r);
	expect_fail(rc, &r, &b, EACCES, join(p, join(q, s.work, "ro"), "x.txt"), "trash from a read-only directory");
	CHECK(text_is(join(p, join(q, s.work, "ro"), "x.txt"), "x\n"), "the file stayed in place");
	list_dir(files, &listing);
	CHECK_I(listing.count, before, "nothing reached the trash");
	free_names(&listing);
	/* Several rows that all fail are counted one by one. */
	CHECK(file_browser_select_toggle(&b, find_index(&b, "x.txt")) == 0, "select x.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "y.txt")) == 0, "select y.txt");
	memset(&r, 0, sizeof(r));
	rc = file_browser_trash_selected(&b, &r);
	CHECK_I(rc, -1, "trash_selected from a read-only directory");
	CHECK_I(r.ok, 0, "the result is not ok after every row failed");
	CHECK_I(r.failed, 2, "both rows are counted as failed");
	CHECK_I(r.succeeded, 0, "nothing succeeded");
	CHECK_I(r.skipped, 0, "nothing was skipped");
	CHECK_I(r.err_no, EACCES, "the first error is reported");
	CHECK_S(r.path, join(p, join(q, s.work, "ro"), "x.txt"), "the first failing path is reported");
	CHECK(text_is(join(p, join(q, s.work, "ro"), "y.txt"), "y\n"), "the second file stayed in place too");
	CHECK_I(file_browser_last_errno(&b), EACCES, "the browser reports the failure");
	if (chmod(join(p, s.work, "ro"), 0755) != 0)
		die("cannot restore ro: %s", strerror(errno));

	/* Permanent deletion from the trash removes the .trashinfo file too. */
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	make_dir(join(p, join(q, s.work, "dtree"), "inner"), 0755);
	make_file(join(p, join(q, s.work, "dtree/inner"), "i.txt"), "i\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating dtree");
	rc = file_browser_trash_entry(&b, "dtree", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "dtree"), "trash the directory dtree");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	rc = file_browser_delete_entry(&b, "t1.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "t1.txt"), "delete a trash entry");
	CHECK(!exists(join(p, files, "t1.txt")), "t1.txt is gone");
	CHECK(!exists(join(p, info, "t1.txt.trashinfo")), "the .trashinfo file of t1.txt is gone");
	CHECK(!HAS(&b, "t1.txt"), "the listing no longer shows t1.txt");
	rc = file_browser_delete_entry(&b, "dtree", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "dtree"), "delete a directory from the trash");
	CHECK(!exists(join(p, files, "dtree")) && !exists(join(p, info, "dtree.trashinfo")),
	      "the directory and its .trashinfo file are gone");
	rc = file_browser_delete_entry(&b, "nope", &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, files, "nope"), "delete a name that is not in the trash");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "s1.txt")) == 0, "select s1.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "s3.txt")) == 0, "select s3.txt");
	rc = file_browser_delete_selected(&b, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "delete_selected in the trash");
	CHECK(!exists(join(p, files, "s1.txt")) && !exists(join(p, files, "s3.txt")), "s1.txt and s3.txt are gone");
	CHECK(!exists(join(p, info, "s1.txt.trashinfo")) && !exists(join(p, info, "s3.txt.trashinfo")),
	      "their .trashinfo files are gone");

	/* An entry without .trashinfo is listed but cannot be restored. */
	make_file(join(p, files, "orphan.txt"), "orphan\n", 0644);
	make_file(join(p, info, "ghost.txt.trashinfo"),
		  "[Trash Info]\nPath=/nowhere/ghost.txt\nDeletionDate=2020-01-01T00:00:00\n", 0600);
	CHECK(file_browser_refresh(&b) == 0, "refresh in the trash");
	CHECK(HAS(&b, "orphan.txt"), "an entry without .trashinfo is still listed");
	rc = file_browser_trash_info(&b, "orphan.txt", &tinfo);
	CHECK_I(rc, -1, "trash_info for an entry without .trashinfo");
	rc = file_browser_restore_entry(&b, "orphan.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, files, "orphan.txt"), "restore an entry without .trashinfo");
	CHECK(exists(join(p, files, "orphan.txt")), "the orphan is still there");
	rc = file_browser_restore_entry(&b, "ghost.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, files, "ghost.txt"), "restore a .trashinfo file without its entry");
	rc = file_browser_delete_entry(&b, "orphan.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "orphan.txt"), "delete the orphan");

	/* Emptying the trash also works from inside a trashed directory. */
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	make_dir(join(p, s.work, "edir"), 0755);
	make_file(join(p, join(q, s.work, "edir"), "x.txt"), "x\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating edir");
	rc = file_browser_trash_entry(&b, "edir", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "edir"), "trash the directory edir");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	CHECK(file_browser_open_entry(&b, find_index(&b, "edir")) == 0, "enter the trashed directory edir");
	CHECK_S(file_browser_path(&b), join(p, files, "edir"), "inside edir");

	/* Emptying the trash. */
	rc = file_browser_empty_trash(&b, &r);
	/* W4: the two restore-OVERWRITEs above put what was in the way into
	 * the Trash (the occupying file, and the occupying folder), so the
	 * Trash holds two more entries than before that change. */
	expect_ok(rc, &r, &b, 7, 0, files, "empty the trash from inside a trashed directory");
	list_dir(files, &listing);
	CHECK_I(listing.count, 0, "Trash/files is empty");
	free_names(&listing);
	list_dir(info, &listing);
	CHECK_I(listing.count, 0, "Trash/info is empty, including the orphaned .trashinfo file");
	free_names(&listing);
	CHECK(is_dir(files) && is_dir(info), "the trash directories themselves remain");
	CHECK(!exists(join(p, files, "edir")), "the directory the browser was in is gone");
	CHECK_S(file_browser_path(&b), files, "the browser is back at the trash root");
	CHECK_I(b.depth, 1, "the browser holds a single level after emptying the trash");
	CHECK_I(file_browser_total(&b), 0, "the listing shows an empty trash");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, &b, 0, 0, files, "empty an already empty trash");

	/* Emptying a trash that was never created. */
	make_dir(join(p, s.dir, "data2"), 0755);
	if (setenv("XDG_DATA_HOME", join(q, s.dir, "data2"), 1) != 0)
		die("cannot switch XDG_DATA_HOME");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, &b, 0, 0, join(p, join(q, s.dir, "data2"), "Trash/files"), "empty a trash that does not exist");
	CHECK(!exists(join(p, s.dir, "data2/Trash")), "empty_trash does not create the trash");

	/* The trash directories are created on demand, also in a new location. */
	if (setenv("XDG_DATA_HOME", join(q, s.dir, "new/nested/data"), 1) != 0)
		die("cannot switch XDG_DATA_HOME");
	join(files, s.dir, "new/nested/data/Trash/files");
	join(info, s.dir, "new/nested/data/Trash/info");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	make_file(join(p, s.work, "late.txt"), "late\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating late.txt");
	rc = file_browser_trash_entry(&b, "late.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "late.txt"), "trash into a location created on demand");
	CHECK(text_is(join(q, files, "late.txt"), "late\n"), "late.txt is in the new trash");
	CHECK(exists(join(p, info, "late.txt.trashinfo")), "its .trashinfo file is in the new trash");

	/* A name whose path needs every kind of escaping round-trips. */
	snprintf(q, sizeof(q), "a b#c?d%%e+f.txt");
	make_file(join(p, s.work, q), "special\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating the special name");
	lo = time(NULL);
	rc = file_browser_trash_entry(&b, q, &r);
	hi = time(NULL);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, q), "trash a name with characters that need escaping");
	check_trashed(&b, info, q, join(p, s.work, q), lo, hi, "the special name");
	rc = file_browser_restore_entry(&b, q, FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, q), "restore the special name");
	CHECK(text_is(join(p, s.work, q), "special\n"), "the file is back under its exact original name");

	/* A name that leaves no room for the ".trashinfo" suffix is shortened inside the trash. */
	{
		char long_name[NAME_MAX + 16], trash_name[PATH_MAX];
		const char *base;

		memset(long_name, 'L', NAME_MAX);
		long_name[NAME_MAX] = '\0';
		make_file(join(p, s.work, long_name), "long\n", 0644);
		CHECK(file_browser_refresh(&b) == 0, "refresh after creating the 255-byte name");
		CHECK(HAS(&b, long_name), "the 255-byte name is listed");
		lo = time(NULL);
		rc = file_browser_trash_entry(&b, long_name, &r);
		hi = time(NULL);
		expect_ok(rc, &r, &b, 1, 0, NULL, "trash a 255-byte name");
		base = strrchr(r.path, '/');
		base = base ? base + 1 : r.path;
		snprintf(trash_name, sizeof(trash_name), "%s", base);
		CHECK(strlen(trash_name) + 10 <= NAME_MAX, "the trash name \"%s\" leaves room for .trashinfo",
		      trash_name);
		CHECK(strncmp(trash_name, long_name, strlen(trash_name)) == 0,
		      "the trash name is the start of the original name");
		CHECK(exists(r.path) && text_is(r.path, "long\n"), "the file is in the trash under the shortened name");
		check_trashed(&b, info, trash_name, join(p, s.work, long_name), lo, hi, "the 255-byte name");
		rc = file_browser_restore_entry(&b, trash_name, FILE_CONFLICT_OVERWRITE, &r);
		expect_ok(rc, &r, &b, 1, 0, join(p, s.work, long_name), "restore the 255-byte name");
		CHECK(text_is(join(p, s.work, long_name), "long\n"), "the file is back under its full name");
	}

	/* A trash location that cannot be created. */
	make_dir(join(p, s.dir, "rodata"), 0755);
	if (chmod(join(p, s.dir, "rodata"), 0500) != 0)
		die("cannot make rodata read-only: %s", strerror(errno));
	if (setenv("XDG_DATA_HOME", join(q, s.dir, "rodata"), 1) != 0)
		die("cannot switch XDG_DATA_HOME");
	make_file(join(p, s.work, "blocked.txt"), "blocked\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating blocked.txt");
	rc = file_browser_trash_path(&b, join(p, s.work, "blocked.txt"), &r);
	expect_fail(rc, &r, &b, EACCES, join(p, join(q, s.dir, "rodata"), "Trash"),
		    "trash into a location that cannot be created");
	CHECK(exists(join(p, s.work, "blocked.txt")), "the file stayed in place");
	rc = file_browser_goto_place(&b, FILE_PLACE_TRASH);
	CHECK_I(rc, -1, "goto_place(trash) in a location that cannot be created");
	CHECK_I(file_browser_last_errno(&b), EACCES, "errno when the trash cannot be created");
	CHECK_S(file_browser_last_error_path(&b), join(p, join(q, s.dir, "rodata"), "Trash"),
		"the directory that could not be created is reported");
	CHECK_S(file_browser_path(&b), s.work, "a failed goto_place(trash) keeps the location");

	file_browser_close(&b);
}

/* -------------------------------------------------------------------------
 * Permanent deletion outside the trash
 * ------------------------------------------------------------------------- */

static void test_delete(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX];
	struct name_list before, after;
	size_t total;
	int rc;

	sandbox(&s, "10-delete");
	make_file(join(p, s.work, "one.txt"), "one\n", 0644);
	make_file(join(p, s.work, "三.txt"), "三\n", 0644);
	make_file(join(p, s.work, "m1.txt"), "m1\n", 0644);
	make_file(join(p, s.work, "m2.txt"), "m2\n", 0644);
	make_file(join(p, s.work, "m3.txt"), "m3\n", 0644);
	make_file(join(p, s.work, "keep.txt"), "keep\n", 0644);
	make_dir(join(p, join(q, s.work, "tree"), "sub"), 0750);
	make_file(join(p, join(q, s.work, "tree/sub"), "deep.txt"), "deep\n", 0644);
	make_dir(join(p, join(q, s.work, "locked"), "inner"), 0755);
	make_file(join(p, join(q, s.work, "locked/inner"), "file.txt"), "file\n", 0644);

	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the work directory");
	total = file_browser_total(&b);

	rc = file_browser_delete_entry(&b, "nope", &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, s.work, "nope"), "delete a missing entry");
	rc = file_browser_delete_entry(&b, "", &r);
	expect_fail(rc, &r, &b, EINVAL, "", "delete_entry(\"\")");
	rc = file_browser_delete_entry(&b, "..", &r);
	expect_fail(rc, &r, &b, EINVAL, "..", "delete_entry(\"..\")");
	rc = file_browser_delete_entry(&b, "a/b", &r);
	expect_fail(rc, &r, &b, EINVAL, "a/b", "delete_entry with a slash");
	rc = file_browser_delete_entry(&b, NULL, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "delete_entry(NULL)");
	rc = file_browser_delete_path(&b, "/", &r);
	expect_fail(rc, &r, &b, EINVAL, "/", "delete_path(\"/\")");
	rc = file_browser_delete_path(&b, NULL, &r);
	expect_fail(rc, &r, &b, EINVAL, "", "delete_path(NULL)");
	rc = file_browser_delete_path(&b, "", &r);
	expect_fail(rc, &r, &b, EINVAL, "", "delete_path(\"\")");
	rc = file_browser_delete_path(&b, join(p, s.work, "nope"), &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, s.work, "nope"), "delete_path for a missing path");
	CHECK_I(file_browser_total(&b), total, "the rejected deletes changed nothing");

	rc = file_browser_delete_entry(&b, "one.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "one.txt"), "delete a file");
	CHECK(!exists(join(p, s.work, "one.txt")), "one.txt is gone");
	CHECK(!HAS(&b, "one.txt"), "the listing no longer shows one.txt");
	rc = file_browser_delete_path(&b, join(p, s.work, "三.txt"), &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "三.txt"), "delete_path for a file");
	CHECK(!exists(join(p, s.work, "三.txt")), "三.txt is gone");
	rc = file_browser_delete_entry(&b, "tree", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "tree"), "delete a directory");
	CHECK(!exists(join(p, s.work, "tree")), "the directory and its content are gone");

	CHECK(file_browser_select_toggle(&b, find_index(&b, "m1.txt")) == 0, "select m1.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "m3.txt")) == 0, "select m3.txt");
	rc = file_browser_delete_selected(&b, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "delete_selected");
	CHECK(!exists(join(p, s.work, "m1.txt")) && !exists(join(p, s.work, "m3.txt")), "m1.txt and m3.txt are gone");
	CHECK(exists(join(p, s.work, "m2.txt")), "m2.txt was not selected and stays");

	/* Without a selection the focused row is deleted. */
	CHECK(file_browser_select_single(&b, find_index(&b, "m2.txt")) == 0, "move the cursor to m2.txt");
	file_browser_select_clear(&b);
	CHECK_I(b.offset + b.selected, find_index(&b, "m2.txt"), "the cursor rests on m2.txt");
	CHECK_I(file_browser_selected_count(&b), 0, "nothing is selected");
	rc = file_browser_delete_selected(&b, &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "m2.txt"), "delete_selected without a selection");
	CHECK(!exists(join(p, s.work, "m2.txt")), "m2.txt is gone");

	/* One unreadable entry among several selected: the others are still deleted. */
	CHECK(file_browser_select_toggle(&b, find_index(&b, "keep.txt")) == 0, "select keep.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "locked")) == 0, "select locked");
	if (chmod(join(p, s.work, "locked"), 0000) != 0)
		die("cannot make locked unreadable: %s", strerror(errno));
	memset(&r, 0, sizeof(r));
	rc = file_browser_delete_selected(&b, &r);
	CHECK_I(rc, -1, "delete_selected with one unreadable entry");
	CHECK_I(r.ok, 0, "the result is not ok when one row failed");
	CHECK_I(r.failed, 1, "one row is counted as failed");
	CHECK_I(r.succeeded, 1, "one row is counted as deleted");
	CHECK_I(r.err_no, EACCES, "the error of the unreadable entry is reported");
	CHECK_S(r.path, join(p, s.work, "locked"), "the unreadable entry is the reported path");
	CHECK(!exists(join(p, s.work, "keep.txt")), "the readable file was deleted");
	CHECK(is_dir(join(p, s.work, "locked")), "the unreadable directory is still there");
	if (chmod(join(p, s.work, "locked"), 0755) != 0)
		die("cannot restore locked: %s", strerror(errno));

	/* An unreadable directory cannot be deleted; the path says which one. */
	if (chmod(join(p, s.work, "locked"), 0000) != 0)
		die("cannot make locked unreadable: %s", strerror(errno));
	list_dir(s.work, &before);
	rc = file_browser_delete_entry(&b, "locked", &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "locked"), "delete an unreadable directory");
	CHECK(is_dir(join(p, s.work, "locked")), "the directory is still there");
	list_dir(s.work, &after);
	CHECK(names_equal(&before, &after), "nothing was deleted from the read-only directory tree");
	free_names(&after);
	free_names(&before);
	if (chmod(join(p, s.work, "locked"), 0755) != 0)
		die("cannot restore locked: %s", strerror(errno));
	CHECK(exists(join(p, join(q, s.work, "locked/inner"), "file.txt")), "the content survived the refused delete");
	rc = file_browser_delete_entry(&b, "locked", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, s.work, "locked"), "delete the directory once it is readable");

	/* A read-only directory forbids deletion. */
	make_file(join(p, s.work, "keep.txt"), "keep\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after recreating keep.txt");
	list_dir(s.work, &before);
	if (chmod(s.work, 0500) != 0)
		die("cannot make the work directory read-only: %s", strerror(errno));
	rc = file_browser_delete_entry(&b, "keep.txt", &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "keep.txt"), "delete from a read-only directory");
	CHECK(text_is(join(p, s.work, "keep.txt"), "keep\n"), "the file is still there");
	list_dir(s.work, &after);
	CHECK(names_equal(&before, &after), "the read-only directory is unchanged");
	free_names(&after);
	free_names(&before);
	if (chmod(s.work, 0755) != 0)
		die("cannot restore the work directory: %s", strerror(errno));

	file_browser_close(&b);
	rc = file_browser_delete_path(&b, join(p, s.work, "keep.txt"), &r);
	expect_ok(rc, &r, NULL, 1, 0, join(p, s.work, "keep.txt"), "delete_path without an open directory");
	CHECK(!exists(join(p, s.work, "keep.txt")), "keep.txt is gone");
}

/* -------------------------------------------------------------------------
 * View queries of the Files window
 * ------------------------------------------------------------------------- */

static void test_view_queries(void)
{
	struct sandbox s;
	struct file_browser b, closed;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], files[PATH_MAX], first[NAME_MAX + 1], many[512];
	char names[32][NAME_MAX + 1];
	size_t n;
	int rc;

	sandbox(&s, "11-view");
	make_dir(join(p, s.dir, "source"), 0755);
	for (int i = 0; i < 17; ++i) {
		char name[NAME_MAX + 1];

		snprintf(name, sizeof(name), "f%02d.txt", i);
		make_file(join(p, s.work, name), "x\n", 0644);
	}
	make_file(join(p, s.work, "Photo.JPG"), "j\n", 0644);
	make_file(join(p, s.work, "notes.png"), "p\n", 0644);
	make_file(join(p, s.work, "page.webp"), "w\n", 0644);
	make_file(join(p, s.work, "plain"), "t\n", 0644);
	make_file(join(p, s.work, "a.txt"), "dest a\n", 0644);
	make_file(join(p, s.work, "b.txt"), "dest b\n", 0644);
	make_dir(join(p, s.work, "Images"), 0755);
	make_file(join(p, s.work, "Images/a.jpeg"), "a\n", 0644);
	make_file(join(p, s.dir, "source/a.txt"), "source a\n", 0644);
	make_file(join(p, s.dir, "source/b.txt"), "source b\n", 0644);
	make_file(join(p, s.dir, "source/c.txt"), "source c\n", 0644);
	join(files, s.data, "Trash/files");

	memset(&closed, 0, sizeof(closed));
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_open(&b, s.work) == 0, "open the view directory");
	CHECK_I(file_browser_total(&b), 24, "one directory and 23 files");
	CHECK_I(b.name_suffixes[0], 0, "no suffix filter after opening");

	/* The keyboard focus moves on its own: the page follows, the selection stays. */
	CHECK(file_browser_focus(&closed, 0) == -1, "focus without an open directory fails");
	CHECK_I(closed.error, 1, "focus without an open directory reports an error");
	CHECK(file_browser_focus(&b, find_index(&b, "f10.txt")) == 0, "focus(f10.txt)");
	CHECK_I(b.offset, FILE_PAGE, "the page of the focused entry is shown");
	CHECK_I(b.offset + b.selected, find_index(&b, "f10.txt"), "the focus is on f10.txt");
	CHECK_S(focused_name(&b), "f10.txt", "the focused row is f10.txt");
	CHECK_I(b.details, 0, "focus shows no details");
	CHECK_I(file_browser_selected_count(&b), 0, "focus selects nothing");
	CHECK_I(b.has_anchor, 0, "focus sets no anchor");
	CHECK_I(b.error, 0, "focus leaves no error");
	CHECK(file_browser_select_single(&b, 3) == 0, "select_single(3)");
	CHECK(file_browser_focus(&b, find_index(&b, "f12.txt")) == 0, "focus(f12.txt)");
	CHECK_I(file_browser_selected_count(&b), 1, "the selection survives focus");
	CHECK_I(file_browser_is_selected(&b, 3), 1, "the selected row is still selected");
	CHECK_I(file_browser_is_selected(&b, find_index(&b, "f12.txt")), 0, "the focused row is not selected");
	CHECK_I(b.select_anchor, 3, "the anchor survives focus");
	CHECK_I(b.offset + b.selected, find_index(&b, "f12.txt"), "the focus is on f12.txt");
	rc = file_browser_focus(&b, file_browser_total(&b));
	CHECK_I(rc, -1, "focus past the end fails");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "focus past the end names EINVAL");
	CHECK_I(b.offset + b.selected, find_index(&b, "f12.txt"), "the focus did not move past the end");
	CHECK_I(file_browser_selected_count(&b), 1, "the selection survives the failed focus");
	CHECK(file_browser_refresh(&b) == 0, "refresh clears the error");
	/* Without a selection the focused row is what an operation takes. */
	file_browser_select_clear(&b);
	CHECK_I(file_browser_selected_count(&b), 0, "nothing is selected");
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy with the focus and no selection");
	CHECK_I(b.clipboard_count, 1, "the focused row was copied");
	CHECK_S(b.clipboard[0], join(p, s.work, "f12.txt"), "the copied path is the focused row");
	file_browser_clipboard_clear(&b);

	/* The suffix filter keeps directories and the matching files, whatever the case. */
	CHECK(file_browser_set_suffixes(&b, ".jpg,.jpeg, png,WEBP") == 0, "set the suffixes");
	ORDER(&b, "Images", "notes.png", "page.webp", "Photo.JPG");
	CHECK_I(b.error, 0, "set_suffixes leaves no error");
	CHECK(file_browser_select_single(&b, 3) == 0, "select Photo.JPG under the filter");
	CHECK(file_browser_set_search(&b, "ph") == 0, "search under the filter");
	ORDER(&b, "Photo.JPG");
	CHECK_I(file_browser_selected_count(&b), 1, "the selection survives the search");
	CHECK(file_browser_set_search(&b, "") == 0, "clear the search");
	ORDER(&b, "Images", "notes.png", "page.webp", "Photo.JPG");
	CHECK(file_browser_set_suffixes(&b, NULL) == 0, "lift the filter with NULL");
	CHECK_I(file_browser_total(&b), 24, "every entry is back");
	CHECK_I(file_browser_selected_count(&b), 1, "the selection survives the filter");
	n = selected_names(&b, names, 32);
	CHECK(n == 1 && !strcmp(names[0], "Photo.JPG"), "Photo.JPG is the entry that stays selected");
	CHECK(file_browser_set_suffixes(&b, "") == 0, "lift the filter with an empty list");
	CHECK_I(file_browser_total(&b), 24, "an empty list shows every entry");
	/* A malformed list changes nothing and says why. */
	CHECK(file_browser_set_suffixes(&b, ".jpg,,.png") == -1, "an empty suffix is refused");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "an empty suffix names EINVAL");
	CHECK_I(file_browser_total(&b), 24, "the refused list left the listing alone");
	CHECK(file_browser_set_suffixes(&b, " ") == -1, "a blank suffix is refused");
	CHECK_I(file_browser_last_errno(&b), EINVAL, "a blank suffix names EINVAL");
	many[0] = '\0';
	for (int i = 0; i < 40; ++i)
		strcat(many, ".abcdefgh,");
	CHECK(file_browser_set_suffixes(&b, many) == -1, "a list longer than the buffer is refused");
	CHECK_I(file_browser_last_errno(&b), E2BIG, "a list longer than the buffer names E2BIG");
	CHECK_I(file_browser_total(&b), 24, "the long list left the listing alone");
	CHECK(file_browser_set_suffixes(&b, "jpg") == 0, "a suffix without its dot is accepted");
	ORDER(&b, "Images", "Photo.JPG");
	CHECK_I(b.error, 0, "a good list clears a former error");
	/* The filter holds across a refresh and across navigation. */
	make_file(join(p, s.work, "new.gif"), "g\n", 0644);
	make_file(join(p, s.work, "new.jpg"), "n\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh under the filter");
	ORDER(&b, "Images", "new.jpg", "Photo.JPG");
	CHECK(file_browser_set_suffixes(&b, ".jpg,.jpeg") == 0, "accept both JPEG suffixes");
	ORDER(&b, "Images", "new.jpg", "Photo.JPG");
	CHECK(file_browser_open_entry(&b, 0) == 0, "enter Images under the filter");
	ORDER(&b, "a.jpeg");
	CHECK(file_browser_up(&b) == 0, "back up under the filter");
	ORDER(&b, "Images", "new.jpg", "Photo.JPG");
	CHECK(file_browser_set_suffixes(&b, ".jpg") == 0, "keep only the short JPEG suffix again");
	ORDER(&b, "Images", "new.jpg", "Photo.JPG");
	CHECK(file_browser_set_suffixes(&closed, ".png") == 0, "set the suffixes without an open directory");
	CHECK_I(closed.error, 0, "setting the suffixes needs no open directory");
	CHECK(file_browser_set_suffixes(NULL, ".png") == -1, "set the suffixes without a browser");
	file_browser_select_all(&b);
	CHECK_I(file_browser_selected_count(&b), 3, "select all under the filter");
	CHECK(file_browser_set_suffixes(&b, NULL) == 0, "lift the filter with a selection");
	CHECK_I(file_browser_selected_count(&b), 3, "the selection survives lifting the filter");
	CHECK(selection_is(&b, "Images", "new.jpg", "Photo.JPG", (const char *)NULL), "the same three entries stay selected");
	file_browser_select_clear(&b);
	CHECK(file_browser_refresh(&b) == 0, "refresh without the filter");
	CHECK_I(file_browser_total(&b), 26, "the two new files are listed again");
	unlink(join(p, s.work, "new.gif"));
	unlink(join(p, s.work, "new.jpg"));
	CHECK(file_browser_refresh(&b) == 0, "refresh after removing the two new files");
	CHECK_I(file_browser_total(&b), 24, "the directory is as it was");

	/* Whether a name is taken does not depend on what the listing shows. */
	CHECK(file_browser_name_exists(&b, "f00.txt") == 1, "f00.txt exists");
	CHECK(file_browser_name_exists(&b, "Images") == 1, "a directory is a taken name too");
	CHECK(file_browser_name_exists(&b, "missing.txt") == 0, "missing.txt is free");
	CHECK(file_browser_name_exists(&b, "") == -1, "an empty name is no name");
	CHECK(file_browser_name_exists(&b, NULL) == -1, "NULL is no name");
	CHECK(file_browser_name_exists(&closed, "f00.txt") == -1, "no open directory to look in");
	CHECK(file_browser_name_exists(NULL, "f00.txt") == -1, "no browser to ask");
	make_file(join(p, s.work, ".hidden"), "h\n", 0644);
	CHECK(!HAS(&b, ".hidden"), "a hidden file is not listed");
	CHECK(file_browser_name_exists(&b, ".hidden") == 1, "a hidden file is still a taken name");
	CHECK(file_browser_set_suffixes(&b, ".png") == 0, "filter the listing down to PNG");
	CHECK(!HAS(&b, "f00.txt"), "f00.txt is filtered out");
	CHECK(file_browser_name_exists(&b, "f00.txt") == 1, "a filtered-out file is still a taken name");
	CHECK(file_browser_set_suffixes(&b, NULL) == 0, "lift the filter");

	/* Paste conflicts count the clipboard entries that meet an existing name. */
	CHECK_I(file_browser_paste_conflicts(&b, first), 0, "no clipboard, no conflict");
	CHECK_S(first, "", "no conflicting name without a clipboard");
	CHECK_I(file_browser_paste_conflicts(&closed, first), 0, "no open directory, no conflict");
	CHECK_I(file_browser_paste_conflicts(NULL, first), 0, "no browser, no conflict");
	CHECK(file_browser_navigate(&b, join(q, s.dir, "source")) == 0, "navigate to the source");
	file_browser_select_all(&b);
	CHECK(file_browser_clipboard_copy(&b) == 0, "copy the three source files");
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the destination");
	CHECK_I(file_browser_paste_conflicts(&b, first), 2, "a.txt and b.txt are taken, c.txt is free");
	CHECK_S(first, "a.txt", "the first conflicting name is a.txt");
	CHECK_I(file_browser_paste_conflicts(&b, NULL), 2, "the name is optional");
	CHECK(file_browser_set_suffixes(&b, ".png") == 0, "filter the listing down to PNG");
	CHECK_I(file_browser_paste_conflicts(&b, first), 2, "the count does not depend on the listing");
	CHECK_S(first, "a.txt", "nor does the first name");
	CHECK(file_browser_set_suffixes(&b, NULL) == 0, "lift the filter");
	rc = file_browser_clipboard_paste(&b, FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 1, 2, join(p, s.work, "c.txt"), "paste with the two conflicts skipped");
	CHECK(text_is(join(p, s.work, "a.txt"), "dest a\n"), "a.txt was skipped");
	CHECK(text_is(join(p, s.work, "c.txt"), "source c\n"), "c.txt was pasted");
	CHECK_I(file_browser_paste_conflicts(&b, first), 3, "c.txt is taken as well now");
	CHECK_I(file_browser_selected_count(&b), 0, "paste selected nothing");
	CHECK(file_browser_select_single(&b, find_index(&b, "a.txt")) == 0, "select a.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "b.txt")) == 0, "add b.txt");
	CHECK(file_browser_clipboard_cut(&b) == 0, "cut a.txt and b.txt where they lie");
	CHECK_I(file_browser_paste_conflicts(&b, first), 0, "a cut entry pasted where it lies is no conflict");
	CHECK_S(first, "", "no name without a conflict");
	file_browser_clipboard_clear(&b);
	CHECK_I(file_browser_paste_conflicts(&b, first), 0, "a cleared clipboard has no conflict");

	/* The sidebar asks how full the trash is. */
	CHECK_I(file_browser_trash_count(&b), 0, "the trash starts empty");
	CHECK_I(file_browser_trash_count(&closed), 0, "a browser that never opened finds the same trash");
	CHECK_I(file_browser_trash_count(NULL), 0, "no browser, no count");
	rc = file_browser_trash_entry(&b, "plain", &r);
	expect_ok(rc, &r, &b, 1, 0, NULL, "trash plain");
	CHECK_I(file_browser_trash_count(&b), 1, "one entry in the trash");
	CHECK_I(file_browser_trash_count(&closed), 1, "another browser counts it as well");

	/* Whether the place a trashed entry came from is taken again. */
	CHECK(file_browser_restore_conflict(&b, "plain") == 0, "the place plain came from is free again");
	make_file(join(p, s.work, "plain"), "new plain\n", 0644);
	CHECK(file_browser_restore_conflict(&b, "plain") == 1, "plain is taken again in its old directory");
	CHECK(file_browser_restore_conflict(&b, "no-such-entry") == -1, "an entry that is not in the trash cannot be restored");
	CHECK(file_browser_restore_conflict(&b, "") == -1, "an empty name is no entry");
	CHECK(file_browser_restore_conflict(&b, NULL) == -1, "NULL is no entry");
	CHECK(file_browser_restore_conflict(NULL, "plain") == -1, "no browser, no answer");
	rc = file_browser_trash_entry(&b, "plain", &r);
	expect_ok(rc, &r, &b, 1, 0, NULL, "trash plain a second time");
	CHECK_I(file_browser_trash_count(&b), 2, "two entries in the trash");
	CHECK(file_browser_restore_conflict(&b, "plain (2)") == 0, "the second copy is told apart by its name in the trash");

	file_browser_select_clear(&b);
	CHECK(file_browser_select_single(&b, find_index(&b, "a.txt")) == 0, "select a.txt");
	CHECK(file_browser_select_toggle(&b, find_index(&b, "b.txt")) == 0, "add b.txt");
	rc = file_browser_trash_selected(&b, &r);
	expect_ok(rc, &r, &b, 2, 0, NULL, "trash a.txt and b.txt");
	CHECK_I(file_browser_trash_count(&b), 4, "four entries in the trash");
	CHECK(file_browser_restore_conflict(&b, "a.txt") == 0, "a.txt can go back where it was");
	make_file(join(p, s.work, "a.txt"), "in the way\n", 0644);
	CHECK(file_browser_restore_conflict(&b, "a.txt") == 1, "something took the place of a.txt");
	CHECK(file_browser_goto_place(&b, FILE_PLACE_TRASH) == 0, "goto_place(trash)");
	rc = file_browser_restore_entry(&b, "a.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "a.txt"), "restore a.txt");
	CHECK(text_is(join(p, s.work, "a.txt"), "dest a\n"), "the restored a.txt replaced the one in the way");
	/* W4: the entry that was in the way went into the Trash before the
	 * restored one took the name — under a fresh name, the restored
	 * entry's own still being there at that moment. */
	CHECK(text_is(join(p, files, "a (2).txt"), "in the way\n") &&
	      exists(join(p, s.data, "Trash/info/a (2).txt.trashinfo")),
	      "the entry that was in the way waits in the Trash, with its record");
	CHECK(file_browser_restore_conflict(&b, "a.txt") == -1, "a restored entry is no longer in the trash");
	/* W4: the restore took one entry out and put one in: four stay. */
	CHECK_I(file_browser_trash_count(&b), 4, "restoring takes an entry out");
	rc = file_browser_delete_entry(&b, "b.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(p, files, "b.txt"), "delete b.txt for good");
	CHECK_I(file_browser_trash_count(&b), 3, "deleting for good takes an entry out");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, &b, 3, 0, files, "empty the trash");
	CHECK_I(file_browser_trash_count(&b), 0, "an emptied trash counts 0");
	CHECK_I(file_browser_trash_count(&closed), 0, "the other browser sees it empty too");

	file_browser_close(&b);
	CHECK_I(b.name_suffixes[0], 0, "close lifts the suffix filter");
	file_browser_close(&closed);
}

/* -------------------------------------------------------------------------
 * Main
 * ------------------------------------------------------------------------- */

/* Looks for a writable directory on another filesystem for the cross-filesystem cases. */
static void find_cross_dir(void)
{
	const char *candidates[3];
	const char *runtime = getenv("XDG_RUNTIME_DIR");
	struct stat root_st, st;
	size_t n = 0;

	if (stat(root_dir, &root_st) != 0)
		die("cannot stat %s: %s", root_dir, strerror(errno));
	candidates[n++] = "/dev/shm";
	candidates[n++] = "/run/shm";
	if (runtime && runtime[0] == '/')
		candidates[n++] = runtime;
	for (size_t i = 0; i < n; ++i) {
		if (stat(candidates[i], &st) != 0 || !S_ISDIR(st.st_mode) || st.st_dev == root_st.st_dev)
			continue;
		if (access(candidates[i], W_OK | X_OK) != 0)
			continue;
		if (snprintf(cross_dir, sizeof(cross_dir), "%s/aik-file-ops-%ld", candidates[i], (long)getpid()) >=
		    (int)sizeof(cross_dir))
			continue;
		if (make_dirs(cross_dir, 0700) == 0) {
			char real[PATH_MAX];

			if (realpath(cross_dir, real) != NULL)
				snprintf(cross_dir, sizeof(cross_dir), "%s", real);
			return;
		}
		cross_dir[0] = '\0';
	}
}
/* -------------------------------------------------------------------------
 * Overwrite safety and trash record safety (FIX-04)
 * ------------------------------------------------------------------------- */

/* A failed operation whose error path is too long to quote in whole: the
 * result carries the errno, and the message carries only its beginning. */
static void expect_fail_long_path(int rc, const struct file_op_result *r, const struct file_browser *b,
				  int err, const char *what)
{
	CHECK_I(rc, -1, what);
	CHECK_I(r->ok, 0, what);
	CHECK_I(r->failed, 1, what);
	CHECK_I(r->succeeded, 0, what);
	CHECK_I(r->skipped, 0, what);
	CHECK_I(r->err_no, err, what);
	CHECK(r->message[0] != '\0', "%s: a message is left behind", what);
	if (b)
		CHECK_I(file_browser_last_errno(b), err, what);
}

/* Every entry below `path`, the path itself not counted (0 when it is gone). */
static size_t count_tree(const char *path)
{
	struct stat st;
	DIR *dir;
	struct dirent *de;
	size_t n = 0;
	char child[PATH_MAX];

	if (lstat(path, &st) != 0)
		return 0;
	if (!S_ISDIR(st.st_mode))
		return 0;	/* nothing lies below a file */
	dir = opendir(path);
	if (!dir)
		return 0;
	while ((de = readdir(dir)) != NULL) {
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		n += count_tree(join(child, path, de->d_name)) + 1;
	}
	closedir(dir);
	return n;
}

/* The remains of a tree whose removal failed halfway: at the source's own
 * path after an atomic exchange, else in the temporary directories the
 * operation leaves beside the target. Either way the entries below the name
 * are what is measured, so both shapes give the same count. */
static size_t debris_count(const char *src_path, const char *dst_parent)
{
	struct name_list l;
	size_t n = 0;

	n += count_tree(src_path);
	list_dir(dst_parent, &l);
	for (size_t i = 0; i < l.count; ++i) {
		char child[PATH_MAX];

		if (strncmp(l.items[i], ".aik-dir-", 9) != 0)
			continue;
		n += count_tree(join(child, dst_parent, l.items[i]));
	}
	free_names(&l);
	return n;
}

static void disarm_faults(void)
{
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_STAGE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_RACE_TWIN, 0);
}

/* Four files and a directory with one file, whose names carry `mark`, so two
 * such trees differ in content but not in shape. */
static void make_tree_marked(const char *dir, const char *mark)
{
	char p[PATH_MAX], q[PATH_MAX], text[64];

	snprintf(text, sizeof(text), "a for %s\n", mark);
	make_file(join(p, dir, "a.txt"), text, 0644);
	make_file(join(p, dir, "b.txt"), mark, 0644);
	make_file(join(p, dir, "c.txt"), mark, 0644);
	make_dir(join(p, dir, "sub"), 0755);
	make_file(join(q, dir, "sub/d.txt"), mark, 0644);
}

/* A chain of `levels` directories below `root`, a file at the bottom: deeper
 * than the engine is allowed to climb. Returns the file at the bottom. The
 * walkers below go down step by step, not by recursion: the snapshot helpers
 * keep a 64 KiB buffer on every frame and a chain like this would take the
 * stack down with it. */
static const char *make_deep_chain(const char *root, int levels, char out[PATH_MAX])
{
	char cur[PATH_MAX], next[PATH_MAX];

	join(cur, root, "d00");
	make_dir(cur, 0755);
	for (int i = 1; i < levels; ++i) {
		char leaf[16];

		snprintf(leaf, sizeof(leaf), "d%d", i);
		join(next, cur, leaf);
		make_dir(next, 0755);
		memcpy(cur, next, strlen(next) + 1);
	}
	join(out, cur, "f.txt");
	make_file(out, "deep\n", 0644);
	return out;
}

/* Whether the chain under `root` is whole: every directory of the `levels`
 * there, each holding only the next one, and the file at the bottom. */
static int deep_chain_ok(const char *root, int levels)
{
	char cur[PATH_MAX], next[PATH_MAX];
	struct name_list l;
	int ok = 1;

	join(cur, root, "d00");
	for (int i = 0; ok && i < levels; ++i) {
		if (i) {
			char leaf[16];

			snprintf(leaf, sizeof(leaf), "d%d", i);
			join(next, cur, leaf);
			memcpy(cur, next, strlen(next) + 1);
		}
		if (!is_dir(cur))
			return 0;
		list_dir(cur, &l);
		ok = l.count == 1;
		free_names(&l);
	}
	join(next, cur, "f.txt");
	return ok && text_is(next, "deep\n");
}

static void write_record(const char *info_dir, const char *entry, const char *record)
{
	char path[PATH_MAX * 2];

	snprintf(path, sizeof(path), "%s/%s.trashinfo", info_dir, entry);
	make_file(path, record, 0600);
}

static void test_overwrite_safety(void)
{
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	char p[PATH_MAX], q[PATH_MAX], v[PATH_MAX];
	char refdir[PATH_MAX], refdir2[PATH_MAX], refx1[PATH_MAX], refx2[PATH_MAX];
	char files[PATH_MAX], info[PATH_MAX];
	char deep_file[PATH_MAX];
	char oldpath[PATH_MAX], srcdeep[PATH_MAX];
	struct stat a, c;
	size_t ops_total;
	int rc;

	sandbox(&s, "12-overwrite-safety");
	join(refdir, s.dir, "ref");
	join(refdir2, s.dir, "ref2");
	make_dir(refdir, 0755);
	make_dir(refdir2, 0755);
	make_dir(join(p, s.dir, "other"), 0755);
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");
	disarm_faults();
	CHECK(file_browser_trash_dir(&b, files, info) == 0, "the sandbox trash resolves");

	/* --- A tree deeper than the engine climbs. W4: a replace no longer
	 * takes the old tree down — on the same filesystem it goes into the
	 * Trash by one rename, however deep — so the move and the rename go
	 * through where they used to be refused. (Emptying the Trash of such a
	 * tree is still beyond the engine, as it always was for a tree that
	 * deep: the test takes that one down by hand.) A copy of a file onto
	 * the folder still replaces nothing. --- */
	make_deep_chain(join(q, s.work, "dst"), 130, deep_file);
	CHECK(deep_chain_ok(join(p, s.work, "dst"), 130), "the deep chain is built");

	make_dir(join(p, s.dir, "other2"), 0755);
	make_dir(join(q, s.dir, "other2/dst"), 0755);
	make_file(join(p, join(q, s.dir, "other2"), "dst/f.txt"), "S\n", 0644);
	rc = file_browser_move_path(&b, join(p, s.dir, "other2/dst"), s.work, FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "dst"), "a move onto a tree deeper than the engine climbs");
	CHECK(text_is(join(p, s.work, "dst/f.txt"), "S\n"), "the moved folder holds the name");
	join(q, files, "dst");
	CHECK(deep_chain_ok(q, 130), "the deep tree stands whole in the Trash after the move");
	CHECK(exists(join(p, info, "dst.trashinfo")), "with its record");
	rc = file_browser_empty_trash(&b, &r);
	expect_fail_long_path(rc, &r, &b, ELOOP, "emptying the Trash of a tree that deep is still refused");
	CHECK(deep_chain_ok(q, 130), "the refused sweep left the deep tree whole");
	rm_rf(q);
	(void)unlink(join(p, info, "dst.trashinfo"));
	CHECK_I(file_browser_trash_count(&b), 0, "the Trash is empty once the test took the deep tree down");

	rm_rf(join(p, s.work, "dst"));
	make_deep_chain(join(q, s.work, "dst"), 130, deep_file);
	CHECK(deep_chain_ok(join(p, s.work, "dst"), 130), "the deep chain is built again");
	make_dir(join(p, s.work, "src"), 0755);
	make_file(join(q, s.work, "src/f.txt"), "S\n", 0644);
	rc = file_browser_rename(&b, "src", "dst", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(p, s.work, "dst"), "a rename onto a tree deeper than the engine climbs");
	CHECK(text_is(join(p, s.work, "dst/f.txt"), "S\n"), "the renamed folder holds the name");
	join(q, files, "dst");
	CHECK(deep_chain_ok(q, 130), "the deep tree stands whole in the Trash after the rename");
	rm_rf(q);
	(void)unlink(join(p, info, "dst.trashinfo"));
	CHECK_I(file_browser_trash_count(&b), 0, "and the Trash is empty again");
	/* work/src is the source of the rename cases further down: it stands
	 * again, and the deep tree is back at the name for the copy. */
	rm_rf(join(p, s.work, "dst"));
	make_deep_chain(join(q, s.work, "dst"), 130, deep_file);
	make_dir(join(p, s.work, "src"), 0755);
	make_file(join(q, s.work, "src/f.txt"), "S\n", 0644);
	CHECK(deep_chain_ok(join(p, s.work, "dst"), 130) && text_is(join(p, s.work, "src/f.txt"), "S\n"),
	      "the deep tree and work/src stand for what follows");

	make_file(join(p, s.dir, "other/dst"), "F\n", 0644);
	rc = file_browser_copy_path(&b, join(p, s.dir, "other/dst"), s.work, FILE_CONFLICT_OVERWRITE, &r);
	/* A copy of a file onto a folder replaces nothing, however deep the
	 * folder is: the pair is skipped before the engine would have to
	 * climb it, and both sides stand whole. */
	CHECK_I(rc, 0, "a copy of a file onto a tree deeper than the engine climbs skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK(strstr(r.message, "文件夹") != NULL, "the result says why: %s", r.message);
	CHECK(deep_chain_ok(join(p, s.work, "dst"), 130), "the deep tree stands whole after the skipped copy");
	CHECK(text_is(join(p, s.dir, "other/dst"), "F\n"), "the copied file stands whole too");
	check_no_temp_files(s.work, "the skipped copy leaves no temporary names");

	/* --- W4：「替换」= 旧项进回收站、新项落到名下、然后删源。源删除
	 * 中途失败：目标上是新内容，旧树整棵在回收站里，源树删了一半，
	 * 按失败计。 --- */
	join(oldpath, s.dir, "other2/old");
	make_dir(oldpath, 0755);
	make_tree_marked(oldpath, "new ");
	make_dir(join(p, s.work, "old"), 0755);
	make_tree_marked(join(p, s.work, "old"), "old ");
	keep_reference(oldpath, join(q, refdir, "srcmark"));
	keep_reference(join(p, s.work, "old"), join(q, refdir, "oldmark"));
	ops_total = count_tree(join(p, s.work, "old")) + 1;	/* entries, then the directory itself */
	CHECK_I(ops_total, 6, "the old tree counts five entries and its own removal");

	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 3);
	rc = file_browser_move_path(&b, oldpath, s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
	/* 同盘替换没有中途删除步骤：旧树 rename 进回收站、源 rename 落名，
	 * 都不经过删除，REMOVE_NTH 无处触发，替换完整成功。 */
	expect_replaced(rc, &r, &b, join(p, s.work, "old"), "the replace completes without a halfway removal");
	CHECK_TREE(join(q, refdir, "srcmark"), join(p, s.work, "old"), "the new content sits whole at the target");
	CHECK_TREE(join(q, refdir, "oldmark"), join(p, files, "old"),
		   "the replaced old tree sits whole in the Trash");
	CHECK(!exists(oldpath), "the source moved to the target");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, NULL, 1, 0, NULL, "empty the Trash of the replaced old tree");

	/* --- 新项落名失败（注入 PLACE 故障）：旧项从回收站放回原地，新旧
	 * 双方都原样，按失败计。 --- */
	rm_rf(oldpath);
	rm_rf(join(p, s.work, "old"));
	make_dir(oldpath, 0755);
	make_tree_marked(oldpath, "new ");
	make_dir(join(p, s.work, "old"), 0755);
	make_tree_marked(join(p, s.work, "old"), "old ");
	keep_reference(oldpath, join(q, refdir2, "srcmark"));
	keep_reference(join(p, s.work, "old"), join(q, refdir2, "oldmark"));

	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_move_path(&b, oldpath, s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	expect_fail(rc, &r, &b, EIO, join(p, s.work, "old"), "a failure while the source is put in place");
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands again at its place");
	CHECK_TREE(join(q, refdir2, "srcmark"), oldpath, "the source stands again where it was");
	check_no_temp_files(s.work, "a restored failure leaves no temporary names");

	/* --- 交换旧的「步到旁边」机制已被回收站取代：替换如今成功，旧树
	 * 整棵进了回收站，源与目标各就各位。 --- */
	file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 1);
	rc = file_browser_move_path(&b, oldpath, s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 0);
	expect_replaced(rc, &r, &b, join(p, s.work, "old"), "the replace succeeds into the Trash");
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, files, "old"),
		   "the old target stands whole in the Trash");
	CHECK(!exists(oldpath), "the source moved to the target name");
	check_no_temp_files(s.work, "the trash replace leaves no temporary names");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, NULL, 1, 0, NULL, "empty the Trash of the swapped-out old tree");
	/* 重建 work/old 的旧内容并重留参照（重建的 mtime 是新的，参照必须
	 * 与之一致，CHECK_TREE 才能通过）。 */
	rm_rf(join(p, s.work, "old"));
	make_dir(join(p, s.work, "old"), 0755);
	make_tree_marked(join(p, s.work, "old"), "old ");
	rm_rf(join(q, refdir2, "oldmark"));
	keep_reference(join(p, s.work, "old"), join(q, refdir2, "oldmark"));

	/* --- The rename of a directory onto a directory, the same way: the
	 * source here is work/src, refed before the attempt. --- */
	keep_reference(join(p, s.work, "src"), join(q, refdir2, "srcrename"));
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 1);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_rename(&b, "src", "old", FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	expect_fail(rc, &r, &b, EIO, join(p, s.work, "old"), "a rename of a directory that cannot be put in place");
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands at its place");
	CHECK_TREE(join(q, refdir2, "srcrename"), join(p, s.work, "src"), "the renamed source stands where it was");
	check_no_temp_files(s.work, "the refused rename leaves no temporary names");

	/* --- A file renamed onto a directory: the pair is skipped before any
	 * exchange is tried, whatever faults wait there. --- */
	rm_rf(join(p, s.work, "src"));
	make_file(join(p, s.work, "src"), "F\n", 0644);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 1);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_rename(&b, "src", "old", FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	CHECK_I(rc, 0, "a file renamed onto a directory skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing was renamed");
	CHECK_I(r.skipped, 1, "the rename counts as skipped");
	CHECK(strstr(r.message, "文件夹") != NULL, "the result says why: %s", r.message);
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands at its place");
	CHECK(text_is(join(p, s.work, "src"), "F\n"), "the renamed file stands where it was");
	check_no_temp_files(s.work, "the skipped file rename leaves no temporary names");

	/* --- A copied file onto a directory: the pair is skipped before any
	 * replacement is attempted (the armed faults never fire), so the old
	 * target and the source stand whole whatever the faults would have
	 * done. --- */
	make_file(join(p, s.dir, "other/old"), "C\n", 0644);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 1);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_copy_path(&b, join(p, s.dir, "other/old"), s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_EXCHANGE, 0);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	CHECK_I(rc, 0, "a copied file onto a directory skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.failed, 0, "and nothing failed");
	CHECK_I(r.succeeded, 0, "nothing arrived");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK(strstr(r.message, "文件夹") != NULL, "the result says why: %s", r.message);
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands at its place");
	CHECK(text_is(join(p, s.dir, "other/old"), "C\n"), "the copied file stands where it was");
	check_no_temp_files(s.work, "the skipped copy leaves no temporary names");

	/* --- A copied link onto a directory: the same refusal, faults or
	 * not. --- */
	if (unlink(join(p, s.dir, "other/old")) != 0)
		die("cannot drop other/old: %s", strerror(errno));
	join(v, s.dir, "other/dst");
	if (symlink(v, join(p, s.dir, "other/old")) != 0)
		die("cannot make the link: %s", strerror(errno));
	file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 1);
	rc = file_browser_copy_path(&b, join(p, s.dir, "other/old"), s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 0);
	CHECK_I(rc, 0, "a copied link onto a directory skips");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands at its place");
	check_no_temp_files(s.work, "the skipped link copy leaves no temporary names");
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
	rc = file_browser_copy_path(&b, join(p, s.dir, "other/old"), s.work, FILE_CONFLICT_OVERWRITE, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
	CHECK_I(rc, 0, "a copied link onto a directory skips whatever the faults");
	CHECK_I(r.ok, 1, "the skip is a success");
	CHECK_I(r.skipped, 1, "the pair counts as skipped");
	CHECK_TREE(join(q, refdir2, "oldmark"), join(p, s.work, "old"), "the old target stands at its place");
	check_no_temp_files(s.work, "the skipped link placement leaves no temporary names");
	if (unlink(join(p, s.dir, "other/old")) != 0)
		die("cannot drop the link: %s", strerror(errno));

	/* --- Across filesystems: the finished copy is never taken away. --- */
	if (cross_dir[0]) {
		char xold[PATH_MAX], xsrc[PATH_MAX];

		join(xold, cross_dir, "xold");
		join(xsrc, s.work, "xold");	/* the name the move lands on */
		make_dir(xold, 0755);
		make_dir(xsrc, 0755);
		make_tree_marked(xold, "xold ");
		make_tree_marked(xsrc, "xsrc ");
		join(refx1, s.dir, "ref-xold");
		join(refx2, s.dir, "ref-xsrc");
		keep_reference(xold, refx1);
		keep_reference(xsrc, refx2);
		if (stat(xsrc, &a) != 0 || stat(xold, &c) != 0)
			die("cannot stat the cross source and destination: %s", strerror(errno));
		if (a.st_dev == c.st_dev) {
			++g_skip;
			puts("SKIP the cross-filesystem overwrite cases: both directories are on one filesystem");
		} else {
			printf("     cross-filesystem overwrite: source st_dev %lu, destination st_dev %lu\n",
			       (unsigned long)a.st_dev, (unsigned long)c.st_dev);
			ops_total = count_tree(xold) + 1;

			/* W4：交换「步到旁边」已被回收站取代——旧树复制着进回收
			 * 站（跨设备），替换成功，源随之移走。 */
			file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 1);
			rc = file_browser_move_path(&b, xsrc, cross_dir, FILE_CONFLICT_OVERWRITE, &r);
			file_browser_test_arm_fault(FILE_TEST_FAULT_SWAP_OLD, 0);
			expect_replaced(rc, &r, &b, xold, "the cross replace succeeds into the Trash");
			CHECK_TREE(refx1, join(p, files, "xold"),
				   "the old cross tree stands whole in the Trash");
			CHECK(!exists(xsrc), "the source moved to the target");
			check_no_temp_files(cross_dir, "no temporary names survive the trash cross replace");

			/* 每一轮重建源（上一轮的替换已把源移走），参照随源重建
			 * 重留，mtimes 一致。 */
			rm_rf(xsrc);
			make_dir(xsrc, 0755);
			make_tree_marked(xsrc, "xsrc ");
			rm_rf(refx2);
			keep_reference(xsrc, refx2);

			file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 1);
			rc = file_browser_move_path(&b, xsrc, cross_dir, FILE_CONFLICT_OVERWRITE, &r);
			file_browser_test_arm_fault(FILE_TEST_FAULT_PLACE, 0);
			expect_fail(rc, &r, &b, EIO, xold, "a cross move when the copy cannot be put in place");
			CHECK_TREE_CONTENT(refx2, xold, "the landed tree stands at the target");
			CHECK_TREE_CONTENT(refx2, xsrc, "the source stands whole");
			check_no_temp_files(cross_dir, "no temporary names survive the refused cross placement");

			/* 源删除中途失败（注入 REMOVE_NTH，先跳过回收站里旧树
			 * 的删除步骤）：替换已完整成功（新内容在目标、旧树
			 * 整棵在回收站），源树删了一半，按失败计。 */
			rm_rf(xsrc);
			make_dir(xsrc, 0755);
			make_tree_marked(xsrc, "xsrc ");
			rm_rf(refx2);
			keep_reference(xsrc, refx2);
			file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, ops_total + 2);
			rc = file_browser_move_path(&b, xsrc, cross_dir, FILE_CONFLICT_OVERWRITE, &r);
			file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
			expect_fail(rc, &r, NULL, EIO, NULL, "the cross source removal fails halfway after the replace");
			CHECK_TREE_CONTENT(refx2, xold, "the finished copy sits whole at the target");
			CHECK(text_is(join(p, files, "xold (2)/a.txt"), "a for xsrc \n") &&
			      text_is(join(p, files, "xold (2)/b.txt"), "xsrc "),
			      "the replaced old tree sits whole in the Trash");
			CHECK_I(debris_count(join(p, cross_dir, "no-such"), cross_dir), 0,
				"the remains of the source tree are confined to the source");
			CHECK_I(debris_count(xsrc, s.work), ops_total - 2,
				"the source tree keeps its untouched remains at home");
			rc = file_browser_empty_trash(&b, &r);
			expect_ok(rc, &r, NULL, 2, 0, NULL, "empty the Trash of the two replaced cross trees");
		}
		rm_rf(xold);
		rm_rf(xsrc);
		rm_rf(refx1);
		rm_rf(refx2);
	} else {
		++g_skip;
		puts("SKIP the cross-filesystem overwrite cases: no second filesystem available");
	}

	/* --- A copy that this run created is taken back when the copy fails. --- */
	join(srcdeep, s.work, "srcdeep");
	make_dir(srcdeep, 0755);
	make_deep_chain(srcdeep, 130, deep_file);
	rc = file_browser_copy_path(&b, srcdeep, join(p, s.dir, "other"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail_long_path(rc, &r, &b, ELOOP, "a copy that fails deep inside a fresh target");
	{
		struct name_list l;

		list_dir(join(p, s.dir, "other"), &l);
		CHECK_I(list_count_prefix(&l, "srcdeep"), 0, "no half copy survives the failed copy");
		free_names(&l);
	}
	check_no_temp_files(join(p, s.dir, "other"), "the failed copy leaves no temporary names");
	rm_rf(srcdeep);

	/* --- A merge that fails halfway keeps what the target had. --- */
	make_dir(join(p, s.work, "mergesrc"), 0755);
	make_file(join(q, s.work, "mergesrc/new.txt"), "NEW\n", 0644);
	make_deep_chain(join(v, join(p, s.work, "mergesrc"), "chain"), 130, deep_file);
	make_dir(join(p, s.dir, "other/mergesrc"), 0755);
	make_file(join(q, s.dir, "other/mergesrc/keep.txt"), "KEPT\n", 0644);
	rc = file_browser_copy_path(&b, join(p, s.work, "mergesrc"), join(q, s.dir, "other"), FILE_CONFLICT_OVERWRITE, &r);
	expect_fail_long_path(rc, &r, &b, ELOOP, "a merge that fails deep inside");
	CHECK(text_is(join(p, s.dir, "other/mergesrc/keep.txt"), "KEPT\n"), "what the target had is kept");
	rm_rf(join(p, s.dir, "other/mergesrc"));
	rm_rf(join(p, s.work, "mergesrc"));

	/* --- Emptying the trash reports a sweep that cannot finish, and a
	 * second sweep finishes the work. --- */
	make_file(join(p, s.work, "sweep.txt"), "sweep\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating sweep.txt");
	rc = file_browser_trash_entry(&b, "sweep.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, NULL, "trash sweep.txt");
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 1);
	rc = file_browser_empty_trash(&b, &r);
	file_browser_test_arm_fault(FILE_TEST_FAULT_REMOVE_NTH, 0);
	expect_fail(rc, &r, &b, EIO, join(p, s.data, "Trash/files/sweep.txt"), "emptying the trash when a removal fails");
	CHECK(exists(join(p, s.data, "Trash/files/sweep.txt")), "the entry the removal stumbled on is still there");
	rc = file_browser_empty_trash(&b, &r);
	expect_ok(rc, &r, &b, 1, 0, NULL, "the second sweep empties the trash");

	file_browser_close(&b);
}

static void test_trash_record_safety(void)
{
	static const struct {
		const char *what;
		const char *record;
	} broken[] = {
		{ "a record without a Path=", "[Trash Info]\nDeletionDate=2020-01-01T00:00:00\n" },
		{ "a record cut off after Path=", "[Trash Info]\nPath=" },
		{ "a record with a truncated escape", "[Trash Info]\nPath=%E5%9\n" },
		{ "a record of another section", "[Mozilla]\nPath=/somewhere/x.txt\n" },
		{ "an empty Path=", "[Trash Info]\nPath=\n" },
		{ "a Path of no words", "[Trash Info]\nPath=%20%20\n" },
	};
	static struct {
		const char *what;
		const char *record;
		int fails_at_parse;
	} hostile[] = {
		{ "a relative path with ..", "[Trash Info]\nPath=../../escaped.txt\n", 1 },
		{ "a plain relative path", "[Trash Info]\nPath=escaped.txt\n", 1 },
		{ "an absolute path with ..", "[Trash Info]\nPath=/tmp/../etc/passwd\n", 1 },
		{ "a .. written in escapes", "[Trash Info]\nPath=%2E%2E/escaped.txt\n", 1 },
		{ "an empty segment", NULL, 1 },
		{ "a trailing slash", NULL, 1 },
		{ "the root itself", "[Trash Info]\nPath=/\n", 1 },
		{ "a path that is not text", "[Trash Info]\nPath=/%FF%FE.txt\n", 1 },
	};
	static struct {
		const char *what;
		const char *record;
	} inside[] = {
		{ "a place inside Trash/files", NULL },
		{ "Trash/files itself", NULL },
		{ "a place inside Trash/info", NULL },
		{ "the directory that holds the trash", NULL },
	};
	struct sandbox s;
	struct file_browser b;
	struct file_op_result r;
	struct file_trash_info tinfo;
	char p[PATH_MAX], q[PATH_MAX], record[PATH_MAX * 2], seg_record[PATH_MAX * 2], trail_record[PATH_MAX * 2];
	char files[PATH_MAX], info[PATH_MAX];
	struct name_list before_dir, after_dir, before_work, after_work;
	struct name_list before_files, after_files, before_info, after_info;
	int rc;

	sandbox(&s, "13-trash-records");
	join(files, s.data, "Trash/files");
	join(info, s.data, "Trash/info");
	memset(&b, 0, sizeof(b));
	CHECK(file_browser_navigate(&b, s.work) == 0, "navigate to the work directory");

	/* The entry every record below is tried against. */
	make_file(join(p, s.work, "victim.txt"), "V\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh after creating victim.txt");
	rc = file_browser_trash_entry(&b, "victim.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "victim.txt"), "trash victim.txt");

	/* A decoy outside the work tree, named by a hand-edited record. */
	make_file(join(p, s.dir, "decoy.txt"), "DECOY\n", 0644);
	snprintf(record, sizeof(record), "[Trash Info]\nPath=%s\nDeletionDate=2026-12-09T00:00:00\n",
		 join(q, s.dir, "decoy.txt"));
	write_record(info, "victim.txt", record);
	rc = file_browser_trash_info(&b, "victim.txt", &tinfo);
	CHECK(rc == 0 && !strcmp(tinfo.original_path, join(q, s.dir, "decoy.txt")),
	      "a record naming a file outside the tree is still read (rc %d)", rc);
	rc = file_browser_restore_conflict(&b, "victim.txt");
	CHECK_I(rc, 1, "restore_conflict sees the decoy a restore would meet");

	rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(q, s.dir, "decoy.txt"), "restore with SKIP onto the decoy's place");
	CHECK(text_is(join(p, s.dir, "decoy.txt"), "DECOY\n"), "the decoy is untouched by SKIP");
	CHECK(exists(join(p, files, "victim.txt")) && exists(join(p, info, "victim.txt.trashinfo")),
	      "SKIP keeps the entry and its record");

	rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, s.dir, "decoy (2).txt"), "restore with AUTORENAME beside the decoy");
	CHECK(text_is(join(p, s.dir, "decoy.txt"), "DECOY\n"), "the decoy is untouched by AUTORENAME");
	CHECK(text_is(join(p, s.dir, "decoy (2).txt"), "V\n"), "the entry came back beside it, whole");
	CHECK(!exists(join(p, files, "victim.txt")) && !exists(join(p, info, "victim.txt.trashinfo")),
	      "AUTORENAME empties the trash entry");
	if (unlink(join(p, s.dir, "decoy (2).txt")) != 0)
		die("cannot drop the restored copy: %s", strerror(errno));

	/* The entry again: only an explicit OVERWRITE may replace an occupied
	 * place, and the decoy outside the tree is a place like any other. */
	make_file(join(p, s.work, "victim.txt"), "V\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh");
	rc = file_browser_trash_entry(&b, "victim.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "victim.txt"), "trash victim.txt again");
	write_record(info, "victim.txt", record);	/* the decoy record again */
	rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_replaced(rc, &r, &b, join(q, s.dir, "decoy.txt"), "restore with an explicit OVERWRITE onto the decoy");
	CHECK(text_is(join(p, s.dir, "decoy.txt"), "V\n"), "only the explicit OVERWRITE replaced the decoy");
	rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, ENOENT, join(p, files, "victim.txt"), "restore an entry that is gone");

	/* The entry again, for the hostile records below. */
	make_file(join(p, s.work, "victim.txt"), "V\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh");
	rc = file_browser_trash_entry(&b, "victim.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "victim.txt"), "trash victim.txt once more");

	/* Records that must be refused outright, leaving nothing anywhere. */
	snprintf(seg_record, sizeof(seg_record), "[Trash Info]\nPath=%s//x.txt\n", s.work);
	hostile[4].record = seg_record;
	snprintf(trail_record, sizeof(trail_record), "[Trash Info]\nPath=%s/x/\n", s.work);
	hostile[5].record = trail_record;
	list_dir(s.dir, &before_dir);
	list_dir(s.work, &before_work);
	list_dir(files, &before_files);
	list_dir(info, &before_info);
	for (size_t i = 0; i < sizeof(hostile) / sizeof(hostile[0]); ++i) {
		write_record(info, "victim.txt", hostile[i].record);
		errno = 0;
		if (hostile[i].fails_at_parse) {
			rc = file_browser_trash_info(&b, "victim.txt", &tinfo);
			CHECK(rc == -1 && errno == EINVAL, "%s: the record is broken (rc %d, errno %d)",
			      hostile[i].what, rc, errno);
		} else {
			CHECK(file_browser_trash_info(&b, "victim.txt", &tinfo) == 0,
			      "%s: the path is text, so the record reads", hostile[i].what);
		}
		errno = 0;
		rc = file_browser_restore_conflict(&b, "victim.txt");
		CHECK(rc == -1 && errno == EINVAL, "%s: restore_conflict says the record is broken (rc %d, errno %d)",
		      hostile[i].what, rc, errno);
		rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &b, EINVAL, join(p, files, "victim.txt"), hostile[i].what);
	}
	list_dir(s.dir, &after_dir);
	list_dir(s.work, &after_work);
	list_dir(files, &after_files);
	list_dir(info, &after_info);
	CHECK(names_equal(&before_dir, &after_dir), "nothing new appeared beside the work tree");
	CHECK(names_equal(&before_work, &after_work), "nothing new appeared in the work tree");
	CHECK(names_equal(&before_files, &after_files), "nothing new appeared in the trash");
	CHECK(names_equal(&before_info, &after_info), "no record was added in the trash");
	free_names(&before_files);
	free_names(&after_files);
	CHECK(exists(join(p, files, "victim.txt")), "the entry the records point with is still there");
	free_names(&before_dir);
	free_names(&after_dir);
	free_names(&before_work);
	free_names(&after_work);
	free_names(&before_info);
	free_names(&after_info);

	/* The trash itself, its files and info directories, and the directory
	 * above them: no record may name them. */
	snprintf(record, sizeof(record), "[Trash Info]\nPath=%s/stolen.txt\n", files);
	inside[0].record = record;
	snprintf(seg_record, sizeof(seg_record), "[Trash Info]\nPath=%s\n", files);
	inside[1].record = seg_record;
	snprintf(trail_record, sizeof(trail_record), "[Trash Info]\nPath=%s/victim.txt.trashinfo\n", info);
	inside[2].record = trail_record;
	snprintf(record, sizeof(record), "[Trash Info]\nPath=%s\n", s.data);
	inside[3].record = record;
	for (size_t i = 0; i < sizeof(inside) / sizeof(inside[0]); ++i) {
		write_record(info, "victim.txt", inside[i].record);
		CHECK(file_browser_trash_info(&b, "victim.txt", &tinfo) == 0, inside[i].what);
		rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_OVERWRITE, &r);
		expect_fail(rc, &r, &b, EINVAL, tinfo.original_path, inside[i].what);
	}
	CHECK(exists(join(p, files, "victim.txt")) && exists(join(p, info, "victim.txt.trashinfo")),
	      "the entry survives every refused restore");

	/* An alias that only resolves into the trash once the path is
	 * canonical: the raw path is outside, the real one is not. */
	if (symlink(files, join(p, s.work, "alias")) != 0)
		die("cannot make the alias: %s", strerror(errno));
	snprintf(record, sizeof(record), "[Trash Info]\nPath=%s\n", join(q, s.work, "alias/victim.txt"));
	write_record(info, "victim.txt", record);
	rc = file_browser_trash_info(&b, "victim.txt", &tinfo);
	CHECK_I(rc, 0, "the record through the alias reads as text");
	list_dir(files, &before_files);
	rc = file_browser_restore_entry(&b, "victim.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_fail(rc, &r, &b, EINVAL, join(p, files, "victim.txt"), "a restore through an alias into the trash");
	list_dir(files, &after_files);
	CHECK(names_equal(&before_files, &after_files), "the alias restored nothing into the trash");
	CHECK(exists(join(p, files, "victim.txt")), "the entry survives the alias restore");
	free_names(&before_files);
	free_names(&after_files);
	if (unlink(join(p, s.work, "alias")) != 0)
		die("cannot drop the alias: %s", strerror(errno));

	/* Records that are broken in themselves: refused as broken, with an
	 * errno the caller can tell apart from "cannot look". */
	for (size_t i = 0; i < sizeof(broken) / sizeof(broken[0]); ++i) {
		write_record(info, "victim.txt", broken[i].record);
		errno = 0;
		rc = file_browser_trash_info(&b, "victim.txt", &tinfo);
		CHECK(rc == -1 && errno == EINVAL, "%s: broken (rc %d, errno %d)", broken[i].what, rc, errno);
		errno = 0;
		rc = file_browser_restore_conflict(&b, "victim.txt");
		CHECK(rc == -1 && errno == EINVAL, "%s: restore_conflict says broken (rc %d, errno %d)",
		      broken[i].what, rc, errno);
	}

	/* What restore_conflict asks about is what a restore would really
	 * write to: the place behind the symlink, not the symlink's name. */
	make_dir(join(p, s.work, "realdir"), 0755);
	make_file(join(p, s.work, "realdir/occ.txt"), "OCCUPIER\n", 0644);
	join(seg_record, s.work, "realdir");
	join(trail_record, s.work, "linkdir");
	if (symlink(seg_record, trail_record) != 0)
		die("cannot make linkdir: %s", strerror(errno));
	make_file(join(p, s.work, "tmpocc.txt"), "BACK\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh");
	rc = file_browser_trash_entry(&b, "tmpocc.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, files, "tmpocc.txt"), "trash tmpocc.txt");
	snprintf(record, sizeof(record), "[Trash Info]\nPath=%s\n", join(q, s.work, "linkdir/occ.txt"));
	write_record(info, "tmpocc.txt", record);
	rc = file_browser_restore_conflict(&b, "tmpocc.txt");
	CHECK_I(rc, 1, "restore_conflict follows the symlink to the occupied place");
	rc = file_browser_restore_entry(&b, "tmpocc.txt", FILE_CONFLICT_SKIP, &r);
	expect_ok(rc, &r, &b, 0, 1, join(q, s.work, "realdir/occ.txt"), "restore with SKIP behind the symlink");
	CHECK(text_is(join(p, s.work, "realdir/occ.txt"), "OCCUPIER\n"),
	      "SKIP leaves the file the probe asked about untouched");
	rc = file_browser_restore_conflict(&b, "tmpocc.txt");
	CHECK_I(rc, 1, "the place is still taken after the SKIP");
	rc = file_browser_restore_entry(&b, "tmpocc.txt", FILE_CONFLICT_AUTORENAME, &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, s.work, "realdir/occ (2).txt"), "AUTORENAME beside the occupier");
	CHECK(text_is(join(p, s.work, "realdir/occ (2).txt"), "BACK\n"), "the entry is back with its content");
	CHECK(text_is(join(p, s.work, "realdir/occ.txt"), "OCCUPIER\n"), "the occupier is untouched");

	/* A place the engine cannot look at is told apart from a broken
	 * record: another errno, not EINVAL. */
	if (chmod(join(p, s.work, "realdir"), 0600) != 0)
		die("cannot close realdir: %s", strerror(errno));
	make_file(join(p, s.work, "tmpocc2.txt"), "BACK2\n", 0644);
	CHECK(file_browser_refresh(&b) == 0, "refresh");
	rc = file_browser_trash_entry(&b, "tmpocc2.txt", &r);
	expect_ok(rc, &r, &b, 1, 0, NULL, "trash tmpocc2.txt");
	write_record(info, "tmpocc2.txt", record);
	errno = 0;
	rc = file_browser_restore_conflict(&b, "tmpocc2.txt");
	CHECK(rc == -1 && errno == EACCES, "a place that cannot be looked at is not a broken record (rc %d, errno %d)",
	      rc, errno);
	rc = file_browser_restore_entry(&b, "tmpocc2.txt", FILE_CONFLICT_SKIP, &r);
	expect_fail(rc, &r, &b, EACCES, join(p, s.work, "realdir/occ.txt"), "a restore cannot look behind the symlink either");
	if (chmod(join(p, s.work, "realdir"), 0755) != 0)
		die("cannot reopen realdir: %s", strerror(errno));

	/* A place that is free: no conflict, and the restore fills it. */
	rm_rf(join(p, s.work, "realdir"));
	rm_rf(join(p, s.work, "linkdir"));
	rc = file_browser_restore_conflict(&b, "tmpocc2.txt");
	CHECK_I(rc, 0, "a place that is gone altogether is free");
	rc = file_browser_restore_entry(&b, "tmpocc2.txt", FILE_CONFLICT_OVERWRITE, &r);
	expect_ok(rc, &r, &b, 1, 0, join(q, s.work, "linkdir/occ.txt"), "restore over the freed place");
	CHECK(text_is(join(p, s.work, "linkdir/occ.txt"), "BACK2\n"), "the file is back at its record's place");

	file_browser_close(&b);
}


int main(int argc, char **argv)
{
	struct stat st;
	size_t pass_before, fail_before;
	struct {
		const char *name;
		void (*run)(void);
	} const tests[] = {
		{ "sidebar places", test_places },
		{ "navigation", test_navigation },
		{ "search and sorting", test_search_sort },
		{ "multi-selection", test_selection },
		{ "new directory and rename", test_mkdir_rename },
		{ "copy and move", test_copy_move },
		{ "cross-filesystem moves", test_cross_filesystem },
		{ "clipboard", test_clipboard },
		{ "merging moves", test_merge_move },
		{ "merging pairs", test_merge_pairs },
		{ "copy merge and self paste", test_copy_merge },
		{ "copy merge answers and races", test_copy_merge_answers },
		{ "file on folder rules", test_file_on_folder_rules },
		{ "replace into Trash", test_replace_into_trash },
		{ "trash", test_trash },
		{ "delete", test_delete },
		{ "view queries", test_view_queries },
		{ "overwrite safety", test_overwrite_safety },
		{ "trash record safety", test_trash_record_safety },
	};

	if (argc < 2 || argc > 3 || !argv[1][0]) {
		fprintf(stderr, "usage: %s <test-root> [<second-filesystem-dir>]\n", argv[0]);
		return 2;
	}
	if (geteuid() == 0) {
		fputs("test_file_ops: run as a normal user: the permission cases cannot fail for root\n", stderr);
		return 2;
	}
	umask(0);
	if (!realpath(argv[1], root_dir))
		die("cannot resolve %s: %s", argv[1], strerror(errno));
	if (!is_dir(root_dir))
		die("%s is not a directory", root_dir);
	if (argc == 3) {
		if (!argv[2][0] || stat(argv[2], &st) != 0 || !S_ISDIR(st.st_mode))
			die("%s is not a directory", argv[2]);
		snprintf(cross_dir, sizeof(cross_dir), "%s/aik-file-ops-%ld", argv[2], (long)getpid());
		make_dir(cross_dir, 0700);
	} else {
		find_cross_dir();
	}
	if (stat(root_dir, &st) == 0)
		printf("root %s on filesystem st_dev %lu\n", root_dir, (unsigned long)st.st_dev);
	if (cross_dir[0] && stat(cross_dir, &st) == 0)
		printf("second filesystem directory %s on filesystem st_dev %lu\n", cross_dir,
		       (unsigned long)st.st_dev);
	else
		printf("no second filesystem directory: cross-filesystem cases will be skipped\n");

	for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
		pass_before = g_pass;
		fail_before = g_fail;
		printf("== %s\n", tests[i].name);
		fflush(stdout);
		tests[i].run();
		printf("== %s: %zu checks, %zu failed\n", tests[i].name, g_pass - pass_before + g_fail - fail_before,
		       g_fail - fail_before);
		fflush(stdout);
	}

	rm_rf(root_dir);
	if (cross_dir[0])
		rm_rf(cross_dir);
	printf("\ntest_file_ops: %zu checks, %zu passed, %zu failed, %zu skipped\n", g_pass + g_fail, g_pass,
	       g_fail, g_skip);
	printf("test_file_ops: %s\n", g_fail ? "FAIL" : "PASS");
	return g_fail ? 1 : 0;
}
