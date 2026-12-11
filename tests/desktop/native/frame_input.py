#!/usr/bin/env python3
"""Terminal input and frame reading for the frame.png preview of the desktop.

The preview (aik-desktop-graphics without --fb) reads SGR-1006 mouse reports
from its terminal: ESC [ < button ; x ; y M for a press or a move and the same
ending in m for a release, with x and y counting frame pixels from 1 and the
buttons 0 left, 1 middle, 2 right, 64 wheel up and 65 wheel down (32 more for a
move with the button held). Each report runs the pointer path of the
framebuffer seat and is answered with one line, "Pointer x,y: shape.", so a
script knows when it has been handled and which cursor the point gets. Keys
have no answer of their own, and painting a frame can outlast the line that
announces it; so after keys the script sends a report that moves nothing and
waits for its answer: everything written before it is on screen by then. The
preview reads its terminal 128 bytes at a time, so one write holding more, or
keys next to reports, arrives in pieces that may cut a report in two.

Frames are read back as pixels: the preview writes 8-bit RGB PNG.

The language the desktop under test speaks is chosen before the test starts,
with the environment variable AIK_TEST_LANG (see LANG below): with en every
preview comes up in English and tr() hands a test the English of a Chinese
label; not set, nothing here is different from what it always was.
"""
import atexit
import os
import re
import select
import shutil
import socket
import struct
import subprocess
import tempfile
import termios
import time
import zlib
from pathlib import Path

LEFT, RIGHT, MOTION, WHEEL_UP, WHEEL_DOWN = 0, 2, 32, 64, 65
NO_BUTTON = 35

# The language of the desktop under test, from the environment variable
# AIK_TEST_LANG:
#   en   every preview starts in English, the way a desktop does whose switch
#        says so (user/shared/include/ui_lang.h): OCC_LANG=en goes into the
#        environment the preview starts with and hands to its children (the
#        chat writer, the input method), and the two language files are pointed
#        at paths of a directory private to this test that hold nothing, so the
#        language files of the machine running the test have no say. tr() then
#        answers the English the string files have for a Chinese label.
#   zh   the same, for Chinese.
#   not set: nothing is changed, and tr() returns what it is given.
# Every suite builds the environment of its preview from os.environ, so one
# import of this module (all of them make it, directly or through another)
# is the whole switch. A test that is to find a file the language row wrote
# reads UI_LANG_USER_CONF from the environment, as test_settings_lang.py does.
LANG = os.environ.get("AIK_TEST_LANG", "")
if LANG not in ("", "zh", "en"):
    raise SystemExit(f"AIK_TEST_LANG={LANG!r}: en, zh, or not set")
if LANG:
    _private = tempfile.mkdtemp(prefix="aik-desktop-lang-")
    atexit.register(shutil.rmtree, _private, ignore_errors=True)
    os.environ.update({"OCC_LANG": LANG,
                       "UI_LANG_CONF": str(Path(_private, "no-system-lang.conf")),
                       "UI_LANG_USER_CONF": str(Path(_private, "no-user-lang.conf"))})

# The string files the English of the desktop is generated from
# (build/i18n/gen_desktop_lang.py): every *.tsv of build/i18n/strings, merged.
STRINGS = Path(__file__).resolve().parents[3] / "build" / "i18n" / "strings"
# A format of a count in a label: %zu, %d, %2$s, ...
COUNTED = re.compile(r"%(?!%)[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|j|z|t|L)?[diouxXeEfgGaAcspn]")
_words = None


def _unescape(text):
    """The escapes of the string files: backslash, quote, n, t and r after a
    backslash become the character; any other backslash and what follows it
    stay as they are."""
    out, at = [], 0
    while at < len(text):
        if text[at] == "\\" and at + 1 < len(text):
            out.append({"\\": "\\", '"': '"', "n": "\n", "t": "\t", "r": "\r"}.get(text[at + 1], text[at:at + 2]))
            at += 2
        else:
            out.append(text[at])
            at += 1
    return "".join(out)


