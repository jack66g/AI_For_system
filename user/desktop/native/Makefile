# Opt-in B-route framebuffer canvas preview. The regular desktop and
# the release build do not use this target.
CC ?= cc
CPPFLAGS += -I. -I../../../user/shared/include -I../../ai-runtime/observation -I../../../user/ai-runtime/occ -I../../../third_party/sqlite3
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Werror
DISPLAY_CFLAGS ?= $(shell pkg-config --cflags freetype2 libpng)
DISPLAY_LIBS ?= $(shell pkg-config --libs freetype2 libpng)

ifndef BUILD_DIR
$(error Specify BUILD_DIR outside the source tree)
endif

BINARY := $(BUILD_DIR)/aik-desktop-graphics
CLIENT := ../../ai-runtime/observation/watch.c ../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c
CANVAS := canvas_layout.c canvas_store.c canvas_ui.c file_browser.c files_ui.c files_ui_text.c app_catalog.c wallpaper.c wallpaper_pick.c wallpaper_pick_jpeg.c ../../../user/ai-runtime/occ/occ_tools/sha256.c
ARTWORK := wallpaper_assets.S wallpapers/fjord.png wallpapers/basalt.png edge-companion.png
# Original dock icons from assets/refresh-2026-12, embedded in the binary. The
# assembly is generated so that every icon keeps its symbol pair even when its
# file is absent: the empty range then makes the shell draw its vector glyph.
ICON_ROOT := assets/refresh-2026-12
APP_ICONS := files settings terminal ai-workspace workspaces pictures
STATUS_ICONS := launcher keyboard network volume notifications send microphone
ICON_ASSEMBLY := $(BUILD_DIR)/dock_assets.S
CANVAS_HEADERS := canvas_layout.h canvas_store.h canvas_ui.h file_browser.h files_ui.h files_ui_text.h app_catalog.h wallpaper.h wallpaper_pick.h wallpaper_pick_jpeg.h ../../../user/ai-runtime/occ/occ_tools/sha256.h ../../../user/ai-runtime/occ/occ_utf8.h
SQLITE := ../../shared/storage/libsqlite3.a
HEADERS := ../../ai-runtime/observation/observer.h ../../ai-runtime/observation/wire.h ../../../user/shared/include/store/store_json.h

.PHONY: all
all: $(BINARY)

