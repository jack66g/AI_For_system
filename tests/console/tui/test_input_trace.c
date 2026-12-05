/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_input_trace.c - CON-01：输入到达留痕（tui_input_trace）回归
 *
 * 留痕把「输入能到达」从只能靠回显反推，变成 occ 进程内的被动证据
 * （累计读入字节 + 事件环丢弃数）。断言：
 *   U1 缺省关闭：env 未设 → 不落任何文件（连 ~/.aikernel 都不建）
 *   U2 "0"=关闭
 *   U3 "1"=缺省位置 $HOME/.aikernel/console-input.last：目录 0700、
 *      文件 0600、定宽 160 字节单行、bytes 累计、drop/pend 如实
 *   U4 显式路径父目录不存在=静默关闭（不崩、不建目录）
 *   U5 符号链接目标不被改写（O_NOFOLLOW）
 *   V1 视图进程级（pty 上跑真 tui_view_run）：写入 /exit\r → 记录
 *      bytes=6，且文件不含 "/exit"
 *   G1 登录门进程级（pty 上跑真 tui_gate_enter）：写入 1 字节 → bytes=1
 *
 * 留痕状态是进程级静态——每个用例在 fork 子进程内调用、父进程验文件。
 * 纪律：每段有界不挂起。
 */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE 1

#include "tui_core.h"
#include "tui_gate.h"
#include "tui_input_trace.h"
#include "tui_view.h"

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
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define TRACE_REC 160

static char g_dir[96];

static void rm_rf_one(const char *path)
{
	unlink(path);
	rmdir(path);
}

static int fresh_dir(void)
{
	char tpl[] = "/tmp/con01-trace-XXXXXX";
	char *d = mkdtemp(tpl);

	if (!d)
		return -1;
	snprintf(g_dir, sizeof(g_dir), "%s", d);
	return 0;
}

struct rec {
	unsigned long long t;
	unsigned long bytes;
	int drop;
	int pend;
};

/* 读一条定宽记录：恰 TRACE_REC 字节、行尾换行、行内无第二个换行 */
static int parse_rec(const char *path, struct rec *r)
{
	char buf[TRACE_REC + 8];
	FILE *f = fopen(path, "r");
	size_t n;
	int i;

	if (!f)
		return -1;
	n = fread(buf, 1, sizeof(buf), f);
	fclose(f);
	if (n != TRACE_REC || buf[TRACE_REC - 1] != '\n')
		return -1;
	for (i = 0; i < TRACE_REC - 1; i++)
		if (buf[i] == '\n')
			return -1;
	if (sscanf(buf, "v=1 t=%llu bytes=%lu drop=%d pend=%d",
		   &r->t, &r->bytes, &r->drop, &r->pend) != 4)
		return -1;
	return 0;
}

static int mode_of(const char *path, mode_t *mode)
{
	struct stat st;

	if (stat(path, &st) != 0)
		return -1;
	*mode = st.st_mode & 0777;
	return 0;
}

static int exists(const char *path)
{
	struct stat st;

	return lstat(path, &st) == 0;
}