def _load():
    """{a Chinese label: its English}, read from the string files: '#' starts a
    comment, the first row may be the header zh<TAB>en, a row is a label, a
    tab, its English, and whatever else the row carries (a plural form) which
    is not looked at here."""
    words = {}
    for path in sorted(STRINGS.glob("*.tsv")):
        with open(path, encoding="utf-8", newline="") as source:
            text = source.read()
        if "\r" in text:
            raise ValueError(f"{path}: a carriage return (the string files end their lines with LF)")
        header = True
        for number, line in enumerate(text.split("\n"), 1):
            if not line.strip() or line.startswith("#"):
                continue
            fields = line.split("\t", 2)
            if header:
                header = False
                if fields[:2] == ["zh", "en"]:
                    continue
            if len(fields) < 2 or not fields[0] or not fields[1]:
                raise ValueError(f"{path}:{number}: a label, a tab and its English expected: {line!r}")
            zh, en = _unescape(fields[0]), _unescape(fields[1])
            if words.setdefault(zh, en) != en:
                raise ValueError(f"{path}:{number}: {zh!r} has two English: {words[zh]!r} and {en!r}")
    return words


def tr(zh):
    """What the desktop draws for the Chinese label zh in the language of this
    run: its English from the string files with AIK_TEST_LANG=en, and zh itself
    in any other case. A label the files do not have is an error and not the
    Chinese: a test must not go looking for words the desktop does not draw.
    A label with a count in it (%zu, %d, ...) is refused as well: its English
    has a singular and a plural, and which one is drawn is not a test's to
    fix."""
    if LANG != "en":
        return zh
    global _words
    if _words is None:
        _words = _load()
    if COUNTED.search(zh):
        raise ValueError(f"{zh!r} counts: its English has more than one form")
    if zh not in _words:
        raise KeyError(f"{zh!r} is not in the string files under {STRINGS}")
    return _words[zh]


def words():
    """The string files as {a Chinese label: its English}, for the tests that
    ask whether a word is one the desktop has a file for."""
    global _words
    if _words is None:
        _words = _load()
    return _words



def read_until(process, output, target, start=0, timeout=8):
    wanted = target.encode("utf-8")
    end = time.monotonic() + timeout
    while True:
        found = output.find(wanted, start)
        if found >= 0:
            return found + len(wanted)
        ready, _, _ = select.select([process.stdout], [], [], max(0, end - time.monotonic()))
        if not ready:
            raise TimeoutError(f"Missing {target!r}\n{output.decode('utf-8', 'replace')}")
        chunk = os.read(process.stdout.fileno(), 8192)
        if not chunk:
            raise RuntimeError(f"Preview exited before {target!r}\n{output.decode('utf-8', 'replace')}")
        output.extend(chunk)


