/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_OCC_SETUP_H
#define AIK_DESKTOP_OCC_SETUP_H
#include <stdint.h>

enum { AIK_SETUP_VERSION = 1, AIK_SETUP_MODEL_MAX = 96, AIK_SETUP_URL_MAX = 256, AIK_SETUP_KEY_MAX = 768 };
enum aik_setup_operation { AIK_SETUP_STATUS = 1, AIK_SETUP_TEST, AIK_SETUP_APPLY };
enum aik_setup_protocol { AIK_SETUP_OPENAI = 1, AIK_SETUP_ANTHROPIC };
enum aik_setup_result {
	AIK_SETUP_VIEW = 1, AIK_SETUP_TESTED, AIK_SETUP_APPLIED,
	AIK_SETUP_INVALID, AIK_SETUP_PROBE_FAILED, AIK_SETUP_STALE, AIK_SETUP_UNSAFE, AIK_SETUP_WRITE_FAILED,
};
enum { AIK_SETUP_WRITABLE = 1, AIK_SETUP_CONFIGURED = 2, AIK_SETUP_HAS_KEY = 4, AIK_SETUP_MANAGED = 8 };

/* One packet per request and reply, over a private same-UID socket. Apply
 * can only commit the values the live helper has successfully tested. */
struct aik_setup_request {
	uint32_t version, operation, protocol;
	char model[AIK_SETUP_MODEL_MAX], url[AIK_SETUP_URL_MAX], key[AIK_SETUP_KEY_MAX];
};
struct aik_setup_reply {
	uint32_t version, result, flags, protocol;
	char model[AIK_SETUP_MODEL_MAX];
};

int occ_desktop_model_setup(const char *model, const char *providers);
#endif
