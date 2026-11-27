/* SPDX-License-Identifier: GPL-2.0 */
#define _XOPEN_SOURCE 700
#include "file_browser.h"
#include "canvas_layout.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int load_page(struct file_browser *b, size_t offset)
{
	size_t seen = 0, count = 0;
	int dir = openat(b->levels[b->depth - 1], ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	int more = 0, error = 0;
	struct file_entry rows[FILE_PAGE];
	DIR *list;

	if (dir < 0)
		return -1;
	list = fdopendir(dir);
	if (!list) {
		close(dir);
		return -1;
	}
	for (;;) {
		struct stat st;
		struct dirent *entry;

		errno = 0;
		entry = readdir(list);
		if (!entry) {
			error = errno;
			break;
		}
		if (entry->d_name[0] == '.' || !canvas_text_valid(entry->d_name, sizeof(rows[0].name)) ||
		    fstatat(dir, entry->d_name, &st, AT_SYMLINK_NOFOLLOW) ||
		    (!S_ISDIR(st.st_mode) && !S_ISREG(st.st_mode)))
			continue;
		if (seen++ < offset)
			continue;
		if (count == FILE_PAGE) {
			more = 1;
			break;
		}
		strcpy(rows[count].name, entry->d_name);
		rows[count++].info = st;
	}
	if (closedir(list) || error)
		return -1;
	memcpy(b->rows, rows, count * sizeof(rows[0]));
	b->count = count;
	b->offset = offset;
	b->selected = 0;
	b->details = 0;
	b->more = more;
	return 0;
}

void file_browser_close(struct file_browser *b)
{
	while (b->depth)
		close(b->levels[--b->depth]);
}

int file_browser_open(struct file_browser *b, const char *root)
{
	file_browser_close(b);
	memset(b, 0, sizeof(*b));
	if (!root) {
		const struct passwd *account = getpwuid(geteuid());

		root = account ? account->pw_dir : NULL;
	}
	char canonical[PATH_MAX];

	if (!root || root[0] != '/' || !realpath(root, canonical) || strcmp(root, canonical))
		return -1;
	b->levels[0] = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (b->levels[0] < 0)
		return -1;
	b->depth = 1;
	if (load_page(b, 0)) {
		file_browser_close(b);
		return -1;
	}
	return 0;
}

static int open_selected(struct file_browser *b)
{
	const struct file_entry *row = &b->rows[b->selected];
	struct stat actual;
	int parent = b->levels[b->depth - 1];

	if (fstatat(parent, row->name, &actual, AT_SYMLINK_NOFOLLOW) ||
	    actual.st_ino != row->info.st_ino || actual.st_dev != row->info.st_dev ||
	    S_ISDIR(actual.st_mode) != S_ISDIR(row->info.st_mode) ||
	    S_ISREG(actual.st_mode) != S_ISREG(row->info.st_mode))
		return -1;
	if (S_ISREG(actual.st_mode)) {
		b->details = 1;
		return 0;
	}
	if (b->depth == FILE_DEPTH)
		return -1;
	int fd = openat(parent, row->name, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);

	if (fd < 0)
		return -1;
	if (fstat(fd, &actual) || actual.st_ino != row->info.st_ino || actual.st_dev != row->info.st_dev) {
		close(fd);
		return -1;
	}
	strcpy(b->folder[b->depth], row->name);
	b->levels[b->depth++] = fd;
	if (load_page(b, 0)) {
		close(b->levels[--b->depth]);
		return -1;
	}
	return 0;
}

void file_browser_key(struct file_browser *b, int key)
{
	b->error = 0;
	if (key == 'u' && b->depth > 1) {
		int previous = b->levels[b->depth - 1];

		--b->depth;
		if (load_page(b, 0)) {
			++b->depth;
			b->error = 1;
		} else {
			close(previous);
		}
	} else if ((key == 'p' && b->offset) || (key == ']' && b->more)) {
		size_t offset = key == 'p' ? b->offset - FILE_PAGE : b->offset + FILE_PAGE;

		b->error = load_page(b, offset) != 0;
	} else if (key == 'r') {
		b->error = load_page(b, 0) != 0;
	} else if ((key == 'j' && b->selected + 1 < b->count) || (key == 'k' && b->selected)) {
		b->selected = key == 'j' ? b->selected + 1 : b->selected - 1;
		b->details = 0;
	} else {
		int numbered = key >= '1' && key < '1' + FILE_PAGE;
		size_t index = numbered ? (size_t)(key - '1') : b->selected;

		if (index < b->count && (numbered || key == '\r' || key == '\n')) {
			b->selected = index;
			b->details = 0;
			b->error = open_selected(b) != 0;
		}
	}
}
