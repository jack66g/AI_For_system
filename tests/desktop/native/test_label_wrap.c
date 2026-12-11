/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_label_wrap.c - the rows label() gives a text.
 *
 * With more than one row to fill, the English tier breaks the text after a
 * space and never inside a word; the space a row breaks at is neither carried
 * to the start of the next row nor lost between two words of one row; a run
 * wider than a whole row -- a path, an address, a line of Chinese -- is cut
 * where the row ends; the last row ends in the ellipsis when words are left
 * after it. The Chinese tier keeps the rows it always had, rune behind rune,
 * and so does a row of one line in English. Each picture is held against the
 * same words drawn alone, one row each, pixel for pixel over the whole frame;
 * the rows the old rule gives are found here again from the advances of the
 * face, rune behind rune.
 *
 * The language is switched in the process, as the Language row of Settings
 * switches it. The user conf the switch is remembered in is a temporary file
 * under TMPDIR, never the real ~/.aikernel.
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "desktop_lang.h"
#include "surface.h"
#include "ui_lang.h"

#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

enum {
	WIDTH = 1440, HEIGHT = 240, SIZE = 16, PITCH = SIZE + 7, LINES = 2,
	X = 40, Y = 40, ROOM = 4000, COLOR = 0x203040,
};
#define ELLIPSIS "\xe2\x80\xa6"
#define HAN7 "\xe4\xb8\x80\xe4\xba\x8c\xe4\xb8\x89\xe5\x9b\x9b\xe4\xba\x94\xe5\x85\xad\xe4\xb8\x83"	/* 一 to 七 */
#define HAN3 "\xe5\x85\xab\xe4\xb9\x9d\xe5\x8d\x81"						/* 八九十: what HAN10 has past HAN7 */
#define HAN10 HAN7 HAN3
#define HAN4 "\xe4\xb8\xad\xe6\x96\x87\xe4\xb8\xad\xe6\x96\x87"				/* 中文中文 */

static struct surface got, want;
static int held;
static const char *tmp;		/* the private directory of the run */

/* The next rune of the UTF-8 text, and the bytes it took. */
static wchar_t next_rune(const char **at)
{
	const unsigned char *s = (const unsigned char *)*at;
	wchar_t rune = s[0];
	size_t n = 1;

	if (s[0] >= 0xc0 && s[0] < 0xe0) {
		rune = (wchar_t)((s[0] & 0x1f) << 6 | (s[1] & 0x3f));
		n = 2;
	} else if (s[0] >= 0xe0 && s[0] < 0xf0) {
		rune = (wchar_t)((s[0] & 0x0f) << 12 | (s[1] & 0x3f) << 6 | (s[2] & 0x3f));
		n = 3;
	} else if (s[0] >= 0xf0) {
		rune = (wchar_t)((s[0] & 0x07) << 18 | (s[1] & 0x3f) << 12 | (s[2] & 0x3f) << 6 | (s[3] & 0x3f));
		n = 4;
	}
	*at += n;
	return rune;
}

static int rune_advance(wchar_t rune)
{
	assert(!FT_Set_Pixel_Sizes(got.face, 0, SIZE));
	if (FT_Load_Char(got.face, (FT_ULong)rune, FT_LOAD_DEFAULT))
		return 0;
	return (int)(got.face->glyph->advance.x >> 6);
}

/* The pixels the text takes on one row. */
static int text_width(const char *text)
{
	int used = 0;

	while (*text)
		used += rune_advance(next_rune(&text));
	return used;
}

/* The leading runes of text that fit in width, each behind the ones before
 * it and with `reserve` kept free at the end of the row: where a row ends
 * when it does not break at spaces (label() keeps a glyph of its size for
 * the ellipsis on its last row while text is left). The text must not fit
 * whole. */
static char *fit(char *out, size_t cap, const char *text, int width, int reserve)
{
	const char *at = text;
	int used = 0;

	while (*at) {
		const char *here = at;
		int advance = rune_advance(next_rune(&at));

		if (used + advance + (*at ? reserve : 0) > width) {
			at = here;
			break;
		}
		used += advance;
	}
	assert(*at && (size_t)(at - text) < cap - 4);
	memcpy(out, text, (size_t)(at - text));
	out[at - text] = 0;
	return out;
}

/* What the last row shows of text: as far as the room of the ellipsis goes,
 * then the ellipsis. */
static char *cut(char *out, size_t cap, const char *text, int width)
{
	strcat(fit(out, cap, text, width, SIZE), ELLIPSIS);
	return out;
}

static void draw(int lines, int width, const char *text)
{
	memset(got.rgb, 0, (size_t)WIDTH * HEIGHT * 3);
	label(&got, X, Y, width, SIZE, lines, COLOR, text);
}

/* The frame drawn must be the first row's words from X, the second row's
 * words under them, and nothing else. */
static void rows_are(const char *first, const char *second)
{
	memset(want.rgb, 0, (size_t)WIDTH * HEIGHT * 3);
	if (first)
		label(&want, X, Y, ROOM, SIZE, 1, COLOR, first);
	if (second)
		label(&want, X, Y + PITCH, ROOM, SIZE, 1, COLOR, second);
	if (memcmp(got.rgb, want.rgb, (size_t)WIDTH * HEIGHT * 3)) {
		char path[160];

		/* Both pictures stay under TMPDIR for whoever looks into it. */
		if (snprintf(path, sizeof(path), "%s/wrap-drawn.png", tmp) > 0)
			(void)surface_publish(&got, path);
		if (snprintf(path, sizeof(path), "%s/wrap-expected.png", tmp) > 0)
			(void)surface_publish(&want, path);
		fprintf(stderr, "test_label_wrap: the rows are not \"%s\" / \"%s\" (wrap-drawn.png and "
			"wrap-expected.png under TMPDIR)\n", first ? first : "(none)", second ? second : "(none)");
		assert(0);
	}
	++held;
}

