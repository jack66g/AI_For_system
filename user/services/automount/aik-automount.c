/* SPDX-License-Identifier: GPL-2.0 */
/*
 * aik-automount.c - 可移动介质自动挂载与弹出辅助（AM-1，P1+P3 合一件）
 *
 * 设计稿：work/gui-refresh/design/removable-media/design.md（§3 方案、
 * §4 安全面、§5.1 单测清单、§7 六项拍板全部按推荐落实）。
 *
 * 一个二进制四个子命令 + 三个自检/诊断入口（§3.3/§3.4）：
 *   mount <dev>   仅 root（手工，或 watch 另起的子进程；setuid 内验真
 *                 root）。设备已消失 = 转清理分支（§3.3 拔盘）。
 *   watch <dev>   仅 root（模板单元的主进程，上机返工三版）：每台设备一个
 *                 看守进程，只轮询 sysfs 与 /run/udev/data——等席位出现、
 *                 等同一设备里换了介质；每次挂载尝试另起子进程、带超时。
 *   clean <dev>   仅 root（模板单元的 ExecStop，上机返工三版）：设备不在
 *                 才清理并补审计；设备还在、挂载还在就什么都不做。
 *   eject <名>    席位用户（setuid-root 4750 root:aik-gate）；EBUSY 退 16。
 *   --selftest    纯函数自检（出厂可用；任意身份；不读任何真实路径上的配置）。
 *   --check-conf [路径]
 *                 只读核对配置（上机返工二版）：走的就是 mount 用的那条
 *                 解析路径，读的就是 mount 读的那个文件。装好后跑一次，
 *                 配置有问题当场点名，不用等到插盘才发现拒挂一切。
 *   --seat        只读打印席位 uid 与来源编号（上机返工三版）。
 *
 * 上机返工三版改的四处（第二版上机验收不通过；候选机内核 6.18.66 +
 * systemd 249.11，设计稿 §3.3/§3.4「第三版设计，待上机验收」）：
 *   D4 单元不再带 ProtectSystem/ProtectHome——任何会建文件系统命名空间的
 *      选项都把挂载传播改成 MS_SLAVE，这里做的挂载宿主看不到（见单元注释）；
 *   D5 席位——没有席位就不挂（原先兜底成 uid=0，登录前挂上的盘席位用户
 *      读不了弹不出）；来源六条见头文件与 am_seat_resolve；文字控制台版的
 *      root 文字会话是合法席位；eject 许可放宽到「当时的席位用户」；
 *   D5b 换介质——systemd 249 只在设备单元第一次 active 时处理
 *      SYSTEMD_WANTS，一直在位的设备靠 watch 等换盘；udev 规则用
 *      SYSTEMD_READY 让设备单元在介质来去时重新 active；ExecStop 换成 clean；
 *   D6 审计——注销任何一条注册记录都发一行 remove（原先「清扫陈旧记录」
 *      那一支不发，设备移除在账本里没有痕迹）。
 *
 * 上机返工二版修的三处（都在本文件；候选机内核 6.18.66 实跑咬出来的；三版沿用）：
 *   D1 conf 的行尾注释——出厂配置每个值后面带「# …」，第一版把它当成值的
 *      一部分，出厂镜像里自动挂载从来没工作过（单测与 --selftest 当初都不
 *      加载树里真正的出厂配置）；见 am_conf_load_ex；
 *   D2 标准挂载选项（nosuid/nodev/noexec/ro）只经 flags 传——第一版还把它
 *      们写在选项串开头，内核 6.18 的 vfat 报 Unknown parameter 并回
 *      EINVAL（构建机的 6.8 容忍，在那上面测不出）；见 am_fs_options；
 *   D3 坏值要点名——第一版只说「含坏值，拒挂一切」；见 am_conf_bad。
 *
 * 输出面（x1r2 语言口径）：本程序以 root 身份运行，读到的语言设置是
 * root 的那一份，不是发起用户的——它打印的句子不能原样给用户看。所以
 * 对调用方只回一行稳定 ASCII 结果码（stdout：OK / E_*，码表见头文件
 * AM_RESULT_CODES_*），人话只写 stderr（systemd 收进 journal）；用户看
 * 到的句子由桌面一侧按码用 L_() 翻译。两个子命令函数的全部返回都经
 * am_result()（tests/test_wiring.sh 静态核对），不会有一条路径漏记码。
 *
 * 加固清单（设计 §4.5，逐条对应本文件证据）：
 *   1) 静态链接（Makefile -static；免疫 LD_PRELOAD/LD_LIBRARY_PATH）；
 *   2) 不读任何环境变量（conf 路径写死；审计回退只写 root 账本，
 *      euid!=0 的误装形态行仅入 stderr——root 永不写用户 HOME；
 *      x1r2 删掉不可达的「席位影子写 + seteuid 降权」死代码分支，
 *      评审 F12）；
 *   3) argv 严格白名单（main 只认四个形态，见下；--check-conf 的路径参数
 *      只在进程不比调用方更特权时受理，见 am_cmd_check_conf）；
 *   4) 路径参数只收净化名（am_name_ok：无 '/'、无控制字节、无前导
 *      '.'、合法 UTF-8）；
 *   5) 卸载/删目录不持挂载点自己的描述符（x1r2 改法，评审 F1：内核
 *      对严格 umount2 的忙判定=引用计数>2，持挂载点 fd 即自绊 EBUSY）：
 *      持父目录 media_dir 的 fd；挂载点目录身份在 mount 流程 mkdir
 *      之后、mount(2) 之前用 fstatat(父fd, 名, AT_SYMLINK_NOFOLLOW)
 *      取并记进 .rec，卸载后再取一次对账，st_dev+st_ino 一致才
 *      unlinkat(AT_REMOVEDIR)（防卸载窗口内换掉目录的竞态；卸载前
 *      不能临时取——那时取到的是盘上文件系统自己的根）；
 *      卸载前按 mountinfo 核对挂在该路径的设备 maj:min == 记录值
 *      （评审 F5）；
 *   6) 审计带 uid（datagram → aik-auditd 按 SO_PEERCRED 重算身份；
 *      回退行用真实 getuid 组行）。
 * 设备校验链（§4.4 四步）+ 可移动位检查见 am_dev_chain_check /
 * am_removable_ok；凭空 uevent 打不进这条链。
 *
 * 可注入面（§5.1）：mount/umount2/open_dir/fstatat/unlinkat/close/
 * mkdir/rmdir/unlink/lstat/stat/flock/读小文件/getuid/geteuid/席位探测/
 * 建标记文件/设备解锁/列目录收进 struct am_syscalls（am_sys 全局指针，
 * 生产默认 = libc；单测注入记录器，umount2 桩按注入表跟踪的 open/close
 * 模拟内核忙判定——严格卸载 flags==0 时本进程还有打开在该挂载点上的
 * fd 即 EBUSY。先例：as_hotplug TEST ONLY hooks）。
 *
 * 两件收尾（弹出与残留的验收带出来的）：
 *   光驱弹出成功后补一条「允许取出介质」（CDROM_LOCKDOOR 0，NDELAY 打开，
 *   不吐盘）：光驱的 PREVENT 位在有人以普通方式打开设备期间是置位的，
 *   物理键与宿主软件都会被挡；盘已安全卸载，解锁是尽力而为——失败不回
 *   滚、不进审计字段（码表不动），只在 stderr 写一句人话，退出码不变；
 *   成功文案按设备型别区分（光驱说「可以取出光盘了」，不是「可拔出设
 *   备」）。判定以 sysfs 设备类型为准（device/type = 5），不只看名字。
 *   挂载点目录带所有权标记（.aik-mount，mkdir 之后、mount(2) 之前放入，
 *   所有删目录的路径先摘标记再删）；watch 启动扫一遍 /media，把「本程序
 *   建的、空、root 属主、没有挂载、没有注册记录」的关机残留收掉（关机
 *   时 systemd 只卸载、注册表随内存盘消失，残留原本永远没人收，同名盘
 *   的名字逐轮 -(2)、-(3) 漂移）。清扫只写 journal、不发审计行。
 *
 * 构建：make -C user/services/automount（静态链接，setuid 生产件）；
 *       make -C user/services/automount test（普通构建单测；
 *       test-asan 再跑一遍 ASAN+UBSAN——消毒器与 setuid 件不兼容，
 *       被测对象按普通构建单独编一份，不给 setuid 产物加消毒器）。
 */
#define _GNU_SOURCE		/* SOCK_CLOEXEC 语义、strtok_r 等 */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <dirent.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <linux/cdrom.h>		/* CDROM_LOCKDOOR：光驱弹出后允许取出 */

#include "aik_automount.h"
#include "audit/audit_line.h"

/* =========================================================================
 * 可注入系统调用面：生产默认 = libc
 * ========================================================================= */
static int libc_seat_probe(const struct am_ctx *c, unsigned int *uid,
			    unsigned int *gid, int *source);

static int libc_chdir(const char *path)
{
	return chdir(path);
}

static int libc_sleep_ms(unsigned ms)
{
	struct timespec ts;

	ts.tv_sec = (time_t)(ms / 1000);
	ts.tv_nsec = (long)(ms % 1000) * 1000000L;
	while (nanosleep(&ts, &ts) != 0) {
		if (errno != EINTR)
			return -1;
	}
	return 0;
}

/* 两个新钩子留 NULL 时用 libc 的（外部移植件的旧注入表也能跑） */
static int am_sleep_ms(unsigned ms)
{
	if (am_sys->sleep_ms)
		return am_sys->sleep_ms(ms);
	return libc_sleep_ms(ms);
}

/* 三个动词（watch / mount / clean）进门先把当前目录挪到 /：不在挂载点下
 * 留当前目录（上机返工三版）。 */
static int am_chdir_root(void)
{
	if (am_sys->chdir)
		return am_sys->chdir("/");
	return chdir("/");
}

static long long am_now_ms(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return 0;
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int libc_read_file(const char *path, char *buf, size_t cap)
{
	int fd;
	size_t off = 0;

	if (!path || !buf || cap == 0)
		return -1;
	/* O_NOFOLLOW（x1r2，评审 F4）：.rec 读路径与写路径同权限收敛；
	 * 对 sysfs/procfs/udev data/conf 的读无影响（最终组件都是真文件，
	 * 路径中段的目录符号链接不受 O_NOFOLLOW 限制）。 */
	fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
	if (fd < 0)
		return -1;
	/* 循环 read 到 EOF 或上限（x1r2，评审 F8：单次 read 对 procfs/
	 * 大 mountinfo 可能取不全，幂等检测会漏判）。 */
	while (off + 1 < cap) {
		ssize_t n = read(fd, buf + off, cap - 1 - off);

		if (n < 0) {
			int e = errno;

			if (e == EINTR)
				continue;
			close(fd);
			errno = e;
			return -1;
		}
		if (n == 0)
			break;			/* EOF */
		off += (size_t)n;
	}
	close(fd);
	buf[off] = '\0';
	return 0;
}

/* open(2) 是变参函数，不能直赋固定签名指针；包一层 */
static int libc_open_dir(const char *path, int flags)
{
	return open(path, flags);
}

/* 建空文件（挂载点所有权标记）：O_EXCL——目录是刚 mkdir 出来的，标记
 * 已在就是有人抢在前面动过，按失败处理 */
static int libc_create_file(const char *path, mode_t mode)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC |
		      O_NOFOLLOW, mode);

	if (fd < 0)
		return -1;
	if (close(fd) != 0)
		return -1;
	return 0;
}

/* 光驱「允许取出介质」：NDELAY 打开不发 PREVENT（内核对不带 O_NONBLOCK
 * 的打开会先锁门），CDROM_LOCKDOOR 0 清 keeplocked 并发 ALLOW，关闭时
 * release 再发一次 ALLOW（无害）。不吐盘。 */
static int libc_dev_unlock(const char *devnode)
{
	int fd, rc;

	fd = open(devnode, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return -1;
	rc = ioctl(fd, CDROM_LOCKDOOR, 0);
	close(fd);
	return rc == 0 ? 0 : -1;
}

/* 列目录深度 1：逐项名字回调（. .. 不回调） */
static int libc_list_dir(const char *path, int (*cb)(const char *name,
						     void *ud), void *ud)
{
	DIR *d = opendir(path);
	struct dirent *de;

	if (!d)
		return -1;
	while ((de = readdir(d)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 ||
		    strcmp(de->d_name, "..") == 0)
			continue;
		if (cb(de->d_name, ud) != 0)
			break;
	}
	closedir(d);
	return 0;
}

const struct am_syscalls am_libc_syscalls = {
	.mount		= mount,
	.umount2	= umount2,
	.open_dir	= libc_open_dir,
	.fstatat	= fstatat,
	.unlinkat	= unlinkat,
	.close		= close,
	.mkdir		= mkdir,
	.rmdir		= rmdir,
	.unlink		= unlink,
	.lstat		= lstat,
	.stat		= stat,
	.flock		= flock,
	.read_file	= libc_read_file,
	.getuid		= getuid,
	.geteuid	= geteuid,
	.seat_probe	= libc_seat_probe,
	.chdir		= libc_chdir,
	.sleep_ms	= libc_sleep_ms,
	.create_file	= libc_create_file,
	.dev_unlock	= libc_dev_unlock,
	.list_dir	= libc_list_dir,
};

/* 新钩子留 NULL 时用 libc 的（外部移植件的旧注入表也能跑） */
static int am_create_file(const char *path, mode_t mode)
{
	if (am_sys->create_file)
		return am_sys->create_file(path, mode);
	return libc_create_file(path, mode);
}

static int am_dev_unlock(const char *devnode)
{
	if (am_sys->dev_unlock)
		return am_sys->dev_unlock(devnode);
	return libc_dev_unlock(devnode);
}

static int am_list_dir(const char *path, int (*cb)(const char *name,
						   void *ud), void *ud)
{
	if (am_sys->list_dir)
		return am_sys->list_dir(path, cb, ud);
	return libc_list_dir(path, cb, ud);
}

const struct am_syscalls *am_sys = &am_libc_syscalls;

void am_ctx_default(struct am_ctx *c)
{
	c->media_dir	= AM_MEDIA_DIR;
	c->reg_dir	= AM_REG_DIR;
	c->conf_path	= AM_CONF_PATH;
	c->udev_data_dir = AM_UDEV_DATA_DIR;
	c->sys_block	= AM_SYS_BLOCK;
	c->dev_dir	= AM_DEV_DIR;
	c->mntinfo	= AM_MNTINFO;
	c->audit_ledger	= AM_AUDIT_LEDGER;
	c->proc_root	= AM_PROC_ROOT;
	c->edition_path	= AM_EDITION_PATH;
}

/* =========================================================================
 * 小工具
 * ========================================================================= */
static char *am_trim(char *s)
{
	size_t n;

	while (*s == ' ' || *s == '\t')
		s++;
	n = strlen(s);
	while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'))
		s[--n] = '\0';
	return s;
}

/* 组路径；返回 0=ok，-1=会截断 */
static int am_path(char *dst, size_t cap, const char *a, const char *b)
{
	int n = snprintf(dst, cap, "%s/%s", a, b);

	if (n <= 0 || (size_t)n >= cap)
		return -1;
	return 0;
}

static int am_write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;

	while (off < len) {
		ssize_t w = write(fd, buf + off, len - off);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		off += (size_t)w;
	}
	return 0;
}

/* =========================================================================
 * UTF-8 与卷标净化（§3.4；纯函数，单测主面）
 * ========================================================================= */
int am_utf8_check(const char *s, size_t n)
{
	size_t i = 0;

	while (i < n) {
		unsigned char b = (unsigned char)s[i];
		size_t need, k;
		unsigned long cp;

		if (b < 0x80) {
			i++;
			continue;
		}
		if ((b & 0xE0) == 0xC0)
			need = 1;
		else if ((b & 0xF0) == 0xE0)
			need = 2;
		else if ((b & 0xF8) == 0xF0)
			need = 3;
		else
			return -1;		/* 0xF8..0xFF / 0xC0,0xC1 由下查 */
		if (i + need >= n)
			return -1;		/* 序列越界 */
		for (k = 1; k <= need; k++)
			if (((unsigned char)s[i + k] & 0xC0) != 0x80)
				return -1;	/* 后继不是 10xxxxxx */
		if (need == 1 && b < 0xC2)
			return -1;		/* 过长编码 C0/C1 */
		if (need == 2) {
			cp = ((unsigned long)(b & 0x0F) << 12) |
			     ((unsigned long)(s[i + 1] & 0x3F) << 6) |
			     ((unsigned long)(s[i + 2] & 0x3F));
			if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))
				return -1;	/* 过长/代理区 */
		}
		if (need == 3) {
			cp = ((unsigned long)(b & 0x07) << 18) |
			     ((unsigned long)(s[i + 1] & 0x3F) << 12) |
			     ((unsigned long)(s[i + 2] & 0x3F) << 6) |
			     ((unsigned long)(s[i + 3] & 0x3F));
			if (cp < 0x10000 || cp > 0x10FFFF)
				return -1;
		}
		i += need + 1;
	}
	return 0;
}

/*
 * 卷标净化（设计 §3.4）：
 *   控制字节（<0x20、0x7f）、' '、'/'、'\\' → '_'；
 *   其余 ASCII 原样；非法 UTF-8 字节 → '_'（合法多字节序列原样保留——
 *   中文卷标等）；48 字节上限，多字节序列不拆（放不下整段即停）；
 *   去前导 '.'（挂载点不做隐藏目录）；净化结果无字母数字且无多字节
 *   （全空/纯符号）→ "udisk"。dst 恒非空，返回长度。
 */
size_t am_label_sanitize(char dst[AM_NAME_MAX], const char *src)
{
	char tmp[AM_LABEL_BYTES + 4];
	size_t j = 0, i = 0, len;
	int has_alnum = 0;

	if (!src)
		src = "";
	len = strlen(src);
	while (i < len && j < AM_LABEL_BYTES) {
		unsigned char b = (unsigned char)src[i];
		size_t need;

		if (b < 0x20 || b == 0x7f || b == '/' || b == '\\' ||
		    b == ' ') {
			tmp[j++] = '_';
			i++;
			continue;
		}
		if (b < 0x80) {
			if (isalnum(b))
				has_alnum = 1;
			tmp[j++] = (char)b;
			i++;
			continue;
		}
		if ((b & 0xE0) == 0xC0)
			need = 1;
		else if ((b & 0xF0) == 0xE0)
			need = 2;
		else if ((b & 0xF8) == 0xF0)
			need = 3;
		else {
			tmp[j++] = '_';		/* 0x80-0xBF/0xF8-0xFF 裸字节 */
			i++;
			continue;
		}
		if (i + need >= len ||
		    am_utf8_check(src + i, need + 1) != 0) {
			tmp[j++] = '_';		/* 非法 UTF-8 → '_' */
			i++;
			continue;
		}
		if (j + need + 1 > AM_LABEL_BYTES)
			break;			/* 48 字节边界，整段放下才收 */
		memcpy(tmp + j, src + i, need + 1);
		j += need + 1;
		has_alnum = 1;			/* 合法多字节视同有内容 */
		i += need + 1;
	}
	/* 去前导 '.'（隐藏目录防制） */
	{
		size_t k = 0;

		while (k < j && tmp[k] == '.')
			k++;
		if (k) {
			memmove(tmp, tmp + k, j - k);
			j -= k;
		}
	}
	if (j == 0 || !has_alnum) {
		/* 全空 / 纯符号（如 "___"、"///"、全空格）→ 兜底名 */
		snprintf(dst, AM_NAME_MAX, "udisk");
		return strlen(dst);
	}
	if (j >= AM_NAME_MAX)
		j = AM_NAME_MAX - 1;
	memcpy(dst, tmp, j);
	dst[j] = '\0';
	return j;
}

/* 设备名白名单 ^[a-z0-9]{1,32}$（§4.4 第 1 步） */
int am_devname_ok(const char *dev)
{
	size_t n;

	if (!dev)
		return 0;
	n = strlen(dev);
	if (n < 1 || n > AM_DEVNAME_MAX)
		return 0;
	for (size_t i = 0; i < n; i++) {
		char ch = dev[i];

		if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')))
			return 0;
	}
	return 1;
}

/* eject 入参白名单：净化名（§4.5 第 4 条——路径参数只收净化名） */
int am_name_ok(const char *name)
{
	size_t n;

	if (!name)
		return 0;
	n = strlen(name);
	if (n < 1 || n >= AM_NAME_MAX)
		return 0;
	if (name[0] == '.')
		return 0;			/* 前导 '.' / "." / ".." */
	for (size_t i = 0; i < n; i++) {
		unsigned char b = (unsigned char)name[i];

		if (b < 0x20 || b == 0x7f || b == '/')
			return 0;		/* 控制字节与路径分隔 */
	}
	if (am_utf8_check(name, n) != 0)
		return 0;			/* 只收合法 UTF-8 */
	return 1;
}

/* =========================================================================
 * conf 解析（§3.5）
 *
 * 一行的样子：`键 = 值   # 给人看的话`。# 起是注释：整行的、跟在值后面的
 * 都算，先在该行第一个 # 处截断再取值（上机返工二版 D1——第一版只认整行
 * 注释，出厂配置每个值后面那句注释被当成值的一部分，四个开关全成坏值，
 * 装出来的机器对每一回挂载都回 E_CONF）。值里不会出现 #：开关只收 0/1，
 * seat_uid 只收十进制数，设备名白名单是 ^[a-z0-9]+$。
 *
 * 坏值 = 整份拒绝，并且逐处点名：行号、键、原值、这个键收什么（上机返工
 * 二版 D3——第一版只说「含坏值，拒挂一切」）。
 *
 * 读不到分三种：文件缺位 = 出厂默认（单元有 ConditionPathExists，这是
 * 唯一「不在也能挂」的情形）；在位却读不到（不是普通文件、是符号链接、
 * I/O 错……）= 拒挂一切——不知道管理员要什么，按默认值挂会绕过文件里
 * 写着的 enabled=0 / ro=1；达到读入上限 = 拒挂一切——怕的是后半截被
 * 悄悄丢掉。
 * ========================================================================= */
static int am_conf_flag(const char *val, int *out)
{
	if (strcmp(val, "0") == 0) {
		*out = 0;
		return 0;
	}
	if (strcmp(val, "1") == 0) {
		*out = 1;
		return 0;
	}
	return -1;
}

/* 诊断串：截到 cap-1 字节，控制字节换成 '?'（配置里什么字节都可能有，
 * 不该原样喂给 journal 和终端）；0x20–0x7e 与 >=0x80 的字节原样留着 */
static void am_diag_copy(char *dst, size_t cap, const char *src)
{
	size_t i, n = src ? strlen(src) : 0;

	if (cap == 0)
		return;
	if (n > cap - 1)
		n = cap - 1;
	for (i = 0; i < n; i++) {
		unsigned char b = (unsigned char)src[i];

		dst[i] = (b < 0x20 || b == 0x7f) ? '?' : (char)b;
	}
	dst[n] = '\0';
}

/* 记一处坏值，并在 stderr 上点名。第一处的细节留在 *e 里给调用方写进
 * 审计行；之后的只计数（stderr 上逐处都有）。 */
static void am_conf_bad(struct am_conf_err *e, int lineno, const char *key,
			 const char *val, const char *why)
{
	char v[sizeof(e->val)];

	am_diag_copy(v, sizeof(v), val);
	fprintf(stderr,
		"aik-automount: conf 第 %d 行坏值：%s = \"%s\"（%s）\n",
		lineno, key, v, why);
	e->n_bad++;
	if (e->kind == AM_CONF_ERR_NONE) {
		e->kind = AM_CONF_ERR_BADVAL;
		e->line = lineno;
		snprintf(e->key, sizeof(e->key), "%.15s", key);
		memcpy(e->val, v, strlen(v) + 1);
		snprintf(e->why, sizeof(e->why), "%.47s", why);
	}
}

