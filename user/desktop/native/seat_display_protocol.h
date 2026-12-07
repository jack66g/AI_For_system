/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_SEAT_DISPLAY_PROTOCOL_H
#define AIK_SEAT_DISPLAY_PROTOCOL_H

#include <linux/fb.h>

/* Private descriptors inherited only by the authenticated graphical launcher. */
enum {
	AIK_DISPLAY_PIXELS_FD = 7,
	AIK_DISPLAY_CONTROL_FD = 8,
	AIK_DISPLAY_LIMIT = 256 * 1024 * 1024,
	AIK_DISPLAY_PRESENT = 1,
};

struct aik_display_layout {
	struct fb_fix_screeninfo fixed;
	struct fb_var_screeninfo mode;
};

#endif
