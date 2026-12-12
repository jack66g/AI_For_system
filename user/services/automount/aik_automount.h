/* SPDX-License-Identifier: GPL-2.0 */
/*
 * aik_automount.h - 可移动介质自动挂载辅助内部接口（AM-1，设计稿
 *   work/gui-refresh/design/removable-media/design.md §3/§4/§5.1）
 *
 * 一个二进制四个子命令 + 三个自检/诊断入口：
 *   aik-automount mount <dev>    仅 root（手工或 watch 的子进程；setuid
 *                                程序内部再验真 root，§3.6 P3 条）
 *   aik-automount watch <dev>    仅 root（模板单元的主进程，上机返工三版）：
 *                                每台设备一个看守，等席位、等换介质；
 *                                挂载尝试另起子进程、带超时
 *   aik-automount clean <dev>    仅 root（模板单元的 ExecStop）：设备不在
 *                                才清理并补审计；在就什么都不做
 *   aik-automount eject <净化名> 席位用户（setuid；EBUSY 退 16）
 *   aik-automount --selftest     纯函数自检（出厂可用；任意身份；不读
 *                                任何真实路径上的配置）
 *   aik-automount --check-conf [路径]
 *                                只读核对配置（上机返工二版）：走 mount
 *                                用的那条解析路径，装机脚本拿它当断言。
 *                                路径参数只在进程不比调用方更特权
 *                                （euid==uid）时受理
 *   aik-automount --seat         只读打印探到的席位与来源（上机返工三版）
 *
 * 席位（上机返工三版，design.md §3.4）：来源按先后 ①配置 seat_uid 非 0
 *   （固定，优先于一切探测）②aik-desktop-graphics 在跑 ③aik-greeter 在跑
 *   =无席位 ④非桌面版：本机控制台文字会话的登录用户（root 也算）⑤桌面版
 *   未登录 =无席位 ⑥ssh 会话任何情况都不算。没有席位就不挂，watch 等席位
 *   出现再挂。
 *
 * 安全面（设计 §4，硬性）：
 *   - 静态链接；不读任何环境变量（conf 路径写死 /etc/aikernel/automount.conf；
 *     审计回退只写 root 账本，euid!=0 的误装形态行仅入 stderr——root
 *     永不写任何用户 HOME 目录；x1r2 起「席位影子写 + seteuid 降权」
 *     死代码分支已整体删除，评审 F12）；
 *   - argv 严格白名单；路径参数只收净化名（不含 '/'，杜绝绝对路径）；
 *   - 设备四步校验链（§4.4）：名字白名单 ^[a-z0-9]{1,32}$ →
 *     lstat /sys/class/block/<dev> 在位 → 读 sysfs dev 得 major:minor →
 *     stat /dev/<dev> 的 st_rdev 对账；可移动位（盘级，sr* 豁免）另验；
 *   - 卸载/删目录不持挂载点自己的任何描述符（x1r2，评审 F1：内核对
 *     严格 umount2 的忙判定 = 挂载引用计数 > 2，自持 fd 即 EBUSY 自绊）：
 *     改持父目录 media_dir 的 fd；挂载点目录的身份（st_dev+st_ino）在
 *     mount 流程 mkdir 之后、mount(2) 之前用 fstatat(父fd, 名) 取并记进
 *     .rec（mpdev/mpino），卸载后再 fstatat 一次与之对账，相符才
 *     unlinkat(父fd, 名, AT_REMOVEDIR)。注意「卸载前」不能临时取：挂载
 *     还在时 fstatat 取到的是盘上文件系统自己的根目录，与卸载后取到的
 *     /media 下底层目录恒不相等；mount/umount2/open_dir/
 *     fstatat/unlinkat/close/mkdir/rmdir/unlink/lstat/stat/flock/读
 *     小文件/取 uid 全部收进 struct am_syscalls 函数指针（生产默认 =
 *     libc；单测注入记录器并可模拟内核忙判定——先例：as_hotplug
 *     TEST ONLY hooks、§5.1）。
 *
 * 语言口径（x1r2）：本程序以 root 身份运行（mount 单元是真 root，eject 是
 *   setuid-root），读语言设置读到的是 root 的那一份，不是发起用户的那一
 *   份——它打印的句子不能原样给用户看（英文界面下会冒出中文）。所以对
 *   调用方只回一行稳定 ASCII 结果码（AM_RESULT_CODES_*）：stdout 恰好
 *   一行，`OK` 或 `E_*`，退出码沿用旧契约；人话只写 stderr（systemd 收进
 *   journal）。用户看到的句子由桌面一侧按码用 L_() 翻译（eject 码 →
 *   user/desktop/native 的 file_eject_result_text）；调用方不得把本程序
 *   的 stderr 显示给用户。
 *
 * 纯 libc；不做 NSS 调用（静态纪律，同 user/shared/audit/audit_line.c）。
 */