int am_conf_load_ex(const char *path, struct am_conf *out,
			    struct am_conf_err *err)
{
	char buf[AM_CONF_MAX + 1];    /* 多读 1 字节：读满 AM_CONF_MAX 就是超限 */
	struct am_conf_err e;
	char *ln, *next;
	int bad = 0, lineno = 0;

	memset(out, 0, sizeof(*out));
	memset(&e, 0, sizeof(e));
	if (err)
		memset(err, 0, sizeof(*err));
	out->enabled = 1;        /* §7 拍板 1：出厂默认开 */
	out->noexec = 1;        /* §7 拍板 2：默认 noexec */
	out->ro = 0;            /* §7 拍板 5：默认可写 */
	out->seat_uid = 0;        /* 0=自动探测 */
	if (am_sys->read_file(path, buf, sizeof(buf)) != 0) {
		e.kind = AM_CONF_ERR_READ;
		e.eno = errno;
		bad = (e.eno != ENOENT);    /* 缺位=默认；其余读失败=拒 */
		goto done;
	}
	if (strlen(buf) >= AM_CONF_MAX) {
		e.kind = AM_CONF_ERR_TOOBIG;
		fprintf(stderr,
			"aik-automount: %s 超过读入上限 %d 字节，后半截不会被读，整份拒\n",
			path, AM_CONF_MAX - 1);
		bad = 1;
		goto done;
	}

	/* 逐行走（不用 strtok_r：它会跳过空行，行号就数错了） */
	ln = buf;
	while (ln) {
		char *key, *val, *eq, *hash;

		next = strchr(ln, '\n');
		if (next)
			*next++ = '\0';
		lineno++;
		/* 行尾注释：该行第一个 # 起全是对人的话，先截掉再取值 */
		hash = strchr(ln, '#');
		if (hash)
			*hash = '\0';
		ln = am_trim(ln);
		if (*ln != '\0') {    /* 空行与整行注释到这里都是空串 */
			eq = strchr(ln, '=');
			if (!eq) {
				fprintf(stderr,
					"aik-automount: conf 无效行（缺 =，忽略）：%s\n",
					ln);
			} else {
				*eq = '\0';
				key = am_trim(ln);
				val = am_trim(eq + 1);
				if (strcmp(key, "enabled") == 0) {
					if (am_conf_flag(val, &out->enabled) != 0)
						am_conf_bad(&e, lineno, key, val,
								"只收 0 或 1");
				} else if (strcmp(key, "noexec") == 0) {
					if (am_conf_flag(val, &out->noexec) != 0)
						am_conf_bad(&e, lineno, key, val,
								"只收 0 或 1");
				} else if (strcmp(key, "ro") == 0) {
					if (am_conf_flag(val, &out->ro) != 0)
						am_conf_bad(&e, lineno, key, val,
								"只收 0 或 1");
				} else if (strcmp(key, "seat_uid") == 0) {
					char *end = NULL;
					unsigned long v;

					errno = 0;
					v = strtoul(val, &end, 10);
					if (!end || *end != '\0' ||
						!isdigit((unsigned char)val[0])) {
						/* 语法坏值：拒挂一切（原语义） */
						am_conf_bad(&e, lineno, key, val,
								"只收 0 到 4294967294 的十进制整数");
					} else if (errno == ERANGE || v > 4294967294UL) {
						/* x1r2（评审 F7）：数值越界（放不进 uid_t，或正是
						 * 无效 uid (uid_t)-1）= 视为未设置，回落自动探测；
						 * 不整份 conf 拒——root 手滑不至于把挂载功能整个
						 * 打断，也不再静默截断成别的 uid */
						fprintf(stderr,
							"aik-automount: conf seat_uid 越界，视为未设置：%s（第 %d 行）\n",
							val, lineno);
						out->seat_uid = 0;
					} else {
						out->seat_uid = (unsigned int)v;
					}
				} else if (strcmp(key, "allow_extra") == 0) {
					char *save2 = NULL, *tok;

					if (*val != '\0') {    /* 空 = 无额外放行 */
						for (tok = strtok_r(val, ",", &save2); tok;
							 tok = strtok_r(NULL, ",", &save2)) {
							tok = am_trim(tok);
							if (*tok == '\0')
								continue;
							if (out->n_extra >= 8 ||
								!am_devname_ok(tok)) {
								am_conf_bad(&e, lineno, key,
										tok,
										"只收 ^[a-z0-9]{1,32}$ 的设备名，至多 8 个");
								continue;
							}
							memcpy(out->extra[out->n_extra], tok,
								   strlen(tok) + 1);
							out->n_extra++;
						}
					}
				} else {
					fprintf(stderr,
						"aik-automount: conf 未知键（忽略）：%s\n", key);
				}
			}
		}
		ln = next;
	}
done:
	if (err)
		*err = e;
	return (bad || e.n_bad > 0) ? -1 : 0;
}

int am_conf_load(const char *path, struct am_conf *out)
{
	return am_conf_load_ex(path, out, NULL);
}

/* =========================================================================
 * 设备校验链（§4.4 四步）+ 可移动位
 * ========================================================================= */
int am_dev_chain_check(const struct am_ctx *c, const char *dev,
		       char *majmin, size_t cap)
{
	char p[4096], buf[128];
	struct stat st;
	unsigned int maj, min;
	int n;

	if (!am_devname_ok(dev))
		return -1;				/* 第 1 步：名字白名单 */
	if (am_path(p, sizeof(p), c->sys_block, dev) != 0)
		return -1;
	if (am_sys->lstat(p, &st) != 0)
		return -1;				/* 第 2 步：sysfs 在位 */
	if (!S_ISLNK(st.st_mode) && !S_ISDIR(st.st_mode))
		return -1;
	if (am_path(p, sizeof(p), c->sys_block, dev) != 0 ||
	    strlen(p) + 4 >= sizeof(p))
		return -1;
	strcat(p, "/dev");
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return -1;				/* 第 3 步：读 dev 得 maj:min */
	if (sscanf(buf, "%u:%u", &maj, &min) != 2)
		return -1;
	if (am_path(p, sizeof(p), c->dev_dir, dev) != 0)
		return -1;
	if (am_sys->stat(p, &st) != 0)
		return -1;				/* 第 4 步：st_rdev 对账 */
	if (major(st.st_rdev) != maj || minor(st.st_rdev) != min)
		return -1;
	n = snprintf(majmin, cap, "%u:%u", maj, min);
	if (n <= 0 || (size_t)n >= cap)
		return -1;
	return 0;
}

int am_removable_ok(const struct am_ctx *c, const char *dev,
		    const struct am_conf *conf)
{
	char p[4096], cur[4096], tgt[4096];
	ssize_t r;
	size_t i;

	/* 光驱恒过（§3.2：KERNEL sr[0-9]*） */
	if (dev[0] == 's' && dev[1] == 'r' && isdigit((unsigned char)dev[2]))
		return 1;
	/* allow_extra（VM loop 测试通道；设计 §3.5） */
	for (i = 0; i < conf->n_extra; i++)
		if (strcmp(conf->extra[i], dev) == 0)
			return 1;
	/* 盘级 removable 位：分区沿 sysfs 路径上溯（udev ATTRS 同义）。
	 * sysfs 的 class/block 链接是**相对**链接（相对链接所在目录
	 * sys_block 解析，如 ../../devices/.../sda/sda1）；绝对目标原样。 */
	if (am_path(p, sizeof(p), c->sys_block, dev) != 0)
		return 0;
	r = readlink(p, tgt, sizeof(tgt) - 1);
	if (r <= 0)
		return 0;
	tgt[r] = '\0';
	if (tgt[0] == '/') {
		snprintf(cur, sizeof(cur), "%.4095s", tgt);
	} else {
		if (am_path(cur, sizeof(cur), c->sys_block, tgt) != 0)
			return 0;
		/* 归一掉 ../（tmp 夹具同构；真实 sysfs 同样成立） */
		{
			char norm[4096];
			size_t rn;
			char *seg, *save = NULL;

			norm[0] = '\0';
			for (seg = strtok_r(cur, "/", &save); seg;
			     seg = strtok_r(NULL, "/", &save)) {
				if (strcmp(seg, ".") == 0)
					continue;
				if (strcmp(seg, "..") == 0) {
					char *sl = strrchr(norm, '/');

					if (sl)
						*sl = '\0';
					else
						norm[0] = '\0';
					continue;
				}
				rn = strlen(norm);
				if (rn + 1 + strlen(seg) + 1 > sizeof(norm))
					break;
				snprintf(norm + rn, sizeof(norm) - rn,
					 "/%s", seg);
			}
			snprintf(cur, sizeof(cur), "%s", norm);
		}
	}
	for (i = 0; i < 16; i++) {
		char v[16];

		if (am_path(p, sizeof(p), cur, "removable") == 0 &&
		    am_sys->read_file(p, v, sizeof(v)) == 0) {
			if (v[0] == '1')
				return 1;
			if (v[0] == '0')
				return 0;	/* 盘级明确 0 → 拒 */
		}
		{
			char *sl = strrchr(cur, '/');

			if (!sl || sl == cur)
				break;
			*sl = '\0';
		}
		/* 走到 sysfs 根（或夹具根）即停 */
		if (strcmp(cur, c->sys_block) == 0 ||
		    strcmp(cur, "/sys/devices") == 0 ||
		    strcmp(cur, "/sys") == 0)
			break;
	}
	return 0;
}

/* 光盘类设备？以 sysfs 的设备类型为准（/sys/class/block/<dev>/device/type，
 * SCSI 外设类型 5 = CD/DVD/BD），不只看名字——名字只决定读哪台设备的
 * 属性。读不到或不是 5 都按不是光盘处理：解锁是尽力而为，宁可少发一条
 * 也不对普通盘发。设备名先过白名单，不新增攻击面。 */
static int am_dev_is_optical(const struct am_ctx *c, const char *dev)
{
	char p[4096], buf[32];
	unsigned long t;

	if (!am_devname_ok(dev))
		return 0;
	if (am_path(p, sizeof(p), c->sys_block, dev) != 0 ||
	    strlen(p) + 13 >= sizeof(p))
		return 0;
	strcat(p, "/device/type");
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return 0;
	t = strtoul(buf, NULL, 10);
	return t == 5;
}

/* =========================================================================
 * udev blkid 数据（/run/udev/data/b<maj:min> 的 E: 行；§2 实测格式）
 * ========================================================================= */
int am_udev_probe(const struct am_ctx *c, const char *majmin,
		  struct am_fsinfo *out)
{
	char p[4096], buf[4096];
	char *save = NULL, *ln;
	int have = 0;

	memset(out, 0, sizeof(*out));
	if (snprintf(p, sizeof(p), "%s/b%s", c->udev_data_dir, majmin) <= 0)
		return -1;
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return -1;
	for (ln = strtok_r(buf, "\n", &save); ln; ln = strtok_r(NULL, "\n", &save)) {
		static const char keys[][16] = {
			"ID_FS_USAGE", "ID_FS_TYPE", "ID_FS_LABEL", "ID_FS_UUID"
		};

		for (size_t k = 0; k < sizeof(keys) / sizeof(keys[0]); k++) {
			size_t klen = strlen(keys[k]);

			if (strncmp(ln, "E:", 2) != 0 ||
			    strncmp(ln + 2, keys[k], klen) != 0 ||
			    ln[2 + klen] != '=')
				continue;
			{
				char *dst;
				size_t dcap;
				const char *v = ln + 2 + klen + 1;

				switch (k) {
				case 0:
					dst = out->usage;
					dcap = sizeof(out->usage);
					break;
				case 1:
					dst = out->type;
					dcap = sizeof(out->type);
					break;
				case 2:
					dst = out->label;
					dcap = sizeof(out->label);
					break;
				default:
					dst = out->uuid;
					dcap = sizeof(out->uuid);
					break;
				}
				snprintf(dst, dcap, "%s", v);
				have = 1;
			}
		}
	}
	out->have = have;
	return have ? 0 : -1;
}

/* fstype 裁定（§3.4 拒绝清单） */
enum am_fs_verdict am_fs_classify(const struct am_fsinfo *fs)
{
	static const char *const mountable[] = {
		"vfat", "ext2", "ext3", "ext4", "iso9660"
	};

	if (fs->type[0] && strcmp(fs->type, "crypto_LUKS") == 0)
		return AM_FS_DENY_ENCRYPT;	/* 「设备已加密，不做自动解密挂载」 */
	if (strcmp(fs->usage, "filesystem") == 0) {
		for (size_t i = 0; i < sizeof(mountable) / sizeof(mountable[0]);
		     i++)
			if (strcmp(fs->type, mountable[i]) == 0)
				return AM_FS_MOUNT;
		return AM_FS_DENY_UNSUPPORTED;	/* exfat/ntfs/udf/f2fs/… */
	}
	return AM_FS_SKIP;	/* swap / LVM2_member / linux_raid_member / 空白盘 */
}

/* 介质身份（上机返工三版）：类型 + UUID + 卷标 + 设备容量（扇区）的
 * FNV-1a 64 位散列。只用来认「还是不是同一张介质」（弹出后不再挂），撞了
 * 的后果至多是少挂一次，不涉安全，所以用散列不用原文——卷标里什么字节
 * 都可能有，散列成 16 进位也就不必往 .rec 里转义。 */
static void am_fnv(unsigned long long *h, const void *p, size_t n)
{
	const unsigned char *b = p;

	for (size_t i = 0; i < n; i++) {
		*h ^= b[i];
		*h *= 1099511628211ULL;
	}
}

unsigned long long am_fs_id(const struct am_fsinfo *fs,
			    unsigned long long size)
{
	unsigned long long h = 1469598103934665603ULL;

	if (!fs)
		return 0;
	am_fnv(&h, fs->type, strlen(fs->type) + 1);
	am_fnv(&h, fs->uuid, strlen(fs->uuid) + 1);
	am_fnv(&h, fs->label, strlen(fs->label) + 1);
	am_fnv(&h, &size, sizeof(size));
	return h ? h : 1;		/* 0 留给「没有身份」 */
}

/* 设备容量（sysfs <sys_block>/<dev>/size，单位扇区）；读不到回 0 */
static unsigned long long am_dev_size(const struct am_ctx *c, const char *dev)
{
	char p[4096], buf[64];

	if (!am_devname_ok(dev) ||
	    am_path(p, sizeof(p), c->sys_block, dev) != 0 ||
	    strlen(p) + 6 >= sizeof(p))
		return 0;
	strcat(p, "/size");
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return 0;
	return strtoull(buf, NULL, 10);
}

/* 选项串里有没有标准挂载选项（nosuid / nodev / noexec / ro）：按 ',' 拆开，
 * 项名（'=' 之前）是这四个之一就算有。给 --selftest 的反向断言用。 */
static int am_opts_have_standard(const char *opts)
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
			if (strlen(names[i]) == n && strncmp(p, names[i], n) == 0)
				return 1;
		if (!com)
			break;
		p = com + 1;
	}
	return 0;
}

/* fstype→选项表（§3.4 表）。
 *
 * 标准挂载选项 nosuid / nodev / noexec / ro 只经 flags 传，选项串里只有
 * 文件系统自己的选项（上机返工二版 D2）。第一版把标准项又在选项串开头
 * 重复了一遍：内核 6.8（构建机）容忍，6.18（候选机）的 vfat 报
 * "vfat: Unknown parameter 'nosuid'" 并回 EINVAL——每一台盘都是
 * E_MOUNT_FAILED。候选机上的对照（accept/x1r2-review/mount-matrix-vfat.log）：
 *   标准项同时写在选项串 → EINVAL；只放 flags → 成功，且 /proc/mounts 里
 *   nosuid,nodev,noexec 都在；只放选项串、flags=0 → EINVAL。
 * iso9660 分支是同一种写法，一并改掉（候选机上没放盘，没实测）。
 * 安全三件 flags 恒置，conf 不可绕过；conf noexec/ro 可加；iso9660 恒 ro。 */
int am_fs_options(const struct am_conf *c, const struct am_fsinfo *fs,
		  unsigned int uid, unsigned int gid,
		  char *buf, size_t cap, unsigned long *flags)
{
	char b[256];
	int is_iso, ro;
	size_t n;
	unsigned long f = MS_NOSUID | MS_NODEV;

	if (!fs || !buf || cap == 0)
		return -1;
	is_iso = (strcmp(fs->type, "iso9660") == 0);
	ro = c->ro || is_iso;            /* 光驱恒只读（§7 拍板 5） */
	if (c->noexec)
		f |= MS_NOEXEC;
	if (ro)
		f |= MS_RDONLY;
	b[0] = '\0';
	if (strcmp(fs->type, "vfat") == 0) {
		n = (size_t)snprintf(b, sizeof(b),
				     "uid=%u,gid=%u,umask=077,utf8,shortname=mixed",
				     uid, gid);
		if (n >= sizeof(b))
			return -1;
	} else if (is_iso) {
		n = (size_t)snprintf(b, sizeof(b),
				     "uid=%u,gid=%u,iocharset=utf8", uid, gid);
		if (n >= sizeof(b))
			return -1;
	}
	/* ext2/3/4：没有任何文件系统选项——Unix 权限随盘，无 uid 映射、
	 * 不递归 chown（§4.7）；调用方给 mount(2) 的 data 传 NULL */
	if (strlen(b) >= cap)
		return -1;
	memcpy(buf, b, strlen(b) + 1);
	if (flags)
		*flags = f;
	return 0;
}

/* =========================================================================
 * /proc/self/mountinfo 解析（\040 等八进制转义还原；深度判定在调用方）
 * ========================================================================= */
static int mi_field(const char **pp, char *dst, size_t cap)
{
	const char *p = *pp;
	size_t j = 0;

	while (*p && *p != ' ') {
		if (j + 1 >= cap)
			return 0;
		dst[j++] = *p++;
	}
	if (j == 0)
		return 0;		/* 空字段 = 行残缺（mountinfo 字段非空） */
	dst[j] = '\0';
	while (*p == ' ')
		p++;
	*pp = p;
	return 1;
}

/* target 字段的 \040/\011/\012/\134 八进制转义还原（挂载点名防注入） */
static void mi_unescape(char *dst, size_t cap, const char *src)
{
	size_t j = 0;

	for (size_t i = 0; src[i] && j + 1 < cap; i++) {
		if (src[i] == '\\' && src[i + 1] >= '0' && src[i + 1] <= '7' &&
		    src[i + 2] >= '0' && src[i + 2] <= '7' &&
		    src[i + 3] >= '0' && src[i + 3] <= '7') {
			int v = (src[i + 1] - '0') * 64 +
				(src[i + 2] - '0') * 8 + (src[i + 3] - '0');

			dst[j++] = (char)v;
			i += 3;
			continue;
		}
		dst[j++] = src[i];
	}
	dst[j] = '\0';
}

int am_mi_parse_line(const char *line, struct am_mi_entry *out)
{
	const char *p = line;
	char f[4096];

	memset(out, 0, sizeof(*out));
	if (!mi_field(&p, f, sizeof(f)))	/* 0: id */
		return -1;
	if (!mi_field(&p, f, sizeof(f)))	/* 1: parent */
		return -1;
	if (!mi_field(&p, f, sizeof(f)))	/* 2: maj:min */
		return -1;
	{
		unsigned int maj, min;

		if (sscanf(f, "%u:%u", &maj, &min) != 2)
			return -1;
		snprintf(out->majmin, sizeof(out->majmin), "%u:%u", maj, min);
	}
	if (!mi_field(&p, f, sizeof(f)))	/* 3: root */
		return -1;
	if (!mi_field(&p, f, sizeof(f)))	/* 4: target */
		return -1;
	mi_unescape(out->target, sizeof(out->target), f);
	if (!mi_field(&p, f, sizeof(f)))	/* 5: 选项首段 */
		return -1;
	{
		char *save = NULL, *tok;

		for (tok = strtok_r(f, ",", &save); tok;
		     tok = strtok_r(NULL, ",", &save)) {
			if (strcmp(tok, "ro") == 0) {
				out->ro = 1;
				break;
			}
			if (strcmp(tok, "rw") == 0)
				break;
		}
	}
	return 0;
}

int am_mi_scan(const struct am_ctx *c,
	       int (*cb)(const struct am_mi_entry *, void *), void *ud)
{
	const size_t CAP = 262144;
	char *buf;
	char *save = NULL, *ln;
	int rc = 0;

	buf = malloc(CAP);
	if (!buf)
		return -1;
	if (am_sys->read_file(c->mntinfo, buf, CAP) != 0) {
		free(buf);
		return -1;
	}
	for (ln = strtok_r(buf, "\n", &save); ln;
	     ln = strtok_r(NULL, "\n", &save)) {
		struct am_mi_entry e;

		if (am_mi_parse_line(ln, &e) != 0)
			continue;
		rc = cb(&e, ud);
		if (rc != 0)
			break;
	}
	free(buf);
	return rc < 0 ? -1 : rc;
}

struct mi_find_ud {
	const char *majmin;
	const char *target;
	struct am_mi_entry hit;
	int found;
};

static int mi_find_cb(const struct am_mi_entry *e, void *ud)
{
	struct mi_find_ud *u = ud;
	int match = 0;

	if (u->majmin && u->majmin[0] && strcmp(e->majmin, u->majmin) == 0)
		match = 1;
	if (!match && u->target && u->target[0] &&
	    strcmp(e->target, u->target) == 0)
		match = 1;
	if (!match)
		return 0;
	memcpy(&u->hit, e, sizeof(*e));
	u->found = 1;
	return 1;				/* 命中即停 */
}

int am_mi_find(const struct am_ctx *c, const char *majmin,
	       const char *target, struct am_mi_entry *out)
{
	struct mi_find_ud u = { .majmin = majmin, .target = target,
				.found = 0 };

	if (am_mi_scan(c, mi_find_cb, &u) < 0)
		return -1;
	if (u.found && out)
		memcpy(out, &u.hit, sizeof(*out));
	return u.found;
}

/* 挂载点是否 = /media/<单层净化名>（深度 1；§7 拍板 6） */
static int am_mi_in_media(const struct am_ctx *c, const char *target)
{
	size_t base = strlen(c->media_dir);

	if (strncmp(target, c->media_dir, base) != 0 || target[base] != '/')
		return 0;
	return strchr(target + base + 1, '/') == NULL;
}

/* =========================================================================
 * 注册表（/run/aikernel/automount/<净化名>.rec；root 目录 0755）
 * ========================================================================= */
static int am_rec_path(const struct am_ctx *c, const char *name, char *p,
		       size_t cap)
{
	size_t n = snprintf(p, cap, "%s/%s.rec", c->reg_dir, name);

	if (n <= 0 || n >= cap)
		return -1;
	return 0;
}

