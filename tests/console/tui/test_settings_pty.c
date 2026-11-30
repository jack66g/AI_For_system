/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_settings_pty.c - B3（PL-3）用户行为开关端到端（真 pty 驱动真 occ）
 *
 * 场景（独立 mkdtemp HOME；不触网、不调模型——只发斜杠指令）：
 *   S1 首启 /autocompact status=on → /autocompact off 成功 →
 *      /help 含 /autocompact /memory → settings.toml 0600+off →
 *      settings.audit 含 old=on new=off source=/autocompact result=ok。
 *   S2 同 HOME 重启 → status 仍 off → /autocompact on 恢复。
 *   S3 /memory status（写回 on + 检索始终开启）→ /memory off 被明确
 *      拒绝且写回仍 on → /memory write off 成功 → 重启仍 off →
 *      /memory write on 恢复。
 *   S4 OCC_AC=off 启动 → status 如实显示环境总闸 off（用户设置仍可见）。
 *
 * 骨架照 test_plan_pty.c（PTY 三件套/alt-screen/诚实 skip：occ 未构建
 * 时打印 SKIP 退 0）。本套件在 B3 A 路分支只编译不运行——occ 二进制
 * 待主会话合并 B 路后构建再跑。
 */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE 1

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;
static const char *g_scn = "S0";

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("%s %s OK\n", g_scn, name); } \
	else { n_fail++; printf("FAIL %s %s (line %d)\n", g_scn, name, \
				__LINE__); } \
} while (0)

#define OUT_CAP (1024 * 1024)

struct pty {
	int master;
	int slave;
};

static int pty_open(struct pty *p)
{
	char *name;

	p->master = posix_openpt(O_RDWR | O_NOCTTY);
	if (p->master < 0)
		return -1;
	if (grantpt(p->master) != 0 || unlockpt(p->master) != 0) {
		close(p->master);
		return -1;
	}
	name = ptsname(p->master);
	if (!name) {
		close(p->master);
		return -1;
	}
	p->slave = open(name, O_RDWR | O_NOCTTY);
	if (p->slave < 0) {
		close(p->master);
		return -1;
	}
	return 0;
}

static const char *find_bytes(const char *buf, int len, const char *needle)
{
	int nl = (int)strlen(needle);
	int i;

	if (nl == 0 || len < nl)
		return NULL;
	for (i = 0; i + nl <= len; i++)
		if (memcmp(buf + i, needle, (size_t)nl) == 0)
			return buf + i;
	return NULL;
}

static int read_until_contains(int fd, char *buf, int cap, int *have,
			       const char *needle, int timeout_ms)
{
	struct timespec start, now;

	if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
		return -1;
	for (;;) {
		struct pollfd p;
		int r;
		ssize_t n;

		if (*have >= (int)strlen(needle) &&
		    find_bytes(buf, *have, needle))
			return 0;
		if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
			return -1;
		{
			long long remain = timeout_ms -
				((now.tv_sec - start.tv_sec) * 1000LL +
				 (now.tv_nsec - start.tv_nsec) / 1000000LL);

			if (remain <= 0)
				return -1;
			p.fd = fd;
			p.events = POLLIN;
			p.revents = 0;
			r = poll(&p, 1, (int)remain);
			if (r == 0)
				return -1;
			if (r < 0) {
				if (errno == EINTR)
					continue;
				return -1;
			}
		}
		n = read(fd, buf + *have, (size_t)(cap - *have));
		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN)
				continue;
			return -1;
		}
		if (n == 0)
			return -1;
		*have += (int)n;
	}
}

