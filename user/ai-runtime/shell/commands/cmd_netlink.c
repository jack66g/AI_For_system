/* SPDX-License-Identifier: GPL-2.0 */
/*
 * cmd_netlink.c - netlink 命令实现
 *
 * NETLINK_AI（协议族 31）用户态通道：让 AI 直接对内核下指令/读遥测。
 *
 *   netlink sense [all|<cpu>] [count] [raw|human]
 *       - AI_CMD_SENSE：拉取内核 AI 遥测记录（无权限要求）
 *   netlink act <domain> <decision_type> [confidence] [hexdata]
 *       - AI_CMD_ACT：下发决策指令（需 CAP_SYS_ADMIN，交互确认）
 *   netlink act2 <domain> <decision_type> [confidence] [hexdata] [k=v ...]
 *       - AI_CMD_ACT2（K1 D1）：nlattr 载荷，携带统一 trace_id/intent
 *         等元数据（需 CAP_SYS_ADMIN，交互确认）。k: param=<参数名>（
 *         必填）、trace_id=0x<hex>:0x<hex>（键名 trace/trace_id 等价）、
 *         intent= parent= agent= expected= ver= trig_evid=
 *   netlink act2batch <param=value[:pid] ...> [k=v ...]
 *       - AI_CMD_ACT_BATCH（K2 D1/D9）：批量事务（嵌套 nlattr，一个
 *         decision_id，任一项失败整体回滚）。元组 param=value[:pid]
 *         （1-27 个，重复 param 拒收）；k: rollback_ms= trace_id=
 *         intent= agent=（batch 无 expected）。需 CAP_SYS_ADMIN，
 *         交互确认；blast radius 超阈内核拒（回显 token——重试带
 *         confirm_token 走 HTTP /act ops）
 *   netlink confirm <decision_id>
 *       - 写 /sys/kernel/ai/policy/confirm（K2 D5：取消 pending 自动
 *         回滚；已回滚返回 ENOENT）
 *   netlink reg
 *       - AI_CMD_REG：登记本进程 portid（需 CAP_SYS_ADMIN，内核幂等去重）
 *
 * 协议与传输实现在 runtime/netlink/ai_netlink_client.c；
 * 输出风格对齐 cmd_status.c / cmd_network.c。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "ai_shell.h"
#include "ai_commands.h"
#include "ai_lang.h"
#include "audit/audit_line.h"	/* CON-02(g)：组行+守护发送（共享件） */
#include "netlink/ai_netlink_client.h"

/*
 * ---- B5-3：固定面与发送前审计（纯函数；NL_CTRL_PARSE_ONLY 供单测直链） --
 *
 * 固定面：act/act2 的 domain、param 与 act2batch 的每个 tuple 必须在发送前
 * 命中 /proc/ai/control 的已知项；读不到该文件 = 拒绝（fail-closed，不猜）。
 * 解析器是纯函数（输入 control 文本，输出名字/域集合），fixture 单测覆盖。
 *
 * 审计：五个写子命令在决策/下发处写一行到 $HOME/.aikernel/audit.log
 * （0600），字段与 policy 审计同名列：
 *   uid= user= mode=netlink tool= args= result= lease=- danger=D3+ confirm=
 * 审计写失败只在 stderr 明示“审计不可写”，不阻塞发送。
 *
 * 说明：shell 不直接调 ai_policy_audit_ex——该接口的 mode 是枚举档位名
 * （privileged/confirmed/restricted），无法产出本规格要求的 mode=netlink；
 * 故在此按同名列格式本地写出（B5-3 汇报已登记该偏离）。
 */
#define AI_CONTROL_PROC "/proc/ai/control"
#define NL_CTRL_MAX_PARAMS 128
#define NL_CTRL_NAME_MAX 128

struct nl_control_set {
	size_t n;
	unsigned int domain[NL_CTRL_MAX_PARAMS];
	char name[NL_CTRL_MAX_PARAMS][NL_CTRL_NAME_MAX];
	unsigned long long domain_mask;
};

#if defined(NL_CTRL_PARSE_ONLY)
#define NL_TEST_API
/* 单测辅助：不透明集合对象的创建/释放（生产路径由 load 内部 calloc）。 */
struct nl_control_set *nl_control_new(void)
{
	return calloc(1, sizeof(struct nl_control_set));
}

void nl_control_free(struct nl_control_set *set)
{
	free(set);
}
#else
#define NL_TEST_API static
#endif

static int nl_ctrl_isspace(char c)
{
	return c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r';
}

/*
 * nl_control_parse_line - 解析一行 "<name> domain=<d> [real] min=.. max=..
 * current=.. default=.."（与 API 侧 api_parse_control_line 同文法）。
 * 返回 0=合法（name/domain 出参），-1=跳过。
 */
static int nl_control_parse_line(const char *line, char *name, size_t cap,
				 unsigned int *domain)
{
	static const char *const labels[4] = {
		"min=", "max=", "current=", "default="
	};
	const char *p = line;
	const char *start;
	char *end;
	size_t nlen;
	unsigned long long d;
	long long vals[4];
	int i;

	while (*p && nl_ctrl_isspace(*p))
		p++;
	if (!*p)
		return -1;
	start = p;
	while (*p && !nl_ctrl_isspace(*p))
		p++;
	nlen = (size_t)(p - start);
	if (nlen == 0 || nlen >= cap)
		return -1;
	if (!nl_ctrl_isspace(*p))
		return -1;
	while (nl_ctrl_isspace(*p))
		p++;
	if (strncmp(p, "domain=", 7) != 0)
		return -1;
	p += 7;
	if (*p < '0' || *p > '9')
		return -1;
	errno = 0;
	d = strtoul(p, &end, 10);
	if (errno != 0 || end == p || d > 63)
		return -1;
	p = end;
	if (!nl_ctrl_isspace(*p))
		return -1;
	while (nl_ctrl_isspace(*p))
		p++;
	if (strncmp(p, "[real]", 6) != 0)
		return -1;
	p += 6;
	for (i = 0; i < 4; i++) {
		size_t llen = strlen(labels[i]);

		if (!nl_ctrl_isspace(*p))
			return -1;
		while (nl_ctrl_isspace(*p))
			p++;
		if (strncmp(p, labels[i], llen) != 0)
			return -1;
		p += llen;
		if (!(*p == '-' || (*p >= '0' && *p <= '9')))
			return -1;
		errno = 0;
		vals[i] = strtoll(p, &end, 10);
		if (errno != 0 || end == p)
			return -1;
		p = end;
	}
	(void)vals;	/* 固定面只需要 name/domain；min/max/current/default 只做文法校验 */
	while (nl_ctrl_isspace(*p))
		p++;
	if (*p != '\0')
		return -1;

	memcpy(name, start, nlen);
	name[nlen] = '\0';
	*domain = (unsigned int)d;
	return 0;
}

/*
 * nl_control_parse - 纯函数：解析 /proc/ai/control 全文。
 * 返回 0=至少一条合法项；-1=文本为空/全部不合法（调用方必须 fail-closed）。
 */
