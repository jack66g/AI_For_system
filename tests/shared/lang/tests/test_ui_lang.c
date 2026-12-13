/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_ui_lang.c - ui_lang 共享语言开关单测（P0 A 部；R2 按原因码补齐）
 *
 * 只链 ui_lang.o（libc-only）。覆盖：
 *   normalize（大小写/首尾空白/NULL/空/未知）· 文件解析矩阵（注释/
 *   空行/未知键/行首尾空白/非法值/空文件/缺失/不可读/多 lang 行取
 *   第一个合法值）· 优先级全序（env > 用户 > 系统 > zh）· OCC_LANG
 *   快照（init 后 setenv 不影响；非法 env 落下一级）·
 *   UI_LANG_CONF/UI_LANG_USER_CONF 路径覆盖 · 原子写（rename 后无临时
 *   文件残留；权限位 0644；父目录补建只建缺的层——目录位沿用户
 *   umask（合理），断言只钉属主 rwx；目录里既有文件不动）· 原因码逐个：
 *     UI_LANG_ERR_VALUE（非法 lang）
 *     UI_LANG_ERR_PATH（HOME 未设置，err=="HOME"）
 *     UI_LANG_ERR_DIR（父路径中间是普通文件，err 含 "Not a directory"）
 *     UI_LANG_ERR_WRITE（只读目录 EACCES，err 含 "Permission denied"）
 *   · 超长行（≥511 字节，fgets 一口读不完）整行丢弃：跨块片段（含
 *     注释行尾的 "lang = en"）不生效，随后的合法行照常解析。
 *   · 残留临时文件：文件名含本进程 pid，活进程 pid 唯一——不论新旧
 *     （utime 拨旧 120s 与全新各测一条）都视为残留，清掉重写成功。
 *   （euid==0 时内核放行 EACCES，对应用例诚实 SKIP。）
 *
 * 隔离：全部文件面在 /tmp/ui-lang-<pid>/ 下（HOME/UI_LANG_CONF/
 * UI_LANG_USER_CONF 指进去），退出前清场；不碰真实 ~/.aikernel。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>

#include "ui_lang.h"

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static char g_root[64];
static char g_home[96];
static char g_syspath[96];
static char g_userpath[96];

static void set_env(const char *name, const char *value)
{
	if (value)
		setenv(name, value, 1);
	else
		unsetenv(name);
}

/* 每个用例独立复位：临时根重建 + 环境干净 + 快照复位 */
static void fresh(int with_home, int with_sys, int with_user)
{
	char cmd[256];

	snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s/home/.aikernel",
		 g_root, g_root);
	OK(system(cmd) == 0, "harness-root-recreate");
	set_env("OCC_LANG", NULL);
	set_env("UI_LANG_CONF", with_sys ? g_syspath : NULL);
	set_env("UI_LANG_USER_CONF", with_user ? g_userpath : NULL);
	set_env("HOME", with_home ? g_home : NULL);
	ui_lang_test_reset();
}

static int write_text(const char *path, const char *s)
{
	FILE *f = fopen(path, "w");

	if (!f)
		return -1;
	fputs(s, f);
	fclose(f);
	return 0;
}

static int read_text(const char *path, char *buf, size_t cap)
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

/* 目录下不得残留 *tmp* 半截文件（原子写的痕迹） */
static int no_tmp_left(const char *dir)
{
	char cmd[256];
	char out[4096];
	FILE *p;
	size_t n;

	snprintf(cmd, sizeof(cmd), "ls -A %s", dir);
	p = popen(cmd, "r");
	if (!p)
		return 0;
	n = fread(out, 1, sizeof(out) - 1, p);
	out[n] = '\0';
	pclose(p);
	return strstr(out, ".tmp.") == NULL;
}

