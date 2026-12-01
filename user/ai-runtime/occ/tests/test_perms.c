/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_perms.c - B5-3 §7：~/.occ 新建路径权限（0700/0600）与存量不动
 *
 * 口径（用户已拍板）：只收紧「以后新建」的创建模式；既有目录/文件
 * 一律不 chmod、不迁移、不读内容。本测试在 umask(002) 下：
 *   1) 全新 HOME：db/会话目录、trace、telemetry、transcript 的首次
 *      创建 → 目录 0700、文件 0600；
 *   2) 预置存量：0755 目录 / 0644 文件，再触发同类写入 → 权限位原样。
 *
 * 直接调生产 API（occ_db_open / occ_trace_tool / occ_telemetry_* /
 * occ_ac_transcript），零真网、零真 LLM。
 */
#define _DEFAULT_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "occ_core/occ_ac.h"
#include "occ_core/occ_session.h"
#include "occ_core/occ_telemetry.h"
#include "occ_core/occ_tokens.h"
#include "occ_tools/occ_tools.h"

static int n_fail;
static int n_ok;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static const char *jp(char *buf, size_t cap, const char *a, const char *b)
{
	snprintf(buf, cap, "%s%s", a, b);
	return buf;
}

/* 权限位（含 suid 等）：不存在/stat 失败 = -1 */
static int mode_of(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0 ? (int)(st.st_mode & 07777) : -1;
}

static int mkfile(const char *path, mode_t mode, const char *text)
{
	size_t len = strlen(text);
	ssize_t n;
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);

	if (fd < 0)
		return -1;
	n = write(fd, text, len);
	close(fd);
	return n == (ssize_t)len ? 0 : -1;
}

/* 递归找 dir 下 prefix 开头、.parquet 结尾的文件（index 不算） */
static int find_parquet(const char *dir, const char *prefix, char *out,
			size_t cap)
{
	DIR *d = opendir(dir);
	struct dirent *e;

	if (!d)
		return -1;
	while ((e = readdir(d))) {
		char p[1100];
		struct stat st;
		size_t nl;

		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue;
		if (snprintf(p, sizeof(p), "%s/%s", dir, e->d_name) >=
		    (int)sizeof(p))
			continue;
		if (stat(p, &st) != 0)
			continue;
		if (S_ISDIR(st.st_mode)) {
			if (find_parquet(p, prefix, out, cap) == 0) {
				closedir(d);
				return 0;
			}
			continue;
		}
		nl = strlen(e->d_name);
		if (!strncmp(e->d_name, prefix, strlen(prefix)) && nl > 8 &&
		    !strcmp(e->d_name + nl - 8, ".parquet")) {
			snprintf(out, cap, "%s", p);
			closedir(d);
			return 0;
		}
	}
	closedir(d);
	return -1;
}

