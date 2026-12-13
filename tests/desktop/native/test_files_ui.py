#!/usr/bin/env python3
"""The Files window of the graphical canvas through the pty of the frame preview.

Keys and terminal mouse reports as the console hands them over, on a real
directory tree that is the test's own: navigation (Enter, Backspace, Back,
Forward, a crumb of the path, a double click), the wheel over a long list, a
new folder with a Chinese name and the names that are refused, a Chinese
rename and a rename onto a taken name, copy and paste into another folder with
the three policies for a name that is taken, the trash with restore, delete for
good and emptying, the search box, the title bar dragged, and a local picture
chosen as the wallpaper that is still there after a restart.

Ctrl+click, Shift+click, Shift+Down, Home, End, Delete and F2 are sent the way
the console sends them. A shell that hands them to the window gets them tested
here; one that does not is said so in a SKIP line, and the same is had another
way (Space, Ctrl+A, a drag over the rows, the toolbar and the menus). With
AIK_FILES_UI_REQUIRE_MODIFIERS=1 those SKIP lines fail the test.

usage: test_files_ui.py <preview> <watch> <fixture> <font> <face> <tree>
The tree is made by files_ui_sandbox.sh and is never under a shared temporary
directory. Nothing is changed outside it: an input that could change files is
sent only once the frame says the listing is the one the step is meant for.
"""
import io
import os
import shutil
import sqlite3
import struct
import subprocess
import sys
import zlib
from pathlib import Path

from frame_input import Desktop, Frame, LEFT

PREVIEW, BRIDGE, FIXTURE, FONT = sys.argv[1:5]
FACE, TREE = sys.argv[5], Path(sys.argv[6])
REQUIRE_MODIFIERS = os.environ.get("AIK_FILES_UI_REQUIRE_MODIFIERS") == "1"
CTRL, SHIFT = 16, 4

# Colours from files_ui.c, and places in the frame with the window at (165, 97).
ACCENT = (0x35, 0x6B, 0x5B)
BLANK = (0xF2, 0xF4, 0xEF)
FOCUS = (0xDC, 0xEB, 0xE6)
WARN = (0x92, 0x45, 0x25)
MUTE = (0x48, 0x5C, 0x54)
DIM = (0xA3, 0xB2, 0xAD)
HOVER = (0xE8, 0xEE, 0xE9)
MENU = (0xFB, 0xFC, 0xF8)
SIDE = (0xEC, 0xEF, 0xE8)
THUMB = (0x9F, 0xB5, 0xAE)
SELECTED = (0x1B, 0x6E, 0x5D)
ROWS = 12
TASKS = (160, 848, 988, 900)		# the task area of the dock
# The toolbar lays its buttons out by the room their words take, and the
# eject tool stands in the row whether a removable device is there or not
# (grey, but taking its room), so the English tier - whose wider words take
# wider buttons - sits further along than the Chinese one. Measured on the
# merged tree at 1440x900: Copy [488,553], Delete en [702,777] / zh
# [667,722], the search box up to the sort button, Sort en [1015,1076]
# (centre 1045: the old fixed 1010 fell 5 px short of the button's left
# edge) / zh [1031,1090], Hidden files [1171,1265] with its right end at
# the window edge. The clicks below hit their buttons in both tiers.
import os as _os
_EN = _os.environ.get("AIK_TEST_LANG") == "en"
BACK, FORWARD, DELETE, SORT, HIDDEN = 201, 249, 740 if _EN else 695, 1045 if _EN else 1061, 1206
COPY = 503				# the Copy button: Ctrl+C is SIGINT on the way in, never a key
TOOLS_Y = 175
# The sort menu is pinned under its toolbar button and kept inside the
# window: either tier's button left edge (866 local in Chinese, 850 in
# English) plus the menu's 248 runs past the window edge, so the corner is
# clamped to (844, 102) local - (1009, 199) global - in either language,
# not where the button was clicked.
SORT_MENU = (1009, 199)
STATUS = (465, 764, 1005, 790)		# the message of the status line
BUTTONS = {4: [517, 649, 781, 913], 2: [649, 781]}	# 覆盖, 跳过, 自动重命名, 取消 / the first one, 取消
BUTTON_Y = 532
NAMES = ["Ctrl+click", "Shift+click", "Shift+Down", "Home", "End", "Delete", "F2"]


def row_y(row):
    return 299 + 40 * row


def row_top(row):
    return 281 + 40 * row


def place_y(place):
    return 296 + 44 * place


class Shot:
    """The pixels of one published frame."""

    def __init__(self, path):
        data = path.read_bytes()
        try:
            from PIL import Image
        except ImportError:
            frame = Frame(data)
            self.width, self.height, self.rows = frame.width, frame.height, frame.rows
            return
        with Image.open(io.BytesIO(data)) as image:
            self.width, self.height = image.size
            raw = image.convert("RGB").tobytes()
        stride = self.width * 3
        self.rows = [raw[at:at + stride] for at in range(0, len(raw), stride)]

    def pixel(self, x, y):
        row = self.rows[y]
        return row[3 * x], row[3 * x + 1], row[3 * x + 2]

    def crop(self, rect):
        x0, y0, x1, y1 = rect
        return b"".join(self.rows[y][3 * x0:3 * x1] for y in range(y0, y1))


