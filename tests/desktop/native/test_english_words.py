#!/usr/bin/env python3
"""The words of the desktop in English: shown whole, in English, and the same
whether the desktop was started in English or switched to it.

One walk of the desktop (the AI workspace, every page of Settings with the
connection form, the canvas with the tip of every icon of its dock, the
appearance panel, the wallpaper picker, the application picker, the history,
the switcher, the edge panel, the notices, and the Files window with its
menus and boxes), taken on previews started in English and in Chinese and on
previews switched to each while they run, with four checks:

1. No word of the desktop is cut with an ellipsis in English. The preview
   this suite is given carries english_words_probe.c, which writes down every
   word the desktop ended in an ellipsis (label, surface_caption,
   surface_bar_item: the ways the desktop has of cutting words). The places
   are printed as a table and written to fit.tsv: the screen, the place, the
   word, the width it had and the width it takes. With the frames kept
   (AIK_WORDS_PROOF), every place cut is looked for in the frame of a stop it
   was drawn on: the ink of the ellipsis glyph, as the probe says the face of
   the desktop renders it (AIK_LABEL_GLYPHS), must be there, or the cut is
   one no frame shows -- said so in its row, and counted still. One cut word
   fails. The places of the Files window that are on the list ALLOWED are the
   one exception: its four files (file_browser.c/.h, files_ui.c/.h) were W4's
   to change while the English layout was made, so its rows were measured
   (accept/p5d/fit.tsv) and left to the second wave. An entry is a place --
   the word, where it lies, and a stop of the Files window -- with its reason
   and the rows of that measurement; a cut anywhere else fails, and so does
   an entry that no stop cuts any more: the list is to shrink with the rows,
   never to grow. A word that is data and not a word of the desktop -- what
   this suite itself put into the session and into the home of the Files
   window (DATA) -- may be cut as it always was: a long name is cut in
   Chinese too.
2. No word the desktop has English for is drawn in Chinese while the desktop
   speaks English (the probe writes those down as well): a place that asked
   for its words before the switch was turned, or keeps what it was given
   when the desktop started.
3. A desktop switched to a language while it runs (the language row of
   Settings) draws the walk exactly as a desktop that started in that
   language draws it, to English and back to Chinese. What is decided when
   the desktop starts and never asked again shows here as a difference. The
   clocks and the live readings of the Display page are left out, being
   different from one moment to the next.
4. The walk under the preview that carries the probe is the walk under the
   preview built without it (AIK_WORDS_PLAIN), or the probe is not the
   see-only thing it says it is.

The walk is driven by keys and by the places of things, never by their words:
each preview is started with the language this suite wants it in (whatever
AIK_TEST_LANG says), the language files of the machine are pointed away, and
nothing is ever sent. Every stop follows an action that changes the screen,
and a stop that changed nothing fails the walk: its action no longer finds
what it was aimed at, and what it was to show would have been passed over in
silence. The words cut in Chinese are in cut-zh.tsv for
information: the first two checks are about English alone.

usage: test_english_words.py <preview with the probe> <watch> <database fixture> <font> <face> <occ> <ime>
environment: AIK_WORDS_PLAIN (a preview built without the probe: with it the
fourth check runs), AIK_WORDS_DIR (where the tables, the logs and, with
AIK_WORDS_PROOF, the frames go; default: a temporary directory),
AIK_WORDS_PROOF (keep the frame of every stop), AIK_WORDS_KEEP_DIFFERENCES
(keep, for every stop that differs, both frames). The input method is
started with every preview as the other suites start it (AIK_IME_DATA, as
they need it).
"""
from pathlib import Path
import os
import re
import sys
import tempfile

from frame_input import Desktop, words
from test_ime_recovery import Bench, settle

# workspace.c: the fill of the row of the sidebar that is on show, the fill of
# the option that is on, and places.
ACTIVE, TEAL = (0xD6, 0xEA, 0xE4), (0x14, 0x56, 0x47)
LANG_ROW = (294, 466)			# the language row, last of the system group
ZH_OPTION, EN_OPTION = (578, 282), (794, 282)	# the two options of the row
ZH_FILL, EN_FILL = (478, 260, 678, 304), (694, 260, 894, 304)
# Every category of Settings, in the order Tab goes round from the page
# Settings opens on (the models page); the language row is the last of them.
PAGES = ("models", "default-model", "edge-assistant", "ai-memory", "chat-input", "appearance", "keyboard", "display",
	 "sound", "network", "account", "language")