int main(void)
{
	char home_a[] = "/tmp/occ_perms_a_XXXXXX";
	char home_b[] = "/tmp/occ_perms_b_XXXXXX";
	char p[1200], parquet[1200];
	char err[256];
	char cmd[1300];
	mode_t old_umask;
	occ_db *db;

	unsetenv("OCC_TRACE_DIR");
	unsetenv("OCC_SESSIONS_DIR");
	unsetenv("OCC_PARQUET_ROOT");
	unsetenv("OCC_PARQUET");

	/* 生产默认 umask 常见值；创建模式不得依赖 umask=022 才安全 */
	old_umask = umask(002);

	if (!mkdtemp(home_a) || !mkdtemp(home_b)) {
		printf("mkdtemp failed\n");
		umask(old_umask);
		return 2;
	}

	/* ================= 1) 全新 HOME：新建面 0700/0600 ================= */
	setenv("HOME", home_a, 1);

	/* 1a) session.c：开库时递归建 ~/.occ（mkdirs_private=0700） */
	db = occ_db_open(NULL, err, sizeof(err));
	OK(db != NULL, "new-home-db-open");
	if (db)
		occ_db_close(db);
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ")) == 0700,
	   "new-home-occ-dir-0700");
	/* 1a2) session.c：新建库文件 0600（B5-3 主会话补） */
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ/sessions.db")) == 0600,
	   "new-db-file-0600");

	/* 1b) trace.c：目录 0700、jsonl 0600 */
	OK(occ_trace_tool(NULL, "ses_new", "msg_1", "read", "{}", 0, 1, 2) == 0,
	   "new-trace-write");
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ/trace")) == 0700,
	   "new-trace-dir-0700");
	OK(mode_of(jp(p, sizeof(p), home_a,
		      "/.occ/trace/ses_new.jsonl")) == 0600,
	   "new-trace-file-0600");

	/* 1c) occ_telemetry.c：目录 0700、parquet 文件 0600 */
	OK(occ_telemetry_turn("ses_tel", 10, 1, "stop", 0, 0) == 0,
	   "new-telemetry-turn");
	OK(occ_telemetry_flush() >= 0, "new-telemetry-flush");
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ/telemetry")) == 0700,
	   "new-telemetry-root-0700");
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ/telemetry/telemetry")) ==
	   0700, "new-telemetry-subdir-0700");
	parquet[0] = '\0';
	OK(find_parquet(jp(p, sizeof(p), home_a, "/.occ/telemetry"), "ai_",
			parquet, sizeof(parquet)) == 0 && parquet[0] != '\0',
	   "new-telemetry-parquet-exists");
	OK(parquet[0] != '\0' && mode_of(parquet) == 0600,
	   "new-telemetry-parquet-0600");

	/* 1d) occ_ac.c：sessions 目录 0700、transcript 0600 */
	OK(occ_ac_transcript("ses_ac", "user", "hello", NULL, NULL) == 0,
	   "new-transcript-write");
	OK(mode_of(jp(p, sizeof(p), home_a, "/.occ/sessions")) == 0700,
	   "new-sessions-dir-0700");
	OK(mode_of(jp(p, sizeof(p), home_a,
		      "/.occ/sessions/ses_ac.jsonl")) == 0600,
	   "new-transcript-file-0600");

	/* 1e) 同目录下的存量 0644 文件：追加后权限原样 */
	mkfile(jp(p, sizeof(p), home_a, "/.occ/sessions/legacy_ac.jsonl"),
	       0644, "{\"legacy\":true}\n");
	OK(occ_ac_transcript("legacy_ac", "user", "again", NULL, NULL) == 0,
	   "legacy-transcript-write");
	OK(mode_of(jp(p, sizeof(p), home_a,
		      "/.occ/sessions/legacy_ac.jsonl")) == 0644,
	   "legacy-transcript-file-0644-kept");

	/* ============ 2) 预置存量：0755 目录 / 0644 文件不动 ============ */
	mkdir(jp(p, sizeof(p), home_b, "/.occ"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/trace"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/sessions"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/telemetry"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/telemetry/telemetry"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/telemetry/decisions"), 0755);
	mkdir(jp(p, sizeof(p), home_b, "/.occ/telemetry/models"), 0755);
	mkfile(jp(p, sizeof(p), home_b, "/.occ/trace/legacy.jsonl"), 0644,
	       "{\"legacy\":true}\n");
	mkfile(jp(p, sizeof(p), home_b, "/.occ/sessions/legacy.jsonl"), 0644,
	       "{\"legacy\":true}\n");
	mkfile(jp(p, sizeof(p), home_b,
		  "/.occ/telemetry/telemetry/legacy.parquet"), 0644, "x");

	setenv("HOME", home_b, 1);

	/* 2a) trace：新文件 0600，但 0755 目录 / 0644 存量文件不 chmod */
	OK(occ_trace_tool(NULL, "ses_old", "msg_2", "read", "{}", 0, 1, 2) == 0,
	   "legacy-trace-write");
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ")) == 0755,
	   "legacy-occ-dir-0755-kept");
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ/trace")) == 0755,
	   "legacy-trace-dir-0755-kept");
	OK(mode_of(jp(p, sizeof(p), home_b,
		      "/.occ/trace/legacy.jsonl")) == 0644,
	   "legacy-trace-file-0644-kept");
	OK(mode_of(jp(p, sizeof(p), home_b,
		      "/.occ/trace/ses_old.jsonl")) == 0600,
	   "legacy-root-new-file-0600");

	/* 2b) telemetry：既有 0755 根/子目录不动；新 parquet 仍 0600 */
	OK(occ_telemetry_turn("ses_old", 20, 1, "stop", 0, 0) == 0,
	   "legacy-telemetry-turn");
	OK(occ_telemetry_flush() >= 0, "legacy-telemetry-flush");
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ/telemetry")) == 0755,
	   "legacy-telemetry-root-0755-kept");
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ/telemetry/telemetry")) ==
	   0755, "legacy-telemetry-subdir-0755-kept");
	OK(mode_of(jp(p, sizeof(p), home_b,
		      "/.occ/telemetry/telemetry/legacy.parquet")) == 0644,
	   "legacy-telemetry-file-0644-kept");
	parquet[0] = '\0';
	(void)find_parquet(jp(p, sizeof(p), home_b, "/.occ/telemetry"), "ai_",
			   parquet, sizeof(parquet));
	OK(parquet[0] != '\0' && mode_of(parquet) == 0600,
	   "legacy-root-new-parquet-0600");

	/* 2c) session.c：~/.occ 已存在 0755 → 开库不得改目录权限 */
	db = occ_db_open(NULL, err, sizeof(err));
	OK(db != NULL, "legacy-home-db-open");
	if (db)
		occ_db_close(db);
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ")) == 0755,
	   "legacy-occ-dir-0755-kept-after-db");
	OK(mode_of(jp(p, sizeof(p), home_b, "/.occ/sessions")) == 0755,
	   "legacy-sessions-dir-0755-kept");

	umask(old_umask);
	snprintf(cmd, sizeof(cmd), "rm -rf '%s' '%s'", home_a, home_b);
	if (system(cmd) != 0) {
		/* 尽力清理 */
	}
	printf("test_perms: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
