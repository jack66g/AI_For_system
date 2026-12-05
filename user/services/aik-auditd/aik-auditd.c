/* SPDX-License-Identifier: GPL-2.0 */
/*
 * aik-auditd.c - 审计正式账本守护（CON-02(g) 线 G）
 *
 * 职责：接收客户端（ai_policy_audit_ex / nl_audit_write / sysctl 审计）
 * 经 unix datagram 发来的内容六字段报文，按 SO_PEERCRED（经
 * SO_PASSCRED/SCM_CREDENTIALS 取每包内核凭据，用户态不可伪造）重算
 * uid/user/mode，盖收包时刻组行（共享 audit/audit_line.c，today 格式 +
 * src_pid/src_exe 来源尾段），写正式账本 /var/log/aikernel/audit.log
 * （root:root 0600、flock 串行、fsync 节流），并按防符号链接纪律写该
 * 用户 ~/.aikernel/audit.log 影子副本（读面不变）。
 *
 * 身份三字段（uid=/user=/mode=）一律守护重算，不采信客户端报文（报文
 * 校验在 aik_audit_payload_decode：白名单外键/身份键整包拒收并记
 * stderr→journal，不写账本）。
 *
 * 健壮性契约（任务书第 8 条）：
 *   - 报文校验拒绝：记 stderr、不写账本、不崩；
 *   - 限速：每 uid 每分钟 >600 行即丢弃，丢弃开始时写一条
 *     auditd-rate-limit 标记行（防灌行挤掉真实审计；账本 8 MiB 上限由
 *     aik-log-trim 维持）；
 *   - 账本写失败：报 stderr 并继续服务（不退出）；
 *   - 单次阻塞 ≤1s：recv 带 1s 超时轮询停止位；fsync 至多每秒一次；
 *   - systemd 加固见 factory/etc/systemd/system/aik-auditd.service
 *     （ProtectSystem=strict + ReadWritePaths、NoNewPrivileges、
 *     CapabilityBoundingSet=CAP_CHOWN,CAP_DAC_OVERRIDE,CAP_SYS_PTRACE、
 *     MemoryMax=32M；ProtectHome 不开——影子要写 /home、/root，
 *     已知取舍）。
 *
 * 路径覆盖（测试/夹具专用，显式命令行参数；root 守护不吃环境变量）：
 *   aik-auditd --socket <path> --ledger <path> --home-root <dir>
 *   不给参数=出厂缺省。--home-root <dir>：影子家改取
 *   <dir>/<basename(passwd pw_dir)>（非 root 夹具把影子树钉到临时目录，
 *   守护主逻辑与出广完全同路径）。
 *
 * systemd socket activation：LISTEN_FDS/LISTEN_PID 有效时用 fd 3
 * （systemd 绑定 /run/aik-auditd.sock，SocketMode=0666）；否则自行
 * socket+bind（手工/夹具运行），bind EADDRINUSE 即退出不抢活 socket。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdarg.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "audit/audit_line.h"
#include "policy/ai_user_policy.h"

#define RATE_WINDOW_SEC	 60
#define RATE_LIMIT	 600
#define RATE_TABLE_N	 64	/* 每 uid 限速态小表（线性扫，满则换最旧） */
#define SHADOW_SKIP_N	 64	/* 影子跳过原因的每 uid 一次日志小表 */

/* systemd socket activation 的 fd 起始号（sd_listen_fds 等价手写） */
#define LISTEN_FDS_START 3

static volatile sig_atomic_t g_stop;
static const char *g_socket_path = AIK_AUDIT_SOCKET_DEFAULT;
static const char *g_ledger = AIK_AUDIT_LEDGER_DEFAULT;
static char g_home_root[4096];	/* 空=出厂语义（passwd pw_dir） */

static void on_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

static void dlog(const char *fmt, ...)
{
	va_list ap;

	fputs("aik-auditd: ", stderr);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	fflush(stderr);
}

/* ---------------- 限速（每 uid 每分钟 600 行） ---------------- */

struct rate_ent {
	uid_t uid;
	time_t bucket;
	long count;
	int dropping;
};

static struct rate_ent g_rate[RATE_TABLE_N];

