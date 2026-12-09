/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "chat_process.h"
#include "wire.h"
#include "sqlite3.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int desktop_spawn_socket_env(int child_fd, int parent_fd, pid_t *pid,
			     char *const argv[], char *const env[])
{
	posix_spawn_file_actions_t actions;
	posix_spawnattr_t attributes;
	sigset_t empty;
	int rc = -1;

	if (posix_spawn_file_actions_init(&actions))
		return -1;
	if (posix_spawnattr_init(&attributes))
		goto files;
	sigemptyset(&empty);
	if (posix_spawn_file_actions_addclose(&actions, parent_fd) ||
	    posix_spawn_file_actions_adddup2(&actions, child_fd, STDIN_FILENO) ||
	    posix_spawn_file_actions_adddup2(&actions, child_fd, STDOUT_FILENO) ||
	    posix_spawn_file_actions_addclose(&actions, child_fd) ||
	    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0) ||
	    posix_spawnattr_setsigmask(&attributes, &empty) ||
	    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK))
		goto done;
	rc = posix_spawn(pid, argv[0], &actions, &attributes, argv, env);
done:
	posix_spawnattr_destroy(&attributes);
files:
	posix_spawn_file_actions_destroy(&actions);
	return rc;
}

int desktop_spawn_socket(int child_fd, int parent_fd, pid_t *pid, char *const argv[])
{
	return desktop_spawn_socket_env(child_fd, parent_fd, pid, argv, environ);
}

static int write_interactive(int fd, unsigned char opcode, const char *text, size_t size)
{
	char frame[AIK_CHAT_PROMPT_BYTES + 3];

	if (size > AIK_CHAT_PROMPT_BYTES)
		return -1;
	frame[0] = opcode;
	frame[1] = (unsigned char)(size >> 8);
	frame[2] = (unsigned char)size;
	memcpy(frame + 3, text, size);
	return dsk_wire_write(fd, frame, size + 3);
}

static int spawn_chat(int child, int parent, pid_t *pid, char *const argv[], int interactive)
{
	static const char *const skip[] = {
		"OCC_DESKTOP_CONFIRM=", "OCC_DESKTOP_EVENTS=", "OCC_DESKTOP_SES_ALLOW=",
		"OCC_DESKTOP_CONFIRM_TIMEOUT_MS=",
	};
	size_t count = 0, used = 0;

	while (environ[count])
		++count;
	char **env = calloc(count + 3, sizeof(*env));

	if (!env)
		return -1;
	for (size_t i = 0; i < count; ++i) {
		size_t k;

		for (k = 0; k < sizeof(skip) / sizeof(skip[0]); ++k)
			if (!strncmp(environ[i], skip[k], strlen(skip[k])))
				break;
		if (k == sizeof(skip) / sizeof(skip[0]))
			env[used++] = environ[i];
	}
	if (interactive) {
		env[used++] = "OCC_DESKTOP_CONFIRM=1";
		env[used++] = "OCC_DESKTOP_EVENTS=1";
	}
	int rc = desktop_spawn_socket_env(child, parent, pid, argv, env);

	free(env);
	return rc;
}

/* ---- Context usage: where the numbers come from ----
 *
 * The desktop shows what occ accounts, never an estimate of its own:
 *
 *   used   the session's token ledger in the database occ writes. Like occ's
 *          /status it is the latest assistant reply that carries usage
 *          (input + output + both cache counters), or, after a compaction
 *          folded the window, the estimated baseline the compaction stored in
 *          the session row. `usage_est` / `tokens_est` is what makes an
 *          estimate, so the desktop can label it 约 instead of a count.
 *   limit  the context_limit of the models.dev snapshot occ resolves the model
 *          against (OCC_CATALOG, the working directory, the directory of the
 *          occ binary, then the system copy). A model the snapshot does not
 *          know has no limit here: the desktop reports 上限未知 rather than
 *          repeat the 200k window occ's own display falls back to.
 *
 * Only counters are read, and only through a read-only connection to the
 * database the shell already validated for the chat channel. */

