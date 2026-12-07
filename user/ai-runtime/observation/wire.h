/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DSK_WIRE_H
#define AIK_DSK_WIRE_H

#include "store/store_json.h"

#include <stdint.h>

#define DSK_LINE_LIMIT (64 * 1024)
#define DSK_WORKSPACE_SESSIONS 8
#define DSK_WORKSPACE_TASKS 5
#define DSK_WORKSPACE_SID 37
#define DSK_WORKSPACE_CAP "workspace-overview"
#define DSK_PIN_CAP "workspace-pin"
#define DSK_SESSION_PIN_CAP "workspace-session-pin"
#define DSK_SESSION_PIN_MESSAGES 3
#define DSK_PIN_METHOD "workspace.pin"
#define DSK_TASK_DB_ID_CAPACITY 40
#define DSK_HISTORY_LIMIT 16
#define DSK_HISTORY_TEXT_BYTES 512
#define DSK_HISTORY_TOKEN_SIZE 33
#define DSK_HISTORY_REQUEST_PREFIX "history-"

enum dsk_frame_status {
	DSK_TIMEOUT = -2,
	DSK_INVALID = -1,
	DSK_EOF = 0,
	DSK_FRAME = 1
};

struct dsk_reader {
	size_t used;
	char bytes[DSK_LINE_LIMIT + 1];
};

/* A timeout keeps partial input. Zero initializes a new reader. */
int dsk_wire_read(int fd, struct dsk_reader *reader, int timeout_ms,
		  aik_json **message);
int dsk_wire_write(int fd, const char *bytes, size_t length);

int64_t dsk_wire_monotonic_ms(void);
int dsk_wire_session_id(const char *sid);
int dsk_wire_task_id(const char *id);
int dsk_wire_sequence(const char *text, uint64_t *number);

#endif