LIVE = {"display": ((460, 340, 1248, 556),)}	# its readings of the machine: not the same from one moment to the next
CLOCKS = ((1330, 10, 1420, 48), (1360, 848, 1440, 900))	# of the top bar of the AI workspace, and of the dock
# The icons of the dock, at the point their tip is hovered from.
DOCK = (("apps", (42, 870)), ("canvases", (98, 870)), ("ime-pill", (1057, 870)), ("network", (1124, 870)),
	("sound", (1178, 870)), ("settings", (1232, 870)), ("notices", (1286, 870)))
AWAY, BESIDE = (700, 400), (80, 500)	# the canvas, and the air beside a window
NAV_TOGGLE = (88, 30)			# workspace.c: the button that folds the navigation away, and back
FIRST_OPEN = "models-first-open"	# a stop of its own before the walk: the page Settings opens on
# How much a place of the frame must look like the glyph of the ellipsis for
# the cut the probe reports there to be said to be seen in the frame: 1.0 is
# the glyph exactly, on a ground of one colour.
SEEN = 0.8
# Data, not words of the desktop: what the bench of test_ime_recovery.py puts
# into the session and what this suite puts into the home of the Files window.
DATA = ("拼音中断后恢复联调", "输入法中断以后，同一次登录里要能接着用。", "可以先组一个词，再让它中断。",
	"alpha", "note.txt", "beta.txt")
ESCAPED = re.compile(r"\\(.)")
WALKS = (("started-en", "en", None), ("switched-to-en", "en", "zh"),
	 ("started-zh", "zh", None), ("switched-to-zh", "zh", "en"))

# The places of the Files window this walk finds cut in English, each with why
# it is left and the rows of accept/p5d/fit.tsv that measured it (the walk of
# the layout round; a pair of rows is its 1024x768 row, then its 1440x900 one
# -- this walk is 1440x900). An entry is (the stops whose name starts so, the
# word as the probe writes it, y and x of its place in the 1440x900 frame,
# what it is, the rows of p5d's fit.tsv). They are all of the Files
# window, whose four files (file_browser.c, file_browser.h, files_ui.c,
# files_ui.h) W4 was changing while the layout was made: the second wave
# widens them. A cut is owned by an entry only when the word, the place and a
# stop of the window all agree; an entry that owns no cut fails the walk -- the
# list is to shrink with the rows.
TOOLBAR = "a button of the toolbar of the Files window"
PLACES = "a place of the sidebar of the Files window"
CRUMB = "a crumb of the path bar of the Files window"
HINT = "a hint under the places of the Files window"
ALLOWED = [
    # (stops, word, y, x, what it is, rows of accept/p5d/fit.tsv)
    ("files-", "Minimize  -", 114, 1002, "the button of the title bar of the Files window",
     "108 (1440x900; at 1024x768 its 96 px are enough)"),
    ("files-", "New folder", 167, 379, TOOLBAR, "100, 116"),
    ("files-", "Copy", 167, 485, TOOLBAR, "101, 117"),
    ("files-", "Paste", 167, 613, TOOLBAR, "102, 118"),
    ("files-", "Delete", 167, 677, TOOLBAR, "103, 119"),
    ("files-", "Sort", 167, 1041, TOOLBAR, "104, 109"),
    ("files-", "Refresh", 167, 1107, TOOLBAR, "105, 110"),
    ("files-", "Hidden files", 167, 1169, TOOLBAR, "106, 111"),
    ("wallpaper-picker", "Set as wallpaper", 167, 379, TOOLBAR + ", in its mode of picking a wallpaper", "207, 210"),
    ("files-", "Home", 213, 1191, CRUMB + " while it shows the one folder", "107, 112"),
    ("files-", "Home", 213, 1110,
     CRUMB + " while it shows two folders (there Home / Documents, which puts it 43 px further left)", "120, 122"),
    ("files-", "Downloads", 332, 225, PLACES, "99, 115"),
    ("files-", "Backspace up one level", 545, 191, HINT, "97, 113"),
    ("files-", "Space adds to selection · Ctrl+A selects all", 567, 191, HINT, "98, 114"),
    ("files-", "This folder is empty.", 439, 718, "the empty state of the list of the Files window", "125, 130"),
    ("files-", "Move to Trash", 484, 603, "an item of the menu of an entry of the Files window",
     "124 (1440x900; there the menu opens on another row, x 847)"),
    ("wallpaper-picker", 'Enter or "Set as wallpaper"', 523, 191, HINT + ", in its mode of picking a wallpaper",
     "205, 208"),
    ("wallpaper-picker", "Uses the selected image.", 545, 191, HINT + ", in its mode of picking a wallpaper", "206, 209"),
]
matched = set()


