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
CANVAS := canvas_layout.c canvas_store.c canvas_ui.c file_browser.c app_catalog.c wallpaper.c ../../../user/ai-runtime/occ/occ_tools/sha256.c
ARTWORK := wallpaper_assets.S wallpapers/fjord.png wallpapers/basalt.png edge-companion.png
# Original dock icons from assets/refresh-2026-12, embedded in the binary. The
# assembly is generated so that every icon keeps its symbol pair even when its
# file is absent: the empty range then makes the shell draw its vector glyph.
ICON_ROOT := assets/refresh-2026-12
APP_ICONS := files settings terminal ai-workspace workspaces pictures
STATUS_ICONS := launcher keyboard network volume notifications send microphone
ICON_ASSEMBLY := $(BUILD_DIR)/dock_assets.S
CANVAS_HEADERS := canvas_layout.h canvas_store.h canvas_ui.h file_browser.h app_catalog.h wallpaper.h ../../../user/ai-runtime/occ/occ_tools/sha256.h ../../../user/ai-runtime/occ/occ_utf8.h
SQLITE := ../../shared/storage/libsqlite3.a
HEADERS := ../../ai-runtime/observation/observer.h ../../ai-runtime/observation/wire.h ../../../user/shared/include/store/store_json.h

.PHONY: all
all: $(BINARY)

$(BINARY): shell.c chat_process.c chat_process.h ime_process.c ime_process.h model_process.c model_process.h voice_process.c voice_process.h x11_process.c x11_process.h x11_wire.h ../../../user/shared/include/desktop/occ_setup.h ../../../user/shared/include/desktop/ime_protocol.h ../../../user/shared/include/desktop/component_lease.h ../../../user/shared/include/desktop/occ_chat.h workspace.c workspace.h notice_drawer.c notice_drawer.h surface.c surface.h fb_seat.c fb_seat.h $(CLIENT) $(HEADERS) $(CANVAS) $(CANVAS_HEADERS) $(ARTWORK) $(ICON_ASSEMBLY) $(SQLITE)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) -DAIK_DESKTOP_GRAPHICS \
		$(LDFLAGS) shell.c chat_process.c ime_process.c model_process.c voice_process.c x11_process.c workspace.c notice_drawer.c surface.c fb_seat.c $(CANVAS) wallpaper_assets.S $(ICON_ASSEMBLY) $(CLIENT) $(SQLITE) $(DISPLAY_LIBS) $(LDLIBS) -lpthread -ldl -lm -o "$@"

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

$(BUILD_DIR)/aik-x11-compat: x11_worker.c x11_wire.h $(X11_CATALOG) app_catalog.h canvas_layout.h ../../../user/ai-runtime/occ/occ_utf8.h ../../../user/shared/include/store/store_json.h ../../../user/shared/include/desktop/component_lease.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(X11_CFLAGS) $(CFLAGS) $(LDFLAGS) \
		x11_worker.c $(X11_CATALOG) $(X11_LIBS) $(DISPLAY_LIBS) -ldl -o "$@"

XVFB ?= /usr/bin/Xvfb
.PHONY: test-x11
test-x11: $(BINARY) x11
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all "$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; stage=$$(mktemp -d); trap 'rm -rf "$$stage"' EXIT; \
		python3 ../../../build/desktop_component_pkg.py "$$stage/base.tar.gz" --build-dir "$(BUILD_DIR)" --occ "$(OCC)" --ime "$(IME)"; \
		python3 ../../../build/desktop_component_pkg.py "$$stage/x11.tar.gz" --x11 --build-dir "$(BUILD_DIR)" --occ "$(OCC)"; \
		python3 ../../../tests/desktop/native/test_x11.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(BUILD_DIR)/aik-x11-compat" "$(XVFB)" \
			"$(OCC)" "$$stage/base.tar.gz" "$$stage/x11.tar.gz"

$(SQLITE): ../../../third_party/sqlite3/sqlite3.c ../../../third_party/sqlite3/sqlite3.h
	$(MAKE) -C ../../shared/storage libsqlite3.a

FONT ?= /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
FONT_FACE ?= 2

VOICE_TEST := $(BUILD_DIR)/test_voice_process

$(VOICE_TEST): ../../../tests/desktop/native/test_voice_process.c voice_process.c voice_process.h ../../ai-runtime/observation/wire.h ../../../user/shared/include/desktop/occ_chat.h ../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../tests/desktop/native/test_voice_process.c voice_process.c 		../../ai-runtime/observation/wire.c ../../shared/storage/store_json.c $(LDLIBS) -lm -o "$@"