static int wait_new(int fd, char *buf, int cap, int *have, int from,
		    const char *needle, int timeout_ms)
{
	struct timespec start, now;

	if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
		return -1;
	for (;;) {
		struct pollfd p;
		int r;
		ssize_t n;

		if (*have - from >= (int)strlen(needle) &&
		    find_bytes(buf + from, *have - from, needle))
			return 0;
		if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
			return -1;
		{
			long long remain = timeout_ms -
				((now.tv_sec - start.tv_sec) * 1000LL +
				 (now.tv_nsec - start.tv_nsec) / 1000000LL);
			int slice;

			if (remain <= 0)
				return -1;
			slice = remain > 200 ? 200 : (int)remain;
			p.fd = fd;
			p.events = POLLIN;
			p.revents = 0;
			r = poll(&p, 1, slice);
			if (r == 0)
				continue;
			if (r < 0) {
				if (errno == EINTR)
					continue;
				return -1;
			}
		}
		n = read(fd, buf + *have, (size_t)(cap - *have));
		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN)
				continue;
			return -1;
		}
		if (n == 0)
			return -1;
		*have += (int)n;
	}
}

static int wait_child(pid_t pid)
{
	int st = 0, w;

	for (w = 0; w < 80; w++) {
		pid_t r = waitpid(pid, &st, WNOHANG);

		if (r == pid)
			return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
		usleep(100000);
	}
	kill(pid, SIGKILL);
	waitpid(pid, &st, 0);
	return -1;
}

static int send_text(int fd, const char *s, size_t n)
{
	if (write(fd, s, n) < 0)
		return -1;
	return 0;
}

static int send_line(int fd, const char *s)
{
	if (send_text(fd, s, strlen(s)) < 0)
		return -1;
	return send_text(fd, "\r", 1);
}

static int path_exists(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0;
}

static int mode_of(const char *path)
{
	struct stat st;

	if (stat(path, &st) != 0)
		return -1;
	return (int)(st.st_mode & 0777);
}

static int file_has(const char *path, const char *needle)
{
	FILE *f = fopen(path, "r");
	char line[4096];

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f)) {
		if (strstr(line, needle)) {
			fclose(f);
			return 1;
		}
	}
	fclose(f);
	return 0;
}

struct envcfg {
	const char *root;
	const char *home;
	const char *toml;
	const char *polp;
	const char *occbin;
};

/* 启动 occ（pty）；extra_env 可 NULL（如 OCC_AC=off） */
static int occ_launch(struct pty *pt, pid_t *pid, const struct envcfg *e,
		      const char *wd, const char *dbp, const char *envname,
		      const char *envval)
{
	struct winsize ws = { .ws_row = 30, .ws_col = 120 };
	pid_t p;

	if (pty_open(pt) != 0)
		return -1;
	(void)ioctl(pt->slave, TIOCSWINSZ, &ws);
	p = fork();
	if (p < 0) {
		close(pt->master);
		close(pt->slave);
		return -1;
	}
	if (p == 0) {
		close(pt->master);
		if (setsid() < 0)
			_exit(12);
		if (ioctl(pt->slave, TIOCSCTTY, 0) < 0)
			_exit(13);
		if (dup2(pt->slave, STDIN_FILENO) < 0 ||
		    dup2(pt->slave, STDOUT_FILENO) < 0 ||
		    dup2(pt->slave, STDERR_FILENO) < 0)
			_exit(14);
		if (pt->slave > STDERR_FILENO)
			close(pt->slave);
		if (chdir(wd) != 0)
			_exit(15);
		setenv("OCC_MODEL_TOML", e->toml, 1);
		setenv("OCC_DB", dbp, 1);
		setenv("HOME", e->home, 1);
		setenv("TERM", "xterm", 1);
		setenv("AIK_CONSOLE_GATE_SKIP", "1", 1);
		setenv("AIKERNEL_POLICY", e->polp, 1);
		setenv("OCC_CATALOG", "/tmp/p52-none-catalog.json", 1);
		if (envname && envval)
			setenv(envname, envval, 1);
		execl(e->occbin, "occ", (char *)NULL);
		_exit(127);
	}
	close(pt->slave);
	pt->slave = -1;
	*pid = p;
	return 0;
}

/* 发一条指令并等新输出里出现 needle */
static int cmd_expect(int fd, char *out, int cap, int *have, int *mark,
		      const char *cmd, const char *needle, int ms)
{
	*mark = *have;
	if (send_line(fd, cmd) < 0)
		return -1;
	return wait_new(fd, out, cap, have, *mark, needle, ms);
}

