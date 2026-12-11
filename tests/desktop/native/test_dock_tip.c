/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
/* The panels of the dock's tooltips: every tip the dock draws today has to be
 * shown complete — the panel takes the room its text measures with the face
 * that draws it, so the check runs the strings of the dock at the preview's
 * own ratio (1440x900) and at the 1024x768 of the candidate machine, where the
 * glyphs come out smaller than the panel scales. The measurement is held
 * against what label() really draws, for the strings of the dock and for names
 * of a single glyph (a letter, an ideograph, a byte that is no text): the row
 * drawn at the measured width is the complete one, and one pixel less already
 * cuts it. The place and width of the panel itself are pure arithmetic
 * (surface_dock_tip_panel), checked here without a font as well: the width the
 * short tips have always kept, the cap that alone allows the label to cut a
 * row, and the edges of the screen even for a measurement no row could take.
 * The preview sets its locale before it draws (watch.c); the check does the
 * same, so the strings come out as the glyphs the dock shows. */
#include "surface.h"
#include "desktop_lang.h"
#include "ui_lang.h"

#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* The tips of the dock, at the place each is drawn from: the input method pill
 * in its three states plus the one without a helper at all, the system entries,
 * the tray, the Files task of the task area (DOCK_TASK_LEFT of canvas_ui.c is
 * where its area begins), and a long name of the kind an X11 window brings. */
static const struct {
	int x;
	const char *text;
} tips[] = {
	{ DESKTOP_DOCK_IME_X, "英文直接输入 · 点击或 Ctrl+空格切到拼音" },
	{ DESKTOP_DOCK_IME_X, "英文直接输入 · 拼音不可用 · 点击或 Ctrl+空格重新启动" },
	{ DESKTOP_DOCK_IME_X, "中文 · 拼音 · 点击或 Ctrl+空格切到英文" },
	{ DESKTOP_DOCK_IME_X, "英文直接输入 · 拼音输入法不可用" },
	{ 18, "应用 · M" },
	{ 74, "画布总览 · D" },
	{ 160, "文件 · F" },
	{ DESKTOP_DOCK_NET_X, "本地网络已连接" },
	{ DESKTOP_DOCK_NET_X, "暂无网络连接" },
	{ DESKTOP_DOCK_SOUND_X, "音频设备已检测到" },
	{ DESKTOP_DOCK_SOUND_X, "暂无音频设备" },
	{ DESKTOP_DOCK_SETTINGS_X, "设置 · F10" },
	{ DESKTOP_DOCK_NOTICE_X, "通知 · F9" },
	{ 160, "GNU 图像处理程序与终端模拟器" },
};

/* Names of one glyph: a narrow letter, an ideograph, a byte that is no UTF-8
 * (read_rune turns it into ?), and a rune the face has nothing for. */
static const char *singles[] = { "i", "中", "\xff", "\xef\xbf\xbe" };

/* What label() draws for the text at one width compared with another, over the
 * band of rows the row occupies: the same when both widths hold the whole row,
 * different when the narrower one had to cut it. Each row is drawn alone on the
 * cleared band, at the pixel size the measurement used. */
