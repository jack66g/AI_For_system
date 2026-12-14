/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tests/test_aik_automount.c - AM-1 单元测试（设计稿 §5.1 清单逐条 +
 * x1r2 修复轮 R1–R9 的回归用例）
 *
 * 风格照 tests/desktop/native/test_file_browser.c（OK 断言 + 临时目录）；
 * 打桩先例：user/services/event-stream 的 TEST ONLY hooks。
 *
 * 被测面 = 同目录 aik-automount.c（-DAM_UNIT_TEST 同 TU 直链）。设计稿
 * §5.1 点名的 mount/umount2/mkdir/lstat/stat/flock 连同 rmdir/unlink/
 * open_dir/fstatat/unlinkat/close/getuid/geteuid 全部经 struct am_syscalls
 * 注入：生产默认 = libc；这里换「可断言/可伪造」的桩（stat 可伪造块设备
 * 节点 rdev——单测普通用户做不了真 mknod）。读小文件直接用生产读函数
 * （am_libc_syscalls.read_file），不另抄一份。
 *
 * 内核模型（x1r2 R1）：单测不真挂载，但「忙」的语义必须与内核一致——
 * 严格 umount2(路径, 0) 的忙判定看的是本进程真实的 fd 表：只要还有一个
 * 描述符开在挂载点或其下，就 EBUSY。所以这里跟踪的不是「桩被调了几次」
 * 而是「进程实际打开了什么」：注入面的 open_dir/close 桩登记/注销，另加
 * 链接期 --wrap=open/--wrap=open64/--wrap=close 兜住绕过注入面的直接
 * open()/close()（x1 的旧代码就是直接 open 挂载点——对着它跑，本文件
 * 的 R1 用例即红）。挂载表 kern_mount/kern_unmount 是测试里的「挂载
 * 命名空间」，mountinfo 夹具文件由它生成；路径上是挂载点时 fstatat 桩
 * 回被挂文件系统自己的根（内核事实：卸载前后两次 fstatat 取到的不是
 * 同一个 inode，所以身份基准只能取 mount 时记进 .rec 的那个）。
 *
 * 不做真挂载（真挂载走 VM 验收脚本 vm-accept.sh）。
 * 子命令的每次调用都经 t_mount/t_eject 包装断言「结果码在码表内且与
 * 退出码相符」，全量跑完断言全码覆盖（语言口径：码是给调用方的契约）。
 * 夹具根取 $TMPDIR（缺省 /tmp）；跑完不留任何东西（R8，收尾有断言）。
 * 用法：test_aik_automount [组名...]；不带参数 = 全部组。
 */
#define _GNU_SOURCE		/* mkdtemp/O_CLOEXEC/flock 声明 */
#include "aik_automount.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


/* 树里真正的出厂配置（上机返工二版 D1）：Makefile 用 -DAM_FACTORY_CONF 给
 * 绝对路径；没给时按 make test 的工作目录（user/services/automount）取相对
 * 路径。文件不在 = 用例直接失败，不悄悄跳过。 */
#ifndef AM_FACTORY_CONF
#define AM_FACTORY_CONF "../../../factory/etc/aikernel/automount.conf"
#endif
/* =========================================================================
 * OK 宏（file_browser 测试风格：断言失败逐条打印，尾部汇总定退出码）
 * ========================================================================= */
static int ok_count, ok_fail;

#define OK(cond)							\
	do {								\
		ok_count++;						\
		if (!(cond)) {						\
			ok_fail++;					\
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,	\
			       #cond);					\
		}							\
	} while (0)

/* =========================================================================
 * 结果码（x1r2 语言口径）：对调用方的唯一输出面
 *
 * 子命令的调用一律经 t_mount/t_eject 两个包装：每次调用都断言「码在码表
 * 内」且「码对应的退出码 == 实际退出码」——码是契约，退出码也是，二者
 * 必须永远对得上。全量跑完在 main 里断言码表里每一项都被走到过（没有
 * 一个码是写了却到不了的）。每个调用点后面还有明写的 CODE_IS("…")
 * 断言具体是哪个码（退 1 的缘故很多，只有码分得开）。
 * ========================================================================= */
#define X(nm, ex, desc) { #nm, (ex), 0 },
static struct {
	const char *code;
	int ex;
	int hits;
} g_codes[] = {
	AM_RESULT_CODES_EJECT(X)
	AM_RESULT_CODES_MOUNT_ONLY(X)
};
#undef X
#define N_CODES ((int)(sizeof(g_codes) / sizeof(g_codes[0])))
/* 只在竞态窗口里才可能出现的码：挂载点名解决与 lstat 之间有人抢建了同名
 * 文件。单测是单线程的，摆不出这个窗口；它们必须「在表里、且确实没被
 * 走到」——哪天有人给这条路径加了可测的入口，test_codes_contract 会
 * 提醒他把码挪出清单。 */
static const char *const code_race_only[] = { "E_DEST_NOT_DIR" };

static int code_check(int rc, const char *who, const char *arg, int line)
{
	int idx = -1, i;

	for (i = 0; i < N_CODES; i++)
		if (strcmp(g_codes[i].code, am_result_get()) == 0)
			idx = i;
	OK(idx >= 0);			/* 码在码表内 */
	if (idx >= 0) {
		OK(g_codes[idx].ex == rc);	/* 码与退出码相符 */
		g_codes[idx].hits++;
	}
#ifdef AM_TEST_CODESITE
	printf("CODESITE %d %s %d %s\n", line, who, rc,
	       idx >= 0 ? am_result_get() : "?");
#else
	(void)line;
	(void)who;
#endif
	(void)arg;
	return rc;
}

#define t_mount(c, dev) code_check(am_cmd_mount((c), (dev)), "mount", (dev), __LINE__)
#define t_eject(c, name) code_check(am_cmd_eject((c), (name)), "eject", (name), __LINE__)
#define t_check(c, path) code_check(am_cmd_check_conf((c), (path)), "check-conf", (path), __LINE__)
#define t_watch(c, dev) code_check(am_cmd_watch((c), (dev)), "watch", (dev), __LINE__)
#define t_clean(c, dev) code_check(am_cmd_clean((c), (dev)), "clean", (dev), __LINE__)
/* 紧跟在一个调用之后：这一回必须就是这个码 */
#define CODE_IS(c) OK(strcmp(am_result_get(), (c)) == 0)

/* =========================================================================
 * 记录器与旋钮
 * ========================================================================= */
struct am_log {
	int n_mount, n_umount, n_mkdir, n_rmdir, n_unlink, n_flock;
	int n_open_dir, n_fstatat, n_unlinkat, n_close;
	int n_ebusy;		/* 内核模型给出 EBUSY 的次数 */
	int self_fds_at_umount;	/* 最后一次 umount2 时本进程开在挂载点
				   * （或其下）的描述符数 */
	char last_mount_src[256];
	char last_mount_tgt[4096];
	char last_mount_fs[32];
	unsigned long last_mount_flags;
	char last_mount_data[256];
	int last_mount_data_null;    /* mount 桩收到的是 NULL 而不是串（ext*） */
	char last_umount_tgt[4096];
	int last_umount_flags;
	char last_open_dir[4096];
	char last_unlinkat[AM_NAME_MAX];
	char watch_path[4096];	/* 非空 = 盯住这个路径 */
	int watch_opens;	/* 被直接 open 过的次数（含其下路径） */
	/* ---- 上机返工三版 ---- */
	int n_chdir;		/* am_chdir_root 经注入面走的次数 */
	char last_chdir[128];	/* 最后一次 chdir 的路径（应为 "/"） */
	unsigned long long slept_ms;	/* sleep_ms 桩收到的总毫秒（不真睡） */
	/* ---- 旋钮 ---- */
	int mount_rc;		/* mount 桩强制返回值（0=成功并入挂载表） */
	int umount_force;	/* 非 0 = umount2 按下面两项强制返回 */
	int umount_rc;
	int umount_errno;
	int foreign_busy;	/* 「别的进程开着盘里的文件」 */
	int inject_self_fd;	/* 模型自检：代被测进程在挂载点上开一个 fd */
	int detach_is_strict;	/* 把 MNT_DETACH 也按严格口径判忙 */
	int swap_on_umount;	/* 卸载成功的瞬间把挂载点目录换掉（竞态注入） */
	int probe_rc;		/* 席位探测桩：0=找到 / -1=未找到 */
	unsigned int probe_uid, probe_gid;
	uid_t fake_uid, fake_euid;
	int fake_own_root;	/* lstat 桩把 media 夹具下的属主报成 root（开机收口用） */
	/* ---- 光驱解锁 / 所有权标记 / 开机收口 ---- */
	int n_create_file, n_unlock, n_list_dir;
	int unlock_force;	/* 非 0 = dev_unlock 桩按 unlock_force_rc 强制 */
	int unlock_force_rc;
	int list_dir_force;	/* 非 0 = list_dir 桩按打不开处理 */
	int rmdir_force;	/* 非 0 = rmdir 桩按 rmdir_errno 强制失败 */
	int rmdir_errno;
	int rmdir_force_swap;	/* 失败注入的同时把目录换成新 inode 的同名目录 */
	int unlinkat_force;	/* 非 0 = AT_REMOVEDIR 的 unlinkat 按下值强制失败 */
	int unlinkat_errno;
	int unlinkat_force_swap; /* 失败注入的同时把目录换成新 inode 的同名目录 */
	char last_unlock_node[4096];
	char last_create_file[4096];
	int seq;		/* 桩调用的事件序（谁先谁后） */
	int seq_mount, seq_umount, seq_create, seq_unlock;
};

static struct am_log g_log;

static void log_reset(void)
{
	memset(&g_log, 0, sizeof(g_log));
	/* 默认：有席位（uid 1000 = as_seat 的席位用户；上机返工三版：无席位
	 * 就不挂，绝大多数用例要挂载成功，所以默认探测命中席位） */
	g_log.probe_rc = 0;
	g_log.probe_uid = 1000;
	g_log.probe_gid = 1000;
	g_log.umount_errno = EPERM;
	/* 开机收口的「属主 root」判据与解锁/列目录的强制旋钮默认都关 */
}

static void as_root(void)
{
	g_log.fake_uid = 0;
	g_log.fake_euid = 0;
}

static void as_seat(void)
{
	g_log.fake_uid = 1000;		/* setuid 形态：真实 uid 1000、有效 uid 0 */
	g_log.fake_euid = 0;
}

/* =========================================================================
 * 夹具路径与上下文
 * ========================================================================= */
static char g_tmp[256];		/* $TMPDIR/am-unit-XXXXXX（≤216 字节） */
static char g_reg[256];
static char g_media[256];
static struct am_ctx g_c;
static char g_conf[320], g_udev[320], g_sysblk[320], g_devdir[320];
static char g_mnt[320], g_ledger[320];
static char g_proc[320], g_edition[320];	/* 席位探测夹具（三版） */

/* =========================================================================
 * 内核模型 ①：本进程的 fd 表
 * ========================================================================= */
struct kfd {
	int fd;
	char path[4096];
};

static struct kfd g_kfd[96];
static int g_kfd_n;

static int kern_under(const char *path, const char *root)
{
	size_t n = strlen(root);

	return strncmp(path, root, n) == 0 &&
	       (path[n] == '\0' || path[n] == '/');
}

static void kern_track(int fd, const char *path)
{
	if (fd < 0 || !path)
		return;
	if (g_log.watch_path[0] && kern_under(path, g_log.watch_path))
		g_log.watch_opens++;
	for (int i = 0; i < g_kfd_n; i++) {
		if (g_kfd[i].fd == fd) {
			/* 同号重开：旧的那条必然已被别的途径关掉 */
			snprintf(g_kfd[i].path, sizeof(g_kfd[i].path), "%.4095s",
				 path);
			return;
		}
	}
	if (g_kfd_n >= (int)(sizeof(g_kfd) / sizeof(g_kfd[0]))) {
		OK(!"kern fd table overflow");
		return;
	}
	g_kfd[g_kfd_n].fd = fd;
	snprintf(g_kfd[g_kfd_n].path, sizeof(g_kfd[g_kfd_n].path),
		 "%.4095s", path);
	g_kfd_n++;
}

static void kern_untrack(int fd)
{
	for (int i = 0; i < g_kfd_n; i++) {
		if (g_kfd[i].fd == fd) {
			memmove(&g_kfd[i], &g_kfd[i + 1],
				(size_t)(g_kfd_n - i - 1) * sizeof(g_kfd[0]));
			g_kfd_n--;
			return;
		}
	}
}

/* 开在 root（或其下）上的描述符数 */
static int kern_count_open_on(const char *root)
{
	int c = 0;

	for (int i = 0; i < g_kfd_n; i++)
		if (kern_under(g_kfd[i].path, root))
			c++;
	return c;
}

/* dirfd + 单层名字 → 绝对路径（dir 可回填目录自身的路径）；0=ok */
static int kern_join(char *full, size_t cap, char *dir, size_t dcap,
		     int dirfd, const char *name)
{
	char link[64], rp[4096];
	const char *base = NULL;
	ssize_t r;

	for (int i = 0; i < g_kfd_n; i++) {
		if (g_kfd[i].fd == dirfd) {
			base = g_kfd[i].path;
			break;
		}
	}
	if (!base) {
		snprintf(link, sizeof(link), "/proc/self/fd/%d", dirfd);
		r = readlink(link, rp, sizeof(rp) - 1);
		if (r <= 0)
			return -1;
		rp[r] = '\0';
		base = rp;
	}
	if (dir)
		snprintf(dir, dcap, "%.4095s", base);
	if (snprintf(full, cap, "%.4000s/%.63s", base, name) >=
	    (int)cap)
		return -1;
	return 0;
}

/* 链接期包装（Makefile 的 -Wl,--wrap=...）：被测代码里绕过注入面的
 * 直接 open()/close() 也进 fd 表。__real_* 即原符号。 */
extern int __real_open(const char *path, int flags, ...);
extern int __real_open64(const char *path, int flags, ...);
extern int __real_close(int fd);

static int wrap_open_common(const char *path, int flags, va_list ap,
			    int (*realfn)(const char *, int, ...))
{
	mode_t mode = 0;
	int fd;

	if (flags & (O_CREAT | O_TMPFILE))
		mode = va_arg(ap, mode_t);
	fd = realfn(path, flags, mode);
	if (fd >= 0)
		kern_track(fd, path);
	return fd;
}

int __wrap_open(const char *path, int flags, ...)
{
	va_list ap;
	int fd;

	va_start(ap, flags);
	fd = wrap_open_common(path, flags, ap, __real_open);
	va_end(ap);
	return fd;
}

int __wrap_open64(const char *path, int flags, ...)
{
	va_list ap;
	int fd;

	va_start(ap, flags);
	fd = wrap_open_common(path, flags, ap, __real_open64);
	va_end(ap);
	return fd;
}

int __wrap_close(int fd)
{
	kern_untrack(fd);
	return __real_close(fd);
}

/* =========================================================================
 * 内核模型 ②：挂载表（测试里的挂载命名空间；mountinfo 夹具由它生成）
 * ========================================================================= */
struct kmount {
	char target[4096];
	char majmin[32];
	int live;
};

static struct kmount g_km[24];
static int g_km_n;

static void kern_write_mountinfo(void)
{
	char line[4200];
	FILE *f = fopen(g_c.mntinfo, "w");

	OK(f != NULL);
	if (!f)
		return;
	fputs("1 0 8:2 / / rw,relatime - ext4 /dev/sda2 rw\n", f);
	for (int i = 0; i < g_km_n; i++) {
		if (!g_km[i].live)
			continue;
		snprintf(line, sizeof(line),
			 "%d 0 %.31s / %.4000s rw,nosuid,nodev,noexec - vfat "
			 "/dev/x rw\n", i + 2, g_km[i].majmin, g_km[i].target);
		fputs(line, f);
	}
	OK(fclose(f) == 0);
}

/* 最上层那条（同路径叠挂时后挂的在上）；0=找到并回填 maj:min */
static int kern_top(const char *target, char majmin[32])
{
	for (int i = g_km_n - 1; i >= 0; i--) {
		if (g_km[i].live && strcmp(g_km[i].target, target) == 0) {
			if (majmin)
				snprintf(majmin, 32, "%.31s", g_km[i].majmin);
			return 0;
		}
	}
	return -1;
}

static void kern_mount(const char *target, const char *majmin)
{
	OK(g_km_n < (int)(sizeof(g_km) / sizeof(g_km[0])));
	if (g_km_n >= (int)(sizeof(g_km) / sizeof(g_km[0])))
		return;
	snprintf(g_km[g_km_n].target, sizeof(g_km[g_km_n].target),
		 "%.4095s", target);
	snprintf(g_km[g_km_n].majmin, sizeof(g_km[g_km_n].majmin),
		 "%.31s", majmin);
	g_km[g_km_n].live = 1;
	g_km_n++;
	kern_write_mountinfo();
}

static int kern_unmount(const char *target)
{
	for (int i = g_km_n - 1; i >= 0; i--) {
		if (g_km[i].live && strcmp(g_km[i].target, target) == 0) {
			g_km[i].live = 0;
			kern_write_mountinfo();
			return 0;
		}
	}
	return -1;
}

/* =========================================================================
 * 桩：记录 + 转发/伪造
 * ========================================================================= */
/* 伪造 /dev 块设备节点（mknod 需 root；桩按表回 st_rdev） */
struct fake_node {
	char path[4096];
	dev_t rdev;
	int on;
};

static struct fake_node g_nodes[8];
static int g_nodes_n;

static void fake_node_reset(void)
{
	g_nodes_n = 0;
}

static void fake_node_add(const char *path, unsigned int maj, unsigned int min)
{
	for (int i = 0; i < g_nodes_n; i++) {
		if (strcmp(g_nodes[i].path, path) == 0) {
			/* 同一台设备重新插入：复活原条目（不新增） */
			g_nodes[i].rdev = makedev(maj, min);
			g_nodes[i].on = 1;
			return;
		}
	}
	OK(g_nodes_n < 8);
	if (g_nodes_n >= 8)
		return;
	snprintf(g_nodes[g_nodes_n].path, sizeof(g_nodes[g_nodes_n].path),
		 "%.4095s", path);
	g_nodes[g_nodes_n].rdev = makedev(maj, min);
	g_nodes[g_nodes_n].on = 1;
	g_nodes_n++;
}

static void fake_node_off(const char *path)
{
	for (int i = 0; i < g_nodes_n; i++)
		if (strcmp(g_nodes[i].path, path) == 0)
			g_nodes[i].on = 0;
}

static int log_mount(const char *src, const char *tgt, const char *fs,
		     unsigned long flags, const void *data)
{
	char mm[32] = "";

	g_log.n_mount++;
	g_log.seq_mount = ++g_log.seq;
	snprintf(g_log.last_mount_src, sizeof(g_log.last_mount_src),
		 "%.255s", src);
	snprintf(g_log.last_mount_tgt, sizeof(g_log.last_mount_tgt),
		 "%.4095s", tgt);
	snprintf(g_log.last_mount_fs, sizeof(g_log.last_mount_fs), "%.31s", fs);
	g_log.last_mount_flags = flags;
	snprintf(g_log.last_mount_data, sizeof(g_log.last_mount_data), "%.255s",
		 data ? (const char *)data : "");
	g_log.last_mount_data_null = (data == NULL);
	if (g_log.mount_rc != 0)
		return g_log.mount_rc;
	/* mount(2) 成功 = 设备从此挂在该路径 */
	for (int i = 0; i < g_nodes_n; i++) {
		if (g_nodes[i].on && strcmp(g_nodes[i].path, src) == 0) {
			snprintf(mm, sizeof(mm), "%u:%u",
				 (unsigned int)major(g_nodes[i].rdev),
				 (unsigned int)minor(g_nodes[i].rdev));
			break;
		}
	}
	OK(mm[0] != '\0');		/* 源必须是夹具里的设备节点 */
	kern_mount(tgt, mm);
	return 0;
}

/*
 * umount2 桩 = 内核口径：
 *   1. 不是挂载点 → EINVAL；
 *   2. 严格卸载（flags==0）时，本进程还有描述符开在挂载点（或其下）、
 *      或测试注入了「别的进程开着文件」→ EBUSY；MNT_DETACH 不受此限
 *      （除非测试把 detach_is_strict 打开，用来验证卸载链不自绊）；
 *   3. 成功 → 从挂载表摘掉。
 */
static int log_umount2(const char *tgt, int flags)
{
	int strict = (flags == 0) || g_log.detach_is_strict;
	int held = -1;
	char mm[32];

	g_log.n_umount++;
	g_log.seq_umount = ++g_log.seq;
	snprintf(g_log.last_umount_tgt, sizeof(g_log.last_umount_tgt),
		 "%.4095s", tgt);
	g_log.last_umount_flags = flags;
	OK(flags == 0 || flags == (int)MNT_DETACH);
	if (g_log.inject_self_fd)
		held = open(tgt, O_RDONLY | O_DIRECTORY);
	g_log.self_fds_at_umount = kern_count_open_on(tgt);
	if (held >= 0)
		close(held);
	if (g_log.umount_force) {
		errno = g_log.umount_errno;
		return g_log.umount_rc;
	}
	if (kern_top(tgt, mm) != 0) {
		errno = EINVAL;
		return -1;
	}
	if (strict && (g_log.foreign_busy ||
		       g_log.self_fds_at_umount > 0)) {
		g_log.n_ebusy++;
		errno = EBUSY;
		return -1;
	}
	if (kern_unmount(tgt) != 0) {
		errno = EINVAL;
		return -1;
	}
	if (g_log.swap_on_umount) {
		/* 卸载成功的瞬间有人把目录换了（新 inode）：原目录挪走、另建
		 * 一个顶上去。两个目录同时存在过，inode 必然不同——ext4 会立刻
		 * 复用刚释放的 inode 号，单纯 rmdir+mkdir 不保证「换了」。原
		 * 目录带着所有权标记（非空），rename 盖不上去，先挪走再收。 */
		char alt[4096], old[4100];

		snprintf(alt, sizeof(alt), "%.4000s.swapped", tgt);
		snprintf(old, sizeof(old), "%.4000s.replaced", tgt);
		OK(mkdir(alt, 0755) == 0);
		OK(rename(tgt, old) == 0);
		OK(rename(alt, tgt) == 0);
		{
			char mk[4200];

			snprintf(mk, sizeof(mk), "%s/%s", old, AM_MOUNT_MARKER);
			OK(unlink(mk) == 0 || errno == ENOENT);
		}
		OK(rmdir(old) == 0);
	}
	return 0;
}

static int log_seat_probe(const struct am_ctx *c, unsigned int *uid,
			  unsigned int *gid, int *source)
{
	(void)c;
	if (g_log.probe_rc != 0)
		return -1;
	*uid = g_log.probe_uid;
	*gid = g_log.probe_gid;
	if (source)
		*source = 2;		/* AM_SEAT_DESKTOP */
	return 0;
}

/* 上机返工三版：三个动词进门先 chdir("/")。桩不真挪（夹具路径全是绝对的），
 * 只记录，供「不在挂载点下留当前目录」的断言用 */
static int log_chdir(const char *path)
{
	g_log.n_chdir++;
	snprintf(g_log.last_chdir, sizeof(g_log.last_chdir), "%.127s",
		 path ? path : "(null)");
	return 0;
}

/* 不真睡：单测瞬完；只记数（退避/轮询间隔用了多少毫秒） */
static int log_sleep_ms(unsigned ms)
{
	g_log.slept_ms += ms;
	return 0;
}