NL_TEST_API int nl_control_parse(const char *text, struct nl_control_set *set)
{
	const char *p = text;

	memset(set, 0, sizeof(*set));
	if (!text || !*text)
		return -1;
	while (*p) {
		char line[512];
		const char *nl = strchr(p, '\n');
		size_t len = nl ? (size_t)(nl - p) : strlen(p);
		size_t i;
		char name[NL_CTRL_NAME_MAX];
		unsigned int dom;
		int dup = 0;

		if (len >= sizeof(line))
			len = sizeof(line) - 1;
		memcpy(line, p, len);
		line[len] = '\0';
		if (len > 0 && line[len - 1] == '\r')
			line[len - 1] = '\0';

		if (nl_control_parse_line(line, name, sizeof(name), &dom) == 0) {
			for (i = 0; i < set->n; i++) {
				if (strcmp(set->name[i], name) == 0) {
					dup = 1;
					break;
				}
			}
			if (!dup && set->n < NL_CTRL_MAX_PARAMS) {
				snprintf(set->name[set->n],
					 sizeof(set->name[set->n]), "%s", name);
				set->domain[set->n] = dom;
				set->domain_mask |= 1ULL << dom;
				set->n++;
			}
		}
		if (!nl)
			break;
		p = nl + 1;
	}
	return set->n ? 0 : -1;
}

NL_TEST_API int nl_control_has_domain(const struct nl_control_set *set,
				      unsigned int domain)
{
	if (!set || domain > 63)
		return 0;
	return (set->domain_mask & (1ULL << domain)) != 0;
}

NL_TEST_API int nl_control_has_name(const struct nl_control_set *set,
				    const char *name)
{
	size_t i;

	if (!set || !name || !*name)
		return 0;
	for (i = 0; i < set->n; i++) {
		if (strcmp(set->name[i], name) == 0)
			return 1;
	}
	return 0;
}

/* 定向参数：名字命中且其 control 域与请求 domain 一致（act2 固定面）。 */
NL_TEST_API int nl_control_has_param(const struct nl_control_set *set,
				     unsigned int domain, const char *name)
{
	size_t i;

	if (!set || !name || !*name)
		return 0;
	for (i = 0; i < set->n; i++) {
		if (set->domain[i] == domain &&
		    strcmp(set->name[i], name) == 0)
			return 1;
	}
	return 0;
}

/* 审计参数值清洗：只保留 [A-Za-z0-9._:-+]，其余替换 '_'（防换行/分号注入）。 */
static void nl_audit_sanitize(const char *in, char *out, size_t cap)
{
	size_t i = 0;

	if (!cap)
		return;
	if (!in)
		in = "-";
	for (; *in && i + 1 < cap; in++) {
		unsigned char c = (unsigned char)*in;

		if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
		    (c >= 'A' && c <= 'Z') || c == '.' || c == '_' ||
		    c == '-' || c == ':' || c == '+')
			out[i++] = (char)c;
		else
			out[i++] = '_';
	}
	out[i] = '\0';
}

/* args=op=<sub>;domain=<d>;param=<p>;n=<count>（domain<0 记 "-"）。 */
NL_TEST_API void nl_audit_build_args(char *buf, size_t cap, const char *op,
				     int domain, const char *param,
				     size_t n)
{
	char pbuf[64];

	nl_audit_sanitize(param, pbuf, sizeof(pbuf));
	if (domain >= 0)
		snprintf(buf, cap, "op=%s;domain=%d;param=%s;n=%zu",
			 op ? op : "-", domain, pbuf, n);
	else
		snprintf(buf, cap, "op=%s;domain=-;param=%s;n=%zu",
			 op ? op : "-", pbuf, n);
}

/*
 * nl_audit_format - 行组样转调共享 aik_audit_line_build（CON-02(g) 线 G
 * 单点格式）；本族固定 mode=netlink、lease=-、danger=D3+、无 src_* 尾段，
 * 产出与既有直拼格式逐字节相同。
 */
NL_TEST_API int nl_audit_format(char *buf, size_t cap, const char *ts,
				unsigned int uid, const char *user,
				const char *tool, const char *args,
				const char *result, const char *confirm)
{
	struct aik_audit_fields f;

	memset(&f, 0, sizeof(f));
	f.ts = ts;
	f.uid = uid;
	f.user = user;
	f.mode = "netlink";
	f.tool = tool;
	f.args = args;
	f.result = result;
	f.lease = "-";
	f.danger = "D3+";
	f.confirm = confirm;
	f.src_pid = -1;
	f.src_exe = NULL;
	return aik_audit_line_build(buf, cap, &f);
}

static void nl_audit_user(char *buf, size_t cap, unsigned int uid)
{
	struct passwd pwd;
	struct passwd *res = NULL;
	char tmp[1024];

	if (getpwuid_r((uid_t)uid, &pwd, tmp, sizeof(tmp), &res) == 0 &&
	    res && res->pw_name)
		snprintf(buf, cap, "%s", res->pw_name);
	else
		snprintf(buf, cap, "uid:%u", uid);
}

static const char *nl_audit_home(void)
{
	const char *home = getenv("HOME");
	struct passwd pwd;
	struct passwd *res = NULL;
	static char tmp[1024];

	if (home && *home)
		return home;
	if (getpwuid_r(getuid(), &pwd, tmp, sizeof(tmp), &res) == 0 &&
	    res && res->pw_dir)
		return res->pw_dir;
	return NULL;
}

/*
 * nl_audit_write - 写一行审计（CON-02(g) 线 G：先投递 aik-auditd 正式
 * 账本；不可达/失败时回退按今天的方式写 $HOME/.aikernel/audit.log
 * （0600，flock 防交错）。两路行组样都走共享 aik_audit_line_build，
 * 回退行与今天 nl_audit_format 产出逐字节相同（UTC 时间戳、
 * mode=netlink、lease=- danger=D3+ 原样保留）。
 * 返回 0=成功；-1=失败（stderr 明示“审计不可写”，调用方不得因此阻塞发送）。
 */
NL_TEST_API int nl_audit_write(const char *tool, const char *args,
			       const char *result, const char *confirm)
{
	char dir[4096];
	char path[4200];
	char ts[40];
	char user[96];
	char line[1024];
	const char *home = nl_audit_home();
	struct tm tm;
	time_t t;
	int fd;
	int rc = 0;
	size_t len;
	int n;
	unsigned int uid = (unsigned int)getuid();

	/* 组行（守护行与回退行同字节；ts 用本族今天的 UTC 口径） */
	t = time(NULL);
	gmtime_r(&t, &tm);
	strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S+0000", &tm);
	nl_audit_user(user, sizeof(user), uid);
	n = nl_audit_format(line, sizeof(line), ts, uid, user,
			    tool, args, result, confirm);

	/* 正式面：投递守护（内容字段；身份由守护按凭据重算） */
	if (aik_audit_try_send(tool, args, result, "-", "D3+", confirm) == 0)
		return 0;

	/* 回退路径（=今天的代码路径）：本地写家文件 */
	if (!home || !*home) {
		fprintf(stderr,
			"审计不可写：无法确定 HOME，跳过 %s 审计行\n", tool);
		return -1;
	}
	snprintf(dir, sizeof(dir), "%s/.aikernel", home);
	if (mkdir(dir, 0700) != 0 && errno != EEXIST) {
		fprintf(stderr, "审计不可写：mkdir %s 失败（%s）\n",
			dir, strerror(errno));
		return -1;
	}
	snprintf(path, sizeof(path), "%s/audit.log", dir);

	fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
	if (fd < 0) {
		fprintf(stderr, "审计不可写：open %s 失败（%s）\n",
			path, strerror(errno));
		return -1;
	}
	(void)flock(fd, LOCK_EX);
	len = (size_t)(n > 0 ? n : 0);
	if (n > 0 && write(fd, line, len) != (ssize_t)len) {
		fprintf(stderr, "审计不可写：write %s 失败（%s）\n",
			path, strerror(errno));
		rc = -1;
	}
	(void)flock(fd, LOCK_UN);
	close(fd);
	return rc;
}

