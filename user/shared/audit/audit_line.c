/* SPDX-License-Identifier: GPL-2.0 */
/*
 * audit/audit_line.c - 审计行组装 + 守护报文编解码 + 客户端发送
 * （CON-02(g) 线 G；契约见 audit/audit_line.h 头注）。
 *
 * 三方共用：
 *   - ai_policy_audit_ex（policy 闸门全量）/ nl_audit_write（netlink 写
 *     子命令）/ sysctl 审计（executor）——组行 + 发送 + 失败回退本地写；
 *   - aik-auditd——报文解码校验 + 组行（含 src_* 来源尾段）。
 *
 * 纯 libc；不做 passwd/NSS 调用（静态链接约束）。
 */
#define _GNU_SOURCE		/* SOCK_NONBLOCK/SOCK_CLOEXEC */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "audit/audit_line.h"

/* ---- 净化 ---- */

size_t aik_audit_sanitize(char *dst, size_t cap, const char *src)
{
	size_t j = 0;

	if (!cap)
		return 0;
	for (size_t i = 0; src && src[i] && j + 1 < cap; i++)
		dst[j++] = (src[i] == '\n' || src[i] == '\r') ? ' ' : src[i];
	dst[j] = '\0';
	return j;
}

size_t aik_audit_sanitize_wire(char *dst, size_t cap, const char *src)
{
	size_t j = 0;

	if (!cap)
		return 0;
	for (size_t i = 0; src && src[i] && j + 1 < cap; i++) {
		unsigned char c = (unsigned char)src[i];

		/* 报文只收可打印 ASCII：控制字节（含 \t、\n、\r、0x7f）压空格 */
		dst[j++] = (c < 0x20 || c == 0x7f) ? ' ' : src[i];
	}
	dst[j] = '\0';
	return j;
}

/* ---- 组行 ---- */

int aik_audit_line_build(char *buf, size_t cap,
			 const struct aik_audit_fields *f)
{
	int n;
	const char *src_exe;

	if (!buf || cap == 0 || !f || !f->ts || !f->user || !f->mode)
		return -1;

	n = snprintf(buf, cap,
		     "%s uid=%u user=%s mode=%s tool=%s args=%s result=%s"
		     " lease=%s danger=%s confirm=%s",
		     f->ts, f->uid, f->user, f->mode,
		     f->tool ? f->tool : "-",
		     f->args ? f->args : "-",
		     f->result ? f->result : "?",
		     f->lease ? f->lease : "-",
		     f->danger ? f->danger : "-",
		     f->confirm ? f->confirm : "none");
	if (n <= 0 || (size_t)n >= cap)
		return n;	/* snprintf 语义照旧（含截断） */

	if (f->src_pid >= 0) {
		src_exe = (f->src_exe && f->src_exe[0]) ? f->src_exe : "-";
		n += snprintf(buf + n, cap - (size_t)n, " src_pid=%ld src_exe=%s",
			      f->src_pid, src_exe);
		if (n <= 0 || (size_t)n >= cap)
			return n;
	}
	n += snprintf(buf + n, cap - (size_t)n, "\n");
	return n;
}

/* ---- 报文编码 ---- */

/* 值转义：'%'→%25、' '→%20，其余字节原样。返回写入长度或 -1（不足）。 */
static int wire_escape(char *dst, size_t cap, const char *src)
{
	size_t j = 0;

	for (size_t i = 0; src && src[i]; i++) {
		if (src[i] == '%') {
			if (j + 3 >= cap)
				return -1;
			dst[j++] = '%'; dst[j++] = '2'; dst[j++] = '5';
		} else if (src[i] == ' ') {
			if (j + 3 >= cap)
				return -1;
			dst[j++] = '%'; dst[j++] = '2'; dst[j++] = '0';
		} else {
			if (j + 1 >= cap)
				return -1;
			dst[j++] = src[i];
		}
	}
	dst[j] = '\0';
	return (int)j;
}

