#!/usr/bin/env python3
"""The pinyin input method comes back in the session whose service was lost.

With the engine of the input method killed while a composition is on show, the
desktop falls back to letters typed straight in, drops the composition with its
letters and keeps the text a box already has on screen. From then on every
entry of the 中/英 switch (Ctrl+Space, the workspace button, the dock's pill and
the button of the Settings keyboard page) asks for the engine again: the
desktop launches it, letters go straight in while it starts, the button says
so, and once it is up Chinese composes, pages, commits and cancels as before,
in the composer and in the text boxes of Settings. Ten losses in one session
cost no descriptor and leave no child behind.

A helper that cannot run bounds the launches: at most three in a row come to
nothing and none within two seconds of the one before, and then the switch
only says that the user has to sign out and in again. An engine that came up
starts that count at zero, and one that merely died does not count. A desktop
started without --ime takes the switch for nothing, as it always did.

The real Rime helper runs behind a shell wrapper that can start it late or
make a launch come to nothing, so that the desktop can be seen while its
engine is starting and the count can be exercised at will. The frames are read
back as pixels, as in test_ime_fields.py. AIK_DESKTOP_IME_RECOVERY_PARTS, a
comma separated list of lost,bounded,reset,plain, runs those parts alone.
"""
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time

from frame_input import Desktop, Frame
from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW

ime = Path(sys.argv[7]).resolve()
PROOF = Path(os.environ["AIK_DESKTOP_PROOF"]) if os.environ.get("AIK_DESKTOP_PROOF") else None

# workspace.c: colours of the AI workspace and of Settings.
STRIP_BG = (0x20, 0x29, 0x2E)		# HEADER: the candidate strip
PREEDIT_BG = (0xDC, 0xEE, 0xE9)		# the pinyin typed so far, inside the box
NOTICE_BG = (0xF7, 0xF4, 0xEB)		# SOFT: the box of a notice, and of a button that is off
BUTTON_ON_BG = (0xE1, 0xEE, 0xE6)	# FOCUS: the input method button when it can be pressed
# Frame coordinates, from workspace.c.
COMPOSER = (303, 701, 1415, 768)	# the text box of a short draft
CANDIDATES = (303, 632, 1141, 697)	# the composer's candidates, over the box
NOTICE = (315, 674, 1403, 696)		# the box of a notice over the composer
COMPOSER_AREA = (303, 598, 1415, 817)	# the strip line, the box and its bar of buttons
BUTTON = (495, 773, 642, 817)		# the input method button under the composer
BUTTON_POINT = (568, 795)
PILL = (1020, 848, 1094, 900)		# the input method pill of the dock
PILL_POINT = (1057, 870)
WINDOW = (160, 58, 1280, 828)		# the Settings window
KB_BUTTON = (1052, 232, 1232, 276)	# the Keyboard page's 中/英 button
KB_BUTTON_POINT = (1142, 254)
KB_STATUS = (476, 250, 1018, 274)	# the line that says which script is in use
TEST_POINT = (800, 370)			# 输入交互测试区 of the Keyboard page
TEST_STRIP = (460, 398, 1248, 463)	# its candidates: under it, as wide as it is
TEST_TEXT = (470, 352, 1240, 388)	# its text, with the margins of the box
FILE = "文件".encode()			# what luna_pinyin offers first for wenjian
# shell.c: what the desktop prints of its engine.
RESTARTING = "Pinyin input restarting."
READY = "Pinyin input ready."
UNAVAILABLE = "Pinyin input unavailable."
GAVE_UP = "Pinyin input gave up after 3 failed launches: sign out and in again."
STAYS_OFF = "Pinyin input stays off for this login: sign out and in again."


def filled(frame, rect, color):
	"""The rectangle is mostly this one colour: a strip, a notice or a button is there."""
	x0, y0, x1, y1 = rect
	return frame.count(rect, color) > (x1 - x0) * (y1 - y0) * 3 // 4


