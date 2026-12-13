/* SPDX-License-Identifier: GPL-2.0 */
#define _XOPEN_SOURCE 700
#include "file_browser.h"
#include "desktop_lang.h"
#include "canvas_layout.h"
#include "occ_utf8.h"
/* The test-only fault injection: the kinds and the hook's prototype come from
 * the tests' header, and only a test build asks for it — the Makefile defines
 * AIK_FILE_BROWSER_TEST for the test target that compiles this file with the
 * hook in use. The factory binary carries neither the include nor the hook:
 * its every fault-taking step is simply taken. The kinds below are the same
 * four, kept in step with the header beside the tests. */
#ifdef AIK_FILE_BROWSER_TEST
#include "../../../tests/desktop/native/file_browser_test.h"
#else
enum {
	FILE_TEST_FAULT_REMOVE_NTH = 1,	/* the n-th unlink/rmdir of a tree removal */
	FILE_TEST_FAULT_EXCHANGE,	/* the atomic exchange of the two entries */
	FILE_TEST_FAULT_SWAP_OLD,	/* the rename that moves the old entry aside */
	FILE_TEST_FAULT_PLACE,		/* the rename that puts the new entry in place */
	FILE_TEST_FAULT_STAGE,		/* the copy that stages the new content under a fresh name */
	FILE_TEST_FAULT_RACE_TWIN,	/* the undecided pour's test twin */
};

static int file_test_take_fault(int kind)
{
	(void)kind;
	return 0;
}
#endif

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum {
	FILE_COPY_BUF = 65536,
	FILE_MAX_TREE_DEPTH = 128,
	FILE_RENAME_LIMIT = 100000,
	FILE_TRASHINFO_SUFFIX_LEN = 10, /* strlen(".trashinfo") */
};

static unsigned long temp_seq = 0;

/* -------------------------------------------------------------------------
 * String, UTF-8, path and error helpers
 * ------------------------------------------------------------------------- */

static unsigned char ascii_tolower(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') ? (unsigned char)(c + ('a' - 'A')) : c;
}

static size_t utf8_clamp_len(const char *s, size_t max_bytes)
{
	size_t len = strlen(s);

	if (len <= max_bytes)
		return len;
	len = max_bytes;
	while (len > 0 && (((unsigned char)s[len] & 0xC0u) == 0x80u))
		--len;
	return len;
}

static int copy_str(char *dst, size_t cap, const char *src)
{
	size_t n;

	if (!dst || !cap)
		return -1;
	if (!src) {
		dst[0] = '\0';
		return 0;
	}
	n = strlen(src);
	if (n >= cap) {
		size_t clamped = utf8_clamp_len(src, cap - 1);

		memcpy(dst, src, clamped);
		dst[clamped] = '\0';
		return -1;
	}
	memcpy(dst, src, n + 1);
	return 0;
}

static void append_str(char *dst, size_t cap, size_t *pos, const char *src)
{
	size_t avail, n;

	if (!dst || !cap || !pos || !src || *pos >= cap - 1)
		return;
	avail = cap - 1 - *pos;
	n = strlen(src);
	if (n > avail)
		n = utf8_clamp_len(src, avail);
	memcpy(dst + *pos, src, n);
	*pos += n;
	dst[*pos] = '\0';
}

static char *strdup_local(const char *s)
{
	size_t n;
	char *copy;

	if (!s)
		return NULL;
	n = strlen(s) + 1;
	copy = malloc(n);
	if (!copy)
		return NULL;
	memcpy(copy, s, n);
	return copy;
}

static int utf8_ci_contains(const char *haystack, const char *needle)
{
	size_t hlen, nlen;

	if (!needle || !needle[0])
		return 1;
	if (!haystack)
		return 0;
	hlen = strlen(haystack);
	nlen = strlen(needle);
	if (nlen > hlen)
		return 0;
	for (size_t i = 0; i <= hlen - nlen; ++i) {
		size_t j = 0;

		while (j < nlen &&
		       ascii_tolower((unsigned char)haystack[i + j]) ==
		       ascii_tolower((unsigned char)needle[j]))
			++j;
		if (j == nlen)
			return 1;
	}
	return 0;
}

/* Whether an entry passes the suffix filter: a directory always does, any
 * other entry only when its name ends with one of the configured suffixes. */
static int name_suffix_matches(const struct file_browser *b, const struct file_entry *entry)
{
	const char *suffix = b->name_suffixes;
	size_t len;

	if (!suffix[0] || S_ISDIR(entry->info.st_mode))
		return 1;
	len = strlen(entry->name);
	while (*suffix) {
		size_t n = strlen(suffix);
		size_t i = 0;

		if (len >= n) {
			const char *tail = entry->name + len - n;

			while (i < n && ascii_tolower((unsigned char)tail[i]) == (unsigned char)suffix[i])
				++i;
			if (i == n)
				return 1;
		}
		suffix += n + 1;
	}
	return 0;
}

static int utf8_ci_strcmp(const char *a, const char *b)
{
	const unsigned char *pa = (const unsigned char *)a;
	const unsigned char *pb = (const unsigned char *)b;

	while (*pa && *pb) {
		unsigned char ca = ascii_tolower(*pa);
		unsigned char cb = ascii_tolower(*pb);

		if (ca != cb)
			return (int)ca - (int)cb;
		++pa;
		++pb;
	}
	if (*pa || *pb)
		return (int)*pa - (int)*pb;
	return strcmp(a, b);
}

static int valid_entry_name(const char *name)
{
	if (!name || !name[0])
		return 0;
	if (!strcmp(name, ".") || !strcmp(name, ".."))
		return 0;
	if (strchr(name, '/') != NULL)
		return 0;
	return canvas_text_valid(name, NAME_MAX + 1);
}

static int join_path(char *out, size_t cap, const char *dir, const char *name)
{
	size_t dlen, nlen;
	int need_slash;

	if (!out || !cap || !dir || !name) {
		errno = EINVAL;
		return -1;
	}
	dlen = strlen(dir);
	nlen = strlen(name);
	while (dlen > 1 && dir[dlen - 1] == '/')
		--dlen;
	while (nlen > 0 && name[0] == '/') {
		++name;
		--nlen;
	}
	need_slash = (dlen > 0 && dir[dlen - 1] != '/' && nlen > 0) ? 1 : 0;
	if (dlen + (size_t)need_slash + nlen >= cap) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(out, dir, dlen);
	if (need_slash)
		out[dlen] = '/';
	memcpy(out + dlen + (size_t)need_slash, name, nlen);
	out[dlen + (size_t)need_slash + nlen] = '\0';
	return 0;
}

static int split_parent_base(const char *path, char parent[PATH_MAX], char base[NAME_MAX + 1])
{
	size_t len, slash;
	const char *bptr;
	size_t blen;

	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	len = strlen(path);
	while (len > 1 && path[len - 1] == '/')
		--len;
	if (len == 1 && path[0] == '/') {
		errno = EINVAL;
		return -1;
	}
	slash = len;
	while (slash > 0 && path[slash - 1] != '/')
		--slash;
	bptr = path + slash;
	blen = len - slash;
	if (!blen || blen > NAME_MAX ||
	    (blen == 1 && bptr[0] == '.') ||
	    (blen == 2 && bptr[0] == '.' && bptr[1] == '.')) {
		errno = EINVAL;
		return -1;
	}
	memcpy(base, bptr, blen);
	base[blen] = '\0';
	if (slash == 0) {
		copy_str(parent, PATH_MAX, ".");
	} else if (slash == 1) {
		copy_str(parent, PATH_MAX, "/");
	} else {
		size_t plen = slash - 1;

		while (plen > 1 && path[plen - 1] == '/')
			--plen;
		if (plen >= PATH_MAX) {
			errno = ENAMETOOLONG;
			return -1;
		}
		memcpy(parent, path, plen);
		parent[plen] = '\0';
	}
	return 0;
}

static int path_is_same_or_descendant(const char *ancestor, const char *candidate)
{
	size_t alen;

	if (!ancestor || !candidate || !ancestor[0] || !candidate[0])
		return 0;
	if (!strcmp(ancestor, "/"))
		return candidate[0] == '/';
	alen = strlen(ancestor);
	if (strncmp(candidate, ancestor, alen) != 0)
		return 0;
	return candidate[alen] == '\0' || candidate[alen] == '/';
}

static void format_error_msg(char *out, size_t cap, const char *op, const char *path, int err)
{
	size_t pos = 0;
	const char *desc = strerror(err);
	char num[32];

	if (!out || !cap)
		return;
	out[0] = '\0';
	if (op && op[0]) {
		append_str(out, cap, &pos, op);
		append_str(out, cap, &pos, ": ");
	}
	if (path && path[0]) {
		append_str(out, cap, &pos, path);
		append_str(out, cap, &pos, " (");
	} else {
		append_str(out, cap, &pos, "(");
	}
	append_str(out, cap, &pos, desc ? desc : "unknown error");
	snprintf(num, sizeof(num), ", errno=%d)", err);
	append_str(out, cap, &pos, num);
}

static void clear_error(struct file_browser *b)
{
	if (!b)
		return;
	b->error = 0;
	b->last_errno = 0;
	b->last_error_path[0] = '\0';
	b->last_error[0] = '\0';
}

static void set_error(struct file_browser *b, const char *op, const char *path, int err)
{
	if (!b)
		return;
	if (!err)
		err = EIO;
	b->error = 1;
	b->last_errno = err;
	copy_str(b->last_error_path, sizeof(b->last_error_path), path ? path : "");
	format_error_msg(b->last_error, sizeof(b->last_error), op, path, err);
}

static void init_result(struct file_op_result *out)
{
	if (out)
		memset(out, 0, sizeof(*out));
}

static void record_result_error(struct file_browser *b, struct file_op_result *out,
				const char *op, const char *path, int err)
{
	if (!err)
		err = EIO;
	set_error(b, op, path, err);
	if (out) {
		out->ok = 0;
		if (out->failed == 0) {
			out->err_no = err;
			copy_str(out->path, sizeof(out->path), path ? path : "");
			format_error_msg(out->message, sizeof(out->message), op, path, err);
		}
		++out->failed;
	}
}

/* Adds a line to a result's message: a failed step says what went wrong,
 * and where an old entry it could not put back is left. */
static void append_note(struct file_op_result *out, const char *note)
{
	size_t len;

	if (!out)
		return;
	len = strlen(out->message);
	snprintf(out->message + len, sizeof(out->message) - len, "%s", note);
}

/* Adds formatted text to the end of a line a buffer already holds. */
static void append_text(char *buf, size_t cap, const char *fmt, ...)
{
	va_list ap;
	size_t len = strlen(buf);
	int n;

	if (len + 1 > cap)
		return;
	va_start(ap, fmt);
	n = vsnprintf(buf + len, cap - len, fmt, ap);
	va_end(ap);
	if (n < 0)
		buf[len] = '\0';
}

static void finalize_single_success(struct file_browser *b, struct file_op_result *out,
				    const char *path, int skipped)
{
	clear_error(b);
	if (out) {
		out->ok = 1;
		out->err_no = 0;
		if (skipped)
			out->skipped = 1;
		else
			out->succeeded = 1;
		copy_str(out->path, sizeof(out->path), path ? path : "");
		out->message[0] = '\0';
	}
}

/* -------------------------------------------------------------------------
 * Home, XDG user dirs, sidebar places and Trash paths
 * ------------------------------------------------------------------------- */

static int is_zh_locale(void)
{
	const char *env = getenv("LC_ALL");

	if (!env || !env[0])
		env = getenv("LC_MESSAGES");
	if (!env || !env[0])
		env = getenv("LANG");
	return env && strncmp(env, "zh", 2) == 0;
}

static int is_accessible_dir(const char *path, char canon[PATH_MAX])
{
	struct stat st;

	if (!path || path[0] != '/')
		return 0;
	if (!realpath(path, canon))
		return 0;
	if (stat(canon, &st) != 0 || !S_ISDIR(st.st_mode))
		return 0;
	return access(canon, R_OK | X_OK) == 0;
}

static int dir_has_entries(const char *path)
{
	DIR *dir = opendir(path);
	struct dirent *de;
	int found = 0;

	if (!dir)
		return 0;
	while ((de = readdir(dir)) != NULL) {
		if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) {
			found = 1;
			break;
		}
	}
	closedir(dir);
	return found;
}

static int resolve_home_dir(const struct file_browser *b, char out[PATH_MAX])
{
	const char *env_home = getenv("HOME");
	char canon[PATH_MAX];
	struct stat st;

	if (env_home && env_home[0] == '/' && realpath(env_home, canon) &&
	    stat(canon, &st) == 0 && S_ISDIR(st.st_mode)) {
		copy_str(out, PATH_MAX, canon);
		return 0;
	}
	if (b && b->home_path[0] == '/' && realpath(b->home_path, canon) &&
	    stat(canon, &st) == 0 && S_ISDIR(st.st_mode)) {
		copy_str(out, PATH_MAX, canon);
		return 0;
	}
	{
		const struct passwd *pw = getpwuid(getuid());

		if (!pw)
			pw = getpwuid(geteuid());
		if (pw && pw->pw_dir && pw->pw_dir[0] == '/' &&
		    realpath(pw->pw_dir, canon) &&
		    stat(canon, &st) == 0 && S_ISDIR(st.st_mode)) {
			copy_str(out, PATH_MAX, canon);
			return 0;
		}
	}
	out[0] = '\0';
	errno = ENOENT;
	return -1;
}

static int read_xdg_user_dir(const char *home, const char *key, char out[PATH_MAX])
{
	const char *xdg_cfg = getenv("XDG_CONFIG_HOME");
	char cfg_path[PATH_MAX];
	char line[PATH_MAX + 128];
	size_t klen;
	FILE *fp;
	int found = 0;

	if (!home || !home[0] || !key)
		return 0;
	if (xdg_cfg && xdg_cfg[0] == '/') {
		if (join_path(cfg_path, sizeof(cfg_path), xdg_cfg, "user-dirs.dirs") != 0)
			return 0;
	} else {
		char dot_cfg[PATH_MAX];

		if (join_path(dot_cfg, sizeof(dot_cfg), home, ".config") != 0 ||
		    join_path(cfg_path, sizeof(cfg_path), dot_cfg, "user-dirs.dirs") != 0)
			return 0;
	}
	fp = fopen(cfg_path, "r");
	if (!fp)
		return 0;
	klen = strlen(key);
	while (fgets(line, (int)sizeof(line), fp)) {
		char *p = line;
		char raw[PATH_MAX];
		size_t r = 0;
		char candidate[PATH_MAX];
		char canon[PATH_MAX];

		while (*p == ' ' || *p == '\t')
			++p;
		if (strncmp(p, key, klen) != 0 || p[klen] != '=' || p[klen + 1] != '"')
			continue;
		p += klen + 2;
		while (*p && *p != '"' && *p != '\n' && *p != '\r') {
			if (*p == '\\' && (p[1] == '"' || p[1] == '\\' || p[1] == '$'))
				++p;
			if (r + 1 < sizeof(raw))
				raw[r++] = *p;
			++p;
		}
		raw[r] = '\0';
		if (*p != '"' || !r)
			continue;
		if (!strcmp(raw, "$HOME")) {
			copy_str(candidate, sizeof(candidate), home);
		} else if (strncmp(raw, "$HOME/", 6) == 0) {
			if (join_path(candidate, sizeof(candidate), home, raw + 6) != 0)
				continue;
		} else if (raw[0] == '/') {
			copy_str(candidate, sizeof(candidate), raw);
		} else {
			continue;
		}
		if (is_accessible_dir(candidate, canon)) {
			copy_str(out, PATH_MAX, canon);
			found = 1;
			break;
		}
	}
	fclose(fp);
	return found;
}

static int resolve_localized_subdir(const char *home, const char *xdg_key,
				    const char *en_name, const char *zh_name,
				    char out[PATH_MAX])
{
	char p_en[PATH_MAX], p_zh[PATH_MAX], c_en[PATH_MAX], c_zh[PATH_MAX];
	int ok_en = 0, ok_zh = 0;
	int zh = is_zh_locale();

	if (!home || !home[0]) {
		out[0] = '\0';
		return 0;
	}
	if (read_xdg_user_dir(home, xdg_key, out))
		return 1;
	if (join_path(p_en, sizeof(p_en), home, en_name) == 0)
		ok_en = is_accessible_dir(p_en, c_en);
	else
		p_en[0] = '\0';
	if (join_path(p_zh, sizeof(p_zh), home, zh_name) == 0)
		ok_zh = is_accessible_dir(p_zh, c_zh);
	else
		p_zh[0] = '\0';
	if (ok_en && ok_zh) {
		copy_str(out, PATH_MAX, zh ? c_zh : c_en);
		return 1;
	}
	if (ok_zh) {
		copy_str(out, PATH_MAX, c_zh);
		return 1;
	}
	if (ok_en) {
		copy_str(out, PATH_MAX, c_en);
		return 1;
	}
	copy_str(out, PATH_MAX, zh ? p_zh : p_en);
	return 0;
}

static int resolve_trash_paths(const struct file_browser *b,
			       char base[PATH_MAX], char files[PATH_MAX], char info[PATH_MAX])
{
	const char *xdg_data = getenv("XDG_DATA_HOME");
	char data_dir[PATH_MAX];
	char tmp_base[PATH_MAX];

	if (xdg_data && xdg_data[0] == '/') {
		if (copy_str(data_dir, sizeof(data_dir), xdg_data) != 0) {
			errno = ENAMETOOLONG;
			return -1;
		}
	} else {
		char home[PATH_MAX];
		char local_dir[PATH_MAX];

		if (resolve_home_dir(b, home) != 0)
			return -1;
		if (join_path(local_dir, sizeof(local_dir), home, ".local") != 0 ||
		    join_path(data_dir, sizeof(data_dir), local_dir, "share") != 0)
			return -1;
	}
	if (join_path(tmp_base, sizeof(tmp_base), data_dir, "Trash") != 0)
		return -1;
	{
		char canon[PATH_MAX];

		if (realpath(tmp_base, canon))
			copy_str(tmp_base, sizeof(tmp_base), canon);
	}
	if (base)
		copy_str(base, PATH_MAX, tmp_base);
	if (files && join_path(files, PATH_MAX, tmp_base, "files") != 0)
		return -1;
	if (info && join_path(info, PATH_MAX, tmp_base, "info") != 0)
		return -1;
	return 0;
}

static int mkdir_p(const char *path, mode_t mode, char fail_path[PATH_MAX], int *fail_errno)
{
	char buf[PATH_MAX];
	size_t len;
	struct stat st;

	if (!path || path[0] != '/') {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path ? path : "");
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	if (copy_str(buf, sizeof(buf), path) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = ENAMETOOLONG;
		return -1;
	}
	len = strlen(buf);
	while (len > 1 && buf[len - 1] == '/')
		buf[--len] = '\0';
	if (stat(buf, &st) == 0) {
		if (S_ISDIR(st.st_mode))
			return 0;
		if (fail_path)
			copy_str(fail_path, PATH_MAX, buf);
		if (fail_errno)
			*fail_errno = ENOTDIR;
		return -1;
	}
	for (size_t i = 1; i <= len; ++i) {
		if (buf[i] != '/' && buf[i] != '\0')
			continue;
		char saved = buf[i];

		buf[i] = '\0';
		if (mkdir(buf, mode) != 0) {
			int err = errno;

			if (err == EEXIST) {
				if (stat(buf, &st) != 0 || !S_ISDIR(st.st_mode)) {
					if (fail_path)
						copy_str(fail_path, PATH_MAX, buf);
					if (fail_errno)
						*fail_errno = ENOTDIR;
					return -1;
				}
			} else {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, buf);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
		}
		buf[i] = saved;
	}
	return 0;
}

static int ensure_trash_dirs(const struct file_browser *b,
			     char base[PATH_MAX], char files[PATH_MAX], char info[PATH_MAX],
			     char fail_path[PATH_MAX], int *fail_errno)
{
	char b_raw[PATH_MAX], f_raw[PATH_MAX], i_raw[PATH_MAX];
	char parent[PATH_MAX], dummy[NAME_MAX + 1];

	if (resolve_trash_paths(b, b_raw, f_raw, i_raw) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, "Trash");
		if (fail_errno)
			*fail_errno = errno ? errno : ENOENT;
		return -1;
	}
	if (split_parent_base(b_raw, parent, dummy) == 0) {
		if (mkdir_p(parent, 0755, fail_path, fail_errno) != 0)
			return -1;
	}
	if (mkdir_p(b_raw, 0700, fail_path, fail_errno) != 0 ||
	    mkdir_p(f_raw, 0700, fail_path, fail_errno) != 0 ||
	    mkdir_p(i_raw, 0700, fail_path, fail_errno) != 0)
		return -1;
	if (base) {
		char canon[PATH_MAX];

		copy_str(base, PATH_MAX, realpath(b_raw, canon) ? canon : b_raw);
	}
	if (files) {
		char canon[PATH_MAX];

		copy_str(files, PATH_MAX, realpath(f_raw, canon) ? canon : f_raw);
	}
	if (info) {
		char canon[PATH_MAX];

		copy_str(info, PATH_MAX, realpath(i_raw, canon) ? canon : i_raw);
	}
	return 0;
}

int file_browser_trash_dir(const struct file_browser *b, char files_dir[PATH_MAX],
			   char info_dir[PATH_MAX])
{
	return resolve_trash_paths(b, NULL, files_dir, info_dir);
}

size_t file_browser_trash_count(const struct file_browser *b)
{
	char files[PATH_MAX];
	DIR *dir;
	struct dirent *entry;
	size_t count = 0;

	if (resolve_trash_paths(b, NULL, files, NULL) != 0)
		return 0;
	dir = opendir(files);
	if (!dir)
		return 0;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
			++count;
	}
	closedir(dir);
	return count;
}

int file_browser_place_info(const struct file_browser *b, enum file_place place,
			    struct file_place_info *out)
{
	char home[PATH_MAX];
	int place_id = (int)place;

	if (!out || place_id < 0 || place_id >= FILE_PLACE_COUNT)
		return -1;
	memset(out, 0, sizeof(*out));
	out->id = place;
	home[0] = '\0';
	(void)resolve_home_dir(b, home);

	switch (place) {
	case FILE_PLACE_HOME:
		copy_str(out->label, sizeof(out->label), L_("主目录"));
		if (home[0]) {
			copy_str(out->path, sizeof(out->path), home);
			out->available = access(home, R_OK | X_OK) == 0;
		}
		return 0;

	case FILE_PLACE_DOWNLOADS:
		copy_str(out->label, sizeof(out->label), L_("下载"));
		out->available = resolve_localized_subdir(home, "XDG_DOWNLOAD_DIR",
							  "Downloads", "下载", out->path);
		return 0;

	case FILE_PLACE_PICTURES:
		copy_str(out->label, sizeof(out->label), L_("图片"));
		out->available = resolve_localized_subdir(home, "XDG_PICTURES_DIR",
							  "Pictures", "图片", out->path);
		return 0;

	case FILE_PLACE_DEVICES: {
		char c_media[PATH_MAX], c_mnt[PATH_MAX];
		int ok_media = is_accessible_dir("/media", c_media);
		int ok_mnt = is_accessible_dir("/mnt", c_mnt);

		copy_str(out->label, sizeof(out->label), L_("设备"));
		if (ok_media && (dir_has_entries(c_media) || !ok_mnt || !dir_has_entries(c_mnt))) {
			copy_str(out->path, sizeof(out->path), c_media);
			out->available = 1;
		} else if (ok_mnt) {
			copy_str(out->path, sizeof(out->path), c_mnt);
			out->available = 1;
		} else {
			copy_str(out->path, sizeof(out->path), "/media");
			out->available = 0;
		}
		return 0;
	}

	case FILE_PLACE_TRASH: {
		char files[PATH_MAX];
		char canon_files[PATH_MAX];

		copy_str(out->label, sizeof(out->label), L_("回收站"));
		if (resolve_trash_paths(b, NULL, files, NULL) == 0) {
			copy_str(out->path, sizeof(out->path), files);
			if (is_accessible_dir(files, canon_files)) {
				copy_str(out->path, sizeof(out->path), canon_files);
				out->available = 1;
			} else if (home[0] && access(home, W_OK | X_OK) == 0) {
				out->available = 1;
			} else {
				const char *xdg = getenv("XDG_DATA_HOME");

				if (xdg && xdg[0] == '/')
					out->available = 1;
			}
		}
		return 0;
	}

	case FILE_PLACE_COUNT:
		break;
	}
	return -1;
}

void file_browser_list_places(const struct file_browser *b,
			      struct file_place_info out[FILE_PLACE_COUNT])
{
	if (!out)
		return;
	for (int i = 0; i < FILE_PLACE_COUNT; ++i)
		(void)file_browser_place_info(b, (enum file_place)i, &out[i]);
}

/* -------------------------------------------------------------------------
 * Removable devices: what the kernel's mount table says
 * -------------------------------------------------------------------------
 * The sidebar lists one row per device mounted under /media, and the eject
 * tool asks for the device the open folder lies in; both read the same list
 * here. It comes from /proc/self/mountinfo alone. The helper's registry of
 * mounted media is root's own record, and the window - running as the seat
 * user - neither reads it nor depends on it: the mount table is the one
 * source of devices the user's own permissions can see. */

/* A whole option list is one mountinfo field: `rw,relatime`. `ro` says the
 * mount is held read-only, as a member of the list, never as a piece of a
 * longer word (a "relatime" is not a ro). */
/* The mount point's own last name: what the helper purified and mounted by
   (a volume label, or a UUID where the label was unusable). */
static void device_label(const char *path, char *out, size_t cap)
{
	const char *slash = strrchr(path, '/');

	copy_str(out, cap, slash && slash[1] ? slash + 1 : path);
}

static int options_hold_ro(const char *start, const char *end)
{
	const char *at = start;

	while (at < end) {
		const char *comma = memchr(at, ',', (size_t)(end - at));
		const char *stop = comma ? comma : end;

		if (stop - at == 2 && at[0] == 'r' && at[1] == 'o')
			return 1;
		if (!comma)
			break;
		at = comma + 1;
	}
	return 0;
}

/* The kernel writes the special bytes of a name - space, tab, newline and
 * the backslash itself - as a backslash and three octal digits (\040 for a
 * space, \134 for the backslash). The sidebar shows the name the user knows,
 * so the escapes go back to the bytes they stand for. */
static void mount_point_unescape(const char *in, char *out, size_t cap)
{
	size_t used = 0;

	while (*in && used + 1 < cap) {
		if (in[0] == '\\' && in[1] >= '0' && in[1] <= '7' &&
		    in[2] >= '0' && in[2] <= '7' && in[3] >= '0' && in[3] <= '7') {
			out[used++] = (char)((in[1] - '0') * 64 + (in[2] - '0') * 8 + (in[3] - '0'));
			in += 4;
		} else {
			out[used++] = *in++;
		}
	}
	out[used] = '\0';
}

/* One line of the mount table:
 *   36 35 0:22 / /media/usb0 rw,relatime shared:1 - vfat /dev/sdb1 rw,uid=1000
 * The fields the sidebar needs: the mount point (the fifth), and past the
 * dash the kind of filesystem and the superblock options; the per-mount
 * options in front of the dash hold the ro of a mount the kernel itself
 * holds read-only. */
static int device_from_line(const char *line, struct file_device_info *out)
{
	char path[PATH_MAX], fstype[sizeof(out->fstype)] = "";
	const char *at = line;
	int field = 0, past_dash = 0, fields_past_dash = 0, readonly = 0;
	int have_path = 0, have_fstype = 0;

	while (*at && *at != '\n') {
		const char *start = at;

		while (*at && *at != '\n' && *at != ' ')
			++at;
		++field;
		if (!past_dash) {
			if (*start == '-' && at - start == 1) {
				past_dash = 1;
			} else if (field == 5) {
				char raw[PATH_MAX];
				size_t len = (size_t)(at - start);

				if (len >= sizeof(raw))
					return 0;
				memcpy(raw, start, len);
				raw[len] = '\0';
				mount_point_unescape(raw, path, sizeof(path));
				have_path = 1;
			} else if (field > 5 && options_hold_ro(start, at)) {
				readonly = 1;
			}
		} else if (++fields_past_dash == 1) {
			size_t len = (size_t)(at - start);

			if (len >= sizeof(fstype))
				len = sizeof(fstype) - 1;
			memcpy(fstype, start, len);
			fstype[len] = '\0';
			have_fstype = 1;
		} else if (fields_past_dash >= 3 && options_hold_ro(start, at)) {
			readonly = 1;
		}
		while (*at == ' ')
			++at;
	}
	if (!have_path || !have_fstype)
		return 0;
	/* A device of the sidebar hangs at /media/<name> - one level under
	   /media, and the name holds no slash of its own. */
	if (strncmp(path, "/media/", 7) || !path[7] || strchr(path + 7, '/'))
		return 0;
	memset(out, 0, sizeof(*out));
	device_label(path, out->label, sizeof(out->label));
	copy_str(out->path, sizeof(out->path), path);
	copy_str(out->fstype, sizeof(out->fstype), fstype);
	out->readonly = readonly;
	return 1;
}

static int device_order(const void *a, const void *b)
{
	return strcmp(((const struct file_device_info *)a)->path,
		      ((const struct file_device_info *)b)->path);
}

