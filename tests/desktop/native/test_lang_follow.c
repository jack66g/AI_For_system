/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_lang_follow.c - the words a page keeps from before a language switch.
 *
 * The language row of Settings switches the desktop while it runs. Whatever
 * a page keeps from before the switch must still come out in the language on
 * show: a desktop switched to English without a restart draws the same rows
 * as one that started in English, and the same the other way round. Four
 * rows are held here, each drawn by workspace_settings_draw() with the real
 * face:
 *   V  Settings > Sound, the reason this seat has no voice (both reasons):
 *      fixed when the process starts and kept as its key (enum voice_setup)
 *   W  Settings > Appearance, the wallpaper row: the stored name of the
 *      built-in wallpaper, through the display lookup
 *   S  Settings > Account, the session row: a session without a title is
 *      stored under its placeholder and named through
 *      workspace_session_title()
 * Two processes run, one per starting language (argv[3]). Each renders its
 * rows in the language it started in, after the row's switch to the other
 * one, and after switching back. The first process lists its starting rows
 * and its switched rows; the second (argv[4]: that list) holds its own
 * against them: its switched rows must be the first one's starting rows,
 * which is the restart the title speaks of, and its starting rows the first
 * one's switched rows. A row that merely changed with the switch is not
 * enough: it must equal the other process's row pixel for pixel. Checked at
 * the preview's own ratio and at the 1024x768 of the candidate machine.
 *
 * Isolation as in test_dock_tip.c: the switch persists to the user conf, so
 * that file is a temporary one under TMPDIR, never the real ~/.aikernel; the
 * canvas store the Appearance page reads is made under TMPDIR as well.
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "canvas_layout.h"
#include "canvas_store.h"
#include "desktop_lang.h"
#include "surface.h"
#include "ui_lang.h"
#include "workspace.h"

#include <assert.h>
#include <inttypes.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { PAGE_VOICE_MODEL, PAGE_VOICE_RUNTIME, PAGE_WALLPAPER, PAGE_SESSION, PAGES };
static const char *const page_name[PAGES] = { "voice-model", "voice-runtime", "wallpaper", "session" };
enum { SCREENS = 2 };

/* The content column of the Settings window (workspace.c: SETTINGS_X 160,
 * SETTINGS_SIDEBAR_W 268, SETTINGS_W 1120). */
enum { CONTENT_X = 160 + 268 + 32, CONTENT_W = 1120 - 268 - 64 };

/* The row of each page, in the logical pixels of the frame: one sentence on
 * the plain panel of its section (settings_sound, the second row of
 * settings_appearance, settings_account). */
static const struct { int x, y, width, size; } rows[PAGES] = {
	{ CONTENT_X + 18, 386, CONTENT_W - 36, 16 },
	{ CONTENT_X + 18, 386, CONTENT_W - 36, 16 },
	{ CONTENT_X + 210, 266 + 36, CONTENT_W - 228, 16 },
	{ CONTENT_X + 18, 432, CONTENT_W - 36, 16 },
};

static struct surface surface;
static struct workspace *desk;
static struct canvas_store *store;
static enum canvas_wallpaper stored_wallpaper;
static const char *const own_title = "自己起的标题";

static void show(int page)
{
	memset(desk, 0, sizeof(*desk));
	switch (page) {
	case PAGE_VOICE_MODEL:
		desk->settings = SETTINGS_SOUND;
		desk->voice_setup = VOICE_SETUP_MODEL;
		break;
	case PAGE_VOICE_RUNTIME:
		desk->settings = SETTINGS_SOUND;
		desk->voice_setup = VOICE_SETUP_RUNTIME;
		break;
	case PAGE_WALLPAPER:
		desk->settings = SETTINGS_APPEARANCE;
		desk->edge_store = store;
		break;
	default:
		/* What shell.c stores for a session the backend sent without a title. */
		desk->settings = SETTINGS_ACCOUNT;
		strcpy(desk->title, "未命名会话");
		break;
	}
	memset(surface.rgb, 0, (size_t)surface.width * surface.height * 3);
	workspace_settings_draw(desk, &surface);
}

/* The pixels of the row of the page on show, as one number: the band the
 * sentence's glyphs occupy, a little past them on every side. */
static uint64_t row_digest(int page)
{
	const int x0 = rows[page].x * surface.width / FRAME_WIDTH - 1;
	const int y0 = rows[page].y * surface.height / FRAME_HEIGHT - 2;
	const int x1 = (rows[page].x + rows[page].width) * surface.width / FRAME_WIDTH + 1;
	const int y1 = (rows[page].y + rows[page].size + 7) * surface.height / FRAME_HEIGHT + 2;
	uint64_t hash = 0xcbf29ce484222325ull;

	assert(x0 >= 0 && y0 >= 0 && x1 <= surface.width && y1 <= surface.height && x1 > x0 && y1 > y0);
	for (int y = y0; y < y1; ++y) {
		const unsigned char *line = surface.rgb + 3 * ((size_t)y * surface.width + (size_t)x0);

		for (size_t i = 0; i < (size_t)(x1 - x0) * 3; ++i) {
			hash ^= line[i];
			hash *= 0x100000001b3ull;
		}
	}
	return hash;
}