/*
 * nl_confirm_read - 本地 y/N 确认（B5-3 非 tty fail-closed）。
 * 返回 1=确认，0=拒绝/EOF，-1=stdin 不是终端（已写 stderr 提示）。
 */
NL_TEST_API int nl_confirm_read(char *buf, size_t cap)
{
	if (!isatty(STDIN_FILENO)) {
		fprintf(stderr, "stdin 不是终端，已拒绝（fail-closed）\n");
		return -1;
	}
	if (!buf || cap == 0 || !fgets(buf, (int)cap, stdin))
		return 0;
	return (buf[0] == 'y' || buf[0] == 'Y') ? 1 : 0;
}

/* -EACCES/-EPERM 的权限诚实追加行（B5-3 §5.1）。 */
NL_TEST_API const char *nl_cap_hint(int kern_err)
{
	if (kern_err == EACCES || kern_err == EPERM)
		return "需要 CAP_SYS_ADMIN（root）；非 root 无法执行，未做任何修改";
	return NULL;
}

/*
 * nl_control_load_from - 从指定路径读固定面集合（生产传 /proc/ai/control；
 * 单测传 fixture 文件/不存在路径）。
 * 返回 0=成功（*out 由调用方 free）；-1=读不到/无合法项（调用方必须拒绝）。
 */
NL_TEST_API int nl_control_load_from(const char *path,
				     struct nl_control_set **out)
{
	const size_t cap = 65536;
	char *buf;
	size_t used = 0;
	int fd;
	int rc = -1;

	*out = NULL;
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	buf = malloc(cap);
	if (!buf) {
		close(fd);
		return -1;
	}
	while (used + 1 < cap) {
		ssize_t n = read(fd, buf + used, cap - 1 - used);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			goto out;
		}
		if (n == 0)
			break;
		used += (size_t)n;
	}
	buf[used] = '\0';
	{
		struct nl_control_set *set = calloc(1, sizeof(*set));

		if (!set)
			goto out;
		if (nl_control_parse(buf, set) == 0) {
			*out = set;
			rc = 0;
		} else {
			free(set);
		}
	}
out:
	free(buf);
	close(fd);
	return rc;
}

#ifndef NL_CTRL_PARSE_ONLY
/* 生产入口：固定面唯一真源 /proc/ai/control。 */
static int nl_control_load(struct nl_control_set **out)
{
	return nl_control_load_from(AI_CONTROL_PROC, out);
}

/* 决策域名称（对齐 AIKernel/core/ai_policy.h enum ai_policy_domain 0~12） */
static const char *const domain_names[] = {
    "general", "sched", "mm", "io", "net", "security", "power",
    "vfs", "interrupt", "lock", "time", "virt", "proc",
};

static const char *domain_name(__u32 domain)
{
    if (domain <= AI_NL_DOMAIN_MAX)
        return domain_names[domain];
    return "?";
}

static void netlink_usage(void)
{
    printf("Usage:\n");
    printf("  netlink sense [all|<cpu>] [count] [raw|human]");
    printf("%s", tr(TR_NL_HELP_SENSE));
    printf("  netlink act <domain> <decision_type> [confidence] [hexdata]\n");
    printf("%s", tr(TR_NL_HELP_ACT));
    printf("  netlink act2 <domain> <decision_type> [confidence] [hexdata]"
           " [k=v ...]\n");
    printf("                                                  下发决策指令"
           " v2：nlattr 载荷（需 CAP_SYS_ADMIN）\n");
    printf("                                                  k: param=<内核"
           "参数名>(必填) trace_id=0x<hex>:0x<hex>\n"
           "                                                  "
           "intent= parent= agent= expected= ver= trig_evid=\n");
    printf("  netlink act2batch <param=value[:pid] ...> [k=v ...]\n");
    printf("                                                  批量事务"
           "（K2：一个 decision_id，失败整体回滚；需 CAP_SYS_ADMIN）\n");
    printf("                                                  元组: "
           "param=value[:pid]（1-27 个）；k: rollback_ms= trace_id="
           "intent= agent=\n");
    printf("  netlink confirm <decision_id>                   确认决策"
           "（取消 pending 自动回滚；写 /sys/kernel/ai/policy/confirm）\n");
    printf("%s", tr(TR_NL_HELP_REG));
    printf("\n");
    printf("domain: 0=general 1=sched 2=mm 3=io 4=net 5=security 6=power\n");
    printf("        7=vfs 8=interrupt 9=lock 10=time 11=virt 12=proc\n");
    printf("%s", tr(TR_NL_HELP_COUNT));
    printf("%s", tr(TR_NL_HELP_HEXDATA));
}

/* 解析无符号整数参数（0 进制，支持 0x 前缀；全串消费 + 上限校验） */
static int parse_u32_arg(const char *s, unsigned long max, __u32 *out)
{
    char *end;
    unsigned long v;

    if (!s || !*s)
        return AI_ERR_INVALID_ARG;
    errno = 0;
    v = strtoul(s, &end, 0);
    if (errno != 0 || end == s || *end != '\0' || v > max)
        return AI_ERR_INVALID_ARG;
    *out = (__u32)v;
    return AI_OK;
}

/*
 * parse_hex_data - 解析十六进制字节串到 data[8]
 * 接受 "aabbcc" / "aa bb cc"；小端打包：byte k 填入 data[k/8] 的
 * 第 (k%8)*8 位起（与内核端 memcpy 语义一致）。最多 64 字节。
 */
static int parse_hex_data(const char *s, __u64 data[8], size_t *nbytes)
{
    unsigned char bytes[64];
    size_t nb = 0;
    const char *p;
    int hi = -1;

    for (p = s; *p; p++) {
        int v;

        if (*p == ' ' || *p == '\t')
            continue;
        if (*p >= '0' && *p <= '9')
            v = *p - '0';
        else if (*p >= 'a' && *p <= 'f')
            v = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'F')
            v = *p - 'A' + 10;
        else
            return AI_ERR_INVALID_ARG;

        if (hi < 0) {
            hi = v;
        } else {
            if (nb >= sizeof(bytes))
                return AI_ERR_INVALID_ARG;  /* 超过 data[8]=64B 上限 */
            bytes[nb++] = (unsigned char)((hi << 4) | v);
            hi = -1;
        }
    }
    if (hi >= 0)
        return AI_ERR_INVALID_ARG;  /* 半字节，非法 */

    memset(data, 0, 8 * sizeof(__u64));
    {
        size_t i;

        for (i = 0; i < nb; i++)
            data[i / 8] |= (__u64)bytes[i] << ((i % 8) * 8);
    }
    *nbytes = nb;
    return AI_OK;
}

