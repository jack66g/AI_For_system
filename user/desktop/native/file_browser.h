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
	FILE_SUFFIX_MAX = 256,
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
	/* A move: a folder meeting a same-name folder merges, entry by entry,
	 * instead of replacing it whole. A same-name file met on the way stops
	 * the run with file_op_result.needs_decision set, so the window can
	 * ask and repeat the move with the answer (file_browser_clipboard_paste_merge
	 * keeps merging folders, the answer decides the files). */
	FILE_CONFLICT_MERGE,
	/* 「替换」 as the merge question's second answer: the old entry at the
	 * destination goes into the Trash whole (recorded, restorable) and the
	 * new one takes its name -- never a pour into a same-name folder. For
	 * plain pairs it says what 替换 has always said; only a folder meeting
	 * a same-name folder tells it apart from FILE_CONFLICT_OVERWRITE. The
	 * four values above keep their order: the window maps dialog buttons
	 * to them by number. */
	FILE_CONFLICT_REPLACE,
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
	/* A move with FILE_CONFLICT_MERGE stopped in front of a same-name file
	 * whose fate nobody has decided: the run failed without a loss, `path`
	 * names the entry it stopped at, `succeeded` and `skipped` count what
	 * was already moved out of the way, and `remaining` the entries still
	 * waiting in the source folder. The window asks, then repeats the move
	 * with the answer. `message` says in one line what the question is
	 * about (which name is taken where, and whether what waits there is a
	 * folder), and `ask_dst_is_dir` tells it plainly: 1 when the entry
	 * sitting at the destination is a folder, so the window asks without
	 * the 替换 answer — a file never replaces a folder. `ask_failed`
	 * counts the entries that failed outright before the run stopped, and
	 * `ask_fail_path` names the first of them, so the window can say what
	 * did not move even while it asks about the next. */
	int needs_decision;
	int ask_dst_is_dir;
	size_t remaining;
	size_t ask_failed;
	char ask_fail_path[PATH_MAX];
	/* 「替换 / 覆盖」不再毁掉旧项：旧项带着记录进回收站（可「还原」）。
	 * replaced 计这次操作里有几个条目是替换着到位的：条目自己顶替了目的
	 * 地的一项，那一项进了回收站。文件夹合并（游走）里面被替换的同名项
	 * 目不在这里计，message 里带着数目（「有 N 个同名项目被替换，原来的
	 * 项目在回收站里。」）。旧项进不了回收站的那一对按跳过计，message
	 * 说明原因；替换后新项落名失败则旧项放回原地，该条目按失败计（放
	 * 不回去时 message 里带一句「原来的项目在回收站里。」）。 */
	size_t replaced;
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
	/* A copy paste that stopped for a merge question remembers the entry
	 * the question is about: its continuation (paste_merge) starts there,
	 * the entries before it having been copied by the stopped pass. */
	size_t clipboard_ask_index;
	int clipboard_ask_pending;

	int last_errno;
	char last_error_path[PATH_MAX];
	char last_error[FILE_ERROR_MAX];

	char name_suffixes[FILE_SUFFIX_MAX];	/* NUL-separated ".jpg"-style suffixes; an empty first byte lets every name pass */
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
/* Keep every directory and only the files whose name ends with one of the
 * comma-separated suffixes (".jpg,.png"); NULL or "" lifts the filter. */
int file_browser_set_suffixes(struct file_browser *, const char *suffixes);

/* Multi-selection (single, toggle, range, invert, all, clear) */
int file_browser_select_single(struct file_browser *, size_t index);
int file_browser_select_toggle(struct file_browser *, size_t index);
int file_browser_select_range(struct file_browser *, size_t from, size_t to);
/* Ctrl+Shift+click: the range from the anchor to `index` joins the selection
 * and whatever was selected stays selected. The anchor does not move, so the
 * next Ctrl+Shift+click extends from it again. Without an anchor it is the
 * plain Shift range. */
int file_browser_select_range_add(struct file_browser *, size_t index);
int file_browser_select_to(struct file_browser *, size_t index);
void file_browser_select_all(struct file_browser *);
void file_browser_select_invert(struct file_browser *);
void file_browser_select_clear(struct file_browser *);
int file_browser_is_selected(const struct file_browser *, size_t index);
size_t file_browser_selected_count(const struct file_browser *);
size_t file_browser_get_selected(const struct file_browser *, size_t *indices, size_t capacity);
/* Move the keyboard focus to an entry without touching the selection. */
int file_browser_focus(struct file_browser *, size_t index);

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
/* The continuation of a paste whose folders merge (the answer to the
 * 合并/替换/取消 question): same-name folders merge entry by entry whatever
 * `file_conflict` is, and `file_conflict` decides the same-name files met on
 * the way, or asks for the first one when it is FILE_CONFLICT_MERGE again. */
int file_browser_clipboard_paste_merge(struct file_browser *, enum file_conflict_policy file_conflict,
				       struct file_op_result *out);
size_t file_browser_clipboard_count(const struct file_browser *);
enum file_clipboard_op file_browser_clipboard_op(const struct file_browser *);

/* freedesktop.org Trash 1.0 (trash, inspect, restore, permanent delete, empty) */
int file_browser_trash_dir(const struct file_browser *, char files_dir[PATH_MAX],
			   char info_dir[PATH_MAX]);
/* Entries in the trash, 0 when there is none. */
size_t file_browser_trash_count(const struct file_browser *);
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

