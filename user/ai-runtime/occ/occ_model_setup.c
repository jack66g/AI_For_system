/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "desktop/occ_setup.h"
#include "occ_llm/occ_provider.h"
#include "policy/ai_user_policy.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

enum { CONFIG_LIMIT = 1024 * 1024 };
static const char slot_id[] = "aik_desktop";
_Static_assert(AIK_SETUP_MODEL_MAX == OCC_PROVIDER_MODEL_MAX, "model buffer size");
_Static_assert(AIK_SETUP_URL_MAX == OCC_PROVIDER_URL_MAX, "URL buffer size");

struct snapshot {
	struct stat dir, file;
	int dir_exists, file_exists;
};

static int folder(int parent, const char *name)
{
	struct stat st;
	int fd = openat(parent, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);

	if (fd >= 0 && (fstat(fd, &st) || st.st_uid != getuid() || (st.st_mode & 0022))) {
		close(fd);
		errno = EPERM;
		return -1;
	}
	return fd;
}

static int take_snapshot(int home, struct snapshot *out)
{
	int fd = folder(home, ".aikernel");

	memset(out, 0, sizeof(*out));
	if (fd < 0)
		return errno == ENOENT ? 0 : -1;
	out->dir_exists = 1;
	if (fstat(fd, &out->dir)) {
		close(fd);
		return -1;
	}
	int rc = fstatat(fd, "model.toml", &out->file, AT_SYMLINK_NOFOLLOW);
	int absent = rc && errno == ENOENT;

	close(fd);
	if (absent)
		return 0;
	if (rc || !S_ISREG(out->file.st_mode) || out->file.st_uid != getuid() ||
	    (out->file.st_mode & 0077) || out->file.st_nlink != 1 ||
	    out->file.st_size > CONFIG_LIMIT)
		return -1;
	out->file_exists = 1;
	return 0;
}

static int same_object(const struct stat *left, const struct stat *right)
{
	return left->st_dev == right->st_dev && left->st_ino == right->st_ino;
}

static int same_file(const struct stat *left, const struct stat *right)
{
	return same_object(left, right) && left->st_size == right->st_size &&
	       left->st_ctim.tv_sec == right->st_ctim.tv_sec && left->st_ctim.tv_nsec == right->st_ctim.tv_nsec &&
	       left->st_mtim.tv_sec == right->st_mtim.tv_sec && left->st_mtim.tv_nsec == right->st_mtim.tv_nsec;
}

static int unchanged(int home, const struct snapshot *before)
{
	struct snapshot current;

	return !take_snapshot(home, &current) && current.dir_exists == before->dir_exists &&
	       current.file_exists == before->file_exists &&
	       (!current.dir_exists || same_object(&current.dir, &before->dir)) &&
	       (!current.file_exists || same_file(&current.file, &before->file));
}

static int copy_config(int dir, int stage, const struct snapshot *snapshot)
{
	struct stat st;
	char buffer[4096];
	size_t total = 0;
	int rc = -1;
	int in = openat(dir, "model.toml", O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);

	if (in < 0)
		return -1;
	if (!fstat(in, &st) && same_file(&snapshot->file, &st)) {
		ssize_t got;

		while ((got = read(in, buffer, sizeof(buffer))) > 0) {
			total += (size_t)got;
			if (total > CONFIG_LIMIT)
				break;
			for (ssize_t off = 0; off < got;) {
				ssize_t n = write(stage, buffer + off, (size_t)(got - off));

				if (n < 0 && errno == EINTR)
					continue;
				if (n <= 0)
					goto cleanup;
				off += n;
			}
		}
		if (got == 0 && !fstat(in, &st) && same_file(&snapshot->file, &st))
			rc = 0;
	}
cleanup:
	explicit_bzero(buffer, sizeof(buffer));
	close(in);
	return rc;
}

