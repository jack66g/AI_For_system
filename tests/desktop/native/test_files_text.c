/* SPDX-License-Identifier: GPL-2.0 */
/* The text boxes of the Files window while the input method composes. First
 * the layout arithmetic on its own, which needs no font: a composition goes
 * in where committing it would put it, at the start of a selection it will
 * replace, and that selection stays out of the line meanwhile, whatever the
 * room the box has. Then the rename box drawn for real: the composition must
 * not land on the name it is about to replace, the rest of the line and the
 * caret keep their places, a box without a selection draws as it always did,
 * and cancelling the composition brings the old picture back whole. The font
 * arrives as arguments, as the previews take it. */
#define _POSIX_C_SOURCE 200809L
#include "files_ui_text.h"
#include "surface.h"

#include <stdlib.h>
#include <string.h>

static int checks, failed;

#define CHECK(condition, what, ...) do {		\
	++checks;					\
	if (!(condition)) {				\
		++failed;				\
		printf("FAIL line %d: " what "\n", __LINE__, ##__VA_ARGS__); \
	}						\
} while (0)

#define CHECK_I(got, want, what) do {			\
	long long got_ = (long long)(got), want_ = (long long)(want);	\
	++checks;						\
	if (got_ != want_) {					\
		++failed;					\
		printf("FAIL line %d: %s: got %lld, want %lld\n", __LINE__, what, got_, want_); \
	}							\
} while (0)

/* The colours of the name box, picked so every painter tells: the ink and
 * the caret are even and dark, the paper even and light, the selection a
 * dark teal, the composition a light one. */
static const struct files_text_style rename_style = { 0x101010, 0xf7f7f2, 0x8a9a8a, 0x1f4040,
						      0x9aa39a, 0x007f7f, 17 };
/* The room behind the window, distinct from every painter of the box. */
#define BEHIND 0x30

/* -------------------------------------------------------------------------
 * The layout arithmetic, no font
 * ------------------------------------------------------------------------- */

/* One case: the widths stand for what a face would measure, and the plan has
 * to place the composition, the hidden selection, the scroll and the caret. */
static void plan_case(const char *what, const struct files_text *box, int composing, int caret_width,
		      int sel_from, int sel_to, int text_width, int composed, int room, int pad,
		      size_t head, size_t tail, int hidden, int scroll, int caret_x, int total)
{
	struct files_text_plan got = files_text_plan(box, composing, caret_width, sel_from, sel_to, text_width,
						     composed, room, pad);

	CHECK_I(got.head, (long long)head, what);
	CHECK_I(got.tail, (long long)tail, what);
	CHECK_I(got.hidden, hidden, what);
	CHECK_I(got.scroll, scroll, what);
	CHECK_I(got.caret_x, caret_x, what);
	CHECK_I(got.total, total, what);
}

