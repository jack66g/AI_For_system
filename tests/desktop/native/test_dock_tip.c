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
 * The scene of the canvas floor is held here too: the line of words the frame
 * keeps under the dock, and the tips of the icons whose panels share that
 * air — the line drawn as canvas_frame draws it and the tip as dock_tip draws
 * it, each alone on the cleared frame, the two boxes of ink held apart, in
 * both tiers and at both ratios.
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

/* The line of words the canvas keeps on show under the dock once a look is
 * saved, and the air the frame draws it in. These mirror canvas_ui.c, which
 * draws the line at these very values and works the rect of its words out the
 * way scene_checks() does below. */
enum {
	LINE_X = 54, LINE_Y = 805, LINE_SIZE = 16, LINE_BOX = 1332, LINE_UNDER = 8,
	LINE_WARN = 0xf4d2a7, LINE_TIP_INK = 0xf2f4ef, LINE_PAPER = 0x182830,
	LINE_WORDS = 16, LINE_RADIUS = 8,
};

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
	struct tip_panel panel = surface_dock_tip_panel(x, DESKTOP_DOCK_Y, measured, s->width, NULL);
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

/* Two boxes of ink, edges half open, on one frame: true when they share no
 * pixel. Two rows of words on one place are two rows lost. */
static int boxes_apart(int lx0, int ly0, int lx1, int ly1, int tx0, int ty0, int tx1, int ty1)
{
	return lx0 >= tx1 || tx0 >= lx1 || ly0 >= ty1 || ty0 >= ly1;
}

/* The box of the ink the frame holds: every lit pixel, edges inclusive. */
static void ink_box(struct surface *s, int *x0, int *y0, int *x1, int *y1)
{
	*x0 = s->width;
	*y0 = s->height;
	*x1 = *y1 = -1;
	for (int y = 0; y < s->height; ++y) {
		const unsigned char *row = s->rgb + (size_t)y * s->width * 3;

		for (int x = 0; x < s->width; ++x) {
			if (row[x * 3] | row[x * 3 + 1] | row[x * 3 + 2]) {
				if (x < *x0)
					*x0 = x;
				if (x > *x1)
					*x1 = x;
				if (y < *y0)
					*y0 = y;
				if (y > *y1)
					*y1 = y;
			}
		}
	}
}

/* A panel and a row of words the way canvas_ui.c draws them: logical pixels of
 * the screen the surface scales to, the row at the size the frame would set. */
static void scene_panel(struct surface *s, int x, int y, int width, int height, int radius,
			uint32_t color)
{
	int left = x * s->width / DESKTOP_WIDTH, top = y * s->height / DESKTOP_HEIGHT;

	box(s, left, top, (x + width) * s->width / DESKTOP_WIDTH - left,
	    (y + height) * s->height / DESKTOP_HEIGHT - top,
	    radius * s->width / DESKTOP_WIDTH, color);
}