/* 启动 + 进 alt-screen；失败返回 -1 */
static int boot(struct pty *pt, pid_t *pid, const struct envcfg *e,
		const char *wd, const char *dbp, char *out, int *have,
		const char *envname, const char *envval)
{
	if (occ_launch(pt, pid, e, wd, dbp, envname, envval) != 0)
		return -1;
	return read_until_contains(pt->master, out, OUT_CAP, have,
				   "\x1b[?1049h", 10000);
}

static int shutdown_occ(struct pty *pt, pid_t pid, char *out, int *have)
{
	int rc = 0, crc;

	if (send_text(pt->master, "/exit\r", 6) < 0)
		rc = -1;
	if (read_until_contains(pt->master, out, OUT_CAP, have,
				"\x1b[?1049l", 8000) != 0)
		rc = -1;
	crc = wait_child(pid);
	if (crc != 0 && crc != 71)	/* 同 test_plan_pty：71/0 均干净 */
		rc = -1;
	close(pt->master);
	return rc;
}

static int run_s1(const struct envcfg *e)
{
	static char out[OUT_CAP];
	char wd[600], dbp[640], setp[640], audp[640];
	struct pty pt;
	pid_t pid;
	int have = 0, mark, rc = 0;

	g_scn = "S1";
	snprintf(wd, sizeof(wd), "%.480s/S1", e->root);
	mkdir(wd, 0755);
	snprintf(dbp, sizeof(dbp), "%.520s/s1.db", e->root);
	if (boot(&pt, &pid, e, wd, dbp, out, &have, NULL, NULL) != 0) {
		OK(0, "enter-alt-screen");
		return 1;
	}
	OK(1, "enter-alt-screen");

	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/autocompact status", "\xe7\x94\xa8\xe6\x88\xb7"
		      "\xe5\xbc\x80\xe5\x85\xb3=on", 8000) == 0,
	   "status-default-on");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/autocompact off",
		      "\xe5\xb7\xb2\xe5\x85\xb3\xe9\x97\xad"
		      "\xe8\x87\xaa\xe5\x8a\xa8\xe6\x8d\xa2\xe7\xaa\x97",
		      8000) == 0, "off-notice");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark, "/help",
		      "/autocompact", 8000) == 0, "help-has-autocompact");
	OK(wait_new(pt.master, out, OUT_CAP, &have, mark, "/memory", 3000)
	   == 0, "help-has-memory");

	if (shutdown_occ(&pt, pid, out, &have) != 0)
		rc = 1;

	snprintf(setp, sizeof(setp), "%.520s/.occ/settings.toml", e->home);
	snprintf(audp, sizeof(audp), "%.520s/.occ/settings.audit", e->home);
	OK(path_exists(setp) && mode_of(setp) == 0600, "settings-0600");
	OK(file_has(setp, "autocompact = false"), "settings-value-off");
	OK(file_has(audp, "name=autocompact") &&
	   file_has(audp, "old=on") && file_has(audp, "new=off") &&
	   file_has(audp, "source=/autocompact") &&
	   file_has(audp, "result=ok"), "audit-fields");
	return rc;
}

static int run_s2(const struct envcfg *e)
{
	static char out[OUT_CAP];
	char wd[600], dbp[640], setp[640];
	struct pty pt;
	pid_t pid;
	int have = 0, mark, rc = 0;

	g_scn = "S2";
	snprintf(wd, sizeof(wd), "%.480s/S2", e->root);
	mkdir(wd, 0755);
	snprintf(dbp, sizeof(dbp), "%.520s/s1.db", e->root);	/* 同一 DB=重启 */
	if (boot(&pt, &pid, e, wd, dbp, out, &have, NULL, NULL) != 0) {
		OK(0, "enter-alt-screen");
		return 1;
	}
	OK(1, "enter-alt-screen");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/autocompact status", "\xe7\x94\xa8\xe6\x88\xb7"
		      "\xe5\xbc\x80\xe5\x85\xb3=off", 8000) == 0,
	   "restart-keeps-off");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/autocompact on",
		      "\xe5\xb7\xb2\xe5\xbc\x80\xe5\x90\xaf"
		      "\xe8\x87\xaa\xe5\x8a\xa8\xe6\x8d\xa2\xe7\xaa\x97",
		      8000) == 0, "on-notice");
	if (shutdown_occ(&pt, pid, out, &have) != 0)
		rc = 1;
	snprintf(setp, sizeof(setp), "%.520s/.occ/settings.toml", e->home);
	OK(file_has(setp, "autocompact = true"), "settings-value-on");
	return rc;
}

