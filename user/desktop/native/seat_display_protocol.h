/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_SEAT_DISPLAY_PROTOCOL_H
#define AIK_SEAT_DISPLAY_PROTOCOL_H

#include <linux/fb.h>
#include <stdint.h>

/* Private descriptors inherited only by the authenticated graphical launcher. */
enum {
	AIK_DISPLAY_PIXELS_FD = 7,
	AIK_DISPLAY_CONTROL_FD = 8,
	AIK_DISPLAY_LIMIT = 256 * 1024 * 1024,
	AIK_DISPLAY_PRESENT = 1,
	AIK_DISPLAY_PRESENT_RECT = 2,
	AIK_DISPLAY_SEAT_CAPS = 3,
	AIK_DISPLAY_ABS_MAX = 65535,
	/* xterm-style modifier bits, the same numbering the keymap's chord
	 * sequences use (\x1b[1;2D carries 2, \x1b[13;5u carries 5 = 1|4). */
	AIK_MOD_SHIFT = 1,
	AIK_MOD_ALT = 2,
	AIK_MOD_CTRL = 4,
	AIK_MODS_MAGIC = 0x4d4b4941,	/* 'A','I','K','M' */
};

struct aik_display_present_rect {
	uint8_t cmd;
	uint8_t pad[3];
	uint32_t x, y, w, h;
};

/* Desktop -> proxy, sent once right after the layout is taken in. An old proxy
 * drops it with every other unknown control packet. */
struct aik_display_seat_caps {
	uint8_t cmd;			/* AIK_DISPLAY_SEAT_CAPS */
	uint8_t version;
	uint8_t wants;			/* bit 0: pointer reports carry modifiers */
	uint8_t pad;
};

/* Proxy -> desktop, only after the caps went through: one packet ahead of any
 * event batch that presses a button or turns the wheel. 12 bytes never satisfy
 * the event array's n % sizeof(input_event) check (24 on 64-bit, 16 on 32). */
struct aik_display_pointer_modifiers {
	uint32_t magic;			/* AIK_MODS_MAGIC */
	uint32_t modifiers;		/* AIK_MOD_* bits; unknown bits must be masked */
	uint32_t serial;		/* bumped per stamp, for the logs */
};

struct aik_display_layout {
	struct fb_fix_screeninfo fixed;
	struct fb_var_screeninfo mode;
};

#endif
