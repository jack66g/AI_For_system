/* SPDX-License-Identifier: GPL-2.0 */
/*
 * ui_lang.c - 桌面/文字端共用的界面语言开关实现（P0 A 部）
 *
 * 见 ui_lang.h（优先级/文件格式/原因码/原子写契约）。libc-only；
 * 原子写仿 occ_settings.c 的写面（同目录临时文件 O_EXCL 0600 →
 * write → fsync → rename → 目录 fsync，失败清理、旧文件不动），
 * 但文件落 0644（lang.conf 非密钥，普通设置文件）。
 *
 * 错误契约：只返回原因码；err 只放诊断细节（路径、strerror 原文），
 * 不放任何整句（见 ui_lang.h）。残留临时文件（同 pid 复用 + 上次
 * 崩溃留下 <path>.tmp.<pid>）：文件名含本进程 pid，活进程的 pid
 * 唯一，这个文件不可能属于别的活进程——凡遇 EEXIST 一律视为残留，
 * 不论新旧直接删掉重试一次（R5 复查发现 5：mtime 判定会让残留把
 * 本 pid 的后续写入一直卡死）。
 * 超长行：一行 ≥ 511 字节（fgets 缓冲区装不下其换行）整行丢弃，
 * 任何片段不得被当成配置（R5 复查发现 2：跨 fgets 块的片段曾被
 * 误当成独立行生效）。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "ui_lang.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define UI_LANG_PATH_MAX 1024

static char g_lang[8];		/* 生效语言快照（"zh"/"en"） */
static int g_inited;

/* err 只放诊断细节（语言中立）；detail 为 NULL/空则只清空 err。 */
static void s_detail(char *err, size_t errlen, const char *detail)
{
	if (err && errlen)
		snprintf(err, errlen, "%s", detail ? detail : "");
}

/* "<路径>: <strerror(errno)>" 形态的诊断细节 */
static void s_detail_errno(char *err, size_t errlen, const char *path,
			   int saved)
{
	if (err && errlen)
		snprintf(err, errlen, "%s: %s", path, strerror(saved));
}

const char *ui_lang_normalize(const char *value)
{
	const char *p, *e;

	if (!value)
		return NULL;
	p = value;
	while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
		p++;
	e = p + strlen(p);
	while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' ||
			 e[-1] == '\n'))
		e--;
	if (e - p == 2 && (p[0] == 'z' || p[0] == 'Z') &&
	    (p[1] == 'h' || p[1] == 'H'))
		return UI_LANG_ZH;
	if (e - p == 2 && (p[0] == 'e' || p[0] == 'E') &&
	    (p[1] == 'n' || p[1] == 'N'))
		return UI_LANG_EN;
	return NULL;
}

/* 系统文件路径（测试可被 UI_LANG_CONF 覆盖） */
static const char *s_system_path(void)
{
	const char *ov = getenv("UI_LANG_CONF");

	if (ov && ov[0])
		return ov;
	return "/etc/aikernel/lang.conf";
}

/* 用户文件路径（测试可被 UI_LANG_USER_CONF 覆盖；缺省 $HOME/.aikernel/） */
static int s_user_path(char *buf, size_t cap)
{
	const char *ov = getenv("UI_LANG_USER_CONF");

	if (ov && ov[0]) {
		if (strlen(ov) >= cap)
			return -1;
		snprintf(buf, cap, "%s", ov);
		return 0;
	}
	{
		const char *home = getenv("HOME");

		if (!home || !home[0])
			return -1;
		if (snprintf(buf, cap, "%s/.aikernel/lang.conf", home) >=
		    (int)cap)
			return -1;
	}
	return 0;
}

