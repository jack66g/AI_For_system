/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_X11_WIRE_H
#define AIK_DESKTOP_X11_WIRE_H

#include <stdint.h>

enum {
	AIK_X11_VERSION = 1, AIK_X11_WIDTH = 640, AIK_X11_HEIGHT = 400,
	AIK_X11_BYTES = AIK_X11_WIDTH * AIK_X11_HEIGHT * 3,
};
/* Requested through the child environment. Without it the original
 * three packet types and their interpretation remain unchanged. */
#define AIK_X11_INPUT_ENV "AIK_X11_INPUT_V2"

enum aik_x11_event {
	AIK_X11_FRAME = 1, AIK_X11_CLICK, AIK_X11_KEY,
	AIK_X11_FRAME_INPUT, AIK_X11_POINTER, AIK_X11_SCROLL_UP, AIK_X11_SCROLL_DOWN, AIK_X11_RELEASE,
};

enum {
	AIK_X11_LEFT = 1, AIK_X11_RIGHT = 2, AIK_X11_BUTTON_SHIFT = 16,
	AIK_X11_COORD_MASK = (1u << AIK_X11_BUTTON_SHIFT) - 1,
};

enum aik_x11_key {
	AIK_X11_BACKSPACE = 0x100, AIK_X11_DELETE, AIK_X11_ARROW_UP, AIK_X11_ARROW_DOWN,
	AIK_X11_ARROW_LEFT, AIK_X11_ARROW_RIGHT, AIK_X11_HOME, AIK_X11_END,
	AIK_X11_PAGE_UP, AIK_X11_PAGE_DOWN, AIK_X11_INSERT,
};

struct aik_x11_message {
	uint32_t version, event, x, y;
};

#endif