static enum aik_setup_result save_model(int home, struct snapshot before, const occ_model_slot *slot)
{
	char temporary[100], path[80];
	struct stat opened;
	int config = -1, lock = -1, stage = -1;
	enum aik_setup_result result = AIK_SETUP_WRITE_FAILED;

	if (!unchanged(home, &before))
		return AIK_SETUP_STALE;
	if (!before.dir_exists && mkdirat(home, ".aikernel", 0700))
		return errno == EEXIST ? AIK_SETUP_STALE : AIK_SETUP_WRITE_FAILED;
	config = folder(home, ".aikernel");
	if (config < 0)
		return AIK_SETUP_UNSAFE;
	if (fstat(config, &opened))
		goto close_files;
	if (before.dir_exists && !same_object(&before.dir, &opened)) {
		result = AIK_SETUP_STALE;
		goto close_files;
	} else if (!before.dir_exists) {
		before.dir_exists = 1;
		before.dir = opened;
	}
	snprintf(path, sizeof(path), "/proc/self/fd/%d/model.toml", config);
	lock = occ_provider_toml_lock(path);
	if (lock < 0)
		goto close_files;
	if (!unchanged(home, &before)) {
		result = AIK_SETUP_STALE;
		goto close_files;
	}
	snprintf(temporary, sizeof(temporary), "/proc/self/fd/%d/.desktop-model.XXXXXX", config);
	stage = mkostemp(temporary, O_CLOEXEC);
	if (stage < 0)
		goto close_files;
	int copied = !before.file_exists || !copy_config(config, stage, &before);
	int close_failed = close(stage);

	if (copied && !close_failed && !occ_provider_toml_stage_active(temporary, slot)) {
		if (!unchanged(home, &before))
			result = AIK_SETUP_STALE;
		else if (!rename(temporary, path)) {
			(void)fsync(config);
			result = AIK_SETUP_APPLIED;
		}
	}
	if (result != AIK_SETUP_APPLIED)
		unlink(temporary);
close_files:
	if (lock >= 0)
		close(lock);
	close(config);
	return result;
}

static int plain(const char *text, size_t size, const char *forbidden)
{
	const char *end = memchr(text, 0, size);

	if (!end || end == text)
		return 0;
	for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
		if (*p < 33 || *p > 126 || strchr(forbidden, *p))
			return 0;
	return 1;
}

static int valid_url(const char *url)
{
	const char *host;
	char error[128];

	if (!plain(url, AIK_SETUP_URL_MAX, "\"\\@?#") || occ_provider_validate_url(url, error, sizeof(error)))
		return 0;
	if (!strncmp(url, "https://", 8))
		return url[8] && url[8] != '/';
	if (strncmp(url, "http://", 7))
		return 0;
	host = url + 7;
	return strcspn(host, ":/") == 9 && !memcmp(host, "127.0.0.1", 9);
}

static void ignore_event(const occ_event *event, void *unused)
{
	(void)event;
	(void)unused;
}

static int verify_model(const occ_model_slot *slot)
{
	occ_provider provider = {0};
	const occ_msg ping = { .role = OCC_ROLE_USER, .text = "ping" };
	occ_llm_req query = {
		.proto = slot->proto, .model = slot->model, .msgs = &ping, .nmsgs = 1,
		.gen = { .max_tokens = 1, .has_max_tokens = 1 },
	};

	provider.proto = slot->proto;
	strcpy(provider.name, slot_id);
	strcpy(provider.model, slot->model);
	strcpy(provider.base_url, slot->base_url);
	provider.api_key = slot->api_key;
	alarm(40);
	int rc = occ_llm_call(&provider, &query, ignore_event, NULL, NULL);
	alarm(0);
	return rc;
}

