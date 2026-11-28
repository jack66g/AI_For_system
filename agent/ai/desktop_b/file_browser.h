/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_FILE_BROWSER_H
#define AIK_DESKTOP_FILE_BROWSER_H

#include <limits.h>
#include <stddef.h>
#include <sys/stat.h>

enum { FILE_PAGE = 8, FILE_DEPTH = 24 };

struct file_entry {
	char name[NAME_MAX + 1];
	struct stat info;
};

struct file_browser {
	int levels[FILE_DEPTH];
	size_t offsets[FILE_DEPTH];
	char folder[FILE_DEPTH][NAME_MAX + 1];
	size_t depth, offset, count, selected;
	int more, error, details;
	struct file_entry rows[FILE_PAGE];
};

int file_browser_open(struct file_browser *, const char *root);
void file_browser_close(struct file_browser *);
void file_browser_level(struct file_browser *, size_t level);
void file_browser_key(struct file_browser *, int key);
#endif