#ifndef AIK_AUTOMOUNT_H
#define AIK_AUTOMOUNT_H

#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>

/* ---- 出厂常量路径（测试经 struct am_ctx 换临时夹具） ---- */
#define AM_MEDIA_DIR		"/media"
#define AM_REG_DIR		"/run/aikernel/automount"
#define AM_CONF_PATH		"/etc/aikernel/automount.conf"
#define AM_UDEV_DATA_DIR	"/run/udev/data"
#define AM_SYS_BLOCK		"/sys/class/block"
#define AM_DEV_DIR		"/dev"
#define AM_MNTINFO		"/proc/self/mountinfo"
/* 挂载点目录的所有权标记（空文件，0644 root）：mount 流程在 mkdir 之后、
 * mount(2) 之前放进本程序建的目录里。挂载期间被盘上文件系统盖住不可见，
 * 卸载/重启后重新可见——开机收口只认带标记的目录（注册表在内存盘上，
 * 重启即空；没有标记就认不出「这是本程序建的」，残留永远没人收）。 */
#define AM_MOUNT_MARKER		".aik-mount"
/* root 回退审计账本（aik-auditd 不可达时；与守护账本同文件 0600） */
#define AM_AUDIT_LEDGER		"/var/log/aikernel/audit.log"
#define AM_AUDIT_LEDGER_DIR	"/var/log/aikernel"
/* 席位来源要看的东西（上机返工三版） */
#define AM_PROC_ROOT		"/proc"
#define AM_EDITION_PATH		"/etc/aikernel/edition"
#define AM_DESKTOP_EXE		"/usr/local/libexec/aikernel/desktop/aik-desktop-graphics"
#define AM_GREETER_EXE		"/usr/local/libexec/aikernel/aik-greeter"
#define AM_GREETER_COMM		"aik-greeter"

/* ---- 限额（设计 §3.4） ---- */
#define AM_NAME_MAX		64	/* 挂载点净化名缓冲（含 NUL） */
#define AM_LABEL_BYTES		48	/* 卷标净化后字节上限（UTF-8 边界截断） */
#define AM_DEVNAME_MAX		32	/* ^[a-z0-9]{1,32}$ */
#define AM_CONF_MAX		8192	/* conf 读入上限 */
#define AM_REC_MAX		512	/* .rec 单文件上限 */

/* ---- 退出码（--help 同表；EBUSY=16 是 files_ui 对话框契约） ---- */
#define AM_EXIT_OK		0	/* 成功/幂等/跳过/清理完成 */
#define AM_EXIT_ERROR		1	/* 内部错误（人话 + journal） */
#define AM_EXIT_USAGE		2	/* argv 白名单外/非 root 调 mount */
#define AM_EXIT_DENY		5	/* 拒挂（拒绝清单 §3.4；审计 deny） */
#define AM_EXIT_BUSY		16	/* eject 遇 EBUSY */

/* ---- 结果码（x1r2 语言口径）：对调用方的唯一输出面 ----
 * stdout 恒为一行：成功 `OK`，失败 `E_*`；可打印 ASCII，字符集 [A-Z0-9_]。
 * 退出码照旧（0/1/2/5/16），码比退出码细（退 1 的缘故分得开）。码表是
 * 契约：改名、删码 = 破坏调用方；加 eject 码须同步桌面侧
 * file_eject_result_text 与 build/i18n/strings 的 tsv（test_wiring.sh 双向
 * 交叉核对）。第三列只是给读源码的人的一句话，程序不打印它——人话在
 * 各分支的 stderr 里。 */