/* 统一错误输出：区分内核拒绝 / 传输失败 / 协议异常 */
static void netlink_print_error(int rc, int kern_err)
{
    const char *hint;

    switch (rc) {
    case AI_ERR_API:
        printf(tr(TR_NL_KERN_REJECT), kern_err, strerror(kern_err));
        hint = ai_nl_errno_hint(kern_err);
        if (hint)
            printf(tr(TR_NL_HINT), hint);
        hint = nl_cap_hint(kern_err);
        if (hint)
            printf("\n%s\n", hint);
        break;
    case AI_ERR_NETWORK:
        printf(tr(TR_NL_SEND_FAIL), strerror(errno));
        {
            const char *cap = nl_cap_hint(errno);

            if (cap)
                printf("\n%s\n", cap);
        }
        break;
    case AI_ERR_PARSE:
        printf("%s", tr(TR_NL_PARSE_FAIL));
        break;
    default:
        printf(tr(TR_NL_ERR), ai_error_string(rc));
        break;
    }
}

/* socket 初始化失败输出 */
static void netlink_print_open_fail(int rc)
{
    const char *cap;

    printf(tr(TR_NL_INIT_FAIL), ai_error_string(rc));
    if (rc == AI_ERR_NETWORK) {
        printf(tr(TR_NL_HINT), strerror(errno));
        cap = nl_cap_hint(errno);
        if (cap)
            printf("\n%s\n", cap);
    }
}

/* raw 记录流十六进制转储（16 字节/行，带偏移与 ASCII 栏） */
static void hexdump_stream(const void *buf, size_t len)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t i, j;

    for (i = 0; i < len; i += 16) {
        printf("  %04zx  ", i);
        for (j = 0; j < 16; j++) {
            if (i + j < len)
                printf("%02x ", p[i + j]);
            else
                printf("   ");
            if (j == 7)
                printf(" ");
        }
        printf(" |");
        for (j = 0; j < 16 && i + j < len; j++) {
            unsigned char c = p[i + j];

            putchar(c >= 0x20 && c < 0x7f ? c : '.');
        }
        printf("|\n");
    }
}

/* netlink sense [all|<cpu>] [count] [raw|human] */
static int netlink_sense_cmd(int argc, char **argv)
{
    struct ai_nl_client cli;
    struct ai_nl_sense_ack ack;
    unsigned char *stream;
    __u32 cpu = AI_NL_SENSE_CPU_ALL;
    __u32 count = 32;
    __u32 format = AI_NL_FORMAT_HUMAN;
    size_t stream_len = 0;
    int kern_err = 0;
    int rc;

    if (argc >= 4) {
        netlink_usage();
        return AI_ERR_INVALID_ARG;
    }
    if (argc >= 1 && strcmp(argv[0], "all") != 0) {
        /* cpu 合法性（< nr_cpu_ids）由内核端校验（ai_netlink.c:139-144） */
        rc = parse_u32_arg(argv[0], 0xFFFFFFFFul, &cpu);
        if (rc != AI_OK) {
            printf("Invalid cpu: %s\n", argv[0]);
            netlink_usage();
            return rc;
        }
    }
    if (argc >= 2) {
        rc = parse_u32_arg(argv[1], AI_NL_SENSE_MAX_RECORDS, &count);
        if (rc != AI_OK) {
            printf("Invalid count: %s (1~%d)\n", argv[1], AI_NL_SENSE_MAX_RECORDS);
            netlink_usage();
            return rc;
        }
    }
    if (argc >= 3) {
        if (strcmp(argv[2], "raw") == 0) {
            format = AI_NL_FORMAT_RAW;
        } else if (strcmp(argv[2], "human") == 0) {
            format = AI_NL_FORMAT_HUMAN;
        } else {
            printf("Invalid format: %s\n", argv[2]);
            netlink_usage();
            return AI_ERR_INVALID_ARG;
        }
    }

    /* 内核单次应答（头+记录流）不超过 AI_NL_PAYLOAD_MAX */
    stream = malloc(AI_NL_PAYLOAD_MAX);
    if (!stream) {
        printf(tr(TR_NL_ALLOC_FAIL), (unsigned)AI_NL_PAYLOAD_MAX);
        return AI_ERR_MEMORY;
    }

    rc = ai_nl_client_open(&cli);
    if (rc != AI_OK) {
        netlink_print_open_fail(rc);
        free(stream);
        return rc;
    }

    rc = ai_nl_send_sense(&cli, cpu, count, format, &ack,
                          stream, AI_NL_PAYLOAD_MAX, &stream_len, &kern_err);
    if (rc != AI_OK) {
        netlink_print_error(rc, kern_err);
    } else {
        printf("\n=== NETLINK_AI SENSE ===\n\n");
        printf("Portid:   %u\n", cli.portid);
        if (cpu == AI_NL_SENSE_CPU_ALL)
            printf("Cpu:      all\n");
        else
            printf("Cpu:      %u\n", cpu);
        printf("Records:  %u\n", ack.records);
        printf("Bytes:    %u\n", ack.bytes);
        if (ack.ai_err != 0)
            printf("ai_err:   %d\n", ack.ai_err);
        printf("\n");
        if (ack.records == 0) {
            printf("%s", tr(TR_NL_NO_RECORDS));
        } else if (format == AI_NL_FORMAT_HUMAN) {
            /* 内核 human 格式为按 \n 结尾的文本行，原样输出 */
            fwrite(stream, 1, stream_len, stdout);
        } else {
            hexdump_stream(stream, stream_len);
        }
        printf("\n");
    }

    ai_nl_client_close(&cli);
    free(stream);
    return rc;
}

