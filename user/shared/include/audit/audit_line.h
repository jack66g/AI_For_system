/* SPDX-License-Identifier: GPL-2.0 */
/*
 * audit/audit_line.h - 审计行组装 + 守护报文编解码 + 客户端发送（CON-02(g) 线 G）
 *
 * 一份组行函数（唯一事实源）：
 *   - aik_audit_line_build() 产出与 ai_policy_audit_ex 既有行格式逐字节
 *     相同的行（"%ts uid=%u user=%s mode=%s tool=%s args=%s result=%s
 *     lease=%s danger=%s confirm=%s\n"），客户端回退直写与 aik-auditd
 *     守护写出共用本函数；守护行在此之后追加 " src_pid=<pid>
 *     src_exe=<...>" 来源尾段（src_pid < 0 时尾段整体省略，即回退路径
 *     保持逐字节兼容）。
 *
 * 报文（客户端 → aik-auditd 单个 unix datagram）：
 *   "tool=<v> args=<v> result=<v> lease=<v> danger=<v> confirm=<v>"
 *   - 只传内容六字段；ts/uid/user/mode 一律由守护按 SO_PEERCRED 内核
 *     凭据与收包时刻重算，不采信客户端身份字段；
 *   - 值经 %xx 转义（' '→%20、'%'→%25），因此报文是严格的「key=value
 *     空分字段」，值不含空格；守护解转义后写出的行与客户端本地回退行
 *     逐字节相同；
 *   - 上限 AIK_AUDIT_DGRAM_MAX（4096）字节；超限客户端直接回退本地写。
 *
 * 守护校验（aik_audit_payload_decode）：长度 1..4096、不含控制字节与
 * DEL（<0x20 或 0x7f 拒收；0x80-0xff 放行——UTF-8 中文内容合法，
 * R-G-1）、恰为六个白名单键（tool/args/result/lease/danger/confirm）
 * 各一次；出现 uid=/user=/mode= 等身份键或白名单外的键整包拒收（防
 * 伪造），拒绝细节由守护自行记 stderr（journal）。
 * 客户端发送前自检（aik_audit_try_send_to，R-G-2）：任一字段超 wire
 * 容量即拒绝投递（回退本地写，截断口径与 today 本地行一致）；编码后
 * 按守护同款 decode 自检——「客户端认为发出成功」的包守护一定收。
 *
 * 纯 libc；客户端侧不做任何 passwd/NSS 调用（静态链接约束，身份字符串
 * 由调用方传入）。测试覆盖见 tests/ai-runtime/suite/test_auditd.c。
 */
#ifndef AIK_AUDIT_LINE_H
#define AIK_AUDIT_LINE_H

#include <stddef.h>

/* 数据报上限：超限客户端不发送、直接回退本地写 */
#define AIK_AUDIT_DGRAM_MAX 4096
/* 守护 socket 出厂路径（unit: ListenDatagram） */
#define AIK_AUDIT_SOCKET_DEFAULT "/run/aik-auditd.sock"
/* 守护账本出下路径（unit: LogsDirectory=aikernel） */
#define AIK_AUDIT_LEDGER_DEFAULT "/var/log/aikernel/audit.log"
/*
 * 溢出 uid/gid：内核对没有凭据可交的 uid/gid 在用户命名空间里交出的
 * 显示值（SCM_CREDENTIALS 对没有发送方凭据的数据报交 uid=gid=65534）。
 * 与 aik_audit_cred_absent 配套。
 */
#define AIK_AUDIT_OVERFLOW_ID 65534

/* 字段容量：与 ai_policy_audit_ex 现行 sanitize 各上限一致 */
#define AIK_AUDIT_TS_CAP	 40
#define AIK_AUDIT_USER_CAP	 64
#define AIK_AUDIT_TOOL_CAP	128
#define AIK_AUDIT_ARGS_CAP	256
#define AIK_AUDIT_RESULT_CAP	 32
#define AIK_AUDIT_LEASE_CAP	 80
#define AIK_AUDIT_DANGER_CAP	 16
#define AIK_AUDIT_CONFIRM_CAP	 32
/* 组行缓冲：today 行 ≤1600 + src 尾段余量 */
#define AIK_AUDIT_LINE_CAP	2400
/* /proc/<pid>/exe 读结果的截断长度 */
#define AIK_AUDIT_EXE_CAP	512

/*
 * aik_audit_fields - 组行入参。ts/uid/user/mode 由调用方按各自口径
 * 计算（客户端=自己的 getuid 链路即今天行为；守护=SO_PEERCRED 链路）。
 * src_pid < 0：不加 src_* 尾段（客户端回退路径，逐字节=today 格式）；
 * src_exe 为 NULL 或空：写 "src_exe=-"。
 */