/* eject 子命令会回的码（桌面侧逐码有句子） */
#define AM_RESULT_CODES_EJECT(X)					\
	X(OK,                 AM_EXIT_OK,    "已安全弹出")			\
	X(E_USAGE,            AM_EXIT_USAGE, "参数不是净化名")		\
	X(E_NOT_SETUID,       AM_EXIT_ERROR, "未按 setuid-root 安装")	\
	X(E_REGISTRY,         AM_EXIT_ERROR, "注册表目录或锁不可用")		\
	X(E_NO_RECORD,        AM_EXIT_ERROR, "没有本程序挂载的注册记录")	\
	X(E_MEDIA_DIR,        AM_EXIT_ERROR, "介质目录（/media）打不开")	\
	X(E_NO_MOUNTPOINT,    AM_EXIT_ERROR, "挂载点目录已不在，记录已清")	\
	X(E_NOT_DIR,          AM_EXIT_ERROR, "挂载点不是目录")		\
	X(E_DEVICE_MISMATCH,  AM_EXIT_ERROR, "挂在该路径的不是登记的设备")	\
	X(E_NOT_MOUNTED,      AM_EXIT_ERROR, "已不在挂载态（陈旧记录收口）")	\
	X(E_UID_MISMATCH,     AM_EXIT_DENY,  "不是为当前席位挂载的")		\
	X(E_BUSY,             AM_EXIT_BUSY,  "设备正在使用")			\
	X(E_UMOUNT_FAILED,    AM_EXIT_ERROR, "卸载失败（非忙）")		\
	X(E_DIR_STUCK,        AM_EXIT_ERROR, "已卸载，挂载点目录删不掉")	\
	X(E_IDENTITY_CHANGED, AM_EXIT_ERROR, "已卸载，挂载点目录身份不符")	\
	X(E_INTERNAL,         AM_EXIT_ERROR, "内部错误")
/* 只有 mount 子命令会回的码（调用方是 systemd 单元，人话只进 journal）。
 * mount 的幂等/跳过/清理完成/enabled=0/没有席位不挂（上机返工三版）都退 0，
 * 一律回 OK。watch / clean 只回 OK、E_USAGE、E_REGISTRY、E_CLEANUP_FAILED。 */
#define AM_RESULT_CODES_MOUNT_ONLY(X)					\
	X(E_CONF,             AM_EXIT_ERROR, "conf 坏值/读不到，拒挂一切")        \
	X(E_CLEANUP_FAILED,   AM_EXIT_ERROR, "设备已消失但清理失败")		\
	X(E_NAME,             AM_EXIT_ERROR, "挂载点名无解或路径过长")		\
	X(E_MOUNT_FAILED,     AM_EXIT_ERROR, "建挂载点目录或 mount(2) 失败")	\
	X(E_REC_WRITE,        AM_EXIT_ERROR, "注册表写入失败（已回滚卸载）")	\
	X(E_ENCRYPTED,        AM_EXIT_DENY,  "设备已加密，不做自动解密挂载")	\
	X(E_UNSUPPORTED,      AM_EXIT_DENY,  "文件系统不支持")		\
	X(E_NOT_REMOVABLE,    AM_EXIT_DENY,  "非可移动介质")			\
	X(E_MOUNTED_ELSEWHERE, AM_EXIT_DENY, "设备已挂载于系统位置")		\
	X(E_DEST_NOT_DIR,     AM_EXIT_DENY,  "目标已存在且不是目录")

#define AM_CODE_MAX	24	/* 结果码缓冲（含 NUL）；最长码 19 字节 */

/* 本次调用回给调用方的码（main 打到 stdout 的就是它；单测直接断言）。
 * 子命令尚未跑过时是空串。 */
const char *am_result_get(void);
/* 码 → 退出码；不在码表里返回 -1 */
int am_result_exit_code(const char *code);

/* ---- conf（automount.conf；键 = 值，# 注释——整行的、行尾的都算；
 * 坏值=整体拒绝挂载，并逐处点名） ---- */