int aik_audit_payload_encode(char *buf, size_t cap,
			     const char *tool, const char *args,
			     const char *result, const char *lease,
			     const char *danger, const char *confirm)
{
	char v_tool[AIK_AUDIT_TOOL_CAP];
	char v_args[AIK_AUDIT_ARGS_CAP];
	char v_result[AIK_AUDIT_RESULT_CAP];
	char v_lease[AIK_AUDIT_LEASE_CAP];
	char v_danger[AIK_AUDIT_DANGER_CAP];
	char v_confirm[AIK_AUDIT_CONFIRM_CAP];
	char e_tool[AIK_AUDIT_TOOL_CAP * 3];
	char e_args[AIK_AUDIT_ARGS_CAP * 3];
	char e_result[AIK_AUDIT_RESULT_CAP * 3];
	char e_lease[AIK_AUDIT_LEASE_CAP * 3];
	char e_danger[AIK_AUDIT_DANGER_CAP * 3];
	char e_confirm[AIK_AUDIT_CONFIRM_CAP * 3];

	aik_audit_sanitize_wire(v_tool, sizeof(v_tool), tool);
	aik_audit_sanitize_wire(v_args, sizeof(v_args), args);
	aik_audit_sanitize_wire(v_result, sizeof(v_result), result);
	aik_audit_sanitize_wire(v_lease, sizeof(v_lease), lease);
	aik_audit_sanitize_wire(v_danger, sizeof(v_danger), danger);
	aik_audit_sanitize_wire(v_confirm, sizeof(v_confirm), confirm);
	if (wire_escape(e_tool, sizeof(e_tool), v_tool) < 0 ||
	    wire_escape(e_args, sizeof(e_args), v_args) < 0 ||
	    wire_escape(e_result, sizeof(e_result), v_result) < 0 ||
	    wire_escape(e_lease, sizeof(e_lease), v_lease) < 0 ||
	    wire_escape(e_danger, sizeof(e_danger), v_danger) < 0 ||
	    wire_escape(e_confirm, sizeof(e_confirm), v_confirm) < 0)
		return -1;
	return snprintf(buf, cap,
			"tool=%s args=%s result=%s lease=%s danger=%s confirm=%s",
			e_tool, e_args, e_result, e_lease, e_danger, e_confirm);
}

/* ---- 报文解码（守护侧校验） ---- */

/*
 * 白名单键恰六个、各一次；任何白名单外的键（含 uid=/user=/mode= 等
 * 身份键——today 行里虽有同名键，但报文里出现即视为伪造尝试）整包拒收。
 */
static const char *const WIRE_KEYS[] = {
	"tool", "args", "result", "lease", "danger", "confirm"
};
#define WIRE_KEY_N (sizeof(WIRE_KEYS) / sizeof(WIRE_KEYS[0]))

static int wire_unescape(char *dst, size_t cap, const char *src, size_t n)
{
	size_t j = 0;

	for (size_t i = 0; i < n; i++) {
		if (src[i] != '%') {
			if (j + 1 >= cap)
				return -1;
			dst[j++] = src[i];
			continue;
		}
		if (i + 2 >= n) {
			/* 尾部残缺 % / %x：客户端不会产出，一律拒收 */
			return -1;
		}
		/* 转义分支同样先查容量（R-G-3：普通字节恰好填到 cap-1 后跟
		 * %25 时，无检查会把 dst[j]='\0' 写到 dst[cap] 越界） */
		if (j + 1 >= cap)
			return -1;
		if (src[i + 1] == '2' && src[i + 2] == '5') {
			dst[j++] = '%';
		} else if (src[i + 1] == '2' && src[i + 2] == '0') {
			dst[j++] = ' ';
		} else {
			return -1;
		}
		i += 2;
	}
	/* j ≤ cap-1 由各分支写入前检查保证；结尾 NUL 落在界内 */
	dst[j] = '\0';
	return (int)j;
}

int aik_audit_payload_decode(const char *pkt, size_t len,
			     char *scratch, size_t scratch_cap,
			     struct aik_audit_msg *out)
{
	char key[32];
	size_t off = 0;
	int seen[8];