def pixel(frame, x, y):
	row = frame.rows[y]
	return row[x * 3], row[x * 3 + 1], row[x * 3 + 2]


def open_settings(desktop):
	"""Settings opened on its first page, the models page, with the status of
	the model read in (the preview is started with --model-setup, as the suite
	of the text boxes starts it; the connection form opens from that page)."""
	start = len(desktop.output)
	desktop.keys(b"s", None)
	desktop.wait("Model settings loaded.", start)
	desktop.quiet()
	desktop.fence()


def to_language_page(desktop, keep=None):
	"""Settings, from its first page round to the language row: eleven turns of
	Tab. With `keep`, frames of its own come back, outside the walk: the page
	Settings opens on the first time it opens, and every page the turns go
	through, kept as 00-<name>.png -- the probe counts what they draw before
	the walk, and these frames show it. (They are no stops of the walk: on a
	walk that switches language these pages are in the other language.)"""
	before = []
	open_settings(desktop)

	def kept(name):
		desktop.fence()
		png = desktop.screen.read_bytes()
		(keep / f"00-{name}.png").write_bytes(png)
		before.append((name, desktop.frame(), png, CLOCKS))

	if keep is not None:
		kept(FIRST_OPEN)
	for page in PAGES[1:]:
		desktop.keys(b"\t", None)
		if keep is not None:
			kept("tour-" + page)
	desktop.move(*BESIDE)
	desktop.fence()
	assert pixel(desktop.frame(), *LANG_ROW) == ACTIVE, "Tab does not come round to the language row"
	return before


def language_on(desktop):
	""""zh" or "en": the option of the row that is on show."""
	frame = desktop.frame()
	zh, en = frame.count(ZH_FILL, TEAL) > 500, frame.count(EN_FILL, TEAL) > 500
	assert zh != en, (zh, en)
	return "en" if en else "zh"


def lines_of(log):
	"""The lines the probe has written so far."""
	try:
		return Path(log).read_text(encoding="utf-8").splitlines()
	except FileNotFoundError:
		return []


