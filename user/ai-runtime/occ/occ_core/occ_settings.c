/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_settings.c - OCC 用户行为开关持久化（B3，PL-3 §4.13）
 *
 * 见 occ_settings.h：自有小文件（非 INI 库）、0600、原子写、变更审计。
 * 本模块零外部依赖（libc-only），不引用 occ_ac/occ_sme——单测可只链
 * 本对象（tests/test_settings.c）。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "occ_core/occ_settings.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define SET_PATH_MAX 1024

static int g_inited;
static int g_ac = 1;		/* 缺省全 on */
static int g_mem = 1;
static char g_perm[16] = OCC_SETTINGS_PERM_AUTO;	/* LD-01 档位；
			 * 缺省 auto（新装默认）；坏文件路径显式落
			 * readonly（最窄，见 occ_settings.h 头注） */
/* 错误文案要装得下「固定话 + 整条路径 + errno 句」：g_path/g_dir 最长
 * 1023 字节，256 字节缓冲在长路径下会把报错截到没头没尾（路径本身
 * 是最有用的部分）。放到 2*SET_PATH_MAX，任何一条都装得下。 */
static char g_load_err[2 * SET_PATH_MAX];
static char g_path[SET_PATH_MAX];
static char g_dir[SET_PATH_MAX];

static void s_err(char *err, size_t errlen, const char *msg)
{
	if (err && errlen)
		snprintf(err, errlen, "%s", msg);
}

static char *s_trim(char *s)
{
	char *e;

	while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
		s++;
	e = s + strlen(s);
	while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' ||
			 e[-1] == '\n'))
		*--e = '\0';
	return s;
}

/* true/on/1/yes → 1；false/off/0/no → 0；其余 -1 */
static int s_bool(const char *v, int *out)
{
	if (!strcasecmp(v, "true") || !strcasecmp(v, "on") ||
	    !strcmp(v, "1") || !strcasecmp(v, "yes")) {
		*out = 1;
		return 0;
	}
	if (!strcasecmp(v, "false") || !strcasecmp(v, "off") ||
	    !strcmp(v, "0") || !strcasecmp(v, "no")) {
		*out = 0;
		return 0;
	}
	return -1;
}

/* OCC_SETTINGS_PATH 显式覆盖；否则 $HOME/.occ/settings.toml */
static int s_resolve_path(char *err, size_t errlen)
{
	const char *ov = getenv("OCC_SETTINGS_PATH");

	if (ov && ov[0]) {
		if (strlen(ov) >= sizeof(g_path)) {
			s_err(err, errlen, "OCC_SETTINGS_PATH 过长");
			return -1;
		}
		snprintf(g_path, sizeof(g_path), "%s", ov);
	} else {
		const char *home = getenv("HOME");

		if (!home || !home[0]) {
			s_err(err, errlen, "HOME 未设置——无法定位用户设置");
			return -1;
		}
		if (snprintf(g_path, sizeof(g_path), "%s/.occ/settings.toml",
			     home) >= (int)sizeof(g_path)) {
			s_err(err, errlen, "HOME 路径过长");
			return -1;
		}
	}
	return 0;
}

static int s_split_dir(void)
{
	const char *slash = strrchr(g_path, '/');
	size_t n;

	if (!slash) {
		snprintf(g_dir, sizeof(g_dir), ".");
		return 0;
	}
	n = (size_t)(slash - g_path);
	if (n == 0)
		n = 1;			/* 根目录 */
	if (n >= sizeof(g_dir))
		return -1;
	memcpy(g_dir, g_path, n);
	g_dir[n] = '\0';
	return 0;
}