/* 返回 0=放行；1=丢弃（episode 首包时 *episode_start 置 1） */
static int rate_drop(uid_t uid, int *episode_start)
{
	struct rate_ent *ent = NULL;
	struct rate_ent *oldest = &g_rate[0];
	time_t now = time(NULL);

	*episode_start = 0;
	for (size_t i = 0; i < RATE_TABLE_N; i++) {
		if (g_rate[i].uid == uid && g_rate[i].bucket) {
			ent = &g_rate[i];
			break;
		}
		if (g_rate[i].bucket < oldest->bucket)
			oldest = &g_rate[i];
	}
	if (!ent) {
		ent = oldest;
		ent->uid = uid;
		ent->bucket = now / RATE_WINDOW_SEC;
		ent->count = 0;
		ent->dropping = 0;
	}
	if (ent->bucket != now / RATE_WINDOW_SEC) {
		ent->bucket = now / RATE_WINDOW_SEC;
		ent->count = 0;
		ent->dropping = 0;
	}
	if (ent->count >= RATE_LIMIT) {
		if (!ent->dropping) {
			ent->dropping = 1;
			*episode_start = 1;
		}
		return 1;
	}
	ent->count++;
	return 0;
}

/* ---------------- 账本 ---------------- */

static time_t g_last_fsync;

static int ledger_dir_ensure(void)
{
	char dir[4096];
	char *slash;
	size_t n;

	n = strlen(g_ledger);
	if (n == 0 || n >= sizeof(dir))
		return -1;
	snprintf(dir, sizeof(dir), "%s", g_ledger);
	slash = strrchr(dir, '/');
	if (!slash || slash == dir)
		return 0;
	slash[0] = '\0';
	if (mkdir(dir, 0700) != 0 && errno != EEXIST) {
		dlog("ledger mkdir %s: %s", dir, strerror(errno));
		return -1;
	}
	return 0;
}

/* 写一行到正式账本；失败报 stderr 并返回 -1（服务继续，不退出） */
static int ledger_append(const char *line, size_t len)
{
	int fd = open(g_ledger, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
		      0600);

	if (fd < 0 && errno == ENOENT) {
		if (ledger_dir_ensure() == 0)
			fd = open(g_ledger,
				  O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
				  0600);
	}
	if (fd < 0) {
		dlog("ledger open %s: %s（服务继续）", g_ledger,
		     strerror(errno));
		return -1;
	}
	if (flock(fd, LOCK_EX) != 0)
		dlog("ledger flock %s: %s（O_APPEND 仍尽量原子）", g_ledger,
		     strerror(errno));
	if (write(fd, line, len) != (ssize_t)len) {
		dlog("ledger write %s: %s（服务继续）", g_ledger,
		     strerror(errno));
		flock(fd, LOCK_UN);
		close(fd);
		return -1;
	}
	/* fsync 节流：至多每秒一次（掉电最多丢最后一秒的行） */
	if (time(NULL) - g_last_fsync >= 1) {
		fsync(fd);
		g_last_fsync = time(NULL);
	}
	flock(fd, LOCK_UN);
	close(fd);
	return 0;
}

/* ---------------- 影子副本（防符号链接纪律，规格 §3(g)） ---------------- */

struct skip_ent {
	uid_t uid;
	int logged;
};

static struct skip_ent g_skip[SHADOW_SKIP_N];

static void shadow_skip_log(uid_t uid, const char *why)
{
	struct skip_ent *slot = NULL;

	for (size_t i = 0; i < SHADOW_SKIP_N; i++) {
		if (g_skip[i].uid == uid) {
			if (g_skip[i].logged)
				return;	/* 每 uid 只报第一次（限频 stderr） */
			slot = &g_skip[i];
			break;
		}
	}
	if (!slot) {
		for (size_t i = 0; i < SHADOW_SKIP_N; i++) {
			if (!g_skip[i].uid && !g_skip[i].logged) {
				slot = &g_skip[i];
				break;
			}
		}
		if (!slot)
			return;	/* 小表满：静默跳过（账本不受影响） */
		slot->uid = uid;
	}
	slot->logged = 1;
	dlog("shadow skip uid=%u: %s（账本照写）", (unsigned)uid, why);
}

