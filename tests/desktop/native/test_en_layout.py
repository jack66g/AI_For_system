#!/usr/bin/env python3
"""The English layout of the desktop: the rows it cuts short.

The audit build of the desktop (aik-desktop-audit, the audit target of
user/desktop/native/Makefile) writes down every row that ended in the
ellipsis of a cut (tests/desktop/native/label_audit.c). This script drives
its preview through the pages of the desktop in English -- the AI workspace,
the twelve pages of Settings, the canvas desktop with its panels, the notice
drawer and the Files window, with the input method attached as on the machine
-- once at the frame's own 1440x900 and once at the 1024x768 of the candidate
machine, empties the trace before each page and reads what the page drew
after that.

    python3 test_en_layout.py AUDIT BRIDGE FIXTURE FONT FACE OCC IME
        every label whole: fails on each cut that ALLOWED does not own
    python3 test_en_layout.py AUDIT BRIDGE FIXTURE FONT FACE OCC IME --list OUT.tsv
        the measurement: every cut written to OUT.tsv, exit 0

The walk also holds the labels of the pages of Settings against each other:
what a page alone draws, no other page draws, and no two of those labels may
ink over each other. A page can fill every row its labels were given and
still lay a row over the one under it -- no ellipsis, so the count of cut
rows sees nothing. Each label of the page is drawn once more with the code
of the desktop itself (tests/desktop/native/rows_probe.c, built here against
surface.c) and read back as the rows its ink filled and the box of the ink;
two labels whose boxes overlap fail the walk. The labels every page draws
alike -- the frame of the window, the list of the pages, the desktop the
window stands on -- are left out: they stand behind the window, and a page
is what it alone draws. AIK_EN_LAYOUT_NO_OVERLAP=1 turns the check off.

A row of the user's own data (a title, the body of a message, a file name) is
not a label: the words seeded here that may be cut start with DATA and are
counted apart. With AIK_EN_LAYOUT_PROOF=name of a directory every page is
also kept as a PNG there. Nothing is sent to the model: its address only has
to be a file.

The appearance page of the canvas is held to two things more, on a picture of
the user's own as the wallpaper (stripes()): its title and its line stand on
a shade, and its status line is whole below the bar of options.

AIK_EN_LAYOUT_LANG=zh walks the Chinese tier instead (for a walk that holds
its rows against those of another build); AIK_LABEL_ALL in the environment
makes the audit build write every row down, cut or not.
"""
from pathlib import Path
import os
import shlex
import signal
import struct
import subprocess
import sys
import tempfile
import zlib

from frame_input import Desktop

AUDIT, BRIDGE, FIXTURE, FONT, OCC, IME = (Path(sys.argv[i]).resolve() for i in (1, 2, 3, 4, 6, 7))
FACE = sys.argv[5]
LIST = Path(sys.argv[9]) if len(sys.argv) == 10 and sys.argv[8] == "--list" else None
PROOF = Path(os.environ["AIK_EN_LAYOUT_PROOF"]) if os.environ.get("AIK_EN_LAYOUT_PROOF") else None
# To walk a part of it alone: AIK_EN_LAYOUT_PAGES=canvas,files and
# AIK_EN_LAYOUT_SCREENS=1024x768.
PARTS = ("ai_workspace", "settings", "canvas", "files")
ONLY = [name for name in os.environ.get("AIK_EN_LAYOUT_PAGES", "").split(",") if name]
SCREENS = tuple((int(size.split("x")[0]), int(size.split("x")[1]))
                for size in (os.environ.get("AIK_EN_LAYOUT_SCREENS", "").split(",")
                             if os.environ.get("AIK_EN_LAYOUT_SCREENS") else ["1440x900", "1024x768"]))