static void test_plan(void)
{
	char text[32];
	struct files_text box;

	printf("== the layout of a composing box\n");
	/* A whole name composing over it, the rename box with room to spare:
	 * the composition starts where committing it would, the name stays
	 * out of the line, the caret sits behind the composition and nothing
	 * scrolls. */
	files_text_init(&box, text, sizeof(text));
	files_text_set(&box, "文件");
	files_text_select_all(&box);
	plan_case("select-all composing, room to spare", &box, 1, 34, 0, 34, 34, 60, 200, 10,
		  0, 6, 1, 0, 60, 60);
	/* The same against the wall: the line scrolls only as far as there is
	 * line behind the composition to scroll in. */
	plan_case("select-all composing, against the wall", &box, 1, 34, 0, 34, 34, 60, 45, 10,
		  0, 6, 1, 15, 60, 60);
	/* A file keeps its extension: the name before the dot is selected and
	 * the dot with the rest of the line follows the composition. */
	files_text_set(&box, "新建文件夹.txt");
	box.anchor = 0;
	box.cursor = 15;
	plan_case("the basename composing, extension in line", &box, 1, 85, 0, 85, 119, 60, 200, 10,
		  0, 15, 1, 0, 60, 94);
	/* A selection gathered leftwards from the middle: what is drawn is
	 * the line with that stretch left out. */
	box.anchor = 4;
	box.cursor = 15;
	plan_case("a selection in the middle composing", &box, 1, 85, 20, 85, 119, 60, 200, 10,
		  4, 15, 1, 0, 80, 114);
	/* A selection taken right to left: the plan reads it the same. */
	files_text_set(&box, "文件");
	box.anchor = 6;
	box.cursor = 0;
	plan_case("selection taken right to left", &box, 1, 0, 0, 34, 34, 60, 200, 10,
		  0, 6, 1, 0, 60, 60);
	/* A caret the box never clamped stays safe all the same. */
	box.anchor = 0;
	box.cursor = 9;
	plan_case("a caret past the end composing", &box, 1, 99, 0, 34, 34, 60, 200, 10,
		  0, 6, 1, 0, 60, 60);
	/* No selection, composing into the line as ever: the composition sits
	 * before the caret and the old arithmetic holds. */
	files_text_set(&box, "test");
	plan_case("no selection composing, room to spare", &box, 1, 44, 44, 44, 44, 60, 200, 10,
		  4, 4, 0, 0, 104, 104);
	plan_case("no selection composing, cap binds", &box, 1, 44, 44, 44, 44, 60, 100, 10,
		  4, 4, 0, 4, 104, 104);
	/* The composition cancelled, or not begun: the selection is back in
	 * the line and the caret is where it always was. */
	files_text_set(&box, "文件");
	files_text_select_all(&box);
	plan_case("selection without a composition", &box, 0, 34, 0, 34, 34, 0, 200, 10,
		  6, 6, 0, 0, 34, 34);
	plan_case("selection without a composition, cap binds", &box, 0, 34, 0, 34, 34, 0, 30, 10,
		  6, 6, 0, 4, 34, 34);
	/* An empty box composing: nothing to hide, nothing to scroll. */
	files_text_set(&box, "");
	plan_case("empty box composing", &box, 1, 0, 0, 0, 0, 60, 200, 10,
		  0, 0, 0, 0, 60, 60);
	plan_case("empty box composing, against the wall", &box, 1, 0, 0, 0, 0, 60, 40, 10,
		  0, 0, 0, 20, 60, 60);
}

/* -------------------------------------------------------------------------
 * The rename box drawn for real
 * ------------------------------------------------------------------------- */

static void clear_surface(struct surface *s)
{
	memset(s->rgb, BEHIND, (size_t)s->width * s->height * 3);
}

static void draw_box(struct surface *s, const struct files_text *box, int focused, const char *preedit)
{
	clear_surface(s);
	files_text_draw(s, box, 20, 20, 400, 36, &rename_style, focused, NULL, preedit);
}

/* An even pixel well below the paper: ink, caret, or the ink of the hidden
 * name over whatever was under it. Blends too faint to tell stay out. */
static int grey_ink(const struct surface *s, int x, int y)
{
	const unsigned char *p = s->rgb + 3 * ((size_t)y * s->width + x);
	int r = p[0], g = p[1], b = p[2];

	return abs(r - g) < 14 && abs(g - b) < 14 && (r + g + b) / 3 < 0xa8;
}

/* A pixel the composition painted strongly: the teal keeps red down however
 * much paper it is blended with. */
static int teal_ink(const struct surface *s, int x, int y)
{
	const unsigned char *p = s->rgb + 3 * ((size_t)y * s->width + x);

	return p[1] - p[0] >= 40 && p[2] - p[0] >= 40;
}

static int count_in(const struct surface *s, int x0, int x1, int y0, int y1, int teal)
{
	int count = 0;

	for (int y = y0; y < y1; ++y)
		for (int x = x0; x < x1; ++x)
			count += teal ? teal_ink(s, x, y) : grey_ink(s, x, y);
	return count;
}

/* The band of rows the glyphs and the caret cross, inside the box edges. */
#define ROW0 26
#define ROW1 50

static int exact_in(const struct surface *s, uint32_t rgb)
{
	int count = 0;

	for (int i = 0; i < s->width * s->height; ++i) {
		const unsigned char *p = s->rgb + 3 * (size_t)i;

		count += ((uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2]) == rgb;
	}
	return count;
}

