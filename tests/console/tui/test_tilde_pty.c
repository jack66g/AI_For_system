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
 * 沙箱可用性前置（W6）：判据同 occ sb_bin()/occ_sandbox_bash_ex 可用性门；
 * 不可用则 T1..T10 整段诚实 skip（这些段的 /~ 命令必在 setup 阶段被拒，
 * 块尾是 sandbox-fail 而非 exit=，硬等只会超时红），保留 enter 与 T11
 * （/exit 注销语义与沙箱无关）；摘要行写出 skipped 数。前置只挡「环境里
 * 没有可用的沙箱」，不挡「沙箱本身坏了」（探测说可用而 run 失败照跑照红）。
 * 输出行首锚（W6 §B）：渲染器逐行 CUP 定位（tui_core.c:853-856 发
 * ESC[row;colH）、行间无 \r\n——「\r\n行首」锚不存在，但块内容行固定
 * 从第 2 列起画，行首锚取 ESC[<行>;2H+行文（";2H"+needle，80/100 列
 * 两种屏宽实测命中，logs/pty-raw-*）；只有行中needle（t5 的 PLAIN，
 * 行首是 SGR+RED）退用块头命中锚（wait_after_anchor）。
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

static int n_ok, n_fail, n_skip;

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

/* 在新字节里取 anchor 的最后一次出现，只在其后找 needle。
 * 背景：TUI 全屏重绘会把前序块 footer/提示按屏幕序原样回放成“新字节”，
 * 直接搜 needle 会命中旧块（T8b 曾因此在真删除前约 20ms 命中 T5 的
 * `[exit=0 …]`）。anchor 取本次命令文本（输入回显先于块头/块尾落字节）：
 * 只认最新锚点之后的 needle，前序块的重绘字节全部排除。
 * 超时/错误 -1。 */
static int wait_after_anchor(int fd, char *buf, int cap, int *have, int from,
			     const char *anchor, const char *needle,
			     int timeout_ms)
{
	struct timespec start, now;
	const int alen = (int)strlen(anchor);

	if (alen <= 0 || clock_gettime(CLOCK_MONOTONIC, &start) != 0)
		return -1;
	for (;;) {
		const char *p = buf + from;
		int rem = *have - from;
		int apos = -1;

		while (rem > 0) {
			const char *hit = find_bytes(p, rem, anchor);

			if (!hit)
				break;
			apos = (int)(hit - buf);
			p = hit + 1;
			rem = *have - (int)(p - buf);
		}
		if (apos >= 0) {
			const char *hit = find_bytes(buf + apos + alen,
						     *have - apos - alen,
						     needle);

			if (hit)
				return (int)(hit - buf);
		}
		{
			struct pollfd pfd;
			long long remain;
			int slice, r;
			ssize_t n;

			if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
				return -1;
			remain = timeout_ms -
				((now.tv_sec - start.tv_sec) * 1000LL +
				 (now.tv_nsec - start.tv_nsec) / 1000000LL);
			if (remain <= 0)
				return -1;
			slice = remain > 200 ? 200 : (int)remain;
			pfd.fd = fd;
			pfd.events = POLLIN;
			pfd.revents = 0;
			r = poll(&pfd, 1, slice);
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

/* 宿主侧真断言（产品行为）：目录与其内文件都被删掉才算通过。
 * 删除在确认放行后数毫秒~数十毫秒完成，固定瞬时 access 会把正常时序
 * 判成失败——带超时轮询到「两者同时不存在」。0=超时（*dir_errno/
 * *file_errno 保留最后一次 access 的 errno，0=仍存在）。 */
static int wait_paths_gone(const char *dir, const char *file, int timeout_ms,
			   int *dir_errno, int *file_errno)
{
	int waited = 0;

	for (;;) {
		int de = 0, fe = 0;

		errno = 0;
		if (access(dir, F_OK) != 0)
			de = errno;
		errno = 0;
		if (access(file, F_OK) != 0)
			fe = errno;
		*dir_errno = de;
		*file_errno = fe;
		if (de != 0 && fe != 0)
			return 1;
		if (waited >= timeout_ms)
			return 0;
		usleep(50 * 1000);
		waited += 50;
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

/* 慢写：单次大突发会撞 TUI_INPUT_QMAX(512) 丢键，超长命令用例分块喂 */
static void w_chunked(int fd, const char *s, size_t n)
{
	size_t i;

	for (i = 0; i < n; i += 64) {
		size_t k = n - i > 64 ? 64 : n - i;

		if (write(fd, s + i, k) < 0)
			printf("FAIL chunk write\n");
		usleep(5000);
	}
}

/* ---- 沙箱可用性前置（W6；判据同 occ occ_sandbox_bash_ex 的可用性门，
 * 手法 test_shell_pty 同款）：二进制定位同 sandbox.c sb_bin()——
 * OCC_SANDBOX_BIN → AIKERNEL_SANDBOX_BIN → /usr/local/bin/aik-sandbox，
 * 可执行；--occ-probe 输出含 --rw-path；非 root 还须含 --userns
 * （CON-02(d) 起）。不可用时 /~ 必在 setup 阶段拒绝（红线：不降级裸跑），
 * 块尾是 sandbox-fail 而非 exit=——诚实 skip，不硬等超时红。 ---- */
static int sandbox_usable(char *why, size_t whycap)
{
	const char *bin;
	char cmd[1200];
	static char probe[65536];	/* 采满整段输出再 strstr：occ 自己的
					 * sb_probe 采到 1MB（sandbox.c:87）、
					 * 门禁探针采全量；旧版沙箱的 usage
					 * 文本超 512B，截断会误报缺 --rw-path */
	FILE *p;
	size_t n;

	bin = getenv("OCC_SANDBOX_BIN");
	if (!bin || !bin[0])
		bin = getenv("AIKERNEL_SANDBOX_BIN");
	if (!bin || !bin[0])
		bin = "/usr/local/bin/aik-sandbox";
	if (access(bin, X_OK) != 0) {
		snprintf(why, whycap, "%s 不存在或不可执行", bin);
		return 0;
	}
	if (strchr(bin, '\'')) {
		snprintf(why, whycap, "%s 路径含单引号，无法安全探测", bin);
		return 0;
	}
	snprintf(cmd, sizeof(cmd), "'%s' --occ-probe 2>/dev/null", bin);
	p = popen(cmd, "r");
	if (!p) {
		snprintf(why, whycap, "%s --occ-probe 无法启动", bin);
		return 0;
	}
	n = fread(probe, 1, sizeof(probe) - 1, p);
	pclose(p);
	probe[n] = '\0';
	if (!strstr(probe, "--rw-path")) {
		snprintf(why, whycap, "%s 探测缺 --rw-path（版本过旧）", bin);
		return 0;
	}
	if (geteuid() != 0 && !strstr(probe, "--userns")) {
		snprintf(why, whycap, "%s 探测缺 --userns（非 root 无特权沙箱）",
			 bin);
		return 0;
	}
	return 1;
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

/* 整个审计文件是否含某段原文（安全断言：命令/路径不得落原文） */
static int file_has(const char *path, const char *needle)
{
	FILE *f = fopen(path, "r");
	char line[4096];
	int hit = 0;

	if (!f || !needle)
		return 0;
	while (fgets(line, sizeof(line), f)) {
		if (strstr(line, needle)) {
			hit = 1;
			break;
		}
	}
	fclose(f);
	return hit;
}

/* 二进制安全全文搜索（会话库/WAL 含 NUL 与页头，fgets+strstr 不可用）；
 * 文件不存在/读不动=未落盘=通过（WAL 常见不存在）。 */
static int file_has_blob(const char *path, const char *needle)
{
	FILE *f = fopen(path, "rb");
	char *buf;
	long sz;
	int hit = 0;

	if (!f)
		return 0;
	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return 0;
	}
	sz = ftell(f);
	if (sz <= 0 || sz > 64L * 1024 * 1024) {
		fclose(f);
		return 0;
	}
	buf = malloc((size_t)sz);
	if (buf) {
		if (fseek(f, 0, SEEK_SET) == 0 &&
		    fread(buf, 1, (size_t)sz, f) == (size_t)sz)
			hit = find_bytes(buf, (int)sz, needle) != NULL;
		free(buf);
	}
	fclose(f);
	return hit;
}

/* 审计行轮询：occ_console_audit 是产品落盘证据（cwd/结果逐行）。帧 diff
 * 的 TUI 只发变化格——与前一条 footer 同形的串可能永不落字节，此时用
 * 审计行做宿主侧断言（不伪造 PTY 侧证据）。 */
static int audit_row_wait(const char *path, const char *const *needles,
			  int timeout_ms)
{
	int waited = 0;

	for (;;) {
		if (audit_row_has(path, needles))
			return 1;
		if (waited >= timeout_ms)
			return 0;
		usleep(50 * 1000);
		waited += 50;
	}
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
	char occbin[160], reqdir[160], subdir[192], w2dir[192], w2del[192];
	char marker[256], w2keep[256], w2delkeep[256], auditp[192];
	char cwdneedle[192];
	char sb_why[256];
	int sb_ok;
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
	sb_ok = sandbox_usable(sb_why, sizeof(sb_why));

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
	snprintf(w2del, sizeof(w2del), "%s/w2del", root);
	snprintf(marker, sizeof(marker), "%s/marker.txt", subdir);
	snprintf(w2keep, sizeof(w2keep), "%s/keep.txt", w2dir);
	snprintf(w2delkeep, sizeof(w2delkeep), "%s/keep.txt", w2del);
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

	/* ---- 沙箱可用性前置（W6 §B）：不可用则 T1..T10 整段诚实 skip
	 * （不硬等）；enter 已验，T11（/exit，与沙箱无关）照跑。跳过不许
	 * 静默：此处一行 + 末尾摘要都写明跳过条数与原因。 ---- */
	if (!sb_ok) {
		printf("SKIP t1..t10（68 条；沙箱不可用：%s）\n", sb_why);
		n_skip += 68;
		goto t11;
	}

	/* ---- T1 /~echo：块头/输出/块尾 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~echo TILDE_ECHO_OK\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "\xe2\x96\x8cshell $ echo TILDE_ECHO_OK", 15000);
	OK(pos >= 0, "t1-block-header");
	/* 输出断言不得被块头回显满足：键入回显（输入框逐键重画）与块头都
	 * 含同串，前版从 mark 起扫是假阳性（W6 §B）。行首锚 ";2H+行文"：
	 * 输出行固定从第 2 列起画（tui_core.c:853-856，80/100 列实测），
	 * 头行以 ▌ 起头、输入框回显不在第 2 列，都不可能满足它（W6 §B）。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       ";2HTILDE_ECHO_OK", 8000);
	OK(pos >= 0, "t1-output");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "[exit=0 ", 8000);
	OK(pos >= 0, "t1-footer-exit");
	OK(find_bytes(out + mark, have - mark, cwdneedle) != NULL ||
	   find_bytes(out + mark, have - mark, "cwd=") != NULL,
	   "t1-footer-cwd");
	/* A7 会话隔离：/~ 输出只进终端块，不进会话库/模型上下文。扫描隔离
	 * 会话库及其 WAL 全文（WAL 不存在=通过）——审计侧之外的显式门。 */
	{
		char walp[192];

		snprintf(walp, sizeof(walp), "%s-wal", dbp);
		OK(!file_has_blob(dbp, "TILDE_ECHO_OK"),
		   "t1-echo-not-in-session-db");
		OK(!file_has_blob(walp, "TILDE_ECHO_OK"),
		   "t1-echo-not-in-session-wal");
	}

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
	/* cwdneedle 在前序块 footer 里也出现（每次 footer 都带 cwd=）——
	 * 重绘回放会提前命中；锚定本条 pwd 命令。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"pwd", cwdneedle, 8000);
	OK(pos >= 0, "t2-pwd-output-root");

	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~cd sub\r");
	/* 帧 diff 只发变化格：footer 公共前缀可能不重复落字节，取
	 * 变化段 "/sub "（完整 cwd 由后续 /~pwd 与审计行对账）。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"cd sub", "/sub ", 8000);
	OK(pos >= 0, "t2-cd-footer-cwd-sub");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	/* 断言 pwd 的输出行（裸 cwd 路径）：footer 的 cwd= 段可能与上一条
	 * footer 同形被帧 diff 吞掉，输出行是独立新行必落字节。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"pwd", subdir, 8000);
	OK(pos >= 0, "t2-pwd-after-cd");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~ls\r");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"\xe2\x96\x8cshell $ ls", "marker.txt", 8000);
	OK(pos >= 0, "t2-ls-runs-in-sub");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~cd\r");
	/* cd 无输出行，footer 的 cwd= 段与前一条同形时只发变化格（cwd
	 * 字节永不出现）——回归初始 cwd 的断言改走产品审计行：danger=cd
	 * + result=exit=0 + cwd=初始。 */
	{
		const char *const cdrow[] = {
			"tool=console-shell", "result=exit=0", "danger=cd",
			cwdneedle, NULL
		};

		OK(audit_row_wait(auditp, cdrow, 3000),
		   "t2-cd-noarg-initial");
	}
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"pwd", root, 8000);
	OK(pos >= 0, "t2-pwd-back-initial");

	/* ---- T2b /~cd 沙箱拒绝面：/etc 不更新会话 cwd ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~cd /etc\r");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"cd /etc",
				"\xe8\xaf\xa5\xe7\x9b\xae\xe5\xbd\x95\xe4\xb8\x8d"
				"\xe8\x83\xbd\xe4\xbd\x9c\xe4\xb8\xba\xe6\xb2\x99"
				"\xe7\xae\xb1\xe5\xb7\xa5\xe4\xbd\x9c\xe7\x9b\xae"
				"\xe5\xbd\x95", 10000);
	OK(pos >= 0, "t2b-cd-denied-message");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"cd /etc",
				"blocked \xc2\xb7 cwd \xc2\xb7 cwd=", 8000);
	OK(pos >= 0, "t2b-cd-denied-footer");
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~pwd\r");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"pwd", cwdneedle, 8000);
	OK(pos >= 0, "t2b-cd-denied-keeps-cwd");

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

	/* ---- T3b 信号：/~sh -c 'kill -TERM $$' → [signal=15] ----
	 * B3 内层 shell 递归分类后段首 `kill` 命中 W2 表：先过确认面板
	 * （y 执行），再验信号分类——产品执行/分类路径不变。 */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~sh -c 'kill -TERM $$'\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "W2 \xe9\xab\x98\xe5\x8d\xb1\xe6\x93\x8d\xe4\xbd"
		       "\x9c\xe7\xa1\xae\xe8\xae\xa4", 15000);
	OK(pos >= 0, "t3b-w2-panel-opens");
	w_or_die(pt.master, "y");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"kill -TERM", "signal=15 \xc2\xb7 cwd=",
				15000);
	OK(pos >= 0, "t3b-signal-separate");

	/* ---- T3c 超长命令：8192+ 字节不执行，blocked too-long ---- */
	{
		char *lc = malloc(9000);

		OK(lc != NULL, "t3c-long-buffer");
		if (lc) {
			memcpy(lc, "/~echo ", 7);
			memset(lc + 7, 'A', 8200);
			lc[8207] = '\r';
			lc[8208] = '\0';
			usleep(250000);
			mark = have;
			w_chunked(pt.master, lc, 8208);
			free(lc);
		}
	}
	/* 8200 字节命令的块头按屏宽折行（"▌shell $ echo " 与 A 串之间
	 * 有光标定位序列），锚点取折行前的块头前缀。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"\xe2\x96\x8cshell $ echo",
				"\xe5\x91\xbd\xe4\xbb\xa4\xe8\xbf\x87\xe9\x95\xbf",
				15000);
	OK(pos >= 0, "t3c-too-long-message");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"\xe2\x96\x8cshell $ echo",
				"too-long \xc2\xb7 cwd=", 8000);
	OK(pos >= 0, "t3c-too-long-footer");

	/* ---- T4a 行帽：300 行 → 200 行 + 已截断 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~seq -f 'B1LINE%03g' 1 300\r");
	/* TUI 帧 diff 只发变化格：连续数字行的公共前缀不会重复落字节，
	 * 这里断言输出行可见（B1LINE 前缀）+ 截断标记，行数帽由实现
	 * （200 行）与审计 exit=0 对账。输出断言不得被块头回显满足
	 * （键入回显与块头都含 B1LINE）：行首锚 ";2HB1LINE" 只可能命中
	 * 「一行以 B1LINE 起头」的第 2 列字节——头行以 ▌ 起头、输入回显
	 * 不在第 2 列，都不可能满足（W6 §B）。行首锚不带行号：300 行
	 * 超帽后块内只画尾部（首行 B1LINE001 可能整行从未上屏，本路
	 * env1 实跑红过一次后改前缀锚），任何一行输出行上屏即满足。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       ";2HB1LINE", 15000);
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
		       "\xe2\x96\x8cshell $ head -c 70000", 10000);
	OK(pos >= 0, "t4b-header");
	/* T4a 也发过「已截断」——重绘回放会提前命中，锚定本块块头。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"\xe2\x96\x8cshell $ head -c 70000",
				"\xe5\xb7\xb2\xe6\x88\xaa\xe6\x96\xad", 20000);
	OK(pos >= 0, "t4b-byte-cap-truncated");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"\xe2\x96\x8cshell $ head -c 70000",
				"AAAAAAAA", 8000);
	OK(pos >= 0, "t4b-output-visible");
	usleep(600000);			/* 大块定稿/END 落定再发下一条 */

	/* ---- T5 ANSI SGR：红字经 256 色翻译，控制序列剥离 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~printf '\\033[31mRED\\033[0m PLAIN'\r");
	/* 输入回显里也有 RED/PLAIN 字面；SGR 256 色码只有渲染层会发
	 * ——等它即证明 ANSI 被翻译而非原样落屏。PLAIN 断言不得被块头
	 * 回显满足：PLAIN 在输出行行中（行首是 SGR+RED），行首锚套不上
	 * ——按工单退路用块头命中锚（"PLAIN'" 取块头最后一次出现，
	 * needle 只认锚后字节；锚串吞掉头行自身的 PLAIN，头行不可能满足），
	 * 残余窗口=无（W6 §B）。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "38;5;1", 10000);
	OK(pos >= 0, "t5-sgr-translated-256");
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"PLAIN'", "PLAIN", 8000);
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
	/* 面板是全屏覆盖层（不叠在 chat 之上），此时块头不可见——面板
	 * 文案不能用 anchor（anchor 在覆盖层关闭后的重绘里才落字节）。 */
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "W2 \xe9\xab\x98\xe5\x8d\xb1\xe6\x93\x8d\xe4\xbd"
		       "\x9c\xe7\xa1\xae\xe8\xae\xa4", 15000);
	OK(pos >= 0, "t8-w2-panel-opens");
	w_or_die(pt.master, "n");
	/* 通用 footer 串可能由前序块重绘回放——锚定本命令文本。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"rm -rf w2dir", "[blocked \xc2\xb7 W2 ",
				15000);
	OK(pos >= 0, "t8-w2-blocked-footer");
	OK(access(w2keep, F_OK) == 0, "t8-w2-target-kept");

	/* ---- T8b W2 放行：/~rm -rf w2del → y → 目录被删（门不是只拦不放） ---- */
	(void)chmod(root, 0777);
	mkdir(w2del, 0777);
	(void)chmod(w2del, 0777);
	{
		FILE *f = fopen(w2delkeep, "w");

		if (f) {
			fputs("B1-W2-DEL\n", f);
			fclose(f);
		}
		(void)chmod(w2delkeep, 0666);
	}
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/~rm -rf w2del\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "W2 \xe9\xab\x98\xe5\x8d\xb1\xe6\x93\x8d\xe4\xbd"
		       "\x9c\xe7\xa1\xae\xe8\xae\xa4", 15000);
	OK(pos >= 0, "t8b-w2-panel-opens");
	w_or_die(pt.master, "y");
	/* `exit=0 · cwd=` 在前序块（T1/T5 等）footer 里都有；全屏重绘把
	 * 旧 footer 回放成“新字节”，旧版因此比真删除早约 20ms 命中。
	 * 只认本命令文本之后的 footer。 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"rm -rf w2del", "exit=0 \xc2\xb7 cwd=",
				15000);
	OK(pos >= 0, "t8b-w2-allowed-exit0");
	/* 宿主侧产品断言：删除是确认放行后异步完成的（数十毫秒），
	 * 必须带超时轮询到「目录与其中文件同时不存在」，不能瞬时判定。 */
	{
		int de = 0, fe = 0;
		int gone = wait_paths_gone(w2del, w2delkeep, 5000, &de, &fe);

		OK(gone, "t8b-w2-y-deletes-target");
		if (!gone)
			printf("  [t8b] target still present after 5000ms: "
			       "dir access errno=%d, file access errno=%d "
			       "(0=exists)\n", de, fe);
	}

	/* ---- T8c 链式段扫描：stat … && rm -rf 也必须 W2（n 后不删） ----
	 * 回归 2026-11-30 审阅漏洞：旧表只看行首 token，第二段 rm -rf 绕过。 */
	{
		char w2seg[192], w2segkeep[256];
		FILE *f;

		snprintf(w2seg, sizeof(w2seg), "%s/w2seg", root);
		snprintf(w2segkeep, sizeof(w2segkeep), "%s/keep.txt",
			 w2seg);
		mkdir(w2seg, 0777);
		(void)chmod(w2seg, 0777);
		f = fopen(w2segkeep, "w");
		if (f) {
			fputs("B1-W2-SEG\n", f);
			fclose(f);
		}
		(void)chmod(w2segkeep, 0666);
		usleep(250000);
		mark = have;
		w_or_die(pt.master, "/~stat w2seg && rm -rf w2seg\r");
		pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
			       "W2 \xe9\xab\x98\xe5\x8d\xb1\xe6\x93\x8d"
			       "\xe4\xbd\x9c\xe7\xa1\xae\xe8\xae\xa4",
			       15000);
		OK(pos >= 0, "t8c-seg-w2-panel-opens");
		w_or_die(pt.master, "n");
		/* T8 的 blocked W2 footer 已在屏上——重绘回放会提前命中。 */
		pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
					"stat w2seg && rm -rf w2seg",
					"[blocked \xc2\xb7 W2 ", 15000);
		OK(pos >= 0, "t8c-seg-w2-denied");
		OK(access(w2segkeep, F_OK) == 0, "t8c-seg-target-kept");
	}

	/* ---- T9 turn 运行中拒绝 /~；Esc 收口后恢复 ---- */
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "slow prompt\r");
	pos = wait_new(pt.master, out, OUT_CAP, &have, mark,
		       "sleep 3", 15000);
	OK(pos >= 0, "t9-turn-tool-running");
	w_or_die(pt.master, "/~echo TILDE_WHILE_TURN\r");
	/* 被拒命令不建块（无块头锚点），且 TUI 关 ECHO/整行一次喂入——
	 * 输入回显不保证落字节；此提示只在本次拒绝时出现，直接等文案。 */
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
	/* needle 是块头子串：从锚点之后再找才落到输出行 */
	pos = wait_after_anchor(pt.master, out, OUT_CAP, &have, mark,
				"echo AFTER_ESC", "AFTER_ESC", 8000);
	OK(pos >= 0, "t9-after-esc-output");

	/* ---- T10 审计对账 ---- */
	{
		static const char *const a1[] = {
			"tool=console-shell", "result=exit=0",
			"cmd_sha256=", "cmd_len=", "cwd=",
			"dur=", "confirm=console", NULL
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
		static const char *const a6[] = {
			"tool=console-shell", "result=DENY cwd",
			"danger=cwd", NULL
		};
		static const char *const a7[] = {
			"tool=console-shell", "result=DENY too-long",
			"danger=too-long", NULL
		};
		static const char *const a8[] = {
			"tool=bash", "result=CONFIRM=yes",
			"confirm=tui", NULL
		};

		OK(audit_row_has(auditp, a1), "t10-audit-exit0-digests");
		OK(audit_row_has(auditp, a2), "t10-audit-nonzero");
		OK(audit_row_has(auditp, a2b), "t10-audit-signal");
		OK(audit_row_has(auditp, a3), "t10-audit-tty-deny");
		OK(audit_row_has(auditp, a4), "t10-audit-w2-deny");
		OK(audit_row_has(auditp, a5), "t10-audit-w2-gate-deny");
		OK(audit_row_has(auditp, a6), "t10-audit-cwd-deny");
		OK(audit_row_has(auditp, a7), "t10-audit-too-long-deny");
		OK(audit_row_has(auditp, a8), "t10-audit-w2-gate-allow");
		/* 安全断言：审计不得出现命令原文（含 W2 脱敏路径） */
		OK(!file_has(auditp, "TILDE_ECHO_OK"),
		   "t10-audit-no-echo-command-text");
		OK(!file_has(auditp, "rm -rf w2dir"),
		   "t10-audit-no-w2-command-text");
		OK(!file_has(auditp, "cd /etc"),
		   "t10-audit-no-cd-path-text");
		if (n_fail)
			audit_dump(auditp);
	}

t11:
	/* ---- T11 /exit → rc=71（既有注销语义不变；与沙箱无关，skip 路径
	 * 也照跑） ---- */
	usleep(200000);
	usleep(250000);
	mark = have;
	w_or_die(pt.master, "/exit\r");
	/* 退屏序列全文件只发一次（无回放面）：直接等。 */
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
	/* 跳过不许静默（W6 §B）：有 skip 时摘要行写出跳过了几条与原因。 */
	if (n_skip)
		printf("test_tilde_pty: %d ok, %d fail, %d skipped"
		       "（沙箱不可用：%s）\n", n_ok, n_fail, n_skip, sb_why);
	else
		printf("test_tilde_pty: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