	memset(seen, 0, sizeof(seen));
	memset(out, 0, sizeof(*out));

	if (!pkt || len < 1 || len > AIK_AUDIT_DGRAM_MAX || !scratch ||
	    scratch_cap == 0)
		return -1;
	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)pkt[i];

		/* 只拒控制字节与 DEL；0x80-0xff 放行（UTF-8 中文内容——
		 * R-G-1：拒则含中文的审计行会被守护静默丢弃） */
		if (c < 0x20 || c == 0x7f)
			return -1;
	}

	/* 恰六个空分 token；每个 token 首个 '=' 前为键名 */
	int ntok = 0;
	while (off <= len) {
		size_t start = off;
		size_t end = start;

		while (end < len && pkt[end] != ' ')
			end++;
		ntok++;
		{
			size_t klen = 0;
			int keyidx = -1;

			while (klen < end - start && pkt[start + klen] != '=')
				klen++;
			if (klen == 0 || klen >= sizeof(key) ||
			    klen == end - start)
				return -1;	/* 无 '=' 或键名过长 */
			memcpy(key, pkt + start, klen);
			key[klen] = '\0';
			for (size_t k = 0; k < WIRE_KEY_N; k++) {
				if (strcmp(key, WIRE_KEYS[k]) == 0) {
					keyidx = (int)k;
					break;
				}
			}
			if (keyidx < 0 || seen[keyidx])
				return -1;	/* 白名单外（含身份键）/重复键 */
			seen[keyidx] = 1;
			/* 值解转义进 scratch */
			{
				char **target;

				target = (keyidx == 0) ? &out->tool :
					 (keyidx == 1) ? &out->args :
					 (keyidx == 2) ? &out->result :
					 (keyidx == 3) ? &out->lease :
					 (keyidx == 4) ? &out->danger :
							&out->confirm;
				if (wire_unescape(scratch, scratch_cap,
						  pkt + start + klen + 1,
						  end - start - klen - 1) < 0)
					return -1;
				*target = scratch;
				scratch += strlen(scratch) + 1;
				scratch_cap -= strlen(*target) + 1;
			}
		}
		if (end >= len)
			break;
		off = end + 1;
		if (off > len)
			return -1;	/* 尾随空格 → 空 token */
	}
	if (ntok != (int)WIRE_KEY_N)
		return -1;
	for (size_t k = 0; k < WIRE_KEY_N; k++)
		if (!seen[k])
			return -1;
	/* 未出现的字段槽位补空串（理论上不可达——前面已查 seen 全 1） */
	if (!out->tool) out->tool = (char *)"";
	if (!out->args) out->args = (char *)"";
	if (!out->result) out->result = (char *)"";
	if (!out->lease) out->lease = (char *)"";
	if (!out->danger) out->danger = (char *)"";
	if (!out->confirm) out->confirm = (char *)"";
	return 0;
}

/* ---- 守护侧凭据判定 ---- */

int aik_audit_cred_absent(const struct ucred *cr)
{
	if (!cr)
		return 1;	/* recvmsg 完全没有控制消息=没有凭据 */
	/*
	 * 内核只在接收套接字当时带着 SO_PASSCRED 时才把发送方凭据附在
	 * 数据报上（SCM_CREDENTIALS 按收包时刻的套接字标志交出，收包
	 * 套接字没带标志时交的是 pid=0、uid/gid 取溢出值）。套接字激活
	 * 的套接字由 systemd 先建好，守护起来之前排队的报文正是这样交
	 * 上来的——凭据整体不可信，调用方（守护）整行丢弃：一行身份是
	 * 假的审计比没有更坏；套接字单元带 PassCredentials=yes 后，开机
	 * 那一瞬排队的行本来就带凭据，不会被丢。两种形态不像它：真实
	 * nobody 进程 pid 非 0（uid 恰是溢出值）；别的 PID 命名空间里
	 * 的进程 pid 交上来也是 0 但 uid 是真实数值——都照收。
	 */
	return cr->pid == 0 &&
	       (uid_t)cr->uid == (uid_t)AIK_AUDIT_OVERFLOW_ID &&
	       (gid_t)cr->gid == (gid_t)AIK_AUDIT_OVERFLOW_ID;
}

