/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_label_audit_cut.c - which rows the label audit writes down as cut.
 *
 * The audit (tests/desktop/native/label_audit.c, linked here around label(),
 * surface_caption() and every glyph load with the same --wrap flags the audit
 * build of the desktop uses) writes a "cut" line for a row whose words did
 * not fit the box they were given. The ellipsis it writes down for is the one
 * label() and surface_caption() draw on their own; an ellipsis the text
 * itself carries -- at the end of a sentence, or with the spaces and line
 * ends after it that the tiers drop -- is drawn because the text says so, and
 * the row it ends must not be written down. The cases here put both on the
 * real face, in both languages, on one and two rows, and read the trace: a
 * text that fits is no cut, however many ellipses of its own it carries, and
 * a text whose words take more room than the box has is one.
 *
 * The language is switched in the process, as the Language row of Settings
 * switches it. The user conf the switch is remembered in is a temporary file
 * under TMPDIR, never the real ~/.aikernel, and the trace is a file there too.
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "desktop_lang.h"
#include "surface.h"
#include "ui_lang.h"

#include <assert.h>
#include <fcntl.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum {
	WIDTH = 1440, HEIGHT = 240, SIZE = 16,
	X = 40, Y = 40, ROOM = 4000, COLOR = 0x203040,
};
#define ELLIPSIS "\xe2\x80\xa6"
#define HAN4 "\xe4\xb8\x80\xe4\xba\x8c\xe4\xb8\x89\xe5\x9b\x9b"	/* 一二三四 */
#define HAN10 HAN4 "\xe4\xba\x94\xe5\x85\xad\xe4\xb8\x83\xe5\x85\xab\xe4\xb9\x9d\xe5\x8d\x81"	/* 五六七八九十 */
#define ZH_SETUP "\xe8\xae\xbe\xe7\xbd\xae\xe5\xae\x8c\xe6\x88\x90"	/* 设置完成 */
#define ZH_NEXT "\xe7\xbb\xa7\xe7\xbb\xad"				/* 继续 */

static struct surface s;
static int total, bad;
static char trace[160];		/* the file the audit writes the rows to */
static char conf[160];
static const char *tmp;		/* the private directory of the run */

/* The pixels text takes on one row here, at the size the rows are drawn. */
static int text_width(const char *text)
{
	return surface_text_width(&s, SIZE, text);
}

/* The "cut" lines the audit wrote for what was drawn last. */
static int cut_lines(void)
{
	FILE *f = fopen(trace, "r");
	char buf[512];
	int found = 0;

	assert(f);
	while (fgets(buf, sizeof(buf), f))
		if (!strncmp(buf, "cut\t", 4))
			++found;
	fclose(f);
	return found;
}

static int draw(int lines, int width, const char *text)
{
	assert(!truncate(trace, 0));
	label(&s, X, Y, width, SIZE, lines, COLOR, text);
	return cut_lines();
}

static int draw_caption(int lines, int width, const char *text)
{
	assert(!truncate(trace, 0));
	surface_caption(&s, X, Y, width, SIZE, lines, COLOR, 0xf4f7f9, text);
	return cut_lines();
}

static void hold(const char *what, int want, int got)
{
	++total;
	if (want != got) {
		++bad;
		fprintf(stderr, "test_label_audit_cut: %s wrote %d cut line(s), expected %d\n",
			what, got, want);
	} else {
		printf("test_label_audit_cut: ok %s (%d cut line(s))\n", what, got);
	}
}

static void pick(const char *lang)
{
	char err[512];

	assert(desktop_lang_set(lang, err, sizeof(err)) == UI_LANG_OK);
	assert(desktop_lang_is_en() == !strcmp(lang, "en"));
}

