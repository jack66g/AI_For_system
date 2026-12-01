/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_OCC_CHAT_H
#define AIK_DESKTOP_OCC_CHAT_H

/* The private one-turn channel uses byte-framed stdin/stdout. Each frame
 * has a one-byte opcode and a big-endian 16-bit payload length.
 *
 * Legacy mode (OCC_DESKTOP_CONFIRM unset): stdin is the raw prompt split
 * by EOF; stdout carries TEXT/RESET only.
 *
 * Confirm mode (OCC_DESKTOP_CONFIRM=1): stdin carries PROMPT first and
 * ANSWER frames while a confirmation is pending; stdout adds CONFIRM.
 *
 * B7-4a (OCC_DESKTOP_CONFIRM=1 and OCC_DESKTOP_EVENTS=1): stdout may also
 * carry TOOL_DESC (D) at each tool start and PROGRESS (G) at each tool end.
 * Both are pure opt-in increments; plain mode and clients that do not set
 * OCC_DESKTOP_EVENTS see zero D/G bytes. */
enum {
	AIK_CHAT_PROMPT_BYTES = 4096,
	AIK_CHAT_CHUNK_BYTES = 1024,
	AIK_CHAT_TEXT = 'T',
	AIK_CHAT_RESET = 'R',
	AIK_CHAT_PROMPT = 'P',
	AIK_CHAT_CONFIRM = 'C',
	AIK_CHAT_ANSWER = 'A',
	AIK_CHAT_TOOL_DESC = 'D',
	AIK_CHAT_PROGRESS = 'G',
	/* D: id \t state \t kind \t title \t detail (5 TAB fields) */
	AIK_CHAT_TOOL_DESC_BYTES = 1024,
	AIK_CHAT_EVENT_TITLE_BYTES = 64,
	AIK_CHAT_EVENT_DETAIL_BYTES = 240,
	/* G: id \t current \t total \t unit \t note (5 TAB fields) */
	AIK_CHAT_PROGRESS_BYTES = 512,
	AIK_CHAT_EVENT_NOTE_BYTES = 240,
	AIK_CHAT_UNCONFIGURED = 3,
	AIK_CHAT_BUSY = 4,
};

#endif