/* netlink act <domain> <decision_type> [confidence] [hexdata] */
static int netlink_act_cmd(int argc, char **argv)
{
    struct ai_nl_client cli;
    struct ai_nl_act req;
    struct ai_nl_act_ack ack;
    __u32 val;
    size_t data_bytes = 0;
    int kern_err = 0;
    int rc;
    char confirm[16];
    char audit_args[256];

    if (argc < 2 || argc > 4) {
        netlink_usage();
        return AI_ERR_INVALID_ARG;
    }

    memset(&req, 0, sizeof(req));

    rc = parse_u32_arg(argv[0], AI_NL_DOMAIN_MAX, &val);
    if (rc != AI_OK) {
        printf("Invalid domain: %s (0~%d)\n", argv[0], AI_NL_DOMAIN_MAX);
        netlink_usage();
        return rc;
    }
    req.domain = (__u8)val;

    /* 内核端按 u8 使用 decision_type（ai_netlink.c:241 强转） */
    rc = parse_u32_arg(argv[1], 255, &val);
    if (rc != AI_OK) {
        printf("Invalid decision_type: %s (0~255)\n", argv[1]);
        netlink_usage();
        return rc;
    }
    req.decision_type = val;

    if (argc >= 3) {
        rc = parse_u32_arg(argv[2], 100, &val);
        if (rc != AI_OK) {
            printf("Invalid confidence: %s (0~100)\n", argv[2]);
            netlink_usage();
            return rc;
        }
        req.confidence = (__u8)val;
    } else {
        req.confidence = 50;
    }

    if (argc >= 4) {
        rc = parse_hex_data(argv[3], req.data, &data_bytes);
        if (rc != AI_OK) {
            printf("Invalid hexdata: %s\n", argv[3]);
            netlink_usage();
            return rc;
        }
    }

    nl_audit_build_args(audit_args, sizeof(audit_args), "act",
                        (int)req.domain, "-", 1);

    /* B5-3 固定面：domain 必须命中 /proc/ai/control（读不到=拒绝，不猜） */
    {
        struct nl_control_set *ctrl = NULL;

        if (nl_control_load(&ctrl) != 0 || !ctrl ||
            !nl_control_has_domain(ctrl, req.domain)) {
            if (!ctrl)
                printf("%s 不可用（读不到或无合法项）；已拒绝下发"
                       "（fail-closed）\n", AI_CONTROL_PROC);
            else
                printf("未知 domain: %u（未命中 %s）；已拒绝下发"
                       "（fail-closed）\n", req.domain, AI_CONTROL_PROC);
            (void)nl_audit_write("netlink-act", audit_args, "DENY",
                                 "none");
            free(ctrl);
            return AI_ERR_INVALID_ARG;
        }
        free(ctrl);
    }

    /* ACT 直接影响系统行为且需 CAP_SYS_ADMIN：先确认再下发 */
    printf("%s", tr(TR_NL_ACT_CONFIRM1));
    printf(tr(TR_NL_ACT_CONFIRM2),
           req.domain, domain_name(req.domain),
           req.decision_type, req.confidence, data_bytes);
    printf("%s", tr(TR_NL_ACT_CONFIRM3));
    fflush(stdout);
    {
        int confirmed = nl_confirm_read(confirm, sizeof(confirm));

        if (confirmed < 0) {
            (void)nl_audit_write("netlink-act", audit_args, "DENY",
                                 "non-tty");
            return AI_OK;
        }
        if (confirmed == 0) {
            printf("%s", tr(TR_NL_CANCELLED));
            (void)nl_audit_write("netlink-act", audit_args, "DENY",
                                 "local-no");
            return AI_OK;
        }
    }

    rc = ai_nl_client_open(&cli);
    if (rc != AI_OK) {
        netlink_print_open_fail(rc);
        (void)nl_audit_write("netlink-act", audit_args, "DENY",
                             "local-yes");
        return rc;
    }

    rc = ai_nl_send_act(&cli, &req, &ack, &kern_err);
    if (rc != AI_OK) {
        netlink_print_error(rc, kern_err);
        (void)nl_audit_write("netlink-act", audit_args, "DENY",
                             "local-yes");
    } else {
        printf("\n=== NETLINK_AI ACT ===\n\n");
        printf("Domain:        %u (%s)\n",
               req.domain, domain_name(req.domain));
        printf("Decision type: %u\n", req.decision_type);
        printf("Confidence:    %u\n", req.confidence);
        printf("Executed:      %u\n", ack.executed);
        printf("Hit:           %s\n", ack.hit ? "yes" : "no");
        if (ack.ai_err != 0)
            printf(tr(TR_NL_ACK_AIERR), ack.ai_err);
        if (ack.executed == 0 && ack.ai_err == 0)
            printf("%s", tr(TR_NL_ACK_NO_POLICY));
        printf("\n");
        (void)nl_audit_write("netlink-act", audit_args,
                             ack.ai_err == 0 ? "ALLOW" : "DENY",
                             "local-yes");
    }

    ai_nl_client_close(&cli);
    return rc;
}

/*
 * parse_trace_arg - 解析统一 trace_id 参数 "0x<hex>:0x<hex>" 或
 * "<hex>:<hex>"（两段 16 进制）。注：occ 对外文案一律写 trace_id 全称
 * ——裸 "trace" 一词已被训练轨迹命令（cmd_trace）占用（D9）。
 */
static int parse_trace_arg(const char *s, __u64 *hi, __u64 *lo)
{
    const char *colon;
    char buf[96];
    char *end;
    unsigned long long a, b;

    if (!s || !hi || !lo || !*s || strlen(s) >= sizeof(buf))
        return AI_ERR_INVALID_ARG;
    snprintf(buf, sizeof(buf), "%s", s);
    colon = strchr(buf, ':');
    if (!colon || !colon[1])
        return AI_ERR_INVALID_ARG;
    *(char *)colon = '\0';
    errno = 0;
    a = strtoull(buf, &end, 16);
    if (errno != 0 || end == buf || *end != '\0')
        return AI_ERR_INVALID_ARG;
    errno = 0;
    b = strtoull(colon + 1, &end, 16);
    if (errno != 0 || end == colon + 1 || *end != '\0')
        return AI_ERR_INVALID_ARG;
    *hi = (__u64)a;
    *lo = (__u64)b;
    return AI_OK;
}

/* 解析有符号 64 位整数参数（0 进制，支持 0x 前缀；全串消费） */
static int parse_s64_arg(const char *s, long long *out)
{
    char *end;
    long long v;

    if (!s || !*s)
        return AI_ERR_INVALID_ARG;
    errno = 0;
    v = strtoll(s, &end, 0);
    if (errno != 0 || end == s || *end != '\0')
        return AI_ERR_INVALID_ARG;
    *out = v;
    return AI_OK;
}

/*
 * netlink act2 <domain> <decision_type> [confidence] [hexdata] [k=v ...]
 * K1 D1/D9：nlattr 载荷决策指令；param 必填（定向参数名单源），
 * trace_id 缺省=内核铸造（D2，ack 回读）。
 */