struct am_conf {
	int enabled;		/* 总闸，默认 1 */
	int noexec;		/* 默认 1；安全三件 nosuid/nodev 永不可关 */
	int ro;			/* 1=全部只读兜底，默认 0 */
	unsigned int seat_uid;	/* 席位 uid；非 0=固定席位（优先于一切探测）；
				 * 0=自动探测（六条来源见文件头） */
	unsigned int n_extra;	/* allow_extra 条数（≤8；loop 测试通道用） */
	char extra[8][AM_DEVNAME_MAX + 1];
};

/* conf 读入诊断（上机返工二版 D3：坏值要点名）。am_conf_load_ex 回填。 */
enum am_conf_err_kind {
	AM_CONF_ERR_NONE = 0,    /* 没有问题 */
	AM_CONF_ERR_BADVAL,    /* 已知键的坏值：逐处点名，这里留第一处 */
	AM_CONF_ERR_READ,    /* 文件读不到；eno 说缘故——ENOENT 是「缺位」，
				 * mount 按出厂默认走；其余读失败挂载全拒 */
	AM_CONF_ERR_TOOBIG    /* 文件达到 AM_CONF_MAX 字节（读入会截断），
				 * 挂载全拒 */
};
struct am_conf_err {
	int kind;        /* 第一处问题的种类 */
	int line;        /* 第一处坏值的行号（1 起）；不是坏值时 0 */
	int eno;        /* kind==AM_CONF_ERR_READ 时读函数留下的 errno */
	unsigned int n_bad;    /* 坏值总处数 */
	char key[16];        /* 第一处坏值的键 */
	char val[96];        /* 第一处坏值的原值（去两端空白；控制字节换成
				 * '?'；超长截断） */
	char why[48];        /* 这个键收什么（一句话） */
};

/* ---- udev blkid 探测结果（/run/udev/data/b<maj:m> 文本 E: 行） ---- */
struct am_fsinfo {
	int have;		/* 1=读到数据 */
	char usage[32];		/* E:ID_FS_USAGE= */
	char type[32];		/* E:ID_FS_TYPE= */
	char label[192];	/* E:ID_FS_LABEL=（原样，先净化后使用） */
	char uuid[64];		/* E:ID_FS_UUID= */
};

/* fstype 分类裁定（§3.4 拒绝清单的代码侧） */
enum am_fs_verdict {
	AM_FS_MOUNT = 0,	/* vfat/ext2/ext3/ext4/iso9660 */
	AM_FS_SKIP,		/* swap/LVM2_member/linux_raid_member/空白盘 */
	AM_FS_DENY_ENCRYPT,	/* crypto_LUKS：拒挂（人话+审计） */
	AM_FS_DENY_UNSUPPORTED	/* exfat/ntfs/udf/f2fs/…：拒挂（人话+审计） */
};

/* ---- 注册表记录（/run/aikernel/automount/<净化名>.rec） ---- */
struct am_rec {
	char name[AM_NAME_MAX];
	char dev[AM_DEVNAME_MAX + 1];
	char majmin[32];
	unsigned int uid;
	unsigned int gid;
	char fstype[16];
	int seat;		/* 1=席位 uid 挂载；0=root（eject 仅 root） */
	/* 挂载点目录身份（x1r2 R1）：mount 流程在 mkdir 之后、mount(2) 之前
	 * 用 fstatat(父fd, 名) 取的底层目录 st_dev/st_ino，落盘为
	 * mpdev=/mpino=。卸载后 fstatat 与之相符才 unlinkat。mp_ino==0 =
	 * 记录未带身份（换版前留下的旧记录）：只按「真目录且为空」弱对账。 */
	unsigned long long mp_dev;
	unsigned long long mp_ino;
	/* 介质身份（上机返工三版）：类型 + UUID + 卷标 + 设备容量的 64 位
	 * 散列（am_fs_id）。弹出时抄进 <dev>.eject，watch 靠它认「这张盘已
	 * 弹出、不再挂」。0 = 记录没带身份（换版前留下的旧记录）。 */
	unsigned long long fsid;
};