/* ---- 光驱解锁 / 所有权标记 / 开机收口（注入面三件） ---- */
static int log_create_file(const char *path, mode_t mode)
{
	int fd;

	g_log.n_create_file++;
	g_log.seq_create = ++g_log.seq;
	snprintf(g_log.last_create_file, sizeof(g_log.last_create_file),
		 "%.4095s", path);
	fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
		  mode);
	if (fd < 0)
		return -1;
	close(fd);
	return 0;
}

/* 不真开设备：桩按成功算；要「解锁失败」的场景用 unlock_force 旋钮 */
static int log_dev_unlock(const char *devnode)
{
	g_log.n_unlock++;
	g_log.seq_unlock = ++g_log.seq;
	snprintf(g_log.last_unlock_node, sizeof(g_log.last_unlock_node),
		 "%.4095s", devnode);
	if (g_log.unlock_force) {
		errno = EIO;
		return g_log.unlock_force_rc;
	}
	return 0;
}

/* 真 readdir（夹具是真 tmpfs 目录）；list_dir_force 模拟打不开 */
static int log_list_dir(const char *path, int (*cb)(const char *name,
						    void *ud), void *ud)
{
	DIR *d;
	struct dirent *de;

	g_log.n_list_dir++;
	if (g_log.list_dir_force) {
		errno = EACCES;
		return -1;
	}
	d = opendir(path);
	if (!d)
		return -1;
	while ((de = readdir(d)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;
		if (cb(de->d_name, ud) != 0)
			break;
	}
	closedir(d);
	return 0;
}

static int log_mkdir(const char *path, mode_t mode)
{
	g_log.n_mkdir++;
	return mkdir(path, mode);
}

static int log_rmdir(const char *path)
{
	g_log.n_rmdir++;
	if (g_log.rmdir_force) {
		/* 失败注入可带「目录被换」：同名路径顶上一个新 inode 的目录，
		 * 「补回标记前先确认还是同一个目录」的判定就靠它摆出来 */
		if (g_log.rmdir_force_swap) {
			char old[4200];

			snprintf(old, sizeof(old), "%.4000s.replaced", path);
			OK(rename(path, old) == 0);
			OK(mkdir(path, 0755) == 0);
			OK(rmdir(old) == 0);
		}
		errno = g_log.rmdir_errno;
		return -1;
	}
	return rmdir(path);
}

static int log_unlink(const char *path)
{
	g_log.n_unlink++;
	return unlink(path);
}

/* 夹具目录在单测里归执行者（uid 1000）所有；开机收口的「属主 root」判据
 * 在生产里恒真（那些目录是 root 的 mount 流程建的），单测用这个旋钮模拟。
 * 只对 media 夹具下的路径生效。 */
static int log_lstat(const char *path, struct stat *st)
{
	int rc = lstat(path, st);

	if (rc == 0 && g_log.fake_own_root &&
	    strncmp(path, g_media, strlen(g_media)) == 0)
		st->st_uid = 0;
	return rc;
}

static int log_stat(const char *path, struct stat *st)
{
	for (int i = 0; i < g_nodes_n; i++) {
		if (strcmp(g_nodes[i].path, path) != 0)
			continue;
		if (!g_nodes[i].on) {
			errno = ENOENT;
			return -1;
		}
		memset(st, 0, sizeof(*st));
		st->st_mode = S_IFBLK | 0600;
		st->st_rdev = g_nodes[i].rdev;
		return 0;
	}
	return stat(path, st);
}

static int log_flock(int fd, int op)
{
	g_log.n_flock++;
	return flock(fd, op);
}

/* 读小文件 = 生产读函数本体（循环 read + O_NOFOLLOW），流级用例测的就是它 */
static int prod_read_file(const char *path, char *buf, size_t cap)
{
	return am_libc_syscalls.read_file(path, buf, cap);
}

/*
 * 注入面的目录 fd 四件：转发 libc，同时盯住「只许拿单层名字、只许对着
 * media_dir 这个父目录 fd」操作。
 */
static int log_open_dir(const char *path, int flags)
{
	int fd;

	g_log.n_open_dir++;
	snprintf(g_log.last_open_dir, sizeof(g_log.last_open_dir), "%.4095s",
		 path);
	OK((flags & O_DIRECTORY) != 0 && (flags & O_NOFOLLOW) != 0 &&
	   (flags & O_CLOEXEC) != 0);
	fd = open(path, flags);		/* 经 --wrap 进 fd 表 */
	return fd;
}

static int log_close(int fd)
{
	g_log.n_close++;
	return close(fd);			/* 经 --wrap 出 fd 表 */
}

static int log_fstatat(int dirfd, const char *path, struct stat *st,
		       int flags)
{
	char full[4096], dir[4096], mm[32];
	unsigned int maj, min;

	g_log.n_fstatat++;
	OK((flags & AT_SYMLINK_NOFOLLOW) != 0);	/* 不跟随最终组件 */
	OK(path[0] != '\0' && strchr(path, '/') == NULL);	/* 单层名字 */
	if (kern_join(full, sizeof(full), dir, sizeof(dir), dirfd, path) != 0) {
		errno = EBADF;
		return -1;
	}
	OK(strcmp(dir, g_media) == 0);	/* 父目录 fd 只会是 media_dir */
	if (kern_top(full, mm) == 0) {
		/* 内核事实：路径上是挂载点时，取到的是被挂文件系统自己的根 */
		sscanf(mm, "%u:%u", &maj, &min);
		memset(st, 0, sizeof(*st));
		st->st_mode = S_IFDIR | 0755;
		st->st_dev = makedev(maj, min);
		st->st_ino = 2;
		return 0;
	}
	return fstatat(dirfd, path, st, flags);
}

static int log_unlinkat(int dirfd, const char *path, int flags)
{
	char full[4096], dir[4096];

	g_log.n_unlinkat++;
	snprintf(g_log.last_unlinkat, sizeof(g_log.last_unlinkat), "%.63s",
		 path);
	/* 删挂载点目录用 AT_REMOVEDIR；摘所有权标记用 0（只许对着标记名） */
	OK(flags == AT_REMOVEDIR ||
	   (flags == 0 && strcmp(path, AM_MOUNT_MARKER) == 0));
	OK(path[0] != '\0' && strchr(path, '/') == NULL);
	if (kern_join(full, sizeof(full), dir, sizeof(dir), dirfd, path) != 0) {
		errno = EBADF;
		return -1;
	}
	OK(strcmp(dir, g_media) == 0);
	if (kern_top(full, NULL) == 0) {
		errno = EBUSY;		/* 内核：挂载点上的 rmdir → EBUSY */
		return -1;
	}
	if (g_log.unlinkat_force && flags == AT_REMOVEDIR) {
		/* 失败注入可带「目录被换」：同名路径顶上新 inode 的目录 */
		if (g_log.unlinkat_force_swap) {
			char old[4200];

			snprintf(old, sizeof(old), "%.4000s.replaced", full);
			OK(rename(full, old) == 0);
			OK(mkdir(full, 0755) == 0);
			OK(rmdir(old) == 0);
		}
		errno = g_log.unlinkat_errno;
		return -1;
	}
	return unlinkat(dirfd, path, flags);
}

static uid_t log_getuid(void)
{
	return g_log.fake_uid;
}

static uid_t log_geteuid(void)
{
	return g_log.fake_euid;
}

static const struct am_syscalls test_syscalls = {
	.mount = log_mount,
	.umount2 = log_umount2,
	.open_dir = log_open_dir,
	.fstatat = log_fstatat,
	.unlinkat = log_unlinkat,
	.close = log_close,
	.mkdir = log_mkdir,
	.rmdir = log_rmdir,
	.unlink = log_unlink,
	.lstat = log_lstat,
	.stat = log_stat,
	.flock = log_flock,
	.read_file = prod_read_file,
	.getuid = log_getuid,
	.geteuid = log_geteuid,
	.seat_probe = log_seat_probe,
	.chdir = log_chdir,
	.sleep_ms = log_sleep_ms,
	.create_file = log_create_file,
	.dev_unlock = log_dev_unlock,
	.list_dir = log_list_dir,
};

/* =========================================================================
 * 夹具：临时目录 + 上下文
 * ========================================================================= */
/* 递归删除（R8）：不跟随符号链接（sysblock 夹具里是指向夹具内真目录的
 * 相对链接——用 unlinkat 摘链本身，不进去）；返回 0=整棵删净 */
static int rm_tree(int dfd, const char *name)
{
	struct stat st;
	DIR *d;
	struct dirent *de;
	int fd, rc = 0;

	if (fstatat(dfd, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
		return -1;
	if (!S_ISDIR(st.st_mode))
		return unlinkat(dfd, name, 0);
	fd = openat(dfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
		    O_CLOEXEC);
	if (fd < 0)
		return -1;
	d = fdopendir(fd);
	if (!d) {
		close(fd);
		return -1;
	}
	while ((de = readdir(d)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;
		if (rm_tree(dirfd(d), de->d_name) != 0)
			rc = -1;
	}
	closedir(d);
	if (unlinkat(dfd, name, AT_REMOVEDIR) != 0)
		rc = -1;
	return rc;
}

static void fixture_make(void)
{
	char tpl[256];
	const char *td = getenv("TMPDIR");
	char *t;

	/* 夹具根取 $TMPDIR（R8：不往 /tmp 硬塞）；只收短的绝对路径，
	 * 保证 g_tmp ≤ 216 字节、下游各缓冲不截断 */
	if (!td || td[0] != '/' || strlen(td) > 200)
		td = "/tmp";
	snprintf(tpl, sizeof(tpl), "%s/am-unit-XXXXXX", td);
	t = mkdtemp(tpl);
	OK(t != NULL);
	if (!t) {
		g_tmp[0] = '\0';
		return;
	}
	snprintf(g_tmp, sizeof(g_tmp), "%.255s", t);
	snprintf(g_media, sizeof(g_media), "%.240s/media", t);
	snprintf(g_reg, sizeof(g_reg), "%.240s/reg", t);
	OK(mkdir(g_media, 0755) == 0);
	OK(mkdir(g_reg, 0755) == 0);
}

static void fixture_wipe(void)
{
	struct stat st;

	if (g_tmp[0] == '\0')
		return;
	rm_tree(AT_FDCWD, g_tmp);
	/* R8 断言：夹具根（连同 audit-ledger.log、mountinfo、conf、sysfs
	 * 夹具等一切）必须删净——x1 的 wipe 漏删这些，每跑一次向 /tmp
	 * 泄漏一个 am-unit-* 目录 */
	OK(lstat(g_tmp, &st) != 0);
	g_tmp[0] = '\0';
}

static void fixture_ctx(void)
{
	memset(&g_c, 0, sizeof(g_c));
	g_c.media_dir = g_media;
	g_c.reg_dir = g_reg;
	snprintf(g_conf, sizeof(g_conf), "%s/automount.conf", g_tmp);
	snprintf(g_udev, sizeof(g_udev), "%s/udev", g_tmp);
	snprintf(g_sysblk, sizeof(g_sysblk), "%s/sysblock", g_tmp);
	snprintf(g_devdir, sizeof(g_devdir), "%s/dev", g_tmp);
	snprintf(g_mnt, sizeof(g_mnt), "%s/mountinfo", g_tmp);
	snprintf(g_ledger, sizeof(g_ledger), "%s/audit-ledger.log", g_tmp);
	snprintf(g_proc, sizeof(g_proc), "%s/proc", g_tmp);
	snprintf(g_edition, sizeof(g_edition), "%s/edition", g_tmp);
	g_c.conf_path = g_conf;
	g_c.udev_data_dir = g_udev;
	g_c.sys_block = g_sysblk;
	g_c.dev_dir = g_devdir;
	g_c.mntinfo = g_mnt;
	g_c.audit_ledger = g_ledger;
	g_c.proc_root = g_proc;
	g_c.edition_path = g_edition;
	OK(mkdir(g_c.udev_data_dir, 0755) == 0);
	OK(mkdir(g_c.sys_block, 0755) == 0);
	OK(mkdir(g_c.dev_dir, 0755) == 0);
	/* 挂载表从空开始（与真机一致：mountinfo 永远读得到） */
	g_km_n = 0;
	kern_write_mountinfo();
}

/* g_media/<name> 组路径 */
static void media_path(char *dst, size_t cap, const char *name)
{
	int n = snprintf(dst, cap, "%s/%s", g_media, name);

	if (n < 0 || (size_t)n >= cap)
		dst[cap - 1] = '\0';
}

/* 组间隔离：清空夹具再重建（各测试组不共享注册表/目录状态） */
static void fixture_reset(void)
{
	fixture_wipe();
	log_reset();
	fake_node_reset();
	fixture_make();
	fixture_ctx();
}

static void write_file(const char *path, const char *body)
{
	FILE *f = fopen(path, "w");

	OK(f != NULL);
	if (!f)
		return;
	OK(fputs(body, f) != EOF);
	OK(fclose(f) == 0);
}

/* 合成一台可移动盘（sysfs 链接 + 真实 dev/removable 文件 + /dev 桩节点）。
 * 真实 sysfs 里 /sys/class/block/<dev>/dev 是穿符号链接取的；夹具同样把
 * dev/removable 放在真实目录 tmp/devices/fake/<dev>/ 里，链接指过去。 */
static void fixture_dev(const char *dev, unsigned int maj, unsigned int min,
			int removable, const char *udev_body)
{
	char p[4096];
	char real[512];		/* g_tmp(≤216)+/devices/fake/+.200s < 512 */
	char body[32];
	char mid[512];
	char tgt[512];

	snprintf(real, sizeof(real), "%s/devices/fake/%.200s", g_tmp, dev);
	snprintf(mid, sizeof(mid), "%s/devices", g_tmp);
	OK(mkdir(mid, 0755) == 0 || errno == EEXIST);
	snprintf(mid, sizeof(mid), "%s/devices/fake", g_tmp);
	OK(mkdir(mid, 0755) == 0 || errno == EEXIST);
	OK(mkdir(real, 0755) == 0 || errno == EEXIST);
	snprintf(p, sizeof(p), "%s/dev", real);
	snprintf(body, sizeof(body), "%u:%u\n", maj, min);
	write_file(p, body);
	snprintf(p, sizeof(p), "%s/removable", real);
	write_file(p, removable ? "1\n" : "0\n");
	snprintf(p, sizeof(p), "%.300s/%.200s", g_c.sys_block, dev);
	snprintf(tgt, sizeof(tgt), "../devices/fake/%.200s", dev);
	OK(symlink(tgt, p) == 0 || errno == EEXIST);
	snprintf(p, sizeof(p), "%.300s/%.200s", g_c.dev_dir, dev);
	fake_node_add(p, maj, min);
	snprintf(p, sizeof(p), "%.300s/b%u:%u", g_c.udev_data_dir, maj,
		 min);
	write_file(p, udev_body);
}

static void fixture_dev_gone(const char *dev)
{
	char p[4096];

	snprintf(p, sizeof(p), "%.300s/%.200s", g_c.sys_block, dev);
	OK(unlink(p) == 0);
	snprintf(p, sizeof(p), "%.300s/%.200s", g_c.dev_dir, dev);
	fake_node_off(p);
}

#define UDEV_VFAT_MYDISK \
	"E:ID_FS_TYPE=vfat\nE:ID_FS_USAGE=filesystem\n" \
	"E:ID_FS_LABEL=我的U盘\nE:ID_FS_UUID=4D2A-2026\n"
#define UDEV_VFAT_DISKB \
	"E:ID_FS_TYPE=vfat\nE:ID_FS_USAGE=filesystem\n" \
	"E:ID_FS_LABEL=DiskB\nE:ID_FS_UUID=4D2B-2026\n"
#define GOOD_CONF \
	"enabled = 1\nnoexec = 1\nro = 0\nseat_uid = 0\nallow_extra =\n"
#define UDEV_ISO \
	"E:ID_FS_TYPE=iso9660\nE:ID_FS_USAGE=filesystem\n" \
	"E:ID_FS_LABEL=Linux\n"
#define UDEV_EXT4 \
	"E:ID_FS_TYPE=ext4\nE:ID_FS_USAGE=filesystem\n" \
	"E:ID_FS_LABEL=Data\n"

/* ---- 小工具 ---- */
static void base_of(const char *path, char out[AM_NAME_MAX])
{
	const char *b = strrchr(path, '/');

	snprintf(out, AM_NAME_MAX, "%.63s", b ? b + 1 : path);
}

/* 找注册表里唯一一条记录名（辅助断言） */
static void rec_sole_name(char out[AM_NAME_MAX])
{
	DIR *d = opendir(g_reg);
	struct dirent *de;

	out[0] = '\0';
	OK(d != NULL);
	while (d && (de = readdir(d)) != NULL) {
		size_t n = strlen(de->d_name);

		if (n > 4 && strcmp(de->d_name + n - 4, ".rec") == 0) {
			snprintf(out, AM_NAME_MAX, "%.63s", de->d_name);
			out[n - 4] = '\0';
		}
	}
	if (d)
		closedir(d);
}

static int rec_exists(const char *name)
{
	struct am_rec r;

	return am_rec_read(&g_c, name, &r) == 0;
}

static int path_is_dir(const char *path)
{
	struct stat st;

	return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* 测试侧收拾 mount 流程建出来的目录：先摘所有权标记再删目录（生产的每
 * 条删目录路径都这么做；标记不在也不碍事）。 */
static void mp_take(const char *tgt)
{
	char mkp[4200];

	snprintf(mkp, sizeof(mkp), "%s/%s", tgt, AM_MOUNT_MARKER);
	OK(unlink(mkp) == 0 || errno == ENOENT);
	OK(rmdir(tgt) == 0);
}

/* 手写一条记录；at 非空时把该目录的真实身份一并记下（与 mount 流程同款） */
static void write_rec(const char *name, const char *dev, const char *majmin,
		      unsigned int uid, const char *at)
{
	struct am_rec w;
	struct stat st;

	memset(&w, 0, sizeof(w));
	snprintf(w.name, sizeof(w.name), "%.63s", name);
	snprintf(w.dev, sizeof(w.dev), "%.32s", dev);
	snprintf(w.majmin, sizeof(w.majmin), "%.31s", majmin);
	w.uid = uid;
	w.gid = uid;
	snprintf(w.fstype, sizeof(w.fstype), "vfat");
	w.seat = (uid != 0);
	if (at) {
		OK(stat(at, &st) == 0);
		w.mp_dev = (unsigned long long)st.st_dev;
		w.mp_ino = (unsigned long long)st.st_ino;
	}
	OK(am_rec_write(&g_c, &w) == 0);
}

/* 夹具账本里是否有一行同时含 a、b、c（NULL=不限） */
static int ledger_line_has(const char *a, const char *b, const char *c)
{
	FILE *f = fopen(g_ledger, "r");
	char line[2600];
	int hit = 0;

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f)) {
		if (strstr(line, a) && (!b || strstr(line, b)) &&
		    (!c || strstr(line, c))) {
			hit = 1;
			break;
		}
	}
	fclose(f);
	return hit;
}

/* stderr 捕获：断言辅助程序的人话 */
static int g_cap_saved = -1;

static void cap_begin(void)
{
	char p[320];
	int fd;

	OK(g_cap_saved < 0);
	if (g_cap_saved >= 0)
		return;
	g_cap_saved = dup(2);
	snprintf(p, sizeof(p), "%s/stderr.cap", g_tmp);
	fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	OK(g_cap_saved >= 0 && fd >= 0);
	if (g_cap_saved < 0 || fd < 0) {
		if (fd >= 0)
			close(fd);
		if (g_cap_saved >= 0)
			close(g_cap_saved);
		g_cap_saved = -1;
		return;
	}
	dup2(fd, 2);
	close(fd);
}

static void cap_end(char *out, size_t cap)
{
	char p[320];
	ssize_t n;
	size_t off = 0;
	int fd;

	if (g_cap_saved >= 0) {
		dup2(g_cap_saved, 2);
		close(g_cap_saved);
		g_cap_saved = -1;
	}
	out[0] = '\0';
	snprintf(p, sizeof(p), "%s/stderr.cap", g_tmp);
	fd = open(p, O_RDONLY);
	if (fd < 0)
		return;
	while (off + 1 < cap && (n = read(fd, out + off, cap - 1 - off)) > 0)
		off += (size_t)n;
	close(fd);
	out[off] = '\0';
}

/* =========================================================================
 * §5.1-1 卷标净化：中文卷标、控制字符、../、超长、全空格、非法 UTF-8
 * ========================================================================= */
static void test_label_sanitize(void)
{
	char n[AM_NAME_MAX];

	am_label_sanitize(n, "我的U盘");
	OK(strcmp(n, "我的U盘") == 0);
	am_label_sanitize(n, "line\nbreak\ttab");
	OK(strcmp(n, "line_break_tab") == 0);
	am_label_sanitize(n, "a/b\\c d");
	OK(strcmp(n, "a_b_c_d") == 0);
	am_label_sanitize(n, "../etc/passwd");
	OK(n[0] != '.' && strstr(n, "..") == NULL);
	{
		char big[300];

		memset(big, 'a', sizeof(big) - 1);
		big[sizeof(big) - 1] = '\0';
		am_label_sanitize(n, big);
		OK(strlen(n) == AM_LABEL_BYTES);
	}
	{
		/* 48 字节边界整段收放：46 字节 + 中文(3) = 49 超界 → 中文段
		 * 舍去（不拆字节），得 46；45 字节 + 中文 = 48 恰好收下 */
		char mixed[64];

		memset(mixed, 'a', 46);
		memcpy(mixed + 46, "中", 4);
		am_label_sanitize(n, mixed);
		OK(strlen(n) == 46);
		memset(mixed, 'b', 45);
		memcpy(mixed + 45, "中", 4);
		am_label_sanitize(n, mixed);
		OK(strlen(n) == 48);
	}
	am_label_sanitize(n, "   ");
	OK(strcmp(n, "udisk") == 0);
	am_label_sanitize(n, "///");
	OK(strcmp(n, "udisk") == 0);
	am_label_sanitize(n, "");
	OK(strcmp(n, "udisk") == 0);
	am_label_sanitize(n, "ab\x80\x80""cd");
	OK(strcmp(n, "ab__cd") == 0);
	{
		char bad[64];

		memset(bad, 'x', 10);
		memcpy(bad + 10, "\xe4\xb8", 2);	/* 残缺三字节序列 */
		bad[12] = '\0';
		am_label_sanitize(n, bad);
		OK(strcmp(n, "xxxxxxxxxx__") == 0);
	}
	am_label_sanitize(n, ".hidden");
	OK(n[0] != '.');
	am_label_sanitize(n, "..");
	OK(strcmp(n, "udisk") == 0);
	OK(am_utf8_check("中", 3) == 0);
	OK(am_utf8_check("\xe4\xb8\xad\xe6\x96\x87", 6) == 0);
	OK(am_utf8_check("\xed\xa0\x80", 3) != 0);	/* 代理区 */
	OK(am_utf8_check("\xc0\xaf", 2) != 0);	/* 过长编码 */
	OK(am_utf8_check("\xf8\x88\x80\x80\x80", 5) != 0); /* 五字节禁用 */
	OK(am_utf8_check("a\x80", 2) != 0);		/* 裸续字节 */
}

/* =========================================================================
 * §5.1-2 冲突后缀与 UUID 兜底
 * ========================================================================= */
static void test_name_conflict(void)
{
	char name[AM_NAME_MAX];
	char mp[4096];

	/* 空目录：base 直取 */
	OK(am_name_resolve(&g_c, "UDisk", "4d2a-1111", "8:49", name) == 0);
	OK(strcmp(name, "UDisk") == 0);
	/* 目录存在 → -(2)；再撞 → -(3) */
	media_path(mp, sizeof(mp), "UDisk");
	OK(mkdir(mp, 0755) == 0);
	OK(am_name_resolve(&g_c, "UDisk", "4d2a-1111", "8:49", name) == 0);
	OK(strcmp(name, "UDisk-(2)") == 0);
	media_path(mp, sizeof(mp), "UDisk-(2)");
	OK(mkdir(mp, 0755) == 0);
	OK(am_name_resolve(&g_c, "UDisk", "4d2a-1111", "8:49", name) == 0);
	OK(strcmp(name, "UDisk-(3)") == 0);
	/* 注册表占用也算冲突 */
	write_rec("UDisk-(3)", "sdb1", "8:49", 1000, NULL);
	OK(am_name_resolve(&g_c, "UDisk", "4d2a-1111", "8:49", name) == 0);
	OK(strcmp(name, "UDisk-(4)") == 0);
	/* 已占用名 + UUID：撞后缀到第一空位即回，不提前走 UUID 兜底 */
	OK(am_name_resolve(&g_c, "Other", "", "8:50", name) == 0);
	OK(strcmp(name, "Other") == 0);
	media_path(mp, sizeof(mp), "Other");
	OK(mkdir(mp, 0755) == 0);
	OK(am_name_resolve(&g_c, "Other", "", "8:50", name) == 0);
	OK(strcmp(name, "Other-(2)") == 0);
	write_rec("Other-(2)", "sdc1", "8:50", 1000, NULL);
	OK(am_name_resolve(&g_c, "Other", "4d2a", "8:50", name) == 0);
	OK(strcmp(name, "Other-(3)") == 0);
	/* 基名与 -(2)..-(99) 全被占 → UUID 前 4 兜底 udisk-xxxx */
	{
		char cand[AM_NAME_MAX];
		int i;

		for (i = 2; i <= 99; i++) {
			snprintf(cand, sizeof(cand), "Other-(%d)", i);
			media_path(mp, sizeof(mp), cand);
			OK(mkdir(mp, 0755) == 0);
		}
		OK(am_name_resolve(&g_c, "Other", "4d2a-9f31", "8:50", name) == 0);
		OK(strcmp(name, "udisk-4d2a") == 0);
	}
}

/* =========================================================================
 * §5.1-3 fstype→选项表：vfat/ext4/iso9660 正确；exfat/ntfs 拒；
 *         LUKS/swap/RAID 跳过
 * ========================================================================= */
static void test_fstype_table(void)
{
	struct am_conf cf;
	struct am_fsinfo fs;
	char opts[256];
	unsigned long fl = 0;

	memset(&cf, 0, sizeof(cf));
	cf.enabled = 1;
	cf.noexec = 1;
	cf.ro = 0;
	cf.seat_uid = 0;

	memset(&fs, 0, sizeof(fs));
	snprintf(fs.type, sizeof(fs.type), "crypto_LUKS");
	OK(am_fs_classify(&fs) == AM_FS_DENY_ENCRYPT);
	snprintf(fs.type, sizeof(fs.type), "swap");
	OK(am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.type, sizeof(fs.type), "LVM2_member");
	OK(am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.type, sizeof(fs.type), "linux_raid_member");
	OK(am_fs_classify(&fs) == AM_FS_SKIP);
	memset(&fs, 0, sizeof(fs));		/* 空白盘：无 usage/type */
	OK(am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.type, sizeof(fs.type), "exfat");
	snprintf(fs.usage, sizeof(fs.usage), "filesystem");
	OK(am_fs_classify(&fs) == AM_FS_DENY_UNSUPPORTED);
	snprintf(fs.type, sizeof(fs.type), "ntfs");
	OK(am_fs_classify(&fs) == AM_FS_DENY_UNSUPPORTED);
	snprintf(fs.type, sizeof(fs.type), "udf");
	OK(am_fs_classify(&fs) == AM_FS_DENY_UNSUPPORTED);
	snprintf(fs.type, sizeof(fs.type), "vfat");
	OK(am_fs_classify(&fs) == AM_FS_MOUNT);
	snprintf(fs.type, sizeof(fs.type), "ext2");
	OK(am_fs_classify(&fs) == AM_FS_MOUNT);
	snprintf(fs.type, sizeof(fs.type), "ext3");
	OK(am_fs_classify(&fs) == AM_FS_MOUNT);
	snprintf(fs.type, sizeof(fs.type), "ext4");
	OK(am_fs_classify(&fs) == AM_FS_MOUNT);
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	OK(am_fs_classify(&fs) == AM_FS_MOUNT);

	/* vfat：三件套 + 席位 uid/gid 映射 */
	snprintf(fs.type, sizeof(fs.type), "vfat");
	OK(am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0);
		/* 标准项只经 flags（上机返工二版 D2）：选项串里没有它们 */
		OK(strcmp(opts, "uid=1000,gid=1000,umask=077,utf8,shortname=mixed") == 0);
		OK(strstr(opts, "nosuid") == NULL && strstr(opts, "nodev") == NULL &&
		   strstr(opts, "noexec") == NULL);
	OK(strstr(opts, "uid=1000,gid=1000,umask=077") != NULL);
	OK(strstr(opts, "utf8") != NULL &&
	   strstr(opts, "shortname=mixed") != NULL);
	OK(fl == (MS_NOSUID | MS_NODEV | MS_NOEXEC));
	/* ext4：无 uid 映射；noexec 由 conf 控制 */
	snprintf(fs.type, sizeof(fs.type), "ext4");
	OK(am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0);
	OK(strstr(opts, "uid=") == NULL);
	OK(fl == (MS_NOSUID | MS_NODEV | MS_NOEXEC));
	/* iso9660：恒只读（§7 拍板 5），conf ro=0 也不例外 */
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	OK(am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0);
		OK((fl & MS_RDONLY) != 0 && strstr(opts, "ro") == NULL);
	OK(strstr(opts, "iocharset=utf8") != NULL);
	/* conf 全关：安全三件仍在，noexec 不出现 */
	cf.noexec = 0;
	cf.ro = 0;
	snprintf(fs.type, sizeof(fs.type), "vfat");
	OK(am_fs_options(&cf, &fs, 0, 0, opts, sizeof(opts), &fl) == 0);
		OK(strstr(opts, "noexec") == NULL && strstr(opts, "nosuid") == NULL &&
		   strstr(opts, "nodev") == NULL);
	OK(fl == (MS_NOSUID | MS_NODEV));
	/* conf ro=1：全局只读兜底 */
	cf.ro = 1;
	OK(am_fs_options(&cf, &fs, 0, 0, opts, sizeof(opts), &fl) == 0);
	OK((fl & MS_RDONLY) != 0);
	cf.ro = 0;
}

/* =========================================================================
 * §5.1-4 设备校验链：伪造 devname（..、绝对路径、不存在、rdev 不符）→ 拒
 * ========================================================================= */
static void test_dev_chain(void)
{
	char majmin[32];
	char p[4096];

	/* 名字白名单外：..、绝对路径、大写、超长、空 */
	OK(am_dev_chain_check(&g_c, "..", majmin, sizeof(majmin)) != 0);
	OK(am_dev_chain_check(&g_c, "/dev/sda", majmin, sizeof(majmin)) != 0);
	OK(am_dev_chain_check(&g_c, "SDA", majmin, sizeof(majmin)) != 0);
	OK(am_dev_chain_check(&g_c,
			      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
			      majmin, sizeof(majmin)) != 0);
	OK(am_dev_chain_check(&g_c, "", majmin, sizeof(majmin)) != 0);
	/* sysfs 不存在 → 拒（凭空 uevent 打不进链） */
	OK(am_dev_chain_check(&g_c, "sdb1", majmin, sizeof(majmin)) != 0);
	/* 合成在位设备：sysfs dev + /dev 节点（桩）对账 */
	fake_node_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	OK(am_dev_chain_check(&g_c, "sdb1", majmin, sizeof(majmin)) == 0);
	OK(strcmp(majmin, "8:49") == 0);
	/* rdev 对账失败（sysfs 说 8:50，节点是 8:49）→ 拒 */
	snprintf(p, sizeof(p), "%s/sdb1/dev", g_c.sys_block);
	write_file(p, "8:50\n");
	OK(am_dev_chain_check(&g_c, "sdb1", majmin, sizeof(majmin)) != 0);
	write_file(p, "8:49\n");
	/* /dev 节点消失 → 拒 */
	snprintf(p, sizeof(p), "%s/sdb1", g_c.dev_dir);
	fake_node_off(p);
	OK(am_dev_chain_check(&g_c, "sdb1", majmin, sizeof(majmin)) != 0);
	fake_node_reset();
}

/* =========================================================================
 * §5.1-5 mountinfo 解析去重（fixture 字符串/文件）
 * ========================================================================= */
static int count_cb(const struct am_mi_entry *e, void *ud)
{
	int *n = ud;

	(void)e;
	(*n)++;
	return 0;
}

static void test_mountinfo(void)
{
	struct am_mi_entry e;
	int n = 0;

	/* 单行解析：字段序、maj:min、target、ro、\040 转义还原 */
	OK(am_mi_parse_line("36 35 98:0 /mnt1 /media/UDisk rw,noatime "
			    "master:1 - ext3 /dev/root rw,errors=continue",
			    &e) == 0);
	OK(strcmp(e.majmin, "98:0") == 0);
	OK(strcmp(e.target, "/media/UDisk") == 0);
	OK(e.ro == 0);
	OK(am_mi_parse_line("40 36 8:49 / /media/USB\\040盘 ro,master:1 "
			    "- vfat /dev/sdb1 rw", &e) == 0);
	OK(e.ro == 1 && strcmp(e.target, "/media/USB 盘") == 0);
	OK(am_mi_parse_line("41 36 259:3 / /media/x rw - vfat /dev/nvme0n1p3 rw",
			    &e) == 0);
	OK(strcmp(e.majmin, "259:3") == 0);
	OK(am_mi_parse_line("garbage line", &e) != 0);
	OK(am_mi_parse_line("", &e) != 0);
	OK(am_mi_parse_line("1 2 3:4 /root", &e) != 0);	/* 字段不足 */

	/* 多行 fixture + 去重查找：同一 maj:min 只认第一次命中 */
	write_file(g_c.mntinfo,
		   "36 35 98:0 / / rw,relatime - ext4 /dev/sda1 rw\n"
		   "40 36 8:49 / /media/UDisk rw,noatime - vfat /dev/sdb1 rw\n"
		   "41 36 8:49 /snap /media/UDisk-(2) ro - vfat /dev/sdb1 rw\n"
		   "42 36 7:0 / /media/loop0 ro - ext4 /dev/loop0 ro\n");
	n = 0;
	OK(am_mi_scan(&g_c, count_cb, &n) == 0 && n == 4);
	{
		struct am_mi_entry hit;

		OK(am_mi_find(&g_c, "8:49", NULL, &hit) == 1);
		OK(strcmp(hit.target, "/media/UDisk") == 0);
		OK(am_mi_find(&g_c, "7:0", NULL, &hit) == 1);
		OK(hit.ro == 1);
		OK(am_mi_find(&g_c, "9:99", NULL, &hit) == 0);
		OK(am_mi_find(&g_c, NULL, "/media/loop0", &hit) == 1);
		OK(strcmp(hit.majmin, "7:0") == 0);
		OK(am_mi_find(&g_c, NULL, "/var/log", &hit) == 0);
	}
	/* mountinfo 文件缺失 → -1（诚实错误，不假装未挂载） */
	OK(unlink(g_c.mntinfo) == 0);
	OK(am_mi_find(&g_c, "8:49", NULL, &e) < 0);
}

/* =========================================================================
 * §5.1-6 eject 权限：uid 不匹配拒；mount 子命令非 root 拒
 * ========================================================================= */
static void test_permissions(void)
{
	struct am_rec w;

	fixture_reset();
	write_rec("UDisk", "sdb1", "8:49", 1000, NULL);

	/* mount 子命令非 root：uid/euid 都非 0 → 拒（usage）且零动作 */
	g_log.fake_uid = 1000;
	g_log.fake_euid = 1000;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	OK(g_log.n_mount == 0 && g_log.n_mkdir == 0);

	/* eject：挂载点缺失 → 清理 stale 记录 + error（uid 匹配才走到） */
	as_seat();
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_NO_MOUNTPOINT");
	OK(g_log.n_unlink >= 1);		/* 注册记录被清 */
	OK(am_rec_read(&g_c, "UDisk", &w) != 0);

	/* uid 不匹配：root 挂的（uid=0）、探测不到席位（无「当时席位」豁免）
	 * → 席位（1000）弹 → 拒 exit 5 */
	write_rec("RootDisk", "sdc1", "8:50", 0, NULL);
	log_reset();
	as_seat();
	g_log.probe_rc = -1;
	OK(t_eject(&g_c, "RootDisk") == AM_EXIT_DENY);
	CODE_IS("E_UID_MISMATCH");
	OK(g_log.n_umount == 0 && g_log.n_rmdir == 0);
	OK(g_log.n_unlinkat == 0);		/* 拒绝路径不碰目录 */
	OK(am_rec_read(&g_c, "RootDisk", &w) == 0);	/* 记录未被越权删 */

	/* root 调用者可弹任何（uid 对账放行 root）；RootDisk 无挂载点 →
	 * 走「挂载点不在、只剩记录」分支 */
	as_root();
	OK(t_eject(&g_c, "RootDisk") == AM_EXIT_ERROR);
	CODE_IS("E_NO_MOUNTPOINT");
	OK(am_rec_read(&g_c, "RootDisk", &w) != 0);

	/* eject 名字白名单：路径/控制/空 → usage 拒 */
	OK(t_eject(&g_c, "../escape") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	OK(t_eject(&g_c, "a/b") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	OK(t_eject(&g_c, "") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	OK(t_eject(&g_c, ".x") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	/* 非 setuid（euid != 0）→ error */
	g_log.fake_uid = 1000;
	g_log.fake_euid = 1000;
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_NOT_SETUID");
}

/* =========================================================================
 * §5.1-7 注册表 .rec 读写与清理
 * ========================================================================= */
static void test_rec_io(void)
{
	struct am_rec w, r;
	char p[4096];

	fixture_reset();
	memset(&w, 0, sizeof(w));
	snprintf(w.name, sizeof(w.name), "UDisk");
	snprintf(w.dev, sizeof(w.dev), "sdb1");
	snprintf(w.majmin, sizeof(w.majmin), "8:49");
	w.uid = 1000;
	w.gid = 1000;
	snprintf(w.fstype, sizeof(w.fstype), "vfat");
	w.seat = 1;
	OK(am_rec_write(&g_c, &w) == 0);
	OK(am_rec_read(&g_c, "UDisk", &r) == 0);
	OK(strcmp(r.dev, "sdb1") == 0 && strcmp(r.majmin, "8:49") == 0);
	OK(r.uid == 1000 && r.gid == 1000 && r.seat == 1);
	OK(strcmp(r.fstype, "vfat") == 0);
	OK(r.mp_dev == 0 && r.mp_ino == 0);	/* 未带身份 = 0 */
	/* R1：挂载点目录身份随记录落盘、读回 */
	OK(am_rec_delete(&g_c, "UDisk") == 0);
	w.mp_dev = 0x123456789aULL;
	w.mp_ino = 0xfedcba9876543210ULL;
	OK(am_rec_write(&g_c, &w) == 0);
	OK(am_rec_read(&g_c, "UDisk", &r) == 0);
	OK(r.mp_dev == 0x123456789aULL);
	OK(r.mp_ino == 0xfedcba9876543210ULL);
	snprintf(p, sizeof(p), "%s/UDisk.rec", g_reg);
	{
		/* 记录正文：两行新字段在末尾，旧行原样 */
		char body[AM_REC_MAX];
		int (*rf)(const char *, char *, size_t) =
			am_libc_syscalls.read_file;

		OK(rf(p, body, sizeof(body)) == 0);
		OK(strstr(body, "version=1\nname=UDisk\ndev=sdb1\n") == body);
		OK(strstr(body,
			  "\nmpdev=78187493530\nmpino=18364758544493064720\n")
		   != NULL);
	}
	/* O_EXCL：重复写拒绝 */
	OK(am_rec_write(&g_c, &w) != 0);
	/* 缺失读失败 */
	OK(am_rec_read(&g_c, "NoSuch", &r) != 0);
	/* 内容与文件名互证：篡改 name 行 → 读拒 */
	write_file(p, "version=1\nname=Liar\ndev=sdb1\nmajmin=8:49\n"
		   "uid=1000\ngid=1000\nfstype=vfat\nseat=1\n");
	OK(am_rec_read(&g_c, "UDisk", &r) != 0);
	/* 坏版本号 → 读拒 */
	write_file(p, "version=2\nname=UDisk\n");
	OK(am_rec_read(&g_c, "UDisk", &r) != 0);
	/* 删除 + 再读失败 + 再删幂等 */
	OK(am_rec_delete(&g_c, "UDisk") == 0);
	OK(am_rec_read(&g_c, "UDisk", &r) != 0);
	OK(am_rec_delete(&g_c, "UDisk") == 0);
	/* 非法名直接拒 */
	OK(am_rec_read(&g_c, "a/b", &r) != 0);
	{
		struct am_rec bad;

		memset(&bad, 0, sizeof(bad));
		snprintf(bad.name, sizeof(bad.name), "../x");
		OK(am_rec_write(&g_c, &bad) != 0);
	}
}

/* =========================================================================
 * 流级：mount 成功/幂等/enabled=0/坏 conf/失败回滚/拒绝面/
 *       席位 conf 兜底/拔盘清理
 * ========================================================================= */
static void test_mount_flow(void)
{
	char p[4096];
	char sdd1_tgt[4096], sdd1_name[AM_NAME_MAX];
	struct am_mi_entry hit;

	sdd1_tgt[0] = '\0';
	fixture_reset();
	/* sdb1（8:49，可移动，vfat 中文卷标）走全程 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();

	/* 成功挂载：探测命中席位（注入桩默认 uid 1000）→ uid=1000 挂载 */
	{
		struct am_rec r;
		struct stat st;
		char recname[AM_NAME_MAX];
		int fds0 = g_kfd_n;
		int rc = t_mount(&g_c, "sdb1");
		CODE_IS("OK");

		OK(rc == AM_EXIT_OK);
		OK(g_log.n_mount == 1);
		OK(strcmp(g_log.last_mount_fs, "vfat") == 0);
		OK(g_log.last_mount_flags ==
		   (MS_NOSUID | MS_NODEV | MS_NOEXEC));
		OK(strcmp(g_log.last_mount_data,
			  "uid=1000,gid=1000,umask=077,utf8,shortname=mixed") == 0);
		OK(strstr(g_log.last_mount_data, "uid=1000,gid=1000") != NULL);
		OK(g_log.n_rmdir == 0);
		/* 三个动词进门先 chdir("/")（上机返工三版；mount 是其中之一） */
		OK(g_log.n_chdir >= 1 && strcmp(g_log.last_chdir, "/") == 0);
		/* 注册表落地且目录真实建立（mkdir 桩转发 libc） */
		OK(lstat(g_log.last_mount_tgt, &st) == 0 &&
		   S_ISDIR(st.st_mode));
		rec_sole_name(recname);
		OK(recname[0] != '\0');
		OK(am_rec_read(&g_c, recname, &r) == 0);
		OK(r.uid == 1000 && r.seat == 1 && strcmp(r.fstype, "vfat") == 0);
		OK(r.name[0] != '.');
		OK(r.fsid != 0);	/* 三版：介质身份随记录落盘 */
		/* R1：挂载点目录身份在 mkdir 之后、mount(2) 之前记进记录，
		 * 与真实目录相符 */
		OK(r.mp_ino != 0);
		OK(r.mp_ino == (unsigned long long)st.st_ino &&
		   r.mp_dev == (unsigned long long)st.st_dev);
		/* mount 桩成功 = 设备从此挂在该路径（mountinfo 夹具随之生成） */
		OK(am_mi_find(&g_c, "8:49", NULL, &hit) == 1);
		OK(strcmp(hit.target, g_log.last_mount_tgt) == 0);
		/* 命令返回时没留下任何描述符 */
		OK(g_kfd_n == fds0);
		/* 幂等：mountinfo 里已有 8:49 → 再 mount 成功且零动作 */
		log_reset();
		as_root();
		OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(g_log.n_mount == 0);
	}
	/* 无席位不挂（上机返工三版 D5）：OK + 零动作 + 审计 skip reason=no-seat。
	 * 第二版在这里兜底成 uid=0 挂载——登录前挂上的盘席位用户读不了弹不出 */
	log_reset();
	as_root();
	g_log.probe_rc = -1;
	fixture_dev("sdb2", 8, 54, 1, UDEV_VFAT_MYDISK);
	OK(t_mount(&g_c, "sdb2") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0);
	OK(ledger_line_has("reason=no-seat", "result=skip", NULL));
	g_log.probe_rc = 0;			/* 回到默认席位 1000 */
	/* enabled=0：静默跳过（exit 0、无动作、无审计面） */
	log_reset();
	as_root();
	write_file(g_c.conf_path, "enabled = 0\n");
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0);
	write_file(g_c.conf_path, GOOD_CONF);

	/* 坏 conf：拒挂一切（exit 1） */
	log_reset();
	as_root();
	write_file(g_c.conf_path, "enabled = banana\n");
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	CODE_IS("E_CONF");
	OK(g_log.n_mount == 0);
	write_file(g_c.conf_path, GOOD_CONF);

	/* sdc1（8:50）：mount(2) 失败 → 目录回滚 + 审计 fail */
	log_reset();
	as_root();
	fixture_dev("sdc1", 8, 50, 1, UDEV_VFAT_MYDISK);
	g_log.mount_rc = -1;
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_ERROR);
	CODE_IS("E_MOUNT_FAILED");
	OK(g_log.n_mount == 1 && g_log.n_rmdir == 1);
	{
		struct stat st;

		OK(lstat(g_log.last_mount_tgt, &st) != 0);	/* 已回滚 */
	}
	OK(ledger_line_has("reason=mount-fail", "result=fail", NULL));
	g_log.mount_rc = 0;

	/* 拒绝面（sdc1 换数据）：LUKS 拒挂 exit 5；exFAT 人话拒挂 exit 5；
	 * swap 跳过 exit 0；不可移动（allow_extra 放行前）拒挂 exit 5 */
	log_reset();
	as_root();
	snprintf(p, sizeof(p), "%s/b8:50", g_c.udev_data_dir);
	write_file(p, "E:ID_FS_TYPE=crypto_LUKS\nE:ID_FS_USAGE=crypto\n");
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_DENY);
	CODE_IS("E_ENCRYPTED");
	OK(g_log.n_mount == 0);
	write_file(p, "E:ID_FS_TYPE=exfat\nE:ID_FS_USAGE=filesystem\n");
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_DENY);
	CODE_IS("E_UNSUPPORTED");
	OK(g_log.n_mount == 0);
	write_file(p, "E:ID_FS_TYPE=swap\nE:ID_FS_USAGE=other\n");
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0);
	write_file(p, UDEV_VFAT_MYDISK);
	{
		char q[4096];

		snprintf(q, sizeof(q), "%s/sdc1/removable", g_c.sys_block);
		write_file(q, "0\n");
		OK(t_mount(&g_c, "sdc1") == AM_EXIT_DENY);
		CODE_IS("E_NOT_REMOVABLE");
		OK(g_log.n_mount == 0);
		OK(ledger_line_has("reason=not-removable", "result=deny", NULL));
		/* allow_extra 放行（VM loop 通道）后成功 */
		write_file(g_c.conf_path,
			   "enabled = 1\nallow_extra = sdc1\n");
		log_reset();
		as_root();
		OK(t_mount(&g_c, "sdc1") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(g_log.n_mount == 1);
	}

	/* 设备已挂在 /media 之外（root 另挂）：拒挂 exit 5，零动作 */
	log_reset();
	as_root();
	fixture_dev("sdf1", 8, 53, 1, UDEV_VFAT_MYDISK);
	snprintf(p, sizeof(p), "%s/mnt-elsewhere", g_tmp);
	kern_mount(p, "8:53");
	OK(t_mount(&g_c, "sdf1") == AM_EXIT_DENY);
	CODE_IS("E_MOUNTED_ELSEWHERE");
	OK(g_log.n_mount == 0);
	OK(ledger_line_has("reason=mounted-elsewhere", "result=deny", NULL));

	/* ① 固定席位（conf seat_uid 非 0）优先于一切探测（上机返工三版）：
	 * 探测说 4242，仍按配置的 1000 挂 */
	log_reset();
	as_root();
	g_log.probe_rc = 0;
	g_log.probe_uid = 4242;
	g_log.probe_gid = 4242;
	write_file(g_c.conf_path,
		   "enabled = 1\nseat_uid = 1000\nallow_extra = sdc1\n");
	{
		struct am_rec r;

		/* 换一台 sdd1（8:51）走固定席位面，避免与上面干扰 */
		fixture_dev("sdd1", 8, 51, 1, UDEV_VFAT_MYDISK);
		log_reset();
		as_root();
		OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(g_log.n_mount == 1);
		OK(strstr(g_log.last_mount_data, "uid=1000,gid=1000") != NULL);
		snprintf(sdd1_tgt, sizeof(sdd1_tgt), "%.4095s",
		 g_log.last_mount_tgt);
		base_of(sdd1_tgt, sdd1_name);
		OK(am_rec_read(&g_c, sdd1_name, &r) == 0);
		OK(r.uid == 1000 && r.seat == 1);
	}
	/* 探测（来源②的桩）：conf seat_uid=0（自动探测）时按探测到的挂 */
	log_reset();
	as_root();
	g_log.probe_rc = 0;
	g_log.probe_uid = 4242;
	g_log.probe_gid = 4242;
	write_file(g_c.conf_path, GOOD_CONF);
	fixture_dev("sde1", 8, 52, 1, UDEV_VFAT_MYDISK);
	OK(t_mount(&g_c, "sde1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(strstr(g_log.last_mount_data, "uid=4242,gid=4242") != NULL);
	g_log.probe_rc = 0;
	g_log.probe_uid = 1000;
	g_log.probe_gid = 1000;

	/* 拔盘清理：sdd1 设备消失 → umount2(MNT_DETACH) + 父目录 fd 手法
	 * 删目录 + 删记录（R1：全程不持挂载点描述符） */
	{
		fixture_dev_gone("sdd1");
		log_reset();
		as_root();
		OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(g_log.n_umount == 1);
		OK(g_log.last_umount_flags == (int)MNT_DETACH);
		OK(g_log.self_fds_at_umount == 0);
		OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
		OK(!rec_exists(sdd1_name));		/* 记录已删 */
		OK(!path_is_dir(sdd1_tgt));		/* 目录已删 */
		OK(kern_top(sdd1_tgt, NULL) != 0);	/* 模型里也卸了 */
		OK(ledger_line_has("remove dev=sdd1", "result=ok", NULL));
	}
	/* 设备消失且无记录：安静成功 */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 0);
}

/* =========================================================================
 * eject 流（手摆夹具）：忙 / 成功 / 无记录 / 其它系统错误
 * ========================================================================= */
static void test_eject_flow(void)
{
	char mp[4096];
	struct am_rec w;
	struct stat st;

	fixture_reset();
	media_path(mp, sizeof(mp), "UDisk");
	OK(mkdir(mp, 0755) == 0);
	write_rec("UDisk", "sdb1", "8:49", 1000, mp);
	kern_mount(mp, "8:49");

	/* EBUSY（别的进程开着盘里的文件）：退 16；不删目录不删记录 */
	log_reset();
	as_seat();
	g_log.foreign_busy = 1;
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_BUSY);
	CODE_IS("E_BUSY");
	OK(g_log.n_rmdir == 0 && g_log.n_unlinkat == 0);
	OK(am_rec_read(&g_c, "UDisk", &w) == 0);	/* 记录还在 */
	OK(kern_top(mp, NULL) == 0);			/* 还挂着 */

	/* 成功：umount2(路径,0) 一次 → unlinkat + 删记录 + exit 0 */
	g_log.foreign_busy = 0;
	log_reset();
	as_seat();
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 1 && g_log.last_umount_flags == 0);
	OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
	OK(am_rec_read(&g_c, "UDisk", &w) != 0);
	OK(lstat(mp, &st) != 0);			/* 目录已删 */
	/* 无记录 eject → error */
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_NO_RECORD");

	/* 其它系统错误（EIO）：退 1，记录与目录保留，审计 fail */
	OK(mkdir(mp, 0755) == 0);
	write_rec("UDisk", "sdb1", "8:49", 1000, mp);
	kern_mount(mp, "8:49");
	log_reset();
	as_seat();
	g_log.umount_force = 1;
	g_log.umount_rc = -1;
	g_log.umount_errno = EIO;
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_UMOUNT_FAILED");
	OK(am_rec_read(&g_c, "UDisk", &w) == 0);
	OK(lstat(mp, &st) == 0);
	OK(kern_top(mp, NULL) == 0);
	OK(ledger_line_has("eject name=UDisk", "result=fail", NULL));
}

/* =========================================================================
 * R 组共用：用真实 mount 流程挂上 sdb1，回填挂载点路径与记录名
 * ========================================================================= */
static void mount_sdb1(char tgt[4096], char name[AM_NAME_MAX])
{
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(tgt, 4096, "%.4095s", g_log.last_mount_tgt);
	base_of(tgt, name);
}

/* =========================================================================
 * R1（评审 F1/F5）：eject 不自绊——内核模型下「没人开文件就退 0」
 * ========================================================================= */
static void test_r1_kernel_busy(void)
{
	char tgt[4096], name[AM_NAME_MAX], mm[32], msg[8192];
	char a[160], p[4096], victim[320];
	ino_t ino0;
	struct stat st;
	int fds0;

	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	/* 席位用户的盘：记录归 uid 1000，席位才弹得动（VM 同款形态） */
	write_file(g_c.conf_path, "enabled = 1\nseat_uid = 1000\n");

	/* 模型自检（证明这个桩不是摆设）：严格卸载时只要本进程在挂载点上
	 * 持有一个描述符，内核模型就给 EBUSY——这正是 x1 旧代码的处境 */
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	log_reset();
	as_seat();
	g_log.inject_self_fd = 1;
	OK(t_eject(&g_c, name) == AM_EXIT_BUSY);
	CODE_IS("E_BUSY");
	OK(g_log.n_ebusy == 1 && g_log.self_fds_at_umount == 1);
	OK(rec_exists(name));
	OK(path_is_dir(tgt));
	OK(kern_top(tgt, NULL) == 0);

	/* (a) 无任何打开：席位用户 eject 退 0；全程没在挂载点上开过描述符 */
	log_reset();
	as_seat();
	snprintf(g_log.watch_path, sizeof(g_log.watch_path), "%.4095s",
		 tgt);
	fds0 = g_kfd_n;
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 1 && g_log.last_umount_flags == 0);
	OK(g_log.self_fds_at_umount == 0);		/* 卸载时刻零描述符 */
	OK(g_log.n_ebusy == 0);
	OK(g_log.watch_opens == 0);			/* 连开都没开过 */
	OK(g_log.n_open_dir == 1);
	OK(strcmp(g_log.last_open_dir, g_media) == 0);	/* 开的是父目录 */
	OK(g_kfd_n == fds0);				/* 没漏 fd */
	OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
	OK(strcmp(g_log.last_unlinkat, name) == 0);
	OK(!path_is_dir(tgt));
	OK(!rec_exists(name));
	OK(kern_top(tgt, NULL) != 0);
	OK(ledger_line_has(a, "result=ok", NULL));

	/* (b) 别的进程开着盘里的文件：退 16、人话正确、记录与目录保留；
	 *    那个进程结束后 eject 成功 */
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	log_reset();
	as_seat();
	g_log.foreign_busy = 1;
	cap_begin();
	OK(t_eject(&g_c, name) == AM_EXIT_BUSY);
	CODE_IS("E_BUSY");
	cap_end(msg, sizeof(msg));
	OK(strstr(msg, "正在使用") != NULL);
	OK(g_log.n_umount == 1 && g_log.self_fds_at_umount == 0);
	OK(g_log.n_unlinkat == 0 && g_log.n_rmdir == 0);
	OK(rec_exists(name));
	OK(path_is_dir(tgt));
	OK(kern_top(tgt, NULL) == 0);
	OK(ledger_line_has(a, "result=busy", NULL));
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(!path_is_dir(tgt) && !rec_exists(name));

	/* (c) 挂在该路径上的是别的设备（root 另挂的）：拒绝、不调 umount2 */
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	OK(kern_unmount(tgt) == 0);
	kern_mount(tgt, "7:1");
	log_reset();
	as_seat();
	cap_begin();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_DEVICE_MISMATCH");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 0);
	OK(g_log.n_unlinkat == 0 && g_log.n_rmdir == 0 && g_log.n_unlink == 0);
	OK(strstr(msg, "不是本程序为它登记的设备") != NULL);
	OK(rec_exists(name));
	OK(path_is_dir(tgt));
	OK(kern_top(tgt, mm) == 0 && strcmp(mm, "7:1") == 0);
	OK(ledger_line_has(a, "reason=device-mismatch", "result=fail"));
	OK(kern_unmount(tgt) == 0);
	/* (c2) 叠挂：自己的在下面、别人的在上面 → 同样拒绝 */
	kern_mount(tgt, "8:49");
	kern_mount(tgt, "7:1");
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_DEVICE_MISMATCH");
	OK(g_log.n_umount == 0 && g_log.n_unlinkat == 0);
	OK(rec_exists(name));
	OK(kern_unmount(tgt) == 0);
	OK(kern_unmount(tgt) == 0);
	/* (c3) 挂载表读不到：无法核对 → 拒绝（不把「读不到」当「没挂」） */
	kern_mount(tgt, "8:49");
	OK(unlink(g_c.mntinfo) == 0);
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_DEVICE_MISMATCH");
	OK(g_log.n_umount == 0);
	OK(g_log.n_unlinkat == 0 && g_log.n_unlink == 0);
	OK(rec_exists(name));
	OK(path_is_dir(tgt));
	OK(kern_unmount(tgt) == 0);		/* 顺手把 mountinfo 夹具写回来 */

	/* (d) 父目录 fd 路径下的身份对账与删除
	 * d1 身份相符 → unlinkat(AT_REMOVEDIR) 删目录（(a) 已证） */
	mp_take(tgt);				/* 清掉上一段留下的目录与记录 */
	snprintf(p, sizeof(p), "%.240s/%.63s.rec", g_reg, name);
	OK(unlink(p) == 0);
	/* d2 卸载窗口内目录被换：卸载照做，换进来的目录保留，陈旧记录清理 */
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	OK(stat(tgt, &st) == 0);
	ino0 = st.st_ino;
	log_reset();
	as_seat();
	g_log.swap_on_umount = 1;
	cap_begin();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_IDENTITY_CHANGED");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 1);
	OK(g_log.n_unlinkat == 0 && g_log.n_rmdir == 0);
	OK(lstat(tgt, &st) == 0 && st.st_ino != ino0);	/* 换进来的保留 */
	OK(!rec_exists(name));
	OK(kern_top(tgt, NULL) != 0);		/* 确实卸掉了 */
	OK(strstr(msg, "卸载窗口内挂载点被更换") != NULL);
	OK(ledger_line_has(a, "reason=identity-changed", "result=fail"));
	mp_take(tgt);
	/* d3 挂载点目录已不在：不卸载，清记录 */
	mount_sdb1(tgt, name);
	OK(kern_unmount(tgt) == 0);
	mp_take(tgt);
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_NO_MOUNTPOINT");
	OK(g_log.n_umount == 0 && g_log.n_unlinkat == 0);
	OK(!rec_exists(name));
	/* d4 挂载点位置成了符号链接：拒绝，不卸载、不删、不跟随 */
	snprintf(victim, sizeof(victim), "%s/victim", g_tmp);
	OK(mkdir(victim, 0755) == 0);
	snprintf(p, sizeof(p), "%s/keep", victim);
	write_file(p, "x");
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	OK(kern_unmount(tgt) == 0);
	mp_take(tgt);
	OK(symlink(victim, tgt) == 0);
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_NOT_DIR");
	OK(g_log.n_umount == 0);
	OK(g_log.n_unlinkat == 0 && g_log.n_rmdir == 0);
	OK(g_log.n_unlink == 0);
	OK(rec_exists(name));
	OK(lstat(tgt, &st) == 0 && S_ISLNK(st.st_mode));
	OK(lstat(p, &st) == 0);			/* 受害目录里的东西没被动 */
	OK(ledger_line_has(a, "reason=dest-not-dir", "result=fail"));
	OK(unlink(tgt) == 0);
	OK(unlink(p) == 0);
	OK(rmdir(victim) == 0);

	/* (e) remove 分支（MNT_DETACH）同一手法：把它也按严格口径判忙，
	 *    清理照样成功 → 卸载时刻挂载点上零描述符 */
	snprintf(p, sizeof(p), "%.240s/%.63s.rec", g_reg, name);
	OK(unlink(p) == 0);
	mount_sdb1(tgt, name);
	fixture_dev_gone("sdb1");
	log_reset();
	as_root();
	g_log.detach_is_strict = 1;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 1);
	OK(g_log.last_umount_flags == (int)MNT_DETACH);
	OK(g_log.self_fds_at_umount == 0 && g_log.n_ebusy == 0);
	OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
	OK(!path_is_dir(tgt) && !rec_exists(name));
	OK(ledger_line_has("remove dev=sdb1", "result=ok", NULL));
	/* e2 卸载后目录不是我们的：卸载照做，目录保留，记录清理 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	mount_sdb1(tgt, name);
	OK(stat(tgt, &st) == 0);
	ino0 = st.st_ino;
	fixture_dev_gone("sdb1");
	log_reset();
	as_root();
	g_log.swap_on_umount = 1;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 1);
	OK(g_log.n_unlinkat == 0 && g_log.n_rmdir == 0);
	OK(lstat(tgt, &st) == 0 && st.st_ino != ino0);
	OK(!rec_exists(name));
	OK(ledger_line_has("remove dev=sdb1", "reason=identity-changed",
			   "result=fail"));
	mp_take(tgt);
	/* e3 底层目录非空：卸载照做，目录与记录都保留，退 1 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	mount_sdb1(tgt, name);
	snprintf(p, sizeof(p), "%.4090s/keep", tgt);
	write_file(p, "x");
	fixture_dev_gone("sdb1");
	log_reset();
	as_root();
	cap_begin();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	CODE_IS("E_CLEANUP_FAILED");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 1);
	OK(g_log.n_unlinkat == 1);		/* 试过一次，ENOTEMPTY */
	OK(path_is_dir(tgt) && rec_exists(name));
	OK(strstr(msg, "清理失败") != NULL);
	/* 文件拿走后，下一次清理就能收口 */
	OK(unlink(p) == 0);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 0);
	OK(g_log.n_unlinkat == 1);
	OK(!path_is_dir(tgt) && !rec_exists(name));

	/* (f) 已不在挂载态：不调 umount2；空目录一并收拾；非空则都保留 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	mount_sdb1(tgt, name);
	snprintf(a, sizeof(a), "eject name=%.63s", name);
	OK(kern_unmount(tgt) == 0);		/* 被别人卸掉 */
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_NOT_MOUNTED");	/* x1 契约：退 1 */
	OK(g_log.n_umount == 0);
	OK(g_log.n_unlinkat == 1);
	OK(!path_is_dir(tgt) && !rec_exists(name));
	OK(ledger_line_has(a, "reason=not-mounted", "result=skip"));
	mount_sdb1(tgt, name);
	OK(kern_unmount(tgt) == 0);
	snprintf(p, sizeof(p), "%.4090s/keep", tgt);
	write_file(p, "x");
	log_reset();
	as_seat();
	cap_begin();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_NOT_MOUNTED");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 0 && g_log.n_unlinkat == 1);
	OK(path_is_dir(tgt) && rec_exists(name));
	OK(strstr(msg, "非空") != NULL);
	OK(unlink(p) == 0);
}

