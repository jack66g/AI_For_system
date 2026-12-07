# SPDX-License-Identifier: GPL-2.0
CC ?= cc
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Werror

.PHONY: all clean
all: aik-seat-audio

aik-seat-audio: aik-seat-audio.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

clean:
	$(RM) aik-seat-audio