/* ---- 席位（上机返工三版，design.md §3.4） ---- */
enum am_seat_source {
	AM_SEAT_NONE = 0,	/* 探测本身出错（/proc 读不到）：按无席位处理 */
	AM_SEAT_FIXED = 1,	/* ① 配置 seat_uid 非 0 */
	AM_SEAT_DESKTOP = 2,	/* ② aik-desktop-graphics 在跑 */
	AM_SEAT_GREETER = 3,	/* ③ aik-greeter（登录卡片）在跑：无席位 */
	AM_SEAT_CONSOLE = 4,	/* ④ 非桌面版：本机控制台文字会话的登录用户 */
	AM_SEAT_WAIT_LOGIN = 5,/* ⑤ 桌面版、尚未登录：无席位 */
	AM_SEAT_REMOTE_ONLY = 6/* ⑥ 没有本机控制台会话（ssh 不算）：无席位 */
};
struct am_seat {
	unsigned int uid;
	unsigned int gid;
	int source;		/* enum am_seat_source */
};

/* ---- 「已弹出、不再挂」标记（上机返工三版；<reg_dir>/<dev>.eject） ---- */
struct am_eject_mark {
	char dev[AM_DEVNAME_MAX + 1];
	char majmin[32];
	char fstype[16];
	unsigned int uid;	/* 弹出那一刻的属主（备查） */
	unsigned long long fsid;
};

/* ---- watch（上机返工三版） ---- */
#define AM_WATCH_INLINE	1u	/* opts.flags：挂载尝试在进程内做（单测）；
				 * 生产另起子进程、带超时 */
enum am_watch_state {
	AM_W_EMPTY = 0,		/* 设备在、没有文件系统 */
	AM_W_MOUNTED,		/* 挂着：接着看 */
	AM_W_WAIT_SEAT,		/* 等席位 */
	AM_W_EJECTED,		/* 已弹出：等换盘 */
	AM_W_DONE,		/* 这张介质处理过了（拒绝/放弃/停用） */
	AM_W_RETRY,		/* 可重试的失败：退避中 */
	AM_W_GONE		/* 设备没了：等 systemd 来停 */
};
struct am_watch_opts {
	int max_ticks;		/* 跑几轮；≤0 = 不限（生产） */
	unsigned busy_ms, idle_ms;	/* 有待办 / 空闲时的轮询间隔 */
	unsigned gone_ms;	/* 设备没了之后等 systemd 来停多久 */
	unsigned attempt_ms;	/* 一次挂载尝试的上限 */
	unsigned flags;
};
struct am_watch_stat {
	unsigned ticks, attempts, timeouts;
	char last_code[AM_CODE_MAX];	/* 最后一次挂载尝试回的码 */
	int last_exit;
	int exit_reason;	/* 0=跑满轮数（单测） 1=设备移除后自行收口 */
	enum am_watch_state last_state;
};

/* ---- /proc/self/mountinfo 单行解析结果 ---- */
struct am_mi_entry {
	char majmin[32];
	char target[4096];	/* 挂载点（\040 等八进制转义已还原） */
	int ro;			/* 挂载选项首段为 ro */
};

