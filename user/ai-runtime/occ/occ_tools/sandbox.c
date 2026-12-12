/* SPDX-License-Identifier: GPL-2.0 */
/*
 * sandbox.c - occ bash 工具底座：aik-sandbox CLI 对接（T9b1）
 *
 * 调用契约（读自 user/ai-runtime/sandbox/aik-sandbox.c，只读复用——动态调用
 * 其 CLI，不链接其源；executor.c sandbox 通道同款手法）：
 *   aik-sandbox create <name> [--cpus/--mem-mb/--pids/--net …]
 *   aik-sandbox run <name> [--keep] [--status-fd N] [--ro-path P]
 *                   [--rw-path P] -- <cmd> [args…]     子进程退出码透传
 *   aik-sandbox destroy <name>                         （幂等）
 *   退出码：0 成功 / 1 用法 / 2 沙盒组装失败 / 127 exec 失败 /
 *           子进程码或 128+信号 原样透传。
 *   状态通道（AIF-09）：run 传 --status-fd 3 时，包装器在 fd 3 写一行
 *   AIK-SANDBOX-STATUS v1 phase=<usage|setup|exec|child|timeout|signal>
 *   rc=<n>。本文件据此把「沙箱面故障（usage/setup/exec）」与「命令自己
 *   非零（child，含 1/2/127/128+信号）」分开；无状态/坏状态=来源未定，
 *   原样保留输出（兼容旧包装器与 sudo 关 fd 的非 root 路径）。
 *   隔离面：CLONE_NEWNS|NEWPID|NEWUTS + tmpfs 空根 + /usr ro bind +
 *   fresh procfs/sysfs + /etc 白名单 ro + 能力裁到 CAP_NET_RAW（W71：
 *   沙盒内无 DAC_OVERRIDE——rw-path 目标目录须属沙盒 uid 可写）。
 *   产物通道：/var/ai/sandbox-artifacts/<name>（沙盒内唯一 rw 外通道）。
 *
 * occ bash 每次调用的生命周期（一调用一区，不留驻）：
 *   zone = "occ"+8hex ← create（默认限额；非 root 经 sudo -n 组装
 *   namespace——仅此用途；sudo 不可用即拒绝）→ run --rw-path <workdir>
 *   -- /bin/sh -c "cd <workdir> && <command>"（stdout+stderr 合流采集，
 *   截止时间到 SIGKILL 全进程组）→ destroy（尽力，不影响结果）。
 *
 * 红线：沙箱不可用（二进制缺失/无执行权、create 失败、非 root 且
 * sudo -n 不可用、沙盒版本不支持 --rw-path）一律拒绝执行并人话报错，
 * 绝不降级裸跑。
 *
 * 二进制定位（env 覆盖，executor 同名约定）：OCC_SANDBOX_BIN →
 * AIKERNEL_SANDBOX_BIN → /usr/local/bin/aik-sandbox。
 */
#define _GNU_SOURCE
#include "occ_tools.h"
#include "occ_tools_priv.h"

#include "occ_core/occ_lang.h"		/* O-20 A2：语档文案面 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pwd.h>				/* P-2：per-user 回退取名 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* ---- 二进制定位 ---- */

static const char *sb_bin(void)
{
	const char *e;

	e = getenv("OCC_SANDBOX_BIN");
	if (e && e[0])
		return e;
	e = getenv("AIKERNEL_SANDBOX_BIN");
	if (e && e[0])
		return e;
	return "/usr/local/bin/aik-sandbox";
}

/* ---- 子进程运行器（合流采集 + 截止时间 + 组杀） ---- */

typedef struct {
	char *out;			/* heap（stdout+stderr 合流） */
	size_t len;			/* 采集字节数 */
	int exit_code;			/* 退出码；128+信号；-1=异常 */
	int timed_out;
	int spawn_fail;			/* 1=fork/pipe 失败 */
} sb_run;

static void sb_run_free(sb_run *r)
{
	free(r->out);
	memset(r, 0, sizeof(*r));
}

#define SB_CAP_MAX (1024 * 1024)	/* 采集上限 1MB（8KB 截断前） */
#define SB_STATUS_FD 3			/* 状态通道约定 fd（AIF-09） */
#define SB_STATUS_MAX 512		/* 状态文本上限（一行 ≤128 字节） */

/*
 * sb_run_capture_ex - 运行 argv（setsid 自成进程组）。
 * timeout_ms<=0 → 只等退出。stdout/stderr 同管道合流。
 * want_status=1 时另开一根状态管道：写端在 fork 后 dup 到 SB_STATUS_FD
 * 并清 CLOEXEC（跨 exec 传进 aik-sandbox），读端非阻塞、子进程回收后
 * 一次抽干即关（防死锁）；stat_buf/stat_sz 收原始字节（无=空串）。
 */
static int sb_run_capture_ex(char *const argv[], long long timeout_ms,
			     sb_run *res, int want_status,
			     char *stat_buf, size_t stat_sz)
{
	int pfd[2] = { -1, -1 };
	int sp[2] = { -1, -1 };
	pid_t pid;
	char *buf;
	size_t have = 0;
	long long deadline;
	int st_status = 0;
	int got_exit = 0;

	memset(res, 0, sizeof(*res));
	if (stat_buf && stat_sz)
		stat_buf[0] = '\0';
	buf = malloc(SB_CAP_MAX + 1);
	if (!buf) {
		res->spawn_fail = 1;
		return -1;
	}
	if (pipe(pfd)) {
		free(buf);
		res->spawn_fail = 1;
		return -1;
	}
	if (want_status && pipe2(sp, O_CLOEXEC)) {
		sp[0] = -1;
		sp[1] = -1;		/* 状态通道建不成 → 调用方按来源未定 */
	}
	deadline = timeout_ms > 0 ?
		   occ_monotonic_ms() + timeout_ms : 0;
	pid = fork();
	if (pid < 0) {
		close(pfd[0]);
		close(pfd[1]);
		if (sp[0] >= 0)
			close(sp[0]);
		if (sp[1] >= 0)
			close(sp[1]);
		free(buf);
		res->spawn_fail = 1;
		return -1;
	}
	if (pid == 0) {
		/* 子：新会话（组杀锚点）→ 输出合流 → 状态 fd → exec */
		close(pfd[0]);
		dup2(pfd[1], 1);
		dup2(pfd[1], 2);
		if (pfd[1] > 2)
			close(pfd[1]);
		if (sp[0] >= 0) {
			close(sp[0]);
			if (sp[1] >= 0 &&
			    dup2(sp[1], SB_STATUS_FD) == SB_STATUS_FD) {
				if (sp[1] != SB_STATUS_FD && sp[1] > 2)
					close(sp[1]);
				fcntl(SB_STATUS_FD, F_SETFD, 0);
			}
		}
		setsid();
		execvp(argv[0], (char *const *)argv);
		_exit(127);
	}
	close(pfd[1]);
	if (sp[1] >= 0)
		close(sp[1]);
	if (sp[0] >= 0)
		fcntl(sp[0], F_SETFL, O_NONBLOCK);
	for (;;) {
		struct pollfd pf = { pfd[0], POLLIN, 0 };
		int pr = poll(&pf, 1, 100);
		ssize_t n;

		if (pr > 0 && (pf.revents & (POLLIN | POLLHUP | POLLERR))) {
			n = read(pfd[0], buf + have, SB_CAP_MAX - have);
			if (n == 0)
				break;			/* EOF */
			if (n > 0)
				have += (size_t)n;
			else if (errno != EINTR && errno != EAGAIN)
				break;
			if (have >= SB_CAP_MAX)
				break;
		} else if (pr < 0 && errno != EINTR) {
			break;
		}
		if (deadline && occ_monotonic_ms() > deadline) {
			if (!got_exit) {
				kill(-pid, SIGKILL);
				kill(pid, SIGKILL);
			}
			res->timed_out = 1;
			break;
		}
		if (!got_exit &&
		    waitpid(pid, &st_status, WNOHANG) == pid) {
			got_exit = 1;
			/* 已退出：非阻塞抽干余量后收口 */
			for (;;) {
				n = read(pfd[0], buf + have,
					 SB_CAP_MAX - have);
				if (n <= 0)
					break;
				have += (size_t)n;
				if (have >= SB_CAP_MAX)
					break;
			}
			break;
		}
	}
	close(pfd[0]);
	if (!got_exit) {
		if (res->timed_out)
			waitpid(pid, &st_status, 0);
		else
			waitpid(pid, &st_status, 0);
	}
	if (res->timed_out && !got_exit)
		res->exit_code = -1;
	else if (WIFEXITED(st_status))
		res->exit_code = WEXITSTATUS(st_status);
	else if (WIFSIGNALED(st_status))
		res->exit_code = 128 + WTERMSIG(st_status);
	else
		res->exit_code = -1;
	buf[have] = '\0';
	res->out = buf;
	res->len = have;
	/* 状态通道：写端已随进程退出关闭，非阻塞抽干后立刻关读端 */
	if (sp[0] >= 0 && stat_buf && stat_sz) {
		size_t sh = 0;

		for (;;) {
			ssize_t n2 = read(sp[0], stat_buf + sh,
					  stat_sz - 1 - sh);

			if (n2 > 0) {
				sh += (size_t)n2;
				if (sh >= stat_sz - 1)
					break;
				continue;
			}
			if (n2 < 0 && errno == EINTR)
				continue;
			break;
		}
		stat_buf[sh] = '\0';
	}
	if (sp[0] >= 0)
		close(sp[0]);
	return 0;
}

