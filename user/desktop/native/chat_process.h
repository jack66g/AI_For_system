/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_CHAT_PROCESS_H
#define AIK_DESKTOP_CHAT_PROCESS_H

#include "desktop/occ_chat.h"

#include <stddef.h>
#include <sys/types.h>

enum { CHAT_LIVE_BYTES = 4096 };
enum chat_result {
	CHAT_ACTIVE, CHAT_COMPLETE, CHAT_FAILED, CHAT_STOPPED,
	CHAT_NO_MODEL, CHAT_SESSION_BUSY, CHAT_SOURCE_CHANGED,
};

struct chat_confirmation {
	unsigned id;
	char tool[48], risk[8], scope[48], reason[201], summary[AIK_CHAT_CHUNK_BYTES + 1];
};

struct chat_tool_event {
	unsigned id;
	char title[AIK_CHAT_EVENT_TITLE_BYTES + 1];
	char note[AIK_CHAT_EVENT_NOTE_BYTES + 1];
};

struct chat_process {
	int fd;
	pid_t pid;
	unsigned char bytes[AIK_CHAT_CHUNK_BYTES + 3];
	size_t used, live_size;
	int invalid, stopping;
	unsigned confirmation_sequence;
	struct chat_confirmation confirmation;
	struct chat_tool_event tool;
	char live[CHAT_LIVE_BYTES + 1];
};

/* ---- Context usage, as the backend accounts it ---- */
enum chat_context_quality { CHAT_CONTEXT_NONE, CHAT_CONTEXT_ESTIMATE, CHAT_CONTEXT_EXACT };

/* Token ledger of one session's conversation window and the context window of
 * the model. Every number comes from the backend: `used` from the session
 * database (the ledger `occ` reads for /status), `limit` from the models.dev
 * snapshot `occ` resolves the model against. Nothing is guessed. A value the
 * backend cannot account for is 0: `quality` CHAT_CONTEXT_NONE for the usage,
 * `limit` 0 for an unknown window. */
struct chat_context {
	enum chat_context_quality quality; /* where `used` comes from */
	int baseline;                      /* 1: a compaction left `used` as its estimated baseline */
	long long used;                    /* tokens of the conversation window; 0 when unaccounted */
	long long limit;                   /* context window of the model; 0 = unknown */
	long long input, output, cache;    /* usage of the latest metered reply (cache = read + write) */
};

/* Usage of session `sid` when `model` ("" when it is not known here) answers.
 * The ledger is read again when a turn has ended, when `sid` or `model`
 * changed, or two seconds after the last read; otherwise the cached answer is
 * returned. A read that fails keeps the previous answer for the same session. */
void chat_process_context(struct chat_context *out, const char *sid, const char *model);

enum { CHAT_MODEL_JSON_MAX = 4096 };

/* The capability record of `model` out of the models.dev snapshot, as a small
 * JSON object: provider, id, canonical_id, name, type, status, release_date,
 * limit, input, tools, reasoning, api, recommended_api, compat — the same
 * bytes occ_catalog_query_json() answers the text UI with for the same entry
 * (the rules are written up in occ_llm/occ_catalog.h; byte-identity is pinned
 * by tests/desktop/native/test_chat_catalog.c). The snapshot is tried where
 * occ tries it: OCC_CATALOG, the working directory, the directory of the occ
 * binary, the system copy. Returns 1 = written to out[cap] (NUL terminated),
 * 0 = those snapshots do not know the model (or none is readable), -1 = bad
 * arguments or out too small. Read-only; nothing is sent anywhere. */
int chat_process_model_json(const char *model, char *out, size_t cap);

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt, int interactive);
int chat_process_answer(struct chat_process *, unsigned id, int allow);
enum chat_result chat_process_update(struct chat_process *p);
void chat_process_stop(struct chat_process *p);
int desktop_spawn_socket(int child_fd, int parent_fd, pid_t *pid, char *const argv[]);
int desktop_spawn_socket_env(int child_fd, int parent_fd, pid_t *pid,
			     char *const argv[], char *const env[]);
void chat_process_close(struct chat_process *p);

#endif