$(BINARY): desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h shell.c chat_process.c chat_process.h ime_process.c ime_process.h model_process.c model_process.h voice_process.c voice_process.h x11_process.c x11_process.h x11_wire.h ../../../user/shared/include/desktop/occ_setup.h ../../../user/shared/include/desktop/ime_protocol.h ../../../user/shared/include/desktop/component_lease.h ../../../user/shared/include/desktop/occ_chat.h workspace.c workspace.h notice_drawer.c notice_drawer.h surface.c surface.h fb_seat.c fb_seat.h tty_raw.c tty_raw.h $(CLIENT) $(HEADERS) $(CANVAS) $(CANVAS_HEADERS) $(ARTWORK) $(ICON_ASSEMBLY) $(SQLITE)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) -DAIK_DESKTOP_GRAPHICS \
		$(LDFLAGS) desktop_lang.c ../../../user/shared/lang/ui_lang.c shell.c chat_process.c ime_process.c model_process.c voice_process.c x11_process.c workspace.c notice_drawer.c surface.c fb_seat.c tty_raw.c $(CANVAS) wallpaper_assets.S $(ICON_ASSEMBLY) $(CLIENT) $(SQLITE) $(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm -o "$@"

$(ICON_ASSEMBLY): Makefile $(wildcard $(ICON_ROOT)/apps/*.png) $(wildcard $(ICON_ROOT)/status/*.png)
	@mkdir -p "$(BUILD_DIR)"
	@{ \
		echo '.section .rodata'; \
		emit() { \
			symbol=aik_icon_$$(basename "$$1" .png | tr -c '[:alnum:]\n' '_'); \
			echo ".globl $${symbol}_png, $${symbol}_png_end"; \
			echo ".hidden $${symbol}_png, $${symbol}_png_end"; \
			echo "$${symbol}_png:"; \
			if [ -f "$(ICON_ROOT)/$$1" ]; then printf '\t.incbin "$(ICON_ROOT)/%s"\n' "$$1"; fi; \
			echo "$${symbol}_png_end:"; \
		}; \
		for icon in $(APP_ICONS); do emit "apps/$$icon.png"; done; \
		for icon in $(STATUS_ICONS); do emit "status/$$icon.png"; done; \
		echo '.section .note.GNU-stack, "", %progbits'; \
	} > "$@"

X11_CFLAGS ?=
X11_LIBS ?= -lX11 -lXtst

.PHONY: x11
x11: $(BUILD_DIR)/aik-x11-compat

X11_CATALOG := app_catalog.c canvas_layout.c ../../shared/storage/store_json.c

$(BUILD_DIR)/aik-x11-compat: x11_worker.c x11_wire.h $(X11_CATALOG) app_catalog.h canvas_layout.h ../../../user/ai-runtime/occ/occ_utf8.h ../../../user/shared/include/store/store_json.h ../../../user/shared/include/desktop/component_lease.h desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(X11_CFLAGS) $(CFLAGS) $(LDFLAGS) \
		x11_worker.c $(X11_CATALOG) $(X11_LIBS) $(DISPLAY_LIBS) -ldl desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

XVFB ?= /usr/bin/Xvfb
.PHONY: test-x11
test-x11: $(BINARY) x11
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all "$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		python3 ../../../build/desktop_component_pkg.py "$$stage/base.tar.gz" --build-dir "$(BUILD_DIR)" --occ "$(OCC)" --ime "$(IME)"; \
		python3 ../../../build/desktop_component_pkg.py "$$stage/x11.tar.gz" --x11 --build-dir "$(BUILD_DIR)" --occ "$(OCC)"; \
		python3 ../../../../tests/desktop/native/test_x11.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(BUILD_DIR)/aik-x11-compat" "$(XVFB)" \
			"$(OCC)" "$$stage/base.tar.gz" "$$stage/x11.tar.gz"

$(SQLITE): ../../../third_party/sqlite3/sqlite3.c ../../../third_party/sqlite3/sqlite3.h
	$(MAKE) -C ../../shared/storage libsqlite3.a

FONT ?= /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
FONT_FACE ?= 2

VOICE_TEST := $(BUILD_DIR)/test_voice_process

# The language of the desktop: Chinese is the identity, English the generated
# table (build/i18n), and one switch for the desktop and the text console,
# kept in the user's file. The table in order (binary search needs it), every
# key hit in English and returned as itself in Chinese, the printf specifiers
# alike on both sides, the switch and its writing.
DESKTOP_LANG_TEST := $(BUILD_DIR)/test_desktop_lang

$(DESKTOP_LANG_TEST): ../../../../tests/desktop/native/test_desktop_lang.c desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_desktop_lang.c desktop_lang.c ../../../user/shared/lang/ui_lang.c $(LDLIBS) -o "$@"

.PHONY: test-desktop-lang
test-desktop-lang: $(DESKTOP_LANG_TEST)
	"$(abspath $(DESKTOP_LANG_TEST))"

# The Settings language row: the switch flips zh/en at once, remembers it in
# the user's file when it can, and when it cannot keeps the reason on the
# row's status line in the language the switch went to. The unit test drives
# the row's action over an isolated user file (as test-desktop-lang does);
# the frame test then drives the row itself in the preview, a click on the
# English option and the row's L key, marker-checked on the frame.
SETTINGS_LANG_TEST := $(BUILD_DIR)/test_settings_lang

$(SETTINGS_LANG_TEST): ../../../../tests/desktop/native/test_settings_lang.c workspace.c workspace.h desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h shell.c chat_process.c chat_process.h ime_process.c ime_process.h model_process.c model_process.h voice_process.c voice_process.h x11_process.c x11_process.h notice_drawer.c notice_drawer.h surface.c surface.h fb_seat.c fb_seat.h tty_raw.c tty_raw.h ../../ai-runtime/observation/wire.c ../../ai-runtime/observation/wire.h ../../shared/storage/store_json.c $(HEADERS) $(CANVAS) $(CANVAS_HEADERS) $(ARTWORK) $(ICON_ASSEMBLY) $(SQLITE)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) \
		../../../../tests/desktop/native/test_settings_lang.c desktop_lang.c \
		../../../user/shared/lang/ui_lang.c chat_process.c ime_process.c \
		model_process.c voice_process.c x11_process.c workspace.c notice_drawer.c \
		surface.c fb_seat.c tty_raw.c $(CANVAS) wallpaper_assets.S $(ICON_ASSEMBLY) \
		../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c \
		$(SQLITE) $(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm -o "$@"

.PHONY: test-settings-lang
test-settings-lang: $(SETTINGS_LANG_TEST) $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	"$(abspath $(SETTINGS_LANG_TEST))"
	python3 ../../../../tests/desktop/native/test_settings_lang.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

# Words a page keeps from before a language switch follow it: the Sound page's
# reason for having no voice (fixed when the process starts, kept as its key),
# the wallpaper name of Settings > Appearance (a stored name, through the
# display lookup) and the placeholder name of a session without a title are
# drawn from what they are kept as, so a desktop switched to the other
# language while it runs draws the rows a desktop started in that language
# draws. The unit test draws the pages with the real face at the preview's
# ratio and at the 1024x768 of the candidate machine, in one process per
# starting language; the second holds its rows against the first one's. The
# user conf and the canvas store are made under a private short directory.
LANG_FOLLOW_TEST := $(BUILD_DIR)/test_lang_follow

$(LANG_FOLLOW_TEST): ../../../../tests/desktop/native/test_lang_follow.c workspace.c workspace.h desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h shell.c chat_process.c chat_process.h ime_process.c ime_process.h model_process.c model_process.h voice_process.c voice_process.h x11_process.c x11_process.h notice_drawer.c notice_drawer.h surface.c surface.h fb_seat.c fb_seat.h tty_raw.c tty_raw.h ../../ai-runtime/observation/wire.c ../../ai-runtime/observation/wire.h ../../shared/storage/store_json.c $(HEADERS) $(CANVAS) $(CANVAS_HEADERS) $(ARTWORK) $(ICON_ASSEMBLY) $(SQLITE)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) \
		../../../../tests/desktop/native/test_lang_follow.c desktop_lang.c \
		../../../user/shared/lang/ui_lang.c chat_process.c ime_process.c \
		model_process.c voice_process.c x11_process.c workspace.c notice_drawer.c \
		surface.c fb_seat.c tty_raw.c $(CANVAS) wallpaper_assets.S $(ICON_ASSEMBLY) \
		../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c \
		$(SQLITE) $(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm -o "$@"

.PHONY: test-lang-follow
test-lang-follow: $(LANG_FOLLOW_TEST)
	@set -eu; own=$$(mktemp -d /tmp/langfollow-XXXXXX); \
		trap 'rm -rf "$$own"' EXIT; \
		TMPDIR="$$own" "$(abspath $(LANG_FOLLOW_TEST))" "$(FONT)" "$(FONT_FACE)" en > "$$own/started-en.txt"; \
		cat "$$own/started-en.txt"; \
		TMPDIR="$$own" "$(abspath $(LANG_FOLLOW_TEST))" "$(FONT)" "$(FONT_FACE)" zh "$$own/started-en.txt"

# The rows label() gives a text (tests/desktop/native/test_label_wrap.c):
# English words break after a space, the Chinese tier keeps its rows, with
# the real face.
LABEL_WRAP_TEST := $(BUILD_DIR)/test_label_wrap

$(LABEL_WRAP_TEST): ../../../../tests/desktop/native/test_label_wrap.c surface.c surface.h $(ICON_ASSEMBLY) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_label_wrap.c \
		surface.c $(ICON_ASSEMBLY) $(DISPLAY_LIBS) $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

.PHONY: test-label-wrap
test-label-wrap: $(LABEL_WRAP_TEST)
	@set -eu; own=$$(mktemp -d /tmp/labelfold-XXXXXX); \
		trap 'rm -rf "$$own"' EXIT; \
		TMPDIR="$$own" "$(abspath $(LABEL_WRAP_TEST))" "$(FONT)" "$(FONT_FACE)"

# The rows the audit of tests/desktop/native/label_audit.c writes down as cut
# (tests/desktop/native/test_label_audit_cut.c): the audit is linked around
# label(), surface_caption() and every glyph load with the wrap flags of the
# audit build, and a row is written down only when its words asked for more
# ellipsis glyphs than the text itself holds. The wraps stand on this one
# command line: an LDFLAGS added file-wide would wrap the rows of the ordinary
# preview too. The conf of the language switch and the trace are files of a
# private short directory, never the real ~/.aikernel.
LABEL_AUDIT_CUT_TEST := $(BUILD_DIR)/test_label_audit_cut

$(LABEL_AUDIT_CUT_TEST): ../../../../tests/desktop/native/test_label_audit_cut.c \
		../../../../tests/desktop/native/label_audit.c surface.c surface.h \
		desktop_lang.c desktop_lang.h desktop_lang_tab.h \
		../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h \
		$(ICON_ASSEMBLY)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) $(AUDIT_WRAPS) \
		../../../../tests/desktop/native/test_label_audit_cut.c \
		../../../../tests/desktop/native/label_audit.c surface.c $(ICON_ASSEMBLY) \
		$(DISPLAY_LIBS) $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

.PHONY: test-label-audit-cut
test-label-audit-cut: $(LABEL_AUDIT_CUT_TEST)
	@set -eu; own=$$(mktemp -d /tmp/labelaudit-XXXXXX); \
		trap 'rm -rf "$$own"' EXIT; \
		TMPDIR="$$own" "$(abspath $(LABEL_AUDIT_CUT_TEST))" "$(FONT)" "$(FONT_FACE)"

# The audit build of the desktop: the program of $(BINARY) itself, linked
# under another name with tests/desktop/native/label_audit.c wrapped around the
# rows it draws (see there). The rule of $(BINARY) builds it: the inner make is
# given BINARY, LDFLAGS and LDLIBS on its command line, which holds for that run
# alone.
AUDIT := $(BUILD_DIR)/aik-desktop-audit
AUDIT_HOOK := $(BUILD_DIR)/label_audit.o
AUDIT_WRAPS := -Wl,--wrap=label -Wl,--wrap=surface_caption -Wl,--wrap=surface_bar_item \
	-Wl,--wrap=FT_Load_Char -Wl,--wrap=surface_open

.PHONY: audit
audit: $(AUDIT_HOOK)
	@if [ "$<" -nt "$(AUDIT)" ]; then rm -f "$(AUDIT)"; fi
	$(MAKE) -s --no-print-directory BINARY="$(AUDIT)" \
		LDFLAGS="$(LDFLAGS) $(AUDIT_WRAPS)" LDLIBS="$(LDLIBS) $<" all

$(AUDIT_HOOK): ../../../../tests/desktop/native/label_audit.c surface.h desktop_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) -c $< -o $@

# The English layout of the desktop: the audit build is driven through its
# pages in English, at the preview's own 1440x900 and at the 1024x768 of the
# candidate machine, and every row it had to end in an ellipsis is held
# against the rows the test allows (tests/desktop/native/test_en_layout.py:
# the rows of the Files window until the second wave, with the reason). The
# files the walk makes are under a private short directory of its own.
.PHONY: test-en-layout
test-en-layout: $(BINARY) audit
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; own=$$(mktemp -d /tmp/enlayout-XXXXXX); \
		trap 'rm -rf "$$own"' EXIT; \
		TMPDIR="$$own" AIK_IME_DATA="$(RIME_DATA)" \
		python3 ../../../../tests/desktop/native/test_en_layout.py "$(AUDIT)" \
			"$(BUILD_DIR)/aik-occ-watch" "$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" \
			"$(OCC)" "$(IME)"

# The modifiers of a click on the seat: the root proxy stamps every batch
# that presses a button or turns the wheel with the keys held at that moment,
# after a handshake; the desktop latches them at the press. Over a socketpair
# against the real reader: the stamps, the latch, unknown bits and shapes, and
# a proxy that never stamps (the clicks stay as they were).
BROKER_MODIFIERS_TEST := $(BUILD_DIR)/test_broker_modifiers

$(BROKER_MODIFIERS_TEST): ../../../../tests/desktop/native/test_broker_modifiers.c fb_seat.c fb_seat.h seat_display_protocol.h surface.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) \
		../../../../tests/desktop/native/test_broker_modifiers.c $(LDLIBS) -lm -o "$@"

.PHONY: test-broker-modifiers
test-broker-modifiers: $(BROKER_MODIFIERS_TEST)
	"$(abspath $(BROKER_MODIFIERS_TEST))"

$(VOICE_TEST): ../../../../tests/desktop/native/test_voice_process.c voice_process.c voice_process.h ../../ai-runtime/observation/wire.h ../../../user/shared/include/desktop/occ_chat.h ../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_voice_process.c voice_process.c 		../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c $(LDLIBS) -lm -o "$@"

.PHONY: test
test: $(BINARY) $(VOICE_TEST) $(DESKTOP_LANG_TEST) $(BROKER_MODIFIERS_TEST)
	"$(abspath $(DESKTOP_LANG_TEST))"
	"$(abspath $(VOICE_TEST))"
	"$(abspath $(BROKER_MODIFIERS_TEST))"
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_preview.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

# Exercise the real optional writer with a local, disposable model fixture.
OCC ?= $(abspath ../../../user/ai-runtime/occ/occ)
.PHONY: test-chat
test-chat: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_chat.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

# Same isolated OCC fixture, with the in-tree Rime helper on a separate channel.
IME ?= $(abspath ../../../user/input-method/aikime/aik-ime)
AIK_BUILD_HOME ?= $(HOME)
RIME_DATA ?= $(AIK_BUILD_HOME)/p55-poc/rime-data
.PHONY: test-ime
test-ime: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_ime.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# What the shell wires for the pointer: the I-beam over text fields, edit keys
# and mouse selection in Settings and the composer, the wheel, the dock's 中/英
# pill and the Files pin kept across restarts. Terminal mouse reports drive the
# pointer path of the frame.png preview; the second script runs the Rime helper.
.PHONY: test-wire
test-wire: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_pointer.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_dock_ime.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# Chinese over every text box: the search box, the keyboard test field and the
# connection form of Settings compose pinyin into their own box, the key box
# stays masked, and the one 中/英 switch agrees wherever it is turned.
.PHONY: test-ime-fields
test-ime-fields: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_ime_fields.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# The same over the two text boxes of the Files window, which make a folder and
# rename a file with the word the input method gives them. Its tree is the one
# files_ui_sandbox.sh makes, on a temporary filesystem as for the frame test of
# test-files-ui.
.PHONY: test-files-ime
test-files-ime: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; log="$(abspath $(BUILD_DIR))/files-ime.log"; \
		if AIK_IME_DATA="$(RIME_DATA)" sh ../../../../tests/desktop/native/files_ui_sandbox.sh tmpfs "$(FILES_UI_SANDBOX)" \
			python3 ../../../../tests/desktop/native/test_files_ime.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)" > "$$log" 2>&1; then rc=0; else rc=$$?; fi; \
		cat "$$log"; exit "$$rc"

# The pinyin engine lost in mid-session comes back in the same session: every
# entry of the 中/英 switch asks the desktop for it again, letters go straight in
# while it starts, the launches are bounded, ten losses cost no descriptor, and
# without --ime the switch does nothing.
.PHONY: test-ime-recovery
test-ime-recovery: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_ime_recovery.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# Run the W-7 preview transaction and installed workspace in an isolated root.
.PHONY: test-component
test-component: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		python3 ../../../build/desktop_component_pkg.py "$$stage/desktop.tar.gz" \
			--build-dir "$(BUILD_DIR)" --occ "$(OCC)" --ime "$(IME)"; \
		AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_component.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$$stage/desktop.tar.gz"

.PHONY: test-model-setup
test-model-setup: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_model_setup.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

CANVAS_TEST := $(BUILD_DIR)/test_canvas_store
FILE_BROWSER_TEST := $(BUILD_DIR)/test_file_browser

$(FILE_BROWSER_TEST): ../../../../tests/desktop/native/test_file_browser.c file_browser.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) -DAIK_FILE_BROWSER_TEST $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_file_browser.c file_browser.c canvas_layout.c \
		../../shared/storage/store_json.c $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

FILE_OPS_TEST := $(BUILD_DIR)/test_file_ops

$(FILE_OPS_TEST): ../../../../tests/desktop/native/test_file_ops.c file_browser.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) -DAIK_FILE_BROWSER_TEST $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_file_ops.c file_browser.c canvas_layout.c \
		../../shared/storage/store_json.c $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

# Real-filesystem exercise of the "Files" engine (places, navigation, search,
# selection, copy/move, clipboard, trash) inside a disposable root.
.PHONY: test-file-ops
test-file-ops: $(FILE_OPS_TEST)
	@set -eu; root=$$(mktemp -d); trap 'chmod -R u+rwX "$$root" 2>/dev/null || true; rm -rf "$$root"' EXIT; \
		"$(FILE_OPS_TEST)" "$$root"

$(CANVAS_TEST): ../../../../tests/desktop/native/test_canvas_store.c canvas_layout.c canvas_store.c $(CANVAS_HEADERS) ../../../user/ai-runtime/occ/occ_tools/sha256.c ../../shared/storage/store_json.c $(HEADERS) $(SQLITE) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_canvas_store.c canvas_layout.c canvas_store.c \
		../../../user/ai-runtime/occ/occ_tools/sha256.c ../../shared/storage/store_json.c $(SQLITE) $(LDLIBS) -lpthread -ldl -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

.PHONY: test-canvas
test-canvas: $(BINARY) $(CANVAS_TEST) $(FILE_BROWSER_TEST)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; state=$$(mktemp -d); trap 'rm -rf "$$state"' EXIT; "$(CANVAS_TEST)" "$$state"
	@set -eu; root=$$(mktemp -d); trap 'rm -rf "$$root"' EXIT; "$(FILE_BROWSER_TEST)" "$$root"
	python3 ../../../../tests/desktop/native/test_canvas.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

.PHONY: test-canvas-draft
test-canvas-draft: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_canvas_draft.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

.PHONY: test-apps
test-apps: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../../tests/desktop/native/test_apps.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

WALLPAPER_PICK_TEST := $(BUILD_DIR)/test_wallpaper_pick

$(WALLPAPER_PICK_TEST): ../../../../tests/desktop/native/test_wallpaper_pick.c wallpaper_pick.c wallpaper_pick_jpeg.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS) $(SQLITE) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_wallpaper_pick.c \
		wallpaper_pick.c wallpaper_pick_jpeg.c canvas_layout.c ../../shared/storage/store_json.c $(SQLITE) \
		$(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

# The decoders of the wallpaper pictures (PNG, BMP, JPEG, WebP) and the canvas
# state that keeps a picture, inside a disposable root.
.PHONY: test-wallpaper-pick
test-wallpaper-pick: $(WALLPAPER_PICK_TEST)
	@set -eu; root=$$(mktemp -d); trap 'rm -rf "$$root"' EXIT; "$(WALLPAPER_PICK_TEST)" "$$root"

# The wallpaper canvas keeps the picture of the user's own by its content, not
# by its address: changed under the same pointer, and a pointer handed out
# again, must both show on the next draw.
WALLPAPER_CACHE_TEST := $(BUILD_DIR)/test_wallpaper_cache

$(WALLPAPER_CACHE_TEST): ../../../../tests/desktop/native/test_wallpaper_cache.c wallpaper.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_wallpaper_cache.c \
		wallpaper.c ../../shared/storage/store_json.c $(DISPLAY_LIBS) $(LDLIBS) -lm -o "$@"

.PHONY: test-wallpaper-cache
test-wallpaper-cache: $(WALLPAPER_CACHE_TEST)
	@set -eu; root=$$(mktemp -d); trap 'rm -rf "$$root"' EXIT; "$(WALLPAPER_CACHE_TEST)" "$$root"

# The terminal settings of the session: on the console seat nothing that
# hands a byte to the foreground process group as a signal (ISIG, BRKINT)
# stays on, the exit puts the login card's settings back, and the preview
# keeps the terminal's ISIG. Run on a pty, never on a real tty.
TTY_TEST := $(BUILD_DIR)/test_prepare_input

$(TTY_TEST): ../../../../tests/desktop/native/test_prepare_input.c tty_raw.c tty_raw.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_prepare_input.c \
		tty_raw.c -lutil -o "$@"

.PHONY: test-prepare-input
test-prepare-input: $(TTY_TEST)
	"$(TTY_TEST)"

FILES_UI_TEST := $(BUILD_DIR)/test_files_ui
# Where the tests of the Files window make the trees they change, never under
# a shared temporary one: the frameless test in a plain directory of its own
# (it checks what its next input could change, and the permissions of the
# files count as the user's), the pty test on a temporary filesystem of its
# own (it has no path guard, only what it sees of the frame).
FILES_UI_SANDBOX := $(abspath $(BUILD_DIR))/files-ui-sandbox

$(FILES_UI_TEST): ../../../../tests/desktop/native/test_files_ui.c files_ui.c files_ui_text.c file_browser.c wallpaper_pick.c wallpaper_pick_jpeg.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS) $(SQLITE) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) -DAIK_FILE_BROWSER_TEST $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_files_ui.c \
		files_ui.c files_ui_text.c file_browser.c wallpaper_pick.c wallpaper_pick_jpeg.c canvas_layout.c \
		../../shared/storage/store_json.c $(SQLITE) $(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

# The Files window of the graphical canvas. Without a frame first: its text
# boxes (the search box and the name box) key by key, then the window on a real
# directory tree of its own, driven with keys, escape sequences, clicks with
# their modifiers, the wheel and a drag. Then through the pty of the frame
# preview: keys and terminal mouse reports as the console hands them over, and
# a local picture chosen as the wallpaper. Both stop before they change
# anything outside their tree, which is kept when they fail. The gate wants
# every check of the frameless test to have run: a skipped check is a
# permission check that did not, and the target fails on it.
.PHONY: test-files-ui
test-files-ui: $(BINARY) $(WALLPAPER_PICK_TEST) $(FILES_UI_TEST)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; root=$$(mktemp -d); trap 'rm -rf "$$root"' EXIT; "$(WALLPAPER_PICK_TEST)" "$$root"
	@set -eu; log="$(abspath $(BUILD_DIR))/files-ui-frameless.log"; \
		if sh ../../../../tests/desktop/native/files_ui_sandbox.sh dir "$(FILES_UI_SANDBOX)" "$(FILES_UI_TEST)" > "$$log" 2>&1; then rc=0; else rc=$$?; fi; \
		cat "$$log"; \
		if [ "$$rc" -ne 0 ]; then echo "test-files-ui: the frameless test failed (rc=$$rc)"; exit "$$rc"; fi; \
		skipped=$$(sed -n 's/^test_files_ui: [0-9]* checks, [0-9]* passed, [0-9]* failed, \([0-9]*\) skipped$$/\1/p' "$$log" | tail -n 1); \
		if [ "$${skipped:-x}" != 0 ]; then \
			echo "test-files-ui: the frameless test skipped $${skipped:-?} of its checks (the gate allows none)"; \
			exit 1; \
		fi
	@set -eu; log="$(abspath $(BUILD_DIR))/files-ui-frame.log"; \
		if sh ../../../../tests/desktop/native/files_ui_sandbox.sh tmpfs "$(FILES_UI_SANDBOX)" \
			python3 ../../../../tests/desktop/native/test_files_ui.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" > "$$log" 2>&1; then rc=0; else rc=$$?; fi; \
		cat "$$log"; exit "$$rc"

FILES_TEXT_TEST := $(BUILD_DIR)/test_files_text

$(FILES_TEXT_TEST): ../../../../tests/desktop/native/test_files_text.c files_ui_text.c files_ui_text.h surface.c surface.h $(ICON_ASSEMBLY) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_files_text.c \
		files_ui_text.c surface.c $(ICON_ASSEMBLY) $(DISPLAY_LIBS) $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

# The layout of the Files text boxes while the input method composes: the
# arithmetic alone (where the composition starts, which selection it hides,
# how far the line scrolls, where the caret sits), then the rename box drawn
# with the real face, which must not put the composition over the name it is
# about to replace.
.PHONY: test-files-text
test-files-text: $(FILES_TEXT_TEST)
	"$(FILES_TEXT_TEST)" "$(FONT)" "$(FONT_FACE)"

# The panels of the dock's tooltips: the place and width of a panel alone
# (surface_dock_tip_panel), then every string the dock draws today against the
# real face at the preview's ratio and at the 1024x768 of the candidate
# machine, where the glyphs come out smaller than the panel scales; then the
# pill's states on the frame, with the tips of the other icons, in both themes.
DOCK_TIP_TEST := $(BUILD_DIR)/test_dock_tip

$(DOCK_TIP_TEST): ../../../../tests/desktop/native/test_dock_tip.c surface.c surface.h $(ICON_ASSEMBLY) desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c ../../../user/shared/include/ui_lang.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) $(LDFLAGS) ../../../../tests/desktop/native/test_dock_tip.c \
		surface.c $(ICON_ASSEMBLY) $(DISPLAY_LIBS) $(LDLIBS) -lm desktop_lang.c ../../../user/shared/lang/ui_lang.c -o "$@"

.PHONY: test-dock-tip
test-dock-tip: $(BINARY) $(DOCK_TIP_TEST)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	"$(DOCK_TIP_TEST)" "$(FONT)" "$(FONT_FACE)"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../../tests/desktop/native/test_dock_tip.py "$(BINARY)" \
		"$(BUILD_DIR)/aik-occ-watch" "$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"
