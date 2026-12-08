/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_FILE_BROWSER_H
#define AIK_DESKTOP_FILE_BROWSER_H

#include <limits.h>
#include <stddef.h>
#include <sys/stat.h>

#ifndef NAME_MAX
#define NAME_MAX 255
#endif
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

enum {
	FILE_PAGE = 8,
	FILE_DEPTH = 24,
	FILE_SEARCH_MAX = 256,
	FILE_ERROR_MAX = 512,
	FILE_HISTORY_MAX = 64,
};

enum file_place {
	FILE_PLACE_HOME = 0,
	FILE_PLACE_DOWNLOADS,
	FILE_PLACE_PICTURES,
	FILE_PLACE_DEVICES,
	FILE_PLACE_TRASH,
	FILE_PLACE_COUNT
};

enum file_sort_field {
	FILE_SORT_NAME = 0,
	FILE_SORT_SIZE,
	FILE_SORT_MTIME,
};

enum file_conflict_policy {
	FILE_CONFLICT_OVERWRITE = 0,
	FILE_CONFLICT_SKIP,
	FILE_CONFLICT_AUTORENAME,
};

enum file_clipboard_op {
	FILE_CLIPBOARD_NONE = 0,
	FILE_CLIPBOARD_COPY,
	FILE_CLIPBOARD_CUT,
};

struct file_entry {
	char name[NAME_MAX + 1];
	struct stat info;
	int selected;
};

struct file_place_info {
	enum file_place id;
	char label[64];
	char path[PATH_MAX];
	int available;
};

struct file_trash_info {
	char trash_name[NAME_MAX + 1];
	char original_path[PATH_MAX];
	char deletion_date[32];
};

struct file_op_result {
	int ok;
	int err_no;
	size_t succeeded;
	size_t skipped;
	size_t failed;
	char path[PATH_MAX];
	char message[FILE_ERROR_MAX];
};

struct file_browser {
	int levels[FILE_DEPTH];
	size_t offsets[FILE_DEPTH];
	char folder[FILE_DEPTH][NAME_MAX + 1];
	size_t depth, offset, count, selected;
	int more, error, details;
	struct file_entry rows[FILE_PAGE];

	char home_path[PATH_MAX];
	char root_path[PATH_MAX];
	char current_path[PATH_MAX];
	int active_place;
	int in_trash;

	char search[FILE_SEARCH_MAX];
	enum file_sort_field sort_field;
	int sort_desc;
	int dirs_first;
	int show_hidden;

	struct file_entry *all_entries;
	size_t all_count, all_cap;
	struct file_entry *entries;
	size_t total_count, entries_cap;

	size_t selected_count;
	size_t select_anchor;
	int has_anchor;

	char **history;
	size_t history_count, history_cap, history_pos;

	char **clipboard;
	size_t clipboard_count, clipboard_cap;
	enum file_clipboard_op clipboard_op;

	int last_errno;
	char last_error_path[PATH_MAX];
	char last_error[FILE_ERROR_MAX];
};

/* Core lifecycle and legacy keyboard/breadcrumb API */
int file_browser_open(struct file_browser *, const char *root);
void file_browser_close(struct file_browser *);
void file_browser_level(struct file_browser *, size_t level);
void file_browser_key(struct file_browser *, int key);

/* Sidebar places and path/history navigation */
int file_browser_place_info(const struct file_browser *, enum file_place place,
			    struct file_place_info *out);
void file_browser_list_places(const struct file_browser *,
			      struct file_place_info out[FILE_PLACE_COUNT]);
int file_browser_goto_place(struct file_browser *, enum file_place place);
int file_browser_navigate(struct file_browser *, const char *path);
int file_browser_refresh(struct file_browser *);
int file_browser_can_up(const struct file_browser *);
int file_browser_up(struct file_browser *);
int file_browser_can_back(const struct file_browser *);
int file_browser_back(struct file_browser *);
int file_browser_can_forward(const struct file_browser *);
int file_browser_forward(struct file_browser *);
const char *file_browser_path(const struct file_browser *);
int file_browser_open_entry(struct file_browser *, size_t index);

