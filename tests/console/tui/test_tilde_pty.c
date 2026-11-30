/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_tilde_pty.c - PL-1 B1 /~ 系统命令 + 终端输出块端到端（pty 驱动真 occ）
 *
 * 覆盖（plan §4.1-4.6）：
 *   T1  /~echo：块头 `▌shell $ <cmd>` + 输出 + 块尾
 *       `[exit=0 · cwd=… · Nms]`；审计行 tool=console-shell。
 *   T2  /~pwd / /~cd：会话 cwd 持久（/~cd sub → /~pwd/ls 生效 →
 *       /~cd 无参回初始 cwd）。
 *   T3  非零退出: /~false → [exit=1]（命令自身非零，不是“执行失败”）。
 *   T4  超长: /~seq -f 'B1LINE%03g' 1 300 → 200 行帽 + 已截断；
 *       单行 70000B → 64KiB 帽 + 已截断。
 *   T5  ANSI：/~printf '\033[31mRED\033[0m PLAIN' → 颜色经 SGR 翻译
 *       （PTY 字节含 38;5;1），控制序列不原样落屏。
 *   T6  /~compact 按系统命令执行（不映射 OCC /compact；命令不存在=127）。
 *   T7  TTY 预检: /~vi → blocked tty 文案（不挂死）+ 审计。
 *   T8  W2：/~rm -rf（policy 桩全 privileged → 面板）→ n → blocked W2
 *       + 目标目录未删 + W2/console 两行审计。
 *   T9  turn 运行中拒绝 /~（不打断 turn）→ Esc 收口后恢复。
 *   T10 /exit → rc=71（既有注销语义不变）。
 *
 * 手法同 test_shell_pty/test_w2_confirm_pty：fixture 隔离（HOME/DB/
 * model.toml/policy 桩）、mock LLM（127.0.0.1 绝无真网）、gate skip。
 * 前置：../../../user/ai-runtime/occ/occ 已构建；未构建诚实 skip。
 */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE 1

#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define OUT_CAP (1024 * 1024)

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

/* 只认 from 起字节；命中返回匹配起点（后续断言以它为界），超时/错误 -1 */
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