/* =========================================================================
 * R2：陈旧记录不再留下永久的空目录（清扫 sweep_cb + 拔盘分支 clean_cb）
 * ========================================================================= */
static void test_r2_stale_dir(void)
{
	char t1[4096], t2[4096], t3[4096], alt[4096];
	char n1[AM_NAME_MAX], n2[AM_NAME_MAX], n3[AM_NAME_MAX];
	char p[4096], msg[8192];

	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	fixture_dev("sdc1", 8, 50, 1, UDEV_VFAT_DISKB);
	fixture_dev("sdd1", 8, 51, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);

	/* ① 清扫：记录在、空目录在、未挂载（被 root 手工 umount）→ 下一次
	 *   mount 流程把目录与记录一起清掉，删目录走 unlinkat */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(t1, sizeof(t1), "%.4095s", g_log.last_mount_tgt);
	base_of(t1, n1);
	OK(kern_unmount(t1) == 0);		/* 别人卸的，本程序不知情 */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_OK);
	CODE_IS("OK");	/* 另一台盘插入 */
	snprintf(t2, sizeof(t2), "%.4095s", g_log.last_mount_tgt);
	base_of(t2, n2);
	OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
	OK(!path_is_dir(t1));			/* R2：空目录被删 */
	OK(!rec_exists(n1));			/* 记录被删 */
	OK(path_is_dir(t2) && rec_exists(n2));	/* 在用的不动 */
	OK(strcmp(t2, t1) != 0);

	/* ② 仍在挂载的记录：目录当然不动 */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");	/* 只为触发一次清扫 */
	OK(g_log.n_unlinkat == 0 && g_log.n_unlink == 0);
	OK(path_is_dir(t2) && rec_exists(n2));

	/* ③ 目录非空：目录与记录都保留，stderr 说明「非空」；清空后下次收口 */
	OK(kern_unmount(t2) == 0);
	snprintf(p, sizeof(p), "%.4090s/keep", t2);
	write_file(p, "x");
	log_reset();
	as_root();
	cap_begin();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");
	cap_end(msg, sizeof(msg));
	OK(strstr(msg, "非空") != NULL);
	OK(path_is_dir(t2) && rec_exists(n2));
	OK(unlink(p) == 0);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_unlinkat == 1);
	OK(!path_is_dir(t2) && !rec_exists(n2));

	/* ④ 目录已经不在：只剩记录，删记录（原行为不变，不动目录接口） */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(t1, sizeof(t1), "%.4095s", g_log.last_mount_tgt);
	base_of(t1, n1);
	OK(kern_unmount(t1) == 0);
	mp_take(t1);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(!rec_exists(n1));
	OK(g_log.n_unlinkat == 0);

	/* ⑤ 拔盘分支：设备没了、盘也没挂、空目录在 → 一起清，退 0 */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(t3, sizeof(t3), "%.4095s", g_log.last_mount_tgt);
	base_of(t3, n3);
	OK(kern_unmount(t3) == 0);
	fixture_dev_gone("sdd1");
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_umount == 0);		/* 没挂就不卸 */
	OK(g_log.n_unlinkat == 1 && g_log.n_rmdir == 0);
	OK(!path_is_dir(t3) && !rec_exists(n3));

	/* ⑥ 拔盘分支遇非空目录：目录与记录都保留，退 1（清理未完成） */
	fixture_dev("sdd1", 8, 51, 1, UDEV_VFAT_MYDISK);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(t3, sizeof(t3), "%.4095s", g_log.last_mount_tgt);
	base_of(t3, n3);
	OK(kern_unmount(t3) == 0);
	snprintf(p, sizeof(p), "%.4090s/keep", t3);
	write_file(p, "x");
	fixture_dev_gone("sdd1");
	log_reset();
	as_root();
	cap_begin();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_ERROR);
	CODE_IS("E_CLEANUP_FAILED");
	cap_end(msg, sizeof(msg));
	OK(strstr(msg, "非空") != NULL);
	OK(path_is_dir(t3) && rec_exists(n3));
	OK(unlink(p) == 0);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(!path_is_dir(t3) && !rec_exists(n3));

	/* ⑦ 换版前留下的旧记录（无身份字段）+ 空目录 → 弱对账也收口 */
	write_rec("OldRec", "sde1", "8:52", 1000, NULL);
	media_path(p, sizeof(p), "OldRec");
	OK(mkdir(p, 0755) == 0);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(!path_is_dir(p));
	OK(!rec_exists("OldRec"));

	/* ⑧ 目录不是登记的那一个（身份不符）：目录保留，陈旧记录清理 */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(t1, sizeof(t1), "%.4095s", g_log.last_mount_tgt);
	base_of(t1, n1);
	OK(kern_unmount(t1) == 0);
	/* 同名、新 inode：另建再顶上去（rmdir+mkdir 在 ext4 上会立刻复用
	 * inode 号，冒充不出「换了目录」）。原目录带着所有权标记（非空），
	 * rename 盖不上去：先挪走收掉，再顶新的。 */
	snprintf(alt, sizeof(alt), "%.4000s.swapped", t1);
	snprintf(p, sizeof(p), "%.4000s.replaced", t1);
	OK(mkdir(alt, 0755) == 0);
	OK(rename(t1, p) == 0);
	OK(rename(alt, t1) == 0);
	{
		char mk[4200];

		snprintf(mk, sizeof(mk), "%s/%s", p, AM_MOUNT_MARKER);
		OK(unlink(mk) == 0 || errno == ENOENT);
	}
	OK(rmdir(p) == 0);
	log_reset();
	as_root();
	cap_begin();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);
	CODE_IS("OK");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_unlinkat == 0);
	OK(path_is_dir(t1));
	OK(!rec_exists(n1));
	OK(strstr(msg, "身份不符") != NULL);
	mp_take(t1);
}