int am_rec_write(const struct am_ctx *c, const struct am_rec *r)
{
	char p[4096], body[AM_REC_MAX];
	int fd, n;

	if (!am_name_ok(r->name))
		return -1;
	n = snprintf(body, sizeof(body),
		     "version=1\nname=%s\ndev=%s\nmajmin=%s\nuid=%u\ngid=%u\n"
		     "fstype=%s\nseat=%d\nmpdev=%llu\nmpino=%llu\nfsid=%llu\n",
		     r->name, r->dev, r->majmin, r->uid, r->gid, r->fstype,
		     r->seat, r->mp_dev, r->mp_ino, r->fsid);
	if (n <= 0 || (size_t)n >= sizeof(body))
		return -1;
	if (am_rec_path(c, r->name, p, sizeof(p)) != 0)
		return -1;
	fd = open(p, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
		  0644);
	if (fd < 0)
		return -1;
	if (am_write_all(fd, body, (size_t)n) != 0) {
		close(fd);
		unlink(p);
		return -1;
	}
	close(fd);
	return 0;
}

int am_rec_read(const struct am_ctx *c, const char *name, struct am_rec *out)
{
	char p[4096], buf[AM_REC_MAX];
	char *save = NULL, *ln;
	struct am_rec r;

	memset(&r, 0, sizeof(r));
	if (!am_name_ok(name))
		return -1;
	if (am_rec_path(c, name, p, sizeof(p)) != 0)
		return -1;
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return -1;
	for (ln = strtok_r(buf, "\n", &save); ln; ln = strtok_r(NULL, "\n", &save)) {
		char *eq = strchr(ln, '=');
		char *key, *val;

		if (!eq)
			continue;
		*eq = '\0';
		key = ln;
		val = eq + 1;
		if (strcmp(key, "version") == 0) {
			if (strcmp(val, "1") != 0)
				return -1;
		} else if (strcmp(key, "name") == 0) {
			snprintf(r.name, sizeof(r.name), "%.63s", val);
		} else if (strcmp(key, "dev") == 0) {
			snprintf(r.dev, sizeof(r.dev), "%.32s", val);
		} else if (strcmp(key, "majmin") == 0) {
			snprintf(r.majmin, sizeof(r.majmin), "%.31s", val);
		} else if (strcmp(key, "uid") == 0) {
			r.uid = (unsigned int)strtoul(val, NULL, 10);
		} else if (strcmp(key, "gid") == 0) {
			r.gid = (unsigned int)strtoul(val, NULL, 10);
		} else if (strcmp(key, "fstype") == 0) {
			snprintf(r.fstype, sizeof(r.fstype), "%.15s", val);
		} else if (strcmp(key, "seat") == 0) {
			r.seat = atoi(val);
		} else if (strcmp(key, "mpdev") == 0) {
			r.mp_dev = strtoull(val, NULL, 10);
		} else if (strcmp(key, "mpino") == 0) {
			r.mp_ino = strtoull(val, NULL, 10);
		} else if (strcmp(key, "fsid") == 0) {
			/* 上机返工三版加的键；换版前留下的旧记录没有它 = 0 */
			r.fsid = strtoull(val, NULL, 10);
		}
	}
	if (strcmp(r.name, name) != 0)
		return -1;			/* 内容与文件名互证 */
	memcpy(out, &r, sizeof(*out));
	return 0;
}

int am_rec_delete(const struct am_ctx *c, const char *name)
{
	char p[4096];

	if (am_rec_path(c, name, p, sizeof(p)) != 0)
		return -1;
	am_sys->unlink(p);			/* 缺位也算清理成功 */
	return 0;
}

/* =========================================================================
 * 「已弹出、不再挂」标记（上机返工三版；<reg_dir>/<dev>.eject）
 *
 * 状态落在 /run 下的注册表里，不放在 watch 进程的内存里：看门进程重启
 * （崩溃后 Restart=on-failure）之后仍然认得那张盘。eject 成功时写，身份抄
 * 自注册记录（fsid）；watch 每轮比对——同一张介质不再挂，直到它被取走
 * （udev 数据库里一度没有文件系统）、设备真删、或换了一张。
 * am_rec_visit 只认 .rec，这个文件不会被当成记录。
 * ========================================================================= */
#define AM_EJECT_SUFFIX	".eject"

static int am_eject_mark_path(const struct am_ctx *c, const char *dev,
			      char *p, size_t cap)
{
	int n;

	if (!am_devname_ok(dev))
		return -1;
	n = snprintf(p, cap, "%s/%s" AM_EJECT_SUFFIX, c->reg_dir, dev);
	if (n <= 0 || (size_t)n >= cap)
		return -1;
	return 0;
}

int am_eject_mark_read(const struct am_ctx *c, const char *dev,
		       struct am_eject_mark *out)
{
	char p[4096], buf[512];
	char *save = NULL, *ln;
	struct am_eject_mark m;

	memset(&m, 0, sizeof(m));
	if (am_eject_mark_path(c, dev, p, sizeof(p)) != 0)
		return -1;
	if (am_sys->read_file(p, buf, sizeof(buf)) != 0)
		return -1;
	for (ln = strtok_r(buf, "\n", &save); ln;
	     ln = strtok_r(NULL, "\n", &save)) {
		char *eq = strchr(ln, '=');
		char *key, *val;

		if (!eq)
			continue;
		*eq = '\0';
		key = ln;
		val = eq + 1;
		if (strcmp(key, "dev") == 0)
			snprintf(m.dev, sizeof(m.dev), "%.32s", val);
		else if (strcmp(key, "majmin") == 0)
			snprintf(m.majmin, sizeof(m.majmin), "%.31s", val);
		else if (strcmp(key, "fs") == 0)
			snprintf(m.fstype, sizeof(m.fstype), "%.15s", val);
		else if (strcmp(key, "fsid") == 0)
			m.fsid = strtoull(val, NULL, 16);
		else if (strcmp(key, "uid") == 0)
			m.uid = (unsigned int)strtoul(val, NULL, 10);
	}
	/* 内容与文件名互证；没带身份的标记等于没有 */
	if (strcmp(m.dev, dev) != 0 || m.fsid == 0)
		return -1;
	if (out)
		memcpy(out, &m, sizeof(m));
	return 0;
}

int am_eject_mark_write(const struct am_ctx *c, const struct am_rec *rec)
{
	char p[4096], body[256];
	int fd, n;

	if (!rec || rec->fsid == 0)
		return 0;			/* 没有身份可记：不写 */
	if (am_eject_mark_path(c, rec->dev, p, sizeof(p)) != 0)
		return -1;
	n = snprintf(body, sizeof(body),
		     "version=1\ndev=%s\nmajmin=%s\nfs=%s\nfsid=%llx\nuid=%u\n",
		     rec->dev, rec->majmin, rec->fstype, rec->fsid, rec->uid);
	if (n <= 0 || (size_t)n >= sizeof(body))
		return -1;
	fd = open(p, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW,
		  0644);
	if (fd < 0)
		return -1;
	if (am_write_all(fd, body, (size_t)n) != 0) {
		close(fd);
		return -1;
	}
	close(fd);
	return 0;
}

void am_eject_mark_clear(const struct am_ctx *c, const char *dev)
{
	char p[4096];
	struct stat st;

	if (am_eject_mark_path(c, dev, p, sizeof(p)) != 0)
		return;
	if (am_sys->lstat(p, &st) != 0)
		return;				/* 本来就不在：不算一次清理 */
	am_sys->unlink(p);
}

/* =========================================================================
 * 席位（§3.4；上机返工三版重做）：六条来源，按先后
 *   ① 配置 seat_uid 非 0：固定席位，优先于一切探测（am_seat_resolve 里）
 *   ② aik-desktop-graphics 在跑：取它的 uid
 *   ③ aik-greeter（登录卡片）在跑：无席位——tty1 上那个 root 会话只是卡片
 *      的宿主，不算（不看版别）
 *   ④ 非桌面版（/etc/aikernel/edition 的内容不是 desktop，文件不在也算）：
 *      本机控制台文字会话的登录用户就是席位，root 也是合法席位
 *   ⑤ 桌面版、②③都没命中：无席位（等登录）
 *   ⑥ ssh 会话（没有本机控制终端）任何情况都不算
 * 不做 NSS 调用（静态纪律）；uid/gid 取自 /proc/<pid>/status 的 Uid/Gid 行。
 * 第二版只认桌面进程的基名、探不到就兜底 uid=0：文字控制台版永远探不到、
 * 登录前挂上的盘席位用户读不了弹不出（上机验收不通过，D5）。
 * ========================================================================= */
/* exe 目标路径是否就是席位桌面进程（纯函数，单测直测）。按完整路径认：
 * exe 由内核解析，argv[0] 伪装无效；comm 被截成 15 个字符
 * （aik-desktop-gra），不能按 comm 全称认。 */
int am_exe_is_desktop(const char *exe)
{
	return exe && strcmp(exe, AM_DESKTOP_EXE) == 0;
}

/* 登录卡片的识别信号（纯函数，单测直测）。greeter 是 python 脚本，
 * /proc/<pid>/exe 指向解释器，所以只能看 comm 与命令行：comm 就是
 * aik-greeter（shebang 脚本的 comm = 脚本名）、或 argv[0] 是 aik-greeter、
 * 或命令行里有 /usr/local/libexec/aikernel/aik-greeter。调用方还须验
 * uid==0——普通用户起个同名的进程不算（否则谁都能让自动挂载停摆）。 */
int am_argv_is_greeter(const char *comm, const char *cmdline, size_t cap)
{
	size_t i = 0;
	int k = 0;

	if (comm && strcmp(comm, AM_GREETER_COMM) == 0)
		return 1;
	if (!cmdline || cap == 0)
		return 0;
	while (i < cap) {
		const char *arg = cmdline + i;
		size_t n = strnlen(arg, cap - i);

		if (n == 0)
			break;			/* 末尾的空串 = 命令行到此为止 */
		if (k == 0 && strcmp(arg, AM_GREETER_COMM) == 0)
			return 1;
		if (strcmp(arg, AM_GREETER_EXE) == 0)
			return 1;
		if (n >= cap - i)
			break;			/* 被截断的最后一个参数 */
		i += n + 1;
		k++;
	}
	return 0;
}

/* 读 <proc_root>/<pid>/status 的 Uid:/Gid: 首个字段（真实 uid/gid） */
static int am_proc_scan_status(const char *proc_root, const char *pid,
			       unsigned int *uid, unsigned int *gid)
{
	char p[4096], buf[2048];
	char *save = NULL, *ln;
	int n;

	n = snprintf(p, sizeof(p), "%s/%.64s/status", proc_root, pid);
	if (n <= 0 || (size_t)n >= sizeof(p))
		return -1;
	if (libc_read_file(p, buf, sizeof(buf)) != 0)
		return -1;
	for (ln = strtok_r(buf, "\n", &save); ln;
	     ln = strtok_r(NULL, "\n", &save)) {
		unsigned int a = 0, b = 0;

		if (strncmp(ln, "Uid:", 4) == 0 &&
		    sscanf(ln + 4, "%u %*u %*u %*u", &a) == 1)
			*uid = a;
		else if (strncmp(ln, "Gid:", 4) == 0 &&
			 sscanf(ln + 4, "%u %*u %*u %*u", &b) == 1)
			*gid = b;
	}
	return 0;
}

/* ---- 来源④的纯函数核：本机控制台文字会话的登录用户 ---- */
#define AM_VC_TTY_MIN	1025UL	/* /dev/tty1：/proc/<pid>/stat 第 7 字段 4<<8|1 */
#define AM_VC_TTY_MAX	1087UL	/* /dev/tty63：4<<8|63（串口 ttyS* 是 4:64 起，不算） */

int am_console_seat(const struct am_pent *v, size_t n, unsigned int *uid,
		    unsigned int *gid)
{
	size_t i, j;
	int best = -1;
	unsigned long long best_start = 0;

	if (!v || !uid || !gid)
		return -1;
	for (i = 0; i < n; i++) {
		const struct am_pent *l = &v[i];
		const struct am_pent *child = NULL;
		unsigned int u, g;
		unsigned long long st;

		/* 只看会话首领（sid==pid）且控制终端是本机虚拟终端的 */
		if (l->sid <= 0 || l->sid != l->pid ||
		    l->tty_nr < AM_VC_TTY_MIN || l->tty_nr > AM_VC_TTY_MAX)
			continue;
		/* 登录用户 = 首领最早的直接子进程（getty → login → 会话程序；
		 * login 自己是 root，登录的是谁看子进程）。 */
		for (j = 0; j < n; j++) {
			const struct am_pent *p = &v[j];

			if (p->ppid != l->pid || !p->have_uid)
				continue;
			if (!child || p->start < child->start)
				child = p;
		}
		if (child) {
			u = child->uid;
			g = child->gid;
			st = child->start;
		} else if (l->have_uid && l->uid != 0) {
			/* 首领自己就是登录后的那个进程（setsid 后接管终端） */
			u = l->uid;
			g = l->gid;
			st = l->start;
		} else {
			/* root 首领、还没有子进程：登录还没完成（等在提示符上） */
			continue;
		}
		/* 多处登录：最近登录的那一个 */
		if (best < 0 || st > best_start) {
			best = (int)i;
			best_start = st;
			*uid = u;
			*gid = g;
		}
	}
	return best >= 0 ? 0 : -1;
}

/* /proc/<pid>/stat：comm 之后的字段。括号后的第 1、3、4、19 个（从 0 数）
 * 是 ppid、session、控制终端、启动时刻。comm 里可能有空格和括号，所以从
 * 最后一个 ')' 起数。0=解析到 / -1字段不够。 */
static int am_proc_parse_stat(const char *buf, int *ppid, int *sid,
			      unsigned long *tty_nr,
			      unsigned long long *start)
{
	const char *p = strrchr(buf, ')');
	int idx = 0;

	if (!p)
		return -1;
	p++;
	while (*p) {
		char tok[32];
		size_t n = 0;

		while (*p == ' ')
			p++;
		if (!*p)
			break;
		while (*p && *p != ' ' && n + 1 < sizeof(tok))
			tok[n++] = *p++;
		while (*p && *p != ' ')
			p++;
		tok[n] = '\0';
		switch (idx) {
		case 1:
			*ppid = atoi(tok);
			break;
		case 3:
			*sid = atoi(tok);
			break;
		case 4:
			*tty_nr = strtoul(tok, NULL, 10);
			break;
		case 19:
			*start = strtoull(tok, NULL, 10);
			break;
		default:
			break;
		}
		if (idx >= 19)
			return 0;
		idx++;
	}
	return -1;
}

static int am_exe_is_python(const char *exe)
{
	const char *b;

	if (!exe)
		return 0;
	b = strrchr(exe, '/');
	b = b ? b + 1 : exe;
	return strncmp(b, "python", 6) == 0;
}

int am_seat_scan_proc(const char *proc_root, const char *edition_text,
		      struct am_seat *out)
{
	DIR *d;
	struct dirent *de;
	struct am_pent *v = NULL;
	const size_t cap = 2048;
	size_t n = 0, i;
	int desktop_edition = 0, found = 0, greeter = 0;
	char ed[64];

	memset(out, 0, sizeof(*out));
	if (edition_text) {
		char *nl;

		snprintf(ed, sizeof(ed), "%.40s", edition_text);
		ed[sizeof(ed) - 1] = '\0';
		nl = strpbrk(ed, "\n\r");
		if (nl)
			*nl = '\0';
		desktop_edition = strcmp(am_trim(ed), "desktop") == 0;
	}
	/* 先按「最坏情况」定来源：桌面版 = ⑤等登录；其余 = ⑥没有本机会话 */
	out->source = desktop_edition ? AM_SEAT_WAIT_LOGIN
				      : AM_SEAT_REMOTE_ONLY;
	if (!proc_root || !proc_root[0])
		return 1;
	d = opendir(proc_root);
	if (!d) {
		out->source = AM_SEAT_NONE;
		return 1;
	}
	v = malloc(cap * sizeof(*v));
	if (!v) {
		closedir(d);
		out->source = AM_SEAT_NONE;
		return 1;
	}
	while ((de = readdir(d)) != NULL) {
		char p[4096], buf[4096], comm[32] = "";
		struct am_pent e;
		ssize_t r;
		const char *exe = NULL;
		char *nl;
		int sig, len;

		if (de->d_name[0] < '0' || de->d_name[0] > '9')
			continue;		/* 只看进程目录 */
		if (n >= cap)
			break;
		if ((pid_t)atoi(de->d_name) == getpid())
			continue;		/* 不看自己 */
		memset(&e, 0, sizeof(e));
		e.pid = atoi(de->d_name);
		e.ppid = -1;
		len = snprintf(p, sizeof(p), "%s/%.64s/exe", proc_root,
			       de->d_name);
		if (len > 0 && (size_t)len < sizeof(p)) {
			/* 内核线程/僵尸进程的 exe 链接读不到（r<=0）→ 跳过 */
			r = readlink(p, buf, sizeof(buf) - 1);
			if (r > 0) {
				buf[r] = '\0';
				exe = buf;
			}
		}
		e.is_desktop = am_exe_is_desktop(exe);
		sig = (exe && strcmp(exe, AM_GREETER_EXE) == 0);
		len = snprintf(p, sizeof(p), "%s/%.64s/comm", proc_root,
			       de->d_name);
		if (!sig && len > 0 && (size_t)len < sizeof(p) &&
		    am_sys->read_file(p, comm, sizeof(comm)) == 0) {
			nl = strchr(comm, '\n');
			if (nl)
				*nl = '\0';
			sig = strcmp(comm, AM_GREETER_COMM) == 0;
			/* exe 是 python：卡片脚本经解释器跑，看命令行 */
			if (!sig && am_exe_is_python(exe)) {
				memset(buf, 0, sizeof(buf));
				len = snprintf(p, sizeof(p), "%s/%.64s/cmdline",
					       proc_root, de->d_name);
				if (len > 0 && (size_t)len < sizeof(p) &&
				    am_sys->read_file(p, buf, sizeof(buf) - 1) == 0) {
					buf[sizeof(buf) - 1] = '\0';
					sig = am_argv_is_greeter(comm, buf,
								 sizeof(buf));
				}
			}
		}
		e.is_greeter = sig;
		if (e.is_desktop || e.is_greeter || !desktop_edition) {
			unsigned int u = 0, g = 0;

			if (am_proc_scan_status(proc_root, de->d_name, &u,
						&g) == 0) {
				e.uid = u;
				e.gid = g;
				e.have_uid = 1;
			}
		}
		/* 伪装的同名进程不算卡片：卡片以 root 跑 */
		if (e.is_greeter && !(e.have_uid && e.uid == 0))
			e.is_greeter = 0;
		/* 只有非桌面版要用会话首领与控制终端（来源④） */
		if (!desktop_edition) {
			len = snprintf(p, sizeof(p), "%s/%.64s/stat", proc_root,
				       de->d_name);
			if (len > 0 && (size_t)len < sizeof(p) &&
			    am_sys->read_file(p, buf, sizeof(buf)) == 0)
				am_proc_parse_stat(buf, &e.ppid, &e.sid,
						   &e.tty_nr, &e.start);
		}
		v[n++] = e;
	}
	closedir(d);
	/* ② 桌面进程 */
	for (i = 0; i < n; i++) {
		if (v[i].is_desktop && v[i].have_uid) {
			out->uid = v[i].uid;
			out->gid = v[i].gid;
			out->source = AM_SEAT_DESKTOP;
			found = 1;
			break;
		}
	}
	/* ③ 登录卡片在跑：无席位 */
	if (!found) {
		for (i = 0; i < n; i++) {
			if (v[i].is_greeter) {
				greeter = 1;
				out->source = AM_SEAT_GREETER;
				break;
			}
		}
	}
	/* ④ 非桌面版：本机控制台文字会话的登录用户（root 也算） */
	if (!found && !greeter && !desktop_edition &&
	    am_console_seat(v, n, &out->uid, &out->gid) == 0) {
		out->source = AM_SEAT_CONSOLE;
		found = 1;
	}
	free(v);
	return found ? 0 : 1;
}

int am_seat_scan_root(const char *proc_root, unsigned int *uid,
		      unsigned int *gid)
{
	struct am_seat s;

	if (!uid || !gid)
		return -1;
	if (am_seat_scan_proc(proc_root, NULL, &s) != 0 ||
	    s.source != AM_SEAT_DESKTOP)
		return -1;
	*uid = s.uid;
	*gid = s.gid;
	return 0;
}

static int libc_seat_probe(const struct am_ctx *c, unsigned int *uid,
			    unsigned int *gid, int *source)
{
	struct am_ctx def;
	struct am_seat s;
	char ed[128];
	const char *text = NULL;

	if (!c) {
		am_ctx_default(&def);
		c = &def;
	}
	/* 版别文件不在位也读得到「不在位」这个事实：text 留 NULL = 非桌面版 */
	if (am_sys->read_file(c->edition_path, ed, sizeof(ed)) == 0)
		text = ed;
	if (am_seat_scan_proc(c->proc_root, text, &s) != 0) {
		if (uid)
			*uid = 0;
		if (gid)
			*gid = 0;
		if (source)
			*source = s.source;
		return -1;
	}
	if (uid)
		*uid = s.uid;
	if (gid)
		*gid = s.gid;
	if (source)
		*source = s.source;
	return 0;
}

int am_seat_resolve(const struct am_ctx *c, const struct am_conf *conf,
		    struct am_seat *out)
{
	memset(out, 0, sizeof(*out));
	out->source = AM_SEAT_NONE;
	/* ① 配置 seat_uid 非 0：固定席位，优先于一切探测（gid 同值，§3.4） */
	if (conf && conf->seat_uid != 0) {
		out->uid = conf->seat_uid;
		out->gid = conf->seat_uid;
		out->source = AM_SEAT_FIXED;
		return 0;
	}
	if (!am_sys->seat_probe)
		return 1;
	return am_sys->seat_probe(c, &out->uid, &out->gid,
				  &out->source) == 0 ? 0 : 1;
}

/* =========================================================================
 * 挂载点名解决（§3.4：冲突后缀 -(2)..-(99)；UUID 前 4 兜底 udisk-xxxx）
 * ========================================================================= */
static void am_suffix_src(const char *uuid, const char *majmin,
			  char out[8])
{
	size_t j = 0;

	if (uuid) {
		for (size_t i = 0; uuid[i] && j < 4; i++) {
			char ch = (char)tolower((unsigned char)uuid[i]);

			if (isalnum((unsigned char)ch))
				out[j++] = ch;
		}
	}
	if (j == 0 && majmin) {
		size_t m = strlen(majmin);

		while (m > 0 && j < 4) {
			char ch = majmin[--m];

			if (isalnum((unsigned char)ch))
				out[j++] = ch;
		}
		/* 反转成正常读序 */
		for (size_t a = 0; a < j / 2; a++) {
			char t = out[a];

			out[a] = out[j - 1 - a];
			out[j - 1 - a] = t;
		}
	}
	out[j] = '\0';
}

static int am_name_free(const struct am_ctx *c, const char *cand)
{
	char p[4096];
	struct stat st;
	static struct am_rec sink;

	if (am_path(p, sizeof(p), c->media_dir, cand) != 0)
		return 0;
	if (am_sys->lstat(p, &st) == 0)
		return 0;			/* 目录已占用 */
	if (am_rec_read(c, cand, &sink) == 0)
		return 0;			/* 注册表已占用 */
	return 1;
}

int am_name_resolve(const struct am_ctx *c, const char *base,
		    const char *uuid, const char *majmin, char out[AM_NAME_MAX])
{
	char cand[AM_NAME_MAX];

	for (int n = 1; n <= 99; n++) {
		if (n == 1)
			snprintf(cand, sizeof(cand), "%.63s", base);
		else
			snprintf(cand, sizeof(cand), "%.40s-(%d)", base, n);
		if (am_name_free(c, cand)) {
			snprintf(out, AM_NAME_MAX, "%.63s", cand);
			return 0;
		}
	}
	/* UUID 兜底（设计 §3.4：udisk-4d2a 形态） */
	{
		char src[8];

		am_suffix_src(uuid, majmin, src);
		for (int n = 1; n <= 99; n++) {
			if (n == 1)
				snprintf(cand, sizeof(cand), "udisk-%s", src);
			else
				snprintf(cand, sizeof(cand), "udisk-%s-(%d)",
					 src, n);
			if (am_name_free(c, cand)) {
				snprintf(out, AM_NAME_MAX, "%.63s", cand);
				return 0;
			}
		}
	}
	return -1;
}