def same(first, second, rect, what):
	"""Two frames must be alike inside the rectangle; the message says where they differ."""
	if first.crop(rect) != second.crop(rect):
		raise AssertionError(f"{what}: {first.changed(second, rect)}")


def settled(desktop, start, *markers):
	"""Wait for these lines of the log in this order, each after the one before."""
	for marker in markers:
		start = desktop.wait(marker, start)
	return start


def settle(desktop, start, *markers):
	"""Wait for these lines of the log, each somewhere after `start, then until the
	preview has answered a report written after them: the frame read next is theirs."""
	for marker in markers:
		desktop.wait(marker, start)
	desktop.quiet()
	desktop.fence()


def look(desktop, name=None):
	"""The frame on screen now, once a report written after the keys is answered, kept
	as evidence by name."""
	desktop.fence()
	png = desktop.screen.read_bytes()
	if name and PROOF:
		(PROOF / name).write_bytes(png)
	return Frame(png)


def engine(desktop):
	"""The pid of the desktop's pinyin engine, the child it has that runs --desktop;
	None without one."""
	pid = desktop.preview.pid
	for child in Path(f"/proc/{pid}/task/{pid}/children").read_text().split():
		try:
			if b"--desktop" in Path(f"/proc/{child}/cmdline").read_bytes():
				return int(child)
		except FileNotFoundError:	# gone between the two looks
			pass
	return None


def open_files(desktop):
	"""How many descriptors the desktop has open: the least of a few looks, so that
	one a system sample holds for a moment does not count."""
	counts = []
	for _ in range(3):
		counts.append(len(os.listdir(f"/proc/{desktop.preview.pid}/fd")))
		time.sleep(0.05)
	return min(counts)


def canvas_view(desktop):
	desktop.keys(b"\x1b[19~", "Canvas opened.")	# F8: the canvas with its dock
	desktop.move(1232, 870)
	desktop.move(700, 400)


def workspace(desktop):
	desktop.keys(b"a")				# over the canvas: back to the AI workspace


def finish(desktop):
	"""Leave the composer and close Settings (Esc does either; a second Esc is
	nothing), then end the preview: it must exit cleanly and give the terminal back."""
	desktop.keys(b"\x1b\x1b")
	desktop.quit()


def lost(desktop, start, name=None):
	"""The engine has just died: once the desktop has put it away, what is on screen."""
	settle(desktop, start, UNAVAILABLE)
	assert engine(desktop) is None, "the engine that died was left behind as a child"
	return look(desktop, name)


def turned(desktop, entry, start):
	"""Turn the switch to Chinese by one of its entries while the engine is gone, and
	wait for the engine: the entry must have asked the desktop for it."""
	if entry == "key":
		desktop.keys(b"\0")
	elif entry == "button":
		desktop.click(*BUTTON_POINT)
	elif entry == "pill":
		canvas_view(desktop)
		desktop.click(*PILL_POINT)
	else:
		desktop.keys(b"s")
		desktop.keys(b"5")			# the Keyboard page
		desktop.click(*KB_BUTTON_POINT)
	settled(desktop, start, RESTARTING, READY)
	desktop.quiet()
	desktop.fence()
	assert engine(desktop) is not None, f"{entry}: the engine did not come back"


def failing(desktop):
	"""Ask for the engine and wait for that launch to come to nothing: how many
	launches the desktop has made since it started."""
	start = len(desktop.output)
	desktop.keys(b"\0")
	settled(desktop, start, RESTARTING, UNAVAILABLE)
	desktop.quiet()
	desktop.fence()
	return desktop.output.count(RESTARTING.encode())


