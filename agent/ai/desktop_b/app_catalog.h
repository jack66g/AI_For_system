/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_APP_CATALOG_H
#define AIK_NATIVE_APP_CATALOG_H

#include "canvas_layout.h"

#include <stddef.h>
#include <sys/stat.h>

enum { APP_PAGE = 8, APP_LABEL_BYTES = 160, APP_ID_BYTES = CANVAS_APP_ID_BYTES };
enum app_launch { APP_OPEN_FILES, APP_LAUNCHED, APP_NEEDS_DISPLAY, APP_NEEDS_TERMINAL, APP_NEEDS_BUS, APP_CHANGED, APP_FAILED };

struct app_item {
	char name[APP_LABEL_BYTES];
	char id[APP_ID_BYTES];
	char icon[APP_ID_BYTES];
	struct stat entry;
	int terminal;
};

struct app_catalog {
	void *gio;
	int tried_gio;
	struct app_item *items;
	size_t count;
	int local_display;
};

struct app_icon {
	unsigned width, height;
	unsigned char *rgba;
};

void app_catalog_refresh(struct app_catalog *);
void app_catalog_close(struct app_catalog *);
size_t app_catalog_filter(const struct app_catalog *, const char *search, size_t offset,
			  const struct app_item *page[APP_PAGE], size_t *count);
int app_catalog_resolve(struct app_catalog *, const char *id, struct app_item *);
int app_catalog_registration_matches(const struct app_item *a, const struct app_item *b);
enum app_launch app_catalog_launch(const struct app_catalog *, const struct app_item *);
int app_catalog_icon(const struct app_catalog *, const struct app_item *, struct app_icon *);
void app_icon_clear(struct app_icon *);
#endif
