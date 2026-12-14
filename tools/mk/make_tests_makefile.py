# tests/Makefile as each commit of the batch carries it. The Windows tree's
# file is level A (it carries the two targets the Files window work added to
# the desktop gate). The levels add to the desktop gate:
#   B  + test-files-text (the text boxes of the Files window)
#   C  + test-dock-tip (the dock's tooltips)
#   D  as C
#   E  + the language mechanism: its test first, the check script's own test,
#      the table check and the mechanical checks; the console gate gets the
#      shared module's unit test, the administrator command and the greeter
#      (the mechanism changed the greeter and shipped the test, but no gate
#      ran it).
# Every anchor must be found exactly once.
# usage: make_tests_makefile.py <current Makefile, LF> <out> [level]
import io
import sys

LEVEL = sys.argv[3] if len(sys.argv) > 3 else "E"
assert LEVEL in "ABCDE"
s = io.open(sys.argv[1], encoding="utf-8", newline="").read()
assert "\r" not in s


def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old[:80])
    s = s.replace(old, new)


gate = ('\t$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" -j1 ')
base = ('test test-chat test-ime test-component test-model-setup test-canvas test-canvas-draft '
        'test-apps test-file-ops test-wire test-ime-fields test-ime-recovery test-files-ui '
        'test-wallpaper-pick test-wallpaper-cache test-prepare-input test-files-ime')

if LEVEL in "BCDE":
    tail = {'B': ' test-files-text', 'C': ' test-files-text test-dock-tip',
            'D': ' test-files-text test-dock-tip', 'E': ' test-files-text test-dock-tip'}[LEVEL]
    rep(gate + base + '\n', gate + base + tail + '\n')

if LEVEL == "E":
    rep('\t$(MAKE) -C "$(ROOT)/user/console/session" -j1 test\n\n# BE-1',
        '\t$(MAKE) -C "$(ROOT)/user/console/session" -j1 test\n'
        '# P0: shared UI-language switch unit test (own Makefile, in-tree\n'
        '# build; its test binary is covered by /user/**/tests/test_* in\n'
        '# .gitignore) + the aikctl lang get|set round-trip.\n'
        '\t$(MAKE) -C "$(ROOT)/user/shared/lang" -j1 test\n'
        '\tbash "$(ROOT)/user/services/aikctl/tests/test_lang.sh"\n'
        '# The greeter shows the language of the system file; its binary is\n'
        '# tracked, so the test needs no build.\n'
        '\tpython3 "$(ROOT)/tests/console/test_aik_greeter.py"\n'
        '\n# BE-1')
    rep(gate + base + ' test-files-text test-dock-tip\n',
        gate + 'test-desktop-lang ' + base + ' test-files-text test-dock-tip\n'
        # The check script is the gate of the wrapping work: it is tested
        # first (it once reported no wrapped key at all).
        '\tpython3 "$(ROOT)/build/i18n/test_i18n_check_desktop.py"\n'
        '\tpython3 "$(ROOT)/build/i18n/gen_desktop_lang.py" --check\n'
        '\tpython3 "$(ROOT)/build/i18n/i18n_check_desktop.py"\n')

io.open(sys.argv[2], "w", encoding="utf-8", newline="").write(s)
print("level %s: written %d lines" % (LEVEL, s.count("\n")))