static void current_model(struct aik_setup_reply *reply, const char *model, const char *providers)
{
	occ_provider_config cfg;
	occ_provider resolved = {0};

	occ_provider_config_init(&cfg);
	if (!occ_provider_load_user_system(&cfg, NULL, model, OCC_MODELS_D_DIR, providers)) {
		const char *id = occ_provider_default_slot(&cfg);

		if (id && !occ_provider_resolve(&cfg, id, &resolved)) {
			reply->flags |= AIK_SETUP_CONFIGURED;
			if (resolved.api_key && resolved.api_key[0])
				reply->flags |= AIK_SETUP_HAS_KEY;
			reply->protocol = resolved.proto == OCC_PROTO_ANTHROPIC ?
				AIK_SETUP_ANTHROPIC : AIK_SETUP_OPENAI;
			if (plain(resolved.model, sizeof(resolved.model), "\"\\"))
				snprintf(reply->model, sizeof(reply->model), "%s", resolved.model);
		}
	}
	occ_provider_free(&resolved);
	occ_provider_config_free(&cfg);
}

static int setup_socket(void)
{
	struct ucred peer;
	struct sockaddr_storage address;
	socklen_t length = sizeof(address);
	socklen_t cred_len = sizeof(peer), type_len = sizeof(int);
	int type, nullfd;

	if (getuid() != geteuid() || getpeername(0, (struct sockaddr *)&address, &length) ||
	    address.ss_family != AF_UNIX ||
	    getsockopt(0, SOL_SOCKET, SO_TYPE, &type, &type_len) || type != SOCK_SEQPACKET ||
	    getsockopt(0, SOL_SOCKET, SO_PEERCRED, &peer, &cred_len) || peer.uid != getuid() ||
	    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0))
		return -1;
	nullfd = open("/dev/null", O_WRONLY | O_CLOEXEC);
	if (nullfd < 0)
		return -1;
	int ok = dup2(nullfd, STDOUT_FILENO) >= 0 && dup2(nullfd, STDERR_FILENO) >= 0;

	if (nullfd > STDERR_FILENO)
		close(nullfd);
	return ok ? 0 : -1;
}

static int read_request(struct aik_setup_request *request)
{
	return recv(0, request, sizeof(*request), MSG_TRUNC) == sizeof(*request) &&
	       request->version == AIK_SETUP_VERSION;
}

static int reply_to_desktop(const struct aik_setup_reply *reply)
{
	return send(0, reply, sizeof(*reply), MSG_NOSIGNAL) == sizeof(*reply) ? 0 : 1;
}

/* ---- B5 后半：模型配置审计（APPLY 尝试恰一行） ---- */

enum { MODEL_AUDIT_MAX = 240 };

static const char *setup_result_name(enum aik_setup_result result)
{
	switch (result) {
	case AIK_SETUP_APPLIED:
		return "applied";
	case AIK_SETUP_STALE:
		return "stale";
	case AIK_SETUP_UNSAFE:
		return "unsafe";
	default:
		return "write-failed";
	}
}

/* 净化 + 截断到 cap-1 字节（C0/DEL→空格；模型名/URL 已由 plain/
 * valid_url 校验为可打印 ASCII，逐字节截断不切多字节）。 */
static void model_audit_copy(char *out, size_t cap, const char *src)
{
	size_t n = 0;

	for (; src && src[n] && n + 1 < cap; n++)
		out[n] = ((unsigned char)src[n] < 0x20 ||
			  (unsigned char)src[n] == 0x7f) ? ' ' : src[n];
	out[n] = '\0';
}

/* APPLY 收到且 save_model 已调用后写审计一行：
 * tool=model_configure args=model=<名>;url=<url>;protocol=<openai|
 * anthropic>（≤240B，绝不含 key） result=applied|stale|write-failed|
 * unsafe confirm=desktop。此入口在 main 的 policy 初始化之前，
 * 审计前显式 ai_policy_init（幂等）。 */
