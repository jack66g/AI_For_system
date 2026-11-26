CC ?= cc
CPPFLAGS += -I../include
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Werror

ifndef BUILD_DIR
$(error Specify BUILD_DIR outside the source tree)
endif

preview := $(BUILD_DIR)/aik-desktop-preview
json := ../store/store_json.c

.PHONY: all test
all: $(preview)

$(preview): watch.c $(json) ../include/store/store_json.h
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) watch.c $(json) $(LDLIBS) -lm -o "$@"

test: $(preview)
	python3 tests/test_watch.py "$(preview)"