/* The words behind the rows, in the tier on show. */
static void words_follow(void)
{
	static const char model[] = "语音需要本地转写模型", runtime[] = "语音需要录音和转写组件";
	const char *wallpaper = canvas_wallpaper_title(stored_wallpaper);

	if (desktop_lang_is_en()) {
		/* Each reason is said in English, no longer in the words it is kept as. */
		assert(!strcmp(workspace_voice_setup_text(VOICE_SETUP_MODEL), desktop_lang_get(model)));
		assert(strcmp(workspace_voice_setup_text(VOICE_SETUP_MODEL), model));
		assert(!strcmp(workspace_voice_setup_text(VOICE_SETUP_RUNTIME), desktop_lang_get(runtime)));
		assert(strcmp(workspace_voice_setup_text(VOICE_SETUP_RUNTIME), runtime));
		/* The placeholder and the stored wallpaper name are looked up. */
		assert(strcmp(workspace_session_title("未命名会话"), "未命名会话"));
		assert(strcmp(desktop_lang_display(wallpaper), wallpaper));
	} else {
		assert(!strcmp(workspace_voice_setup_text(VOICE_SETUP_MODEL), model));
		assert(!strcmp(workspace_voice_setup_text(VOICE_SETUP_RUNTIME), runtime));
		assert(!strcmp(workspace_session_title("未命名会话"), "未命名会话"));
		assert(!strcmp(desktop_lang_display(wallpaper), wallpaper));
	}
	/* Without a reason there is no sentence. A title of the user's own is not
	 * in the table and comes back as the very pointer it went in as. */
	assert(workspace_voice_setup_text(VOICE_SETUP_NONE) == NULL);
	assert(workspace_session_title(own_title) == own_title);
}

/* The rows in the tier on show, after the row's own action switched to the
 * other language, and after it switched back. Every row follows the switch
 * and comes back whole. The starting rows and the switched rows are listed
 * for the other process. */
static void render(int screen, uint64_t seen[SCREENS][PAGES][3])
{
	const int start_en = desktop_lang_is_en();

	for (int page = 0; page < PAGES; ++page) {
		show(page);
		seen[screen][page][0] = row_digest(page);
	}
	words_follow();
	assert(workspace_settings_lang_pick(start_en ? 0 : 1) == UI_LANG_OK);
	assert(desktop_lang_is_en() != start_en);
	for (int page = 0; page < PAGES; ++page) {
		show(page);
		seen[screen][page][1] = row_digest(page);
		/* The row speaks the other language now. */
		assert(seen[screen][page][1] != seen[screen][page][0]);
	}
	words_follow();
	assert(workspace_settings_lang_pick(start_en ? 1 : 0) == UI_LANG_OK);
	assert(desktop_lang_is_en() == start_en);
	for (int page = 0; page < PAGES; ++page) {
		show(page);
		seen[screen][page][2] = row_digest(page);
		/* Back in the language of the start, the row is the one it started with. */
		assert(seen[screen][page][2] == seen[screen][page][0]);
	}
	words_follow();
}

static int screen_index(const char *size)
{
	return !strcmp(size, "1440x900") ? 0 : !strcmp(size, "1024x768") ? 1 : -1;
}

static int page_index(const char *name)
{
	for (int page = 0; page < PAGES; ++page)
		if (!strcmp(name, page_name[page]))
			return page;
	return -1;
}