/* =========================================================================
 * R4（评审 F6）：席位进程按 /proc/<pid>/exe 基名识别，不看 cmdline
 * ========================================================================= */
static void fake_proc_proc(const char *root, const char *pid,
			   const char *exe_target, const char *cmdline,
			   unsigned int uid, unsigned int gid)
{
	char p[4096], body[256];

	snprintf(p, sizeof(p), "%.300s/%.32s", root, pid);
	OK(mkdir(p, 0755) == 0);
	snprintf(body, sizeof(body),
		 "Name:\tfake\nState:\tS (sleeping)\n"
		 "Uid:\t%u %u %u %u\nGid:\t%u %u %u %u\n",
		 uid, uid, uid, uid, gid, gid, gid, gid);
	snprintf(p, sizeof(p), "%.300s/%.32s/status", root, pid);
	write_file(p, body);
	snprintf(p, sizeof(p), "%.300s/%.32s/cmdline", root, pid);
	write_file(p, cmdline);
	if (exe_target) {
		snprintf(p, sizeof(p), "%.300s/%.32s/exe", root, pid);
		OK(symlink(exe_target, p) == 0);
	}
}

static void test_r4_seat_exe(void)
{
	char root[320], p[4096];
	unsigned int uid, gid;

	fixture_reset();
	snprintf(root, sizeof(root), "%s/proc", g_tmp);
	OK(mkdir(root, 0755) == 0);

	/* 纯函数面（三版：按完整路径认——comm 被截成 15 个字符，认不了全名；
	 * 旧基名认法废弃，这些形态一律不算） */
	OK(am_exe_is_desktop(AM_DESKTOP_EXE) == 1);
	OK(am_exe_is_desktop("/usr/local/bin/aik-desktop-graphics") == 0);
	OK(am_exe_is_desktop("aik-desktop-graphics") == 0);
	OK(am_exe_is_desktop("/opt/x/aik-desktop-graphics") == 0);
	OK(am_exe_is_desktop("/usr/bin/aik-desktop-graphicsd") == 0);
	OK(am_exe_is_desktop("/usr/bin/sleep") == 0);
	OK(am_exe_is_desktop("") == 0);
	OK(am_exe_is_desktop(NULL) == 0);

	/* 只有 argv[0] 装得像、exe 是别的程序 → 不算（R4 的核心断言） */
	fake_proc_proc(root, "4200", "/usr/bin/sleep", "aik-desktop-graphics",
		       4242, 4242);
	uid = 777;
	gid = 777;
	OK(am_seat_scan_root(root, &uid, &gid) == -1);
	OK(uid == 777 && gid == 777);		/* 没找到就不回填 */

	/* 真桌面进程：exe 完整路径对上（哪怕 argv[0] 被改过）→ 取它的 uid/gid */
	fake_proc_proc(root, "4100", AM_DESKTOP_EXE,
		       "./aikdg", 1000, 942);
	/* 名字只差后缀的别的程序 → 不算 */
	fake_proc_proc(root, "4300", "/usr/bin/aik-desktop-graphicsd",
		       "aik-desktop-graphics", 4321, 4321);
	/* exe 读不到（内核线程/别的用户的进程）→ 跳过 */
	fake_proc_proc(root, "4400", NULL, "aik-desktop-graphics", 4444, 4444);
	uid = 0;
	gid = 0;
	OK(am_seat_scan_root(root, &uid, &gid) == 0);
	OK(uid == 1000 && gid == 942);
	/* status 读不到 → 这一条不算 */
	snprintf(p, sizeof(p), "%s/4100/status", root);
	OK(unlink(p) == 0);
	OK(am_seat_scan_root(root, &uid, &gid) == -1);
	/* 目录不在 → 未找到 */
	OK(am_seat_scan_root("/nonexistent-am-unit-proc", &uid, &gid) == -1);
	OK(am_seat_scan_root("", &uid, &gid) == -1);
	OK(am_seat_scan_root(NULL, &uid, &gid) == -1);
}