static int run_s3(const struct envcfg *e)
{
	static char out[OUT_CAP];
	char wd[600], dbp[640], setp[640], audp[640];
	struct pty pt;
	pid_t pid;
	int have = 0, mark, rc = 0;

	g_scn = "S3";
	snprintf(wd, sizeof(wd), "%.480s/S3", e->root);
	mkdir(wd, 0755);
	snprintf(dbp, sizeof(dbp), "%.520s/s3.db", e->root);
	if (boot(&pt, &pid, e, wd, dbp, out, &have, NULL, NULL) != 0) {
		OK(0, "enter-alt-screen");
		return 1;
	}
	OK(1, "enter-alt-screen");
	/* 写回默认 on + 检索始终开启 */
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/memory status", "\xe5\x86\x99\xe5\x9b\x9e=on",
		      8000) == 0, "memory-status-write-on");
	OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
		    "\xe6\xa3\x80\xe7\xb4\xa2/\xe6\xb3\xa8\xe5\x85\xa5="
		    "\xe5\xa7\x8b\xe7\xbb\x88\xe5\xbc\x80\xe5\x90\xaf", 3000)
	   == 0, "memory-status-retrieval-always");
	/* /memory off 明确拒绝，写回仍 on */
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark, "/memory off",
		      "\xe4\xb8\x8d\xe6\x8f\x90\xe4\xbe\x9b\xe6\x95\xb4"
		      "\xe4\xbd\x93\xe5\x85\xb3/\xe5\xbc\x80", 8000) == 0,
	   "memory-off-rejected");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/memory status", "\xe5\x86\x99\xe5\x9b\x9e=on",
		      8000) == 0, "memory-off-no-state-change");
	/* write off 成功 */
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/memory write off",
		      "\xe5\xb7\xb2\xe5\x85\xb3\xe9\x97\xad\xe6\x96\xb0"
		      "\xe7\x9a\x84\xe8\xb7\xa8\xe4\xbc\x9a\xe8\xaf\x9d"
		      "\xe5\x86\x99\xe5\x9b\x9e", 8000) == 0,
	   "memory-write-off");
	if (shutdown_occ(&pt, pid, out, &have) != 0)
		rc = 1;
	snprintf(setp, sizeof(setp), "%.520s/.occ/settings.toml", e->home);
	snprintf(audp, sizeof(audp), "%.520s/.occ/settings.audit", e->home);
	OK(file_has(setp, "memory_write = false"), "settings-memory-off");
	OK(file_has(audp, "name=memory_write") &&
	   file_has(audp, "source=/memory") &&
	   file_has(audp, "new=off"), "memory-audit");

	/* 重启仍 off，再 write on 恢复 */
	have = 0;
	if (boot(&pt, &pid, e, wd, dbp, out, &have, NULL, NULL) != 0) {
		OK(0, "restart-enter-alt-screen");
		return 1;
	}
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/memory status", "\xe5\x86\x99\xe5\x9b\x9e=off",
		      8000) == 0, "restart-memory-off");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/memory write on",
		      "\xe5\xb7\xb2\xe5\xbc\x80\xe5\x90\xaf\xe8\xb7\xa8"
		      "\xe4\xbc\x9a\xe8\xaf\x9d\xe5\x86\x99\xe5\x9b\x9e",
		      8000) == 0, "memory-write-on-again");
	if (shutdown_occ(&pt, pid, out, &have) != 0)
		rc = 1;
	return rc;
}