def walk(desktop, count, keep=None):
	"""The walk: [(the name of a stop, its frame, its PNG, what is live in
	it)]. It starts on the AI workspace, Settings closed, and ends with every
	page of Settings. `count` is called once the frame of a stop is read: the
	probe then writes the number of the next stop into its lines."""
	stops = []

	def stop(name, where=AWAY, live=()):
		desktop.move(*where)
		desktop.fence()			# answered once what came before is on screen
		png = desktop.screen.read_bytes()
		frame = desktop.frame()
		if stops:
			assert moved(stops[-1][1], frame), \
				f"the stop {name} draws nothing the stop {stops[-1][0]} did not: its action found nothing"
		stops.append((name, frame, png, CLOCKS + tuple(live)))
		if keep is not None:
			(keep / f"{len(stops):02d}-{name}.png").write_bytes(png)
		count()

	def leave():
		desktop.keys(b"\x1b", None)

	settle(desktop, 0, "Chat source ready.", "Recent messages (2)", "Workspace overview updated.")
	stop("workspace")
	desktop.keys(b"n", "Notification drawer opened.")
	stop("workspace-notices")
	desktop.keys(b"n", "Notification drawer closed.")
	desktop.keys(b"r", None)			# the two messages of the bench have no page before them
	stop("workspace-refreshed")
	desktop.click(*NAV_TOGGLE)			# the navigation folded away, and back
	stop("workspace-navigation-folded")
	desktop.click(*NAV_TOGGLE)

	desktop.keys(b"\x1b[19~", "Canvas opened.")
	stop("canvas")
	for name, point in DOCK:
		stop("tip-" + name, point)
	desktop.move(*AWAY)
	desktop.keys(b"w", "Canvas appearance opened.")
	stop("appearance", BESIDE)
	desktop.keys(b"8", "Wallpaper picker opened.")
	stop("wallpaper-picker", BESIDE)
	desktop.keys(b"\x1b", "Wallpaper picker closed.")
	leave()
	stop("canvas-after-appearance")
	desktop.keys(b"m", "Application picker opened.")
	stop("app-picker", BESIDE)
	desktop.keys(b"\x0e", None)
	stop("app-picker-second-page", BESIDE)
	leave()
	desktop.keys(b"h", None)
	stop("history", BESIDE)
	leave()
	desktop.keys(b"d", "Desktop switcher opened.")
	stop("switcher", BESIDE)
	desktop.keys(b"\x1b", "Desktop switcher closed.")
	desktop.keys(b"\x1b[15~", "AI edge panel opened.")
	stop("edge-panel", BESIDE)
	desktop.keys(b"\x1b[15~", "AI edge panel closed.")	# F5 again: it is a toggle, not a window Esc closes
	desktop.keys(b"n", "Notification drawer opened.")
	stop("canvas-notices", BESIDE)
	desktop.keys(b"\x1b", "Notification drawer closed.")

	desktop.keys(b"f", "File manager opened.")
	stop("files-home", BESIDE)
	desktop.click(261, 472)
	stop("files-trash", BESIDE)
	desktop.context(261, 472)
	stop("files-trash-menu", BESIDE)
	leave()
	desktop.click(261, 296)
	desktop.click(559, 299)
	stop("files-entry-selected", BESIDE)
	desktop.context(559, 299)
	stop("files-entry-menu", BESIDE)
	leave()
	desktop.keys(b"\x0e", None)
	stop("files-new-folder", BESIDE)
	leave()
	desktop.keys(b"\x06", None)
	stop("files-search", BESIDE)
	leave()
	desktop.click(1061, 175)
	stop("files-sort-menu", BESIDE)
	leave()
	desktop.click(1206, 175)
	stop("files-hidden-shown", BESIDE)
	desktop.keys(b"\r", None)
	stop("files-entered", BESIDE)
	desktop.keys(b"\x7f", None)
	desktop.keys(b"\x1b", "File manager closed.")
	stop("canvas-after-files")

	# Settings last, opened from the AI workspace as the other suites open it
	# (over the canvas the preview did not answer the pointer for a while):
	# from the page it opens on, every page, and the connection form.
	desktop.keys(b"a", None)
	stop("workspace-returned", BESIDE)
	open_settings(desktop)
	stop("settings-" + PAGES[0], BESIDE)
	desktop.keys(b"e", None)
	stop("settings-connection-form", BESIDE)
	leave()
	for page in PAGES[1:]:
		desktop.keys(b"\t", None)
		stop("settings-" + page, BESIDE, LIVE.get(page, ()))
	leave()
	return stops


def moved(first, second):
	"""Whether two frames differ anywhere outside the clocks, which are live
	at every stop."""
	for y in range(first.height):
		a, b = first.rows[y], second.rows[y]
		if a == b:
			continue
		pieces = [(0, len(a))]
		for x0, y0, x1, y1 in CLOCKS:
			if y0 <= y < y1:
				pieces = [(left, right) for begin, end in pieces
					  for left, right in ((begin, min(end, 3 * x0)), (max(begin, 3 * x1), end)) if left < right]
		if any(a[left:right] != b[left:right] for left, right in pieces):
			return True
	return False