# Frame coordinates (1440x900), from workspace.c, canvas_ui.c and files_ui.c.
NAV_TOGGLE = (88, 41)			# the button that folds the navigation away
COMPOSER = (700, 740)			# the text box of the composer
RING = (1270, 794)			# the context ring beside the send button
DOCK_Y = 870				# the row of the entries of the dock
DOCK = (42, 98, 574, 1057, 1124, 1178, 1232, 1286)	# their places from the left
DOCK_IME = (1057, DOCK_Y)		# the CN/EN pill of the dock
FILES_TASK = (574, DOCK_Y)		# the Files task, alone in the task area
CARD = (720, 300)			# the card of the first canvas in the overview
ROW = (803, 299)			# the first row of the list of the Files window
SEARCH_BOX = (640, 149)			# the search box of the Files window
PLACE_HOME, PLACE_TRASH = (261, 296), (261, 472)	# places of its sidebar
COPY, PASTE = (503, 175), (631, 175)	# buttons of its toolbar
NEUTRAL = (700, 40)			# where the pointer waits between two pages
KB_IME_BUTTON = (1142, 254)		# the CN/EN button of the Settings keyboard page
KB_TEST_FIELD = (700, 371)		# the test field under it
KB_NEUTRAL = (700, 710)			# an empty place of a page of Settings
LIST_NEUTRAL = (700, 560)		# an empty place of the list of the Files window

ESC, TAB, ENTER, SPACE = b"\x1b", b"\t", b"\r", b" "
CTRL_SPACE, CTRL_N, CTRL_F, CTRL_T, CTRL_U = b"\x00", b"\x0e", b"\x06", b"\x14", b"\x15"
F5, F8 = b"\x1b[15~", b"\x1b[19~"
BACKSPACE = b"\x7f"
MODEL_LOADED = "Model settings loaded."

# The cuts the test allows, each with its reason: (the page, or the start of
# its name; the words of the row; why it is left). A row of data is not a
# label and needs no entry. W5 emptied the list: the Files window draws every
# word whole at both sizes, so nothing is allowed and any cut fails.
WINDOW = "the Files window, which W4 is changing (file_browser.c, files_ui.c): left to the second wave"
TOOLBAR = "toolbar button of " + WINDOW
PLACES = "a place of the sidebar of " + WINDOW
CRUMB = "a crumb of the path bar of " + WINDOW
HINT = "a hint under the places of " + WINDOW
# W5 emptied this list: the Files window (whose four files the second wave
# was to widen) now draws every word of its whole, at both sizes, with no
# cut left and none allowed.
ALLOWED = []
matched = set()

# The overlaps of a page of Settings that the walk allows, each with its
# reason: (the page, or the start of its name; the words of one label; the
# words of the other; why they share their place). A line is to be taken off
# again when it no longer holds: the walk says so when an entry is drawn on
# no page any more ("ALLOWED_OVERLAP, but no page draws it any more").
ALLOWED_OVERLAP = [
    # The composing candidates of the keyboard page are a floating layer the
    # page draws after itself ("the strip lies over it") and cover the
    # read-only badge under the test field on every size; at 1440x900 and
    # 1920x1080 the rounded ink of the page-number line of the strip and of
    # the badge under it meet for a pixel or two, which the check reads as
    # the page drawn over itself. The strip is gone once composing ends and
    # the badge is whole again, so this is a layer, not a page laid over its
    # own words. Take this line off when the strip makes room for the badge,
    # or when the check can tell a floating layer from the page's own ink
    # (until then the walk keeps asking for the line, as it does for every
    # entry here that no page draws any more).
    ("settings-keyboard-composing", "Read-only", "Page ",
     "the composing candidates float over the page and cover the badge"),
]
overlaps_matched = set()

# Where rows_probe.c draws the label it is asked about, so that the walk can
# move the box of the ink back onto the place of the label in the frame.
PROBE_PAD = 60

DATA = "DATA:"


def click(x, y):
    return ("click", x, y)


def right(x, y):
    return ("right", x, y)


def hover(x, y):
    return ("move", x, y)


def step_of(step):
    """Key bytes; key bytes with the line the preview announces once they are
    done; or a step as click(), right() and hover() give it."""
    if isinstance(step, tuple) and isinstance(step[0], bytes):
        return ("key", step[0], step[1])
    return step if isinstance(step, tuple) else ("key", step, None)