/* ---- 可注入系统调用面（生产=libc；测试=记录器；设计 §5.1） ---- */
struct am_ctx;			/* 前置声明：seat_probe 的首参（定义见下） */
struct am_syscalls {
	int (*mount)(const char *src, const char *tgt, const char *fstype,
		     unsigned long flags, const void *data);
	int (*umount2)(const char *tgt, int flags);
	/* 目录 fd（x1r2 注入面扩展，评审 F1：卸载链不持挂载点描述符，
	 * 单测在注入表上跟踪 open/close 以模拟内核忙判定） */
	int (*open_dir)(const char *path, int flags);
	int (*fstatat)(int dirfd, const char *path, struct stat *st, int flags);
	int (*unlinkat)(int dirfd, const char *path, int flags);
	int (*close)(int fd);
	int (*mkdir)(const char *path, mode_t mode);
	int (*rmdir)(const char *path);
	int (*unlink)(const char *path);
	int (*lstat)(const char *path, struct stat *st);
	int (*stat)(const char *path, struct stat *st);
	int (*flock)(int fd, int op);
	/* 读小文本文件（sysfs dev/removable、udev data、mountinfo、.rec）：
	 * 成功填 NUL 结尾串返回 0；任何失败返回 -1。
	 * x1r2：循环 read 到 EOF 或上限（评审 F8）；最终组件 O_NOFOLLOW
	 * （评审 F4——.rec 目录理论上 root 才可写，纵深防御）。 */
	int (*read_file)(const char *path, char *buf, size_t cap);
	uid_t (*getuid)(void);
	uid_t (*geteuid)(void);
	/* 席位探测（上机返工三版改签名）：回填 uid/gid 与来源编号
	 * （enum am_seat_source）。0=有席位 / 非 0=无席位（来源编号说明是
	 * 哪一条）。生产 = libc_seat_probe（扫 c->proc_root、读 c->edition_path，
	 * 实现在 am_seat_scan_proc）；测试注入。 */
	int (*seat_probe)(const struct am_ctx *c, unsigned int *uid,
			  unsigned int *gid, int *source);
	/* 改当前目录 / 睡一会儿（上机返工三版）。留 NULL = 用 libc 的。 */
	int (*chdir)(const char *path);
	int (*sleep_ms)(unsigned ms);
	/* 建空标记文件（挂载点目录的所有权凭据，AM_MOUNT_MARKER）：O_CREAT|
	 * O_EXCL，mode 0644；0=建好 / -1=失败。留 NULL = 用 libc 的。 */
	int (*create_file)(const char *path, mode_t mode);
	/* 设备解锁（光驱弹出成功后的「允许取出介质」，不吐盘）：以不锁门的
	 * 方式（O_NONBLOCK 只读）打开 devnode，发 CDROM_LOCKDOOR 置 0，关闭。
	 * 0=已发 / -1=失败。尽力而为，失败不影响调用方的动作。留 NULL =
	 * 用 libc 的。 */
	int (*dev_unlock)(const char *devnode);
	/* 列目录深度 1（开机收口扫 /media 用）：逐项名字（不含 "." ".."）
	 * 回调 cb；cb 非 0 提前停；0=列完 / -1=打不开。留 NULL = 用 libc 的。 */
	int (*list_dir)(const char *path, int (*cb)(const char *name, void *ud),
			void *ud);
};

extern const struct am_syscalls am_libc_syscalls;	/* 生产默认 */
extern const struct am_syscalls *am_sys;	/* main 设一次；测试注入 */

/* ---- 上下文：生产=出厂常量；测试=临时目录夹具 ---- */
struct am_ctx {
	const char *media_dir;
	const char *reg_dir;
	const char *conf_path;
	const char *udev_data_dir;
	const char *sys_block;
	const char *dev_dir;
	const char *mntinfo;
	const char *audit_ledger;	/* root 回退账本路径 */
	const char *proc_root;		/* 席位探测扫的进程表（生产 /proc） */
	const char *edition_path;	/* 版别文件（生产 /etc/aikernel/edition） */
};

void am_ctx_default(struct am_ctx *c);

/* ---- 纯函数面（单元测试主面；--selftest 同源抽测） ---- */
/* 0=合法 UTF-8 序列；-1=含非法字节/越界序列 */
int am_utf8_check(const char *s, size_t n);
/* 卷标净化（§3.4）：控制字符/' '/'/'\\' →'_'；非法 UTF-8 字节 →'_'；
 * 48 字节 UTF-8 边界截断；去前导 '.'；全空/纯符号/残留 "." ".." → "udisk"。
 * dst 恒非空。返回长度。 */
size_t am_label_sanitize(char dst[AM_NAME_MAX], const char *src);
/* 设备名白名单 ^[a-z0-9]{1,32}$；1=过 / 0=拒 */
int am_devname_ok(const char *dev);
/* eject 入参白名单：净化名（无 '/'、无控制字节、无前导 '.'、合法 UTF-8、
 * 非空、长度受限）；1=过 / 0=拒 */
int am_name_ok(const char *name);
enum am_fs_verdict am_fs_classify(const struct am_fsinfo *fs);
/* fstype→选项表（§3.4）：标准挂载选项（nosuid/nodev/noexec/ro）只经
 * *flags 传，选项串里只有文件系统自己的选项（上机返工二版 D2：内核 6.18
 * 的 vfat 不认选项串里的标准项，回 EINVAL；6.8 的构建机容忍）。安全三件
 * flags 恒置；conf noexec/ro 可加；iso9660 恒 ro。选项串为空（ext*）时
 * 调用方给 mount(2) 传 NULL。返回 0；buf 不够返回 -1。 */