/* Queries the Files window asks before an operation: whether a name is taken
 * in the open directory (1 or 0, -1 when it cannot tell); how many clipboard
 * entries would meet an existing name where they are pasted, and the first of
 * those names; whether the place a trashed entry came from is taken again
 * (1 taken, 0 free, -1 when it cannot be told - and the two ways to fail are
 * told apart by errno: EINVAL says the entry's record is broken, any other
 * errno says the record was readable but its place could not be examined).
 * The path asked about is the canonical one a restore would really write to. */
int file_browser_name_exists(const struct file_browser *, const char *name);
/* Whether the name in the open directory is taken by a folder (1), by
 * something else or by nothing (0), and -1 when it cannot be told. */
int file_browser_name_is_dir(const struct file_browser *, const char *name);
size_t file_browser_paste_conflicts(const struct file_browser *, char first[NAME_MAX + 1]);
/* How many clipboard entries would land on a same-name folder (0 when none
 * would — a file never asks it). This is the count of folder pairs alone: an
 * entry meeting a plain file or another kind of entry is the file question
 * the merge asks on its way, and is not counted here. A move and a copy both
 * ask 合并 / 替换 / 取消 in front of such a pair. The first such folder's
 * name is copied out. */
size_t file_browser_paste_folder_conflict(const struct file_browser *, char first[NAME_MAX + 1]);
/* Whether a COPIED folder on the clipboard would land on a same-name folder
 * of the open directory (1) or not (0): for a copy, 替换 pours the folder
 * into the folder already there, replacing the same-name entries inside it
 * one by one, instead of swapping the old folder out whole the way a move
 * does. An entry pasted where it already lies is no such pair. */
int file_browser_paste_pours_folder(const struct file_browser *);
/* How many clipboard entries would meet a same-name FOLDER with a plain file
 * of their own — the pairs a file can never win, and the ones the window asks
 * about without a 替换 answer. When this is every conflict of the paste, the
 * question says so; a mix keeps the plain question and the engine's rule
 * guards the pairs. The first such entry's name is copied out. */
size_t file_browser_paste_file_on_folder_conflicts(const struct file_browser *,
						   char first[NAME_MAX + 1]);
int file_browser_restore_conflict(const struct file_browser *, const char *trash_name);
/* Whether restoring `trash_name` would put a plain file where a folder sits
 * now (1 — the pair a file can never win, and the question asks without
 * 替换), 0 when it would not, and -1 when it cannot be told. */
int file_browser_restore_file_on_folder(const struct file_browser *, const char *trash_name);

/* The removable devices of the sidebar. `label` is the mount point's own
 * last name - the purified volume label the helper mounted by - and is what
 * the sidebar shows; `path` is where the device hangs, `fstype` the kind of
 * filesystem it carries, `readonly` whether it is mounted read-only (an
 * optical disc, or a medium the configuration holds read-only). */
struct file_device_info {
	char label[NAME_MAX + 1];
	char path[PATH_MAX];
	char fstype[16];
	int readonly;
};

/* The removable devices mounted one level under /media, from the kernel's
 * mount table (/proc/self/mountinfo). The helper's registry is root's own
 * record and the window - running as the seat user - reads nothing of it:
 * the mount table is the one source both the user can see and the window
 * may trust. The devices are sorted by their mount point's name, whatever
 * order the kernel lists the mounts in. Returns how many devices were
 * found; `out` (when not NULL) holds at most `cap` of them, so the window
 * can ask with a NULL to size a table of its own. */
size_t file_browser_device_list(struct file_device_info out[], size_t cap);
/* The same list out of the text of a mount table - the lines of
 * /proc/self/mountinfo, each read as
 * `id parent major:minor root mountpoint options... - fstype source opts...`.
 * The \040-style octal escapes of a mount point's name are decoded, so a
 * volume labelled with a space shows as the name the user knows. A mount
 * point deeper than one level under /media, or outside it, is not a device
 * of the sidebar. */
size_t file_browser_device_list_from(const char *mountinfo,
				     struct file_device_info out[], size_t cap);

/* Whether the open directory takes the user's writes (1) or not (0): a
 * folder of root's own (/media is) and a read-only medium say no. The
 * window keeps the tools that would write into the open folder out of the
 * user's way where this says no. */
int file_browser_dir_writable(const struct file_browser *b);

/* The sentence for one result of the eject helper (aik-automount), in the
 * language of the desktop. The helper runs as root and answers its caller
 * with one stable ASCII code on stdout - never a sentence - because the
 * language setting it can read is root's, not the user's; the words the user
 * reads are chosen here, through L_(). `code` is the helper's code ("OK",
 * "E_BUSY", ...). A code that is not known, an empty string and NULL all get
 * the plain "eject failed" sentence, so a newer helper never shows a raw
 * code. The call into the helper is the Files window's (files_ui.c). */
const char *file_eject_result_text(const char *code);

/* The same sentences, but for code "OK" the kind of device decides the
 * words: an optical drive (a tray) takes the disc out - "可以取出光盘了" -
 * while anything else says the device can be unplugged. optical != 0 picks
 * the disc sentence for "OK" only; every other code, and every sentence on
 * optical == 0, is exactly file_eject_result_text(code). */
const char *file_eject_result_text_for(const char *code, int optical);

/* Detailed error reporting */
int file_browser_last_errno(const struct file_browser *);
const char *file_browser_last_error(const struct file_browser *);
const char *file_browser_last_error_path(const struct file_browser *);

#endif
