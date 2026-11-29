/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "app_catalog.h"
#include "canvas_layout.h"

#include <ctype.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <png.h>
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <unistd.h>

/* The GIO backend is optional even at runtime. These are opaque GLib
 * pointer types, except GList, whose public nodes the enumeration returns. */
typedef struct _GAppInfo AppInfo;
typedef struct _GAppLaunchContext LaunchContext;
typedef struct _GDesktopAppInfo DesktopAppInfo;
typedef struct _GError Error;
typedef struct _GList List;
struct _GList { void *data; List *next, *prev; };

struct app_gio {
	void *library;
	List *(*list)(void);
	void (*free_list)(List *, void (*)(void *));
	void (*unref)(void *);
	const char *(*id)(AppInfo *);
	const char *(*name)(AppInfo *);
	const char *(*filename)(DesktopAppInfo *);
	char *(*string)(DesktopAppInfo *, const char *);
	void (*free_value)(void *);
	int (*show)(AppInfo *);
	DesktopAppInfo *(*by_id)(const char *);
	int (*boolean)(DesktopAppInfo *, const char *);
	int (*launch)(DesktopAppInfo *, List *, LaunchContext *, unsigned, void (*)(void *), void *,
		      void (*)(DesktopAppInfo *, int, void *), void *, int, int, int, Error **);
	LaunchContext *(*context)(void);
	char **(*environment)(LaunchContext *);
	void (*unset)(LaunchContext *, const char *);
	void (*set)(LaunchContext *, const char *, const char *);
	void (*free_env)(char **);
	const char *(*user_data)(void);
	const char *const *(*system_data)(void);
};

/* G_SPAWN_SEARCH_PATH_FROM_ENVP makes a bare Exec name use the child PATH. */
enum { APP_CATALOG_MAX = 512, APP_CHILD_PATH = 1 << 7, APP_DO_NOT_REAP_CHILD = 1 << 1 };
static const struct app_item files = { .name = "文件管理器", .id = "files" };

static struct app_gio *desktop_backend(void)
{
	struct app_gio *g = calloc(1, sizeof(*g));

	if (!g)
		return NULL;
	g->library = dlopen("libgio-2.0.so.0", RTLD_NOW | RTLD_LOCAL | RTLD_NODELETE);
	if (!g->library)
		goto fail;
#define SYMBOL(field, symbol) do { \
		g->field = (__typeof__(g->field))dlsym(g->library, symbol); \
		if (!g->field) \
			goto fail; \
	} while (0)
	SYMBOL(list, "g_app_info_get_all");
	SYMBOL(free_list, "g_list_free_full");
	SYMBOL(unref, "g_object_unref");
	SYMBOL(id, "g_app_info_get_id");
	SYMBOL(name, "g_app_info_get_display_name");
	SYMBOL(filename, "g_desktop_app_info_get_filename");
	SYMBOL(string, "g_desktop_app_info_get_string");
	SYMBOL(free_value, "g_free");
	SYMBOL(show, "g_app_info_should_show");
	SYMBOL(by_id, "g_desktop_app_info_new");
	SYMBOL(boolean, "g_desktop_app_info_get_boolean");
	g->launch = (__typeof__(g->launch))dlsym(g->library, "g_desktop_app_info_launch_uris_as_manager_with_fds");
	SYMBOL(context, "g_app_launch_context_new");
	SYMBOL(environment, "g_app_launch_context_get_environment");
	SYMBOL(unset, "g_app_launch_context_unsetenv");
	SYMBOL(set, "g_app_launch_context_setenv");
	SYMBOL(free_env, "g_strfreev");
	SYMBOL(user_data, "g_get_user_data_dir");
	SYMBOL(system_data, "g_get_system_data_dirs");
#undef SYMBOL
	return g;
fail:
	if (g->library)
		dlclose(g->library);
	free(g);
	return NULL;
}

