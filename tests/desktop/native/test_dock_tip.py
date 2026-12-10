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
"""
from pathlib import Path
import os
import signal
import sys
import tempfile

from test_ime_recovery import Bench, READY, UNAVAILABLE, canvas_view, engine, look, settle

ime = Path(sys.argv[7]).resolve()

PILL_POINT = (1057, 870)		# the input method pill of the dock
AWAY = (700, 400)			# a point of the desktop no icon of the dock sits under
BAND = (0, 770, 1440, 845)		# the air above the dock, where a tip alone opens
RIGHT_EDGE = 1406			# surface.h: a tip keeps this margin from the screen's right edge

# The icons of the dock whose tips the fixed panel already held, hovered at the
# point each answer comes from: the panel they draw is (left, 800, width, 38),
# to the pixel. The audio entry says which devices it found: the eight glyphs
# of 音频设备已检测到 measure 200 pixels with the face here and open the panel
# to 222 where the fixed one cut them short, 暂无音频设备 keeps 202; the rest
# keep the width they have always shown whatever the machine reports.
SHORT = (
	(42, 18, (202, ), "应用"),
	(98, 74, (202, ), "画布总览"),
	(574, 550, (202, ), "文件任务"),
	(1124, 1100, (202, ), "网络"),
	(1178, 1154, (202, 222), "声音"),
	(1232, 1204, (202, ), "设置"),		# where the fixed panel already had to sit
	(1286, 1204, (202, ), "通知"),
)


def tip_panel(frame, away, what):
	"""The panel the tip drew: the box of what changed in the air above the dock."""
	count, box = frame.changed(away, BAND)
	assert count and box, f"{what}: no tip opened above the dock"
	left, top, right, bottom = box
	assert top >= BAND[1] and bottom < BAND[3], f"{what}: the panel left the frame: {box}"
	assert left >= 0 and right < RIGHT_EDGE, f"{what}: the panel left the screen: {box}"
	return left, top, right - left + 1, bottom - top + 1


def hovered(desktop, point, away, what):
	"""The panel of the tip of one icon of the dock, and the frame it drew in."""
	desktop.move(*point)
	frame = look(desktop)
	desktop.move(*AWAY)
	return tip_panel(frame, away, what), frame


def short_tips(desktop, away):
	"""The tips of the other icons: exactly the panels they always drew."""
	for point, left, widths, what in SHORT:
		box, _ = hovered(desktop, (point, 870), away, what)
		assert box[0] == left and box[1] == 800 and box[3] == 38 and box[2] in widths, f"{what}: {box}"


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
		english_box, english = hovered(desktop, PILL_POINT, away, "英文可用")
		assert english_box[1] == 800 and english_box[3] == 38, english_box
		assert english_box[2] > 202, english_box
		assert english_box[0] == 1020 or english_box[0] + english_box[2] == RIGHT_EDGE, english_box

		# Chinese: other words, another panel, still complete.
		desktop.keys(b"\0")			# Ctrl+Space over the canvas: the pill alone changes
		chinese_box, chinese = hovered(desktop, PILL_POINT, away, "中文")
		assert chinese_box[1] == 800 and chinese_box[3] == 38, chinese_box
		assert 202 < chinese_box[2] < english_box[2], chinese_box

		# The engine lost: the longest words of the pill, and the widest panel.
		start = len(desktop.output)
		os.kill(engine(desktop), signal.SIGKILL)
		settle(desktop, start, UNAVAILABLE)
		gone_box, gone = hovered(desktop, PILL_POINT, away, "引擎不可用")
		assert gone_box[1] == 800 and gone_box[3] == 38, gone_box
		assert gone_box[2] > english_box[2] and gone_box[2] > chinese_box[2], gone_box
		assert gone_box[0] == 1020 or gone_box[0] + gone_box[2] == RIGHT_EDGE, gone_box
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
		absent_box, _ = hovered(desktop, PILL_POINT, away, "拼音输入法不可用")
		assert absent_box[1] == 800 and absent_box[3] == 38, absent_box
		assert absent_box[2] > 202, absent_box
		for point, left, widths, what in SHORT[:2]:
			box, _ = hovered(desktop, (point, 870), away, what)
			assert box[0] == left and box[1] == 800 and box[3] == 38 and box[2] in widths, f"{what}: {box}"

		desktop.keys(b"w", "Canvas appearance opened.")
		desktop.keys(b"4")			# 主题 · 浅色
		desktop.keys(b"\r", "Canvas appearance applied.")	# the canvas is back on show
		away = look(desktop)
		light_box, _ = hovered(desktop, PILL_POINT, away, "浅色的提示")
		assert light_box == absent_box, light_box
		for point, left, widths, what in SHORT[:2]:
			box, _ = hovered(desktop, (point, 870), away, what)
			assert box[0] == left and box[1] == 800 and box[3] == 38 and box[2] in widths, f"{what}: {box}"

		desktop.quit()
	finally:
		desktop.close()

	print("Dock tips: the pill opens its panel for its words in all three states, the other icons "
		  "keep the panels they always drew, nothing leaves the screen, in both themes passed")


if __name__ == "__main__":
	with tempfile.TemporaryDirectory(prefix="aik-dock-tip-") as name:
		run(Path(name))