int am_fs_options(const struct am_conf *c, const struct am_fsinfo *fs,
		  unsigned int uid, unsigned int gid,
		  char *buf, size_t cap, unsigned long *flags);
/* mountinfo 单行解析（带八进制转义还原）；0=ok / -1=不是合法行 */
int am_mi_parse_line(const char *line, struct am_mi_entry *out);

/* ---- 可注入面之上的实现 ---- */
/* conf 解析：0=ok；-1=坏值，或文件在位却读不到，或超过读入上限（都是
 * 挂载全拒）。文件缺位（ENOENT）=出厂默认（enabled），返回 0。
 * 上机返工二版：行尾注释在该行第一个 # 处截断（D1）；坏值逐处打到
 * stderr，第一处的细节经 err 带回，给调用方写审计行（D3）。err 可为 NULL。 */
int am_conf_load(const char *path, struct am_conf *out);
int am_conf_load_ex(const char *path, struct am_conf *out,
			struct am_conf_err *err);
/* 设备四步校验链（§4.4）；0=ok 并回填 major:minor / -1=拒 */
int am_dev_chain_check(const struct am_ctx *c, const char *dev,
		       char *majmin, size_t cap);
/* 可移动位：1=过（sr* 恒过、allow_extra 命中恒过）/ 0=拒 */
int am_removable_ok(const struct am_ctx *c, const char *dev,
		    const struct am_conf *conf);
/* udev 数据探测；0=有 / -1=无（空白盘/数据缺失 → 调用方按 skip） */
int am_udev_probe(const struct am_ctx *c, const char *majmin,
		  struct am_fsinfo *out);
/* 全表扫描 mountinfo（cb 逐行回调；返回 cb 首个非 0 即提前结束） */
int am_mi_scan(const struct am_ctx *c,
	       int (*cb)(const struct am_mi_entry *, void *), void *ud);
/* 按 major:minor 或挂载点查找；1=命中（out 回填）/ 0=无 */
int am_mi_find(const struct am_ctx *c, const char *majmin,
	       const char *target, struct am_mi_entry *out);
/* 席位判定（上机返工三版，design.md §3.4）：①conf seat_uid 非 0 → 固定；
 * 否则走注入的探测。0=有席位（out 回填 uid/gid/来源）/ 1=无席位（out->source
 * 说明是哪一条：③⑤⑥，或探测出错 0）。 */
int am_seat_resolve(const struct am_ctx *c, const struct am_conf *conf,
		    struct am_seat *out);
/* 席位进程识别（x1r2 R4 → 三版按完整路径）：/proc/<pid>/exe 的目标是否就是
 * /usr/local/libexec/aikernel/desktop/aik-desktop-graphics（exe 由内核解析，
 * argv[0] 伪装无效；comm 被截成 15 个字符，不能按 comm 全称认）。 */
int am_exe_is_desktop(const char *exe);
/* 登录卡片 aik-greeter 的识别（三版）：comm 就是 aik-greeter，或 argv[0] 是
 * aik-greeter，或命令行里出现 /usr/local/libexec/aikernel/aik-greeter。
 * greeter 是 python 脚本，/proc/<pid>/exe 指向解释器，所以看 comm/cmdline；
 * 调用方还须验它的 uid 是 0（普通用户起个同名的进程不算）。cmdline 是
 * NUL 分隔的 argv 串，cap 是缓冲大小（调用方先清零）。 */
int am_argv_is_greeter(const char *comm, const char *cmdline, size_t cap);
/* 席位探测本体（生产经 libc_seat_probe；单测直接传夹具）：扫
 * <proc_root>/<pid>/{exe,comm,cmdline,status,stat}，edition_text 是版别文件的
 * 内容（NULL = 文件不在；去掉首尾空白后等于 "desktop" 才算桌面版）。
 * 0=有席位 / 1=无席位；out->source 是来源编号 ①–⑥。 */
int am_seat_scan_proc(const char *proc_root, const char *edition_text,
		      struct am_seat *out);
/* 只认桌面进程的旧入口（保留给单测与外部调用方）：0=找到并回填 / -1。 */
int am_seat_scan_root(const char *proc_root, unsigned int *uid,
		      unsigned int *gid);