static int netlink_act2_cmd(int argc, char **argv)
{
    struct ai_nl_client cli;
    struct ai_nl_act2_req req;
    struct ai_nl_act2_ack ack;
    __u32 val;
    size_t data_bytes = 0;
    int have_param = 0;
    int kern_err = 0;
    int rc, i;
    char confirm[16];
    char audit_args[256];

    if (argc < 2 || argc > 4 + 8) {
        netlink_usage();
        return AI_ERR_INVALID_ARG;
    }

    memset(&req, 0, sizeof(req));

    rc = parse_u32_arg(argv[0], AI_NL_DOMAIN_MAX, &val);
    if (rc != AI_OK) {
        printf("Invalid domain: %s (0~%d)\n", argv[0], AI_NL_DOMAIN_MAX);
        netlink_usage();
        return rc;
    }
    req.domain = (__u8)val;

    rc = parse_u32_arg(argv[1], 255, &val);
    if (rc != AI_OK) {
        printf("Invalid decision_type: %s (0~255)\n", argv[1]);
        netlink_usage();
        return rc;
    }
    req.decision_type = val;

    if (argc >= 3) {
        rc = parse_u32_arg(argv[2], 100, &val);
        if (rc != AI_OK) {
            printf("Invalid confidence: %s (0~100)\n", argv[2]);
            netlink_usage();
            return rc;
        }
        req.confidence = (__u8)val;
    } else {
        req.confidence = 50;
    }

    i = 3;
    /* [hexdata] 位置槽只吃非 k=v token（含 = 视为键值对起点——
     * act2 允许省略 hexdata 直接给 k=v） */
    if (argc >= 4 && !strchr(argv[3], '=')) {
        rc = parse_hex_data(argv[3], req.data, &data_bytes);
        if (rc != AI_OK) {
            printf("Invalid hexdata: %s\n", argv[3]);
            netlink_usage();
            return rc;
        }
        i = 4;
    }

    req.agent = AI_AGENT_OCC_CLI;   /* 手工 occ 命令（D6） */

    for (; i < argc; i++) {
        const char *arg = argv[i];
        const char *eq = strchr(arg, '=');
        long long v64;

        if (!eq || eq == arg || !eq[1]) {
            printf("Invalid key=value: %s (k: param= trace_id= intent= "
                   "parent= agent= expected= ver= trig_evid=)\n", arg);
            netlink_usage();
            return AI_ERR_INVALID_ARG;
        }
        if (strncmp(arg, "param=", 6) == 0) {
            if (strlen(eq + 1) >= sizeof(req.param)) {
                printf("Invalid param: %s (length must be < %d)\n",
                       eq + 1, (int)sizeof(req.param));
                return AI_ERR_INVALID_ARG;
            }
            snprintf(req.param, sizeof(req.param), "%s", eq + 1);
            have_param = 1;
            continue;
        } else if (strncmp(arg, "trace_id=", 9) == 0 ||
                   strncmp(arg, "trace=", 6) == 0) {
            rc = parse_trace_arg(eq + 1, &req.trace_hi, &req.trace_lo);
        } else if (strncmp(arg, "intent=", 7) == 0) {
            rc = parse_s64_arg(eq + 1, &v64);
            if (rc == AI_OK)
                req.intent_id = (__u64)v64;
        } else if (strncmp(arg, "parent=", 7) == 0) {
            rc = parse_s64_arg(eq + 1, &v64);
            if (rc == AI_OK)
                req.parent_id = (__u64)v64;
        } else if (strncmp(arg, "agent=", 6) == 0) {
            rc = parse_u32_arg(eq + 1, 255, &val);
            if (rc == AI_OK)
                req.agent = val;
        } else if (strncmp(arg, "expected=", 9) == 0) {
            rc = parse_s64_arg(eq + 1, &v64);
            if (rc == AI_OK)
                req.expected = v64;
        } else if (strncmp(arg, "ver=", 4) == 0) {
            rc = parse_u32_arg(eq + 1, 0xFFFFFFFFul, &val);
            if (rc == AI_OK)
                req.model_version = val;
        } else if (strncmp(arg, "trig_evid=", 10) == 0) {
            rc = parse_s64_arg(eq + 1, &v64);
            if (rc == AI_OK)
                req.trig_evid = (__u64)v64;
        } else {
            printf("Unknown key: %s (k: param= trace_id= intent= parent= "
                   "agent= expected= ver= trig_evid=)\n", arg);
            netlink_usage();
            return AI_ERR_INVALID_ARG;
        }
        if (rc != AI_OK) {
            printf("Invalid value for %s\n", arg);
            netlink_usage();
            return rc;
        }
    }

    if (!have_param) {
        printf("act2 requires param=<内核参数名>（定向参数名单源，"
               "与 AI 工具执行器同口径）\n");
        netlink_usage();
        return AI_ERR_INVALID_ARG;
    }

    nl_audit_build_args(audit_args, sizeof(audit_args), "act2",
                        (int)req.domain, req.param, 1);

    /* B5-3 固定面：domain + param 必须命中 /proc/ai/control 同一项 */
    {
        struct nl_control_set *ctrl = NULL;

        if (nl_control_load(&ctrl) != 0 || !ctrl) {
            printf("%s 不可用（读不到或无合法项）；已拒绝下发"
                   "（fail-closed）\n", AI_CONTROL_PROC);
            (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                                 "none");
            free(ctrl);
            return AI_ERR_INVALID_ARG;
        }
        if (!nl_control_has_param(ctrl, req.domain, req.param)) {
            printf("未知参数: %s domain=%u（未命中 %s）；已拒绝下发"
                   "（fail-closed）\n", req.param, req.domain,
                   AI_CONTROL_PROC);
            (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                                 "none");
            free(ctrl);
            return AI_ERR_INVALID_ARG;
        }
        free(ctrl);
    }

    /* 与 act 同闸：直接影响系统行为且需 CAP_SYS_ADMIN，先确认再下发 */
    printf("%s", tr(TR_NL_ACT_CONFIRM1));
    printf(tr(TR_NL_ACT_CONFIRM2),
           req.domain, domain_name(req.domain),
           req.decision_type, req.confidence, data_bytes);
    printf("%s", tr(TR_NL_ACT_CONFIRM3));
    fflush(stdout);
    {
        int confirmed = nl_confirm_read(confirm, sizeof(confirm));

        if (confirmed < 0) {
            (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                                 "non-tty");
            return AI_OK;
        }
        if (confirmed == 0) {
            printf("%s", tr(TR_NL_CANCELLED));
            (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                                 "local-no");
            return AI_OK;
        }
    }

    rc = ai_nl_client_open(&cli);
    if (rc != AI_OK) {
        netlink_print_open_fail(rc);
        (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                             "local-yes");
        return rc;
    }

    rc = ai_nl_send_act2(&cli, &req, &ack, &kern_err);
    if (rc != AI_OK) {
        netlink_print_error(rc, kern_err);
        (void)nl_audit_write("netlink-act2", audit_args, "DENY",
                             "local-yes");
    } else {
        printf("\n=== NETLINK_AI ACT2 ===\n\n");
        printf("Domain:        %u (%s)\n",
               req.domain, domain_name(req.domain));
        printf("Decision type: %u\n", req.decision_type);
        printf("Confidence:    %u\n", req.confidence);
        printf("Param:         %s\n", req.param);
        printf("Executed:      %u\n", (unsigned)ack.executed);
        printf("Hit:           %s\n", ack.hit ? "yes" : "no");
        printf("Decision id:   %llu\n",
               (unsigned long long)ack.decision_id);
        printf("trace_id:      0x%016llx:0x%016llx%s\n",
               (unsigned long long)ack.trace_hi,
               (unsigned long long)ack.trace_lo,
               (ack.trace_hi || ack.trace_lo) ? "" : " (kernel mint)");
        if (ack.ai_err != 0)
            printf(tr(TR_NL_ACK_AIERR), ack.ai_err);
        if (ack.executed == 0 && ack.ai_err == 0)
            printf("%s", tr(TR_NL_ACK_NO_POLICY));
        printf("\n");
        (void)nl_audit_write("netlink-act2", audit_args,
                             ack.ai_err == 0 ? "ALLOW" : "DENY",
                             "local-yes");
    }

    ai_nl_client_close(&cli);
    return rc;
}

/*
 * netlink act2batch <param=value[:pid] ...> [k=v ...]（K2 D9）
 * 批量事务：AI_CMD_ACT_BATCH 嵌套 nlattr，一个 decision_id；任一项
 * 失败整体回滚（修「step2 失败不撤 step1」类痛点）。k 集合无
 * expected（batch 无单值预期语义，设计册明示不加）。
 */