enum {
	CHAT_PATH_MAX = 4096, CHAT_IDENTITY_MAX = 48, CHAT_MODEL_MAX = 96,
	CHAT_CONTEXT_INTERVAL_MS = 2000, CHAT_CONTEXT_RETRY_MS = 250, CHAT_CATALOG_RETRY_MS = 600000,
	CHAT_CATALOG_MAX = 64 * 1024 * 1024,
};

/* The source the chat channel runs against: the session database and, next to
 * the occ binary, where occ keeps its model catalog. A desktop process drives
 * one channel, so the facts of the last chat_process_start() stay here for the
 * usage queries that follow. */
struct chat_source {
	char database[CHAT_PATH_MAX], catalog[CHAT_PATH_MAX], identity[CHAT_IDENTITY_MAX];
	int known;
};

static struct chat_source chat_source;
static int chat_turn_running, chat_context_dirty = 1;

static void source_remember(struct chat_source *c, const char *occ, const char *database,
			    const char *identity)
{
	static const char snapshot[] = "models.dev.snapshot.json";
	size_t slash = strlen(occ), databases = strlen(database), identities = strlen(identity);

	memset(c, 0, sizeof(*c));
	while (slash && occ[slash - 1] != '/')
		--slash;
	if (databases >= sizeof(c->database) || identities >= sizeof(c->identity) ||
	    slash + sizeof(snapshot) > sizeof(c->catalog))
		return;
	memcpy(c->database, database, databases + 1);
	memcpy(c->identity, identity, identities + 1);
	memcpy(c->catalog, occ, slash);
	memcpy(c->catalog + slash, snapshot, sizeof(snapshot));
	c->known = 1;
}

/* Before the first turn of this process names the source, read it back from
 * the process's own arguments: `--chat OCC DB` are the same two paths the
 * shell validated, so a session opened on an existing conversation shows its
 * usage before anything is sent. */
static void source_read_arguments(void)
{
	static const char option[] = "--chat", file[] = "/proc/self/cmdline";
	const char *argument[64];
	char bytes[16384];
	size_t count = 0, at;
	ssize_t size;
	int fd = open(file, O_RDONLY | O_CLOEXEC);

	if (fd < 0)
		return;
	do {
		size = read(fd, bytes, sizeof(bytes) - 1);
	} while (size < 0 && errno == EINTR);
	close(fd);
	if (size <= 0)
		return;
	bytes[size] = 0;
	for (at = 0; at < (size_t)size && count < sizeof(argument) / sizeof(argument[0]);
	     at += strlen(bytes + at) + 1)
		argument[count++] = bytes + at;
	for (size_t i = 0; i + 2 < count; ++i) {
		if (strcmp(argument[i], option) || argument[i + 1][0] != '/' || argument[i + 2][0] != '/')
			continue;
		source_remember(&chat_source, argument[i + 1], argument[i + 2], "");
		return;
	}
}

int chat_process_start(struct chat_process *p, const char *occ, const char *db,
		       const char *sid, const char *source, const char *prompt, int interactive)
{
	int endpoints[2], flags;
	const size_t size = strlen(prompt);
	char *const argv[] = {
		(char *)occ, "--desktop-chat", (char *)db, (char *)sid, (char *)source, NULL,
	};
	pid_t pid;

	if (p->pid > 0 || !source[0] || !size || size > AIK_CHAT_PROMPT_BYTES ||
	    socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, endpoints))
		return -1;
	flags = fcntl(endpoints[0], F_GETFL);
	int rc = interactive ? write_interactive(endpoints[0], AIK_CHAT_PROMPT, prompt, size) :
			       dsk_wire_write(endpoints[0], prompt, size);
	if (endpoints[0] < 3 || endpoints[1] < 3 || flags < 0 || rc ||
	    fcntl(endpoints[0], F_SETFL, flags | O_NONBLOCK) ||
	    (!interactive && shutdown(endpoints[0], SHUT_WR)) ||
	    spawn_chat(endpoints[1], endpoints[0], &pid, argv, interactive)) {
		close(endpoints[0]);
		close(endpoints[1]);
		return -1;
	}
	close(endpoints[1]);
	*p = (struct chat_process){ .fd = endpoints[0], .pid = pid };
	source_remember(&chat_source, occ, db, source);
	chat_turn_running = 1;
	chat_context_dirty = 1;
	return 0;
}