/* =========================================================================
 * R5（评审 F7）：conf seat_uid 范围检查，越界视为未设置
 * ========================================================================= */
static void test_r5_conf_seat_uid(void)
{
	struct am_conf cf;
	struct am_rec r;
	char recname[AM_NAME_MAX];
	int rc;

	fixture_reset();
#define SEAT(text, want_rc, want_uid)					\
	do {								\
		write_file(g_c.conf_path, "enabled = 1\n" text "\n");	\
		rc = am_conf_load(g_c.conf_path, &cf);			\
		OK(rc == (want_rc) && cf.seat_uid == (want_uid));	\
	} while (0)
	SEAT("seat_uid = 0", 0, 0);
	SEAT("seat_uid = 1000", 0, 1000);
	SEAT("seat_uid = 4294967294", 0, 4294967294u);	/* uid_t 上限内 */
	/* 越界：按未设置处理（0=自动探测），不整份 conf 拒 */
	SEAT("seat_uid = 4294967295", 0, 0);		/* (uid_t)-1，无效 uid */
	SEAT("seat_uid = 4294967296", 0, 0);		/* 截断成 0 的那种 */
	SEAT("seat_uid = 99999999999999999999", 0, 0);	/* strtoul 报 ERANGE */
	SEAT("seat_uid = 18446744073709551615", 0, 0);
	/* 语法坏值：仍是整份 conf 拒（原语义） */
	SEAT("seat_uid = abc", -1, 0);
	SEAT("seat_uid = -1", -1, 0);
	SEAT("seat_uid = 1000x", -1, 0);
	SEAT("seat_uid = +1000", -1, 0);
	SEAT("seat_uid = ", -1, 0);
#undef SEAT

	/* 流级：越界值视为未设置（0=自动探测）→ 按探测到的席位（桩 4242）
	 * 挂，绝不是 uid=4294967295 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path,
		   "enabled = 1\nseat_uid = 99999999999999999999\n");
	log_reset();
	as_root();
	g_log.probe_rc = 0;
	g_log.probe_uid = 4242;
	g_log.probe_gid = 4242;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(strstr(g_log.last_mount_data, "uid=4242,gid=4242") != NULL);
	OK(strstr(g_log.last_mount_data, "uid=4294967295") == NULL);
	rec_sole_name(recname);
	OK(am_rec_read(&g_c, recname, &r) == 0 && r.uid == 4242);
}

/* =========================================================================
 * R6（评审 F8）：读小文件循环 read 到 EOF 或上限
 * ========================================================================= */
static void test_r6_read_file_loop(void)
{
	int (*rf)(const char *, char *, size_t) = am_libc_syscalls.read_file;
	static char big[100000], buf[100000], small[1000];
	char p[4096], fifo[4096];
	pid_t pid;
	int st = 0, rc;

	fixture_reset();
	OK(rf != NULL);
	memset(big, 'x', sizeof(big) - 1);
	big[sizeof(big) - 1] = '\0';
	/* 上限之内：整份读全（多出的一块留 NUL） */
	snprintf(p, sizeof(p), "%s/big.txt", g_tmp);
	write_file(p, big);			/* 99999 字节 */
	memset(buf, 0, sizeof(buf));
	OK(rf(p, buf, sizeof(buf)) == 0);
	OK(strlen(buf) == sizeof(big) - 1);
	/* 撞上限：读到 cap-1 为止，不越界、不丢 NUL */
	memset(small, 'y', sizeof(small));
	OK(rf(p, small, sizeof(small)) == 0);
	OK(strlen(small) == sizeof(small) - 1);
	/* 空文件 / 缺失 / 目录 */
	snprintf(p, sizeof(p), "%s/empty.txt", g_tmp);
	write_file(p, "");
	buf[0] = 'q';
	OK(rf(p, buf, sizeof(buf)) == 0 && buf[0] == '\0');
	OK(rf("/nonexistent-am-unit-file", buf, sizeof(buf)) == -1);
	OK(rf(g_tmp, buf, sizeof(buf)) == -1);	/* read(2) 对目录 → EISDIR */
	/* 短读：管道一次只给一段——循环到 EOF 才算读完 */
	snprintf(fifo, sizeof(fifo), "%s/pipe", g_tmp);
	OK(mkfifo(fifo, 0600) == 0);
	pid = fork();
	OK(pid >= 0);
	if (pid == 0) {
		int wfd = open(fifo, O_WRONLY);	/* 阻塞到读端打开 */

		if (wfd < 0)
			_exit(3);
		if (write(wfd, "hello", 5) != 5)
			_exit(4);
		usleep(300000);		/* 第一段先到，第二段隔 300ms */
		if (write(wfd, " world", 6) != 6)
			_exit(5);
		close(wfd);
		_exit(0);
	}
	if (pid > 0) {
		memset(buf, 0, sizeof(buf));
		rc = rf(fifo, buf, sizeof(buf));	/* open 阻塞到写端打开 */
		OK(rc == 0);
		OK(strcmp(buf, "hello world") == 0);
		OK(waitpid(pid, &st, 0) == pid);
		OK(WIFEXITED(st) && WEXITSTATUS(st) == 0);
	}
}

/* =========================================================================
 * R7（评审 F4）：读 .rec 带 O_NOFOLLOW（最终组件），目录级链接照常可穿
 * ========================================================================= */
static void test_r7_rec_nofollow(void)
{
	struct am_rec r;
	struct am_ctx c2;
	char p[4096], q[4096];
	int (*rf)(const char *, char *, size_t) = am_libc_syscalls.read_file;

	fixture_reset();
	write_rec("Real", "sdb1", "8:49", 1000, NULL);
	OK(am_rec_read(&g_c, "Real", &r) == 0);		/* 真文件：读得到 */
	/* 符号链接记录：拒（即便目标内容完全合法） */
	snprintf(p, sizeof(p), "%s/linksrc.txt", g_tmp);
	write_file(p, "version=1\nname=Link\ndev=sdb1\nmajmin=8:49\n"
		   "uid=1000\ngid=1000\nfstype=vfat\nseat=1\n");
	snprintf(q, sizeof(q), "%s/Link.rec", g_reg);
	OK(symlink(p, q) == 0);
	OK(rf(q, (char[64]){ 0 }, 64) == -1);	/* 生产读函数：ELOOP */
	OK(am_rec_read(&g_c, "Link", &r) != 0);
	OK(unlink(q) == 0);
	/* 注册表目录本身经符号链接到达：O_NOFOLLOW 只管最终组件，照常读 */
	snprintf(q, sizeof(q), "%s/reglink", g_tmp);
	OK(symlink(g_reg, q) == 0);
	memcpy(&c2, &g_c, sizeof(c2));
	c2.reg_dir = q;
	OK(am_rec_read(&c2, "Real", &r) == 0);
	/* sysfs 夹具同款：<dev> 是目录链接，读 <dev>/dev 要通 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	{
		char body[64];

		snprintf(p, sizeof(p), "%.300s/sdb1/dev", g_c.sys_block);
		OK(rf(p, body, sizeof(body)) == 0);
		OK(strcmp(body, "8:49\n") == 0);
	}
	OK(am_dev_chain_check(&g_c, "sdb1", (char[32]){ 0 }, 32) == 0);
}

/* =========================================================================
 * R9（评审 F12）：审计回退不再有「席位影子写」——非特权形态不落盘，
 *     特权形态只写 root 账本；任何形态都不碰 HOME
 * ========================================================================= */
static void test_r9_audit_no_home_shadow(void)
{
	char home[320], shadow[4096], p[4096];
	struct stat st;

	fixture_reset();
	/* HOME 指进夹具：旧代码若还在写影子副本，只会写到夹具里（可断言、
	 * 不污染真实家目录） */
	snprintf(home, sizeof(home), "%s/home/user", g_tmp);
	snprintf(p, sizeof(p), "%s/home", g_tmp);
	OK(mkdir(p, 0755) == 0);
	OK(mkdir(home, 0755) == 0);
	OK(setenv("HOME", home, 1) == 0);
	snprintf(shadow, sizeof(shadow), "%s/.aikernel", home);

	/* 非特权形态（euid!=0）发一行审计：不落盘，行入 stderr */
	log_reset();
	g_log.fake_euid = 1000;
	cap_begin();
	am_audit_emit(&g_c, 1000, "eject name=Unit", "fail", "user");
	cap_end(p, sizeof(p));
	OK(strstr(p, "审计行仅入 stderr") != NULL);
	OK(strstr(p, "args=eject name=Unit result=fail") != NULL);
	OK(lstat(shadow, &st) != 0);		/* 没有影子目录/文件 */
	OK(lstat(g_ledger, &st) != 0);		/* 也没冒充 root 写账本 */

	/* 特权形态（euid==0）：写 root 账本（这里是夹具路径），同样不碰 HOME */
	g_log.fake_euid = 0;
	am_audit_emit(&g_c, 0, "mount dev=sdb1", "ok", "auto");
	OK(lstat(shadow, &st) != 0);
	OK(ledger_line_has("args=mount dev=sdb1", "result=ok", NULL));
	OK(lstat(g_ledger, &st) == 0);
	OK(unsetenv("HOME") == 0);
}

/* =========================================================================
 * 光驱弹出后的「允许取出介质」与挂载点所有权标记、开机收口（行为面）
 *
 * 三件事各管各的证据：
 *   光驱判定以 sysfs 的设备类型为准（<sys_block>/<dev>/device/type = 5，
 *   SCSI 外设类型 5 = CD/DVD），不只看名字；解锁是尽力而为——失败不回滚
 *   卸载、码与审计不变，只多一行 stderr 人话；
 *   挂载点目录建好之后、mount(2) 之前放空标记文件 .aik-mount（0644），
 *   一切删挂载点目录的路径先摘标记再删（否则标记把目录占成非空）；
 *   watch 启动扫一遍 /media，六条全中（带标记、除标记为空、root 属主、
 *   不在挂载表、注册表无同名记录、名字合本产品命名规则）才收口，有一条
 *   不中就不碰。
 * ========================================================================= */

/* 给夹具设备补 sysfs 设备类型（真机在 /sys/class/block/<dev>/device/type） */
static void fixture_dev_type(const char *dev, const char *type)
{
	char p[4096], mid[512];

	snprintf(mid, sizeof(mid), "%s/devices/fake/%.200s/device", g_tmp, dev);
	OK(mkdir(mid, 0755) == 0 || errno == EEXIST);
	snprintf(p, sizeof(p), "%s/type", mid);
	write_file(p, type);
}

/* 光驱夹具：sr0（11:0，iso9660，sysfs 设备类型 5） */
static void fixture_optical(void)
{
	fixture_dev("sr0", 11, 0, 1, UDEV_ISO);
	fixture_dev_type("sr0", "5\n");
	write_file(g_c.conf_path, GOOD_CONF);
}

/* 在 /media 夹具下栽一个带所有权标记的目录 */
static void sweep_plant_marked(const char *name)
{
	char p[4096], mkp[4200];

	media_path(p, sizeof(p), name);
	OK(mkdir(p, 0755) == 0);
	snprintf(mkp, sizeof(mkp), "%s/.aik-mount", p);
	OK(close(open(mkp, O_WRONLY | O_CREAT | O_EXCL, 0644)) == 0);
}

static void test_x1_eject_unlock(void)
{
	char cap[4096], devnode[4096];
	char name[AM_NAME_MAX];

	fixture_reset();
	fixture_optical();
	snprintf(devnode, sizeof(devnode), "%s/sr0", g_c.dev_dir);

	/* 光驱弹出成功：恰解锁一次、在卸载之后，节点就是这台光驱 */
	as_root();
	OK(t_mount(&g_c, "sr0") == AM_EXIT_OK);
	CODE_IS("OK");
	rec_sole_name(name);
	log_reset();
	as_seat();
	cap_begin();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	CODE_IS("OK");
	OK(g_log.n_unlock == 1);
	OK(strcmp(g_log.last_unlock_node, devnode) == 0);
	OK(g_log.seq_unlock > g_log.seq_umount);
	/* journal 的话按型别：光驱说「可以取出光盘了」；解锁桩成功，没有失败句 */
	OK(strstr(cap, "可以取出光盘了") != NULL);
	OK(strstr(cap, "可拔出设备") == NULL);
	OK(strstr(cap, "解锁没成功") == NULL);

	/* 解锁桩失败：弹出照旧 OK、审计照旧 ok、目录照收，退出码不变，
	 * 只多一句人话进 journal */
	{
		struct stat st;
		char mp[4096];

		as_root();
		log_reset();
		OK(t_mount(&g_c, "sr0") == AM_EXIT_OK);
		CODE_IS("OK");
		rec_sole_name(name);
		media_path(mp, sizeof(mp), name);
		log_reset();
		as_seat();
		g_log.unlock_force = 1;
		g_log.unlock_force_rc = -1;
		cap_begin();
		OK(t_eject(&g_c, name) == AM_EXIT_OK);
		cap_end(cap, sizeof(cap));
		g_log.unlock_force = 0;
		CODE_IS("OK");
		OK(g_log.n_unlock == 1);
		OK(strstr(cap, "解锁没成功") != NULL);
		OK(strstr(cap, "可以取出光盘了") != NULL);
		OK(ledger_line_has("tool=automount args=eject name=", "result=ok", NULL));
		OK(lstat(mp, &st) != 0);	/* 目录照收 */
	}

	/* 普通盘（sdb1，没有 device/type 夹具）：零次解锁，文案不变 */
	{
		char name2[AM_NAME_MAX], cap2[4096];

		fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
		as_root();
		log_reset();
		OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
		CODE_IS("OK");
		rec_sole_name(name2);
		log_reset();
		as_seat();
		cap_begin();
		OK(t_eject(&g_c, name2) == AM_EXIT_OK);
		cap_end(cap2, sizeof(cap2));
		CODE_IS("OK");
		OK(g_log.n_unlock == 0);
		OK(strstr(cap2, "可拔出设备") != NULL);
		OK(strstr(cap2, "可以取出光盘了") == NULL);
		OK(strstr(cap2, "解锁没成功") == NULL);
	}

	/* 名字叫 sr7 但 sysfs 设备类型是 0（SCSI 盘）：不是光盘，零次解锁
	 * ——判定看设备类型，不只看名字 */
	{
		char name3[AM_NAME_MAX], cap3[4096];

		fixture_dev("sr7", 11, 7, 1, UDEV_ISO);
		fixture_dev_type("sr7", "0\n");
		as_root();
		log_reset();
		OK(t_mount(&g_c, "sr7") == AM_EXIT_OK);
		CODE_IS("OK");
		rec_sole_name(name3);
		log_reset();
		as_seat();
		cap_begin();
		OK(t_eject(&g_c, name3) == AM_EXIT_OK);
		cap_end(cap3, sizeof(cap3));
		CODE_IS("OK");
		OK(g_log.n_unlock == 0);
		OK(strstr(cap3, "可拔出设备") != NULL);
		OK(strstr(cap3, "可以取出光盘了") == NULL);
	}
}

static void test_x1_marker(void)
{
	char mp[4096], mkp[4200];
	struct stat st;
	char name[AM_NAME_MAX];

	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);

	/* 挂载成功：挂载点目录里有空标记文件 .aik-mount（0644）；经注入面
	 * 建的、恰一次、在 mount(2) 之前 */
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	media_path(mp, sizeof(mp), "我的U盘");
	snprintf(mkp, sizeof(mkp), "%s/%s", mp, AM_MOUNT_MARKER);
	OK(g_log.n_create_file == 1);
	OK(strcmp(g_log.last_create_file, mkp) == 0);
	OK(g_log.seq_create > 0 && g_log.seq_create < g_log.seq_mount);
	OK(lstat(mkp, &st) == 0 && S_ISREG(st.st_mode));
	OK((st.st_mode & 07777) == 0644);
	OK(st.st_size == 0);

	/* 弹出：目录连同标记一起收走（标记不挡卸载链；先摘标记再删目录） */
	rec_sole_name(name);
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_unlinkat == 1);	/* 删目录一次（父目录 fd） */
	OK(g_log.n_unlink == 2);	/* 摘标记一次 + 删注册记录一次 */
	OK(lstat(mp, &st) != 0);

	/* 手摆一个带标记的挂载点目录（记录带真实身份）：弹出成功、目录收走 */
	media_path(mp, sizeof(mp), "UDisk");
	OK(mkdir(mp, 0755) == 0);
	snprintf(mkp, sizeof(mkp), "%s/.aik-mount", mp);
	OK(close(open(mkp, O_WRONLY | O_CREAT | O_EXCL, 0644)) == 0);
	write_rec("UDisk", "sdb1", "8:49", 1000, mp);
	kern_mount(mp, "8:49");
	log_reset();
	as_seat();
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_unlinkat == 1);	/* 目录 */
	OK(g_log.n_unlink == 2);	/* 标记 + 注册记录 */
	OK(lstat(mp, &st) != 0);

	/* mount(2) 失败回滚：目录连标记一起撤掉（先摘标记再删目录） */
	log_reset();
	as_root();
	fixture_dev("sdc1", 8, 50, 1, UDEV_VFAT_DISKB);
	g_log.mount_rc = -1;
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_ERROR);
	CODE_IS("E_MOUNT_FAILED");
	OK(g_log.n_rmdir == 1);
	OK(g_log.n_unlink == 1);	/* 回滚摘标记 */
	OK(g_log.n_create_file == 1);
	{
		char q[4160];

		media_path(q, sizeof(q), "DiskB");
		OK(lstat(q, &st) != 0);			/* 目录已回滚 */
		snprintf(mkp, sizeof(mkp), "%s/.aik-mount", q);
		OK(lstat(mkp, &st) != 0);		/* 标记没有留下 */
	}
	g_log.mount_rc = 0;

	/* 回滚删目录失败（EIO/EBUSY/ENOTEMPTY）：目录留下，标记必须补回——
	 * 不补的话下次开机的收口就不认它，成了永久残留。补回前确认「还是
	 * 同一个目录」（inode 未变）；窗口内被换成新 inode 的目录就不盖。 */
	{
		char q[4160];
		int try;

		for (try = 0; try < 3; try++) {
			log_reset();
			as_root();
			g_log.mount_rc = -1;
			g_log.rmdir_force = 1;
			g_log.rmdir_errno = try == 0 ? EIO :
					     (try == 1 ? EBUSY : ENOTEMPTY);
			OK(t_mount(&g_c, "sdc1") == AM_EXIT_ERROR);
			CODE_IS("E_MOUNT_FAILED");
			OK(g_log.n_rmdir == 1);
			g_log.mount_rc = 0;
			g_log.rmdir_force = 0;
			media_path(q, sizeof(q), "DiskB");
			OK(lstat(q, &st) == 0 && S_ISDIR(st.st_mode));
			snprintf(mkp, sizeof(mkp), "%s/%s", q, AM_MOUNT_MARKER);
			OK(lstat(mkp, &st) == 0 && S_ISREG(st.st_mode));
			OK((st.st_mode & 07777) == 0644);	/* 标记已补回 */
			OK(st.st_size == 0);
			/* 测试侧清场，下一轮换一种 errno */
			OK(unlink(mkp) == 0);
			OK(rmdir(q) == 0);
		}
		/* 同一个失败但目录被换（新 inode 顶同名路径）：不补——
		 * 不给不是本流程建的那个目录盖章 */
		log_reset();
		as_root();
		g_log.mount_rc = -1;
		g_log.rmdir_force = 1;
		g_log.rmdir_errno = EIO;
		g_log.rmdir_force_swap = 1;
		OK(t_mount(&g_c, "sdc1") == AM_EXIT_ERROR);
		CODE_IS("E_MOUNT_FAILED");
		g_log.mount_rc = 0;
		g_log.rmdir_force = 0;
		g_log.rmdir_force_swap = 0;
		media_path(q, sizeof(q), "DiskB");
		OK(lstat(q, &st) == 0 && S_ISDIR(st.st_mode));
		snprintf(mkp, sizeof(mkp), "%s/%s", q, AM_MOUNT_MARKER);
		OK(lstat(mkp, &st) != 0);
		/* 清场（目录是新摆的空目录，记录不存在） */
		OK(rmdir(q) == 0);
	}

	/* 弹出删目录失败（EIO/EBUSY/ENOTEMPTY）：目录与记录保留
	 * （E_DIR_STUCK），标记补回——下次弹出/清扫还认得它。 */
	{
		char name2[AM_NAME_MAX];
		int try;

		fixture_dev("sdd1", 8, 51, 1, UDEV_VFAT_MYDISK);
		for (try = 0; try < 3; try++) {
			log_reset();
			as_root();
			OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
			CODE_IS("OK");
			rec_sole_name(name2);
			media_path(mp, sizeof(mp), name2);
			log_reset();
			as_seat();
			g_log.unlinkat_force = 1;
			g_log.unlinkat_errno = try == 0 ? EIO :
					       (try == 1 ? EBUSY : ENOTEMPTY);
			OK(t_eject(&g_c, name2) == AM_EXIT_ERROR);
			CODE_IS("E_DIR_STUCK");
			g_log.unlinkat_force = 0;
			OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
			snprintf(mkp, sizeof(mkp), "%s/%s", mp, AM_MOUNT_MARKER);
			OK(lstat(mkp, &st) == 0 && S_ISREG(st.st_mode));
			OK((st.st_mode & 07777) == 0644);	/* 标记已补回 */
			OK(rec_exists(name2));			/* 记录保留 */
			/* 清场：旋钮已关；此刻挂载已被上一回卸掉，再弹走的是
			 * 「已不在挂载态」的陈旧收口（目录与记录一并清掉） */
			log_reset();
			as_seat();
			OK(t_eject(&g_c, name2) == AM_EXIT_ERROR);
			CODE_IS("E_NOT_MOUNTED");
			OK(lstat(mp, &st) != 0);
			OK(!rec_exists(name2));
		}
		/* 弹出删目录失败且目录被换（新 inode）：不补——下一轮弹这个
		 * 名字会走「身份不符」，记录清、目录原样保留 */
		log_reset();
		as_root();
		OK(t_mount(&g_c, "sdd1") == AM_EXIT_OK);
		CODE_IS("OK");
		rec_sole_name(name2);
		media_path(mp, sizeof(mp), name2);
		log_reset();
		as_seat();
		g_log.unlinkat_force = 1;
		g_log.unlinkat_errno = EIO;
		g_log.unlinkat_force_swap = 1;
		OK(t_eject(&g_c, name2) == AM_EXIT_ERROR);
		CODE_IS("E_DIR_STUCK");
		g_log.unlinkat_force = 0;
		g_log.unlinkat_force_swap = 0;
		OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
		snprintf(mkp, sizeof(mkp), "%s/%s", mp, AM_MOUNT_MARKER);
		OK(lstat(mkp, &st) != 0);		/* 没有给新目录盖章 */
		OK(rec_exists(name2));
		/* 清场：挂载已被上一回卸掉，再弹走的是陈旧收口；换进来的新目录
		 * 身份不符、原样保留，测试侧手动收掉 */
		log_reset();
		as_seat();
		OK(t_eject(&g_c, name2) == AM_EXIT_ERROR);
		CODE_IS("E_NOT_MOUNTED");
		OK(!rec_exists(name2));
		OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
		OK(unlink(mkp) == 0 || errno == ENOENT);
		OK(rmdir(mp) == 0);
	}
}