/* fork 跑一段留痕调用；返回子进程退出码（信号死 -1） */
static int run_child(void (*fn)(void))
{
	pid_t pid = fork();
	int st = 0;

	if (pid < 0)
		return -1;
	if (pid == 0) {
		fflush(NULL);
		fn();
		_exit(0);
	}
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
	return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* ---- 单元用例（子进程体） ---- */

static void u_off_env(void)
{
	unsetenv("AIK_CONSOLE_INPUT_TRACE");
	setenv("HOME", g_dir, 1);
	tui_input_trace_note(5, 0, 0);
	tui_input_trace_flush();
}

static void u_off_zero(void)
{
	setenv("AIK_CONSOLE_INPUT_TRACE", "0", 1);
	setenv("HOME", g_dir, 1);
	tui_input_trace_note(5, 0, 0);
	tui_input_trace_flush();
}

static void u_default_on(void)
{
	setenv("AIK_CONSOLE_INPUT_TRACE", "1", 1);
	setenv("HOME", g_dir, 1);
	tui_input_trace_note(5, 0, 0);
	tui_input_trace_note(7, 3, 2);
	tui_input_trace_flush();
}

static char g_explicit[192];

static void u_explicit_missing_dir(void)
{
	setenv("AIK_CONSOLE_INPUT_TRACE", g_explicit, 1);
	tui_input_trace_note(3, 0, 0);
}

static void u_symlink(void)
{
	setenv("AIK_CONSOLE_INPUT_TRACE", g_explicit, 1);
	tui_input_trace_note(3, 0, 0);
}

/* ---- 进程级：pty 上跑真视图 / 真登录门 ---- */

static char g_trace[192], g_gate[112], g_gate_last[128];

static void view_child(void)
{
	tui_view *v;

	setenv("AIK_CONSOLE_INPUT_TRACE", g_trace, 1);
	unsetenv("FBTERM");			/* 本测试进程不得被击毙 */
	unsetenv("OCC_LANG");
	v = tui_view_create(NULL);
	if (!v)
		_exit(10);
	_exit(tui_view_run(v) == 0 ? 0 : 11);
}

static void gate_child(void)
{
	char h[TUI_GATE_HASH_LEN];

	setenv("AIK_CONSOLE_GATE", g_gate, 1);
	setenv("AIK_CONSOLE_GATE_LAST", g_gate_last, 1);
	unsetenv("AIK_CONSOLE_GATE_SKIP");
	setenv("AIK_CONSOLE_INPUT_TRACE", g_trace, 1);
	unsetenv("FBTERM");
	unsetenv("OCC_LANG");
	if (tui_gate_hash("con01-trace-pw", h) != 0 ||
	    tui_gate_write(g_gate, h) != 0)
		_exit(95);
	(void)tui_gate_enter();
	_exit(0);
}

/* poll+read 直到 needle 出现或超时；返回累计字节数（超时 -1） */
static uint64_t now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000;
}

/* 手写子串搜索（memmem 是 GNU 扩展，口径同 test_view_pty） */
static int has_bytes(const char *hay, size_t haylen, const char *needle)
{
	size_t nlen = strlen(needle), i;

	if (nlen == 0 || haylen < nlen)
		return 0;
	for (i = 0; i + nlen <= haylen; i++)
		if (!memcmp(hay + i, needle, nlen))
			return 1;
	return 0;
}

static long read_until(int fd, const char *needle, int limit_ms)
{
	static char buf[64 * 1024];
	size_t have = 0, nlen = strlen(needle);
	uint64_t t0 = now_ms();

	for (;;) {
		struct pollfd p;
		ssize_t n;

		if (now_ms() - t0 > (uint64_t)limit_ms)
			return -1;
		p.fd = fd;
		p.events = POLLIN;
		p.revents = 0;
		if (poll(&p, 1, 100) < 0)
			continue;
		if (!p.revents)
			continue;
		n = read(fd, buf + have, sizeof(buf) - have);
		if (n <= 0)
			return -1;
		have += (size_t)n;
		if (have >= nlen && has_bytes(buf, have, needle))
			return (long)have;
	}
}

/* 等对端吐出首字节（登录门无进屏序列可等；超时 0） */
static int read_any(int fd, int limit_ms)
{
	char tmp[256];
	struct pollfd p;
	uint64_t t0 = now_ms();

	for (;;) {
		p.fd = fd;
		p.events = POLLIN;
		p.revents = 0;
		if (poll(&p, 1, 100) < 0)
			continue;
		if (p.revents && read(fd, tmp, sizeof(tmp)) > 0)
			return 1;
		if (now_ms() - t0 > (uint64_t)limit_ms)
			return 0;
	}
}

static void msleep(int ms)
{
	usleep((useconds_t)ms * 1000);
}

