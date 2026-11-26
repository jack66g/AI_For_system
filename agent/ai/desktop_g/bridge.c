/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "occ_core/occ_session.h"
#include "wire.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define PEER_FD STDIN_FILENO

static const char *text(const aik_json *object, const char *key)
{
	return aik_json_str(aik_json_get(object, key));
}

static int equal(const char *left, const char *right)
{
	return left && !strcmp(left, right);
}

/* Always consumes value. */
static int put(aik_json *object, const char *key, aik_json *value)
{
	if (!value || aik_json_obj_put(object, key, value) != 0) {
		aik_json_free(value);
		return -1;
	}
	return 0;
}

static aik_json *literal_object(const char *json)
{
	return aik_json_parse_strict_object(json, strlen(json), NULL, 0);
}

/* Always consumes message. */
static int output(aik_json *message)
{
	char *bytes = NULL;
	size_t length;
	int rc = -1;

	if (message && aik_json_dump(message, &bytes, &length) == 0 &&
	    length <= DSK_LINE_LIMIT &&
	    dsk_wire_write(PEER_FD, bytes, length) == 0)
		rc = dsk_wire_write(PEER_FD, "\n", 1);
	free(bytes);
	aik_json_free(message);
	return rc;
}

static int reply(const char *id, const char *key, aik_json *result)
{
	aik_json *message = aik_json_new_obj();

	if (put(message, key, result) || put(message, "id", aik_json_new_str(id))) {
		aik_json_free(message);
		return -1;
	}
	return output(message);
}

static void error_reply(const char *id, const char *code, const char *message)
{
	aik_json *body = literal_object("{\"details\":{},\"retryable\":false}");

	if (put(body, "code", aik_json_new_str(code)) ||
	    put(body, "message", aik_json_new_str(message))) {
		aik_json_free(body);
		return;
	}
	(void)reply(id, "error", body);
}

static int ascii_id(const char *id)
{
	size_t n = id ? strlen(id) : 0;
	if (!n || n > 64)
		return 0;
	for (size_t i = 0; i < n; ++i)
		if (id[i] < 0x20 || id[i] > 0x7e)
			return 0;
	return 1;
}

static int session_id(const char *sid)
{
	return sid && strlen(sid) == 36 && !strncmp(sid, "ses_", 4) &&
		strspn(sid + 4, "0123456789abcdef") == 32;
}

static int has_version(const aik_json *versions)
{
	if (aik_json_typeof(versions) != AIK_JSON_ARR)
		return 0;
	for (size_t i = 0; i < aik_json_count(versions); ++i) {
		const aik_json *v = aik_json_at(versions, i);
		if (aik_json_typeof(v) == AIK_JSON_INT && aik_json_int(v) == 0)
			return 1;
	}
	return 0;
}

static int watch_capabilities(const aik_json *caps)
{
	int sessions = 0, watch = 0;

	if (aik_json_typeof(caps) != AIK_JSON_ARR)
		return 0;
	for (size_t i = 0; i < aik_json_count(caps); ++i) {
		const char *cap = aik_json_str(aik_json_at(caps, i));
		sessions |= equal(cap, "sessions");
		watch |= equal(cap, "watch-state");
	}
	return sessions && watch;
}

static aik_json *open_result(const occ_session_row *row)
{
	aik_json *session = aik_json_new_obj();
	aik_json *result;

	if (put(session, "sid", aik_json_new_str(row->id)) ||
	    put(session, "title", aik_json_new_str(row->title)) ||
	    put(session, "status", aik_json_new_str(row->status))) {
		aik_json_free(session);
		return NULL;
	}
	result = literal_object("{\"driver\":null,\"head_mid\":null}");
	if (put(result, "session", session)) {
		aik_json_free(result);
		return NULL;
	}
	return result;
}

static int subscribe_event(const occ_session_row *row, const char *sid,
			   unsigned long long seq, int row_available)
{
	aik_json *message = literal_object("{\"sub\":\"watch\"}");
	aik_json *body = aik_json_new_obj();
	const char *kind = row_available ? "session.state" : "stream.gap";
	char sequence[32];

	snprintf(sequence, sizeof(sequence), "%llu", seq);
	if (put(body, "sid", aik_json_new_str(sid)) ||
	    put(body, row_available ? "status" : "reason",
		aik_json_new_str(row_available ? row->status : "session_unavailable"))) {
		aik_json_free(body);
		aik_json_free(message);
		return -1;
	}
	if (put(message, "body", body) ||
	    put(message, "seq", aik_json_new_str(sequence)) ||
	    put(message, "event", aik_json_new_str(kind))) {
		aik_json_free(message);
		return -1;
	}
	return output(message);
}

static int stream(struct dsk_reader *reader, occ_db *db, const char *sid,
		  const char *initial_status)
{
	unsigned long long sequence = 0;
	occ_session_row row;
	char status[sizeof(row.status)];

	strcpy(status, initial_status);
	for (;;) {
		aik_json *input = NULL;
		int rc = dsk_wire_read(PEER_FD, reader, 200, &input);

		if (rc == DSK_EOF)
			return 0;
		if (rc == DSK_FRAME) {
			const char *id = text(input, "id");
			if (ascii_id(id))
				error_reply(id, "E_UNSUPPORTED", "Observation stream is read-only");
			aik_json_free(input);
			return 1;
		}
		if (rc != DSK_TIMEOUT)
			return 1;
		if (occ_session_get(db, sid, &row, NULL, 0) != 1) {
			(void)subscribe_event(&row, sid, ++sequence, 0);
			return 1;
		}
		if (!equal(row.status, status)) {
			if (subscribe_event(&row, sid, ++sequence, 1))
				return 1;
			strcpy(status, row.status);
		}
	}
}