/* =========================================================================
 * 审计一行（复用 user/shared/audit/audit_line.c；datagram → 回退本地）
 * ========================================================================= */
static int am_audit_append(const char *path, const char *line)
{
	int fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC |
		      O_NOFOLLOW, 0600);

	if (fd < 0)
		return -1;
	am_sys->flock(fd, LOCK_EX);
	if (am_write_all(fd, line, strlen(line)) != 0) {
		close(fd);
		return -1;
	}
	close(fd);
	return 0;
}

void am_audit_emit(const struct am_ctx *c, unsigned int uid,
		   const char *args, const char *result,
		   const char *confirm)
{
	char ts[40], user[64], line[AIK_AUDIT_LINE_CAP];
	struct tm tm;
	time_t t = time(NULL);
	struct aik_audit_fields f;

	gmtime_r(&t, &tm);
	strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S+0000", &tm);
	snprintf(user, sizeof(user), "uid:%u", uid);
	memset(&f, 0, sizeof(f));
	f.ts = ts;
	f.uid = uid;
	f.user = user;
	f.mode = "automount";
	f.tool = "automount";
	f.args = args;
	f.result = result;
	f.lease = "-";
	f.danger = "-";
	f.confirm = confirm;
	f.src_pid = -1;
	f.src_exe = NULL;
	aik_audit_line_build(line, sizeof(line), &f);

	/* 正式面：datagram → aik-auditd（身份由守护按 SO_PEERCRED 重算） */
	if (aik_audit_try_send("automount", args, result, "-", "-", confirm) == 0)
		return;
	/* 回退面（与 cmd_netlink nl_audit_write 同款）：
	 *   euid==0（生产形态：mount 单元、setuid eject）→ 写 root 账本；
	 *   euid!=0（未装 setuid 的误装形态）→ 行仅入 stderr。
	 * x1r2（评审 F12）：原「席位影子写 + seteuid 降权」分支在生产形态
	 * 不可达（euid 恒 0 时上面已 return），属死代码且头文件描述失真，
	 * 已整体删除——root 永不往任何用户目录写，程序也不再读任何环境
	 * 变量（原先唯一的 HOME 读取随之消失，全源零环境变量）。 */
	if (am_sys->geteuid() == 0) {
		const char *ledger = (c && c->audit_ledger) ? c->audit_ledger
							   : AM_AUDIT_LEDGER;
		char dir[4096];
		char *sl;

		/* 账本父目录尽力而为（出厂 /var/log/aikernel 由审计面预建） */
		snprintf(dir, sizeof(dir), "%s", ledger);
		sl = strrchr(dir, '/');
		if (sl && sl != dir) {
			*sl = '\0';
			(void)mkdir(dir, 0700);	/* 尽力而为（EEXIST 无妨） */
		}
		if (am_audit_append(ledger, line) == 0)
			return;
		fprintf(stderr,
			"aik-automount: 审计账本不可写（%s），审计行仅入 stderr\n",
			ledger);
	} else {
		fprintf(stderr,
			"aik-automount: 非特权形态不落盘，审计行仅入 stderr\n");
	}
	fprintf(stderr, "aik-automount: %s", line);
}

/* =========================================================================
 * 注销一条注册记录（上机返工三版 D6：注销即发审计）
 *
 * 第二版的「清扫陈旧记录」那一支删记录不发审计：带着挂载真删设备时
 * systemd 先停挂载单元（卸载），本单元的 ExecStop 后到，看到的就是
 * 「挂载已经不在」——账本里这次移除一行都没有。现在凡是删一条记录，必发
 * 一行 remove：谁（行首 uid；用户弹出带弹出者）、哪个设备、哪个挂载点、
 * 卸载是谁做的（by）、结果。
 * ========================================================================= */
#define AM_FORGET_MARK_NONE	0	/* 不动「已弹出」标记 */
#define AM_FORGET_MARK_EJECT	1	/* 这张介质不要再挂：设备还在就记成
					 * 「已弹出」，不在就清标记 */
#define AM_FORGET_MARK_GONE	2	/* 设备没了：清标记 */

static void am_audit_remove(const struct am_ctx *c, unsigned int who,
			    const struct am_rec *rec, const char *mpath,
			    const char *by, const char *extra)
{
	char aargs[512];

	snprintf(aargs, sizeof(aargs),
		 "remove dev=%.32s majmin=%.32s fs=%.15s dest=%.110s owner=%u by=%.15s%s%.40s",
		 rec->dev, rec->majmin, rec->fstype, mpath ? mpath : "-",
		 rec->uid, by, (extra && extra[0]) ? " " : "",
		 extra ? extra : "");
	am_audit_emit(c, who, aargs, "ok",
		      by && strcmp(by, "eject") == 0 ? "user" : "auto");
}

/* 删记录 + 上面那一行 + 按 mark 处理「已弹出」标记。by：
 *   helper   本程序自己卸的（eject 的严格卸载、拔盘分支的 MNT_DETACH）
 *   systemd  设备移除时 systemd 先停了挂载单元，这里是 ExecStop 兜底
 *   external 挂载在本程序动手之前已经不在（mount 时的陈旧清扫、watch 发现）
 * 调用方须已持注册表锁。 */
static void am_rec_forget(const struct am_ctx *c, unsigned int who,
			  const struct am_rec *rec, const char *mpath,
			  const char *by, const char *extra, int mark)
{
	char mm[32];

	am_rec_delete(c, rec->name);
	am_audit_remove(c, who, rec, mpath, by, extra);
	if (mark == AM_FORGET_MARK_EJECT) {
		if (am_dev_chain_check(c, rec->dev, mm, sizeof(mm)) == 0)
			am_eject_mark_write(c, rec);
		else
			am_eject_mark_clear(c, rec->dev);
	} else if (mark == AM_FORGET_MARK_GONE) {
		am_eject_mark_clear(c, rec->dev);
	}
}

/* =========================================================================
 * flock 串行化入口（§3.4 重复插拔/竞态）
 * ========================================================================= */