/* Search, sorting, hidden toggle and full-list access */
int file_browser_set_search(struct file_browser *, const char *query);
const char *file_browser_search(const struct file_browser *);
void file_browser_set_sort(struct file_browser *, enum file_sort_field field,
			   int descending, int dirs_first);
int file_browser_set_show_hidden(struct file_browser *, int show_hidden);
size_t file_browser_total(const struct file_browser *);
const struct file_entry *file_browser_entry(const struct file_browser *, size_t index);

/* Multi-selection (single, toggle, range, invert, all, clear) */
int file_browser_select_single(struct file_browser *, size_t index);
int file_browser_select_toggle(struct file_browser *, size_t index);
int file_browser_select_range(struct file_browser *, size_t from, size_t to);
int file_browser_select_to(struct file_browser *, size_t index);
void file_browser_select_all(struct file_browser *);
void file_browser_select_invert(struct file_browser *);
void file_browser_select_clear(struct file_browser *);
int file_browser_is_selected(const struct file_browser *, size_t index);
size_t file_browser_selected_count(const struct file_browser *);
size_t file_browser_get_selected(const struct file_browser *, size_t *indices, size_t capacity);

/* Real file operations with conflict policies */
int file_browser_mkdir(struct file_browser *, const char *name,
		       enum file_conflict_policy conflict, struct file_op_result *out);
int file_browser_rename(struct file_browser *, const char *old_name, const char *new_name,
			enum file_conflict_policy conflict, struct file_op_result *out);
int file_browser_copy_path(struct file_browser *, const char *src_path, const char *dst_dir,
			   enum file_conflict_policy conflict, struct file_op_result *out);
int file_browser_move_path(struct file_browser *, const char *src_path, const char *dst_dir,
			   enum file_conflict_policy conflict, struct file_op_result *out);

/* Clipboard (copy / cut / paste for selected items) */
int file_browser_clipboard_copy(struct file_browser *);
int file_browser_clipboard_cut(struct file_browser *);
void file_browser_clipboard_clear(struct file_browser *);
int file_browser_clipboard_paste(struct file_browser *, enum file_conflict_policy conflict,
				 struct file_op_result *out);
size_t file_browser_clipboard_count(const struct file_browser *);
enum file_clipboard_op file_browser_clipboard_op(const struct file_browser *);

/* freedesktop.org Trash 1.0 (trash, inspect, restore, permanent delete, empty) */
int file_browser_trash_dir(const struct file_browser *, char files_dir[PATH_MAX],
			   char info_dir[PATH_MAX]);
int file_browser_trash_info(const struct file_browser *, const char *trash_name,
			    struct file_trash_info *out);
int file_browser_trash_path(struct file_browser *, const char *path,
			    struct file_op_result *out);
int file_browser_trash_entry(struct file_browser *, const char *name,
			     struct file_op_result *out);
int file_browser_trash_selected(struct file_browser *, struct file_op_result *out);
int file_browser_restore_entry(struct file_browser *, const char *trash_name,
			       enum file_conflict_policy conflict, struct file_op_result *out);
int file_browser_restore_selected(struct file_browser *, enum file_conflict_policy conflict,
				  struct file_op_result *out);
int file_browser_delete_path(struct file_browser *, const char *path,
			     struct file_op_result *out);
int file_browser_delete_entry(struct file_browser *, const char *name,
			      struct file_op_result *out);
int file_browser_delete_selected(struct file_browser *, struct file_op_result *out);
int file_browser_empty_trash(struct file_browser *, struct file_op_result *out);

/* Detailed error reporting */
int file_browser_last_errno(const struct file_browser *);
const char *file_browser_last_error(const struct file_browser *);
const char *file_browser_last_error_path(const struct file_browser *);

#endif