static void test_pixels(struct surface *s, const char *font, long face)
{
	char buf[64];
	struct files_text box;
	unsigned char *picture;
	size_t w_name, w_pinyin, w_rest;
	const int x0 = 20 + 10;		/* the left of the line: the box at 20 with its pad */

	printf("== the rename box drawn\n");
	CHECK(surface_open(s, DESKTOP_WIDTH, DESKTOP_HEIGHT, font, face) == 0, "a surface with the font opens");
	if (!s->face)
		return;
	/* The widths the assertions lean on, at the size the box draws at. */
	w_name = (size_t)files_text_width(s, 17, "abc", 0, 3);
	w_pinyin = (size_t)files_text_width(s, 17, "xin", 0, 3);
	w_rest = (size_t)files_text_width(s, 17, ".def", 0, 4);
	CHECK(w_name > 12 && w_pinyin > 12 && w_rest > 12,
	      "the face measures the name, the composition and the extension: %zu %zu %zu",
	      w_name, w_pinyin, w_rest);

	/* A selected name without a composition: the bar and the name in it. */
	files_text_init(&box, buf, sizeof(buf));
	files_text_set(&box, "abc");
	files_text_select_all(&box);
	draw_box(s, &box, 1, NULL);
	CHECK(count_in(s, x0 + 1, x0 + (int)w_name - 1, ROW0, ROW1, 0) > 0, "the selected name is drawn");
	CHECK(exact_in(s, rename_style.selection) > 0, "the selection bar is drawn");
	picture = malloc((size_t)s->width * s->height * 3);
	CHECK(picture && (memcpy(picture, s->rgb, (size_t)s->width * s->height * 3), 1),
	      "the picture is kept");

	/* The same box composing: the composition takes the name's place from
	 * its first byte, the name and its bar are out of the line, the caret
	 * sits behind the composition and the rest of the name's place stays
	 * empty. */
	draw_box(s, &box, 1, "xin");
	CHECK(count_in(s, x0 + (int)w_pinyin + 2, x0 + (int)w_name, ROW0, ROW1, 0) == 0,
	      "no trace of the name behind the composition");
	CHECK(exact_in(s, rename_style.selection) == 0, "no bar over the hidden name");
	CHECK(count_in(s, x0, x0 + (int)w_name, ROW0, ROW1, 1) > 0,
	      "the composition starts inside the name's place, not after it");
	CHECK(count_in(s, x0 + (int)w_pinyin - 1, x0 + (int)w_pinyin + 3, ROW0, ROW1, 0) > 0,
	      "the caret follows the composition");

	/* The composition cancelled: the old picture back, byte for byte. */
	draw_box(s, &box, 1, NULL);
	CHECK(memcmp(picture, s->rgb, (size_t)s->width * s->height * 3) == 0,
	      "cancelling the composition restores the picture");
	free(picture);

	/* A file keeps its extension: the basename hides behind the
	 * composition, the dot with the rest follows it, the caret between. */
	files_text_set(&box, "abc.def");
	box.anchor = 0;
	box.cursor = 3;
	draw_box(s, &box, 1, "xin");
	/* The basename is hidden from the line: where the composition and the
	 * caret stand now, its own glyphs would be. */
	CHECK(count_in(s, x0 + 1, x0 + (int)w_pinyin - 1, ROW0, ROW1, 0) == 0, "the basename is hidden");
	CHECK(exact_in(s, rename_style.selection) == 0, "no bar over the hidden basename");
	CHECK(count_in(s, x0, x0 + (int)w_name, ROW0, ROW1, 1) > 0, "the composition starts at the selection");
	CHECK(count_in(s, x0 + (int)w_pinyin - 1, x0 + (int)w_pinyin + 3, ROW0, ROW1, 0) > 0,
	      "the caret sits between the composition and the extension");
	CHECK(count_in(s, x0 + (int)w_pinyin + 2, x0 + (int)(w_pinyin + w_rest), ROW0, ROW1, 0) > 0,
	      "the extension is drawn after the composition");

	/* No selection, composing at the caret as the box always did: the
	 * composition after the text, nothing moved to the start. */
	files_text_set(&box, "abc");
	draw_box(s, &box, 1, "xin");
	CHECK(count_in(s, x0, x0 + (int)w_name, ROW0, ROW1, 1) == 0,
	      "without a selection the composition is not moved to the start");
	CHECK(count_in(s, x0 + (int)w_name, x0 + (int)(w_name + w_pinyin), ROW0, ROW1, 1) > 0,
	      "without a selection the composition follows the caret");
	CHECK(count_in(s, x0 + 1, x0 + (int)w_name - 1, ROW0, ROW1, 0) > 0,
	      "without a selection the text before the caret is drawn");
	CHECK(exact_in(s, rename_style.selection) == 0, "no selection, no bar");

	/* An unfocused box ignores the composition, as ever. */
	files_text_set(&box, "abc");
	files_text_select_all(&box);
	draw_box(s, &box, 0, "xin");
	CHECK(count_in(s, x0 + 1, 420 - 1, ROW0, ROW1, 1) == 0, "an unfocused box draws no composition");
	CHECK(exact_in(s, rename_style.selection) > 0, "an unfocused box keeps its selection and name");

	surface_close(s);
}