int chat_process_answer(struct chat_process *p, unsigned id, int allow)
{
	char answer[16];
	int n = snprintf(answer, sizeof(answer), "%u %c", id, allow ? 'y' : 'n');

	if (!id || id != p->confirmation.id || p->fd < 0 || p->stopping ||
	    n < 3 || n >= (int)sizeof(answer) ||
	    write_interactive(p->fd, AIK_CHAT_ANSWER, answer, (size_t)n))
		return -1;
	p->confirmation = (struct chat_confirmation){0};
	return 0;
}

static unsigned decimal_id(const char *text)
{
	size_t length = strlen(text);
	unsigned id = 0;

	if (!length || length > 6)
		return 0;
	for (size_t i = 0; i < length; ++i) {
		if (text[i] < '0' || text[i] > '9')
			return 0;
		id = id * 10 + (unsigned)(text[i] - '0');
	}
	return id;
}

static int split_fields(char *text, char **fields, size_t count)
{
	for (size_t i = 0; i < count; ++i) {
		fields[i] = text;
		char *tab = strchr(text, '\t');

		if (i == count - 1)
			return tab ? -1 : 0;
		if (!tab)
			return -1;
		*tab = 0;
		text = tab + 1;
	}
	return -1;
}

static int parse_interactive(struct chat_process *p, unsigned opcode, const unsigned char *payload, size_t length)
{
	char value[AIK_CHAT_CHUNK_BYTES + 1];
	char *fields[7];

	for (size_t i = 0; i < length; ++i)
		if ((payload[i] < 32 && payload[i] != '\t') || payload[i] == 127)
			return -1;
	memcpy(value, payload, length);
	value[length] = 0;
	if (split_fields(value, fields, opcode == AIK_CHAT_CONFIRM ? 7 : 5))
		return -1;
	unsigned id = decimal_id(fields[0]);

	if (!id)
		return -1;
	if (opcode == AIK_CHAT_CONFIRM) {
		struct chat_confirmation *c = &p->confirmation;

		if (c->id || id <= p->confirmation_sequence || !fields[1][0] ||
		    strlen(fields[1]) >= sizeof(c->tool) || strlen(fields[2]) >= sizeof(c->risk) ||
		    strlen(fields[4]) >= sizeof(c->scope) || strlen(fields[5]) >= sizeof(c->reason) ||
		    (strcmp(fields[3], "0") && strcmp(fields[3], "1")))
			return -1;
		c->id = p->confirmation_sequence = id;
		strcpy(c->tool, fields[1]);
		strcpy(c->risk, fields[2]);
		strcpy(c->scope, fields[4]);
		strcpy(c->reason, fields[5]);
		strcpy(c->summary, fields[6]);
	} else if (opcode == AIK_CHAT_TOOL_DESC) {
		p->tool = (struct chat_tool_event){ .id = id };
		snprintf(p->tool.title, sizeof(p->tool.title), "%s", fields[3]);
		snprintf(p->tool.note, sizeof(p->tool.note), "%s", fields[4]);
	} else if (p->tool.id == id) {
		snprintf(p->tool.note, sizeof(p->tool.note), "%s", fields[4]);
	}
	return 0;
}