static int netlink_act2batch_cmd(int argc, char **argv)
{
	struct ai_nl_client cli;
	struct ai_nl_batch_op ops[AI_BATCH_MAX_OPS];
	struct ai_nl_batch_opts opts;
	struct ai_nl_batch_ack ack;
	size_t nops = 0;
	int kern_err = 0;
	int rc, i;
	char confirm[16];
	char audit_args[256];

	memset(&opts, 0, sizeof(opts));
	opts.agent = AI_AGENT_OCC_CLI;   /* 手工 occ 命令（沿 act2 先例） */

	if (argc < 1) {
		netlink_usage();
		return AI_ERR_INVALID_ARG;
	}
	for (i = 0; i < argc; i++) {
		const char *arg = argv[i];
		const char *eq = strchr(arg, '=');

		if (!eq || eq == arg || !eq[1]) {
			printf("Invalid tuple/key: %s (元组 param=value[:pid]"
			       "；k: rollback_ms= trace_id= intent= agent=)\n",
			       arg);
			netlink_usage();
			return AI_ERR_INVALID_ARG;
		}
		if (strncmp(arg, "rollback_ms=", 12) == 0) {
			__u32 v;

			rc = parse_u32_arg(eq + 1, 600000, &v);
			if (rc != AI_OK) {
				printf("Invalid rollback_ms: %s (0~600000)\n",
				       eq + 1);
				return rc;
			}
			opts.auto_rollback_ms = v;
			continue;
		}
		if (strncmp(arg, "trace_id=", 9) == 0 ||
		    strncmp(arg, "trace=", 6) == 0) {
			rc = parse_trace_arg(eq + 1, &opts.trace_hi,
					     &opts.trace_lo);
			if (rc != AI_OK) {
				printf("Invalid trace_id: %s"
				       "（0x<hex>:0x<hex>）\n", eq + 1);
				return rc;
			}
			continue;
		}
		if (strncmp(arg, "intent=", 7) == 0) {
			long long v64;

			rc = parse_s64_arg(eq + 1, &v64);
			if (rc != AI_OK) {
				printf("Invalid intent: %s\n", eq + 1);
				return rc;
			}
			opts.intent_id = (__u64)v64;
			continue;
		}
		if (strncmp(arg, "agent=", 6) == 0) {
			__u32 v;

			rc = parse_u32_arg(eq + 1, 255, &v);
			if (rc != AI_OK) {
				printf("Invalid agent: %s\n", eq + 1);
				return rc;
			}
			opts.agent = v;
			continue;
		}
		{
			/* 元组：param=value[:pid]（param 不含 '='，key 不在
			 * k 集合即元组——与 act2 的 k=v 约定同界） */
			char buf[128];
			char *colon;
			size_t plen = (size_t)(eq - arg);
			long long v64;
			char *end;

			if (plen == 0 || plen >= sizeof(ops[0].param)) {
				printf("Invalid param (too long): %.*s\n",
				       (int)plen, arg);
				return AI_ERR_INVALID_ARG;
			}
			if (nops >= AI_BATCH_MAX_OPS) {
				printf("Too many ops (max %d)\n",
				       AI_BATCH_MAX_OPS);
				return AI_ERR_INVALID_ARG;
			}
			for (size_t k = 0; k < nops; k++)
				if (strlen(ops[k].param) == plen &&
				    strncmp(ops[k].param, arg, plen) == 0) {
					printf("Duplicate param: %.*s"
					       "（同参双值歧义，拒收）\n",
					       (int)plen, arg);
					return AI_ERR_INVALID_ARG;
				}
			snprintf(buf, sizeof(buf), "%s", eq + 1);
			colon = strrchr(buf, ':');
			ops[nops].pid = 0;
			if (colon) {
				unsigned long long pv;

				*colon = '\0';
				errno = 0;
				pv = strtoull(colon + 1, &end, 0);
				if (errno != 0 || end == colon + 1 ||
				    *end != '\0' || pv == 0 || pv > 0xFFFFFFFFull) {
					printf("Invalid pid: %s（正整数）\n",
					       colon + 1);
					return AI_ERR_INVALID_ARG;
				}
				ops[nops].pid = (__u32)pv;
			}
			errno = 0;
			v64 = strtoll(buf, &end, 0);
			if (errno != 0 || end == buf || *end != '\0') {
				printf("Invalid value: %s\n", buf);
				return AI_ERR_INVALID_ARG;
			}
			memcpy(ops[nops].param, arg, plen);
			ops[nops].param[plen] = '\0';
			ops[nops].value = (__u64)v64;
			ops[nops].reserved = 0;
			nops++;
		}
	}
	if (nops == 0) {
		printf("act2batch 需要至少 1 个元组 param=value[:pid]\n");
		netlink_usage();
		return AI_ERR_INVALID_ARG;
	}

	nl_audit_build_args(audit_args, sizeof(audit_args), "act2batch",
			    -1, "-", nops);

	/* B5-3 固定面：每个 tuple 的 param 必须命中 /proc/ai/control */
	{
		struct nl_control_set *ctrl = NULL;

		if (nl_control_load(&ctrl) != 0 || !ctrl) {
			printf("%s 不可用（读不到或无合法项）；已拒绝下发"
			       "（fail-closed）\n", AI_CONTROL_PROC);
			(void)nl_audit_write("netlink-act2batch", audit_args,
					     "DENY", "none");
			free(ctrl);
			return AI_ERR_INVALID_ARG;
		}
		for (i = 0; (size_t)i < nops; i++) {
			if (!nl_control_has_name(ctrl, ops[i].param)) {
				printf("未知参数: %s（未命中 %s）；已拒绝"
				       "下发（fail-closed）\n",
				       ops[i].param, AI_CONTROL_PROC);
				(void)nl_audit_write("netlink-act2batch",
						     audit_args, "DENY",
						     "none");
				free(ctrl);
				return AI_ERR_INVALID_ARG;
			}
		}
		free(ctrl);
	}

	/* 与 act 同闸：直接影响系统行为且需 CAP_SYS_ADMIN，先确认再下发 */
	printf("%s", tr(TR_NL_ACT_CONFIRM1));
	printf("  批量事务 ops=%zu  rollback_ms=%u\n", nops,
	       opts.auto_rollback_ms);
	for (i = 0; (size_t)i < nops; i++) {
		if (ops[i].pid)
			printf("    [%d] %s=%llu:pid=%u\n", i, ops[i].param,
			       (unsigned long long)ops[i].value, ops[i].pid);
		else
			printf("    [%d] %s=%llu\n", i, ops[i].param,
			       (unsigned long long)ops[i].value);
	}
	printf("%s", tr(TR_NL_ACT_CONFIRM3));
	fflush(stdout);
	{
		int confirmed = nl_confirm_read(confirm, sizeof(confirm));

		if (confirmed < 0) {
			(void)nl_audit_write("netlink-act2batch", audit_args,
					     "DENY", "non-tty");
			return AI_OK;
		}
		if (confirmed == 0) {
			printf("%s", tr(TR_NL_CANCELLED));
			(void)nl_audit_write("netlink-act2batch", audit_args,
					     "DENY", "local-no");
			return AI_OK;
		}
	}

	rc = ai_nl_client_open(&cli);
	if (rc != AI_OK) {
		netlink_print_open_fail(rc);
		(void)nl_audit_write("netlink-act2batch", audit_args, "DENY",
				     "local-yes");
		return rc;
	}

	rc = ai_nl_send_act_batch(&cli, ops, nops, &opts, &ack, &kern_err);
	if (rc != AI_OK) {
		netlink_print_error(rc, kern_err);
		(void)nl_audit_write("netlink-act2batch", audit_args, "DENY",
				     "local-yes");
	} else if (ack.ai_err == -EAGAIN && ack.token != 0) {
		printf("\n=== NETLINK_AI ACT_BATCH（blast radius 拒） ===\n\n");
		printf("Blast radius:  %u（超阈）\n", ack.blast_radius);
		printf("Confirm token: %llu\n",
		       (unsigned long long)ack.token);
		printf("提示: 确认影响面后重试——HTTP POST /act ops 请求带 "
		       "\"confirm_token\": %llu 放行\n",
		       (unsigned long long)ack.token);
		(void)nl_audit_write("netlink-act2batch", audit_args, "DENY",
				     "local-yes");
		rc = AI_ERR_API;
	} else {
		printf("\n=== NETLINK_AI ACT_BATCH ===\n\n");
		printf("Ops:           %zu\n", nops);
		printf("Rollback_ms:   %u\n", opts.auto_rollback_ms);
		printf("Executed:      %u\n", (unsigned)ack.executed);
		printf("Hit:           %s\n", ack.hit ? "yes" : "no");
		printf("Decision id:   %llu\n",
		       (unsigned long long)ack.decision_id);
		printf("trace_id:      0x%016llx:0x%016llx%s\n",
		       (unsigned long long)ack.trace_hi,
		       (unsigned long long)ack.trace_lo,
		       (ack.trace_hi || ack.trace_lo) ? "" : " (kernel mint)");
		printf("First fail:    %d%s\n", ack.first_fail_idx,
		       ack.first_fail_idx < 0 ? "（无）" : "");
		printf("Blast radius:  %u\n", ack.blast_radius);
		if (ack.ai_err != 0)
			printf(tr(TR_NL_ACK_AIERR), ack.ai_err);
		if (ack.executed == 0 && ack.ai_err == 0)
			printf("%s", tr(TR_NL_ACK_NO_POLICY));
		printf("\n");
		(void)nl_audit_write("netlink-act2batch", audit_args,
				     ack.ai_err == 0 ? "ALLOW" : "DENY",
				     "local-yes");
	}

	ai_nl_client_close(&cli);
	return rc;
}