static int am_lock_reg(const struct am_ctx *c)
{
	char p[4096];
	struct stat st;
	int fd;

	/* 注册表目录出厂由 tmpfiles 预建（0755 root）；此处幂等尽力而为 */
	(void)am_sys->mkdir(c->reg_dir, 0755);
	if (am_sys->lstat(c->reg_dir, &st) != 0 || !S_ISDIR(st.st_mode))
		return -1;
	if (snprintf(p, sizeof(p), "%s/.lock", c->reg_dir) <= 0 ||
	    strlen(p) >= sizeof(p))
		return -1;
	fd = open(p, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
	if (fd < 0)
		return -1;
	if (am_sys->flock(fd, LOCK_EX) != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

/* =========================================================================
 * 挂载点目录的父目录 fd 手法（x1r2 R1；评审 F1/F5）
 *
 * 内核对严格 umount2(路径, 0) 的忙判定是「挂载引用计数 > 2」（fs/
 * namespace.c do_umount → propagate_mount_busy(mnt, 2) →
 * do_refcount_check；裸挂载的基线计数恰为 2）。进程只要还持有一个开在
 * 挂载点或其下任何路径上的描述符，计数就多 1——x1 的 eject 自己持着
 * 挂载点 fd 去卸载，真机上每次都退 16。所以本程序在卸载前后**不持
 * 挂载点自己的任何描述符**：
 *   - 持父目录（media_dir）的 fd：
 *     open(O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)
 *   - 挂载点目录属性：fstatat(父fd, 名, AT_SYMLINK_NOFOLLOW)
 *   - 删目录：unlinkat(父fd, 名, AT_REMOVEDIR)——只对空目录成功
 * 这几个调用都走 struct am_syscalls 注入面（生产 = libc；单测用桩
 * 跟踪 open/close 来模拟内核的忙判定）。
 *
 * 身份对账的基准不能在卸载前临时取：挂载还在时 fstatat 取到的是盘上
 * 文件系统自己的根目录（st_dev/st_ino 属于那个文件系统），卸载后取到
 * 的才是 /media 下的底层目录，两者恒不相等。基准取 mount 流程在 mkdir
 * 之后、mount(2) 之前记进 .rec 的 mp_dev/mp_ino（「本程序建的那个
 * 目录」）；卸载后再 fstatat 一次，与之相符才 unlinkat。
 * ========================================================================= */
struct am_mph {
	int pfd;			/* 父目录 fd；<0 = 未打开 */
	char name[AM_NAME_MAX];		/* 挂载点名（净化名，单层，不含 '/') */
	char mkp[4200];			/* 挂载点里所有权标记的完整路径（删除
					 * 目录前先摘它；空串 = 路径没组出来，
					 * 当没有标记处理） */
};

/* 打开父目录 fd；0=ok / -1（errno 保留） */
static int am_mp_open(struct am_mph *h, const struct am_ctx *c,
		      const char *name)
{
	h->pfd = -1;
	if (!am_name_ok(name)) {
		errno = EINVAL;
		return -1;
	}
	snprintf(h->name, sizeof(h->name), "%s", name);
	h->mkp[0] = '\0';
	{
		char t[4200];

		if (am_path(t, sizeof(t), c->media_dir, name) != 0 ||
		    am_path(h->mkp, sizeof(h->mkp), t, AM_MOUNT_MARKER) != 0)
			h->mkp[0] = '\0';	/* 组不出来：当没有标记处理 */
	}
	h->pfd = am_sys->open_dir(c->media_dir,
				  O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
				  O_CLOEXEC);
	return h->pfd < 0 ? -1 : 0;
}

static void am_mp_close(struct am_mph *h)
{
	if (h->pfd >= 0) {
		am_sys->close(h->pfd);
		h->pfd = -1;
	}
}

/* 挂载点目录属性（不跟随最终组件的符号链接）；0=ok / -1（errno 保留） */
static int am_mp_stat(const struct am_mph *h, struct stat *st)
{
	return am_sys->fstatat(h->pfd, h->name, st, AT_SYMLINK_NOFOLLOW);
}

/* 删除挂载点空目录，带身份对账。
 * 返回 0=已删；-1=失败（errno：ENOENT 目录不在 / ENOTEMPTY、EEXIST
 * 非空 / ENOTDIR 不是目录 / EBUSY 它还是挂载点 / 其他系统错误）；
 * -2=身份不符（该目录不是本程序登记的那一个），目录不动。
 * 记录未带身份（mp_ino==0，换版前留下的旧记录）时只按「真目录且为
 * 空」弱对账，避免升级后留下再没人认领的空目录。
 * 删之前先摘所有权标记（标记会把目录占成非空，AT_REMOVEDIR 收不掉）；
 * 标记不在（换版前留下的目录、手摆的夹具）就不必摘。删失败（EIO、EBUSY、
 * 竞争写入的 ENOTEMPTY）时把标记补回去——目录还在而标记没了，下次开机的
 * 收口就不认它，成了永久残留；补回以摘标记前的目录身份（inode）为准，
 * 窗口内被人换掉就不盖别人的章。 */
static int am_mp_remove(const struct am_mph *h, const struct am_rec *rec)
{
	struct stat st, st0;
	int rc;

	if (am_mp_stat(h, &st) != 0)
		return -1;
	if (!S_ISDIR(st.st_mode)) {
		errno = ENOTDIR;
		return -1;
	}
	if (rec && rec->mp_ino != 0 &&
	    (st.st_ino != (ino_t)rec->mp_ino ||
	     st.st_dev != (dev_t)rec->mp_dev))
		return -2;
	/* 先摘所有权标记再删目录（标记会把目录占成非空）。父目录 fd 够不着
	 * 「挂载点目录里的标记」，按完整路径摘——与回滚同一手法，不在挂载
	 * 点上持任何描述符；标记不在（换版前的旧目录、手摆的夹具）照样过。
	 * 删失败（EIO、EBUSY、竞争写入的 ENOTEMPTY）时目录留下了：把标记补
	 * 回去——否则这个目录下次开机的收口就不认它，成了永久残留。补回前
	 * 重新对账：还是目录、inode 未变（以摘标记前那次 stat 为基准）才补，
	 * 窗口内被人换掉就不盖别人的章；目录已不在（ENOENT）自然无可补。
	 * 补回按完整路径建，不持挂载点描述符；补回本身失败（系统盘 I/O
	 * 异常）只能作罢——尽力而为，stderr 点名请人工补。 */
	st0 = st;
	if (h->mkp[0])
		am_sys->unlink(h->mkp);
	rc = am_sys->unlinkat(h->pfd, h->name, AT_REMOVEDIR);
	if (rc != 0 && errno != ENOENT && h->mkp[0]) {
		int e = errno;

		if (am_mp_stat(h, &st) == 0 && S_ISDIR(st.st_mode) &&
		    st.st_ino == st0.st_ino && st.st_dev == st0.st_dev) {
			if (am_create_file(h->mkp, 0644) != 0)
				fprintf(stderr,
					"aik-automount: 目录 %s 删不掉，所有权标记也补不回（%s）——请人工补一个空的 .aik-mount，否则下次开机不会收它\n",
					h->name, strerror(errno));
		}
		errno = e;		/* 调用方拿原 errno 报 E_DIR_STUCK 等人话 */
	}
	return rc;
}

/* mount 失败回滚：收走本次刚建的挂载点目录——先摘所有权标记再删目录
 * （标记会把目录占成非空）。标记不在（竞态窗口）也照删目录。删失败
 * （EIO、EBUSY、竞争写入的 ENOTEMPTY）时目录留下了：把标记补回去——否则
 * 这个目录下次开机的收口就不认它，成了永久残留。摘标记前先记下目录身份，
 * 补回前重新对账（还是目录、inode 未变）才补：窗口内被人换掉就不盖别人
 * 的章；目录已不在（ENOENT）自然无可补。补回走既有注入面；补回本身失败
 * （系统盘 I/O 异常）只能作罢——尽力而为，stderr 点名请人工补。 */
static void am_mp_rollback(const char *mpath)
{
	char mkp[4200];
	struct stat st0, st;

	if (am_path(mkp, sizeof(mkp), mpath, AM_MOUNT_MARKER) != 0) {
		am_sys->rmdir(mpath);	/* 路径组不出来（实际到不了）：退回纯删 */
		return;
	}
	if (am_sys->lstat(mpath, &st0) != 0 || !S_ISDIR(st0.st_mode)) {
		am_sys->unlink(mkp);
		return;
	}
	am_sys->unlink(mkp);
	if (am_sys->rmdir(mpath) == 0)
		return;
	if (errno != ENOENT) {
		int e = errno;

		if (am_sys->lstat(mpath, &st) == 0 && S_ISDIR(st.st_mode) &&
		    st.st_ino == st0.st_ino && st.st_dev == st0.st_dev) {
			if (am_create_file(mkp, 0644) != 0)
				fprintf(stderr,
					"aik-automount: 目录 %s 删不掉，所有权标记也补不回（%s）——请人工补一个空的 .aik-mount，否则下次开机不会收它\n",
					mpath, strerror(errno));
		}
		errno = e;		/* 调用方的失败人话拿的是这个 errno */
	}
}

/* 卸载前对账（评审 F5）：挂在 mpath 上的每一个文件系统都必须就是记录
 * 里的那个设备（maj:min）。返回 0=核对通过（有挂载且全部相符）/
 * 1=该路径上没有挂载 / -1=挂着别的设备，或挂载表读不到（无法核对，
 * 一律按拒绝处理）。 */
struct mp_ver_ud {
	const char *target;
	const char *majmin;
	int found;
	int foreign;
};

static int mp_ver_cb(const struct am_mi_entry *e, void *ud)
{
	struct mp_ver_ud *u = ud;

	if (strcmp(e->target, u->target) != 0)
		return 0;
	u->found = 1;
	if (strcmp(e->majmin, u->majmin) != 0) {
		u->foreign = 1;
		return 1;			/* 见到外来设备即停 */
	}
	return 0;
}

static int am_mp_verify_mounted(const struct am_ctx *c, const char *mpath,
				const char *majmin)
{
	struct mp_ver_ud u = { .target = mpath, .majmin = majmin,
			       .found = 0, .foreign = 0 };
	int rc = am_mi_scan(c, mp_ver_cb, &u);

	if (u.foreign || rc < 0)
		return -1;
	return u.found ? 0 : 1;
}

/* =========================================================================
 * 清理：拔盘未弹出（§3.1 remove 分支）+ 陈旧注册表兜底清扫
 * ========================================================================= */
/* 拔盘清理的卸载步（在已打开的父目录句柄上）：MNT_DETACH + 身份对账 +
 * unlinkat。与 eject 同一手法：全程不持挂载点自己的描述符，卸载后按
 * .rec 里的身份对账才删目录。调用方已按 mountinfo 确认 rec 的设备就
 * 挂在 mpath。返回 0=已卸载并删目录 / -1=失败（errno）/
 * -2=卸载成功但目录身份不符（目录与记录都保留）。 */
static int am_detach_and_rmdir(struct am_mph *h, const char *mpath,
			       const struct am_rec *rec)
{
	struct stat st;

	if (am_mp_stat(h, &st) != 0)
		return -1;
	if (am_sys->umount2(mpath, MNT_DETACH) != 0)
		return -1;
	return am_mp_remove(h, rec);
}

/* 陈旧记录收口（x1r2 R2）：记录在、但它的挂载点路径上已没有挂载。
 * 挂载点目录还在时，先用 unlinkat(AT_REMOVEDIR) 删掉这个**空**目录；
 * 目录删掉（或本来就不在）之后才删记录。一条规则贯穿三处（清扫、拔盘
 * 分支、eject 的「已不在挂载态」）：
 *   - 目录是我们的、只是暂时删不掉（非空、仍是挂载点、系统错误）：
 *     目录与记录一并保留并在 stderr 说明，等下次再看；
 *   - 目录不是我们的（身份不符，或那儿现在是个符号链接/普通文件）：
 *     目录不动，陈旧记录清掉——否则会留下再也没人认领的永久记录；
 *   - 目录状态查不到（mountinfo 之外的系统错误）：不动。
 * 返回 1=记录已删 / 0=记录保留。
 * 上机返工三版：删记录一律经 am_rec_forget（发 remove 审计；by/who/mark
 * 由调用方给——设备没了是 systemd 兜底、mount 时清扫是 external、用户
 * 弹出撞上陈旧记录是 eject）。 */
static int am_stale_prune(struct am_mph *h, const struct am_ctx *c,
			  const struct am_rec *rec, const char *by,
			  unsigned int who, int mark)
{
	char mpath[4096];
	struct stat st;
	int rc, e;

	if (am_path(mpath, sizeof(mpath), c->media_dir, rec->name) != 0)
		return 0;
	if (am_mp_stat(h, &st) != 0) {
		e = errno;
		if (e == ENOENT) {
			/* 目录本来就不在：只剩记录 */
			am_rec_forget(c, who, rec, mpath, by, "dir=absent", mark);
			return 1;
		}
		fprintf(stderr,
			"aik-automount: 挂载点 %s 状态查不到（%s），保留记录\n",
			mpath, strerror(e));
		return 0;
	}
	if (!S_ISDIR(st.st_mode)) {
		fprintf(stderr,
			"aik-automount: %s 现在不是普通目录（符号链接或文件），不动它；陈旧记录已清理\n",
			mpath);
		am_rec_forget(c, who, rec, mpath, by, "dir=kept", mark);
		return 1;
	}
	rc = am_mp_remove(h, rec);
	if (rc == -2) {
		fprintf(stderr,
			"aik-automount: %s 不是本程序登记的挂载点目录（身份不符），目录保留；陈旧记录已清理\n",
			mpath);
		am_rec_forget(c, who, rec, mpath, by, "dir=kept", mark);
		return 1;
	}
	if (rc != 0) {
		e = errno;
		if (e == ENOTEMPTY || e == EEXIST)
			fprintf(stderr,
				"aik-automount: 挂载点目录 %s 非空，保留目录与记录\n",
				mpath);
		else
			fprintf(stderr,
				"aik-automount: 挂载点目录 %s 删除失败（%s），保留目录与记录\n",
				mpath, strerror(e));
		return 0;
	}
	am_rec_forget(c, who, rec, mpath, by, NULL, mark);
	return 1;
}

static int am_rec_visit(const struct am_ctx *c,
			int (*cb)(const struct am_rec *, const char *file,
				  void *), void *ud)
{
	DIR *d = opendir(c->reg_dir);
	struct dirent *de;
	int rc = 0;

	if (!d)
		return -1;
	while ((de = readdir(d)) != NULL) {
		size_t n = strlen(de->d_name);
		struct am_rec rec;
		char p[4096];

		if (n < 5 || strcmp(de->d_name + n - 4, ".rec") != 0)
			continue;
		{
			char name[AM_NAME_MAX];

			snprintf(name, sizeof(name), "%.63s", de->d_name);
			name[n - 4] = '\0';
			if (!am_name_ok(name))
				continue;	/* 注册表目录 root 专属；防御 */
			if (am_rec_read(c, name, &rec) != 0) {
				fprintf(stderr,
					"aik-automount: 注册表坏记录，跳过：%s\n",
					de->d_name);
				continue;
			}
		}
		if (am_rec_path(c, rec.name, p, sizeof(p)) != 0)
			continue;
		rc = cb(&rec, p, ud);
		if (rc != 0)
			break;
	}
	closedir(d);
	return rc;
}

struct clean_ud {
	const struct am_ctx *c;
	const char *dev;
	/* gone=1：设备已不在（清理分支）。gone=0：设备还在（ExecStop=clean，
	 * 上机返工三版）——还挂着的不动，只收口「挂载已不在」的记录。 */
	int gone;
	int cleaned;		/* 收口了的记录数 */
	int failed;		/* 该收口而没收掉的记录数 */
	int any;		/* 本设备有记录 */
	int live;		/* 设备还在时：仍挂着、没动的记录数 */
};

static int clean_cb(const struct am_rec *rec, const char *file, void *ud)
{
	struct clean_ud *u = ud;
	struct am_mph h;
	char mpath[4096], args[256];
	int rc;

	if (u->dev && strcmp(rec->dev, u->dev) != 0)
		return 0;
	u->any = 1;
	if (am_path(mpath, sizeof(mpath), u->c->media_dir, rec->name) != 0) {
		u->failed++;
		return 0;
	}
	if (am_mp_open(&h, u->c, rec->name) != 0) {
		/* /media 打不开：挂载点目录不可能在，只剩记录 */
		if (u->gone) {
			am_rec_forget(u->c, 0, rec, mpath, "systemd",
				      "dir=absent", AM_FORGET_MARK_GONE);
			u->cleaned++;
		} else {
			u->failed++;
		}
		return 0;
	}
	rc = am_mp_verify_mounted(u->c, mpath, rec->majmin);
	if (rc == 0 && !u->gone) {
		/* 设备还在、挂载还在：不挂也不卸（关机、手工 stop 都走这里） */
		u->live++;
	} else if (rc == 0) {
		/* 本设备的文件系统就挂在该路径、上面没叠别的：
		 * 卸载 + 删目录 + 删记录 + 审计（§3.1 remove） */
		rc = am_detach_and_rmdir(&h, mpath, rec);
		if (rc == 0) {
			u->cleaned++;
			am_rec_forget(u->c, 0, rec, mpath, "helper", NULL,
				      AM_FORGET_MARK_GONE);
			fprintf(stderr,
				"aik-automount: 设备 %s 已移除，清理 %s\n",
				rec->dev, mpath);
		} else if (rc == -2) {
			/* 卸载成功，但目录不是本程序登记的那一个：
			 * 目录不动，陈旧记录清掉（同 am_stale_prune 的规则） */
			u->cleaned++;
			am_rec_delete(u->c, rec->name);
			am_eject_mark_clear(u->c, rec->dev);
			snprintf(args, sizeof(args),
				 "remove dev=%.32s majmin=%.32s dest=%.110s reason=identity-changed",
				 rec->dev, rec->majmin, mpath);
			am_audit_emit(u->c, 0, args, "fail", "auto");
			fprintf(stderr,
				"aik-automount: 设备 %s 已移除、%s 已卸载，但该目录不是本程序登记的挂载点（身份不符）；目录保留，记录已清理\n",
				rec->dev, mpath);
		} else {
			u->failed++;
			fprintf(stderr,
				"aik-automount: 设备 %s 已移除但卸载/清理失败：%s\n",
				rec->dev, strerror(errno));
		}
	} else if (rc == 1) {
		/* 该路径上已没有挂载（R2：连同残留的空挂载点目录一起收口；
		 * 目录删掉之后才删记录）。设备没了 = systemd 停挂载单元时先
		 * 卸了，这里是 ExecStop 兜底：目录、记录、审计一并补齐
		 * （上机返工三版 D6）。 */
		if (am_stale_prune(&h, u->c, rec, u->gone ? "systemd" : "external",
				   0, u->gone ? AM_FORGET_MARK_GONE
					      : AM_FORGET_MARK_EJECT)) {
			u->cleaned++;
			fprintf(stderr,
				"aik-automount: 清理分支%s：挂载已不在（%s），收口挂载点目录与注册记录，审计已补：%s\n",
				u->gone ? "（兜底）" : "",
				u->gone ? "设备移除时 systemd 先卸的" :
				"卸在本程序动手之前", mpath);
		} else {
			u->failed++;
		}
	} else {
		/* 挂载表读不到，或该路径上叠着别的设备：不知道/不该动，
		 * 记录与目录一并保留。设备没了时这算没收干净；设备还在时
		 * 本来就不该动它。 */
		if (u->gone)
			u->failed++;
		else
			u->live++;
		fprintf(stderr,
			"aik-automount: 设备 %s%s，但 %s 上的挂载不是本程序能确认的那一个（挂载表读不到或叠了别的设备），保留目录与记录\n",
			rec->dev, u->gone ? "已移除" : "还在", mpath);
	}
	am_mp_close(&h);
	(void)file;
	return 0;
}

static int am_cleanup_device(const struct am_ctx *c, const char *dev)
{
	struct clean_ud u = { .c = c, .dev = dev, .gone = 1, .cleaned = 0,
			      .failed = 0, .any = 0, .live = 0 };

	am_rec_visit(c, clean_cb, &u);
	return u.any ? (u.failed ? -1 : 0) : 1;
}

struct sweep_ud {
	const struct am_ctx *c;
	int swept;
};

static int sweep_cb(const struct am_rec *rec, const char *file, void *ud)
{
	struct sweep_ud *u = ud;
	struct am_mi_entry hit;
	struct am_mph h;
	char mpath[4096];
	int rc;

	(void)file;
	if (am_path(mpath, sizeof(mpath), u->c->media_dir, rec->name) != 0)
		return 0;
	/* 还挂着（本设备挂在任何地方，或该路径上挂着东西）→ 不动；
	 * 挂载表读不到 → 不知道，也不动（不把「读不到」当「没挂」） */
	rc = am_mi_find(u->c, rec->majmin, mpath, &hit);
	if (rc != 0)
		return 0;
	if (am_mp_open(&h, u->c, rec->name) != 0) {
		/* /media 不在（ENOENT）：挂载点目录不可能在，只剩记录 */
		if (errno == ENOENT) {
			am_rec_forget(u->c, 0, rec, mpath, "external",
				      "dir=absent", AM_FORGET_MARK_EJECT);
			u->swept++;
			fprintf(stderr, "aik-automount: 清扫陈旧记录：%s\n",
				rec->name);
		}
		return 0;
	}
	/* 目录还在、但已没有挂载（x1r2 R2）：空目录一并收拾，目录删掉
	 * 之后才删记录；非空则两者都保留并说明 */
	if (am_stale_prune(&h, u->c, rec, "external", 0,
			   AM_FORGET_MARK_EJECT)) {
		u->swept++;
		fprintf(stderr, "aik-automount: 清扫陈旧记录：%s\n",
			rec->name);
	}
	am_mp_close(&h);
	return 0;
}

static void am_sweep_stale(const struct am_ctx *c)
{
	struct sweep_ud u = { .c = c, .swept = 0 };

	am_rec_visit(c, sweep_cb, &u);
}

/* =========================================================================
 * 结果码（x1r2 语言口径）：对调用方的唯一输出面
 *
 * 本程序以 root 身份运行，读到的语言设置是 root 的那一份，不是发起
 * 用户的——它打印的句子不能原样给用户看（英文界面下会冒出中文）。所以
 * 对调用方只回一行稳定 ASCII 码：main 把它打到 stdout（恒一行，OK 或
 * E_*），人话只进 stderr（systemd 收进 journal）；用户看到的句子由桌面
 * 一侧按码用 L_() 翻译（eject 码 → file_eject_result_text）。
 *
 * 两个子命令函数的全部 return 都经 am_result()：入口先复位成 E_INTERNAL，
 * 于是任何漏记码的路径最多报成「内部错误」，绝不会把上一次调用的 OK
 * 错报给这一次的调用方。tests/test_wiring.sh 静态核对「函数体里没有
 * 裸 return」；单测对每一次调用断言「码在表内且与退出码相符」，并在
 * 全量跑完时断言码表里每个码都被走到过。
 * ========================================================================= */
static char g_result[AM_CODE_MAX];

static void am_result_reset(void)
{
	snprintf(g_result, sizeof(g_result), "E_INTERNAL");
}

/* 子命令函数的唯一返回出口：记下码，原样回退出码 */
static int am_result(int exit_code, const char *code)
{
	snprintf(g_result, sizeof(g_result), "%s", code);
	return exit_code;
}

const char *am_result_get(void)
{
	return g_result;
}

int am_result_exit_code(const char *code)
{
	if (!code)
		return -1;
#define X(nm, ex, desc)                        \
	if (strcmp(code, #nm) == 0)                \
		return ex;
	AM_RESULT_CODES_EJECT(X)
	AM_RESULT_CODES_MOUNT_ONLY(X)
#undef X
	return -1;
}

/* =========================================================================
 * mount 子命令（仅 root 单元；设备消失 = 清理分支）
 * ========================================================================= */
int am_cmd_mount(const struct am_ctx *c, const char *dev)
{
	int lock_fd;
	struct am_conf conf;
	struct am_conf_err cerr;
	char aargs[160];
	char majmin[32];

	am_result_reset();

	/* §3.6 P3：mount 子命令对非 root 一律拒绝（setuid 内验真 root） */
	if (!(am_sys->getuid() == 0 && am_sys->geteuid() == 0)) {
		fprintf(stderr,
			"aik-automount: mount 子命令仅限 root（systemd 单元）使用\n");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	am_chdir_root();
	lock_fd = am_lock_reg(c);
	if (lock_fd < 0) {
		fprintf(stderr, "aik-automount: 注册表目录/锁不可用（%s）：%s\n",
			c->reg_dir, strerror(errno));
		return am_result(AM_EXIT_ERROR, "E_REGISTRY");
	}
	if (am_conf_load_ex(c->conf_path, &conf, &cerr) != 0) {
		/* 逐处的行号、键、原值已在解析时打到 stderr；这里收口并写审计 */
		if (cerr.kind == AM_CONF_ERR_BADVAL) {
			fprintf(stderr,
				"aik-automount: %s 含坏值，拒挂一切（坏值 %u 处；第一处在第 %d 行：%s = \"%s\"）\n",
				c->conf_path, cerr.n_bad, cerr.line, cerr.key,
				cerr.val);
			snprintf(aargs, sizeof(aargs),
				 "mount reason=conf-bad key=%.15s bad=%u",
				 cerr.key, cerr.n_bad);
		} else {
			fprintf(stderr,
				"aik-automount: %s %s（%s），拒挂一切\n",
				c->conf_path,
				cerr.kind == AM_CONF_ERR_TOOBIG ?
				"超过读入上限" : "读不到",
				cerr.kind == AM_CONF_ERR_TOOBIG ?
				"见上一行" : strerror(cerr.eno));
			snprintf(aargs, sizeof(aargs),
				 "mount reason=conf-%s",
				 cerr.kind == AM_CONF_ERR_TOOBIG ?
				 "too-big" : "unreadable");
		}
		am_audit_emit(c, 0, aargs, "fail", "auto");
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_CONF");
	}
	if (!conf.enabled) {
		fprintf(stderr, "aik-automount: enabled=0，静默跳过 %s\n", dev);
		close(lock_fd);
		return am_result(AM_EXIT_OK, "OK");		/* 不打审计（§3.4 表末行） */
	}
	am_sweep_stale(c);

	/* 设备消失 = 清理分支（§3.3：remove 事件同单元入口） */
	if (am_dev_chain_check(c, dev, majmin, sizeof(majmin)) != 0) {
		int rc = am_cleanup_device(c, dev);
		int exit_code = AM_EXIT_OK;

		/* 设备没了：「已弹出」标记一并清掉（上机返工三版） */
		am_eject_mark_clear(c, dev);
		if (rc < 0) {
			fprintf(stderr,
				"aik-automount: %s 已消失但清理失败\n", dev);
			exit_code = AM_EXIT_ERROR;
		} else if (rc == 1) {
			fprintf(stderr,
				"aik-automount: %s 不在位且无注册记录（无事可做）\n",
				dev);
		}		close(lock_fd);
		return am_result(exit_code,
				 exit_code == AM_EXIT_OK ? "OK" : "E_CLEANUP_FAILED");
	}

	{
		struct am_fsinfo fs;
		struct am_seat seat;
		unsigned int seat_uid, seat_gid = 0;
		char name[AM_NAME_MAX], mpath[4096], src[4096];
		char opts[256], aargs[256];
		unsigned long mflags = 0;
		struct am_mi_entry hit;
		struct am_rec rec;
		struct am_mph mp;
		dev_t mp_dev = 0;
		ino_t mp_ino = 0;
		int created = 0;
		struct stat st;

		if (am_udev_probe(c, majmin, &fs) != 0) {
			fprintf(stderr,
				"aik-automount: %s（%s）无 blkid 数据（空白盘或未探测），跳过\n",
				dev, majmin);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s reason=no-filesystem",
				 dev, majmin);
			am_audit_emit(c, 0, aargs, "skip", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_OK, "OK");
		}
		switch (am_fs_classify(&fs)) {
		case AM_FS_SKIP:
			fprintf(stderr,
				"aik-automount: %s 非数据文件系统（%s），跳过\n",
				dev, fs.type[0] ? fs.type : "未知");
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s reason=non-data",
				 dev, majmin, fs.type);
			am_audit_emit(c, 0, aargs, "skip", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_OK, "OK");
		case AM_FS_DENY_ENCRYPT:
			fprintf(stderr,
				"aik-automount: 设备已加密（%s，%s），本系统不做自动解密挂载\n",
				dev, fs.type);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s reason=encrypted",
				 dev, majmin, fs.type);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_ENCRYPTED");
		case AM_FS_DENY_UNSUPPORTED:
			fprintf(stderr,
				"aik-automount: 此设备使用 %s 格式，本系统暂不支持（挂载 %s）\n",
				fs.type, dev);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s reason=unsupported",
				 dev, majmin, fs.type);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_UNSUPPORTED");
		case AM_FS_MOUNT:
			break;
		}
		if (!am_removable_ok(c, dev, &conf)) {
			fprintf(stderr,
				"aik-automount: %s 非可移动介质，不自动挂载\n",
				dev);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s reason=not-removable",
				 dev, majmin);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_NOT_REMOVABLE");
		}
		/* 幂等 / 已挂系统位置（§3.4 重复插拔与防重挂） */
		if (am_mi_find(c, majmin, NULL, &hit) == 1) {
			if (am_mi_in_media(c, hit.target)) {
				fprintf(stderr,
					"aik-automount: %s 已挂载于 %s（幂等成功）\n",
					dev, hit.target);
				close(lock_fd);
				return am_result(AM_EXIT_OK, "OK");
			}
			fprintf(stderr,
				"aik-automount: %s 设备已挂载于系统位置（%s），拒挂\n",
				dev, hit.target);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s reason=mounted-elsewhere dest=%.110s",
				 dev, majmin, hit.target);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_MOUNTED_ELSEWHERE");
		}
		/* 席位（上机返工三版）：没有席位就不挂，不再兜底成 uid=0——
		 * 第二版那样在登录前把盘挂成 root 的，席位用户读不了也弹不出。
		 * 这里回 OK（退 0 的「跳过」一族），watch 等席位出现再挂。 */
		memset(&seat, 0, sizeof(seat));
		if (am_seat_resolve(c, &conf, &seat) != 0) {
			fprintf(stderr,
				"aik-automount: %s（%s）介质在位但没有席位（来源 %d），不挂：等席位出现\n",
				dev, majmin, seat.source);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s reason=no-seat seat-source=%d",
				 dev, majmin, fs.type, seat.source);
			am_audit_emit(c, 0, aargs, "skip", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_OK, "OK");
		}
		seat_uid = seat.uid;
		seat_gid = seat.gid;
		am_label_sanitize(name, fs.label);
		if (am_name_resolve(c, name, fs.uuid, majmin, name) != 0) {
			fprintf(stderr, "aik-automount: 挂载点名无解（%s）\n",
				name);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_NAME");
		}
		if (am_path(mpath, sizeof(mpath), c->media_dir, name) != 0) {
			fprintf(stderr, "aik-automount: 挂载点路径过长\n");
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_NAME");
		}
		if (am_sys->lstat(mpath, &st) != 0) {
			if (am_sys->mkdir(mpath, 0755) != 0) {
				fprintf(stderr,
					"aik-automount: mkdir %s 失败：%s\n",
					mpath, strerror(errno));
				close(lock_fd);
				return am_result(AM_EXIT_ERROR, "E_MOUNT_FAILED");
			}
			created = 1;
			/* 所有权标记：目录是本程序建的，卸载/重启之后开机收口
			 * 靠它认领。建好之后、mount(2) 之前放（挂载期间被盘上
			 * 文件系统盖住，卸载后重新可见）。建不进就不挂——没有
			 * 标记的目录以后没人收，宁可不挂。 */
			{
				char mkp[4200];

				if (am_path(mkp, sizeof(mkp), mpath,
					    AM_MOUNT_MARKER) != 0 ||
				    am_create_file(mkp, 0644) != 0) {
					fprintf(stderr,
						"aik-automount: 所有权标记写不进 %s（%s），不挂\n",
						mpath, strerror(errno));
					am_mp_rollback(mpath);
					close(lock_fd);
					return am_result(AM_EXIT_ERROR,
							 "E_MOUNT_FAILED");
				}
			}
		} else if (!S_ISDIR(st.st_mode)) {
			fprintf(stderr,
				"aik-automount: %s 已存在且不是目录，拒挂\n",
				mpath);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s reason=dest-not-dir dest=%.110s",
				 dev, mpath);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_DEST_NOT_DIR");
		}
		/* 父目录 fd 手法（x1r2 R1）：核对挂载点是真目录（不吃符号链接），
		 * 并把它的身份（st_dev/st_ino）记下——落进 .rec 供 eject/清理在
		 * 卸载后对账。全程不在挂载点上留任何描述符。 */
		if (am_mp_open(&mp, c, name) != 0) {
			fprintf(stderr, "aik-automount: 打开 %s 失败：%s\n",
				c->media_dir, strerror(errno));
			if (created)
				am_mp_rollback(mpath);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_MOUNT_FAILED");
		}
		if (am_mp_stat(&mp, &st) != 0) {
			fprintf(stderr,
				"aik-automount: 打开挂载点失败（%s）：%s\n",
				mpath, strerror(errno));
			am_mp_close(&mp);
			if (created)
				am_mp_rollback(mpath);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_MOUNT_FAILED");
		}
		if (!S_ISDIR(st.st_mode)) {
			/* 上面 lstat 已拦过一道；走到这里=两次查看之间被人换了 */
			fprintf(stderr,
				"aik-automount: %s 不是目录（或被换成了符号链接），拒挂\n",
				mpath);
			snprintf(aargs, sizeof(aargs),
				"mount dev=%.32s majmin=%.32s reason=dest-not-dir dest=%.110s",
				dev, majmin, mpath);
			am_audit_emit(c, 0, aargs, "deny", "auto");
			am_mp_close(&mp);
			if (created)
				am_mp_rollback(mpath);
			close(lock_fd);
			return am_result(AM_EXIT_DENY, "E_DEST_NOT_DIR");
		}
		mp_dev = st.st_dev;
		mp_ino = st.st_ino;
		am_mp_close(&mp);
		if (am_fs_options(&conf, &fs, seat_uid, seat_gid, opts,
				  sizeof(opts), &mflags) != 0) {
			fprintf(stderr, "aik-automount: 选项表异常\n");
			if (created)
				am_mp_rollback(mpath);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_INTERNAL");
		}
		if (am_path(src, sizeof(src), c->dev_dir, dev) != 0) {
			if (created)
				am_mp_rollback(mpath);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_INTERNAL");
		}
		/* 选项串为空（ext*）就给 mount(2) 传 NULL：标准选项全在 flags 里
		 * （上机返工二版 D2），选项串里只有文件系统自己的选项 */
		if (am_sys->mount(src, mpath, fs.type, mflags,
				  opts[0] ? opts : NULL) != 0) {
			int e = errno;

			fprintf(stderr,
				"aik-automount: 挂载 %s → %s 失败：%s\n",
				src, mpath, strerror(e));
			if (created)
				am_mp_rollback(mpath);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s dest=%.110s reason=mount-fail",
				 dev, majmin, fs.type, mpath);
			am_audit_emit(c, 0, aargs, "fail", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_MOUNT_FAILED");
		}
		memset(&rec, 0, sizeof(rec));
		snprintf(rec.name, sizeof(rec.name), "%s", name);
		snprintf(rec.dev, sizeof(rec.dev), "%s", dev);
		snprintf(rec.majmin, sizeof(rec.majmin), "%s", majmin);
		rec.uid = seat_uid;
		rec.gid = seat_gid;
		snprintf(rec.fstype, sizeof(rec.fstype), "%.15s", fs.type);
		rec.seat = (seat_uid != 0);
		rec.mp_dev = (unsigned long long)mp_dev;
		rec.mp_ino = (unsigned long long)mp_ino;
		rec.fsid = am_fs_id(&fs, am_dev_size(c, dev));
		if (am_rec_write(c, &rec) != 0) {
			fprintf(stderr,
				"aik-automount: 注册表写入失败，回滚卸载 %s\n",
				mpath);
			am_sys->umount2(mpath, MNT_DETACH);
			if (created)
				am_mp_rollback(mpath);
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s dest=%.110s reason=rec-write-fail",
				 dev, mpath);
			am_audit_emit(c, 0, aargs, "fail", "auto");
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_REC_WRITE");
		}
		snprintf(aargs, sizeof(aargs),
			 "mount dev=%.32s majmin=%.32s fs=%.32s dest=%.110s uid=%u",
			 dev, majmin, fs.type, mpath, seat_uid);
		/* 挂上了：这台设备上旧的「已弹出」标记作废（手工 mount 不受
		 * 标记约束——那是 root 的明确动作；只有 watch 认它） */
		am_eject_mark_clear(c, dev);
		am_audit_emit(c, 0, aargs, "ok", "auto");
		fprintf(stderr,
			"aik-automount: %s 已挂载于 %s（%s：%s；席位 uid=%u）\n",
			dev, mpath, fs.type, opts, seat_uid);
	}
	close(lock_fd);
	return am_result(AM_EXIT_OK, "OK");
}

/* =========================================================================
 * eject 子命令（席位用户；EBUSY 退 16；x1r2 R1：父目录 fd 手法）
 *
 * 顺序：白名单 → euid → 锁内重读记录 → uid 对账 → 父目录 fd 下核对
 * 挂载点在位且是目录 → 按 mountinfo 核对挂在那里的就是记录里的设备
 * （评审 F5）→ sync → 严格 umount2(路径, 0) → 再取一次挂载点身份与
 * .rec 对账 → unlinkat → 删记录 → 审计。
 * 从头到尾不在挂载点自己身上持任何描述符：内核对严格卸载的忙判定是
 * 「挂载引用计数 > 2」，自持一个 fd 就必然 EBUSY（评审 F1）。
 * 只卸载「mountinfo 核对通过」的那一次挂载；挂载表说该路径没挂载时
 * 不调 umount2，直接按陈旧记录收口（R2 同款）。
 * ========================================================================= */