.PHONY: test
test: $(BINARY) $(VOICE_TEST)
	"$(abspath $(VOICE_TEST))"
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../tests/desktop/native/test_preview.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

# Exercise the real optional writer with a local, disposable model fixture.
OCC ?= $(abspath ../../../user/ai-runtime/occ/occ)
.PHONY: test-chat
test-chat: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../tests/desktop/native/test_chat.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

# Same isolated OCC fixture, with the in-tree Rime helper on a separate channel.
IME ?= $(abspath ../../../user/input-method/aikime/aik-ime)
RIME_DATA ?= $(HOME)/p55-poc/rime-data
.PHONY: test-ime
test-ime: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../tests/desktop/native/test_ime.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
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
	python3 ../../../tests/desktop/native/test_pointer.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../tests/desktop/native/test_dock_ime.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# Chinese over every text box: the search box, the keyboard test field and the
# connection form of Settings compose pinyin into their own box, the key box
# stays masked, and the one 中/英 switch agrees wherever it is turned.
.PHONY: test-ime-fields
test-ime-fields: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../tests/desktop/native/test_ime_fields.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$(IME)"

# The pinyin engine lost in mid-session comes back in the same session: every
# entry of the 中/英 switch asks the desktop for it again, letters go straight in
# while it starts, the launches are bounded, ten losses cost no descriptor, and
# without --ime the switch does nothing.
.PHONY: test-ime-recovery
test-ime-recovery: $(BINARY)
	$(MAKE) -C ../../../user/input-method/aikime all
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	AIK_IME_DATA="$(RIME_DATA)" python3 ../../../tests/desktop/native/test_ime_recovery.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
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
		AIK_IME_DATA="$(RIME_DATA)" python3 ../../../tests/desktop/native/test_component.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
			"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)" "$$stage/desktop.tar.gz"

.PHONY: test-model-setup
test-model-setup: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../tests/desktop/native/test_model_setup.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

CANVAS_TEST := $(BUILD_DIR)/test_canvas_store
FILE_BROWSER_TEST := $(BUILD_DIR)/test_file_browser

$(FILE_BROWSER_TEST): ../../../tests/desktop/native/test_file_browser.c file_browser.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../tests/desktop/native/test_file_browser.c file_browser.c canvas_layout.c \
		../../shared/storage/store_json.c $(LDLIBS) -lm -o "$@"

FILE_OPS_TEST := $(BUILD_DIR)/test_file_ops

$(FILE_OPS_TEST): ../../../tests/desktop/native/test_file_ops.c file_browser.c canvas_layout.c $(CANVAS_HEADERS) ../../shared/storage/store_json.c $(HEADERS)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../tests/desktop/native/test_file_ops.c file_browser.c canvas_layout.c \
		../../shared/storage/store_json.c $(LDLIBS) -lm -o "$@"

# Real-filesystem exercise of the "Files" engine (places, navigation, search,
# selection, copy/move, clipboard, trash) inside a disposable root.
.PHONY: test-file-ops
test-file-ops: $(FILE_OPS_TEST)
	@set -eu; root=$$(mktemp -d); trap 'chmod -R u+rwX "$$root" 2>/dev/null || true; rm -rf "$$root"' EXIT; \
		"$(FILE_OPS_TEST)" "$$root"

$(CANVAS_TEST): ../../../tests/desktop/native/test_canvas_store.c canvas_layout.c canvas_store.c $(CANVAS_HEADERS) ../../../user/ai-runtime/occ/occ_tools/sha256.c ../../shared/storage/store_json.c $(HEADERS) $(SQLITE)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) ../../../tests/desktop/native/test_canvas_store.c canvas_layout.c canvas_store.c \
		../../../user/ai-runtime/occ/occ_tools/sha256.c ../../shared/storage/store_json.c $(SQLITE) $(LDLIBS) -lpthread -ldl -lm -o "$@"

.PHONY: test-canvas
test-canvas: $(BINARY) $(CANVAS_TEST) $(FILE_BROWSER_TEST)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	@set -eu; state=$$(mktemp -d); trap 'rm -rf "$$state"' EXIT; "$(CANVAS_TEST)" "$$state"
	@set -eu; root=$$(mktemp -d); trap 'rm -rf "$$root"' EXIT; "$(FILE_BROWSER_TEST)" "$$root"
	python3 ../../../tests/desktop/native/test_canvas.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

.PHONY: test-canvas-draft
test-canvas-draft: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../tests/desktop/native/test_canvas_draft.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"

.PHONY: test-apps
test-apps: $(BINARY)
	$(MAKE) -C ../../ai-runtime/observation BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 ../../../tests/desktop/native/test_apps.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"
