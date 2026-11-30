/* SPDX-License-Identifier: GPL-2.0 */
/*
 * read_tools.h - B4 §A：15 件宿主只读系统工具（OCC_READ_TOOLS 旗控）
 *
 * 工具集（全 R；名字见 occ_tools.h 的 OCC_T_*）：
 *   service_status  systemctl list-units/show/list-timers（只读动词）
 *   log_query       journalctl -o json / dmesg / 白名单日志文件
 *   process_list    纯 /proc 聚合（不调 ps/top）
 *   disk_usage      df -P -k / du -x -d -k -- / lstat / /proc/mounts
 *   pkg_status      dpkg-query -W/-s / apt list --upgradable / apt-cache policy
 *   session_list    loginctl list-sessions/show-session
 *   boot_status     /proc/cmdline + /boot 槽位 + systemd-analyze
 *   firewall_status nft -j list ruleset / /etc/nftables.conf
 *   time_status     timedatectl show/timesync-status + /etc/timezone
 *   cgroup_status   /sys/fs/cgroup 只读聚合
 *   upgrade_status  aik-upgrade status（只读 verb）+ /boot 槽位 + 日志尾部
 *   conntrack_list  /proc/net/nf_conntrack（可选 conntrack -L 回退）
 *   file_hash       流式 SHA-256（O_NOFOLLOW；拒绝敏感路径面）
 *   policy_status   aikctl policy get --json（删 unparsed[].raw）
 *   audit_status    /proc/ai/audit 首行 + /sys/kernel/ai/chain/<node>
 *
 * 统一 JSON 信封 aik-read/1：
 *   成功 {"schema":"aik-read/1","ok":true,"tool":"<name>","data":{...},
 *         "meta":{"source","identity","count","truncated","bytes","dur_ms"}}
 *   失败 {"schema":"aik-read/1","ok":false,"tool":"<name>",
 *         "error":{"code","message"},"meta":{...}}（失败时无 data）
 * 工具内部硬上限 OCC_READ_JSON_MAX=6000B：超限裁剪数组/字符串、置
 * meta.truncated=true 后重新序列化——绝不输出半截/非法 JSON，也不让
 * 外层 occ_obuf（8KB）截出半截。meta.bytes=截断前全文序列化字节。
 *
 * 宿主只读 exec（read_tools.c 内部 read_exec）：固定 argv、fork+execv
 * 绝对路径（不用 execvp/PATH）、无 shell、stdout/stderr 双管道、
 * poll+截止时间、超时 kill(-pid,SIGKILL) 整组、waitpid、stdout 上限
 * OCC_READ_EXEC_MAX=256KB、O_CLOEXEC；stderr 尾部脱敏后 ≤256B 进
 * error.message。缺失/不可执行 E_NOT_FOUND，权限 E_PERM，超时
 * E_TIMEOUT，非零退出 E_EXEC——绝不空成功。
 *
 * 测试接缝（仅 -DOCC_READ_TEST 编译的测试对象启用；生产二进制无此
 * 接口、行为不变）：
 *   occ_read_test_set_exec_hook(h)  注入 read_exec 行为（argv/输出/
 *                                   退出码/超时/权限失败），生产不认环境
 *                                   变量、不可改写 read_exec；
 *   occ_read_test_set_root_prefix(p) 给所有固定根路径（/proc、/sys、
 *                                   /etc、/boot、/var/log、/usr/bin、
 *                                   /usr/sbin、/usr/local/bin、/usr/local/sbin、/run/log）
 *                                   加测试前缀 p；空串=生产行为；
 *   occ_read_test_reset()           复位上述两项。
 * 生产代码不让任何环境变量改写这些根路径。
 */
#ifndef OCC_READ_TOOLS_H
#define OCC_READ_TOOLS_H

#include <stddef.h>

#include "occ_tools.h"		/* occ_tool_def / occ_tool_ctx / OCC_T_* */

/* 工具内部 JSON 硬上限（字节）：低于外层 occ_obuf 8KB，留余量防半截。 */
#define OCC_READ_JSON_MAX 6000
/* read_exec stdout 上限（字节）：超限 E_TOO_LARGE。 */
#define OCC_READ_EXEC_MAX 262144
/* 宿主命令固定超时（毫秒）。 */
#define OCC_READ_TIMEOUT_MS 10000
/* 错误消息/字符串硬上限。 */
#define OCC_READ_MSG_MAX 512

/* 15 件定义（静态数组，恒 15；顺序=§A.1–A.15，尾件 audit_status）。 */
const occ_tool_def *occ_read_tool_defs(size_t *n);

/* 名字是否属于 15 件（纯名字表；开关/容量判定在 tools.c）。 */
int occ_read_tool_known(const char *name);

/* 执行一次（name 已由调用方校验；args_json NULL/空按 {}）。成功与失败
 * 都返回堆文本（调用方 free；NUL 结尾），rc 0=success/ok=true，-1=
 * 失败/ok=false。绝不空成功：任何缺失节点/命令/权限都落 error 信封。 */
int occ_read_tool_exec(const occ_tool_ctx *ctx, const char *name,
		       const char *args_json, char **out_text);

#ifdef OCC_READ_TEST
/*
 * 测试注入：read_exec 钩子签名与 read_exec 同形，额外 errout 收子进程
 * stderr（脱敏进 error.message 用）。返回 0=执行完成（*exit_code /
 * *timed_out 有效）、-1=spawn 失败（errno 有效）、-2=输出超上限、
 * -3=超时（等价 *timed_out=1）。仅测试对象（-DOCC_READ_TEST）导出。
 */
typedef int (*occ_read_test_exec_hook)(const char *const argv[],
				       long long timeout_ms, size_t out_cap,
				       char **out, size_t *out_len,
				       int *exit_code, int *timed_out,
				       char *err, size_t err_cap,
				       char *errout, size_t errout_cap);
void occ_read_test_set_exec_hook(occ_read_test_exec_hook h);
void occ_read_test_set_root_prefix(const char *prefix);
void occ_read_test_reset(void);
/* R1：直连真 read_exec（不经 hook；fork/execv/管道/超时/waitpid 全真）。
 * 仅供 -DOCC_READ_TEST 测试对象，生产二进制不导出。 */
int occ_read_test_exec_real(const char *const argv[], long long timeout_ms,
			    size_t out_cap, char **out, size_t *out_len,
			    int *exit_code, int *timed_out, char *err,
			    size_t err_cap);
#endif /* OCC_READ_TEST */

#endif /* OCC_READ_TOOLS_H */