struct aik_audit_fields {
	const char *ts;
	unsigned int uid;
	const char *user;
	const char *mode;
	const char *tool;
	const char *args;
	const char *result;
	const char *lease;
	const char *danger;
	const char *confirm;
	long src_pid;
	const char *src_exe;
};

/* 守护侧解码出的内容六字段（指向 scratch 内的 NUL 结尾串） */
struct aik_audit_msg {
	char *tool;
	char *args;
	char *result;
	char *lease;
	char *danger;
	char *confirm;
};

/*
 * aik_audit_sanitize - today 语义净化：'\n' '\r' → 空格、限长截断。
 * （本地回退直写路径用，逐字节保持既有行为。）
 */
size_t aik_audit_sanitize(char *dst, size_t cap, const char *src);

/*
 * aik_audit_sanitize_wire - 报文版净化：全部控制字节（含 \t）→ 空格、
 * 限长截断。（socket 报文路径用：守护只收可打印 ASCII，治理面比
 * today 净化更严，但只影响 socket 行不影响回退行。）
 */
size_t aik_audit_sanitize_wire(char *dst, size_t cap, const char *src);

/*
 * aik_audit_line_build - 组一行审计（含行尾 \n）。buf/cap 由调用方给
 * （建议 AIK_AUDIT_LINE_CAP）。返回 snprintf 语义的长度（>0 可写）。
 */
int aik_audit_line_build(char *buf, size_t cap,
			 const struct aik_audit_fields *f);

/*
 * aik_audit_payload_encode - 内容六字段 → 单个报文（不含 NUL 的返回串
 * 长度；负值=缓冲不足）。值过 aik_audit_sanitize_wire + %xx 转义。
 */
int aik_audit_payload_encode(char *buf, size_t cap,
			     const char *tool, const char *args,
			     const char *result, const char *lease,
			     const char *danger, const char *confirm);

/*
 * aik_audit_payload_decode - 守护侧校验+解码。pkt/len 为原始报文；
 * scratch/scratch_cap 存放解出的各值；*out 指向 scratch 内字段。
 * 返回 0=合法；-1=拒收（结构/白名单/身份键/转义/长度/字节任一不符）。
 */
int aik_audit_payload_decode(const char *pkt, size_t len,
			     char *scratch, size_t scratch_cap,
			     struct aik_audit_msg *out);

/*
 * aik_audit_cred_absent - 判「这个数据报没有可信的发送方凭据」。内核只
 * 在接收套接字当时带着 SO_PASSCRED 时才把发送方凭据附在数据报上；套接
 * 字由 systemd 先建（socket activation）时，守护起来之前排队的报文没有
 * 凭据，recvmsg 的 SCM_CREDENTIALS 交出来是 pid=0、uid/gid=溢出值
 * （AIK_AUDIT_OVERFLOW_ID）——凭据整体不可信，调用方须整行丢弃（身份
 * 是假的审计行比丢一行更坏）。两种照收的区分：真实 nobody 进程 uid 虽
 * 是溢出值但 pid 真实非 0；别的 PID 命名空间里进程的 pid 交上来也是 0
 * 但 uid 是真实数值。cr==NULL（recvmsg 完全没有控制消息）同判「没有
 * 凭据」，守护两条路径合一个出口。返回 1=没有可信凭据；0=凭据可信。
 */
/*
 * 形参类型前置声明：glibc 要 _GNU_SOURCE 才由 <sys/socket.h> 交出
 * struct ucred 的定义；这里只声明名字（不完整类型足够做形参），包含方
 * 不必为此先定义 _GNU_SOURCE。需要取 cr->pid 等字段的调用方（守护、
 * audit_line.c、测试）在自己的编译单元里定义 _GNU_SOURCE 拿到定义。
 */
struct ucred;
int aik_audit_cred_absent(const struct ucred *cr);

/*
 * aik_audit_try_send_to - 发送内容报文到指定 socket 路径（测试夹具用）。
 * 返回 0=已投递；-1=不可达/失败/超限（调用方回退本地写）。不打 stderr。
 */
int aik_audit_try_send_to(const char *path, const char *tool,
			  const char *args, const char *result,
			  const char *lease, const char *danger,
			  const char *confirm);

/*
 * aik_audit_try_send - 发送到出缺省 socket 路径。语义同上；与
 * aik_audit_try_send_to 的差别仅在失败时按进程一次性向 stderr 提示
 * 「审计服务不可达，已本地落盘」（G-10：每进程仅一条）。
 */
int aik_audit_try_send(const char *tool, const char *args,
		       const char *result, const char *lease,
		       const char *danger, const char *confirm);

#endif /* AIK_AUDIT_LINE_H */
