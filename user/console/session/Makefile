# SPDX-License-Identifier: GPL-2.0
CC ?= cc
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Werror

TEST := ../../../../tests/console/test_aik_seat_display

.PHONY: all clean test
all: aik-seat-audio aik-seat-display

aik-seat-audio: aik-seat-audio.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

aik-seat-display: aik-seat-display.c ../../desktop/native/seat_display_protocol.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I ../../desktop/native $(LDFLAGS) -o $@ $< $(LDLIBS)

# C unit test for the combo-key reports (install, restore, rollback and self-healing of the
# console keymap). The test includes the product source directly, with main and ioctl renamed
# by macros, and runs against a fake console, so it never touches /dev/ttyN. aik-seat-display
# is built first by the real rule (through -Werror), then the test is built and run. The other
# static functions of the product are unused in the test's translation unit, so that warning
# is turned off for the test alone.
test: aik-seat-display $(TEST)
	$(TEST)

$(TEST): $(TEST).c aik-seat-display.c ../../desktop/native/seat_display_protocol.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-function -I ../../desktop/native \
		$(LDFLAGS) -o $@ $(TEST).c $(LDLIBS)

clean:
	$(RM) aik-seat-audio aik-seat-display $(TEST)
