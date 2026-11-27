# Opt-in B-route framebuffer canvas preview. The regular desktop and
# the release build do not use this target.
CC ?= cc
CPPFLAGS += -I../include -I../desktop_g
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Werror
DISPLAY_CFLAGS ?= $(shell pkg-config --cflags freetype2 libpng)
DISPLAY_LIBS ?= $(shell pkg-config --libs freetype2 libpng)

ifndef BUILD_DIR
$(error Specify BUILD_DIR outside the source tree)
endif

BINARY := $(BUILD_DIR)/aik-desktop-graphics
CLIENT := ../desktop_g/watch.c ../desktop_g/wire.c ../store/store_json.c
HEADERS := ../desktop_g/observer.h ../desktop_g/wire.h ../include/store/store_json.h

.PHONY: all
all: $(BINARY)

$(BINARY): shell.c chat_process.c chat_process.h ../include/desktop/occ_chat.h workspace.c workspace.h surface.c surface.h fb_seat.c fb_seat.h $(CLIENT) $(HEADERS)
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(DISPLAY_CFLAGS) $(CFLAGS) -DAIK_DESKTOP_GRAPHICS \
		$(LDFLAGS) shell.c chat_process.c workspace.c surface.c fb_seat.c $(CLIENT) $(DISPLAY_LIBS) $(LDLIBS) -lm -o "$@"

FONT ?= /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
FONT_FACE ?= 2

.PHONY: test
test: $(BINARY)
	$(MAKE) -C ../desktop_g BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 tests/test_preview.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)"

# Exercise the real optional writer with a local, disposable model fixture.
OCC ?= $(abspath ../occ/occ)
.PHONY: test-chat
test-chat: $(BINARY)
	$(MAKE) -C ../desktop_g BUILD_DIR="$(abspath $(BUILD_DIR))" all \
		"$(abspath $(BUILD_DIR))/test_occ_database"
	python3 tests/test_chat.py "$(BINARY)" "$(BUILD_DIR)/aik-occ-watch" \
		"$(BUILD_DIR)/test_occ_database" "$(FONT)" "$(FONT_FACE)" "$(OCC)"