static void shadow_append(uid_t uid, const char *line, size_t len)
{
	struct passwd pw;
	struct passwd *res = NULL;
	char pwbuf[4096];
	char home[4096];
	char path[4200];
	struct stat st;
	int fd;

	if (getpwuid_r(uid, &pw, pwbuf, sizeof(pwbuf), &res) != 0 || !res ||
	    !res->pw_dir || !res->pw_dir[0]) {
		shadow_skip_log(uid, "no passwd entry");
		return;
	}
	/* home 取 getpwuid(peer uid)->pw_dir，不采信任何 env；
	 * --home-root（夹具）= <root>/<basename(pw_dir)> */
	if (g_home_root[0]) {
		const char *base = strrchr(res->pw_dir, '/');

		base = base ? base + 1 : res->pw_dir;
		{
			size_t rl = strlen(g_home_root);
			size_t bl = strlen(base);

			if (!bl || rl + bl + 2 >= sizeof(home)) {
				shadow_skip_log(uid,
						"bad/long fixture home");
				return;
			}
			memcpy(home, g_home_root, rl);
			home[rl] = '/';
			memcpy(home + rl + 1, base, bl + 1);
		}
	} else {
		size_t hl = strlen(res->pw_dir);

		if (hl >= sizeof(home)) {
			shadow_skip_log(uid, "passwd home too long");
			return;
		}
		memcpy(home, res->pw_dir, hl + 1);
	}

	/* 1) <home>：真实目录且属主==该 uid */
	if (lstat(home, &st) != 0 || !S_ISDIR(st.st_mode) ||
	    st.st_uid != uid) {
		shadow_skip_log(uid, "home missing/not dir/wrong owner");
		return;
	}

	/* 2) <home>/.aikernel：缺则 0700 建并 chown；在则须真实目录且属主相符 */
	snprintf(path, sizeof(path), "%s/.aikernel", home);
	if (lstat(path, &st) != 0) {
		if (errno != ENOENT) {
			shadow_skip_log(uid, ".aikernel lstat failed");
			return;
		}
		if (mkdir(path, 0700) != 0) {
			shadow_skip_log(uid, ".aikernel mkdir failed");
			return;
		}
		if (chown(path, uid, res->pw_gid) != 0 ||
		    lstat(path, &st) != 0) {
			shadow_skip_log(uid, ".aikernel chown failed");
			return;
		}
	}
	if (!S_ISDIR(st.st_mode) || st.st_uid != uid) {
		shadow_skip_log(uid, ".aikernel symlink/not dir/wrong owner");
		return;
	}

	/* 3) audit.log：O_NOFOLLOW|O_APPEND；须该 uid 属主的常规文件 0600；
	 *    新建即 fchown（出厂=CAP_CHOWN；夹具=chown 自身 uid 合法） */
	snprintf(path, sizeof(path), "%s/.aikernel/audit.log", home);
	fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC |
		  O_NOFOLLOW, 0600);
	if (fd < 0) {
		shadow_skip_log(uid, "audit.log open failed (symlink?)");
		return;
	}
	if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
	    st.st_uid != uid || (st.st_mode & 07777) != 0600) {
		close(fd);
		shadow_skip_log(uid,
				"audit.log not regular/owner/mode 0600");
		return;
	}
	if (fchown(fd, uid, res->pw_gid) != 0 && errno != EPERM) {
		close(fd);
		shadow_skip_log(uid, "audit.log fchown failed");
		return;
	}
	if (flock(fd, LOCK_EX) != 0)
		dlog("shadow flock %s: %s（O_APPEND 仍尽量原子）", path,
		     strerror(errno));
	if (write(fd, line, len) != (ssize_t)len)
		dlog("shadow write %s: %s", path, strerror(errno));
	flock(fd, LOCK_UN);
	close(fd);
}

/* ---------------- 监听 socket ---------------- */

