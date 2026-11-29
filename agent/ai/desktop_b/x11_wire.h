/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_X11_WIRE_H
#define AIK_DESKTOP_X11_WIRE_H

#include <stdint.h>

enum {
	AIK_X11_VERSION = 1, AIK_X11_WIDTH = 640, AIK_X11_HEIGHT = 400,
	AIK_X11_BYTES = AIK_X11_WIDTH * AIK_X11_HEIGHT * 3,
};
enum aik_x11_event { AIK_X11_FRAME = 1, AIK_X11_CLICK, AIK_X11_KEY };

struct aik_x11_message {
	uint32_t version, event, x, y;
};

#endif