int ui_lang_read_file(const char *path, char *out, size_t cap)
{
	FILE *f;
	char line[512];

	if (!path || !path[0] || !out || cap < 3)
		return 1;
	f = fopen(path, "r");
	if (!f)
		return 1;
	while (fgets(line, sizeof(line), f)) {
		char *p, *eq, *key, *val;

		/* 超长行整行丢弃：fgets 没在一次调用里拿到换行（且未到
		 * 文件尾）说明这一行 ≥ 缓冲区。把本行剩余字节排掉、从
		 * 下一行继续；跨块片段一律不参与解析——否则恰在 511
		 * 字节边界后的 "lang = en" 片段会被误当成独立行生效。 */
		if (!strchr(line, '\n') && !feof(f)) {
			int ch;

			while ((ch = fgetc(f)) != EOF && ch != '\n')
				;
			continue;
		}
		p = line;
		while (*p == ' ' || *p == '\t' || *p == '\r')
			p++;
		if (*p == '\0' || *p == '\n' || *p == '#')
			continue;	/* 空行/注释 */
		eq = strchr(p, '=');
		if (!eq)
			continue;	/* 容忍坏行（无 '='） */
		*eq = '\0';
		key = p;
		while (*key == ' ' || *key == '\t')
			key++;
		{
			char *ke = key + strlen(key);

			while (ke > key && (ke[-1] == ' ' || ke[-1] == '\t' ||
					    ke[-1] == '\r' || ke[-1] == '\n'))
				*--ke = '\0';
		}
		val = eq + 1;
		while (*val == ' ' || *val == '\t')
			val++;
		{
			char *ve = val + strlen(val);

			while (ve > val && (ve[-1] == ' ' || ve[-1] == '\t' ||
					    ve[-1] == '\r' || ve[-1] == '\n'))
				*--ve = '\0';
		}
		/* 未知键忽略；lang 键以第一个合法值为准 */
		if (strcmp(key, "lang") == 0) {
			const char *norm = ui_lang_normalize(val);

			if (norm) {
				snprintf(out, cap, "%s", norm);
				fclose(f);
				return 0;
			}
		}
	}
	fclose(f);
	return 1;
}

void ui_lang_init(void)
{
	char v[8];
	const char *norm;
	const char *occ;
	char upath[UI_LANG_PATH_MAX];

	if (g_inited)
		return;
	g_lang[0] = '\0';

	/* 1) 进程启动时的 OCC_LANG（只在这一次读环境） */
	occ = getenv("OCC_LANG");
	if (occ && occ[0]) {
		norm = ui_lang_normalize(occ);
		if (norm) {
			snprintf(g_lang, sizeof(g_lang), "%s", norm);
			g_inited = 1;
			return;
		}
	}

	/* 2) 用户文件 */
	if (s_user_path(upath, sizeof(upath)) == 0 &&
	    ui_lang_read_file(upath, v, sizeof(v)) == 0) {
		snprintf(g_lang, sizeof(g_lang), "%s", v);
		g_inited = 1;
		return;
	}

	/* 3) 系统文件 */
	if (ui_lang_read_file(s_system_path(), v, sizeof(v)) == 0) {
		snprintf(g_lang, sizeof(g_lang), "%s", v);
		g_inited = 1;
		return;
	}

	/* 4) 缺省 zh */
	snprintf(g_lang, sizeof(g_lang), "%s", UI_LANG_ZH);
	g_inited = 1;
}

int ui_lang_resolve(char *out, size_t cap)
{
	if (!out || cap < 3)
		return -1;
	ui_lang_init();
	snprintf(out, cap, "%s", g_lang);
	return 0;
}

int ui_lang_is_en(void)
{
	char v[8];

	ui_lang_resolve(v, sizeof(v));
	return strcmp(v, UI_LANG_EN) == 0;
}

int ui_lang_system_default(char *out, size_t cap)
{
	char v[8];

	if (!out || cap < 3)
		return -1;
	if (ui_lang_read_file(s_system_path(), v, sizeof(v)) == 0)
		snprintf(out, cap, "%s", v);
	else
		snprintf(out, cap, "%s", UI_LANG_ZH);
	return 0;
}

/* 父目录补建（mkdir -p 语义，0755，只建缺的层；已存在的层不 chmod、
 * 不改内容）。任何一层失败 → UI_LANG_ERR_DIR（err = "<层>: <strerror>"），
 * 路径截断 → UI_LANG_ERR_PATH。 */
static int s_ensure_parent_dir(const char *path, char *err, size_t errlen)
{
	char dir[UI_LANG_PATH_MAX];
	char *p;
	struct stat st;

	if (snprintf(dir, sizeof(dir), "%s", path) >= (int)sizeof(dir)) {
		s_detail(err, errlen, path);
		return UI_LANG_ERR_PATH;
	}
	{
		char *slash = strrchr(dir, '/');

		if (!slash || slash == dir)
			return UI_LANG_OK;	/* 无目录层/根下：无需补建 */
		*slash = '\0';
	}
	for (p = dir + 1; ; p++) {
		if (*p == '/' || *p == '\0') {
			char saved = *p;

			*p = '\0';
			if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
				s_detail_errno(err, errlen, dir, errno);
				return UI_LANG_ERR_DIR;
			}
			if (stat(dir, &st) == 0 && !S_ISDIR(st.st_mode)) {
				s_detail_errno(err, errlen, dir, ENOTDIR);
				return UI_LANG_ERR_DIR;
			}
			*p = saved;
			if (saved == '\0')
				break;
		}
	}
	return UI_LANG_OK;
}