/*
 * netlink confirm <decision_id>（K2 D5）：写
 * /sys/kernel/ai/policy/confirm（0200）。内核端 kstrtoull(buf, 0)
 * 不吃尾随 \n——写纯十进制数字。已回滚=-ENOENT（窗口已过）。
 */
#define AI_POLICY_CONFIRM_SYSFS "/sys/kernel/ai/policy/confirm"

static int netlink_confirm_cmd(int argc, char **argv)
{
	char idbuf[32];
	unsigned long long id;
	char *end;
	char audit_args[256];
	int fd;
	ssize_t w;
	int n;

	if (argc != 1) {
		netlink_usage();
		return AI_ERR_INVALID_ARG;
	}
	nl_audit_build_args(audit_args, sizeof(audit_args), "confirm", -1,
			    "-", 1);
	errno = 0;
	id = strtoull(argv[0], &end, 0);
	if (errno != 0 || end == argv[0] || *end != '\0') {
		printf("Invalid decision_id: %s（十进制/0x 十六进制）\n",
		       argv[0]);
		return AI_ERR_INVALID_ARG;
	}
	n = snprintf(idbuf, sizeof(idbuf), "%llu", id);
	if (n < 0 || (size_t)n >= sizeof(idbuf))
		return AI_ERR_INVALID_ARG;
	fd = open(AI_POLICY_CONFIRM_SYSFS, O_WRONLY | O_CLOEXEC);
	if (fd < 0) {
		const char *cap = nl_cap_hint(errno);

		if (errno == ENOENT)
			printf("confirm 节点不存在（/sys/kernel/ai/policy/"
			       "confirm）——未加载 K2 内核或节点未注册\n");
		else
			printf("open %s: %s（需 root/CAP_SYS_ADMIN）\n",
			       AI_POLICY_CONFIRM_SYSFS, strerror(errno));
		if (cap)
			printf("\n%s\n", cap);
		(void)nl_audit_write("netlink-confirm", audit_args, "DENY",
				     "none");
		return AI_ERR_API;
	}
	w = write(fd, idbuf, (size_t)n);
	if (w != n) {
		const char *cap = nl_cap_hint(errno);

		if (errno == ENOENT)
			printf("决策 %llu 已回滚（confirm 窗口已过）\n", id);
		else
			printf("write %s: %s\n", AI_POLICY_CONFIRM_SYSFS,
			       strerror(errno));
		if (cap)
			printf("\n%s\n", cap);
		close(fd);
		(void)nl_audit_write("netlink-confirm", audit_args, "DENY",
				     "none");
		return AI_ERR_API;
	}
	close(fd);
	printf("OK: 决策 %llu 已确认（pending 自动回滚已取消）\n", id);
	(void)nl_audit_write("netlink-confirm", audit_args, "ALLOW", "none");
	return AI_OK;
}

/* netlink reg */
static int netlink_reg_cmd(void)
{
    struct ai_nl_client cli;
    __s32 ai_err = 0;
    __u32 count = 0;
    int kern_err = 0;
    int rc;
    char audit_args[256];

    nl_audit_build_args(audit_args, sizeof(audit_args), "reg", -1, "-", 0);

    rc = ai_nl_client_open(&cli);
    if (rc != AI_OK) {
        netlink_print_open_fail(rc);
        (void)nl_audit_write("netlink-reg", audit_args, "DENY", "none");
        return rc;
    }

    rc = ai_nl_send_reg(&cli, 0, &ai_err, &count, &kern_err);
    if (rc != AI_OK) {
        netlink_print_error(rc, kern_err);
        (void)nl_audit_write("netlink-reg", audit_args, "DENY", "none");
    } else {
        printf("\n=== NETLINK_AI REG ===\n\n");
        printf(tr(TR_NL_REG_PORTID), cli.portid);
        printf("ai_err:           %d\n", ai_err);
        printf(tr(TR_NL_REG_COUNT), count);
        printf("%s", tr(TR_NL_REG_IDEMPOTENT));
        printf("\n");
        (void)nl_audit_write("netlink-reg", audit_args,
                             ai_err == 0 ? "ALLOW" : "DENY", "none");
    }

    ai_nl_client_close(&cli);
    return rc;
}

int cmd_netlink(void *shell_ptr, int argc, char **argv)
{
    (void)shell_ptr;

    if (argc < 2) {
        netlink_usage();
        return AI_ERR_INVALID_ARG;
    }

    if (strcmp(argv[1], "sense") == 0)
        return netlink_sense_cmd(argc - 2, argv + 2);
    if (strcmp(argv[1], "act") == 0)
        return netlink_act_cmd(argc - 2, argv + 2);
    if (strcmp(argv[1], "act2") == 0)
        return netlink_act2_cmd(argc - 2, argv + 2);
    if (strcmp(argv[1], "act2batch") == 0)
        return netlink_act2batch_cmd(argc - 2, argv + 2);
    if (strcmp(argv[1], "confirm") == 0)
        return netlink_confirm_cmd(argc - 2, argv + 2);
    if (strcmp(argv[1], "reg") == 0) {
        if (argc > 2) {
            printf("%s", tr(TR_NL_REG_NOARGS));
            netlink_usage();
            return AI_ERR_INVALID_ARG;
        }
        return netlink_reg_cmd();
    }

    printf("Unknown netlink subcommand: %s\n", argv[1]);
    netlink_usage();
    return AI_ERR_INVALID_ARG;
}
#endif /* !NL_CTRL_PARSE_ONLY */
