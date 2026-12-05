/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_exitmarker.c - P-47 退出码出带外 marker：真 occ 二进制 pty 台架
 *
 * 谜底（DEV-LOG（十九）④）：fbterm 转手吞掉子进程退出码——occ TUI 退
 * 71（/exit=注销语义），aik-console 只见 fbterm 的 0，O-1 退出即注销
 * 在 fb 链永不触发。修法=marker 出带外（读后即焚）。本套 exec 真
 * ../../../user/ai-runtime/occ/occ 全屏 TUI 验证（手法 test_rename_ai 同源；不发消息、无 mock
 * 端点——模型配置指死端口即可，进屏/退屏不过网）：
 *   M1 FBTERM=1（aik-console fb 分支同款 env）+ OCC_EXIT_MARKER 指
 *      /tmp 文件：/exit → 子进程退出码 71 且 marker 内容恰 "71\n"。
 *   M2 对照：无 FBTERM env（serial/ssh 链 rc 直达）→ 退出码仍 71、
 *      marker 文件不存在（门卫=FBTERM 而非 env 路径，精确）。
 *   M3 /zoom（退出码 70）不写 marker——fb 循环内重启非终局退出，写
 *      了会被 aik-console 当本轮退出消费、污染下一轮判定（回归门：
 *      70 一旦出带外即破坏「读后即焚」契约）。
 *   M5 CON-01 G4：输出看门狗自退（退出码 72）同样出带外，且带触发面
 *      ——marker 内容 "72:no-progress"（对端不读=楔死面）。登录链
 *      据此才分得清楔死、慢消费与 IO 错；此前 72 无 marker。
 *   M4 P-2a per-uid：无 OCC_EXIT_MARKER 覆盖时按 uid 选路（uid==0
 *      → /run/aik-occ-exit 原名；非 root → /run 失败回落 /tmp/
 *      aik-occ-exit.<uid>）；无 uid 后缀的默认路径不落文件。
 * 隔离：marker 路径用 OCC_EXIT_MARKER 覆盖指 /tmp（生产不设 env、用
 * 缺省 /run/aik-occ-exit——测试绝不碰 /run）；每场景前清目标文件、
 * 全套结束清场防污染其它用例。
 * 前置：../../../user/ai-runtime/occ/occ 已构建（occ 顶层 make all）；未构建诚实 skip（exit 0）。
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
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define OUT_CAP (256 * 1024)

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

static const char *find_bytes(const char *hay, int haylen,
			      const char *needle)
{
	size_t nlen = strlen(needle);
	int i;

	if (nlen == 0 || haylen < (int)nlen)
		return NULL;
	for (i = 0; i <= haylen - (int)nlen; i++)
		if (memcmp(hay + i, needle, nlen) == 0)
			return hay + i;
	return NULL;
}

static int read_until_contains(int fd, char *buf, int cap, int *have,
			       const char *needle, int timeout_ms)
{
	long long t0 = -1, now_ms = 0;
	size_t nlen = strlen(needle);

	for (;;) {
		struct pollfd p;
		ssize_t n;
		long long remain;

		if (t0 < 0) {
			struct timespec ts;

			clock_gettime(CLOCK_MONOTONIC, &ts);
			t0 = (long long)ts.tv_sec * 1000 +
			     ts.tv_nsec / 1000000;
			now_ms = t0;
		}
		if (*have >= (int)nlen && find_bytes(buf, *have, needle))
			return 0;
		remain = timeout_ms - (now_ms - t0);
		if (remain <= 0)
			return -1;
		if (*have >= cap)
			return -1;
		p.fd = fd;
		p.events = POLLIN;
		p.revents = 0;
		n = poll(&p, 1, (int)(remain > 1000 ? 1000 : remain));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n > 0 && (p.revents & POLLIN)) {
			ssize_t r = read(fd, buf + *have,
					 (size_t)(cap - *have));

			if (r > 0) {
				*have += (int)r;
				continue;
			}
			if (r == 0)
				return 1;
			if (errno != EINTR && errno != EAGAIN)
				return -1;
		}
		{
			struct timespec ts;

			clock_gettime(CLOCK_MONOTONIC, &ts);
			now_ms = (long long)ts.tv_sec * 1000 +
				 ts.tv_nsec / 1000000;
		}
	}
}

/*
 * 在 pty 上跑一轮真 occ TUI：进屏（alt-screen）→ 写 slash 命令 →
 * 等退屏 → 收尸。返回子进程退出码（异常 -1）。fbterm=0 时显式
 * unsetenv FBTERM（serial/ssh 链形态）。
 */