class Frame:
    """Pixels of one published frame, in frame coordinates."""

    def __init__(self, png):
        assert png.startswith(b"\x89PNG\r\n\x1a\n") and png[12:16] == b"IHDR"
        self.width, self.height = struct.unpack(">II", png[16:24])
        assert png[24] == 8 and png[25] == 2, "8-bit RGB only"
        idat = []
        position = 8
        while position < len(png):
            length, kind = struct.unpack(">I4s", png[position:position + 8])
            if kind == b"IDAT":
                idat.append(png[position + 8:position + 8 + length])
            position += 12 + length
        raw = zlib.decompress(b"".join(idat))
        stride = self.width * 3
        self.rows = []
        previous = bytearray(stride)
        at = 0
        for _ in range(self.height):
            kind = raw[at]
            at += 1
            line = bytearray(raw[at:at + stride])
            at += stride
            if kind == 1:  # Sub
                for i in range(3, stride):
                    line[i] = (line[i] + line[i - 3]) & 255
            elif kind == 2:  # Up
                for i in range(stride):
                    line[i] = (line[i] + previous[i]) & 255
            elif kind == 3:  # Average
                for i in range(stride):
                    left = line[i - 3] if i >= 3 else 0
                    line[i] = (line[i] + ((left + previous[i]) >> 1)) & 255
            elif kind == 4:  # Paeth
                for i in range(stride):
                    left = line[i - 3] if i >= 3 else 0
                    up = previous[i]
                    corner = previous[i - 3] if i >= 3 else 0
                    a, b, c = abs(up - corner), abs(left - corner), abs(left + up - 2 * corner)
                    line[i] = (line[i] + (left if a <= b and a <= c else up if b <= c else corner)) & 255
            self.rows.append(line)
            previous = line

    def crop(self, rect):
        """The pixels of x0 <= x < x1, y0 <= y < y1, as one comparable block."""
        x0, y0, x1, y1 = rect
        return b"".join(bytes(self.rows[y][x0 * 3:x1 * 3]) for y in range(y0, y1))

    def count(self, rect, color):
        """How many pixels of the rectangle have exactly this RGB colour."""
        x0, y0, x1, y1 = rect
        wanted = bytes(color)
        return sum(sum(1 for x in range(x0, x1) if row[x * 3:x * 3 + 3] == wanted)
                   for row in self.rows[y0:y1])

    def changed(self, other, rect=None):
        """Pixels that differ from another frame inside a rectangle: their
        count and, when there are any, the box they lie in."""
        x0, y0 = (0, 0) if rect is None else (rect[0], rect[1])
        x1, y1 = (self.width, self.height) if rect is None else (rect[2], rect[3])
        count = 0
        box = [x1, y1, x0 - 1, y0 - 1]
        for y in range(y0, y1):
            mine, theirs = self.rows[y], other.rows[y]
            if mine == theirs:
                continue
            for x in range(x0, x1):
                if mine[x * 3:x * 3 + 3] != theirs[x * 3:x * 3 + 3]:
                    count += 1
                    box[0], box[1] = min(box[0], x), min(box[1], y)
                    box[2], box[3] = max(box[2], x), max(box[3], y)
        return count, (tuple(box) if count else None)


