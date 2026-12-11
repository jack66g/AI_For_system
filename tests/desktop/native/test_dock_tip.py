#!/usr/bin/env python3
"""The dock's tooltips open as wide as their words need.

The panel of a tip used to be fixed 202 logical pixels wide and cut the long
words of the input method pill into 「…」 on the 1024x768 of the candidate
machine. Now the panel takes the room its text measures with the face that
draws it (surface_text_width, surface_dock_tip_panel): the short tips keep the
width they have always shown, a long tip opens wider or slides along the screen
edge, and none of them leaves the frame. test_dock_tip.c holds every string the
dock draws against the real face at this ratio and at 1024x768; here the pill's
states are driven for real — English with the engine up, Chinese, the engine
lost — and the tips of the other icons are checked on the frame, in both
themes. Nothing is ever sent.

The words are those of the language the desktop runs in (AIK_TEST_LANG, in
frame_input.py), and with them how wide each panel opens and how far it slides;
what a panel is to its words is the same in every language (tip_fits), and that
is what the frame is held to. The words themselves are read off the frame: away
from the rounded corners of the panel, every column that is not the panel's own
colour is theirs.
"""
from pathlib import Path
import os
import signal
import sys
import tempfile

from test_ime_recovery import Bench, READY, UNAVAILABLE, canvas_view, engine, look, settle

ime = Path(sys.argv[7]).resolve()

PILL_POINT = (1057, 870)		# the input method pill of the dock
PILL_X = 1020				# surface.h: where the pill draws its panel from
AWAY = (700, 400)			# a point of the desktop no icon of the dock sits under
BAND = (0, 770, 1440, 845)		# the air above the dock, where a tip alone opens
RIGHT_EDGE = 1406			# surface.h: a tip keeps this margin from the screen's right edge
# surface.h and canvas_ui.c (dock_tip): the panel of a tip, drawn the same way
# in both themes.
PAPER = (0x18, 0x28, 0x30)		# its colour
CORNER = 8				# the radius of its corners
ROW = 38				# its height: one row of text and its air
BEFORE, BEHIND = 12, 10			# the air before its words, and behind them
MINIMUM = 202				# the width the short tips have always shown
GLYPH = 16				# the pixel size of the row: the room a word keeps behind it for an ellipsis

# The icons of the dock whose tips the fixed panel already held, hovered at the
# point each answer comes from, with the place each draws its panel from
# (canvas_ui.c: 18, 74 and the task, surface.h: the tray). The last two are
# close to the margin of the screen: their panel already had to slide with the
# fixed width. The audio entry says which devices it found; the panel is the
# same to its words whatever they are.
SHORT = (
	(42, 18, "应用"),
	(98, 74, "画布总览"),
	(574, 550, "文件任务"),
	(1124, 1100, "网络"),
	(1178, 1154, "声音"),
	(1232, 1208, "设置"),
	(1286, 1262, "通知"),
)


def words(frame, panel):
	"""The first and the last column the words of the tip cover in their panel,
	or None when the panel holds nothing but its own colour."""
	left, top, width, _ = panel
	paper = bytes(PAPER)
	columns = [x for x in range(left, left + width) if any(
		frame.rows[y][x * 3:x * 3 + 3] != paper for y in range(top + CORNER, top + ROW - CORNER))]
	return (columns[0], columns[-1]) if columns else None


def tip_panel(frame, away, what):
	"""The panel the tip drew: the box of what changed in the air above the dock."""
	count, box = frame.changed(away, BAND)
	assert count and box, f"{what}: no tip opened above the dock"
	left, top, right, bottom = box
	assert top >= BAND[1] and bottom < BAND[3], f"{what}: the panel left the frame: {box}"
	assert left >= 0 and right < RIGHT_EDGE, f"{what}: the panel left the screen: {box}"
	return left, top, right - left + 1, bottom - top + 1