static int active_display(void)
{
	const char *display = getenv("DISPLAY");
	char path[64];
	struct stat socket;
	size_t n, screen;

	if (!display || *display++ != ':')
		return 0;
	n = strspn(display, "0123456789");
	if (!n || n > 5)
		return 0;
	if (display[n]) {
		if (display[n] != '.')
			return 0;
		screen = strspn(display + n + 1, "0123456789");
		if (!screen || screen > 3 || display[n + 1 + screen])
			return 0;
	}
	snprintf(path, sizeof(path), "/tmp/.X11-unix/X%.*s", (int)n, display);
	return !lstat(path, &socket) && S_ISSOCK(socket.st_mode);
}

static int item_order(const void *av, const void *bv)
{
	const struct app_item *a = av, *b = bv;
	int rc = strcasecmp(a->name, b->name);

	return rc ? rc : strcmp(a->id, b->id);
}

static struct app_gio *get_backend(struct app_catalog *catalog)
{
	if (!catalog->tried_gio) {
		catalog->gio = desktop_backend();
		catalog->tried_gio = 1;
	}
	return catalog->gio;
}

static int read_entry(const struct app_gio *g, AppInfo *app, struct app_item *item)
{
	DesktopAppInfo *desktop = (DesktopAppInfo *)app;
	const char *id = g->id(app), *name = g->name(app), *filename = g->filename(desktop);
	struct stat st;

	if (!canvas_external_app_id(id) || !canvas_text_valid(name, APP_LABEL_BYTES) ||
	    !g->show(app) || !filename || stat(filename, &st) || !S_ISREG(st.st_mode))
		return -1;
	char *icon = g->string(desktop, "Icon");

	*item = (struct app_item){ .entry = st, .terminal = g->boolean(desktop, "Terminal"),
		.dbus = g->boolean(desktop, "DBusActivatable") };
	strcpy(item->name, name);
	strcpy(item->id, id);
	if (canvas_text_valid(icon, sizeof(item->icon)))
		strcpy(item->icon, icon);
	g->free_value(icon);
	return 0;
}

int app_catalog_resolve(struct app_catalog *catalog, const char *id, struct app_item *item)
{
	struct app_gio *g = get_backend(catalog);

	if (!g || !canvas_external_app_id(id))
		return -1;
	DesktopAppInfo *entry = g->by_id(id);

	if (!entry)
		return -1;
	int status = read_entry(g, (AppInfo *)entry, item);

	g->unref(entry);
	return status || strcmp(item->id, id) ? -1 : 0;
}

int app_catalog_registration_matches(const struct app_item *a, const struct app_item *b)
{
	return !strcmp(a->id, b->id) && !strcmp(a->name, b->name) &&
	       a->entry.st_dev == b->entry.st_dev && a->entry.st_ino == b->entry.st_ino &&
	       a->entry.st_size == b->entry.st_size &&
	       a->entry.st_ctim.tv_sec == b->entry.st_ctim.tv_sec &&
	       a->entry.st_ctim.tv_nsec == b->entry.st_ctim.tv_nsec;
}

void app_catalog_refresh(struct app_catalog *catalog)
{
	struct app_gio *g = get_backend(catalog);

	free(catalog->items);
	catalog->items = NULL;
	catalog->count = 0;
	catalog->local_display = active_display();
	if (!g)
		return;
	catalog->items = calloc(APP_CATALOG_MAX, sizeof(catalog->items[0]));
	if (!catalog->items)
		return;
	List *all = g->list();

	for (const List *i = all; i && catalog->count < APP_CATALOG_MAX; i = i->next)
		if (!read_entry(g, i->data, &catalog->items[catalog->count]))
			++catalog->count;
	g->free_list(all, g->unref);
	qsort(catalog->items, catalog->count, sizeof(catalog->items[0]), item_order);
}

void app_catalog_close(struct app_catalog *catalog)
{
	struct app_gio *g = catalog->gio;

	free(catalog->items);
	if (g) {
		dlclose(g->library);
		free(g);
	}
	*catalog = (struct app_catalog){0};
}

static int app_matches(const struct app_item *item, const char *query)
{
	return !*query || strcasestr(item->name, query) || strcasestr(item->id, query);
}

