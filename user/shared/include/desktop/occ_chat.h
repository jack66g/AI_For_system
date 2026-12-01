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
 * ANSWER frames while a confirmation is pending; stdout adds CONFIRM. */
enum {
	AIK_CHAT_PROMPT_BYTES = 4096,
	AIK_CHAT_CHUNK_BYTES = 1024,
	AIK_CHAT_TEXT = 'T',
	AIK_CHAT_RESET = 'R',
	AIK_CHAT_PROMPT = 'P',
	AIK_CHAT_CONFIRM = 'C',
	AIK_CHAT_ANSWER = 'A',
	AIK_CHAT_UNCONFIGURED = 3,
	AIK_CHAT_BUSY = 4,
};

#endif