size_t file_browser_device_list_from(const char *mountinfo, struct file_device_info out[],
				     size_t cap)
{
	size_t count = 0, kept = 0;
	const char *line = mountinfo;

	if (!mountinfo)
		return 0;
	while (*line) {
		struct file_device_info dev;
		const char *next = strchr(line, '\n');
		size_t len = next ? (size_t)(next - line) + 1 : strlen(line);
		char buf[1024];
		size_t seen;

		if (len < sizeof(buf)) {
			memcpy(buf, line, len);
			buf[len] = '\0';
			if (device_from_line(buf, &dev)) {
				/* One row per mount point: the same place listed
				   twice (a bind of it) is the device once. */
				for (seen = 0; out && seen < kept; ++seen)
					if (!strcmp(out[seen].path, dev.path))
						break;
				if (!(out && seen < kept)) {
					if (out && kept < cap)
						out[kept++] = dev;
					++count;
				}
			}
		}
		line += len;
	}
	if (kept)
		qsort(out, kept, sizeof(*out), device_order);
	return count;
}

#ifdef AIK_FILE_BROWSER_TEST
/* The mount table a test handed over, in place of the kernel's (the tests'
   hook header declares the setter). NULL puts the factory's table back. */
static char *file_test_mountinfo;

void file_browser_test_mountinfo(const char *text)
{
	free(file_test_mountinfo);
	file_test_mountinfo = text ? strdup_local(text) : NULL;
}
#endif

size_t file_browser_device_list(struct file_device_info out[], size_t cap)
{
	char *text = NULL;
	size_t count;

#ifdef AIK_FILE_BROWSER_TEST
	if (file_test_mountinfo) {
		count = file_browser_device_list_from(file_test_mountinfo, out, cap);
		return count;
	}
#endif
	{
		FILE *table = fopen("/proc/self/mountinfo", "r");
		size_t size = 0, room = 8192;

		if (!table)
			return 0;
		text = malloc(room);
		if (!text) {
			fclose(table);
			return 0;
		}
		for (;;) {
			size_t got = fread(text + size, 1, room - size - 1, table);

			size += got;
			if (size + 1 < room)
				break;
			/* A fuller table than the room: grow once more, a
			   machine with very many mounts still gets its list. */
			if (room >= (size_t)1 << 22) {
				free(text);
				fclose(table);
				return 0;
			}
			{
				char *fuller = realloc(text, room * 2);

				if (!fuller) {
					free(text);
					fclose(table);
					return 0;
				}
				text = fuller;
				room *= 2;
			}
		}
		fclose(table);
		text[size] = '\0';
	}
	count = file_browser_device_list_from(text, out, cap);
	free(text);
	return count;
}

int file_browser_dir_writable(const struct file_browser *b)
{
	if (!b || !b->current_path[0])
		return 0;
	return access(b->current_path, W_OK) == 0;
}

static int is_at_trash_root(const struct file_browser *b)
{
	char trash_files[PATH_MAX], canon_trash[PATH_MAX];
	const char *cmp_trash;

	if (!b || !b->depth || !b->current_path[0])
		return 0;
	if (resolve_trash_paths(b, NULL, trash_files, NULL) != 0)
		return 0;
	cmp_trash = realpath(trash_files, canon_trash) ? canon_trash : trash_files;
	return strcmp(b->current_path, cmp_trash) == 0;
}

static void update_location_flags(struct file_browser *b)
{
	char trash_files[PATH_MAX], canon_trash[PATH_MAX];

	b->in_trash = 0;
	b->active_place = -1;
	if (!b->current_path[0])
		return;
	if (resolve_trash_paths(b, NULL, trash_files, NULL) == 0) {
		const char *cmp_trash = realpath(trash_files, canon_trash) ? canon_trash : trash_files;

		if (path_is_same_or_descendant(cmp_trash, b->current_path)) {
			b->in_trash = 1;
			b->active_place = FILE_PLACE_TRASH;
			return;
		}
	}
	for (int i = 0; i < FILE_PLACE_COUNT; ++i) {
		struct file_place_info info;

		if (i == FILE_PLACE_TRASH)
			continue;
		if (file_browser_place_info(b, (enum file_place)i, &info) == 0 &&
		    info.path[0] && strcmp(b->current_path, info.path) == 0) {
			b->active_place = i;
			return;
		}
	}
	if (path_is_same_or_descendant("/media", b->current_path) ||
	    path_is_same_or_descendant("/mnt", b->current_path))
		b->active_place = FILE_PLACE_DEVICES;
}

/* -------------------------------------------------------------------------
 * Sorting, filtering, paging and directory reading
 * ------------------------------------------------------------------------- */

static int cmp_entry(const struct file_entry *a, const struct file_entry *b,
		     enum file_sort_field field, int desc, int dirs_first)
{
	int da = S_ISDIR(a->info.st_mode) ? 1 : 0;
	int db = S_ISDIR(b->info.st_mode) ? 1 : 0;
	int cmp = 0;

	if (dirs_first && da != db)
		return da ? -1 : 1;
	switch (field) {
	case FILE_SORT_NAME:
		cmp = utf8_ci_strcmp(a->name, b->name);
		break;
	case FILE_SORT_SIZE:
		if (a->info.st_size < b->info.st_size)
			cmp = -1;
		else if (a->info.st_size > b->info.st_size)
			cmp = 1;
		break;
	case FILE_SORT_MTIME:
		if (a->info.st_mtim.tv_sec < b->info.st_mtim.tv_sec)
			cmp = -1;
		else if (a->info.st_mtim.tv_sec > b->info.st_mtim.tv_sec)
			cmp = 1;
		else if (a->info.st_mtim.tv_nsec < b->info.st_mtim.tv_nsec)
			cmp = -1;
		else if (a->info.st_mtim.tv_nsec > b->info.st_mtim.tv_nsec)
			cmp = 1;
		break;
	}
	if (desc && cmp != 0)
		cmp = -cmp;
	if (cmp == 0)
		cmp = utf8_ci_strcmp(a->name, b->name);
	return cmp;
}

#define DEFINE_CMP(fn, fld, dsc, df) \
	static int fn(const void *a, const void *b) \
	{ \
		return cmp_entry((const struct file_entry *)a, \
				 (const struct file_entry *)b, (fld), (dsc), (df)); \
	}

DEFINE_CMP(cmp_name_asc_df0, FILE_SORT_NAME, 0, 0)
DEFINE_CMP(cmp_name_asc_df1, FILE_SORT_NAME, 0, 1)
DEFINE_CMP(cmp_name_dsc_df0, FILE_SORT_NAME, 1, 0)
DEFINE_CMP(cmp_name_dsc_df1, FILE_SORT_NAME, 1, 1)
DEFINE_CMP(cmp_size_asc_df0, FILE_SORT_SIZE, 0, 0)
DEFINE_CMP(cmp_size_asc_df1, FILE_SORT_SIZE, 0, 1)
DEFINE_CMP(cmp_size_dsc_df0, FILE_SORT_SIZE, 1, 0)
DEFINE_CMP(cmp_size_dsc_df1, FILE_SORT_SIZE, 1, 1)
DEFINE_CMP(cmp_time_asc_df0, FILE_SORT_MTIME, 0, 0)
DEFINE_CMP(cmp_time_asc_df1, FILE_SORT_MTIME, 0, 1)
DEFINE_CMP(cmp_time_dsc_df0, FILE_SORT_MTIME, 1, 0)
DEFINE_CMP(cmp_time_dsc_df1, FILE_SORT_MTIME, 1, 1)
#undef DEFINE_CMP

static int (*sort_comparator(enum file_sort_field field, int desc, int dirs_first))(const void *, const void *)
{
	static int (*const table[3][2][2])(const void *, const void *) = {
		{ { cmp_name_asc_df0, cmp_name_asc_df1 }, { cmp_name_dsc_df0, cmp_name_dsc_df1 } },
		{ { cmp_size_asc_df0, cmp_size_asc_df1 }, { cmp_size_dsc_df0, cmp_size_dsc_df1 } },
		{ { cmp_time_asc_df0, cmp_time_asc_df1 }, { cmp_time_dsc_df0, cmp_time_dsc_df1 } },
	};
	int f = (int)field;
	int d = desc ? 1 : 0;
	int df = dirs_first ? 1 : 0;

	if (f < FILE_SORT_NAME || f > FILE_SORT_MTIME)
		f = FILE_SORT_NAME;
	return table[f][d][df];
}

static void sync_page(struct file_browser *b, size_t offset)
{
	size_t count = 0;

	if (offset < b->total_count) {
		count = b->total_count - offset;
		if (count > FILE_PAGE)
			count = FILE_PAGE;
		memcpy(b->rows, b->entries + offset, count * sizeof(b->rows[0]));
	}
	b->offset = offset;
	b->count = count;
	b->more = (offset + count < b->total_count) ? 1 : 0;
	b->selected = 0;
	b->details = 0;
}

static void sync_rows_only(struct file_browser *b)
{
	if (b->count && b->offset + b->count <= b->total_count)
		memcpy(b->rows, b->entries + b->offset, b->count * sizeof(b->rows[0]));
}

static void select_name_on_page(struct file_browser *b, const char *name)
{
	if (!name || !name[0])
		return;
	for (size_t i = 0; i < b->count; ++i) {
		if (!strcmp(b->rows[i].name, name)) {
			b->selected = i;
			break;
		}
	}
}

static int ensure_entries_cap(struct file_entry **buf, size_t *cap, size_t need)
{
	size_t next;
	struct file_entry *grown;

	if (need <= *cap)
		return 0;
	next = *cap ? *cap : 32;
	while (next < need) {
		if (next > ((size_t)-1) / 2 / sizeof(**buf)) {
			errno = ENOMEM;
			return -1;
		}
		next *= 2;
	}
	grown = realloc(*buf, next * sizeof(**buf));
	if (!grown) {
		errno = ENOMEM;
		return -1;
	}
	*buf = grown;
	*cap = next;
	return 0;
}