size_t app_catalog_filter(const struct app_catalog *catalog, const char *search, size_t offset,
			  const struct app_item *page[APP_PAGE], size_t *count)
{
	size_t total = 0;

	*count = 0;
	for (size_t i = 0; i <= catalog->count; ++i) {
		const struct app_item *item = i ? &catalog->items[i - 1] : &files;

		if (app_matches(item, search) && total++ >= offset && *count < APP_PAGE)
			page[(*count)++] = item;
	}
	return total;
}

int app_catalog_stamp(const struct app_item *item, char stamp[APP_STAMP_BYTES])
{
	const struct stat *st = &item->entry;
	int n = snprintf(stamp, APP_STAMP_BYTES, "%ju:%ju:%jd:%jd:%ld",
			 (uintmax_t)st->st_dev, (uintmax_t)st->st_ino, (intmax_t)st->st_size,
			 (intmax_t)st->st_ctim.tv_sec, st->st_ctim.tv_nsec);

	return n < 0 || n >= APP_STAMP_BYTES ? -1 : 0;
}

static void private_child(void *data)
{
	const pid_t *parent = data;

	if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != *parent || setpgid(0, 0))
		_exit(127);
}

static void launched_child(DesktopAppInfo *entry, int pid, void *data)
{
	(void)entry;
	*(pid_t *)data = pid;
}

static int request_launch(const struct app_gio *g, DesktopAppInfo *entry, pid_t *managed)
{
	static const char *const keep[] = {
		"HOME", "USER", "LOGNAME", "LANG", "LANGUAGE", "LC_ALL", "LC_CTYPE", "DISPLAY",
		"XAUTHORITY", "XDG_RUNTIME_DIR", "XDG_DATA_HOME", "XDG_DATA_DIRS", "XDG_CONFIG_HOME",
		"XDG_CACHE_HOME",
	};
	LaunchContext *context;
	char **environment;
	int tty_null;

	if (!g->launch)
		return 0;
	tty_null = open("/dev/null", O_RDWR | O_CLOEXEC);
	if (tty_null < 0)
		return 0;
	context = g->context();
	if (!context) {
		close(tty_null);
		return 0;
	}
	environment = g->environment(context);
	for (size_t i = 0; environment && environment[i]; ++i) {
		char *equals = strchr(environment[i], '=');

		if (equals) {
			*equals = 0;
			g->unset(context, environment[i]);
			*equals = '=';
		}
	}
	g->free_env(environment);
	for (size_t i = 0; i < sizeof(keep) / sizeof(keep[0]); ++i) {
		const char *value = getenv(keep[i]);

		if (value)
			g->set(context, keep[i], value);
	}
	g->set(context, "PATH", "/usr/local/bin:/usr/bin:/bin");
	unsigned flags = APP_CHILD_PATH;
	pid_t supervisor = getpid();

	if (managed) {
		flags |= APP_DO_NOT_REAP_CHILD;
		g->set(context, "GDK_BACKEND", "x11");
		g->set(context, "QT_QPA_PLATFORM", "xcb");
	}
	int ok = g->launch(entry, NULL, context, flags,
			   managed ? private_child : NULL, &supervisor,
			   managed ? launched_child : NULL, managed,
			   tty_null, tty_null, tty_null, NULL);

	close(tty_null);
	g->unref(context);
	return ok;
}

enum app_launch app_catalog_launch(const struct app_catalog *catalog, const struct app_item *item, int embed)
{
	struct app_gio *g = catalog->gio;
	DesktopAppInfo *entry;
	enum app_launch result = APP_CHANGED;
	struct app_item current;

	if (item == &files)
		return APP_OPEN_FILES;
	if (!g || !canvas_external_app_id(item->id))
		return APP_CHANGED;
	entry = g->by_id(item->id);
	if (!entry)
		return APP_CHANGED;
	if (!read_entry(g, (AppInfo *)entry, &current) && app_catalog_registration_matches(item, &current)) {
		if (current.terminal)
			result = APP_NEEDS_TERMINAL;
		else if (current.dbus)
			result = embed || active_display() ? APP_NEEDS_BUS : APP_NEEDS_DISPLAY;
		else if (embed)
			result = APP_EMBED_X11;
		else if (!active_display())
			result = APP_NEEDS_DISPLAY;
		else
			result = request_launch(g, entry, NULL) ? APP_LAUNCHED : APP_FAILED;
	}
	g->unref(entry);
	return result;
}