/* 设置目录不存在则 mkdir 0700（单层；缺省 ~/.occ 即可） */
static int s_ensure_dir(char *err, size_t errlen)
{
	struct stat st;

	if (stat(g_dir, &st) == 0) {
		if (S_ISDIR(st.st_mode))
			return 0;
		snprintf(g_load_err, sizeof(g_load_err),
			 "%s 不是目录——无法读写用户设置", g_dir);
		s_err(err, errlen, g_load_err);
		return -1;
	}
	if (mkdir(g_dir, 0700) == 0 || errno == EEXIST)
		return 0;
	snprintf(g_load_err, sizeof(g_load_err),
		 "无法创建设置目录 %s：%s", g_dir, strerror(errno));
	s_err(err, errlen, g_load_err);
	return -1;
}

/* permission_mode 值 token：剥可选成对引号后须为三档之一。0=合法 */
static int s_mode_token(const char *v, char *tok, size_t cap)
{
	size_t n = strlen(v);

	if (n >= 2 && v[0] == '"' && v[n - 1] == '"') {
		v += 1;
		n -= 2;
	}
	if (n == 0 || n >= cap)
		return -1;
	memcpy(tok, v, n);
	tok[n] = '\0';
	if (strcmp(tok, OCC_SETTINGS_PERM_READONLY) &&
	    strcmp(tok, OCC_SETTINGS_PERM_AUTO) &&
	    strcmp(tok, OCC_SETTINGS_PERM_FULL))
		return -1;
	return 0;
}