int main(int argc, char **argv)
{
	char text[96];
	int width;

	assert(argc == 3);
	assert(setlocale(LC_CTYPE, "C.UTF-8"));
	tmp = getenv("TMPDIR");
	assert(tmp && tmp[0]);
	/* ---- isolation: the switch is remembered in a throwaway conf ---- */
	assert(snprintf(conf, sizeof(conf), "%s/label-audit-XXXXXX", tmp) > 0);
	int fd = mkstemp(conf);

	assert(fd >= 0);
	assert(!close(fd));
	assert(!setenv("UI_LANG_USER_CONF", conf, 1));
	unsetenv("UI_LANG_CONF");
	assert(!setenv("OCC_LANG", "zh", 1));
	unsetenv("AIK_LABEL_ALL");
	unsetenv("AIK_FRAME_SIZE");
	assert(!surface_open(&s, WIDTH, HEIGHT, argv[1], atol(argv[2])));
	desktop_lang_init();
	assert(snprintf(trace, sizeof(trace), "%s/label-audit-trace", tmp) > 0);
	fd = open(trace, O_RDONLY | O_CREAT, 0600);
	assert(fd >= 0);
	assert(!close(fd));
	assert(!setenv("AIK_LABEL_TRACE", trace, 1));

	/* ---- Chinese, one row ---- */
	pick("zh");
	/* An ellipsis the sentence itself carries, in the middle, fits. */
	width = text_width(ZH_SETUP ELLIPSIS ZH_NEXT) + 48;
	hold("zh, one row, an ellipsis of its own in the middle", 0,
	     draw(1, width, ZH_SETUP ELLIPSIS ZH_NEXT));
	/* The sentence ends in its own ellipsis: the last glyph asked for is
	 * that one, and the row is whole -- no cut. */
	width = text_width(ZH_SETUP ELLIPSIS) + 48;
	hold("zh, one row, the sentence ends in its own ellipsis", 0,
	     draw(1, width, ZH_SETUP ELLIPSIS));
	/* A text with no room for its words is a cut, and stays one: the box
	 * holds four of the ten glyphs, the rest ends behind the ellipsis
	 * label() draws. */
	width = text_width(HAN4);
	hold("zh, one row, no room for the words", 1,
	     draw(1, width, HAN10));

	/* ---- Chinese, two rows: the line feed ends a row without a glyph ---- */
	/* The first row ends in the ellipsis of the text itself, the line feed
	 * after it is dropped, and no more bytes are left: no cut. */
	width = text_width(ZH_SETUP ELLIPSIS) + 48;
	hold("zh, two rows, the first row ends in its own ellipsis", 0,
	     draw(2, width, ZH_SETUP ELLIPSIS "\n"));
	/* The ellipsis stands inside the text, rows follow it: no cut. */
	snprintf(text, sizeof(text), ZH_SETUP ELLIPSIS "\n" ZH_NEXT);
	width = text_width(text) + 48;
	hold("zh, two rows, an ellipsis of its own inside the text", 0,
	     draw(2, width, text));

	/* ---- the caption draws its own rows out of the same words ---- */
	width = text_width(ZH_SETUP ELLIPSIS) + 48;
	hold("zh caption, the text ends in its own ellipsis", 0,
	     draw_caption(1, width, ZH_SETUP ELLIPSIS));

	/* ---- English ---- */
	pick("en");
	/* A row of one line cuts where the room ends, words or not; the three
	 * full stops of the text itself are no ellipsis of a cut. */
	width = text_width("loading...") + 48;
	hold("en, one row, three full stops of the text itself", 0,
	     draw(1, width, "loading..."));
	/* An ellipsis the text itself carries, in the middle: no cut. */
	width = text_width("setup...done") + 48;
	hold("en, one row, an ellipsis of its own in the middle", 0,
	     draw(1, width, "setup...done"));
	/* The text ends in its own ellipsis: no cut. */
	width = text_width("setup done" ELLIPSIS) + 48;
	hold("en, one row, the text ends in its own ellipsis", 0,
	     draw(1, width, "setup done" ELLIPSIS));
	/* Two rows break after a space; the space and the line feed behind the
	 * last word are dropped, and the ellipsis the text ends in stays its
	 * own: no cut. */
	width = text_width("setup done" ELLIPSIS) + 48;
	hold("en, two rows, the text ends in its own ellipsis and a line end", 0,
	     draw(2, width, "setup done" ELLIPSIS " \n"));
	/* Words with no room on the last row: the ellipsis behind them is the
	 * one label() drew. */
	width = text_width("aaaa bbb");
	hold("en, two rows, no room for the words", 1,
	     draw(2, width, "aaaa bbbb cccc dddd"));

	surface_close(&s);
	assert(!unlink(trace));
	assert(!unlink(conf));
	if (bad) {
		fprintf(stderr, "test_label_audit_cut: %d of %d cases wrong: a row is a cut "
			"only when its words asked for more ellipsis than the text itself holds\n",
			bad, total);
		return 1;
	}
	printf("test_label_audit_cut: %d cases; a text that fits is no cut, however many "
		"ellipses of its own it carries, and a text with no room is one\n", total);
	return 0;
}