static int sb_run_capture(char *const argv[], long long timeout_ms,
			  sb_run *res)
{
	return sb_run_capture_ex(argv, timeout_ms, res, 0, NULL, 0);
}

/* ---- argv 前缀（CON-02(d) 起恒为空：非 root 走 userns，不再 sudo） ---- */

static int sb_prefix(char **v)
{
	(void)v;
	return 0;
}

/* ---- O-6：workdir 沙箱拒绝面判定 ---- */

/* aik-sandbox 显式 bind 源拒绝面（--ro-path/--rw-path 共用）的同源
 * 硬编码副本——occ 不链沙箱源（只读 CLI 契约），两处同步维护：
 * user/ai-runtime/sandbox/aik-sandbox.c valid_bind_src 的 deny 表。cwd 命中
 * 任一（含子树）即 --rw-path 挂不进沙箱（140 默认 cwd=/root → 每
 * 会话首发 bash 全灭）——启动处据此回退 /var/ai/work。
 *
 * P-2 Phase A（C 棒，MULTIUSER §6）：occ 侧保守面多拒 "/home"——
 * 家目录树不进沙箱视图（多用户下他人/自家家数据不暴露给沙箱内进程；
 * 工作区走回退目录）。aik-sandbox 侧 valid_bind_src 无此条（显式
 * --rw-path /home/… 仍可挂，沙箱内 /home 本是 tmpfs 空目录）——
 * occ cwd 面先行回退即永不把家树传给 rw-path，两侧不冲突（occ 侧
 * 更保守，方向安全）。仅目录前缀匹配（"/homex" 不命中），不破坏
 * 现有 /root、/etc 条目语义。 */
int occ_sandbox_cwd_denied(const char *cwd)
{
	static const char *const deny[] = {
		"/proc", "/sys", "/dev", "/usr", "/bin", "/sbin",
		"/lib", "/lib64", "/etc", "/root", "/boot",
		"/var/lib/aikernel", "/var/ai/sandbox-artifacts",
		"/home", NULL,
	};
	size_t i;

	if (!cwd || cwd[0] != '/' || !cwd[1])
		return 0;
	for (i = 0; deny[i]; i++) {
		size_t n = strlen(deny[i]);

		if (strncmp(cwd, deny[i], n) == 0 &&
		    (cwd[n] == '\0' || cwd[n] == '/'))
			return 1;
	}
	return 0;
}

/* ---- P-2 Phase A（C 棒，MULTIUSER §6/§7）：共享回退工作区 per-user 化 ---- */

/* 共享回退工作区（occ.c occ_workdir_resolve 同值字面量——occ.c 不在本
 * 棒文件集，两侧以值相等保持契约；root/admin 旧路径恒用此共享路径） */
#define OCC_SANDBOX_SHARED_WORKDIR "/var/ai/work"

/*
 * occ_sandbox_user_workdir_for - per-user 回退工作区路径计算（纯函数，
 * 不碰文件系统；单测直接喂 uid）。口径：
 *   uid==0            → -1（root/admin 旧路径保持共享 /var/ai/work，
 *                       兼容现役行为+全部现有测试）；
 *   无 passwd 条目/名字不合法 → -1（诚实回落共享路径，不炸）；
 *   否则             → 0 且 buf 填 "/var/ai/work/<pw_name>"。
 * 名字仅许 [A-Za-z0-9._-]（passwd 常规字符）——路径段防注入；越界
 * 名（超长）同样 -1 回落。env 无既有覆盖通道（OCC_SANDBOX_WORKDIR
 * 不存在），默认路径计算即唯一面。
 */
int occ_sandbox_user_workdir_for(uid_t uid, char *buf, size_t buflen)
{
	struct passwd *pw;
	size_t n;

	if (uid == 0 || !buf || buflen <= sizeof(OCC_SANDBOX_SHARED_WORKDIR))
		return -1;
	pw = getpwuid(uid);
	if (!pw || !pw->pw_name || !pw->pw_name[0])
		return -1;
	for (n = 0; pw->pw_name[n]; n++) {
		char c = pw->pw_name[n];

		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
		      (c >= '0' && c <= '9') || c == '.' || c == '_' ||
		      c == '-'))
			return -1;
	}
	if (!n || n > 64)			/* 登录名常规上限余量 */
		return -1;
	if (snprintf(buf, buflen, "%s/%s", OCC_SANDBOX_SHARED_WORKDIR,
		     pw->pw_name) >= (int)buflen)
		return -1;
	return 0;
}

/*
 * occ_sandbox_ensure_user_workdir - 懒建 per-user 工作区（0700 属
 * uid:gid）。幂等：已有同名目录不重建不清空直接可用；同名非目录
 * =失败。实际权限路径（按组装者身份注明）：
 *   euid==0（代组装面）→ mkdir + chown 归 uid:gid（chown 失败=该 uid
 *                         进不去 0700 目录，诚实判失败）；
 *   非 root 组装者     → mkdir 属自己（uid 参数即本人；父目录对组装
 *                         者可写才成——/var/ai/work 属 root 时部署侧
 *                         需预建 per-user 目录或放开父目录，本函数
 *                         失败即由调用方诚实回落共享路径，不更糟）。
 * 返回 0=目录就绪可用；-1=建不成/非目录。
 */
int occ_sandbox_ensure_user_workdir(const char *path, uid_t uid, gid_t gid)
{
	struct stat st;

	if (!path || !path[0])
		return -1;
	if (mkdir(path, 0700) == 0) {
		if (geteuid() == 0 && uid != 0 &&
		    chown(path, uid, gid) != 0)
			return -1;
		return 0;
	}
	if (errno != EEXIST)
		return -1;
	/* 已存在：不重建不清空（部署侧预建/上次懒建均算数） */
	if (stat(path, &st) || !S_ISDIR(st.st_mode))
		return -1;
	return 0;
}

/* ---- CON-02(d)：非 root 无特权 userns 沙盒 ---- */

/* 私有基目录：显式 env 优先；否则 $XDG_RUNTIME_DIR/aik-sandbox，再
 * $HOME/.cache/aik-sandbox。这里只做与 aik-sandbox 同口径的保守计算；
 * 真正的绝对路径/属主/0700 硬校验在二进制侧（会再次拒绝）。 */
