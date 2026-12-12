/* SPDX-License-Identifier: GPL-2.0 */
/*
 * rows_probe.c - what a label of the trace really fills, for the layout walk.
 *
 * Linked with surface.c and desktop_lang.c alone (test_en_layout.py builds
 * it and feeds it): for the arguments the walk read from a row of the label
 * trace it draws that label with the very code the desktop draws with, and
 * answers what the ink covered -- the rows the text filled and the box of
 * the ink. The walk holds the labels of a page against each other with
 * these answers: two labels whose ink overlaps are drawn over each other,
 * which the count of cut rows cannot see, since a text can fill all of the
 * rows it was given and still end whole, without an ellipsis.
 *
 * One query per line on stdin:
 *
 *   SIZE LINES BOX LANG<TAB>TEXT
 *
 * SIZE the pixel size of the glyphs, LINES the rows the label had, BOX the
 * width of the box the label was given (pixels, as the trace writes them),
 * LANG en or zh (the tier decides how the rows break), TEXT the text with
 * its tab, newline, carriage return and backslash escaped the way the trace
 * writes it. The answer is one line:
 *
 *   ROWS X0 Y0 X1 Y1
 *
 * ROWS the bands of ink the rows made, X0 Y0 X1 Y1 the box of the ink, its
 * right and bottom edges one past the last inked pixel, drawn at PAD,PAD of
 * a canvas of its own (the walk moves the box onto the place of the label).
 * A text that inks nothing answers 0 0 0 0 0.
 */
#define _POSIX_C_SOURCE 200809L
#include "desktop_lang.h"
#include "surface.h"
#include "ui_lang.h"

#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { CANVAS_W = 2400, CANVAS_H = 1600, PAD = 60, INK = 0x0000ff };

static struct surface canvas;

/* The escapes of the trace: backslash, tab, newline and carriage return
 * stand behind a backslash; any other backslash keeps the character after
 * it, as label_audit.c wrote it. */
static void unescape(char *text)
{
	char *out = text;

	while (*text) {
		if (*text == '\\' && text[1]) {
			switch (text[1]) {
			case '\\': *out++ = '\\'; break;
			case 't': *out++ = '\t'; break;
			case 'n': *out++ = '\n'; break;
			case 'r': *out++ = '\r'; break;
			default: *out++ = '\\'; *out++ = text[1]; break;
			}
			text += 2;
		} else {
			*out++ = *text++;
		}
	}
	*out = 0;
}

int main(int argc, char **argv)
{
	static char line[8192], err[512];
	char conf[160];
	int fd, n;

	assert(argc == 3);
	assert(setlocale(LC_CTYPE, "C.UTF-8"));
	n = snprintf(conf, sizeof(conf), "%s/rows-probe-lang-XXXXXX",
		     getenv("TMPDIR") && getenv("TMPDIR")[0] ? getenv("TMPDIR") : "/tmp");
	assert(n > 0 && (size_t)n < sizeof(conf));
	fd = mkstemp(conf);
	assert(fd >= 0);
	assert(!close(fd));
	assert(!setenv("UI_LANG_USER_CONF", conf, 1));
	unsetenv("UI_LANG_CONF");
	assert(!setenv("OCC_LANG", "en", 1));
	assert(!surface_open(&canvas, CANVAS_W, CANVAS_H, argv[1], atol(argv[2])));
	desktop_lang_init();

	while (fgets(line, sizeof(line), stdin)) {
		char *at = line, *tab, *lang, *text;
		int size, lines, box, x0 = 0, y0 = 0, x1 = -1, y1 = -1, bands = 0, run = 0, have = 0;
		int y;

		size = (int)strtol(at, &at, 10);
		lines = (int)strtol(at, &at, 10);
		box = (int)strtol(at, &at, 10);
		while (*at == ' ')
			++at;
		tab = strchr(at, '\t');
		assert(tab);
		*tab = 0;
		lang = at;
		text = tab + 1;
		tab = text + strlen(text);
		while (tab > text && (tab[-1] == '\n' || tab[-1] == '\r'))
			*--tab = 0;
		unescape(text);
		assert(desktop_lang_set(lang, err, sizeof(err)) == UI_LANG_OK);

		memset(canvas.rgb, 0, (size_t)CANVAS_W * CANVAS_H * 3);
		label(&canvas, PAD, PAD, box, size, lines, INK, text);
		for (y = 0; y < CANVAS_H; ++y) {
			const unsigned char *row = canvas.rgb + 3 * (size_t)y * CANVAS_W;
			int inked = 0, x;

			for (x = 0; x < CANVAS_W; ++x, row += 3) {
				if (row[0] | row[1] | row[2]) {
					inked = 1;
					if (!have || x < x0)
						x0 = x;
					if (!have || x > x1)
						x1 = x;
					if (!have) {
						y0 = y;
						have = 1;
					}
					y1 = y;
				}
			}
			if (inked)
				run = 1;
			else if (run) {
				++bands;
				run = 0;
			}
		}
		if (run)
			++bands;
		printf("%d %d %d %d %d\n", have ? bands : 0, x0, y0, have ? x1 + 1 : 0, have ? y1 + 1 : 0);
		fflush(stdout);
	}
	return 0;
}
