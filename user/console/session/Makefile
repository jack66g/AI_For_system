# SPDX-License-Identifier: GPL-2.0
CC ?= cc
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Werror

.PHONY: all clean
all: aik-seat-audio aik-seat-display

aik-seat-audio: aik-seat-audio.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

aik-seat-display: aik-seat-display.c ../../desktop/native/seat_display_protocol.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I ../../desktop/native $(LDFLAGS) -o $@ $< $(LDLIBS)

clean:
	$(RM) aik-seat-audio aik-seat-display
