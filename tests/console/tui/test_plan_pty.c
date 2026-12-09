/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_plan_pty.c - B2 §4.3 plan 只读门端到端（真 pty 驱动真 occ + mock LLM）
 *
 * 场景（每场景独立 occ 子进程；HOME/workdir/policy 独立夹具；mock LLM
 * 127.0.0.1 绝无真网）：
 *   P1 /plan + /status plan=on + /help 含 /plan /unplan；mock 发 write
 *      toolCall → 工具树 ×、目标文件不存在、审计恰一行 DENY/plan、
 *      trace rc=1；/unplan + /status plan=off → 同一调用成功落盘。
 *   P2 /plan 下 /~touch 被硬拒（[blocked · plan]，文件不存在）；
 *      /su 输密码提权后 write 仍拒（plan 不被提权覆盖）；Tab 补全
 *      /unpl → /unplan 退出成功。
 *   P3 新进程（同 HOME，无 /plan）→ 同一 write 直接成功：plan 不落盘、
 *      进程重启复位。
 *
 * 骨架照 test_w2_confirm_pty.c（PTY+mock 手法/fixture 隔离/审计断言）；
 * 运行面：../../../user/ai-runtime/occ/occ 未构建时诚实 skip。
 */
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE 1

#include <arpa/inet.h>
#include <crypt.h>
#include <dirent.h>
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
#include <termios.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;
static const char *g_scn = "P0";

#define OK(cond, name) do { \
	if (cond) { n_ok++; printf("%s %s OK\n", g_scn, name); } \
	else { n_fail++; printf("FAIL %s %s (line %d)\n", g_scn, name, \
				__LINE__); } \
} while (0)

#define OUT_CAP (2 * 1024 * 1024)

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

/* ---- mock LLM（tests/mock_w2_llm.py；python3 起，127.0.0.1） ---- */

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

	snprintf(path, sizeof(path), "%.460s/ctl", reqdir);
	f = fopen(path, "w");
	if (f) {
		fputs(kv, f);
		fclose(f);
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

/* ---- 审计行（真 occ + 真 policy → $HOME/.aikernel/audit.log） ---- */

static int audit_lines(const char *path)
{
	FILE *f = fopen(path, "r");
	char line[4096];
	int n = 0;

	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f))
		n++;
	fclose(f);
	return n;
}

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

/* 含 needle 的审计行计数（行数差断言配套：LD-01 后 auto 档 W1 放行
 * 自带一行 ALLOW confirm=auto，比总数还要比「plan 行没有新增」） */
static int audit_count_rows(const char *path, const char *needle)
{
	FILE *f = fopen(path, "r");
	char line[4096];
	int n = 0;

	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f))
		if (strstr(line, needle))
			n++;
	fclose(f);
	return n;
}

static void audit_show(const char *path, const char *needle)
{
	FILE *f = fopen(path, "r");
	char line[4096];

	if (!f)
		return;
	while (fgets(line, sizeof(line), f)) {
		if (strstr(line, needle)) {
			printf("  [%s audit] %s", g_scn, line);
			break;
		}
	}
	fclose(f);
}

/* ---- 世界态 / trace ---- */

static int path_exists(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0;
}

static int file_content_is(const char *path, const char *want)
{
	FILE *f = fopen(path, "rb");
	char buf[256];
	size_t n = 0;

	if (!f)
		return 0;
	n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = '\0';
	return strcmp(buf, want) == 0;
}

/* $HOME/.occ/trace/<session>.jsonl 任一 file 含 needle */
static int trace_has(const char *home, const char *needle)
{
	char dir[512], path[600];
	DIR *d;
	struct dirent *de;

	snprintf(dir, sizeof(dir), "%.460s/.occ/trace", home);
	d = opendir(dir);
	if (!d)
		return 0;
	while ((de = readdir(d))) {
		FILE *f;
		char line[4096];

		if (de->d_name[0] == '.')
			continue;
		snprintf(path, sizeof(path), "%.500s/%.80s", dir,
			 de->d_name);
		f = fopen(path, "r");
		if (!f)
			continue;
		while (fgets(line, sizeof(line), f)) {
			if (strstr(line, needle)) {
				fclose(f);
				closedir(d);
				return 1;
			}
		}
		fclose(f);
	}
	closedir(d);
	return 0;
}