static int sb_private_base(char *buf, size_t len)
{
	const char *e = getenv("AIKERNEL_SANDBOX_BASE");
	const char *xdg;
	const char *home;
	struct passwd *pw;
	struct stat st;
	int n;

	if (e && e[0]) {
		if (e[0] != '/' || strstr(e, "..") || strlen(e) >= len)
			return -1;
		snprintf(buf, len, "%s", e);
		return 0;
	}
	xdg = getenv("XDG_RUNTIME_DIR");
	if (xdg && xdg[0] == '/' && !strstr(xdg, "..") &&
	    stat(xdg, &st) == 0 && S_ISDIR(st.st_mode) &&
	    st.st_uid == geteuid()) {
		n = snprintf(buf, len, "%s/aik-sandbox", xdg);
		if (n > 0 && (size_t)n < len)
			return 0;
	}
	home = getenv("HOME");
	if (!home || home[0] != '/' || strstr(home, "..") ||
	    stat(home, &st) != 0 || !S_ISDIR(st.st_mode) ||
	    st.st_uid != geteuid()) {
		pw = getpwuid(geteuid());
		home = (pw && pw->pw_dir && pw->pw_dir[0] == '/') ?
			pw->pw_dir : NULL;
	}
	if (!home)
		return -1;
	n = snprintf(buf, len, "%s/.cache/aik-sandbox", home);
	if (n < 0 || (size_t)n >= len)
		return -1;
	return 0;
}

static int sb_home_path(char *buf, size_t len)
{
	const char *h = getenv("HOME");
	struct passwd *pw;
	int n;

	if (!h || h[0] != '/' || strstr(h, "..")) {
		pw = getpwuid(geteuid());
		h = (pw && pw->pw_dir) ? pw->pw_dir : NULL;
	}
	if (!h)
		return -1;
	n = snprintf(buf, len, "%s", h);
	return (n > 0 && (size_t)n < len) ? 0 : -1;
}

/* 非 root 工作区两级回退：/var/ai/work/<user>（控制台登录预建，可写
 * 且属主=调用者才用）→ ${XDG_DATA_HOME:-$HOME/.local/share}/aikernel/
 * work（0700 懒建）。两者都不可用=诚实拒绝（调用方 fail-closed）。
 * 回退落点不在受保护树里（~/.aikernel 是审计/密钥/会话的树，沙箱工
 * 作区不与它同住一棵树；XDG 的数据位=持久、不被清理工具扫——工作文
 * 件要留得住）。旧落点 $HOME/.aikernel/work 自此停用：不搬内容、不
 * 删目录、不做迁移开关，旧目录留在原地（用户资产零触碰）。XDG_DATA_
 * HOME 按 spec 只认绝对路径，未设/空/相对/含 .. 一律按未设走缺省。
 * 拼出来的路径先归一（base 里可能带链接分量——被指进受保护树是同一
 * 类环境错配），断言、建目录、属主/可写校验都按归一路径走；建完再取
 * 一次真实路径并再判一次，返回给调用方挂载的就是这个最终真实路径
 * （判的就是挂的）。两处判定任一命中受保护树 → fail-closed 拒绝，
 * 绝不把受保护树当工作区挂进沙箱。 */
static int sb_private_workdir(char *buf, size_t len)
{
	char udir[256];
	char home[PATH_MAX];
	char base[PATH_MAX];
	char wdir[PATH_MAX];
	char real[PATH_MAX];
	struct stat st;
	const char *xdg;
	int n;

	if (occ_sandbox_user_workdir_for(geteuid(), udir, sizeof(udir)) == 0) {
		if (stat(udir, &st) == 0 && S_ISDIR(st.st_mode) &&
		    st.st_uid == geteuid() &&
		    access(udir, W_OK | X_OK) == 0) {
			snprintf(buf, len, "%s", udir);
			return 0;
		}
		if (occ_sandbox_ensure_user_workdir(udir, geteuid(),
						    getgid()) == 0 &&
		    stat(udir, &st) == 0 && S_ISDIR(st.st_mode) &&
		    st.st_uid == geteuid() &&
		    access(udir, W_OK | X_OK) == 0) {
			snprintf(buf, len, "%s", udir);
			return 0;
		}
	}
	if (sb_home_path(home, sizeof(home)))
		return -1;
	xdg = getenv("XDG_DATA_HOME");
	if (xdg && xdg[0] && xdg[0] == '/' && !strstr(xdg, "..") &&
	    strlen(xdg) + 24 < sizeof(base)) {
		n = snprintf(base, sizeof(base), "%s", xdg);
	} else {
		n = snprintf(base, sizeof(base), "%s/.local/share", home);
	}
	if (n < 0 || (size_t)n >= sizeof(base))
		return -1;
	n = snprintf(wdir, sizeof(wdir), "%s/aikernel/work", base);
	if (n < 0 || (size_t)n >= sizeof(wdir))
		return -1;
	/* 字面拼出来的路径先归一：base 里可能带链接分量（XDG_DATA_HOME
	 * 或 ~/.local/share 本身被指到别处、<base>/aikernel 预置为链接都
	 * 是同一类环境错配），断言与建目录都按归一后的走；解析不出来=
	 * 看不清，按拒处理（不建）。 */
	if (occ_resolve_path(NULL, wdir, real, sizeof(real)))
		return -1;
	/* 回退区不得落在受保护树（断言；判的是归一路径。环境错配时诚实
	 * 拒绝，不另找地方——fail-closed）。 */
	if (occ_abs_under_home_protected(real))
		return -1;
	/* 逐级补齐 real 的父链（缺哪级建哪级，0700；已存在的照过——数据
	 * 目录的归属本就归用户）。落点与其上一级（…/aikernel）按基线口
	 * 径两级各严查一遍：目录、属主=调用者、权限位收敛 0700——父级
	 * 归外来用户时（非常规 XDG 指到世界可写目录等），外来者可预置/
	 * 换走工作区，父级不查就是给人留门。哪一级建不了/属主不对/不可
	 * 写=诚实拒绝，不再退到别处。 */
	{
		char comp[PATH_MAX];
		size_t rl = strlen(real);
		size_t i;
		char save;

		if (rl + 24 >= sizeof(comp))
			return -1;
		memcpy(comp, real, rl + 1);
		for (i = 1; i <= rl; i++) {
			if (comp[i] != '/' && comp[i] != '\0')
				continue;
			save = comp[i];
			comp[i] = '\0';
			mkdir(comp, 0700);	/* EEXIST 照过 */
			comp[i] = save;
		}
	}
	{
		char parent[PATH_MAX];
		size_t rl = strlen(real);
		char *slash;

		/* parent 装 real 本体加 NUL 各一：恰好 4095 字符的 real 也
		 * 容得住（多留 1 字节会把边界落点误拒——量入为出，不裕量）。
		 * 实践可达性受上一步 mkdir 链的 rl+24<sizeof(comp) 上限约
		 * 束（rl≤4071），但这里的界按真实需求写，不靠上游巧合。 */
		if (rl + 1 > sizeof(parent))
			return -1;
		memcpy(parent, real, rl + 1);
		slash = strrchr(parent, '/');
		if (!slash || slash == parent)
			return -1;
		*slash = '\0';
		if (stat(parent, &st) || !S_ISDIR(st.st_mode) ||
		    st.st_uid != geteuid())
			return -1;
		if ((st.st_mode & 077) && chmod(parent, 0700))
			return -1;
	}
	if (mkdir(real, 0700) && errno != EEXIST)
		return -1;
	if (stat(real, &st) || !S_ISDIR(st.st_mode) ||
	    st.st_uid != geteuid() || access(real, W_OK | X_OK))
		return -1;
	if ((st.st_mode & 077) && chmod(real, 0700))
		return -1;
	/* 建完再取一次真实路径并再判一次——挂载用的就是它（判的就是挂
	 * 的）。取不到=看不清，按拒处理。 */
	if (!realpath(real, wdir))
		return -1;
	if (occ_abs_under_home_protected(wdir))
		return -1;
	snprintf(buf, len, "%s", wdir);
	return 0;
}

/*
 * 非 root workdir 收口。显式 workdir：属主必须是调用者且可写，且不
 * 能是整个家目录//home//（只 bind 该目录本身，绝不 bind 整个家目录）；
 * 也不能是受保护树（~/.aikernel、~/.occ）——沙箱把它们读写挂入的话，
 * 沙箱内一条命令就能改审计记录、模型密钥、会话库；命中=返回 -2（调
 * 用方回与写工具同一句拒绝文案），区别于 -1（不可用=诚实拒绝）。
 * 默认 workdir（会话工作目录）：调用者拥有的可写具体目录可用；落在
 * 受保护树的（在那里启动等）与共享 /var/ai/work、系统目录、家目录根、
 * 不可写目录一律改走私有回退区——用的哪个工作区由 stderr 如实打出。
 */