int main(void)
{
	char p[192];
	struct rec r;
	mode_t mode;
	int rc;

	signal(SIGPIPE, SIG_IGN);
	if (fresh_dir() != 0) {
		printf("FAIL mkdtemp\n");
		return 1;
	}
	snprintf(p, sizeof(p), "%s/.aikernel", g_dir);

	/* ---- U1 缺省关闭 ---- */
	rc = run_child(u_off_env);
	OK(rc == 0, "U1-child-ok");
	OK(!exists(p), "U1-default-off-no-dir");

	/* ---- U2 "0"=关闭 ---- */
	rc = run_child(u_off_zero);
	OK(rc == 0, "U2-child-ok");
	OK(!exists(p), "U2-zero-off-no-dir");

	/* ---- U3 "1"=缺省位置 ---- */
	rc = run_child(u_default_on);
	OK(rc == 0, "U3-child-ok");
	snprintf(p, sizeof(p), "%s/.aikernel", g_dir);
	OK(mode_of(p, &mode) == 0 && mode == 0700, "U3-dir-0700");
	snprintf(p, sizeof(p), "%s/.aikernel/console-input.last", g_dir);
	OK(mode_of(p, &mode) == 0 && mode == 0600, "U3-file-0600");
	memset(&r, 0, sizeof(r));
	OK(parse_rec(p, &r) == 0, "U3-record-parses");
	OK(r.bytes == 12, "U3-bytes-accumulated");
	OK(r.drop == 3 && r.pend == 2, "U3-drop-pend-as-passed");
	OK(r.t > 1700000000000ull, "U3-timestamp-ms");
	rm_rf_one(p);
	snprintf(p, sizeof(p), "%s/.aikernel", g_dir);
	rm_rf_one(p);

	/* ---- U4 显式路径：父目录不存在=静默关闭 ---- */
	snprintf(g_explicit, sizeof(g_explicit), "%s/nope/x.trace", g_dir);
	rc = run_child(u_explicit_missing_dir);
	OK(rc == 0, "U4-child-ok");
	snprintf(p, sizeof(p), "%s/nope", g_dir);
	OK(!exists(p), "U4-no-dir-created");

	/* ---- U5 符号链接目标不被改写 ---- */
	{
		char victim[192], link[192];
		char got[64];
		FILE *f;
		size_t n;

		snprintf(victim, sizeof(victim), "%s/victim", g_dir);
		snprintf(link, sizeof(link), "%s/link.trace", g_dir);
		f = fopen(victim, "w");
		OK(f != NULL, "U5-victim-create");
		if (f) {
			fputs("VICTIM\n", f);
			fclose(f);
		}
		OK(symlink(victim, link) == 0, "U5-symlink-create");
		snprintf(g_explicit, sizeof(g_explicit), "%s", link);
		rc = run_child(u_symlink);
		OK(rc == 0, "U5-child-ok");
		memset(got, 0, sizeof(got));
		f = fopen(victim, "r");
		n = f ? fread(got, 1, sizeof(got) - 1, f) : 0;
		if (f)
			fclose(f);
		OK(n == 7 && !strcmp(got, "VICTIM\n"), "U5-victim-untouched");
		unlink(link);
		unlink(victim);
	}

	/* ---- V1 视图进程级：/exit\r → bytes=6 ---- */
	{
		int master = posix_openpt(O_RDWR | O_NOCTTY);
		const char *name = NULL;
		struct winsize ws = { .ws_row = 24, .ws_col = 80 };
		pid_t pid;
		int st = 0, w;

		snprintf(g_trace, sizeof(g_trace), "%s/v.trace", g_dir);
		OK(master >= 0 && grantpt(master) == 0 && unlockpt(master) == 0 &&
		   (name = ptsname(master)) != NULL, "V1-pty-open");
		if (master >= 0 && name) {
			int slave = open(name, O_RDWR | O_NOCTTY);

			(void)ioctl(master, TIOCSWINSZ, &ws);
			pid = fork();
			if (pid == 0) {
				close(master);
				if (setsid() < 0)
					_exit(12);
				if (ioctl(slave, TIOCSCTTY, 0) < 0)
					_exit(13);
				if (dup2(slave, STDIN_FILENO) < 0 ||
				    dup2(slave, STDOUT_FILENO) < 0 ||
				    dup2(slave, STDERR_FILENO) < 0)
					_exit(14);
				if (slave > STDERR_FILENO)
					close(slave);
				setenv("HOME", g_dir, 1);
				view_child();
				_exit(99);
			}
			close(slave);
			OK(read_until(master, "\x1b[?1049h", 5000) > 0,
			   "V1-enter-seq");
			OK(write(master, "/exit\r", 6) == 6, "V1-write-exit");
			OK(read_until(master, "\x1b[?1049l", 5000) > 0,
			   "V1-leave-seq");
			for (w = 0; w < 50; w++) {
				if (waitpid(pid, &st, WNOHANG) == pid)
					break;
				msleep(100);
			}
			if (w == 50) {
				kill(pid, SIGKILL);
				while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
					;
			}
			close(master);
			OK(w < 50 && WIFEXITED(st) && WEXITSTATUS(st) == 0,
			   "V1-view-exit-0");
			memset(&r, 0, sizeof(r));
			rc = parse_rec(g_trace, &r);
			OK(rc == 0, "V1-record-parses");
			if (rc != 0)
				printf("  dbg: V1 record rc=%d errno=%d\n", rc,
				       errno);
			OK(rc == 0 && r.bytes == 6, "V1-bytes-equals-typed");
			if (rc == 0 && r.bytes != 6)
				printf("  dbg: V1 bytes=%lu\n", r.bytes);
			{
				char buf[256];
				FILE *f = fopen(g_trace, "r");
				size_t n = f ? fread(buf, 1, sizeof(buf), f) : 0;

				if (f)
					fclose(f);
				OK(n > 0 && !has_bytes(buf, n, "/exit"),
				   "V1-no-key-content");
			}
		}
	}

	/* ---- G1 登录门进程级：1 字节 → bytes=1 ---- */
	{
		int master = posix_openpt(O_RDWR | O_NOCTTY);
		const char *name = NULL;
		struct winsize ws = { .ws_row = 24, .ws_col = 80 };
		pid_t pid;
		int st = 0;

		snprintf(g_gate, sizeof(g_gate), "%s/gate", g_dir);
		snprintf(g_gate_last, sizeof(g_gate_last), "%s/gate.last", g_dir);
		snprintf(g_trace, sizeof(g_trace), "%s/g.trace", g_dir);
		OK(master >= 0 && grantpt(master) == 0 && unlockpt(master) == 0 &&
		   (name = ptsname(master)) != NULL, "G1-pty-open");
		if (master >= 0 && name) {
			int slave = open(name, O_RDWR | O_NOCTTY);

			(void)ioctl(master, TIOCSWINSZ, &ws);
			pid = fork();
			if (pid == 0) {
				close(master);
				if (setsid() < 0)
					_exit(12);
				if (ioctl(slave, TIOCSCTTY, 0) < 0)
					_exit(13);
				if (dup2(slave, STDIN_FILENO) < 0 ||
				    dup2(slave, STDOUT_FILENO) < 0 ||
				    dup2(slave, STDERR_FILENO) < 0)
					_exit(14);
				if (slave > STDERR_FILENO)
					close(slave);
				setenv("HOME", g_dir, 1);
				gate_child();
				_exit(99);
			}
			close(slave);
			OK(read_any(master, 5000) == 1, "G1-gate-drew");
			/* 首帧已出=raw 已置位；再留一拍避开首帧后的重绘 */
			msleep(300);
			OK(write(master, "x", 1) == 1, "G1-write-byte");
			msleep(500);
			kill(pid, SIGKILL);
			while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
				;
			close(master);
			memset(&r, 0, sizeof(r));
			rc = parse_rec(g_trace, &r);
			OK(rc == 0 && r.bytes == 1, "G1-gate-notes-input");
			if (rc != 0)
				printf("  dbg: G1 record rc=%d errno=%d\n", rc,
				       errno);
			else if (r.bytes != 1)
				printf("  dbg: G1 bytes=%lu\n", r.bytes);
		}
	}

	snprintf(p, sizeof(p), "%s/v.trace", g_dir);
	rm_rf_one(p);
	snprintf(p, sizeof(p), "%s/g.trace", g_dir);
	rm_rf_one(p);
	snprintf(p, sizeof(p), "%s/gate", g_dir);
	rm_rf_one(p);
	snprintf(p, sizeof(p), "%s/gate.last", g_dir);
	rm_rf_one(p);
	OK(rmdir(g_dir) == 0, "cleanup-rmdir");
	printf("test_input_trace: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