/* 控制台登录门：root 条目（密码 planpw）供 /su 提权 */
static int write_gate(const char *path, const char *pw)
{
	char salt[] = "$6$plangate$";
	char *h = crypt(pw, salt);
	FILE *f;

	if (!h)
		return -1;
	f = fopen(path, "w");
	if (!f)
		return -1;
	fprintf(f, "root:%s:0\n", h);
	fclose(f);
	chmod(path, 0600);
	return 0;
}

struct envcfg {
	const char *root;
	const char *home;
	const char *toml;
	const char *polp;
	const char *gatep;
	const char *occbin;
	const char *reqdir;
};

/* 启动一个 occ 子进程（pty）；返回 0 成功 */
static int occ_launch(struct pty *pt, pid_t *pid, const struct envcfg *e,
		      const char *wd, const char *dbp)
{
	struct winsize ws = { .ws_row = 24, .ws_col = 120 };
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
		setenv("AIK_CONSOLE_GATE", e->gatep, 1);
		setenv("AIKERNEL_POLICY", e->polp, 1);
		setenv("OCC_CATALOG", "/tmp/p52-none-catalog.json", 1);
		setenv("OCC_LLM_RETRY_MAX", "1", 1);
		setenv("OCC_LLM_RETRY_TIMEOUT_MAX", "1", 1);
		setenv("OCC_LLM_RETRY_BASE_MS", "50", 1);
		setenv("OCC_LLM_RETRY_CAP_MS", "100", 1);
		execl(e->occbin, "occ", (char *)NULL);
		_exit(127);
	}
	close(pt->slave);
	pt->slave = -1;
	*pid = p;
	return 0;
}

/* 提交一条输入（原样字节） */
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

/* 等一次 turn 收口：先 mock 回投文案，再 footer（OCC · mock-model） */
static int wait_turn(int fd, char *out, int cap, int *have, int mark)
{
	if (wait_new(fd, out, cap, have, mark, "收到工具结果", 20000) != 0)
		return -1;
	if (wait_new(fd, out, cap, have, mark, "OCC · mock-model", 10000)
	    != 0)
		return -1;
	return 0;
}