/*
 * 原子写（仿 occ_settings.c）：临时文件（含 pid）O_EXCL 0600 →
 * write 全量 → fsync → fchmod 0644 → rename → fsync 目录。
 * 任何失败清理临时文件、旧文件不动、返回 UI_LANG_ERR_WRITE（err =
 * "<路径>: <strerror>"）。同名残留临时文件（文件名含本进程 pid，
 * 活进程 pid 唯一）视为残留：凡遇 EEXIST 直接删掉重试一次，再
 * 失败如实上报。
 */
static int s_atomic_write(const char *path, const char *lang, char *err,
			  size_t errlen)
{
	char tmp[UI_LANG_PATH_MAX + 40];
	char content[128];
	int fd = -1, dfd, len;
	size_t off = 0;
	int saved = 0;

	len = snprintf(content, sizeof(content),
		       "# AIKernel 界面语言（桌面与文字端共用；zh|en）\n"
		       "lang = %s\n", lang);
	if (len < 0 || (size_t)len >= sizeof(content)) {
		s_detail_errno(err, errlen, path, ENAMETOOLONG);
		return UI_LANG_ERR_WRITE;
	}
	if (snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", path, (long)getpid()) >=
	    (int)sizeof(tmp)) {
		s_detail(err, errlen, path);
		return UI_LANG_ERR_PATH;
	}
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0 && errno == EEXIST) {
		/* <path>.tmp.<本进程 pid>：活进程 pid 唯一，同名文件
		 * 不可能属于别的活进程——只能是上次同 pid 崩溃留下的
		 * 残留。不论新旧直接清掉重试一次（原 mtime 判定会让
		 * 新鲜残留把本 pid 的后续写入一直卡死）。 */
		(void)unlink(tmp);
		fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
	}
	if (fd < 0) {
		saved = errno;
		s_detail_errno(err, errlen, tmp, saved);
		return UI_LANG_ERR_WRITE;
	}
	while (off < (size_t)len) {
		ssize_t w = write(fd, content + off, (size_t)len - off);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			saved = errno;
			goto fail;
		}
		if (w == 0) {
			saved = EIO;
			goto fail;
		}
		off += (size_t)w;
	}
	if (fsync(fd) != 0) {
		saved = errno;
		goto fail;
	}
	/* 落盘权限 0644（lang.conf 非密钥；umask 不参与——显式 chmod） */
	if (fchmod(fd, 0644) != 0) {
		saved = errno;
		goto fail;
	}
	if (close(fd) != 0) {
		saved = errno;
		fd = -1;
		goto fail;
	}
	fd = -1;
	if (rename(tmp, path) != 0) {
		saved = errno;
		s_detail_errno(err, errlen, path, saved);
		(void)unlink(tmp);
		return UI_LANG_ERR_WRITE;
	}
	{
		const char *slash = strrchr(path, '/');
		char dir[UI_LANG_PATH_MAX];

		if (slash && slash != path) {
			size_t n = (size_t)(slash - path);

			if (n < sizeof(dir)) {
				memcpy(dir, path, n);
				dir[n] = '\0';
				dfd = open(dir, O_RDONLY);
				if (dfd >= 0) {
					(void)fsync(dfd);
					close(dfd);
				}
			}
		}
	}
	return UI_LANG_OK;

fail:
	if (fd >= 0)
		close(fd);
	(void)unlink(tmp);
	s_detail_errno(err, errlen, path, saved);
	return UI_LANG_ERR_WRITE;
}

static int s_set_conf(const char *path, const char *lang, char *err,
		      size_t errlen)
{
	const char *norm = ui_lang_normalize(lang);
	int rc;

	if (!norm) {
		if (err && errlen)
			err[0] = '\0';
		return UI_LANG_ERR_VALUE;
	}
	if (!path || !path[0]) {
		s_detail(err, errlen, "HOME");
		return UI_LANG_ERR_PATH;
	}
	rc = s_ensure_parent_dir(path, err, errlen);
	if (rc != UI_LANG_OK)
		return rc;
	return s_atomic_write(path, norm, err, errlen);
}

int ui_lang_set_user(const char *lang, char *err, size_t errlen)
{
	char upath[UI_LANG_PATH_MAX];

	if (err && errlen)
		err[0] = '\0';
	if (s_user_path(upath, sizeof(upath)) != 0) {
		s_detail(err, errlen, "HOME");
		return UI_LANG_ERR_PATH;
	}
	return s_set_conf(upath, lang, err, errlen);
}

int ui_lang_set_system(const char *lang, char *err, size_t errlen)
{
	if (err && errlen)
		err[0] = '\0';
	return s_set_conf(s_system_path(), lang, err, errlen);
}

void ui_lang_test_reset(void)
{
	g_inited = 0;
	g_lang[0] = '\0';
}