/* 追加一行审计（best-effort；值未变路径不调用） */
static void s_audit(const char *name, int old, int on, const char *source,
		    int ok)
{
	char apath[SET_PATH_MAX + 32];
	char line[512];
	int fd, n;

	if (!g_dir[0])
		return;
	snprintf(apath, sizeof(apath), "%s/settings.audit", g_dir);
	fd = open(apath, O_WRONLY | O_APPEND | O_CREAT, 0600);
	if (fd < 0)
		return;
	/* 已存在文件可能沿用历史宽权限：每次强制 0600 */
	(void)fchmod(fd, 0600);
	n = snprintf(line, sizeof(line),
		     "ts=%lld uid=%ld event=settings name=%s old=%s new=%s"
		     " source=%s result=%s\n",
		     (long long)time(NULL), (long)getuid(),
		     name ? name : "(none)", old ? "on" : "off",
		     on ? "on" : "off", source ? source : "(none)",
		     ok ? "ok" : "write-failed");
	if (n > 0) {
		size_t off = 0;
		size_t len = (size_t)n < sizeof(line) ? (size_t)n :
			     sizeof(line) - 1;

		while (off < len) {
			ssize_t w = write(fd, line + off, len - off);

			if (w < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			if (w == 0)
				break;
			off += (size_t)w;
		}
	}
	close(fd);
}

/* 同 s_audit，但 old/new 打字符串（permission_mode 行：档位串） */
static void s_audit_str(const char *name, const char *old, const char *new,
			const char *source, int ok)
{
	char apath[SET_PATH_MAX + 32];
	char line[512];
	int fd, n;

	if (!g_dir[0])
		return;
	snprintf(apath, sizeof(apath), "%s/settings.audit", g_dir);
	fd = open(apath, O_WRONLY | O_APPEND | O_CREAT, 0600);
	if (fd < 0)
		return;
	(void)fchmod(fd, 0600);
	n = snprintf(line, sizeof(line),
		     "ts=%lld uid=%ld event=settings name=%s old=%s new=%s"
		     " source=%s result=%s\n",
		     (long long)time(NULL), (long)getuid(),
		     name ? name : "(none)", old ? old : "(none)",
		     new ? new : "(none)", source ? source : "(none)",
		     ok ? "ok" : "write-failed");
	if (n > 0) {
		size_t off = 0;
		size_t len = (size_t)n < sizeof(line) ? (size_t)n :
			     sizeof(line) - 1;

		while (off < len) {
			ssize_t w = write(fd, line + off, len - off);

			if (w < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			if (w == 0)
				break;
			off += (size_t)w;
		}
	}
	close(fd);
}

/*
 * 原子写：临时文件（含 pid）O_EXCL 0600 → write → fsync → rename →
 * fsync 目录。任何失败清理临时文件、旧文件不动、返回 -1。
 */
static int s_atomic_write(const char *data, size_t len, char *err,
			  size_t errlen)
{
	char tmp[SET_PATH_MAX + 40];
	char msg[SET_PATH_MAX * 2 + 128];
	int fd = -1, dfd;
	size_t off = 0;
	int saved;

	if (snprintf(tmp, sizeof(tmp), "%s.tmp.%ld", g_path,
		     (long)getpid()) >= (int)sizeof(tmp)) {
		s_err(err, errlen, "设置临时文件路径过长");
		return -1;
	}
	fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0) {
		saved = errno;
		snprintf(msg, sizeof(msg),
			 "设置写入失败：%s：%s（旧文件未改动）", tmp,
			 strerror(saved));
		s_err(err, errlen, msg);
		return -1;
	}
	while (off < len) {
		ssize_t w = write(fd, data + off, len - off);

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
	if (close(fd) != 0) {
		saved = errno;
		fd = -1;
		goto fail;
	}
	fd = -1;
	if (rename(tmp, g_path) != 0) {
		saved = errno;
		goto fail;
	}
	dfd = open(g_dir, O_RDONLY);
	if (dfd >= 0) {
		(void)fsync(dfd);
		close(dfd);
	}
	return 0;

fail:
	if (fd >= 0)
		close(fd);
	(void)unlink(tmp);
	snprintf(msg, sizeof(msg),
		 "设置写入失败：%s：%s（旧文件未改动）", g_path,
		 strerror(saved));
	s_err(err, errlen, msg);
	return -1;
}

int occ_settings_init(char *err, size_t errlen)
{
	FILE *f;
	char line[512];
	int ac = 1, mem = 1;
	int lineno = 0, bad = 0, perm_seen = 0;
	char badmsg[128] = "";

	if (err && errlen)
		err[0] = '\0';
	g_inited = 0;
	g_ac = 1;
	g_mem = 1;
	snprintf(g_perm, sizeof(g_perm), "%s", OCC_SETTINGS_PERM_AUTO);
	g_load_err[0] = '\0';
	g_path[0] = '\0';
	g_dir[0] = '\0';

	if (s_resolve_path(err, errlen) != 0 ||
	    s_split_dir() != 0) {
		if (g_load_err[0] == '\0')
			snprintf(g_load_err, sizeof(g_load_err),
				 "%s", err && err[0] ? err :
				 "无法定位用户设置路径");
		g_path[0] = '\0';
		/* LD-01：路径/读面失败=坏文件族 → 最窄档（不得放宽） */
		snprintf(g_perm, sizeof(g_perm), "%s",
			 OCC_SETTINGS_PERM_READONLY);
		return -1;
	}
	if (s_ensure_dir(err, errlen) != 0) {
		snprintf(g_perm, sizeof(g_perm), "%s",
			 OCC_SETTINGS_PERM_READONLY);
		return -1;
	}

	f = fopen(g_path, "r");
	if (!f) {
		if (errno == ENOENT) {
			g_inited = 1;	/* 缺失=缺省全 on + auto，非错误 */
			return 0;
		}
		snprintf(g_load_err, sizeof(g_load_err),
			 "设置文件不可读：%s：%s——已按缺省全开", g_path,
			 strerror(errno));
		s_err(err, errlen, g_load_err);
		g_inited = 1;		/* 后续 set 仍可修复文件 */
		snprintf(g_perm, sizeof(g_perm), "%s",
			 OCC_SETTINGS_PERM_READONLY);
		return -1;
	}
	while (fgets(line, sizeof(line), f)) {
		char *p, *eq, *key, *val;
		int v;

		lineno++;
		if (!strchr(line, '\n') && !feof(f)) {
			snprintf(badmsg, sizeof(badmsg),
				 "设置文件语法错误（第 %d 行过长）", lineno);
			bad = 1;
			break;
		}
		p = s_trim(line);
		if (*p == '\0' || *p == '#')
			continue;
		eq = strchr(p, '=');
		if (!eq) {
			snprintf(badmsg, sizeof(badmsg),
				 "设置文件语法错误（第 %d 行缺 '='）", lineno);
			bad = 1;
			break;
		}
		*eq = '\0';
		key = s_trim(p);
		val = s_trim(eq + 1);
		if (*key == '\0') {
			snprintf(badmsg, sizeof(badmsg),
				 "设置文件语法错误（第 %d 行空键）", lineno);
			bad = 1;
			break;
		}
		if (!strcmp(key, OCC_SETTINGS_AUTOCOMPACT)) {
			if (s_bool(val, &v) != 0) {
				snprintf(badmsg, sizeof(badmsg),
					 "设置文件语法错误（第 %d 行 autocompact 值）",
					 lineno);
				bad = 1;
				break;
			}
			ac = v;
		} else if (!strcmp(key, OCC_SETTINGS_MEMORY_WRITE)) {
			if (s_bool(val, &v) != 0) {
				snprintf(badmsg, sizeof(badmsg),
					 "设置文件语法错误（第 %d 行 memory_write 值）",
					 lineno);
				bad = 1;
				break;
			}
			mem = v;
		} else if (!strcmp(key, OCC_SETTINGS_PERMISSION_MODE)) {
			char tok[16];

			/* LD-01：值非法=整个文件按坏文件族处理（布尔项回
			 * 缺省、档位回 readonly 最窄）——与 s_bool 失败同款 */
			if (s_mode_token(val, tok, sizeof(tok)) != 0) {
				snprintf(badmsg, sizeof(badmsg),
					 "设置文件语法错误（第 %d 行 permission_mode 值）",
					 lineno);
				bad = 1;
				break;
			}
			snprintf(g_perm, sizeof(g_perm), "%s", tok);
			perm_seen = 1;
		}
		/* 未知键：忽略（前向兼容） */
	}
	if (!bad && ferror(f)) {
		snprintf(badmsg, sizeof(badmsg), "设置文件读取错误：%s",
			 strerror(errno));
		bad = 1;
	}
	fclose(f);

	if (bad) {
		g_ac = 1;
		g_mem = 1;
		/* LD-01：坏文件族 → 最窄档（用户选了 readonly 不得被放宽） */
		snprintf(g_perm, sizeof(g_perm), "%s",
			 OCC_SETTINGS_PERM_READONLY);
		snprintf(g_load_err, sizeof(g_load_err), "%s——已按缺省全开",
			 badmsg);
		s_err(err, errlen, g_load_err);
		g_inited = 1;
		return -1;
	}
	g_ac = ac;
	g_mem = mem;
	if (!perm_seen)	/* 旧版文件/新装：键缺失=auto（新装默认） */
		snprintf(g_perm, sizeof(g_perm), "%s",
			 OCC_SETTINGS_PERM_AUTO);
	g_inited = 1;
	return 0;
}

int occ_settings_autocompact(void)
{
	return g_inited ? g_ac : 1;
}

int occ_settings_memory_write(void)
{
	return g_inited ? g_mem : 1;
}

int occ_settings_permission_mode(char *out, size_t cap)
{
	if (!out || cap == 0)
		return 0;
	/* g_perm 恒为三档之一（init 各路径显式维护）；未 init 时保持
	 * 静态缺省 auto=新装默认 */
	snprintf(out, cap, "%s", g_perm);
	return 0;
}

int occ_settings_load_error(char *buf, size_t cap)
{
	if (!g_load_err[0]) {
		if (buf && cap)
			buf[0] = '\0';
		return 0;
	}
	if (buf && cap)
		snprintf(buf, cap, "%s", g_load_err);
	return -1;
}

void occ_settings_fmt_local_ts(long long ms, char *buf, size_t cap)
{
	struct tm tm;
	time_t t;

	if (!buf || cap == 0)
		return;
	if (ms <= 0) {
		snprintf(buf, cap, "未知时间");
		return;
	}
	t = (time_t)(ms / 1000);	/* B 路回填毫秒；负值上面已按未知处理 */
	if (localtime_r(&t, &tm) == NULL ||
	    strftime(buf, cap, "%Y-%m-%d %H:%M:%S", &tm) == 0)
		snprintf(buf, cap, "未知时间");
}

/* 三键整文件渲染（两个 setter 共用——布尔项与档位互不丢键） */
static int s_render(char *content, size_t cap, int ac, int mem,
		    const char *perm)
{
	int len;

	len = snprintf(content, cap,
		       "# OCC 用户设置（/autocompact /memory /permission 写入）\n"
		       "autocompact = %s\n"
		       "memory_write = %s\n"
		       "permission_mode = \"%s\"\n",
		       ac ? "true" : "false",
		       mem ? "true" : "false",
		       perm ? perm : OCC_SETTINGS_PERM_AUTO);
	if (len < 0 || (size_t)len >= cap)
		return -1;
	return len;
}

int occ_settings_set(const char *name, int on, const char *source,
		     char *err, size_t errlen)
{
	char content[256];
	int old, len, rc;

	if (err && errlen)
		err[0] = '\0';
	if (!name || !name[0]) {
		s_err(err, errlen, "内部错误：空设置名");
		return -1;
	}
	if (strcmp(name, OCC_SETTINGS_AUTOCOMPACT) &&
	    strcmp(name, OCC_SETTINGS_MEMORY_WRITE)) {
		if (err && errlen)
			snprintf(err, errlen, "未知设置项：%s", name);
		return -1;
	}
	if (!g_inited) {
		char e2[256];

		(void)occ_settings_init(e2, sizeof(e2));
	}
	if (!g_inited || !g_path[0]) {
		s_err(err, errlen, "设置存储不可用（路径未就绪）");
		return -1;
	}
	old = !strcmp(name, OCC_SETTINGS_AUTOCOMPACT) ? g_ac : g_mem;
	on = on ? 1 : 0;
	if (on == old)
		return 1;

	len = s_render(content, sizeof(content),
		       !strcmp(name, OCC_SETTINGS_AUTOCOMPACT) ? on : g_ac,
		       !strcmp(name, OCC_SETTINGS_MEMORY_WRITE) ? on : g_mem,
		       g_perm);
	if (len < 0) {
		s_err(err, errlen, "内部错误：设置内容过长");
		return -1;
	}
	rc = s_atomic_write(content, (size_t)len, err, errlen);
	if (rc != 0) {
		s_audit(name, old, on, source, 0);
		return -1;
	}
	if (!strcmp(name, OCC_SETTINGS_AUTOCOMPACT))
		g_ac = on;
	else
		g_mem = on;
	s_audit(name, old, on, source, 1);
	return 0;
}

int occ_settings_set_permission_mode(const char *mode, const char *source,
				     char *err, size_t errlen)
{
	char content[256];
	char tok[16], old[16];
	int len, rc;

	if (err && errlen)
		err[0] = '\0';
	if (!mode || s_mode_token(mode, tok, sizeof(tok)) != 0) {
		s_err(err, errlen,
		      "非法档位（readonly|auto|full）");
		return -1;
	}
	if (!g_inited) {
		char e2[256];

		(void)occ_settings_init(e2, sizeof(e2));
	}
	if (!g_inited || !g_path[0]) {
		s_err(err, errlen, "设置存储不可用（路径未就绪）");
		return -1;
	}
	snprintf(old, sizeof(old), "%s", g_perm);
	if (!strcmp(old, tok))
		return 1;	/* LD-01（E）：同档=空操作，不写盘不审计 */

	len = s_render(content, sizeof(content), g_ac, g_mem, mode);
	if (len < 0) {
		s_err(err, errlen, "内部错误：设置内容过长");
		return -1;
	}
	rc = s_atomic_write(content, (size_t)len, err, errlen);
	if (rc != 0) {
		s_audit_str(OCC_SETTINGS_PERMISSION_MODE, old, mode, source,
			    0);
		return -1;
	}
	snprintf(g_perm, sizeof(g_perm), "%s", mode);
	s_audit_str(OCC_SETTINGS_PERMISSION_MODE, old, mode, source, 1);
	return 0;
}

/* 取下一个空白分隔 token；返回 1=有 token 0=耗尽 */
static int s_next_token(const char **pp, char *tok, size_t cap)
{
	const char *p = *pp;
	size_t n = 0;

	while (*p == ' ' || *p == '\t')
		p++;
	if (*p == '\0') {
		*pp = p;
		return 0;
	}
	while (*p && *p != ' ' && *p != '\t') {
		if (n + 1 < cap)
			tok[n++] = *p;
		p++;
	}
	tok[n] = '\0';
	*pp = p;
	return 1;
}

int occ_settings_parse_autocompact(const char *arg, int *action, char *err,
				   size_t errlen)
{
	const char *p = arg ? arg : "";
	char t1[32], t2[32];

	if (err && errlen)
		err[0] = '\0';
	if (action)
		*action = 0;
	if (!s_next_token(&p, t1, sizeof(t1)))
		return 0;			/* 空=status */
	if (!strcmp(t1, "status") && !s_next_token(&p, t2, sizeof(t2))) {
		if (action)
			*action = 0;
		return 0;
	}
	if (!strcmp(t1, "on") && !s_next_token(&p, t2, sizeof(t2))) {
		if (action)
			*action = 1;
		return 0;
	}
	if (!strcmp(t1, "off") && !s_next_token(&p, t2, sizeof(t2))) {
		if (action)
			*action = 2;
		return 0;
	}
	s_err(err, errlen, "用法：/autocompact [status|on|off]");
	return -1;
}

int occ_settings_parse_memory(const char *arg, int *action, char *err,
			      size_t errlen)
{
	const char *p = arg ? arg : "";
	char t1[32], t2[32], t3[32];

	if (err && errlen)
		err[0] = '\0';
	if (action)
		*action = 0;
	if (!s_next_token(&p, t1, sizeof(t1)))
		return 0;			/* 空=status */
	if (!strcmp(t1, "status") && !s_next_token(&p, t2, sizeof(t2))) {
		if (action)
			*action = 0;
		return 0;
	}
	if (!strcmp(t1, "write")) {
		if (s_next_token(&p, t2, sizeof(t2)) &&
		    !s_next_token(&p, t3, sizeof(t3))) {
			if (!strcmp(t2, "on")) {
				if (action)
					*action = 1;
				return 0;
			}
			if (!strcmp(t2, "off")) {
				if (action)
					*action = 2;
				return 0;
			}
		}
		if (action)
			*action = 4;
		s_err(err, errlen, "用法：/memory [status|write on|write off]");
		return 0;
	}
	if (!strcmp(t1, "off") || !strcmp(t1, "on")) {
		if (!s_next_token(&p, t2, sizeof(t2))) {
			if (action)
				*action = 3;
			s_err(err, errlen,
			      "/memory 不支持整体关/开——检索/注入始终开启");
			return 0;
		}
	}
	s_err(err, errlen, "用法：/memory [status|write on|write off]");
	return -1;
}

void occ_settings_test_reset(void)
{
	g_inited = 0;
	g_ac = 1;
	g_mem = 1;
	snprintf(g_perm, sizeof(g_perm), "%s", OCC_SETTINGS_PERM_AUTO);
	g_load_err[0] = '\0';
	g_path[0] = '\0';
	g_dir[0] = '\0';
}