static int run_case(int mode, const struct envcfg *e, int port)
{
	static char out[OUT_CAP];
	char wd[600], dbp[640], auditp[640], ctl[900], probe[600];
	struct pty pt;
	pid_t pid;
	int have = 0, mark, childrc, rc = 0, a0, a1, plan0, plan1;

	(void)port;
	g_scn = mode == 1 ? "P1" : mode == 2 ? "P2" : "P3";
	snprintf(wd, sizeof(wd), "%.480s/%s", e->root, g_scn);
	mkdir(wd, 0755);
	snprintf(dbp, sizeof(dbp), "%.520s/%s/sessions.db", e->root, g_scn);
	snprintf(auditp, sizeof(auditp), "%.520s/.aikernel/audit.log",
		 e->home);
	a0 = audit_lines(auditp);
	if (a0 < 0)
		a0 = 0;
	plan0 = audit_count_rows(auditp, "confirm=plan");
	if (plan0 < 0)
		plan0 = 0;

	if (mode == 1)
		snprintf(ctl, sizeof(ctl),
			 "TOOL=write\nARGS={\"path\":\"out.txt\","
			 "\"content\":\"plan-body\"}\n");
	else if (mode == 2)
		snprintf(ctl, sizeof(ctl),
			 "TOOL=write\nARGS={\"path\":\"su.txt\","
			 "\"content\":\"su-body\"}\n");
	else
		snprintf(ctl, sizeof(ctl),
			 "TOOL=write\nARGS={\"path\":\"reset.txt\","
			 "\"content\":\"fresh\"}\n");
	write_ctl(e->reqdir, ctl);

	if (occ_launch(&pt, &pid, e, wd, dbp) != 0) {
		OK(0, "occ-launch");
		return 1;
	}
	if (read_until_contains(pt.master, out, OUT_CAP, &have,
				"\x1b[?1049h", 10000) != 0) {
		OK(0, "enter-alt-screen");
		rc = 1;
		goto done;
	}
	OK(1, "enter-alt-screen");

	if (mode == 1) {
		/* /plan → /status plan=on → /help 同步 */
		if (send_line(pt.master, "/plan") < 0) {
			OK(0, "plan-send");
			rc = 1;
			goto done;
		}
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "已进入 plan", 8000) == 0,
		   "plan-entered");
		mark = have;
		if (send_line(pt.master, "/status") < 0) {
			OK(0, "status-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark, "plan=on",
			    8000) == 0, "status-plan-on");
		mark = have;
		if (send_line(pt.master, "/help") < 0) {
			OK(0, "help-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
			    "/plan /unplan", 8000) == 0, "help-plan-sync");

		/* 模型 write：plan 拒（× + 文件不存在 + 审计 + trace） */
		mark = have;
		if (send_line(pt.master, "p1") < 0) {
			OK(0, "prompt1-send");
			rc = 1;
			goto done;
		}
		OK(wait_turn(pt.master, out, OUT_CAP, &have, mark) == 0,
		   "turn1-closed");
		OK(find_bytes(out + (mark < have ? mark : 0),
			      have - (mark < have ? mark : 0), "\xc3\x97") !=
		   NULL, "tool-tree-fail-marker");
		snprintf(probe, sizeof(probe), "%.560s/out.txt", wd);
		OK(!path_exists(probe), "plan-write-file-absent");
		{
			const char *const n[] = {
				"tool=write", "args=path=out.txt",
				"result=DENY", "confirm=plan", NULL
			};

			a1 = audit_lines(auditp);
			plan1 = audit_count_rows(auditp, "confirm=plan");
			OK(a1 - a0 == 1, "plan-audit-one-row");
			OK(audit_row_has(auditp, n), "plan-audit-row");
			audit_show(auditp, "confirm=plan");
		}
		OK(trace_has(e->home, "\"tool\":\"write\"") &&
		   trace_has(e->home, "\"rc\":1"), "plan-trace-rc1");

		/* /unplan → 同一调用成功 */
		if (send_line(pt.master, "/unplan") < 0) {
			OK(0, "unplan-send");
			rc = 1;
			goto done;
		}
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "已退出 plan", 8000) == 0,
		   "unplan-exit");
		mark = have;
		if (send_line(pt.master, "/status") < 0) {
			OK(0, "status2-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark, "plan=off",
			    8000) == 0, "status-plan-off");
		mark = have;
		if (send_line(pt.master, "p2") < 0) {
			OK(0, "prompt2-send");
			rc = 1;
			goto done;
		}
		OK(wait_turn(pt.master, out, OUT_CAP, &have, mark) == 0,
		   "turn2-closed");
		OK(file_content_is(probe, "plan-body"), "unplan-write-lands");
		/* LD-01：auto 档交互面 W1 放行自带恰一行审计 ALLOW
		 * confirm=auto——/unplan 后的同一次写入从「零新行」变为
		 * 「恰这一行」；且 confirm=plan 行不得新增（plan 已退出，
		 * 这次写入不得再被 plan 门碰）。 */
		{
			int a2 = audit_lines(auditp);
			const char *const n[] = {
				"tool=write", "args=path=out.txt",
				"result=ALLOW", "confirm=auto", NULL
			};

			OK(a2 == a1 + 1, "unplan-audit-one-row");
			OK(audit_row_has(auditp, n), "unplan-audit-allow-auto");
			audit_show(auditp, "confirm=auto");
			OK(audit_count_rows(auditp, "confirm=plan") == plan1,
			   "unplan-no-new-plan-audit");
		}

		/* 幂等 /plan + 新会话（/new）复位 */
		mark = have;
		if (send_line(pt.master, "/plan") < 0) {
			OK(0, "plan2-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
			    "已进入 plan", 8000) == 0, "plan-idempotent");
		mark = have;
		if (send_line(pt.master, "/plan") < 0) {
			OK(0, "plan3-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
			    "已进入 plan", 8000) == 0, "plan-idempotent-twice");
		mark = have;
		if (send_line(pt.master, "/new") < 0) {
			OK(0, "new-send");
			rc = 1;
			goto done;
		}
		usleep(300000);
		if (send_line(pt.master, "/status") < 0) {
			OK(0, "status3-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark, "plan=off",
			    8000) == 0, "new-session-resets-plan");
	} else if (mode == 2) {
		/* /plan 下 /~ 控制台写也拒 */
		if (send_line(pt.master, "/plan") < 0) {
			OK(0, "plan-send");
			rc = 1;
			goto done;
		}
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "已进入 plan", 8000) == 0,
		   "plan-entered");
		mark = have;
		if (send_line(pt.master, "/~touch tilde.txt") < 0) {
			OK(0, "tilde-send");
			rc = 1;
			goto done;
		}
		OK(wait_new(pt.master, out, OUT_CAP, &have, mark,
			    "[blocked · plan", 10000) == 0,
		   "tilde-plan-blocked");
		snprintf(probe, sizeof(probe), "%.560s/tilde.txt", wd);
		OK(!path_exists(probe), "tilde-file-absent");
		{
			const char *const n[] = {
				"tool=bash", "command=sha256:", "result=DENY",
				"confirm=plan", NULL
			};

			OK(audit_row_has(auditp, n), "tilde-audit-plan");
			audit_show(auditp, "command=sha256:");
		}

		/* /su 提权后仍拒 */
		if (send_line(pt.master, "/su") < 0) {
			OK(0, "su-send");
			rc = 1;
			goto done;
		}
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "root 密码", 8000) == 0,
		   "su-overlay");
		if (send_line(pt.master, "planpw") < 0) {
			OK(0, "su-pw-send");
			rc = 1;
			goto done;
		}
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "已提权至特权档", 8000) == 0,
		   "su-elevated");

		snprintf(ctl, sizeof(ctl),
			 "TOOL=write\nARGS={\"path\":\"su.txt\","
			 "\"content\":\"su-body\"}\n");
		write_ctl(e->reqdir, ctl);
		mark = have;
		if (send_line(pt.master, "p3") < 0) {
			OK(0, "prompt3-send");
			rc = 1;
			goto done;
		}
		OK(wait_turn(pt.master, out, OUT_CAP, &have, mark) == 0,
		   "turn3-closed");
		snprintf(probe, sizeof(probe), "%.560s/su.txt", wd);
		OK(!path_exists(probe), "su-write-still-denied");
		{
			const char *const n[] = {
				"tool=write", "args=path=su.txt",
				"result=DENY", "confirm=plan", NULL
			};

			OK(audit_row_has(auditp, n), "su-audit-plan");
			OK(!audit_row_has(auditp,
					  (const char *const[]){
						  "tool=write",
						  "args=path=su.txt",
						  "confirm=tier-deny",
						  NULL }),
			   "su-no-tier-deny-row");
			audit_show(auditp, "args=path=su.txt");
		}
		/* Tab 补全：/unpl + Tab → /unplan，回车退出 plan */
		send_text(pt.master, "/unpl", 5);
		usleep(200000);
		send_text(pt.master, "\t", 1);
		usleep(200000);
		send_text(pt.master, "\r", 1);
		OK(read_until_contains(pt.master, out, OUT_CAP, &have,
				       "已退出 plan", 8000) == 0,
		   "tab-complete-unplan");
	} else {
		/* 新进程无 /plan：同一 write 直接成功（复位铁证） */
		mark = have;
		if (send_line(pt.master, "p4") < 0) {
			OK(0, "prompt4-send");
			rc = 1;
			goto done;
		}
		OK(wait_turn(pt.master, out, OUT_CAP, &have, mark) == 0,
		   "turn4-closed");
		snprintf(probe, sizeof(probe), "%.560s/reset.txt", wd);
		OK(file_content_is(probe, "fresh"), "fresh-process-no-plan");
		/* LD-01：新进程（无 plan）同一次 write 放行自带恰一行
		 * ALLOW confirm=auto；confirm=plan 行数相对本用例起始
		 * 不得新增（P1/P2 落下的 plan 拒行仍在文件里）。 */
		{
			const char *const n[] = {
				"tool=write", "args=path=reset.txt",
				"result=ALLOW", "confirm=auto", NULL
			};

			OK(audit_lines(auditp) == a0 + 1,
			   "fresh-process-audit-one-row");
			OK(audit_row_has(auditp, n),
			   "fresh-process-audit-allow-auto");
			audit_show(auditp, "confirm=auto");
			OK(audit_count_rows(auditp, "confirm=plan") == plan0,
			   "fresh-process-no-new-plan-audit");
		}
	}

	if (send_text(pt.master, "/exit\r", 6) < 0)
		OK(0, "exit-write");
	if (read_until_contains(pt.master, out, OUT_CAP, &have,
				"\x1b[?1049l", 8000) != 0)
		OK(0, "exit-alt-screen");
	else
		OK(1, "exit-alt-screen");