static void test_x1_sweep(void)
{
	char mp[4096], cap[8192], mkp[4200];
	struct am_watch_opts o;
	struct am_watch_stat wst;
	struct stat st;
	int n_list0;

	fixture_reset();
	g_log.fake_own_root = 1;	/* 夹具目录单测里归 uid 1000；生产归 root */

	/* 六条全中：带标记、空、root 属主、不在挂载表、无记录、名字合规则 */
	sweep_plant_marked("ResidueMark");
	/* 少标记（换版前留下的旧残留）：不碰 */
	media_path(mp, sizeof(mp), "ResidueBare");
	OK(mkdir(mp, 0755) == 0);
	/* 带标记但非空：不碰（盘里的内容一个字节都不动） */
	sweep_plant_marked("ResidueFull");
	{
		char f[4160];

		media_path(f, sizeof(f), "ResidueFull/keep.txt");
		write_file(f, "keep\n");
	}
	/* 带标记但还挂在挂载表里：不碰 */
	sweep_plant_marked("ResidueMounted");
	{
		char q[4096];

		media_path(q, sizeof(q), "ResidueMounted");
		kern_mount(q, "8:97");
	}
	/* 带标记但注册表里有同名记录：不碰 */
	sweep_plant_marked("ResidueWithRec");
	write_rec("ResidueWithRec", "sdb1", "8:49", 1000, NULL);
	/* 后缀形态 -(2) 也是本产品的名字：收口 */
	sweep_plant_marked("UDisk-(2)");
	/* 名字不合命名规则：不碰（前导点；后缀越界 -(100)；后缀 -(1) 不在
	 * 冲突后缀的范围里） */
	sweep_plant_marked(".hidden");
	sweep_plant_marked("X-(100)");
	sweep_plant_marked("X-(1)");

	memset(&o, 0, sizeof(o));
	o.max_ticks = 2;
	o.busy_ms = 1;
	o.idle_ms = 1;
	o.gone_ms = 5;
	o.flags = AM_WATCH_INLINE;
	/* 只扫一次：跑两轮，列目录的次数 = 1 次 /media + 5 个过了前四条
	 * 判据（名字/目录/属主/标记）的候选各一次空判据——ResidueBare（无
	 * 标记）与名字不合的 .hidden、X-(1)、X-(100) 在更早的判据就被拒，
	 * 不列。每轮都扫的话这个数会翻倍以上。 */
	n_list0 = g_log.n_list_dir;
	cap_begin();
	OK(am_watch_run(&g_c, "sda1", &o, &wst) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	OK(g_log.n_list_dir - n_list0 == 6);

	media_path(mp, sizeof(mp), "ResidueMark");
	OK(lstat(mp, &st) != 0);			/* 全中：收口 */
	media_path(mp, sizeof(mp), "UDisk-(2)");
	OK(lstat(mp, &st) != 0);			/* 后缀形态：收口 */
	media_path(mp, sizeof(mp), "ResidueBare");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));	/* 无标记：留 */
	media_path(mp, sizeof(mp), "ResidueFull");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));	/* 非空：留 */
	{
		char f[4160];

		media_path(f, sizeof(f), "ResidueFull/keep.txt");
		OK(lstat(f, &st) == 0);			/* 内容原样 */
	}
	media_path(mp, sizeof(mp), "ResidueMounted");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));	/* 挂着：留 */
	media_path(mp, sizeof(mp), "ResidueWithRec");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));	/* 有记录：留 */
	media_path(mp, sizeof(mp), ".hidden");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));	/* 名字不合：留 */
	media_path(mp, sizeof(mp), "X-(100)");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
	media_path(mp, sizeof(mp), "X-(1)");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
	OK(rec_exists("ResidueWithRec"));	/* 记录原样 */
	/* journal：收了哪个、为什么留（一行一个，不含目录里的内容） */
	OK(strstr(cap, "开机收口：清掉残留挂载点目录 ResidueMark") != NULL);
	OK(strstr(cap, "ResidueBare 不碰") != NULL);
	OK(strstr(cap, "ResidueFull 不碰") != NULL);
	OK(strstr(cap, "ResidueMounted 不碰") != NULL);
	OK(strstr(cap, "ResidueWithRec 不碰") != NULL);
	OK(strstr(cap, "X-(100) 不碰") != NULL);

	/* 属主不是 root（旋钮关掉，夹具目录真实属主是执行者）：不碰 */
	g_log.fake_own_root = 0;
	sweep_plant_marked("ResidueMine");
	memset(&o, 0, sizeof(o));
	o.max_ticks = 1;
	o.busy_ms = 1;
	o.idle_ms = 1;
	o.gone_ms = 5;
	o.flags = AM_WATCH_INLINE;
	n_list0 = g_log.n_list_dir;
	cap_begin();
	OK(am_watch_run(&g_c, "sda1", &o, &wst) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	/* 属主判据先于列目录：只列了 /media 本身一层 */
	OK(g_log.n_list_dir - n_list0 == 1);
	media_path(mp, sizeof(mp), "ResidueMine");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
	OK(strstr(cap, "ResidueMine 不碰") != NULL);

	/* /media 列不出来（挂载表之外系统故障那一族）：整轮跳过，什么都不碰 */
	g_log.fake_own_root = 1;
	g_log.list_dir_force = 1;
	sweep_plant_marked("ResidueForce");
	memset(&o, 0, sizeof(o));
	o.max_ticks = 1;
	o.busy_ms = 1;
	o.idle_ms = 1;
	o.gone_ms = 5;
	o.flags = AM_WATCH_INLINE;
	cap_begin();
	OK(am_watch_run(&g_c, "sda1", &o, &wst) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	g_log.list_dir_force = 0;
	media_path(mp, sizeof(mp), "ResidueForce");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
	OK(strstr(cap, "开机收口") != NULL && strstr(cap, "列不出来") != NULL);

	/* 收口删目录失败（EIO）：目录与标记都留着（journal 说明收口失败），
	 * 不是「标记摘了目录留下」的永久残留形态；旋钮关掉后的下一轮收掉 */
	g_log.fake_own_root = 1;
	g_log.rmdir_force = 1;
	g_log.rmdir_errno = EIO;
	sweep_plant_marked("ResidueStuck");
	memset(&o, 0, sizeof(o));
	o.max_ticks = 1;
	o.busy_ms = 1;
	o.idle_ms = 1;
	o.gone_ms = 5;
	o.flags = AM_WATCH_INLINE;
	cap_begin();
	OK(am_watch_run(&g_c, "sda1", &o, &wst) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	g_log.rmdir_force = 0;
	media_path(mp, sizeof(mp), "ResidueStuck");
	OK(lstat(mp, &st) == 0 && S_ISDIR(st.st_mode));
	snprintf(mkp, sizeof(mkp), "%s/%s", mp, AM_MOUNT_MARKER);
	OK(lstat(mkp, &st) == 0 && S_ISREG(st.st_mode));	/* 标记补回了 */
	OK(strstr(cap, "ResidueStuck 收口失败") != NULL);
	/* 下一轮：失败不再发生，收掉 */
	memset(&o, 0, sizeof(o));
	o.max_ticks = 1;
	o.busy_ms = 1;
	o.idle_ms = 1;
	o.gone_ms = 5;
	o.flags = AM_WATCH_INLINE;
	cap_begin();
	OK(am_watch_run(&g_c, "sda1", &o, &wst) == AM_EXIT_OK);
	cap_end(cap, sizeof(cap));
	OK(lstat(mp, &st) != 0);
	media_path(mp, sizeof(mp), "ResidueForce");
	OK(lstat(mp, &st) != 0);	/* 上一段留下的也一并收掉 */
	g_log.fake_own_root = 0;
}

/* =========================================================================
 * 结果码契约（语言口径）：现有各组没走到的码，这里把场景逐个摆出来；
 *     码表自查；子命令函数不往 stdout 写字
 * ========================================================================= */
static void test_codes_contract(void)
{
	char p[4096], mp[4096], name[AM_NAME_MAX];
	static char big[4200];		/* 超过路径上限的介质目录路径 */

	/* ---- 码表自查：每个码良构（[A-Z0-9_]，OK 或 E_ 开头，放得进缓冲），
	 * 退 0 的码只有 OK，表内无重名 ---- */
	{
		int i, j, bad = 0, n_ok = 0;

		for (i = 0; i < N_CODES; i++) {
			const char *c = g_codes[i].code;

			if (c[0] == '\0' || strlen(c) >= AM_CODE_MAX)
				bad++;
			if (strcmp(c, "OK") != 0 && strncmp(c, "E_", 2) != 0)
				bad++;
			for (j = 0; c[j]; j++)
				if (!(c[j] == '_' || (c[j] >= 'A' && c[j] <= 'Z') ||
					  (c[j] >= '0' && c[j] <= '9')))
					bad++;
			for (j = 0; j < i; j++)
				if (strcmp(g_codes[j].code, c) == 0)
					bad++;		/* 重名 */
			if (g_codes[i].ex == AM_EXIT_OK) {
				n_ok++;
				if (strcmp(c, "OK") != 0)
					bad++;		/* 退 0 的码只许叫 OK */
			}
			if (am_result_exit_code(c) != g_codes[i].ex)
				bad++;
		}
		OK(bad == 0);
		OK(n_ok == 1);
		OK(am_result_exit_code("E_NO_SUCH_CODE") == -1);
		OK(am_result_exit_code("") == -1);
		OK(am_result_exit_code(NULL) == -1);
		/* 竞态专用清单：每一项都在表里，且确实没有被走到 */
		for (i = 0; i < (int)(sizeof(code_race_only) /
				 sizeof(code_race_only[0])); i++) {
			int idx = -1;

			for (j = 0; j < N_CODES; j++)
				if (strcmp(g_codes[j].code, code_race_only[i]) == 0)
					idx = j;
			OK(idx >= 0);
			if (idx >= 0)
				OK(g_codes[idx].hits == 0);
		}
	}

	/* ---- E_REGISTRY：注册表目录建不出、锁打不开（mount 与 eject 同码） ---- */
	fixture_reset();
	as_root();
	snprintf(p, sizeof(p), "%.200s/nope/reg", g_tmp);
	g_c.reg_dir = p;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	CODE_IS("E_REGISTRY");
	as_seat();
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_REGISTRY");
	g_c.reg_dir = g_reg;

	/* ---- E_MEDIA_DIR：记录在、介质目录打不开 ---- */
	fixture_reset();
	as_seat();
	write_rec("UDisk", "sdb1", "8:49", 1000, NULL);
	snprintf(p, sizeof(p), "%.200s/media-gone", g_tmp);
	OK(rename(g_media, p) == 0);
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_MEDIA_DIR");
	OK(rec_exists("UDisk"));		/* 拒绝路径不动记录 */
	OK(rename(p, g_media) == 0);

	/* ---- E_INTERNAL：介质目录路径长到拼不出挂载点路径 ---- */
	fixture_reset();
	as_seat();
	write_rec("UDisk", "sdb1", "8:49", 1000, NULL);
	memset(big, 'a', sizeof(big) - 1);
	big[4090] = '\0';
	g_c.media_dir = big;
	OK(t_eject(&g_c, "UDisk") == AM_EXIT_ERROR);
	CODE_IS("E_INTERNAL");
	g_c.media_dir = g_media;
	OK(rec_exists("UDisk"));

	/* ---- E_NAME：挂载点名无解（介质目录路径太长，任何候选名都放不下） ---- */
	fixture_reset();
	as_root();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	g_c.media_dir = big;
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	CODE_IS("E_NAME");
	g_c.media_dir = g_media;
	OK(g_log.n_mount == 0);

	/* ---- E_REC_WRITE：挂上了但注册表写不进 → 回滚卸载、撤掉自己建的目录 ---- */
	fixture_reset();
	as_root();
	OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);	/* 只为建出注册表里的 .lock */
	log_reset();
	as_root();
	OK(chmod(g_reg, 0555) == 0);
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	CODE_IS("E_REC_WRITE");
	OK(chmod(g_reg, 0755) == 0);
	OK(g_log.n_mount == 1);
	OK(g_log.n_umount == 1 && g_log.last_umount_flags == (int)MNT_DETACH);
	OK(g_log.n_rmdir == 1);			/* 自己建的目录撤掉 */
	rec_sole_name(name);
	OK(name[0] == '\0');			/* 没留下记录 */
	OK(ledger_line_has("rec-write-fail", NULL, NULL));

	/* ---- E_DIR_STUCK：卸载成功，但挂载点目录里有东西，删不掉 ---- */
	fixture_reset();
	as_root();
	write_file(g_conf, "enabled = 1\nnoexec = 1\nro = 0\nseat_uid = 1000\n");
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	rec_sole_name(name);
	media_path(mp, sizeof(mp), name);
	snprintf(p, sizeof(p), "%.4000s/keep", mp);
	write_file(p, "x\n");
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_ERROR);
	CODE_IS("E_DIR_STUCK");
	OK(g_log.n_umount == 1 && g_log.n_ebusy == 0);
	OK(path_is_dir(mp));			/* 目录保留 */
	OK(rec_exists(name));			/* 记录保留 */
	OK(ledger_line_has("eject", "rmdir-failed", NULL));

	/* ---- 子命令函数不往 stdout 写任何东西：stdout 只属于 main 那一行码；
	 * 人话全在 stderr。stdout 接到文件上转一圈再断言文件是空的 ---- */
	fixture_reset();
	as_root();
	write_file(g_conf, "enabled = 1\nnoexec = 1\nro = 0\nseat_uid = 1000\n");
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	{
		char out[4096];
		int saved = dup(1);
		int fd;
		ssize_t got;
		size_t off = 0;

		snprintf(p, sizeof(p), "%.200s/stdout.cap", g_tmp);
		fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0600);
		OK(saved >= 0 && fd >= 0);
		if (saved >= 0 && fd >= 0) {
			fflush(stdout);
			dup2(fd, 1);
			close(fd);
			OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
			CODE_IS("OK");
			rec_sole_name(name);
			as_seat();
			OK(t_eject(&g_c, name) == AM_EXIT_OK);
			CODE_IS("OK");
			OK(t_eject(&g_c, name) == AM_EXIT_ERROR);	/* 已弹过：没记录了 */
			CODE_IS("E_NO_RECORD");
			fflush(stdout);
			dup2(saved, 1);
			close(saved);
			out[0] = '\0';
			fd = open(p, O_RDONLY);
			OK(fd >= 0);
			if (fd >= 0) {
				while (off + 1 < sizeof(out) &&
					   (got = read(fd, out + off, sizeof(out) - 1 - off)) > 0)
					off += (size_t)got;
				close(fd);
				out[off] = '\0';
			}
			OK(off == 0);			/* 子命令函数：stdout 零字节 */
		}
	}
}

/* =========================================================================
 * 上机返工二版（候选机 6.18.66 实跑退回）：D1 conf 的行尾注释
 *
 * 出厂配置 factory/etc/aikernel/automount.conf 每个值后面都带「# …」。第一版
 * 的解析器只认整行注释，把那句话当成值的一部分——enabled/noexec/ro/seat_uid
 * 全是坏值，候选机上每一回挂载都回 E_CONF（accept-1.log：24 个失败全是它）。
 * 一直没被发现，是因为单测与 --selftest 都不加载树里真正的出厂配置。
 * 所以第一条用例就是它。
 * ========================================================================= */
