# The desktop Makefile as each commit of the batch carries it. The Windows
# tree's file holds the hunks of the seat terminal settings, the Files
# window and the two appended test blocks; the levels cut and add:
#   A  up to the end of the Files window's test (the terminal settings and
#      the merge / replace / cancel move)
#   B  + the block of the text boxes' test
#   C  + the block of the dock tips' test (the Windows tree's file as it is)
#   D  + the broker-modifier test, in the aggregate target
#   E  + the language mechanism (binary, language test, aggregate)
# Every anchor must be found exactly once.
# usage: make_native_makefile.py <current Makefile, LF> <out> [level]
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


def cut(marker):
    """Keep what stands before the block that starts with the marker; the
    blank line that separated them goes too."""
    global s
    assert s.count(marker) == 1, (s.count(marker), marker[:60])
    s = s[:s.index(marker)]
    assert s.endswith("\n\n"), s[-40:]
    s = s[:-1]


if LEVEL == "A":
    cut("FILES_TEXT_TEST := $(BUILD_DIR)/test_files_text\n")
elif LEVEL == "B":
    cut("# The panels of the dock's tooltips")

if LEVEL == "E":
    # 1. The desktop binary carries the language mechanism.
    head = "$(BINARY): shell.c chat_process.c chat_process.h"
    rep(head, "$(BINARY): desktop_lang.c desktop_lang.h desktop_lang_tab.h "
               "../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h "
               "shell.c chat_process.c chat_process.h")
    rep("\t$(LDFLAGS) shell.c chat_process.c ime_process.c model_process.c",
        "\t$(LDFLAGS) desktop_lang.c ../../../user/shared/lang/ui_lang.c "
        "shell.c chat_process.c ime_process.c model_process.c")

    # 2. The language test, before the voice test.
    anchor = "$(VOICE_TEST): ../../../tests/desktop/native/test_voice_process.c"
    block = """# The language of the desktop: Chinese is the identity, English the generated
# table (build/i18n), and one switch for the desktop and the text console,
# kept in the user's file. The table in order (binary search needs it), every
# key hit in English and returned as itself in Chinese, the printf specifiers
# alike on both sides, the switch and its writing.
DESKTOP_LANG_TEST := $(BUILD_DIR)/test_desktop_lang

$(DESKTOP_LANG_TEST): ../../../tests/desktop/native/test_desktop_lang.c desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../tests/desktop/native/test_desktop_lang.c desktop_lang.c ../../../user/shared/lang/ui_lang.c $(LDLIBS) -o "$@"

.PHONY: test-desktop-lang
test-desktop-lang: $(DESKTOP_LANG_TEST)
	"$(abspath $(DESKTOP_LANG_TEST))"

"""
    rep(anchor, block + anchor)

if LEVEL in "DE":
    # 3. The broker's modifier stamps, before the voice test like the
    #    language test. It has to stand before the aggregate "test" rule:
    #    make expands a prerequisite list when it reads the rule, so a
    #    variable defined further down expands to nothing there and the
    #    program is never built (the gate run in its committed form found
    #    exactly that).
    anchor = "$(VOICE_TEST): ../../../tests/desktop/native/test_voice_process.c"
    block = """# The modifiers of a click on the seat: the root proxy stamps every batch
# that presses a button or turns the wheel with the keys held at that moment,
# after a handshake; the desktop latches them at the press. Over a socketpair
# against the real reader: the stamps, the latch, unknown bits and shapes, and
# a proxy that never stamps (the clicks stay as they were).
BROKER_MODIFIERS_TEST := $(BUILD_DIR)/test_broker_modifiers

$(BROKER_MODIFIERS_TEST): ../../../tests/desktop/native/test_broker_modifiers.c fb_seat.c fb_seat.h seat_display_protocol.h surface.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) \\
		../../../tests/desktop/native/test_broker_modifiers.c $(LDLIBS) -lm -o "$@"

.PHONY: test-broker-modifiers
test-broker-modifiers: $(BROKER_MODIFIERS_TEST)
	"$(abspath $(BROKER_MODIFIERS_TEST))"

"""
    rep(anchor, block + anchor)

    # 4. The aggregate target runs what exists at this level; the language
    #    test runs first.
    names = ["VOICE_TEST"] + (["DESKTOP_LANG_TEST"] if LEVEL == "E" else []) + ["BROKER_MODIFIERS_TEST"]
    runs = (["DESKTOP_LANG_TEST"] if LEVEL == "E" else []) + ["VOICE_TEST", "BROKER_MODIFIERS_TEST"]
    old = ".PHONY: test\ntest: $(BINARY) $(VOICE_TEST)\n\t\"$(abspath $(VOICE_TEST))\"\n"
    new = ".PHONY: test\ntest: $(BINARY) " + " ".join("$(%s)" % n for n in names) + "\n"
    new += "".join("\t\"$(abspath $(%s))\"\n" % n for n in runs)
    rep(old, new)

    # Every variable the aggregate names in its prerequisite list must be
    # defined above it (prerequisites are expanded when the rule is read).
    aggregate = s.index(".PHONY: test\ntest: $(BINARY)")
    for name in names:
        assert s.index(name + " := $(BUILD_DIR)/") < aggregate, name
        assert s.count(name + " := ") == 1, name

io.open(sys.argv[2], "w", encoding="utf-8", newline="").write(s)
print("level %s: written %d lines" % (LEVEL, s.count("\n")))