static void scene_words(struct surface *s, int x, int y, int width, int size, uint32_t color,
			const char *text)
{
	int actual = (size * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH;

	label(s, x * s->width / DESKTOP_WIDTH, y * s->height / DESKTOP_HEIGHT,
	      width * s->width / DESKTOP_WIDTH, actual < 1 ? 1 : actual, 1, color, text);
}

/* The scene of the canvas floor: the line under the dock on show, and one tip
 * of the dock open in the same air. The tips of the two entries at the left
 * edge and of the Files task at the left of the task area reach the line; the
 * tips of the tray do not. */
static void scene_checks(struct surface *s)
{
	static const struct { int x; const char *tip; } near_line[] = {
		{ 18, "应用 · M" },
		{ 74, "画布总览 · D" },
		{ 160, "文件 · F" },
	};
	static const struct { int x; const char *tip; } far_side[] = {
		{ DESKTOP_DOCK_NET_X, "本地网络已连接" },
		{ DESKTOP_DOCK_SETTINGS_X, "设置 · F10" },
	};
	const char *line = L_("外观已保存，可从版本历史恢复。");
	struct tip_block under;
	int lx0, ly0, lx1, ly1;

	/* The rect of the line, worked out the way dock_tip works it out: where
	 * its words reach (surface_text_width at the size of the line, back in
	 * the logical pixels of this screen), and the row they stand on with the
	 * room the glyphs reach under it. */
	int wide = surface_text_width(s, LINE_SIZE, line);

	assert(wide > 0);
	under.left = LINE_X;
	under.top = LINE_Y;
	under.right = LINE_X + (wide * DESKTOP_WIDTH + s->width - 1) / s->width;
	if (under.right > LINE_X + LINE_BOX + LINE_SIZE)
		under.right = LINE_X + LINE_BOX + LINE_SIZE;
	under.bottom = LINE_Y + LINE_SIZE + LINE_UNDER;

	/* The line alone, the way the frame draws it. */
	memset(s->rgb, 0, (size_t)s->width * s->height * 3);
	scene_words(s, LINE_X, LINE_Y, LINE_BOX, LINE_SIZE, LINE_WARN, line);
	ink_box(s, &lx0, &ly0, &lx1, &ly1);
	assert(lx1 >= lx0 && ly1 >= ly0);
	assert(ly0 >= LINE_Y * s->height / DESKTOP_HEIGHT);

	for (size_t t = 0; t < sizeof(near_line) / sizeof(near_line[0]); ++t) {
		int words = surface_text_width(s, LINE_WORDS, near_line[t].tip);
		struct tip_panel tip = surface_dock_tip_panel(near_line[t].x, DESKTOP_DOCK_Y, words, s->width, &under);
		struct tip_panel bare = surface_dock_tip_panel(near_line[t].x, DESKTOP_DOCK_Y, words, s->width, NULL);
		int tx0, ty0, tx1, ty1;

		assert(words > 0);
		assert(tip.width >= DOCK_TIP_MIN);
		memset(s->rgb, 0, (size_t)s->width * s->height * 3);
		scene_panel(s, tip.left, tip.top, tip.width, DOCK_TIP_HEIGHT, LINE_RADIUS, LINE_PAPER);
		scene_words(s, tip.left + DOCK_TIP_BEFORE, tip.top + 9, tip.width - DOCK_TIP_PAD,
			    LINE_WORDS, LINE_TIP_INK, near_line[t].tip);
		ink_box(s, &tx0, &ty0, &tx1, &ty1);
		assert(tx1 >= tx0);
		/* The panel the tip opens must not lie over the ink of the line:
		 * the bubble behind the words is what covers them. */
		assert(boxes_apart(lx0, ly0, lx1 + 1, ly1 + 1, tx0, ty0, tx1 + 1, ty1 + 1));
		assert(tip.top >= 0 && tip.left >= 0);
		assert(tip.left + tip.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
		assert(tip.top + DOCK_TIP_HEIGHT <= DESKTOP_HEIGHT);
		/* The line moves a tip no further than off the line: where it
		 * starts and how wide it opens are the panel's own business. */
		assert(tip.left == bare.left && tip.width == bare.width);
	}

	for (size_t t = 0; t < sizeof(far_side) / sizeof(far_side[0]); ++t) {
		int words = surface_text_width(s, LINE_WORDS, far_side[t].tip);
		struct tip_panel tip = surface_dock_tip_panel(far_side[t].x, DESKTOP_DOCK_Y, words, s->width, &under);
		struct tip_panel bare = surface_dock_tip_panel(far_side[t].x, DESKTOP_DOCK_Y, words, s->width, NULL);

		/* The line never reaches the tray: the panel keeps the place it
		 * always drew at. */
		assert(tip.left == bare.left && tip.top == bare.top && tip.width == bare.width);
	}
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
		struct tip_panel panel = surface_dock_tip_panel(18, DESKTOP_DOCK_Y, 1, s.width, NULL);

		assert(panel.left == 18 && panel.top == DESKTOP_DOCK_Y - DOCK_TIP_ABOVE);
		assert(panel.width == DOCK_TIP_MIN);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y, 1, s.width, NULL);
		assert(panel.left == DESKTOP_WIDTH - DOCK_TIP_MIN - DOCK_TIP_EDGE);
		assert(panel.width == DOCK_TIP_MIN);

		/* Past the cap the panel stops growing — that alone is when the
		 * row is cut — and the screen still holds it, for a measurement
		 * whose product with the logical screen an int could not take. */
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, DOCK_TIP_MAX, s.width, NULL);
		assert(panel.width == DOCK_TIP_MAX);
		assert(panel.left >= 0 && panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, 1 << 21, s.width, NULL);
		assert(panel.width == DOCK_TIP_MAX);
		assert(panel.left >= 0 && panel.left + panel.width <= DESKTOP_WIDTH - DOCK_TIP_EDGE);
		panel = surface_dock_tip_panel(DESKTOP_DOCK_IME_X, DESKTOP_DOCK_Y, INT_MAX, s.width, NULL);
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

		/* The scene of the canvas floor, in the tier the block above
		 * left the words in. */
		scene_checks(&s);
		surface_close(&s);
	}

	/* The scene once more in the english tier, whose sentence on the line
	 * runs longer than the chinese one. */
	assert(desktop_lang_set("en", NULL, 0) == UI_LANG_OK);
	for (size_t i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i) {
		assert(!surface_open(&s, screens[i].width, screens[i].height, argv[1], atol(argv[2])));
		scene_checks(&s);
		surface_close(&s);
	}
	printf("Dock tips: %zu strings and %zu one-glyph names fit their panel complete, and the "
	       "line under the dock holds no tip, at 1440x900 and at 1024x768 in both tiers passed\n",
	       sizeof(tips) / sizeof(tips[0]), sizeof(singles) / sizeof(singles[0]));
	return 0;
}