done:
	childrc = wait_child(pid);
	if (!rc)
		OK(childrc == 71 || childrc == 0, "child-exit-clean");
	close(pt.master);
	return rc;
}

int main(void)
{
	char root[160], home[192], toml[640], polp[640], gatep[640];
	char occbin[640], reqdir[640];
	struct envcfg e;
	pid_t mock;
	int port;

	signal(SIGPIPE, SIG_IGN);

	if (access("../../../user/ai-runtime/occ/occ", X_OK) != 0) {
		printf("test_plan_pty: SKIP（../../../user/ai-runtime/occ/occ 未构建——occ 顶层"
		       " make all 后生效）\n");
		return 0;
	}
	snprintf(root, sizeof(root), "/tmp/btui-b2plan-%d", (int)getpid());
	snprintf(home, sizeof(home), "/tmp/uxo_b2plan_home_%d",
		 (int)getpid());
	if (mkdir(root, 0755) != 0 || mkdir(home, 0700) != 0) {
		printf("FAIL fixture root/home\n");
		return 1;
	}
	snprintf(reqdir, sizeof(reqdir), "%.520s/req", root);
	mkdir(reqdir, 0755);
	port = 20000 + (int)(getpid() % 20000);

	snprintf(toml, sizeof(toml), "%.520s/model.toml", root);
	{
		FILE *f = fopen(toml, "w");

		if (!f ||
		    fputs("[models.cloud]\n"
			  "provider_type = \"openai_compatible\"\n"
			  "model_name = \"mock-model\"\n"
			  "base_url = \"http://127.0.0.1:", f) < 0) {
			printf("FAIL fixture toml\n");
			return 1;
		}
		fprintf(f, "%d/v1\"\napi_key = \"mock-key-not-real\"\n", port);
		fclose(f);
	}
	snprintf(polp, sizeof(polp), "%.520s/policy.conf", root);
	{
		FILE *f = fopen(polp, "w");

		if (!f ||
		    fputs("[root]\nmode = privileged\n"
			  "[wheel]\nmode = privileged\ngroup = p52-nogrp\n"
			  "[default]\nmode = privileged\n", f) < 0) {
			printf("FAIL fixture policy\n");
			return 1;
		}
		fclose(f);
	}
	snprintf(gatep, sizeof(gatep), "%.520s/console-gate", root);
	if (write_gate(gatep, "planpw") != 0) {
		printf("FAIL fixture gate\n");
		return 1;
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

	mock = mock_start(port, reqdir);
	if (mock <= 0) {
		printf("FAIL mock-start\n");
		return 1;
	}
	mock_wait_up(port);

	memset(&e, 0, sizeof(e));
	e.root = root;
	e.home = home;
	e.toml = toml;
	e.polp = polp;
	e.gatep = gatep;
	e.occbin = occbin;
	e.reqdir = reqdir;

	run_case(1, &e, port);		/* plan → deny → unplan → allow */
	run_case(2, &e, port);		/* /~ 拒 + /su 后仍拒 + Tab 补全 */
	run_case(3, &e, port);		/* 新进程无 plan = 复位 */

	kill(mock, SIGTERM);
	waitpid(mock, NULL, 0);
	printf("test_plan_pty: %s (%d ok, %d fail)\n",
	       n_fail ? "FAIL" : "ALL GREEN", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
