/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_settings.c - B3（PL-3 §4.13）用户设置模块单测
 *
 * 只链 occ_settings.o（不链 occ 二进制/数据库/SME/ac）。覆盖：
 *   缺省 on · 写 off 后重读（新 init=重启）仍 off · 文件 0600 ·
 *   原子写失败（临时名被占/路径落在普通文件下）返回 -1 且旧值旧文件
 *   不动 · 坏文件=缺省 on+load_error · 审计字段（old/new/source/result）·
 *   OCC_SETTINGS_PATH 覆盖 · 解析矩阵（/autocompact、/memory）。
 *
 * HOME 每次 setenv 到 /tmp/occ-b3set-<pid>/home（隔离）；OCC_SETTINGS_PATH
 * 按用例显式设/清。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "occ_core/occ_settings.h"

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static char g_root[300];
static char g_home[340];
static char g_path[600];	/* 缺省设置文件 */
static char g_audit[640];

static int write_text(const char *path, const char *s)
{
	FILE *f = fopen(path, "w");

	if (!f)
		return -1;
	fputs(s, f);
	fclose(f);
	return 0;
}

static int file_read(const char *path, char *buf, size_t cap)
{
	FILE *f = fopen(path, "r");
	size_t n;

	if (!f)
		return -1;
	n = fread(buf, 1, cap - 1, f);
	fclose(f);
	buf[n] = '\0';
	return (int)n;
}

static int file_has(const char *path, const char *needle)
{
	char b[8192];

	if (file_read(path, b, sizeof(b)) < 0)
		return 0;
	return strstr(b, needle) != NULL;
}

static int mode_of(const char *path)
{
	struct stat st;

	if (stat(path, &st) != 0)
		return -1;
	return (int)(st.st_mode & 0777);
}

static int is_dir(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int audit_lines(const char *path)
{
	FILE *f = fopen(path, "r");
	char line[1024];
	int n = 0;

	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f))
		n++;
	fclose(f);
	return n;
}