static int listen_fd_setup(void)
{
	const char *lf = getenv("LISTEN_FDS");
	const char *lp = getenv("LISTEN_PID");
	int fd;

	/* systemd socket activation：fd 已由 unit 绑好（SocketMode=0666） */
	if (lf && lp && atol(lp) == (long)getpid() && atoi(lf) >= 1) {
		fd = LISTEN_FDS_START;
		fcntl(fd, F_SETFD, fcntl(fd, F_GETFD, 0) | FD_CLOEXEC);
		return fd;
	}
	fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (fd < 0) {
		dlog("socket: %s", strerror(errno));
		return -1;
	}
	{
		struct sockaddr_un sun;

		memset(&sun, 0, sizeof(sun));
		sun.sun_family = AF_UNIX;
		if (!g_socket_path[0] ||
		    strlen(g_socket_path) >= sizeof(sun.sun_path)) {
			dlog("bad socket path");
			close(fd);
			return -1;
		}
		memcpy(sun.sun_path, g_socket_path,
		       strlen(g_socket_path) + 1);
		if (bind(fd, (struct sockaddr *)&sun, sizeof(sun)) != 0) {
			dlog("bind %s: %s（如有陈旧 socket 请手工清理；"
			     "不抢活 socket）", g_socket_path,
			     strerror(errno));
			close(fd);
			return -1;
		}
	}
	/* 手工/夹具运行时与出厂 SocketMode=0666 对齐 */
	if (chmod(g_socket_path, 0666) != 0)
		dlog("chmod %s: %s", g_socket_path, strerror(errno));
	return fd;
}

/* ---------------- main ---------------- */

static void usage(FILE *out)
{
	fputs("aik-auditd - audit ledger daemon (CON-02g)\n"
	      "usage: aik-auditd [--socket <path>] [--ledger <path>]"
	      " [--home-root <dir>]\n"
	      "  defaults: socket=" AIK_AUDIT_SOCKET_DEFAULT
	      " ledger=" AIK_AUDIT_LEDGER_DEFAULT "\n", out);
}