static int run_occ(const char *tmpdir, int fbterm, const char *slash,
		   const char *marker, char *out, int *out_len)
{
	struct pty pt;
	pid_t pid;
	int have = 0;
	int st = 0;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	char toml[512], dbp[512], homep[512];

	snprintf(toml, sizeof(toml), "%s/model.toml", tmpdir);
	{
		FILE *f = fopen(toml, "w");

		if (!f)
			return -1;
		/* 死端口即可：本套不发消息，进屏/退屏不过网 */
		fprintf(f,
			"[models.cloud]\n"
			"provider_type = \"openai_compatible\"\n"
			"model_name = \"mock-model\"\n"
			"base_url = \"http://127.0.0.1:9/v1\"\n"
			"api_key = \"mock-key-not-real\"\n");
		fclose(f);
	}
	snprintf(dbp, sizeof(dbp), "%s/sessions.db", tmpdir);
	snprintf(homep, sizeof(homep), "%s/home", tmpdir);
	mkdir(homep, 0700);

	if (pty_open(&pt) != 0)
		return -1;
	(void)ioctl(pt.slave, TIOCSWINSZ, &ws);
	pid = fork();
	if (pid < 0) {
		close(pt.master);
		close(pt.slave);
		return -1;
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
		setenv("OCC_MODEL_TOML", toml, 1);
		setenv("OCC_DB", dbp, 1);
		setenv("HOME", homep, 1);
		setenv("TERM", "dumb", 1);
		setenv("AIK_CONSOLE_GATE_SKIP", "1", 1);
		if (marker)
			setenv("OCC_EXIT_MARKER", marker, 1);
		else
			unsetenv("OCC_EXIT_MARKER");	/* M4：缺省路径面 */
		if (fbterm)
			setenv("FBTERM", "1", 1);
		else
			unsetenv("FBTERM");
		execl("../../../user/ai-runtime/occ/occ", "occ", (char *)NULL);
		_exit(127);
	}
	close(pt.slave);
	pt.slave = -1;

	/* 等进屏（tcsetattr TCSAFLUSH 冲刷过早输入——先等 alt-screen） */
	if (read_until_contains(pt.master, out, OUT_CAP, &have,
				"\x1b[?1049h", 15000) != 0) {
		kill(pid, SIGKILL);
		waitpid(pid, &st, 0);
		close(pt.master);
		return -1;
	}
	{
		size_t sl = strlen(slash);

		if (write(pt.master, slash, sl) < 0) {
			kill(pid, SIGKILL);
			waitpid(pid, &st, 0);
			close(pt.master);
			return -1;
		}
	}
	if (read_until_contains(pt.master, out, OUT_CAP, &have,
				"\x1b[?1049l", 15000) != 0) {
		kill(pid, SIGKILL);
		waitpid(pid, &st, 0);
		close(pt.master);
		return -1;
	}
	*out_len = have;
	{
		int w;

		for (w = 0; w < 80; w++) {
			if (waitpid(pid, &st, WNOHANG) == pid)
				break;
			usleep(100000);
		}
		if (w == 80) {
			kill(pid, SIGKILL);
			waitpid(pid, &st, 0);
			close(pt.master);
			return -1;
		}
	}
	close(pt.master);
	if (!WIFEXITED(st))
		return -1;
	return WEXITSTATUS(st);
}

/*
 * CON-01 M5：看门狗自退。对端不读 + 心跳 300ms/看门狗 800ms → occ 以
 * 72 自退。FBTERM=1 时 occ 的致命收口会击毙「自己的父进程」（fbterm
 * 语义，见 tui_out_fatal_kill_parent）——中间垫一个哑父进程挨刀，
 * 本测试进程设为 subreaper 收 occ 本尊。返回 occ 退出码（异常 -1）。
 *哑父经 pipe 把 occ 的 pid 报上来（超时兜底击毙用）。
 */
