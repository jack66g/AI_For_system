#!/usr/bin/env python3
"""The pinyin input method over the text boxes of the Files window, through a PTY.

中/英 is one state of the desktop, and the two text boxes of the Files window
join it: the name box (of a new folder and of a rename) and the search box. In
Chinese the pinyin shows in the box, the candidates in the composer's strip
under it, and the word chosen goes into that box and nowhere else: Enter then
makes the folder, or renames the file, with the Chinese name on disk, and the
search box filters the listing with the word it was given. While the candidates
are up the edit keys wait, as they do in the composer. A composition left
behind, by Esc or by the switch turning, is dropped with its letters. Runs the
in-tree Rime helper like test_ime.py.

usage: test_files_ime.py <preview> <watch> <database fixture> <font> <face> <occ> <ime helper> [<tree>]

The test makes a folder and renames a file in its tree. files_ui_sandbox.sh
hands the tree over as the last argument, on a temporary filesystem of its own.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from frame_input import Desktop
from test_chat import BRIDGE, FACE, FIXTURE, FONT, PREVIEW

WATCH, FIXTURE_DATABASE, OCC, IME = sys.argv[2], sys.argv[3], sys.argv[6], sys.argv[7]
ime = Path(IME).resolve()

# workspace.c: the colours of the shared input control.
STRIP_BG = (0x20, 0x29, 0x2E)		# HEADER, the candidate strip
# files_ui.c, and places in the frame with the window at (165, 97).
ACCENT = (0x35, 0x6B, 0x5B)
BLANK = (0xF2, 0xF4, 0xEF)
WARN = (0x92, 0x45, 0x25)
WINDOW = (166, 98, 1280, 846)		# the Files window, without the dock
PILL = (1020, 848, 1094, 900)		# the input method pill of the dock
NEW_NAME = (363, 282, 1237, 314)		# the name box of a new folder
NEW_STRIP = (380, 322, 1220, 376)	# its candidates: under it, as wide as it is
NEW_TEXT = (373, 285, 1227, 311)	# its text, with the margins of the box
# The candidates of the search box are as wide as the composer's strip, and end
# with the window (shell.c keeps them inside it): x 407 to 1245, under the box.
SEARCH_STRIP = (424, 201, 1228, 255)
SECOND_CANDIDATE = (650, 240)		# the second candidate under the search box
ROWS = 12
FILE = "文件".encode()			# what luna_pinyin offers first for wenjian
WORD = "模型".encode()			# and for moxing


def row_y(row):
    return 299 + 40 * row


def row_top(row):
    return 281 + 40 * row


def pixel(frame, x, y):
    row = frame.rows[y]
    return row[x * 3], row[x * 3 + 1], row[x * 3 + 2]


def ink(frame, rect):
    """Whether the rectangle has dark pixels (text)."""
    x0, y0, x1, y1 = rect
    for y in range(y0, y1):
        row = frame.rows[y]
        for x in range(x0, x1):
            if max(row[x * 3], row[x * 3 + 1], row[x * 3 + 2]) < 200:
                return True
    return False


def shown(frame):
    """The rows that have an entry: each shows its time of modification."""
    return [row for row in range(ROWS) if ink(frame, (943, row_y(row) - 8, 1155, row_y(row) + 8))]


def strip_at(frame, rect):
    """The candidate strip covers the rectangle: its background fills it."""
    x0, y0, x1, y1 = rect
    return frame.count(rect, STRIP_BG) > (x1 - x0) * (y1 - y0) * 3 // 4


def no_strip(frame, rect):
    x0, y0, x1, y1 = rect
    return frame.count(rect, STRIP_BG) < (x1 - x0) * (y1 - y0) // 20


def name_box(frame):
    """The name box on show: ("new", 0) or ("rename", row), or None."""
    if pixel(frame, 800, 282) in (ACCENT, WARN) and pixel(frame, 800, 284) == BLANK:
        return "new", 0
    for row in range(ROWS):
        if pixel(frame, 640, row_top(row) - 1) in (ACCENT, WARN) and pixel(frame, 640, row_top(row) + 2) == BLANK:
            return "rename", row
    return None


# The search box sits between the eject tool and the sort button, and the
# toolbar lays its buttons out by the room their words take, so the English
# tier's wider words start it further right: its focus ring sits at
# x 930..1000 there (measured on the merged tree at 1440x900), while in
# Chinese the probe at 881 still lands on it.
_EN = os.environ.get("AIK_TEST_LANG") == "en"


def search_ring(frame):
    """Whether the search box has its focus ring."""
    x = 965 if _EN else 881
    return pixel(frame, x, 157) == ACCENT and pixel(frame, x, 159) == BLANK


def same(first, second, rect, what):
    """Two frames must be alike inside the rectangle; the message says where
    they differ."""
    if first.crop(rect) != second.crop(rect):
        raise AssertionError("%s: %r" % (what, first.changed(second, rect)[1]))


def same_crop(first, second, what):
    if first != second:
        raise AssertionError(what)


def run(directory, evidence):
    home = directory / "home"
    state = directory / "canvas"
    for name in ("图片", "文档"):
        (home / name).mkdir(parents=True, mode=0o700)
    (home / "1.txt").write_text("一", encoding="utf-8")
    (home / "2.txt").write_text("二", encoding="utf-8")
    state.mkdir(mode=0o700)
    dictionary = directory / "desktop-dictionary"
    terminal_dictionary = directory / "terminal-dictionary"
    database = directory / "sessions.db"
    env = {
        **os.environ,
        "HOME": str(home), "XDG_DATA_HOME": str(home / ".local" / "share"),
        "AIK_IME_SCHEMA": "luna_pinyin", "AIK_IME_USERDIR": str(terminal_dictionary),
        "AIK_DESKTOP_IME_USERDIR": str(dictionary), "OCC_PROVIDER_TOML": str(directory / "missing.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }
    env.pop("OCC_MODEL_TOML", None)

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), text=True, env=env).strip()

    sid = seed("create")
    seed("title", sid, "文件窗口拼音联调")
    screen, endpoint = directory / "screen.png", directory / "one.sock"
    desktop = Desktop((PREVIEW, screen, FONT, FACE, "--canvas", state, "--files-root", home,
                       "--chat", OCC, database, "--ime", ime, endpoint, sid),
                      env, endpoint, (BRIDGE, database), screen)

    def shot(name):
        evidence[name] = screen.read_bytes()

    try:
        desktop.wait("Pinyin input ready.")
        mark = max(desktop.wait("Chat source ready."), desktop.wait("Workspace overview updated."))
        desktop.wait("Graphical frame ready.", mark)
        desktop.move(700, 400)
        desktop.keys(b"\x1b[23~", "AI workspace tucked away.")
        desktop.keys(b"d", "Desktop switcher opened.")
        desktop.keys(b"1", "Canvas opened.")
        desktop.keys(b"f", "File manager opened.")
        listing = desktop.frame()
        assert shown(listing) == [0, 1, 2, 3], "four entries at home: %r" % shown(listing)
        assert name_box(listing) is None and no_strip(listing, NEW_STRIP), "nothing is on show to begin with"

        # The switch over the canvas, from the dock: the same state the workspace shows.
        pill_english = desktop.frame().crop(PILL)
        desktop.keys(b"\0")				# Ctrl+Space
        pill_chinese = desktop.frame().crop(PILL)
        assert pill_chinese != pill_english, "Ctrl+Space over the Files window turned nothing"

        # A new folder named in Chinese: the name offered is selected, so the
        # word chosen takes its place.
        desktop.keys(b"\x0e")				# Ctrl+N
        offered = desktop.frame()
        assert name_box(offered) == ("new", 0), "Ctrl+N did not open the name box"
        desktop.keys(b"wenjian")
        composing = desktop.frame()
        shot("01-name-box-composing.png")
        assert strip_at(composing, NEW_STRIP), "no candidates under the name box"
        same(composing, offered, (166, 392, 1280, 846), "the pinyin reached the listing below")
        # While the candidates are up the edit keys wait, as they do in the composer.
        for sequence in (b"\x1b[D", b"\x1b[1;2D", b"\x1b[H", b"\x1b[3~"):
            desktop.keys(sequence)
            same(desktop.frame(), composing, WINDOW, "%r did not wait for the candidates" % sequence)
        desktop.keys(b"=")
        paged = desktop.frame()
        shot("01b-name-box-next-page.png")
        assert paged.crop(NEW_STRIP) != composing.crop(NEW_STRIP), "- / = do not page the candidates"
        desktop.keys(b"-")
        same(desktop.frame(), composing, WINDOW, "the page before did not come back")
        desktop.keys(b" ")
        committed = desktop.frame()
        shot("02-name-box-committed.png")
        assert no_strip(committed, NEW_STRIP), "the candidates stayed after the word was chosen: %s" % \
            desktop.output[-600:].decode("utf-8", "replace")
        assert name_box(committed) == ("new", 0), "choosing a word closed the name box"
        desktop.keys(b"\r")
        assert (home / "文件").is_dir(), "Enter did not make the folder with its Chinese name"
        assert name_box(desktop.frame()) is None, "the name box stayed after Enter"
        # The word chosen is what the box takes when the same is typed as text.
        desktop.keys(b"\x0e")
        desktop.keys(b"\x15")				# Ctrl+U: the box is empty
        desktop.keys(FILE)
        same_crop(desktop.frame().crop(NEW_TEXT), committed.crop(NEW_TEXT),
                  "the chosen word does not look in the box as the same text typed")
        desktop.keys(b"\x1b")				# gives up: nothing more is made
        # By its number.
        desktop.keys(b"\x0e")
        desktop.keys(b"moxing")
        desktop.keys(b"1")
        assert no_strip(desktop.frame(), NEW_STRIP), "the candidates stayed after a number was typed"
        desktop.keys(b"\r")
        assert (home / "模型").is_dir(), "the candidate taken by its number did not name the folder"

        # A rename: F2 puts the keys into the name box over the entry, with the
        # name before the extension selected.
        listing = desktop.frame()
        assert shown(listing) == [0, 1, 2, 3, 4, 5], "six entries at home: %r" % shown(listing)
        # The folders 文件, 模型, 图片, 文档, then 1.txt and 2.txt.
        row = shown(listing)[-2]
        desktop.click(559, row_y(row))
        desktop.keys(b"\x1bOQ")				# F2, as the console sends it
        rename = desktop.frame()
        assert name_box(rename) == ("rename", row), "F2 did not open the name box over the file"
        desktop.keys(b"wenjian")
        rename_composing = desktop.frame()
        shot("03-rename-composing.png")
        assert rename_composing.crop(WINDOW) != rename.crop(WINDOW), "the pinyin did not show in the box over the row"
        desktop.keys(b"\x1b[13;5u")			# Ctrl+Enter commits the highlighted word, and only that
        rename_committed = desktop.frame()
        assert name_box(rename_committed) == ("rename", row), "committing the word closed the name box"
        rename_strip = (410, row_top(row) + 36, 1230, row_top(row) + 78)
        assert no_strip(rename_committed, rename_strip), "the candidates stayed after Ctrl+Enter"
        desktop.keys(b"\r")				# the second Enter renames
        assert (home / "文件.txt").read_text(encoding="utf-8") == "一", "the file was not renamed in Chinese"
        assert not (home / "1.txt").exists(), "the file is still there under its old name"
        assert name_box(desktop.frame()) is None, "the name box stayed after the rename"
        shot("03b-renamed.png")

        # The search box: the word chosen filters the listing, as it does when typed.
        desktop.keys(b"\x06")				# Ctrl+F
        assert search_ring(desktop.frame()), "Ctrl+F did not give the search box its ring"
        desktop.keys(b"wenjian")
        search_composing = desktop.frame()
        shot("04-search-composing.png")
        assert strip_at(search_composing, SEARCH_STRIP), "no candidates under the search box"
        desktop.keys(b" ")
        filtered = desktop.frame()
        shot("05-search-committed.png")
        assert shown(filtered) == [0, 1] and no_strip(filtered, SEARCH_STRIP), \
            "the word chosen did not filter the listing: %r" % shown(filtered)
        desktop.keys(b"\x15")				# Ctrl+U empties the search
        whole = desktop.frame()
        assert shown(whole) == [0, 1, 2, 3, 4, 5], "the listing did not come back with the search empty"
        desktop.keys(b"wenjian")
        assert strip_at(desktop.frame(), SEARCH_STRIP), "no candidates under the search box the second time"
        desktop.click(*SECOND_CANDIDATE)
        picked = desktop.frame()
        shot("06-candidate-clicked.png")
        assert no_strip(picked, SEARCH_STRIP), "the candidates stayed after one was clicked"
        assert picked.crop(WINDOW) != filtered.crop(WINDOW), "the click did not choose another word than Space does"
        desktop.keys(b"\x15")

        # A composition left behind is dropped with its letters.
        desktop.keys(b"wenjian")
        desktop.keys(b"\x1b")				# the input method takes this one
        same(desktop.frame(), whole, WINDOW, "Esc did not drop the composition and keep the search box")
        desktop.keys(b"wenjian")
        desktop.keys(b"\0")				# the switch turns to English
        same(desktop.frame(), whole, WINDOW, "turning the switch did not drop the composition")
        desktop.keys(b"\0")				# back to Chinese
        # A click on the list takes the search box's keys and drops the composition.
        desktop.keys(b"wen")
        desktop.click(559, row_y(5))
        after = desktop.frame()
        assert not search_ring(after) and no_strip(after, SEARCH_STRIP), "the click did not take the box's keys"
        assert shown(after) == [0, 1, 2, 3, 4, 5], "the composition left its letters in the search box"
        desktop.quit()
    finally:
        desktop.close()
    assert not terminal_dictionary.exists()
    assert dictionary.stat().st_mode & 0o777 == 0o700
    assert sorted(path.name for path in home.iterdir()) == sorted(["文件", "模型", "图片", "文档", "文件.txt", "2.txt"])


if __name__ == "__main__":
    evidence = {}
    try:
        if len(sys.argv) > 8:
            run(Path(sys.argv[8]), evidence)
        else:
            with tempfile.TemporaryDirectory(prefix="aik-desktop-files-ime-") as name:
                run(Path(name), evidence)
    finally:
        if target := os.environ.get("AIK_DESKTOP_PROOF"):
            for name, image in evidence.items():
                (Path(target) / name).write_bytes(image)
    print("Desktop input method: the name box of the Files window composes pinyin for a new folder and a rename, "
          "the search box for the listing, the edit keys wait while the candidates are up, and compositions left "
          "behind are dropped passed")