/* 本机控制台文字会话的登录用户（来源④的纯函数核，单测直测）：表里每行
 * 是一个进程；会话首领（sid==pid）且控制终端是虚拟终端 tty1–tty63 的会话
 * 才算；登录用户 = 首领最早的直接子进程的真实 uid（login → aik-console），
 * 没有子进程时首领自己是非 root 用户才算已登录；多处登录取最近登录的
 * 那一个。0=找到 / -1没有。 */
struct am_pent {
	int pid, ppid, sid;
	unsigned long tty_nr;	/* /proc/<pid>/stat 第 7 字段；0 = 没有控制终端 */
	unsigned long long start;	/* 第 22 字段（启动时刻） */
	unsigned int uid, gid;
	int have_uid;
	int is_desktop, is_greeter;	/* 扫描时顺手记的；am_console_seat 不看 */
};
int am_console_seat(const struct am_pent *v, size_t n, unsigned int *uid,
		    unsigned int *gid);
/* 介质身份（三版）：类型 + UUID + 卷标 + 设备容量（扇区）的 64 位散列；
 * 相同输入恒相同；fs 为 NULL 回 0。 */
unsigned long long am_fs_id(const struct am_fsinfo *fs,
			    unsigned long long size);
/* 「已弹出、不再挂」标记（三版；<reg_dir>/<dev>.eject，root 目录 0644）：
 * eject 成功时写（身份抄自注册记录），watch 每轮比对——同一张介质不再
 * 挂；介质取走 / 设备真删 / 换了一张时清掉。read：0=有 / -1=无或坏。 */
int am_eject_mark_read(const struct am_ctx *c, const char *dev,
		       struct am_eject_mark *out);
int am_eject_mark_write(const struct am_ctx *c, const struct am_rec *rec);
void am_eject_mark_clear(const struct am_ctx *c, const char *dev);
/* 挂载点名解决：base → base-(2..99) → "udisk-<uuid 前 4 hex/majmin 尾>"
 * （§3.4 冲突后缀与 UUID 兜底）；out 恒非空；返回 0 / -1=无解 */
int am_name_resolve(const struct am_ctx *c, const char *base,
		    const char *uuid, const char *majmin,
		    char out[AM_NAME_MAX]);
int am_rec_write(const struct am_ctx *c, const struct am_rec *r);
int am_rec_read(const struct am_ctx *c, const char *name, struct am_rec *out);
int am_rec_delete(const struct am_ctx *c, const char *name);
/* 审计一行（datagram → aik-auditd；回退=euid==0 时写 c->audit_ledger
 * 这一本 root 账本，euid!=0 时行仅入 stderr——root 永不写用户目录，
 * 程序不读任何环境变量），行含 uid；mode=automount */
void am_audit_emit(const struct am_ctx *c, unsigned int uid,
		   const char *args, const char *result,
		   const char *confirm);

/* ---- 子命令流（返回退出码；人话走 stderr，单元日志由 systemd 收） ---- */
int am_cmd_mount(const struct am_ctx *c, const char *dev);
int am_cmd_eject(const struct am_ctx *c, const char *name);
/* watch / clean（上机返工三版）：仅 root；非 root 退 2（E_USAGE）。三个
 * 动词（watch/mount/clean）进门先 chdir("/")——不在挂载点下留当前目录。 */
int am_cmd_watch(const struct am_ctx *c, const char *dev);
int am_cmd_clean(const struct am_ctx *c, const char *dev);
/* watch 的本体（单测经它控制轮数、间隔、超时；opts/stat 可为 NULL）。
 * 返回退出码；结果码恒经 am_result()。 */
int am_watch_run(const struct am_ctx *c, const char *dev,
		 const struct am_watch_opts *opts,
		 struct am_watch_stat *stat);
/* --seat（上机返工三版）：只读打印席位与来源；不开锁、不写审计；恒回 OK。 */
int am_cmd_seat(const struct am_ctx *c);
/* --check-conf [路径]（上机返工二版）：只读核对配置，0/1/2 = OK/E_CONF/
 * E_USAGE。不带路径核对 c->conf_path；带路径只在 euid==uid 时受理。 */
int am_cmd_check_conf(const struct am_ctx *c, const char *path);
int am_selftest_run(void);

#endif /* AIK_AUTOMOUNT_H */
