/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "../file_browser.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int key_for(const struct file_browser *b, const char *name)
{
	for (size_t i = 0; i < b->count; ++i)
		if (!strcmp(b->rows[i].name, name))
			return '1' + (int)i;
	return 0;
}

static void create_file(int dir, const char *name)
{
	int fd = openat(dir, name, O_WRONLY | O_CREAT | O_EXCL, 0600);

	assert(fd >= 0);
	assert(write(fd, "book example\n", 13) == 13);
	assert(!close(fd));
}

int main(int argc, char **argv)
{
	struct file_browser browser = {0};
	int root, project;
	char path[4096];

	assert(argc == 2);
	root = open(argv[1], O_RDONLY | O_DIRECTORY);
	assert(root >= 0);
	assert(!mkdirat(root, "项目", 0700));
	assert(!mkdirat(root, "备用", 0700));
	assert(!symlinkat("/", root, "outside"));
	create_file(root, ".private");
	create_file(root, "notes.txt");
	project = openat(root, "项目", O_RDONLY | O_DIRECTORY);
	assert(project >= 0);
	for (int i = 0; i < 12; ++i) {
		char name[24];

		snprintf(name, sizeof(name), "sample-%02d.txt", i);
		create_file(project, name);
	}
	assert(!file_browser_open(&browser, argv[1]));
	assert(browser.depth == 1 && browser.count == 3 && !browser.more);
	assert(!key_for(&browser, ".private") && !key_for(&browser, "outside"));
	assert(key_for(&browser, "notes.txt"));
	file_browser_key(&browser, key_for(&browser, "notes.txt"));
	assert(browser.details && browser.rows[browser.selected].info.st_size == 13);

	int selected = key_for(&browser, "备用");

	assert(selected);
	assert(!renameat(root, "备用", root, "renamed"));
	assert(!symlinkat("/", root, "备用"));
	file_browser_key(&browser, selected);
	assert(browser.error && browser.depth == 1);
	file_browser_key(&browser, 'r');
	assert(!browser.error && !key_for(&browser, "备用"));
	file_browser_key(&browser, key_for(&browser, "项目"));
	assert(!browser.error && browser.depth == 2);
	assert(browser.count == FILE_PAGE && browser.more);
	file_browser_key(&browser, ']');
	assert(browser.offset == FILE_PAGE && browser.count == 4 && !browser.more);
	file_browser_key(&browser, 'p');
	assert(browser.offset == 0 && browser.count == FILE_PAGE && browser.more);
	file_browser_key(&browser, 'u');
	assert(browser.depth == 1 && key_for(&browser, "项目"));
	file_browser_key(&browser, 'u');
	assert(browser.depth == 1);
	file_browser_close(&browser);
	assert(browser.depth == 0);
	assert(snprintf(path, sizeof(path), "%s/outside", argv[1]) > 0);
	assert(file_browser_open(&browser, path) != 0);
	assert(browser.depth == 0);
	assert(!close(root) && !close(project));
	puts("File browser: real tree, metadata, pagination, parent and symlink replacement passed.");
	return 0;
}