static int read_dir_fd(int dirfd, int show_hidden, int in_trash,
		       struct file_entry **out_items, size_t *out_count, size_t *out_cap)
{
	int dir = openat(dirfd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	DIR *list;
	int err = 0;
	struct file_entry *items = NULL;
	size_t count = 0, cap = 0;

	if (dir < 0)
		return -1;
	list = fdopendir(dir);
	if (!list) {
		err = errno;
		close(dir);
		errno = err;
		return -1;
	}
	for (;;) {
		struct stat st;
		struct dirent *entry;

		errno = 0;
		entry = readdir(list);
		if (!entry) {
			err = errno;
			break;
		}
		if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
			continue;
		if (entry->d_name[0] == '.' && !show_hidden && !in_trash)
			continue;
		if (!canvas_text_valid(entry->d_name, sizeof(items[0].name)))
			continue;
		if (fstatat(dir, entry->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0)
			continue;
		if (!S_ISDIR(st.st_mode) && !S_ISREG(st.st_mode) && !(in_trash && S_ISLNK(st.st_mode)))
			continue;
		if (ensure_entries_cap(&items, &cap, count + 1) != 0) {
			err = ENOMEM;
			break;
		}
		memset(&items[count], 0, sizeof(items[count]));
		copy_str(items[count].name, sizeof(items[count].name), entry->d_name);
		items[count].info = st;
		++count;
	}
	if (closedir(list) != 0 && !err)
		err = errno;
	if (err) {
		free(items);
		errno = err;
		return -1;
	}
	*out_items = items;
	*out_count = count;
	*out_cap = cap;
	return 0;
}

static int rebuild_view(struct file_browser *b, const char *focus_name,
			size_t keep_offset, int use_keep_offset)
{
	size_t matched = 0;
	size_t sel_count = 0;

	if (b->all_count > 0 && ensure_entries_cap(&b->entries, &b->entries_cap, b->all_count) != 0)
		return -1;
	for (size_t i = 0; i < b->all_count; ++i) {
		if (!utf8_ci_contains(b->all_entries[i].name, b->search) ||
		    !name_suffix_matches(b, &b->all_entries[i]))
			continue;
		b->entries[matched] = b->all_entries[i];
		if (b->entries[matched].selected)
			++sel_count;
		++matched;
	}
	b->total_count = matched;
	b->selected_count = sel_count;
	if (b->total_count > 1)
		qsort(b->entries, b->total_count, sizeof(b->entries[0]),
		      sort_comparator(b->sort_field, b->sort_desc, b->dirs_first));
	if (b->has_anchor && b->select_anchor >= b->total_count)
		b->has_anchor = 0;
	if (use_keep_offset) {
		sync_page(b, keep_offset);
		if (focus_name && focus_name[0])
			select_name_on_page(b, focus_name);
	} else if (focus_name && focus_name[0]) {
		size_t found = b->total_count;

		for (size_t i = 0; i < b->total_count; ++i) {
			if (!strcmp(b->entries[i].name, focus_name)) {
				found = i;
				break;
			}
		}
		if (found < b->total_count) {
			size_t page_off = found - (found % FILE_PAGE);

			sync_page(b, page_off);
			b->selected = found - page_off;
		} else {
			sync_page(b, 0);
		}
	} else {
		sync_page(b, 0);
	}
	return 0;
}

static void sync_selection_to_all(struct file_browser *b)
{
	for (size_t i = 0; i < b->all_count; ++i)
		b->all_entries[i].selected = 0;
	for (size_t i = 0; i < b->total_count; ++i) {
		if (!b->entries[i].selected)
			continue;
		for (size_t j = 0; j < b->all_count; ++j) {
			if (!strcmp(b->all_entries[j].name, b->entries[i].name)) {
				b->all_entries[j].selected = 1;
				break;
			}
		}
	}
}

/* The anchor is an index into the sorted list. Before the list is rebuilt it
 * is remembered by name, and looked up again afterwards, so that it stays on
 * its entry when entries move or disappear. */
static void remember_anchor(const struct file_browser *b, char name[NAME_MAX + 1], int *tracked)
{
	*tracked = 0;
	if (b->has_anchor && b->select_anchor < b->total_count) {
		copy_str(name, NAME_MAX + 1, b->entries[b->select_anchor].name);
		*tracked = 1;
	}
}

static void restore_anchor(struct file_browser *b, const char *name, int tracked)
{
	if (!tracked)
		return;
	for (size_t i = 0; i < b->total_count; ++i) {
		if (!strcmp(b->entries[i].name, name)) {
			b->select_anchor = i;
			b->has_anchor = 1;
			return;
		}
	}
	b->has_anchor = 0;
}

static int reload_dir_ex(struct file_browser *b, const char *focus_name,
			 size_t target_offset, int use_target_offset, int preserve_selection)
{
	struct file_entry *fresh = NULL;
	size_t fresh_count = 0, fresh_cap = 0;
	char **saved_sel = NULL;
	size_t saved_sel_count = 0;
	char anchor_name[NAME_MAX + 1];
	int tracked = 0;
	int ret;

	anchor_name[0] = '\0';

	if (!b || !b->depth) {
		errno = EINVAL;
		return -1;
	}
	if (preserve_selection && b->selected_count > 0) {
		saved_sel = calloc(b->selected_count, sizeof(*saved_sel));
		if (saved_sel) {
			for (size_t i = 0; i < b->total_count && saved_sel_count < b->selected_count; ++i) {
				if (b->entries[i].selected) {
					saved_sel[saved_sel_count] = strdup_local(b->entries[i].name);
					if (saved_sel[saved_sel_count])
						++saved_sel_count;
				}
			}
		}
	}
	if (read_dir_fd(b->levels[b->depth - 1], b->show_hidden, b->in_trash,
			&fresh, &fresh_count, &fresh_cap) != 0) {
		int err = errno;

		for (size_t i = 0; i < saved_sel_count; ++i)
			free(saved_sel[i]);
		free(saved_sel);
		errno = err;
		return -1;
	}
	if (saved_sel_count > 0) {
		for (size_t i = 0; i < fresh_count; ++i) {
			for (size_t j = 0; j < saved_sel_count; ++j) {
				if (!strcmp(fresh[i].name, saved_sel[j])) {
					fresh[i].selected = 1;
					break;
				}
			}
		}
	}
	for (size_t i = 0; i < saved_sel_count; ++i)
		free(saved_sel[i]);
	free(saved_sel);

	free(b->all_entries);
	b->all_entries = fresh;
	b->all_count = fresh_count;
	b->all_cap = fresh_cap;
	if (!preserve_selection)
		b->has_anchor = 0;
	else
		remember_anchor(b, anchor_name, &tracked);
	ret = rebuild_view(b, focus_name, target_offset, use_target_offset);
	restore_anchor(b, anchor_name, tracked);
	return ret;
}

/* -------------------------------------------------------------------------
 * History and clipboard helpers
 * ------------------------------------------------------------------------- */

static void free_string_list(char ***list, size_t *count, size_t *cap)
{
	if (*list) {
		for (size_t i = 0; i < *count; ++i)
			free((*list)[i]);
		free(*list);
	}
	*list = NULL;
	*count = 0;
	*cap = 0;
}

static void history_push(struct file_browser *b, const char *path)
{
	char *dup;

	if (!b || !path || !path[0])
		return;
	if (b->history_count > 0 && strcmp(b->history[b->history_pos], path) == 0)
		return;
	if (b->history_count > 0 && b->history_pos + 1 < b->history_count) {
		for (size_t i = b->history_pos + 1; i < b->history_count; ++i)
			free(b->history[i]);
		b->history_count = b->history_pos + 1;
	}
	dup = strdup_local(path);
	if (!dup)
		return;
	if (b->history_count >= FILE_HISTORY_MAX) {
		free(b->history[0]);
		memmove(b->history, b->history + 1, (b->history_count - 1) * sizeof(*b->history));
		--b->history_count;
		if (b->history_pos > 0)
			--b->history_pos;
	}
	if (b->history_count >= b->history_cap) {
		size_t next = b->history_cap ? b->history_cap * 2 : 16;
		char **grown;

		if (next > FILE_HISTORY_MAX)
			next = FILE_HISTORY_MAX;
		grown = realloc(b->history, next * sizeof(*b->history));
		if (!grown) {
			free(dup);
			return;
		}
		b->history = grown;
		b->history_cap = next;
	}
	b->history[b->history_count] = dup;
	b->history_pos = b->history_count;
	++b->history_count;
}

/* -------------------------------------------------------------------------
 * Lifecycle, navigation and legacy API
 * ------------------------------------------------------------------------- */

static void init_defaults_if_fresh(struct file_browser *b)
{
	if (b->depth == 0 && !b->current_path[0]) {
		b->sort_field = FILE_SORT_NAME;
		b->sort_desc = 0;
		b->dirs_first = 1;
		b->show_hidden = 0;
		b->active_place = -1;
		(void)resolve_home_dir(b, b->home_path);
	}
}

void file_browser_close(struct file_browser *b)
{
	if (!b)
		return;
	while (b->depth)
		close(b->levels[--b->depth]);
	free(b->all_entries);
	b->all_entries = NULL;
	b->all_count = b->all_cap = 0;
	free(b->entries);
	b->entries = NULL;
	b->total_count = b->entries_cap = 0;
	free_string_list(&b->history, &b->history_count, &b->history_cap);
	b->history_pos = 0;
	free_string_list(&b->clipboard, &b->clipboard_count, &b->clipboard_cap);
	b->clipboard_op = FILE_CLIPBOARD_NONE;
	memset(b->name_suffixes, 0, sizeof(b->name_suffixes));
	b->offset = b->count = b->selected = 0;
	b->more = b->details = 0;
	b->selected_count = 0;
	b->select_anchor = 0;
	b->has_anchor = 0;
	b->in_trash = 0;
	b->active_place = -1;
	b->current_path[0] = '\0';
	b->root_path[0] = '\0';
	b->search[0] = '\0';
}

static int build_stack_from_anchor(const char *anchor, const char *target,
				   int new_levels[FILE_DEPTH],
				   char new_folder[FILE_DEPTH][NAME_MAX + 1],
				   size_t *out_depth)
{
	size_t depth = 0;
	int fd = open(anchor, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);

	if (fd < 0)
		return -1;
	new_levels[0] = fd;
	new_folder[0][0] = '\0';
	depth = 1;

	if (strcmp(anchor, target) != 0) {
		const char *rel = target + strlen(anchor);

		while (*rel == '/')
			++rel;
		while (*rel) {
			const char *slash = strchr(rel, '/');
			size_t clen = slash ? (size_t)(slash - rel) : strlen(rel);
			char comp[NAME_MAX + 1];
			int next_fd;

			if (depth >= FILE_DEPTH || !clen || clen > NAME_MAX) {
				errno = ELOOP;
				goto fail;
			}
			memcpy(comp, rel, clen);
			comp[clen] = '\0';
			next_fd = openat(new_levels[depth - 1], comp,
					 O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
			if (next_fd < 0)
				goto fail;
			copy_str(new_folder[depth], sizeof(new_folder[depth]), comp);
			new_levels[depth++] = next_fd;
			if (!slash)
				break;
			rel = slash + 1;
			while (*rel == '/')
				++rel;
		}
	}
	*out_depth = depth;
	return 0;

fail:
	{
		int saved = errno;

		while (depth)
			close(new_levels[--depth]);
		errno = saved;
		return -1;
	}
}

static int open_canonical_dir(struct file_browser *b, const char *canonical,
			      int force_anchor, const char *focus_name, int record_history)
{
	int new_levels[FILE_DEPTH];
	char new_folder[FILE_DEPTH][NAME_MAX + 1];
	size_t new_depth = 0;
	char new_root[PATH_MAX] = "";
	char trash_files[PATH_MAX], canon_trash[PATH_MAX];
	int new_in_trash = 0;
	struct file_entry *fresh = NULL;
	size_t fresh_count = 0, fresh_cap = 0;
	int built = 0;

	new_levels[0] = -1;
	memset(new_folder, 0, sizeof(new_folder));
	if (resolve_trash_paths(b, NULL, trash_files, NULL) == 0) {
		const char *cmp_trash = realpath(trash_files, canon_trash) ? canon_trash : trash_files;

		if (path_is_same_or_descendant(cmp_trash, canonical)) {
			new_in_trash = 1;
			if (build_stack_from_anchor(cmp_trash, canonical,
						    new_levels, new_folder, &new_depth) == 0) {
				copy_str(new_root, sizeof(new_root), cmp_trash);
				built = 1;
			}
		}
	}
	if (!built && !force_anchor && b->root_path[0] &&
	    path_is_same_or_descendant(b->root_path, canonical)) {
		if (build_stack_from_anchor(b->root_path, canonical,
					    new_levels, new_folder, &new_depth) == 0) {
			copy_str(new_root, sizeof(new_root), b->root_path);
			built = 1;
		}
	}
	if (!built && !force_anchor && b->home_path[0] &&
	    path_is_same_or_descendant(b->home_path, canonical)) {
		if (build_stack_from_anchor(b->home_path, canonical,
					    new_levels, new_folder, &new_depth) == 0) {
			copy_str(new_root, sizeof(new_root), b->home_path);
			built = 1;
		}
	}
	if (!built) {
		int fd = open(canonical, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);

		if (fd < 0) {
			set_error(b, L_("打开目录失败"), canonical, errno);
			return -1;
		}
		new_levels[0] = fd;
		new_folder[0][0] = '\0';
		new_depth = 1;
		copy_str(new_root, sizeof(new_root), canonical);
	}

	if (read_dir_fd(new_levels[new_depth - 1], b->show_hidden, new_in_trash,
			&fresh, &fresh_count, &fresh_cap) != 0) {
		int err = errno;

		while (new_depth)
			close(new_levels[--new_depth]);
		set_error(b, L_("读取目录失败"), canonical, err);
		return -1;
	}

	while (b->depth)
		close(b->levels[--b->depth]);
	memcpy(b->levels, new_levels, new_depth * sizeof(new_levels[0]));
	memset(b->offsets, 0, sizeof(b->offsets));
	memcpy(b->folder, new_folder, new_depth * sizeof(new_folder[0]));
	b->depth = new_depth;
	copy_str(b->root_path, sizeof(b->root_path), new_root);
	copy_str(b->current_path, sizeof(b->current_path), canonical);
	b->search[0] = '\0';
	b->has_anchor = 0;
	b->selected_count = 0;

	free(b->all_entries);
	b->all_entries = fresh;
	b->all_count = fresh_count;
	b->all_cap = fresh_cap;

	update_location_flags(b);
	if (rebuild_view(b, focus_name, 0, 0) != 0) {
		set_error(b, L_("构建目录视图失败"), canonical, errno);
		return -1;
	}
	clear_error(b);
	if (record_history)
		history_push(b, b->current_path);
	return 0;
}

int file_browser_open(struct file_browser *b, const char *root)
{
	char canonical[PATH_MAX];
	char home[PATH_MAX];

	if (!b)
		return -1;
	file_browser_close(b);
	memset(b, 0, sizeof(*b));
	b->sort_field = FILE_SORT_NAME;
	b->sort_desc = 0;
	b->dirs_first = 1;
	b->show_hidden = 0;
	b->active_place = -1;

	home[0] = '\0';
	(void)resolve_home_dir(b, home);
	copy_str(b->home_path, sizeof(b->home_path), home);

	if (!root) {
		if (!home[0]) {
			set_error(b, L_("打开主目录失败"), "", ENOENT);
			return -1;
		}
		root = home;
	}
	if (root[0] != '/') {
		set_error(b, L_("打开目录失败"), root, EINVAL);
		return -1;
	}
	errno = 0;
	if (!realpath(root, canonical)) {
		set_error(b, L_("打开目录失败"), root, errno ? errno : ENOENT);
		return -1;
	}
	if (strcmp(root, canonical) != 0) {
		set_error(b, L_("目录路径包含符号链接或非规范路径"), root, EINVAL);
		return -1;
	}
	if (open_canonical_dir(b, canonical, 1, NULL, 1) != 0) {
		int err = b->last_errno;
		char err_path[PATH_MAX];
		char err_msg[FILE_ERROR_MAX];

		copy_str(err_path, sizeof(err_path), b->last_error_path);
		copy_str(err_msg, sizeof(err_msg), b->last_error);
		file_browser_close(b);
		b->error = 1;
		b->last_errno = err;
		copy_str(b->last_error_path, sizeof(b->last_error_path), err_path);
		copy_str(b->last_error, sizeof(b->last_error), err_msg);
		return -1;
	}
	return 0;
}

static int open_entry_internal(struct file_browser *b, struct file_entry *row)
{
	struct stat actual;
	int parent;
	char next_path[PATH_MAX];

	if (!b || !b->depth || !row)
		return -1;
	parent = b->levels[b->depth - 1];
	if (join_path(next_path, sizeof(next_path), b->current_path, row->name) != 0) {
		set_error(b, L_("打开条目失败"), row->name, errno);
		return -1;
	}
	if (fstatat(parent, row->name, &actual, AT_SYMLINK_NOFOLLOW) != 0) {
		set_error(b, L_("读取条目状态失败"), next_path, errno);
		return -1;
	}
	if (actual.st_ino != row->info.st_ino || actual.st_dev != row->info.st_dev ||
	    S_ISDIR(actual.st_mode) != S_ISDIR(row->info.st_mode) ||
	    S_ISREG(actual.st_mode) != S_ISREG(row->info.st_mode)) {
		set_error(b, L_("条目已变化"), next_path, ESTALE);
		return -1;
	}
	if (S_ISREG(actual.st_mode)) {
		row->info = actual;
		if (b->offset + b->selected < b->total_count &&
		    !strcmp(b->entries[b->offset + b->selected].name, row->name))
			b->entries[b->offset + b->selected].info = actual;
		b->details = 1;
		clear_error(b);
		return 0;
	}
	if (!S_ISDIR(actual.st_mode)) {
		set_error(b, L_("不支持打开符号链接或特殊文件"), next_path, ENOTDIR);
		return -1;
	}
	if (b->depth == FILE_DEPTH) {
		set_error(b, L_("目录层级超出上限"), next_path, ELOOP);
		return -1;
	}
	int fd = openat(parent, row->name, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);

	if (fd < 0) {
		set_error(b, L_("进入目录失败"), next_path, errno);
		return -1;
	}
	if (fstat(fd, &actual) != 0) {
		int err = errno ? errno : EIO;

		close(fd);
		set_error(b, L_("读取目录状态失败"), next_path, err);
		return -1;
	}
	if (actual.st_ino != row->info.st_ino || actual.st_dev != row->info.st_dev) {
		close(fd);
		set_error(b, L_("目录已变化"), next_path, ESTALE);
		return -1;
	}

	char old_path[PATH_MAX];
	char old_search[FILE_SEARCH_MAX];
	char entry_name[NAME_MAX + 1];

	copy_str(old_path, sizeof(old_path), b->current_path);
	copy_str(old_search, sizeof(old_search), b->search);
	copy_str(entry_name, sizeof(entry_name), row->name);

	copy_str(b->folder[b->depth], sizeof(b->folder[b->depth]), entry_name);
	b->offsets[b->depth - 1] = b->offset;
	b->levels[b->depth++] = fd;
	copy_str(b->current_path, sizeof(b->current_path), next_path);
	b->search[0] = '\0';
	update_location_flags(b);
	if (reload_dir_ex(b, NULL, 0, 1, 0) != 0) {
		int err = errno;

		close(b->levels[--b->depth]);
		copy_str(b->current_path, sizeof(b->current_path), old_path);
		copy_str(b->search, sizeof(b->search), old_search);
		update_location_flags(b);
		set_error(b, L_("读取目录失败"), next_path, err);
		return -1;
	}
	clear_error(b);
	history_push(b, b->current_path);
	return 0;
}

static int open_selected(struct file_browser *b)
{
	if (!b || b->selected >= b->count)
		return -1;
	return open_entry_internal(b, &b->rows[b->selected]);
}

int file_browser_open_entry(struct file_browser *b, size_t index)
{
	size_t page_off;

	if (!b || !b->depth || index >= b->total_count) {
		set_error(b, L_("打开条目失败"), "", EINVAL);
		return -1;
	}
	page_off = index - (index % FILE_PAGE);
	sync_page(b, page_off);
	b->selected = index - page_off;
	return open_selected(b);
}

static void rebuild_current_path_from_levels(struct file_browser *b, size_t depth, char out[PATH_MAX])
{
	copy_str(out, PATH_MAX, b->root_path);
	for (size_t i = 1; i < depth; ++i) {
		char next[PATH_MAX];

		if (join_path(next, sizeof(next), out, b->folder[i]) != 0)
			break;
		copy_str(out, PATH_MAX, next);
	}
}

void file_browser_level(struct file_browser *b, size_t level)
{
	size_t previous;
	char old_path[PATH_MAX], new_path[PATH_MAX];
	char old_search[FILE_SEARCH_MAX];
	char child_name[NAME_MAX + 1];

	if (!b)
		return;
	previous = b->depth;
	if (!previous || level >= previous - 1)
		return;
	copy_str(old_path, sizeof(old_path), b->current_path);
	copy_str(old_search, sizeof(old_search), b->search);
	copy_str(child_name, sizeof(child_name), b->folder[level + 1]);
	rebuild_current_path_from_levels(b, level + 1, new_path);

	b->depth = level + 1;
	copy_str(b->current_path, sizeof(b->current_path), new_path);
	b->search[0] = '\0';
	update_location_flags(b);
	if (reload_dir_ex(b, child_name, b->offsets[level], 1, 0) != 0) {
		int err = errno;

		b->depth = previous;
		copy_str(b->current_path, sizeof(b->current_path), old_path);
		copy_str(b->search, sizeof(b->search), old_search);
		update_location_flags(b);
		set_error(b, L_("返回上级目录失败"), new_path, err);
		return;
	}
	clear_error(b);
	while (previous > b->depth)
		close(b->levels[--previous]);
	history_push(b, b->current_path);
}

int file_browser_refresh(struct file_browser *b)
{
	char selected[NAME_MAX + 1] = "";

	if (!b || !b->depth)
		return -1;
	if (b->selected < b->count)
		copy_str(selected, sizeof(selected), b->rows[b->selected].name);
	if (reload_dir_ex(b, selected, b->offset, 1, 1) != 0) {
		set_error(b, L_("刷新目录失败"), b->current_path, errno);
		return -1;
	}
	if (!b->count && b->offset) {
		sync_page(b, 0);
		select_name_on_page(b, selected);
	}
	clear_error(b);
	return 0;
}

void file_browser_key(struct file_browser *b, int key)
{
	if (!b || !b->depth)
		return;
	clear_error(b);
	if ((key == 'u' || key == 8 || key == 127) && b->depth > 1) {
		file_browser_level(b, b->depth - 2);
	} else if ((key == 'p' && b->offset) || (key == ']' && b->more)) {
		size_t offset = key == 'p'
			? (b->offset >= FILE_PAGE ? b->offset - FILE_PAGE : 0)
			: b->offset + FILE_PAGE;

		sync_page(b, offset);
	} else if (key == 'r') {
		(void)file_browser_refresh(b);
	} else if (key == 'j' || key == 'k') {
		if (key == 'j' && b->selected + 1 < b->count) {
			++b->selected;
		} else if (key == 'k' && b->selected) {
			--b->selected;
		} else if (key == 'j' && b->more) {
			sync_page(b, b->offset + FILE_PAGE);
		} else if (key == 'k' && b->offset) {
			size_t prev_off = b->offset >= FILE_PAGE ? b->offset - FILE_PAGE : 0;

			sync_page(b, prev_off);
			if (b->count)
				b->selected = b->count - 1;
		}
		b->details = 0;
	} else {
		int numbered = key >= '1' && key < '1' + FILE_PAGE;
		size_t index = numbered ? (size_t)(key - '1') : b->selected;

		if (index < b->count && (numbered || key == '\r' || key == '\n')) {
			b->selected = index;
			b->details = 0;
			if (open_selected(b) != 0)
				b->error = 1;
		}
	}
}

int file_browser_navigate(struct file_browser *b, const char *path)
{
	char expanded[PATH_MAX];
	char canonical[PATH_MAX];
	struct stat st;

	if (!b || !path || !path[0]) {
		set_error(b, L_("路径跳转失败"), path ? path : "", EINVAL);
		return -1;
	}
	init_defaults_if_fresh(b);
	if (path[0] == '~' && (path[1] == '\0' || path[1] == '/')) {
		char home[PATH_MAX];

		if (resolve_home_dir(b, home) != 0) {
			set_error(b, L_("解析主目录失败"), path, errno);
			return -1;
		}
		if (path[1] == '\0') {
			copy_str(expanded, sizeof(expanded), home);
		} else if (join_path(expanded, sizeof(expanded), home, path + 2) != 0) {
			set_error(b, L_("路径过长"), path, errno);
			return -1;
		}
	} else if (path[0] == '/') {
		if (copy_str(expanded, sizeof(expanded), path) != 0) {
			set_error(b, L_("路径过长"), path, ENAMETOOLONG);
			return -1;
		}
	} else if (b->current_path[0]) {
		if (join_path(expanded, sizeof(expanded), b->current_path, path) != 0) {
			set_error(b, L_("路径过长"), path, errno);
			return -1;
		}
	} else {
		set_error(b, L_("路径必须为绝对路径"), path, EINVAL);
		return -1;
	}
	if (!realpath(expanded, canonical)) {
		set_error(b, L_("路径不存在或不可访问"), expanded, errno);
		return -1;
	}
	if (stat(canonical, &st) != 0) {
		set_error(b, L_("读取路径状态失败"), canonical, errno);
		return -1;
	}
	if (!S_ISDIR(st.st_mode)) {
		set_error(b, L_("目标不是目录"), canonical, ENOTDIR);
		return -1;
	}
	return open_canonical_dir(b, canonical, 0, NULL, 1);
}

int file_browser_goto_place(struct file_browser *b, enum file_place place)
{
	struct file_place_info info;
	int force_anchor = 0;

	if (!b)
		return -1;
	memset(&info, 0, sizeof(info));
	init_defaults_if_fresh(b);
	if (place == FILE_PLACE_TRASH) {
		char files[PATH_MAX];
		char fail_path[PATH_MAX] = "";
		int fail_errno = 0;

		if (ensure_trash_dirs(b, NULL, files, NULL, fail_path, &fail_errno) != 0) {
			set_error(b, L_("初始化回收站失败"), fail_path, fail_errno);
			return -1;
		}
		return open_canonical_dir(b, files, 1, NULL, 1);
	}
	if (file_browser_place_info(b, place, &info) != 0 || !info.available || !info.path[0]) {
		set_error(b, L_("快捷位置不可用"), info.path[0] ? info.path : "", ENOENT);
		return -1;
	}
	if (place == FILE_PLACE_HOME || place == FILE_PLACE_DEVICES)
		force_anchor = 1;
	return open_canonical_dir(b, info.path, force_anchor, NULL, 1);
}

int file_browser_can_up(const struct file_browser *b)
{
	if (!b || !b->depth)
		return 0;
	if (b->in_trash && b->depth == 1)
		return 0;
	return b->depth > 1 || strcmp(b->current_path, "/") != 0;
}

int file_browser_up(struct file_browser *b)
{
	char parent[PATH_MAX], child[NAME_MAX + 1];

	if (!b || !b->depth)
		return -1;
	if (b->in_trash && b->depth == 1) {
		clear_error(b);
		return 0;
	}
	if (b->depth > 1) {
		file_browser_level(b, b->depth - 2);
		return b->error ? -1 : 0;
	}
	if (strcmp(b->current_path, "/") == 0) {
		clear_error(b);
		return 0;
	}
	if (split_parent_base(b->current_path, parent, child) != 0) {
		set_error(b, L_("计算上级目录失败"), b->current_path, errno);
		return -1;
	}
	return open_canonical_dir(b, parent, 0, child, 1);
}

int file_browser_can_back(const struct file_browser *b)
{
	return b && b->depth > 0 && b->history_count > 1 && b->history_pos > 0;
}

int file_browser_back(struct file_browser *b)
{
	if (!file_browser_can_back(b)) {
		set_error(b, L_("没有可返回的历史目录"), b ? b->current_path : "", ENOENT);
		return -1;
	}
	if (open_canonical_dir(b, b->history[b->history_pos - 1], 0, NULL, 0) != 0)
		return -1;
	--b->history_pos;
	return 0;
}

int file_browser_can_forward(const struct file_browser *b)
{
	return b && b->depth > 0 && b->history_pos + 1 < b->history_count;
}

int file_browser_forward(struct file_browser *b)
{
	if (!file_browser_can_forward(b)) {
		set_error(b, L_("没有可前进的历史目录"), b ? b->current_path : "", ENOENT);
		return -1;
	}
	if (open_canonical_dir(b, b->history[b->history_pos + 1], 0, NULL, 0) != 0)
		return -1;
	++b->history_pos;
	return 0;
}

const char *file_browser_path(const struct file_browser *b)
{
	return (b && b->depth) ? b->current_path : "";
}

/* -------------------------------------------------------------------------
 * Search, sorting, hidden toggle and full-list inspection
 * ------------------------------------------------------------------------- */

int file_browser_set_search(struct file_browser *b, const char *query)
{
	size_t len;
	char anchor_name[NAME_MAX + 1];
	int tracked = 0;
	int ret;

	if (!b)
		return -1;
	if (!query)
		query = "";
	len = strlen(query);
	if (len >= sizeof(b->search) || !occ_utf8_valid(query, len)) {
		set_error(b, L_("搜索关键词无效"), query, EINVAL);
		return -1;
	}
	memcpy(b->search, query, len + 1);
	if (b->depth) {
		remember_anchor(b, anchor_name, &tracked);
		ret = rebuild_view(b, NULL, 0, 0);
		restore_anchor(b, anchor_name, tracked);
		if (ret != 0) {
			set_error(b, L_("应用搜索过滤失败"), b->current_path, errno);
			return -1;
		}
		sync_selection_to_all(b);
	}
	clear_error(b);
	return 0;
}

const char *file_browser_search(const struct file_browser *b)
{
	return b ? b->search : "";
}

void file_browser_set_sort(struct file_browser *b, enum file_sort_field field,
			   int descending, int dirs_first)
{
	char focus[NAME_MAX + 1] = "";
	char anchor_name[NAME_MAX + 1];
	int f = (int)field;
	int tracked = 0;

	if (!b)
		return;
	if (f < FILE_SORT_NAME || f > FILE_SORT_MTIME)
		field = FILE_SORT_NAME;
	if (b->selected < b->count)
		copy_str(focus, sizeof(focus), b->rows[b->selected].name);
	b->sort_field = field;
	b->sort_desc = descending ? 1 : 0;
	b->dirs_first = dirs_first ? 1 : 0;
	if (b->depth) {
		sync_selection_to_all(b);
		remember_anchor(b, anchor_name, &tracked);
		(void)rebuild_view(b, focus[0] ? focus : NULL, 0, 0);
		restore_anchor(b, anchor_name, tracked);
	}
}

int file_browser_set_show_hidden(struct file_browser *b, int show_hidden)
{
	if (!b)
		return -1;
	b->show_hidden = show_hidden ? 1 : 0;
	if (!b->depth)
		return 0;
	return file_browser_refresh(b);
}

size_t file_browser_total(const struct file_browser *b)
{
	return b ? b->total_count : 0;
}

const struct file_entry *file_browser_entry(const struct file_browser *b, size_t index)
{
	if (!b || index >= b->total_count)
		return NULL;
	return &b->entries[index];
}

int file_browser_set_suffixes(struct file_browser *b, const char *suffixes)
{
	char packed[FILE_SUFFIX_MAX];
	size_t used = 0;
	const char *at = suffixes;

	if (!b)
		return -1;
	memset(packed, 0, sizeof(packed));
	/* Suffixes are kept in lower case without spaces, each one starting with
	 * a dot, as NUL-separated words after a double NUL. */
	while (at && *at) {
		const char *comma = strchr(at, ',');
		size_t len = comma ? (size_t)(comma - at) : strlen(at);
		char token[NAME_MAX + 2];
		size_t token_len = 0;

		while (len && at[0] == ' ') {
			++at;
			--len;
		}
		while (len && at[len - 1] == ' ')
			--len;
		if (!len || len > NAME_MAX) {
			set_error(b, L_("名称后缀无效"), suffixes, EINVAL);
			return -1;
		}
		if (at[0] != '.')
			token[token_len++] = '.';
		for (size_t i = 0; i < len; ++i)
			token[token_len++] = (char)ascii_tolower((unsigned char)at[i]);
		token[token_len] = '\0';
		if (used + token_len + 2 > sizeof(packed)) {
			set_error(b, L_("名称后缀无效"), suffixes, E2BIG);
			return -1;
		}
		memcpy(packed + used, token, token_len + 1);
		used += token_len + 1;
		at = comma ? comma + 1 : "";
	}
	memcpy(b->name_suffixes, packed, sizeof(packed));
	if (b->depth) {
		char anchor_name[NAME_MAX + 1];
		int tracked = 0;

		sync_selection_to_all(b);
		remember_anchor(b, anchor_name, &tracked);
		(void)rebuild_view(b, NULL, 0, 0);
		restore_anchor(b, anchor_name, tracked);
	}
	clear_error(b);
	return 0;
}

/* -------------------------------------------------------------------------
 * Multi-selection
 * ------------------------------------------------------------------------- */

static void focus_index(struct file_browser *b, size_t index)
{
	size_t page_off = index - (index % FILE_PAGE);

	if (page_off != b->offset)
		sync_page(b, page_off);
	else
		sync_rows_only(b);
	b->selected = index - b->offset;
	b->details = 0;
}

int file_browser_focus(struct file_browser *b, size_t index)
{
	if (!b || !b->depth || index >= b->total_count) {
		set_error(b, L_("定位条目失败"), b ? b->current_path : "", EINVAL);
		return -1;
	}
	focus_index(b, index);
	clear_error(b);
	return 0;
}

int file_browser_select_single(struct file_browser *b, size_t index)
{
	if (!b || index >= b->total_count)
		return -1;
	for (size_t i = 0; i < b->total_count; ++i)
		b->entries[i].selected = 0;
	b->entries[index].selected = 1;
	b->selected_count = 1;
	b->select_anchor = index;
	b->has_anchor = 1;
	sync_selection_to_all(b);
	focus_index(b, index);
	return 0;
}

int file_browser_select_toggle(struct file_browser *b, size_t index)
{
	if (!b || index >= b->total_count)
		return -1;
	if (b->entries[index].selected) {
		b->entries[index].selected = 0;
		if (b->selected_count > 0)
			--b->selected_count;
	} else {
		b->entries[index].selected = 1;
		++b->selected_count;
	}
	b->select_anchor = index;
	b->has_anchor = 1;
	sync_selection_to_all(b);
	focus_index(b, index);
	return 0;
}

int file_browser_select_range(struct file_browser *b, size_t from, size_t to)
{
	size_t lo, hi;

	if (!b || from >= b->total_count || to >= b->total_count)
		return -1;
	lo = from < to ? from : to;
	hi = from < to ? to : from;
	for (size_t i = 0; i < b->total_count; ++i)
		b->entries[i].selected = (i >= lo && i <= hi) ? 1 : 0;
	b->selected_count = hi - lo + 1;
	b->select_anchor = from;
	b->has_anchor = 1;
	sync_selection_to_all(b);
	focus_index(b, to);
	return 0;
}

/* Ctrl+Shift+click: the range from the anchor to `index` joins the selection,
 * whatever was selected staying selected. The anchor keeps its place, so the
 * next Ctrl+Shift+click extends from it again; without an anchor the range
 * starts where a plain Shift range would. */
int file_browser_select_range_add(struct file_browser *b, size_t index)
{
	size_t anchor, lo, hi;

	if (!b || index >= b->total_count)
		return -1;
	if (b->has_anchor && b->select_anchor < b->total_count)
		anchor = b->select_anchor;
	else if (b->offset + b->selected < b->total_count)
		anchor = b->offset + b->selected;
	else
		anchor = index;
	lo = anchor < index ? anchor : index;
	hi = anchor < index ? index : anchor;
	for (size_t i = lo; i <= hi; ++i) {
		if (!b->entries[i].selected) {
			b->entries[i].selected = 1;
			++b->selected_count;
		}
	}
	sync_selection_to_all(b);
	focus_index(b, index);
	return 0;
}

int file_browser_select_to(struct file_browser *b, size_t index)
{
	size_t anchor;

	if (!b || index >= b->total_count)
		return -1;
	if (b->has_anchor && b->select_anchor < b->total_count)
		anchor = b->select_anchor;
	else if (b->offset + b->selected < b->total_count)
		anchor = b->offset + b->selected;
	else
		anchor = index;
	return file_browser_select_range(b, anchor, index);
}

void file_browser_select_all(struct file_browser *b)
{
	if (!b)
		return;
	for (size_t i = 0; i < b->total_count; ++i)
		b->entries[i].selected = 1;
	b->selected_count = b->total_count;
	sync_selection_to_all(b);
	sync_rows_only(b);
}

void file_browser_select_invert(struct file_browser *b)
{
	size_t count = 0;

	if (!b)
		return;
	for (size_t i = 0; i < b->total_count; ++i) {
		b->entries[i].selected = b->entries[i].selected ? 0 : 1;
		if (b->entries[i].selected)
			++count;
	}
	b->selected_count = count;
	sync_selection_to_all(b);
	sync_rows_only(b);
}

void file_browser_select_clear(struct file_browser *b)
{
	if (!b)
		return;
	for (size_t i = 0; i < b->total_count; ++i)
		b->entries[i].selected = 0;
	b->selected_count = 0;
	b->has_anchor = 0;
	sync_selection_to_all(b);
	sync_rows_only(b);
}

int file_browser_is_selected(const struct file_browser *b, size_t index)
{
	if (!b || index >= b->total_count)
		return 0;
	return b->entries[index].selected ? 1 : 0;
}

size_t file_browser_selected_count(const struct file_browser *b)
{
	return b ? b->selected_count : 0;
}

size_t file_browser_get_selected(const struct file_browser *b, size_t *indices, size_t capacity)
{
	size_t written = 0;

	if (!b)
		return 0;
	if (indices && capacity) {
		for (size_t i = 0; i < b->total_count && written < capacity; ++i) {
			if (b->entries[i].selected)
				indices[written++] = i;
		}
	}
	return b->selected_count;
}

/* -------------------------------------------------------------------------
 * Real filesystem primitives: conflict resolution, copy, move, delete
 * ------------------------------------------------------------------------- */

static int make_autorename_name(const char *orig_name, int is_dir,
				size_t max_name_len, size_t n, char out[NAME_MAX + 1])
{
	char suffix[32];
	size_t slen, orig_len, stem_len, ext_len;
	const char *ext = "";

	if (!orig_name || !orig_name[0] || max_name_len > NAME_MAX) {
		errno = EINVAL;
		return -1;
	}
	orig_len = strlen(orig_name);
	if (n <= 1) {
		size_t clamped = utf8_clamp_len(orig_name, max_name_len);

		if (!clamped) {
			errno = ENAMETOOLONG;
			return -1;
		}
		memcpy(out, orig_name, clamped);
		out[clamped] = '\0';
		return 0;
	}
	snprintf(suffix, sizeof(suffix), " (%zu)", n);
	slen = strlen(suffix);
	if (slen >= max_name_len) {
		errno = ENAMETOOLONG;
		return -1;
	}
	if (!is_dir) {
		const char *dot = strrchr(orig_name, '.');

		if (dot && dot > orig_name && dot[1] != '\0')
			ext = dot;
	}
	ext_len = strlen(ext);
	if (ext_len + slen >= max_name_len) {
		ext = "";
		ext_len = 0;
	}
	stem_len = orig_len - ext_len;
	if (stem_len + slen + ext_len > max_name_len)
		stem_len = utf8_clamp_len(orig_name, max_name_len - slen - ext_len);
	memcpy(out, orig_name, stem_len);
	memcpy(out + stem_len, suffix, slen);
	if (ext_len)
		memcpy(out + stem_len + slen, ext, ext_len);
	out[stem_len + slen + ext_len] = '\0';
	return 0;
}

static int resolve_conflict_path(const char *dst_dir, const char *base_name, int is_dir,
				 enum file_conflict_policy policy,
				 char out_path[PATH_MAX], int *out_skipped, int *out_exists)
{
	struct stat st;

	out_path[0] = '\0';
	*out_skipped = 0;
	*out_exists = 0;
	if (join_path(out_path, PATH_MAX, dst_dir, base_name) != 0)
		return -1;
	if (lstat(out_path, &st) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (policy == FILE_CONFLICT_SKIP) {
		*out_exists = 1;
		*out_skipped = 1;
		return 0;
	}
	if (policy == FILE_CONFLICT_OVERWRITE || policy == FILE_CONFLICT_REPLACE) {
		/* The pair lands on the taken name either way; what the old entry
		 * there comes to is decided where the pair is met. */
		*out_exists = 1;
		return 0;
	}
	for (size_t n = 2; n <= FILE_RENAME_LIMIT; ++n) {
		char cand[NAME_MAX + 1];

		if (make_autorename_name(base_name, is_dir, NAME_MAX, n, cand) != 0)
			return -1;
		if (join_path(out_path, PATH_MAX, dst_dir, cand) != 0)
			return -1;
		if (lstat(out_path, &st) != 0) {
			if (errno == ENOENT) {
				*out_exists = 0;
				return 0;
			}
			return -1;
		}
	}
	errno = EEXIST;
	return -1;
}

static int resolve_entry_path(const struct file_browser *b, const char *raw_path,
			      char out[PATH_MAX], char fail_path[PATH_MAX], int *fail_errno)
{
	char expanded[PATH_MAX];
	char parent[PATH_MAX], canon_parent[PATH_MAX];
	char base[NAME_MAX + 1];
	struct stat st;

	if (!raw_path || !raw_path[0]) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, "");
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	if (raw_path[0] == '/') {
		if (copy_str(expanded, sizeof(expanded), raw_path) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, raw_path);
			if (fail_errno)
				*fail_errno = ENAMETOOLONG;
			return -1;
		}
	} else if (b && b->current_path[0]) {
		if (join_path(expanded, sizeof(expanded), b->current_path, raw_path) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, raw_path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	} else {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, raw_path);
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	if (split_parent_base(expanded, parent, base) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, expanded);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (!realpath(parent, canon_parent)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, parent);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (join_path(out, PATH_MAX, canon_parent, base) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, expanded);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (lstat(out, &st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, out);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	return 0;
}

static int write_all(int fd, const void *buf, size_t len)
{
	const unsigned char *p = (const unsigned char *)buf;
	size_t done = 0;

	while (done < len) {
		ssize_t w = write(fd, p + done, len - done);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		done += (size_t)w;
	}
	return 0;
}

/* -------------------------------------------------------------------------
 * Test-only fault injection (see tests/desktop/native/file_browser_test.h)
 * Compiled only for the test build; production has the no-op stand-in above.
 * ------------------------------------------------------------------------- */

#ifdef AIK_FILE_BROWSER_TEST
static int file_test_fault_nth[6];
static int file_test_fault_seen[6];

void file_browser_test_arm_fault(int kind, int nth)
{
	if (kind < FILE_TEST_FAULT_REMOVE_NTH || kind > FILE_TEST_FAULT_RACE_TWIN) {
		errno = EINVAL;
		return;
	}
	file_test_fault_seen[kind - 1] = 0;
	file_test_fault_nth[kind - 1] = nth > 0 ? nth : 0;
}

/* Fires an armed fault of this kind once: the step it sits at fails with EIO
 * without being performed, as if the syscall had said so. The counting fault
 * waits for its n-th step, the others fire the first time they are reached. */
static int file_test_take_fault(int kind)
{
	int slot = kind - 1;

	if (!file_test_fault_nth[slot])
		return 0;
	if (file_test_fault_nth[slot] > ++file_test_fault_seen[slot])
		return 0;
	file_test_fault_nth[slot] = 0;
	file_test_fault_seen[slot] = 0;
	errno = EIO;
	return 1;
}
#endif /* AIK_FILE_BROWSER_TEST */

static int remove_tree_depth(const char *path, int depth,
			     char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat st;

	if (depth > FILE_MAX_TREE_DEPTH) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = ELOOP;
		return -1;
	}
	if (lstat(path, &st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (!S_ISDIR(st.st_mode)) {
		if (file_test_take_fault(FILE_TEST_FAULT_REMOVE_NTH) || unlink(path) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		return 0;
	}
	DIR *dir = opendir(path);

	if (!dir) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	for (;;) {
		struct dirent *de;
		char child[PATH_MAX];

		errno = 0;
		de = readdir(dir);
		if (!de) {
			if (errno) {
				int err = errno;

				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, path);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			break;
		}
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (join_path(child, sizeof(child), path, de->d_name) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, path);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (remove_tree_depth(child, depth + 1, fail_path, fail_errno) != 0) {
			closedir(dir);
			return -1;
		}
	}
	if (closedir(dir) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (file_test_take_fault(FILE_TEST_FAULT_REMOVE_NTH) || rmdir(path) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	return 0;
}

/* Gives every folder of the tree the bits its own removal needs (0700)
 * on the way down, so a tree whose folders carry the source's read-only
 * bits can be taken back down whole. Only a staged copy of this run's
 * own is walked here -- the content a replacing copy stages under a
 * fresh ".aik-" name -- never a tree of the user's. */
static int chmod_tree_removable(const char *path, int depth)
{
	struct stat st;
	DIR *dir;

	if (depth > FILE_MAX_TREE_DEPTH)
		return 0;
	if (lstat(path, &st) != 0)
		return errno == ENOENT ? 0 : -1;
	if (!S_ISDIR(st.st_mode))
		return 0;
	(void)chmod(path, 0700);
	dir = opendir(path);
	if (!dir)
		return -1;
	for (;;) {
		struct dirent *de;
		char child[PATH_MAX];

		errno = 0;
		de = readdir(dir);
		if (!de) {
			int err = errno;

			closedir(dir);
			return err ? -1 : 0;
		}
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (join_path(child, sizeof(child), path, de->d_name) != 0) {
			closedir(dir);
			return -1;
		}
		if (chmod_tree_removable(child, depth + 1) != 0) {
			closedir(dir);
			return -1;
		}
	}
}

/* The staged copy of a replacing copy goes back down: every folder gets
 * its removal bits first (chmod_tree_removable), then the usual removal
 * takes the tree and says where it failed. */
static int remove_staged_tree(const char *path, char fail_path[PATH_MAX], int *fail_errno)
{
	(void)chmod_tree_removable(path, 0);
	return remove_tree_depth(path, 0, fail_path, fail_errno);
}

/* unlink(2) and rename(2) need write and search permission on the parent
 * directory; inside a directory carrying the sticky bit the caller must also
 * own the entry. Returns 0 when "path" can be removed from its parent,
 * otherwise -1 with the errno the removal would fail with. */
static int check_parent_allows_removal(const char *path, int *out_errno)
{
	char parent[PATH_MAX], base[NAME_MAX + 1];
	struct stat parent_st, st;

	if (split_parent_base(path, parent, base) != 0) {
		*out_errno = EINVAL;
		return -1;
	}
	if (lstat(path, &st) != 0 || lstat(parent, &parent_st) != 0) {
		*out_errno = errno ? errno : EIO;
		return -1;
	}
	if (!S_ISDIR(parent_st.st_mode)) {
		*out_errno = ENOTDIR;
		return -1;
	}
	if (access(parent, W_OK | X_OK) != 0) {
		*out_errno = errno ? errno : EACCES;
		return -1;
	}
	if ((parent_st.st_mode & S_ISVTX) && st.st_uid != geteuid()) {
		*out_errno = EPERM;
		return -1;
	}
	return 0;
}

static int source_can_be_renamed(const char *path, char fail_path[PATH_MAX], int *fail_errno)
{
	int err = 0;

	if (check_parent_allows_removal(path, &err) == 0)
		return 0;
	if (fail_path)
		copy_str(fail_path, PATH_MAX, path);
	if (fail_errno)
		*fail_errno = err;
	return -1;
}

/* Verifies that a tree can be removed completely before destructive work
 * begins (replacing an existing target directory, or copying a source tree
 * for a cross-filesystem move that must end by removing the source). Every
 * directory in the tree must be listable, and every non-empty directory must
 * allow unlinking its entries. */
static int check_tree_removable(const char *path, int depth,
				char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat st;
	DIR *dir;
	int rc = 0;
	int checked_writable = 0;
	char child[PATH_MAX];

	if (depth > FILE_MAX_TREE_DEPTH) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = ELOOP;
		return -1;
	}
	if (source_can_be_renamed(path, fail_path, fail_errno) != 0)
		return -1;
	if (lstat(path, &st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno ? errno : EIO;
		return -1;
	}
	if (!S_ISDIR(st.st_mode))
		return 0;
	if (access(path, R_OK | X_OK) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno ? errno : EACCES;
		return -1;
	}
	dir = opendir(path);
	if (!dir) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno ? errno : EACCES;
		return -1;
	}
	for (;;) {
		struct dirent *de;
		struct stat child_st;

		errno = 0;
		de = readdir(dir);
		if (!de) {
			if (errno) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, path);
				if (fail_errno)
					*fail_errno = errno;
				rc = -1;
			}
			break;
		}
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (!checked_writable) {
			if (access(path, W_OK | X_OK) != 0) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, path);
				if (fail_errno)
					*fail_errno = errno ? errno : EACCES;
				rc = -1;
				break;
			}
			checked_writable = 1;
		}
		child[0] = '\0';
		if (join_path(child, sizeof(child), path, de->d_name) != 0 ||
		    fstatat(dirfd(dir), de->d_name, &child_st, AT_SYMLINK_NOFOLLOW) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child[0] ? child : path);
			if (fail_errno)
				*fail_errno = errno ? errno : EIO;
			rc = -1;
			break;
		}
		if (S_ISDIR(child_st.st_mode)) {
			if (check_tree_removable(child, depth + 1, fail_path, fail_errno) != 0) {
				rc = -1;
				break;
			}
		} else if ((st.st_mode & S_ISVTX) && child_st.st_uid != geteuid()) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child);
			if (fail_errno)
				*fail_errno = EPERM;
			rc = -1;
			break;
		}
	}
	closedir(dir);
	return rc;
}

