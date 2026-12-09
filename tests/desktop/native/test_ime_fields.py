#!/usr/bin/env python3
"""The pinyin input method over every text box of Settings, through a PTY.

中/英 is one state of the desktop. In Chinese the search box, the input test
field of the Keyboard page and the Base URL and model boxes of the custom
connection form compose through the same Rime helper as the composer: the
pinyin shows in the box, the candidates in the composer's strip under it, and
the word chosen goes into that box and nowhere else. The API key box never
composes: it keeps the letters as typed, masked. Ctrl+Space turns the switch
inside Settings as well, and the button of the Keyboard page, the workspace
button and the dock's pill all show the same state. A composition left behind,
by a click elsewhere, by Esc, by a page that changed or by Settings closing,
is dropped with its letters. In English the boxes take the keys as they did
before there was an input method over them: a second preview is started
without one, and its boxes must look the same. Runs the in-tree Rime helper
like test_ime.py and the loopback model of test_model_setup.py.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from frame_input import Desktop
from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW, history
from test_model_setup import GOOD, Loopback

ime = Path(sys.argv[7]).resolve()

# workspace.c: the colours of the shared input control.
STRIP_BG = (0x20, 0x29, 0x2E)		# HEADER, the candidate strip
PREEDIT_BG = (0xDC, 0xEE, 0xE9)		# the pinyin typed so far, inside the box
# Frame coordinates, from workspace.c.
WINDOW = (160, 58, 1280, 828)		# the Settings window
ABOVE_DOCK = (0, 0, 1440, 848)		# the frame without the dock and its clock
SEARCH = (176, 128, 412, 166)		# the search box of the Settings sidebar
SIDEBAR = (160, 170, 428, 810)		# the category list under it
SEARCH_STRIP = (176, 170, 1014, 235)	# its candidates: under it, as wide as the composer's strip
KB_BUTTON = (1052, 232, 1232, 276)	# the Keyboard page's 中/英 button
KB_STATUS = (476, 250, 1018, 274)	# the line that says which script is in use
TEST_FIELD = (460, 348, 1248, 394)	# 输入交互测试区 of the Keyboard page
TEST_TEXT = (470, 352, 1240, 388)	# its text, with the margins of the box
TEST_STRIP = (460, 398, 1248, 463)	# its candidates: under it, as wide as it is
URL_BOX = (460, 366, 1248, 410)		# the three boxes of the custom connection form
MODEL_BOX = (460, 450, 1248, 494)
KEY_BOX = (460, 534, 1248, 578)
URL_TEXT = (470, 369, 1240, 405)	# the text of the first two: the test field's, 17 rows lower
MODEL_TEXT = (470, 453, 1240, 489)
URL_STRIP = (460, 414, 1248, 479)	# the candidates of the first two
MODEL_STRIP = (460, 498, 1248, 563)
BELOW_KEY = (460, 582, 1248, 660)	# where the candidates of the key box would be
BUTTON = (495, 773, 642, 817)		# the input method button under the composer
PILL = (1020, 848, 1094, 900)		# the input method pill of the dock
SEARCH_POINT = (300, 146)
TEST_POINT = (800, 370)
KB_BUTTON_POINT = (1142, 254)		# the Keyboard page's 中/英 button
SECOND_CANDIDATE = (700, 440)		# the second candidate under the test field
BODY_POINT = (800, 620)			# the shortcuts box of the Keyboard page: no control
APPEARANCE = (294, 226)			# the 外观 row of the sidebar
FILE = "文件".encode()			# what luna_pinyin offers first for wenjian
WORD = "模型".encode()			# and for moxing


def strip_at(frame, rect):
    """The candidate strip covers the rectangle: its background fills it."""
    x0, y0, x1, y1 = rect
    return frame.count(rect, STRIP_BG) > (x1 - x0) * (y1 - y0) * 3 // 4


def same(first, second, rect, what):
    """Two frames must be alike inside the rectangle (two crops when it is
    None); the message says where they differ."""
    if rect is not None and first.crop(rect) != second.crop(rect):
        raise AssertionError(f"{what}: {first.changed(second, rect)}")
    if rect is None and first != second:
        raise AssertionError(what)


def run(directory):
    home = directory / "isolated-home"
    home.mkdir(mode=0o700)
    canvas = directory / "canvas"
    canvas.mkdir(mode=0o700)
    dictionary = directory / "desktop-dictionary"
    terminal_dictionary = directory / "terminal-dictionary"
    database = directory / "sessions.db"
    # The model setup writes ~/.aikernel/model.toml of this home: the form is
    # writable and nothing of the seat is touched.
    env = {
        **os.environ,
        "HOME": str(home), "AIK_IME_SCHEMA": "luna_pinyin", "AIK_IME_USERDIR": str(terminal_dictionary),
        "AIK_DESKTOP_IME_USERDIR": str(dictionary), "OCC_PROVIDER_TOML": str(directory / "missing.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }
    env.pop("OCC_MODEL_TOML", None)

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), text=True, env=env).strip()

    sid = seed("create")
    seed("title", sid, "设置文本框拼音联调")
    seed("user", sid, "我们在设置的文本框里试用拼音。")
    seed("answer", sid, "可以从搜索框开始。")
    model = Loopback()
    english = {}		# the boxes in English, with the input method present
    evidence = {}

    def launch(name, pinyin):
        args = [PREVIEW, directory / f"{name}.png", FONT, FACE, "--canvas", canvas,
                "--chat", OCC, database, "--model-setup"]
        if pinyin:
            args += ["--ime", ime]
        return Desktop(tuple(args + [str(directory / f"{name}.sock"), sid]), env,
                       directory / f"{name}.sock", (BRIDGE, database), directory / f"{name}.png")

    def opened(desktop, model_page):
        """Settings from the AI workspace (on its model page), or the model
        page from another page: the model status is read in, which prints a
        line of its own."""
        start = len(desktop.output)
        desktop.keys(b"1" if model_page else b"s")
        desktop.wait("Model settings loaded.", start)
        desktop.fence()

    def shot(desktop, name):
        evidence[name] = desktop.screen.read_bytes()

    try:
        desktop = launch("pinyin", True)
        try:
            ready(desktop, True)
            # What the switch looks like in the AI workspace and on the dock.
            button_english = desktop.frame().crop(BUTTON)
            canvas_view(desktop)
            pill_english = pill(desktop)
            desktop.keys(b"\0")				# Ctrl+Space over the canvas
            pill_chinese = pill(desktop)
            workspace(desktop)
            button_chinese = desktop.frame().crop(BUTTON)
            assert button_chinese != button_english and pill_chinese != pill_english
            desktop.keys(b"\0")				# back to English where the workspace shows it
            desktop.keys(b"\x1b")			# the switch gave the composer the keys; leave it
            same(desktop.frame().crop(BUTTON), button_english, None, "the workspace button did not turn back")

            # In English the boxes take the keys as typed.
            opened(desktop, False)
            desktop.click(*SEARCH_POINT)
            desktop.keys(b"wenjian")
            english["search"] = desktop.frame().crop(SEARCH)
            desktop.keys(b"\x15")
            desktop.keys(b"\t")			# leaves the search box
            desktop.keys(b"5")				# Keyboard page
            keyboard_english = desktop.frame()
            desktop.click(*TEST_POINT)
            test_focused_english = desktop.frame()
            desktop.keys(b"wenjian")
            english["test"] = desktop.frame().crop(TEST_FIELD)
            desktop.keys(b"\x15")
            desktop.keys(b"\t")
            opened(desktop, True)			# the custom connection form
            desktop.keys(b"e")
            editor = desktop.frame()			# empty, the address box with the keys
            desktop.keys(b"abc")
            english["url"] = desktop.frame().crop(URL_BOX)
            desktop.keys(b"\tdef")
            english["model"] = desktop.frame().crop(MODEL_BOX)
            desktop.keys(b"\txyz")
            english["key"] = desktop.frame().crop(KEY_BOX)
            desktop.keys(b"\x1b")			# leaves the form
            desktop.keys(b"e")
            desktop.keys(b"\t")
            editor_model = desktop.frame()		# empty, the model box with the keys
            desktop.keys(b"\t")
            editor_key = desktop.frame()		# empty, the key box with the keys
            desktop.keys(b"\x1b")
            desktop.keys(b"4")				# Appearance page
            appearance = desktop.frame()

            # Ctrl+Space inside Settings: the keyboard page's button turns with it.
            desktop.keys(b"5")
            same(desktop.frame(), keyboard_english, WINDOW, "the Keyboard page did not come back as it was")
            kb_english = desktop.frame().crop(KB_BUTTON)
            status_english = desktop.frame().crop(KB_STATUS)
            desktop.keys(b"\0")
            kb_chinese = desktop.frame().crop(KB_BUTTON)
            assert kb_chinese != kb_english
            assert desktop.frame().crop(KB_STATUS) != status_english
            # The page's own button is the same switch.
            desktop.click(*KB_BUTTON_POINT)
            same(desktop.frame().crop(KB_BUTTON), kb_english, None, "the Keyboard page button is not the same switch")
            desktop.click(*KB_BUTTON_POINT)
            same(desktop.frame().crop(KB_BUTTON), kb_chinese, None, "the Keyboard page button did not turn back")
            # The workspace and the dock say the same.
            desktop.keys(b"\x1b")			# closes Settings
            same(desktop.frame().crop(BUTTON), button_chinese, None,
                 "Settings turned a switch the workspace button does not show")
            desk_chinese = desktop.frame()
            canvas_view(desktop)
            same(pill(desktop), pill_chinese, None, "the dock does not show the state Settings set")
            workspace(desktop)
            opened(desktop, False)
            desktop.keys(b"5")
            same(desktop.frame().crop(KB_BUTTON), kb_chinese, None, "the Keyboard page did not keep the state")
            keyboard_page = desktop.frame()		# from here on everything is in Chinese

            # The input test field composes.
            desktop.click(*TEST_POINT)
            test_focused = desktop.frame()		# with the keys, empty
            desktop.keys(FILE)				# typed as UTF-8: what a chosen candidate must look like
            test_direct = desktop.frame()
            desktop.keys(b"\x15")
            same(desktop.frame(), test_focused, WINDOW, "Ctrl+U did not empty the test field")
            desktop.keys(b"wenjian")
            test_composing = desktop.frame()
            shot(desktop, "01-test-field-composing.png")
            assert strip_at(test_composing, TEST_STRIP), "no candidates under the test field"
            assert test_composing.count(TEST_FIELD, PREEDIT_BG) > 0, "the pinyin is not shown in the test field"
            same(test_composing, test_focused, SIDEBAR, "the pinyin reached the search box")
            # While the candidates are up the edit keys wait, as they do in the composer.
            for sequence in (b"\x1b[1;2D", b"\x1b[D", b"\x1b[1;2H", b"\x1b[Z"):
                desktop.keys(sequence)
                same(desktop.frame(), test_composing, WINDOW, f"{sequence!r} did not wait for the candidates")
            desktop.keys(b"=")
            next_page = desktop.frame()
            assert next_page.crop(TEST_STRIP) != test_composing.crop(TEST_STRIP), "- / = do not page the candidates"
            same(next_page, test_composing, TEST_FIELD, "paging moved the pinyin")
            desktop.keys(b"-")
            same(desktop.frame(), test_composing, WINDOW, "the page before did not come back")
            desktop.keys(b"1")				# the first candidate, by its number
            same(desktop.frame(), test_direct, WINDOW,
                 "the candidate did not go into the test field as typed text does")
            desktop.keys(b"\x15")
            # By Enter, in the forms the terminal reports it.
            for sequence in (b"\x1b[13u", b"\x1b[13;2u", b"\x1b[13;5u"):
                desktop.keys(b"wenjian")
                desktop.keys(sequence)
                same(desktop.frame(), test_direct, WINDOW, f"{sequence!r} did not commit the candidate")
                desktop.keys(b"\x15")
            # By a click on it.
            desktop.keys(b"wenjian")
            desktop.click(*SECOND_CANDIDATE)
            picked = desktop.frame()
            assert not strip_at(picked, TEST_STRIP), "the candidates stayed after one was clicked"
            assert picked.crop(TEST_FIELD) not in (test_focused.crop(TEST_FIELD), test_direct.crop(TEST_FIELD))
            desktop.keys(b"\x15")
            same(desktop.frame(), test_focused, WINDOW, "Ctrl+U did not empty the test field after a click")

            # A composition left behind is dropped with its letters.
            desktop.keys(b"wenjian")
            desktop.click(*BODY_POINT)
            same(desktop.frame(), keyboard_page, WINDOW, "a click elsewhere did not drop the composition")
            desktop.click(*TEST_POINT)
            desktop.keys(b"wenjian")
            desktop.keys(b"\x1b")			# the input method takes this one
            same(desktop.frame(), test_focused, WINDOW, "Esc did not drop the composition and keep the field")
            desktop.keys(b"\x1b")			# the field takes this one
            same(desktop.frame(), keyboard_page, WINDOW, "Esc did not leave the test field")
            desktop.click(*TEST_POINT)
            desktop.keys(b"wenjian")
            desktop.click(*APPEARANCE)
            same(desktop.frame(), appearance, WINDOW, "a page change did not drop the composition")
            desktop.keys(b"5")
            same(desktop.frame(), keyboard_page, WINDOW, "the composition left its letters in the test field")
            # Turning the switch does the same, and the box goes on in English.
            desktop.click(*TEST_POINT)
            desktop.keys(b"wenjian")
            desktop.keys(b"\0")
            same(desktop.frame(), test_focused_english, WINDOW,
                 "Ctrl+Space did not drop the composition and keep the field")
            desktop.keys(b"wenjian")
            same(desktop.frame().crop(TEST_FIELD), english["test"], None,
                 "the letters did not go in as typed once the switch said English")
            desktop.keys(b"\x15")
            desktop.keys(b"\0")
            same(desktop.frame(), test_focused, WINDOW, "Ctrl+Space did not turn the field back to Chinese")
            desktop.keys(b"wenjian")
            desktop.click(*KB_BUTTON_POINT)		# the page's button: the field loses the keys as well
            same(desktop.frame(), keyboard_english, WINDOW, "the Keyboard page button did not drop the composition")
            desktop.click(*KB_BUTTON_POINT)
            same(desktop.frame(), keyboard_page, WINDOW, "the Keyboard page button did not bring the page back")

            # The search box composes, and the word chosen filters the categories.
            desktop.click(*SEARCH_POINT)
            search_focused = desktop.frame()
            desktop.keys(FILE)
            search_direct = desktop.frame()
            assert search_direct.crop(SIDEBAR) != keyboard_page.crop(SIDEBAR), "the search box filters nothing"
            desktop.keys(b"\x15")
            same(desktop.frame(), search_focused, WINDOW, "Ctrl+U did not empty the search box")
            desktop.keys(b"wenjian")
            assert strip_at(desktop.frame(), SEARCH_STRIP), "no candidates under the search box"
            assert desktop.frame().count(SEARCH, PREEDIT_BG) > 0, "the pinyin is not shown in the search box"
            shot(desktop, "02-search-composing.png")
            desktop.keys(b" ")
            same(desktop.frame(), search_direct, WINDOW,
                 "the candidate did not filter the list as typed text does")
            desktop.keys(b"\x15")
            desktop.keys(WORD)
            word_direct = desktop.frame()
            desktop.keys(b"\x15")
            desktop.keys(b"moxing ")
            same(desktop.frame(), word_direct, WINDOW,
                 "a word that matches categories did not filter as typed text does")
            # A composition on show when Settings closes is dropped with it,
            # whichever way Settings closes.
            desktop.keys(b"\x15")
            desktop.keys(b"wenj")
            desktop.click(80, 500)			# beside the window
            same(desktop.frame(), desk_chinese, ABOVE_DOCK, "closing Settings did not drop the composition")
            opened(desktop, False)
            desktop.keys(b"5")
            desktop.click(*SEARCH_POINT)
            desktop.keys(b"wenj")
            desktop.keys(b"\x1b")			# the input method takes this one
            desktop.keys(b"\x1b")			# the box takes this one
            desktop.keys(b"\x1b")			# Settings takes this one
            same(desktop.frame(), desk_chinese, ABOVE_DOCK, "Esc out of Settings did not drop the composition")
            opened(desktop, False)
            desktop.keys(b"5")
            desktop.click(*SEARCH_POINT)
            desktop.keys(b"wenj")
            desktop.keys(b"\x1b[21~")			# F10
            same(desktop.frame(), desk_chinese, ABOVE_DOCK, "F10 did not drop the composition")
            opened(desktop, False)

            # The custom connection form: both text boxes compose, the key box does not.
            desktop.keys(b"e")
            same(desktop.frame(), editor, WINDOW, "the form did not open as it does in English")
            desktop.keys(b"wen")
            assert strip_at(desktop.frame(), URL_STRIP), "no candidates under the address box"
            desktop.keys(b"\t")				# the model box takes the keys
            same(desktop.frame(), editor_model, WINDOW, "Tab did not drop the composition of the box it left")
            desktop.keys(b"\x1b[Z")			# back to the address box
            same(desktop.frame(), editor, WINDOW, "Shift+Tab did not bring the address box back as it was")
            desktop.keys(b"wenjian ")
            address_text = desktop.frame().crop(URL_TEXT)
            # The same box width and font as the test field, 17 rows lower.
            same(address_text, test_direct.crop(TEST_TEXT), None,
                 "the address box did not take the word the test field takes")
            desktop.keys(b"\t")
            desktop.keys(b"wenjian")
            assert strip_at(desktop.frame(), MODEL_STRIP), "no candidates under the model box"
            shot(desktop, "03-model-box-composing.png")
            desktop.keys(b" ")
            same(desktop.frame().crop(MODEL_TEXT), address_text, None,
                 "the model box did not take the word the address box took")
            desktop.keys(b"\t")				# the key box, still in Chinese
            desktop.keys(b"abc")
            same(desktop.frame().crop(KEY_BOX), english["key"], None,
                 "the key box did not take the letters masked")
            same(desktop.frame(), editor_key, BELOW_KEY, "candidates came up for the key box")
            desktop.keys(b"\x1b")

            # What the form sends. The address and the model name are typed in
            # English (the model setup takes an ASCII model name); the key is
            # typed in Chinese and must arrive letter for letter.
            desktop.keys(b"e")
            desktop.keys(b"\0")				# English
            desktop.keys(model.url)
            desktop.keys(b"\tfixture-new-model\t")
            desktop.keys(b"x" * len(GOOD))
            key_masked = desktop.frame().crop(KEY_BOX)
            desktop.keys(b"\x15")
            desktop.keys(b"\0")				# Chinese: the key box keeps every letter as typed
            desktop.keys(GOOD.encode())
            shot(desktop, "04-key-box-in-chinese.png")
            same(desktop.frame().crop(KEY_BOX), key_masked, None,
                 "the key box composed instead of taking the key")
            same(desktop.frame(), editor_key, BELOW_KEY, "candidates came up for the key box")
            desktop.keys(b"\x14", "Model connection tested.")	# Ctrl+T
            _, bearer, _, body = model.calls[-1]
            assert body["model"] == "fixture-new-model" and bearer == f"Bearer {GOOD}", (bearer, body.get("model"))
            desktop.keys(b"\x1b")			# leaves the form
            desktop.keys(b"\x1b")			# closes Settings
            same(desktop.frame(), desk_chinese, ABOVE_DOCK, "Settings did not give the workspace back")
            desktop.quit()
        finally:
            desktop.close()

        # The same keys in English with no input method at all.
        desktop = launch("plain", False)
        try:
            ready(desktop, False)
            opened(desktop, False)
            desktop.click(*SEARCH_POINT)
            desktop.keys(b"wenjian")
            same(desktop.frame().crop(SEARCH), english["search"], None,
                 "the search box differs without an input method")
            desktop.keys(b"\x15")
            desktop.keys(b"\t")
            desktop.keys(b"5")
            desktop.click(*TEST_POINT)
            desktop.keys(b"wenjian")
            same(desktop.frame().crop(TEST_FIELD), english["test"], None,
                 "the test field differs without an input method")
            desktop.keys(b"\x15")
            desktop.keys(b"\t")
            opened(desktop, True)
            desktop.keys(b"e")
            desktop.keys(b"abc")
            same(desktop.frame().crop(URL_BOX), english["url"], None,
                 "the address box differs without an input method")
            desktop.keys(b"\tdef")
            same(desktop.frame().crop(MODEL_BOX), english["model"], None,
                 "the model box differs without an input method")
            desktop.keys(b"\txyz")
            same(desktop.frame().crop(KEY_BOX), english["key"], None,
                 "the key box differs without an input method")
            desktop.keys(b"\x1b")
            desktop.keys(b"\x1b")
            desktop.quit()
        finally:
            desktop.close()
        assert len(model.calls) == 1 and len(history(database, sid)) == 2
        assert not terminal_dictionary.exists()
        assert dictionary.stat().st_mode & 0o777 == 0o700
    finally:
        model.close()
        if target := os.environ.get("AIK_DESKTOP_PROOF"):
            for name, image in evidence.items():
                (Path(target) / name).write_bytes(image)
    print("Desktop input method: the Settings search box, the keyboard test field and the connection form "
          "compose pinyin into their own boxes, the key box stays masked, Ctrl+Space in Settings agrees with "
          "the workspace and the dock, compositions left behind are dropped, and English is what it was "
          "without pinyin passed")


def ready(desktop, pinyin):
    """The preview has its history, and with the input method the engine is
    ready: until then Ctrl+Space would turn nothing."""
    if pinyin:
        desktop.wait("Pinyin input ready.")
    mark = max(desktop.wait("Chat source ready."), desktop.wait("Recent messages (2)"),
               desktop.wait("Workspace overview updated."))
    desktop.wait("Graphical frame ready.", mark)
    desktop.move(700, 400)


def canvas_view(desktop):
    desktop.keys(b"\x1b[19~", "Canvas opened.")	# F8: the canvas with its dock
    desktop.move(1232, 870)
    desktop.move(700, 400)


def workspace(desktop):
    desktop.keys(b"a")				# over the canvas: back to the AI workspace


def pill(desktop):
    return desktop.frame().crop(PILL)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-ime-fields-") as name:
        run(Path(name))
