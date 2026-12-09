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
"""
import os
import re
import select
import socket
import struct
import subprocess
import termios
import time
import zlib

LEFT, RIGHT, MOTION, WHEEL_UP, WHEEL_DOWN = 0, 2, 32, 64, 65
NO_BUTTON = 35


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