static int process_frames(struct chat_process *p)
{
	size_t used = 0;

	while (p->used - used >= 3) {
		const unsigned char *frame = p->bytes + used;
		size_t size = ((size_t)frame[1] << 8) | frame[2];

		unsigned opcode = frame[0];
		int details = opcode == AIK_CHAT_CONFIRM || opcode == AIK_CHAT_TOOL_DESC ||
			      opcode == AIK_CHAT_PROGRESS;

		if ((opcode == AIK_CHAT_RESET && size) ||
		    (opcode != AIK_CHAT_RESET && (!size || size > AIK_CHAT_CHUNK_BYTES)) ||
		    (!details && opcode != AIK_CHAT_TEXT && opcode != AIK_CHAT_RESET))
			return -1;
		if (p->used - used < size + 3)
			break;
		if (details) {
			if (parse_interactive(p, opcode, frame + 3, size))
				return -1;
		} else if (opcode == AIK_CHAT_RESET) {
			p->confirmation = (struct chat_confirmation){0};
			p->live_size = 0;
		} else {
			p->confirmation = (struct chat_confirmation){0};
			size_t copy = size < CHAT_LIVE_BYTES - p->live_size ?
				size : CHAT_LIVE_BYTES - p->live_size;
			for (size_t i = 0; i < copy; ++i)
				p->live[p->live_size++] = frame[3 + i] ? (char)frame[3 + i] : ' ';
		}
		p->live[p->live_size] = 0;
		used += size + 3;
	}
	memmove(p->bytes, p->bytes + used, p->used - used);
	p->used -= used;
	return 0;
}

static void read_output(struct chat_process *p)
{
	for (int batch = 0; p->fd >= 0 && batch < 8; ++batch) {
		ssize_t read_size = read(p->fd, p->bytes + p->used, sizeof(p->bytes) - p->used);

		if (read_size > 0) {
			p->used += (size_t)read_size;
			if (!process_frames(p))
				continue;
			p->invalid = 1;
		} else if (read_size < 0 && (errno == EAGAIN || errno == EINTR)) {
			return;
		} else if (read_size < 0 || p->used) {
			p->invalid = 1;
		}
		close(p->fd);
		p->fd = -1;
		if (p->invalid)
			chat_process_stop(p);
	}
}

enum chat_result chat_process_update(struct chat_process *p)
{
	int status;
	pid_t waited;

	read_output(p);
	if (p->fd >= 0)
		return CHAT_ACTIVE;
	waited = waitpid(p->pid, &status, WNOHANG);
	if (!waited || (waited < 0 && errno == EINTR))
		return CHAT_ACTIVE;
	p->pid = -1;
	p->confirmation = (struct chat_confirmation){0};
	/* The turn is over and its reply is in the ledger: read it again. */
	chat_turn_running = 0;
	chat_context_dirty = 1;
	if (waited < 0 || !WIFEXITED(status) || p->invalid)
		return CHAT_FAILED;
	switch (WEXITSTATUS(status)) {
	case 0: return CHAT_COMPLETE;
	case 2: return CHAT_SOURCE_CHANGED;
	case AIK_CHAT_UNCONFIGURED: return CHAT_NO_MODEL;
	case AIK_CHAT_BUSY: return CHAT_SESSION_BUSY;
	case 130: return CHAT_STOPPED;
	default: return CHAT_FAILED;
	}
}

void chat_process_stop(struct chat_process *p)
{
	if (p->pid > 0 && !p->stopping) {
		p->stopping = 1;
		(void)kill(p->pid, SIGINT);
	}
}

void chat_process_close(struct chat_process *p)
{
	if (p->fd >= 0)
		close(p->fd);
	p->fd = -1;
	if (p->pid <= 0)
		return;
	chat_process_stop(p);
	for (int i = 0; i < 20; ++i) {
		pid_t rc = waitpid(p->pid, NULL, WNOHANG);

		if (rc == p->pid || (rc < 0 && errno == ECHILD)) {
			p->pid = -1;
			return;
		}
		struct timespec pause = { .tv_nsec = 50000000 };
		nanosleep(&pause, NULL);
	}
	(void)kill(p->pid, SIGTERM);
	while (waitpid(p->pid, NULL, 0) < 0 && errno == EINTR)
		;
	p->pid = -1;
}