int main(void)
{
	char v[16];
	char err[512];
	char b[4096];
	char c[4096];
	char p[128];
	char cmd[256];
	struct stat st;

	snprintf(g_root, sizeof(g_root), "/tmp/ui-lang-%ld", (long)getpid());
	snprintf(g_home, sizeof(g_home), "%s/home", g_root);
	snprintf(g_syspath, sizeof(g_syspath), "%s/sys-lang.conf", g_root);
	snprintf(g_userpath, sizeof(g_userpath), "%s/user-lang.conf", g_root);

	/* ---- normalize ---- */
	OK(strcmp(ui_lang_normalize("zh"), "zh") == 0, "norm-zh");
	OK(strcmp(ui_lang_normalize("en"), "en") == 0, "norm-en");
	OK(strcmp(ui_lang_normalize(" EN "), "en") == 0, "norm-trim-en");
	OK(strcmp(ui_lang_normalize("\tZh\r\n"), "zh") == 0, "norm-trim-zh");
	OK(strcmp(ui_lang_normalize("EN"), "en") == 0, "norm-upper");
	OK(ui_lang_normalize("en-US") == NULL, "norm-reject-en-US");
	OK(ui_lang_normalize("") == NULL, "norm-reject-empty");
	OK(ui_lang_normalize("  ") == NULL, "norm-reject-blank");
	OK(ui_lang_normalize("中文") == NULL, "norm-reject-cjk");
	OK(ui_lang_normalize(NULL) == NULL, "norm-reject-null");

	/* ---- 解析矩阵（UI_LANG_CONF 直指） ---- */
	fresh(1, 1, 0);
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1, "read-missing");
	write_text(g_syspath, "lang = en\n");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 0 &&
	   strcmp(v, "en") == 0, "read-plain-en");
	write_text(g_syspath,
		   "# 注释\n\n   \nlang = zh   \n"
		   "unknown-key = en\n# lang = en（注释里的不算）\n");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 0 &&
	   strcmp(v, "zh") == 0, "read-comments-unknown-key");
	write_text(g_syspath, "lang=EN\n");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 0 &&
	   strcmp(v, "en") == 0, "read-case-nospace");
	write_text(g_syspath, "lang = fr\n");
	strcpy(v, "KEEP");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1 &&
	   strcmp(v, "KEEP") == 0, "read-invalid-out-untouched");
	write_text(g_syspath, "lang = en\nlang = zh\n");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 0 &&
	   strcmp(v, "en") == 0, "read-first-valid-wins");

	/* R5 复查发现 2：超长行（≥511 字节）整行丢弃——
	 * 1b 用例：注释前缀恰 511 字节，跨 fgets 块的尾段恰为
	 * "lang = en"；修前会被误当成独立行生效。 */
	{
		char big[1200];
		size_t o = 0;

		big[o++] = '#'; big[o++] = ' ';
		while (o < 511) big[o++] = 'a';
		big[o] = '\0';
		strcat(big, "lang = en\n");
		write_text(g_syspath, big);
		strcpy(v, "KEEP");
		OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1 &&
		   strcmp(v, "KEEP") == 0, "read-longline-straddle-dropped");
	}
	/* 超长行即使行首片段合法（lang = en），整行仍丢弃 */
	{
		char big[1200];

		strcpy(big, "lang = en");
		while (strlen(big) < 700) strcat(big, "a");
		strcat(big, "\n");
		write_text(g_syspath, big);
		strcpy(v, "KEEP");
		OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1 &&
		   strcmp(v, "KEEP") == 0,
		   "read-longline-valid-prefix-dropped");
	}
	/* 超长垃圾行后面的合法行照常解析 */
	{
		char big[1200];
		size_t o = 0;

		while (o < 700) big[o++] = 'b';
		big[o] = '\0';
		strcat(big, "\nlang = en\n");
		write_text(g_syspath, big);
		OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 0 &&
		   strcmp(v, "en") == 0, "read-longline-next-line-still-parsed");
	}
	write_text(g_syspath, "");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1, "read-empty-file");
	write_text(g_syspath, "没有等号的行\nlang =  \n");
	OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1,
	   "read-no-eq-and-blank-value");
	snprintf(p, sizeof(p), "%s/nodir/x.conf", g_root);
	OK(ui_lang_read_file(p, v, sizeof(v)) == 1, "read-nodir");
	/* 不可读（0000 文件——非 root 读不了；root 下内核放行，诚实跳过） */
	write_text(g_syspath, "lang = en\n");
	chmod(g_syspath, 0000);
	if (getuid() == 0) {
		printf("SKIP read-unreadable (euid=0 内核放行)\n");
	} else {
		OK(ui_lang_read_file(g_syspath, v, sizeof(v)) == 1,
		   "read-unreadable");
	}
	chmod(g_syspath, 0644);

	/* ---- 优先级全序：env > 用户 > 系统 > zh ---- */
	fresh(1, 1, 1);
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "prio-zh-default");
	write_text(g_syspath, "lang = en\n");
	ui_lang_test_reset();
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "en") == 0,
	   "prio-system-en");
	write_text(g_userpath, "lang = zh\n");
	ui_lang_test_reset();
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "prio-user-beats-system");
	set_env("OCC_LANG", "en");
	ui_lang_test_reset();
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "en") == 0,
	   "prio-env-beats-user");
	/* env 非法 → 落下一级（用户文件 zh） */
	set_env("OCC_LANG", "en-US");
	ui_lang_test_reset();
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "prio-invalid-env-falls-down");
	/* env 空串 → 落下一级 */
	set_env("OCC_LANG", "");
	ui_lang_test_reset();
	OK(ui_lang_is_en() == 0, "prio-empty-env-falls-down");
	set_env("OCC_LANG", NULL);

	/* ---- OCC_LANG 快照：init 后程序自己 setenv 不影响 ---- */
	ui_lang_test_reset();
	ui_lang_init();
	setenv("OCC_LANG", "en", 1);
	OK(ui_lang_is_en() == 0, "snapshot-setenv-after-init-ignored");
	OK(ui_lang_resolve(v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "snapshot-resolve-stable");
	/* 幂等：再 init 不翻新 */
	set_env("OCC_LANG", "en");
	ui_lang_test_reset();
	ui_lang_init();
	ui_lang_init();
	OK(ui_lang_is_en() == 1, "snapshot-init-idempotent");
	set_env("OCC_LANG", NULL);

	/* ---- system_default ---- */
	fresh(1, 1, 0);
	OK(ui_lang_system_default(v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "sysdef-missing-zh");
	write_text(g_syspath, "lang = en\n");
	OK(ui_lang_system_default(v, sizeof(v)) == 0 && strcmp(v, "en") == 0,
	   "sysdef-en");
	/* 用户文件不影响 system_default */
	write_text(g_userpath, "lang = zh\n");
	OK(ui_lang_system_default(v, sizeof(v)) == 0 && strcmp(v, "en") == 0,
	   "sysdef-ignores-user");
	OK(ui_lang_system_default(NULL, 0) == -1, "sysdef-bad-args");

	/* ---- set_user：目录创建/原子写/权限位/不碰别的东西 ---- */
	fresh(1, 0, 1);
	/* 本块验证 HOME 缺省路径（~/.aikernel/lang.conf），撤掉覆盖 */
	unsetenv("UI_LANG_USER_CONF");
	ui_lang_test_reset();
	/* 删掉 harness 预建的 ~/.aikernel，验证模块自己建 */
	snprintf(p, sizeof(p), "%s/.aikernel", g_home);
	rmdir(p);
	OK(ui_lang_set_user("en", err, sizeof(err)) == UI_LANG_OK,
	   "set-user-ok");
	OK(stat(p, &st) == 0 && S_ISDIR(st.st_mode), "set-user-mkdir");
	/* 目录位沿用户 umask（合理，不改）；任何 umask 下属主 rwx 恒成立 */
	OK((st.st_mode & 0700) == 0700, "set-user-dir-owner-rwx");
	snprintf(p, sizeof(p), "%s/.aikernel/lang.conf", g_home);
	OK(stat(p, &st) == 0 && (st.st_mode & 0777) == 0644,
	   "set-user-file-mode-0644");
	OK(read_text(p, c, sizeof(c)) > 0 && strstr(c, "lang = en") != NULL,
	   "set-user-content");
	OK(no_tmp_left(g_home), "set-user-no-tmp-left");
	/* 目录里既有文件一个不碰 */
	snprintf(p, sizeof(p), "%s/.aikernel/other.txt", g_home);
	write_text(p, "keep me\n");
	snprintf(p, sizeof(p), "%s/.aikernel/model.toml", g_home);
	write_text(p, "[ai]\nkey = 1\n");
	OK(ui_lang_set_user("zh", err, sizeof(err)) == UI_LANG_OK,
	   "set-user-rewrite");
	{
		char p1[128], p2[128], ca[100], cb[100];

		snprintf(p1, sizeof(p1), "%s/.aikernel/other.txt", g_home);
		snprintf(p2, sizeof(p2), "%s/.aikernel/model.toml", g_home);
		read_text(p1, ca, sizeof(ca));
		read_text(p2, cb, sizeof(cb));
		OK(strcmp(ca, "keep me\n") == 0 &&
		   strcmp(cb, "[ai]\nkey = 1\n") == 0,
		   "set-user-others-untouched");
	}
	snprintf(p, sizeof(p), "%s/.aikernel/lang.conf", g_home);
	OK(ui_lang_read_file(p, v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "set-user-roundtrip");

	/* ---- 原因码：UI_LANG_ERR_VALUE（非法值拒绝且不落盘） ---- */
	OK(ui_lang_set_user("fr", err, sizeof(err)) == UI_LANG_ERR_VALUE,
	   "rc-user-value");
	OK(ui_lang_read_file(p, v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "rc-user-value-no-write");
	OK(err[0] == '\0', "rc-user-value-err-empty");
	OK(ui_lang_set_system("fr", err, sizeof(err)) == UI_LANG_ERR_VALUE,
	   "rc-system-value");

	/* ---- 原因码：UI_LANG_ERR_PATH（HOME 未设置） ---- */
	{
		char saved_home[128];

		snprintf(saved_home, sizeof(saved_home), "%s",
			 getenv("HOME") ? getenv("HOME") : "");
		unsetenv("HOME");
		unsetenv("UI_LANG_USER_CONF");
		ui_lang_test_reset();
		err[0] = '\0';
		OK(ui_lang_set_user("en", err, sizeof(err)) == UI_LANG_ERR_PATH,
		   "rc-user-path");
		OK(strcmp(err, "HOME") == 0, "rc-user-path-err-home");
		setenv("HOME", saved_home, 1);
		setenv("UI_LANG_USER_CONF", g_userpath, 1);
		ui_lang_test_reset();
	}
	OK(no_tmp_left(g_home), "set-user-no-tmp-after-fails");

	/* ---- set_system：写面 + 原因码矩阵 ---- */
	fresh(1, 1, 0);
	OK(ui_lang_set_system("en", err, sizeof(err)) == UI_LANG_OK,
	   "set-system-ok");
	OK(read_text(g_syspath, b, sizeof(b)) > 0 &&
	   strstr(b, "lang = en") != NULL, "set-system-content");
	OK(stat(g_syspath, &st) == 0 && (st.st_mode & 0777) == 0644,
	   "set-system-mode-0644");

	/* R3：父目录整条缺失 → 补建（0755，只建缺的层） */
	{
		char nest[128];

		snprintf(nest, sizeof(nest), "%s/n1/n2/lang.conf", g_root);
		setenv("UI_LANG_CONF", nest, 1);
		ui_lang_test_reset();
		err[0] = '\0';
		OK(ui_lang_set_system("en", err, sizeof(err)) == UI_LANG_OK,
		   "rc-system-dirs-created");
		OK(err[0] == '\0', "rc-system-dirs-err-empty");
		snprintf(p, sizeof(p), "%s/n1", g_root);
		OK(stat(p, &st) == 0 && S_ISDIR(st.st_mode) &&
		   (st.st_mode & 0700) == 0700, "rc-system-dirs-owner-rwx-n1");
		snprintf(p, sizeof(p), "%s/n1/n2", g_root);
		OK(stat(p, &st) == 0 && S_ISDIR(st.st_mode) &&
		   (st.st_mode & 0700) == 0700, "rc-system-dirs-owner-rwx-n2");
		OK(ui_lang_read_file(nest, v, sizeof(v)) == 0 &&
		   strcmp(v, "en") == 0, "rc-system-dirs-roundtrip");
		/* 再写一次：已存在的目录层不动、仍成功 */
		OK(ui_lang_set_system("zh", err, sizeof(err)) == UI_LANG_OK,
		   "rc-system-dirs-reuse");
		unsetenv("UI_LANG_CONF");
		ui_lang_test_reset();
	}

	/* 原因码：UI_LANG_ERR_DIR（父路径中间是普通文件） */
	{
		char notdir[128];

		snprintf(notdir, sizeof(notdir), "%s/afile", g_root);
		write_text(notdir, "I am a file\n");
		snprintf(b, sizeof(b), "%s/afile/lang.conf", g_root);
		setenv("UI_LANG_CONF", b, 1);
		ui_lang_test_reset();
		err[0] = '\0';
		OK(ui_lang_set_system("en", err, sizeof(err)) == UI_LANG_ERR_DIR,
		   "rc-system-dir");
		OK(strstr(err, "Not a directory") != NULL &&
		   strstr(err, "afile") != NULL, "rc-system-dir-err");
		OK(read_text(notdir, c, sizeof(c)) > 0 &&
		   strcmp(c, "I am a file\n") == 0, "rc-system-dir-file-kept");
		unsetenv("UI_LANG_CONF");
		ui_lang_test_reset();
	}

	/* 原因码：UI_LANG_ERR_WRITE（目录在但只读；euid=0 内核放行则 SKIP） */
	{
		char ro[96];
		char roconf[160];

		snprintf(ro, sizeof(ro), "%s/ro", g_root);
		mkdir(ro, 0755);
		snprintf(roconf, sizeof(roconf), "%s/lang.conf", ro);
		setenv("UI_LANG_CONF", roconf, 1);
		ui_lang_test_reset();
		chmod(ro, 0555);
		if (getuid() == 0) {
			printf("SKIP rc-system-write (euid=0 内核放行)\n");
		} else {
			err[0] = '\0';
			OK(ui_lang_set_system("en", err, sizeof(err)) ==
			   UI_LANG_ERR_WRITE, "rc-system-write");
			OK(strstr(err, "Permission denied") != NULL &&
			   strstr(err, ".tmp.") != NULL, "rc-system-write-err");
			OK(stat(roconf, &st) != 0, "rc-system-write-no-file");
		}
		chmod(ro, 0755);
		unsetenv("UI_LANG_CONF");
		ui_lang_test_reset();
	}

	/* ---- R4：残留临时文件——自 pid 残留不论新旧都清除重写 ---- */
	fresh(1, 0, 1);
	setenv("UI_LANG_USER_CONF", g_userpath, 1);
	ui_lang_test_reset();
	{
		char tmp[160];
		struct utimbuf back;
		time_t now = time(NULL);

		snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", g_userpath,
			 (long)getpid());
		write_text(tmp, "stale leftover\n");
		back.actime = now - 120;
		back.modtime = now - 120;
		OK(utime(tmp, &back) == 0, "ownpid-harness-utime");
		OK(ui_lang_set_user("en", err, sizeof(err)) == UI_LANG_OK,
		   "ownpid-tmp-old-reclaimed");
		OK(no_tmp_left(g_root), "ownpid-old-no-tmp-left");
		OK(read_text(g_userpath, c, sizeof(c)) > 0 &&
		   strstr(c, "lang = en") != NULL, "ownpid-old-content");
	}
	/* 全新的同 pid 残留同样直接清掉重写（R5 复查发现 5：原 mtime 判定会拒绝新鲜残留，把本 pid 的后续写入一直卡死） */
	{
		char tmp[160];

		snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", g_userpath,
			 (long)getpid());
		write_text(tmp, "fresh writer\n");
		OK(ui_lang_set_user("zh", err, sizeof(err)) == UI_LANG_OK,
		   "ownpid-tmp-fresh-reclaimed");
		OK(err[0] == '\0', "ownpid-fresh-err-empty");
		OK(no_tmp_left(g_root), "ownpid-fresh-no-tmp-left");
		OK(read_text(g_userpath, c, sizeof(c)) > 0 &&
		   strstr(c, "lang = zh") != NULL, "ownpid-fresh-content");
	}

	/* ---- cap 边界 ---- */
	OK(ui_lang_resolve(NULL, sizeof(v)) == -1, "resolve-null-out");
	OK(ui_lang_resolve(v, 2) == -1, "resolve-small-cap");
	OK(ui_lang_resolve(v, sizeof(v)) == 0, "resolve-ok-after-bad-calls");

	/* 清场 */
	{
		int rc;

		snprintf(cmd, sizeof(cmd), "rm -rf %s", g_root);
		rc = system(cmd);
		if (rc != 0)
			printf("WARN cleanup rc=%d\n", rc);
	}

	printf("test_ui_lang: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