int main(void)
{
	char err[256], buf[4096], p2[600], p3[704], p4[640];
	char before[8192], after[8192];
	char tmpdir[700];
	int act, n0;

	snprintf(g_root, sizeof(g_root), "/tmp/occ-b3set-%d", (int)getpid());
	snprintf(g_home, sizeof(g_home), "%s/home", g_root);
	if (mkdir(g_root, 0755) != 0 || mkdir(g_home, 0700) != 0) {
		printf("FAIL fixture mkdir\n");
		return 1;
	}
	snprintf(g_path, sizeof(g_path), "%s/.occ/settings.toml", g_home);
	snprintf(g_audit, sizeof(g_audit), "%s/.occ/settings.audit", g_home);
	setenv("HOME", g_home, 1);
	unsetenv("OCC_SETTINGS_PATH");

	/* ---- 1. 缺省 on；目录 0700；文件缺失不算错误 ---- */
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == 0, "init-missing-ok");
	OK(occ_settings_autocompact() == 1, "default-autocompact-on");
	OK(occ_settings_memory_write() == 1, "default-memory-on");
	OK(occ_settings_load_error(buf, sizeof(buf)) == 0,
	   "missing-no-load-error");
	snprintf(buf, sizeof(buf), "%s/.occ", g_home);
	OK(is_dir(buf) && mode_of(buf) == 0700, "settings-dir-0700");

	/* ---- 2. 写 off → 文件 0600/内容 → 重读（模拟重启）仍 off ---- */
	OK(occ_settings_set("autocompact", 0, "/autocompact", err,
			    sizeof(err)) == 0, "set-autocompact-off");
	OK(occ_settings_autocompact() == 0, "set-autocompact-memory");
	OK(mode_of(g_path) == 0600, "settings-file-0600");
	OK(file_has(g_path, "# OCC 用户设置") &&
	   file_has(g_path, "autocompact = false") &&
	   file_has(g_path, "memory_write = true"), "settings-content");
	occ_settings_test_reset();	/* 新 init = 重启 */
	OK(occ_settings_init(err, sizeof(err)) == 0, "reinit-ok");
	OK(occ_settings_autocompact() == 0, "restart-keeps-off");
	OK(occ_settings_memory_write() == 1, "restart-keeps-memory-on");

	/* ---- 3. 审计：一行、全字段；no-op 无审计 ---- */
	OK(audit_lines(g_audit) == 1, "audit-one-line");
	OK(file_has(g_audit, "event=settings") &&
	   file_has(g_audit, "name=autocompact") &&
	   file_has(g_audit, "old=on") &&
	   file_has(g_audit, "new=off") &&
	   file_has(g_audit, "source=/autocompact") &&
	   file_has(g_audit, "result=ok") &&
	   file_has(g_audit, "ts=") && file_has(g_audit, "uid="),
	   "audit-fields");
	n0 = audit_lines(g_audit);
	OK(occ_settings_set("autocompact", 0, "/autocompact", err,
			    sizeof(err)) == 1, "noop-returns-1");
	OK(audit_lines(g_audit) == n0, "noop-no-audit");

	/* ---- 4. memory_write 独立持久化；审计文件强制回 0600 ---- */
	OK(chmod(g_audit, 0644) == 0, "fixture-audit-wide-mode");
	OK(mode_of(g_audit) == 0644, "fixture-audit-wide-mode-readback");
	OK(occ_settings_set("memory_write", 0, "/memory", err,
			    sizeof(err)) == 0, "set-memory-off");
	OK(mode_of(g_audit) == 0600, "audit-mode-forced-0600");
	OK(occ_settings_memory_write() == 0, "set-memory-memory");
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == 0, "reinit2-ok");
	OK(occ_settings_memory_write() == 0, "restart-keeps-memory-off");
	OK(occ_settings_autocompact() == 0, "restart-keeps-auto-off");
	OK(file_has(g_audit, "name=memory_write") &&
	   file_has(g_audit, "source=/memory") &&
	   file_has(g_audit, "old=on") && file_has(g_audit, "new=off"),
	   "memory-audit-fields");

	/* ---- 5. 原子写失败：临时名被目录占住 → -1/旧值旧文件不动 ---- */
	snprintf(tmpdir, sizeof(tmpdir), "%s.tmp.%ld", g_path, (long)getpid());
	OK(mkdir(tmpdir, 0700) == 0, "fixture-temp-dir");
	if (file_read(g_path, before, sizeof(before)) < 0) {
		printf("FAIL fixture read old settings\n");
		return 1;
	}
	n0 = audit_lines(g_audit);
	OK(occ_settings_set("autocompact", 1, "/autocompact", err,
			    sizeof(err)) == -1, "atomic-fail-returns-1");
	OK(occ_settings_autocompact() == 0, "atomic-fail-keeps-old-value");
	if (file_read(g_path, after, sizeof(after)) < 0) {
		printf("FAIL read settings after failure\n");
		return 1;
	}
	OK(strcmp(before, after) == 0, "atomic-fail-old-file-intact");
	OK(audit_lines(g_audit) == n0 + 1, "atomic-fail-audited");
	OK(file_has(g_audit, "new=on") &&
	   file_has(g_audit, "result=write-failed"),
	   "atomic-fail-audit-result");
	(void)rmdir(tmpdir);

	/* ---- 6. 路径落在普通文件下：初始化/写入均失败，值保留缺省 ---- */
	snprintf(p2, sizeof(p2), "%s/plainfile", g_root);
	OK(write_text(p2, "x\n") == 0, "fixture-plainfile");
	snprintf(p3, sizeof(p3), "%s/settings.toml", p2);
	setenv("OCC_SETTINGS_PATH", p3, 1);
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == -1, "bad-path-init--1");
	OK(occ_settings_autocompact() == 1 &&
	   occ_settings_memory_write() == 1, "bad-path-defaults-on");
	OK(occ_settings_set("autocompact", 0, "/autocompact", err,
			    sizeof(err)) == -1, "bad-path-set--1");
	OK(occ_settings_autocompact() == 1, "bad-path-value-kept");
	unsetenv("OCC_SETTINGS_PATH");

	/* ---- 7. 语法容忍：空行/#注释/未知键；坏值=缺省 on+load_error ---- */
	OK(write_text(g_path,
		      "# comment\n\n"
		      "unknown_key = whatever\n"
		      "autocompact = off\n") == 0, "fixture-tolerant");
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == 0, "tolerant-init-ok");
	OK(occ_settings_autocompact() == 0, "tolerant-value-read");
	OK(occ_settings_memory_write() == 1, "tolerant-default-memory");
	OK(occ_settings_load_error(buf, sizeof(buf)) == 0,
	   "tolerant-no-load-error");

	OK(write_text(g_path, "autocompact = maybe\n") == 0,
	   "fixture-bad-value");
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == -1, "bad-file-init--1");
	OK(occ_settings_autocompact() == 1 &&
	   occ_settings_memory_write() == 1, "bad-file-defaults-on");
	OK(occ_settings_load_error(buf, sizeof(buf)) == -1 &&
	   strstr(buf, "语法") != NULL, "bad-file-load-error-human");
	OK(occ_settings_autocompact() == 1, "bad-file-getter-default");

	OK(write_text(g_path, "oops no equals\n") == 0, "fixture-bad-syntax");
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == -1, "bad-syntax-init--1");
	OK(occ_settings_load_error(buf, sizeof(buf)) == -1 &&
	   strstr(buf, "语法") != NULL, "bad-syntax-load-error");

	/* ---- 8. OCC_SETTINGS_PATH 覆盖（独立目录/审计） ---- */
	snprintf(p4, sizeof(p4), "%s/custom", g_root);
	OK(mkdir(p4, 0700) == 0, "fixture-custom-dir");
	snprintf(p3, sizeof(p3), "%s/settings.toml", p4);
	setenv("OCC_SETTINGS_PATH", p3, 1);
	occ_settings_test_reset();
	OK(occ_settings_init(err, sizeof(err)) == 0, "override-init-ok");
	OK(occ_settings_autocompact() == 1, "override-defaults");
	OK(file_read(g_path, before, sizeof(before)) > 0,
	   "fixture-default-untouched-read");
	OK(occ_settings_set("memory_write", 0, "/memory", err,
			    sizeof(err)) == 0, "override-set-ok");
	OK(mode_of(p3) == 0600, "override-file-0600");
	OK(file_has(p3, "memory_write = false"), "override-content");
	{
		char aud2[700];

		snprintf(aud2, sizeof(aud2), "%s/settings.audit", p4);
		OK(audit_lines(aud2) == 1 &&
		   file_has(aud2, "source=/memory") &&
		   file_has(aud2, "result=ok"), "override-audit");
	}
	OK(file_read(g_path, after, sizeof(after)) > 0 &&
	   strcmp(before, after) == 0, "override-default-file-unchanged");
	unsetenv("OCC_SETTINGS_PATH");

	/* ---- 9. 解析矩阵 ---- */
	OK(occ_settings_parse_autocompact(NULL, &act, err, sizeof(err)) == 0 &&
	   act == 0, "parse-auto-null-status");
	OK(occ_settings_parse_autocompact("", &act, err, sizeof(err)) == 0 &&
	   act == 0, "parse-auto-empty-status");
	OK(occ_settings_parse_autocompact("status", &act, err, sizeof(err)) ==
	   0 && act == 0, "parse-auto-status");
	OK(occ_settings_parse_autocompact(" on ", &act, err, sizeof(err)) ==
	   0 && act == 1, "parse-auto-on");
	OK(occ_settings_parse_autocompact("off", &act, err, sizeof(err)) ==
	   0 && act == 2, "parse-auto-off");
	OK(occ_settings_parse_autocompact("junk", &act, err, sizeof(err)) ==
	   -1, "parse-auto-junk");
	OK(occ_settings_parse_autocompact("on extra", &act, err,
					  sizeof(err)) == -1,
	   "parse-auto-extra");

	OK(occ_settings_parse_memory(NULL, &act, err, sizeof(err)) == 0 &&
	   act == 0, "parse-mem-null-status");
	OK(occ_settings_parse_memory("", &act, err, sizeof(err)) == 0 &&
	   act == 0, "parse-mem-empty-status");
	OK(occ_settings_parse_memory("status", &act, err, sizeof(err)) == 0 &&
	   act == 0, "parse-mem-status");
	OK(occ_settings_parse_memory("write on", &act, err, sizeof(err)) ==
	   0 && act == 1, "parse-mem-write-on");
	OK(occ_settings_parse_memory("write off", &act, err, sizeof(err)) ==
	   0 && act == 2, "parse-mem-write-off");
	OK(occ_settings_parse_memory("off", &act, err, sizeof(err)) == 0 &&
	   act == 3, "parse-mem-reject-off");
	OK(occ_settings_parse_memory("on", &act, err, sizeof(err)) == 0 &&
	   act == 3, "parse-mem-reject-on");
	OK(occ_settings_parse_memory("write", &act, err, sizeof(err)) == 0 &&
	   act == 4, "parse-mem-write-usage");
	OK(occ_settings_parse_memory("write bogus", &act, err,
				     sizeof(err)) == 0 && act == 4,
	   "parse-mem-write-junk-usage");
	OK(occ_settings_parse_memory("junk", &act, err, sizeof(err)) == -1,
	   "parse-mem-junk");

	/* ---- 10. 时间格式化：B 路 *ts=epoch 毫秒（/1000，TZ 无关） ---- */
	occ_settings_fmt_local_ts(1700000000000LL, buf, sizeof(buf));
	OK(strstr(buf, "2023") != NULL &&
	   strcmp(buf, "未知时间") != 0, "fmt-ms-local-year");
	OK(strlen(buf) == 19 && buf[4] == '-' && buf[10] == ' ' &&
	   buf[13] == ':', "fmt-ms-shape");
	occ_settings_fmt_local_ts(0, buf, sizeof(buf));
	OK(strcmp(buf, "未知时间") == 0, "fmt-zero-unknown");
	occ_settings_fmt_local_ts(-1700000000000LL, buf, sizeof(buf));
	OK(strcmp(buf, "未知时间") == 0, "fmt-negative-unknown");

	/* ---- 11. LD-01：permission_mode（缺=auto 坏=readonly；同档
	 * 空操作不写盘不审计；三键整文件重写互不丢键） ---- */
	{
		char perm[16];

		/* 11a. 文件缺失 → auto（新装默认），不算 load_error */
		occ_settings_test_reset();
		unlink(g_path);
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-missing-init");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "auto") == 0, "perm-missing-auto");
		OK(occ_settings_load_error(buf, sizeof(buf)) == 0,
		   "perm-missing-no-error");

		/* 11b. 旧版文件（只有两键）→ 缺键=auto */
		occ_settings_test_reset();
		write_text(g_path, "autocompact = false\nmemory_write = false\n");
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-oldfile-init");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "auto") == 0, "perm-oldfile-auto");
		OK(occ_settings_autocompact() == 0 &&
		   occ_settings_memory_write() == 0, "perm-oldfile-bools");

		/* 11c. 合法值三档：带引号/裸串都收 */
		occ_settings_test_reset();
		write_text(g_path, "permission_mode = \"full\"\n");
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-full-init");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "full") == 0, "perm-full-quoted");
		occ_settings_test_reset();
		write_text(g_path, "permission_mode = readonly\n");
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-ro-init");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "readonly") == 0, "perm-ro-bare");

		/* 11d. 值非法 → readonly（最窄）+ load_error（不得放宽） */
		occ_settings_test_reset();
		write_text(g_path, "permission_mode = \"askk\"\n");
		OK(occ_settings_init(err, sizeof(err)) == -1,
		   "perm-bad-value-rc");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "readonly") == 0, "perm-bad-value-readonly");
		OK(occ_settings_load_error(buf, sizeof(buf)) != 0 &&
		   strstr(buf, "permission_mode") != NULL,
		   "perm-bad-value-load-error");

		/* 11e. 语法坏（缺 '='）→ readonly */
		occ_settings_test_reset();
		write_text(g_path, "permission_mode is broken here\n");
		OK(occ_settings_init(err, sizeof(err)) == -1,
		   "perm-bad-syntax-rc");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "readonly") == 0, "perm-bad-syntax-readonly");

		/* 11f. 文件不可读（000）→ readonly */
		occ_settings_test_reset();
		write_text(g_path, "permission_mode = \"auto\"\n");
		OK(chmod(g_path, 0000) == 0, "perm-unreadable-fixture");
		OK(occ_settings_init(err, sizeof(err)) == -1,
		   "perm-unreadable-rc");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "readonly") == 0, "perm-unreadable-readonly");
		OK(chmod(g_path, 0600) == 0, "perm-unreadable-restore");

		/* 11g. setter 往返：full 落盘 0600 + 审计行（档位串 old/new）；
		 * 重启（reinit）保持；同档=1 无写无审计（E） */
		occ_settings_test_reset();
		unlink(g_path);
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-set-init");
		OK(occ_settings_set_permission_mode("full", "tui", err,
						    sizeof(err)) == 0,
		   "perm-set-full");
		OK(mode_of(g_path) == 0600, "perm-set-0600");
		OK(file_has(g_path, "permission_mode = \"full\"") &&
		   file_has(g_path, "autocompact = true") &&
		   file_has(g_path, "memory_write = true"),
		   "perm-set-content");
		OK(file_has(g_audit, "name=permission_mode old=auto new=full "
			    "source=tui result=ok"), "perm-set-audit");
		{
			int n0 = audit_lines(g_audit);

			OK(occ_settings_set_permission_mode("full", "desktop",
							    err,
							    sizeof(err)) == 1,
			   "perm-set-same-rc1");
			OK(audit_lines(g_audit) == n0,
			   "perm-set-same-no-audit");
			OK(file_read(g_path, before, sizeof(before)) > 0,
			   "perm-set-same-read");
		}
		occ_settings_test_reset();
		OK(occ_settings_init(err, sizeof(err)) == 0,
		   "perm-restart-init");
		OK(occ_settings_permission_mode(perm, sizeof(perm)) == 0 &&
		   strcmp(perm, "full") == 0, "perm-restart-keeps-full");

		/* 11h. 非法 setter 入参 → -1（旧值/旧文件不动） */
		OK(occ_settings_set_permission_mode("root", "tui", err,
						    sizeof(err)) == -1,
		   "perm-set-invalid-rc");
		OK(occ_settings_set_permission_mode(NULL, "tui", err,
						    sizeof(err)) == -1,
		   "perm-set-null-rc");
		OK(file_read(g_path, after, sizeof(after)) > 0 &&
		   strcmp(before, after) == 0, "perm-set-invalid-noop");

		/* 11i. 布尔 setter 整文件重写不丢档位键 */
		OK(occ_settings_set("autocompact", 0, "/autocompact", err,
				    sizeof(err)) == 0, "perm-bool-set");
		OK(file_has(g_path, "permission_mode = \"full\"") &&
		   file_has(g_path, "autocompact = false"),
		   "perm-bool-keeps-tier");

		/* 11j. OCC_SETTINGS_PATH 覆盖面同样新键可用 */
		occ_settings_test_reset();
		setenv("OCC_SETTINGS_PATH", p3, 1);
		OK(occ_settings_init(err, sizeof(err)) == 0, "perm-ovr-init");
		OK(occ_settings_set_permission_mode("readonly", "/permission",
						    err, sizeof(err)) == 0,
		   "perm-ovr-set");
		OK(file_has(p3, "permission_mode = \"readonly\""),
		   "perm-ovr-content");
		unsetenv("OCC_SETTINGS_PATH");
		occ_settings_test_reset();
	}

	printf("test_settings: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
