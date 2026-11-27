/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_OCC_CHAT_H
#define AIK_DESKTOP_OCC_CHAT_H

/* The private one-turn channel uses UTF-8 stdin and a byte-framed stdout.
 * Each output frame has an opcode and a big-endian 16-bit payload length. */
enum {
	AIK_CHAT_PROMPT_BYTES = 4096,
	AIK_CHAT_CHUNK_BYTES = 1024,
	AIK_CHAT_TEXT = 'T',
	AIK_CHAT_RESET = 'R',
	AIK_CHAT_UNCONFIGURED = 3,
	AIK_CHAT_BUSY = 4,
};

#endif