static void pick(const char *lang)
{
	char err[512];

	assert(desktop_lang_set(lang, err, sizeof(err)) == UI_LANG_OK);
	assert(desktop_lang_is_en() == !strcmp(lang, "en"));
}

int main(int argc, char **argv)
{
	static char a[64], b[64], text[96];
	char conf[160];
	int width, fd, n;

	assert(argc == 3);
	assert(setlocale(LC_CTYPE, "C.UTF-8"));
	tmp = getenv("TMPDIR");
	assert(tmp && tmp[0]);
	/* ---- isolation: the switch is remembered in a throwaway conf ---- */
	n = snprintf(conf, sizeof(conf), "%s/lang-XXXXXX", tmp);
	assert(n > 0 && (size_t)n < sizeof(conf));
	fd = mkstemp(conf);
	assert(fd >= 0);
	assert(!close(fd));
	assert(!setenv("UI_LANG_USER_CONF", conf, 1));
	unsetenv("UI_LANG_CONF");
	assert(!setenv("OCC_LANG", "en", 1));
	assert(!surface_open(&got, WIDTH, HEIGHT, argv[1], atol(argv[2])));
	assert(!surface_open(&want, WIDTH, HEIGHT, argv[1], atol(argv[2])));
	desktop_lang_init();
	assert(desktop_lang_is_en());

	/* ---- English, two rows ---- */
	/* The row breaks after a space: by pixels one more letter would have
	 * gone on it; the next row is the word alone, from X. */
	width = text_width("aaaa bbbb c");
	assert(!strcmp(fit(a, sizeof(a), "aaaa bbbb cccc dddd", width, 0), "aaaa bbbb c"));
	draw(LINES, width, "aaaa bbbb cccc dddd");
	rows_are("aaaa bbbb", "cccc dddd");
	/* The last row ends in the ellipsis behind a whole word, not two letters
	 * into it. */
	width = text_width("aaaa bbb");
	assert(!strcmp(fit(a, sizeof(a), "aaaa bbbb cccc", width, 0), "aaaa bbb"));
	draw(LINES, width, "aaaa bbbb cccc dddd");
	rows_are("aaaa", "bbbb" ELLIPSIS);
	/* A word that just fills the last row is cut where the room of the
	 * ellipsis ends, as label() always cut. */
	width = text_width("aaaa") + 3;
	snprintf(a, sizeof(a), "bbbb%s", ELLIPSIS);
	assert(strcmp(cut(b, sizeof(b), "bbbb", width), a));
	draw(LINES, width, "aaaa bbbb cccc dddd");
	rows_are("aaaa", cut(b, sizeof(b), "bbbb", width));
	/* A run wider than a row is cut where the row ends; what is left of it
	 * goes on under it, with the word after it. */
	width = text_width("aaaaaaaaaa");
	memset(text, 'a', 15);
	strcpy(text + 15, " bbbb");
	assert(!strcmp(fit(a, sizeof(a), text, width, 0), "aaaaaaaaaa"));
	draw(LINES, width, text);
	rows_are("aaaaaaaaaa", "aaaaa bbbb");
	/* The last row of a run: as far as the room of the ellipsis goes. */
	memset(text, 'a', 25);
	text[25] = 0;
	assert(!strcmp(fit(a, sizeof(a), text, width, 0), "aaaaaaaaaa"));
	draw(LINES, width, text);
	rows_are("aaaaaaaaaa", cut(b, sizeof(b), text + 10, width));
	/* A line feed ends its row; the next one starts with the word. */
	draw(LINES, text_width("aaaa bbbb"), "aaaa\nbbbb cccc");
	rows_are("aaaa", "bbbb cccc");
	/* Words of two scripts break at the space between them. */
	width = text_width(HAN4) + text_width("Eng");
	draw(LINES, width, HAN4 " English words");
	rows_are(HAN4, text_width("English words") <= width ? "English words" : "English" ELLIPSIS);
	/* A row of one line is cut where its room ends, words or not. */
	width = text_width("aaaa bb") + 1;
	draw(1, width, "aaaa bbbb cccc");
	rows_are(cut(a, sizeof(a), "aaaa bbbb cccc", width), NULL);

	/* ---- Chinese: the rows it always had, rune behind rune ---- */
	pick("zh");
	width = text_width("aaaa bbbb c");
	draw(LINES, width, "aaaa bbbb cccc dddd");
	assert(!strcmp(fit(a, sizeof(a), "aaaa bbbb cccc dddd", width, 0), "aaaa bbbb c"));
	rows_are(a, "ccc dddd");
	/* A line of Chinese, seven runes to a row. */
	width = text_width(HAN7);
	assert(!strcmp(fit(a, sizeof(a), HAN10, width, 0), HAN7));
	draw(LINES, width, HAN10);
	rows_are(a, HAN3);
	strcpy(b, a);

	/* ---- English again: with no space to break at, the same rows ---- */
	pick("en");
	draw(LINES, width, HAN10);
	rows_are(b, HAN3);

	surface_close(&got);
	surface_close(&want);
	assert(!unlink(conf));
	printf("test_label_wrap: %d pictures held; English rows break after a space, the Chinese tier keeps "
	       "its rows\n", held);
	return 0;
}
