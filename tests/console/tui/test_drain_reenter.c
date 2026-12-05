/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_drain_reenter.c - CON-01 G3：缓冲汇排空重入回归
 *
 * 致命信号（SIGTERM/SIGHUP/SIGINT）落进排空途中时，致命处理器经
 * tui_term_leave 再次进入 tui_sink_drain。旧实现的嵌套排空从偏移 0
 * 重写整帧（诊断实测：245,760 字节的帧致命收口写到 282,112–287,232
 * 字节；串口 115200 上相当于死前多吐约 21 秒，期间控制台链无法重启）。
 * 修正：排空不可重入——in_drain 置位期间再入立返 0、不碰缓冲。
 * 断言：
 *   N1 单元：in_drain 置位时再入 → 返回 0、blen 不动、标志不被嵌套层清掉
 *   N2 单元：未置位时正常排空语义不变（blen=0、stats_drains++）
 *   P1 进程级：pty 上真 tui_term_enter + 256KB 帧排空中途收 SIGTERM，
 *      慢读端收到的总字节 < 旧实现下界（旧=已读部分+整帧重写），且
 *      子进程仍按 SIGTERM 死（收口没有吞掉信号）、3 秒内结束
 *
 * 读法：P1 的上界 NEW_MAX=已读 64KB + 在途 96KB 余量；旧实现即使扣掉
 * 收口时 TCSAFLUSH 丢掉的在途字节，也 ≥ 已读 64KB + 256KB − 64KB。
 */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE 1

#include "tui_core.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define FRAME_BYTES	(256 * 1024)
#define PRE_READ	(64 * 1024)
#define NEW_MAX		(PRE_READ + 96 * 1024)
#define OLD_MIN		(PRE_READ + FRAME_BYTES - 64 * 1024)

static uint64_t now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000;
}

/* ---- 单元：重入防护本体 ---- */

static void test_unit(void)
{
	tui_sink s;
	int fds[2];

	OK(pipe(fds) == 0, "N-pipe");
	if (fds[0] < 0)
		return;
	OK(tui_sink_init_fd_buf(&s, fds[1]) == 0, "N-init");
	s.fn(s.ctx, "abc", 3);
	s.in_drain = 1;
	OK(tui_sink_drain(&s) == 0, "N1-nested-returns-0");
	OK(s.blen == 3, "N1-blen-untouched");
	OK(s.in_drain == 1, "N1-flag-not-cleared-by-nested");
	s.in_drain = 0;
	OK(tui_sink_drain(&s) == 0 && s.blen == 0 && s.stats_drains == 1,
	   "N2-normal-drain-unchanged");
	tui_sink_fini(&s);
	close(fds[0]);
	close(fds[1]);
}

/* ---- 进程级：pty 上真终端收口链 ---- */

static char g_frame[FRAME_BYTES];

static void drain_child(void)
{
	static tui_sink sink;
	static tui_term term;
	size_t i;

	for (i = 0; i < sizeof(g_frame); i++)
		g_frame[i] = (char)('!' + (i * 7 + i / 251) % 90);
	tui_sink_init_fd_buf(&sink, STDIN_FILENO);
	tui_term_init(&term, STDIN_FILENO);
	term.bsink = &sink;
	unsetenv("OCC_TUI_WD_MS");		/* 关看门狗：只测信号重入 */
	unsetenv("TERM");
	if (tui_term_enter(&term) != 0)
		_exit(96);
	sink.fn(sink.ctx, g_frame, FRAME_BYTES);
	(void)tui_sink_drain(&sink);
	_exit(0);				/* 正常排完（信号没来） */
}

/* 读一段（非阻塞 master）；无数据等 ≤50ms。返回读到的字节数 */
static ssize_t pump(int fd)
{
	static char buf[8192];
	struct pollfd p;
	ssize_t n;

	p.fd = fd;
	p.events = POLLIN;
	p.revents = 0;
	if (poll(&p, 1, 50) < 0)
		return -1;
	if (!p.revents)
		return 0;
	n = read(fd, buf, sizeof(buf));
	return n;
}

static int child_alive(pid_t pid)
{
	int st = 0;

	return waitpid(pid, &st, WNOHANG) == 0;
}

static void test_proc(void)
{
	int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
	const char *name;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	pid_t pid;
	long total = 0, pre = 0;
	int st = 0, alive_at_signal = 0, ended_ms = -1;
	uint64_t t0, tsig;

	OK(master >= 0 && grantpt(master) == 0 && unlockpt(master) == 0 &&
	   (name = ptsname(master)) != NULL, "P-pty-open");
	if (master < 0 || !name)
		return;
	(void)ioctl(master, TIOCSWINSZ, &ws);
	t0 = now_ms();
	pid = fork();
	if (pid == 0) {
		int s = open(name, O_RDWR | O_NOCTTY);

		close(master);
		if (s < 0)
			_exit(90);
		if (setsid() < 0 || ioctl(s, TIOCSCTTY, 0) != 0)
			_exit(91);
		if (dup2(s, STDIN_FILENO) < 0)
			_exit(92);
		if (s > STDERR_FILENO)
			close(s);
		drain_child();
		_exit(99);
	}

	/* 慢读：每读一段歇 5ms，读到 PRE_READ 为止——此时 256KB 帧必然
	 * 还在途（pty 在途上限远小于 256KB−64KB） */
	while (pre < PRE_READ && now_ms() - t0 < 10000) {
		ssize_t n = pump(master);

		if (n > 0)
			pre += (long)n;
		else if (n < 0)
			break;
		else
			usleep(5000);
	}
	alive_at_signal = child_alive(pid);
	tsig = now_ms();
	OK(kill(pid, SIGTERM) == 0, "P-signal-sent");
	OK(pre >= PRE_READ, "P-read-enough-before-signal");
	OK(alive_at_signal, "P-child-mid-drain-at-signal");

	/* 读到对端消亡为止（EIO/EOF），封顶 3 秒 */
	while (now_ms() - tsig < 3000) {
		ssize_t n = pump(master);

		if (n > 0)
			total += (long)n;
		else if (n == 0)
			usleep(5000);
		else
			break;
	}
	ended_ms = (int)(now_ms() - tsig);
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
	close(master);
	OK(WIFSIGNALED(st) && WTERMSIG(st) == SIGTERM,
	   "P1-child-dies-by-sigterm");
	OK(ended_ms < 3000, "P1-death-prompt");
	OK(total > 0 && total < NEW_MAX, "P1-no-frame-rewrite");
	if (total >= NEW_MAX)
		printf("  dbg: total=%ld pre=%ld (old-impl would be >= %d)\n",
		       total, pre, OLD_MIN);
	printf("  info: bytes after signal=%ld before=%ld ended_ms=%d\n",
	       total, pre, ended_ms);
}

int main(void)
{
	signal(SIGPIPE, SIG_IGN);
	unsetenv("FBTERM");
	test_unit();
	test_proc();
	printf("test_drain_reenter: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