static int sb_nonroot_workdir(const occ_tool_ctx *ctx,
			      const char *workdir_arg, char *workdir,
			      size_t len)
{
	int explicit_wd = workdir_arg && workdir_arg[0];
	struct stat st;
	char home[PATH_MAX];

	if (explicit_wd) {
		/* 受保护树强判定（与写工具门前同一份：字面、字面规范化、
		 * /root/<树> 不看 HOME、链接跟到目标、跟不动按拒）。workdir
		 * 已由调用方 realpath 归一，这里再判一遍——判定的是挂载
		 * 用的真源路径，门后到挂载之间的换链在这里被抓住。 */
		if (occ_abs_under_home_protected(workdir))
			return -2;
		if (stat(workdir, &st) || !S_ISDIR(st.st_mode) ||
		    st.st_uid != geteuid() || access(workdir, W_OK | X_OK))
			return -1;
	} else {
		int private_needed = 0;

		if (!ctx->workdir || !ctx->workdir[0] ||
		    strcmp(workdir, OCC_SANDBOX_SHARED_WORKDIR) == 0)
			private_needed = 1;
		else if (stat(workdir, &st) || !S_ISDIR(st.st_mode) ||
			 st.st_uid != geteuid() ||
			 access(workdir, W_OK | X_OK))
			private_needed = 1;
		if (!private_needed &&
		    (strcmp(workdir, "/") == 0 ||
		     strcmp(workdir, "/home") == 0))
			private_needed = 1;
		if (!private_needed && sb_home_path(home, sizeof(home)) == 0 &&
		    strcmp(workdir, home) == 0)
			private_needed = 1;
		/* 会话工作目录落在受保护树（比如在 ~/.aikernel 或 ~/.occ 里
		 * 启动）＝读写挂进去就是把审计记录、模型密钥、会话交给沙箱
		 * 里的命令——与家目录根、共享目录同款：改走私有回退区（用
		 * 的哪个工作区，下面 stderr 那行会如实打出，不是静默换）。
		 * 判之前先按内核解析的样子归一——两个入口的默认分支已归一，
		 * 这里再归一一遍作兜底：中间分量的符号链接只有归一才看得见
		 * （occ_abs_under_home_protected 只跟末分量的链接）。归一出
		 * 不来按看不清处理：改走私有回退区（回退区自己另有归一两段
		 * 判定兜底）。 */
		if (!private_needed) {
			char norm[PATH_MAX];

			if (occ_resolve_path(".", workdir, norm,
					     sizeof(norm)) != 0 ||
			    occ_abs_under_home_protected(norm))
				private_needed = 1;
		}
		if (!private_needed)
			return 0;
		if (sb_private_workdir(workdir, len))
			return -1;
		fprintf(stderr, "occ-bash: non-root workspace %s\n",
			workdir);
		return 0;
	}
	if (strcmp(workdir, "/") == 0 || strcmp(workdir, "/home") == 0)
		return -1;
	if (sb_home_path(home, sizeof(home)) == 0 && strcmp(workdir, home) == 0)
		return -1;
	return 0;
}

/* ---- 能力探测（一次/进程；沙盒版本不足=不可用） ----
 * 一次 --occ-probe 同时判两件事：
 *   --rw-path   → 能把 workdir 挂进沙箱（版本门槛，缺了拒绝执行）
 *   --status-fd → 支持版本化状态通道（AIF-09；缺了走「来源未定」）
 */
#define SB_PROBE_RWPATH   0x1
#define SB_PROBE_STATUSFD 0x2
#define SB_PROBE_USERNS   0x4

static int g_sb_probe_cached = -1;

static int sb_probe(void)
{
	char *argv[3];
	sb_run r;

	if (g_sb_probe_cached >= 0)
		return g_sb_probe_cached;
	g_sb_probe_cached = 0;
	argv[0] = (char *)sb_bin();
	argv[1] = (char *)"--occ-probe";
	argv[2] = NULL;
	if (sb_run_capture(argv, 5000, &r))
		return g_sb_probe_cached;
	/* usage 文本（非法参数 → 用法打印）里出现的选项即支持 */
	if (r.out) {
		if (strstr(r.out, "--rw-path"))
			g_sb_probe_cached |= SB_PROBE_RWPATH;
		if (strstr(r.out, "--status-fd"))
			g_sb_probe_cached |= SB_PROBE_STATUSFD;
		if (strstr(r.out, "--userns"))
			g_sb_probe_cached |= SB_PROBE_USERNS;
	}
	sb_run_free(&r);
	return g_sb_probe_cached;
}

static int sb_supports_rwpath(void)
{
	return (sb_probe() & SB_PROBE_RWPATH) != 0;
}

static int sb_supports_statusfd(void)
{
	return (sb_probe() & SB_PROBE_STATUSFD) != 0;
}

static int sb_supports_userns(void)
{
	return (sb_probe() & SB_PROBE_USERNS) != 0;
}

/* 测试钩子：清空探测缓存（单测换 stub 沙箱用；生产不调） */
void occ_sandbox_probe_cache_reset(void)
{
	g_sb_probe_cached = -1;
}

/* ---- 状态通道解析（AIF-09） ----
 *
 * 严格口径：整个状态缓冲必须是**恰好一行**合法状态且以换行结尾——
 *   AIK-SANDBOX-STATUS v1 phase=<phase> rc=<n>\n
 * 且 rc 必须等于包装器真实退出码（值不一致=伪造/损坏）。其余一律
 * UNKNOWN（来源未定：旧包装器、sudo 关 fd、写失败、截断、伪造）。
 */
enum sb_st_kind {
	SB_ST_UNKNOWN = 0,
	SB_ST_CHILD,		/* 命令结果：输出 + [exit=n]，工具 rc=0 */
	SB_ST_SANDBOX,		/* 沙箱面故障：usage|setup|exec，工具 rc=-1 */
	SB_ST_TIMEOUT,		/* 超时相位（保留给施加超时的包装器） */
	SB_ST_SIGNAL,		/* 包装器自身被信号终止 */
};

struct sb_st {
	enum sb_st_kind kind;
	const char *phase;	/* 合法相位字面量；UNKNOWN 时 NULL */
	int rc;
};

static const char *const sb_st_phases[] = {
	"usage", "setup", "exec", "child", "timeout", "signal", NULL,
};

static void sb_status_parse(const char *buf, int exit_code, struct sb_st *st)
{
	static const char prefix[] = "AIK-SANDBOX-STATUS v1 phase=";
	const char *p;
	size_t plen = sizeof(prefix) - 1;
	int i, rc = 0;

	memset(st, 0, sizeof(*st));
	st->kind = SB_ST_UNKNOWN;
	if (!buf || !buf[0])
		return;
	/* 恰好一行：只允许结尾一个换行，不得有多行/残留 */
	if (strncmp(buf, prefix, plen) != 0)
		return;
	p = buf + plen;
	for (i = 0; sb_st_phases[i]; i++) {
		size_t n = strlen(sb_st_phases[i]);

		if (strncmp(p, sb_st_phases[i], n) != 0)
			continue;
		if (strncmp(p + n, " rc=", 4) != 0)
			return;
		p += n + 4;
		/* 十进制 rc，必须一路到换行且换行即缓冲结尾 */
		if (*p < '0' || *p > '9')
			return;
		for (; *p >= '0' && *p <= '9'; p++) {
			rc = rc * 10 + (*p - '0');
			if (rc > 999)
				return;
		}
		if (*p != '\n' || p[1] != '\0')
			return;
		/* 状态与真实退出码必须一致（不一致=伪造/损坏） */
		if (rc != exit_code)
			return;
		st->phase = sb_st_phases[i];
		st->rc = rc;
		if (strcmp(st->phase, "child") == 0)
			st->kind = SB_ST_CHILD;
		else if (strcmp(st->phase, "timeout") == 0)
			st->kind = SB_ST_TIMEOUT;
		else if (strcmp(st->phase, "signal") == 0)
			st->kind = SB_ST_SIGNAL;
		else if (strcmp(st->phase, "usage") == 0 ||
			 strcmp(st->phase, "setup") == 0 ||
			 strcmp(st->phase, "exec") == 0)
			st->kind = SB_ST_SANDBOX;
		else
			st->kind = SB_ST_UNKNOWN;
		return;
	}
}