static int wait_child(pid_t pid)
{
	int st = 0, w;

	for (w = 0; w < 80; w++) {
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

/* ---- mock LLM（tests/console/tui/mock_w2_llm.py；python3，127.0.0.1） ---- */

static pid_t mock_start(int port, const char *reqdir)
{
	char pbuf[16];
	pid_t pid;

	pid = fork();
	if (pid < 0)
		return -1;
	if (pid == 0) {
		char path[512];

		snprintf(pbuf, sizeof(pbuf), "%d", port);
		snprintf(path, sizeof(path), "%s/mock_w2_llm.py",
			 getenv("BTUI_MOCK_DIR") ? getenv("BTUI_MOCK_DIR") :
			 "../../../tests/console/tui");
		execlp("python3", "python3", path, pbuf, reqdir,
		       (char *)NULL);
		_exit(127);
	}
	return pid;
}

static void mock_wait_up(int port)
{
	int i;

	for (i = 0; i < 100; i++) {
		int fd = socket(AF_INET, SOCK_STREAM, 0);
		struct sockaddr_in sa;

		if (fd >= 0) {
			memset(&sa, 0, sizeof(sa));
			sa.sin_family = AF_INET;
			sa.sin_port = htons((uint16_t)port);
			sa.sin_addr.s_addr = htonl(0x7f000001u);
			if (connect(fd, (struct sockaddr *)&sa, sizeof(sa))
			    == 0) {
				close(fd);
				return;
			}
			close(fd);
		}
		usleep(50000);
	}
}

static void write_ctl(const char *reqdir, const char *kv)
{
	char path[512];
	FILE *f;

	snprintf(path, sizeof(path), "%s/ctl", reqdir);
	f = fopen(path, "w");
	if (f) {
		fputs(kv, f);
		fclose(f);
	}
}

/* ---- 审计行（真 occ + 真 policy 对象 → $HOME/.aikernel/audit.log） ---- */

static int audit_row_has(const char *path, const char *const *needles)
{
	FILE *f = fopen(path, "r");
	char line[4096];

	if (!f || !needles[0])
		return 0;
	while (fgets(line, sizeof(line), f)) {
		int i, ok = 1;

		for (i = 0; needles[i]; i++)
			if (!strstr(line, needles[i]))
				ok = 0;
		if (ok) {
			fclose(f);
			return 1;
		}
	}
	fclose(f);
	return 0;
}

static void audit_dump(const char *path)
{
	FILE *f = fopen(path, "r");
	char line[4096];

	if (!f)
		return;
	printf("  [audit dump] %s:\n", path);
	while (fgets(line, sizeof(line), f))
		printf("    %s", line);
	fclose(f);
}

int main(void)
{
	static char out[OUT_CAP];
	int have = 0, pos, mark;
	char root[96], homep[128], toml[160], polp[160], dbp[160];
	char occbin[160], reqdir[160], subdir[192], w2dir[192];
	char marker[256], w2keep[256], auditp[192];
	char cwdneedle[192], subneedle[256];
	struct pty pt;
	struct winsize ws = { .ws_row = 24, .ws_col = 100 };
	pid_t pid, mock;
	int rc, port;

	signal(SIGPIPE, SIG_IGN);

	if (access("../../../user/ai-runtime/occ/occ", X_OK) != 0) {
		printf("test_tilde_pty: SKIP（../../../user/ai-runtime/occ/occ 未构建——occ 顶层 "
		       "make all 后生效）\n");
		return 0;
	}

	snprintf(root, sizeof(root), "/tmp/btui-b1-%d", (int)getpid());
	snprintf(homep, sizeof(homep), "%s/home", root);
	if (mkdir(root, 0755) != 0 || mkdir(homep, 0700) != 0) {
		printf("FAIL fixture root/home\n");
		return 1;
	}
	snprintf(reqdir, sizeof(reqdir), "%s/req", root);
	mkdir(reqdir, 0755);
	snprintf(subdir, sizeof(subdir), "%s/sub", root);
	mkdir(subdir, 0755);
	snprintf(w2dir, sizeof(w2dir), "%s/w2dir", root);
	mkdir(w2dir, 0755);
	snprintf(marker, sizeof(marker), "%s/marker.txt", subdir);
	snprintf(w2keep, sizeof(w2keep), "%s/keep.txt", w2dir);
	{
		FILE *f = fopen(marker, "w");

		if (f) {
			fputs("B1-SUB-MARK\n", f);
			fclose(f);
		}
		f = fopen(w2keep, "w");
		if (f) {
			fputs("B1-W2-KEEP\n", f);
			fclose(f);
		}
	}
	snprintf(toml, sizeof(toml), "%s/model.toml", root);
	snprintf(dbp, sizeof(dbp), "%s/sessions.db", root);
	snprintf(occbin, sizeof(occbin), "%s/occ", root);
	snprintf(auditp, sizeof(auditp), "%s/.aikernel/audit.log", homep);
	snprintf(cwdneedle, sizeof(cwdneedle), "cwd=%s", root);
	snprintf(subneedle, sizeof(subneedle), "cwd=%s", subdir);
	port = 20000 + (int)(getpid() % 20000);

	/* policy 桩全 privileged：W2 面板必定出现（与运行 uid 无关） */
	snprintf(polp, sizeof(polp), "%s/policy.conf", root);
	{
		FILE *f = fopen(polp, "w");

		if (!f ||
		    fputs("[root]\nmode = privileged\n"
			  "[wheel]\nmode = privileged\ngroup = b1-nogrp\n"
			  "[default]\nmode = privileged\n", f) < 0) {
			printf("FAIL fixture policy\n");
			return 1;
		}
		fclose(f);
	}
	{
		FILE *f = fopen(toml, "w");

		if (!f ||
		    fprintf(f,
			    "[models.cloud]\n"
			    "provider_type = \"openai_compatible\"\n"
			    "model_name = \"mock-model\"\n"
			    "base_url = \"http://127.0.0.1:%d/v1\"\n"
			    "api_key = \"mock-key-not-real\"\n", port) < 0) {
			printf("FAIL fixture toml\n");
			return 1;
		}
		fclose(f);
	}
	{
		char cmd[400];

		snprintf(cmd, sizeof(cmd),
			 "cp ../../../user/ai-runtime/occ/occ %s", occbin);
		if (system(cmd) != 0 || access(occbin, X_OK) != 0) {
			printf("FAIL fixture occ copy\n");
			return 1;
		}
	}
	/* 默认 ctl：turn 运行中用 sleep 3 拖住 worker（不被 mock 秒收口） */
	write_ctl(reqdir, "TOOL=bash\nARGS={\"command\":\"sleep 3\"}\n");

	mock = mock_start(port, reqdir);
	if (mock <= 0) {
		printf("FAIL mock-start\n");
		return 1;
	}
	mock_wait_up(port);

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
		if (chdir(root) != 0)
			_exit(15);
		setenv("OCC_MODEL_TOML", toml, 1);
		setenv("OCC_DB", dbp, 1);
		setenv("HOME", homep, 1);
		setenv("TERM", "xterm", 1);
		setenv("SHELL", "/bin/sh", 1);
		setenv("AIK_CONSOLE_GATE_SKIP", "1", 1);
		setenv("AIKERNEL_POLICY", polp, 1);
		setenv("OCC_CATALOG", "/tmp/b1-none-catalog.json", 1);
		setenv("OCC_LLM_RETRY_MAX", "1", 1);
		setenv("OCC_LLM_RETRY_TIMEOUT_MAX", "1", 1);
		setenv("OCC_LLM_RETRY_BASE_MS", "50", 1);
		setenv("OCC_LLM_RETRY_CAP_MS", "100", 1);
		execl(occbin, "occ", (char *)NULL);
		_exit(127);
	}
	close(pt.slave);
	pt.slave = -1;

	/* ---- 进屏 ---- */
	pos = wait_new(pt.master, out, OUT_CAP, &have, 0,
		       "\x1b[?1049h", 15000);
	OK(pos >= 0, "enter-alt-screen");
	if (pos < 0)
		goto done;

	/* ---- T1 /~echo：块头/输出/块尾 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~echo TILDE_ECHO_OK\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe2\x96\x8cshell $ echo TILDE_ECHO_OK", 15000);
	OK(pos >= 0, "t1-block-header");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "TILDE_ECHO_OK", 8000);
	OK(pos >= 0, "t1-output");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "[exit=0 ", 8000);
	OK(pos >= 0, "t1-footer-exit");
	OK(find_bytes(out + mark, have - mark, cwdneedle) != NULL ||
	   find_bytes(out + mark, have - mark, "cwd=") != NULL,
	   "t1-footer-cwd");

	/* ---- T1b 单独 /~：简短帮助（cwd/用法/退出码/示例） ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "cwd:", 8000);
	OK(pos >= 0, "t1b-help-cwd");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe7\x94\xa8\xe6\xb3\x95", 8000);
	OK(pos >= 0, "t1b-help-usage");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe9\x80\x80\xe5\x87\xba\xe7\xa0\x81", 8000);
	OK(pos >= 0, "t1b-help-exit-codes");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe7\xa4\xba\xe4\xbe\x8b", 8000);
	OK(pos >= 0, "t1b-help-examples");

	/* ---- T2 /~pwd 与 /~cd（cwd 持久） ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe2\x96\x8cshell $ pwd", 10000);
	OK(pos >= 0, "t2-pwd-header");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       cwdneedle, 8000);
	OK(pos >= 0, "t2-pwd-output-root");

	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~cd sub\r");
	/* 帧 diff 只发变化格：footer 公共前缀可能不重复落字节，取
	 * 变化段 "/sub "（完整 cwd 由后续 /~pwd 与审计行对账）。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "/sub ", 8000);
	OK(pos >= 0, "t2-cd-footer-cwd-sub");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       subneedle, 8000);
	OK(pos >= 0, "t2-pwd-after-cd");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~ls\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "marker.txt", 8000);
	OK(pos >= 0, "t2-ls-runs-in-sub");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~cd\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       cwdneedle, 8000);
	OK(pos >= 0, "t2-cd-noarg-initial");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       cwdneedle, 8000);
	OK(pos >= 0, "t2-pwd-back-initial");

	/* ---- T3 命令自身非零：/~false → exit=1（不是“沙箱失败”） ----
	 * 非 root 经 sudo 组装时状态通道 fd 被关（来源未定），新执行面
	 * 在「包装器支持 status-fd 但零字节」时把 1/2 当命令退出码；
	 * 旧包装器口径不变。 */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~false\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "exit=1 \xc2\xb7 cwd=", 10000);
	OK(pos >= 0, "t3-nonzero-exit-separate");
	OK(find_bytes(out + mark, have - mark,
		      "AIK-CONSOLE-EXIT") == NULL,
	   "t3-exit-sentinel-not-leaked");

	/* ---- T3b 信号：/~sh -c 'kill -TERM $$' → [signal=15] ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~sh -c 'kill -TERM $$'\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "signal=15 \xc2\xb7 cwd=", 10000);
	OK(pos >= 0, "t3b-signal-separate");

	/* ---- T4a 行帽：300 行 → 200 行 + 已截断 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~seq -f 'B1LINE%03g' 1 300\r");
	/* TUI 帧 diff 只发变化格：连续数字行的公共前缀不会重复落字节，
	 * 这里断言输出行可见（B1LINE 前缀）+ 截断标记，行数帽由实现
	 * （200 行）与审计 exit=0 对账。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "B1LINE", 15000);
	OK(pos >= 0, "t4-output-visible");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe5\xb7\xb2\xe6\x88\xaa\xe6\x96\xad", 8000);
	OK(pos >= 0, "t4-line-cap-truncated");
	OK(find_bytes(out + mark, have - mark, "B1LINE201") == NULL,
	   "t4-no-line-201");
	OK(find_bytes(out + mark, have - mark, "B1LINE300") == NULL,
	   "t4-no-line-300");

	/* ---- T4b 字节帽：单行 70000B → 64KiB + 已截断 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~head -c 70000 /dev/zero | tr '\\0' A\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe2\x96\x8cshell $", 10000);
	OK(pos >= 0, "t4b-header");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe5\xb7\xb2\xe6\x88\xaa\xe6\x96\xad", 20000);
	OK(pos >= 0, "t4b-byte-cap-truncated");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "AAAAAAAA", 8000);
	OK(pos >= 0, "t4b-output-visible");
	usleep(600000);			/* 大块定稿/END 落定再发下一条 */

	/* ---- T5 ANSI SGR：红字经 256 色翻译，控制序列剥离 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~printf '\\033[31mRED\\033[0m PLAIN'\r");
	/* 输入回显里也有 RED/PLAIN 字面；SGR 256 色码只有渲染层会发
	 * ——等它即证明 ANSI 被翻译而非原样落屏。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "38;5;1", 10000);
	OK(pos >= 0, "t5-sgr-translated-256");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "PLAIN", 8000);
	OK(pos >= 0, "t5-plain");

	/* ---- T6 /~compact 按系统命令（不映射 OCC；命令不存在 127） ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~compact\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "compact: not found", 10000);
	OK(pos >= 0, "t6-compact-system-command");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "exit=127 \xc2\xb7 cwd=", 10000);
	OK(pos >= 0, "t6-compact-exit-127");
	OK(find_bytes(out + mark, have - mark,
		      "compact: \xe5\xb0\x9a\xe6\x97\xa0") == NULL,
	   "t6-not-occ-compact");

	/* ---- T7 TTY 预检：/~vi → 拒绝（不挂死） ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~vi\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe4\xba\xa4\xe4\xba\x92\xe5\xbc\x8f\xe7\xa8\x8b"
		       "\xe5\xba\x8f\xe6\x9a\x82\xe4\xb8\x8d\xe6\x94\xaf"
		       "\xe6\x8c\x81", 8000);
	OK(pos >= 0, "t7-tty-reject-message");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "tty \xc2\xb7 cwd=", 8000);
	OK(pos >= 0, "t7-tty-footer");

	/* ---- T8 W2 面板：/~rm -rf → n → blocked W2，目录仍在 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~rm -rf w2dir\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "W2 \xe9\xab\x98\xe5\x8d\xb1\xe6\x93\x8d\xe4\xbd"
		       "\x9c\xe7\xa1\xae\xe8\xae\xa4", 15000);
	OK(pos >= 0, "t8-w2-panel-opens");
	w_or_die(pt.master, "n");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "[blocked \xc2\xb7 W2 ", 15000);
	OK(pos >= 0, "t8-w2-blocked-footer");
	OK(access(w2keep, F_OK) == 0, "t8-w2-target-kept");

	/* ---- T9 turn 运行中拒绝 /~；Esc 收口后恢复 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "slow prompt\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "sleep 3", 15000);
	OK(pos >= 0, "t9-turn-tool-running");
	w_or_die(pt.master, "/~echo TILDE_WHILE_TURN\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "turn \xe8\xbf\x90\xe8\xa1\x8c\xe4\xb8\xad", 8000);
	OK(pos >= 0, "t9-reject-while-turn");
	OK(find_bytes(out + mark, have - mark,
		      "\xe2\x96\x8cshell $ echo TILDE_WHILE_TURN") == NULL,
	   "t9-no-block-while-turn");
	usleep(200000);
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "\x1b");	/* Esc */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "interrupted", 15000);
	OK(pos >= 0, "t9-esc-interrupt");
	usleep(300000);
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~echo AFTER_ESC\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe2\x96\x8cshell $ echo AFTER_ESC", 15000);
	OK(pos >= 0, "t9-after-esc-allowed");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "AFTER_ESC", 8000);
	OK(pos >= 0, "t9-after-esc-output");

	/* ---- T10 审计对账 ---- */
	{
		static const char *const a1[] = {
			"tool=console-shell", "result=exit=0",
			"cwd=", "dur=", "confirm=console", NULL
		};
		static const char *const a2[] = {
			"tool=console-shell", "result=exit=1", NULL
		};
		static const char *const a2b[] = {
			"tool=console-shell", "result=signal=15",
			"danger=signal", NULL
		};
		static const char *const a3[] = {
			"tool=console-shell", "result=DENY tty",
			"danger=tty", NULL
		};
		static const char *const a4[] = {
			"tool=console-shell", "result=DENY w2",
			"danger=w2", NULL
		};
		static const char *const a5[] = {
			"tool=bash", "result=CONFIRM=no",
			"confirm=tui-refused", NULL
		};

		OK(audit_row_has(auditp, a1), "t10-audit-exit0-cwd-dur");
		OK(audit_row_has(auditp, a2), "t10-audit-nonzero");
		OK(audit_row_has(auditp, a2b), "t10-audit-signal");
		OK(audit_row_has(auditp, a3), "t10-audit-tty-deny");
		OK(audit_row_has(auditp, a4), "t10-audit-w2-deny");
		OK(audit_row_has(auditp, a5), "t10-audit-w2-gate-row");
		if (n_fail)
			audit_dump(auditp);
	}

	/* ---- T11 /exit → rc=71（既有注销语义不变） ---- */
	usleep(200000);
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/exit\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\x1b[?1049l", 8000);
	OK(pos >= 0, "t11-exit-leave");
	rc = wait_child(pid);
	OK(rc == 71, "t11-occ-rc-71");

done:
	if (n_fail) {
		FILE *f = fopen("/tmp/btui-b1-last.log", "w");

		if (f) {
			fwrite(out, 1, (size_t)have, f);
			fclose(f);
			printf("  [debug] PTY bytes dumped: /tmp/btui-b1-last.log (%d B)\n",
			       have);
		}
	}
	kill(pid, SIGKILL);
	close(pt.master);
	if (mock > 0) {
		kill(mock, SIGTERM);
		waitpid(mock, NULL, 0);
	}
	{
		char cmd[400];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", root);
		if (system(cmd)) {
			/* 清理失败不影响判定 */
		}
	}
	printf("test_tilde_pty: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