static int serve(occ_db *db)
{
	static const char *const methods[] = { "hello", "session.open", "subscribe" };
	struct dsk_reader reader = {0};
	char ids[3][65];
	char sid[OCC_ID_LEN];
	char boot[48];
	occ_session_row row;

	snprintf(boot, sizeof(boot), "watch-%ld", (long)getpid());
	for (size_t phase = 0; phase < sizeof(methods) / sizeof(methods[0]); ++phase) {
		aik_json *input = NULL, *result = NULL;
		const char *id, *method, *error = NULL, *description = NULL;
		const aik_json *params;
		int received = dsk_wire_read(PEER_FD, &reader, 10000, &input);

		if (received != DSK_FRAME)
			return received == DSK_EOF ? 0 : 1;
		id = text(input, "id");
		method = text(input, "method");
		params = aik_json_get(input, "params");
		if (!ascii_id(id)) {
			aik_json_free(input);
			return 1;
		}
		strcpy(ids[phase], id);
		for (size_t prev = 0; prev < phase; ++prev)
			if (equal(id, ids[prev]))
				error = "E_BAD_PARAMS";
		if (!method || !*method || aik_json_typeof(params) != AIK_JSON_OBJ ||
		    aik_json_count(input) != 3)
			error = "E_BAD_PARAMS";
		if (error) {
			description = "Invalid request envelope";
		} else if (!equal(method, methods[phase])) {
			error = phase ? "E_UNSUPPORTED" : "E_HELLO_REQUIRED";
			description = "Only hello, session.open watch and subscribe are available";
		} else if (phase == 0) {
			const aik_json *max_line = aik_json_get(params, "max_line");
			const char *lang = text(params, "lang");
			if (!has_version(aik_json_get(params, "versions"))) {
				error = "E_VERSION";
				description = "Only protocol v0 is available";
			} else if (!watch_capabilities(aik_json_get(params, "caps")) ||
			    (!equal(lang, "zh") && !equal(lang, "en")) ||
			    aik_json_count(params) != (max_line ? 4 : 3) ||
			    (max_line && (aik_json_typeof(max_line) != AIK_JSON_INT ||
			     aik_json_int(max_line) < DSK_LINE_LIMIT))) {
				error = "E_UNSUPPORTED";
				description = "Read-only v0 caps and 64 KiB framing are required";
			} else {
				result = literal_object("{\"version\":0,\"caps\":[\"sessions\",\"watch-state\"],"
					"\"max_line\":65536,\"connection\":\"watch\",\"role\":\"headless\","
					"\"base_tier\":\"user\"}");
				if (put(result, "uid", aik_json_new_int((long long)getuid())) ||
				    put(result, "boot_id", aik_json_new_str(boot))) {
					aik_json_free(result);
					result = NULL;
				}
			}
		} else if (phase == 1) {
			const char *requested = text(params, "sid");
			if (aik_json_count(params) != 2 || !session_id(requested) ||
			    !equal(text(params, "mode"), "watch")) {
				error = "E_BAD_PARAMS";
				description = "A real session ID and watch mode are required";
			} else {
				int rc = occ_session_get(db, requested, &row, NULL, 0);
				if (rc != 1) {
					error = rc == 0 ? "E_NOT_FOUND" : "E_STORAGE";
					description = "Session is unavailable";
				} else {
					strcpy(sid, requested);
					result = open_result(&row);
				}
			}
		} else if (aik_json_count(params) != 1 || !equal(text(params, "sid"), sid)) {
			error = "E_BAD_PARAMS";
			description = "Subscription must name the open session";
		} else {
			result = literal_object("{\"sub\":\"watch\",\"seq\":\"0\",\"snapshot_head\":null}");
			if (put(result, "boot_id", aik_json_new_str(boot))) {
				aik_json_free(result);
				result = NULL;
			}
		}
		aik_json_free(input);
		if (error) {
			error_reply(ids[phase], error, description);
			return 1;
		}
		if (!result || reply(ids[phase], "result", result))
			return 1;
	}
	return stream(&reader, db, sid, row.status);
}

static int authorized_socket(void)
{
	struct sockaddr_storage address;
	struct ucred peer;
	socklen_t length = sizeof(address);
	int type;

	if (getuid() != geteuid() ||
	    getpeername(PEER_FD, (struct sockaddr *)&address, &length) != 0 ||
	    address.ss_family != AF_UNIX)
		return 0;
	length = sizeof(type);
	if (getsockopt(PEER_FD, SOL_SOCKET, SO_TYPE, &type, &length) != 0 ||
	    type != SOCK_STREAM)
		return 0;
	length = sizeof(peer);
	return getsockopt(PEER_FD, SOL_SOCKET, SO_PEERCRED, &peer, &length) == 0 &&
		length == sizeof(peer) && peer.uid == getuid();
}

int main(int argc, char **argv)
{
	struct stat file;
	char error[128];
	occ_db *db;
	int rc;

	if (argc != 2 || !authorized_socket()) {
		fputs("Usage: aik-occ-watch /absolute/sessions.db (connected same-user Unix socket on stdin)\n",
		      stderr);
		return 2;
	}
	if (argv[1][0] != '/' || lstat(argv[1], &file) || !S_ISREG(file.st_mode) ||
	    file.st_uid != getuid()) {
		fputs("Provide an existing database owned by the current user.\n", stderr);
		return 1;
	}
	db = occ_db_open_readonly(argv[1], error, sizeof(error));
	if (!db) {
		fprintf(stderr, "%s\n", error);
		return 1;
	}
	rc = serve(db);
	occ_db_close(db);
	return rc;
}
