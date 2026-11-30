/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_shell_pty.c - B2 /shell 退役守卫 + 单条命令语义迁移到 /~（pty 驱动真 occ）
 *
 * 背景（B2/D3/D5）：/shell 交互逃逸与单条形态随旧 shell 产品面一并退役，
 * 仅保留 /bin/sh 作为系统脚本解释器（仓内 46 处脚本依赖），系统命令改由
 * /~ 在沙箱内执行（PL-1，租约/W2/审计照常生效）。本文件保留 pty 启动
 * occ 的 fixture 与 rc=71 收尾，断言改为退役守卫 + 迁移覆盖。
 *
 * 断言去向登记（D5：不删断言变绿，逐条记明迁移或退役等价覆盖）：
 *   S1 交互往返（/shell → 退屏 → 提示行「occ: 已退至 shell——exit 返回
 *      occ」→ 子壳存活 → exit 7 → 回屏 → 注记「shell 退出码 7·cwd=…」）
 *      已随 /shell 产品面退役；等价覆盖：test_tilde_pty.c 的 T1
 *      （块头 `▌shell $ <cmd>` / 块尾 `[exit=0 · cwd=… · Nms]` / 输出）
 *      与 T10（/exit → rc=71）逐项承接。D2 另定 v1 不做交互式 TTY
 *      （/~ 对 vi/top/less 等预检拒绝，不挂死界面）。
 *   S2 带参形态（/shell <cmd> → 退屏 → 命令输出 → 回屏 → 「退出码 0」）
 *      迁移为 /~ 系统命令：本套 S2m 断言 /~sh -c 'echo …' 的输出与
 *      块尾 [exit=0（沙箱执行器同源；test_tilde_pty T1 亦覆盖同形态）。
 *   现行断言：
 *   S1r 退役守卫：输入 /shell → TUI unknown command 文案（tui_view.c
 *      on_command 回退路径），且无「已退至 shell」提示、无退屏。
 *   S2m 迁移：/~sh -c 'echo B2-NOSHELL-OK' → 输出 B2-NOSHELL-OK +
 *      块尾 [exit=0（单条命令语义不丢）。
 *   S3  收尾：/exit → 退屏 + 子进程 rc=71（注销语义不变）。
 * 手法 test_tilde_pty/test_su_pty 同源；断言以匹配位置为界只认其后字节
 * （读块常合并——位置界抗合块）。
 * 前置：../../../user/ai-runtime/occ/occ 已构建（occ 顶层 make all）；
 * aik-sandbox 与 sudo -n 可用（occ 沙箱执行红线）；未构建诚实 skip（exit 0）。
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
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define OUT_CAP (512 * 1024)

struct pty {
	int master, slave;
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

static const char *find_bytes(const char *hay, int len, const char *needle)
{
	int nl = (int)strlen(needle);
	int i;

	if (nl == 0 || len < nl)
		return NULL;
	for (i = 0; i + nl <= len; i++)
		if (memcmp(hay + i, needle, (size_t)nl) == 0)
			return hay + i;
	return NULL;
}

/* 只认 from 起字节；命中返回匹配起点（后续断言以它为界——抗读块
 * 合并），超时/错误返回 -1 */
static int wait_new(int fd, char *buf, int cap, int *have, int from,
		    const char *needle, int timeout_ms)
{
	struct timespec start, now;
	const int nlen = (int)strlen(needle);

	if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
		return -1;
	for (;;) {
		struct pollfd p;
		int r;
		ssize_t n;

		if (*have - from >= nlen) {
			const char *hit = find_bytes(buf + from,
						      *have - from, needle);

			if (hit)
				return (int)(hit - buf);
		}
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

/* 剥除 ANSI 转义（CSI/OSC/其他 ESC）到 dst；返回剥后长度。全屏重绘会把
 * 块尾按屏幕序逐段带 SGR 回放，raw 字节里 "[exit=0" 可能被样式码打断。 */
static int strip_ansi(const char *src, int len, char *dst, int cap)
{
	int i = 0, o = 0;

	while (i < len && o < cap - 1) {
		unsigned char c = (unsigned char)src[i];

		if (c == 0x1b) {
			if (i + 1 < len && src[i + 1] == '[') {
				i += 2;
				while (i < len &&
				       !(src[i] >= 0x40 && src[i] <= 0x7e))
					i++;
				if (i < len)
					i++;
				continue;
			}
			if (i + 1 < len && src[i + 1] == ']') {
				i += 2;
				while (i < len && src[i] != '\a' &&
				       !(src[i] == 0x1b && i + 1 < len &&
					 src[i + 1] == '\\'))
					i++;
				if (i < len && src[i] == '\a')
					i++;
				else
					i += (i + 1 < len) ? 2 : 1;
				continue;
			}
			i += (i + 1 < len) ? 2 : 1;
			continue;
		}
		dst[o++] = src[i++];
	}
	dst[o] = '\0';
	return o;
}

/* ANSI-stripped 版 wait_new（footer/输出断言用；全屏重绘可能逐段插
 * SGR，raw 扫描不可靠）。返回剥后文本内的匹配偏移（>=0 即命中）。 */
static int wait_new_stripped(int fd, char *buf, int cap, int *have, int from,
			     const char *needle, int timeout_ms)
{
	static char st[OUT_CAP];
	struct timespec start, now;

	if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
		return -1;
	for (;;) {
		const char *hit;

		strip_ansi(buf + from, *have - from, st, sizeof(st));
		hit = find_bytes(st, (int)strlen(st), needle);
		if (hit)
			return (int)(hit - st);
		if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
			return -1;
		{
			long long remain = timeout_ms -
				((now.tv_sec - start.tv_sec) * 1000LL +
				 (now.tv_nsec - start.tv_nsec) / 1000000LL);
			struct pollfd p;
			int r;
			ssize_t n;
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
}

static int wait_child(pid_t pid)
{
	int st = 0, w;

	for (w = 0; w < 50; w++) {
		if (waitpid(pid, &st, WNOHANG) == pid)
			return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
		usleep(100000);
	}
	kill(pid, SIGKILL);
	waitpid(pid, &st, 0);
	return -1;
}

static void w_or_die(int fd, const char *s)
{
	if (write(fd, s, strlen(s)) < 0)
		printf("FAIL write %s\n", s);
}

int main(void)
{
	static char out[OUT_CAP];
	int have = 0, pos, enter1, foot;
	char tmpl[] = "/tmp/btui-o2-XXXXXX";
	char *tmp;
	char toml[512], dbp[512], homep[512], occbin[512];
	struct pty pt;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	pid_t pid;
	int rc;

	signal(SIGPIPE, SIG_IGN);

	if (access("../../../user/ai-runtime/occ/occ", X_OK) != 0) {
		printf("test_shell_pty: SKIP（../../../user/ai-runtime/occ/occ 未构建——occ 顶层 "
		       "make all 后生效）\n");
		return 0;
	}
	tmp = mkdtemp(tmpl);
	if (!tmp) {
		printf("FAIL mkdtemp\n");
		return 1;
	}
	/* mkdtemp 建 0700；/~ 沙箱内 cd <workdir> 以沙箱 uid 视角需要可进入
	 * （test_tilde_pty 的 mkdir 0755 同面）——否则 footer 是 exit=2
	 * 「cd: can't cd to …」。fixture 无凭据，0755 安全。 */
	(void)chmod(tmp, 0755);
	snprintf(toml, sizeof(toml), "%s/model.toml", tmp);
	snprintf(dbp, sizeof(dbp), "%s/sessions.db", tmp);
	snprintf(homep, sizeof(homep), "%s/home", tmp);
	snprintf(occbin, sizeof(occbin), "%s/occ", tmp);
	mkdir(homep, 0700);
	{
		FILE *f = fopen(toml, "w");

		if (!f ||
		    fputs("[models.cloud]\n"
			  "provider_type = \"openai_compatible\"\n"
			  "model_name = \"mock-model\"\n"
			  "base_url = \"http://127.0.0.1:9/v1\"\n"
			  "api_key = \"mock-key-not-real\"\n", f) < 0) {
			printf("FAIL fixture toml\n");
			return 1;
		}
		fclose(f);
	}
	/* occ 拷入 fixture（子进程 chdir(tmp) 后 ../../../user/ai-runtime/occ/occ 不可达——
	 * 手法 test_su_pty 同源） */
	{
		char cmd[1100];

		snprintf(cmd, sizeof(cmd), "cp ../../../user/ai-runtime/occ/occ %s", occbin);
		if (system(cmd) != 0 || access(occbin, X_OK) != 0) {
			printf("FAIL fixture occ copy\n");
			return 1;
		}
	}

	if (pty_open(&pt) != 0) {
		printf("FAIL pty_open\n");
		return 1;
	}
	(void)ioctl(pt.slave, TIOCSWINSZ, &ws);
	pid = fork();
	if (pid < 0) {
		printf("FAIL fork\n");
		return 1;
	}
	if (pid == 0) {
		close(pt.master);
		if (setsid() < 0)
			_exit(12);
		if (ioctl(pt.slave, TIOCSCTTY, 0) < 0)
			_exit(13);
		if (dup2(pt.slave, STDIN_FILENO) < 0 ||
		    dup2(pt.slave, STDOUT_FILENO) < 0 ||
		    dup2(pt.slave, STDERR_FILENO) < 0)
			_exit(14);
		if (pt.slave > STDERR_FILENO)
			close(pt.slave);
		if (chdir(tmp) != 0)
			_exit(15);
		setenv("OCC_MODEL_TOML", toml, 1);
		setenv("OCC_DB", dbp, 1);
		setenv("HOME", homep, 1);
		setenv("TERM", "xterm", 1);
		setenv("AIK_CONSOLE_GATE_SKIP", "1", 1);
		execl(occbin, "occ", (char *)NULL);
		_exit(127);
	}
	close(pt.slave);
	pt.slave = -1;

	/* ---- 进屏 ---- */
	enter1 = wait_new(pt.master, out, OUT_CAP, &have, 0,
			  "\x1b[?1049h", 15000);
	OK(enter1 >= 0, "enter-alt-screen");

	/* ---- S1r：/shell 退役守卫——unknown command，不逃逸、不退屏 ---- */
	usleep(250000);
	pos = have;
	w_or_die(pt.master, "/shell\r");
	foot = wait_new(pt.master, out, OUT_CAP, &have, pos,
			"unknown command", 10000);
	OK(foot >= 0, "s1r-unknown-command");
	OK(find_bytes(out, have, "已退至 shell") == NULL,
	   "s1r-no-bash-escape-hint");
	if (enter1 >= 0)
		OK(find_bytes(out + enter1, have - enter1,
			      "\x1b[?1049l") == NULL,
		   "s1r-no-leave-alt-screen");

	/* ---- S2m：单条命令语义迁移到 /~（沙箱执行 → 输出 + 块尾 exit=0） ---- */
	usleep(250000);
	pos = have;
	w_or_die(pt.master, "/~sh -c 'echo B2-NOSHELL-OK'\r");
	foot = wait_new(pt.master, out, OUT_CAP, &have, pos,
			"shell $ sh -c 'echo B2-NOSHELL-OK'", 15000);
	OK(foot >= 0, "s2m-block-header");
	foot = wait_new_stripped(pt.master, out, OUT_CAP, &have, pos,
				 "B2-NOSHELL-OK", 8000);
	OK(foot >= 0, "s2m-command-output");
	/* footer 断言用 ANSI-stripped 文本：全屏重绘会按屏幕序逐段回放
	 * 并插 SGR，raw 字节扫描不可靠（footer 也可能与重绘合块）。 */
	foot = wait_new_stripped(pt.master, out, OUT_CAP, &have, pos,
				 "exit=0", 10000);
	OK(foot >= 0, "s2m-footer-exit-0");
	if (foot < 0) {
		static char dbg[OUT_CAP];
		int dn = strip_ansi(out, have, dbg, sizeof(dbg));
		int ds = dn > 1200 ? dn - 1200 : 0;

		printf("  [pty tail stripped] %.*s\n", dn - ds, dbg + ds);
	}

	/* ---- S3：/exit → 退屏 + rc=71（注销语义不受退役影响） ---- */
	usleep(300000);
	pos = have;
	w_or_die(pt.master, "/exit\r");
	foot = wait_new(pt.master, out, OUT_CAP, &have, pos,
			"\x1b[?1049l", 8000);
	OK(foot >= 0, "s3-exit-leave");
	rc = wait_child(pid);
	OK(rc == 71, "s3-occ-rc-71");

	/* 清场防污染其它用例 */
	{
		char cmd[600];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", tmp);
		if (system(cmd)) {
			/* 清理失败不影响判定 */
		}
	}
	close(pt.master);
	printf("test_shell_pty: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