int main(int argc, char **argv)
{
	static const struct { int width, height; } screens[] = { { 1440, 900 }, { 1024, 768 } };
	/* seen[screen][page]: 0 the row at the start, 1 after the switch, 2 switched back. */
	uint64_t seen[SCREENS][PAGES][3], value;
	/* first[screen][page]: 0 the row of the process started in English, 1 its row switched to Chinese. */
	uint64_t first[SCREENS][PAGES][2];
	const char *start = argv[3], *tmp = getenv("TMPDIR");
	char confdir[96], conf[160], canvases[160], command[224], size[32], name[32], tier[32];
	struct canvas_layout layout;
	int64_t id;
	FILE *list = stdout, *other = NULL;
	int fd, n;

	assert(argc == 4 || argc == 5);
	assert(setlocale(LC_CTYPE, "C.UTF-8"));
	assert(!strcmp(start, "en") || !strcmp(start, "zh"));
	memset(seen, 0, sizeof(seen));
	memset(first, 0, sizeof(first));
	if (argc == 5) {
		other = fopen(argv[4], "r");
		assert(other);
	}

	/* ---- isolation: a throwaway user conf and a canvas store under TMPDIR ---- */
	n = snprintf(confdir, sizeof(confdir), "%s", tmp && tmp[0] ? tmp : "/tmp");
	assert(n > 0 && (size_t)n < sizeof(confdir));
	n = snprintf(conf, sizeof(conf), "%s/lang-XXXXXX", confdir);
	assert(n > 0 && (size_t)n < sizeof(conf));
	fd = mkstemp(conf);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(setenv("UI_LANG_USER_CONF", conf, 1) == 0);
	unsetenv("UI_LANG_CONF");
	/* The desktop starts the way the candidate machine does: in the language
	 * the environment names. */
	assert(setenv("OCC_LANG", start, 1) == 0);
	desktop_lang_init();
	assert(desktop_lang_is_en() == !strcmp(start, "en"));
	n = snprintf(canvases, sizeof(canvases), "%s/canvas", confdir);
	assert(n > 0 && (size_t)n < sizeof(canvases));
	assert(mkdir(canvases, 0700) == 0);
	store = canvas_open(canvases);
	assert(store);
	assert(canvas_current(store, &id) == CANVAS_OK);
	assert(canvas_load(store, id, 0, &layout) == CANVAS_OK);
	stored_wallpaper = layout.wallpaper;

	desk = calloc(1, sizeof(*desk));
	assert(desk);
	for (int screen = 0; screen < SCREENS; ++screen) {
		assert(!surface_open(&surface, screens[screen].width, screens[screen].height, argv[1], atol(argv[2])));
		render(screen, seen);
		surface_close(&surface);
	}
	canvas_close(store);
	assert(unlink(conf) == 0);
	/* The store leaves its files behind: the whole private directory goes. */
	n = snprintf(command, sizeof(command), "rm -rf %s", canvases);
	assert(n > 0 && (size_t)n < sizeof(command));
	assert(system(command) == 0);

	for (int screen = 0; screen < SCREENS; ++screen)
		for (int page = 0; page < PAGES; ++page) {
			fprintf(list, "crop %dx%d %s %s %016" PRIx64 "\n", screens[screen].width, screens[screen].height,
				page_name[page], !strcmp(start, "en") ? "start-en" : "start-zh", seen[screen][page][0]);
			assert(!ferror(list));
		}
	if (!strcmp(start, "en")) {
		for (int screen = 0; screen < SCREENS; ++screen) {
			for (int page = 0; page < PAGES; ++page) {
				fprintf(list, "crop %dx%d %s switched-zh %016" PRIx64 "\n", screens[screen].width,
					screens[screen].height, page_name[page], seen[screen][page][1]);
				assert(!ferror(list));
			}
		}
	}

	/* Its list is its stdout: the summary goes to stderr. */
	if (!other) {
		fprintf(stderr, "test_lang_follow: %d rows drawn in English, switched to Chinese and back, whole at "
		       "1440x900 and at 1024x768; listed for the process that starts in Chinese\n",
		       PAGES * SCREENS);
		free(desk);
		return 0;
	}

	/* ---- this process started in Chinese: its switched rows are the first
	 * process's starting rows, and its starting rows the first process's
	 * switched rows ---- */
	/* The blank at the head of the format steps over the end of each line. */
	while (fscanf(other, " crop %31s %31s %31s %016" SCNx64, size, name, tier, &value) == 4) {
		int screen = screen_index(size), page = page_index(name);
		int state = !strcmp(tier, "start-en") ? 0 : !strcmp(tier, "switched-zh") ? 1 : -1;

		assert(screen >= 0 && page >= 0 && state >= 0);
		first[screen][page][state] = value;
	}
	assert(feof(other));
	assert(fclose(other) == 0);
	for (int screen = 0; screen < SCREENS; ++screen)
		for (int page = 0; page < PAGES; ++page) {
			assert(first[screen][page][0] && first[screen][page][1]);
			/* switched to English without a restart: the row of a desktop started in English */
			assert(seen[screen][page][1] == first[screen][page][0]);
			/* started in Chinese: the row of the first process switched to Chinese */
			assert(seen[screen][page][0] == first[screen][page][1]);
			printf("row %dx%d %s: switched without a restart %016" PRIx64 ", started in that "
			       "language %016" PRIx64 " (en); %016" PRIx64 ", %016" PRIx64 " (zh)\n",
			       screens[screen].width, screens[screen].height, page_name[page],
			       seen[screen][page][1], first[screen][page][0], seen[screen][page][0],
			       first[screen][page][1]);
		}
	printf("test_lang_follow: %d rows (4 of Settings x 2 screens x 2 languages) drawn after a "
	       "runtime switch equal the rows of a desktop started in that language\n",
	       PAGES * SCREENS * 2);
	free(desk);
	return 0;
}