static int run_occ_wedge(const char *tmpdir, const char *marker,
			 int fbterm, int *parent_killed)
{
	struct pty pt;
	pid_t mid, occ = 0;
	int st = 0, have_pid = 0;
	int pfd[2] = { -1, -1 };
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	char toml[512], dbp[512], homep[512];
	int w, rc = -1;

	snprintf(toml, sizeof(toml), "%s/model.toml", tmpdir);
	snprintf(dbp, sizeof(dbp), "%s/sessions.db", tmpdir);
	snprintf(homep, sizeof(homep), "%s/home", tmpdir);
	(void)mkdir(homep, 0700);
	(void)prctl(PR_SET_CHILD_SUBREAPER, 1);
	if (pipe(pfd) != 0)
		return -1;
	if (pty_open(&pt) != 0) {
		close(pfd[0]);
		close(pfd[1]);
		return -1;
	}
	(void)ioctl(pt.slave, TIOCSWINSZ, &ws);
	mid = fork();
	if (mid < 0) {
		close(pt.master);
		close(pt.slave);
		close(pfd[0]);
		close(pfd[1]);
		return -1;
	}
	if (mid == 0) {
		/* 哑父：生 occ、报 pid、等它（楔死时被 occ 击毙） */
		char pb[32];
		int n;

		close(pt.master);
		close(pfd[0]);
		occ = fork();
		if (occ == 0) {
			close(pfd[1]);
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
			setenv("OCC_MODEL_TOML", toml, 1);
			setenv("OCC_DB", dbp, 1);
			setenv("HOME", homep, 1);
			setenv("TERM", "dumb", 1);
			setenv("AIK_CONSOLE_GATE_SKIP", "1", 1);
			if (marker)
				setenv("OCC_EXIT_MARKER", marker, 1);
			else
				unsetenv("OCC_EXIT_MARKER");
			if (fbterm)
				setenv("FBTERM", "1", 1);
			else
				unsetenv("FBTERM");
			/* 心跳 300ms 一拍、800ms 无进展判楔死（口径同
			 * test_wd_progress V3） */
			setenv("OCC_TUI_HB_MS", "300", 1);
			setenv("OCC_TUI_WD_MS", "800", 1);
			execl("../../../user/ai-runtime/occ/occ", "occ",
			      (char *)NULL);
			_exit(127);
		}
		n = snprintf(pb, sizeof(pb), "%d\n", (int)occ);
		if (write(pfd[1], pb, (size_t)n) != n)
			_exit(21);
		close(pfd[1]);
		close(pt.slave);
		while (waitpid(occ, &st, 0) < 0 && errno == EINTR)
			;
		/* 走到这里=没被击毙（看门狗没触发）：如实转述退出码 */
		_exit(WIFEXITED(st) ? WEXITSTATUS(st) : 1);
	}
	close(pt.slave);
	pt.slave = -1;
	close(pfd[1]);
	{
		char pb[32];
		ssize_t n = read(pfd[0], pb, sizeof(pb) - 1);

		if (n > 0) {
			pb[n] = '\0';
			have_pid = sscanf(pb, "%d", &occ) == 1;
		}
	}
	close(pfd[0]);

	/* 对端不读=楔死；等哑父结束（被击毙或超时） */
	for (w = 0; w < 120; w++) {
		if (waitpid(mid, &st, WNOHANG) == mid)
			break;
		usleep(100000);
	}
	if (w == 120) {
		if (have_pid)
			kill(occ, SIGKILL);
		kill(mid, SIGKILL);
		while (waitpid(mid, &st, 0) < 0 && errno == EINTR)
			;
		if (have_pid)
			while (waitpid(occ, &st, 0) < 0 && errno == EINTR)
				;
		close(pt.master);
		return -1;
	}
	*parent_killed = WIFSIGNALED(st) && WTERMSIG(st) == SIGKILL;
	/* occ 成孤儿→落到 subreaper（本进程）；退码 72 由它本尊给 */
	if (!*parent_killed) {
		/* 哑父没被击毙=occ 的父进程仍是哑父（serial/ssh
		 * 链形态）：occ 已由它收尸并转述退码 */
		close(pt.master);
		return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
	}
	rc = -1;
	for (w = 0; w < 100; w++) {
		if (have_pid) {
			if (waitpid(occ, &st, WNOHANG) == occ) {
				rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
				break;
			}
		} else {
			pid_t r = waitpid(-1, &st, WNOHANG);

			if (r > 0) {
				rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
				occ = r;
				break;
			}
		}
		usleep(100000);
	}
	if (w == 100) {
		kill(occ, SIGKILL);
		while (waitpid(occ, &st, 0) < 0 && errno == EINTR)
			;
		rc = -1;
	}
	close(pt.master);
	return rc;
}

/* marker 文件整读（小文件）；返回长度，buf NUL 结尾 */
static int marker_read(const char *path, char *buf, size_t cap)
{
	FILE *f = fopen(path, "rb");
	size_t n;

	if (!f)
		return -1;
	n = fread(buf, 1, cap - 1, f);
	fclose(f);
	buf[n] = '\0';
	return (int)n;
}