class Bench:
	"""A session seeded in a disposable home, and previews of it on a pseudo terminal."""

	def __init__(self, root):
		root.mkdir(mode=0o700, exist_ok=True)
		self.root = root
		home = root / "isolated-home"
		home.mkdir(mode=0o700)
		self.canvas = root / "canvas"
		self.canvas.mkdir(mode=0o700)
		self.dictionary = root / "desktop-dictionary"
		self.terminal_dictionary = root / "terminal-dictionary"
		self.database = root / "sessions.db"
		config = root / "model.toml"
		config.write_text(
			'[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
			'base_url="http://127.0.0.1:9/v1"\napi_key="fixture-not-a-key"\n',
			encoding="utf-8",
		)
		self.env = {
			**os.environ,
			"HOME": str(home), "AIK_IME_SCHEMA": "luna_pinyin", "AIK_IME_USERDIR": str(self.terminal_dictionary),
			"AIK_DESKTOP_IME_USERDIR": str(self.dictionary), "OCC_MODEL_TOML": str(config),
			"OCC_PROVIDER_TOML": str(root / "missing-provider.toml"),
			"OCC_DB": str(self.database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
		}

		def seed(command, *args):
			return subprocess.check_output((FIXTURE, command, self.database, *args),
						       text=True, encoding="utf-8", env=self.env).strip()

		self.sid = seed("create")
		seed("title", self.sid, "拼音中断后恢复联调")
		seed("user", self.sid, "输入法中断以后，同一次登录里要能接着用。")
		seed("answer", self.sid, "可以先组一个词，再让它中断。")
		# The real helper behind a shell wrapper: a number in the delay file makes
		# the launch wait that many seconds, as a slow engine would, and while the
		# fail file exists a launch comes to nothing.
		self.delay = root / "start-delay"
		self.fail = root / "fail-launch"
		self.helper = root / "late-ime"
		self.helper.write_text(
			'#!/bin/sh\n'
			'# The pinyin helper of test_ime_recovery.py: the real one behind two files.\n'
			f'[ -f "{self.fail}" ] && exit 1\n'
			f'delay=$(cat "{self.delay}" 2>/dev/null)\n'
			'[ -n "$delay" ] && sleep "$delay"\n'
			f'exec "{ime}" "$@"\n',
			encoding="utf-8",
		)
		self.helper.chmod(0o755)

	def launch(self, name, helper):
		"""A preview of the session on a pseudo terminal, with the pinyin engine
		`helper` or without one."""
		args = [PREVIEW, self.root / f"{name}.png", FONT, FACE, "--canvas", self.canvas,
			"--chat", OCC, self.database]
		if helper:
			args += ["--ime", str(helper)]
		return Desktop(tuple(args + [str(self.root / f"{name}.sock"), self.sid]), self.env,
				self.root / f"{name}.sock", (BRIDGE, self.database), self.root / f"{name}.png")


def part_lost(directory):
	"""A word on screen and a composition under way when the engine is killed; each
	entry of the switch brings the engine back; ten losses in one session."""
	bench = Bench(directory)
	desktop = bench.launch("pinyin", bench.helper)
	try:
		settle(desktop, 0, READY, "Recent messages (2)", "Workspace overview updated.")
		desktop.move(700, 400)
		assert engine(desktop) is not None, "the engine is not running"
		baseline = open_files(desktop)

		# What Settings says with the engine in good order, and what its test
		# field shows for a word typed as UTF-8 in English.
		desktop.keys(b"s")
		desktop.keys(b"5")
		desktop.click(*TEST_POINT)
		desktop.keys(FILE)
		typed_file = look(desktop).crop(TEST_TEXT)
		desktop.keys(b"\x15")
		desktop.keys(b"\0")				# Chinese, inside Settings
		frame = look(desktop, "01-keyboard-page-chinese.png")
		keyboard = frame.crop(KB_BUTTON), frame.crop(KB_STATUS)
		desktop.keys(b"\0")				# English again
		desktop.keys(b"\t")				# leaves the test field
		desktop.keys(b"\x1b")				# closes Settings

		# What the composer shows for text typed straight in.
		desktop.keys(b"iab")				# i: the composer takes the keys
		typed_ab = look(desktop).crop(COMPOSER)
		desktop.keys(b"\x15")
		typed_empty = look(desktop).crop(COMPOSER)
		assert typed_ab != typed_empty, "the letters did not go into the composer"

		# A word committed from the candidates, then letters in English, ...
		desktop.keys(b"\0")				# Chinese
		desktop.keys(b"ni ")				# the first candidate of ni
		frame = look(desktop, "02-word-on-screen.png")
		word, button_chinese = frame.crop(COMPOSER), frame.crop(BUTTON)
		assert word not in (typed_ab, typed_empty), "the candidate did not go in"
		desktop.keys(b"\0")				# English
		desktop.keys(b"x")
		word_x = look(desktop).crop(COMPOSER)
		desktop.keys(b"y")
		word_xy = look(desktop).crop(COMPOSER)
		assert word_x != word and word_xy != word_x, "the letters did not go in"

		# ..., and a composition under way when the engine dies.
		desktop.keys(b"\x15")
		desktop.keys(b"\0")				# Chinese
		desktop.keys(b"ni ")
		assert look(desktop).crop(COMPOSER) == word, "the word did not go in the same way twice"
		desktop.keys(b"ha")				# ha, composing
		composing = look(desktop, "03-composing.png")
		assert filled(composing, CANDIDATES, STRIP_BG), "no candidates before the engine died"
		assert composing.crop(COMPOSER) != word, "the pinyin is not shown in the composer"
		start = len(desktop.output)
		os.kill(engine(desktop), signal.SIGKILL)

		# The engine is gone: the word on screen stays, the composition goes with
		# its letters, and the desktop says so.
		gone = lost(desktop, start, "04-engine-lost.png")
		assert gone.crop(COMPOSER) == word, "the word on screen was lost with the engine"
		assert not filled(gone, CANDIDATES, STRIP_BG), "the candidates stayed after the engine died"
		assert filled(gone, NOTICE, NOTICE_BG), "nothing on screen said that pinyin was gone"
		assert gone.crop(BUTTON) != button_chinese, "the button still says Chinese"
		assert filled(gone, BUTTON, BUTTON_ON_BG), "the button cannot be pressed to get pinyin back"
		assert open_files(desktop) <= baseline - 1, "the dead engine left a descriptor open"
		desktop.keys(b"xy")
		frame = look(desktop, "05-letters-straight-in.png")
		assert frame.crop(COMPOSER) == word_xy, "letters after the loss did not go straight in"
		assert not filled(frame, NOTICE, NOTICE_BG), "typing did not put the notice away"

		# Ctrl+Space asks for the engine. Letters go straight in while it starts,
		# and the button says that it is starting.
		bench.delay.write_text("5")
		start = len(desktop.output)
		desktop.keys(b"\0")
		settle(desktop, start, RESTARTING)
		assert READY.encode() not in desktop.output[start:], "the engine was up at once"
		starting = look(desktop, "06-engine-starting.png")
		assert starting.crop(BUTTON) not in (gone.crop(BUTTON), button_chinese), \
			"the button does not say that the engine is starting"
		assert not filled(starting, NOTICE, NOTICE_BG), "the old notice is still up while the engine starts"
		desktop.keys(b"\x15ab")
		frame = look(desktop, "07-letters-straight-in-while-starting.png")
		assert READY.encode() not in desktop.output[start:], "the engine was up before the letters went in"
		assert frame.crop(COMPOSER) == typed_ab, "letters typed while the engine starts did not go straight in"
		assert not filled(frame, CANDIDATES, STRIP_BG), "letters composed before the engine was up"
		bench.delay.unlink()
		settle(desktop, start, READY)
		frame = look(desktop, "08-engine-back.png")
		assert frame.crop(BUTTON) == button_chinese, "the button does not say Chinese with the engine back"
		assert engine(desktop) is not None and open_files(desktop) == baseline, \
			"the engine that came back cost a descriptor"

		# Composing, choosing, cancelling and paging are back.
		desktop.keys(b"\x15ni ")
		assert look(desktop).crop(COMPOSER) == word, "the candidate did not go in with the engine back"
		desktop.keys(b"\x15ni")
		frame = look(desktop, "09-composing-again.png")
		assert filled(frame, CANDIDATES, STRIP_BG), "no candidates with the engine back"
		assert frame.count(COMPOSER, PREEDIT_BG) > 0, "the pinyin is not shown with the engine back"
		strip = frame.crop(CANDIDATES)
		desktop.keys(b"\x1b")				# the input method takes this one
		frame = look(desktop)
		assert frame.crop(COMPOSER) == typed_empty, "Esc did not drop the composition"
		assert not filled(frame, CANDIDATES, STRIP_BG), "Esc did not put the candidates away"
		desktop.keys(b"ni=")
		frame = look(desktop, "10-paging-again.png")
		assert filled(frame, CANDIDATES, STRIP_BG) and frame.crop(CANDIDATES) != strip, "- / = do not page"
		desktop.keys(b"\x1b")
		desktop.keys(b"\x15")

		# Each entry of the switch brings the engine back after another loss.
		for entry in ("button", "pill", "settings"):
			start = len(desktop.output)
			desktop.keys(b"\x15ni ")
			desktop.keys(b"ha")
			os.kill(engine(desktop), signal.SIGKILL)
			gone = lost(desktop, start)
			assert gone.crop(COMPOSER) == word, f"[{entry}] the word on screen did not stay"
			assert open_files(desktop) <= baseline - 1, f"[{entry}] the dead engine left a descriptor open"
			if entry == "settings":
				desktop.keys(b"\x1b")		# leaves the composer: s would go into the draft
			turned(desktop, entry, start)
			assert open_files(desktop) == baseline, f"[{entry}] the engine that came back cost a descriptor"
			if entry == "pill":
				workspace(desktop)
			if entry == "settings":
				frame = look(desktop, "11-settings-after-recovery.png")
				assert frame.crop(KB_BUTTON) == keyboard[0], "the Keyboard page button does not say Chinese"
				assert frame.crop(KB_STATUS) == keyboard[1], "the Keyboard page does not say Chinese"
				# Its text box composes through the engine that came back.
				desktop.click(*TEST_POINT)
				desktop.keys(b"wenjian")
				assert filled(look(desktop), TEST_STRIP, STRIP_BG), "no candidates under the test field"
				desktop.keys(b" ")
				frame = look(desktop, "12-settings-box-after-recovery.png")
				assert frame.crop(TEST_TEXT) == typed_file, \
					"the test field did not take the word it takes in English"
				assert not filled(frame, TEST_STRIP, STRIP_BG), "the candidates stayed under the test field"
				desktop.keys(b"\x15")
				desktop.keys(b"\t")
				desktop.keys(b"\x1b")		# closes Settings
				desktop.keys(b"i")			# the composer takes the keys again
			desktop.keys(b"\x15ni ")
			assert look(desktop).crop(COMPOSER) == word, f"[{entry}] the composer did not compose afterwards"

		# Six more by Ctrl+Space: ten losses and ten engines in one session.
		for _ in range(6):
			start = len(desktop.output)
			desktop.keys(b"\x15ni ")
			desktop.keys(b"ha")
			os.kill(engine(desktop), signal.SIGKILL)
			gone = lost(desktop, start)
			assert gone.crop(COMPOSER) == word, "the word on screen did not stay"
			assert open_files(desktop) <= baseline - 1, "the dead engine left a descriptor open"
			turned(desktop, "key", start)
			assert open_files(desktop) == baseline, "the engines that came back cost descriptors"
		finish(desktop)
	finally:
		desktop.close()
	assert bench.dictionary.stat().st_mode & 0o777 == 0o700
	assert not bench.terminal_dictionary.exists()


def bounded(bench, name, helper):
	"""A helper that cannot run: three launches in a row come to nothing, none within
	two seconds of the one before, and then the switch only says why."""
	desktop = bench.launch(name, helper)
	try:
		settle(desktop, 0, UNAVAILABLE, "Recent messages (2)", "Workspace overview updated.")
		desktop.move(700, 400)
		assert engine(desktop) is None, "a helper that cannot run is running"
		first = open_files(desktop)
		retrying = look(desktop, f"13-{name}-first-failure.png")
		assert filled(retrying, NOTICE, NOTICE_BG), "nothing on screen said that the launch failed"
		assert filled(retrying, BUTTON, BUTTON_ON_BG), "the button cannot be pressed to try again"
		log = desktop.output
		assert RESTARTING.encode() not in log and GAVE_UP.encode() not in log, log
		assert log.count(UNAVAILABLE.encode()) == 1, log
		launched = []
		for _ in (1, 2):				# the two launches that are left
			start = len(desktop.output)
			desktop.keys(b"\0")
			desktop.wait(RESTARTING, start)
			launched.append(time.monotonic())
			settle(desktop, start, UNAVAILABLE)
		assert desktop.output.count(RESTARTING.encode()) == 2
		assert GAVE_UP.encode() in desktop.output[start:], desktop.output[start:]
		# Not one launch within two seconds of the one before: the second retry was
		# asked for at once, and came this much later than the first.
		gap = launched[1] - launched[0]
		assert 1.7 <= gap <= 6.0, f"{gap:.2f} s between the second and the third launch"
		gave_up = look(desktop, f"14-{name}-gave-up.png")
		assert filled(gave_up, NOTICE, NOTICE_BG), "nothing on screen said why pinyin stays off"
		assert gave_up.crop(NOTICE) != retrying.crop(NOTICE), "the notice is still the one of a launch to retry"
		assert not filled(gave_up, BUTTON, BUTTON_ON_BG), "the button can still be pressed"
		before = desktop.output.count(RESTARTING.encode())

		# Every entry of the switch says why pinyin stays off, or is off, and
		# none launches the helper again.
		desktop.keys(b"s")
		desktop.keys(b"5")
		page = look(desktop).crop(WINDOW)
		printed = desktop.click(*KB_BUTTON_POINT)	# off: nothing happens
		assert RESTARTING not in printed and look(desktop).crop(WINDOW) == page, printed
		desktop.keys(b"\x1b")			# closes Settings
		canvas_view(desktop)
		printed = desktop.click(*PILL_POINT)
		assert STAYS_OFF in printed and RESTARTING not in printed, printed
		workspace(desktop)
		printed = desktop.keys(b"\0")
		assert STAYS_OFF in printed and RESTARTING not in printed, printed
		printed = desktop.click(*BUTTON_POINT)		# off
		assert RESTARTING not in printed, printed
		# Longer than the pause between two launches: nothing was put off.
		time.sleep(2.5)
		desktop.quiet()
		desktop.fence()
		assert desktop.output.count(RESTARTING.encode()) == before, "the helper was launched past the limit"
		assert desktop.output.count(UNAVAILABLE.encode()) == 3
		assert engine(desktop) is None and open_files(desktop) == first, "something is running or open past the limit"
		same(look(desktop, f"15-{name}-past-the-limit.png"), gave_up, NOTICE, "the notice changed")
		finish(desktop)
	finally:
		desktop.close()


def part_bounded(directory):
	"""Two helpers that cannot run: one that exits at once (/bin/false) and one
	that is not there to run (a path that does not exist)."""
	for name, helper in (("false", "/bin/false"), ("missing", directory / "no-such-dir" / "aik-ime")):
		bounded(Bench(directory / name), name, helper)


def part_reset(directory):
	"""Launches that came to nothing are forgotten once an engine came up: it takes
	three more to give up. An engine that merely died does not count."""
	bench = Bench(directory)
	bench.fail.touch()
	desktop = bench.launch("flaky", bench.helper)
	try:
		settle(desktop, 0, UNAVAILABLE, "Recent messages (2)", "Workspace overview updated.")
		desktop.move(700, 400)
		assert failing(desktop) == 1, "the second launch is not the second"
		bench.fail.unlink()
		start = len(desktop.output)
		desktop.keys(b"\0")
		settle(desktop, start, RESTARTING, READY)
		assert engine(desktop) is not None, "the engine did not come up when the helper could run"
		bench.fail.touch()
		start = len(desktop.output)
		os.kill(engine(desktop), signal.SIGKILL)
		lost(desktop, start)
		assert failing(desktop) == 3 and GAVE_UP.encode() not in desktop.output, "a count that was not started at zero"
		assert failing(desktop) == 4 and GAVE_UP.encode() not in desktop.output, "the desktop gave up one launch too soon"
		assert failing(desktop) == 5 and GAVE_UP.encode() in desktop.output, "the desktop did not give up"
		printed = desktop.keys(b"\0")
		assert STAYS_OFF in printed and RESTARTING not in printed, printed
		assert engine(desktop) is None
		finish(desktop)
	finally:
		desktop.close()


def part_plain(directory):
	"""Without --ime the switch does nothing, as it always did."""
	bench = Bench(directory)
	desktop = bench.launch("plain", None)
	try:
		settle(desktop, 0, "Recent messages (2)", "Workspace overview updated.")
		desktop.move(700, 400)
		assert engine(desktop) is None, "a desktop without --ime has an engine"
		desktop.keys(b"iab")
		before = look(desktop, "16-plain-composer.png")
		desktop.keys(b"\0\0")			# off and on
		same(look(desktop), before, COMPOSER_AREA, "Ctrl+Space changed the composer without --ime")
		canvas_view(desktop)
		pill = look(desktop).crop(PILL)		# with no pointer on it, as after the click
		printed = desktop.click(*PILL_POINT)
		desktop.move(700, 400)
		assert look(desktop).crop(PILL) == pill, "the dock's pill turns without --ime"
		assert "Pinyin" not in printed, printed
		workspace(desktop)
		desktop.keys(b"\x1b")			# leaves the composer
		desktop.keys(b"s")
		desktop.keys(b"5")
		page = look(desktop).crop(WINDOW)
		desktop.click(*KB_BUTTON_POINT)		# off
		assert look(desktop).crop(WINDOW) == page, "the Keyboard page button does something without --ime"
		assert b"Pinyin" not in desktop.output, "a desktop without --ime spoke of pinyin"
		assert engine(desktop) is None
		finish(desktop)
	finally:
		desktop.close()


RUNS = {"lost": part_lost, "bounded": part_bounded, "reset": part_reset, "plain": part_plain}

if __name__ == "__main__":
	if PROOF:
		PROOF.mkdir(parents=True, exist_ok=True)
	selected = os.environ.get("AIK_DESKTOP_IME_RECOVERY_PARTS")
	parts = selected.split(",") if selected else list(RUNS)
	for part in parts:
		with tempfile.TemporaryDirectory(prefix=f"aik-desktop-ime-recovery-{part}-") as name:
			RUNS[part](Path(name))
	print(f"Desktop input method recovery ({', '.join(parts)}): the word on screen stays and letters go "
	      "straight in after the engine dies; Ctrl+Space, the workspace button, the dock's pill and the "
	      "Settings button each bring the engine back, and Chinese composes, pages, commits and cancels "
	      "again, in the composer and in Settings; three failed launches in a row, two seconds apart, "
	      "end in a notice to sign out and in again, and an engine that came up starts that count at "
	      "zero; ten losses leave no descriptor or child behind; without --ime the switch does nothing "
	      "passed")