/* ---- 客户端发送 ---- */

static int send_packet(const char *path, const char *pkt, size_t len)
{
	struct sockaddr_un sun;
	int fd;
	ssize_t r;

	if (!path || !path[0] || strlen(path) >= sizeof(sun.sun_path))
		return -1;
	fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	memset(&sun, 0, sizeof(sun));
	sun.sun_family = AF_UNIX;
	memcpy(sun.sun_path, path, strlen(path) + 1);
	r = sendto(fd, pkt, len, 0, (struct sockaddr *)&sun, sizeof(sun));
	close(fd);
	return (r == (ssize_t)len) ? 0 : -1;
}

/* 字段是否超本字段 wire 容量（会被截断→拒绝投递，回退本地写=与 today
 * 本地行同截断口径，行不静默变形） */
static int field_oversize(const char *s, size_t cap)
{
	return s && strlen(s) >= cap;
}

int aik_audit_try_send_to(const char *path, const char *tool,
			  const char *args, const char *result,
			  const char *lease, const char *danger,
			  const char *confirm)
{
	char pkt[AIK_AUDIT_DGRAM_MAX];
	char scratch[AIK_AUDIT_DGRAM_MAX];
	struct aik_audit_msg m;
	int n;

	/* 发送前自检（R-G-2）：任一字段超 wire 容量（=编码会截断）即拒绝
	 * 投递，调用方回退本地写 */
	if (field_oversize(tool, AIK_AUDIT_TOOL_CAP) ||
	    field_oversize(args, AIK_AUDIT_ARGS_CAP) ||
	    field_oversize(result, AIK_AUDIT_RESULT_CAP) ||
	    field_oversize(lease, AIK_AUDIT_LEASE_CAP) ||
	    field_oversize(danger, AIK_AUDIT_DANGER_CAP) ||
	    field_oversize(confirm, AIK_AUDIT_CONFIRM_CAP))
		return -1;
	n = aik_audit_payload_encode(pkt, sizeof(pkt), tool, args, result,
				     lease, danger, confirm);
	if (n <= 0)
		return -1;	/* 组包失败=超限同径：回退 */
	/* snprintf 截断时 n == cap：发出去的是变形包，拒绝（R-G-2b） */
	if ((size_t)n >= sizeof(pkt))
		return -1;
	/* 客户端按守护同款校验自检（R-G-2a）：确保「客户端认为发出成功」
	 * 的包守护一定收——两端校验不一致时宁可回退本地写 */
	if (aik_audit_payload_decode(pkt, (size_t)n, scratch, sizeof(scratch),
				     &m) != 0)
		return -1;
	return send_packet(path, pkt, (size_t)n);
}

int aik_audit_try_send(const char *tool, const char *args,
		       const char *result, const char *lease,
		       const char *danger, const char *confirm)
{
	static int hinted;	/* 每进程仅一条 stderr 提示（G-10） */
	int rc = aik_audit_try_send_to(AIK_AUDIT_SOCKET_DEFAULT, tool, args,
				       result, lease, danger, confirm);

	if (rc != 0 && !hinted) {
		hinted = 1;
		/*
		 * TTY 面抑制（对 G-10 字面的一处实现取舍，如实）：occ TUI
		 * 的 stderr 直接进终端备用屏——打印即污染界面字节流且用户
		 * 根本看不见；故提示仅对非 TTY 面（occ -p 管道/脚本/服务化
		 * 调用）按每进程一条打出。TUI 用户面由回退本身保证审计不丢
		 * （行照写 ~/.aikernel/audit.log）。
		 */
		if (!isatty(STDERR_FILENO))
			fprintf(stderr,
				"aik-auditd: audit service unreachable, audit line written locally instead (this notice appears only once per process)\n");
	}
	return rc;
}