static void model_config_audit(const struct aik_setup_request *request,
			       enum aik_setup_result result)
{
	char digest[MODEL_AUDIT_MAX + 1], raw[MODEL_AUDIT_MAX * 2 + 64];
	const char *proto = request->protocol == AIK_SETUP_ANTHROPIC ?
		"anthropic" : "openai";

	snprintf(raw, sizeof(raw), "model=%s;url=%s;protocol=%s",
		 request->model, request->url, proto);
	model_audit_copy(digest, sizeof(digest), raw);
	(void)ai_policy_init(NULL);
	(void)ai_policy_audit_ex(getuid(), ai_policy_mode_for_uid(getuid()),
				 "model_configure", digest,
				 setup_result_name(result), NULL, NULL,
				 "desktop");
}

int occ_desktop_model_setup(const char *model, const char *providers)
{
	struct aik_setup_request request = {0}, apply = {0};
	struct aik_setup_reply reply = { .version = AIK_SETUP_VERSION, .result = AIK_SETUP_INVALID };
	struct snapshot before;
	const char *path = getenv("HOME"), *override = getenv("OCC_MODEL_TOML");
	int home = -1, rc = 1;

	if (setup_socket() || !read_request(&request))
		goto cleanup;
	umask(0077);
	if (!override || !*override) {
		if (path && path[0] == '/')
			home = folder(AT_FDCWD, path);
	}
	if (request.operation == AIK_SETUP_STATUS) {
		reply.result = AIK_SETUP_VIEW;
		if (override && *override) {
			reply.flags = AIK_SETUP_MANAGED;
		} else if (home >= 0 && !take_snapshot(home, &before)) {
			reply.flags = AIK_SETUP_WRITABLE;
			current_model(&reply, model, providers);
		}
	} else if (request.operation == AIK_SETUP_TEST) {
		occ_model_slot slot = {0};
		struct pollfd ready = { .fd = 0, .events = POLLIN };

		if (home < 0 || take_snapshot(home, &before)) {
			reply.result = AIK_SETUP_UNSAFE;
			goto respond;
		}
		if ((request.protocol != AIK_SETUP_OPENAI && request.protocol != AIK_SETUP_ANTHROPIC) ||
		    !plain(request.model, sizeof(request.model), "\"\\#") ||
		    !plain(request.key, sizeof(request.key), "\"\\#$" "{}") || !valid_url(request.url))
			goto respond;
		slot.proto = request.protocol == AIK_SETUP_ANTHROPIC ?
			OCC_PROTO_ANTHROPIC : OCC_PROTO_OPENAI_COMPAT;
		strcpy(slot.id, slot_id);
		strcpy(slot.provider_type, occ_protocol_name(slot.proto));
		strcpy(slot.base_url, request.url);
		strcpy(slot.model, request.model);
		slot.api_key = request.key;
		if (verify_model(&slot)) {
			reply.result = AIK_SETUP_PROBE_FAILED;
			goto respond;
		}
		reply.result = AIK_SETUP_TESTED;
		if (reply_to_desktop(&reply) || poll(&ready, 1, 300000) != 1 ||
		    !read_request(&apply) || apply.operation != AIK_SETUP_APPLY)
			goto cleanup;
		reply.result = save_model(home, before, &slot);
		/* B5 后半：APPLY 尝试恰一行审计（args 只含 name/url/
		 * protocol，绝不落 key；结果如实映射 save_model） */
		model_config_audit(&request, (enum aik_setup_result)reply.result);
		if (reply.result == AIK_SETUP_APPLIED) {
			reply.flags = AIK_SETUP_WRITABLE | AIK_SETUP_CONFIGURED | AIK_SETUP_HAS_KEY;
			reply.protocol = request.protocol;
			strcpy(reply.model, slot.model);
		}
	}
respond:
	rc = reply_to_desktop(&reply);
cleanup:
	if (home >= 0)
		close(home);
	explicit_bzero(&request, sizeof(request));
	explicit_bzero(&apply, sizeof(apply));
	return rc;
}