static void test_d1_conf_trailing_comment(void)
{
	struct am_ctx fc;
	struct am_conf cf;
	static char body[AM_CONF_MAX + 1];
	char recname[AM_NAME_MAX], *ln, *save = NULL;
	int rc, n_trail = 0;

	fixture_reset();

	/* ---- 树里真正的出厂配置：必须解析得通，值必须是出厂值 ---- */
	memcpy(&fc, &g_c, sizeof(fc));
	fc.conf_path = AM_FACTORY_CONF;
	rc = am_conf_load(fc.conf_path, &cf);
	OK(rc == 0);
	OK(cf.enabled == 1);
	OK(cf.noexec == 1);
	OK(cf.ro == 0);
	OK(cf.seat_uid == 0);
	OK(cf.n_extra == 0);
	/* 这条用例测的确实是「带行尾注释的配置」：文件读得出来，'=' 之后还有
	 * '#' 的行不少于 4 行。否则解析器退回不认行尾注释，这条用例也发现不了 */
	memset(body, 0, sizeof(body));
	OK(am_libc_syscalls.read_file(AM_FACTORY_CONF, body, sizeof(body)) == 0);
	for (ln = strtok_r(body, "\n", &save); ln;
		 ln = strtok_r(NULL, "\n", &save)) {
		char *eq = strchr(ln, '=');

		if (eq && strchr(eq, '#'))
			n_trail++;
	}
	OK(n_trail >= 4);
	/* 流级：就拿出厂配置挂一台盘 */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	log_reset();
	as_root();
	OK(t_mount(&fc, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	rec_sole_name(recname);
	OK(recname[0] != '\0');

	/* ---- 行尾注释的三种形态 ---- */
	/* 1) 紧贴着值：1#c */
	write_file(g_c.conf_path,
		   "enabled = 1#c\nnoexec = 0#关掉\nro = 1#只读\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.enabled == 1 && cf.noexec == 0 && cf.ro == 1);
	/* 2) 隔着空白：1  # c（空格、Tab 都算；设备名表里逗号两边也一样） */
	write_file(g_c.conf_path,
		   "enabled = 0  # c\nnoexec = 1 \t # c\nro = 1        # c\n"
		   "seat_uid = 1000 # c\n"
		   "allow_extra = loop0, loop1 ,loop2 # c\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.enabled == 0 && cf.noexec == 1 && cf.ro == 1);
	OK(cf.seat_uid == 1000);
	OK(cf.n_extra == 3 && strcmp(cf.extra[0], "loop0") == 0 &&
	   strcmp(cf.extra[1], "loop1") == 0 &&
	   strcmp(cf.extra[2], "loop2") == 0);
	/* 3) 整行注释：顶格的、前面有空白的、只有注释的文件 → 全是出厂默认 */
	write_file(g_c.conf_path, "# c\n   # 缩进的整行注释\n\t# Tab 开头\n\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.enabled == 1 && cf.noexec == 1 && cf.ro == 0 &&
	   cf.seat_uid == 0 && cf.n_extra == 0);

	/* ---- 照旧的三件：空值、空 allow_extra、CRLF ---- */
	/* 空 allow_extra（带不带行尾注释、带不带空白）= 没有额外放行 */
	write_file(g_c.conf_path, "allow_extra = # c\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.n_extra == 0);
	write_file(g_c.conf_path, "allow_extra =   # 只有空白\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.n_extra == 0);
	write_file(g_c.conf_path, "allow_extra =\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.n_extra == 0);
	/* 开关的空值照旧是坏值（截掉注释之后是空，也一样） */
	write_file(g_c.conf_path, "enabled =\n");
	OK(am_conf_load(g_c.conf_path, &cf) == -1);
	write_file(g_c.conf_path, "enabled = # c\n");
	OK(am_conf_load(g_c.conf_path, &cf) == -1);
	/* CRLF：\r 在注释后面的被一起截掉；不在注释后面的由 am_trim 去掉 */
	write_file(g_c.conf_path, "enabled = 1\r\nro = 1 # c\r\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.enabled == 1 && cf.ro == 1);
	/* # 之前的整个值都算：值里不会出现 #（设备名白名单 ^[a-z0-9]+$） */
	write_file(g_c.conf_path, "allow_extra = loop0#loop1\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.n_extra == 1 && strcmp(cf.extra[0], "loop0") == 0);
	/* 缺 = 的行、未知键照旧忽略（带行尾注释也一样） */
	write_file(g_c.conf_path, "enabled 1 # c\nfoo = bar # c\n");
	rc = am_conf_load(g_c.conf_path, &cf);
	OK(rc == 0 && cf.enabled == 1 && cf.noexec == 1 && cf.ro == 0);
}

/* =========================================================================
 * 上机返工二版：D2 标准挂载选项只经 flags 传
 *
 * 第一版的 am_fs_options 把 nosuid,nodev,noexec（,ro）既放进 flags、又写在
 * 选项串开头。内核 6.8（构建机）容忍；6.18（候选机）的 vfat 报
 * "vfat: Unknown parameter 'nosuid'" 并回 EINVAL——配置修好之后剩下的 10 个
 * 失败全是 E_MOUNT_FAILED。候选机上的对照在
 * work/gui-refresh/accept/x1r2-review/mount-matrix-vfat.log：
 *   标准项同时写在选项串 → EINVAL；只放 flags → 成功，/proc/mounts 里
 *   nosuid,nodev,noexec 都在；只放选项串、flags=0 → EINVAL。
 * 这里的 mount 桩不挑选项串（它不是内核），所以查的是「交给 mount(2) 的
 * data 与 flags 的形状」：标准项一个都不许出现在 data 里，flag 位必须齐。
 * ========================================================================= */
/* 与被测代码里的 am_opts_have_standard 各写各的：按 ',' 拆开，项名（'=' 之前）
 * 是 nosuid / nodev / noexec / ro 之一就算出现 */
static int tt_opts_have_standard(const char *opts)
{
	static const char *const names[] = { "nosuid", "nodev", "noexec", "ro" };
	const char *p = opts;

	if (!p)
		return 0;
	while (*p) {
		const char *com = strchr(p, ',');
		const char *eq;
		size_t n = com ? (size_t)(com - p) : strlen(p);
		size_t i;

		eq = memchr(p, '=', n);
		if (eq)
			n = (size_t)(eq - p);
		for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
			if (strlen(names[i]) == n &&
				strncmp(p, names[i], n) == 0)
				return 1;
		if (!com)
			break;
		p = com + 1;
	}
	return 0;
}

static void test_d2_options_flags_only(void)
{
	struct am_conf cf;
	struct am_fsinfo fs;
	char opts[256];
	unsigned long fl;
	const unsigned long safe = MS_NOSUID | MS_NODEV;
	const char *vf = "uid=1000,gid=942,umask=077,utf8,shortname=mixed";
	const char *iso = "uid=1000,gid=942,iocharset=utf8";

	fixture_reset();
	memset(&fs, 0, sizeof(fs));
	snprintf(fs.usage, sizeof(fs.usage), "filesystem");
	memset(&cf, 0, sizeof(cf));
	cf.enabled = 1;
	cf.noexec = 1;

	/* ---- vfat：选项串只有 vfat 自己的；标准项只在 flags 里 ---- */
	snprintf(fs.type, sizeof(fs.type), "vfat");
	fl = 0;
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(strcmp(opts, vf) == 0);
	OK(fl == (safe | MS_NOEXEC));
	OK(!tt_opts_have_standard(opts));
	/* ---- iso9660：同一个毛病、同一种改法（光驱恒 ro 在 flags 里） ---- */
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	fl = 0;
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(strcmp(opts, iso) == 0);
	OK(fl == (safe | MS_NOEXEC | MS_RDONLY));
	OK(!tt_opts_have_standard(opts));
	/* ---- ext2/3/4：没有文件系统选项，标准项只在 flags 里 ---- */
	snprintf(fs.type, sizeof(fs.type), "ext4");
	fl = 0;
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(opts[0] == '\0');
	OK(fl == (safe | MS_NOEXEC));
	OK(!tt_opts_have_standard(opts));
	/* ---- conf ro=1、noexec=0：变的只有 flag 位 ---- */
	cf.noexec = 0;
	cf.ro = 1;
	snprintf(fs.type, sizeof(fs.type), "vfat");
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(strcmp(opts, vf) == 0 && fl == (safe | MS_RDONLY));
	OK(!tt_opts_have_standard(opts));
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(strcmp(opts, iso) == 0 && fl == (safe | MS_RDONLY));
	OK(!tt_opts_have_standard(opts));
	snprintf(fs.type, sizeof(fs.type), "ext4");
	OK(am_fs_options(&cf, &fs, 1000, 942, opts, sizeof(opts), &fl) == 0);
	OK(opts[0] == '\0' && fl == (safe | MS_RDONLY));
	OK(!tt_opts_have_standard(opts));
	/* ---- 反查用的检查器自己要对：第一版的写法必须被它认出来 ---- */
	OK(tt_opts_have_standard("nosuid,nodev,noexec,uid=1000"));
	OK(tt_opts_have_standard("nosuid,nodev,noexec,ro,uid=1000"));
	OK(tt_opts_have_standard("uid=1,ro"));
	OK(tt_opts_have_standard("ro=1,uid=1"));
	OK(tt_opts_have_standard("uid=1,nodev"));
	OK(tt_opts_have_standard("noexec"));
	OK(!tt_opts_have_standard(vf));
	OK(!tt_opts_have_standard(iso));
	OK(!tt_opts_have_standard("umask=077,utf8,shortname=mixed"));
	OK(!tt_opts_have_standard(""));
	OK(!tt_opts_have_standard(NULL));

	/* ---- 流级：mount(2) 实际收到的 data 与 flags（席位 uid=1000 gid=942） ---- */
	fixture_reset();
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	g_log.probe_rc = 0;
	g_log.probe_uid = 1000;
	g_log.probe_gid = 942;
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 1);
	OK(strcmp(g_log.last_mount_data, vf) == 0);
	OK(!g_log.last_mount_data_null);    /* 有文件系统选项：传串 */
	OK(g_log.last_mount_flags == (safe | MS_NOEXEC));
	OK(!tt_opts_have_standard(g_log.last_mount_data));

	fixture_reset();
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	g_log.probe_rc = 0;
	g_log.probe_uid = 1000;
	g_log.probe_gid = 942;
	fixture_dev("sr0", 11, 0, 1, UDEV_ISO);
	OK(t_mount(&g_c, "sr0") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 1);
	OK(strcmp(g_log.last_mount_data, iso) == 0);
	OK(!g_log.last_mount_data_null);
	OK(g_log.last_mount_flags == (safe | MS_NOEXEC | MS_RDONLY));
	OK(!tt_opts_have_standard(g_log.last_mount_data));

	fixture_reset();
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	fixture_dev("sdc1", 8, 65, 1, UDEV_EXT4);
	OK(t_mount(&g_c, "sdc1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 1);
	/* 没有文件系统选项：data 传 NULL（不是空串，更不是标准项） */
	OK(g_log.last_mount_data_null);
	OK(g_log.last_mount_data[0] == '\0');
	OK(g_log.last_mount_flags == (safe | MS_NOEXEC));
}

/* 账本行数（--check-conf 不写审计：前后必须一样多） */
static int tt_ledger_lines(void)
{
	FILE *f = fopen(g_ledger, "r");
	int n = 0, c;

	if (!f)
		return 0;
	while ((c = fgetc(f)) != EOF)
		if (c == '\n')
			n++;
	fclose(f);
	return n;
}

/* =========================================================================
 * 上机返工二版：D3 坏值要点名
 *
 * 第一版遇到坏值只说「含坏值，拒挂一切」——不说是哪个键、什么值；候选机上
 * 看着这句话只能靠手工去掉注释去猜（D1）。现在解析时逐处打「第 N 行坏值：
 * 键 = "原值"（这个键收什么）」，审计行的 reason 带上第一处的键名。
 * 顺带把「读不到」分清：文件缺位才是出厂默认；在位却读不到（符号链接、
 * 不是普通文件……）与超过读入上限都拒挂，并且说出缘故——按默认值挂会绕过
 * 文件里写着的 enabled=0 / ro=1。
 * ========================================================================= */
static void test_d3_conf_diag_named(void)
{
	struct am_conf cf;
	struct am_conf_err ce;
	static char big[AM_CONF_MAX + 1];
	char p[4096], mp[4096];
	int rc, n0;

	fixture_reset();
	/* ---- 解析器把第一处坏值的行号、键、原值留给调用方 ---- */
	write_file(g_c.conf_path, "enabled = 1\nnoexec = two # c\nro = 0\n");
	memset(&ce, 0x5a, sizeof(ce));
	rc = am_conf_load_ex(g_c.conf_path, &cf, &ce);
	OK(rc == -1);
	OK(ce.kind == AM_CONF_ERR_BADVAL);
	OK(ce.line == 2);
	OK(strcmp(ce.key, "noexec") == 0);
	OK(strcmp(ce.val, "two") == 0);    /* 注释不是值的一部分 */
	OK(ce.n_bad == 1);
	OK(strstr(ce.why, "0 或 1") != NULL);
	/* 多处坏值：第一处的细节 + 总数；行号连空行一起数（strtok_r 会跳过
	 * 空行、把行号数错——这里专门摆两个空行） */
	write_file(g_c.conf_path,
		   "\n\nenabled = x # 第一处\nnoexec = 1\n\nro = 3\n"
		   "seat_uid = abc\nallow_extra = BAD..,loop0,loop9\n");
	memset(&ce, 0x5a, sizeof(ce));
	rc = am_conf_load_ex(g_c.conf_path, &cf, &ce);
	OK(rc == -1);
	OK(ce.n_bad == 4);        /* enabled、ro、seat_uid、allow_extra 的 BAD.. */
	OK(ce.line == 3);
	OK(strcmp(ce.key, "enabled") == 0 && strcmp(ce.val, "x") == 0);
	/* 空值也是坏值：原值记成空串 */
	write_file(g_c.conf_path, "enabled =\n");
	rc = am_conf_load_ex(g_c.conf_path, &cf, &ce);
	OK(rc == -1 && ce.line == 1 && strcmp(ce.key, "enabled") == 0 &&
	   strcmp(ce.val, "") == 0);
	/* 原值里的控制字节换成 '?'；过长的值截断、不越界（ASAN 盯着） */
	/* （字符串拆开写：\x01 后面紧贴 b 会被当成十六进制转义的一部分） */
	write_file(g_c.conf_path, "enabled = a\x01" "b\x1b" "[31mc\n");
	rc = am_conf_load_ex(g_c.conf_path, &cf, &ce);
	OK(rc == -1 && strcmp(ce.val, "a?b?[31mc") == 0);
	memset(big, 'z', 300);
	big[300] = '\0';
	snprintf(p, sizeof(p), "enabled = %.300s\n", big);
	write_file(g_c.conf_path, p);
	rc = am_conf_load_ex(g_c.conf_path, &cf, &ce);
	OK(rc == -1 && strlen(ce.val) == sizeof(ce.val) - 1);
	OK(strncmp(ce.val, big, sizeof(ce.val) - 1) == 0);

	/* ---- 读不到分三种 ---- */
	/* 缺位：出厂默认，返回 0；诊断里留着 ENOENT */
	snprintf(p, sizeof(p), "%s/no-such.conf", g_tmp);
	memset(&ce, 0x5a, sizeof(ce));
	rc = am_conf_load_ex(p, &cf, &ce);
	OK(rc == 0 && cf.enabled == 1 && cf.noexec == 1 && cf.ro == 0);
	OK(ce.kind == AM_CONF_ERR_READ && ce.eno == ENOENT);
	OK(ce.n_bad == 0);
	/* 在位却读不到：拒，并说出缘故。给的是目录 */
	rc = am_conf_load_ex(g_reg, &cf, &ce);
	OK(rc == -1 && ce.kind == AM_CONF_ERR_READ && ce.eno == EISDIR);
	/* 符号链接（读函数带 O_NOFOLLOW） */
	write_file(g_c.conf_path, GOOD_CONF);
	snprintf(p, sizeof(p), "%s/link.conf", g_tmp);
	OK(symlink(g_conf, p) == 0);
	rc = am_conf_load_ex(p, &cf, &ce);
	OK(rc == -1 && ce.kind == AM_CONF_ERR_READ && ce.eno == ELOOP);
	/* 读入上限：正好 AM_CONF_MAX-1 字节读得全；到了 AM_CONF_MAX 字节就拒 */
	snprintf(p, sizeof(p), "%s/big.conf", g_tmp);
	memset(big, '#', sizeof(big));
	big[AM_CONF_MAX - 2] = '\n';
	big[AM_CONF_MAX - 1] = '\0';    /* 8191 字节的注释 */
	write_file(p, big);
	rc = am_conf_load_ex(p, &cf, &ce);
	OK(rc == 0 && ce.kind == AM_CONF_ERR_NONE);
	big[AM_CONF_MAX - 1] = '\n';
	big[AM_CONF_MAX] = '\0';        /* 8192 字节 */
	write_file(p, big);
	rc = am_conf_load_ex(p, &cf, &ce);
	OK(rc == -1 && ce.kind == AM_CONF_ERR_TOOBIG);

	/* ---- 流级：mount 遇到坏值——stderr 点名键与值，审计 reason 带键名 ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, "enabled = 1\nnoexec = 2 # 手滑\n");
	log_reset();
	as_root();
	cap_begin();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	cap_end(p, sizeof(p));
	CODE_IS("E_CONF");
	OK(strstr(p, "含坏值，拒挂一切") != NULL);
	OK(strstr(p, "第 2 行坏值：noexec = \"2\"") != NULL);    /* 行号+键+值 */
	OK(strstr(p, "只收 0 或 1") != NULL);
	OK(strstr(p, "手滑") == NULL);        /* 注释不是值的一部分 */
	OK(ledger_line_has("args=mount reason=conf-bad key=noexec",
			   "result=fail", NULL));
	OK(g_log.n_mount == 0);            /* 拒挂：没走到 mount(2) */
	media_path(mp, sizeof(mp), "我的U盘");
	OK(!path_is_dir(mp));            /* 也没建挂载点目录 */
	/* 在位却读不到（符号链接）：拒挂，点名缘故，审计留痕 */
	snprintf(p, sizeof(p), "%s/real.conf", g_tmp);
	write_file(p, GOOD_CONF);
	OK(unlink(g_c.conf_path) == 0);
	OK(symlink(p, g_c.conf_path) == 0);
	cap_begin();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_ERROR);
	cap_end(p, sizeof(p));
	CODE_IS("E_CONF");
	OK(strstr(p, "读不到") != NULL);
	OK(strstr(p, "Too many levels of symbolic links") != NULL);
	OK(ledger_line_has("args=mount reason=conf-unreadable",
			   "result=fail", NULL));
	OK(g_log.n_mount == 0);
	OK(unlink(g_c.conf_path) == 0);

	/* ---- --check-conf：只读核对，走同一条解析路径 ---- */
	fixture_reset();
	write_file(g_c.conf_path,
		   "enabled = 1          # 出厂配置的写法\nnoexec = 1 # c\n");
	as_root();
	n0 = tt_ledger_lines();
	cap_begin();
	OK(t_check(&g_c, NULL) == AM_EXIT_OK);
	cap_end(p, sizeof(p));
	CODE_IS("OK");
	OK(strstr(p, "配置可用") != NULL);
	OK(strstr(p, "enabled=1") != NULL && strstr(p, "noexec=1") != NULL);
	/* 只读：不挂载、不开注册表锁、不写审计 */
	OK(g_log.n_mount == 0 && g_log.n_flock == 0);
	OK(tt_ledger_lines() == n0);
	/* 树里真正的出厂配置：root 可以指定路径 */
	OK(t_check(&g_c, AM_FACTORY_CONF) == AM_EXIT_OK);
	CODE_IS("OK");
	/* 坏值 → E_CONF，stderr 点名（行号、键、值） */
	write_file(g_c.conf_path, "enabled = 1\nro = yes\n");
	cap_begin();
	OK(t_check(&g_c, NULL) == AM_EXIT_ERROR);
	cap_end(p, sizeof(p));
	CODE_IS("E_CONF");
	OK(strstr(p, "第 2 行坏值：ro = \"yes\"") != NULL);
	OK(strstr(p, "配置核对不通过") != NULL);
	OK(tt_ledger_lines() == n0);
	/* 不在位 → E_CONF（mount 会按出厂默认，但「装好了」要求文件在位） */
	snprintf(p, sizeof(p), "%s/absent.conf", g_tmp);
	cap_begin();
	OK(t_check(&g_c, p) == AM_EXIT_ERROR);
	cap_end(mp, sizeof(mp));
	CODE_IS("E_CONF");
	OK(strstr(mp, "配置文件不在位") != NULL);
	/* 缺位的文件 mount 按出厂默认，不是「拒挂一切」——收尾那句不能这么说 */
	OK(strstr(mp, "拒挂一切") == NULL);
	/* setuid 形态（uid≠euid）：不许指定路径——不让席位用户借 root 之眼
	 * 读文件、再从坏值报告里看出内容 */
	as_seat();
	cap_begin();
	OK(t_check(&g_c, AM_FACTORY_CONF) == AM_EXIT_USAGE);
	cap_end(mp, sizeof(mp));
	CODE_IS("E_USAGE");
	OK(strstr(mp, "配置可用") == NULL);
	/* 同形态不带路径：核对默认路径（0644 的文件），可以 */
	write_file(g_c.conf_path, GOOD_CONF);
	OK(t_check(&g_c, NULL) == AM_EXIT_OK);
	CODE_IS("OK");
	/* 没装 setuid 的构建件（uid==euid，非 root）：可以指定路径，接线检查
	 * 靠它拿出厂件核对树里的出厂配置 */
	g_log.fake_uid = 1000;
	g_log.fake_euid = 1000;
	OK(t_check(&g_c, AM_FACTORY_CONF) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(t_check(&g_c, p) == AM_EXIT_ERROR);
	CODE_IS("E_CONF");
	OK(tt_ledger_lines() == n0);
}

/* 夹具账本里含 needle 的行数 */
static int tt_ledger_count(const char *needle)
{
	FILE *f = fopen(g_ledger, "r");
	char line[2600];
	int n = 0;

	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f))
		if (strstr(line, needle))
			n++;
	fclose(f);
	return n;
}

/* =========================================================================
 * 上机返工三版 · 席位六条来源（假 /proc 根 + 假版别文件；约束 H）
 *
 * 候选机是桌面版，控制台版席位（来源④）上机验不了——六条来源各至少一个
 * 用例在这里盖住；上机只核对桌面版的 ②③⑤ 与 --seat 的输出形态。
 * ========================================================================= */
static void write_raw(const char *path, const void *buf, size_t n)
{
	FILE *f = fopen(path, "wb");

	OK(f != NULL);
	if (!f)
		return;
	OK(fwrite(buf, 1, n, f) == n);
	OK(fclose(f) == 0);
}

/* v3 席位夹具：exe（可空）、comm（可空）、uid/gid、ppid/会话/控制终端/
 * 启动时刻。greeter=1 时再写 python 解释器的命令行（NUL 分隔 argv，含卡片
 * 脚本全路径）——真卡片的 comm 就是 aik-greeter，两种信号都造出来过。 */
static void fake_proc_v3(const char *root, const char *pid, const char *exe,
			 const char *comm, int greeter, unsigned uid,
			 unsigned gid, int ppid, int sid, unsigned long tty,
			 unsigned long long start)
{
	char p[4096], body[512];
	static const char cl[] =
		"python3\0/usr/local/libexec/aikernel/aik-greeter\0--vt\0";

	snprintf(p, sizeof(p), "%.300s/%.32s", root, pid);
	OK(mkdir(p, 0755) == 0 || errno == EEXIST);
	snprintf(body, sizeof(body),
		 "Name:\tfake\nState:\tS (sleeping)\n"
		 "Uid:\t%u %u %u %u\nGid:\t%u %u %u %u\n",
		 uid, uid, uid, uid, gid, gid, gid, gid);
	snprintf(p, sizeof(p), "%.300s/%.32s/status", root, pid);
	write_file(p, body);
	if (comm) {
		snprintf(p, sizeof(p), "%.300s/%.32s/comm", root, pid);
		write_file(p, comm);
	}
	if (greeter) {
		snprintf(p, sizeof(p), "%.300s/%.32s/cmdline", root, pid);
		write_raw(p, cl, sizeof(cl));
	}
	if (exe) {
		snprintf(p, sizeof(p), "%.300s/%.32s/exe", root, pid);
		OK(symlink(exe, p) == 0 || errno == EEXIST);
	}
	if (sid > 0) {
		/* 括号后第 0/1/3/4/19 个字段 = state/ppid/session/tty/start
		 * （am_proc_parse_stat 的下标；中间 14 个字段垫 0） */
		snprintf(p, sizeof(p), "%.300s/%.32s/stat", root, pid);
		snprintf(body, sizeof(body),
			 "%s (x) S %d 0 %d %lu 0 0 0 0 0 0 0 0 0 0 0 0 0 %llu 0\n",
			 pid, ppid, sid, tty, start);
		write_file(p, body);
	}
}

/* 重摆一个空的假 proc 根 */
static void proc_root_reset(char *root, size_t cap)
{
	struct stat st;

	(void)cap;
	if (root[0] && lstat(root, &st) == 0)
		OK(rm_tree(AT_FDCWD, root) == 0);
	OK(mkdir(root, 0755) == 0 || errno == EEXIST);
}

static void test_v3_seat_sources(void)
{
	char root[320];
	struct am_seat s;
	struct am_conf cf;

	fixture_reset();
	snprintf(root, sizeof(root), "%s/proc", g_tmp);
	proc_root_reset(root, sizeof(root));

	/* ⑤ 桌面版、登录卡片阶段之前（什么都没跑）：无席位 */
	OK(am_seat_scan_proc(root, "desktop\n", &s) == 1 &&
	   s.source == AM_SEAT_WAIT_LOGIN);

	/* ③ 登录卡片在跑（comm 命中）：tty1 上的 root 文字会话只是卡片的
	 * 宿主（login→aik-console），不算席位 */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "300", NULL, "aik-greeter", 0, 0, 0, 301, 300, 1025, 10);
	fake_proc_v3(root, "301", NULL, "login", 0, 0, 0, 1, 301, 1025, 5);
	fake_proc_v3(root, "302", NULL, "aik-console", 0, 0, 0, 301, 301, 1025, 8);
	OK(am_seat_scan_proc(root, "desktop", &s) == 1 &&
	   s.source == AM_SEAT_GREETER);

	/* ③b 卡片经解释器跑（exe 是 python、命令行里有脚本全路径） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "310", "/usr/bin/python3", "python3", 1, 0, 0,
		     1, 310, 1025, 10);
	OK(am_seat_scan_proc(root, "desktop", &s) == 1 &&
	   s.source == AM_SEAT_GREETER);

	/* ③c 普通用户起个同名的进程不算卡片（卡片以 root 跑） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "320", "/usr/bin/python3", "aik-greeter", 0, 1000,
		     1000, 1, 320, 1025, 10);
	OK(am_seat_scan_proc(root, "desktop", &s) == 1 &&
	   s.source == AM_SEAT_WAIT_LOGIN);

	/* ② 桌面进程：取它的 uid（登录卡片退出后）；卡片同时在也 ② 优先
	 * （桌面在跑 = 已登录） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "330", AM_DESKTOP_EXE, "aik-desktop-gra", 0, 1000,
		     942, 1, 330, 1025, 20);
	fake_proc_v3(root, "331", NULL, "aik-greeter", 0, 0, 0, 1, 331, 1025, 10);
	OK(am_seat_scan_proc(root, "desktop", &s) == 0 &&
	   s.source == AM_SEAT_DESKTOP && s.uid == 1000 && s.gid == 942);

	/* ④ 控制台版（edition 不是 desktop）：本机终端文字会话的登录用户
	 * 就是席位——root 登录也是合法席位（uid 0） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "400", NULL, "login", 0, 0, 0, 1, 400, 1025, 10);
	fake_proc_v3(root, "401", NULL, "aik-console", 0, 0, 0, 400, 400, 1025, 12);
	OK(am_seat_scan_proc(root, "console\n", &s) == 0 &&
	   s.source == AM_SEAT_CONSOLE && s.uid == 0 && s.gid == 0);

	/* ④b 同款、普通用户登录：uid 1000 */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "410", NULL, "login", 0, 0, 0, 1, 410, 1026, 10);
	fake_proc_v3(root, "411", NULL, "bash", 0, 1000, 1000, 410, 410, 1026, 12);
	OK(am_seat_scan_proc(root, "console", &s) == 0 &&
	   s.source == AM_SEAT_CONSOLE && s.uid == 1000);

	/* ④c 两处登录：最近登录的算（按子进程启动时刻） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "420", NULL, "login", 0, 0, 0, 1, 420, 1025, 10);
	fake_proc_v3(root, "421", NULL, "bash", 0, 1000, 1000, 420, 420, 1025, 20);
	fake_proc_v3(root, "422", NULL, "login", 0, 0, 0, 1, 422, 1026, 30);
	fake_proc_v3(root, "423", NULL, "bash", 0, 1001, 1001, 422, 422, 1026, 40);
	OK(am_seat_scan_proc(root, "console", &s) == 0 &&
	   s.source == AM_SEAT_CONSOLE && s.uid == 1001);

	/* ⑥ 只有 ssh 会话（无本机控制终端）：任何版别都不算 */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "430", NULL, "sshd", 0, 1000, 1000, 1, 430, 0, 10);
	fake_proc_v3(root, "431", NULL, "bash", 0, 1000, 1000, 430, 430, 0, 12);
	OK(am_seat_scan_proc(root, "console", &s) == 1 &&
	   s.source == AM_SEAT_REMOTE_ONLY);
	OK(am_seat_scan_proc(root, "desktop", &s) == 1 &&
	   s.source == AM_SEAT_WAIT_LOGIN);

	/* ④d 版别文件不在位 = 非桌面版（控制台/legacy 同路） */
	proc_root_reset(root, sizeof(root));
	fake_proc_v3(root, "440", NULL, "login", 0, 0, 0, 1, 440, 1025, 10);
	fake_proc_v3(root, "441", NULL, "aik-console", 0, 0, 0, 440, 440, 1025, 12);
	OK(am_seat_scan_proc(root, NULL, &s) == 0 &&
	   s.source == AM_SEAT_CONSOLE && s.uid == 0);

	/* 版别文件读不到 / proc 根打不开：探测按出错处理（无席位） */
	OK(am_seat_scan_proc("/nonexistent-am-proc", "console", &s) == 1 &&
	   s.source == AM_SEAT_NONE);
	OK(am_seat_scan_proc(NULL, "console", &s) == 1);

	/* ① 固定席位优先于一切探测：探测桩说没有，仍按 conf 的 1000 */
	write_file(g_c.conf_path, "enabled = 1\nseat_uid = 1000\n");
	memset(&cf, 0, sizeof(cf));
	OK(am_conf_load(g_c.conf_path, &cf) == 0);
	log_reset();
	g_log.probe_rc = -1;
	OK(am_seat_resolve(&g_c, &cf, &s) == 0 &&
	   s.source == AM_SEAT_FIXED && s.uid == 1000 && s.gid == 1000);

	/* 探测（桩 = 来源②）：conf seat_uid=0 时按探测的来 */
	log_reset();
	write_file(g_c.conf_path, GOOD_CONF);
	OK(am_conf_load(g_c.conf_path, &cf) == 0);
	OK(am_seat_resolve(&g_c, &cf, &s) == 0 &&
	   s.source == AM_SEAT_DESKTOP && s.uid == 1000);
	g_log.probe_uid = 4242;
	g_log.probe_gid = 4242;
	OK(am_seat_resolve(&g_c, &cf, &s) == 0 &&
	   s.source == AM_SEAT_DESKTOP && s.uid == 4242);

	/* 席位文件路径进了 am_ctx：生产两个常量非空（防手滑删默认）；
	 * 桌面进程认的必须是装好的那个完整路径（常量改了这里就红） */
	{
		struct am_ctx d;

		am_ctx_default(&d);
		OK(d.proc_root && strcmp(d.proc_root, "/proc") == 0);
		OK(d.edition_path &&
		   strcmp(d.edition_path, "/etc/aikernel/edition") == 0);
		OK(strcmp(AM_DESKTOP_EXE,
			  "/usr/local/libexec/aikernel/desktop/"
			  "aik-desktop-graphics") == 0);
	}
}

/* watch 的快速旋钮：inline 挂载、毫秒级轮询（sleep 桩不真睡） */
static void watch_opts_fast(struct am_watch_opts *o, int max_ticks)
{
	memset(o, 0, sizeof(*o));
	o->max_ticks = max_ticks;
	o->busy_ms = 10;
	o->idle_ms = 10;
	o->gone_ms = 30;
	o->attempt_ms = 5000;
	o->flags = AM_WATCH_INLINE;
}

/* =========================================================================
 * 上机返工三版 · watch（D5 等席位 / D5b E 等换盘 / 约束 A、B）
 * ========================================================================= */
static void test_v3_watch(void)
{
	struct am_watch_opts o;
	struct am_watch_stat st;
	struct am_rec r;
	struct am_eject_mark mk;
	char tgt[4096], name[AM_NAME_MAX], p[4096];
	unsigned long long fsid0 = 0;

	/* ---- (1) 首次：有席位，一次尝试挂上；结果码照走契约面 ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	watch_opts_fast(&o, 1);
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 1 && st.attempts == 1 && st.timeouts == 0);
	OK(strcmp(st.last_code, "OK") == 0 && st.last_exit == AM_EXIT_OK);
	OK(st.last_state == AM_W_MOUNTED);
	OK(g_log.n_chdir >= 1 && strcmp(g_log.last_chdir, "/") == 0);
	rec_sole_name(name);
	OK(name[0] != '\0');
	OK(am_rec_read(&g_c, name, &r) == 0);
	OK(r.uid == 1000 && r.seat == 1 && r.fsid != 0);
	fsid0 = r.fsid;
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);
	OK(kern_top(tgt, NULL) == 0);

	/* ---- (2) 接上现场（崩溃重启的形态；约束 B）：记录与在位挂载都在
	 *     → 接着看，不重挂、不清记录。watch 自己退出（跑满轮数）不碰
	 *     记录——主进程退出后要么 ExecStop=clean 看到「还挂着」不动它，
	 *     要么（崩溃路径）ExecStop 根本不跑，两条路都清不掉记录 ---- */
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0 && st.attempts == 0 && g_log.n_umount == 0);
	OK(rec_exists(name) && kern_top(tgt, NULL) == 0);
	OK(st.last_state == AM_W_MOUNTED);

	/* ---- (3) 等席位（D5）：介质在位、没有席位 → 不挂；审计只记一次；
	 *     席位出现后的下一轮挂上（B1→B2 的形态） ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	g_log.probe_rc = -1;			/* 登录前 */
	watch_opts_fast(&o, 2);
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0 && st.attempts == 0);
	OK(st.last_state == AM_W_WAIT_SEAT);
	OK(tt_ledger_count("reason=no-seat") == 1);
	g_log.probe_rc = 0;			/* 登录（席位出现） */
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 1 && st.attempts == 1);
	OK(st.last_state == AM_W_MOUNTED);
	rec_sole_name(name);
	OK(am_rec_read(&g_c, name, &r) == 0 && r.uid == 1000);
	OK(r.fsid == fsid0);			/* 同一张盘，身份一致 */
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);

	/* ---- (4) 弹出（约束 A：状态落 /run 注册表，不在进程内存）：
	 *     属主弹出 → <dev>.eject 落盘；之后连跑两轮独立的 watch（=
	 *     看门进程重启过）都认得这张盘，不再挂 ---- */
	log_reset();
	as_seat();				/* 属主（uid 1000）弹出 */
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(am_eject_mark_read(&g_c, "sdb1", &mk) == 0);
	OK(mk.fsid == fsid0 && mk.fsid != 0);
	OK(strcmp(mk.dev, "sdb1") == 0 && strcmp(mk.majmin, "8:49") == 0);
	OK(strcmp(mk.fstype, "vfat") == 0 && mk.uid == 1000);
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 2);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0 && st.attempts == 0);
	OK(st.last_state == AM_W_EJECTED);

	/* ---- (5) 介质取走（udev 数据里一度没有文件系统）→ 标记被清；
	 *     同一张盘插回 → 再挂（D5b E 的「同一张盘再插入」） ---- */
	snprintf(p, sizeof(p), "%s/b8:49", g_c.udev_data_dir);
	write_file(p, "");
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	OK(st.last_state == AM_W_EMPTY);
	OK(am_eject_mark_read(&g_c, "sdb1", NULL) != 0);	/* 标记已清 */
	write_file(p, UDEV_VFAT_MYDISK);			/* 插回同一张 */
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	OK(g_log.n_mount == 1 && st.last_state == AM_W_MOUNTED);
	rec_sole_name(name);
	OK(am_rec_read(&g_c, name, &r) == 0 && r.fsid == fsid0);

	/* ---- (6) 换一张（身份不同）：旧标记作废、新介质挂上（D5b E）；
	 *     弹出它留标记，再换成另一张 → 一样挂上 ---- */
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(am_eject_mark_read(&g_c, "sdb1", &mk) == 0 && mk.fsid == fsid0);
	write_file(p, UDEV_VFAT_DISKB);			/* 换一张 */
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	OK(g_log.n_mount == 1 && st.last_state == AM_W_MOUNTED);
	rec_sole_name(name);
	OK(am_rec_read(&g_c, name, &r) == 0);
	OK(r.fsid != fsid0);			/* 新介质的身份 */
	OK(strcmp(r.fstype, "vfat") == 0);
	/* 弹出新的、再换回第一张 → 标记（第二张的身份）作废、挂上 */
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	write_file(p, UDEV_VFAT_MYDISK);
	log_reset();
	memset(&st, 0, sizeof(st));
	watch_opts_fast(&o, 1);
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	OK(g_log.n_mount == 1);
	rec_sole_name(name);
	OK(am_rec_read(&g_c, name, &r) == 0 && r.fsid == fsid0);
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);

	/* ---- (7) 设备没了：先等 systemd 来停（几轮 GONE），等超了自己
	 *     收口退 0——目录、记录、审计齐全（等价 clean 的清理分支） ---- */
	fixture_dev_gone("sdb1");
	log_reset();
	watch_opts_fast(&o, 0);			/* 不限轮数 */
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(st.exit_reason == 1);
	OK(st.ticks == 4);			/* 0/10/20 <30 等，30 收口 */
	OK(g_log.n_umount == 1 && g_log.last_umount_flags == (int)MNT_DETACH);
	OK(!rec_exists(name) && !path_is_dir(tgt));
	OK(kern_top(tgt, NULL) != 0);
	OK(ledger_line_has("remove dev=sdb1", "result=ok", NULL));

	/* ---- (8) enabled=0：不尝试，这张介质标记为已处理 ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, "enabled = 0\n");
	as_root();
	watch_opts_fast(&o, 2);
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0 && st.attempts == 0);
	OK(st.last_state == AM_W_DONE);

	/* ---- (9) 挂载失败：退避重试（生产 1s/2s/4s/8s，这里 10ms 起）
	 *     到上限 5 次 → 放弃这张介质（换盘或重启才再试） ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	g_log.mount_rc = -1;
	watch_opts_fast(&o, 40);		/* 上限足够走完 5 次尝试 */
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(st.attempts == 5 && g_log.n_mount == 5);
	OK(st.last_state == AM_W_DONE);
	OK(strcmp(st.last_code, "E_MOUNT_FAILED") == 0);
	g_log.mount_rc = 0;

	/* ---- (10) 坏 conf：尝试回 E_CONF、审计点名，watch 进入退避 ---- */
	log_reset();
	write_file(g_c.conf_path, "enabled = banana\n");
	watch_opts_fast(&o, 1);
	memset(&st, 0, sizeof(st));
	OK(am_watch_run(&g_c, "sdb1", &o, &st) == AM_EXIT_OK);
	OK(st.attempts == 1);
	OK(strcmp(st.last_code, "E_CONF") == 0);
	OK(st.last_state == AM_W_RETRY);
	OK(ledger_line_has("reason=conf-bad", "result=fail", NULL));

	/* ---- (11) 仅 root；设备名白名单 ---- */
	as_seat();
	OK(t_watch(&g_c, "sdb1") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	g_log.fake_uid = 1000;
	g_log.fake_euid = 1000;
	OK(t_watch(&g_c, "sdb1") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	as_root();
	OK(t_watch(&g_c, "../escape") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
}

/* =========================================================================
 * 上机返工三版 · clean（D5b F / D6 G、H、I）
 * ========================================================================= */
static void test_v3_clean(void)
{
	char tgt[4096], name[AM_NAME_MAX], msg[8192];

	/* ---- 设备在、挂着：不挂也不卸（D5b F：弹出后 stop 不得重挂——
	 *      第二版 ExecStop=mount %i 会重新挂上）；零审计 ---- */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);
	base_of(tgt, name);
	log_reset();
	as_root();
	cap_begin();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_mount == 0 && g_log.n_umount == 0);
	OK(rec_exists(name) && path_is_dir(tgt) && kern_top(tgt, NULL) == 0);
	OK(tt_ledger_count("remove dev=sdb1") == 0);
	OK(strstr(msg, "无事可做") != NULL && strstr(msg, "不挂也不卸") != NULL);
	OK(g_log.n_chdir >= 1 && strcmp(g_log.last_chdir, "/") == 0);

	/* ---- 设备在、挂载已不在（别人卸的）：收口目录与记录（external） ---- */
	OK(kern_unmount(tgt) == 0);
	log_reset();
	as_root();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(!rec_exists(name) && !path_is_dir(tgt));
	OK(ledger_line_has("remove dev=sdb1", "by=external", NULL));

	/* ---- 弹出后盘留在机里、单元被停：clean 不动「已弹出」标记，
	 *      也不重挂（F 的完整形态；watch 之后认标记不挂） ---- */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	rec_sole_name(name);
	log_reset();
	as_seat();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	log_reset();
	as_root();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	OK(g_log.n_mount == 0);
	OK(am_eject_mark_read(&g_c, "sdb1", NULL) == 0);	/* 标记还在 */

	/* ---- 设备没了、还挂着（systemd 还没来得及卸）：本程序卸 + 兜底
	 *      （by=helper） ---- */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);
	base_of(tgt, name);
	fixture_dev_gone("sdb1");
	log_reset();
	as_root();
	cap_begin();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 1 && g_log.last_umount_flags == (int)MNT_DETACH);
	OK(g_log.self_fds_at_umount == 0);
	OK(!rec_exists(name) && !path_is_dir(tgt));
	OK(ledger_line_has("remove dev=sdb1", "by=helper", NULL));
	OK(strstr(msg, "清理分支") != NULL);

	/* ---- 设备没了、systemd 先卸了挂载：ExecStop 兜底只收口目录与
	 *      记录，审计补上（D6 主案；第二版这里「无事可做」没审计） ---- */
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);
	base_of(tgt, name);
	OK(kern_unmount(tgt) == 0);		/* systemd 的挂载单元先卸 */
	fixture_dev_gone("sdb1");		/* 设备消失 → BindsTo 停单元 */
	log_reset();
	as_root();
	cap_begin();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	cap_end(msg, sizeof(msg));
	OK(g_log.n_umount == 0);
	OK(!rec_exists(name) && !path_is_dir(tgt));
	OK(ledger_line_has("remove dev=sdb1", "by=systemd", NULL));
	OK(strstr(msg, "清理分支") != NULL && strstr(msg, "兜底") != NULL);

	/* ---- 设备没了、无记录：无事可做（文案分得清，D6 I）；账本不动 ---- */
	log_reset();
	as_root();
	{
		int n0 = tt_ledger_count("remove dev=sdb1");

		cap_begin();
		OK(t_clean(&g_c, "sdb1") == AM_EXIT_OK);
		CODE_IS("OK");
		cap_end(msg, sizeof(msg));
		OK(strstr(msg, "无事可做") != NULL &&
		   strstr(msg, "不在位") != NULL);
		OK(tt_ledger_count("remove dev=sdb1") == n0);
	}

	/* ---- 仅 root；设备名白名单 ---- */
	as_seat();
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	g_log.fake_uid = 1000;
	g_log.fake_euid = 1000;
	OK(t_clean(&g_c, "sdb1") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	as_root();
	OK(t_clean(&g_c, "../escape") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
	OK(t_clean(&g_c, "") == AM_EXIT_USAGE);
	CODE_IS("E_USAGE");
}

/* =========================================================================
 * 上机返工三版 · eject 的席位豁免与「已弹出」标记（D5 / 约束 A）
 * ========================================================================= */
static void test_v3_eject_rules(void)
{
	char tgt[4096], name[AM_NAME_MAX];
	struct am_rec r;
	struct am_eject_mark mk;

	/* 属主弹（rule=owner）；标记带介质身份落盘 */
	fixture_reset();
	fixture_dev("sdb1", 8, 49, 1, UDEV_VFAT_MYDISK);
	write_file(g_c.conf_path, GOOD_CONF);
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);
	CODE_IS("OK");
	snprintf(tgt, sizeof(tgt), "%.4095s", g_log.last_mount_tgt);
	base_of(tgt, name);
	OK(am_rec_read(&g_c, name, &r) == 0 && r.fsid != 0);
	log_reset();
	as_seat();				/* 属主（uid 1000） */
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(ledger_line_has("eject name=", "rule=owner", NULL));
	OK(am_eject_mark_read(&g_c, "sdb1", &mk) == 0);
	OK(mk.fsid == r.fsid);
	/* 标记与文件名互证：dev 对不上 = 没有标记 */
	{
		char p[4096];

		snprintf(p, sizeof(p), "%s/sdb1.eject", g_reg);
		write_file(p, "version=1\ndev=sdz9\nmajmin=8:49\nfs=vfat\n"
			   "fsid=1\nuid=0\n");
		OK(am_eject_mark_read(&g_c, "sdb1", NULL) != 0);
		OK(am_eject_mark_read(&g_c, "sdz9", NULL) != 0);/* fsid 对不上
								   自己的介质身份：也没有效 */
	}
	am_eject_mark_clear(&g_c, "sdb1");
	OK(am_eject_mark_read(&g_c, "sdb1", NULL) != 0);

	/* root 弹（rule=root） */
	log_reset();
	as_root();
	OK(t_mount(&g_c, "sdb1") == AM_EXIT_OK);	/* 挂上：顺带清旧标记 */
	CODE_IS("OK");
	rec_sole_name(name);
	log_reset();
	as_root();
	OK(t_eject(&g_c, name) == AM_EXIT_OK);
	CODE_IS("OK");
	OK(ledger_line_has("eject name=", "rule=root", NULL));

	/* 当时的席位用户弹别人的盘（属主 2000）：放行，rule=seat */
	{
		char mp[4096];

		media_path(mp, sizeof(mp), "Other");
		OK(mkdir(mp, 0755) == 0);
		write_rec("Other", "sdc1", "8:50", 2000, NULL);
		kern_mount(mp, "8:50");
		log_reset();
		as_seat();			/* ruid 1000 = 探测到的席位 */
		OK(t_eject(&g_c, "Other") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(ledger_line_has("eject name=Other", "rule=seat", NULL));
		/* fsid==0 的记录（旧版格式）没有标记可写 */
		OK(am_eject_mark_read(&g_c, "sdc1", NULL) != 0);
	}

	/* 不是属主也不是席位（nobody 65534）→ 拒 5，审计 deny */
	{
		char mp[4096];

		media_path(mp, sizeof(mp), "Other");
		OK(mkdir(mp, 0755) == 0 || errno == EEXIST);
		write_rec("Other", "sdc1", "8:50", 2000, NULL);
		kern_mount(mp, "8:50");
		log_reset();
		g_log.fake_uid = 65534;		/* setuid 形态的 nobody */
		g_log.fake_euid = 0;
		OK(t_eject(&g_c, "Other") == AM_EXIT_DENY);
		CODE_IS("E_UID_MISMATCH");
		OK(ledger_line_has("reason=uid-mismatch", "result=deny", NULL));
		OK(rec_exists("Other"));	/* 记录未被越权删 */
	}

	/* 固定席位（①）也是「当时的席位用户」：conf 指定 1000，属主 2000，
	 * ruid 1000 → rule=seat。复用上一块留下的记录与挂载（nobody 被拒后
	 * 记录还在），不再重写 */
	{
		write_file(g_c.conf_path,
			   "enabled = 1\nseat_uid = 1000\nallow_extra = sdc1\n");
		log_reset();
		g_log.fake_uid = 1000;
		g_log.fake_euid = 0;
		OK(rec_exists("Other"));	/* 上一块留下的 */
		OK(t_eject(&g_c, "Other") == AM_EXIT_OK);
		CODE_IS("OK");
		OK(ledger_line_has("eject name=Other", "rule=seat", NULL));
	}

	/* 注册表里的 .eject 不是记录：枚举/清扫不认它 */
	{
		char p[4096];
		struct stat st;

		snprintf(p, sizeof(p), "%s/Stray.eject", g_reg);
		write_file(p, "version=1\ndev=sdb1\nmajmin=8:49\nfs=vfat\n"
			   "fsid=ff\nuid=0\n");
		log_reset();
		as_root();
		OK(t_mount(&g_c, "zzz") == AM_EXIT_OK);	/* 触发一次清扫 */
		CODE_IS("OK");
		OK(lstat(p, &st) == 0 && S_ISREG(st.st_mode));	/* 没被动 */
		OK(am_rec_read(&g_c, "Stray", &r) != 0);	/* 不当记录 */
	}
}

/* =========================================================================
 * main
 * ========================================================================= */
struct group {
	const char *name;
	void (*fn)(void);
};

static const struct group groups[] = {
	{ "label", test_label_sanitize },
	{ "nameconflict", test_name_conflict },
	{ "fstype", test_fstype_table },
	{ "devchain", test_dev_chain },
	{ "mountinfo", test_mountinfo },
	{ "perms", test_permissions },
	{ "rec", test_rec_io },
	{ "mountflow", test_mount_flow },
	{ "eject", test_eject_flow },
	{ "r1", test_r1_kernel_busy },
	{ "r2", test_r2_stale_dir },
	{ "r4", test_r4_seat_exe },
	{ "r5", test_r5_conf_seat_uid },
	{ "r6", test_r6_read_file_loop },
	{ "r7", test_r7_rec_nofollow },
	{ "r9", test_r9_audit_no_home_shadow },
	{ "d1", test_d1_conf_trailing_comment },
	{ "d2", test_d2_options_flags_only },
	{ "d3", test_d3_conf_diag_named },
	{ "v3seat", test_v3_seat_sources },
	{ "v3watch", test_v3_watch },
	{ "v3clean", test_v3_clean },
	{ "v3ej", test_v3_eject_rules },
	{ "x1ej", test_x1_eject_unlock },
	{ "x1mk", test_x1_marker },
	{ "x1sw", test_x1_sweep },
	{ "codes", test_codes_contract },
};

int main(int argc, char **argv)
{
	int i, g;

	am_sys = &test_syscalls;
	fixture_reset();		/* 首组不带 fixture_reset 也有夹具 */

	if (argc > 1) {
		for (i = 1; i < argc; i++) {
			for (g = 0; g < (int)(sizeof(groups) / sizeof(groups[0]));
			     g++)
				if (strcmp(argv[i], groups[g].name) == 0)
					break;
			if (g == (int)(sizeof(groups) / sizeof(groups[0]))) {
				printf("unknown group: %s\n", argv[i]);
				return 2;
			}
			groups[g].fn();
		}
	} else {
		for (g = 0; g < (int)(sizeof(groups) / sizeof(groups[0])); g++)
			groups[g].fn();
	}

	/* 结果码覆盖：码表里每一项都被走到过，只除了写明「只在竞态窗口里才
	 * 可能出现」的那几个（code_race_only，见 test_codes_contract）。
	 * 只在全量跑时判（按组名单独跑本来就走不全）。 */
	if (argc == 1) {
		int i, j, miss = 0;

		for (i = 0; i < N_CODES; i++) {
			int race = 0;

			if (g_codes[i].hits == 0) {
				for (j = 0; j < (int)(sizeof(code_race_only) /
					 sizeof(code_race_only[0])); j++)
					if (strcmp(g_codes[i].code,
						   code_race_only[j]) == 0)
						race = 1;
				if (!race) {
					miss++;
					printf("CODE-UNCOVERED %s\n",
					       g_codes[i].code);
				}
			}
		}
		OK(miss == 0);
	}
	/* 各组经 fixture_reset 自带隔离；这里清掉最后一组的临时目录 */
	fixture_wipe();
	/* 被测代码不得泄漏描述符（全组跑完 fd 表必须清空） */
	OK(g_kfd_n == 0);

	printf("aik-automount unit: %d checks, %d failed\n", ok_count,
	       ok_fail);
	if (ok_fail) {
		printf("Unit: FAIL\n");
		return 1;
	}
	printf("Unit: all passed\n");
	return 0;
}