static int make_temp_file(const char *dst_dir, char out_path[PATH_MAX], int *out_fd,
			  char fail_path[PATH_MAX], int *fail_errno)
{
	unsigned long pid = (unsigned long)getpid();

	for (unsigned int attempt = 0; attempt < 4096; ++attempt) {
		char name[64];
		int fd;

		snprintf(name, sizeof(name), ".aik-tmp-%lu-%lu", pid, ++temp_seq);
		if (join_path(out_path, PATH_MAX, dst_dir, name) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst_dir);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		fd = open(out_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
		if (fd >= 0) {
			*out_fd = fd;
			return 0;
		}
		if (errno != EEXIST) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, out_path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	}
	if (fail_path)
		copy_str(fail_path, PATH_MAX, dst_dir);
	if (fail_errno)
		*fail_errno = EEXIST;
	return -1;
}

static int make_temp_dir(const char *dst_dir, char out_path[PATH_MAX],
			 char fail_path[PATH_MAX], int *fail_errno)
{
	unsigned long pid = (unsigned long)getpid();

	for (unsigned int attempt = 0; attempt < 4096; ++attempt) {
		char name[64];

		snprintf(name, sizeof(name), ".aik-dir-%lu-%lu", pid, ++temp_seq);
		if (join_path(out_path, PATH_MAX, dst_dir, name) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst_dir);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		if (mkdir(out_path, 0700) == 0)
			return 0;
		if (errno != EEXIST) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, out_path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	}
	if (fail_path)
		copy_str(fail_path, PATH_MAX, dst_dir);
	if (fail_errno)
		*fail_errno = EEXIST;
	return -1;
}

/* Reserves a plain file name in dst_dir, the way the temporary directories
 * are made: created with O_EXCL, then removed again at once, so that a
 * rename(2) can land on the name while the creation has still told this
 * process's pick apart from a racing one. */
static int reserve_temp_name(const char *dst_dir, char out_path[PATH_MAX],
			     char fail_path[PATH_MAX], int *fail_errno)
{
	unsigned long pid = (unsigned long)getpid();

	for (unsigned int attempt = 0; attempt < 4096; ++attempt) {
		char name[64];
		int fd;

		snprintf(name, sizeof(name), ".aik-tmp-%lu-%lu", pid, ++temp_seq);
		if (join_path(out_path, PATH_MAX, dst_dir, name) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst_dir);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		fd = open(out_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
		if (fd >= 0) {
			close(fd);
			(void)unlink(out_path);
			return 0;
		}
		if (errno != EEXIST) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, out_path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	}
	if (fail_path)
		copy_str(fail_path, PATH_MAX, dst_dir);
	if (fail_errno)
		*fail_errno = EEXIST;
	return -1;
}

/* Stages a symbolic link to `target` under a fresh name in dst_dir, the way
 * the temporary files and directories are made: every name taken with
 * O_EXCL-style exclusiveness (symlink(2) refuses an existing name), so two
 * runs never share one. */
static int make_temp_link(const char *dst_dir, const char *target, char out_path[PATH_MAX],
			  char fail_path[PATH_MAX], int *fail_errno)
{
	unsigned long pid = (unsigned long)getpid();

	for (unsigned int attempt = 0; attempt < 4096; ++attempt) {
		char name[64];

		snprintf(name, sizeof(name), ".aik-tmp-%lu-%lu", pid, ++temp_seq);
		if (join_path(out_path, PATH_MAX, dst_dir, name) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst_dir);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		if (symlink(target, out_path) == 0)
			return 0;
		if (errno != EEXIST) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, out_path);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	}
	if (fail_path)
		copy_str(fail_path, PATH_MAX, dst_dir);
	if (fail_errno)
		*fail_errno = EEXIST;
	return -1;
}

#if defined(__linux__)
#include <sys/syscall.h>
#endif

#if defined(__linux__) && defined(SYS_renameat2)
#ifndef RENAME_EXCHANGE
#define RENAME_EXCHANGE (1 << 1)
#endif
/* glibc only declares the raw syscall with _GNU_SOURCE, which this file does
 * not ask for; the declaration matches the one in <unistd.h>. */
extern long syscall(long, ...);
#endif

/* Swaps the two entries in one atomic step (Linux 3.15 and later, and the
 * filesystem underneath). -1 with errno set on any refusal, which the caller
 * answers with the rename-based fallback. */
static int rename_exchange(const char *a, const char *b)
{
#if defined(__linux__) && defined(SYS_renameat2)
	return (int)syscall(SYS_renameat2, AT_FDCWD, a, AT_FDCWD, b, (unsigned int)RENAME_EXCHANGE);
#else
	(void)a;
	(void)b;
	errno = ENOSYS;
	return -1;
#endif
}

/* Puts the entry that already waits at "staged" (fully written, inside the
 * directory of "final_dst") in place of the entry at "final_dst", with the
 * old content never taken down before the new content sits at its name: an
 * atomic exchange when the kernel has one, otherwise the old entry is
 * renamed aside and the staged one moved onto its name. The name the old
 * entry steps aside to is a directory's when the old entry is a directory,
 * and a reserved plain file name when it is not — rename(2) refuses a file
 * into a directory (EISDIR), so an empty directory would fail every
 * "the old entry is a file" fallback on the filesystems without the
 * exchange. On 0 the old entry waits for its removal at "old_now_at" (the
 * staged path after an exchange, a temporary name after the fallback). With
 * -1 nothing was lost: the entry at "final_dst" is the old one again, whole,
 * and the staged entry is where it was. */
static int replace_entry(const char *staged, const char *final_dst,
			 char old_now_at[PATH_MAX],
			 char fail_path[PATH_MAX], int *fail_errno)
{
	char dst_parent[PATH_MAX], dst_base[NAME_MAX + 1], aside[PATH_MAX];
	struct stat dst_st;
	int old_is_dir, err;

	if (!file_test_take_fault(FILE_TEST_FAULT_EXCHANGE) &&
	    rename_exchange(staged, final_dst) == 0) {
		copy_str(old_now_at, PATH_MAX, staged);
		return 0;
	}
	old_is_dir = lstat(final_dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode);
	if (split_parent_base(final_dst, dst_parent, dst_base) != 0 ||
	    (old_is_dir ? make_temp_dir(dst_parent, aside, fail_path, fail_errno)
			: reserve_temp_name(dst_parent, aside, fail_path, fail_errno)) != 0) {
		/* Report the entry that could not be replaced, not the temporary name. */
		if (fail_path)
			copy_str(fail_path, PATH_MAX, final_dst);
		return -1;
	}
	if (file_test_take_fault(FILE_TEST_FAULT_SWAP_OLD) || rename(final_dst, aside) != 0) {
		err = errno;

		if (old_is_dir)
			(void)rmdir(aside);
		if (fail_path)
			copy_str(fail_path, PATH_MAX, final_dst);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (file_test_take_fault(FILE_TEST_FAULT_PLACE) || rename(staged, final_dst) != 0) {
		err = errno;

		if (rename(aside, final_dst) != 0) {
			/* The old entry could not go back; it is whole at the
			 * temporary name, which is what gets reported. */
			if (fail_path)
				copy_str(fail_path, PATH_MAX, aside);
		} else {
			if (old_is_dir)
				(void)rmdir(aside);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, final_dst);
		}
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	copy_str(old_now_at, PATH_MAX, aside);
	return 0;
}

static int copy_fd_contents(int src_fd, int dst_fd, const char *src_path, const char *dst_path,
			    char fail_path[PATH_MAX], int *fail_errno)
{
	unsigned char stack_buf[4096];
	unsigned char *buf = malloc(FILE_COPY_BUF);
	size_t buf_sz = buf ? FILE_COPY_BUF : sizeof(stack_buf);
	unsigned char *io_buf = buf ? buf : stack_buf;

	for (;;) {
		ssize_t r = read(src_fd, io_buf, buf_sz);

		if (r < 0) {
			if (errno == EINTR)
				continue;
			if (fail_path)
				copy_str(fail_path, PATH_MAX, src_path);
			if (fail_errno)
				*fail_errno = errno;
			free(buf);
			return -1;
		}
		if (r == 0)
			break;
		if (write_all(dst_fd, io_buf, (size_t)r) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst_path);
			if (fail_errno)
				*fail_errno = errno;
			free(buf);
			return -1;
		}
	}
	free(buf);
	return 0;
}

static int copy_regular_file(const char *src, const struct stat *src_st,
			     const char *dst, int overwrite_existing,
			     char fail_path[PATH_MAX], int *fail_errno)
{
	int src_fd = open(src, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
	int dst_fd = -1;
	char tmp_path[PATH_MAX];
	const char *write_target = dst;
	struct timespec times[2];

	if (src_fd < 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	tmp_path[0] = '\0';
	if (overwrite_existing) {
		char dst_parent[PATH_MAX], dst_base[NAME_MAX + 1];

		if (split_parent_base(dst, dst_parent, dst_base) != 0) {
			int err = errno;

			close(src_fd);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (make_temp_file(dst_parent, tmp_path, &dst_fd, fail_path, fail_errno) != 0) {
			/* Report the file that could not be written, not the temporary name. */
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			close(src_fd);
			return -1;
		}
		write_target = tmp_path;
	} else {
		dst_fd = open(dst, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
		if (dst_fd < 0) {
			int err = errno;

			close(src_fd);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
	}

	if (copy_fd_contents(src_fd, dst_fd, src, write_target, fail_path, fail_errno) != 0) {
		close(src_fd);
		close(dst_fd);
		unlink(write_target);
		return -1;
	}
	(void)fchmod(dst_fd, src_st->st_mode & 0777);
	times[0] = src_st->st_atim;
	times[1] = src_st->st_mtim;
	(void)futimens(dst_fd, times);
	close(src_fd);
	if (close(dst_fd) != 0) {
		int err = errno;

		unlink(write_target);
		if (fail_path)
			copy_str(fail_path, PATH_MAX, write_target);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (overwrite_existing) {
		/* A folder in the way is dealt with before the copy starts
		 * (the walk skips a file that would land on one, and a plain
		 * paste is refused at the top): the rename below then only
		 * ever answers a same-kind entry, and a folder it finds
		 * despite that refuses the rename rather than losing what it
		 * holds. */
		if (rename(tmp_path, dst) != 0) {
			int err = errno;

			unlink(tmp_path);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
	}
	return 0;
}

static int copy_symlink(const char *src, const char *dst, int overwrite_existing,
			char fail_path[PATH_MAX], int *fail_errno)
{
	char target[PATH_MAX];
	ssize_t n = readlink(src, target, sizeof(target) - 1);

	if (n < 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	target[n] = '\0';
	if (overwrite_existing) {
		struct stat dst_st;

		if (lstat(dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode)) {
			/* A directory in the way steps aside and is removed
			 * only once the new link sits at its name. */
			char dst_parent[PATH_MAX], dst_base[NAME_MAX + 1], aside[PATH_MAX];
			int err;

			if (check_tree_removable(dst, 0, fail_path, fail_errno) != 0)
				return -1;
			if (split_parent_base(dst, dst_parent, dst_base) != 0 ||
			    make_temp_dir(dst_parent, aside, fail_path, fail_errno) != 0) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, dst);
				return -1;
			}
			if (file_test_take_fault(FILE_TEST_FAULT_SWAP_OLD) ||
			    rename(dst, aside) != 0) {
				err = errno;

				(void)rmdir(aside);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			if (file_test_take_fault(FILE_TEST_FAULT_PLACE) || symlink(target, dst) != 0) {
				err = errno;

				if (rename(aside, dst) != 0) {
					if (fail_path)
						copy_str(fail_path, PATH_MAX, aside);
				} else {
					(void)rmdir(aside);
					if (fail_path)
						copy_str(fail_path, PATH_MAX, dst);
				}
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			if (remove_tree_depth(aside, 0, fail_path, fail_errno) != 0)
				return -1;
			return 0;
		}
		if (lstat(dst, &dst_st) == 0) {
			/* A file or a link in the way is replaced the way a
			 * directory is: the new link is staged under a fresh
			 * name first, the old entry steps aside only once the
			 * staged link is whole, and the old entry is removed
			 * only after the new one sits at its name — so a
			 * failure anywhere leaves the old entry at its name
			 * and the source untouched. */
			char dst_parent[PATH_MAX], dst_base[NAME_MAX + 1], tmp_link[PATH_MAX];
			char old_now_at[PATH_MAX];

			if (check_tree_removable(dst, 0, fail_path, fail_errno) != 0)
				return -1;
			if (split_parent_base(dst, dst_parent, dst_base) != 0 ||
			    make_temp_link(dst_parent, target, tmp_link, fail_path, fail_errno) != 0) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, dst);
				return -1;
			}
			if (replace_entry(tmp_link, dst, old_now_at, fail_path, fail_errno) != 0) {
				(void)unlink(tmp_link);
				return -1;
			}
			if (remove_tree_depth(old_now_at, 0, fail_path, fail_errno) != 0)
				return -1;
			return 0;
		}
	}
	if (symlink(target, dst) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	return 0;
}

/* What a copy met on taken names: replaced counts the entries that arrived
 * in place of an old one which went into the Trash, refused the ones left as
 * they were because the Trash would not take the old entry, old_in_trash
 * tells of an old entry a failed step could not put back, and reason
 * carries the first line the window shows for a replaced or refused pair. */
struct copy_stats {
	size_t replaced;
	size_t refused;
	/* The entry itself arrived over a replaced old one (a folder over a
	 * plain entry, or a told-apart 替换): its own word is the result's. */
	int top_replaced;
	/* What a pouring copy carried across and what a skipped answer kept,
	 * entry by entry -- the story a merging copy tells at its end. */
	size_t copied;
	size_t skipped;
	int old_in_trash;
	char reason[FILE_ERROR_MAX];
	/* The undecided pour stops in front of the first name that got
	 * taken after the pre-scan read the folder -- the same stand-and-ask
	 * a merging move's walk makes. The question rides in these fields,
	 * and `created` holds what this pass had already made: it goes back
	 * down before the question returns, so the destination folder stands
	 * as it was and the continuation with the answer pours into it
	 * once. */
	int asked;
	int ask_dst_is_dir;
	char ask_path[PATH_MAX];
	char ask_reason[FILE_ERROR_MAX];
	char **created;
	size_t created_len, created_cap;
	/* A staged copy this run could not take back down (a folder inside
	 * it kept its read-only bits against every recovery this run could
	 * make): said in the result, never left silent. */
	int temp_residue;
	char temp_residue_path[PATH_MAX];
};

static int record_created_depth(struct copy_stats *stats, const char *path)
{
	char *dup;
	char **grown;

	dup = strdup(path);
	if (!dup)
		return -1;
	if (stats->created_len == stats->created_cap) {
		size_t cap = stats->created_cap ? stats->created_cap * 2 : 8;

		grown = realloc(stats->created, cap * sizeof(*grown));
		if (!grown) {
			free(dup);
			return -1;
		}
		stats->created = grown;
		stats->created_cap = cap;
	}
	stats->created[stats->created_len++] = dup;
	return 0;
}

/* What the undecided pour created until it stopped for its question goes
 * back down (a copied folder may hold read-only folders of its own),
 * leaving the destination as the question found it. */
static void free_created_depth(struct copy_stats *stats);

static void remove_created_depth(struct copy_stats *stats)
{
	for (size_t i = 0; i < stats->created_len; ++i)
		(void)remove_staged_tree(stats->created[i], NULL, NULL);
	free_created_depth(stats);
}

static void free_created_depth(struct copy_stats *stats)
{
	for (size_t i = 0; i < stats->created_len; ++i)
		free(stats->created[i]);
	free(stats->created);
	stats->created = NULL;
	stats->created_len = 0;
	stats->created_cap = 0;
}

static int copy_tree_depth(struct file_browser *b, const char *src, const char *dst,
			   int dst_exists, enum file_conflict_policy conflict, int depth,
			   struct copy_stats *stats,
			   char fail_path[PATH_MAX], int *fail_errno);
static int copy_over_taken_name(struct file_browser *b, const char *src, const char *dst,
				struct copy_stats *stats,
				char fail_path[PATH_MAX], int *fail_errno);
static int copy_dir_over_entry(struct file_browser *b, const char *src, const char *dst,
			       struct copy_stats *stats,
			       char fail_path[PATH_MAX], int *fail_errno);

static int copy_tree_plain(struct file_browser *b, const char *src, const char *dst, int dst_exists,
			   enum file_conflict_policy conflict, int depth,
			   struct copy_stats *stats,
			   char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat src_st;

	if (depth > FILE_MAX_TREE_DEPTH) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = ELOOP;
		return -1;
	}
	if (lstat(src, &src_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (S_ISREG(src_st.st_mode))
		return copy_regular_file(src, &src_st, dst, dst_exists, fail_path, fail_errno);
	if (S_ISLNK(src_st.st_mode))
		return copy_symlink(src, dst, dst_exists, fail_path, fail_errno);
	if (!S_ISDIR(src_st.st_mode)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = ENOTSUP;
		return -1;
	}

	DIR *dir = opendir(src);

	/* The source is opened before anything is created: a directory that
	 * cannot be read must not leave an empty copy behind. */
	if (!dir) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (dst_exists) {
		struct stat dst_st;

		if (lstat(dst, &dst_st) == 0 && !S_ISDIR(dst_st.st_mode)) {
			if (unlink(dst) != 0) {
				int err = errno;

				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			dst_exists = 0;
		}
	}
	if (!dst_exists) {
		if (mkdir(dst, (src_st.st_mode & 0777) | 0700) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
	}

	for (;;) {
		struct dirent *de;
		char child_src[PATH_MAX], child_dst[PATH_MAX];
		struct stat csrc_st;
		int c_skipped = 0, c_exists = 0;

		errno = 0;
		de = readdir(dir);
		if (!de) {
			if (errno) {
				int err = errno;

				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, src);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			break;
		}
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (join_path(child_src, sizeof(child_src), src, de->d_name) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, src);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (lstat(child_src, &csrc_st) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child_src);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (conflict == FILE_CONFLICT_MERGE && stats) {
			/* The undecided pour checks every name against the
			 * destination the moment before it copies it, the way a
			 * merging move's walk does: a name that got taken after the
			 * pre-scan read this folder stops the walk in front of the
			 * pair, for the window to ask, instead of being replaced in
			 * silence. Same-name folders still pour into one another
			 * without asking. (The fault hook plants the twin the tests
			 * need; production takes nothing here.) */
			struct stat twin_st;
			int taken;

			if (join_path(child_dst, sizeof(child_dst), dst, de->d_name) != 0) {
				int err = errno;

				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			if (file_test_take_fault(FILE_TEST_FAULT_RACE_TWIN)) {
				FILE *f = fopen(child_dst, "w");

				if (f) {
					fputs("RACE\n", f);
					fclose(f);
				}
			}
			taken = lstat(child_dst, &twin_st) == 0;
			if (!taken && errno != ENOENT) {
				int err = errno;

				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, child_dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			if (taken && !(S_ISDIR(twin_st.st_mode) && S_ISDIR(csrc_st.st_mode))) {
				const char *folder = strrchr(dst, '/');

				stats->ask_dst_is_dir = S_ISDIR(twin_st.st_mode) ? 1 : 0;
				if (stats->ask_dst_is_dir)
					snprintf(stats->ask_reason, sizeof(stats->ask_reason),
						 L_("「%s」在目标文件夹「%s」里是一个文件夹，不能替换。"),
						 de->d_name, folder ? folder + 1 : dst);
				else if (S_ISDIR(csrc_st.st_mode))
					snprintf(stats->ask_reason, sizeof(stats->ask_reason),
						 L_("「%s」在目标文件夹「%s」的位置是一个文件，替换会用这个文件夹把它换掉。"),
						 de->d_name, folder ? folder + 1 : dst);
				else
					snprintf(stats->ask_reason, sizeof(stats->ask_reason),
						 L_("「%s」在目标文件夹「%s」里也已存在。"),
						 de->d_name, folder ? folder + 1 : dst);
				stats->asked = 1;
				copy_str(stats->ask_path, PATH_MAX, child_src);
				remove_created_depth(stats);
				closedir(dir);
				return -1;
			}
			c_skipped = 0;
			c_exists = taken;
		} else if (resolve_conflict_path(dst, de->d_name, S_ISDIR(csrc_st.st_mode) ? 1 : 0,
						 conflict, child_dst, &c_skipped, &c_exists) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (stats && c_skipped)
			++stats->skipped;
		if (c_skipped)
			continue;
		if (c_exists && !S_ISDIR(csrc_st.st_mode)) {
			struct stat cdst_st;

			/* A file (or a link) of the copy never replaces a
			 * folder of the destination, whatever the answer said:
			 * the pair is left out, the folder keeping what it
			 * holds. */
			if (lstat(child_dst, &cdst_st) == 0 && S_ISDIR(cdst_st.st_mode))
				continue;
		}
		if (copy_tree_depth(b, child_src, child_dst, c_exists, conflict,
				    depth + 1, stats, fail_path, fail_errno) != 0) {
			closedir(dir);
			return -1;
		}
		if (stats)
			/* What the pour carried across: the story of a
			   merging copy (a skipped answer kept its count at
			   the resolution above). */
			++stats->copied;
		if (stats && conflict == FILE_CONFLICT_MERGE &&
		    record_created_depth(stats, child_dst) != 0) {
			int err = errno;

			closedir(dir);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child_dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
	}
	if (closedir(dir) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	{
		struct timespec times[2];

		(void)chmod(dst, src_st.st_mode & 0777);
		times[0] = src_st.st_atim;
		times[1] = src_st.st_mtim;
		(void)utimensat(AT_FDCWD, dst, times, AT_SYMLINK_NOFOLLOW);
	}
	return 0;
}

/* A copy with the browser at hand: a name that is taken at the destination
 * gives way through the Trash — a file or a link over a plain entry, a
 * folder over a plain entry — and is never taken down. The copies a move or
 * a replace stage under fresh names run without a browser and never meet a
 * taken name. A folder's name takes only a folder, which pours into it. */
static int copy_tree_depth(struct file_browser *b, const char *src, const char *dst,
			   int dst_exists, enum file_conflict_policy conflict, int depth,
			   struct copy_stats *stats,
			   char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat src_st, dst_st;

	if (!dst_exists || !b)
		return copy_tree_plain(b, src, dst, dst_exists, conflict, depth, stats,
				       fail_path, fail_errno);
	if (lstat(src, &src_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (lstat(dst, &dst_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		if (fail_errno)
			*fail_errno = errno ? errno : ENOENT;
		return -1;
	}
	if (!S_ISDIR(dst_st.st_mode)) {
		if (S_ISDIR(src_st.st_mode))
			return copy_dir_over_entry(b, src, dst, stats, fail_path, fail_errno);
		return copy_over_taken_name(b, src, dst, stats, fail_path, fail_errno);
	}
	if (!S_ISDIR(src_st.st_mode)) {
		/* A file never replaces a folder: the callers leave that pair
		 * out, and one found here despite that refuses the copy. */
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		if (fail_errno)
			*fail_errno = EISDIR;
		return -1;
	}
	if (conflict == FILE_CONFLICT_REPLACE)
		/* A told-apart 替换: the folder already there goes into the
		 * Trash whole, this one takes its name -- no pouring. */
		return copy_dir_over_entry(b, src, dst, stats, fail_path, fail_errno);
	return copy_tree_plain(b, src, dst, 1, conflict, depth, stats, fail_path, fail_errno);
}

/* How a merging move went or stopped: moved and skipped count the source's
 * entries that became of the walk, asked tells that the walk stopped in
 * front of the same-name entry at ask_path, whose fate nobody has decided,
 * and remaining the entries still waiting in the source folder when the
 * walk stopped or failed. reason carries the one line the window shows for
 * it — the question when asked, the why of a skipped file otherwise — and
 * ask_dst_is_dir says whether the entry waiting at the destination is a
 * folder (the window then asks without the 替换 answer). */
struct merge_stats {
	size_t moved;
	size_t skipped;
	size_t remaining;
	int asked;
	int ran;	/* the walk ran: moved and skipped tell the whole story of the entry */
	int ask_dst_is_dir;
	char ask_path[PATH_MAX];
	char reason[FILE_ERROR_MAX];
	size_t replaced;	/* the entry itself arrived by putting the old one into the Trash */
	size_t replaced_inside;	/* same-name entries the walk of a merge replaced the same way */
	int old_in_trash;	/* a step after that failed and the old entry could not be put back */
	/* 「替换」的前置检查拒收时（旧项去不了回收站），这一对按跳过计；
	 * 检查的 errno 与路径留在这里，随结果的结构体字段走（排查用），
	 * 不再当成失败显示。 */
	int trash_check_errno;
	char trash_check_path[PATH_MAX];
};

static int move_entry_internal(struct file_browser *b, const char *canon_src,
			       const char *canon_dst_dir,
			       const char *dst_base, enum file_conflict_policy conflict,
			       int merge_folders, char final_dst[PATH_MAX], int *out_skipped,
			       struct merge_stats *stats,
			       char fail_path[PATH_MAX], int *fail_errno);

/* 回收站的两个原语，替换流程要用（定义在文件尾部的回收站一节）：
 * trash_move_one 把一个现存条目带着记录移进回收站（重名自动改名），
 * trash_restore_one 把一个回收站条目放回其记录指向的原地。 */
static int trash_move_one(struct file_browser *b, const char *raw_path,
			  char out_trashed[PATH_MAX], char out_src_parent[PATH_MAX],
			  char out_files_dir[PATH_MAX],
			  char fail_path[PATH_MAX], int *fail_errno);
static int trash_restore_one(struct file_browser *b, const char *trash_name,
			     enum file_conflict_policy conflict,
			     char final_dst[PATH_MAX], int *out_skipped,
			     char out_reason[FILE_ERROR_MAX], size_t *out_replaced,
			     char out_files_dir[PATH_MAX], char out_dst_parent[PATH_MAX],
			     char fail_path[PATH_MAX], int *fail_errno);

/* 「替换」的前半步：把目的地的旧项移进回收站（带记录，可「还原」）。
 * trash_move_one 对重名与跨文件系统都有自己的办法。 */
static int replace_trash_old(struct file_browser *b, const char *old_path,
			     char out_trashed[PATH_MAX],
			     char fail_path[PATH_MAX], int *fail_errno)
{
	return trash_move_one(b, old_path, out_trashed, NULL, NULL, fail_path, fail_errno);
}

/* 「替换」的后半步失败时：把旧项从回收站放回它的记录指向的原地。
 * 返回 0 = 已放回原地；-1 = 还留在回收站里（reason 交给结果说明）。 */
static int replace_trash_put_back(struct file_browser *b, const char *trashed_path,
				  char fail_path[PATH_MAX], int *fail_errno)
{
	const char *slash = strrchr(trashed_path, '/');
	char final_dst[PATH_MAX];
	int skipped = 0;
	char reason[FILE_ERROR_MAX];

	if (!slash || !slash[1])
		return -1;
	if (trash_restore_one(b, slash + 1, FILE_CONFLICT_SKIP, final_dst, &skipped,
			      reason, NULL, NULL, NULL, fail_path, fail_errno) != 0)
		return -1;
	/* A restore that was skipped (its place taken again) put nothing back. */
	return skipped ? -1 : 0;
}

/* A copied file or link lands on a taken name: the copy is staged under a
 * fresh name beside the target, the old entry moves into the Trash
 * (recorded, restorable), the staged copy takes the name. The Trash
 * refusing the old entry leaves the pair as it was and counts it as
 * refused; a later step failing puts the old entry back and fails the
 * copy. The source is only being copied and is never touched. */
static int copy_over_taken_name(struct file_browser *b, const char *src, const char *dst,
				struct copy_stats *stats,
				char fail_path[PATH_MAX], int *fail_errno)
{
	char parent[PATH_MAX], base[NAME_MAX + 1];
	char tmp[PATH_MAX] = "", trashed[PATH_MAX] = "";
	int err;

	if (split_parent_base(dst, parent, base) != 0 ||
	    reserve_temp_name(parent, tmp, fail_path, fail_errno) != 0) {
		/* Report the entry that could not be replaced, not the temporary name. */
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		return -1;
	}
	if (copy_tree_depth(NULL, src, tmp, 0, FILE_CONFLICT_OVERWRITE, 0, NULL,
			    fail_path, fail_errno) != 0) {
		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		return -1;
	}
	if (replace_trash_old(b, dst, trashed, fail_path, fail_errno) != 0) {
		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		if (stats) {
			++stats->refused;
			if (!stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
		}
		return 0;
	}
	if (file_test_take_fault(FILE_TEST_FAULT_PLACE) || rename(tmp, dst) != 0) {
		err = errno;

		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		if (replace_trash_put_back(b, trashed, fail_path, fail_errno) != 0 && stats)
			stats->old_in_trash = 1;
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (stats) {
		++stats->replaced;
		if (!stats->reason[0])
			snprintf(stats->reason, sizeof(stats->reason),
				 L_("已替换「%s」，原来的项目在回收站里。"), base);
	}
	return 0;
}

/* A copied folder lands on the name of a plain entry (or, on a told-apart
 * 替换, of a same-name folder): the folder is copied whole to a fresh
 * directory name in the same folder first, then the old entry moves into the
 * Trash (recorded, restorable), and the fresh copy takes the name. A copy
 * that cannot be made whole takes its fresh name back down and leaves the
 * old entry where it was, and counts as failed; a step after the Trash
 * took the old entry puts it back; the Trash refusing the old entry leaves
 * the pair as it was and counts it as refused. Killing the run between the
 * steps can at worst leave a fresh ".aik-dir" name behind -- never a half
 * folder at the real one, and the old entry whole. */
static int copy_dir_over_entry(struct file_browser *b, const char *src, const char *dst,
			       struct copy_stats *stats,
			       char fail_path[PATH_MAX], int *fail_errno)
{
	char parent[PATH_MAX], base[NAME_MAX + 1];
	char tmp[PATH_MAX] = "", trashed[PATH_MAX] = "";
	int err;

	if (split_parent_base(dst, parent, base) != 0 ||
	    make_temp_dir(parent, tmp, fail_path, fail_errno) != 0) {
		/* Report the entry that could not be replaced, not the temporary name. */
		if (fail_path && !fail_path[0])
			copy_str(fail_path, PATH_MAX, dst);
		return -1;
	}
	/* The copy is made whole under the fresh name before anything old is
	 * touched; the fresh directory already exists, so the staged copy
	 * fills it (no name inside can be taken). */
	if (file_test_take_fault(FILE_TEST_FAULT_STAGE) ||
	    copy_tree_depth(NULL, src, tmp, 1, FILE_CONFLICT_OVERWRITE, 0, NULL,
			    fail_path, fail_errno) != 0) {
		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		if (fail_path && !fail_path[0])
			copy_str(fail_path, PATH_MAX, dst);
		return -1;
	}
	if (replace_trash_old(b, dst, trashed, fail_path, fail_errno) != 0) {
		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		if (stats) {
			++stats->refused;
			if (!stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
		}
		return 0;
	}
	if (file_test_take_fault(FILE_TEST_FAULT_PLACE) || rename(tmp, dst) != 0) {
		err = errno;

		if (remove_staged_tree(tmp, NULL, NULL) != 0 && stats) {
			stats->temp_residue = 1;
			copy_str(stats->temp_residue_path, PATH_MAX, tmp);
		}
		if (replace_trash_put_back(b, trashed, fail_path, fail_errno) != 0 && stats)
			stats->old_in_trash = 1;
		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (stats) {
		++stats->replaced;
		stats->top_replaced = 1;
		if (!stats->reason[0])
			snprintf(stats->reason, sizeof(stats->reason),
				 L_("已替换「%s」，原来的项目在回收站里。"), base);
	}
	return 0;
}

/* The entries still in a directory, . and .. left out: what a merging move
 * that stopped has not carried over yet. */
static size_t count_dir_entries(const char *path)
{
	DIR *dir = opendir(path);
	struct dirent *de;
	size_t n = 0;

	if (!dir)
		return 0;
	while ((de = readdir(dir)) != NULL) {
		if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0)
			++n;
	}
	closedir(dir);
	return n;
}

/* One entry of a merging move, from src to the not-yet-taken name dst:
 * renamed across when the two folders share a filesystem, copied and then
 * taken out of the source when they do not. */
static int move_plain_entry(const char *src, const char *dst, int depth,
			    char fail_path[PATH_MAX], int *fail_errno)
{
	if (rename(src, dst) == 0)
		return 0;
	if (errno != EXDEV) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	/* Another filesystem: copy the entry whole, then take it out of the
	 * source; a copy that fails halfway takes its fresh target back down,
	 * and the entry stays in the source. */
	if (copy_tree_depth(NULL, src, dst, 0, FILE_CONFLICT_OVERWRITE, depth, NULL,
			    fail_path, fail_errno) != 0) {
		(void)remove_tree_depth(dst, 0, NULL, NULL);
		return -1;
	}
	if (remove_tree_depth(src, 0, fail_path, fail_errno) != 0)
		return -1;
	return 0;
}

/* The names of one layer, ordered as the listing orders them: collected
 * before anything moves — reading a directory while its entries change
 * position is undefined — and sorted, so that "which one the run asks about
 * first" is the listing's order and not the filesystem's whim. The array is
 * the caller's to free. */
static int merge_name_cmp(const void *a, const void *b)
{
	return strcmp((const char *)a, (const char *)b);
}

static int merge_names_collect(const char *src_dir, char (**out_names)[NAME_MAX + 1],
			       size_t *out_len,
			       char fail_path[PATH_MAX], int *fail_errno)
{
	size_t names_cap = 64, names_len = 0;
	char (*names)[NAME_MAX + 1];
	DIR *dir;

	*out_names = NULL;
	*out_len = 0;
	/* The source is opened before anything moves: a folder that cannot be
	 * read must not leave half of itself behind. */
	dir = opendir(src_dir);
	if (!dir) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src_dir);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	names = malloc(names_cap * sizeof(*names));
	if (!names) {
		closedir(dir);
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src_dir);
		if (fail_errno)
			*fail_errno = ENOMEM;
		return -1;
	}
	for (;;) {
		struct dirent *de;

		errno = 0;
		de = readdir(dir);
		if (!de) {
			if (errno) {
				int err = errno;

				free(names);
				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, src_dir);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			break;
		}
		if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
			continue;
		if (names_len == names_cap) {
			char (*grown)[NAME_MAX + 1];

			grown = realloc(names, names_cap * 2 * sizeof(*names));
			if (!grown) {
				free(names);
				closedir(dir);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, src_dir);
				if (fail_errno)
					*fail_errno = ENOMEM;
				return -1;
			}
			names = grown;
			names_cap *= 2;
		}
		memcpy(names[names_len], de->d_name, strlen(de->d_name) + 1);
		++names_len;
	}
	closedir(dir);
	qsort(names, names_len, sizeof(*names), merge_name_cmp);
	*out_names = names;
	*out_len = names_len;
	return 0;
}

/* The pre-walk of a merging COPY (the 合并 answer): it only reads its way to
 * the first undecided same-name pair, and copies nothing. The question then
 * stands before anything of this folder has been copied, so whatever the
 * answers turn out to be, the one walk that follows never meets what an
 * earlier run of itself already copied -- a copy that is stopped and taken
 * up again would otherwise pour the same entries twice. */
static int merge_tree_scan(const char *src_dir, const char *dst_dir,
			   enum file_conflict_policy file_conflict, int depth,
			   struct merge_stats *stats,
			   char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat dst_st;
	size_t names_len = 0;
	char (*names)[NAME_MAX + 1];

	if (depth > FILE_MAX_TREE_DEPTH) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src_dir);
		if (fail_errno)
			*fail_errno = ELOOP;
		return -1;
	}
	if (file_conflict != FILE_CONFLICT_MERGE)
		return 0;
	if (lstat(dst_dir, &dst_st) != 0 || !S_ISDIR(dst_st.st_mode)) {
		int err = errno ? errno : ENOTDIR;

		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst_dir);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (merge_names_collect(src_dir, &names, &names_len, fail_path, fail_errno) != 0)
		return -1;
	for (size_t i = 0; i < names_len; ++i) {
		const char *name = names[i];
		char child_src[PATH_MAX], child_dst[PATH_MAX];
		struct stat csrc_st, cdst_st;

		if (join_path(child_src, sizeof(child_src), src_dir, name) != 0 ||
		    join_path(child_dst, sizeof(child_dst), dst_dir, name) != 0) {
			int err = errno;

			free(names);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, src_dir);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (lstat(child_src, &csrc_st) != 0) {
			/* The entry is gone from the source already: another
			   step of this run carried it over, and there is
			   nothing left to do about it. */
			if (errno == ENOENT)
				continue;
			free(names);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child_src);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		if (lstat(child_dst, &cdst_st) != 0) {
			if (errno != ENOENT) {
				int err = errno;

				free(names);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, child_dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			continue;
		}
		if (S_ISDIR(csrc_st.st_mode) && S_ISDIR(cdst_st.st_mode)) {
			/* Same-name folders keep merging, without asking. */
			if (merge_tree_scan(child_src, child_dst,
					    file_conflict, depth + 1, stats,
					    fail_path, fail_errno) != 0) {
				free(names);
				return -1;
			}
			continue;
		}
		/* Undecided: the question stands in front of the pair. Nothing
		 * has been copied yet, nothing lost, and the question says
		 * which name is taken where, and what kind of entry waits
		 * there. */
		{
			const char *folder = strrchr(dst_dir, '/');

			stats->ask_dst_is_dir = S_ISDIR(cdst_st.st_mode) ? 1 : 0;
			if (stats->ask_dst_is_dir)
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」里是一个文件夹，不能替换。"),
					 name, folder ? folder + 1 : dst_dir);
			else if (S_ISDIR(csrc_st.st_mode))
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」的位置是一个文件，替换会用这个文件夹把它换掉。"),
					 name, folder ? folder + 1 : dst_dir);
			else
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」里也已存在。"),
					 name, folder ? folder + 1 : dst_dir);
			stats->asked = 1;
			copy_str(stats->ask_path, PATH_MAX, child_src);
			free(names);
			return -1;
		}
	}
	free(names);
	return 0;
}

/* The walk that pours a source folder into the same-name folder at dst_dir,
 * entry by entry. A nested same-name folder merges on the way (and its
 * emptied source goes at once); a same-name file is decided by
 * file_conflict — or, undecided, stops the walk with stats->asked set and
 * nothing lost. What the destination alone had is never touched. On -1
 * without asked the failing entry is named, as the copy and the removal of
 * a moved entry can fail as well. */
static int merge_tree_move(struct file_browser *b, const char *src_dir, const char *dst_dir,
			   enum file_conflict_policy file_conflict, int depth,
			   struct merge_stats *stats,
			   char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat dst_st;
	size_t names_len = 0;
	char (*names)[NAME_MAX + 1];

	if (depth > FILE_MAX_TREE_DEPTH) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, src_dir);
		if (fail_errno)
			*fail_errno = ELOOP;
		return -1;
	}
	if (lstat(dst_dir, &dst_st) != 0 || !S_ISDIR(dst_st.st_mode)) {
		int err = errno ? errno : ENOTDIR;

		if (fail_path)
			copy_str(fail_path, PATH_MAX, dst_dir);
		if (fail_errno)
			*fail_errno = err;
		return -1;
	}
	if (merge_names_collect(src_dir, &names, &names_len, fail_path, fail_errno) != 0)
		return -1;
	for (size_t i = 0; i < names_len; ++i) {
		const char *name = names[i];
		char child_src[PATH_MAX], child_dst[PATH_MAX];
		struct stat csrc_st, cdst_st;

		if (join_path(child_src, sizeof(child_src), src_dir, name) != 0 ||
		    join_path(child_dst, sizeof(child_dst), dst_dir, name) != 0) {
			int err = errno;

			free(names);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, src_dir);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (lstat(child_src, &csrc_st) != 0) {
			/* The entry is gone from the source already: another
			   step of this run carried it over, and there is
			   nothing left to do about it. */
			if (errno == ENOENT)
				continue;
			free(names);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, child_src);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		if (lstat(child_dst, &cdst_st) != 0) {
			if (errno != ENOENT) {
				int err = errno;

				free(names);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, child_dst);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			/* The name is free: the entry simply moves across. */
			if (move_plain_entry(child_src, child_dst, depth + 1,
					     fail_path, fail_errno) != 0) {
				free(names);
				return -1;
			}
			++stats->moved;
			continue;
		}
		if (S_ISDIR(csrc_st.st_mode) && S_ISDIR(cdst_st.st_mode)) {
			/* Same-name folders keep merging, without asking. */
			size_t skipped_before = stats->skipped;

			if (merge_tree_move(b, child_src, child_dst, file_conflict, depth + 1,
					    stats, fail_path, fail_errno) != 0) {
				free(names);
				return -1;
			}
			/* The nested folder poured out whole: its emptied
			 * source goes, the way the top one will. What a
			 * skipped entry kept there keeps the folder. */
			if (stats->skipped == skipped_before &&
			    (file_test_take_fault(FILE_TEST_FAULT_REMOVE_NTH) ||
			     rmdir(child_src) != 0)) {
				int err = errno;

				free(names);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, child_src);
				if (fail_errno)
					*fail_errno = err;
				return -1;
			}
			continue;
		}
		if (file_conflict == FILE_CONFLICT_MERGE) {
			/* Undecided: the walk stops in front of the pair.
			 * Nothing moved here, nothing lost, and the question
			 * says which name is taken where, and what kind of
			 * entry waits there. */
			const char *folder = strrchr(dst_dir, '/');

			stats->ask_dst_is_dir = S_ISDIR(cdst_st.st_mode) ? 1 : 0;
			if (stats->ask_dst_is_dir)
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」里是一个文件夹，不能替换。"),
					 name, folder ? folder + 1 : dst_dir);
			else if (S_ISDIR(csrc_st.st_mode))
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」的位置是一个文件，替换会用这个文件夹把它换掉。"),
					 name, folder ? folder + 1 : dst_dir);
			else
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」里也已存在。"),
					 name, folder ? folder + 1 : dst_dir);
			stats->asked = 1;
			copy_str(stats->ask_path, PATH_MAX, child_src);
			free(names);
			return -1;
		}
		if (!S_ISDIR(csrc_st.st_mode) && S_ISDIR(cdst_st.st_mode)) {
			/* A file of the source never replaces a folder of the
			 * destination. The answer 自动重命名 finds the file a
			 * name of its own, beside the folder; 跳过 and the
			 * refused 替换 leave the pair alone: the entry skips
			 * and stays in the source, so the source folder is not
			 * taken for emptied either, and the result carries the
			 * why for the window to show. */
			if (file_conflict == FILE_CONFLICT_AUTORENAME) {
				char final_child[PATH_MAX];
				int child_skipped = 0;

				if (move_entry_internal(b, child_src, dst_dir, name, FILE_CONFLICT_AUTORENAME,
							0, final_child, &child_skipped, NULL,
							fail_path, fail_errno) != 0) {
					free(names);
					return -1;
				}
				if (child_skipped)
					++stats->skipped;
				else
					++stats->moved;
				continue;
			}
			if (!stats->reason[0]) {
				const char *folder = strrchr(dst_dir, '/');

				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在目标文件夹「%s」里是一个文件夹，没有替换。"),
					 name, folder ? folder + 1 : dst_dir);
			}
			++stats->skipped;
			continue;
		}
		{
			/* Decided: the same treatment any paste gives the pair.
			 * A replace among them puts the old entry into the
			 * Trash, and its word rides along for the window. */
			char final_child[PATH_MAX];
			int child_skipped = 0;
			struct merge_stats pair;

			memset(&pair, 0, sizeof(pair));
			if (move_entry_internal(b, child_src, dst_dir, name, file_conflict, 0,
						final_child, &child_skipped, &pair,
						fail_path, fail_errno) != 0) {
				/* The pair's old entry could not be put back:
				 * said along with the failure. */
				if (pair.old_in_trash)
					stats->old_in_trash = 1;
				free(names);
				return -1;
			}
			/* The pair's word rides along when it was left alone
			 * (the Trash would not take the old entry); a replace
			 * among them is counted and said at the end of the walk,
			 * the walk's order being nobody's to lean on. */
			if (child_skipped) {
				++stats->skipped;
				if (!stats->reason[0] && pair.reason[0])
					copy_str(stats->reason, sizeof(stats->reason), pair.reason);
			} else {
				++stats->moved;
			}
			stats->replaced_inside += pair.replaced;
		}
	}
	free(names);
	return 0;
}

/* 「替换」的前置检查：旧项要去的是回收站，不是删除。同一个文件系统上
 * 整个旧项一次 rename 就进了回收站，只要它的名字改得动；回收站在另一个
 * 文件系统上时，旧项得先复制过去、再把原地的一份取下来，才要求整棵树
 * 取得下来。检查不过时什么都还没动。 */
static int can_go_to_trash(struct file_browser *b, const char *path,
			   char fail_path[PATH_MAX], int *fail_errno)
{
	char base[PATH_MAX], files[PATH_MAX], info[PATH_MAX];
	struct stat st, files_st;

	if (lstat(path, &st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, path);
		if (fail_errno)
			*fail_errno = errno ? errno : EIO;
		return -1;
	}
	if (ensure_trash_dirs(b, base, files, info, NULL, NULL) != 0)
		return 0;
	/* ^ The Trash itself out of reach is not this check's verdict: nothing
	 * can move into it, and the move that fails right after counts the
	 * entry as skipped and says so. */
	if (source_can_be_renamed(path, fail_path, fail_errno) != 0)
		return -1;
	if (stat(files, &files_st) != 0 || files_st.st_dev != st.st_dev) {
		if (check_tree_removable(path, 0, fail_path, fail_errno) != 0)
			return -1;
	}
	return 0;
}

static int move_entry_internal(struct file_browser *b, const char *canon_src,
			       const char *canon_dst_dir,
			       const char *dst_base, enum file_conflict_policy conflict,
			       int merge_folders, char final_dst[PATH_MAX], int *out_skipped,
			       struct merge_stats *stats,
			       char fail_path[PATH_MAX], int *fail_errno)
{
	struct stat src_st, dst_dir_st;
	int dst_exists = 0;
	int resolve_policy = conflict;

	final_dst[0] = '\0';
	*out_skipped = 0;
	if (lstat(canon_src, &src_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (stat(canon_dst_dir, &dst_dir_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_dst_dir);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (!S_ISDIR(dst_dir_st.st_mode)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_dst_dir);
		if (fail_errno)
			*fail_errno = ENOTDIR;
		return -1;
	}
	if (S_ISDIR(src_st.st_mode) && path_is_same_or_descendant(canon_src, canon_dst_dir)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_dst_dir);
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	/* A merging move answers for the folders themselves: the plain name,
	 * whether one waits there or not; the files met on the way are what
	 * `conflict` decides (or asks about). */
	if (merge_folders && (S_ISDIR(src_st.st_mode) || conflict == FILE_CONFLICT_MERGE))
		resolve_policy = FILE_CONFLICT_OVERWRITE;
	if (resolve_conflict_path(canon_dst_dir, dst_base, S_ISDIR(src_st.st_mode) ? 1 : 0,
				  resolve_policy, final_dst, out_skipped, &dst_exists) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, final_dst[0] ? final_dst : canon_dst_dir);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (*out_skipped) {
		/* 跳过: when the name the entry ran into belongs to a folder,
		 * the result says why (a file never replaces a folder); a
		 * same-kind skip needs no words. */
		if (stats && !stats->reason[0] && !S_ISDIR(src_st.st_mode)) {
			struct stat twin_st;

			if (lstat(final_dst, &twin_st) == 0 && S_ISDIR(twin_st.st_mode))
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在这里是一个文件夹，没有替换。"), dst_base);
		}
		return 0;
	}
	if (strcmp(canon_src, final_dst) == 0)
		return 0;

	/* A file never replaces a folder — not on this path, not on the copy
	 * or the rename, not on the restore, and no answer says otherwise:
	 * the folder and everything it holds stay, and a decided run counts
	 * the entry as skipped, with the why in the result. An undecided run
	 * stops here and asks, saying that a folder holds the name. */
	if (dst_exists && !S_ISDIR(src_st.st_mode)) {
		struct stat twin_st;

		if (lstat(final_dst, &twin_st) == 0 && S_ISDIR(twin_st.st_mode)) {
			if (conflict == FILE_CONFLICT_MERGE) {
				if (!stats) {
					if (fail_path)
						copy_str(fail_path, PATH_MAX, canon_src);
					if (fail_errno)
						*fail_errno = EINVAL;
					return -1;
				}
				stats->ask_dst_is_dir = 1;
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在这里是一个文件夹，不能替换。"), dst_base);
				stats->asked = 1;
				copy_str(stats->ask_path, PATH_MAX, canon_src);
				/* The source here is the plain file itself: the
				   one entry still waiting is it. */
				stats->remaining = 1;
				return -1;
			}
			if (stats && !stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("「%s」在这里是一个文件夹，没有替换。"), dst_base);
			*out_skipped = 1;
			return 0;
		}
	}

	/* The merge walk: a source folder meeting a same-name folder pours its
	 * entries into it, one at a time; what the destination alone had is
	 * never touched. */
	if (merge_folders && dst_exists && S_ISDIR(src_st.st_mode)) {
		struct stat dst_st;

		if (lstat(final_dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode)) {
			int rc;

			/* The renames, the removals of the moved entries and
			 * the emptied source's own removal all need the
			 * source's directories to allow them: refuse before
			 * the destination is touched. */
			if (source_can_be_renamed(canon_src, fail_path, fail_errno) != 0 ||
			    check_tree_removable(canon_src, 0, fail_path, fail_errno) != 0)
				return -1;
			if (stats) {
				stats->moved = 0;
				stats->skipped = 0;
				stats->remaining = 0;
				stats->asked = 0;
				stats->ran = 1;
				stats->ask_dst_is_dir = 0;
				stats->ask_path[0] = '\0';
				stats->reason[0] = '\0';
			}
			rc = merge_tree_move(b, canon_src, final_dst, conflict, 0, stats,
					     fail_path, fail_errno);
			if (stats && rc != 0)
				stats->remaining = count_dir_entries(canon_src);
			if (rc != 0)
				return -1;
			/* Everything moved: the emptied source folder goes. A
			 * skipped entry keeps it, with what stayed inside. */
			if (!stats || stats->skipped == 0) {
				if (file_test_take_fault(FILE_TEST_FAULT_REMOVE_NTH) ||
				    rmdir(canon_src) != 0) {
					if (fail_path)
						copy_str(fail_path, PATH_MAX, canon_src);
					if (fail_errno)
						*fail_errno = errno;
					return -1;
				}
			}
			/* A source that had nothing to give still finished its
			   work: the twin here already held what it holds, and
			   nothing needed carrying. Saying so keeps the window
			   from reporting every entry as skipped. */
			if (stats && stats->ran && stats->moved == 0 && stats->skipped == 0 &&
			    !stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("这里的「%s」已经有这些项目，没有需要移动的。"), dst_base);
			return 0;
		}
		/* The taken name is a plain entry, not a folder: this is the
		 * pair the merge asks about, and the answer the user gave
		 * decides it — the merge only answers for the folder itself
		 * when the twin is a folder to pour into. 跳过 leaves both
		 * sides where they are; 自动重命名 finds the folder a fresh
		 * name; 替换 and the undecided question fall through below. */
		if (conflict == FILE_CONFLICT_SKIP) {
			*out_skipped = 1;
			return 0;
		}
		if (conflict == FILE_CONFLICT_AUTORENAME) {
			if (resolve_conflict_path(canon_dst_dir, dst_base, 1, FILE_CONFLICT_AUTORENAME,
						  final_dst, out_skipped, &dst_exists) != 0) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, final_dst[0] ? final_dst : canon_dst_dir);
				if (fail_errno)
					*fail_errno = errno;
				return -1;
			}
			if (*out_skipped)
				return 0;
			/* The fresh name is free: what follows is a plain move. */
			dst_exists = 0;
		}
	}
	if (merge_folders && dst_exists && conflict == FILE_CONFLICT_MERGE) {
		/* Not a merge — a file over a taken name, or a folder over a
		 * same-name file. The answer decides pairs like these, and
		 * nobody has given one: stop in front of it, nothing lost,
		 * saying which name is taken and what kind of entry is
		 * sitting there. */
		struct stat twin_st;
		const int twin_is_dir = lstat(final_dst, &twin_st) == 0 && S_ISDIR(twin_st.st_mode);

		if (!stats) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, canon_src);
			if (fail_errno)
				*fail_errno = EINVAL;
			return -1;
		}
		stats->ask_dst_is_dir = twin_is_dir ? 1 : 0;
		if (twin_is_dir)
			snprintf(stats->reason, sizeof(stats->reason),
				 L_("「%s」在这里是一个文件夹，不能替换。"), dst_base);
		else if (S_ISDIR(src_st.st_mode))
			snprintf(stats->reason, sizeof(stats->reason),
				 L_("「%s」在这里是一个文件，替换会用这个文件夹把它换掉。"), dst_base);
		else
			snprintf(stats->reason, sizeof(stats->reason),
				 L_("「%s」在这里已存在。"), dst_base);
		stats->asked = 1;
		copy_str(stats->ask_path, PATH_MAX, canon_src);
		stats->remaining = count_dir_entries(canon_src);
		return -1;
	}

	if (src_st.st_dev == dst_dir_st.st_dev) {
		/* The rename needs write access to the source's directory. Refuse
		 * before an existing target is touched: a move that cannot succeed
		 * must not destroy it, and the source is the path to report. */
		if (source_can_be_renamed(canon_src, fail_path, fail_errno) != 0)
			return -1;
		if (dst_exists) {
			struct stat dst_st;

			if (lstat(final_dst, &dst_st) == 0 &&
			    src_st.st_dev == dst_st.st_dev &&
			    !S_ISDIR(src_st.st_mode) && !S_ISDIR(dst_st.st_mode) &&
			    src_st.st_ino == dst_st.st_ino) {
				/* 源与目的地是同一个文件（硬链接）：移走目的地名
				 * 即可，无可替换、无需进回收站。 */
				if (check_tree_removable(final_dst, 0, fail_path, fail_errno) != 0 ||
				    remove_tree_depth(final_dst, 0, fail_path, fail_errno) != 0)
					return -1;
			} else if (lstat(final_dst, &dst_st) == 0) {
				char trashed[PATH_MAX] = "";

				/* 替换：旧项先进回收站（带记录，可「还原」），
				 * 新项再落到名下。旧项进不了回收站——前置检
				 * 查就拒了、还是回收站操作本身失败——都整个
				 * 不替换（按跳过计，结果里说明原因，检查的
				 * errno 与路径留在结果的结构体字段里）；新项
				 * 落名失败则把旧项从回收站放回原地（按失败
				 * 计）。两步之间旧项在回收站里，不会两边都没
				 * 有。 */
				if (can_go_to_trash(b, final_dst, fail_path, fail_errno) != 0) {
					if (stats) {
						stats->trash_check_errno = fail_errno ? *fail_errno : EIO;
						if (fail_path)
							copy_str(stats->trash_check_path, PATH_MAX, fail_path);
						if (!stats->reason[0])
							snprintf(stats->reason, sizeof(stats->reason),
								 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
					}
					*out_skipped = 1;
					return 0;
				}
				if (replace_trash_old(b, final_dst, trashed,
						      fail_path, fail_errno) != 0) {
					if (stats && !stats->reason[0])
						snprintf(stats->reason, sizeof(stats->reason),
							 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
					*out_skipped = 1;
					return 0;
				}
				if (file_test_take_fault(FILE_TEST_FAULT_PLACE) ||
				    rename(canon_src, final_dst) != 0) {
					int err = errno;

					if (replace_trash_put_back(b, trashed,
								   fail_path, fail_errno) != 0 && stats)
						stats->old_in_trash = 1;
					if (fail_path)
						copy_str(fail_path, PATH_MAX, final_dst);
					if (fail_errno)
						*fail_errno = err;
					return -1;
				}
				if (stats) {
					++stats->replaced;
					if (!stats->reason[0])
						snprintf(stats->reason, sizeof(stats->reason),
							 L_("已替换「%s」，原来的项目在回收站里。"), dst_base);
				}
				/* rename 即完成移动：源已经在新位置，无需再删。 */
				return 0;
			}
		}
		if (rename(canon_src, final_dst) == 0)
			return 0;
		if (errno != EXDEV) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, final_dst);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
	}

	/* Cross-filesystem fallback: stage the new content under a fresh name
	 * beside the target, the old entry goes to the Trash (recorded,
	 * restorable), the staged content takes the name, then the source is
	 * taken down. A failure along the way removes the staged name, leaves
	 * the old entry in place (or puts it back from the Trash) and counts
	 * the entry as failed. */
	if (check_tree_removable(canon_src, 0, fail_path, fail_errno) != 0)
		return -1;
	if (dst_exists) {
		char tmp_dir[PATH_MAX] = "", trashed[PATH_MAX] = "";
		int staged_dir = S_ISDIR(src_st.st_mode);

		if (can_go_to_trash(b, final_dst, fail_path, fail_errno) != 0) {
			/* The front check refused: the pair counts as skipped,
			 * with the same sentence a refused Trash gives, and the
			 * check's errno and path kept in the result's fields. */
			if (stats) {
				stats->trash_check_errno = fail_errno ? *fail_errno : EIO;
				if (fail_path)
					copy_str(stats->trash_check_path, PATH_MAX, fail_path);
				if (!stats->reason[0])
					snprintf(stats->reason, sizeof(stats->reason),
						 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
			}
			*out_skipped = 1;
			return 0;
		}
		/* The new content is staged under a fresh name: a directory's
		 * name for a directory, a reserved plain file name for
		 * anything else (rename(2) refuses a file into a directory). */
		if (staged_dir) {
			if (make_temp_dir(canon_dst_dir, tmp_dir, fail_path, fail_errno) != 0) {
				/* Report the entry that could not be replaced, not the temporary name. */
				if (fail_path)
					copy_str(fail_path, PATH_MAX, final_dst);
				return -1;
			}
			if (copy_tree_depth(NULL, canon_src, tmp_dir, 1, FILE_CONFLICT_OVERWRITE,
					    0, NULL, fail_path, fail_errno) != 0) {
				(void)chmod(tmp_dir, 0700);
				(void)remove_tree_depth(tmp_dir, 0, NULL, NULL);
				return -1;
			}
		} else {
			if (reserve_temp_name(canon_dst_dir, tmp_dir, fail_path, fail_errno) != 0) {
				if (fail_path)
					copy_str(fail_path, PATH_MAX, final_dst);
				return -1;
			}
			if (copy_tree_depth(NULL, canon_src, tmp_dir, 0, FILE_CONFLICT_OVERWRITE,
					    0, NULL, fail_path, fail_errno) != 0) {
				(void)remove_tree_depth(tmp_dir, 0, NULL, NULL);
				return -1;
			}
		}
		/* The staged content is whole: the old entry moves into the
		 * Trash. If the Trash cannot take it, nothing is replaced and
		 * the pair counts as skipped. */
		if (replace_trash_old(b, final_dst, trashed, fail_path, fail_errno) != 0) {
			if (staged_dir)
				(void)chmod(tmp_dir, 0700);
			(void)remove_tree_depth(tmp_dir, 0, NULL, NULL);
			if (stats && !stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 "%s", L_("没能把原来的项目移到回收站，没有替换。"));
			*out_skipped = 1;
			return 0;
		}
		/* The staged content takes the name. If the rename fails, the
		 * old entry goes back from the Trash to its place. */
		if (file_test_take_fault(FILE_TEST_FAULT_PLACE) ||
		    rename(tmp_dir, final_dst) != 0) {
			int err = errno;

			(void)chmod(tmp_dir, 0700);
			(void)remove_tree_depth(tmp_dir, 0, NULL, NULL);
			if (replace_trash_put_back(b, trashed, fail_path, fail_errno) != 0 && stats)
				stats->old_in_trash = 1;
			if (fail_path)
				copy_str(fail_path, PATH_MAX, final_dst);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (stats) {
			++stats->replaced;
			if (!stats->reason[0])
				snprintf(stats->reason, sizeof(stats->reason),
					 L_("已替换「%s」，原来的项目在回收站里。"), dst_base);
		}
	} else {
		if (copy_tree_depth(NULL, canon_src, final_dst, dst_exists, FILE_CONFLICT_OVERWRITE,
				    0, NULL, fail_path, fail_errno) != 0) {
			if (!dst_exists)
				(void)remove_tree_depth(final_dst, 0, NULL, NULL);
			return -1;
		}
	}
	if (remove_tree_depth(canon_src, 0, fail_path, fail_errno) != 0)
		return -1;
	return 0;
}

static void maybe_reload_view(struct file_browser *b, const char *dir1,
			      const char *dir2, const char *focus_name)
{
	if (!b || !b->depth)
		return;
	if ((dir1 && !strcmp(b->current_path, dir1)) ||
	    (dir2 && !strcmp(b->current_path, dir2))) {
		if (focus_name && focus_name[0])
			(void)reload_dir_ex(b, focus_name, 0, 0, 0);
		else
			(void)file_browser_refresh(b);
	}
}

/* -------------------------------------------------------------------------
 * Public file operations: mkdir, rename, copy, move, clipboard
 * ------------------------------------------------------------------------- */

int file_browser_mkdir(struct file_browser *b, const char *name,
		       enum file_conflict_policy conflict, struct file_op_result *out)
{
	char target[PATH_MAX] = "";
	char final_name[NAME_MAX + 1];
	char dummy_parent[PATH_MAX];
	int skipped = 0, exists = 0;

	init_result(out);
	if (!b || !b->depth || !valid_entry_name(name)) {
		record_result_error(b, out, L_("新建目录失败"), name ? name : "", EINVAL);
		return -1;
	}
	if (resolve_conflict_path(b->current_path, name, 1, conflict,
				  target, &skipped, &exists) != 0) {
		record_result_error(b, out, L_("新建目录失败"), target[0] ? target : name, errno);
		return -1;
	}
	if (skipped) {
		finalize_single_success(b, out, target, 1);
		return 0;
	}
	if (exists) {
		struct stat st;

		if (lstat(target, &st) == 0) {
			if (S_ISDIR(st.st_mode)) {
				(void)reload_dir_ex(b, name, 0, 0, 0);
				finalize_single_success(b, out, target, 0);
				return 0;
			}
			if (unlink(target) != 0) {
				record_result_error(b, out, L_("覆盖同名文件失败"), target, errno);
				return -1;
			}
		}
	}
	for (unsigned int attempt = 0; attempt < 1024; ++attempt) {
		if (mkdir(target, 0755) == 0)
			goto created;
		if (errno == EEXIST && conflict == FILE_CONFLICT_AUTORENAME) {
			if (resolve_conflict_path(b->current_path, name, 1, conflict,
						  target, &skipped, &exists) != 0) {
				record_result_error(b, out, L_("新建目录失败"), target, errno);
				return -1;
			}
			continue;
		}
		record_result_error(b, out, L_("新建目录失败"), target, errno);
		return -1;
	}
	record_result_error(b, out, L_("新建目录失败"), target, EEXIST);
	return -1;

created:
	final_name[0] = '\0';
	(void)split_parent_base(target, dummy_parent, final_name);
	(void)reload_dir_ex(b, final_name[0] ? final_name : name, 0, 0, 0);
	finalize_single_success(b, out, target, 0);
	return 0;
}

int file_browser_rename(struct file_browser *b, const char *old_name, const char *new_name,
			enum file_conflict_policy conflict, struct file_op_result *out)
{
	char src[PATH_MAX], dst[PATH_MAX] = "";
	char final_name[NAME_MAX + 1], dummy_parent[PATH_MAX];
	struct stat src_st, dst_st;
	int skipped = 0, exists = 0;

	init_result(out);
	if (!b || !b->depth || !valid_entry_name(old_name) || !valid_entry_name(new_name)) {
		record_result_error(b, out, L_("重命名失败"), new_name ? new_name : "", EINVAL);
		return -1;
	}
	if (join_path(src, sizeof(src), b->current_path, old_name) != 0) {
		record_result_error(b, out, L_("重命名失败"), old_name, errno);
		return -1;
	}
	if (lstat(src, &src_st) != 0) {
		record_result_error(b, out, L_("重命名失败"), src, errno);
		return -1;
	}
	if (strcmp(old_name, new_name) == 0) {
		finalize_single_success(b, out, src, 0);
		return 0;
	}
	if (resolve_conflict_path(b->current_path, new_name, S_ISDIR(src_st.st_mode) ? 1 : 0,
				  conflict, dst, &skipped, &exists) != 0) {
		record_result_error(b, out, L_("重命名失败"), dst[0] ? dst : new_name, errno);
		return -1;
	}
	if (skipped) {
		finalize_single_success(b, out, dst, 1);
		/* A file that a folder held up says so, the way the hard rule
		 * below does for the answered pairs. */
		if (out && !out->message[0] && !S_ISDIR(src_st.st_mode) &&
		    lstat(dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode))
			snprintf(out->message, sizeof(out->message),
				 L_("「%s」在这里是一个文件夹，没有替换。"), new_name);
		return 0;
	}
	/* A file renamed onto a same-name folder replaces nothing, whatever
	 * the answer said: the folder and everything it holds stay, the
	 * rename counts as skipped, and the result says why. */
	if (exists && lstat(dst, &dst_st) == 0 &&
	    S_ISDIR(dst_st.st_mode) && !S_ISDIR(src_st.st_mode)) {
		finalize_single_success(b, out, dst, 1);
		snprintf(out->message, sizeof(out->message),
			 L_("「%s」在这里是一个文件夹，没有替换。"), new_name);
		return 0;
	}
	if (exists && lstat(dst, &dst_st) == 0 &&
	    src_st.st_dev == dst_st.st_dev && src_st.st_ino == dst_st.st_ino) {
		char fail_path[PATH_MAX] = "";
		int fail_errno = 0;

		if (source_can_be_renamed(src, fail_path, &fail_errno) != 0 ||
		    check_tree_removable(dst, 0, fail_path, &fail_errno) != 0 ||
		    remove_tree_depth(dst, 0, fail_path, &fail_errno) != 0) {
			record_result_error(b, out, L_("覆盖目标失败"), fail_path, fail_errno);
			return -1;
		}
	}
	if (exists && lstat(dst, &dst_st) == 0) {
		/* 「替换」：目的地的旧项（文件、文件夹、链接都可以）先进回收
		 * 站（带记录，可「还原」），新项再落到名下。旧项进不了回收
		 * 站就整个不改名（按跳过计）；改名落名失败则把旧项从回收站
		 * 放回原地（按失败计）。 */
		char fail_path[PATH_MAX] = "";
		char trashed[PATH_MAX] = "";
		int fail_errno = 0;

		if (source_can_be_renamed(src, fail_path, &fail_errno) != 0) {
			record_result_error(b, out, L_("覆盖目标失败"), fail_path, fail_errno);
			return -1;
		}
		/* The front check refusing (the Trash could not take the old
		 * tree on another filesystem) skips the rename, with the same
		 * sentence a refused Trash gives; the check's errno stays in
		 * the result for the log, but this is not a failure: nothing
		 * was touched. The result keeps naming the rename itself --
		 * the path its sentence and its counters are about. */
		if (can_go_to_trash(b, dst, fail_path, &fail_errno) != 0) {
			finalize_single_success(b, out, dst, 1);
			copy_str(out->message, sizeof(out->message),
				 L_("没能把原来的项目移到回收站，没有替换。"));
			out->err_no = fail_errno;
			return 0;
		}
		if (replace_trash_old(b, dst, trashed, fail_path, &fail_errno) != 0) {
			finalize_single_success(b, out, dst, 1);
			copy_str(out->message, sizeof(out->message), L_("没能把原来的项目移到回收站，没有替换。"));
			return 0;
		}
		if (file_test_take_fault(FILE_TEST_FAULT_PLACE) || rename(src, dst) != 0) {
			int err = errno;
			int in_trash = replace_trash_put_back(b, trashed, fail_path, &fail_errno) != 0;

			record_result_error(b, out, L_("重命名失败"), dst, err);
			if (in_trash)
				append_note(out, L_("原来的项目在回收站里。"));
			return -1;
		}
		final_name[0] = '\0';
		(void)split_parent_base(dst, dummy_parent, final_name);
		(void)reload_dir_ex(b, final_name[0] ? final_name : new_name, 0, 0, 0);
		finalize_single_success(b, out, dst, 0);
		out->replaced = 1;
		snprintf(out->message, sizeof(out->message),
			 L_("已替换「%s」，原来的项目在回收站里。"), new_name);
		return 0;
	}
	if (rename(src, dst) != 0) {
		record_result_error(b, out, L_("重命名失败"), dst, errno);
		return -1;
	}
	final_name[0] = '\0';
	(void)split_parent_base(dst, dummy_parent, final_name);
	(void)reload_dir_ex(b, final_name[0] ? final_name : new_name, 0, 0, 0);
	finalize_single_success(b, out, dst, 0);
	return 0;
}

int file_browser_copy_path(struct file_browser *b, const char *src_path, const char *dst_dir,
			   enum file_conflict_policy conflict, struct file_op_result *out)
{
	char canon_src[PATH_MAX], canon_dst_dir[PATH_MAX];
	char src_parent[PATH_MAX], src_base[NAME_MAX + 1];
	char final_dst[PATH_MAX] = "", final_base[NAME_MAX + 1], dummy_parent[PATH_MAX];
	char fail_path[PATH_MAX] = "";
	int fail_errno = 0;
	struct stat src_st, dst_dir_st, dst_st;
	int skipped = 0, exists = 0;
	/* Whether a waiting entry at the name is a plain one (a file or a
	 * link): the copied entry then takes its name as a whole, instead of
	 * pouring into a same-name folder. */
	int onto_plain = 0;
	struct copy_stats cstats;

	init_result(out);
	if (resolve_entry_path(b, src_path, canon_src, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("复制失败"), fail_path, fail_errno);
		return -1;
	}
	if (!dst_dir || !dst_dir[0]) {
		record_result_error(b, out, L_("复制失败"), "", EINVAL);
		return -1;
	}
	if (!realpath(dst_dir, canon_dst_dir)) {
		record_result_error(b, out, L_("复制目标目录不可用"), dst_dir, errno);
		return -1;
	}
	if (stat(canon_dst_dir, &dst_dir_st) != 0) {
		record_result_error(b, out, L_("复制目标目录不可用"), canon_dst_dir, errno);
		return -1;
	}
	if (!S_ISDIR(dst_dir_st.st_mode)) {
		record_result_error(b, out, L_("复制目标不是目录"), canon_dst_dir, ENOTDIR);
		return -1;
	}
	if (lstat(canon_src, &src_st) != 0) {
		record_result_error(b, out, L_("复制失败"), canon_src, errno);
		return -1;
	}
	if (S_ISDIR(src_st.st_mode) && path_is_same_or_descendant(canon_src, canon_dst_dir)) {
		record_result_error(b, out, L_("不能将目录复制到其自身或子目录中"), canon_dst_dir, EINVAL);
		return -1;
	}
	if (split_parent_base(canon_src, src_parent, src_base) != 0) {
		record_result_error(b, out, L_("复制失败"), canon_src, errno);
		return -1;
	}
	if (resolve_conflict_path(canon_dst_dir, src_base, S_ISDIR(src_st.st_mode) ? 1 : 0,
				  conflict, final_dst, &skipped, &exists) != 0) {
		record_result_error(b, out, L_("复制失败"), final_dst[0] ? final_dst : canon_dst_dir, errno);
		return -1;
	}
	if (skipped) {
		finalize_single_success(b, out, final_dst, 1);
		return 0;
	}
	if (exists && lstat(final_dst, &dst_st) == 0 &&
	    src_st.st_dev == dst_st.st_dev && src_st.st_ino == dst_st.st_ino) {
		record_result_error(b, out, L_("源路径与目标路径为同一文件"), final_dst, EINVAL);
		return -1;
	}
	/* A copy of a file (or a link) onto a same-name folder replaces
	 * nothing, whatever the answer said: the folder and everything it
	 * holds stay, the entry counts as skipped, and the result says why. */
	if (exists && lstat(final_dst, &dst_st) == 0 &&
	    S_ISDIR(dst_st.st_mode) && !S_ISDIR(src_st.st_mode)) {
		maybe_reload_view(b, canon_dst_dir, NULL, NULL);
		finalize_single_success(b, out, final_dst, 1);
		snprintf(out->message, sizeof(out->message),
			 L_("「%s」在这里是一个文件夹，没有替换。"), src_base);
		return 0;
	}
	if (exists && lstat(final_dst, &dst_st) == 0)
		onto_plain = !S_ISDIR(dst_st.st_mode);
	memset(&cstats, 0, sizeof(cstats));
	if (copy_tree_depth(b, canon_src, final_dst, exists, conflict, 0, &cstats,
			    fail_path, &fail_errno) != 0) {
		/* A target this run created is taken back down again: half a
		 * copy must not survive the failed copy. A target that already
		 * existed keeps what it had (plus, in a merged directory, the
		 * entries copied before the failure). */
		if (!exists)
			(void)remove_tree_depth(final_dst, 0, NULL, NULL);
		record_result_error(b, out, L_("复制失败"), fail_path, fail_errno);
		if (cstats.old_in_trash)
			append_note(out, L_("原来的项目在回收站里。"));
		return -1;
	}
	final_base[0] = '\0';
	(void)split_parent_base(final_dst, dummy_parent, final_base);
	maybe_reload_view(b, canon_dst_dir, NULL, final_base);
	/* What the copy met: the entry of the paste itself arriving in place
	 * of a plain entry counts as replaced, and as skipped when the Trash
	 * would not take that old entry; a folder pouring into a same-name
	 * folder counts the pairs met inside it (said with a count, not
	 * `replaced`). The first word about any of them goes with the result
	 * for the window to show. */
	finalize_single_success(b, out, final_dst, skipped || (onto_plain && cstats.refused != 0));
	if (!onto_plain && cstats.refused)
		out->skipped = cstats.refused;
	if (onto_plain && cstats.replaced)
		out->replaced = 1;
	if (onto_plain) {
		if (cstats.reason[0])
			copy_str(out->message, sizeof(out->message), cstats.reason);
	} else {
		/* The folder poured into a same-name folder: what it met on
		 * the way is said with counts, the walk's order being
		 * nobody's to lean on. */
		if (cstats.replaced)
			append_text(out->message, sizeof(out->message),
				    LN_("有 %zu 个同名项目被替换，原来的项目在回收站里。", (long)cstats.replaced), cstats.replaced);
		if (cstats.refused)
			append_text(out->message, sizeof(out->message),
				    LN_("有 %zu 个同名项目没能把原来的项目移到回收站，没有替换。", (long)cstats.refused), cstats.refused);
	}
	return 0;
}

/* One entry COPIED into dst_dir -- the copy's half of a paste, merge-aware
 * the way move_one_entry is. A merging copy pours its folder into the
 * same-name folder there; the question about an undecided same-name entry
 * stands before anything is copied (merge_tree_scan), and the answer, coming
 * back through the same door, pours with the decided answers. The engine
 * errors are recorded the way the window reads them, and the counters of the
 * pour are carried into the result. */
static int copy_one_entry(struct file_browser *b, const char *src_path, const char *dst_dir,
			  int merge_folders, enum file_conflict_policy file_conflict,
			  struct file_op_result *out)
{
	char canon_src[PATH_MAX], canon_dst_dir[PATH_MAX];
	char src_parent[PATH_MAX], src_base[NAME_MAX + 1];
	char final_dst[PATH_MAX] = "", final_base[NAME_MAX + 1], dummy_parent[PATH_MAX];
	char fail_path[PATH_MAX] = "";
	int fail_errno = 0;
	int skipped = 0, exists = 0;
	/* Whether a waiting entry at the name is a plain one (a file or a
	 * link): the copied entry then takes its name as a whole, instead of
	 * pouring into a same-name folder. */
	int onto_plain = 0;
	int merge_here = 0;
	struct stat src_st, dst_dir_st, dst_st;
	struct merge_stats stats;
	struct copy_stats cstats;

	init_result(out);
	memset(&stats, 0, sizeof(stats));
	if (resolve_entry_path(b, src_path, canon_src, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("复制失败"), fail_path, fail_errno);
		return -1;
	}
	if (!dst_dir || !dst_dir[0]) {
		record_result_error(b, out, L_("复制失败"), "", EINVAL);
		return -1;
	}
	if (!realpath(dst_dir, canon_dst_dir)) {
		record_result_error(b, out, L_("复制目标目录不可用"), dst_dir, errno);
		return -1;
	}
	if (stat(canon_dst_dir, &dst_dir_st) != 0) {
		record_result_error(b, out, L_("复制目标目录不可用"), canon_dst_dir, errno);
		return -1;
	}
	if (!S_ISDIR(dst_dir_st.st_mode)) {
		record_result_error(b, out, L_("复制目标不是目录"), canon_dst_dir, ENOTDIR);
		return -1;
	}
	if (lstat(canon_src, &src_st) != 0) {
		record_result_error(b, out, L_("复制失败"), canon_src, errno);
		return -1;
	}
	if (S_ISDIR(src_st.st_mode) && path_is_same_or_descendant(canon_src, canon_dst_dir)) {
		record_result_error(b, out, L_("不能将目录复制到其自身或子目录中"), canon_dst_dir, EINVAL);
		return -1;
	}
	if (split_parent_base(canon_src, src_parent, src_base) != 0) {
		record_result_error(b, out, L_("复制失败"), canon_src, errno);
		return -1;
	}
	/* A merging copy answers for the folders themselves: the plain name,
	 * whether one waits there or not; the entries met on the way are what
	 * `file_conflict` decides (or asks about). A folder meeting a plain
	 * entry takes the answer the way a merging move does (move_entry_
	 * internal): 跳过 leaves both sides where they are, 自动重命名 finds
	 * the folder a fresh name; 合并, 替换 and the undecided question keep
	 * the name and let the copy meet the pair. */
	if (merge_folders && (S_ISDIR(src_st.st_mode) || file_conflict == FILE_CONFLICT_MERGE)) {
		enum file_conflict_policy top = FILE_CONFLICT_OVERWRITE;
		struct stat twin_st;
		char probe[PATH_MAX];

		if (S_ISDIR(src_st.st_mode) &&
		    (file_conflict == FILE_CONFLICT_SKIP || file_conflict == FILE_CONFLICT_AUTORENAME) &&
		    join_path(probe, sizeof(probe), canon_dst_dir, src_base) == 0 &&
		    lstat(probe, &twin_st) == 0 && !S_ISDIR(twin_st.st_mode))
			top = file_conflict;
		if (resolve_conflict_path(canon_dst_dir, src_base, S_ISDIR(src_st.st_mode) ? 1 : 0,
					  top, final_dst, &skipped, &exists) != 0) {
			record_result_error(b, out, L_("复制失败"),
					    final_dst[0] ? final_dst : canon_dst_dir, errno);
			return -1;
		}
	} else if (resolve_conflict_path(canon_dst_dir, src_base, S_ISDIR(src_st.st_mode) ? 1 : 0,
					 file_conflict, final_dst, &skipped, &exists) != 0) {
		record_result_error(b, out, L_("复制失败"),
				    final_dst[0] ? final_dst : canon_dst_dir, errno);
		return -1;
	}
	if (skipped) {
		finalize_single_success(b, out, final_dst, 1);
		return 0;
	}
	if (exists && lstat(final_dst, &dst_st) == 0 &&
	    src_st.st_dev == dst_st.st_dev && src_st.st_ino == dst_st.st_ino) {
		/* The pair is the entry with its own self: the clipboard never
		 * sends it here (an entry pasted where it lies is renamed
		 * beside itself), and a copy over itself would replace the
		 * file with its own duplicate. */
		record_result_error(b, out, L_("源路径与目标路径为同一文件"), final_dst, EINVAL);
		return -1;
	}
	/* A copy of a file (or a link) onto a same-name folder replaces
	 * nothing, whatever the answer said: the folder and everything it
	 * holds stay, the entry counts as skipped, and the result says why.
	 * An undecided run stops here and asks, as a merging move does. */
	if (exists && lstat(final_dst, &dst_st) == 0 &&
	    S_ISDIR(dst_st.st_mode) && !S_ISDIR(src_st.st_mode)) {
		if (merge_folders && file_conflict == FILE_CONFLICT_MERGE) {
			stats.ask_dst_is_dir = 1;
			snprintf(stats.reason, sizeof(stats.reason),
				 L_("「%s」在这里是一个文件夹，不能替换。"), src_base);
			stats.asked = 1;
			copy_str(stats.ask_path, PATH_MAX, canon_src);
			stats.remaining = 1;
			out->ok = 0;
			out->needs_decision = 1;
			copy_str(out->path, sizeof(out->path), stats.ask_path);
			out->ask_dst_is_dir = stats.ask_dst_is_dir;
			copy_str(out->message, sizeof(out->message), stats.reason);
			clear_error(b);
			return -1;
		}
		maybe_reload_view(b, canon_dst_dir, NULL, NULL);
		finalize_single_success(b, out, final_dst, 1);
		snprintf(out->message, sizeof(out->message),
			 L_("「%s」在这里是一个文件夹，没有替换。"), src_base);
		return 0;
	}
	if (exists && lstat(final_dst, &dst_st) == 0)
		onto_plain = !S_ISDIR(dst_st.st_mode);
	if (merge_folders && exists && !onto_plain && S_ISDIR(src_st.st_mode) &&
	    lstat(final_dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode)) {
		if (file_conflict == FILE_CONFLICT_MERGE) {
			/* The question comes before the copying: read the whole
			 * pour once, and stop in front of the first undecided
			 * pair, nothing lost. */
			stats.ran = 1;
			if (merge_tree_scan(canon_src, final_dst, file_conflict, 0, &stats,
					    fail_path, &fail_errno) != 0) {
				if (stats.asked) {
					stats.remaining = count_dir_entries(canon_src);
					out->ok = 0;
					out->needs_decision = 1;
					copy_str(out->path, sizeof(out->path), stats.ask_path);
					out->remaining = stats.remaining;
					out->ask_dst_is_dir = stats.ask_dst_is_dir;
					copy_str(out->message, sizeof(out->message), stats.reason);
					clear_error(b);
					return -1;
				}
				record_result_error(b, out, L_("复制失败"), fail_path, fail_errno);
				return -1;
			}
		}
		merge_here = 1;
	} else if (merge_folders && exists && file_conflict == FILE_CONFLICT_MERGE) {
		/* Not a pour -- a file over a taken name, or a folder over a
		 * same-name file. The answer decides pairs like these, and
		 * nobody has given one: stop in front of it, nothing copied,
		 * saying which name is taken and what kind of entry is
		 * sitting there. */
		struct stat twin_st;
		const int twin_is_dir = lstat(final_dst, &twin_st) == 0 && S_ISDIR(twin_st.st_mode);

		stats.ask_dst_is_dir = twin_is_dir ? 1 : 0;
		if (twin_is_dir)
			snprintf(stats.reason, sizeof(stats.reason),
				 L_("「%s」在这里是一个文件夹，不能替换。"), src_base);
		else if (S_ISDIR(src_st.st_mode))
			snprintf(stats.reason, sizeof(stats.reason),
				 L_("「%s」在这里是一个文件，替换会用这个文件夹把它换掉。"), src_base);
		else
			snprintf(stats.reason, sizeof(stats.reason),
				 L_("「%s」在这里已存在。"), src_base);
		stats.asked = 1;
		copy_str(stats.ask_path, PATH_MAX, canon_src);
		stats.remaining = count_dir_entries(canon_src);
		out->ok = 0;
		out->needs_decision = 1;
		copy_str(out->path, sizeof(out->path), stats.ask_path);
		out->remaining = stats.remaining;
		out->ask_dst_is_dir = stats.ask_dst_is_dir;
		copy_str(out->message, sizeof(out->message), stats.reason);
		clear_error(b);
		return -1;
	}
	memset(&cstats, 0, sizeof(cstats));
	if (copy_tree_depth(b, canon_src, final_dst, exists,
			    file_conflict, 0, &cstats, fail_path, &fail_errno) != 0) {
		if (cstats.asked) {
			/* Not a failure: the undecided pour stopped in front of a
			 * name that got taken after the pre-scan read the folder.
			 * What the pass had already made went back down, so the
			 * question reaches the window with the folder as it was. */
			stats.remaining = count_dir_entries(canon_src);
			out->ok = 0;
			out->needs_decision = 1;
			copy_str(out->path, sizeof(out->path), cstats.ask_path);
			out->remaining = stats.remaining;
			out->ask_dst_is_dir = cstats.ask_dst_is_dir;
			copy_str(out->message, sizeof(out->message), cstats.ask_reason);
			clear_error(b);
			free_created_depth(&cstats);
			return -1;
		}
		/* A target this run created is taken back down again: half a
		 * copy must not survive the failed copy. A target that already
		 * existed keeps what it had (plus, in a merged directory, the
		 * entries copied before the failure). */
		if (!exists) {
			if (remove_staged_tree(final_dst, NULL, NULL) != 0) {
				cstats.temp_residue = 1;
				copy_str(cstats.temp_residue_path, PATH_MAX, final_dst);
			}
		}
		record_result_error(b, out, L_("复制失败"), fail_path, fail_errno);
		if (cstats.old_in_trash)
			append_note(out, L_("原来的项目在回收站里。"));
		if (cstats.temp_residue) {
			char note[FILE_ERROR_MAX];

			snprintf(note, sizeof(note),
				 L_("本次复制留下的临时目录「%s」没能删掉，请手动清理。"),
				 cstats.temp_residue_path);
			append_note(out, note);
		}
		free_created_depth(&cstats);
		return -1;
	}
	final_base[0] = '\0';
	(void)split_parent_base(final_dst, dummy_parent, final_base);
	maybe_reload_view(b, canon_dst_dir, NULL, final_base);
	finalize_single_success(b, out, final_dst, skipped || (onto_plain && cstats.refused != 0));
	if ((onto_plain || cstats.top_replaced) && cstats.replaced)
		out->replaced = 1;
	if (!onto_plain && cstats.refused && !merge_here)
		out->skipped = cstats.refused;
	if (merge_here) {
		/* The pour told the whole story of the entry: what it copied
		 * across, what a skipped answer kept, and the pairs the Trash
		 * would not take (skipped, with the why in the message). */
		out->succeeded = cstats.copied;
		out->skipped = cstats.skipped + cstats.refused;
	}
	if (onto_plain || cstats.top_replaced) {
		/* The entry itself took a replaced old one's place (or was
		   refused it): the engine's own word for that is the story. */
		if (cstats.reason[0])
			copy_str(out->message, sizeof(out->message), cstats.reason);
	} else if (merge_here && (cstats.copied || cstats.skipped) &&
		   (!cstats.skipped || !cstats.reason[0])) {
		/* The pour is over and carries its own line: into the folder
		   of the same name here, what was copied, what a skipped
		   answer kept. What it replaced inside went into the Trash as
		   always, and the count of the pairs the Trash refused is in
		   the skipped count of the result. */
		snprintf(out->message, sizeof(out->message),
			 L_("已把「%s」合并进这里的同名文件夹：复制了 %zu 项，跳过 %zu 项。"),
			 src_base, cstats.copied, cstats.skipped);
	} else {
		/* The folder poured into a same-name folder: what it met on
		 * the way is said with counts, the walk's order being
		 * nobody's to lean on. */
		if (cstats.replaced)
			append_text(out->message, sizeof(out->message),
				    LN_("有 %zu 个同名项目被替换，原来的项目在回收站里。", (long)cstats.replaced), cstats.replaced);
		if (cstats.refused)
			append_text(out->message, sizeof(out->message),
				    LN_("有 %zu 个同名项目没能把原来的项目移到回收站，没有替换。", (long)cstats.refused), cstats.refused);
	}
	if (cstats.temp_residue) {
		char note[FILE_ERROR_MAX];

		snprintf(note, sizeof(note),
			 L_("本次复制留下的临时目录「%s」没能删掉，请手动清理。"),
			 cstats.temp_residue_path);
		append_note(out, note);
	}
	free_created_depth(&cstats);
	return 0;
}

/* One entry moved into dst_dir: the engine errors are recorded the way the
 * window reads them, a merging move that stops in front of an undecided
 * same-name file is told apart from a failure (needs_decision, no error
 * left behind), and the counters of a merge are carried into the result. */
static int move_one_entry(struct file_browser *b, const char *src_path, const char *dst_dir,
			  int merge_folders, enum file_conflict_policy file_conflict,
			  struct file_op_result *out)
{
	char canon_src[PATH_MAX], canon_dst_dir[PATH_MAX];
	char src_parent[PATH_MAX], src_base[NAME_MAX + 1];
	char final_dst[PATH_MAX] = "", final_base[NAME_MAX + 1], dummy_parent[PATH_MAX];
	char fail_path[PATH_MAX] = "";
	int fail_errno = 0;
	int skipped = 0;
	struct stat dst_dir_st;
	struct merge_stats stats;

	init_result(out);
	memset(&stats, 0, sizeof(stats));
	if (resolve_entry_path(b, src_path, canon_src, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("移动失败"), fail_path, fail_errno);
		return -1;
	}
	if (!dst_dir || !dst_dir[0]) {
		record_result_error(b, out, L_("移动失败"), "", EINVAL);
		return -1;
	}
	if (!realpath(dst_dir, canon_dst_dir)) {
		record_result_error(b, out, L_("移动目标目录不可用"), dst_dir, errno);
		return -1;
	}
	if (stat(canon_dst_dir, &dst_dir_st) != 0) {
		record_result_error(b, out, L_("移动目标目录不可用"), canon_dst_dir, errno);
		return -1;
	}
	if (!S_ISDIR(dst_dir_st.st_mode)) {
		record_result_error(b, out, L_("移动目标不是目录"), canon_dst_dir, ENOTDIR);
		return -1;
	}
	if (split_parent_base(canon_src, src_parent, src_base) != 0) {
		record_result_error(b, out, L_("移动失败"), canon_src, errno);
		return -1;
	}
	if (move_entry_internal(b, canon_src, canon_dst_dir, src_base, file_conflict, merge_folders,
				final_dst, &skipped, &stats, fail_path, &fail_errno) != 0) {
		if (stats.asked) {
			/* Not a failure: the move stopped in front of the
			 * undecided pair, nothing lost, for the window to ask.
			 * The question, and whether what waits at the
			 * destination is a folder, go with it. */
			if (out) {
				out->ok = 0;
				out->needs_decision = 1;
				copy_str(out->path, sizeof(out->path), stats.ask_path);
				out->succeeded = stats.moved;
				out->skipped = stats.skipped;
				out->remaining = stats.remaining;
				out->ask_dst_is_dir = stats.ask_dst_is_dir;
				copy_str(out->message, sizeof(out->message), stats.reason);
			}
			clear_error(b);
			return -1;
		}
		record_result_error(b, out, L_("移动失败"), fail_path, fail_errno);
		if (out) {
			out->succeeded = stats.moved;
			out->skipped = stats.skipped;
			out->remaining = stats.remaining;
			if (stats.replaced)
				out->replaced = stats.replaced;
			if (stats.old_in_trash)
				append_note(out, L_("原来的项目在回收站里。"));
		}
		return -1;
	}
	final_base[0] = '\0';
	(void)split_parent_base(final_dst, dummy_parent, final_base);
	maybe_reload_view(b, src_parent, canon_dst_dir,
			  (b && !strcmp(b->current_path, canon_dst_dir)) ? final_base : NULL);
	finalize_single_success(b, out, final_dst, skipped);
	if (out && skipped && stats.trash_check_errno) {
		/* A skip the front check of 「替换」 decided: the check's errno
		 * and path stay in the result's fields for the log, but this
		 * is not shown as a failure. */
		out->err_no = stats.trash_check_errno;
		if (stats.trash_check_path[0])
			copy_str(out->path, sizeof(out->path), stats.trash_check_path);
	}
	if (out && stats.ran) {
		/* The walk told the whole story of the entry: what moved and
		 * what a skipped answer kept, not the folder itself. */
		out->succeeded = stats.moved;
		out->skipped = stats.skipped;
	}
	if (out && stats.replaced) {
		/* The entry itself arrived by putting the old one into the
		 * Trash: counted for the window. What the walk of a merge
		 * replaced inside the folder is said in the message alone. */
		out->replaced = stats.replaced;
	}
	if (out && stats.ran && (stats.moved || (stats.skipped && !stats.reason[0]))) {
		/* A merge that carried something over -- or kept pairs behind
		 * without a why -- says its whole story in one line: into the
		 * folder of the same name here, how much moved, what a
		 * skipped answer kept. The why of the spared pairs and the
		 * count of the replaced ones ride in it; what it replaced
		 * inside went into the Trash as always. */
		snprintf(stats.reason, sizeof(stats.reason),
			 L_("已把「%s」合并进这里的同名文件夹：移入 %zu 项，跳过 %zu 项。"),
			 src_base, stats.moved, stats.skipped);
	} else {
		if (out && stats.ran && stats.replaced_inside) {
			/* The walk of the merge replaced same-name entries on
			 * its way, each old one into the Trash: said with a
			 * count, after any word already there. */
			if (!stats.reason[0])
				snprintf(stats.reason, sizeof(stats.reason),
					 LN_("有 %zu 个同名项目被替换，原来的项目在回收站里。", (long)stats.replaced_inside), stats.replaced_inside);
			else
				append_text(stats.reason, sizeof(stats.reason),
					    LN_("有 %zu 个同名项目被替换，原来的项目在回收站里。", (long)stats.replaced_inside), stats.replaced_inside);
		}
	}
	if (out && stats.reason[0]) {
		/* The why of a spared pair (a file that met a folder), the note
		 * that there was nothing to carry, the merge's own line, or
		 * where the old content of a replaced entry went, goes with
		 * the result for the window. */
		copy_str(out->message, sizeof(out->message), stats.reason);
	}
	return 0;
}

int file_browser_move_path(struct file_browser *b, const char *src_path, const char *dst_dir,
			   enum file_conflict_policy conflict, struct file_op_result *out)
{
	/* FILE_CONFLICT_MERGE is the move that merges same-name folders and
	 * stops at the first undecided same-name file. */
	return move_one_entry(b, src_path, dst_dir, conflict == FILE_CONFLICT_MERGE,
			      conflict, out);
}

static int collect_target_names(const struct file_browser *b, char ***out_names, size_t *out_count)
{
	char **names = NULL;
	size_t count = 0;

	*out_names = NULL;
	*out_count = 0;
	if (!b || !b->depth || !b->total_count) {
		errno = ENOENT;
		return -1;
	}
	if (b->selected_count > 0) {
		names = calloc(b->selected_count, sizeof(*names));
		if (!names) {
			errno = ENOMEM;
			return -1;
		}
		for (size_t i = 0; i < b->total_count && count < b->selected_count; ++i) {
			if (!b->entries[i].selected)
				continue;
			names[count] = strdup_local(b->entries[i].name);
			if (!names[count]) {
				for (size_t j = 0; j < count; ++j)
					free(names[j]);
				free(names);
				errno = ENOMEM;
				return -1;
			}
			++count;
		}
	} else if (b->selected < b->count) {
		names = calloc(1, sizeof(*names));
		if (!names) {
			errno = ENOMEM;
			return -1;
		}
		names[0] = strdup_local(b->rows[b->selected].name);
		if (!names[0]) {
			free(names);
			errno = ENOMEM;
			return -1;
		}
		count = 1;
	} else {
		errno = ENOENT;
		return -1;
	}
	*out_names = names;
	*out_count = count;
	return 0;
}

static int clipboard_capture(struct file_browser *b, enum file_clipboard_op op)
{
	char **names = NULL;
	size_t count = 0;
	char **paths = NULL;

	if (!b || !b->depth) {
		set_error(b, L_("剪贴板操作失败"), "", EINVAL);
		return -1;
	}
	if (collect_target_names(b, &names, &count) != 0) {
		set_error(b, L_("没有可操作的文件项"), b->current_path, errno);
		return -1;
	}
	paths = calloc(count, sizeof(*paths));
	if (!paths) {
		for (size_t i = 0; i < count; ++i)
			free(names[i]);
		free(names);
		set_error(b, L_("剪贴板分配内存失败"), b->current_path, ENOMEM);
		return -1;
	}
	for (size_t i = 0; i < count; ++i) {
		char full[PATH_MAX];

		if (join_path(full, sizeof(full), b->current_path, names[i]) != 0 ||
		    (paths[i] = strdup_local(full)) == NULL) {
			int err = errno ? errno : ENOMEM;

			for (size_t j = 0; j < i; ++j)
				free(paths[j]);
			free(paths);
			for (size_t j = 0; j < count; ++j)
				free(names[j]);
			free(names);
			set_error(b, L_("剪贴板记录路径失败"), b->current_path, err);
			return -1;
		}
	}
	for (size_t i = 0; i < count; ++i)
		free(names[i]);
	free(names);

	free_string_list(&b->clipboard, &b->clipboard_count, &b->clipboard_cap);
	b->clipboard = paths;
	b->clipboard_count = count;
	b->clipboard_cap = count;
	b->clipboard_op = op;
	clear_error(b);
	return 0;
}

int file_browser_clipboard_copy(struct file_browser *b)
{
	return clipboard_capture(b, FILE_CLIPBOARD_COPY);
}

int file_browser_clipboard_cut(struct file_browser *b)
{
	return clipboard_capture(b, FILE_CLIPBOARD_CUT);
}

void file_browser_clipboard_clear(struct file_browser *b)
{
	if (!b)
		return;
	free_string_list(&b->clipboard, &b->clipboard_count, &b->clipboard_cap);
	b->clipboard_op = FILE_CLIPBOARD_NONE;
}

size_t file_browser_clipboard_count(const struct file_browser *b)
{
	return b ? b->clipboard_count : 0;
}

enum file_clipboard_op file_browser_clipboard_op(const struct file_browser *b)
{
	return b ? b->clipboard_op : FILE_CLIPBOARD_NONE;
}

/* The paste itself. With merge_folders the cut entries move the way the
 * merge question answers: same-name folders pour into one another, and
 * file_conflict decides the same-name files met on the way — or stops the
 * whole paste in front of the first undecided one (needs_decision, 0
 * returned, ok stays 0, nothing lost, the entry and everything after it
 * kept in the clipboard for the continuation). */
static int clipboard_paste_internal(struct file_browser *b, int merge_folders,
				    enum file_conflict_policy file_conflict,
				    struct file_op_result *out, int resume)
{
	struct file_op_result agg;
	enum file_clipboard_op op;
	char last_dst[PATH_MAX] = "";
	char replaced_line[FILE_ERROR_MAX] = "";
	size_t kept_count = 0, asked_at = 0, start = 0;
	int track_kept, asked = 0;

	init_result(out);
	memset(&agg, 0, sizeof(agg));
	if (!b || !b->depth || !b->clipboard_count || b->clipboard_op == FILE_CLIPBOARD_NONE) {
		record_result_error(b, out, L_("粘贴失败"), b ? b->current_path : "", ENOENT);
		return -1;
	}
	op = b->clipboard_op;
	/* A cut entry leaves the clipboard once it has been moved; entries that
	 * were skipped or failed stay for another paste. */
	track_kept = op == FILE_CLIPBOARD_CUT;
	/* The continuation of a copy paste that stopped for a question starts
	 * in front of the entry the question is about: the entries before it
	 * were copied by the stopped pass, and copying them again would file
	 * the same content twice -- an 自动重命名 answer would list a fresh
	 * copy beside every one. A cut paste needs none of this: its clipboard
	 * was truncated to the waiting entry when it stopped. */
	if (resume && op == FILE_CLIPBOARD_COPY && b->clipboard_ask_pending &&
	    b->clipboard_ask_index < b->clipboard_count)
		start = b->clipboard_ask_index;
	b->clipboard_ask_pending = 0;
	for (size_t i = start; i < b->clipboard_count; ++i) {
		struct file_op_result one;
		char *entry = b->clipboard[i];
		int rc;

		if (op == FILE_CLIPBOARD_COPY) {
			/* A copy pasted where it lies meets its own self: the
			 * answer for that pair is 自动重命名, whatever the
			 * paste was told -- the dialog never asks about it (a
			 * paste_conflict it is not), and 替换 would replace the
			 * file with its own duplicate. A mixed paste keeps the
			 * answer for the pairs that are not the entry's own. */
			char tparent[PATH_MAX], tbase[NAME_MAX + 1], target[PATH_MAX];
			struct stat src_st, target_st;
			enum file_conflict_policy one_conflict = file_conflict;

			if (split_parent_base(entry, tparent, tbase) == 0 &&
			    join_path(target, sizeof(target), b->current_path, tbase) == 0 &&
			    lstat(entry, &src_st) == 0 && lstat(target, &target_st) == 0 &&
			    src_st.st_dev == target_st.st_dev && src_st.st_ino == target_st.st_ino)
				one_conflict = FILE_CONFLICT_AUTORENAME;
			rc = copy_one_entry(b, entry, b->current_path, merge_folders,
					    one_conflict, &one);
		} else {
			rc = move_one_entry(b, entry, b->current_path, merge_folders,
					    file_conflict, &one);
		}
		if (rc != 0 && one.needs_decision) {
			/* The window must ask about the pair at one.path: the
			 * paste stops here, what moved already is counted, and
			 * this entry and everything after it stay in the
			 * clipboard for the continuation. The question, and
			 * whether what waits at the destination is a folder,
			 * go with it — and a hard failure that came before the
			 * question keeps its name and its count, so the window
			 * can say what did not move even while it asks. */
			if (agg.failed > 0) {
				agg.ask_failed = agg.failed;
				copy_str(agg.ask_fail_path, sizeof(agg.ask_fail_path), agg.path);
			}
			agg.needs_decision = 1;
			agg.succeeded += one.succeeded;
			agg.replaced += one.replaced;
			agg.skipped += one.skipped;
			agg.remaining = one.remaining;
			agg.ask_dst_is_dir = one.ask_dst_is_dir;
			copy_str(agg.path, sizeof(agg.path), one.path);
			copy_str(agg.message, sizeof(agg.message), one.message);
			if (op == FILE_CLIPBOARD_COPY) {
				b->clipboard_ask_pending = 1;
				b->clipboard_ask_index = i;
			}
			if (track_kept)
				b->clipboard[kept_count++] = entry;
			asked = 1;
			asked_at = i;
			break;
		}
		if (rc == 0) {
			agg.succeeded += one.succeeded;
			agg.replaced += one.replaced;
			agg.skipped += one.skipped;
			/* Two kinds of word ride along for the window to show,
			 * the first of each kind: why the engine spared a pair
			 * (a file that met a folder), and where the old entry of
			 * a replace went. */
			if (one.replaced) {
				if (!replaced_line[0])
					copy_str(replaced_line, sizeof(replaced_line), one.message);
			} else if (!agg.message[0] && one.message[0]) {
				copy_str(agg.message, sizeof(agg.message), one.message);
			}
			if (one.path[0])
				copy_str(last_dst, sizeof(last_dst), one.path);
		} else {
			agg.succeeded += one.succeeded;
			agg.skipped += one.skipped;
			agg.replaced += one.replaced;
			agg.remaining += one.remaining;
			if (agg.failed == 0) {
				agg.err_no = one.err_no;
				copy_str(agg.path, sizeof(agg.path), one.path);
				copy_str(agg.message, sizeof(agg.message), one.message);
			}
			++agg.failed;
		}
		if (!track_kept)
			continue;
		if (rc == 0 && one.skipped == 0)
			free(entry);
		else
			b->clipboard[kept_count++] = entry;
	}
	if (track_kept) {
		/* A paste stopped for a question also keeps the entries it
		 * never reached. */
		if (asked)
			for (size_t j = asked_at + 1; j < b->clipboard_count; ++j)
				b->clipboard[kept_count++] = b->clipboard[j];
		b->clipboard_count = kept_count;
		if (kept_count == 0)
			file_browser_clipboard_clear(b);
	}
	(void)file_browser_refresh(b);
	if (asked) {
		/* Stopping for a question is not a failure: nothing is
		 * reported broken, and the window picks the paste up again. */
		agg.ok = 0;
		clear_error(b);
	} else if (agg.failed == 0) {
		agg.ok = 1;
		copy_str(agg.path, sizeof(agg.path), last_dst);
		clear_error(b);
	} else {
		agg.ok = 0;
		set_error(b, L_("粘贴部分失败"), agg.path, agg.err_no);
	}
	if (!asked && replaced_line[0]) {
		/* The spared pair's why comes first, the replace's line after
		 * it: one does without the other no longer. */
		append_text(agg.message, sizeof(agg.message), "%s", replaced_line);
	}
	if (out)
		*out = agg;
	return agg.failed == 0 ? 0 : -1;
}

int file_browser_clipboard_paste(struct file_browser *b, enum file_conflict_policy conflict,
				 struct file_op_result *out)
{
	if (conflict == FILE_CONFLICT_MERGE)
		return clipboard_paste_internal(b, 1, FILE_CONFLICT_MERGE, out, 0);
	return clipboard_paste_internal(b, 0, conflict, out, 0);
}

int file_browser_clipboard_paste_merge(struct file_browser *b, enum file_conflict_policy file_conflict,
				       struct file_op_result *out)
{
	return clipboard_paste_internal(b, 1, file_conflict, out, 1);
}

int file_browser_name_exists(const struct file_browser *b, const char *name)
{
	char path[PATH_MAX];
	struct stat st;

	if (!b || !b->depth || !name || !name[0])
		return -1;
	if (join_path(path, sizeof(path), b->current_path, name) != 0)
		return -1;
	if (lstat(path, &st) != 0)
		return errno == ENOENT ? 0 : -1;
	return 1;
}

size_t file_browser_paste_conflicts(const struct file_browser *b, char first[NAME_MAX + 1])
{
	size_t count = 0;

	if (first)
		first[0] = '\0';
	if (!b || !b->depth || !b->clipboard_count || b->clipboard_op == FILE_CLIPBOARD_NONE)
		return 0;
	for (size_t i = 0; i < b->clipboard_count; ++i) {
		char parent[PATH_MAX], base[NAME_MAX + 1], target[PATH_MAX];
		struct stat source_st, target_st;

		/* An entry pasted where it already lies is no conflict: a cut
		 * is a no-op there, and a copy is answered with 自动重命名
		 * before the dialog is ever asked about it. */
		if (split_parent_base(b->clipboard[i], parent, base) != 0 ||
		    join_path(target, sizeof(target), b->current_path, base) != 0 ||
		    lstat(target, &target_st) != 0)
			continue;
		if (lstat(b->clipboard[i], &source_st) == 0 &&
		    source_st.st_dev == target_st.st_dev && source_st.st_ino == target_st.st_ino)
			continue;
		if (first && !first[0])
			copy_str(first, NAME_MAX + 1, base);
		++count;
	}
	return count;
}

size_t file_browser_paste_folder_conflict(const struct file_browser *b, char first[NAME_MAX + 1])
{
	size_t count = 0;

	if (first)
		first[0] = '\0';
	/* A cut meets the question and so does a copy now: both ask 合并 /
	 * 替换 / 取消 in front of a same-name folder. A file over anything
	 * never asks it. */
	if (!b || !b->depth || !b->clipboard_count || b->clipboard_op == FILE_CLIPBOARD_NONE)
		return 0;
	for (size_t i = 0; i < b->clipboard_count; ++i) {
		char parent[PATH_MAX], base[NAME_MAX + 1], target[PATH_MAX];
		struct stat source_st, target_st;

		/* A cut entry pasted where it already lies is a no-op, not a
		 * question — as in paste_conflicts. */
		if (split_parent_base(b->clipboard[i], parent, base) != 0 ||
		    join_path(target, sizeof(target), b->current_path, base) != 0 ||
		    lstat(target, &target_st) != 0 || !S_ISDIR(target_st.st_mode))
			continue;
		if (lstat(b->clipboard[i], &source_st) != 0 || !S_ISDIR(source_st.st_mode))
			continue;
		if (source_st.st_dev == target_st.st_dev && source_st.st_ino == target_st.st_ino)
			continue;
		if (first && !first[0])
			copy_str(first, NAME_MAX + 1, base);
		++count;
	}
	return count;
}

/* Whether a copied folder on the clipboard would land on a same-name folder
 * of the open directory. For a copy, 替换 pours the folder into the folder
 * already there and replaces the same-name entries inside it, one by one,
 * instead of swapping the old folder out whole the way a move does — the
 * window says so where it explains what 替换 will do. An entry pasted
 * where it already lies is no such pair: it is a copy onto itself. */
int file_browser_paste_pours_folder(const struct file_browser *b)
{
	if (!b || !b->depth || !b->clipboard_count || b->clipboard_op != FILE_CLIPBOARD_COPY)
		return 0;
	for (size_t i = 0; i < b->clipboard_count; ++i) {
		char parent[PATH_MAX], base[NAME_MAX + 1], target[PATH_MAX];
		struct stat source_st, target_st;

		if (split_parent_base(b->clipboard[i], parent, base) != 0 ||
		    join_path(target, sizeof(target), b->current_path, base) != 0 ||
		    lstat(b->clipboard[i], &source_st) != 0 || !S_ISDIR(source_st.st_mode))
			continue;
		if (lstat(target, &target_st) != 0 || !S_ISDIR(target_st.st_mode))
			continue;
		if (source_st.st_dev == target_st.st_dev && source_st.st_ino == target_st.st_ino)
			continue;
		return 1;
	}
	return 0;
}

/* How many clipboard entries would meet a same-name folder with a plain file
 * (or link) of their own — the pairs a file can never win. The clipboard
 * counts as conflicts the same entries paste_conflicts does; this picks out
 * those whose twin at the destination is a directory and whose own entry is
 * not. The first such entry's name is copied out. */
size_t file_browser_paste_file_on_folder_conflicts(const struct file_browser *b,
						   char first[NAME_MAX + 1])
{
	size_t count = 0;

	if (first)
		first[0] = '\0';
	if (!b || !b->depth || !b->clipboard_count || b->clipboard_op == FILE_CLIPBOARD_NONE)
		return 0;
	for (size_t i = 0; i < b->clipboard_count; ++i) {
		char parent[PATH_MAX], base[NAME_MAX + 1], target[PATH_MAX];
		struct stat source_st, target_st;

		/* An entry pasted where it already lies is no conflict — as in
		 * paste_conflicts: a cut is a no-op there, a copy renames
		 * itself beside itself. */
		if (split_parent_base(b->clipboard[i], parent, base) != 0 ||
		    join_path(target, sizeof(target), b->current_path, base) != 0 ||
		    lstat(target, &target_st) != 0)
			continue;
		if (lstat(b->clipboard[i], &source_st) == 0 &&
		    source_st.st_dev == target_st.st_dev && source_st.st_ino == target_st.st_ino)
			continue;
		if (lstat(b->clipboard[i], &source_st) != 0 || S_ISDIR(source_st.st_mode))
			continue;
		if (!S_ISDIR(target_st.st_mode))
			continue;
		if (first && !first[0])
			copy_str(first, NAME_MAX + 1, base);
		++count;
	}
	return count;
}

/* Whether the name in the open directory is taken by a folder: 1 for a
 * folder, 0 for another kind of entry or a free name, -1 when it cannot be
 * told. The window asks a rename of a file onto such a name without the
 * 替换 answer. */
int file_browser_name_is_dir(const struct file_browser *b, const char *name)
{
	char path[PATH_MAX];
	struct stat st;

	if (!b || !b->depth || !name || !name[0] ||
	    join_path(path, sizeof(path), b->current_path, name) != 0)
		return -1;
	if (lstat(path, &st) != 0)
		return errno == ENOENT ? 0 : -1;
	return S_ISDIR(st.st_mode) ? 1 : 0;
}

/* Whether restoring `trash_name` would put a plain file where a folder sits
 * now (1), 0 when it would not, and -1 when it cannot be told. The record's
 * place is read raw: the restore itself re-resolves it, and this only picks
 * the question the window asks. */
int file_browser_restore_file_on_folder(const struct file_browser *b, const char *trash_name)
{
	struct file_trash_info info;
	struct stat src_st, dst_st;
	char files_dir[PATH_MAX], info_dir[PATH_MAX], path[PATH_MAX];

	if (!b || !trash_name || !trash_name[0] ||
	    file_browser_trash_dir(b, files_dir, info_dir) != 0 ||
	    file_browser_trash_info(b, trash_name, &info) != 0)
		return -1;
	if (join_path(path, sizeof(path), files_dir, trash_name) != 0)
		return -1;
	if (lstat(path, &src_st) != 0 || S_ISDIR(src_st.st_mode))
		return 0;
	if (lstat(info.original_path, &dst_st) != 0)
		return 0;
	return S_ISDIR(dst_st.st_mode) ? 1 : 0;
}

/* -------------------------------------------------------------------------
 * freedesktop.org Trash 1.0 (URL encode/decode, .trashinfo, trash, restore, delete)
 * ------------------------------------------------------------------------- */

static int is_url_safe(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') ||
	       (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') ||
	       c == '-' || c == '_' || c == '.' || c == '~' || c == '/';
}

static char *url_encode_path(const char *path)
{
	static const char hex[] = "0123456789ABCDEF";
	size_t len = strlen(path);
	char *out = malloc(len * 3 + 1);
	size_t w = 0;

	if (!out) {
		errno = ENOMEM;
		return NULL;
	}
	for (size_t i = 0; i < len; ++i) {
		unsigned char c = (unsigned char)path[i];

		if (is_url_safe(c)) {
			out[w++] = (char)c;
		} else {
			out[w++] = '%';
			out[w++] = hex[c >> 4];
			out[w++] = hex[c & 0x0Fu];
		}
	}
	out[w] = '\0';
	return out;
}

static int hex_nibble(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

static int url_decode_path(const char *encoded, char out[PATH_MAX])
{
	size_t w = 0;

	if (!encoded || !encoded[0]) {
		errno = EINVAL;
		return -1;
	}
	for (const char *p = encoded; *p; ++p) {
		unsigned char ch;

		if (*p == '%') {
			int hi, lo;

			if (!p[1] || !p[2]) {
				errno = EINVAL;
				return -1;
			}
			hi = hex_nibble(p[1]);
			lo = hex_nibble(p[2]);
			if (hi < 0 || lo < 0) {
				errno = EINVAL;
				return -1;
			}
			ch = (unsigned char)((hi << 4) | lo);
			if (ch == 0) {
				errno = EINVAL;
				return -1;
			}
			p += 2;
		} else {
			ch = (unsigned char)*p;
		}
		if (w + 1 >= PATH_MAX) {
			errno = ENAMETOOLONG;
			return -1;
		}
		out[w++] = (char)ch;
	}
	out[w] = '\0';
	return 0;
}

/* A .trashinfo "Path=" is honoured only when it is absolute and made of
 * plain, non-empty segments without any "..": the record is data read from
 * the disk, and a restore must never be able to walk out of (or into) the
 * trash through a hand-edited or hostile record. 0 when the path is usable
 * as it stands, -1 when the record counts as broken. */
static int trash_path_is_plain_absolute(const char *path)
{
	const char *at;

	if (!path || path[0] != '/' || path[1] == '\0')
		return -1;
	at = path + 1;
	for (;;) {
		const char *slash = strchr(at, '/');
		size_t span = slash ? (size_t)(slash - at) : strlen(at);

		if (span == 0 || (span == 2 && at[0] == '.' && at[1] == '.'))
			return -1;	/* an empty segment, or a ".." that climbs */
		if (!slash)
			return 0;
		if (!slash[1])
			return -1;	/* the path ends in a slash: a segment is empty */
		at = slash + 1;
	}
}

static int trash_info_parse(const char *info_path, const char *trash_name,
			    struct file_trash_info *out)
{
	FILE *fp;
	char line[PATH_MAX * 3 + 64];
	int in_section = 0;
	int got_path = 0;
	char decoded[PATH_MAX];

	memset(out, 0, sizeof(*out));
	copy_str(out->trash_name, sizeof(out->trash_name), trash_name);
	fp = fopen(info_path, "r");
	if (!fp)
		return -1;
	while (fgets(line, (int)sizeof(line), fp)) {
		size_t n = strlen(line);

		while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
			line[--n] = '\0';
		if (!n || line[0] == '#')
			continue;
		if (line[0] == '[') {
			in_section = (strcmp(line, "[Trash Info]") == 0);
			continue;
		}
		if (!in_section)
			continue;
		if (strncmp(line, "Path=", 5) == 0 && !got_path) {
			/* This engine writes absolute paths of plain text, and
			 * so does the specification; anything else counts as a
			 * broken record and is refused before anything is
			 * written. */
			if (url_decode_path(line + 5, decoded) != 0 ||
			    trash_path_is_plain_absolute(decoded) != 0 ||
			    !canvas_text_valid(decoded, sizeof(decoded))) {
				fclose(fp);
				errno = EINVAL;
				return -1;
			}
			copy_str(out->original_path, sizeof(out->original_path), decoded);
			got_path = 1;
		} else if (strncmp(line, "DeletionDate=", 13) == 0 && !out->deletion_date[0]) {
			copy_str(out->deletion_date, sizeof(out->deletion_date), line + 13);
		}
	}
	fclose(fp);
	if (!got_path || !out->original_path[0]) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

int file_browser_trash_info(const struct file_browser *b, const char *trash_name,
			    struct file_trash_info *out)
{
	char base[PATH_MAX], info_dir[PATH_MAX], info_file[PATH_MAX];
	char info_name[NAME_MAX + 1];
	size_t tlen;

	if (!trash_name || !out || !trash_name[0] ||
	    !strcmp(trash_name, ".") || !strcmp(trash_name, "..") ||
	    strchr(trash_name, '/') != NULL) {
		errno = EINVAL;
		return -1;
	}
	tlen = strlen(trash_name);
	if (tlen + FILE_TRASHINFO_SUFFIX_LEN > NAME_MAX) {
		errno = ENAMETOOLONG;
		return -1;
	}
	if (resolve_trash_paths(b, base, NULL, info_dir) != 0)
		return -1;
	memcpy(info_name, trash_name, tlen);
	memcpy(info_name + tlen, ".trashinfo", FILE_TRASHINFO_SUFFIX_LEN + 1);
	if (join_path(info_file, sizeof(info_file), info_dir, info_name) != 0)
		return -1;
	return trash_info_parse(info_file, trash_name, out);
}

static int trash_move_one(struct file_browser *b, const char *raw_path,
			  char out_trashed[PATH_MAX], char out_src_parent[PATH_MAX],
			  char out_files_dir[PATH_MAX],
			  char fail_path[PATH_MAX], int *fail_errno)
{
	char canon_src[PATH_MAX], src_parent[PATH_MAX], src_base[NAME_MAX + 1];
	char trash_base[PATH_MAX], trash_files[PATH_MAX], trash_info[PATH_MAX];
	struct stat src_st;
	char *encoded = NULL;
	char date_buf[32];
	time_t now;
	struct tm tm_now;

	if (resolve_entry_path(b, raw_path, canon_src, fail_path, fail_errno) != 0)
		return -1;
	if (lstat(canon_src, &src_st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (split_parent_base(canon_src, src_parent, src_base) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_src);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (ensure_trash_dirs(b, trash_base, trash_files, trash_info, fail_path, fail_errno) != 0)
		return -1;
	if (path_is_same_or_descendant(canon_src, trash_base) ||
	    path_is_same_or_descendant(trash_base, canon_src)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_src);
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}

	now = time(NULL);
	if (!localtime_r(&now, &tm_now) ||
	    strftime(date_buf, sizeof(date_buf), "%Y-%m-%dT%H:%M:%S", &tm_now) == 0)
		copy_str(date_buf, sizeof(date_buf), "1970-01-01T00:00:00");

	encoded = url_encode_path(canon_src);
	if (!encoded) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, canon_src);
		if (fail_errno)
			*fail_errno = ENOMEM;
		return -1;
	}

	for (size_t n = 1; n <= FILE_RENAME_LIMIT; ++n) {
		char cand[NAME_MAX + 1];
		char info_name[NAME_MAX + 1];
		char cand_file[PATH_MAX], cand_info[PATH_MAX];
		size_t clen;
		struct stat tmp_st;
		int fd;
		int skipped = 0;

		if (make_autorename_name(src_base, S_ISDIR(src_st.st_mode) ? 1 : 0,
					 NAME_MAX - FILE_TRASHINFO_SUFFIX_LEN, n, cand) != 0) {
			int err = errno;

			free(encoded);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, canon_src);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		clen = strlen(cand);
		memcpy(info_name, cand, clen);
		memcpy(info_name + clen, ".trashinfo", FILE_TRASHINFO_SUFFIX_LEN + 1);
		if (join_path(cand_file, sizeof(cand_file), trash_files, cand) != 0 ||
		    join_path(cand_info, sizeof(cand_info), trash_info, info_name) != 0) {
			int err = errno;

			free(encoded);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, trash_files);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		if (lstat(cand_file, &tmp_st) == 0)
			continue;
		if (errno != ENOENT) {
			int err = errno;

			free(encoded);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, cand_file);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}

		fd = open(cand_info, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
		if (fd < 0) {
			if (errno == EEXIST)
				continue;
			int err = errno;

			free(encoded);
			if (fail_path)
				copy_str(fail_path, PATH_MAX, cand_info);
			if (fail_errno)
				*fail_errno = err;
			return -1;
		}
		{
			int werr = 0;

			if (write_all(fd, "[Trash Info]\nPath=", 18) != 0 ||
			    write_all(fd, encoded, strlen(encoded)) != 0 ||
			    write_all(fd, "\nDeletionDate=", 14) != 0 ||
			    write_all(fd, date_buf, strlen(date_buf)) != 0 ||
			    write_all(fd, "\n", 1) != 0)
				werr = errno ? errno : EIO;
			if (close(fd) != 0 && !werr)
				werr = errno ? errno : EIO;
			if (werr) {
				unlink(cand_info);
				free(encoded);
				if (fail_path)
					copy_str(fail_path, PATH_MAX, cand_info);
				if (fail_errno)
					*fail_errno = werr;
				return -1;
			}
		}
		if (move_entry_internal(b, canon_src, trash_files, cand, FILE_CONFLICT_SKIP, 0,
					out_trashed, &skipped, NULL, fail_path, fail_errno) != 0) {
			unlink(cand_info);
			free(encoded);
			return -1;
		}
		if (skipped) {
			unlink(cand_info);
			continue;
		}
		free(encoded);
		if (out_src_parent)
			copy_str(out_src_parent, PATH_MAX, src_parent);
		if (out_files_dir)
			copy_str(out_files_dir, PATH_MAX, trash_files);
		return 0;
	}
	free(encoded);
	if (fail_path)
		copy_str(fail_path, PATH_MAX, trash_files);
	if (fail_errno)
		*fail_errno = EEXIST;
	return -1;
}

int file_browser_trash_path(struct file_browser *b, const char *path,
			    struct file_op_result *out)
{
	char trashed[PATH_MAX] = "", src_parent[PATH_MAX] = "", files_dir[PATH_MAX] = "";
	char fail_path[PATH_MAX] = "";
	int fail_errno = 0;

	init_result(out);
	if (trash_move_one(b, path, trashed, src_parent, files_dir, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("移至回收站失败"), fail_path, fail_errno);
		return -1;
	}
	maybe_reload_view(b, src_parent, files_dir, NULL);
	finalize_single_success(b, out, trashed, 0);
	return 0;
}

int file_browser_trash_entry(struct file_browser *b, const char *name,
			     struct file_op_result *out)
{
	char full[PATH_MAX];

	init_result(out);
	if (!b || !b->depth || !valid_entry_name(name)) {
		record_result_error(b, out, L_("移至回收站失败"), name ? name : "", EINVAL);
		return -1;
	}
	if (join_path(full, sizeof(full), b->current_path, name) != 0) {
		record_result_error(b, out, L_("移至回收站失败"), name, errno);
		return -1;
	}
	return file_browser_trash_path(b, full, out);
}

int file_browser_trash_selected(struct file_browser *b, struct file_op_result *out)
{
	char **names = NULL;
	size_t count = 0;
	struct file_op_result agg;
	char last_trashed[PATH_MAX] = "";

	init_result(out);
	memset(&agg, 0, sizeof(agg));
	if (!b || !b->depth) {
		record_result_error(b, out, L_("移至回收站失败"), "", EINVAL);
		return -1;
	}
	if (collect_target_names(b, &names, &count) != 0) {
		record_result_error(b, out, L_("没有可移至回收站的条目"), b->current_path, errno);
		return -1;
	}
	for (size_t i = 0; i < count; ++i) {
		char full[PATH_MAX], trashed[PATH_MAX];
		char fail_path[PATH_MAX] = "";
		int fail_errno = 0;

		if (join_path(full, sizeof(full), b->current_path, names[i]) != 0) {
			record_result_error(b, &agg, L_("移至回收站失败"), names[i], errno);
			continue;
		}
		if (trash_move_one(b, full, trashed, NULL, NULL, fail_path, &fail_errno) == 0) {
			++agg.succeeded;
			copy_str(last_trashed, sizeof(last_trashed), trashed);
		} else {
			record_result_error(b, &agg, L_("移至回收站失败"), fail_path, fail_errno);
		}
	}
	for (size_t i = 0; i < count; ++i)
		free(names[i]);
	free(names);

	(void)reload_dir_ex(b, NULL, b->offset, 1, 0);
	if (!b->count && b->offset)
		sync_page(b, 0);
	if (agg.failed == 0) {
		agg.ok = 1;
		copy_str(agg.path, sizeof(agg.path), last_trashed);
		clear_error(b);
	} else {
		agg.ok = 0;
		set_error(b, L_("移至回收站部分失败"), agg.path, agg.err_no);
	}
	if (out)
		*out = agg;
	return agg.failed == 0 ? 0 : -1;
}

static int trash_restore_one(struct file_browser *b, const char *trash_name,
			     enum file_conflict_policy conflict,
			     char final_dst[PATH_MAX], int *out_skipped,
			     char out_reason[FILE_ERROR_MAX], size_t *out_replaced,
			     char out_files_dir[PATH_MAX], char out_dst_parent[PATH_MAX],
			     char fail_path[PATH_MAX], int *fail_errno)
{
	char base[PATH_MAX], files_dir[PATH_MAX], info_dir[PATH_MAX];
	char trash_file[PATH_MAX], info_file[PATH_MAX];
	char info_name[NAME_MAX + 1];
	char orig_parent[PATH_MAX], canon_orig_parent[PATH_MAX], orig_base[NAME_MAX + 1];
	struct file_trash_info tinfo;
	struct stat st;
	size_t tlen;

	*out_skipped = 0;
	if (!trash_name || !trash_name[0] ||
	    !strcmp(trash_name, ".") || !strcmp(trash_name, "..") ||
	    strchr(trash_name, '/') != NULL) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, trash_name ? trash_name : "");
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	tlen = strlen(trash_name);
	if (tlen + FILE_TRASHINFO_SUFFIX_LEN > NAME_MAX) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, trash_name);
		if (fail_errno)
			*fail_errno = ENAMETOOLONG;
		return -1;
	}
	if (resolve_trash_paths(b, base, files_dir, info_dir) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, "Trash");
		if (fail_errno)
			*fail_errno = errno ? errno : ENOENT;
		return -1;
	}
	memcpy(info_name, trash_name, tlen);
	memcpy(info_name + tlen, ".trashinfo", FILE_TRASHINFO_SUFFIX_LEN + 1);
	if (join_path(trash_file, sizeof(trash_file), files_dir, trash_name) != 0 ||
	    join_path(info_file, sizeof(info_file), info_dir, info_name) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, trash_name);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (file_browser_trash_info(b, trash_name, &tinfo) != 0) {
		/* Named by its place in the trash, not by the bare name. */
		if (fail_path)
			copy_str(fail_path, PATH_MAX, trash_file);
		if (fail_errno)
			*fail_errno = errno ? errno : ENOENT;
		return -1;
	}
	if (lstat(trash_file, &st) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, trash_file);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	if (split_parent_base(tinfo.original_path, orig_parent, orig_base) != 0) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, tinfo.original_path);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	/* The place a record names is only trusted once it lies outside the
	 * trash itself (the trash base, and with it Trash/files and Trash/info)
	 * — the same two-way guard the trash step has. The check runs twice,
	 * on the raw path here, before anything is written, and on the
	 * canonical path below, so that a symlink in the record's parent
	 * cannot sneak the target into the trash once its directory was made. */
	if (path_is_same_or_descendant(base, tinfo.original_path) ||
	    path_is_same_or_descendant(tinfo.original_path, base)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, tinfo.original_path);
		if (fail_errno)
			*fail_errno = EINVAL;
		return -1;
	}
	if (mkdir_p(orig_parent, 0755, fail_path, fail_errno) != 0)
		return -1;
	if (!realpath(orig_parent, canon_orig_parent)) {
		if (fail_path)
			copy_str(fail_path, PATH_MAX, orig_parent);
		if (fail_errno)
			*fail_errno = errno;
		return -1;
	}
	{
		char canon_dst[PATH_MAX];

		if (join_path(canon_dst, sizeof(canon_dst), canon_orig_parent, orig_base) != 0) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, orig_base);
			if (fail_errno)
				*fail_errno = errno;
			return -1;
		}
		if (path_is_same_or_descendant(base, canon_dst) ||
		    path_is_same_or_descendant(canon_dst, base)) {
			if (fail_path)
				copy_str(fail_path, PATH_MAX, canon_dst);
			if (fail_errno)
				*fail_errno = EINVAL;
			return -1;
		}
	}
	{
		struct merge_stats stats;

		memset(&stats, 0, sizeof(stats));
		if (move_entry_internal(b, trash_file, canon_orig_parent, orig_base, conflict, 0,
					final_dst, out_skipped, &stats, fail_path, fail_errno) != 0) {
			/* The entry that held the place could not be put back
			 * from the Trash: said along with the failure. */
			if (out_reason && stats.old_in_trash)
				copy_str(out_reason, FILE_ERROR_MAX, L_("原来的项目在回收站里。"));
			return -1;
		}
		/* The why of a spared pair (a file restored onto a folder)
		   rides along for the window to show, and a replace (the old
		   occupant went to the Trash) is counted. */
		if (out_reason)
			copy_str(out_reason, FILE_ERROR_MAX, stats.reason);
		if (out_replaced)
			*out_replaced = stats.replaced;
	}
	if (!*out_skipped)
		(void)unlink(info_file);
	if (out_files_dir) {
		char canon_files[PATH_MAX];

		copy_str(out_files_dir, PATH_MAX,
			 realpath(files_dir, canon_files) ? canon_files : files_dir);
	}
	if (out_dst_parent)
		copy_str(out_dst_parent, PATH_MAX, canon_orig_parent);
	return 0;
}

int file_browser_restore_entry(struct file_browser *b, const char *trash_name,
			       enum file_conflict_policy conflict, struct file_op_result *out)
{
	char final_dst[PATH_MAX] = "", files_dir[PATH_MAX] = "", dst_parent[PATH_MAX] = "";
	char reason[FILE_ERROR_MAX] = "";
	char fail_path[PATH_MAX] = "";
	size_t replaced = 0;
	int fail_errno = 0, skipped = 0;

	init_result(out);
	if (trash_restore_one(b, trash_name, conflict, final_dst, &skipped,
			      reason, &replaced, files_dir, dst_parent, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("从回收站还原失败"), fail_path, fail_errno);
		if (reason[0])
			append_note(out, reason);
		return -1;
	}
	maybe_reload_view(b, files_dir, dst_parent, NULL);
	finalize_single_success(b, out, final_dst, skipped);
	if (out && replaced)
		out->replaced = replaced;
	if (out && reason[0])
		copy_str(out->message, sizeof(out->message), reason);
	return 0;
}

int file_browser_restore_selected(struct file_browser *b, enum file_conflict_policy conflict,
				  struct file_op_result *out)
{
	char **names = NULL;
	size_t count = 0;
	struct file_op_result agg;
	char last_dst[PATH_MAX] = "";
	char replaced_line[FILE_ERROR_MAX] = "";

	init_result(out);
	memset(&agg, 0, sizeof(agg));
	if (!b || !b->depth || !is_at_trash_root(b)) {
		record_result_error(b, out, L_("仅可在回收站根目录执行还原"),
				    b ? b->current_path : "", EINVAL);
		return -1;
	}
	if (collect_target_names(b, &names, &count) != 0) {
		record_result_error(b, out, L_("没有可还原的回收站条目"), b->current_path, errno);
		return -1;
	}
	for (size_t i = 0; i < count; ++i) {
		char final_dst[PATH_MAX] = "", fail_path[PATH_MAX] = "";
		char reason[FILE_ERROR_MAX] = "";
		size_t replaced_i = 0;
		int fail_errno = 0, skipped = 0;

		if (trash_restore_one(b, names[i], conflict, final_dst, &skipped,
				      reason, &replaced_i, NULL, NULL, fail_path, &fail_errno) == 0) {
			if (skipped)
				++agg.skipped;
			else
				++agg.succeeded;
			/* The why of a spared pair goes along, the first one
			 * winning, the way the engine reports its failures; the
			 * line of the first entry that replaced what was in its
			 * way goes along after it. */
			if (replaced_i) {
				if (!replaced_line[0])
					copy_str(replaced_line, sizeof(replaced_line), reason);
			} else if (!agg.message[0] && reason[0]) {
				copy_str(agg.message, sizeof(agg.message), reason);
			}
			agg.replaced += replaced_i;
			copy_str(last_dst, sizeof(last_dst), final_dst);
		} else {
			record_result_error(b, &agg, L_("从回收站还原失败"), fail_path, fail_errno);
			if (reason[0])
				append_note(&agg, reason);
		}
	}
	if (replaced_line[0])
		append_text(agg.message, sizeof(agg.message), "%s", replaced_line);
	for (size_t i = 0; i < count; ++i)
		free(names[i]);
	free(names);

	(void)reload_dir_ex(b, NULL, b->offset, 1, 0);
	if (!b->count && b->offset)
		sync_page(b, 0);
	if (agg.failed == 0) {
		agg.ok = 1;
		copy_str(agg.path, sizeof(agg.path), last_dst);
		clear_error(b);
	} else {
		agg.ok = 0;
		set_error(b, L_("还原部分失败"), agg.path, agg.err_no);
	}
	if (out)
		*out = agg;
	return agg.failed == 0 ? 0 : -1;
}

int file_browser_restore_conflict(const struct file_browser *b, const char *trash_name)
{
	struct file_trash_info info;
	char parent[PATH_MAX], canon_parent[PATH_MAX], base[NAME_MAX + 1], path[PATH_MAX];
	struct stat st;

	/* The two ways this can fail are told apart by errno: EINVAL says the
	 * entry's record is broken, any other errno says the record was
	 * readable but its place could not be examined. The path examined is
	 * the canonical one a restore would really write to, so what the
	 * caller asks about is what would be replaced. */
	if (!b || !trash_name || !trash_name[0]) {
		errno = EINVAL;
		return -1;
	}
	if (file_browser_trash_info(b, trash_name, &info) != 0)
		return -1;
	if (split_parent_base(info.original_path, parent, base) != 0)
		return -1;
	if (!realpath(parent, canon_parent)) {
		if (errno == ENOENT)
			return 0;	/* the original directory is gone: nothing to meet */
		return -1;
	}
	if (join_path(path, sizeof(path), canon_parent, base) != 0)
		return -1;
	if (lstat(path, &st) != 0)
		return errno == ENOENT ? 0 : -1;
	return 1;
}

static void cleanup_matching_trashinfo(const struct file_browser *b, const char *canon_deleted)
{
	char files_dir[PATH_MAX], info_dir[PATH_MAX];
	char canon_files[PATH_MAX], parent[PATH_MAX], base[NAME_MAX + 1];
	char info_name[NAME_MAX + 1], info_path[PATH_MAX];
	size_t blen;

	if (resolve_trash_paths(b, NULL, files_dir, info_dir) != 0)
		return;
	if (!realpath(files_dir, canon_files))
		return;
	if (split_parent_base(canon_deleted, parent, base) != 0)
		return;
	if (strcmp(parent, canon_files) != 0)
		return;
	blen = strlen(base);
	if (blen + FILE_TRASHINFO_SUFFIX_LEN > NAME_MAX)
		return;
	memcpy(info_name, base, blen);
	memcpy(info_name + blen, ".trashinfo", FILE_TRASHINFO_SUFFIX_LEN + 1);
	if (join_path(info_path, sizeof(info_path), info_dir, info_name) == 0)
		(void)unlink(info_path);
}

int file_browser_delete_path(struct file_browser *b, const char *path,
			     struct file_op_result *out)
{
	char canon_path[PATH_MAX], parent[PATH_MAX], base[NAME_MAX + 1];
	char fail_path[PATH_MAX] = "";
	int fail_errno = 0;

	init_result(out);
	if (!path || !path[0] || !strcmp(path, "/")) {
		record_result_error(b, out, L_("永久删除失败"), path ? path : "", EINVAL);
		return -1;
	}
	if (resolve_entry_path(b, path, canon_path, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("永久删除失败"), fail_path, fail_errno);
		return -1;
	}
	if (strcmp(canon_path, "/") == 0) {
		record_result_error(b, out, L_("禁止删除根目录"), canon_path, EINVAL);
		return -1;
	}
	parent[0] = '\0';
	(void)split_parent_base(canon_path, parent, base);
	if (remove_tree_depth(canon_path, 0, fail_path, &fail_errno) != 0) {
		record_result_error(b, out, L_("永久删除失败"), fail_path, fail_errno);
		return -1;
	}
	cleanup_matching_trashinfo(b, canon_path);
	maybe_reload_view(b, parent, NULL, NULL);
	finalize_single_success(b, out, canon_path, 0);
	return 0;
}

int file_browser_delete_entry(struct file_browser *b, const char *name,
			      struct file_op_result *out)
{
	char full[PATH_MAX];

	init_result(out);
	if (!b || !b->depth || !valid_entry_name(name)) {
		record_result_error(b, out, L_("永久删除失败"), name ? name : "", EINVAL);
		return -1;
	}
	if (join_path(full, sizeof(full), b->current_path, name) != 0) {
		record_result_error(b, out, L_("永久删除失败"), name, errno);
		return -1;
	}
	return file_browser_delete_path(b, full, out);
}

int file_browser_delete_selected(struct file_browser *b, struct file_op_result *out)
{
	char **names = NULL;
	size_t count = 0;
	struct file_op_result agg;
	char last_deleted[PATH_MAX] = "";

	init_result(out);
	memset(&agg, 0, sizeof(agg));
	if (!b || !b->depth) {
		record_result_error(b, out, L_("永久删除失败"), "", EINVAL);
		return -1;
	}
	if (collect_target_names(b, &names, &count) != 0) {
		record_result_error(b, out, L_("没有可永久删除的条目"), b->current_path, errno);
		return -1;
	}
	for (size_t i = 0; i < count; ++i) {
		char full[PATH_MAX], canon[PATH_MAX], fail_path[PATH_MAX] = "";
		int fail_errno = 0;

		if (join_path(full, sizeof(full), b->current_path, names[i]) != 0) {
			record_result_error(b, &agg, L_("永久删除失败"), names[i], errno);
			continue;
		}
		if (resolve_entry_path(b, full, canon, fail_path, &fail_errno) != 0) {
			record_result_error(b, &agg, L_("永久删除失败"), fail_path, fail_errno);
			continue;
		}
		if (remove_tree_depth(canon, 0, fail_path, &fail_errno) == 0) {
			cleanup_matching_trashinfo(b, canon);
			++agg.succeeded;
			copy_str(last_deleted, sizeof(last_deleted), canon);
		} else {
			record_result_error(b, &agg, L_("永久删除失败"), fail_path, fail_errno);
		}
	}
	for (size_t i = 0; i < count; ++i)
		free(names[i]);
	free(names);

	(void)reload_dir_ex(b, NULL, b->offset, 1, 0);
	if (!b->count && b->offset)
		sync_page(b, 0);
	if (agg.failed == 0) {
		agg.ok = 1;
		copy_str(agg.path, sizeof(agg.path), last_deleted);
		clear_error(b);
	} else {
		agg.ok = 0;
		set_error(b, L_("永久删除部分失败"), agg.path, agg.err_no);
	}
	if (out)
		*out = agg;
	return agg.failed == 0 ? 0 : -1;
}

/* Removing entries while the directory is being listed can miss some (a
 * readdir stream is allowed to skip entries whose names have gone), so the
 * directory is swept again and again until one sweep takes nothing. A sweep
 * that met a failure ends the work, and sweeps that keep finding entries are
 * given up after a bound and reported, so an unemptied directory is never
 * announced as emptied. */
#define FILE_EMPTY_SWEEPS 256

static void empty_dir_contents(struct file_browser *b, const char *dir_path,
			       int count_items, struct file_op_result *agg)
{
	for (int sweep = 0; sweep < FILE_EMPTY_SWEEPS; ++sweep) {
		DIR *dir = opendir(dir_path);
		int removed = 0, failed = 0;

		if (!dir) {
			if (errno != ENOENT)
				record_result_error(b, agg, L_("清空回收站失败"), dir_path, errno);
			return;
		}
		for (;;) {
			struct dirent *de;
			char child[PATH_MAX], fail_path[PATH_MAX] = "";
			int fail_errno = 0;

			errno = 0;
			de = readdir(dir);
			if (!de) {
				if (errno) {
					failed = 1;
					record_result_error(b, agg, L_("清空回收站失败"), dir_path, errno);
				}
				break;
			}
			if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
				continue;
			if (join_path(child, sizeof(child), dir_path, de->d_name) != 0) {
				failed = 1;
				record_result_error(b, agg, L_("清空回收站失败"), dir_path, errno);
				continue;
			}
			if (remove_tree_depth(child, 0, fail_path, &fail_errno) == 0) {
				removed = 1;
				if (count_items)
					++agg->succeeded;
			} else {
				failed = 1;
				record_result_error(b, agg, L_("清空回收站失败"), fail_path, fail_errno);
			}
		}
		closedir(dir);
		if (failed || !removed)
			return;
	}
	/* Still finding entries after FILE_EMPTY_SWEEPS sweeps: say so rather
	 * than claim an emptying that did not happen. */
	record_result_error(b, agg, L_("清空回收站失败"), dir_path, EIO);
}

int file_browser_empty_trash(struct file_browser *b, struct file_op_result *out)
{
	char files_dir[PATH_MAX], info_dir[PATH_MAX];
	struct file_op_result agg;

	init_result(out);
	memset(&agg, 0, sizeof(agg));
	if (resolve_trash_paths(b, NULL, files_dir, info_dir) != 0) {
		record_result_error(b, out, L_("定位回收站失败"), "Trash", errno ? errno : ENOENT);
		return -1;
	}
	empty_dir_contents(b, files_dir, 1, &agg);
	empty_dir_contents(b, info_dir, 0, &agg);
	if (b && b->in_trash) {
		char canon_files[PATH_MAX];

		if (realpath(files_dir, canon_files))
			(void)open_canonical_dir(b, canon_files, 1, NULL, 0);
	}
	if (agg.failed == 0) {
		agg.ok = 1;
		copy_str(agg.path, sizeof(agg.path), files_dir);
		clear_error(b);
	} else {
		agg.ok = 0;
		set_error(b, L_("清空回收站部分失败"), agg.path, agg.err_no);
	}
	if (out)
		*out = agg;
	return agg.failed == 0 ? 0 : -1;
}

/* -------------------------------------------------------------------------
 * Error inspection getters
 * ------------------------------------------------------------------------- */

int file_browser_last_errno(const struct file_browser *b)
{
	return b ? b->last_errno : 0;
}

const char *file_browser_last_error(const struct file_browser *b)
{
	return b ? b->last_error : "";
}

const char *file_browser_last_error_path(const struct file_browser *b)
{
	return b ? b->last_error_path : "";
}

/* -------------------------------------------------------------------------
 * Eject results: the helper answers with a code, the desktop has the words
 * -------------------------------------------------------------------------
 * aik-automount runs as root (the mount unit, and eject as setuid-root), so
 * the language setting it could read is root's, not the user's. It never
 * answers with a sentence: stdout is one stable ASCII code
 * (AM_RESULT_CODES_EJECT in user/services/automount/aik_automount.h) and its
 * stderr is a log for the journal. The sentence the user reads is picked
 * here, through L_(), so it follows the desktop's language switch. The set of
 * codes below (16, one line each) is kept equal to the helper's table by
 * user/services/automount/tests/test_wiring.sh; every sentence is registered
 * in build/i18n/strings/am1-media-eject.tsv.
 *
 * One sentence splits by the kind of device: for code OK the helper (and the
 * desktop) tell a disc drive "take the disc out", not "unplug the device" —
 * a tray has nothing to unplug. file_eject_result_text_for() picks that one;
 * the caller knows the kind from the device it ejected. */

const char *file_eject_result_text(const char *code)
{
	if (!code)
		return L_("弹出失败。");
	if (strcmp(code, "OK") == 0)
		return L_("已安全弹出，可拔出设备。");
	if (strcmp(code, "E_BUSY") == 0)
		return L_("设备正在使用，请先关闭其中打开的文件再弹出。");
	if (strcmp(code, "E_UID_MISMATCH") == 0)
		return L_("这个设备不是为当前席位挂载的，不能弹出。");
	if (strcmp(code, "E_USAGE") == 0)
		return L_("弹出参数无效。");
	if (strcmp(code, "E_NOT_SETUID") == 0)
		return L_("弹出组件没有按管理员权限安装，请联系管理员。");
	if (strcmp(code, "E_REGISTRY") == 0)
		return L_("可移动介质注册表不可用，没有弹出。");
	if (strcmp(code, "E_NO_RECORD") == 0)
		return L_("这不是本系统自动挂载的设备，不能弹出。");
	if (strcmp(code, "E_MEDIA_DIR") == 0)
		return L_("打不开介质目录，没有弹出。");
	if (strcmp(code, "E_NO_MOUNTPOINT") == 0)
		return L_("挂载点已经不在，注册记录已清理。");
	if (strcmp(code, "E_NOT_DIR") == 0)
		return L_("挂载点不是文件夹，已拒绝弹出。");
	if (strcmp(code, "E_DEVICE_MISMATCH") == 0)
		return L_("挂在该位置的不是登记的设备，已拒绝弹出。");
	if (strcmp(code, "E_NOT_MOUNTED") == 0)
		return L_("设备已经不在挂载状态，无需弹出。");
	if (strcmp(code, "E_UMOUNT_FAILED") == 0)
		return L_("卸载失败，设备仍在挂载状态。");
	if (strcmp(code, "E_DIR_STUCK") == 0)
		return L_("设备已卸载，但挂载点文件夹没有删掉。");
	if (strcmp(code, "E_IDENTITY_CHANGED") == 0)
		return L_("设备已卸载；挂载点文件夹已被更换，原样保留。");
	if (strcmp(code, "E_INTERNAL") == 0)
		return L_("弹出失败。");
	return L_("弹出失败。");
}

const char *file_eject_result_text_for(const char *code, int optical)
{
	/* A disc drive takes the disc out; nothing to unplug. Every other
	 * outcome (and every non-optical device) reads exactly like the
	 * table above. */
	if (optical && code && strcmp(code, "OK") == 0)
		return L_("已安全弹出，可以取出光盘了。");
	return file_eject_result_text(code);
}
