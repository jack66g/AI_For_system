#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Host-only tests for the B7-2 framebuffer login greeter.

Covers the gate-file parser, .last prefill, the exact PTY key sequences typed
into tui_gate (LOGIN and SETUP), the success marker check, the 4s failure
kill, and the cooldown re-submit that lets the gate clear its own file
counter.  It never touches /dev/fb0, /run, /etc or a real occ.
"""

import importlib.machinery
import importlib.util
import os
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import time

from contextlib import contextmanager

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
GREETER = REPO / "user/console/greeter/aik-greeter"

checks = 0
fails = 0


def load_greeter():
    loader = importlib.machinery.SourceFileLoader("aik_greeter", str(GREETER))
    spec = importlib.util.spec_from_loader("aik_greeter", loader)
    module = importlib.util.module_from_spec(spec)
    loader.exec_module(module)
    return module


greeter = load_greeter()


def check(condition, label):
    global checks, fails
    checks += 1
    if condition:
        print("PASS " + label)
    else:
        fails += 1
        print("FAIL " + label)


def need(condition, label):
    check(condition, label)
    if not condition:
        raise RuntimeError(label)


@contextmanager
def env(**values):
    saved = {key: os.environ.get(key) for key in values}
    try:
        for key, value in values.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = str(value)
        yield
    finally:
        for key, value in saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


def write(path, text):
    path.write_text(text, encoding="utf-8")
    return path


def fake_occ(base):
    script = base / "fake-occ"
    script.write_text(
        "#!/usr/bin/python3\n"
        "import os, sys, time, tty\n"
        "tty.setraw(0)\n"
        "sys.stdout.buffer.write(b'READY\\n')\n"
        "sys.stdout.buffer.flush()\n"
        "def readn(n):\n"
        "    data = b''\n"
        "    while len(data) < n:\n"
        "        chunk = sys.stdin.buffer.read(n - len(data))\n"
        "        if not chunk:\n"
        "            break\n"
        "        data += chunk\n"
        "    return data\n"
        "data = readn(int(os.environ.get('FAKE_READ', '0')))\n"
        "second = os.environ.get('FAKE_READ2')\n"
        "if second:\n"
        "    data += readn(int(second))\n"
        "capture = os.environ.get('FAKE_CAPTURE')\n"
        "if capture:\n"
        "    open(capture, 'wb').write(data)\n"
        "delay = os.environ.get('FAKE_SLEEP')\n"
        "if delay:\n"
        "    time.sleep(float(delay))\n"
        "marker = os.environ.get('FAKE_MARKER')\n"
        "if marker:\n"
        "    open(marker, 'w').write(os.environ.get('FAKE_MARKER_TEXT', '2 0 admin\\n'))\n"
        "sys.exit(int(os.environ.get('FAKE_RC', '0')))\n",
        encoding="utf-8")
    script.chmod(0o755)
    return script


def test_parser_and_paths(base):
    missing = base / "no-gate"
    empty = write(base / "empty-gate", "")
    admin = write(base / "admin-gate", "admin:$6$salt$hash:1700000000\n")
    other = write(base / "other-gate", "alice:$6$salt$hash:1700000000:2\n")
    with env(AIK_CONSOLE_GATE=str(missing)):
        need(greeter.gate_mode() == "setup", "missing gate file selects SETUP")
        need(greeter.gate_fails("admin") == 0, "missing gate file has no failure count")
    with env(AIK_CONSOLE_GATE=str(empty)):
        need(greeter.gate_mode() == "setup", "empty gate file selects SETUP")
    with env(AIK_CONSOLE_GATE=str(admin)):
        need(greeter.gate_mode() == "login", "admin entry selects LOGIN")
        need(greeter.gate_fails("admin") == 0, "three-segment entry fails=0")
    with env(AIK_CONSOLE_GATE=str(other)):
        need(greeter.gate_mode() == "setup", "no admin entry selects SETUP")
        need(greeter.gate_fails("alice") == 2, "fourth segment is the failure count")
    with env(AIK_CONSOLE_GATE=str(write(base / "bad-gate",
                                        "admin:$6$h:1:not-a-number\n"))):
        need(greeter.gate_entries(open(str(base / "bad-gate"), encoding="utf-8").read()) == {},
             "malformed fourth segment is ignored")
    if os.geteuid() != 0:
        denied = write(base / "denied-gate", "admin:$6$h:1\n")
        denied.chmod(0)
        with env(AIK_CONSOLE_GATE=str(denied)):
            need(greeter.gate_mode() == "login",
                 "unreadable gate file never steers to SETUP")

    first = write(base / "last-good", "alice\n")
    with env(AIK_CONSOLE_GATE_LAST=str(first)):
        need(greeter.prefill_user() == "alice", "valid .last prefill is kept")
    for content in ("", "bad name\n", "a" * 40 + "\n", "x:y\n"):
        path = write(base / "last-bad", content)
        with env(AIK_CONSOLE_GATE_LAST=str(path)):
            need(greeter.prefill_user() == "admin",
                 "bad .last %r falls back to admin" % content[:8])

    with env(AIK_CONSOLE_SEAT="vga", AIK_GREETER_TEST=None):
        need(greeter.marker_path() == "/run/aik-console-gate.vga",
             "production marker path is /run/aik-console-gate.vga")
    with env(AIK_CONSOLE_SEAT="../x", AIK_GREETER_TEST=None):
        need(greeter.marker_path() == "/run/aik-console-gate.serial",
             "bad seat falls back to serial")
    with env(AIK_GREETER_TEST="1", AIK_GREETER_TEST_MARKER=str(base / "marker")):
        need(greeter.marker_path() == str(base / "marker"),
             "explicit test hook overrides the marker path")


def test_key_sequences():
    need(greeter.login_keys("admin", "admin", "secret") == b"secret\r",
         "unchanged username skips the user field")
    need(greeter.login_keys("admin", "alice", "secret") ==
         b"\t" + b"\x7f" * 5 + b"alice\tsecret\r",
         "changed username Tab, erases and retypes")
    need(greeter.login_keys("alice", "al", "secret") ==
         b"\t" + b"\x7f" * 5 + b"al\tsecret\r",
         "shortened username erases the old value")
    need(greeter.setup_keys("abcdef", "abcdef") == b"abcdef\rabcdef\r",
         "SETUP types password, Enter, confirm, Enter")
    need(greeter.occ_from_args(["--", "/usr/local/bin/occ"]) == "/usr/local/bin/occ",
         "occ path is taken after --")
    need(greeter.occ_from_args(["--"]) is None, "missing occ path is rejected")


def test_marker(base):
    marker = write(base / "marker-ok", "2 0 admin\n")
    need(greeter.read_marker_user(str(marker)) == "admin", "success marker parses")
    need(marker.exists(), "marker read does not delete the gate result")
    for text in ("2 1 admin\n", "3 0 admin\n", "2 0 bad/name\n", "", "2 0 -\n",
                 "2 0 admin\n2 0 alice\n"):
        path = write(base / "marker-bad", text)
        need(greeter.read_marker_user(str(path)) is None,
             "bad marker %r is rejected" % text[:10])


def test_fonts():
    need(len(greeter.FONT8) == 95 * 16, "8x16 ASCII font has 95 glyphs")
    need(all(len(data) == 32 for data in greeter.CJK.values()),
         "every CJK glyph is 16x16")
    strings = [
        greeter.LOGIN_TEXT, greeter.SETUP_TEXT, "登录", "初始化", "用户名", "密码",
        "设置密码", "确认密码", "尝试过多，冷却 10 秒…", "请输入用户名", "请输入密码",
        "正在登录…", "登录成功", "登录失败", "登录失败（第 3 次）", "创建成功",
        "正在创建…", "创建失败，请重试", "密码至少 6 位", "两次不一致，请重新设置",
        "Tab 切换  Enter 登录  Esc 退出", "Tab 切换  Enter 提交  Esc 退出",
    ]
    missing = sorted({char for text in strings for char in text
                      if not (32 <= ord(char) < 127) and char not in greeter.CJK})
    need(not missing, "every on-card character has a glyph: %r" % missing)


def test_lang():
    """P0 desktop multi-language: system lang.conf -> en card strings.

    zh stays the byte-identical default; en values must be pure ASCII so
    the embedded 8x16 font can draw them without new glyphs.
    """
    card_keys = [
        greeter.LOGIN_TEXT, greeter.SETUP_TEXT, "登录", "初始化", "用户名",
        "密码", "设置密码", "确认密码",
        "Tab 切换  Enter 登录  Esc 退出", "Tab 切换  Enter 提交  Esc 退出",
        "请输入用户名", "请输入密码", "尝试过多，冷却 10 秒…", "正在登录…",
        "登录成功", "登录失败", "登录失败（第 %d 次）", "密码至少 6 位",
        "两次不一致，请重新设置", "正在创建…", "创建成功", "请登录",
        "创建失败，请重试",
    ]
    missing_keys = [k for k in card_keys if k not in greeter.LANG_EN]
    need(not missing_keys, "every on-card zh key has an en row: %r"
        % missing_keys)
    non_ascii = {v for v in greeter.LANG_EN.values()
                 if not all(32 <= ord(c) < 127 for c in v)}
    need(not non_ascii, "every en value is ASCII (8x16 font covers it): %r"
        % non_ascii)

    with env(UI_LANG_CONF=None):
        greeter._lang_cache.clear()  # P0r3: reset the process cache
        need(greeter.system_lang() == "zh", "missing system file -> zh")
        need(greeter.tr("登录") == "登录", "zh tier: tr is identity")
        need(greeter.tr(greeter.LOGIN_TEXT) == greeter.LOGIN_TEXT,
             "zh tier: banner identity")
    with tempfile.TemporaryDirectory() as tmp:
        greeter._lang_cache.clear()  # P0r3: reset the process cache
        conf = Path(tmp) / "lang.conf"
        with env(UI_LANG_CONF=str(conf)):
            need(greeter.system_lang() == "zh", "missing file -> zh")

            write(conf, "# comment\n\nlang = en\nunknown = x\n")
            need(greeter.system_lang() == "en",
                 "lang.conf en (comments/unknown keys tolerated)")
            need(greeter.tr("登录") == "Login", "en tier: table hit")
            need(greeter.tr(greeter.LOGIN_TEXT) == "AIKernel Login",
                 "en tier: banner")
            need(greeter.tr("登录失败（第 %d 次）") % 3 ==
                 "Login failed (attempt 3)", "en tier: printf parity")
            need(greeter.tr("不在表里的中文") == "不在表里的中文",
                 "en tier: missing key falls back zh")

            greeter._lang_cache.clear()  # P0r3
            write(conf, "lang = fr\n")
            need(greeter.system_lang() == "zh", "illegal value -> zh")

            greeter._lang_cache.clear()  # P0r3
            write(conf, "lang = EN\n")
            need(greeter.system_lang() == "en", "case-insensitive en")

            greeter._lang_cache.clear()  # P0r3
            os.unlink(conf)
            need(greeter.system_lang() == "zh", "file gone again -> zh")


def test_en_widths():
    """P0r3 finding 11: every English string fits the login card.

    1024x768 is the worst case in scope: scale 3, card
    min(xres - 16*scale, 900), pad 28*scale, so the inner width the
    draw code can use is width - 2*28*scale = 732 px.  text_width
    counts CJK as 16 px and everything else as 8 px per scale unit.
    The limit is the card's own width, 900 px (37 characters at scale
    3), as the p5c ruling A-8 set it: the key hint at the bottom of
    the card is drawn alone and centred on the whole card, and inside
    732 px it had to say "Tab move" for a switch that is not a move.
    The ASCII box banners must fit the 42-column fallback box."""
    scale, width, _h, _x, _y = greeter.card_geometry(FakeFB(1024, 768))
    need(width == 900, "the card is 900 px wide at 1024x768 (got %d)"
         % width)
    for zh, en in sorted(greeter.LANG_EN.items()):
        samples = [en]
        if "%d" in en:
            samples.append(en.replace("%d", "99"))
        for text in samples:
            w = greeter.text_width(text, scale)
            need(w <= width,
                 "en %r fits the card width at 1024x768"
                 " (%d <= %d px)" % (text, w, width))
    for zh in (greeter.LOGIN_TEXT, greeter.SETUP_TEXT):
        en = greeter.LANG_EN[zh]
        need(len(en) <= greeter.BOX_LINE,
             "ASCII box banner %r fits the %d-column box"
             % (en, greeter.BOX_LINE))


class FakeFB(object):
    def __init__(self, xres, yres):
        self.xres = xres
        self.yres = yres
        self.filled = 0

    def color(self, red, green, blue):
        return (red << 16) | (green << 8) | blue

    def clear(self, color):
        self.filled += 1

    def fill_rect(self, x, y, width, height, color):
        if width < 0 or height < 0:
            raise AssertionError("fill_rect got a negative size")
        self.filled += 1

    def blit(self, x, y, rows, width, height, scale, color, clip=None):
        if len(rows) < (height if width == 8 else height * 2):
            raise AssertionError("blit glyph is missing rows")


def test_draw():
    for xres, yres in ((640, 480), (1024, 768), (1920, 1080), (320, 240)):
        fb = FakeFB(xres, yres)
        greeter.draw_login(fb, "admin", bytearray(b"secret"), "password", "")
        greeter.draw_login(fb, "a" * 31, bytearray(b"x" * 63), "user",
                           "登录失败（第 3 次）")
        greeter.draw_setup(fb, bytearray(b"abcdef"), bytearray(b"abcdef"),
                           "password", "")
        greeter.draw_setup(fb, bytearray(b"x" * 63), bytearray(b"y" * 63),
                           "confirm", "尝试过多，冷却 10 秒…")
        need(fb.filled > 0, "drawing at %dx%d painted something" % (xres, yres))


def test_pty_login(base, occ):
    marker = base / "login-marker"
    capture = base / "login-capture"
    keys = b"secret\r"
    with env(FAKE_READ=str(len(keys)), FAKE_CAPTURE=str(capture),
             FAKE_MARKER=str(marker), FAKE_MARKER_TEXT="2 0 admin\n",
             FAKE_RC="0", AIK_GREETER_TEST=None):
        result = greeter.run_gate(occ, [(0.01, keys)], "admin", str(marker),
                                  wait=1.0)
    need(result.success and not result.timed_out,
         "PTY LOGIN succeeds on exit 0 plus the admin marker")
    need(capture.read_bytes() == keys, "PTY LOGIN typed the exact key sequence")


def test_pty_login_changed_user(base, occ):
    gate = write(base / "gate-login", "admin:$6$salt$hash:1700000000\n")
    last = write(base / "last-login", "admin\n")
    marker = base / "login2-marker"
    capture = base / "login2-capture"
    keys = greeter.login_keys("admin", "alice", "pw")
    with env(AIK_CONSOLE_GATE=str(gate), AIK_CONSOLE_GATE_LAST=str(last),
             AIK_CONSOLE_SEAT="vga", AIK_GREETER_TEST=None,
             FAKE_READ=str(len(keys)), FAKE_CAPTURE=str(capture),
             FAKE_MARKER=str(marker), FAKE_MARKER_TEXT="2 0 alice\n",
             FAKE_RC="0"):
        result = greeter.run_login(occ, str(marker), "admin", "alice", "pw")
    need(result.success, "run_login accepts the gate's alice marker")
    need(capture.read_bytes() == keys,
         "run_login typed Tab, erased admin and typed alice")


def test_pty_setup(base, occ):
    marker = base / "setup-marker"
    capture = base / "setup-capture"
    first = b"abcdef\r"
    second = b"abcdef\r"
    with env(FAKE_READ=str(len(first)), FAKE_READ2=str(len(second)),
             FAKE_CAPTURE=str(capture), FAKE_MARKER=str(marker),
             FAKE_MARKER_TEXT="2 0 admin\n", FAKE_RC="0",
             AIK_GREETER_TEST=None):
        result = greeter.run_setup(occ, str(marker), "abcdef", "abcdef")
    need(result.success, "SETUP succeeds on the admin marker")
    need(capture.read_bytes() == first + second,
         "SETUP typed password and confirm as two stages")


def test_pty_failure(base, occ):
    marker = base / "fail-marker"
    keys = b"wrong\r"
    with env(FAKE_READ=str(len(keys)), FAKE_MARKER=str(marker),
             FAKE_MARKER_TEXT="2 1 -\n", FAKE_RC="1", AIK_GREETER_TEST=None):
        result = greeter.run_gate(occ, [(0.01, keys)], "admin", str(marker),
                                  wait=1.0)
    need(not result.success and result.exit_code == 1,
         "failure exit code never counts as success")
    need(result.marker_user is None, "failure marker is rejected")


def test_pty_timeout(base, occ):
    marker = base / "timeout-marker"
    keys = b"secret\r"
    started = time.monotonic()
    with env(FAKE_READ=str(len(keys)), FAKE_SLEEP="10", FAKE_MARKER=str(marker),
             FAKE_MARKER_TEXT="2 0 admin\n", FAKE_RC="0", AIK_GREETER_TEST=None):
        result = greeter.run_gate(occ, [(0.01, keys)], "admin", str(marker),
                                  wait=0.4)
    elapsed = time.monotonic() - started
    need(not result.success and result.timed_out,
         "a gate that never exits is killed and fails")
    need(elapsed < 3.0, "timeout kill finishes promptly (%.2fs)" % elapsed)


def test_pty_cooldown(base, occ):
    gate = write(base / "gate-cooldown", "admin:$6$salt$hash:1700000000:3\n")
    marker = base / "cooldown-marker"
    capture = base / "cooldown-capture"
    keys = b"secret\r"
    with env(AIK_CONSOLE_GATE=str(gate), AIK_CONSOLE_SEAT="vga",
             AIK_GREETER_TEST="1", AIK_GREETER_TEST_COOLDOWN="0.2",
             AIK_GREETER_TEST_WAIT="1.0",
             FAKE_READ=str(len(keys)), FAKE_READ2=str(len(keys)),
             FAKE_CAPTURE=str(capture), FAKE_MARKER=str(marker),
             FAKE_MARKER_TEXT="2 0 admin\n", FAKE_RC="0"):
        result = greeter.run_login(occ, str(marker), "admin", "admin", "secret")
    need(result.success, "cooldown re-submit lets the gate clear and accept")
    need(capture.read_bytes() == keys + keys,
         "cooldown path types the same password again after the wait")
    need(result.fails_before == 3, "cooldown path reads fails=3 from the gate file")


def main():
    os.umask(0o022)
    with tempfile.TemporaryDirectory(prefix="aik-greeter-") as name:
        base = Path(name).resolve()
        occ = fake_occ(base)
        test_parser_and_paths(base)
        test_key_sequences()
        test_marker(base)
        test_fonts()
        test_lang()
        test_en_widths()
        test_draw()
        test_pty_login(base, occ)
        test_pty_login_changed_user(base, occ)
        test_pty_setup(base, occ)
        test_pty_failure(base, occ)
        test_pty_timeout(base, occ)
        test_pty_cooldown(base, occ)


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        fails += 1
        print("ABORT " + str(error))
    print("test_aik_greeter: %d checks, %s"
          % (checks, "FAIL" if fails else "all pass"))
    sys.exit(1 if fails else 0)
