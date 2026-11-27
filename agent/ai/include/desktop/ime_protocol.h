/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_IME_PROTOCOL_H
#define AIK_DESKTOP_IME_PROTOCOL_H

#include <stdint.h>

enum {
	AIK_IME_VERSION = 1,
	AIK_IME_CANDIDATES = 5,
	AIK_IME_RESET = 0,
	AIK_IME_PICK_FIRST = 256,
	AIK_IME_COMMIT_BYTES = 4096,
};

/* One complete record per SOCK_SEQPACKET datagram, between local processes.
 * A zero state from the child first signals readiness. Thereafter each
 * request receives one reply. ASCII requests use their terminal byte value. */
struct aik_ime_request {
	uint32_t version, key;
};

struct aik_ime_reply {
	uint32_t version, consumed, composing, count, selected, page, more;
	char preedit[129];
	char candidate[AIK_IME_CANDIDATES][97];
	char commit[AIK_IME_COMMIT_BYTES + 1];
};

#endif