def seed(env, database):
    """Two sessions; tasks in three states; messages, one of them long."""
    def run(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args), env=env, text=True).strip()

    first = run("create")
    run("title", first, "DATA: English layout of the desktop")
    long = ("a message long on purpose, to see how the history of the AI workspace shows the "
            "first rows of a long message and ends them with an ellipsis. ") * 8
    for role, text in (("user", "Switch the desktop to English and look at every page."),
                       ("answer", "Every word of the interface is looked up when the row is drawn."),
                       ("user", "Open the panels of the canvas and the pages of Settings."),
                       ("answer", "Each row reports the ellipsis it had to draw."),
                       ("user", long + "The end of the long message."),
                       ("answer", "The last message of the session.")):
        run(role, first, DATA + " " + text)
    done = run("task", first, "DATA: Check the labels of the toolbar")
    review = run("task", first, "DATA: Check the pages of Settings")
    run("task", first, "DATA: Write down every row that was cut")
    run("dispatch", done)
    run("review", done)
    run("done", done)
    run("dispatch", review)
    second = run("create")
    run("title", second, "DATA: a second session with a title long enough to run past its row")
    run("user", second, DATA + " A second session, so that the list of sessions has two rows.")
    return first


def stripes(path):
    """A picture of the user's own for the wallpaper: bars across, paper white
    between two colours -- the worst a title can stand on."""
    width, height, bar = 240, 160, 4
    bars = ((255, 255, 255), (255, 214, 79), (128, 222, 255))
    body = b"".join(b"\x00" + bytes(bars[y // bar % len(bars)]) * width for y in range(height))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(body)) + chunk(b"IEND", b""))


def near(pixel, colour, tolerance):
    return all(abs(have - want) <= tolerance for have, want in zip(pixel, colour))


def appearance_keeps(walk, label):
    """The appearance page over the picture of the user's own, its status line
    on show. The title and its line stand on a shade: no pixel of the picture
    is left paper white under them. The status line is whole: its first row of
    ink clears the bottom of the bar of options, and its last ends before the
    dock."""
    frame = walk.desktop.frame()
    width, height = frame.width, frame.height
    rows = frame.rows

    def box(x, y, across, down):		# a frame rectangle, on this screen
        return x * width // 1440, y * height // 900, (x + across) * width // 1440, (y + down) * height // 900

    def pixels(part):
        left, top, right, bottom = part
        for y in range(top, bottom):
            row = rows[y]
            for x in range(left, right):
                yield y, row[3 * x:3 * x + 3]

    def paper(part):
        return sum(1 for _y, pixel in pixels(part) if min(pixel) >= 250)

    # The picture is on show: paper white where nothing stands on it.
    shown = paper(box(54, 260, 1332, 340))
    # The title (y 78, 27 high) and its line (y 121, 18 high), with room round them.
    bare = paper(box(54, 66, 1332, 80))
    # The bar of options ends at 805: its last row of panel colour, from below.
    column = 74 * width // 1440
    bottom = next(y for y in range(840 * height // 900, 0, -1) if tuple(rows[y][3 * column:3 * column + 3]) == (0x20, 0x29, 0x2e))
    dock = 848 * height // 900
    line = {y for y, pixel in pixels((54 * width // 1440, bottom + 1, 1000 * width // 1440, dock))
            if near(pixel, (0xf4, 0xd2, 0xa7), 20)}		# the status line, WARN
    if os.environ.get("AIK_EN_LAYOUT_DEBUG"):
        print("appearance: %d paper white pixels of the picture on show, %d under the title; "
              "bar ends at row %d, status line on rows %s" % (shown, bare, bottom, (min(line), max(line)) if line else None))
    problems = []
    if shown < 500:
        problems.append("the picture of the user's own is not on show (%d paper white pixels)" % shown)
    if bare:
        problems.append("%d pixels of the picture stay paper white under the title and its line: "
                        "they have no shade to stand on" % bare)
    if not line:
        problems.append("no status line below the bar of options")
    else:
        first, last = min(line), max(line)
        if first - bottom - 1 < 6 * height // 900:
            problems.append("the status line begins on row %d, %d under the bar of options that ends "
                            "on row %d: the top of its glyphs is under the bar" % (first, first - bottom - 1, bottom))
        if last >= dock - 1:
            problems.append("the status line ends on row %d, at the dock that begins on %d" % (last, dock))
    assert not problems, "%s: " % label + "; ".join(problems)


def build_rows_probe(audit):
    """The helper that draws one label of the trace with the code of the
    desktop itself and answers what its ink covered: the rows it filled and
    the box of the ink (rows_probe.c, against surface.c of the same tree --
    the wrapping the walk is to measure is the wrapping the desktop draws
    with, dock icons of the assembly the build of the audit made among it).
    Built in a directory of its own under the temporary one."""
    native = Path(__file__).resolve().parent
    root = native.parents[2]
    desktop = root / "user" / "desktop" / "native"
    binary = Path(tempfile.mkdtemp(prefix="aik-rows-probe-")) / "rows_probe"
    cflags = shlex.split(subprocess.check_output(["pkg-config", "--cflags", "freetype2 libpng"], text=True))
    libs = shlex.split(subprocess.check_output(["pkg-config", "--libs", "freetype2 libpng"], text=True))
    subprocess.check_call(["cc", "-O1", "-std=c11", "-I" + str(desktop),
                           "-I" + str(root / "user" / "shared" / "include"),
                           "-o", str(binary), str(native / "rows_probe.c"),
                           str(desktop / "surface.c"), str(desktop / "desktop_lang.c"),
                           str(root / "user" / "shared" / "lang" / "ui_lang.c"),
                           str(audit.resolve().parent / "dock_assets.S")]
                          + cflags + libs + ["-lm"])
    return binary


def overlap_failures(probe, pages, allowed):
    """The pages of Settings drawn one label over another. A page is what it
    alone draws: the labels every page of the window draws alike -- its
    frame, its list of pages, the desktop standing behind it -- are left out,
    for they stand behind the window. Each label left is drawn once more by
    rows_probe.c and held against the others: two whose ink overlaps are a
    page drawn over itself, allowed only when ALLOWED_OVERLAP owns the pair.
    The screens are held apart: a label of one screen never meets a label of
    the other."""
    at_rest = {}		# screen -> {page: rows of the page on that screen}
    for label, rows in pages.items():
        for line in rows:
            screen = line.split("\t")[1]
            at_rest.setdefault(screen, {}).setdefault(label, set()).add(line)
    failures = []
    total = 0
    for screen in sorted(at_rest):
        pages_of_screen = at_rest[screen]
        common = None
        for rows in pages_of_screen.values():
            common = set(rows) if common is None else common & rows
        for label in sorted(pages_of_screen):
            rows = sorted(pages_of_screen[label] - (common or set()))
            queries, labels = [], []
            for line in rows:
                what, _where, lang, _kind, x, y, box, size, lines, _need, text = line.split("\t")
                if what != "all" or int(box) <= 0:
                    continue
                queries.append("%s %s %s %s\t%s\n" % (size, lines, box, lang, text))
                labels.append((text, int(x), int(y)))
            if not queries:
                continue
            answer = subprocess.run([str(probe), str(FONT), FACE], input="".join(queries), capture_output=True,
                                    text=True, check=True).stdout
            rects = []
            for (text, x, y), out in zip(labels, answer.splitlines()):
                bands, x0, y0, x1, y1 = (int(n) for n in out.split())
                rects.append((text, bands, (x + x0 - PROBE_PAD, y + y0 - PROBE_PAD,
                                            x + x1 - PROBE_PAD, y + y1 - PROBE_PAD)))
            total += 1
            for i, (a_text, a_bands, a) in enumerate(rects):
                for b_text, b_bands, b in rects[i + 1:]:
                    if not (a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]):
                        continue
                    for n, (page, one, other, _why) in enumerate(allowed):
                        if (label.startswith(page) and
                                ((a_text.startswith(one) and b_text.startswith(other)) or
                                 (a_text.startswith(other) and b_text.startswith(one)))):
                            overlaps_matched.add(n)
                            break
                    else:
                        failures.append("%s %s: %r (%d rows, box %s) inks over %r (%d rows, box %s)"
                                        % (label, screen, a_text, a_bands, a,
                                           b_text, b_bands, b))
    return failures, total


class Walk:
    """One preview of the audit build, on one screen, and what its pages cut."""

    def __init__(self, root, env, args, bridge, screen, size, endpoint):
        self.size = size
        self.trace = root / "trace"
        Path(self.trace).write_bytes(b"")
        self.screen = screen
        self.desktop = Desktop(args, env, endpoint, bridge, screen)
        self.desktop.wait("Chat source ready.")
        self.desktop.wait("Graphical frame ready.")
        if "--ime" in args:
            self.desktop.wait("Pinyin input ready.")
        frame = self.desktop.frame()
        self.width, self.height = frame.width, frame.height
        assert (self.width, self.height) == size, (frame.width, frame.height, size)
        self.ime = "--ime" in args
        self.cuts = {}
        # The rows the labels of a page of Settings drew, for the walk to hold
        # them against each other.
        self.pages = {}

    def at(self, x, y):
        """A point of the frame on this screen: the surface scales each axis
        on its own (1440 across, 900 down)."""
        return x * self.width // 1440, y * self.height // 900

    def act(self, action):
        """One step of the walk, with the trace emptied before it: what the
        frames the step drew cut. (A pointer report that moves nothing only
        moves the pointer: the page is drawn by the step itself.)"""
        Path(self.trace).write_bytes(b"")
        action()
        return sorted(set(Path(self.trace).read_text(encoding="utf-8").splitlines()) - {""})

    def run(self, step):
        kind, *rest = step
        if kind == "key":
            return self.desktop.keys(*rest)
        point = self.at(*rest)
        if kind == "click":
            return self.desktop.click(*point)
        if kind == "right":
            return self.desktop.context(*point)
        return self.desktop.move(*point)

    def show(self, label, *steps):
        """Bring a page on show and keep what the page on show cut. A step is
        key bytes (or key bytes and the line the preview announces once they
        are done), click(x, y), right(x, y) or hover(x, y). The rows kept are
        what the last step drew, and each of the tips the pointer is held
        over; the pointer waits at a neutral place before the other pages."""
        steps = [step_of(step) for step in steps]
        tips = [n for n, step in enumerate(steps) if step[0] == "move"]
        first = tips[0] if tips else len(steps) - 1
        plan = ([] if tips else [("move", *NEUTRAL)]) + steps
        first += 0 if tips else 1
        lines = []
        for n, step in enumerate(plan):
            if n >= first:
                lines.extend(self.act(lambda step=step: self.run(step)))
            else:
                self.run(step)
        kept = sorted(set(lines))
        if os.environ.get("AIK_EN_LAYOUT_DEBUG"):
            print("page %s: %d cut rows, trace %d bytes" % (label, len(kept), self.trace.stat().st_size))
        self.cuts.setdefault(label, []).extend(line + "	%dx%d" % self.size for line in kept)
        if label.startswith("settings") and kept:
            # The page at rest, for the labels held against each other: a key
            # that changes nothing draws the frame again, so the page
            # contributes the rows of one frame -- not the stack of the
            # frames the steps before it drew, where a field can carry what
            # it showed while it was still loading, one row over the text it
            # shows now.
            frame = sorted(set(self.act(lambda: self.run(step_of(b".")))))
            assert frame, "%s: the idle key drew no frame" % label
            self.pages.setdefault(label, set()).update(frame)
        if PROOF:
            (PROOF / ("%dx%d-%s.png" % (self.size[0], self.size[1], label))).write_bytes(
                Path(self.screen).read_bytes())

    def lose_ime(self):
        """The process of the input method is killed, as when it crashes: the
        desktop says so and goes on with direct input."""
        pid = self.desktop.preview.pid
        children = Path("/proc/%d/task/%d/children" % (pid, pid)).read_text().split()
        (engine,) = [child for child in children
                     if b"--desktop" in Path("/proc/%s/cmdline" % child).read_bytes()]
        os.kill(int(engine), signal.SIGKILL)
        self.desktop.wait("Pinyin input unavailable.")

    def end(self, *keys):
        for key in keys:
            self.desktop.keys(key, marker=None)
        self.desktop.quit()


def ai_workspace(walk):
    """The pages of the AI workspace, where the desktop starts."""
    walk.show("ai-workspace", b".")			# a key that changes nothing, for a frame
    walk.show("ai-sessions", b"v")
    walk.show("ai-detail", b"v", b"c")
    walk.show("ai-navigation-folded", b"c", click(*NAV_TOGGLE))
    walk.show("ai-composer-editing", click(*NAV_TOGGLE), click(*COMPOSER))
    # Keys typed while the composer has them go into the draft: Esc ends the
    # editing before each letter, and the design switch starts it again.
    walk.show("ai-canvas-design", ESC, b"b")
    walk.show("ai-context-card", ESC, b"b", ESC, click(*RING))
    if walk.ime:
        # Ctrl+Space turns the switch of the desktop; the letters typed then
        # are composed in Pinyin, with the candidates over the composer.
        walk.show("ai-ime-chinese", ESC, CTRL_SPACE)
        walk.show("ai-ime-composing", click(*COMPOSER), b"ni")
        walk.show("ai-ime-candidates-next", b"=")
        walk.show("ai-ime-english-again", ESC, ESC, CTRL_SPACE)
        walk.lose_ime()
        walk.show("ai-ime-unavailable", b".")
    walk.show("notices", ESC, b"n")
    walk.show("notices-reminders", TAB)
    walk.end(b"n", ESC)


def settings(walk):
    """Settings: its twelve pages, the search and the model form."""
    walk.show("settings-model", (b"s", MODEL_LOADED))
    walk.show("settings-status", b"2")
    walk.show("settings-edge", b"3")
    walk.show("settings-appearance", b"4")
    walk.show("settings-keyboard", b"5")
    if walk.ime:
        # Ctrl+Space turns the switch of the desktop; the letters typed then
        # are composed in Pinyin, with the candidates under the field. Esc
        # only drops the composition: a click beside the fields leaves them.
        walk.show("settings-keyboard-chinese", click(*KB_IME_BUTTON))
        walk.show("settings-keyboard-composing", click(*KB_TEST_FIELD), b"ni")
        walk.show("settings-keyboard-english-again", ESC, click(*KB_NEUTRAL), CTRL_SPACE)
    walk.show("settings-sound", b"6")
    walk.show("settings-network", b"7")
    walk.show("settings-account", b"8")
    walk.show("settings-default-model", b"9")
    walk.show("settings-memory", b"0")
    # Tab turns to the page after: Chat input follows AI memory, and Language
    # follows Account (the list of the pages is the one of its sidebar).
    walk.show("settings-chat", TAB)
    walk.show("settings-language", b"8", TAB)
    walk.show("settings-search", b"/", b"mod")
    walk.show("settings-search-none", CTRL_U, b"zzz")
    # The model form: Esc leaves the search and empties it; the page of
    # models loads again, and its form takes the fields from the first one.
    walk.show("settings-model-form", ESC, (b"1", MODEL_LOADED), b"e")
    walk.show("settings-model-test", b"http://127.0.0.1:9/v1", TAB, b"fixture-chat", TAB,
              b"fixture-not-a-key", (CTRL_T, "Model setup test failed."))
    walk.end(ESC, ESC, ESC)


def canvas(walk):
    """The canvas desktop and its panels."""
    walk.show("canvas-desktop", F8, hover(*DOCK_IME), *[hover(x, DOCK_Y) for x in DOCK])
    walk.show("canvas-manage", b"e")
    walk.show("canvas-appearance", ESC, b"w")
    walk.show("canvas-appearance-notice", b"9")
    walk.show("canvas-appearance-variants", b"4", b"5", b"6", b"7")
    walk.show("wallpaper-picker", ESC, b"w", b"8")
    # The picker of wallpapers opens at the home of the walk and shows folders
    # and pictures alone: the picture of the user's own is its third row, Enter
    # makes it the wallpaper and says so in the status line.
    walk.show("canvas-appearance-own", b"3", ENTER)
    if not LIST:
        appearance_keeps(walk, "canvas-appearance-own")
    walk.show("canvas-layout-work", ESC, b"l")
    walk.show("canvas-layout-factory", b"2")
    walk.show("canvas-layout-focus", b"3")
    walk.show("canvas-history", ESC, b"h")
    walk.show("canvas-rename", ESC, b"t")
    walk.show("canvas-timer", ESC, b"g")
    walk.show("canvas-apps", ESC, ESC, b"m")
    walk.show("canvas-overview", ESC, b"d")
    walk.show("canvas-overview-menu", right(*CARD))
    # The edge panel opens over the canvas; what it holds is switched on the
    # Edge assistant page of Settings (the u, t and c keys there).
    walk.show("edge-panel-canvas", ESC, ESC, F5)
    walk.show("edge-panel-notices-only", F5, b"s", b"3", b"u", ESC, F5)
    walk.show("edge-panel-no-task", F5, b"s", b"3", b"u", b"t", ESC, F5)
    walk.show("edge-panel-no-recent", F5, b"s", b"3", b"t", b"c", ESC, F5)
    walk.show("notices-over-canvas", F5, b"s", b"3", b"c", ESC, b"n")
    if walk.ime:
        walk.show("canvas-dock-chinese", b"n", CTRL_SPACE, hover(*DOCK_IME))
        walk.show("canvas-dock-english-again", CTRL_SPACE)
    walk.end(ESC)				# quit() sends the q


def files(walk):
    """The Files window over the canvas desktop."""
    walk.show("files-home", F8, b"f")
    walk.show("files-new-folder", CTRL_N)
    walk.show("files-search", ESC, CTRL_F)
    walk.show("files-empty-folder", ESC, b"2", ENTER)
    walk.show("files-marked", BACKSPACE, b"3", SPACE)	# report.txt is the third row
    walk.show("files-copied", click(*COPY))
    walk.show("files-conflict", b"1", ENTER, click(*PASTE))
    walk.show("files-context-menu", ESC, BACKSPACE, right(*ROW))	# Esc cancels the question of the paste
    walk.show("files-trash", ESC, click(*PLACE_TRASH))
    walk.show("files-back-home", click(*PLACE_HOME))
    if walk.ime:
        walk.show("files-search-composing", CTRL_F, CTRL_SPACE, b"ni")
        walk.show("wallpaper-picker", ESC, click(*LIST_NEUTRAL), CTRL_SPACE, ESC, b"w", b"8")
    else:
        walk.show("wallpaper-picker", ESC, ESC, b"w", b"8")
    walk.show("dock-files-menu", ESC, ESC, right(*FILES_TASK))
    walk.end(ESC)					# quit() sends the q


def run(root):
    home = root / "home"
    state = root / "canvas"
    for directory in (home, state):
        directory.mkdir(mode=0o700)
    (home / "Documents" / "notes").mkdir(parents=True)
    (home / "Empty folder").mkdir()
    for folder in (home, home / "Documents"):
        (folder / "report.txt").write_text("fixture\n", encoding="utf-8")
    (home / "Documents" / "a first file.txt").write_text("fixture\n", encoding="utf-8")
    # The picture sorts after report.txt: the rows the walk numbers in the
    # Files window keep their numbers.
    stripes(home / "stripes.png")
    database = root / "sessions.db"
    screen = root / "screen.png"
    # Nothing is ever sent: the model address only has to be a valid file. The
    # settings are the file in the private home of the walk (never the one of
    # whoever runs it), private as the page of models insists: so the page may
    # open its form and test it.
    config = home / ".aikernel" / "model.toml"
    config.parent.mkdir(mode=0o700)
    with os.fdopen(os.open(config, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "wb") as sink:
        sink.write(b'[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
                   b'base_url="http://127.0.0.1:9/v1"\napi_key="fixture-not-a-key"\n')
    env = {
        **os.environ,
        "HOME": str(home),
        "OCC_PROVIDER_TOML": str(root / "missing-provider.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
        # The variable outranks both language files: neither is read or written.
        # (AIK_EN_LAYOUT_LANG=zh walks the Chinese tier, for a walk that holds
        # its rows against another build's.)
        "OCC_LANG": os.environ.get("AIK_EN_LAYOUT_LANG", "en"),
        "UI_LANG_CONF": str(root / "no-system-language.conf"),
        "UI_LANG_USER_CONF": str(root / "no-user-language.conf"),
        "AIK_IME_SCHEMA": "luna_pinyin",
        # Every row the labels of the pages of Settings draw is written down
        # as well: the overlap check needs each label whole, not only the cut.
        "AIK_LABEL_ALL": "1",
    }
    sid = seed(env, database)
    found = {}		# page -> [cut line + screen]
    pages = {}		# page of Settings -> the rows its labels drew, for the overlap check
    for size in SCREENS:
        env["AIK_FRAME_SIZE"] = "%dx%d" % size
        env["AIK_LABEL_TRACE"] = str(root / "trace")
        for part in (ai_workspace, settings, canvas, files):
            if ONLY and part.__name__ not in ONLY:
                continue
            name = "%dx%d-%s" % (size + (part.__name__,))
            endpoint = root / (name + ".sock")
            # The dictionaries of the input method stay with the launch that made them.
            env["AIK_IME_USERDIR"] = str(root / (name + "-terminal-dictionary"))
            env["AIK_DESKTOP_IME_USERDIR"] = str(root / (name + "-desktop-dictionary"))
            # --model-setup: the page of models may load its status and open its form.
            args = (AUDIT, screen, FONT, FACE, "--canvas", state, "--files-root", home,
                    "--chat", OCC, database, "--model-setup", "--ime", IME, str(endpoint), sid)
            walk = Walk(root, env, args, (BRIDGE, database), screen, size, endpoint)
            try:
                part(walk)
            finally:
                walk.desktop.close()
            for label, lines in walk.cuts.items():
                found.setdefault(label, []).extend(lines)
            for label, lines in walk.pages.items():
                pages.setdefault(label, set()).update(lines)
    return found, pages


def is_data(text):
    return text.startswith(DATA)


def allowed(label, text):
    for n, (page, row, _why) in enumerate(ALLOWED):
        if label.startswith(page) and row == text:
            matched.add(n)
            return True
    return False


def main():
    with tempfile.TemporaryDirectory(prefix="aik-en-layout-") as name:
        found, pages = run(Path(name))
    # (page, screen, what, language, x, y, box, size, lines, need, text) per row of
    # the trace: what is cut (a row ended in an ellipsis), raw (a word of the
    # table drawn untranslated) or all (every row, when AIK_LABEL_ALL is set;
    # such a row is listed and never judged)
    rows = []
    for label in sorted(found):
        for line in sorted(set(found[label])):
            what, _, lang, kind, x, y, box, size, lines, need, row_text, screen = line.split("\t")
            assert what in ("cut", "raw", "all") and kind in ("label", "caption", "bar"), line
            rows.append((label, screen, what, lang, x, y, box, size, lines, need, row_text))
    if LIST:
        with open(LIST, "w", encoding="utf-8", newline="\n") as out:
            out.write("page\tscreen\trow\tlang\tx\ty\tbox\tsize\tlines\tneed\ttext\n")
            for row in rows:
                out.write("\t".join(row) + "\n")
        print("en layout: %d pages screen at 1440x900 and at 1024x768, %d rows written to %s"
              % (len(found), len(rows), LIST))
        return 0
    data = owned = 0
    bad = []
    for row in rows:
        if row[2] == "all":
            continue
        if is_data(row[10]):
            data += 1			# the user's own words, cut where they are long
        elif row[2] == "cut" and allowed(row[0], row[10]):
            owned += 1			# a cut on the list, with its reason
        else:
            bad.append(row)
    for page, screen, what, lang, x, y, box, size, lines, need, row_text in bad:
        print("%s %s %s at %s,%s box %s need %s size %s lines %s: %s"
              % (what.upper(), page, screen, x, y, box, need, size, lines, row_text))
    spare = [(page, row, why) for n, (page, row, why) in enumerate(ALLOWED) if n not in matched]
    for page, row, why in spare:
        print("ALLOWED, but cut on no page any more (take it off the list): %s* | %s | %s" % (page, row, why))
    # The pages of Settings drawn one label over another: what the count of
    # the cut rows cannot see.
    inked = []
    held = 0
    if pages and not os.environ.get("AIK_EN_LAYOUT_NO_OVERLAP"):
        inked, held = overlap_failures(build_rows_probe(AUDIT), pages, ALLOWED_OVERLAP)
        for failure in inked:
            print("OVERLAP %s" % failure)
    spare_overlaps = [(page, one, other, why) for n, (page, one, other, why) in enumerate(ALLOWED_OVERLAP)
                      if n not in overlaps_matched]
    for page, one, other, why in spare_overlaps:
        print("ALLOWED_OVERLAP, but no page draws it any more (take it off the list): %s* | %s | %s | %s"
              % (page, one, other, why))
    cuts = sum(1 for row in rows if row[2] == "cut")
    raw = sum(1 for row in rows if row[2] == "raw")
    print("English layout: %d pages screen at 1440x900 and at 1024x768; %d rows cut and %d drawn "
          "untranslated: %d of the data of the walk, %d allowed with their reason, %d not allowed; "
          "%d of %d allowed entries not drawn any more; %d page screens held for overlap, %d drawn one "
          "label over another"
          % (len(found), cuts, raw, data, owned, len(bad), len(spare), len(ALLOWED),
             held, len(inked)))
    return 1 if bad or spare or inked or spare_overlaps else 0


if __name__ == "__main__":
    sys.exit(main())