int am_cmd_eject(const struct am_ctx *c, const char *name)
{
	int lock_fd;
	struct am_rec rec;
	char mpath[4096];
	struct am_mph mp;
	struct stat st;
	uid_t ruid;
	const char *rule;
	char aargs[256];
	int rc, e, optical, unlock_ok;

	am_result_reset();

	if (!am_name_ok(name)) {
		fprintf(stderr,
			"aik-automount: eject 参数须为净化名（不含 /、无控制字节、无前导点）：%s\n",
			name ? name : "(空)");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	ruid = am_sys->getuid();
	if (am_sys->geteuid() != 0) {
		fprintf(stderr,
			"aik-automount: 本程序需以 setuid-root 安装（4750 root:aik-gate）才能弹出\n");
		return am_result(AM_EXIT_ERROR, "E_NOT_SETUID");
	}
	lock_fd = am_lock_reg(c);
	if (lock_fd < 0) {
		fprintf(stderr, "aik-automount: 注册表目录/锁不可用（%s）：%s\n",
			c->reg_dir, strerror(errno));
		return am_result(AM_EXIT_ERROR, "E_REGISTRY");
	}
	if (am_rec_read(c, name, &rec) != 0) {
		fprintf(stderr,
			"aik-automount: %s 没有本程序挂载的注册记录（不是可弹出的设备名）\n",
			name);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_NO_RECORD");
	}
	/* 弹出许可（§3.4；上机返工三版放宽）：root 可弹任何；属主可弹；
	 * 当时的席位用户可弹（不是属主也不是席位才拒）。审计写明依据。 */
	rule = (ruid == 0) ? "root" : ((rec.uid == ruid) ? "owner" : NULL);
	if (!rule) {
		struct am_conf conf;
		struct am_seat seat;

		memset(&conf, 0, sizeof(conf));
		if (am_conf_load(c->conf_path, &conf) != 0)
			conf.seat_uid = 0;	/* 坏值：①不生效，按探测 */
		memset(&seat, 0, sizeof(seat));
		if (am_seat_resolve(c, &conf, &seat) == 0 && seat.uid == ruid)
			rule = "seat";
	}
	if (!rule) {
		fprintf(stderr,
			"aik-automount: 拒绝：%s 属 uid=%u 挂载，你是 uid=%u\n",
			name, rec.uid, ruid);
		snprintf(aargs, sizeof(aargs), "eject name=%.63s reason=uid-mismatch",
			 name);
		am_audit_emit(c, ruid, aargs, "deny", "user");
		close(lock_fd);
		return am_result(AM_EXIT_DENY, "E_UID_MISMATCH");
	}
	if (ruid != 0 && rec.uid != ruid)
		fprintf(stderr,
			"aik-automount: %s 属 uid=%u 挂载；你是当时的席位用户（uid=%u），放行弹出\n",
			name, rec.uid, ruid);
	if (am_path(mpath, sizeof(mpath), c->media_dir, name) != 0) {
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_INTERNAL");
	}
	/* 父目录 fd（不是挂载点自己的 fd） */
	if (am_mp_open(&mp, c, name) != 0) {
		fprintf(stderr, "aik-automount: 打开 %s 失败：%s\n",
			c->media_dir, strerror(errno));
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_MEDIA_DIR");
	}
	if (am_mp_stat(&mp, &st) != 0) {
		/* 挂载点目录已不在：只剩记录 */
		fprintf(stderr,
			"aik-automount: 挂载点 %s 已不存在，清理注册记录\n",
			mpath);
		am_rec_forget(c, ruid, &rec, mpath, "eject", "dir=absent",
			      AM_FORGET_MARK_EJECT);
		am_mp_close(&mp);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_NO_MOUNTPOINT");
	}
	if (!S_ISDIR(st.st_mode)) {
		fprintf(stderr,
			"aik-automount: %s 不是目录（符号链接？），拒绝弹出\n",
			mpath);
		snprintf(aargs, sizeof(aargs),
			 "eject name=%.63s dest=%.110s reason=dest-not-dir",
			 name, mpath);
		am_audit_emit(c, ruid, aargs, "fail", "user");
		am_mp_close(&mp);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_NOT_DIR");
	}
	/* 卸载前对账（评审 F5）：挂在该路径上的必须就是记录里的设备 */
	rc = am_mp_verify_mounted(c, mpath, rec.majmin);
	if (rc < 0) {
		fprintf(stderr,
			"aik-automount: 挂在 %s 上的不是本程序为它登记的设备（登记 %s），或挂载表读不到；为免误卸载已拒绝，目录与记录保留\n",
			mpath, rec.majmin);
		snprintf(aargs, sizeof(aargs),
			 "eject name=%.63s dest=%.110s majmin=%.32s reason=device-mismatch",
			 name, mpath, rec.majmin);
		am_audit_emit(c, ruid, aargs, "fail", "user");
		am_mp_close(&mp);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_DEVICE_MISMATCH");
	}
	if (rc == 1) {
		/* 该路径上已没有挂载：记录是陈旧的。不调 umount2，按 R2 同款
		 * 收口——空目录一并收拾；目录删掉（或非空而保留）之后才决定
		 * 记录去留。 */
		int pruned = am_stale_prune(&mp, c, &rec, "eject", ruid,
					    AM_FORGET_MARK_EJECT);

		fprintf(stderr, "aik-automount: %s 已不在挂载态，%s\n", mpath,
			pruned ? "清理注册记录与挂载点目录" :
			"挂载点目录保留（见上一行说明），记录一并保留");
		snprintf(aargs, sizeof(aargs),
			 "eject name=%.63s dest=%.110s reason=not-mounted",
			 name, mpath);
		am_audit_emit(c, ruid, aargs, "skip", "user");
		am_mp_close(&mp);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_NOT_MOUNTED");
	}

	/* ---- 核对通过：严格卸载。此刻本进程在挂载点上不持任何描述符 ---- */
	sync();					/* §3.1：sync → umount */
	if (am_sys->umount2(mpath, 0) != 0) {
		e = errno;
		if (e == EBUSY || e == EAGAIN) {
			fprintf(stderr,
				"aik-automount: 设备正在使用，请先关闭其中打开的文件再弹出（%s）\n",
				mpath);
			snprintf(aargs, sizeof(aargs), "eject name=%.63s dest=%.110s",
				 name, mpath);
			am_audit_emit(c, ruid, aargs, "busy", "user");
			am_mp_close(&mp);
			close(lock_fd);
			return am_result(AM_EXIT_BUSY, "E_BUSY");
		}
		if (e != EINVAL) {
			fprintf(stderr, "aik-automount: 卸载 %s 失败：%s\n", mpath,
				strerror(e));
			snprintf(aargs, sizeof(aargs), "eject name=%.63s dest=%.110s",
				 name, mpath);
			am_audit_emit(c, ruid, aargs, "fail", "user");
			am_mp_close(&mp);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_UMOUNT_FAILED");
		}
		/* EINVAL=内核说这里已不是挂载点（对账之后被人卸掉了）：
		 * 终态同样是「已卸载」，落到下面的身份对账 */
	}
	/* 卸载成功：再取一次挂载点身份，与 .rec 登记的一致才删目录
	 * （防卸载窗口内目录被换掉）。 */
	rc = am_mp_remove(&mp, &rec);
	if (rc == -2) {
		/* 目录不是本程序登记的那一个：目录保留（不删别人的东西），
		 * 陈旧记录清掉，并如实报告 */
		fprintf(stderr,
			"aik-automount: 卸载窗口内挂载点被更换（%s），该目录不是本程序登记的，目录保留；记录已清理\n",
			mpath);
		snprintf(aargs, sizeof(aargs), "eject name=%.63s dest=%.110s reason=identity-changed",
			 name, mpath);
		am_audit_emit(c, ruid, aargs, "fail", "user");
		am_rec_forget(c, ruid, &rec, mpath, "eject", "dir=kept",
			      AM_FORGET_MARK_EJECT);
		am_mp_close(&mp);
		close(lock_fd);
		return am_result(AM_EXIT_ERROR, "E_IDENTITY_CHANGED");
	}
	if (rc != 0) {
		e = errno;
		if (e != ENOENT) {
			fprintf(stderr,
				"aik-automount: 目录 %s 删除失败（非空？：%s）；设备已卸载，目录与记录保留\n",
				mpath, strerror(e));
			snprintf(aargs, sizeof(aargs), "eject name=%.63s dest=%.110s reason=rmdir-failed",
				 name, mpath);
			am_audit_emit(c, ruid, aargs, "fail", "user");
			am_mp_close(&mp);
			close(lock_fd);
			return am_result(AM_EXIT_ERROR, "E_DIR_STUCK");
		}
		/* 目录已不在：终态（已卸载、无目录）已达成，只剩记录 */
		fprintf(stderr,
			"aik-automount: %s 已卸载，挂载点目录已不在，清理注册记录\n",
			mpath);
	}
	/* 注销记录（发 remove 审计）+ 写「已弹出、不再挂」标记：watch 认它，
	 * 这张介质不再自动挂上，直到取走或换一张（上机返工三版）。 */
	am_rec_forget(c, ruid, &rec, mpath, "eject", NULL,
		      AM_FORGET_MARK_EJECT);
	snprintf(aargs, sizeof(aargs), "eject name=%.63s dest=%.110s fs=%.15s rule=%.5s",
		 name, mpath, rec.fstype, rule);
	am_audit_emit(c, ruid, aargs, "ok", "user");
	/* 光驱：补一条「允许取出介质」（不吐盘）。目录与记录已收口，此刻
	 * 本程序不持任何设备描述符；setuid-root 有 CAP_SYS_ADMIN，内核的
	 * LOCKDOOR 不受持有者计数限制。尽力而为：失败不回滚卸载、不进
	 * 审计字段（码表不动）——盘已经安全卸载了，退出码仍是成功，只在
	 * stderr 写一句人话进 journal。 */
	optical = am_dev_is_optical(c, rec.dev);
	unlock_ok = 1;
	if (optical) {
		char devnode[4096];

		if (am_path(devnode, sizeof(devnode), c->dev_dir, rec.dev) != 0)
			unlock_ok = 0;
		else
			unlock_ok = (am_dev_unlock(devnode) == 0);
		if (!unlock_ok)
			fprintf(stderr,
				"aik-automount: 光驱舱门解锁没成功（%s）；盘已安全卸载，可用机身按键取出或稍后再试\n",
				rec.dev);
	}
	/* 文案按设备型别区分：盘式光驱「拔出」字面不成立，说「取出光盘」。 */
	if (optical)
		fprintf(stderr,
			"aik-automount: 已安全弹出 %s，可以取出光盘了；取走或换一张之前不会再自动挂上\n",
			mpath);
	else
		fprintf(stderr,
			"aik-automount: 已安全弹出 %s，可拔出设备；取走或换一张之前不会再自动挂上\n",
			mpath);
	am_mp_close(&mp);
	close(lock_fd);
	return am_result(AM_EXIT_OK, "OK");
}

/* =========================================================================
 * --check-conf [路径]（上机返工二版）：只读核对配置
 *
 * 走的就是 mount 用的那条解析路径、读的就是 mount 读的那个文件，所以它说
 * 通过，mount 就不会因为配置拒挂。给装机脚本当断言用：第一版的缺陷
 * （出厂配置带行尾注释，解析器不认）单测与 --selftest 都没碰到——它们不
 * 加载机器上/树里真正的配置——装好的机器上每一回挂载都是 E_CONF，到插盘
 * 才发现；有了这一条，装机时就拦住。
 *
 * 路径参数只在「进程不比调用方更特权」时受理（geteuid() == getuid()）：
 * setuid 形态下席位用户借它去读 root 才读得到的文件、再从坏值报告里看出
 * 内容，就是信息泄露；root（uid==euid==0）与没装 setuid 的构建件
 * （uid==euid）没有这个问题，接线检查靠后者拿出厂件核对树里的出厂配置。
 * 不带路径时核对出厂路径——那是 0644 的文件，谁都读得到，不泄露什么。
 *
 * 只读：不开注册表锁、不挂载、不写审计（诊断命令，谁都跑得，不给账本
 * 灌行的机会）。对调用方照样只回一行码：OK / E_CONF / E_USAGE。
 * ========================================================================= */
int am_cmd_check_conf(const struct am_ctx *c, const char *path)
{
	struct am_ctx def;
	struct am_conf conf;
	struct am_conf_err cerr;
	const char *p;
	char extra[8 * (AM_DEVNAME_MAX + 1) + 8];
	size_t off = 0;
	unsigned int i;
	int summary = 1;    /* 收尾那句「mount 会拒挂一切」对缺位的文件不成立 */

	am_result_reset();
	if (!c) {
		am_ctx_default(&def);
		c = &def;
	}
	if (path && am_sys->getuid() != am_sys->geteuid()) {
		fprintf(stderr,
			"aik-automount: --check-conf 带路径只给 root，或没装 setuid 的构建件；不带路径核对的是 %s\n",
			c->conf_path);
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	p = path ? path : c->conf_path;
	if (am_conf_load_ex(p, &conf, &cerr) != 0 || cerr.kind == AM_CONF_ERR_READ) {
		if (cerr.kind == AM_CONF_ERR_READ) {
			if (cerr.eno == ENOENT) {
				fprintf(stderr,
					"aik-automount: 配置文件不在位：%s（mount 会按出厂默认；装机核对要求它在位）\n",
					p);
				summary = 0;    /* 缺位时 mount 按出厂默认，不是拒挂一切 */
			} else {
				fprintf(stderr,
					"aik-automount: 配置文件读不到：%s（%s）\n",
					p, strerror(cerr.eno));
			}
		}
		if (summary)
			fprintf(stderr,
				"aik-automount: 配置核对不通过：%s（mount 会拒挂一切）\n",
				p);
		return am_result(AM_EXIT_ERROR, "E_CONF");
	}
	for (i = 0; i < conf.n_extra && off < sizeof(extra); i++)
		off += (size_t)snprintf(extra + off, sizeof(extra) - off,
					"%s%s", i ? "," : "", conf.extra[i]);
	fprintf(stderr,
		"aik-automount: 配置可用：%s（enabled=%d noexec=%d ro=%d seat_uid=%u allow_extra=%s）\n",
		p, conf.enabled, conf.noexec, conf.ro, conf.seat_uid,
		off ? extra : "无");
	return am_result(AM_EXIT_OK, "OK");
}

/* =========================================================================
 * --seat（上机返工三版）：只读打印席位 uid 与来源编号
 *
 * 给上机验收核对席位模型用：桌面版登录前应回 ③（卡片在跑）或 ⑤，从卡片
 * 登录后回 ② 且 uid 是登录用户；控制台版回 ④（root 登录就是 uid=0）。
 * 不开注册表锁、不写审计；谁都跑得（它说的不过是 ps 也看得到的事）。
 * ========================================================================= */
static const char *am_seat_circled(int source)
{
	switch (source) {
	case AM_SEAT_FIXED:
		return "①";
	case AM_SEAT_DESKTOP:
		return "②";
	case AM_SEAT_GREETER:
		return "③";
	case AM_SEAT_CONSOLE:
		return "④";
	case AM_SEAT_WAIT_LOGIN:
		return "⑤";
	case AM_SEAT_REMOTE_ONLY:
		return "⑥";
	default:
		return "0";
	}
}

static const char *am_seat_text(int source)
{
	switch (source) {
	case AM_SEAT_FIXED:
		return "配置 seat_uid 指定的固定席位";
	case AM_SEAT_DESKTOP:
		return "桌面进程 aik-desktop-graphics 的用户";
	case AM_SEAT_GREETER:
		return "登录卡片 aik-greeter 在运行：无席位";
	case AM_SEAT_CONSOLE:
		return "本机控制台文字会话的登录用户（root 登录就是 uid=0）";
	case AM_SEAT_WAIT_LOGIN:
		return "桌面版、尚未登录：无席位";
	case AM_SEAT_REMOTE_ONLY:
		return "没有本机控制台会话（ssh 会话不算）：无席位";
	default:
		return "席位探测出错：按无席位处理";
	}
}

int am_cmd_seat(const struct am_ctx *c)
{
	struct am_ctx def;
	struct am_conf conf;
	struct am_seat seat;
	int have;

	am_result_reset();
	if (!c) {
		am_ctx_default(&def);
		c = &def;
	}
	memset(&conf, 0, sizeof(conf));
	if (am_conf_load(c->conf_path, &conf) != 0)
		conf.seat_uid = 0;		/* 坏值：①不生效，按探测 */
	memset(&seat, 0, sizeof(seat));
	have = am_seat_resolve(c, &conf, &seat) == 0;
	if (have)
		fprintf(stderr,
			"aik-automount: seat uid=%u gid=%u source=%d 来源=%s（%s）\n",
			seat.uid, seat.gid, seat.source,
			am_seat_circled(seat.source), am_seat_text(seat.source));
	else
		fprintf(stderr,
			"aik-automount: seat uid=- gid=- source=%d 来源=%s（%s）\n",
			seat.source, am_seat_circled(seat.source),
			am_seat_text(seat.source));
	return am_result(AM_EXIT_OK, "OK");
}

/* =========================================================================
 * clean 子命令（上机返工三版；模板单元的 ExecStop）：设备不在才清理
 *
 * 第二版的 ExecStop 还是 mount %i：弹出之后盘还留在机里时单元被停（关机、
 * 手工 systemctl stop），它会把盘重新挂上（返工单 D5b F）。现在换成本动词：
 *   设备不在 → 清理分支：还挂着的由本程序卸掉；systemd 已经卸掉的只收口
 *              目录与记录。两种都补审计（D6），逐条写 by=helper/systemd。
 *   设备还在 → 还挂着的不动，不挂也不卸；只有「记录在、挂载已不在」的
 *              陈旧记录收口；介质已取走的话清掉「已弹出」标记。
 * journal 分三种写：清理分支（本程序卸的）/ 清理分支（兜底：systemd 先卸
 * 的）/ 无事可做，一眼分得清（返工单 D6 I）。
 * 手册（systemd.service(5)，249）：ExecStop 的命令跑完之后才按 KillMode=
 * 杀剩下的进程，所以本动词会与主进程 watch 同时在——两边只在注册表锁内
 * 动记录，不会互相踩；本动词不在挂载点上持任何描述符，不挡自己的收口。
 * ========================================================================= */
int am_cmd_clean(const struct am_ctx *c, const char *dev)
{
	struct clean_ud u;
	struct am_fsinfo fs;
	struct am_eject_mark mk;
	char majmin[32];
	int lock_fd;

	am_result_reset();
	if (!(am_sys->getuid() == 0 && am_sys->geteuid() == 0)) {
		fprintf(stderr,
			"aik-automount: clean 子命令仅限 root（systemd 单元）使用\n");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	if (!am_devname_ok(dev)) {
		fprintf(stderr,
			"aik-automount: clean 参数须为设备名（^[a-z0-9]{1,32}$）：%s\n",
			dev ? dev : "(空)");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	am_chdir_root();
	lock_fd = am_lock_reg(c);
	if (lock_fd < 0) {
		fprintf(stderr, "aik-automount: 注册表目录/锁不可用（%s）：%s\n",
			c->reg_dir, strerror(errno));
		return am_result(AM_EXIT_ERROR, "E_REGISTRY");
	}
	memset(&u, 0, sizeof(u));
	u.c = c;
	u.dev = dev;

	if (am_dev_chain_check(c, dev, majmin, sizeof(majmin)) != 0) {
		/* ---- 设备不在：清理分支（systemd 已经（或将要）卸载挂载） ---- */
		u.gone = 1;
		am_rec_visit(c, clean_cb, &u);
		am_eject_mark_clear(c, dev);
		close(lock_fd);
		if (u.failed > 0) {
			fprintf(stderr,
				"aik-automount: %s 已移除但清理未完成（%d 条没收掉，见上面各行）\n",
				dev, u.failed);
			return am_result(AM_EXIT_ERROR, "E_CLEANUP_FAILED");
		}
		if (!u.any)
			fprintf(stderr,
				"aik-automount: 无事可做：设备 %s 不在位，也没有它的注册记录\n",
				dev);
		else if (u.cleaned > 0)
			fprintf(stderr,
				"aik-automount: 清理分支：设备 %s 已移除，%d 条注册记录已收口（挂载多由 systemd 先卸，本程序兜底清目录与记录；审计逐条已补）\n",
				dev, u.cleaned);
		return am_result(AM_EXIT_OK, "OK");
	}

	/* ---- 设备还在：不挂、不卸还挂着的 ---- */
	u.gone = 0;
	/* 介质已取走（udev 数据库里已没有文件系统）：「已弹出」标记作废 */
	if (am_eject_mark_read(c, dev, &mk) == 0 &&
	    (am_udev_probe(c, majmin, &fs) != 0 || fs.usage[0] == '\0' ||
	     strcmp(fs.usage, "filesystem") != 0)) {
		am_eject_mark_clear(c, dev);
		fprintf(stderr,
			"aik-automount: 设备 %s 还在，介质已取走：清掉「已弹出」标记\n",
			dev);
	}
	am_rec_visit(c, clean_cb, &u);
	close(lock_fd);
	if (u.failed > 0) {
		fprintf(stderr,
			"aik-automount: 设备 %s 还在，%d 条该收口的记录没收掉（见上面各行）\n",
			dev, u.failed);
		return am_result(AM_EXIT_ERROR, "E_CLEANUP_FAILED");
	}
	if (u.cleaned > 0)
		fprintf(stderr,
			"aik-automount: 清理分支：设备 %s 还在，%d 条挂载已不在的记录已收口（还挂着的没动，也不挂新的）\n",
			dev, u.cleaned);
	else if (u.live > 0)
		fprintf(stderr,
			"aik-automount: 无事可做：设备 %s 还在、挂载还在，不挂也不卸（%d 条）\n",
			dev, u.live);
	else
		fprintf(stderr,
			"aik-automount: 无事可做：设备 %s 还在，没有要清理的东西，也不挂\n",
			dev);
	return am_result(AM_EXIT_OK, "OK");
}

/* =========================================================================
 * watch 子命令（上机返工三版；模板单元的主进程）：每台设备一个看守
 *
 * systemd 249 只在设备单元第一次 active 时处理 SYSTEMD_WANTS（手册
 * systemd.device(7)），一直在位的设备换了介质，ExecStart 不会重跑。所以
 * 单元的主进程不退出，每一轮看一眼自己这台设备，做两件「等」：
 *   等席位（D5）：介质在位而没有席位 → 不挂；席位出现后的下一轮挂上。
 *   等换盘（D5b E）：弹出过的介质（注册表里的 <dev>.eject 标记）不再挂；
 *     介质取走过（udev 数据库里一度没有文件系统）或换了一张才再挂。
 * 只轮询 sysfs 与 udev 数据库（/run/udev/data），不用 libudev monitor：
 * 内核 uevent 按网络名字空间投递，单元的 PrivateNetwork 里收不到（这条
 * 也是单元敢保留 PrivateNetwork 的前提，见单元注释）。
 * 每次挂载尝试另起子进程、带超时（子进程里跑的就是 mount 子命令：加锁、
 * 挂、写记录、审计都在子进程里）；本进程不持着注册表锁睡觉、不在挂载点
 * 上留任何打开的东西——不挡弹出。
 * 启动时接上现场：注册表里已有本设备的在位挂载就接着看，不重挂、不报错、
 * 不清记录（崩溃后 Restart=on-failure 拉起来还是这样）。
 * 自己退出只有三种：设备没了且等了 gone_ms 还没人来停本单元（自己做一遍
 * 与 clean 相同的收口后退 0）；注册表不可用（退 1，systemd 过一会儿重启）；
 * （单测）跑满给定的轮数。
 * ========================================================================= */
#define AM_WATCH_BUSY_MS	1000u	/* 有待办：等席位、等换盘、退避、设备没了 */
#define AM_WATCH_IDLE_MS	1000u	/* 空闲：已挂上 / 已处理过 / 没有介质 */
#define AM_WATCH_GONE_MS	10000u	/* 设备没了之后等 systemd 来停多久 */
#define AM_WATCH_ATTEMPT_MS	30000u	/* 一次挂载尝试的上限 */
#define AM_WATCH_RETRY_MAX	5	/* 可重试的失败最多试几次 */
#define AM_WATCH_POLL_MS	50u	/* 等子进程时的步长 */

struct am_watch_ws {
	enum am_watch_state state;
	int logged;			/* 当前状态已写过 journal */
	int have_fsid, have_done;
	unsigned long long fsid;	/* 当前介质 */
	unsigned long long done_fsid;	/* 处理过的那张 */
	unsigned long long skip_fsid;	/* 已为它写过「等席位」审计 */
	unsigned gone_ms;		/* 设备没了多久 */
	unsigned retry_wait;		/* 退避还剩多少毫秒 */
	int retries;
	int exit_code;
	char code[AM_CODE_MAX];		/* 退出时回给调用方的码 */
	char code_done[AM_CODE_MAX];	/* 处理那张介质时得到的码 */
};

#if defined(__GNUC__)
static void w_log(const char *fmt, ...)
	__attribute__((format(printf, 1, 2)));
#endif
static void w_log(const char *fmt, ...)
{
	va_list ap;

	fprintf(stderr, "aik-automount: [watch] ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}

/* 状态变了才写 journal（空闲时不刷屏） */
#if defined(__GNUC__)
static void w_state(struct am_watch_ws *ws, enum am_watch_state st,
		    const char *fmt, ...)
	__attribute__((format(printf, 3, 4)));
#endif
static void w_state(struct am_watch_ws *ws, enum am_watch_state st,
		    const char *fmt, ...)
{
	va_list ap;

	if (ws->logged && ws->state == st)
		return;
	ws->state = st;
	ws->logged = 1;
	fprintf(stderr, "aik-automount: [watch] ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}

/* 注册表里本设备的记录（一台设备至多一条；多出来的只认第一条） */
struct recdev_ud {
	const char *dev;
	struct am_rec rec;
	int found;
};

static int recdev_cb(const struct am_rec *rec, const char *file, void *ud)
{
	struct recdev_ud *u = ud;

	(void)file;
	if (!u->found && strcmp(rec->dev, u->dev) == 0) {
		u->rec = *rec;
		u->found = 1;
		return 1;
	}
	return 0;
}

static int am_rec_find_dev(const struct am_ctx *c, const char *dev,
			   struct am_rec *out)
{
	struct recdev_ud u;

	memset(&u, 0, sizeof(u));
	u.dev = dev;
	am_rec_visit(c, recdev_cb, &u);
	if (!u.found)
		return -1;
	*out = u.rec;
	return 0;
}

/* 一次挂载尝试。生产另起子进程（超时杀掉，本进程不受挂死牵连）；
 * AM_WATCH_INLINE（单测）在进程内做。回填 st 的 last_code/last_exit；
 * 0=拿到了结果 / -1=超时（子进程已被杀）。 */
static int watch_attempt(const struct am_ctx *c, const char *dev,
			 const struct am_watch_opts *o,
			 struct am_watch_stat *st)
{
	char code[AM_CODE_MAX] = "E_INTERNAL";
	int ex = AM_EXIT_ERROR;

	st->attempts++;
	if (o->flags & AM_WATCH_INLINE) {
		ex = am_cmd_mount(c, dev);
		snprintf(code, sizeof(code), "%s", am_result_get());
	} else {
		int pfd[2];
		pid_t pid;
		long long deadline;
		int status = 0, done = 0;
		ssize_t got;

		if (pipe(pfd) != 0)
			return -1;
		pid = fork();
		if (pid < 0) {
			close(pfd[0]);
			close(pfd[1]);
			return -1;
		}
		if (pid == 0) {
			/* 子进程：完整的 mount 流程。只把结果码写回管道；
			 * _exit 不冲 stdio 缓冲，码走管道、不混进日志。 */
			const char *cd;
			size_t len;

			close(pfd[0]);
			ex = am_cmd_mount(c, dev);
			cd = am_result_get();
			len = strlen(cd);
			if (write(pfd[1], cd, len) < 0)
				(void)0;	/* 写不回去不要紧：还有退出码 */
			close(pfd[1]);
			_exit(ex & 0xff);
		}
		close(pfd[1]);
		deadline = am_now_ms() + (long long)o->attempt_ms;
		while (!done) {
			pid_t w = waitpid(pid, &status, WNOHANG);

			if (w == pid) {
				done = 1;
				break;
			}
			if (w < 0 && errno != EINTR)
				break;
			if (am_now_ms() >= deadline)
				break;
			libc_sleep_ms(AM_WATCH_POLL_MS);
		}
		if (!done) {
			kill(pid, SIGKILL);
			while (waitpid(pid, &status, 0) < 0 && errno == EINTR)
				;
			close(pfd[0]);
			st->timeouts++;
			return -1;
		}
		got = read(pfd[0], code, sizeof(code) - 1);
		if (got <= 0)
			code[0] = '\0';
		else
			code[got] = '\0';
		close(pfd[0]);
		if (WIFEXITED(status)) {
			ex = WEXITSTATUS(status);
			/* 码与退出码必须对得上（码是契约）；对不上按内部错误 */
			if (code[0] == '\0' || am_result_exit_code(code) != ex)
				snprintf(code, sizeof(code), "E_INTERNAL");
		} else {
			ex = AM_EXIT_ERROR;	/* 被信号打死：按可重试的失败 */
			snprintf(code, sizeof(code), "E_INTERNAL");
		}
	}
	snprintf(st->last_code, sizeof(st->last_code), "%s", code);
	st->last_exit = ex;
	return 0;
}

/* 一次尝试之后怎么走：成功与拒绝类（退 0/2/5）这张介质到此为止；内部错误
 * 类（退 1）与超时退避重试，到上限放弃。退避基数 = busy_ms（生产 1 秒起步
 * 指数退到 8 秒；单测把 busy_ms 调小即可快速走完）。 */
static void watch_after(struct am_watch_ws *ws, unsigned long long fsid,
			int timed_out, const struct am_watch_stat *st,
			const struct am_watch_opts *o)
{
	const char *code = timed_out ? "E_MOUNT_FAILED" : st->last_code;
	int ex = timed_out ? AM_EXIT_ERROR : st->last_exit;

	snprintf(ws->code_done, sizeof(ws->code_done), "%s", code);
	if (ex == AM_EXIT_OK) {
		ws->have_done = 1;
		ws->done_fsid = fsid;
		w_state(ws, AM_W_MOUNTED, "挂上了（下一轮起接着看）");
		return;
	}
	if (ex != AM_EXIT_ERROR) {
		ws->have_done = 1;
		ws->done_fsid = fsid;
		w_state(ws, AM_W_DONE, "挂载尝试 %s：这张介质到此为止", code);
		return;
	}
	ws->retries++;
	if (ws->retries >= AM_WATCH_RETRY_MAX) {
		ws->have_done = 1;
		ws->done_fsid = fsid;
		w_log("挂载尝试 %s：已试 %d 次，放弃这张介质（换盘或重启本单元才再试）",
		      code, ws->retries);
		return;
	}
	ws->retry_wait = o->busy_ms << (ws->retries - 1);
	w_state(ws, AM_W_RETRY, "挂载尝试 %s：%u 毫秒后重试（第 %d/%d 次）",
		code, ws->retry_wait, ws->retries, AM_WATCH_RETRY_MAX);
}

static int watch_tick(const struct am_ctx *c, const char *dev,
		      struct am_watch_ws *ws, const struct am_watch_opts *o,
		      struct am_watch_stat *st)
{
	struct am_fsinfo fs;
	struct am_rec rec;
	struct am_conf conf;
	struct am_seat seat;
	struct am_eject_mark mk;
	struct am_mph h;
	char majmin[32], mpath[4096], aargs[320];
	unsigned long long fsid;
	int has_fs, lock_fd, rc, pruned, timed_out;

	/* 1) 设备在不在 */
	if (am_dev_chain_check(c, dev, majmin, sizeof(majmin)) != 0) {
		if (ws->gone_ms < o->gone_ms) {
			w_state(ws, AM_W_GONE,
				"设备 %s 不在了：等 systemd 来停本单元（ExecStop=clean 兜底清理）",
				dev);
			return 0;
		}
		lock_fd = am_lock_reg(c);
		if (lock_fd < 0) {
			fprintf(stderr,
				"aik-automount: [watch] 注册表目录/锁不可用（%s）：%s\n",
				c->reg_dir, strerror(errno));
			ws->exit_code = AM_EXIT_ERROR;
			snprintf(ws->code, sizeof(ws->code), "E_REGISTRY");
			return -1;
		}
		rc = am_cleanup_device(c, dev);
		am_eject_mark_clear(c, dev);
		close(lock_fd);
		if (rc < 0) {
			w_log("设备 %s 已移除：等了 %u 秒没人来停单元，自行收口未完成（见上面各行）",
			      dev, o->gone_ms / 1000);
			ws->exit_code = AM_EXIT_ERROR;
			snprintf(ws->code, sizeof(ws->code), "E_CLEANUP_FAILED");
			return -1;
		}
		w_log("设备 %s 已移除：等了 %u 秒没人来停单元，watch 自行收口（%s）后退出",
		      dev, o->gone_ms / 1000,
		      rc == 0 ? "清理分支：目录、记录已清，审计已补"
			      : "无注册记录，无事可做");
		st->exit_reason = 1;
		ws->exit_code = AM_EXIT_OK;
		snprintf(ws->code, sizeof(ws->code), "OK");
		return 1;
	}

	/* 2) 介质上的文件系统（只看 udev 数据库） */
	has_fs = (am_udev_probe(c, majmin, &fs) == 0 && fs.usage[0] != '\0' &&
		  strcmp(fs.usage, "filesystem") == 0);
	if (!has_fs) {
		lock_fd = am_lock_reg(c);
		if (lock_fd >= 0) {
			if (am_eject_mark_read(c, dev, &mk) == 0) {
				am_eject_mark_clear(c, dev);
				w_log("%s 上的介质已取走：清掉「已弹出」标记",
				      dev);
			}
			close(lock_fd);
		}
		ws->have_done = 0;
		ws->retries = 0;
		ws->retry_wait = 0;
		ws->have_fsid = 0;
		w_state(ws, AM_W_EMPTY,
			"设备 %s 上没有文件系统（空光驱、介质取走或非数据分区）：等介质",
			dev);
		return 0;
	}
	fsid = am_fs_id(&fs, am_dev_size(c, dev));
	ws->fsid = fsid;
	ws->have_fsid = 1;

	lock_fd = am_lock_reg(c);
	if (lock_fd < 0) {
		fprintf(stderr,
			"aik-automount: [watch] 注册表目录/锁不可用（%s）：%s\n",
			c->reg_dir, strerror(errno));
		ws->exit_code = AM_EXIT_ERROR;
		snprintf(ws->code, sizeof(ws->code), "E_REGISTRY");
		return -1;
	}

	/* 3) 已有本设备的记录 */
	if (am_rec_find_dev(c, dev, &rec) == 0) {
		if (am_path(mpath, sizeof(mpath), c->media_dir, rec.name) != 0) {
			w_state(ws, AM_W_DONE,
				"%s 有注册记录（%s）但路径无解，不动它",
				dev, rec.name);
			close(lock_fd);
			return 0;
		}
		rc = am_mp_verify_mounted(c, mpath, rec.majmin);
		if (rc == 0) {
			/* 接上现场：挂着就接着看，不重挂、不动记录 */
			w_state(ws, AM_W_MOUNTED, "接着看：%s 挂在 %s（属主 uid=%u）",
				dev, mpath, rec.uid);
			ws->have_done = 0;
			ws->retries = 0;
			ws->retry_wait = 0;
			close(lock_fd);
			return 0;
		}
		if (rc == 1) {
			/* 挂载已不在（systemd 或别人卸的）：收口——注销即发审计；
			 * 介质没换就记成「已弹出」，不再挂（watch 自己认） */
			pruned = 0;
			if (am_mp_open(&h, c, rec.name) == 0) {
				pruned = am_stale_prune(&h, c, &rec, "external",
							0, rec.fsid == fsid ?
							AM_FORGET_MARK_EJECT :
							AM_FORGET_MARK_NONE);
				am_mp_close(&h);
			} else if (errno == ENOENT) {
				am_rec_forget(c, 0, &rec, mpath, "external",
					      "dir=absent",
					      rec.fsid == fsid ?
					      AM_FORGET_MARK_EJECT :
					      AM_FORGET_MARK_NONE);
				pruned = 1;
			}
			if (pruned)
				w_log("%s 的挂载已不在（%s）：收口注册记录与目录，审计已补",
				      dev, mpath);
			else
				w_log("%s 的挂载已不在（%s），但目录或记录没收掉：见上面各行，下一轮再看",
				      dev, mpath);
			close(lock_fd);
			return 0;
		}
		/* 核对不了（挂载表读不到，或叠着别的设备）：不动 */
		w_state(ws, AM_W_MOUNTED,
			"接着看：%s 有记录（%s），但挂载核对不了，不动它",
			dev, mpath);
		close(lock_fd);
		return 0;
	}

	/* 4) 「已弹出」标记：同一张介质不再挂；换了就清标记 */
	if (am_eject_mark_read(c, dev, &mk) == 0) {
		if (mk.fsid == fsid) {
			w_state(ws, AM_W_EJECTED,
				"%s 上的这张介质已弹出，不再挂；等取走或换一张",
				dev);
			close(lock_fd);
			return 0;
		}
		am_eject_mark_clear(c, dev);
		w_log("%s 上换了介质：清掉「已弹出」标记", dev);
	}

	/* 5) 这张介质处理过了 / 退避中 / 总闸关着 */
	if (ws->have_done && ws->done_fsid == fsid) {
		w_state(ws, AM_W_DONE, "%s 上的这张介质已处理过（%s），不再重试",
			dev, ws->code_done);
		close(lock_fd);
		return 0;
	}
	if (ws->retry_wait > 0) {
		w_state(ws, AM_W_RETRY, "%s：上一回挂载失败（%s），退避中",
			dev, ws->code_done);
		close(lock_fd);
		return 0;
	}
	memset(&conf, 0, sizeof(conf));
	if (am_conf_load(c->conf_path, &conf) != 0) {
		conf.seat_uid = 0;	/* 坏值：交给 mount 子命令去点名、记审计 */
	} else if (!conf.enabled) {
		snprintf(ws->code_done, sizeof(ws->code_done), "enabled=0");
		ws->have_done = 1;
		ws->done_fsid = fsid;
		w_state(ws, AM_W_DONE,
			"enabled=0：不自动挂载 %s（改了配置要换盘或重启本单元才生效）",
			dev);
		close(lock_fd);
		return 0;
	}
	if (am_seat_resolve(c, &conf, &seat) != 0) {
		/* 等席位（D5）：不挂；席位出现后的下一轮走 6) */
		w_state(ws, AM_W_WAIT_SEAT,
			"等席位：%s（%s）介质在位，尚无席位（来源 %d），不挂",
			dev, fs.type, seat.source);
		if (ws->skip_fsid != fsid) {
			snprintf(aargs, sizeof(aargs),
				 "mount dev=%.32s majmin=%.32s fs=%.32s reason=no-seat seat-source=%d",
				 dev, majmin, fs.type, seat.source);
			am_audit_emit(c, 0, aargs, "skip", "auto");
			ws->skip_fsid = fsid;
		}
		close(lock_fd);
		return 0;
	}
	close(lock_fd);		/* 尝试期间不持锁：子进程自己加锁 */

	/* 6) 试挂 */
	w_log("试挂 %s（%s，席位 uid=%u）", dev, fs.type, seat.uid);
	timed_out = watch_attempt(c, dev, o, st) != 0;
	if (timed_out) {
		snprintf(aargs, sizeof(aargs),
			 "mount dev=%.32s majmin=%.32s fs=%.32s reason=attempt-timeout",
			 dev, majmin, fs.type);
		am_audit_emit(c, 0, aargs, "fail", "auto");
	}
	watch_after(ws, fsid, timed_out, st, o);
	return 0;
}

/* =========================================================================
 * 开机收口：上一轮关机时盘还挂着，clean 按约定「不挂也不卸」、systemd 只
 * 卸挂载不删目录、注册表在内存盘上随断电消失——挂载点目录从此没人认领
 * （本程序每条删目录的路都以注册记录为门票），同名盘的名字逐轮 -(2)、
 * -(3) 往上漂。watch 启动时（接上现场那一步，每个看守进程一次，不进轮询）
 * 扫一遍 /media 深度 1，六条全中才收口：
 *   带所有权标记（AM_MOUNT_MARKER）、除标记外为空、root 属主、不在挂载
 *   表里、注册表无同名记录、名字合本产品的命名规则；
 * 有一条不中就不碰，journal 一行说明为什么（不含目录里的内容）。只认带
 * 标记的目录——第三版之前留下的无标记残留留给人工清理。收口的目录没有
 * 注册记录，不触发 remove 审计的约定：不发审计行，只写 journal。
 * 全程持注册表锁：mount 流程在锁内 mkdir→放标记→mount(2)，锁把
 * 「标记已放、还没挂上」的窗口挡住，扫的不会是正在建的挂载点。
 * ========================================================================= */
/* 本产品给挂载点起的名字形态（am_name_resolve 的输出）：净化名本体，
 * 或「本体-(2..99)」（冲突后缀；本体本身允许含 "-("，认最后一个后缀）。 */
static int mp_sweep_name_ours(const char *name)
{
	const char *suf = NULL, *p = name;
	size_t body, k;
	int n;

	if (!am_name_ok(name))
		return 0;
	while ((p = strstr(p, "-(")) != NULL) {
		suf = p;
		p += 2;
	}
	if (!suf)
		return 1;			/* 净化名本体（含 udisk-xxxx） */
	body = (size_t)(suf - name);
	if (body == 0 || name[body + 2] == '\0' || name[body + 2] == '0')
		return 0;
	n = 0;
	k = body + 2;
	while (name[k] >= '0' && name[k] <= '9') {
		n = n * 10 + (name[k] - '0');
		if (n > 99)
			return 0;
		k++;
	}
	if (n < 2 || name[k] != ')' || name[k + 1] != '\0')
		return 0;
	return 1;
}

/* 空判据的回调：见到标记以外的名字就把 foreign 置 1 并提前停 */
static int mp_sweep_empty_cb(const char *name, void *ud)
{
	if (strcmp(name, AM_MOUNT_MARKER) != 0) {
		*(int *)ud = 1;
		return 1;
	}
	return 0;
}

/* 六条判据逐条评；why 回填第一条不中的（journal 用），全中回 NULL */
static void mp_sweep_check(const struct am_ctx *c, const char *name,
			   const char **why)
{
	char mpath[4200], mkp[4220];
	struct stat st;
	struct am_rec sink;

	*why = NULL;
	if (!mp_sweep_name_ours(name)) {
		*why = "名字不合本产品的挂载点命名规则";
		return;
	}
	if (am_path(mpath, sizeof(mpath), c->media_dir, name) != 0) {
		*why = "路径无解";
		return;
	}
	if (am_sys->lstat(mpath, &st) != 0 || !S_ISDIR(st.st_mode)) {
		*why = "不是普通目录";
		return;
	}
	if (st.st_uid != 0) {
		*why = "属主不是 root";
		return;
	}
	if (am_path(mkp, sizeof(mkp), mpath, AM_MOUNT_MARKER) != 0 ||
	    am_sys->lstat(mkp, &st) != 0 || !S_ISREG(st.st_mode)) {
		*why = "没有本产品的所有权标记";
		return;
	}
	{
		int foreign = 0;

		if (am_list_dir(mpath, mp_sweep_empty_cb, &foreign) != 0) {
			*why = "目录列不出来";
			return;
		}
		if (foreign) {
			*why = "目录里有别的东西（非空）";
			return;
		}
	}
	{
		struct am_mi_entry hit;

		if (am_mi_find(c, "", mpath, &hit) != 0) {
			*why = "还挂在挂载表里（或挂载表读不到）";
			return;
		}
	}
	if (am_rec_read(c, name, &sink) == 0) {
		*why = "注册表里还有它的记录";
		return;
	}
}

struct mp_sweep_ud {
	const struct am_ctx *c;
	int cleaned;
};

static int mp_sweep_entry(const char *name, void *ud)
{
	struct mp_sweep_ud *u = ud;
	char mpath[4200], mkp[4220];
	struct stat st0, st;
	const char *why;

	mp_sweep_check(u->c, name, &why);
	if (why) {
		w_log("开机收口：%s 不碰（%s）", name, why);
		return 0;
	}
	if (am_path(mpath, sizeof(mpath), u->c->media_dir, name) == 0 &&
	    am_path(mkp, sizeof(mkp), mpath, AM_MOUNT_MARKER) == 0) {
		/* 摘标记前记下目录身份：删失败要把标记补回去——否则这个目录
		 * 下次开机的收口就不认它，成了永久残留。补回前重新对账（还是
		 * 目录、inode 未变）才补；目录已不在（ENOENT）自然无可补。 */
		if (am_sys->lstat(mpath, &st0) != 0)
			return 0;
		am_sys->unlink(mkp);	/* 标记不在了照样删目录 */
		if (am_sys->rmdir(mpath) == 0) {
			u->cleaned++;
			w_log("开机收口：清掉残留挂载点目录 %s", name);
			return 0;
		}
		if (errno != ENOENT) {
			int e = errno;
			int back;

			if (am_sys->lstat(mpath, &st) == 0 && S_ISDIR(st.st_mode) &&
			    st.st_ino == st0.st_ino && st.st_dev == st0.st_dev)
				back = am_create_file(mkp, 0644);
			else
				back = 1;
			w_log("开机收口：%s 收口失败（%s）%s", name,
			      strerror(e),
			      back == 0 ? "，标记已补回，下个开机周期再试"
					: "，标记也没补回（请人工补一个空的 .aik-mount）");
		}
		return 0;
	}
	return 0;
}

static void am_media_sweep_boot(const struct am_ctx *c)
{
	struct mp_sweep_ud u;
	int lock_fd;

	lock_fd = am_lock_reg(c);
	if (lock_fd < 0) {
		fprintf(stderr,
			"aik-automount: [watch] 开机收口跳过：注册表不可用（%s）\n",
			c->reg_dir);
		return;
	}
	memset(&u, 0, sizeof(u));
	u.c = c;
	if (am_list_dir(c->media_dir, mp_sweep_entry, &u) != 0)
		fprintf(stderr,
			"aik-automount: [watch] 开机收口：%s 列不出来（%s），跳过\n",
			c->media_dir, strerror(errno));
	close(lock_fd);
}

int am_watch_run(const struct am_ctx *c, const char *dev,
		 const struct am_watch_opts *opts,
		 struct am_watch_stat *stat)
{
	struct am_watch_opts o;
	struct am_watch_stat sink;
	struct am_watch_ws ws;
	unsigned ms;
	int rc = 0;

	/* 接上现场（三版）：挂载与记录的现场由第一轮 watch_tick 接；这里是
	 * 开机收口——上一轮关机留下的目录，趁注册表/挂载表还没动先扫一遍。 */
	am_media_sweep_boot(c);

	if (opts)
		o = *opts;
	else
		memset(&o, 0, sizeof(o));
	if (!o.busy_ms)
		o.busy_ms = AM_WATCH_BUSY_MS;
	if (!o.idle_ms)
		o.idle_ms = AM_WATCH_IDLE_MS;
	if (!o.gone_ms)
		o.gone_ms = AM_WATCH_GONE_MS;
	if (!o.attempt_ms)
		o.attempt_ms = AM_WATCH_ATTEMPT_MS;
	if (!stat)
		stat = &sink;
	memset(stat, 0, sizeof(*stat));
	memset(&ws, 0, sizeof(ws));
	snprintf(ws.code, sizeof(ws.code), "OK");
	snprintf(ws.code_done, sizeof(ws.code_done), "-");
	do {
		rc = watch_tick(c, dev, &ws, &o, stat);
		stat->ticks++;
		stat->last_state = ws.state;
		if (rc != 0)
			break;
		if (o.max_ticks > 0 &&
		    stat->ticks >= (unsigned)o.max_ticks)
			break;
		ms = (ws.state == AM_W_MOUNTED || ws.state == AM_W_DONE ||
		      ws.state == AM_W_EMPTY || ws.state == AM_W_EJECTED)
			     ? o.idle_ms : o.busy_ms;
		am_sleep_ms(ms);
		if (ws.state == AM_W_GONE)
			ws.gone_ms += ms;
		if (ws.retry_wait > ms)
			ws.retry_wait -= ms;
		else
			ws.retry_wait = 0;
	} while (1);
	if (rc != 0)
		return am_result(ws.exit_code, ws.code);
	return am_result(AM_EXIT_OK, "OK");
}

int am_cmd_watch(const struct am_ctx *c, const char *dev)
{
	am_result_reset();
	if (!(am_sys->getuid() == 0 && am_sys->geteuid() == 0)) {
		fprintf(stderr,
			"aik-automount: watch 子命令仅限 root（systemd 单元）使用\n");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	if (!am_devname_ok(dev)) {
		fprintf(stderr,
			"aik-automount: watch 参数须为设备名（^[a-z0-9]{1,32}$）：%s\n",
			dev ? dev : "(空)");
		return am_result(AM_EXIT_USAGE, "E_USAGE");
	}
	am_chdir_root();
	return am_watch_run(c, dev, NULL, NULL);
}

/* =========================================================================
 * --selftest（纯函数自检；出厂可用；与单测同源断言）
 * ========================================================================= */
static int st_fail;
#define ST_CHECK(name_, cond_)						\
	do {								\
		if (cond_)						\
			printf("selftest: %-44s PASS\n", name_);	\
		else {							\
			printf("selftest: %-44s FAIL\n", name_);	\
			st_fail++;					\
		}							\
	} while (0)

int am_selftest_run(void)
{
	char n[AM_NAME_MAX];
	struct am_fsinfo fs;
	struct am_conf cf;
	struct am_mi_entry mi;
	char opts[256];
	unsigned long fl = 0;

	/* --- label 净化（§5.1 第 1 条） --- */
	am_label_sanitize(n, "我的U盘");
	ST_CHECK("sanitize cjk kept", strcmp(n, "我的U盘") == 0);
	am_label_sanitize(n, "a\nb/c\\d e");
	ST_CHECK("sanitize ctrl->underscore", strcmp(n, "a_b_c_d_e") == 0);
	am_label_sanitize(n, "../etc");
	ST_CHECK("sanitize dotdot stripped", strcmp(n, "/etc") != 0 &&
		 n[0] != '.');
	am_label_sanitize(n, "x");
	ST_CHECK("sanitize plain kept", strcmp(n, "x") == 0);
	{
		char longlabel[200];

		memset(longlabel, 'a', sizeof(longlabel) - 1);
		longlabel[sizeof(longlabel) - 1] = '\0';
		am_label_sanitize(n, longlabel);
		ST_CHECK("sanitize 48-byte cap", strlen(n) <= AM_LABEL_BYTES);
	}
	am_label_sanitize(n, "   ");
	ST_CHECK("sanitize all-space -> udisk", strcmp(n, "udisk") == 0);
	am_label_sanitize(n, "//__");
	ST_CHECK("sanitize pure-symbol -> udisk", strcmp(n, "udisk") == 0);
	am_label_sanitize(n, "ab\x80\x80""cd");
	ST_CHECK("sanitize bad utf8 -> '_'", strcmp(n, "ab__cd") == 0);
	am_label_sanitize(n, ".hidden");
	ST_CHECK("sanitize leading dot stripped", n[0] != '.');
	{
		char big[300];

		memset(big, 0xE4, sizeof(big) - 1);
		big[sizeof(big) - 1] = '\0';
		ST_CHECK("utf8 invalid long seq", am_utf8_check(big, 200) != 0);
	}
	ST_CHECK("utf8 valid cjk", am_utf8_check("中", 3) == 0);

	/* --- fstype 裁定与选项表（§5.1 第 3 条） --- */
	memset(&fs, 0, sizeof(fs));
	snprintf(fs.type, sizeof(fs.type), "crypto_LUKS");
	ST_CHECK("classify LUKS deny", am_fs_classify(&fs) == AM_FS_DENY_ENCRYPT);
	snprintf(fs.type, sizeof(fs.type), "swap");
	ST_CHECK("classify swap skip", am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.type, sizeof(fs.type), "LVM2_member");
	ST_CHECK("classify LVM skip", am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.type, sizeof(fs.type), "linux_raid_member");
	ST_CHECK("classify raid skip", am_fs_classify(&fs) == AM_FS_SKIP);
	snprintf(fs.usage, sizeof(fs.usage), "filesystem");
	snprintf(fs.type, sizeof(fs.type), "exfat");
	ST_CHECK("classify exfat deny", am_fs_classify(&fs) == AM_FS_DENY_UNSUPPORTED);
	snprintf(fs.type, sizeof(fs.type), "ntfs");
	ST_CHECK("classify ntfs deny", am_fs_classify(&fs) == AM_FS_DENY_UNSUPPORTED);
	snprintf(fs.type, sizeof(fs.type), "vfat");
	ST_CHECK("classify vfat mount", am_fs_classify(&fs) == AM_FS_MOUNT);
	memset(&cf, 0, sizeof(cf));
	cf.enabled = 1;
	cf.noexec = 1;
	cf.ro = 0;
	/* 标准选项只经 flags 传，选项串里只有文件系统自己的选项（上机返工
	 * 二版 D2）：内核 6.18 的 vfat 见到选项串里的 nosuid 就回 EINVAL，
	 * 6.8 的构建机却容忍——所以这里既查该有的，也反查不该有的。 */
	snprintf(fs.type, sizeof(fs.type), "vfat");
	ST_CHECK("options vfat fs-only data + flags",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 strcmp(opts, "uid=1000,gid=1000,umask=077,utf8,shortname=mixed") == 0 &&
		 fl == (MS_NOSUID | MS_NODEV | MS_NOEXEC));
	ST_CHECK("options vfat data has no standard opt",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 !am_opts_have_standard(opts));
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	ST_CHECK("options iso fs-only data + ro flag",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 strcmp(opts, "uid=1000,gid=1000,iocharset=utf8") == 0 &&
		 fl == (MS_NOSUID | MS_NODEV | MS_NOEXEC | MS_RDONLY));
	ST_CHECK("options iso data has no standard opt",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 !am_opts_have_standard(opts));
	snprintf(fs.type, sizeof(fs.type), "ext4");
	ST_CHECK("options ext no data + flags",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 opts[0] == '\0' &&
		 fl == (MS_NOSUID | MS_NODEV | MS_NOEXEC));
	cf.noexec = 0;
	cf.ro = 1;
	snprintf(fs.type, sizeof(fs.type), "ext4");
	ST_CHECK("options conf ro=1 noexec=0 (ext) flags only",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 opts[0] == '\0' && fl == (MS_NOSUID | MS_NODEV | MS_RDONLY));
	snprintf(fs.type, sizeof(fs.type), "vfat");
	ST_CHECK("options conf ro=1 noexec=0 (vfat) fs-only data",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 strcmp(opts, "uid=1000,gid=1000,umask=077,utf8,shortname=mixed") == 0 &&
		 fl == (MS_NOSUID | MS_NODEV | MS_RDONLY) &&
		 !am_opts_have_standard(opts));
	snprintf(fs.type, sizeof(fs.type), "iso9660");
	ST_CHECK("options conf ro=1 noexec=0 (iso) fs-only data",
		 am_fs_options(&cf, &fs, 1000, 1000, opts, sizeof(opts), &fl) == 0 &&
		 strcmp(opts, "uid=1000,gid=1000,iocharset=utf8") == 0 &&
		 fl == (MS_NOSUID | MS_NODEV | MS_RDONLY) &&
		 !am_opts_have_standard(opts));
	cf.ro = 0;
	cf.noexec = 1;
	/* 反查用的检查器自己要对：第一版的写法（标准项写在选项串开头）必须
	 * 被它认出来；字符串在这里拼，源码里就不出现那种字面量（接线检查
	 * 反过来盯着源码里不许有） */
	{
		char old[128];

		snprintf(old, sizeof(old), "%s,%s,%s,%s", "nosuid", "nodev",
			 "noexec", "uid=1000");
		ST_CHECK("options checker catches old data form",
			 am_opts_have_standard(old) &&
			 am_opts_have_standard("uid=1,ro") &&
			 am_opts_have_standard("ro=1,uid=1") &&
			 am_opts_have_standard("uid=1,nodev") &&
			 !am_opts_have_standard("uid=1000,gid=942,iocharset=utf8") &&
			 !am_opts_have_standard("umask=077,utf8,shortname=mixed") &&
			 !am_opts_have_standard("") &&
			 !am_opts_have_standard(NULL));
	}

	/* --- 设备名白名单（§5.1 第 4 条前端） --- */
	ST_CHECK("devname ok sda1", am_devname_ok("sda1") == 1);
	ST_CHECK("devname reject dotdot", am_devname_ok("..") == 0);
	ST_CHECK("devname reject abs path", am_devname_ok("/dev/sda") == 0);
	ST_CHECK("devname reject upper", am_devname_ok("SDA") == 0);
	ST_CHECK("devname reject long", am_devname_ok("ababababababababababababababababab") == 0);
	ST_CHECK("name ok plain", am_name_ok("UDisk") == 1);
	ST_CHECK("name reject slash", am_name_ok("a/b") == 0);
	ST_CHECK("name reject dot", am_name_ok(".hidden") == 0);
	ST_CHECK("name reject dotdot", am_name_ok("..") == 0);

	/* --- 席位进程识别（x1r2 R4 → 三版：按 exe 完整路径，不看 argv[0]） --- */
	ST_CHECK("seat exe other name no match",
		 am_exe_is_desktop("/usr/bin/aik-desktop-graphics-helper") == 0 &&
		 am_exe_is_desktop("/home/u/.local/bin/evil") == 0 &&
		 am_exe_is_desktop(NULL) == 0);

	/* --- 结果码表（x1r2 语言口径）：码是给调用方的契约，出厂件自查 --- */
	{
		int n = 0, bad = 0;

#define X(nm, ex, desc)                            \
		do {                                   \
			const char *c_ = #nm;              \
			size_t k_;                         \
			if (am_result_exit_code(c_) != (ex))  \
				bad++;                         \
			if (strlen(c_) >= AM_CODE_MAX)     \
				bad++;                         \
			for (k_ = 0; c_[k_]; k_++)         \
				if (!(c_[k_] == '_' ||         \
					  (c_[k_] >= 'A' && c_[k_] <= 'Z') || \
					  (c_[k_] >= '0' && c_[k_] <= '9'))) \
					bad++;                     \
			if (strncmp(c_, "E_", 2) != 0 && strcmp(c_, "OK") != 0) \
				bad++;                         \
			n++;                               \
		} while (0);
		AM_RESULT_CODES_EJECT(X)
		AM_RESULT_CODES_MOUNT_ONLY(X)
#undef X
		ST_CHECK("result codes well-formed", bad == 0);
		ST_CHECK("result code table loaded", n >= 20);
		ST_CHECK("unknown result code rejected",
			 am_result_exit_code("E_NO_SUCH_CODE") == -1 &&
			 am_result_exit_code("") == -1 &&
			 am_result_exit_code(NULL) == -1);
	}

	/* --- mountinfo 解析（§5.1 第 5 条 fixture） --- */
	ST_CHECK("mi parse line",
		 am_mi_parse_line("36 35 98:0 /mnt1 /media/UDisk rw,noatime "
				  "master:1 - ext3 /dev/root rw,errors=continue",
				  &mi) == 0 &&
		 strcmp(mi.majmin, "98:0") == 0 &&
		 strcmp(mi.target, "/media/UDisk") == 0 && mi.ro == 0);
	ST_CHECK("mi parse ro + escape",
		 am_mi_parse_line("40 36 8:49 / /media/USB\\040盘 ro,master:1 "
				  "- vfat /dev/sdb1 rw", &mi) == 0 &&
		 mi.ro == 1 && strcmp(mi.target, "/media/USB 盘") == 0);
	ST_CHECK("mi reject garbage",
		 am_mi_parse_line("not a mountinfo line", &mi) != 0);

	/* --- 注册表读写（§5.1 第 7 条；临时目录） --- */
	{
		char tpl[] = "/tmp/am-selftest-XXXXXX";
		static char mntbuf[4096];
		char *tmp = mkdtemp(tpl);
		struct am_ctx tc;
		struct am_rec w, r;
		char sub[512];

		if (tmp) {
			memset(&tc, 0, sizeof(tc));
			tc.media_dir = tmp;
			snprintf(sub, sizeof(sub), "%s/reg", tmp);
			mkdir(sub, 0755);
			tc.reg_dir = sub;
			tc.conf_path = "/nonexistent-am-selftest";
			tc.udev_data_dir = sub;
			tc.sys_block = sub;
			tc.dev_dir = sub;
			snprintf(mntbuf, sizeof(mntbuf), "%s/mntinfo", sub);
			tc.mntinfo = mntbuf;
			tc.audit_ledger = AM_AUDIT_LEDGER;
			memset(&w, 0, sizeof(w));
			snprintf(w.name, sizeof(w.name), "UDisk");
			snprintf(w.dev, sizeof(w.dev), "sdb1");
			snprintf(w.majmin, sizeof(w.majmin), "8:49");
			w.uid = 1000;
			w.gid = 1000;
			snprintf(w.fstype, sizeof(w.fstype), "vfat");
			w.seat = 1;
			ST_CHECK("rec write+read roundtrip",
				 am_rec_write(&tc, &w) == 0 &&
				 am_rec_read(&tc, "UDisk", &r) == 0 &&
				 strcmp(r.dev, "sdb1") == 0 && r.uid == 1000 &&
				 r.seat == 1);
			ST_CHECK("rec missing read fails",
				 am_rec_read(&tc, "NoSuch", &r) != 0);
			am_rec_delete(&tc, "UDisk");
			ST_CHECK("rec delete", am_rec_read(&tc, "UDisk", &r) != 0);
			{
				char delp[4096];

				snprintf(delp, sizeof(delp), "%s/reg", tmp);
				rmdir(delp);
				rmdir(tmp);
			}
		} else {
			ST_CHECK("rec selftest tmpdir", 0);
		}
	}

	/* --- conf 解析（上机返工二版 D1/D3）：夹具照出厂配置的写法，放在临时
	 *     目录里——不读任何真实路径上的配置，--selftest 在哪台机器上跑都
	 *     得一样（树里/机器上那份配置由 --check-conf 与单测去核对） --- */
	{
		char tpl[] = "/tmp/am-selftest-XXXXXX";
		static const char fx[] =
			"# AM-1 automount.conf（selftest 夹具）\n"
			"enabled = 1          # 总闸\n"
			"noexec = 1#紧贴着值\n"
			"ro = 0    # 可写\n"
			"   # 前面有空白的整行注释\n"
			"seat_uid = 1000 # 席位\n"
			"allow_extra = loop0, loop1 # 只放这两台\n"
			"\n";
		static const char bad[] = "enabled = 1\nnoexec = 2 # 手滑\n";
		char *tmp = mkdtemp(tpl);
		struct am_ctx tc;
		struct am_conf cf2;
		struct am_conf_err ce;
		char sub[512];
		int fd, n, rc, saved;

		if (tmp) {
			memset(&tc, 0, sizeof(tc));
			snprintf(sub, sizeof(sub), "%s/automount.conf", tmp);
			tc.conf_path = sub;
			fd = open(sub, O_WRONLY | O_CREAT | O_EXCL, 0600);
			n = fd >= 0 ? (int)write(fd, fx, sizeof(fx) - 1) : -1;
			if (fd >= 0)
				close(fd);
			/* 行尾注释的三种形态都不是值的一部分 */
			memset(&cf2, 0, sizeof(cf2));
			ST_CHECK("conf trailing comments parsed",
				 n == (int)(sizeof(fx) - 1) &&
				 am_conf_load(tc.conf_path, &cf2) == 0 &&
				 cf2.enabled == 1 && cf2.noexec == 1 && cf2.ro == 0 &&
				 cf2.seat_uid == 1000 && cf2.n_extra == 2 &&
				 strcmp(cf2.extra[0], "loop0") == 0 &&
				 strcmp(cf2.extra[1], "loop1") == 0);
			/* 坏值：整份拒，并且点名（行号、键、原值）。点名是打到 stderr 的日志，
			 * 自检时不必让人看见——这一下把它引到 /dev/null，自检的 stderr 保持安静 */
			fd = open(sub, O_WRONLY | O_TRUNC | O_NOFOLLOW);
			n = fd >= 0 ? (int)write(fd, bad, sizeof(bad) - 1) : -1;
			if (fd >= 0)
				close(fd);
			memset(&ce, 0, sizeof(ce));
			saved = dup(2);
			if (saved >= 0 && (fd = open("/dev/null", O_WRONLY)) >= 0) {
				dup2(fd, 2);
				close(fd);
			}
			rc = am_conf_load_ex(tc.conf_path, &cf2, &ce);
			if (saved >= 0) {
				fflush(stderr);
				dup2(saved, 2);
				close(saved);
			}
			ST_CHECK("conf bad value names line+key+val",
				 n == (int)(sizeof(bad) - 1) && rc == -1 &&
				 ce.kind == AM_CONF_ERR_BADVAL && ce.line == 2 &&
				 strcmp(ce.key, "noexec") == 0 &&
				 strcmp(ce.val, "2") == 0);
			unlink(sub);
			rmdir(tmp);
		} else {
			ST_CHECK("conf selftest tmpdir", 0);
		}
	}

	/* --- 上机返工三版：席位与介质身份的纯函数面（与机器无关，只测函数） --- */
	{
		struct am_pent v[6];
		struct am_fsinfo f1, f2;
		unsigned int uid = 0, gid = 0;
		unsigned long long h1, h2;
		static const char cl[] =
			"x\0y\0/usr/local/libexec/aikernel/aik-greeter";

		/* exe 认桌面进程：按完整路径认（comm 被截成 15 个字符，不可认） */
		ST_CHECK("seat exe desktop full path",
			 am_exe_is_desktop(AM_DESKTOP_EXE) == 1 &&
			 am_exe_is_desktop("/usr/bin/aik-desktop-graphics") == 0 &&
			 am_exe_is_desktop("/opt/x/aik-desktop-graphics") == 0 &&
			 am_exe_is_desktop("aik-desktop-gra") == 0 &&
			 am_exe_is_desktop(NULL) == 0);
		/* 登录卡片的三个信号：comm、argv[0]、命令行里的完整路径 */
		ST_CHECK("greeter comm",
			 am_argv_is_greeter("aik-greeter", "", 1) == 1);
		ST_CHECK("greeter argv0",
			 am_argv_is_greeter("python3", "aik-greeter", 12) == 1);
		ST_CHECK("greeter cmdline path",
			 am_argv_is_greeter("python3", cl, sizeof(cl)) == 1);
		ST_CHECK("greeter absent",
			 am_argv_is_greeter("bash", "ls\0-l", 6) == 0 &&
			 am_argv_is_greeter("bash", NULL, 0) == 0 &&
			 am_argv_is_greeter(NULL, "ls", 3) == 0);
		/* 介质身份：同输入恒同值；类型/UUID/容量变了就变；NULL 回 0 */
		memset(&f1, 0, sizeof(f1));
		snprintf(f1.type, sizeof(f1.type), "vfat");
		snprintf(f1.uuid, sizeof(f1.uuid), "4D2A-2026");
		f2 = f1;
		h1 = am_fs_id(&f1, 2097152);
		h2 = am_fs_id(&f2, 2097152);
		ST_CHECK("fs id stable", h1 != 0 && h1 == h2);
		f2.uuid[3] = 'B';
		ST_CHECK("fs id uuid differs", am_fs_id(&f2, 2097152) != h1);
		ST_CHECK("fs id size differs", am_fs_id(&f1, 4096) != h1);
		ST_CHECK("fs id null", am_fs_id(NULL, 1) == 0);
		/* 本机控制台的席位：会话首领 + 虚拟终端 + 最近的登录；
		 * root 等提示符不算、ssh（无控制终端）不算、非首领不算 */
		memset(v, 0, sizeof(v));
		v[0] = (struct am_pent){ .pid = 100, .ppid = 1, .sid = 100,
			.tty_nr = 1025, .start = 10, .uid = 0, .gid = 0,
			.have_uid = 1 };
		v[1] = (struct am_pent){ .pid = 200, .ppid = 100, .sid = 100,
			.tty_nr = 1025, .start = 20, .uid = 1000, .gid = 1000,
			.have_uid = 1 };
		v[2] = (struct am_pent){ .pid = 300, .ppid = 1, .sid = 300,
			.tty_nr = 1026, .start = 30, .uid = 0, .gid = 0,
			.have_uid = 1 };
		v[3] = (struct am_pent){ .pid = 400, .ppid = 1, .sid = 400,
			.tty_nr = 0, .start = 40, .uid = 1002, .gid = 1002,
			.have_uid = 1 };
		v[4] = (struct am_pent){ .pid = 500, .ppid = 1, .sid = 500,
			.tty_nr = 1027, .start = 50, .uid = 0, .gid = 0,
			.have_uid = 1 };
		v[5] = (struct am_pent){ .pid = 600, .ppid = 500, .sid = 500,
			.tty_nr = 1027, .start = 60, .uid = 1001, .gid = 1001,
			.have_uid = 1 };
		ST_CHECK("console seat latest login",
			 am_console_seat(v, 6, &uid, &gid) == 0 &&
			 uid == 1001 && gid == 1001);
		ST_CHECK("console seat single login",
			 am_console_seat(v, 2, &uid, &gid) == 0 && uid == 1000);
		ST_CHECK("console seat prompt waits",
			 am_console_seat(v + 2, 1, &uid, &gid) != 0);
		ST_CHECK("console seat leader only",
			 am_console_seat(v + 1, 1, &uid, &gid) != 0);
		ST_CHECK("console seat no tty",
			 am_console_seat(v + 3, 1, &uid, &gid) != 0);
	}

	printf("selftest: %s\n", st_fail ? "FAIL" : "ALL PASS");
	return st_fail ? 1 : 0;
}

/* =========================================================================
 * main（argv 严格白名单；umask 固定）
 * 单测二进制以 -DAM_UNIT_TEST 编译本源码（同一 TU 直链内部面），
 * 屏蔽本 main，用 tests/test_aik_automount.c 自己的 main。
 * ========================================================================= */
#ifndef AM_UNIT_TEST
int main(int argc, char **argv)
{	struct am_ctx ctx;
	int rc;

	umask(022);
	am_sys = &am_libc_syscalls;
	am_ctx_default(&ctx);
	if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
		return am_selftest_run();
	/* 对调用方的唯一输出面：stdout 恒一行结果码（OK / E_*）。人话在
	 * stderr 上，是日志，不显示给用户（语言口径，见头文件）。 */
	if (argc == 3 && strcmp(argv[1], "mount") == 0) {
		rc = am_cmd_mount(&ctx, argv[2]);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 3 && strcmp(argv[1], "watch") == 0) {
		rc = am_cmd_watch(&ctx, argv[2]);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 3 && strcmp(argv[1], "clean") == 0) {
		rc = am_cmd_clean(&ctx, argv[2]);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 3 && strcmp(argv[1], "eject") == 0) {
		rc = am_cmd_eject(&ctx, argv[2]);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 2 && strcmp(argv[1], "--seat") == 0) {
		rc = am_cmd_seat(&ctx);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 2 && strcmp(argv[1], "--check-conf") == 0) {
		rc = am_cmd_check_conf(&ctx, NULL);
		printf("%s\n", am_result_get());
		return rc;
	}
	if (argc == 3 && strcmp(argv[1], "--check-conf") == 0) {
		rc = am_cmd_check_conf(&ctx, argv[2]);
		printf("%s\n", am_result_get());
		return rc;
	}
	fprintf(stderr,
		"用法：aik-automount mount <dev>（仅 root）| "
		"watch <dev>（仅 root；单元主进程）| "
		"clean <dev>（仅 root；ExecStop）| "
		"eject <净化名>（席位）| --selftest | --check-conf [路径] | "
		"--seat（看席位）\n"
		"退出码：0 成功/跳过/幂等  1 内部错误  2 用法/非root调mount|watch|clean  "
		"5 拒挂  16 忙\n"
		"输出：stdout 恒一行结果码（OK 或 E_*，码表见 aik_automount.h）；"
		"stderr 是人话日志，不显示给用户\n");
	printf("E_USAGE\n");
	return AM_EXIT_USAGE;
}
#endif /* AM_UNIT_TEST */