/* The last answer given, and the context window already looked up for a model. */
static struct {
	char sid[65], model[CHAT_MODEL_MAX];
	struct chat_context usage;
	int64_t read_ms;
	int valid;
} chat_ledger;
static struct {
	char model[CHAT_MODEL_MAX];
	long long limit;
	int64_t checked_ms;
} chat_catalog;

static long long ledger_column(sqlite3_stmt *statement, int index)
{
	long long value = sqlite3_column_type(statement, index) == SQLITE_NULL ?
		0 : sqlite3_column_int64(statement, index);

	return value > 0 ? value : 0;
}

static int ledger_statement(sqlite3 *database, const char *sql, const char *sid,
			    sqlite3_stmt **statement)
{
	if (sqlite3_prepare_v2(database, sql, -1, statement, NULL) != SQLITE_OK)
		return 0;
	return sqlite3_bind_text(*statement, 1, sid, -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

/* The token ledger of `sid` in the database the chat channel was started
 * against. 0 when it was read, -1 when the database could not be read. */
static int ledger_read(const struct chat_source *c, const char *sid, struct chat_context *usage)
{
	static const char replies[] =
		"SELECT usage_in, usage_out, usage_cache_read, usage_cache_write, usage_est"
		" FROM occ_message WHERE session_id=?1 AND role='assistant' AND reverted=0"
		" ORDER BY created DESC, rowid DESC LIMIT 32";
	static const char baseline[] =
		"SELECT tokens_total, tokens_est FROM occ_session WHERE id=?1"
		" AND EXISTS (SELECT 1 FROM occ_window WHERE session_id=?1 AND base_kind='digest')";
	struct chat_context fresh = {0};
	struct stat info;
	char identity[CHAT_IDENTITY_MAX];
	sqlite3 *database = NULL;
	sqlite3_stmt *statement = NULL;
	int rc, result = -1;

	/* The same file the shell validated: a regular file of this user whose
	 * device:inode is the one the bridge reported. */
	if (lstat(c->database, &info) || !S_ISREG(info.st_mode) ||
	    info.st_uid != getuid() || getuid() != geteuid())
		return -1;
	snprintf(identity, sizeof(identity), "%jx:%jx", (uintmax_t)info.st_dev, (uintmax_t)info.st_ino);
	if (*c->identity && strcmp(identity, c->identity))
		return -1;
	if (sqlite3_open_v2(c->database, &database, SQLITE_OPEN_READONLY | SQLITE_OPEN_NOFOLLOW, NULL) != SQLITE_OK)
		goto done;
	/* Opened as occ opens a database it only reads. */
	(void)sqlite3_busy_timeout(database, 40);
	if (sqlite3_db_config(database, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, NULL) != SQLITE_OK)
		goto done;
	if (!ledger_statement(database, replies, sid, &statement))
		goto done;
	for (;;) {
		rc = sqlite3_step(statement);
		if (rc != SQLITE_ROW)
			break;
		fresh.input = ledger_column(statement, 0);
		fresh.output = ledger_column(statement, 1);
		fresh.cache = ledger_column(statement, 2) + ledger_column(statement, 3);
		if (fresh.input || fresh.output || fresh.cache) {
			fresh.quality = sqlite3_column_int(statement, 4) ? CHAT_CONTEXT_ESTIMATE : CHAT_CONTEXT_EXACT;
			fresh.used = fresh.input + fresh.output + fresh.cache;
			break;
		}
	}
	if (rc == SQLITE_ROW) {
		result = 0;
		goto done;
	}
	if (rc != SQLITE_DONE)
		goto done;
	/* No reply of this window carries usage: after a compaction the ledger
	 * is the baseline the digest was given. */
	sqlite3_finalize(statement);
	statement = NULL;
	if (!ledger_statement(database, baseline, sid, &statement))
		goto done;
	rc = sqlite3_step(statement);
	if (rc != SQLITE_ROW && rc != SQLITE_DONE)
		goto done;
	if (rc == SQLITE_ROW && sqlite3_column_int64(statement, 0) > 0) {
		fresh.used = sqlite3_column_int64(statement, 0);
		fresh.quality = sqlite3_column_int(statement, 1) ? CHAT_CONTEXT_ESTIMATE : CHAT_CONTEXT_EXACT;
		fresh.baseline = 1;
	}
	result = 0;
done:
	sqlite3_finalize(statement);
	if (database)
		sqlite3_close(database);
	if (!result)
		*usage = fresh;
	return result;
}

/* ---- Context usage: the model's window in the models.dev snapshot ---- */

/* ASCII-case-insensitive substring test, folded the way occ's catalog search
 * folds it; other bytes compare as they are. */
static int catalog_contains(const char *hay, const char *needle)
{
	if (!hay)
		return 0;
	if (!*needle)
		return 1;
	for (const char *h = hay; *h; ++h)
		for (const char *n = needle;; ++n) {
			if (!*n)
				return 1;
			if (!h[n - needle] || tolower((unsigned char)h[n - needle]) != tolower((unsigned char)*n))
				break;
		}
	return 0;
}

/* `model` spelled as the canonical `provider/id` of an entry without one. */
static int catalog_alias(const char *provider, const char *id, const char *model)
{
	size_t length = strlen(provider);

	return strlen(model) == length + 1 + strlen(id) && !strncmp(model, provider, length) &&
	       model[length] == '/' && !strcmp(model + length + 1, id);
}

/* `model` inside that `provider/id` full name. */
static int catalog_named(const char *provider, const char *id, const char *model)
{
	char full[CHAT_MODEL_MAX + 96];
	int length = snprintf(full, sizeof(full), "%.80s/%.96s", provider, id);

	return length > 0 && length < (int)sizeof(full) && catalog_contains(full, model);
}

/* exact: the entry whose id or canonical id is `model`. Otherwise the first
 * entry that is not deprecated and whose id, canonical id or name contains
 * `model`: the order occ itself resolves a model in. */
static const aik_json *catalog_find(const aik_json *providers, const char *model, int exact)
{
	for (size_t i = 0; i < aik_json_count(providers); ++i) {
		const char *provider = aik_json_key_at(providers, i);
		const aik_json *group = aik_json_get(aik_json_val_at(providers, i), "models");

		if (!provider)
			continue;
		for (size_t j = 0; j < aik_json_count(group); ++j) {
			const aik_json *entry = aik_json_val_at(group, j);
			const aik_json *canonical = aik_json_get(entry, "canonical_id");
			const char *alias = aik_json_str(canonical);
			const char *id = aik_json_str(aik_json_get(entry, "id"));
			const char *name = aik_json_str(aik_json_get(entry, "name"));
			const char *status = aik_json_str(aik_json_get(entry, "status"));

			if (!id)
				continue;
			if (exact) {
				if (!strcmp(id, model) || (alias ? !strcmp(alias, model) : catalog_alias(provider, id, model)))
					return entry;
			} else if (!(status && !strcmp(status, "deprecated")) &&
				   (catalog_contains(id, model) || catalog_contains(alias, model) ||
				    (alias ? 0 : catalog_named(provider, id, model)) ||
				    catalog_contains(name && *name ? name : id, model))) {
				return entry;
			}
		}
	}
	return NULL;
}

static char *catalog_text(const char *path, size_t *size)
{
	FILE *input = fopen(path, "rb");
	char *text = NULL;
	long length = 0;

	if (!input)
		return NULL;
	if (!fseek(input, 0, SEEK_END) && (length = ftell(input)) > 0 &&
	    (unsigned long)length <= CHAT_CATALOG_MAX && !fseek(input, 0, SEEK_SET) &&
	    (text = malloc((size_t)length + 1)) && fread(text, 1, (size_t)length, input) == (size_t)length) {
		text[length] = 0;
		*size = (size_t)length;
	} else {
		free(text);
		text = NULL;
	}
	fclose(input);
	return text;
}

/* Context window of `model`, or 0 when the catalog does not record it. The
 * snapshot is tried where occ tries it, in its order: OCC_CATALOG, else the
 * working directory, the directory of the occ binary, the system copy. */
static long long catalog_limit(const char *model)
{
	static const char snapshot[] = "models.dev.snapshot.json";
	static const char installed[] = "/usr/local/share/aikernel/models.dev.snapshot.json";
	static const char plain[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-";
	const char *override = getenv("OCC_CATALOG");
	const char *candidate[4];
	char working[CHAT_PATH_MAX], error[96];
	const aik_json *entry;
	aik_json *root;
	char *text;
	size_t size = 0, count = 0;
	long long limit = 0;
	/* A model name made of plain characters and no slash can only be found
	 * as such in the file: when the file does not mention it, the snapshot is
	 * not parsed for that answer. */
	int plain_model = !strchr(model, '/') && strspn(model, plain) == strlen(model);

	if (override && *override)
		candidate[count++] = override;
	if (getcwd(working, sizeof(working) - sizeof(snapshot))) {
		size_t length = strlen(working);

		working[length++] = '/';
		memcpy(working + length, snapshot, sizeof(snapshot));
		candidate[count++] = working;
	}
	if (chat_source.catalog[0])
		candidate[count++] = chat_source.catalog;
	candidate[count++] = installed;
	for (size_t i = 0; i < count && !limit; ++i) {
		text = catalog_text(candidate[i], &size);
		if (!text)
			continue;
		if (plain_model && !catalog_contains(text, model)) {
			free(text);
			continue;
		}
		root = aik_json_parse(text, size, error, sizeof(error));
		free(text);
		if (!root)
			continue;
		entry = catalog_find(aik_json_get(root, "providers"), model, 1);
		if (!entry)
			entry = catalog_find(aik_json_get(root, "providers"), model, 0);
		if (entry)
			limit = aik_json_int(aik_json_get(entry, "context_limit"));
		aik_json_free(root);
	}
	return limit > 0 ? limit : 0;
}

void chat_process_context(struct chat_context *out, const char *sid, const char *model)
{
	int64_t now = dsk_wire_monotonic_ms(), since = now - chat_ledger.read_ms;
	struct chat_context fresh = {0};
	int same = chat_ledger.valid && !strcmp(chat_ledger.sid, sid) && !strcmp(chat_ledger.model, model);

	if (!out)
		return;
	if (!*sid || strlen(model) >= sizeof(chat_ledger.model)) {
		*out = (struct chat_context){0};
		return;
	}
	/* While a turn writes the ledger, its end reads it; a read that failed
	 * is not repeated for a moment. */
	if (same && since >= 0 && (chat_turn_running ||
				  since < (chat_context_dirty ? CHAT_CONTEXT_RETRY_MS : CHAT_CONTEXT_INTERVAL_MS))) {
		*out = chat_ledger.usage;
		return;
	}
	if (!chat_source.known)
		source_read_arguments();
	if (!(chat_turn_running && same)) {
		if (chat_source.known && !ledger_read(&chat_source, sid, &fresh)) {
			chat_ledger.usage = fresh;
			chat_context_dirty = 0;
		} else if (!same) {
			chat_ledger.usage = (struct chat_context){0};
		}
	}
	/* The window belongs to the model: it is looked up again only when the
	 * model changes, or later when it was not on record. */
	if (strcmp(model, chat_catalog.model) ||
	    (!chat_catalog.limit && now - chat_catalog.checked_ms >= CHAT_CATALOG_RETRY_MS)) {
		chat_catalog.limit = *model ? catalog_limit(model) : 0;
		snprintf(chat_catalog.model, sizeof(chat_catalog.model), "%s", model);
		chat_catalog.checked_ms = now;
	}
	chat_ledger.usage.limit = chat_catalog.limit;
	snprintf(chat_ledger.sid, sizeof(chat_ledger.sid), "%s", sid);
	snprintf(chat_ledger.model, sizeof(chat_ledger.model), "%s", model);
	chat_ledger.read_ms = now;
	chat_ledger.valid = 1;
	*out = chat_ledger.usage;
}