static int row_alike(struct surface *s, const char *text, int width, int other)
{
	int size = (16 * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;
	size_t band = (size_t)s->width * 3 * 64;
	unsigned char *first = malloc(band), *second = malloc(band);
	int alike;

	assert(first && second);
	if (size < 1)
		size = 1;
	memset(s->rgb, 0, band);
	label(s, 0, 4, width, size, 1, 0xf2f4ef, text);
	memcpy(first, s->rgb, band);
	memset(s->rgb, 0, band);
	label(s, 0, 4, other, size, 1, 0xf2f4ef, text);
	memcpy(second, s->rgb, band);
	alike = !memcmp(first, second, band);
	free(first);
	free(second);
	return alike;
}

/* One tip on one surface: the room the panel gives the row must hold what the
 * text measured in this surface's own pixels, and the measurement itself is
 * exact — label() draws the row complete at that width and cuts it one pixel
 * below — while the panel lies above the dock, inside the screen, and under
 * the cap unless the text asked for more. */
static void check(struct surface *s, int x, const char *text)
{
	int measured = surface_text_width(s, 16, text);
	struct tip_panel panel = surface_dock_tip_panel(x, DESKTOP_DOCK_Y, measured, s->width);
	int room = (panel.width - DOCK_TIP_PAD) * s->width / DESKTOP_WIDTH;

	assert(measured > 0);
	assert(panel.width >= DOCK_TIP_MIN && panel.width <= DOCK_TIP_MAX);
	assert(panel.left >= 0);
	assert(panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
	assert(panel.top == DESKTOP_DOCK_Y - DOCK_TIP_ABOVE);
	assert(panel.top + DOCK_TIP_HEIGHT <= DESKTOP_HEIGHT);
	if (panel.width < DOCK_TIP_MAX)
		assert(room >= measured);
	assert(row_alike(s, text, measured, 2 * DESKTOP_WIDTH));
	assert(!row_alike(s, text, measured - 1, 2 * DESKTOP_WIDTH));
}

int main(int argc, char **argv)
{
	static const struct { int width, height; } screens[] = { { 1440, 900 }, { 1024, 768 } };
	struct surface s;

	assert(argc == 3);
	assert(setlocale(LC_CTYPE, "C.UTF-8"));

	/* The counted strings of the dock badge and of the notice drawer's
	 * reminders tab go through desktop_lang in both tiers. Their formats
	 * are what the preprocessor concatenates from "…" PRId64, so the key
	 * desktop_lang_get looks up at runtime is the expanded form ("通知 · %ld"
	 * on a platform whose PRId64 is "l" "d") and the table must answer
	 * exactly that: these checks pin that premise, so a platform where the
	 * expansion differs turns red here first. The english tier comes up the
	 * way the desktop starts (OCC_LANG=en, then desktop_lang_init()); the
	 * zh tier comes back through desktop_lang_set("zh"). The switch
	 * persists to the user conf, so that file is pointed at a temporary
	 * one here — never at the real ~/.aikernel. The tab line reproduces
	 * the expression notice_drawer.c draws with, byte for byte. */
	{
		const char *tmp = getenv("TMPDIR");
		char confdir[96], conf[160], notice[48], tab[56];
		int fd, n;

		n = snprintf(confdir, sizeof(confdir), "%s", tmp && tmp[0] ? tmp : "/tmp");
		assert(n > 0 && (size_t)n < sizeof(confdir));
		n = snprintf(conf, sizeof(conf), "%s/docktip-lang-XXXXXX", confdir);
		assert(n > 0 && (size_t)n < sizeof(conf));
		fd = mkstemp(conf);
		assert(fd >= 0);
		assert(close(fd) == 0);
		assert(setenv("UI_LANG_USER_CONF", conf, 1) == 0);
		unsetenv("UI_LANG_CONF");
		assert(setenv("OCC_LANG", "en", 1) == 0);
		desktop_lang_init();
		assert(desktop_lang_is_en());
		surface_notice_label(notice, 5);
		assert(!strcmp(notice, "Notifications · 5"));
		snprintf(tab, sizeof(tab), L_("定时提醒 · %" PRId64), (int64_t)5);
		assert(!strcmp(tab, "Reminders · 5"));
		/* The counted sentence of the edge panel (shell.c,
		 * edge_panel_draw), filled the way it is filled there: one update
		 * reads in the singular in English, three in the plural. */
		snprintf(notice, sizeof(notice), LN_("%d 条任务更新 · 打开通知", 1), 1);
		assert(!strcmp(notice, "1 task update · open notifications"));
		snprintf(notice, sizeof(notice), LN_("%d 条任务更新 · 打开通知", 3), 3);
		assert(!strcmp(notice, "3 task updates · open notifications"));
		assert(desktop_lang_set("zh", NULL, 0) == UI_LANG_OK);
		assert(!desktop_lang_is_en());
		surface_notice_label(notice, 5);
		assert(!strcmp(notice, "通知 · 5"));
		snprintf(tab, sizeof(tab), L_("定时提醒 · %" PRId64), (int64_t)5);
		assert(!strcmp(tab, "定时提醒 · 5"));
		snprintf(notice, sizeof(notice), LN_("%d 条任务更新 · 打开通知", 1), 1);
		assert(!strcmp(notice, "1 条任务更新 · 打开通知"));
		snprintf(notice, sizeof(notice), LN_("%d 条任务更新 · 打开通知", 3), 3);
		assert(!strcmp(notice, "3 条任务更新 · 打开通知"));
		assert(unlink(conf) == 0);
	}

	for (size_t i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i) {
		assert(!surface_open(&s, screens[i].width, screens[i].height, argv[1], atol(argv[2])));

		/* A short tip keeps the panel it has always had, at either edge
		 * of the dock, on every screen. */
		struct tip_panel panel = surface_dock_tip_panel(18, DESKTOP_DOCK_Y, 1, s.width);

		assert(panel.left == 18 && panel.top == DESKTOP_DOCK_Y - DOCK_TIP_ABOVE);
		assert(panel.width == DOCK_TIP_MIN);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y, 1, s.width);
		assert(panel.left == DESKTOP_WIDTH - DOCK_TIP_MIN - DOCK_TIP_EDGE);
		assert(panel.width == DOCK_TIP_MIN);

		/* Past the cap the panel stops growing — that alone is when the
		 * row is cut — and the screen still holds it, for a measurement
		 * whose product with the logical screen an int could not take. */
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, DOCK_TIP_MAX, s.width);
		assert(panel.width == DOCK_TIP_MAX);
		assert(panel.left >= 0 && panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, 1 << 21, s.width);
		assert(panel.width == DOCK_TIP_MAX);
		assert(panel.left >= 0 && panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, INT_MAX, s.width);
		assert(panel.width == DOCK_TIP_MAX);
		assert(panel.left >= 0 && panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);

		for (size_t t = 0; t < sizeof(tips) / sizeof(tips[0]); ++t)
			check(&s, tips[t].x, tips[t].text);

		/* A name of one glyph is measured exactly, too: the row drawn at
		 * the measured width is the whole glyph, one pixel less is not. */
		for (size_t g = 0; g < sizeof(singles) / sizeof(singles[0]); ++g) {
			int measured = surface_text_width(&s, 16, singles[g]);

			assert(measured >= 0);
			assert(row_alike(&s, singles[g], measured, 2 * DESKTOP_WIDTH));
			if (measured > 0)
				assert(!row_alike(&s, singles[g], measured - 1, 2 * DESKTOP_WIDTH));
		}
		surface_close(&s);
	}
	printf("Dock tips: %zu strings and %zu one-glyph names fit their panel complete at "
	       "1440x900 and at 1024x768 passed\n",
	       sizeof(tips) / sizeof(tips[0]), sizeof(singles) / sizeof(singles[0]));
	return 0;
}