def must(condition, what):
    if not condition:
        raise AssertionError(what)


def count(view, rect, colour):
    """How many times a pixel of exactly this colour is in the rectangle."""
    x0, y0, x1, y1 = rect
    return sum(row[3 * x0:3 * x1].count(bytes(colour)) for row in view.rows[y0:y1])


def ink_span(view, rect):
    """From where to where the rectangle has dark pixels (text), or None."""
    x0, y0, x1, y1 = rect
    xs = [x for x in range(x0, x1) if any(max(view.pixel(x, y)) < 200 for y in range(y0, y1))]
    return (min(xs), max(xs)) if xs else None


def selected(view):
    return [row for row in range(ROWS) if view.pixel(360, row_y(row)) == ACCENT]


def focused(view):
    return [row for row in range(ROWS) if view.pixel(599, row_top(row)) == ACCENT]


def shown(view):
    """The rows that have an entry: each shows its time of modification."""
    return [row for row in range(ROWS) if ink_span(view, (943, row_y(row) - 8, 1155, row_y(row) + 8))]


def scroll_of(view, total):
    """The first row shown, from where the thumb of the scrollbar is."""
    height = max(24, 472 * ROWS // total)
    for y in range(283, 755):
        if view.pixel(1246, y) == THUMB:
            return round((y - 283) * (total - ROWS) / (472 - height))
    return None


def message(view):
    """(kind, width) of the message of the status line: "warn", "info" or None."""
    span = ink_span(view, STATUS)
    if span is None:
        return None, 0
    return ("warn" if count(view, STATUS, WARN) else "info"), span[1] - span[0] + 1


def dialog(view):
    """How many buttons the dialog on show has, or 0 for none."""
    if view.pixel(715, 334) != ACCENT or view.pixel(715, 336) != BLANK:
        return 0
    return 4 if view.pixel(517, 510) in (ACCENT, WARN, HOVER) else 2


def current_button(view, buttons):
    """The button of the dialog that Enter would take (-1: none is marked)."""
    for item, x in enumerate(BUTTONS[buttons]):
        if view.pixel(x, 510) in (ACCENT, WARN):
            return item
    return -1


def name_box(view):
    """The name box on show: ("new", 0, ring) or ("rename", row, ring), or None."""
    if view.pixel(800, 282) in (ACCENT, WARN) and view.pixel(800, 284) == BLANK:
        return "new", 0, view.pixel(800, 282)
    for row in range(ROWS):
        if view.pixel(640, row_top(row) - 1) in (ACCENT, WARN) and view.pixel(640, row_top(row) + 2) == BLANK:
            return "rename", row, view.pixel(640, row_top(row) - 1)
    return None


def search_ring(view):
    """Whether the search box has its focus ring. The box sits between the
    eject tool and the sort button, so the English tier's wider words start
    it further right: its top edge is probed at 965 en / 881 zh, measured
    on the merged tree (en ring x 930..1000, y 157..192)."""
    x = 965 if _EN else 881
    return view.pixel(x, 157) == ACCENT and view.pixel(x, 159) == BLANK


# The row of the trash in the sidebar (place_rect of files_ui.c), ink included.
TRASH_ROW = (184, place_y(4) - 19, 339, place_y(4) + 19)


def ink_columns(view, rect):
    """The columns of the rectangle that have ink, a pixel that is not the colour most of the rectangle is."""
    x0, y0, x1, y1 = rect
    seen = {}
    for y in range(y0, y1):
        row = view.rows[y]
        for x in range(x0, x1):
            colour = bytes(row[3 * x:3 * x + 3])
            seen[colour] = seen.get(colour, 0) + 1
    paper = max(seen, key=seen.get)
    return [x for x in range(x0, x1) if any(bytes(view.rows[y][3 * x:3 * x + 3]) != paper for y in range(y0, y1))]


def right_word(view, rect, gap=8):
    """The ink of the rectangle that stands against its right edge, as the count of the trash does: from the last run of ink back towards the one before it, so long as no more than `gap` empty columns lie between (the air of a space): (first, last), or None."""
    columns = ink_columns(view, rect)
    if not columns or rect[2] - 1 - columns[-1] > 16:
        return None
    first = last = columns[-1]
    for x in reversed(columns[:-1]):
        if first - x > gap:
            break
        first = x
    return first, last


def trash_state(view):
    """"empty", "holding", or None when no count is there. The sidebar says it by the word set against the right edge of the row of the trash (files_ui.c): the count in MUTE, 空 in DIM. The word is found by its ink, and read by how dark it is, so that it is the same in whatever language it is written."""
    word = right_word(view, TRASH_ROW)
    if not word:
        return None
    darkest = min(sum(view.pixel(x, y)) for x in range(word[0], word[1] + 1) for y in range(TRASH_ROW[1], TRASH_ROW[3]))
    if darkest < 360:
        return "holding"
    return "empty" if darkest < 600 else None


def current_place(view):
    return [place for place in range(5) if view.pixel(184, place_y(place)) == ACCENT]


def menu_open(view, x, y):
    return view.pixel(x + 124, y + 1) == MENU and view.pixel(x + 124, y + 3) == MENU


def menu_point(x, y, index, height, separators=()):
    """The middle of row `index` of the menu that opened with its corner at (x, y)."""
    top = min(y, 803 - height) + 6
    for item in range(index):
        top += 34 + (9 if item in separators else 0)
    return x + 124, top + 17


def crumb_x(view, level):
    """Where to click the crumb `level` steps left of the current one: the middle of its name."""
    ink = [x for x in range(180, 1249) if any(view.pixel(x, y) not in (SIDE, FOCUS) for y in range(212, 232))]
    runs, start = [], None
    for position, x in enumerate(ink):
        if start is None:
            start = x
        if position + 1 == len(ink) or ink[position + 1] - x > 4:
            runs.append((start, x))
            start = None
    # From the right: the name of the current folder, a "›", the name above it, a "›", ...
    must(len(runs) >= 2 * level + 1, "the path has a crumb %d steps up: %r" % (level, runs))
    first, last = runs[len(runs) - 1 - 2 * level]
    return (first + last) // 2


def png_of(width, height, pixel):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    rows = b"".join(b"\x00" + bytes(v for x in range(width) for v in pixel(x, y)) for y in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def bmp_of(width, height, pixel):
    stride = (width * 3 + 3) // 4 * 4
    rows = b"".join(b"\x00" * (stride - width * 3) + bytes(v for x in range(width) for v in reversed(pixel(x, y)))
                    for y in range(height))
    header = b"BM" + struct.pack("<IHHI", 54 + len(rows), 0, 0, 54) + struct.pack(
        "<IiiHHIIiiII", 40, width, height, 1, 24, 0, len(rows), 0, 0, 0, 0)
    return header + rows


def quarter(x, y):
    """Four quarters: red, green, blue and light grey."""
    if y < 20:
        return (220, 40, 40) if x < 32 else (40, 200, 60)
    return (40, 60, 220) if x < 32 else (235, 235, 235)


def make_tree(home, project, deep, pictures):
    for name in ("下载", "图片", "文档", "音乐"):
        (home / name).mkdir(parents=True, mode=0o700)
    (pictures / "照片甲.png").write_bytes(png_of(64, 40, quarter))
    (pictures / "风景.bmp").write_bytes(bmp_of(64, 40, quarter))
    (pictures / "说明.txt").write_text("不是图片。", encoding="utf-8")
    deep.mkdir(parents=True, mode=0o700)
    (deep / "0临时.txt").write_text("给 Delete 键用的。", encoding="utf-8")
    for index in range(1, 41):
        (deep / ("第%02d号.txt" % index)).write_text("x", encoding="utf-8")
    (project / "1资料.txt").write_text("资料一", encoding="utf-8")
    (project / "2计划.md").write_text("计划", encoding="utf-8")
    (project / "3表格.csv").write_text("表格", encoding="utf-8")
    (home / "自述.txt").write_text("自述", encoding="utf-8")
    (home / ".隐藏.txt").write_text("隐藏", encoding="utf-8")


def run():
    home, state = TREE / "home", TREE / "canvas"
    project, fresh, deep = home / "项目", home / "项目" / "二零二六", home / "项目" / "子目录"
    pictures, trash = home / "图片", home / ".local" / "share" / "Trash" / "files"
    make_tree(home, project, deep, pictures)
    state.mkdir(mode=0o700)
    env = {**os.environ, "HOME": str(home), "XDG_DATA_HOME": str(home / ".local" / "share"),
           "XDG_CONFIG_HOME": str(home / ".config")}
    database, screen = TREE / "sessions.db", TREE / "screen.png"
    handed = {name: False for name in NAMES}

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), env=env, text=True).strip()

    sid = seed("create")
    seed("title", sid, "文件窗口联调")

    def launch(name):
        endpoint = TREE / name
        desktop = Desktop((PREVIEW, screen, FONT, FACE, "--canvas", state, "--files-root", home, endpoint, sid),
                          env, endpoint, (BRIDGE, database), screen)
        mark = desktop.wait("Workspace overview updated.")
        desktop.wait("Graphical frame ready.", mark)
        desktop.quiet()
        desktop.fence()
        desktop.keys(b"\x1b[23~", "AI workspace tucked away.")
        desktop.keys(b"d", "Desktop switcher opened.")
        desktop.fence()
        desktop.keys(b"1", "Canvas opened.")
        return desktop

    desktop = launch("one.sock")

    def view():
        return Shot(screen)

    def send(payload):
        """Keys without waiting for a frame of their own (a key the shell drops
        paints none), then a report that is answered once all before it is."""
        start = len(desktop.output)
        os.write(desktop.master, payload)
        desktop.quiet()
        desktop.fence()
        return desktop.output[start:].decode("utf-8", "replace")

    def click(x, y):
        desktop.click(x, y)

    def twice(x, y):
        """A double click: press, release, press, release, in one piece."""
        start = len(desktop.output)
        os.write(desktop.master, b"".join(Desktop.report(LEFT, x, y, press) for press in (True, False, True, False)))
        desktop.wait("Pointer ", start)
        desktop.quiet()
        desktop.fence()
        return desktop.output[start:].decode("utf-8", "replace")

    def with_modifier(x, y, modifier):
        """A click with Ctrl or Shift held, as a terminal reports it."""
        start = len(desktop.output)
        os.write(desktop.master, Desktop.report(LEFT | modifier, x, y) + Desktop.report(LEFT | modifier, x, y, False))
        desktop.wait("Pointer ", start)
        desktop.quiet()
        desktop.fence()

    def wheel(notches, up):
        for _ in range(notches):
            desktop.wheel(700, 450, up)

    def listing(rows, what):
        """The listing is the one the next step is meant for, before any input
        that could change a file is sent."""
        must(shown(view()) == list(range(rows)), "%s: the listing shows %d rows" % (what, rows))

    def pick(row):
        click(559, row_y(row))
        current = view()
        must(selected(current) == [row] and focused(current) == [row], "row %d is selected by the click" % row)

    def context(row):
        desktop.context(559, row_y(row))

    def wallpaper_rows():
        with sqlite3.connect(state / "workspaces.db") as connection:
            return connection.execute("SELECT name,length(image) FROM canvas_wallpaper").fetchall()

    try:
        before = view()
        out = desktop.keys(b"f")
        must("File manager opened." in out, "f opens the Files window: %r" % out[-200:])
        current = view()
        must(shown(current) == list(range(6)), "six entries at home, the folders first")
        must(focused(current) == [0] and not selected(current), "the first entry has the focus and nothing is selected")
        must(current_place(current) == [0] and trash_state(current) == "empty", "the home is the place, the trash is empty")
        must(message(current)[0] is None and name_box(current) is None and dialog(current) == 0,
             "nothing is said and nothing is on show")
        must(current.crop(TASKS) != before.crop(TASKS), "the Files window has its item in the task area of the dock")

        # The arrows move the focus; the entry under it is selected.
        send(b"\x1b[B")
        current = view()
        must(focused(current) == [1] and selected(current) == [1], "Down moves to the second entry")
        send(b"\x1b[A")
        must(focused(view()) == [0], "Up moves back to the first")

        # Hidden entries from the toolbar; the menu of the sort.
        click(HIDDEN, TOOLS_Y)
        must(len(shown(view())) == 7, "隐藏文件 shows the hidden entry")
        click(HIDDEN, TOOLS_Y)
        must(len(shown(view())) == 6, "and hides it again")
        click(SORT, TOOLS_Y)
        must(menu_open(view(), *SORT_MENU), "the sort menu opens")
        click(*menu_point(*SORT_MENU, 2, 228))
        must(not menu_open(view(), *SORT_MENU), "choosing a sort closes the menu")
        click(SORT, TOOLS_Y)
        click(*menu_point(*SORT_MENU, 0, 228))

        # Enter opens the folder under the focus; Backspace goes up; Back and Forward walk the history.
        listing(6, "home")
        pick(4)
        must("File manager entered a folder." in send(b"\r"), "Enter says that a folder was entered")
        listing(4, "the folder that was entered")
        send(b"\x7f")
        listing(6, "Backspace goes up to the home")
        click(BACK, TOOLS_Y)
        listing(4, "Back returns to the folder")
        click(FORWARD, TOOLS_Y)
        listing(6, "Forward returns to the home")
        click(BACK, TOOLS_Y)
        listing(4, "Back again")

        # A double click opens the folder under the pointer.
        must("File manager entered a folder." in twice(559, row_y(0)), "a double click enters the folder")
        current = view()
        must(shown(current) == list(range(ROWS)) and scroll_of(current, 41) == 0, "forty-one files, from the first")
        wheel(3, False)
        must(scroll_of(view(), 41) == 9, "three notches down scroll three rows each")
        wheel(2, True)
        must(scroll_of(view(), 41) == 3, "two notches up scroll back")
        wheel(10, True)
        must(scroll_of(view(), 41) == 0, "and stop at the top")
        wheel(60, False)
        must(scroll_of(view(), 41) == 29, "and at the end of the list")

        # What the shell hands over as the console sends it. Each leaves the
        # listing in a known state, whichever way it goes.
        wheel(40, True)
        must(scroll_of(view(), 41) == 0, "back at the top")
        wheel(3, False)
        send(b"\x1b[H")
        handed["Home"] = scroll_of(view(), 41) == 0
        wheel(10, True)
        send(b"\x1b[F")
        current = view()
        handed["End"] = scroll_of(current, 41) == 29 and focused(current) == [ROWS - 1]
        wheel(40, True)
        must(scroll_of(view(), 41) == 0, "back at the top again")
        pick(0)
        with_modifier(559, row_y(1), CTRL)
        handed["Ctrl+click"] = selected(view()) == [0, 1]
        pick(4)
        with_modifier(559, row_y(6), SHIFT)
        handed["Shift+click"] = selected(view()) == [4, 5, 6]
        pick(3)
        send(b"\x1b[1;2B")
        handed["Shift+Down"] = selected(view()) == [3, 4]
        pick(0)
        send(b"\x1bOQ")
        handed["F2"] = name_box(view()) is not None
        if handed["F2"]:
            send(b"\x1b")
        # The entry under the focus goes to the trash with the Delete key, or with the toolbar.
        listing(ROWS, "the long folder")
        pick(0)
        send(b"\x1b[3~")
        handed["Delete"] = (trash / "0临时.txt").exists()
        if not handed["Delete"]:
            click(DELETE, TOOLS_Y)
        must((trash / "0临时.txt").exists() and not (deep / "0临时.txt").exists(), "the entry is in the trash")
        current = view()
        must(message(current)[0] == "info" and trash_state(current) == "holding", "it is said, and the trash says it holds something")
        for name in NAMES:
            if not handed[name]:
                print("SKIP: this shell does not hand %s to the window; it is had another way" % name)

        # A drag over the rows takes a range; Ctrl+A takes everything; Space takes one out.
        pick(1)
        desktop.drag(559, row_y(1), 559, row_y(4))
        must(selected(view()) == [1, 2, 3, 4], "a drag over the rows selects the range")
        send(b"\x01")
        must(selected(view()) == list(range(ROWS)), "Ctrl+A selects every row shown")
        pick(0)
        send(b" ")
        must(not selected(view()), "Space takes the entry under the focus out of the selection")
        send(b" ")
        must(selected(view()) == [0], "and puts it back")

        # A crumb of the path.
        must(crumb_x(view(), 0) > crumb_x(view(), 1) > 0, "the path has the folder and the one above it")
        click(crumb_x(view(), 1), 221)
        listing(4, "a click on the crumb of the folder above opens it")

        # A new folder with a Chinese name. The name offered is selected: typing replaces it.
        send(b"\x0e")
        current = view()
        must(name_box(current)[:2] == ("new", 0), "Ctrl+N opens the name box")
        must(count(current, (363, 284, 1237, 314), SELECTED) > 100, "with the name offered selected")
        send("二零二六".encode())
        span = ink_span(view(), (363, 286, 1237, 312))
        must(span is not None and 55 <= span[1] - span[0] + 1 <= 80, "the name typed is in the box, and only it: %r" % (span,))
        send(b"\r")
        must(fresh.is_dir(), "Enter makes the folder on disk")
        current = view()
        must(name_box(current) is None and message(current)[0] == "info", "the box is gone and it is said")
        listing(5, "the new folder is in the listing")

        # Names that are refused: the box stays and says why, and nothing is made.
        for typed, cleared, what in ((b"", True, "an empty name"), (b"a/b", False, "a name with a slash"),
                                     (b".", True, "a dot"), (b"..", True, "two dots"),
                                     ("子目录".encode(), True, "a name that is taken")):
            send(b"\x0e")
            if cleared:
                send(b"\x15")
            send(typed)
            send(b"\r")
            current = view()
            box = name_box(current)
            must(box is not None and box[2] == WARN and message(current)[0] == "warn",
                 "%s is refused: the box stays and a warning is said" % what)
            print("   refused (%s): a warning %d pixels wide" % (what, message(current)[1]))
            send(b"\x1b")
            must(name_box(view()) is None, "Esc closes the box")
        must(sorted(path.name for path in project.iterdir()) ==
             sorted(["二零二六", "子目录", "1资料.txt", "2计划.md", "3表格.csv"]), "nothing was made with a refused name")

        # Copy, and paste into the other folder.
        listing(5, "the folder")
        pick(2)
        click(COPY, TOOLS_Y)
        must(message(view())[0] == "info", "复制 says that the entry is copied")
        must("File manager entered a folder." in twice(559, row_y(0)), "the new folder opens")
        must(not shown(view()), "it is empty")
        send(b"\x16")
        must((fresh / "1资料.txt").read_text(encoding="utf-8") == "资料一", "Ctrl+V pastes the copy into it")
        current = view()
        must(shown(current) == [0] and message(current)[0] == "info", "the copy is listed and it is said")
        # The same name again: 覆盖, 跳过, 取消.
        (fresh / "1资料.txt").write_text("改过", encoding="utf-8")
        send(b"\x16")
        current = view()
        must(dialog(current) == 4 and current_button(current, 4) == 2, "a dialog asks what to do about the name that is taken")
        click(BUTTONS[4][0], BUTTON_Y)
        must((fresh / "1资料.txt").read_text(encoding="utf-8") == "资料一" and dialog(view()) == 0, "覆盖 puts the copy over the file")
        must((trash / "1资料.txt").read_text(encoding="utf-8") == "改过", "and the file that was in the way waits in the trash")
        (fresh / "1资料.txt").write_text("改过", encoding="utf-8")
        send(b"\x16")
        must(dialog(view()) == 4, "it asks again")
        click(BUTTONS[4][1], BUTTON_Y)
        current = view()
        must((fresh / "1资料.txt").read_text(encoding="utf-8") == "改过", "跳过 leaves the file alone")
        must(message(current)[0] == "info" and shown(current) == [0], "and nothing was pasted")
        send(b"\x16")
        must(dialog(view()) == 4, "it asks once more")
        send(b"\x1b")
        must(dialog(view()) == 0 and shown(view()) == [0], "Esc cancels the paste")
        # Cut, then paste in the folder above: a move. The original 1资料.txt
        # still stands in the project, so the paste asks; 覆盖 moves for good.
        # The copy from the rounds above carries 改过: 资料一 goes back in, so
        # that what arrives is the file the later rounds look for.
        (fresh / "1资料.txt").write_text("资料一", encoding="utf-8")
        pick(0)
        send(b"\x18")
        must(message(view())[0] == "info", "Ctrl+X says that the entry is cut")
        send(b"\x7f")
        listing(5, "Backspace goes up")
        send(b"\x16")
        must(dialog(view()) == 4, "pasting the cut entry where its name is taken asks")
        click(BUTTONS[4][0], BUTTON_Y)
        must((project / "1资料.txt").read_text(encoding="utf-8") == "资料一" and not (fresh / "1资料.txt").exists(),
            "覆盖 moves the cut entry over the one in the way")
        must((trash / "1资料 (2).txt").read_text(encoding="utf-8") == "资料一",
            "and the file that was in the way waits in the trash under the next free name")
        listing(5, "the listing after the move")
        pick(2)
        click(COPY, TOOLS_Y)
        must("File manager entered a folder." in twice(559, row_y(0)), "the new folder opens again")
        send(b"\x16")
        must(shown(view()) == [0], "the copy is pasted")
        (fresh / "1资料.txt").write_text("改过", encoding="utf-8")
        send(b"\x16")
        must(dialog(view()) == 4, "the name is taken again")
        click(BUTTONS[4][2], BUTTON_Y)
        current = view()
        must(shown(current) == [0, 1] and message(current)[0] == "info", "自动重命名 pastes it under another name")
        copies = [path for path in fresh.iterdir() if path.read_text(encoding="utf-8") == "资料一"]
        must(len(copies) == 1 and copies[0].name != "1资料.txt", "beside the file that was in the way")

        # A rename with the menu of the entry; the part before the extension is selected.
        send(b"\x7f")
        listing(5, "Backspace goes up")
        pick(2)
        context(2)
        must(menu_open(view(), 559, row_y(2)), "the menu of an entry opens")
        click(*menu_point(559, row_y(2), 1, 259, (6,)))
        current = view()
        box = name_box(current)
        must(box is not None and box[:2] == ("rename", 2), "重命名 opens the name box over the entry")
        must(count(current, (407, row_top(2) + 3, 873, row_top(2) + 35), SELECTED) > 20, "with the name before the extension selected")
        send("三".encode())
        send(b"\r")
        must((project / "三.txt").read_text(encoding="utf-8") == "资料一" and not (project / "1资料.txt").exists(),
            "the file has its new Chinese name on disk")
        current = view()
        must(name_box(current) is None and message(current)[0] == "info", "the box is gone and it is said")
        # A rename onto a name that is taken asks; Esc keeps the box; 覆盖 replaces.
        listing(5, "the folder after the rename")
        pick(4)
        context(4)
        click(*menu_point(559, row_y(4), 1, 259, (6,)))
        send(b"\x01")
        send("2计划.md".encode())
        send(b"\r")
        current = view()
        must(dialog(current) == 4 and current_button(current, 4) == 2, "a rename onto a taken name asks")
        send(b"\x1b")
        current = view()
        must(dialog(current) == 0 and name_box(current) is not None, "Esc closes the dialog and the name box is back")
        must((project / "三.txt").exists() and (project / "2计划.md").read_text(encoding="utf-8") == "计划", "nothing has changed")
        send(b"\r")
        must(dialog(view()) == 4, "Enter asks again")
        click(BUTTONS[4][0], BUTTON_Y)
        must(not (project / "三.txt").exists() and (project / "2计划.md").read_text(encoding="utf-8") == "资料一",
            "覆盖 puts the renamed file under the taken name")
        must((trash / "2计划.md").read_text(encoding="utf-8") == "计划", "and the file that was in the way waits in the trash")

        # The trash: the toolbar, restore, delete for good, and emptying it.
        # 0临时.txt has been waiting in the trash since Delete was tried; it is
        # restored to 子目录 first, so that the later rounds have the trash to
        # themselves. The three 覆盖 above put the files that were in the way
        # into the trash as well: each is deleted for good from the last row
        # it is on, until the waiting file is alone again.
        click(261, place_y(4))
        current = view()
        must(shown(current) == [0, 1, 2, 3] and current_place(current) == [4],
            "the trash of the sidebar opens with the waiting file and the three replaced ones")
        must(sorted(path.name for path in trash.iterdir()) == ["0临时.txt", "1资料 (2).txt", "1资料.txt", "2计划.md"],
            "they are the three files that were replaced: %r" % sorted(path.name for path in trash.iterdir()))
        for bottom in (3, 2, 1):
            context(bottom)
            must(menu_open(view(), 559, row_y(bottom)), "the menu of the entry on the last row opens")
            click(*menu_point(559, row_y(bottom), 1, 84))
            current = view()
            must(dialog(current) == 2 and current_button(current, 2) == 1, "彻底删除 asks first, starting on 取消")
            click(BUTTONS[2][0], BUTTON_Y)
            must(shown(view()) == list(range(bottom)), "the entry on row %d is gone for good" % bottom)
        must([path.name for path in trash.iterdir()] == ["0临时.txt"] and
            [path.name for path in (trash.parent / "info").iterdir()] == ["0临时.txt.trashinfo"],
            "only the waiting 0临时.txt is left, with its record")
        # Back in the project folder for the rounds of the trash itself.
        click(261, place_y(0))
        listing(6, "the home")
        pick(4)
        send(b"\r")
        listing(4, "the folder after 覆盖")
        pick(2)
        click(DELETE, TOOLS_Y)
        must((trash / "2计划.md").exists() and not (project / "2计划.md").exists(), "删除 puts the file into the trash")
        current = view()
        must(message(current)[0] == "info" and trash_state(current) == "holding", "it is said, and the sidebar shows it")
        click(261, place_y(4))
        current = view()
        must(shown(current) == [0, 1] and current_place(current) == [4], "the trash of the sidebar opens with both entries")
        context(0)
        must(menu_open(view(), 559, row_y(0)), "the menu of a trashed entry opens")
        click(*menu_point(559, row_y(0), 0, 84))
        must((deep / "0临时.txt").exists() and not (trash / "0临时.txt").exists(), "还原 puts 0临时.txt back where it was")
        current = view()
        must(shown(current) == [0] and trash_state(current) == "holding", "the trash keeps 2计划.md")
        context(0)
        must(menu_open(view(), 559, row_y(0)), "the menu of the remaining entry opens")
        click(*menu_point(559, row_y(0), 0, 84))
        must((project / "2计划.md").exists() and not (trash / "2计划.md").exists(), "还原 puts it back where it was")
        current = view()
        must(not shown(current) and trash_state(current) == "empty", "the trash is empty again")
        # Delete for good asks first.
        click(261, place_y(0))
        listing(6, "the home")
        pick(4)
        send(b"\r")
        listing(4, "the folder")
        pick(2)
        click(DELETE, TOOLS_Y)
        must((trash / "2计划.md").exists() and not (project / "2计划.md").exists(), "删除 puts the file into the trash")
        click(261, place_y(4))
        must(shown(view()) == [0], "the file is in the trash")
        context(0)
        must(menu_open(view(), 559, row_y(0)), "the menu of a trashed entry opens")
        click(*menu_point(559, row_y(0), 1, 84))
        current = view()
        must(dialog(current) == 2 and current_button(current, 2) == 1, "彻底删除 asks first, starting on 取消")
        send(b"\x1b")
        must(dialog(view()) == 0 and (trash / "2计划.md").exists(), "Esc keeps it")
        context(0)
        must(menu_open(view(), 559, row_y(0)), "the menu opens again")
        click(*menu_point(559, row_y(0), 1, 84))
        must(dialog(view()) == 2, "it asks again")
        click(BUTTONS[2][0], BUTTON_Y)
        must(not (trash / "2计划.md").exists() and not (trash.parent / "info" / "2计划.md.trashinfo").exists(),
            "it is gone for good, with what the trash knew about it")
        current = view()
        must(not shown(current) and message(current)[0] == "info", "and it is said")
        # Emptying the trash from its row of the sidebar asks first too.
        click(261, place_y(0))
        listing(6, "the home")
        pick(4)
        send(b"\r")
        listing(3, "the folder")
        pick(2)
        click(DELETE, TOOLS_Y)
        must((trash / "3表格.csv").exists(), "the last file is in the trash")
        desktop.context(261, place_y(4))
        must(menu_open(view(), 261, place_y(4)), "the menu of the trash of the sidebar opens")
        click(*menu_point(261, place_y(4), 0, 52))
        must(dialog(view()) == 2, "清空回收站 asks first")
        send(b"\x1b")
        must((trash / "3表格.csv").exists(), "Esc keeps the trash as it is")
        desktop.context(261, place_y(4))
        click(*menu_point(261, place_y(4), 0, 52))
        must(dialog(view()) == 2, "it asks again")
        click(BUTTONS[2][0], BUTTON_Y)
        current = view()
        must(trash.is_dir() and not list(trash.iterdir()), "the trash is empty")
        must(trash_state(current) == "empty" and message(current)[0] == "info", "and the sidebar shows it")

        # The search box filters the folder on show.
        click(261, place_y(0))
        listing(6, "the home")
        send(b"\x06")
        must(search_ring(view()), "Ctrl+F gives the search box its ring")
        send("图".encode())
        must(shown(view()) == [0], "a Chinese word filters the listing")
        send(b"\x1b")
        listing(6, "Esc clears the text first")
        must(search_ring(view()), "and stays in the box")
        send(b"\x1b")
        must(not search_ring(view()), "then leaves it")
        send(b"\x06")
        send("文档".encode())
        must(shown(view()) == [0], "another word filters as well")
        send(b"\x7f")
        send(b"\x7f")
        listing(6, "Backspace takes the text away")
        send(b"\x1b")
        must(not search_ring(view()), "Esc leaves the box")

        # The title bar still drags the window.
        pick(0)
        desktop.drag(600, 124, 700, 174)
        current = view()
        must(current.pixel(699, 331) == ACCENT and current.pixel(599, 281) != ACCENT, "the window moved with its title bar")
        desktop.drag(700, 174, 600, 124)
        must(view().pixel(599, 281) == ACCENT, "and back")

        # Esc closes the window.
        must("File manager closed." in desktop.keys(b"\x1b", "File manager closed."), "Esc closes the Files window")

        # A local picture as the wallpaper, from the appearance panel.
        desktop.keys(b"w")
        must("Wallpaper picker opened." in desktop.keys(b"8", "Wallpaper picker opened."), "8 opens the picker")
        must(shown(view()) == [0, 1], "the picker lists the two pictures of the folder, and not the text file")
        desktop.keys(b"\x1b", "Wallpaper picker closed.")
        desktop.keys(b"8", "Wallpaper picker opened.")
        out = twice(559, row_y(0))
        must("Local wallpaper applied." in out, "a double click on a picture makes it the wallpaper: %r" % out[-200:])
        rows = wallpaper_rows()
        must(len(rows) == 1 and rows[0][0] == "照片甲.png" and rows[0][1] > 100, "the picture is kept with the canvas: %r" % (rows,))
        desktop.quit()

        # It is still the wallpaper after a restart, until the built-in one is asked for.
        desktop = launch("again.sock")
        pixel = view().pixel(100, 100)
        must(pixel[0] > 180 and pixel[1] < 90 and pixel[2] < 90, "the local picture is the wallpaper after the restart: %r" % (pixel,))
        desktop.keys(b"w")
        desktop.keys(b"9")
        must(wallpaper_rows() == [], "9 takes the built-in wallpaper back, for good")
        desktop.keys(b"\x1b")
        pixel = view().pixel(100, 100)
        must(max(pixel) < 100, "the built-in wallpaper is on show again: %r" % (pixel,))
        desktop.quit()
    finally:
        if desktop.preview is not None and desktop.preview.poll() is None:
            try:
                shutil.copy(screen, TREE / "last-frame.png")
                print("the last frame is kept in %s" % (TREE / "last-frame.png"))
            except OSError:
                pass
            desktop.close()

    if REQUIRE_MODIFIERS and not all(handed.values()):
        raise AssertionError("the shell does not hand every key to the window: %r" % (handed,))
    return handed


if __name__ == "__main__":
    if len(sys.argv) != 7:
        sys.exit(__doc__)
    handed = run()
    print("Files window through the preview: open, arrows, hidden, sort, Enter, Backspace, Back, Forward, double click, "
          "wheel, drag, Ctrl+A, Space, crumbs, new folder with a Chinese name, refused names, copy, cut, paste with "
          "覆盖/跳过/取消/自动重命名, Chinese rename, rename onto a taken name, trash, restore, delete for good, "
          "empty trash, search, title bar, a local wallpaper kept across a restart passed")
    missing = sorted(name for name, yes in handed.items() if not yes)
    if missing:
        print("SKIP (not handed to the window by this shell, so not tested here): " + ", ".join(missing))