def tip_fits(frame, panel, x, what):
	"""The panel the tip of the icon at x draws is what its words need: one row
	high in the air above the dock, above the icon or slid along the screen when
	its words would cross the margin, never narrower than the panel the short
	tips have always shown, and no wider than its words: they start after the
	air before them, end before the air behind them, and where the panel is
	wider than the old fixed one it is by no more than a glyph."""
	left, top, width, height = panel
	assert top == 800 and height == ROW, f"{what}: {panel}"
	assert left == (x if x + width <= RIGHT_EDGE else RIGHT_EDGE - width), f"{what}: not above its icon: {panel}"
	assert width >= MINIMUM, f"{what}: narrower than the panel the short tips have always shown: {panel}"
	span = words(frame, panel)
	assert span, f"{what}: no words in the panel {panel}"
	assert span[0] >= left + BEFORE, f"{what}: the words start before their air: {span}"
	assert span[1] <= left + width - BEHIND, f"{what}: the words run into the air behind them: {span}"
	assert width == MINIMUM or width - (span[1] - left + 1) <= BEFORE + GLYPH + BEHIND, \
		f"{what}: wider than its words need: {panel} {span}"


def hovered(desktop, point, x, away, what):
	"""The panel of the tip of one icon of the dock, and the frame it drew in."""
	desktop.move(*point)
	frame = look(desktop)
	desktop.move(*AWAY)
	panel = tip_panel(frame, away, what)
	tip_fits(frame, panel, x, what)
	return panel, frame


def short_tips(desktop, away, which=SHORT):
	"""The tips of the other icons: each the panel its words need, in its place."""
	for point, x, what in which:
		hovered(desktop, (point, 870), x, away, what)


def long_tip(desktop, away, what):
	"""The tip of the pill in one of its states: its words are long, and open the
	panel wider than the fixed one that cut them short."""
	panel, frame = hovered(desktop, PILL_POINT, PILL_X, away, what)
	assert panel[2] > MINIMUM, f"{what}: the panel did not open for its words: {panel}"
	return panel, frame


def run(root):
	bench = Bench(root)
	desktop = bench.launch("dock-tip", bench.helper)
	try:
		settle(desktop, 0, READY, "Recent messages (2)", "Workspace overview updated.")
		canvas_view(desktop)
		away = look(desktop)
		short_tips(desktop, away)

		# English with the engine up: the pill's words open the panel wider
		# than the fixed one, anchored above the pill or slid to the margin.
		english_box, english = long_tip(desktop, away, "英文可用")

		# Chinese: other words, another panel, each as wide as its own.
		desktop.keys(b"\0")			# Ctrl+Space over the canvas: the pill alone changes
		chinese_box, chinese = long_tip(desktop, away, "中文")

		# The engine lost: the words that say so, in a panel of their own.
		start = len(desktop.output)
		os.kill(engine(desktop), signal.SIGKILL)
		settle(desktop, start, UNAVAILABLE)
		gone_box, gone = long_tip(desktop, away, "引擎不可用")
		bands = (english.crop(BAND), chinese.crop(BAND), gone.crop(BAND))
		assert len(set(bands)) == 3, "two states drew one tip"

		desktop.quit()
	finally:
		desktop.close()

	# Without a helper at all the pill says so, and the same tips hold in the
	# light theme: the panel is drawn the same way in both.
	desktop = bench.launch("dock-tip-plain", None)
	try:
		settle(desktop, 0, "Chat source ready.", "Recent messages (2)", "Workspace overview updated.")
		canvas_view(desktop)
		away = look(desktop)
		absent_box, _ = long_tip(desktop, away, "拼音输入法不可用")
		short_tips(desktop, away, SHORT[:2])

		desktop.keys(b"w", "Canvas appearance opened.")
		desktop.keys(b"4")			# 主题 · 浅色
		desktop.keys(b"\r", "Canvas appearance applied.")	# the canvas is back on show
		# It says that it kept the look on a line over the air where the two
		# left icons open their tips; the switcher takes the line away.
		desktop.keys(b"d", "Desktop switcher opened.")
		desktop.keys(b"\x1b", "Desktop switcher closed.")
		away = look(desktop)
		light_box, _ = long_tip(desktop, away, "浅色的提示")
		assert light_box == absent_box, light_box
		short_tips(desktop, away, SHORT[:2])

		desktop.quit()
	finally:
		desktop.close()

	print("Dock tips: the pill opens its panel for its words in all three states, the other icons "
		  "keep the panels they always drew, nothing leaves the screen, in both themes passed")


if __name__ == "__main__":
	with tempfile.TemporaryDirectory(prefix="aik-dock-tip-") as name:
		run(Path(name))