int main(void)
{
	static char out[OUT_CAP];
	char tmpl[] = "/tmp/btui-xmk-XXXXXX";
	char marker[300];
	char *tmp;
	int out_len = 0;
	int rc;

	signal(SIGPIPE, SIG_IGN);

	if (access("../../../user/ai-runtime/occ/occ", X_OK) != 0) {
		printf("test_exitmarker: SKIP（../../../user/ai-runtime/occ/occ 未构建——occ 顶层 "
		       "make all 后生效）\n");
		return 0;
	}
	tmp = mkdtemp(tmpl);
	if (!tmp) {
		printf("FAIL mkdtemp\n");
		return 1;
	}
	snprintf(marker, sizeof(marker), "%s/marker", tmp);

	/* ---- M1：FBTERM=1 → /exit 退 71 + marker 出带外 ---- */
	unlink(marker);
	rc = run_occ(tmp, 1, "/exit\r", marker, out, &out_len);
	OK(rc == 71, "M1-exit-code-71");
	{
		char buf[64];
		int n = marker_read(marker, buf, sizeof(buf));

		OK(n == 3 && !strcmp(buf, "71\n"), "M1-marker-content-71");
	}

	/* ---- M2 对照：无 FBTERM → 仍 71、marker 不存在（门卫精确） ---- */
	unlink(marker);
	rc = run_occ(tmp, 0, "/exit\r", marker, out, &out_len);
	OK(rc == 71, "M2-exit-code-71");
	OK(access(marker, F_OK) != 0, "M2-no-marker-without-fbterm");

	/* ---- M3：/zoom（70）不写 marker（非终局退出防污染） ---- */
	unlink(marker);
	rc = run_occ(tmp, 1, "/zoom 20\r", marker, out, &out_len);
	OK(rc == 70, "M3-zoom-exit-code-70");
	OK(access(marker, F_OK) != 0, "M3-no-marker-for-zoom-70");

	/* ---- M4：P-2a per-uid——无 OCC_EXIT_MARKER 按 uid 选路 ---- */
	{
		char run_def[64], run_uid[80], tmp_uid[80];
		char expect[96], other[96];

		snprintf(run_def, sizeof(run_def), "/run/aik-occ-exit");
		snprintf(run_uid, sizeof(run_uid), "/run/aik-occ-exit.%u",
			 (unsigned)geteuid());
		snprintf(tmp_uid, sizeof(tmp_uid), "/tmp/aik-occ-exit.%u",
			 (unsigned)geteuid());
		unlink(run_def);
		unlink(run_uid);
		unlink(tmp_uid);
		rc = run_occ(tmp, 1, "/exit\r", NULL, out, &out_len);
		OK(rc == 71, "M4-exit-code-71");
		if (geteuid() == 0) {
			snprintf(expect, sizeof(expect), "%s", run_def);
			snprintf(other, sizeof(other), "%s", tmp_uid);
		} else if (access("/run", W_OK) != 0) {
			snprintf(expect, sizeof(expect), "%s", tmp_uid);
			snprintf(other, sizeof(other), "%s", run_def);
		} else {
			snprintf(expect, sizeof(expect), "%s", run_uid);
			snprintf(other, sizeof(other), "%s", run_def);
		}
		{
			char b[64];
			int n = marker_read(expect, b, sizeof(b));

			OK(n == 3 && !strcmp(b, "71\n"), "M4-marker-per-uid");
		}
		OK(access(other, F_OK) != 0, "M4-no-other-path-marker");
		unlink(expect);
		unlink(other);
	}

	/* ---- M5：CON-01——看门狗自退 72 出带外且带触发面 ---- */
	{
		int pk = 0;

		unlink(marker);
		rc = run_occ_wedge(tmp, marker, 1, &pk);
		OK(rc == 72, "M5-wedge-exit-code-72");
		if (rc != 72)
			printf("  dbg: M5 rc=%d parent_killed=%d\n", rc, pk);
		OK(pk == 1, "M5-fbterm-parent-killed");
		{
			char buf[64];
			int n = marker_read(marker, buf, sizeof(buf));

			OK(n == 15 && !strcmp(buf, "72:no-progress\n"),
			   "M5-marker-kind-no-progress");
			if (n != 15)
				printf("  dbg: M5 marker n=%d str=\"%s\"\n", n,
				       n >= 0 ? buf : "(none)");
		}
		/* 对照：无 FBTERM（serial/ssh 链 rc 直达）→ 仍 72、不落
		 * marker、不击毙父进程（哑父如实转述） */
		unlink(marker);
		pk = 0;
		rc = run_occ_wedge(tmp, marker, 0, &pk);
		OK(rc == 72, "M5b-serial-exit-code-72");
		if (rc != 72)
			printf("  dbg: M5b rc=%d parent_killed=%d\n", rc, pk);
		OK(pk == 0, "M5b-serial-parent-not-killed");
		OK(access(marker, F_OK) != 0, "M5b-serial-no-marker");
	}

	/* 清场防污染其它用例（marker + 夹具目录 + zoom 写的 .fbtermrc） */
	unlink(marker);
	{
		char cmd[300];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", tmp);
		if (system(cmd)) {
			/* 清理失败不影响判定 */
		}
	}
	printf("test_exitmarker: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