/* ---- bash 主入口 ---- */

/* 单引号安全包一段路径进 sh -c 命令串 */
static void sh_quote(const char *s, char *out, size_t outlen)
{
	size_t j = 0;

	out[j++] = '\'';
	for (size_t i = 0; s[i] && j + 5 < outlen; i++) {
		if (s[i] == '\'') {
			out[j++] = '\'';
			out[j++] = '\\';
			out[j++] = '\'';
			out[j++] = '\'';
		} else {
			out[j++] = s[i];
		}
	}
	out[j++] = '\'';
	out[j] = '\0';
}

static void ob_num(occ_obuf *o, const char *prefix, long long v,
		   const char *suffix)
{
	char n[32];

	snprintf(n, sizeof(n), "%lld", v);
	occ_ob_puts(o, prefix);
	occ_ob_puts(o, n);
	occ_ob_puts(o, suffix);
}

int occ_sandbox_bash(const occ_tool_ctx *ctx, const char *command,
		     const char *workdir_arg, long long timeout_ms,
		     void *obuf_ptr)
{
	occ_obuf *o = obuf_ptr;
	char workdir[4096];
	char zone[32];
	char shcmd[8192 + 160];
	char qdir[4200];
	char statbuf[SB_STATUS_MAX];	/* AIF-09：状态通道原始字节 */
	char *argv[16];
	sb_run rr;
	const char *bin = sb_bin();
	struct stat st;
	unsigned char rnd[4];
	int rc = 0;
	long long cap_ms = ctx->timeout_ms > 0 ? ctx->timeout_ms :
			   OCC_TOOL_TIMEOUT_DEF_MS;

	if (timeout_ms <= 0 || timeout_ms > cap_ms)
		timeout_ms = cap_ms;

	/* 0) 可用性门（红线：不可用即拒，绝不裸跑） */
	if (access(bin, X_OK)) {
		occ_ob_puts(o, L_("ERROR: bash 工具不可用：aik-sandbox（路径解析顺序 OCC_SANDBOX_BIN → AIKERNEL_SANDBOX_BIN → /usr/local/bin/aik-sandbox）不存在或不可执行（当前："));
		occ_ob_puts(o, bin);
		occ_ob_puts(o, L_("）。occ 的 bash 一律在沙箱内执行，沙箱不可用时拒绝执行（不降级裸跑）。"));
		return -1;
	}
	if (!sb_supports_rwpath()) {
		occ_ob_puts(o, L_("ERROR: bash 工具不可用：aik-sandbox 版本过旧（不识别 --rw-path，无法把工作目录挂入沙箱）。请升级 aik-sandbox 或用 OCC_SANDBOX_BIN 指向当前版本（user/ai-runtime/sandbox/aik-sandbox.c 构建）。拒绝执行（不降级裸跑）。"));
		return -1;
	}
	if (geteuid() != 0) {
		char sbase[PATH_MAX];

		if (!sb_supports_userns()) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：当前非 root，且 aik-sandbox 不支持 --userns（无特权 user namespace 沙箱）。请升级 aik-sandbox；拒绝执行（不降级裸跑）。"));
			return -1;
		}
		if (sb_private_base(sbase, sizeof(sbase)) ||
		    setenv("AIKERNEL_SANDBOX_BASE", sbase, 1)) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：无法确定非 root 私有沙盒基目录（XDG_RUNTIME_DIR / HOME / AIKERNEL_SANDBOX_BASE）。拒绝执行（不降级裸跑）。"));
			return -1;
		}
	}

	/* 1) workdir 解析（默认 occ 启动目录） */
	if (workdir_arg && workdir_arg[0]) {
		char trial[4300];

		if (workdir_arg[0] == '/') {
			snprintf(trial, sizeof(trial), "%s", workdir_arg);
		} else {
			char cwd[4096];

			if (!getcwd(cwd, sizeof(cwd))) {
				occ_ob_puts(o, L_("ERROR: bash 无法确定当前目录"));
				return -1;
			}
			if (strlen(cwd) + strlen(workdir_arg) + 2 >
			    sizeof(trial)) {
				occ_ob_puts(o, L_("ERROR: bash workdir 路径过长"));
				return -1;
			}
			snprintf(trial, sizeof(trial), "%s/%s", cwd,
				 workdir_arg);
		}
		if (!realpath(trial, workdir) ||
		    stat(workdir, &st) || !S_ISDIR(st.st_mode)) {
			occ_ob_puts(o, L_("ERROR: bash workdir 不存在或不是目录："));
			occ_ob_puts(o, workdir_arg);
			return -1;
		}
	} else {
		if (ctx->workdir && ctx->workdir[0]) {
			snprintf(workdir, sizeof(workdir), "%s",
				 ctx->workdir);
			/* 会话工作目录按内核解析的样子归一（相对折到进程
			 * 工作目录、存在的链接分量折掉）——下面的受保护判
			 * 定与 --rw-path 挂载吃的就是这个；归一不出来（目录
			 * 不存在等）留给上面的 stat 按现状处理。 */
			{
				char norm[PATH_MAX];

				if (occ_resolve_path(".", workdir, norm,
						     sizeof(norm)) == 0)
					snprintf(workdir, sizeof(workdir),
						 "%s", norm);
			}
		} else if (!getcwd(workdir, sizeof(workdir))) {
			occ_ob_puts(o, L_("ERROR: bash 无法确定工作目录"));
			return -1;
		}
		if (stat(workdir, &st) || !S_ISDIR(st.st_mode)) {
			if (geteuid() == 0) {
				occ_ob_puts(o, L_("ERROR: bash 工作目录不可访问："));
				occ_ob_puts(o, workdir);
				return -1;
			}
			/* 非 root：共享/不可用目录交给下面的两级私有回退 */
		}
	}

	/* 1b) CON-02(d)：非 root 工作区收口——显式 workdir 须属主=调用
	 * 者且可写、不得是受保护树（-2：与写工具门前同一句拒绝文案，一
	 * 行 DENY/protected 审计——门前判定在不经 occ_tool_exec 的调用方
	 * 那里缺席，执行面是兜底）；默认 workdir 为共享 /var/ai/work、系
	 * 统目录、家目录根或不可写目录时，回退 /var/ai/work/<user>（可写
	 * 才用）→ 数据目录（XDG_DATA_HOME 或 ~/.local/share）下的
	 * aikernel/work（0700 懒建）。root（euid==0）不进入本块，共享路
	 * 径语义不变；两级回退都不可用=诚实拒绝（不降级裸跑）。 */
	if (geteuid() != 0) {
		int swd = sb_nonroot_workdir(ctx, workdir_arg, workdir,
					     sizeof(workdir));

		if (swd == -2) {
			occ_audit_deny_protected(OCC_T_BASH, NULL);
			occ_write_target_refusal(o, workdir);
			return -1;
		}
		if (swd) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：非 root 工作区不可用（需属主=调用者的可写目录，或 /var/ai/work/<user> / 数据目录（XDG_DATA_HOME 或 ~/.local/share）下的 aikernel/work 可写）。拒绝执行（不降级裸跑）。"));
			return -1;
		}
	}

	/* 2) 区名（一调用一区） */
	{
		int fd = open("/dev/urandom", O_RDONLY);

		if (fd >= 0) {
			if (read(fd, rnd, sizeof(rnd)) != (ssize_t)sizeof(rnd))
				memset(rnd, 0, sizeof(rnd));
			close(fd);
		} else {
			memset(rnd, 0, sizeof(rnd));
		}
		snprintf(zone, sizeof(zone), "occ%02x%02x%02x%02x",
			 rnd[0], rnd[1], rnd[2], rnd[3]);
	}

	/* 3) create（失败=不可用，拒） */
	{
		int i = sb_prefix(argv);

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"create";
		argv[i++] = (char *)zone;
		if (geteuid() != 0)
			argv[i++] = (char *)"--no-cgroup";
		argv[i] = NULL;
		if (sb_run_capture(argv, 15000, &rr)) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：无法启动 aik-sandbox create。拒绝执行（不降级裸跑）。"));
			return -1;
		}
		if (rr.exit_code != 0) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：aik-sandbox create 失败"));
			ob_num(o, L_("（exit="), rr.exit_code, L_("）："));
			occ_ob_puts(o, rr.out ? rr.out : "");
			occ_ob_puts(o, L_("。拒绝执行（不降级裸跑）。"));
			sb_run_free(&rr);
			return -1;
		}
		sb_run_free(&rr);
	}

	/* 4) run --rw-path <workdir> [--status-fd 3] -- /bin/sh -c "cd … && command" */
	sh_quote(workdir, qdir, sizeof(qdir));
	snprintf(shcmd, sizeof(shcmd), "cd %s && { %s ; }", qdir, command);
	{
		int i = sb_prefix(argv);
		int want_st = sb_supports_statusfd();

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"run";
		argv[i++] = (char *)zone;
		if (geteuid() != 0) {
			argv[i++] = (char *)"--userns";
			argv[i++] = (char *)"--no-cgroup";
		}
		argv[i++] = (char *)"--rw-path";
		argv[i++] = (char *)workdir;
		if (want_st) {
			/* 版本化状态通道（AIF-09）：fd 号写死 3，值是自证——
			 * 包装器只写自己的相位，子命令输出走 stdout/stderr
			 * 合流，两条通道互不污染。旧包装器（探测无此项）
			 * 不传该参数，输出与退出码逐字保持原样。 */
			argv[i++] = (char *)"--status-fd";
			argv[i++] = (char *)"3";
		}
		argv[i++] = (char *)"--";
		argv[i++] = (char *)"/bin/sh";
		argv[i++] = (char *)"-c";
		argv[i++] = (char *)shcmd;
		argv[i] = NULL;
		if (sb_run_capture_ex(argv, timeout_ms, &rr, want_st,
				      statbuf, sizeof(statbuf))) {
			occ_ob_puts(o, L_("ERROR: bash 工具不可用：无法启动 aik-sandbox run。拒绝执行（不降级裸跑）。"));
			sb_run_free(&rr);
			rr.out = NULL;
			rc = -1;
		}
	}
	if (rr.out || rr.timed_out) {
		if (rr.timed_out) {
			occ_ob_puts(o, rr.out ? rr.out : "");
			occ_ob_puts(o, L_("\nERROR: 命令超时"));
			ob_num(o, L_("（上限 "), timeout_ms, L_("ms），已 SIGKILL 全进程组（沙箱随 destroy 回收）。"));
			rc = -1;
		} else {
			struct sb_st st;

			sb_status_parse(statbuf, rr.exit_code, &st);
			switch (st.kind) {
			case SB_ST_CHILD:
				/* 命令确实跑了：1/2/127/128+信号都是命令结果
				 * ——— 输出照旧 + [exit=n]，工具 rc=0。 */
				occ_ob_puts(o, rr.out ? rr.out : "");
				ob_num(o, "\n[exit=", rr.exit_code, "]");
				break;
			case SB_ST_SANDBOX:
				/* usage/setup/exec：沙箱面故障（不是命令结果） */
				occ_ob_puts(o, L_("ERROR: bash 沙箱执行失败（阶段 "));
				occ_ob_puts(o, st.phase);
				occ_ob_puts(o, L_("，aik-sandbox"));
				ob_num(o, " exit=", rr.exit_code, L_("）："));
				occ_ob_puts(o, rr.out ? rr.out : "");
				rc = -1;
				break;
			case SB_ST_TIMEOUT:
				/* 保留相位：施加超时的包装器走到这里 = 超时 */
				occ_ob_puts(o, rr.out ? rr.out : "");
				occ_ob_puts(o, L_("\nERROR: 命令超时（沙箱阶段 timeout"));
				ob_num(o, L_("，exit="), rr.exit_code,
				       L_("），已回收沙盒。"));
				rc = -1;
				break;
			case SB_ST_SIGNAL:
				/* 包装器自身被信号终止：输出可能不完整，不能
				 * 当命令结果，也不能当子命令自己的退出码 */
				occ_ob_puts(o, rr.out ? rr.out : "");
				occ_ob_puts(o, L_("\nERROR: bash 沙箱包装器被信号终止"));
				ob_num(o, L_("（exit="), rr.exit_code,
				       L_("）；输出可能不完整。"));
				rc = -1;
				break;
			case SB_ST_UNKNOWN:
			default:
				/* 旧包装器 / sudo 关 fd / 写失败 / 截断 / 伪造：
				 * 来源未定——原样保留输出。旧包装器的 1/2 曾
				 * 一律是沙箱面故障（S1 红线：不得当成功），
				 * 保守沿用错误语义并标「来源未定」；其余退出码
				 * 仍是命令结果（[exit=N] 形态不变）。 */
				occ_ob_puts(o, rr.out ? rr.out : "");
				if (rr.exit_code == 1 || rr.exit_code == 2) {
					occ_ob_puts(o, L_("\nERROR: bash 沙箱执行失败（来源未定，aik-sandbox"));
					ob_num(o, " exit=", rr.exit_code,
					       L_("）：无法区分组装失败与命令非零退出"));
					rc = -1;
				} else {
					ob_num(o, "\n[exit=", rr.exit_code,
					       L_("]（来源未定）"));
				}
				break;
			}
		}
		sb_run_free(&rr);
	}

	/* 5) destroy（尽力；失败不改变工具结果，只进 stderr） */
	{
		int i = sb_prefix(argv);
		sb_run dr;

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"destroy";
		argv[i++] = (char *)zone;
		argv[i] = NULL;
		if (!sb_run_capture(argv, 10000, &dr) && dr.exit_code != 0)
			fprintf(stderr, "occ-bash: sandbox destroy %s: "
				"exit=%d\n", zone, dr.exit_code);
		sb_run_free(&dr);
	}
	return rc;
}