def difference(first, second, live):
	"""The pixels that differ between two frames outside what is live: how
	many, and when there are any, the box they lie in."""
	count, box = 0, None
	for y in range(first.height):
		a, b = first.rows[y], second.rows[y]
		if a == b:
			continue
		for x in range(first.width):
			if any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in live):
				continue
			if a[x * 3:x * 3 + 3] != b[x * 3:x * 3 + 3]:
				count += 1
				box = [x, y, x, y] if box is None else [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
	return count, tuple(box) if box else None


def alike(first, second, what, kept, tag):
	"""Two walks, stop by stop: a line for every stop that differs, and with
	`kept` both frames of it."""
	problems = []
	for (name, a, png_a, live), (_, b, png_b, _) in zip(first, second):
		count, box = difference(a, b, live)
		if count:
			problems.append(f"{what}: the stop {name} differs in {box}, {count} pixels")
			if kept is not None:
				(kept / f"differ-{tag}-{name}-a.png").write_bytes(png_a)
				(kept / f"differ-{tag}-{name}-b.png").write_bytes(png_b)
	return problems


def parse(line, log):
	"""One line of the probe: (the number of the stop of the walk on which it
	was drawn, the key of its place, the word, the tongue it was drawn in)."""
	fields = line.split("\t")
	if len(fields) != 12:
		raise AssertionError(f"{log}: a line the probe did not write: {line!r}")
	kind, stop, x, y, width, size, lines, colour, needed, surface, text, tongue = fields
	text = ESCAPED.sub(lambda found: {"n": "\n", "t": "\t", "r": "\r"}.get(found[1], found[1]), text)
	return (int(stop), (kind, int(x), int(y), int(width), int(size), int(lines), colour, int(needed), surface), text, tongue)


def place_name(stop, stops):
	"""The stop of the walk a line of the probe was drawn on: the probe counts
	the stops by the number the walk leaves in its file -- 0 was drawn before
	the walk, more than the walk has stops after it."""
	if stop == 0:
		return "before-the-walk"
	return stops[stop - 1][0] if stop <= len(stops) else "after-the-walk"


def places_of(stops, log):
	"""What the probe wrote on a walk: [(the name of the stop on which it was
	drawn, the key of its place, the word, its tongue)], in the order of the log."""
	return [(place_name(stop, stops), key, text, tongue)
		for stop, key, text, tongue in (parse(line, log) for line in lines_of(log))]


def ellipses(path):
	"""The glyph of the ellipsis by the pixel size of the row, from the table
	the probe wrote: (its width, its height, where its box is against the pen
	and the baseline, and its ink: [(dx, dy, coverage)], the pixels the face
	covers)."""
	table = {}
	for line in lines_of(path):
		size, width, rows, left, top, advance, ink = line.split("\t")
		width = int(width)
		table[int(size)] = (width, int(rows), int(left), int(top),
				    [(at % width, at // width, int(ink[2 * at:2 * at + 2], 16))
				     for at in range(width * int(rows)) if ink[2 * at:2 * at + 2] != "00"])
	return table


def ellipsis_in(frame, place, glyph):
	"""How much the frame holds the ink of the ellipsis in the box of a cut
	word, and where: (0..1, (x, y) of the glyph's box) -- 1.0 where the frame
	is exactly the glyph on a ground of one colour, as the desktop blends a
	glyph, in ink darker than the ground as in ink lighter; the best place in
	the rows of the word's lines. A word is cut at the end of a line, where the
	pen was when the next glyph did not fit, so the glyph sits on the baseline
	of one of its lines."""
	x, y, width, size, lines = place
	glyph_width, glyph_rows, left, top, ink = glyph
	sum_a = sum(coverage for _, _, coverage in ink)
	squares_a = sum(coverage * coverage for _, _, coverage in ink)
	count = len(ink)
	best = 0.0, None
	if not ink:
		return best
	for line in range(lines):
		for gy in range(y + size + line * (size + 7) - top - 1, y + size + line * (size + 7) - top + 2):
			for gx in range(max(-left, x - 4), x + width + 5):
				if gy < 0 or gy + glyph_rows > frame.height or gx + glyph_width > frame.width:
					continue
				sum_p = squares_p = product = 0
				for dx, dy, coverage in ink:
					pixel = frame.rows[gy + dy]
					p = pixel[3 * (gx + dx)] + pixel[3 * (gx + dx) + 1] + pixel[3 * (gx + dx) + 2]
					sum_p += p
					squares_p += p * p
					product += coverage * p
				ground = count * squares_p - sum_p * sum_p
				if ground <= 0:
					continue
				score = abs((count * product - sum_a * sum_p) / (count * squares_a - sum_a * sum_a) ** 0.5 / ground ** 0.5)
				if score > best[0]:
					best = score, (gx, gy)
	return best


def shown_in(names, key, frames, glyphs):
	"""The frame that shows a cut place: one of the stops the probe says it was
	drawn on or, for what was drawn before the walk or was painted over before
	a stop, any other frame kept. Back: (its name, how like the glyph of the
	ellipsis the place is in it); (None, the most that was found in the frames
	of its own stops) when none shows it."""
	kind, x, y, width, size, lines = key[0], key[1], key[2], key[3], key[4], key[5]
	if size not in glyphs:
		return None, 0.0
	best = None, 0.0
	for name in sorted(names) + [name for name in frames if name not in names]:
		if name in frames:
			score, _ = ellipsis_in(frames[name], (x, y, width, size, lines), glyphs[size])
			if score > best[1] and name in names:
				best = name, score
			if score >= SEEN:
				return name, score
	return best if best[1] >= SEEN else (None, best[1])


def owner(row):
	"""The number of the entry of ALLOWED that owns a place the table lists, or
	None. A place is owned when its word, its place (y and x of the 1440x900
	frame) and one stop of the walk named by the entry all agree; a word the
	desktop drew in Chinese is never owned."""
	if row[7].startswith("untranslated"):
		return None
	for n, (start, word, y, x, _what, _rows) in enumerate(ALLOWED):
		if row[9] == word and (row[1], row[2]) == (y, x) and any(name.startswith(start) for name in row[10].split(",")):
			matched.add(n)
			return n
	return None


def table(found, out, title, frames=None, glyphs=None, owner_of=None):
	"""The places of one tongue, each once, by its place on the screen, in the
	logical pixels of the 1440x900 frame: printed, and written to a file --
	with the frames of the walk, each place cut with the frame that shows it.
	A place is a box a word was drawn in: the same word in the same box in the
	colour of another state of its control is one place. With `owner_of`, each
	row that is a word of the desktop gets one field more: the entry of ALLOWED
	that owns it (its number), or None. Back: the rows that are words of the
	desktop (not data) and how many rows there are."""
	known = words()
	shown = lambda text: text.replace("\n", "\\n").replace("\t", "\\t")

	def both(text):
		"""The word as the string files have it, (its Chinese, its English), from
		either of the two; the tongue it is drawn in is not the one it is filed under."""
		if text in known:
			return text, known[text]
		for zh, en in known.items():
			if en == text:
				return zh, en
		return "", ""

	places = {}
	for name, key, text, tongue in found:
		place = places.setdefault(key[:6] + key[7:], [key, text, set(), set()])
		place[2].add(name)
		place[3].add(key[6])
	looked = frames is not None and bool(glyphs)
	rows = []
	for place in sorted(places, key=lambda place: (place[0].startswith("untranslated"), place[2], place[1])):
		key, text, names, colours = places[place]
		(kind, x, y, width, size, lines, colour, needed, surface) = key
		sw, sh = (int(value) for value in surface.split("x"))
		data = any(part in text for part in DATA)
		zh, en = both(text)
		rows.append(["data" if data else "word" if zh else "other",	# 0
			     y * 900 // sh, x * 1440 // sw, width * 1440 // sw, needed * 1440 // sw, size * 1440 // sw,	# 1..5
			     lines, kind, "/".join(sorted(colours)), text, ",".join(sorted(names)), zh, en, key])	# 6..13
		rows[-1].append(shown_in(names, key, frames, glyphs) if looked and rows[-1][0] != "data"
				and not kind.startswith("untranslated") else (None, 0.0))
		rows[-1].append(owner_of(rows[-1]) if owner_of is not None and rows[-1][0] != "data" else None)	# 15
	wrong = [row for row in rows if row[0] != "data"]
	on_list = sum(1 for row in wrong if row[15] is not None)
	print(f"{title}: {len(wrong)} places draw a word of the desktop wrongly ({len(rows) - len(wrong)} cut a name that is data"
	      + (f"; {on_list} of the {len(wrong)} are on the list of the Files window" if owner_of is not None else "") + ")")
	print("    kind   drawn on (the stops of the walk)  at y, x    has  takes  size lines  way                   colour       word"
	      + ("  seen in the frame" if looked else "")
	      + ("  on the list: what, and the rows of p5d's fit.tsv" if owner_of is not None else ""))
	for row in rows:
		kind, y, x, width, needed, size, lines, way, colour, text, names, zh, en, key, (frame, score) = row[:15]
		on = row[15] if len(row) > 15 else None		# the entry that owns it, with owner_of
		word = shown(text)
		shown_names = sorted(set(names.split(",")))
		where = shown_names[0] + (f" +{len(shown_names) - 1}" if len(shown_names) > 1 else "")
		print(f"   {kind:5s}  {where:34s}  "
		      f"{y:4d}, {x:4d}  {width:4d}  {needed:5d}  {size:4d} {lines:5d}  {way:21s}  {colour:13s}  "
		      f"{word if len(word) <= 70 else word[:67] + '...'}"
		      + (f"  {frame or 'not seen':26s} {score:4.2f}" if looked else "")
		      + (f"  [on the list: {ALLOWED[on][4]}; p5d fit.tsv {ALLOWED[on][5]}]" if on is not None else ""))
	with open(out, "w", encoding="utf-8", newline="\n") as tsv:
		tsv.write("kind\tscreens\ty\tx\twidth_available\twidth_needed\tsize\tlines\tway\tcolour\tword\tzh\ten"
			  + ("\tframe\tmatch" if looked else "")
			  + ("\tleft_to_the_second_wave" if owner_of is not None else "") + "\n")
		for row in rows:
			kind, y, x, width, needed, size, lines, way, colour, text, names, zh, en, key, (frame, score) = row[:15]
			on = row[15] if len(row) > 15 else None
			tsv.write(f"{kind}\t{names}\t{y}\t{x}\t{width}\t{needed}\t{size}\t{lines}\t{way}\t{colour}\t{shown(text)}"
				  f"\t{shown(zh)}\t{shown(en)}" + (f"\t{frame or '-'}\t{score:.2f}" if looked else "")
				  + (f"\t{ALLOWED[on][4]}; p5d fit.tsv {ALLOWED[on][5]}" if owner_of is not None and on is not None
				     else "\t" if owner_of is not None else "") + "\n")
	if looked:
		cut = [row for row in rows if row[0] != "data" and not row[13][0].startswith("untranslated")]
		unseen = [f"{row[1]}, {row[2]} {shown(row[9])[:40]}" for row in cut if row[14][0] is None]
		print(f"    the ellipsis is seen in a kept frame at {len(cut) - len(unseen)} of the {len(cut)} places cut"
		      + ("".join(f"; not seen: {place}" for place in unseen) if unseen else ""))
	return wrong, len(rows)


def main():
	if len(sys.argv) != 8:		# the helper of the input method comes last, as to every suite
		sys.exit(__doc__)
	preview, watch, fixture, font, face, occ, _ = sys.argv[1:]	# the bench of test_ime_recovery.py starts it
	PREVIEW, FONT, FACE, OCC = Path(preview).resolve(), Path(font).resolve(), face, Path(occ).resolve()
	BRIDGE, FIXTURE = Path(watch).resolve(), Path(fixture).resolve()
	root = Path(tempfile.mkdtemp(prefix="aik-desktop-words-"))
	out = Path(os.environ.get("AIK_WORDS_DIR") or root)
	proof = Path(os.environ["AIK_WORDS_PROOF"]) if os.environ.get("AIK_WORDS_PROOF") else None
	plain = Path(os.environ["AIK_WORDS_PLAIN"]) if os.environ.get("AIK_WORDS_PLAIN") else None
	kept = out if os.environ.get("AIK_WORDS_KEEP_DIFFERENCES") else None
	for directory in (out, proof):
		if directory:
			directory.mkdir(parents=True, exist_ok=True)
	# The language files of the machine running the test have no say here.
	os.environ["UI_LANG_CONF"] = str(root / "no-system-language.conf")
	os.environ["UI_LANG_USER_CONF"] = str(root / "user-language.conf")
	os.environ.pop("OCC_LANG", None)
	bench = Bench(root)
	# With a model file named in the environment the models page is read-only
	# and its connection form does not open (as in test_ime_fields.py).
	bench.env.pop("OCC_MODEL_TOML", None)
	# Something for the Files window to list.
	home = bench.root / "isolated-home"
	(home / "alpha").mkdir()
	(home / "alpha" / "note.txt").write_text("x", encoding="utf-8")
	(home / "beta.txt").write_text("y", encoding="utf-8")

	def take(name, language, started=None, program=PREVIEW):
		"""The walk on a preview started in `started or language`, switched to
		`language` on the language row first when it did not start in it: (the
		stops of the walk, the frames kept before it: see to_language_page).
		The probe of the preview writes to <out>/<name>.tsv; the frames go to
		<AIK_WORDS_PROOF>/<name>."""
		bench.env["OCC_LANG"] = started or language
		endpoint = root / f"{name}.sock"
		log, turns = out / f"{name}.tsv", root / f"{name}.turns"
		turns.write_text("0\n", encoding="utf-8")
		steps_taken = []

		def count():
			"""A stop is over: the probe writes the number of the next one (the
			file is replaced whole, so the probe never reads it half written)."""
			steps_taken.append(len(steps_taken) + 1)
			next_turns = turns.with_suffix(".next")
			next_turns.write_text(f"{steps_taken[-1] + 1}\n", encoding="utf-8")
			os.replace(next_turns, turns)

		env = {**bench.env, "AIK_LABEL_LOG": str(log), "AIK_LABEL_EPOCH": str(turns)}
		frames = proof / name if proof else None
		if frames:
			frames.mkdir()
		# As the suite of the text boxes starts it (test_ime_fields.py): --model-setup
		# is a flag, and the input method comes before the socket.
		desktop = Desktop((str(program), root / f"{name}.png", FONT, FACE, "--canvas", bench.canvas,
				   "--chat", OCC, bench.database, "--model-setup", "--ime", str(bench.helper),
				   str(endpoint), bench.sid), env, endpoint, (BRIDGE, bench.database), root / f"{name}.png")
		try:
			first = to_language_page(desktop, frames)
			if started:
				assert language_on(desktop) == started, "the row does not say the language the desktop started in"
				desktop.click(*(EN_OPTION if language == "en" else ZH_OPTION))
				desktop.move(*BESIDE)
				desktop.quiet()
				desktop.fence()
			assert language_on(desktop) == language, "the row does not say the language of the walk"
			desktop.keys(b"\x1b", None)		# Settings closed: the walk starts on the AI workspace
			turns.write_text("1\n", encoding="utf-8")	# 0 was drawn before the walk
			return walk(desktop, count, frames), first
		finally:
			desktop.close()

	steps = {name: take(name, language, started) for name, language, started in WALKS}
	problems = []
	for language in ("en", "zh"):
		problems += alike(steps[f"started-{language}"][0], steps[f"switched-to-{language}"][0],
				  f"switched to {language} while running, against started in {language}", kept, language)
	if plain:
		problems += alike(steps["started-en"][0], take("plain-en", "en", program=plain)[0],
				  "under the probe, against the preview built without it", kept, "probe")
	for problem in problems:
		print("   " + problem)

	# What the probe wrote on the walks: the words cut, in the tongue of the
	# walk (a walk that switches draws in the other tongue before the switch),
	# and the words the desktop has English for and drew in Chinese.
	cut = {"en": [], "zh": []}
	chinese = []
	for name, language, _ in WALKS:
		for where, key, text, tongue in places_of(steps[name][0], out / f"{name}.tsv"):
			if tongue == language:
				(chinese if key[0].startswith("untranslated") else cut[language]).append((where, key, text, tongue))
	# The frames of the stops of English, and those kept before the walk, for
	# the places cut to be seen in.
	frames = {stop[0]: stop[1] for name in ("started-en", "switched-to-en") for stop in steps[name][0]}
	frames.update({stop[0]: stop[1] for stop in steps["started-en"][1]})
	glyphs = ellipses(os.environ["AIK_LABEL_GLYPHS"]) if os.environ.get("AIK_LABEL_GLYPHS") else None
	if not glyphs:
		print("   no table of the glyph of the ellipsis (AIK_LABEL_GLYPHS): the cuts are not looked for in the frames")
	wrong_en, places_en = table(cut["en"] + chinese, out / "fit.tsv", "English", frames, glyphs, owner)
	wrong_zh, places_zh = table(cut["zh"], out / "cut-zh.tsv", "Chinese, for information", None, None)
	stops = len(steps["started-en"][0])
	print(f"the walk has {stops} stops: {stops * 2} frames in English and {stops * 2} in Chinese on four walks"
	      + (", and one walk under the preview built without the probe" if plain else "")
	      + (f"; the tables are {out / 'fit.tsv'} and {out / 'cut-zh.tsv'}" if proof is None else
		 f"; the tables and the frames are in {proof} and {out}"))
	if problems:
		raise AssertionError("\n".join(problems))
	wrong = [row for row in wrong_en if row[15] is None]
	on_list = len(wrong_en) - len(wrong)		# the places the list owns
	spare = [entry for n, entry in enumerate(ALLOWED) if n not in matched]
	for start, word, y, x, what, rows in spare:
		print("   ON THE LIST, but cut on no stop of this walk any more -- take it off, the list only shrinks: "
		      f"{start}* | {word} at {y}, {x} | {what} | p5d fit.tsv {rows}")
	if wrong_zh:
		print(f"(in Chinese {len(wrong_zh)} places cut a word of the desktop: not a check, the table above)")
	if wrong:
		raise AssertionError(f"{len(wrong)} places in English draw a word of the desktop cut with an ellipsis or in "
				     "Chinese that are not on the list of the Files window: the table above")
	if spare:
		raise AssertionError(f"{len(spare)} entries of the list of the Files window are cut on no stop any more: "
				     "the list only shrinks, take them off")
	print("Desktop English words: no word of the walk outside the list of the Files window is cut with an ellipsis "
	      f"({on_list} places of the Files window are, each on the list with its reason), and none the desktop has "
	      "English for is drawn in Chinese; a desktop switched to a language while it runs draws what a desktop "
	      "started in it draws" + (", and the probe draws nothing of its own" if plain else "") + " passed")


if __name__ == "__main__":
	main()