static int run_s4(const struct envcfg *e)
{
	static char out[OUT_CAP];
	char wd[600], dbp[640];
	struct pty pt;
	pid_t pid;
	int have = 0, mark, rc = 0;

	g_scn = "S4";
	snprintf(wd, sizeof(wd), "%.480s/S4", e->root);
	mkdir(wd, 0755);
	snprintf(dbp, sizeof(dbp), "%.520s/s4.db", e->root);
	if (boot(&pt, &pid, e, wd, dbp, out, &have, "OCC_AC", "off") != 0) {
		OK(0, "enter-alt-screen");
		return 1;
	}
	OK(1, "enter-alt-screen");
	OK(cmd_expect(pt.master, out, OUT_CAP, &have, &mark,
		      "/autocompact status", "OCC_AC=off", 8000) == 0,
	   "status-env-gate-off");
	OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
		    "\xe7\x94\xa8\xe6\x88\xb7\xe5\xbc\x80\xe5\x85\xb3=on",
		    3000) == 0, "status-user-switch-visible");
	if (shutdown_occ(&pt, pid, out, &have) != 0)
		rc = 1;
	return rc;
}

int main(void)
{
	char root[160], home1[192], home2[192], home3[192];
	char toml[640], polp[640], occbin[640];
	struct envcfg e;
	int port = 1;

	signal(SIGPIPE, SIG_IGN);

	if (access("../../../user/ai-runtime/occ/occ", X_OK) != 0) {
		printf("test_settings_pty: SKIP（../../../user/ai-runtime/occ/occ"
		       " 未构建——occ 顶层 make all 后生效）\n");
		return 0;
	}
	snprintf(root, sizeof(root), "/tmp/btui-b3set-%d", (int)getpid());
	snprintf(home1, sizeof(home1), "/tmp/uxo_b3set_home1_%d",
		 (int)getpid());
	snprintf(home2, sizeof(home2), "/tmp/uxo_b3set_home2_%d",
		 (int)getpid());
	snprintf(home3, sizeof(home3), "/tmp/uxo_b3set_home3_%d",
		 (int)getpid());
	if (mkdir(root, 0755) != 0 || mkdir(home1, 0700) != 0 ||
	    mkdir(home2, 0700) != 0 || mkdir(home3, 0700) != 0) {
		printf("FAIL fixture root/home\n");
		return 1;
	}
	snprintf(toml, sizeof(toml), "%.520s/model.toml", root);
	{
		FILE *f = fopen(toml, "w");

		if (!f)
			return 1;
		fprintf(f, "[models.cloud]\n"
			"provider_type = \"openai_compatible\"\n"
			"model_name = \"mock-model\"\n"
			"base_url = \"http://127.0.0.1:%d/v1\"\n"
			"api_key = \"mock-key-not-real\"\n", port);
		fclose(f);
	}
	snprintf(polp, sizeof(polp), "%.520s/policy.conf", root);
	{
		FILE *f = fopen(polp, "w");

		if (!f)
			return 1;
		fputs("[root]\nmode = privileged\n"
		      "[wheel]\nmode = privileged\ngroup = p52-nogrp\n"
		      "[default]\nmode = privileged\n", f);
		fclose(f);
	}
	snprintf(occbin, sizeof(occbin), "%.520s/occ", root);
	{
		char cmd[1200];

		snprintf(cmd, sizeof(cmd),
			 "cp ../../../user/ai-runtime/occ/occ %.500s", occbin);
		if (system(cmd) != 0 || access(occbin, X_OK) != 0) {
			printf("FAIL fixture occ copy\n");
			return 1;
		}
	}

	memset(&e, 0, sizeof(e));
	e.root = root;
	e.toml = toml;
	e.polp = polp;
	e.occbin = occbin;

	e.home = home1;
	run_s1(&e);
	run_s2(&e);		/* 同 HOME：重启保留 off → 恢复 on */

	e.home = home2;
	run_s3(&e);		/* 写回开关：拒绝 /memory off、write off 持久 */

	e.home = home3;
	run_s4(&e);		/* OCC_AC=off：环境总闸如实 */

	printf("test_settings_pty: %s (%d ok, %d fail)\n",
	       n_fail ? "FAIL" : "ALL GREEN", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