/* ---- PL-1 B1：控制台 /~ 大输出执行面 ----
 *
 * 与 occ_sandbox_bash 同管线（同探测/同红线/同 create→run→destroy），
 * 但结果不喂 8KB occ_obuf，而是把 sb_run 的 1MB 采集缓冲所有权交回
 * 调用方；并保留 AIF-09 phase/exit/timed_out 供终端块分类。旧入口
 * 原样保留（工具面 8KB 语义零变化）。 */
void occ_sandbox_exec_free(occ_sandbox_exec *res)
{
	if (!res)
		return;
	free(res->out);
	memset(res, 0, sizeof(*res));
	res->exit_code = -1;
}

/* 控制台命令退出哨兵：包命令的外层 sh 在命令组后打印随机区号哨兵行，
 * 即使 aik-sandbox 状态通道不可用（旧包装器 / sudo 关 fd）也能把
 * 「命令自己非零」与「组装/沙箱失败」分开。zone 每调用随机；命中后
 * 从输出中剥除哨兵（含前面补的一个换行）。
 * 返回 1=命中（rc/cut 出参）。 */
static int sb_console_sentinel(char *out, size_t len, const char *marker,
			       int *rc, size_t *cut)
{
	size_t mlen = strlen(marker);
	size_t best = 0;
	int best_rc = -1;
	size_t i;

	for (i = 0; i + mlen + 4 <= len; i++) {
		int v = 0;
		size_t j;

		if (memcmp(out + i, marker, mlen) != 0)
			continue;
		if (i == 0 || out[i - 1] != '\n')
			continue;
		j = i + mlen;
		if (strncmp(out + j, " rc=", 4) != 0)
			continue;
		j += 4;
		if (out[j] < '0' || out[j] > '9')
			continue;
		for (; j < len && out[j] >= '0' && out[j] <= '9'; j++) {
			v = v * 10 + (out[j] - '0');
			if (v > 999)
				break;
		}
		if (v > 999 || j >= len || out[j] != '\n')
			continue;
		best = i;
		best_rc = v;
	}
	if (best_rc < 0)
		return 0;
	/* 剥除 [best-1, 行尾换行+1)；保留命令输出原始末尾字节 */
	{
		size_t end = best + mlen;
		size_t tail;

		while (end < len && out[end] != '\n')
			end++;
		if (end < len)
			end++;			/* 吞哨兵行尾换行 */
		tail = len - end;
		memmove(out + best - 1, out + end, tail + 1);
		len = (best - 1) + tail;
		out[len] = '\0';
	}
	*rc = best_rc;
	*cut = len;
	return 1;
}