pid_t app_catalog_launch_private(const char *id, const char *stamp)
{
	struct app_catalog catalog = {0};
	struct app_gio *g = get_backend(&catalog);
	pid_t pid = -1;

	if (g && canvas_external_app_id(id)) {
		DesktopAppInfo *entry = g->by_id(id);

		if (entry) {
			struct app_item item;
			char current[APP_STAMP_BYTES];

			if (!read_entry(g, (AppInfo *)entry, &item) && !strcmp(item.id, id) &&
			    !item.terminal && !item.dbus && !app_catalog_stamp(&item, current) &&
			    !strcmp(stamp, current))
				request_launch(g, entry, &pid);
			g->unref(entry);
		}
	}
	app_catalog_close(&catalog);
	return pid;
}

static int bounded_png(const char *path, struct app_icon *icon)
{
	png_image image = { .version = PNG_IMAGE_VERSION };
	struct stat st;
	int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
	unsigned char *rgba = NULL;
	int ok = 0;
	FILE *input;

	if (fd < 0)
		return -1;
	if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size > 1024 * 1024) {
		close(fd);
		return -1;
	}
	input = fdopen(fd, "rb");
	if (!input) {
		close(fd);
		return -1;
	}
	if (png_image_begin_read_from_stdio(&image, input) && image.width && image.height &&
	    image.width <= 256 && image.height <= 256) {
		image.format = PNG_FORMAT_RGBA;
		rgba = malloc(PNG_IMAGE_SIZE(image));
		if (rgba && png_image_finish_read(&image, NULL, rgba, 0, NULL)) {
			*icon = (struct app_icon){ image.width, image.height, rgba };
			ok = 1;
		}
	}
	if (!ok)
		free(rgba);
	png_image_free(&image);
	fclose(input);
	return ok ? 0 : -1;
}

static int theme_icon(const char *dir, const char *name, struct app_icon *icon)
{
	static const int sizes[] = { 48, 64, 32, 128, 256 };
	char path[PATH_MAX];

	if (!dir || dir[0] != '/')
		return -1;
	for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
		int n = snprintf(path, sizeof(path), "%s/icons/hicolor/%dx%d/apps/%s.png",
				 dir, sizes[i], sizes[i], name);

		if (n > 0 && (size_t)n < sizeof(path) && !bounded_png(path, icon))
			return 0;
	}
	int n = snprintf(path, sizeof(path), "%s/pixmaps/%s.png", dir, name);

	return n > 0 && (size_t)n < sizeof(path) ? bounded_png(path, icon) : -1;
}

int app_catalog_icon(const struct app_catalog *catalog, const struct app_item *item, struct app_icon *icon)
{
	static const char permitted[] =
		"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-";
	struct app_gio *g = catalog->gio;

	if (!g || !item->icon[0])
		return -1;
	if (item->icon[0] == '/') {
		size_t size = strlen(item->icon);

		return size > 4 && !strcmp(item->icon + size - 4, ".png") ? bounded_png(item->icon, icon) : -1;
	}
	if (!strcmp(item->icon, ".") || !strcmp(item->icon, "..") ||
	    strspn(item->icon, permitted) != strlen(item->icon))
		return -1;
	if (!theme_icon(g->user_data(), item->icon, icon))
		return 0;
	const char *const *dirs = g->system_data();

	for (size_t i = 0; dirs && dirs[i] && i < 16; ++i)
		if (!theme_icon(dirs[i], item->icon, icon))
			return 0;
	return -1;
}

void app_icon_clear(struct app_icon *icon)
{
	free(icon->rgba);
	*icon = (struct app_icon){0};
}