/* -------------------------------------------------------------------------
 * The byte path: a character handed over one byte at a time
 * ------------------------------------------------------------------------- */

static void test_byte_path(void)
{
	char buf[32];
	struct files_text box;

	printf("== a character typed one byte at a time\n");
	/* A four-byte character (U+1F600) arrives as four keys: it is held
	 * back byte by byte and goes in whole when the last byte arrives. */
	files_text_init(&box, buf, sizeof(buf));
	files_text_byte(&box, 0xf0);
	CHECK_I(box.pending, 3, "the lead of a four-byte character owes three continuations");
	CHECK_I(box.have, 1, "the lead is held");
	CHECK_I(box.length, 0, "nothing goes in while the character is short");
	files_text_byte(&box, 0x9f);
	CHECK_I(box.pending, 2, "one continuation less after the second byte");
	CHECK_I(box.have, 2, "two bytes held");
	files_text_byte(&box, 0x98);
	CHECK_I(box.pending, 1, "one continuation owed after the third byte");
	CHECK_I(box.have, 3, "three bytes held");
	files_text_byte(&box, 0x80);
	CHECK_I(box.pending, 0, "the whole character went in");
	CHECK_I(box.have, 0, "nothing held once it went in");
	CHECK(strcmp(buf, "\xf0\x9f\x98\x80") == 0, "the four-byte character is in the buffer");
	CHECK_I(box.length, 4, "the character is four bytes long");
	CHECK_I(box.cursor, 4, "the caret sits behind it");
	CHECK_I(box.anchor, 4, "no selection left behind");

	/* Then a three-byte character, then an ASCII letter, which goes in
	 * at once as ever. */
	files_text_byte(&box, 0xe6);
	files_text_byte(&box, 0x96);
	files_text_byte(&box, 0x87);
	CHECK(strcmp(buf, "\xf0\x9f\x98\x80\xe6\x96\x87") == 0, "the three-byte character follows it");
	CHECK_I(box.length, 7, "seven bytes after both characters");
	CHECK_I(box.cursor, 7, "the caret behind the three-byte character");
	CHECK_I(box.anchor, 7, "no selection after it");
	CHECK_I(box.pending, 0, "nothing pending between characters");
	CHECK_I(box.have, 0, "nothing held between characters");
	files_text_byte(&box, 'x');
	CHECK(strcmp(buf, "\xf0\x9f\x98\x80\xe6\x96\x87x") == 0, "the ASCII letter follows at once");
	CHECK_I(box.length, 8, "eight bytes with the letter");
	CHECK_I(box.cursor, 8, "the caret behind the letter");
	CHECK_I(box.anchor, 8, "no selection after the letter");
	CHECK_I(box.overflow, 0, "nothing overflowed on the way");

	/* A broken character: the lead of a four-byte one, one continuation,
	 * then a new lead while continuations are still owed. The half
	 * character is dropped whole, nothing goes in of it, and the box
	 * takes a whole character again after it. */
	files_text_init(&box, buf, sizeof(buf));
	files_text_byte(&box, 0xf0);
	files_text_byte(&box, 0x9f);
	CHECK_I(box.pending, 2, "the broken character is half held");
	CHECK_I(box.have, 2, "two bytes of it held");
	files_text_byte(&box, 0xe6);
	CHECK_I(box.pending, 0, "the broken character is dropped at the new lead");
	CHECK_I(box.have, 0, "nothing held of the dropped character");
	CHECK_I(box.length, 0, "nothing went in of the broken character");
	CHECK_I(box.cursor, 0, "the caret did not move");
	CHECK_I(box.anchor, 0, "no selection appeared");
	files_text_byte(&box, 0xe6);
	files_text_byte(&box, 0x96);
	files_text_byte(&box, 0x87);
	CHECK(strcmp(buf, "\xe6\x96\x87") == 0, "a whole character goes in after the broken one");
	CHECK_I(box.length, 3, "the whole character is three bytes");
	CHECK_I(box.cursor, 3, "the caret behind it");
	CHECK_I(box.anchor, 3, "no selection after it");
}

int main(int argc, char **argv)
{
	static struct surface s;

	test_plan();
	test_byte_path();
	if (argc >= 3)
		test_pixels(&s, argv[1], strtol(argv[2], NULL, 10));
	else
		printf("test_files_text: no font given, the drawn checks are skipped\n");
	printf("test_files_text: %d checks, %d passed, %d failed\n", checks, checks - failed, failed);
	return failed != 0;
}