/* C1（2026-11-30）：剥除任何含 marker 的行。哨兵行有多种形态（状态
 * 通道关闭/旧包装器/输出截断），沙箱失败回显的 argv 里也带 shcmd——
 * 其中含 marker。marker 带每调用随机 zone，正常输出不会撞；首尾无
 * 换行的片段也整段删，循环到不再出现。返回新长度（就地压缩）。 */
static size_t sb_scrub_marker(char *buf, size_t len, const char *marker)
{
	size_t mlen = strlen(marker);

	if (!buf || mlen == 0)
		return len;
	for (;;) {
		char *hit = memmem(buf, len, marker, mlen);
		size_t s, e;

		if (!hit)
			break;
		s = (size_t)(hit - buf);
		e = s + mlen;
		while (s > 0 && buf[s - 1] != '\n')
			s--;		/* 行首（无换行=缓冲首片段） */
		while (e < len && buf[e] != '\n')
			e++;
		if (e < len)
			e++;		/* 吞哨兵/回显行尾换行 */
		memmove(buf + s, buf + e, len - e);
		len -= e - s;
		buf[len] = '\0';
	}
	return len;
}

int occ_sandbox_bash_ex(const occ_tool_ctx *ctx, const char *command,
			const char *workdir_arg, long long timeout_ms,
			occ_sandbox_exec *res)
{
	char workdir[4096];
	char zone[32];
	char marker[64];
	char shcmd[16384];
	char qdir[4200];
	char statbuf[SB_STATUS_MAX];
	char *argv[16];
	sb_run rr;
	const char *bin = sb_bin();
	struct stat st;
	unsigned char rnd[4];
	long long cap_ms;
	int statusfd;
	int rc = 0;

	if (!ctx || !command || !res)
		return -1;
	memset(res, 0, sizeof(*res));
	res->exit_code = -1;
	/* 早退=运行前失败（探针/组装/create/workdir）：phase 缺省 setup，
	 * 状态通道解析前清 NULL（来源未定语义不被早退占位污染）。 */
	res->phase = "setup";
	cap_ms = ctx->timeout_ms > 0 ? ctx->timeout_ms :
		 OCC_TOOL_TIMEOUT_DEF_MS;
	/* 状态通道能力（一次探测缓存）：用于区分「旧包装器来源未定」与
	 * 「新包装器在 sudo 关 fd 后端来源未定（退出码仍是命令结果）」。 */
	statusfd = sb_supports_statusfd();
	if (timeout_ms <= 0 || timeout_ms > cap_ms)
		timeout_ms = cap_ms;

	/* 0) 可用性门（红线：不可用即拒，绝不裸跑） */
	if (access(bin, X_OK)) {
		snprintf(res->err, sizeof(res->err),
			 L_("aik-sandbox 不存在或不可执行（%.300s）；/~ 拒绝执行（不降级裸跑）"),
			 bin);
		res->rc = -1;
		return 0;
	}
	if (!sb_supports_rwpath()) {
		snprintf(res->err, sizeof(res->err), "%s",
			 L_("aik-sandbox 版本过旧（不识别 --rw-path）；/~ 拒绝执行（不降级裸跑）"));
		res->rc = -1;
		return 0;
	}
	if (geteuid() != 0) {
		char sbase[PATH_MAX];

		if (!sb_supports_userns()) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("aik-sandbox 不支持 --userns（非 root 无特权沙箱需要）；/~ 拒绝执行（不降级裸跑）"));
			res->rc = -1;
			return 0;
		}
		if (sb_private_base(sbase, sizeof(sbase)) ||
		    setenv("AIKERNEL_SANDBOX_BASE", sbase, 1)) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("无法确定非 root 私有沙盒基目录；/~ 拒绝执行（不降级裸跑）"));
			res->rc = -1;
			return 0;
		}
	}

	/* 1) workdir 解析（口径同 occ_sandbox_bash） */
	if (workdir_arg && workdir_arg[0]) {
		char trial[4300];

		if (workdir_arg[0] == '/') {
			snprintf(trial, sizeof(trial), "%s", workdir_arg);
		} else {
			char cwd[4096];

			if (!getcwd(cwd, sizeof(cwd))) {
				snprintf(res->err, sizeof(res->err), "%s",
					 L_("无法确定当前目录"));
				res->rc = -1;
				return 0;
			}
			if (strlen(cwd) + strlen(workdir_arg) + 2 >
			    sizeof(trial)) {
				snprintf(res->err, sizeof(res->err), "%s",
					 L_("workdir 路径过长"));
				res->rc = -1;
				return 0;
			}
			snprintf(trial, sizeof(trial), "%s/%s", cwd,
				 workdir_arg);
		}
		if (!realpath(trial, workdir) ||
		    stat(workdir, &st) || !S_ISDIR(st.st_mode)) {
			snprintf(res->err, sizeof(res->err),
				 L_("workdir 不存在或不是目录：%.300s"),
				 workdir_arg);
			res->rc = -1;
			return 0;
		}
	} else {
		if (ctx->workdir && ctx->workdir[0]) {
			snprintf(workdir, sizeof(workdir), "%s",
				 ctx->workdir);
			/* 会话工作目录按内核解析的样子归一（相对折到进程
			 * 工作目录、存在的链接分量折掉）——受保护判定与
			 * --rw-path 挂载吃的就是这个；归一不出来（目录不存
			 * 在等）留给上面的 stat 按现状处理。 */
			{
				char norm[PATH_MAX];

				if (occ_resolve_path(".", workdir, norm,
						     sizeof(norm)) == 0)
					snprintf(workdir, sizeof(workdir),
						 "%s", norm);
			}
		} else if (!getcwd(workdir, sizeof(workdir))) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("无法确定工作目录"));
			res->rc = -1;
			return 0;
		}
		if (stat(workdir, &st) || !S_ISDIR(st.st_mode)) {
			if (geteuid() == 0) {
				snprintf(res->err, sizeof(res->err),
					 L_("工作目录不可访问：%.300s"), workdir);
				res->rc = -1;
				return 0;
			}
			/* 非 root：交给两级私有回退 */
		}
	}

	/* 1b) CON-02(d)：非 root 工作区两级回退（同旧入口；显式 workdir
	 * 指进受保护树=-2：与写工具门前同一句拒绝文案 + 一行 DENY/
	 * protected 审计；都不可用=诚实拒绝） */
	if (geteuid() != 0) {
		int swd = sb_nonroot_workdir(ctx, workdir_arg, workdir,
					     sizeof(workdir));

		if (swd == -2) {
			occ_obuf ob;

			memset(&ob, 0, sizeof(ob));
			occ_audit_deny_protected(OCC_T_BASH, NULL);
			occ_write_target_refusal(&ob, workdir);
			snprintf(res->err, sizeof(res->err), "%.450s",
				 ob.buf);
			res->rc = -1;
			return 0;
		}
		if (swd) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("非 root 工作区不可用（需属主=调用者的可写目录，或 /var/ai/work/<user> / 数据目录（XDG_DATA_HOME 或 ~/.local/share）下的 aikernel/work 可写）；/~ 拒绝执行（不降级裸跑）"));
			res->rc = -1;
			return 0;
		}
	}

	/* 2) 区名（一调用一区） */
	{
		int fd = open("/dev/urandom", O_RDONLY);

		if (fd >= 0) {
			if (read(fd, rnd, sizeof(rnd)) !=
			    (ssize_t)sizeof(rnd))
				memset(rnd, 0, sizeof(rnd));
			close(fd);
		} else {
			memset(rnd, 0, sizeof(rnd));
		}
		snprintf(zone, sizeof(zone), "occ%02x%02x%02x%02x",
			 rnd[0], rnd[1], rnd[2], rnd[3]);
	}
	snprintf(marker, sizeof(marker), "AIK-CONSOLE-EXIT-%s", zone);

	/* 3) create */
	{
		int i = sb_prefix(argv);

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"create";
		argv[i++] = (char *)zone;
		if (geteuid() != 0)
			argv[i++] = (char *)"--no-cgroup";
		argv[i] = NULL;
		if (sb_run_capture(argv, 15000, &rr)) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("无法启动 aik-sandbox create；/~ 拒绝执行（不降级裸跑）"));
			res->rc = -1;
			return 0;
		}
		if (rr.exit_code != 0) {
			snprintf(res->err, sizeof(res->err),
				 L_("aik-sandbox create 失败（exit=%d）：%.200s"),
				 rr.exit_code, rr.out ? rr.out : "");
			sb_run_free(&rr);
			res->rc = -1;
			return 0;
		}
		sb_run_free(&rr);
	}

	/* 4) run --rw-path <workdir> [--status-fd 3] -- /bin/sh -c "cd … && command" */
	sh_quote(workdir, qdir, sizeof(qdir));
	if (strlen(command) + strlen(qdir) + 128 > sizeof(shcmd)) {
		snprintf(res->err, sizeof(res->err),
			 L_("命令过长（上限 %zu 字节）"),
			 sizeof(shcmd) - strlen(qdir) - 128);
		/* 已创建的区尽力回收 */
		{
			int i = sb_prefix(argv);
			sb_run dr;

			argv[i++] = (char *)bin;
			argv[i++] = (char *)"destroy";
			argv[i++] = (char *)zone;
			argv[i] = NULL;
			if (!sb_run_capture(argv, 10000, &dr) &&
			    dr.exit_code != 0)
				fprintf(stderr,
					"occ-bash: sandbox destroy %s: exit=%d\n",
					zone, dr.exit_code);
			sb_run_free(&dr);
		}
		res->rc = -1;
		return 0;
	}
	/* 命令放子 shell（exit/set -e 不外溢），紧跟随机区号退出哨兵：
	 * 旧包装器/ sudo 关 fd 时仍能拿到命令真实退出码。 */
	snprintf(shcmd, sizeof(shcmd),
		 "cd %s && ( %s ) < /dev/null ; __aik_rc=$? ; printf '\\n%s rc=%%d\\n' \"$__aik_rc\"",
		 qdir, command, marker);
	{
		int i = sb_prefix(argv);

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"run";
		argv[i++] = (char *)zone;
		if (geteuid() != 0) {
			argv[i++] = (char *)"--userns";
			argv[i++] = (char *)"--no-cgroup";
		}
		argv[i++] = (char *)"--rw-path";
		argv[i++] = (char *)workdir;
		if (statusfd) {
			argv[i++] = (char *)"--status-fd";
			argv[i++] = (char *)"3";
		}
		argv[i++] = (char *)"--";
		argv[i++] = (char *)"/bin/sh";
		argv[i++] = (char *)"-c";
		argv[i++] = (char *)shcmd;
		argv[i] = NULL;
		if (sb_run_capture_ex(argv, timeout_ms, &rr, statusfd,
				      statbuf, sizeof(statbuf))) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("无法启动 aik-sandbox run；/~ 拒绝执行（不降级裸跑）"));
			res->rc = -1;
		}
	}

	/* 5) 结果分类（AIF-09 相位语义；口径同旧入口） */
	{
		int sent_rc = 0;
		size_t sent_cut = 0;
		int have_sent = 0;

		if (!rr.timed_out && rr.out)
			have_sent = sb_console_sentinel(rr.out, rr.len,
							marker, &sent_rc,
							&sent_cut);
		if (have_sent)
			rr.len = sent_cut;	/* 哨兵已从输出剥除 */
		/* C1：任何残留 marker（非规范哨兵形态/失败回显的 argv 命令
		 * 串）整行剥除——只动输出字节，不改分类字段。 */
		if (rr.out)
			rr.len = sb_scrub_marker(rr.out, rr.len, marker);
	if (res->rc == 0) {
		if (rr.spawn_fail) {
			snprintf(res->err, sizeof(res->err), "%s",
				 L_("aik-sandbox run 启动失败"));
			res->rc = -1;
		} else if (rr.timed_out) {
			res->timed_out = 1;
			res->exit_code = rr.exit_code;
			res->phase = "timeout";
			snprintf(res->err, sizeof(res->err),
				 L_("命令超时（上限 %lldms），已 SIGKILL 全进程组"),
				 timeout_ms);
			res->rc = -1;
		} else if (have_sent) {
			/* 哨兵=外层 sh 跑到命令组之后：退出码就是命令结果
			 * （旧包装器/ sudo 关 fd 也能分类；1/2 不误判）。 */
			res->exit_code = sent_rc;
			res->phase = "child";
		} else {
			struct sb_st st;

			res->phase = NULL;	/* 状态文本说话；无效=来源未定 */
			sb_status_parse(statbuf, rr.exit_code, &st);
			res->phase = st.phase;
			switch (st.kind) {
			case SB_ST_CHILD:
				res->exit_code = rr.exit_code;
				break;
			case SB_ST_SANDBOX:
				snprintf(res->err, sizeof(res->err),
					 L_("沙箱执行失败（阶段 %s，aik-sandbox exit=%d）：%.240s"),
					 st.phase, rr.exit_code,
					 rr.out ? rr.out : "");
				res->rc = -1;
				break;
			case SB_ST_TIMEOUT:
				res->timed_out = 1;
				res->exit_code = rr.exit_code;
				snprintf(res->err, sizeof(res->err),
					 L_("命令超时（沙箱阶段 timeout，exit=%d），已回收沙盒"),
					 rr.exit_code);
				res->rc = -1;
				break;
			case SB_ST_SIGNAL:
				res->exit_code = rr.exit_code;
				snprintf(res->err, sizeof(res->err),
					 L_("沙箱包装器被信号终止（exit=%d）；输出可能不完整"),
					 rr.exit_code);
				res->rc = -1;
				break;
			case SB_ST_UNKNOWN:
			default:
				/* 状态通道已知支持但一字节未到 = sudo 关 fd（非 root
				 * 组装面）——包装器已跑完，退出码就是命令结果；1/2
				 * 也按命令非零呈现（/~ 人类命令常见 exit 1）。
				 * 旧包装器（无 status-fd）或坏状态文本：沿用旧入口
				 * 红线——1/2 保守判沙箱面失败。 */
				res->exit_code = rr.exit_code;
				if ((rr.exit_code == 1 || rr.exit_code == 2) &&
				    !(statusfd && statbuf[0] == '\0')) {
					snprintf(res->err, sizeof(res->err),
						 L_("沙箱执行失败（来源未定，aik-sandbox exit=%d）：无法区分组装失败与命令非零退出"),
						 rr.exit_code);
					res->rc = -1;
				}
				break;
			}
		}
	}
	}

	/* 输出所有权移交（不完整/失败也交回：调用方可如实展示） */
	res->out = rr.out;
	res->out_len = rr.len;
	rr.out = NULL;
	sb_run_free(&rr);

	/* C2：错误回显（沙箱失败面可能带出 argv/命令串）不得残留 marker */
	res->err[sb_scrub_marker(res->err, strlen(res->err), marker)] = '\0';

	/* 6) destroy（尽力；失败不改变结果，只进 stderr） */
	{
		int i = sb_prefix(argv);
		sb_run dr;

		argv[i++] = (char *)bin;
		argv[i++] = (char *)"destroy";
		argv[i++] = (char *)zone;
		argv[i] = NULL;
		if (!sb_run_capture(argv, 10000, &dr) && dr.exit_code != 0)
			fprintf(stderr, "occ-bash: sandbox destroy %s: "
				"exit=%d\n", zone, dr.exit_code);
		sb_run_free(&dr);
	}
	return rc;
}