int main(int argc, char **argv)
{
	int fd;
	char pkt[8192];
	char scratch[2048];
	char ctrl[CMSG_SPACE(sizeof(struct ucred))];
	char ts[AIK_AUDIT_TS_CAP];
	char user[AIK_AUDIT_USER_CAP];
	char exe[AIK_AUDIT_EXE_CAP];
	time_t now;
	struct tm tmbuf;

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--socket") == 0 && i + 1 < argc) {
			g_socket_path = argv[++i];
		} else if (strcmp(argv[i], "--ledger") == 0 && i + 1 < argc) {
			g_ledger = argv[++i];
		} else if (strcmp(argv[i], "--home-root") == 0 &&
			   i + 1 < argc) {
			snprintf(g_home_root, sizeof(g_home_root), "%s",
				 argv[++i]);
		} else if (strcmp(argv[i], "--help") == 0) {
			usage(stdout);
			return 0;
		} else {
			usage(stderr);
			return 2;
		}
	}

	umask(077);
	/* 档位判定与客户端同源（同读 /etc/aikernel/policy.conf，含
	 * AIKERNEL_POLICY 测试覆盖语义——policy 库既有约定） */
	ai_policy_init(NULL);

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	signal(SIGPIPE, SIG_IGN);

	fd = listen_fd_setup();
	if (fd < 0)
		return 1;

	{
		int one = 1;
		struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };

		if (setsockopt(fd, SOL_SOCKET, SO_PASSCRED, &one,
			       sizeof(one)) != 0) {
			dlog("SO_PASSCRED: %s", strerror(errno));
			return 1;
		}
		setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	}

	dlog("start socket=%s ledger=%s home-root=%s", g_socket_path,
	     g_ledger, g_home_root[0] ? g_home_root : "-");

	while (!g_stop) {
		struct iovec iov = { .iov_base = pkt,
				     .iov_len = sizeof(pkt) };
		struct msghdr msg;
		struct cmsghdr *cmsg;
		struct ucred *cr = NULL;
		struct aik_audit_msg m;
		struct aik_audit_fields f;
		ssize_t n;
		int episode_start = 0;
		ssize_t elen;

		memset(&msg, 0, sizeof(msg));
		msg.msg_iov = &iov;
		msg.msg_iovlen = 1;
		msg.msg_control = ctrl;
		msg.msg_controllen = sizeof(ctrl);
		n = recvmsg(fd, &msg, 0);
		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN ||
			    errno == EWOULDBLOCK)
				continue;
			dlog("recvmsg: %s", strerror(errno));
			continue;
		}
		for (cmsg = CMSG_FIRSTHDR(&msg); cmsg;
		     cmsg = CMSG_NXTHDR(&msg, cmsg)) {
			if (cmsg->cmsg_level == SOL_SOCKET &&
			    cmsg->cmsg_type == SCM_CREDENTIALS &&
			    cmsg->cmsg_len >= CMSG_LEN(sizeof(*cr)))
				cr = (struct ucred *)CMSG_DATA(cmsg);
		}
		if (!cr) {
			dlog("drop: no peer credentials (%zd bytes)", n);
			continue;
		}

		/* 报文校验（白名单/身份键/转义/长度/可打印）；拒收只记
		 * stderr→journal，不写账本（伪造身份整包拒收） */
		if (n < 1 || (size_t)n > AIK_AUDIT_DGRAM_MAX) {
			dlog("rejected uid=%u pid=%d len=%zd (size)",
			     (unsigned)cr->uid, cr->pid, n);
			continue;
		}
		if (aik_audit_payload_decode(pkt, (size_t)n, scratch,
					     sizeof(scratch), &m) != 0) {
			dlog("rejected uid=%u pid=%d len=%zd (validation)",
			     (unsigned)cr->uid, cr->pid, n);
			continue;
		}

		if (rate_drop(cr->uid, &episode_start)) {
			if (episode_start) {
				char rline[AIK_AUDIT_LINE_CAP];
				struct aik_audit_fields rf;
				int rn;

				memset(&rf, 0, sizeof(rf));
				now = time(NULL);
				strftime(ts, sizeof(ts),
					 "%Y-%m-%dT%H:%M:%S%z",
					 localtime_r(&now, &tmbuf));
				rf.ts = ts;
				rf.uid = (unsigned)cr->uid;
				rf.user = "?";
				rf.mode = ai_policy_mode_name(
					ai_policy_mode_for_uid(cr->uid));
				rf.tool = "auditd-rate-limit";
				rf.args = "window=60s limit=600";
				rf.result = "rate-limited";
				rf.lease = "-";
				rf.danger = "-";
				rf.confirm = "auditd";
				rf.src_pid = cr->pid;
				rf.src_exe = NULL;	/* 标记行写 src_exe=- */
				rn = aik_audit_line_build(rline,
							  sizeof(rline), &rf);
				if (rn > 0)
					ledger_append(rline, (size_t)rn);
				dlog("rate-limited uid=%u (limit=%d/%ds)",
				     (unsigned)cr->uid, RATE_LIMIT,
				     RATE_WINDOW_SEC);
			}
			continue;
		}

		/* 守护按凭据重算身份三字段 + 收包时刻；src_* 来源尾段 */
		now = time(NULL);
		strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S%z",
			 localtime_r(&now, &tmbuf));
		{
			struct passwd pw;
			struct passwd *res = NULL;
			char pwbuf[4096];

			if (getpwuid_r(cr->uid, &pw, pwbuf, sizeof(pwbuf),
				       &res) == 0 && res && res->pw_name)
				snprintf(user, sizeof(user), "%s",
					 res->pw_name);
			else
				snprintf(user, sizeof(user), "?");
		}
		{
			char exepath[64];

			snprintf(exepath, sizeof(exepath), "/proc/%d/exe",
				 cr->pid);
			elen = readlink(exepath, exe, sizeof(exe) - 1);
		}
		if (elen >= 0)
			exe[elen] = '\0';

		memset(&f, 0, sizeof(f));
		f.ts = ts;
		f.uid = (unsigned)cr->uid;
		f.user = user;
		f.mode = ai_policy_mode_name(
			ai_policy_mode_for_uid(cr->uid));
		f.tool = m.tool;
		f.args = m.args;
		f.result = m.result;
		f.lease = m.lease;
		f.danger = m.danger;
		f.confirm = m.confirm;
		f.src_pid = cr->pid;
		f.src_exe = (elen >= 0) ? exe : NULL;
		{
			char line[AIK_AUDIT_LINE_CAP];
			int ln = aik_audit_line_build(line, sizeof(line), &f);

			if (ln <= 0) {
				dlog("line build failed (uid=%u)",
				     (unsigned)cr->uid);
				continue;
			}
			ledger_append(line, (size_t)ln);
			shadow_append(cr->uid, line, (size_t)ln);
		}
	}

	dlog("stop");
	close(fd);
	return 0;
}
