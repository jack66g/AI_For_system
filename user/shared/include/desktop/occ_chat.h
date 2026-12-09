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
 * OCC_DESKTOP_EVENTS see zero D/G bytes.
 *
 * LD-01 (OCC_DESKTOP_CONFIRM=1 and OCC_DESKTOP_PERMS=1): the handshake is
 * extended with permission/mode frames. OCC emits MODE (M) immediately at
 * startup, then reads setup frames until PROMPT: SET_TIER (S, applied +
 * persisted + audited, answered with a fresh M) and SET_PLAN (N, applies to
 * the turn about to run, answered with a fresh M). Clients that do not set
 * OCC_DESKTOP_PERMS see zero M/S/N bytes (the legacy P-first contract is
 * untouched, and old peers reject unknown opcodes, so the gate is what keeps
 * the wire byte-identical for them). */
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
	/* LD-01: M = tier \t plan \t ceiling (3 TAB fields, single line);
	 *   tier in ask|auto|full, plan in 0|1, ceiling in
	 *   privileged|confirmed|restricted (policy-derived upper bound).
	 * S = ask|auto|full (same tier = no-op, never written/audited;
	 *   unknown token ignored, answered with the current state in M).
	 * N = 0|1 (unknown token ignored, answered with M). */
	AIK_CHAT_MODE = 'M',
	AIK_CHAT_SET_TIER = 'S',
	AIK_CHAT_SET_PLAN = 'N',
	AIK_CHAT_MODE_BYTES = 96,
	AIK_CHAT_UNCONFIGURED = 3,
	AIK_CHAT_BUSY = 4,
};

#endif