class Desktop:
    """One preview process on a pseudo terminal, with its private bridge."""

    def __init__(self, args, env, endpoint, bridge_argv, screen):
        self.screen = screen
        self.output = bytearray()
        self.where = None	# the pointer's place, frame coordinates
        self.preview = self.bridge = None
        self.master, self.slave = os.openpty()
        self.terminal = None
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(8)
            try:
                self.preview = subprocess.Popen(args, stdin=self.slave, stdout=subprocess.PIPE,
                                                stderr=subprocess.PIPE, env=env)
                self.terminal = termios.tcgetattr(self.slave)
                peer, _ = listener.accept()
                with peer:
                    self.bridge = subprocess.Popen(bridge_argv, stdin=peer, stdout=subprocess.PIPE,
                                                   stderr=subprocess.PIPE, env=env)
            except (OSError, AssertionError):
                self.preview.poll()
                time.sleep(1)
                errors = self.preview.stderr.read(4000) if self.preview else b""
                self.close()
                raise RuntimeError(f"Preview status {self.preview.poll() if self.preview else None}: "
                                   f"{errors.decode('utf-8', 'replace')}")

    def wait(self, marker, start=0):
        """Position in the output just past the next occurrence of a line."""
        return read_until(self.preview, self.output, marker, start)

    def keys(self, payload, marker="Graphical frame ready."):
        """Write key bytes, wait for what they announce and for the preview to
        fall silent (a terminal may hand one write over in several parts).
        A frame can take longer than all that: one report written after the
        keys is answered only once everything before it is painted, so the
        frame read next is the keys' own, not the one a redraw still owed."""
        start = len(self.output)
        os.write(self.master, payload)
        if marker:
            self.wait(marker, start)
        self.quiet()
        typed = self.output[start:].decode("utf-8", "replace")
        self.fence()
        return typed

    def fence(self):
        """A report that moves nothing, at the place the pointer is at."""
        if self.where is None:
            with open(self.screen, "rb") as frame:
                width, height = struct.unpack(">II", frame.read(24)[16:24])
            self.where = (width // 2, height // 2)	# where the preview starts its pointer
        self.pointer(NO_BUTTON, *self.where)

    def quiet(self, seconds=0.15):
        while select.select([self.preview.stdout], [], [], seconds)[0]:
            chunk = os.read(self.preview.stdout.fileno(), 8192)
            if not chunk:
                raise RuntimeError(f"Preview exited\n{self.output.decode('utf-8', 'replace')}")
            self.output.extend(chunk)

    @staticmethod
    def report(button, x, y, press=True):
        """The bytes of one mouse report."""
        return b"\x1b[<%d;%d;%d%c" % (button, x + 1, y + 1, b"M" if press else b"m")

    def pointer(self, button, x, y, press=True):
        """One mouse report; returns the cursor shape it leaves the point with."""
        start = len(self.output)
        self.where = (x, y)
        os.write(self.master, self.report(button, x, y, press))
        return self.answer(start, x, y)

    def split(self, button, x, y, press=True, after=2, pause=0.2):
        """One mouse report in two pieces a while apart, as a terminal that
        writes a report in parts hands it over; the shape once it is whole."""
        report = self.report(button, x, y, press)
        start = len(self.output)
        os.write(self.master, report[:after])
        time.sleep(pause)
        os.write(self.master, report[after:])
        return self.answer(start, x, y)

    def answer(self, start, x, y):
        """Wait for the answer to a report and return the shape it names."""
        self.wait("Pointer %d,%d:" % (x, y), start)
        shapes = re.findall(rb"Pointer \d+,\d+: (\w+)\.", self.output[start:])
        return shapes[-1].decode()

    def move(self, x, y):
        return self.pointer(NO_BUTTON, x, y)

    def press(self, x, y):
        return self.pointer(LEFT, x, y)

    def release(self, x, y):
        return self.pointer(LEFT, x, y, press=False)

    def click(self, x, y):
        """Left press and release at one point; what the preview printed meanwhile."""
        start = len(self.output)
        self.press(x, y)
        self.release(x, y)
        self.quiet()
        return self.output[start:].decode("utf-8", "replace")

    def context(self, x, y):
        """Right press and release at one point: what it printed meanwhile."""
        start = len(self.output)
        self.pointer(RIGHT, x, y)
        self.pointer(RIGHT, x, y, press=False)
        self.quiet()
        return self.output[start:].decode("utf-8", "replace")

    def drag(self, x0, y0, x1, y1):
        """Left button down at one point, held over to another, released there."""
        start = len(self.output)
        self.press(x0, y0)
        self.pointer(LEFT | MOTION, x1, y1)
        self.release(x1, y1)
        self.quiet()
        return self.output[start:].decode("utf-8", "replace")

    def wheel(self, x, y, up=True):
        return self.pointer(WHEEL_UP if up else WHEEL_DOWN, x, y)

    def together(self, payload, answers=1):
        """Write one piece of terminal input, keys mixed with reports made by
        report(), as a terminal hands over what queued up while the preview was
        busy; what the preview printed meanwhile, once every report in it has
        its answer."""
        start = len(self.output)
        os.write(self.master, payload)
        at = start
        for _ in range(answers):
            at = self.wait("Pointer ", at)
        self.quiet()
        return self.output[start:].decode("utf-8", "replace")

    def frame(self):
        return Frame(self.screen.read_bytes())

    def quit(self):
        os.write(self.master, b"q")
        _, errors = self.preview.communicate(timeout=8)
        assert self.preview.returncode == 0 and not errors, (self.preview.returncode, errors)
        assert termios.tcgetattr(self.slave) == self.terminal
        _, errors = self.bridge.communicate(timeout=8)
        assert self.bridge.returncode == 0, (self.bridge.returncode, errors)
        self.close()

    def close(self):
        for child in (self.preview, self.bridge):
            if child and child.poll() is None:
                child.kill()
                child.communicate(timeout=4)
        for fd in (self.master, self.slave):
            if fd >= 0:
                os.close(fd)
        self.master = self.slave = -1
