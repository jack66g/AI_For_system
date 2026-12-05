/* SPDX-License-Identifier: GPL-2.0 */
/*
 * read_tools.c - B4 §A：15 件宿主只读系统工具（OCC_READ_TOOLS 旗控）
 *
 * 契约与安全边界（详见 read_tools.h 头注）：
 *   - 统一 JSON 信封 aik-read/1；成功 data/meta，失败 error/meta（无 data）；
 *   - 内部硬上限 OCC_READ_JSON_MAX=6000B：超限按元素序列化长度精确裁剪
 *     主数组并重建 meta（truncated=true, bytes=截断前全文），绝不输出半截；
 *   - 固定 argv 宿主只读 exec：fork+execv 绝对路径（无 PATH/shell）、双
 *     管道、poll 截止、超时 kill(-pid,SIGKILL) 整组、256KB stdout 上限、
 *     stderr 尾部脱敏 ≤256B 进 error.message；
 *   - 参数 schema 全部 object+additionalProperties:false；未知字段 E_ARG；
 *     字符串长度/字符集校验；路径拒 ".."；包名/会话/单元名首字符拒 '-'
 *     （防 argv 选项注入）；
 *   - 脱敏白名单：journal MESSAGE/unit/prio/ts/pid/identifier、进程
 *     cmdline、会话 Remote（只输出 bool）、policy unparsed[].raw（删除，
 *     只留 line+sha256）、升级日志 message、boot cmdline 敏感 kv。
 *   - 缺失节点/二进制 E_NOT_FOUND/E_UNAVAILABLE，权限 E_PERM，超时
 *     E_TIMEOUT，非零退出 E_EXEC——绝不空成功/假成功。
 *
 * 测试接缝（仅 -DOCC_READ_TEST 编译的测试对象启用；生产二进制没有这
 * 些符号，行为不变）：occ_read_test_set_exec_hook 注入 read_exec 行为，
 * occ_read_test_set_root_prefix 给固定根路径加测试前缀。生产代码不让
 * 任何环境变量改写 /proc、/sys、/etc、/boot、/var/log、/usr/bin 等根。
 */
#define _GNU_SOURCE
#define OCC_READ_TOOLS_IMPL 1
#include "read_tools.h"

#include "occ_tools.h"
#include "sha256.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "store/store_json.h"

#include "occ_core/occ_lang.h"

#include "policy/ai_user_policy.h"

/* policy 弱引用（与 tools.c 同款：只链 occ_tools 的单测不链 policy 对象，
 * identity 降级 user；审计/identity 写失败绝不改变工具结果）。 */
extern enum ai_policy_mode ai_policy_mode_for_uid(uid_t uid)
	__attribute__((weak));

#define RD_MAXSTR 512
#define RD_MAX_PATH 4200

/* ====================================================================== */
/* 测试接缝（仅 OCC_READ_TEST 测试对象）                                  */
/* ====================================================================== */

#ifdef OCC_READ_TEST
static occ_read_test_exec_hook g_test_hook;
static char g_test_root[512];

void occ_read_test_set_exec_hook(occ_read_test_exec_hook h)
{
	g_test_hook = h;
}

void occ_read_test_set_root_prefix(const char *prefix)
{
	if (!prefix)
		prefix = "";
	snprintf(g_test_root, sizeof(g_test_root), "%s", prefix);
}

void occ_read_test_reset(void)
{
	g_test_hook = NULL;
	g_test_root[0] = '\0';
}
#endif

/* 根路径前缀（生产恒空串）。 */
static const char *rd_root_prefix(void)
{
#ifdef OCC_READ_TEST
	return g_test_root;
#else
	return "";
#endif
}

/* 固定绝对路径 → 实际访问路径（测试前缀 + 逻辑路径；生产原样）。 */
static void rd_pref(const char *abs, char *buf, size_t cap)
{
	snprintf(buf, cap, "%s%s", rd_root_prefix(), abs);
}

/* 无格式告警的路径拼接（dst 可与 a 相同）。 */
static void rd_join(char *dst, size_t cap, const char *a, const char *b)
{
	size_t al = a ? strlen(a) : 0, bl = b ? strlen(b) : 0;

	if (al + bl + 1 > cap) {
		if (al + 1 >= cap) {
			al = cap - 1;
			bl = 0;
		} else {
			bl = cap - al - 1;
		}
	}
	if (al && dst != a)
		memmove(dst, a, al);
	if (bl)
		memmove(dst + al, b, bl);
	dst[al + bl] = '\0';
}

static void rd_join_int(char *dst, size_t cap, const char *a, long long v,
			const char *suffix)
{
	char num[32];

	snprintf(num, sizeof(num), "%lld", v);
	rd_join(dst, cap, a, num);
	rd_join(dst, cap, dst, suffix);
}

/* 可执行/文件是否可用：测试钩子存在时视为可用（fixture 不必落盘）。 */
static int rd_exec_available(const char *abs)
{
	char p[RD_MAX_PATH];

#ifdef OCC_READ_TEST
	if (g_test_hook)
		return 1;
#endif
	rd_pref(abs, p, sizeof(p));
	return access(p, X_OK) == 0;
}

/* ====================================================================== */
/* 字符串净化/脱敏/时间                                                   */
/* ====================================================================== */

/* 控制字符→空格；NUL→空格（/proc cmdline）；UTF-8 整字符不切；≤max 字节。 */
static void rd_clean(const char *src, size_t len, char *dst, size_t cap,
		     size_t max)
{
	size_t i, o = 0;

	if (!dst || cap == 0)
		return;
	if (max > cap - 1)
		max = cap - 1;
	for (i = 0; i < len && o < max; i++) {
		unsigned char c = (unsigned char)src[i];

		if (c == 0 || c < 0x20 || c == 0x7f) {
			dst[o++] = ' ';
			continue;
		}
		if (c < 0x80) {
			dst[o++] = (char)c;
			continue;
		}
		{
			size_t mlen = c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
			size_t j;

			if (i + mlen > len || o + mlen > max)
				break;
			for (j = 1; j < mlen; j++)
				if (((unsigned char)src[i + j] & 0xC0) != 0x80)
					break;
			if (j < mlen)
				break;
			memcpy(dst + o, src + i, mlen);
			o += mlen;
			i += mlen - 1;
		}
	}
	dst[o] = '\0';
}

static void rd_clean_str(const char *src, char *dst, size_t cap, size_t max)
{
	rd_clean(src ? src : "", src ? strlen(src) : 0, dst, cap, max);
}

static int rd_ci_starts(const char *p, const char *lit)
{
	while (*lit) {
		if (tolower((unsigned char)*p) != *lit)
			return 0;
		p++;
		lit++;
	}
	return 1;
}

static int rd_tok_char(unsigned char c)
{
	return isalnum(c) || c == '_' || c == '-' || c == '.' || c == '+' ||
	       c == '/' || c == '=';
}

/*
 * 脱敏：把敏感片段替换为 [REDACTED]，返回替换次数。
 * 覆盖 password/passwd/token/secret/api_key/apiKey/authorization/
 * access_key/private_key 的 key=value|key:value、Bearer 令牌、sk-…、
 * AKIA…、-----BEGIN … PRIVATE KEY-----。out 为 NUL 结尾。
 */
static int rd_redact(const char *in, char *out, size_t cap)
{
	static const char *const keys[] = {
		"password", "passwd", "token", "secret", "api_key", "apikey",
		"authorization", "access_key", "private_key", "auth_token",
		"key", "ip", "api_token", NULL
	};
	const char *p = in;
	size_t o = 0;
	int count = 0;

	if (!out || cap == 0)
		return 0;
	out[0] = '\0';
	while (*p) {
		int hit = 0;
		int k;

		/* 私钥块：整行替换（BEGIN 后 80 字节内出现 PRIVATE KEY） */
		if (rd_ci_starts(p, "-----begin")) {
			const char *near = p;
			size_t lim = 0;

			while (*near && lim < 80) {
				near++;
				lim++;
			}
			if (strstr(p, "PRIVATE KEY-----") &&
			    strstr(p, "PRIVATE KEY-----") < near) {
				const char *nl = strchr(p, '\n');

				if (!nl)
					nl = p + strlen(p);
				if (o + 10 < cap) {
					memcpy(out + o, "[REDACTED]", 10);
					o += 10;
				}
				p = nl;
				count++;
				continue;
			}
		}
		/* Bearer/Basic <token>（独立出现；授权键路径也会吃 scheme） */
		if (rd_ci_starts(p, "bearer ") || rd_ci_starts(p, "basic ")) {
			size_t sw = rd_ci_starts(p, "bearer ") ? 7 : 6;
			const char *q = p + sw;
			const char *e = q;

			while (*q == ' ' || *q == '	')
				q++;
			e = q;
			while (*e && !isspace((unsigned char)*e))
				e++;
			if (e > q) {
				if (o + 10 < cap) {
					memcpy(out + o, "[REDACTED]", 10);
					o += 10;
				}
				p = e;
				count++;
				continue;
			}
		}
		/* key=value / key: value / "key":"value" / --key value
		 * 边界只拒字母数字（允许 _ - " 前缀）。 */
		for (k = 0; keys[k]; k++) {
			size_t kl = strlen(keys[k]);
			const char *q;
			int optform, had_space = 0;

			if (!rd_ci_starts(p, keys[k]))
				continue;
			if (p > in && isalnum((unsigned char)p[-1]))
				continue;
			q = p + kl;
			if (*q == ' ' || *q == '	')
				had_space = 1;
			while (*q == ' ' || *q == '	')
				q++;
			if (*q == '"' || *q == '\'')
				q++;
			while (*q == ' ' || *q == '	')
				q++;
			optform = (p > in && p[-1] == '-');
			if (*q == '=' || *q == ':') {
				q++;
				while (*q == ' ' || *q == '	' ||
				       *q == '"' || *q == '\'')
					q++;
			} else if (optform && had_space && *q) {
				if (*q == '=' || *q == ':' ||
				    *q == '"' || *q == '\'' ||
				    *q == ',' || *q == ';' || *q == '}' ||
				    *q == ']')
					continue;
			} else {
				continue;
			}
			if (!*q)
				continue;
			/* 授权类键值以 scheme 开头时连 scheme+token 一起吃掉 */
			if (rd_ci_starts(q, "bearer ") ||
			    rd_ci_starts(q, "basic ")) {
				size_t sw = rd_ci_starts(q, "bearer ") ? 7 : 6;
				const char *sch = q + sw;

				while (*sch == ' ' || *sch == '	')
					sch++;
				q = sch;
				while (*q && !isspace((unsigned char)*q))
					q++;
			} else {
				while (*q && !isspace((unsigned char)*q) &&
				       *q != '"' && *q != '\'' && *q != ',' &&
				       *q != ';' && *q != '}' && *q != ']')
					q++;
			}
			if (o + 10 < cap) {
				memcpy(out + o, "[REDACTED]", 10);
				o += 10;
			}
			p = q;
			count++;
			hit = 1;
			break;
		}
		if (hit)
			continue;
		/* sk- 令牌（≥8 个令牌字符） */
		if (p[0] == 's' && p[1] == 'k' && p[2] == '-') {
			const char *q = p + 3;

			while (*q && rd_tok_char((unsigned char)*q) &&
			       !isspace((unsigned char)*q))
				q++;
			if (q - (p + 3) >= 8) {
				if (o + 10 < cap) {
					memcpy(out + o, "[REDACTED]", 10);
					o += 10;
				}
				p = q;
				count++;
				continue;
			}
		}
		/* AKIA + 16 位大写字母/数字 */
		if (!strncmp(p, "AKIA", 4)) {
			const char *q = p + 4;
			int m = 0;

			while (*q && (isupper((unsigned char)*q) ||
				      isdigit((unsigned char)*q)) && m < 16) {
				q++;
				m++;
			}
			if (m == 16 && !isalnum((unsigned char)*q)) {
				if (o + 10 < cap) {
					memcpy(out + o, "[REDACTED]", 10);
					o += 10;
				}
				p = q;
				count++;
				continue;
			}
		}
		if (o + 1 < cap)
			out[o++] = *p;
		p++;
	}
	out[o] = '\0';
	return count;
}

/* stderr 尾部：净化+脱敏+≤256B 进 err。 */
static void rd_stderr_tail(const char *s, size_t len, char *err, size_t cap)
{
	char tmp[600];
	char red[600];
	size_t off = len > 512 ? len - 512 : 0;

	rd_clean(s + off, len - off, tmp, sizeof(tmp), 512);
	(void)rd_redact(tmp, red, sizeof(red));
	if (cap)
		snprintf(err, cap, "%.256s", red);
}

/* PEM 行状态机：返回 1=本行整体 [REDACTED]（BEGIN/正文/END 都算）。 */
static int rd_pem_line(const char *line, int *pem)
{
	int begin = strstr(line, "BEGIN") && strstr(line, "PRIVATE KEY");
	int end = strstr(line, "END") && strstr(line, "PRIVATE KEY");

	if (*pem) {
		if (end)
			*pem = 0;
		return 1;
	}
	if (begin) {
		*pem = 1;
		return 1;
	}
	return 0;
}

static void rd_iso_from_us(long long us, char *buf, size_t cap)
{
	time_t sec = (time_t)(us / 1000000);
	struct tm tm;

	if (us <= 0 || !gmtime_r(&sec, &tm)) {
		snprintf(buf, cap, "%s", "");
		return;
	}
	strftime(buf, cap, "%Y-%m-%dT%H:%M:%SZ", &tm);
}

static void rd_iso_from_time(time_t sec, char *buf, size_t cap)
{
	struct tm tm;

	if (!gmtime_r(&sec, &tm)) {
		snprintf(buf, cap, "%s", "");
		return;
	}
	strftime(buf, cap, "%Y-%m-%dT%H:%M:%SZ", &tm);
}

/* "1.234s"/"500ms"/"34min 8s"/"+1.2ms" → 毫秒（多段累加）。 */
static int rd_duration_ms(const char *s, double *out)
{
	double total = 0.0;
	int any = 0;

	if (!s)
		return -1;
	while (*s) {
		char *end = NULL;
		double v, mul;

		while (*s == ' ' || *s == ',' || *s == '\t')
			s++;
		if (!*s)
			break;
		v = strtod(s, &end);
		if (end == s) {
			s++;
			continue;
		}
		s = end;
		while (*s == ' ')
			s++;
		if (!strncmp(s, "ms", 2)) {
			mul = 1.0;
			s += 2;
		} else if (!strncmp(s, "us", 2) ||
			   !strncmp(s, "\xc2\xb5s", 3)) {
			mul = 0.001;
			s += s[0] == '\xc2' ? 3 : 2;
		} else if (!strncmp(s, "min", 3)) {
			mul = 60000.0;
			s += 3;
		} else if (*s == 'h') {
			mul = 3600000.0;
			s += 1;
		} else if (*s == 's') {
			mul = 1000.0;
			s += 1;
		} else {
			mul = 1000.0;
		}
		total += v * mul;
		any = 1;
	}
	if (!any)
		return -1;
	*out = total;
	return 0;
}

/* ====================================================================== */
/* 宿主只读 exec                                                          */
/* ====================================================================== */

static int rd_buf_append(char **buf, size_t *len, size_t *cap, const char *src,
			 size_t n, size_t limit)
{
	if (*len + n > limit)
		return -1;		/* 超上限 */
	if (*len + n + 1 > *cap) {
		size_t nc = *cap ? *cap : 4096;
		char *nb;

		while (nc < *len + n + 1)
			nc *= 2;
		if (nc > limit + 1)
			nc = limit + 1;
		nb = realloc(*buf, nc);
		if (!nb)
			return -2;	/* 内存不足（不得误报超限） */
		*buf = nb;
		*cap = nc;
	}
	memcpy(*buf + *len, src, n);
	*len += n;
	(*buf)[*len] = '\0';
	return 0;
}

/*
 * read_exec - 固定 argv 宿主只读执行（契约见 read_tools.h/规格 §A.0）。
 * 返回 0=执行完成（含非零退出；exit_code/timed_out 有效），
 *      -1=spawn/pipe 失败（errno + err 有效），-2=输出超上限（E_TOO_LARGE）。
 * 超时返回 0 且 *timed_out=1（已 SIGKILL 整进程组并 waitpid）。
 */
static int read_exec_real(const char *const argv[], long long timeout_ms,
		     size_t out_cap, char **out, size_t *out_len,
		     int *exit_code, int *timed_out, char *err, size_t err_cap)
{
	int op[2] = { -1, -1 }, ep[2] = { -1, -1 };
	pid_t pid;
	char *buf = NULL;
	size_t blen = 0, bcap = 0;
	char ebuf[4096];
	size_t elen = 0;
	int too_large = 0, timedout = 0, oom = 0, poll_failed = 0;
	int poll_errno = 0;
	long long deadline;
	int status = 0;
	int rc = 0;

	if (out)
		*out = NULL;
	if (out_len)
		*out_len = 0;
	if (exit_code)
		*exit_code = -1;
	if (timed_out)
		*timed_out = 0;
	if (err && err_cap)
		err[0] = '\0';
	if (!argv || !argv[0]) {
		errno = EINVAL;
		if (err && err_cap)
			snprintf(err, err_cap, "%s", strerror(EINVAL));
		return -1;
	}
	if (pipe2(op, O_CLOEXEC) != 0) {
		if (err && err_cap)
			snprintf(err, err_cap, "%s", strerror(errno));
		return -1;
	}
	if (pipe2(ep, O_CLOEXEC) != 0) {
		int se = errno;

		close(op[0]);
		close(op[1]);
		errno = se;
		if (err && err_cap)
			snprintf(err, err_cap, "%s", strerror(errno));
		return -1;
	}
	pid = fork();
	if (pid < 0) {
		int se = errno;

		close(op[0]);
		close(op[1]);
		close(ep[0]);
		close(ep[1]);
		errno = se;
		if (err && err_cap)
			snprintf(err, err_cap, "%s", strerror(errno));
		return -1;
	}
	if (pid == 0) {
		(void)setpgid(0, 0);
		signal(SIGPIPE, SIG_DFL);
		if (dup2(op[1], STDOUT_FILENO) < 0 ||
		    dup2(ep[1], STDERR_FILENO) < 0)
			_exit(127);
		close(op[0]);
		close(op[1]);
		close(ep[0]);
		close(ep[1]);
		execv(argv[0], (char *const *)argv);
		_exit(127);
	}
	(void)setpgid(pid, pid);
	close(op[1]);
	close(ep[1]);
	deadline = occ_monotonic_ms() + (timeout_ms > 0 ? timeout_ms :
					 OCC_READ_TIMEOUT_MS);
	{
		struct pollfd pfd[2];
		int nopen = 2;

		pfd[0].fd = op[0];
		pfd[0].events = POLLIN;
		pfd[0].revents = 0;
		pfd[1].fd = ep[0];
		pfd[1].events = POLLIN;
		pfd[1].revents = 0;
		while (nopen > 0 && !too_large && !timedout) {
			long long left = deadline - occ_monotonic_ms();
			int pr, i;

			if (left <= 0) {
				timedout = 1;
				(void)kill(-pid, SIGKILL);
				break;
			}
			pr = poll(pfd, 2, (int)left);
			if (pr < 0) {
				if (errno == EINTR)
					continue;
				poll_failed = 1;
				poll_errno = errno;
				(void)kill(-pid, SIGKILL);
				break;
			}
			if (pr == 0) {
				timedout = 1;
				(void)kill(-pid, SIGKILL);
				break;
			}
			for (i = 0; i < 2; i++) {
				char tmp[8192];
				ssize_t n;

				if (pfd[i].fd < 0 ||
				    !(pfd[i].revents & (POLLIN | POLLHUP |
						       POLLERR)))
					continue;
				n = read(pfd[i].fd, tmp, sizeof(tmp));
				if (n < 0) {
					if (errno == EINTR)
						continue;
					close(pfd[i].fd);
					pfd[i].fd = -1;
					nopen--;
					continue;
				}
				if (n == 0) {
					close(pfd[i].fd);
					pfd[i].fd = -1;
					nopen--;
					continue;
				}
				if (i == 0) {
					int br = rd_buf_append(&buf, &blen,
							       &bcap, tmp,
							       (size_t)n,
							       out_cap);

					if (br == -1) {
						too_large = 1;
						(void)kill(-pid, SIGKILL);
						break;
					}
					if (br == -2) {
						oom = 1;
						(void)kill(-pid, SIGKILL);
						break;
					}
				} else {
					/* M6b：环形尾缓冲，保留真实最后
					 * 4096B（错误消息取真实尾部）。 */
					size_t n2 = (size_t)n;

					if (n2 >= sizeof(ebuf)) {
						memcpy(ebuf,
						       tmp + n2 - sizeof(ebuf),
						       sizeof(ebuf));
						elen = sizeof(ebuf);
					} else {
						if (elen + n2 > sizeof(ebuf)) {
							size_t drop = elen +
								n2 - sizeof(ebuf);

							memmove(ebuf,
								ebuf + drop,
								elen - drop);
							elen -= drop;
						}
						memcpy(ebuf + elen, tmp, n2);
						elen += n2;
					}
				}
			}
		}
		if (too_large || timedout || oom || poll_failed) {
			int k;

			(void)kill(-pid, SIGKILL);
			/* 有限排空：防子进程管道阻塞留下僵尸读端 */
			for (k = 0; k < 2; k++) {
				if (pfd[k].fd >= 0) {
					struct pollfd one;

					one.fd = pfd[k].fd;
					one.events = POLLIN;
					one.revents = 0;
					if (poll(&one, 1, 200) > 0) {
						char tmp[4096];

						while (read(pfd[k].fd, tmp,
							    sizeof(tmp)) > 0)
							;
					}
					close(pfd[k].fd);
					pfd[k].fd = -1;
				}
			}
		}
	}
	{
		int st = 0;

		/* R1：waitpid 也受同一 deadline 约束——子进程关掉 stdout/
		 * stderr 后仍可能挂住，阻塞 waitpid 会让 10s 硬超时失效。
		 * WNOHANG 轮询 + 剩余时间 10ms 粒度睡眠；到点
		 * kill(-pid,SIGKILL) 整组后再 waitpid 收尸。 */
		for (;;) {
			pid_t w;
			long long left;

			w = waitpid(pid, &st, WNOHANG);
			if (w == pid) {
				status = st;
				break;
			}
			if (w < 0) {
				if (errno == EINTR)
					continue;
				status = 0;
				break;
			}
			left = deadline - occ_monotonic_ms();
			if (left <= 0) {
				timedout = 1;
				(void)kill(-pid, SIGKILL);
				while (waitpid(pid, &st, 0) < 0 &&
				       errno == EINTR)
					;
				status = st;
				break;
			}
			usleep(left < 10 ? (useconds_t)(left * 1000) : 10000);
		}
	}
	if (exit_code) {
		if (WIFEXITED(status))
			*exit_code = WEXITSTATUS(status);
		else if (WIFSIGNALED(status))
			*exit_code = 128 + WTERMSIG(status);
		else
			*exit_code = -1;
	}
	if (timed_out)
		*timed_out = timedout;
	if (oom) {
		free(buf);
		errno = ENOMEM;
		if (err && err_cap)
			snprintf(err, err_cap, "内部错误（内存不足）");
		return -4;
	}
	if (poll_failed) {
		free(buf);
		errno = poll_errno;
		if (err && err_cap)
			snprintf(err, err_cap, "%s", strerror(poll_errno));
		return -1;
	}
	if (too_large) {
		free(buf);
		errno = EFBIG;
		if (err && err_cap)
			snprintf(err, err_cap, "输出超过 %zu 字节上限",
				 out_cap);
		return -2;
	}
	if (elen && err && err_cap)
		rd_stderr_tail(ebuf, elen, err, err_cap);
	/* M3：成功且零字节输出归一为空串（调用点不得拿到 NULL）。 */
	if (!buf) {
		buf = malloc(1);
		if (!buf) {
			errno = ENOMEM;
			if (err && err_cap)
				snprintf(err, err_cap, "内部错误（内存不足）");
			return -4;
		}
		buf[0] = '\0';
		blen = 0;
	}
	if (out) {
		*out = buf;
		if (out_len)
			*out_len = blen;
	} else {
		free(buf);
		if (out_len)
			*out_len = 0;
	}
	return rc;
}

/* read_exec：测试钩子优先（仅测试对象）；生产与直连走 read_exec_real。 */
static int read_exec(const char *const argv[], long long timeout_ms,
		     size_t out_cap, char **out, size_t *out_len,
		     int *exit_code, int *timed_out, char *err, size_t err_cap)
{
#ifdef OCC_READ_TEST
	if (g_test_hook) {
		char eout[512];
		int hrc;

		eout[0] = '\0';
		hrc = g_test_hook(argv, timeout_ms, out_cap, out, out_len,
				  exit_code, timed_out, err, err_cap, eout,
				  sizeof(eout));
		if (eout[0] && err && err_cap)
			rd_stderr_tail(eout, strlen(eout), err, err_cap);
		if (hrc == -3) {
			if (timed_out)
				*timed_out = 1;
			hrc = 0;
		}
		if (hrc == 0 && out && !*out) {
			*out = malloc(1);
			if (!*out) {
				errno = ENOMEM;
				if (err && err_cap)
					snprintf(err, err_cap,
						 "内部错误（内存不足）");
				return -4;
			}
			(*out)[0] = '\0';
			if (out_len)
				*out_len = 0;
		}
		return hrc;
	}
#endif
	return read_exec_real(argv, timeout_ms, out_cap, out, out_len,
			      exit_code, timed_out, err, err_cap);
}

#ifdef OCC_READ_TEST
/* R1 测试接缝：直连真 read_exec（绕过 hook），仅供测试对象。 */
int occ_read_test_exec_real(const char *const argv[], long long timeout_ms,
			    size_t out_cap, char **out, size_t *out_len,
			    int *exit_code, int *timed_out, char *err,
			    size_t err_cap)
{
	return read_exec_real(argv, timeout_ms, out_cap, out, out_len,
			      exit_code, timed_out, err, err_cap);
}
#endif

/* ====================================================================== */
/* 参数解析/校验                                                          */
/* ====================================================================== */

typedef struct {
	aik_json *root;
	int bad;
} rd_args;

static int rd_args_init(rd_args *a, const char *args_json)
{
	char err[128];

	a->root = NULL;
	a->bad = 0;
	if (!args_json || !args_json[0] || !strcmp(args_json, "{}"))
		return 0;
	a->root = aik_json_parse(args_json, strlen(args_json), err,
				 sizeof(err));
	if (!a->root || aik_json_typeof(a->root) != AIK_JSON_OBJ) {
		if (a->root)
			aik_json_free(a->root);
		a->root = NULL;
		a->bad = 1;
		return -1;
	}
	return 0;
}

static void rd_args_free(rd_args *a)
{
	if (a->root)
		aik_json_free(a->root);
	a->root = NULL;
}

static const aik_json *rd_arg(const rd_args *a, const char *key)
{
	return a->root ? aik_json_get(a->root, key) : NULL;
}

/* 1=present&str, 0=absent, -1=present 但类型不符。 */
static int rd_arg_str(const rd_args *a, const char *key, const char **out)
{
	const aik_json *v = rd_arg(a, key);

	*out = NULL;
	if (!v)
		return 0;
	if (aik_json_typeof(v) != AIK_JSON_STR)
		return -1;
	*out = aik_json_str(v);
	return 1;
}

/* 1=present&int（或全数字字符串）, 0=absent, -1=类型/范围不符。 */
static int rd_arg_int(const rd_args *a, const char *key, long long *out)
{
	const aik_json *v = rd_arg(a, key);

	if (!v)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_INT) {
		*out = aik_json_int(v);
		return 1;
	}
	if (aik_json_typeof(v) == AIK_JSON_STR) {
		const char *s = aik_json_str(v);
		char *end = NULL;
		long long n;

		if (!s || !s[0])
			return -1;
		errno = 0;
		n = strtoll(s, &end, 10);
		if (errno || !end || *end)
			return -1;
		*out = n;
		return 1;
	}
	return -1;
}

/* 1=present&bool（或 "true"/"false" 字符串）, 0=absent, -1=类型不符。 */
static int rd_arg_bool(const rd_args *a, const char *key, int *out)
{
	const aik_json *v = rd_arg(a, key);

	if (!v)
		return 0;
	if (aik_json_typeof(v) == AIK_JSON_BOOL) {
		*out = aik_json_bool(v);
		return 1;
	}
	if (aik_json_typeof(v) == AIK_JSON_STR) {
		const char *s = aik_json_str(v);

		if (!strcmp(s, "true") || !strcmp(s, "1")) {
			*out = 1;
			return 1;
		}
		if (!strcmp(s, "false") || !strcmp(s, "0")) {
			*out = 0;
			return 1;
		}
	}
	return -1;
}

static int rd_in_list(const char *s, const char *const *list)
{
	size_t i;

	for (i = 0; list && list[i]; i++)
		if (!strcmp(s, list[i]))
			return 1;
	return 0;
}

/* 未知字段：返回第一个非白名单键（NULL=全合法）。 */
static const char *rd_unknown_key(const rd_args *a, const char *const *allowed)
{
	size_t i, n;

	if (!a->root)
		return NULL;
	n = aik_json_count(a->root);
	for (i = 0; i < n; i++) {
		const char *k = aik_json_key_at(a->root, i);

		if (k && !rd_in_list(k, allowed))
			return k;
	}
	return NULL;
}

static int rd_charset_ok(const char *s, const char *allowed)
{
	size_t i;

	for (i = 0; s && s[i]; i++)
		if (!strchr(allowed, s[i]))
			return 0;
	return 1;
}

/* 路径含 ".." 组件（按 '/' 分段）。 */
static int rd_has_dotdot(const char *p)
{
	const char *s = p;

	if (!p)
		return 1;
	while (*s) {
		const char *e = strchr(s, '/');
		size_t n = e ? (size_t)(e - s) : strlen(s);

		if (n == 2 && s[0] == '.' && s[1] == '.')
			return 1;
		if (!e)
			break;
		s = e + 1;
	}
	return 0;
}

/* 绝对路径是否在允许前缀列表之一（路径本身，不解析）。 */
static int rd_path_under(const char *path, const char *const *prefixes)
{
	size_t i;

	if (!path || path[0] != '/' || rd_has_dotdot(path))
		return 0;
	for (i = 0; prefixes && prefixes[i]; i++) {
		size_t pl = strlen(prefixes[i]);

		if (!strcmp(prefixes[i], "/"))
			return 1;
		if (!strncmp(path, prefixes[i], pl) &&
		    (path[pl] == '\0' || path[pl] == '/'))
			return 1;
	}
	return 0;
}

/* 逻辑路径去测试根前缀（生产前缀为空=原样）。 */
static void rd_logical_path(const char *path, char *out, size_t cap)
{
	const char *rp = rd_root_prefix();
	const char *p = path;

	if (rp[0] && path && !strncmp(path, rp, strlen(rp)))
		p = path + strlen(rp);
	snprintf(out, cap, "%s", p ? p : "");
}

/* 路径是否以 tail 结尾；tail 以 '/' 开头时自带目录边界（不会把
 * "x.aikernel/..." 这类无边界前缀算进来）。 */
static int rd_path_tail(const char *path, const char *tail)
{
	size_t pl = strlen(path), tl = strlen(tail);

	return pl >= tl && !strcmp(path + pl - tl, tail);
}

/* ssh_host_*_key 显式规则。通用 "_key" 规则已覆盖，这里显式保留，
 * 让拒绝面在审计/测试里一眼可见。 */
static int rd_ssh_host_key(const char *base)
{
	size_t bl = strlen(base);

	return bl > 13 && !strncmp(base, "ssh_host_", 9) &&
	       !strcmp(base + bl - 4, "_key");
}

/* file_hash 拒绝面（对逻辑路径；realpath 前后各判一次）。1=命中。 */
static int rd_path_denied(const char *logical)
{
	const char *base;
	const char *home;
	size_t bl;

	if (!logical || !logical[0] || occ_private_stream_state_path(logical))
		return 1;
	if ((!strncmp(logical, "/proc", 5) &&
	     (logical[5] == '\0' || logical[5] == '/')) ||
	    (!strncmp(logical, "/sys", 4) &&
	     (logical[4] == '\0' || logical[4] == '/')) ||
	    (!strncmp(logical, "/dev", 4) &&
	     (logical[4] == '\0' || logical[4] == '/')))
		return 1;
	if (!strcmp(logical, "/etc/shadow") ||
	    !strcmp(logical, "/etc/gshadow"))
		return 1;
	if (!strcmp(logical, "/etc/aikernel/console-gate") ||
	    !strcmp(logical, "/etc/aikernel/aistreamd.conf") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last.vga") ||
	    !strcmp(logical, "/var/lib/aikernel/console-gate.last.serial"))
		return 1;
	/*
	 * 任意用户 home 下的 AI/SSH 凭据：按「目录组件 + 固定文件名」匹配，
	 * 不依赖 HOME 环境（root 与普通用户一致）。只列点名文件，不扩大到
	 * 整个 ~/.aikernel 或 ~/.ssh；也刻意不做 .bak/.old/~ 后缀扩张——
	 * 最小集合优先，扩张会误伤 model.toml.example 一类模板。明文备份
	 * 副本是否另立规则留给审查定夺。
	 */
	if (rd_path_tail(logical, "/.aikernel/model.toml") ||
	    rd_path_tail(logical, "/.aikernel/provider.toml") ||
	    rd_path_tail(logical, "/.aikernel/console-gate") ||
	    rd_path_tail(logical, "/.aikernel/aistreamd.conf") ||
	    rd_path_tail(logical, "/.ssh/authorized_keys"))
		return 1;
	base = strrchr(logical, '/');
	base = base ? base + 1 : logical;
	bl = strlen(base);
	if (!strcmp(base, "id_rsa") || !strcmp(base, "id_ed25519") ||
	    (bl > 5 && !strcmp(base + bl - 5, "_key")) ||
	    rd_ssh_host_key(base))
		return 1;
	home = getenv("HOME");
	if (home && home[0]) {
		char occp[RD_MAX_PATH];
		size_t ol;

		snprintf(occp, sizeof(occp), "%s/.occ", home);
		ol = strlen(occp);
		if (!strncmp(logical, occp, ol) &&
		    (logical[ol] == '\0' || logical[ol] == '/'))
			return 1;
	}
	return 0;
}

/* 绝对路径是否仍在（测试前缀 + 指定根）之下（带目录边界）。 */
static int rd_real_under_roots(const char *real, const char *const *roots)
{
	char pre[RD_MAX_PATH];
	const char *rp = rd_root_prefix();
	size_t i;

	for (i = 0; roots && roots[i]; i++) {
		size_t pl;

		snprintf(pre, sizeof(pre), "%s%s", rp, roots[i]);
		pl = strlen(pre);
		if (!strncmp(real, pre, pl) &&
		    (real[pl] == '\0' || real[pl] == '/'))
			return 1;
	}
	return 0;
}

/* 单元/会话/包名等：长度 1..max、字符集、首字符非 '-'。 */
static int rd_name_ok(const char *s, size_t max, const char *allowed)
{
	if (!s || !s[0] || strlen(s) > max)
		return 0;
	if (s[0] == '-')
		return 0;
	if (!rd_charset_ok(s, allowed))
		return 0;
	if (strstr(s, ".."))
		return 0;
	return 1;
}

/* ====================================================================== */
/* 结果信封（aik-read/1）与 6000B 精确裁剪                                */
/* ====================================================================== */

typedef struct {
	aik_json **v;
	size_t n, cap;
} rd_list;

static void rd_list_add(rd_list *l, aik_json *e)
{
	if (!e)
		return;
	if (l->n == l->cap) {
		size_t nc = l->cap ? l->cap * 2 : 16;
		aik_json **nv = realloc(l->v, nc * sizeof(*nv));

		if (!nv) {
			aik_json_free(e);
			return;
		}
		l->v = nv;
		l->cap = nc;
	}
	l->v[l->n++] = e;
}

static void rd_list_free(rd_list *l)
{
	size_t i;

	for (i = 0; i < l->n; i++)
		aik_json_free(l->v[i]);
	free(l->v);
	l->v = NULL;
	l->n = l->cap = 0;
}

typedef struct {
	const char *tool;
	const char *source;
	long long t0;
	char **out;
	const char *workdir;	/* 相对路径解析根（ctx.workdir） */
} rd_env;

typedef struct {
	aik_json *data;		/* 标量字段（数组容器另建） */
	rd_list list;		/* 主数组元素（所有权） */
	const char *arr_key;	/* NULL=无主数组 */
	/* 嵌套数组（data 内某对象的一个数组键；firewall ruleset.chains）；
	 * 仅主数组为空时使用——同一裁剪预算。 */
	aik_json *nested_parent;
	const char *nested_key;
	rd_list nested;
	int redacted;		/* >=0 时写 meta.redacted */
	rd_env *env;
} rd_out;

static void rd_out_init(rd_out *r, rd_env *e, const char *arr_key)
{
	memset(r, 0, sizeof(*r));
	r->arr_key = arr_key;
	r->redacted = -1;
	r->env = e;
	if (!r->data)
		r->data = aik_json_new_obj();
}

static int rd_identity_is_admin(void)
{
	uid_t u = getuid();

	if (u == 0)
		return 2;
	if (ai_policy_mode_for_uid &&
	    ai_policy_mode_for_uid(u) == AI_POLICY_MODE_CONFIRMED)
		return 1;
	return 0;
}

static void rd_meta_fill(aik_json *meta, const char *source, size_t count,
			 int trunc, size_t bytes, long long dur, int redacted)
{
	const char *id;

	switch (rd_identity_is_admin()) {
	case 2:
		id = "root";
		break;
	case 1:
		id = "admin";
		break;
	default:
		id = "user";
		break;
	}
	aik_json_obj_set(meta, "source",
			 aik_json_new_str(source ? source : "host"));
	aik_json_obj_set(meta, "identity", aik_json_new_str(id));
	aik_json_obj_set(meta, "count", aik_json_new_int((long long)count));
	aik_json_obj_set(meta, "truncated", aik_json_new_bool(trunc));
	aik_json_obj_set(meta, "bytes", aik_json_new_int((long long)bytes));
	aik_json_obj_set(meta, "dur_ms", aik_json_new_int(dur));
	if (redacted >= 0)
		aik_json_obj_set(meta, "redacted",
				 aik_json_new_int(redacted));
}

static int rd_err_msg(rd_env *e, const char *code, const char *msg)
{
	aik_json *root = aik_json_new_obj();
	aik_json *err = aik_json_new_obj();
	aik_json *meta = aik_json_new_obj();
	char *txt = NULL;
	size_t tl = 0;
	long long dur = occ_monotonic_ms() - e->t0;

	if (!root || !err || !meta) {
		aik_json_free(root);
		aik_json_free(err);
		aik_json_free(meta);
		return -1;
	}
	aik_json_obj_put(root, "schema", aik_json_new_str("aik-read/1"));
	aik_json_obj_put(root, "ok", aik_json_new_bool(0));
	aik_json_obj_put(root, "tool",
			 aik_json_new_str(e->tool ? e->tool : "?"));
	aik_json_obj_put(err, "code",
			 aik_json_new_str(code ? code : "E_INTERNAL"));
	aik_json_obj_put(err, "message",
			 aik_json_new_str(msg ? msg : "内部错误"));
	aik_json_obj_put(root, "error", err);
	rd_meta_fill(meta, e->source, 0, 0, 0, dur, -1);
	aik_json_obj_put(root, "meta", meta);
	if (aik_json_dump(root, &txt, &tl) != 0 || !txt) {
		aik_json_free(root);
		return -1;
	}
	/* bytes=错误信封全文（截断前=最终） */
	aik_json_obj_set((aik_json *)aik_json_get(root, "meta"), "bytes",
			 aik_json_new_int((long long)tl));
	free(txt);
	txt = NULL;
	if (aik_json_dump(root, &txt, &tl) != 0 || !txt) {
		aik_json_free(root);
		return -1;
	}
	aik_json_free(root);
	*e->out = txt;
	return -1;
}

static int rd_err(rd_env *e, const char *code, const char *fmt, ...)
{
	char msg[OCC_READ_MSG_MAX];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	return rd_err_msg(e, code, msg);
}

static int rd_oom(rd_env *e)
{
	return rd_err_msg(e, "E_INTERNAL", "内部错误（内存不足）");
}

/*
 * rd_ok - 序列化成功信封：先按元素独立 dump 长度精确计算全文大小；
 * ≤6000 全量；超限按预算选最大 k（meta.count=k、truncated=true、
 * bytes=截断前全文），只 push 前 k 个元素——输出必为合法 JSON 且 ≤6000。
 */
static int rd_ok(rd_out *r, char **out)
{
	rd_env *e = r->env;
	size_t n = r->list.n, i, k = 0;
	size_t nn = r->nested.n, nk = 0;
	size_t *elen = NULL, *nlen = NULL;
	size_t sum = 0, base = 0, full = 0, nsum = 0;
	aik_json *root = NULL, *data = NULL, *meta = NULL, *arr = NULL;
	char *txt = NULL;
	size_t tl = 0;
	long long dur = occ_monotonic_ms() - e->t0;
	int it, trunc = 0, rc = -1, pushed = 0;

	*out = NULL;
	if (n) {
		elen = calloc(n, sizeof(*elen));
		if (!elen)
			return rd_oom(e);
		for (i = 0; i < n; i++) {
			if (aik_json_dump(r->list.v[i], &txt, &tl) != 0 ||
			    !txt)
				goto done;
			elen[i] = tl;
			sum += tl;
			free(txt);
			txt = NULL;
		}
	}
	data = r->data ? r->data : aik_json_new_obj();
	r->data = NULL;
	if (!data)
		goto done;
	if (r->arr_key) {
		arr = aik_json_new_arr();
		if (!arr || aik_json_obj_put(data, r->arr_key, arr) != 0)
			goto done;
	}
	if (nn) {
		if (n)
			goto done;	/* 语义：嵌套与主数组不并用 */
		nlen = calloc(nn, sizeof(*nlen));
		if (!nlen)
			goto done;
		for (i = 0; i < nn; i++) {
			if (aik_json_dump(r->nested.v[i], &txt, &tl) != 0 ||
			    !txt)
				goto done;
			nlen[i] = tl;
			nsum += tl;
			free(txt);
			txt = NULL;
		}
		if (r->nested_parent && r->nested_key) {
			aik_json *narr = aik_json_new_arr();

			if (!narr)
				goto done;
			if (aik_json_obj_put(r->nested_parent, r->nested_key,
					     narr) != 0)
				goto done;
			arr = narr;	/* 统一裁剪/推送目标 */
		}
	}
	root = aik_json_new_obj();
	meta = aik_json_new_obj();
	if (!root || !meta)
		goto done;
	if (aik_json_obj_put(root, "schema",
			     aik_json_new_str("aik-read/1")) != 0)
		goto done;
	if (aik_json_obj_put(root, "ok", aik_json_new_bool(1)) != 0)
		goto done;
	if (aik_json_obj_put(root, "tool",
			     aik_json_new_str(e->tool ? e->tool : "?")) != 0)
		goto done;
	if (aik_json_obj_put(root, "data", data) != 0)
		goto done;
	data = NULL;		/* owned by root */
	if (aik_json_obj_put(root, "meta", meta) != 0)
		goto done;
	meta = NULL;		/* owned by root */

	/* 不动点：meta.bytes/count 的十进制位数影响 base 长度。 */
	full = 0;
	{
		aik_json *mm = (aik_json *)aik_json_get(root, "meta");

		for (it = 0; it < 4; it++) {
			size_t nf;

			rd_meta_fill(mm, e->source, n, trunc, full, dur,
				     r->redacted);
			if (aik_json_dump(root, &txt, &tl) != 0 || !txt)
				goto done;
			base = tl;
			free(txt);
			txt = NULL;
			nf = base + (n ? sum + n - 1 : 0) +
			     (nn ? nsum + nn - 1 : 0);
			if (nf == full)
				break;
			full = nf;
		}
	}
	k = n;
	if (full > OCC_READ_JSON_MAX) {
		aik_json *mm = (aik_json *)aik_json_get(root, "meta");

		trunc = 1;
		k = n;
		if (nn) {
			/* 嵌套数组：主数组必须为空；按元素长度精确选 nk */
			size_t psum = 0;

			k = 0;
			nk = nn;
			for (;;) {
				size_t cost;

				psum = 0;
				{
					size_t j;

					for (j = 0; j < nk; j++)
						psum += nlen[j];
				}
				rd_meta_fill(mm, e->source, nk, 1, full, dur,
					     r->redacted);
				if (aik_json_dump(root, &txt, &tl) != 0 ||
				    !txt)
					goto done;
				base = tl;
				free(txt);
				txt = NULL;
				cost = base + (nk ? psum + nk - 1 : 0);
				if (cost <= OCC_READ_JSON_MAX - 8)
					break;
				if (nk == 0)
					goto toolarge;
				if (nk == 1) {
					nk = 0;
					continue;
				}
				{
					size_t want = (size_t)
					((double)nk *
					 (double)(OCC_READ_JSON_MAX - 16) /
					 (double)cost);

					if (want >= nk)
						want = nk - 1;
					nk = want;
				}
			}
			goto push;
		}
		for (;;) {
			size_t psum = 0, j, cost;

			for (j = 0; j < k; j++)
				psum += elen[j];
			rd_meta_fill(mm, e->source, k, 1, full, dur,
				     r->redacted);
			if (aik_json_dump(root, &txt, &tl) != 0 || !txt)
				goto done;
			base = tl;
			free(txt);
			txt = NULL;
			cost = base + (k ? psum + k - 1 : 0);
			if (cost <= OCC_READ_JSON_MAX - 4)
				break;
			if (k == 0)
				break;
			if (k == 1) {
				k = 0;
				continue;
			}
			{
				size_t nk = (size_t)((double)k *
						     (double)(OCC_READ_JSON_MAX -
							      8) /
						     (double)cost);

				if (nk >= k)
					nk = k - 1;
				k = nk;
			}
			/* k=0 的 base 仍可能超限（标量过大）：回落错误 */
			if (k == 0)
				continue;
		}
		/* 检查 k=0 时 base 是否放得下 */
		{
			size_t psum = 0, cost;

			rd_meta_fill(mm, e->source, k, 1, full, dur,
				     r->redacted);
			if (aik_json_dump(root, &txt, &tl) != 0 || !txt)
				goto done;
			base = tl;
			free(txt);
			txt = NULL;
			cost = base + (k ? psum + k - 1 : 0);
			if (cost > OCC_READ_JSON_MAX)
				goto toolarge;
		}
	} else {
		aik_json *mm = (aik_json *)aik_json_get(root, "meta");

		rd_meta_fill(mm, e->source, n, 0, full, dur, r->redacted);
	}
push:
	/* push 前 k 个（所有权转移），其余释放 */
	if (arr) {
		for (i = 0; i < k && i < n; i++)
			if (aik_json_arr_push(arr, r->list.v[i]) != 0)
				aik_json_free(r->list.v[i]);
		for (i = k; i < n; i++)
			aik_json_free(r->list.v[i]);
	} else {
		for (i = 0; i < n; i++)
			aik_json_free(r->list.v[i]);
	}
	free(r->list.v);
	r->list.v = NULL;
	r->list.n = r->list.cap = 0;
	if (nn) {
		size_t want = trunc ? nk : nn;

		for (i = 0; i < want; i++)
			if (aik_json_arr_push(arr, r->nested.v[i]) != 0)
				aik_json_free(r->nested.v[i]);
		for (i = want; i < nn; i++)
			aik_json_free(r->nested.v[i]);
		free(r->nested.v);
		r->nested.v = NULL;
		r->nested.n = r->nested.cap = 0;
	}
	/* M4：仅在真正发生 6000B 裁剪时回填 data.count=实际条数、
	 * data.truncated=true；未裁剪保留工具写入的语义值（如
	 * conntrack action=count 的 count=匹配数、entries 为空）。 */
	{
		size_t emitted = k + (nn ? (trunc ? nk : nn) : 0);
		aik_json *mm = (aik_json *)aik_json_get(root, "meta");
		aik_json *dd = (aik_json *)aik_json_get(root, "data");

		rd_meta_fill(mm, e->source, emitted, trunc, full, dur,
			     r->redacted);
		if (dd && trunc) {
			if (aik_json_get(dd, "count"))
				aik_json_obj_set(dd, "count",
						 aik_json_new_int(
							 (long long)emitted));
			if (aik_json_get(dd, "truncated"))
				aik_json_obj_set(dd, "truncated",
						 aik_json_new_bool(1));
		}
	}
	pushed = 1;
	if (aik_json_dump(root, &txt, &tl) != 0 || !txt)
		goto done;
	*out = txt;
	txt = NULL;
	rc = 0;
done:
	free(txt);
	if (r->list.v && !pushed) {
		for (i = 0; i < r->list.n; i++)
			aik_json_free(r->list.v[i]);
	}
	if (r->list.v) {
		free(r->list.v);
		r->list.v = NULL;
		r->list.n = r->list.cap = 0;
	}
	free(elen);
	free(nlen);
	if (r->nested.v && !pushed) {
		for (i = 0; i < r->nested.n; i++)
			aik_json_free(r->nested.v[i]);
	}
	if (r->nested.v) {
		free(r->nested.v);
		r->nested.v = NULL;
		r->nested.n = r->nested.cap = 0;
	}
	if (root)
		aik_json_free(root);
	if (data)
		aik_json_free(data);
	if (meta)
		aik_json_free(meta);
	if (rc != 0 && !*out)
		return rd_oom(e);
	return rc;
toolarge:
	free(txt);
	free(elen);
	free(nlen);
	if (root)
		aik_json_free(root);
	if (r->list.v) {
		for (i = 0; i < r->list.n; i++)
			aik_json_free(r->list.v[i]);
		free(r->list.v);
	}
	return rd_err_msg(e, "E_TOO_LARGE", "输出超过 6000B 上限");
}

/* ---- JSON 小件 ---- */

static void o_str(aik_json *o, const char *k, const char *v)
{
	aik_json_obj_set(o, k, aik_json_new_str(v ? v : ""));
}

static void o_int(aik_json *o, const char *k, long long v)
{
	aik_json_obj_set(o, k, aik_json_new_int(v));
}

static void o_bool(aik_json *o, const char *k, int v)
{
	aik_json_obj_set(o, k, aik_json_new_bool(v ? 1 : 0));
}

static void o_null(aik_json *o, const char *k)
{
	aik_json_obj_set(o, k, aik_json_new_null());
}

/* 文件读：整读（≤max）或尾部（tail=1）。返回 0/-1(errno)。 */
static int rd_read_file(const char *path, size_t max, int tail, int nofollow,
			char **out, size_t *out_len)
{
	int fd;
	char *buf;
	size_t cap = max + 1, len = 0;
	ssize_t n;
	struct stat st;

	*out = NULL;
	*out_len = 0;
	fd = open(path, O_RDONLY | O_CLOEXEC |
		  (nofollow ? O_NOFOLLOW : 0));
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0) {
		int se = errno;

		close(fd);
		errno = se;
		return -1;
	}
	if (!S_ISREG(st.st_mode)) {
		close(fd);
		errno = EINVAL;
		return -1;
	}
	buf = malloc(cap);
	if (!buf) {
		close(fd);
		errno = ENOMEM;
		return -1;
	}
	if (tail && st.st_size > (off_t)max) {
		if (lseek(fd, st.st_size - (off_t)max, SEEK_SET) < 0) {
			int se = errno;

			free(buf);
			close(fd);
			errno = se;
			return -1;
		}
	}
	while (len < max) {
		n = read(fd, buf + len, max - len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			{
				int se = errno;

				free(buf);
				close(fd);
				errno = se;
				return -1;
			}
		}
		if (n == 0)
			break;
		len += (size_t)n;
	}
	close(fd);
	buf[len] = '\0';
	*out = buf;
	*out_len = len;
	return 0;
}

/* 读整文件（≤max）为 NUL 结尾文本；缺失/权限错误由调用方映射。 */
static int rd_read_text(const char *path, size_t max, char **out, size_t *len)
{
	return rd_read_file(path, max, 0, 0, out, len);
}

/* 下一行（strsep 语义：返回当前行，*pp 前进）。 */
static char *rd_next_line(char **pp)
{
	char *s = *pp;
	char *nl;

	if (!s)
		return NULL;
	nl = strchr(s, '\n');
	if (nl) {
		*nl = '\0';
		*pp = nl + 1;
	} else {
		*pp = NULL;
	}
	{
		size_t l = strlen(s);

		if (l && s[l - 1] == '\r')
			s[l - 1] = '\0';
	}
	return s;
}

/* 取空白分隔 token；返回值=1 成功。 */
static int rd_tok(const char **p, char *buf, size_t cap)
{
	const char *s = *p;
	size_t o = 0;

	while (*s == ' ' || *s == '\t')
		s++;
	if (!*s)
		return 0;
	while (*s && *s != ' ' && *s != '\t') {
		if (o + 1 < cap)
			buf[o++] = *s;
		s++;
	}
	buf[o] = '\0';
	*p = s;
	return 1;
}

/* 剩余整段（trim 左右空白）。 */
static void rd_rest(const char *p, char *buf, size_t cap)
{
	const char *s = p;

	while (*s == ' ' || *s == '\t')
		s++;
	snprintf(buf, cap, "%s", s);
	{
		size_t l = strlen(buf);

		while (l && (buf[l - 1] == ' ' || buf[l - 1] == '\t'))
			buf[--l] = '\0';
	}
}

/* 按 2+ 空格/制表切列（systemctl 对齐列）；返回列数。 */
static size_t rd_split_cols(char *line, char *cols[], size_t max)
{
	size_t n = 0;
	char *p = line;

	while (*p && n < max) {
		char *start, *end;

		while (*p == ' ')
			p++;
		if (!*p)
			break;
		start = p;
		while (*p && *p != '\t') {
			if (*p == ' ' && p[1] == ' ')
				break;
			p++;
		}
		end = p;
		while (end > start && end[-1] == ' ')
			end--;
		while (*p == ' ' || *p == '\t')
			p++;
		*end = '\0';
		cols[n++] = start;
	}
	return n;
}

/* 文件哈希（流式；调用方已校验路径面）。 */
static int rd_hash_file(const char *path, long long max_bytes,
			char hex[OCC_SHA256_HEX + 1], long long *bytes_out,
			long long *mtime_out, int *errkind)
{
	int fd;
	occ_sha256 ctx;
	unsigned char dig[32];
	char buf[65536];
	long long total = 0;
	struct stat st;

	*errkind = 0;
	fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0) {
		*errkind = errno == EACCES || errno == EPERM ? EPERM :
			   errno == ENOENT ? ENOENT : EIO;
		return -1;
	}
	if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
		close(fd);
		*errkind = EINVAL;
		return -1;
	}
	if ((long long)st.st_size > max_bytes) {
		close(fd);
		*errkind = EFBIG;
		return -1;
	}
	occ_sha256_init(&ctx);
	for (;;) {
		ssize_t n = read(fd, buf, sizeof(buf));

		if (n < 0) {
			if (errno == EINTR)
				continue;
			close(fd);
			*errkind = EIO;
			return -1;
		}
		if (n == 0)
			break;
		total += n;
		if (total > max_bytes) {
			close(fd);
			*errkind = EFBIG;
			return -1;
		}
		occ_sha256_update(&ctx, buf, (size_t)n);
	}
	close(fd);
	occ_sha256_final(&ctx, dig);
	{
		size_t i;

		for (i = 0; i < 32; i++)
			snprintf(hex + i * 2, 3, "%02x", dig[i]);
	}
	hex[OCC_SHA256_HEX] = '\0';
	*bytes_out = total;
	*mtime_out = (long long)st.st_mtime;
	return 0;
}

/* ====================================================================== */
/* 逐件工具实现                                                           */
/* ====================================================================== */

/* spawn/超时/超限失败统一映射。返回 0=继续，-1=已写错误信封。 */
static int rd_spawn_fail(rd_env *e, int rc, int timed_out, const char *err,
			 const char *what)
{
	if (timed_out) {
		(void)rd_err(e, "E_TIMEOUT",
			     L_("%s 命令超时（%dms）"), what,
			     OCC_READ_TIMEOUT_MS);
		return -1;
	}
	if (rc == -2) {
		(void)rd_err(e, "E_TOO_LARGE",
			     L_("%s 输出超过 256KB 上限"), what);
		return -1;
	}
	if (rc == -4) {
		(void)rd_err(e, "E_INTERNAL", L_("内部错误（内存不足）"));
		return -1;
	}
	if (rc == -1) {
		if (errno == ENOENT)
			(void)rd_err(e, "E_NOT_FOUND", L_("找不到 %s"), what);
		else if (errno == EACCES || errno == EPERM)
			(void)rd_err(e, "E_PERM",
				     L_("权限不足：无法执行 %s"), what);
		else
			(void)rd_err(e, "E_EXEC", L_("%s 启动失败：%.200s"),
				     what, err && err[0] ? err : strerror(errno));
		return -1;
	}
	return 0;
}

/* 非零退出映射（unavail=服务不可用提示子串；NULL=不判）。0=继续。 */
static int rd_exit_fail(rd_env *e, int exit_code, const char *err,
			const char *what, const char *unavail)
{
	if (!exit_code)
		return 0;
	if (unavail && err && strstr(err, unavail)) {
		(void)rd_err(e, "E_UNAVAILABLE", L_("%s 不可用：%.200s"),
			     what, err);
		return -1;
	}
	if (err && (strstr(err, "Permission denied") ||
		    strstr(err, "Operation not permitted") ||
		    strstr(err, "permission"))) {
		(void)rd_err(e, "E_PERM", L_("权限不足：%.200s"), err);
		return -1;
	}
	(void)rd_err(e, "E_EXEC", L_("%s 执行失败（exit=%d）：%.160s"), what,
		     exit_code, err ? err : "");
	return -1;
}

/* ---------------- A.1 service_status ---------------- */

static const char *const SS_KEYS[] = { "action", "unit", "limit", NULL };
static const char *const SS_PROPS[] = {
	"Id", "Description", "LoadState", "ActiveState", "SubState",
	"UnitFileState", "MainPID", "ExecMainStatus",
	"ActiveEnterTimestamp", "FragmentPath", NULL
};

static int rd_service_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "list", *unit = NULL, *sv, *bad;
	long long limit = 50;
	char exe[RD_MAX_PATH];
	const char *argv[32];
	int argc = 0;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;

	/* M1：4（exe/动作参数/--no-pager/终止 NULL）+ 2×属性 是 show 上限。 */
	_Static_assert(sizeof(argv) / sizeof(argv[0]) >=
		       4 + 2 * (sizeof(SS_PROPS) / sizeof(SS_PROPS[0]) - 1) + 1,
		       "service_status argv capacity");
#define SS_ARG(x) do { \
	if (argc < (int)(sizeof(argv) / sizeof(argv[0])) - 1) \
		argv[argc++] = (x); \
} while (0)

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, SS_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "list") && strcmp(action, "failed") &&
	    strcmp(action, "show") && strcmp(action, "timers"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 list/failed/show/timers）"));
	switch (rd_arg_str(a, "unit", &sv)) {
	case 1:
		unit = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 unit 必须是字符串"));
	}
	if (unit && !rd_name_ok(unit, 128,
				"abcdefghijklmnopqrstuvwxyz"
				"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				"0123456789@._:-"))
		return rd_err(e, "E_ARG",
			      L_("参数 unit 非法（≤128，字符集 [A-Za-z0-9@._:-]，首字符不得为 -）"));
	if (!strcmp(action, "show") && (!unit || !unit[0]))
		return rd_err(e, "E_ARG", L_("action=show 时必须提供 unit"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 200)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..200）"));

	if (!rd_exec_available("/usr/bin/systemctl"))
		return rd_err(e, "E_NOT_FOUND", L_("找不到 /usr/bin/systemctl"));
	rd_pref("/usr/bin/systemctl", exe, sizeof(exe));
	SS_ARG(exe);
	if (!strcmp(action, "list")) {
		SS_ARG("list-units");
		SS_ARG("--type=service");
		SS_ARG("--all");
	} else if (!strcmp(action, "failed")) {
		SS_ARG("list-units");
		SS_ARG("--failed");
	} else if (!strcmp(action, "timers")) {
		SS_ARG("list-timers");
		SS_ARG("--all");
	} else {
		SS_ARG("show");
		SS_ARG(unit);
	}
	SS_ARG("--no-pager");
	if (!strcmp(action, "show")) {
		size_t i;

		for (i = 0; SS_PROPS[i]; i++) {
			SS_ARG("-p");
			SS_ARG(SS_PROPS[i]);
		}
	} else {
		SS_ARG("--plain");
		SS_ARG("--no-legend");
	}
	argv[argc] = NULL;
#undef SS_ARG

	rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX, &out,
		       &outlen, &exit_code, &timed, err, sizeof(err));
	if (rd_spawn_fail(e, rc, timed, err, "systemctl"))
		return -1;
	if (rd_exit_fail(e, exit_code, err, "systemctl",
			 "not been booted")) {
		free(out);
		return -1;
	}
	if (!strcmp(action, "show")) {
		char *p = out;
		char *line;
		aik_json *props = aik_json_new_obj();
		size_t i;

		if (!props) {
			free(out);
			return rd_oom(e);
		}
		r->arr_key = NULL;
		for (i = 0; SS_PROPS[i]; i++)
			aik_json_obj_put(props, SS_PROPS[i],
					 aik_json_new_str(""));
		while ((line = rd_next_line(&p)) != NULL) {
			char *eq = strchr(line, '=');

			if (!eq)
				continue;
			*eq = '\0';
			if (rd_in_list(line, SS_PROPS))
				aik_json_obj_set(props, line,
						 aik_json_new_str(eq + 1));
		}
		free(out);
		o_str(r->data, "unit", unit);
		aik_json_obj_set(r->data, "properties", props);
		return rd_ok(r, e->out);
	}
	{
		char *p = out;
		char *line;
		size_t good = 0, cand = 0;

		r->arr_key = !strcmp(action, "timers") ? "timers" : "units";
		while ((line = rd_next_line(&p)) != NULL) {
			aik_json *o;
			char tok[5][160];
			char desc[200];
			int nt = 0;
			const char *q = line;

			tok[0][0] = '\0';
			while (nt < 5 && rd_tok(&q, tok[nt], sizeof(tok[0])))
				nt++;
			if (!tok[0][0] || !strcmp(tok[0], "UNIT") ||
			    !strcmp(tok[0], "NEXT") ||
			    !strcmp(tok[0], "0"))
				continue;
			cand++;
			if (!strcmp(action, "timers")) {
				char *cols[8];
				size_t nc = rd_split_cols(line, cols, 8);
				const char *un = NULL;
				size_t ci;

				if (nc >= 6) {
					un = cols[4];
				} else {
					for (ci = 0; ci < nc; ci++)
						if (strstr(cols[ci], ".timer"))
							un = cols[ci];
				}
				if (!un || !un[0])
					continue;
				if (good >= (size_t)limit)
					continue;
				o = aik_json_new_obj();
				if (!o)
					continue;
				o_str(o, "unit", un);
				o_str(o, "next", nc >= 6 ? cols[0] : "");
				o_str(o, "left", nc >= 6 ? cols[1] : "");
				o_str(o, "last", nc >= 6 ? cols[2] : "");
				o_str(o, "passed", nc >= 6 ? cols[3] : "");
				rd_list_add(&r->list, o);
				good++;
				continue;
			}
			if (nt < 4)
				continue;
			if (good >= (size_t)limit)
				continue;
			rd_rest(q, desc, sizeof(desc));
			{
				char dc[200];

				rd_clean_str(desc, dc, sizeof(dc), 120);
				o = aik_json_new_obj();
				if (!o)
					continue;
				o_str(o, "unit", tok[0]);
				o_str(o, "load", tok[1]);
				o_str(o, "active", tok[2]);
				o_str(o, "sub", tok[3]);
				o_str(o, "description", dc);
				rd_list_add(&r->list, o);
				good++;
			}
		}
		free(out);
		if (cand && !good)
			return rd_err(e, "E_PARSE",
				      L_("systemctl 输出格式无法解析（action=%s cand=%zu）"),
				      action, cand);
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.2 log_query ---------------- */

static const char *const LQ_KEYS[] = {
	"source", "unit", "priority", "since", "limit", "path", NULL
};
static const char *const LQ_FILE_ROOTS[] = { "/var/log", "/run/log", "/tmp",
					     NULL };

/* journal 记录（白名单字段）→ JSON。 */
static int rd_journal_record(const char *line, aik_json **out, int *redacted)
{
	aik_json *root = aik_json_parse(line, strlen(line), NULL, 0);
	aik_json *o;
	const aik_json *v;
	const char *msg = NULL, *unit = NULL, *pritxt = NULL, *ust = NULL;
	char cleaned[600], red[600];
	int64_t usec = 0;
	long long pri = -1, pid = -1;

	*out = NULL;
	if (!root)
		return -1;
	v = aik_json_get(root, "MESSAGE");
	if (v && aik_json_typeof(v) == AIK_JSON_STR)
		msg = aik_json_str(v);
	v = aik_json_get(root, "_SYSTEMD_UNIT");
	if (v && aik_json_typeof(v) == AIK_JSON_STR)
		unit = aik_json_str(v);
	v = aik_json_get(root, "SYSLOG_IDENTIFIER");
	if ((!unit || !unit[0]) && v && aik_json_typeof(v) == AIK_JSON_STR)
		unit = aik_json_str(v);
	v = aik_json_get(root, "PRIORITY");
	if (v && aik_json_typeof(v) == AIK_JSON_STR) {
		pritxt = aik_json_str(v);
		pri = atoll(pritxt);
	} else if (v && aik_json_typeof(v) == AIK_JSON_INT) {
		pri = aik_json_int(v);
	}
	v = aik_json_get(root, "__REALTIME_TIMESTAMP");
	if (v && aik_json_typeof(v) == AIK_JSON_STR)
		ust = aik_json_str(v);
	if (ust && ust[0])
		usec = (int64_t)strtoll(ust, NULL, 10);
	v = aik_json_get(root, "_PID");
	if (v && aik_json_typeof(v) == AIK_JSON_INT)
		pid = aik_json_int(v);
	else if (v && aik_json_typeof(v) == AIK_JSON_STR)
		pid = atoll(aik_json_str(v));
	if (msg) {
		char iso[64];

		rd_clean_str(msg, cleaned, sizeof(cleaned), 512);
		*redacted += rd_redact(cleaned, red, sizeof(red));
		o = aik_json_new_obj();
		if (!o) {
			aik_json_free(root);
			return -1;
		}
		rd_iso_from_us((long long)usec, iso, sizeof(iso));
		o_str(o, "ts", iso);
		o_str(o, "unit", unit ? unit : "");
		o_int(o, "priority", pri);
		o_str(o, "message", red);
		if (pid >= 0)
			o_int(o, "pid", pid);
		*out = o;
	}
	aik_json_free(root);
	return 0;
}

static int rd_log_query(rd_env *e, rd_args *a, rd_out *r)
{
	const char *source = "journal", *unit = NULL, *since = NULL;
	const char *path = NULL, *sv, *bad;
	long long priority = -1, limit = 50;
	char argvbuf[16];
	char opt[256];
	char exe[RD_MAX_PATH];
	const char *argv[16];
	int argc = 0;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc, redacted = 0;

	e->source = "journald";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, LQ_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "source", &sv)) {
	case 1:
		source = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 source 必须是字符串"));
	}
	if (strcmp(source, "journal") && strcmp(source, "dmesg") &&
	    strcmp(source, "file"))
		return rd_err(e, "E_ARG",
			      L_("参数 source 取值非法（允许 journal/dmesg/file）"));
	switch (rd_arg_str(a, "unit", &sv)) {
	case 1:
		unit = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 unit 必须是字符串"));
	}
	if (unit && !rd_name_ok(unit, 128,
				"abcdefghijklmnopqrstuvwxyz"
				"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				"0123456789@._:-"))
		return rd_err(e, "E_ARG", L_("参数 unit 非法"));
	switch (rd_arg_int(a, "priority", &priority)) {
	case 0:
		priority = -1;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 priority 必须是整数"));
	}
	if (priority != -1 && (priority < 0 || priority > 7))
		return rd_err(e, "E_ARG", L_("参数 priority 越界（允许 0..7）"));
	switch (rd_arg_str(a, "since", &sv)) {
	case 1:
		since = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 since 必须是字符串"));
	}
	if (since && (!since[0] || strlen(since) > 64 ||
		      !rd_charset_ok(since, "0123456789"
					     "abcdefghijklmnopqrstuvwxyz"
					     "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
					     ":._+ -")))
		return rd_err(e, "E_ARG",
			      L_("参数 since 非法（1..64，字符集 [0-9A-Za-z:._+ -]）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 200)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..200）"));
	switch (rd_arg_str(a, "path", &sv)) {
	case 1:
		path = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 path 必须是字符串"));
	}
	if (path && !rd_path_under(path, LQ_FILE_ROOTS))
		return rd_err(e, "E_ARG",
			      L_("参数 path 非法（须为 /var/log、/run/log 或 /tmp 下的绝对路径，禁止 ..）"));
	if (!strcmp(source, "file") && (!path || !path[0]))
		return rd_err(e, "E_ARG", L_("source=file 时必须提供 path"));
	if (strcmp(source, "file") && path && path[0])
		return rd_err(e, "E_ARG", L_("path 仅 source=file 可用"));
	if (strcmp(source, "journal") && unit && unit[0])
		return rd_err(e, "E_ARG", L_("unit 仅 source=journal 可用"));

	if (!strcmp(source, "journal")) {
		if (!rd_exec_available("/usr/bin/journalctl"))
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/bin/journalctl"));
		rd_pref("/usr/bin/journalctl", exe, sizeof(exe));
		argv[argc++] = exe;
		argv[argc++] = "--no-pager";
		argv[argc++] = "-o";
		argv[argc++] = "json";
		argv[argc++] = "-n";
		snprintf(argvbuf, sizeof(argvbuf), "%lld", limit);
		argv[argc++] = argvbuf;
		{
			char *heap[4];
			int nheap = 0;

			if (unit && unit[0]) {
				snprintf(opt, sizeof(opt), "--unit=%.128s",
					 unit);
				heap[nheap] = strdup(opt);
				if (!heap[nheap])
					return rd_oom(e);
				argv[argc++] = heap[nheap++];
			}
			if (priority >= 0) {
				snprintf(opt, sizeof(opt), "--priority=%lld",
					 priority);
				heap[nheap] = strdup(opt);
				if (!heap[nheap])
					return rd_oom(e);
				argv[argc++] = heap[nheap++];
			}
			if (since && since[0]) {
				snprintf(opt, sizeof(opt), "--since=%.64s",
					 since);
				heap[nheap] = strdup(opt);
				if (!heap[nheap])
					return rd_oom(e);
				argv[argc++] = heap[nheap++];
			}
			argv[argc] = NULL;
			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
			while (nheap > 0)
				free(heap[--nheap]);
		}
		if (rd_spawn_fail(e, rc, timed, err, "journalctl"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "journalctl",
				 "Failed to connect to bus"))
			return -1;
		{
			char *p = out, *line;
			size_t badn = 0, lc = 0;

			r->arr_key = "records";
			while ((line = rd_next_line(&p)) != NULL) {
				aik_json *o = NULL;

				if (!line[0])
					continue;
				lc++;
				if (rd_journal_record(line, &o, &redacted) != 0)
					badn++;
				else if (o)
					rd_list_add(&r->list, o);
			}
			free(out);
			if (lc && badn == lc)
				return rd_err(e, "E_PARSE",
					      L_("journal 输出格式无法解析"));
			o_int(r->data, "count", (long long)r->list.n);
			o_bool(r->data, "truncated", 0);
			o_str(r->data, "source", source);
			r->redacted = redacted;
			return rd_ok(r, e->out);
		}
	}
	if (!strcmp(source, "dmesg")) {
		if (!rd_exec_available("/usr/bin/dmesg"))
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/bin/dmesg"));
		rd_pref("/usr/bin/dmesg", exe, sizeof(exe));
		argv[argc++] = exe;
		argv[argc++] = "--color=never";
		argv[argc++] = "--time-format=iso";
		argv[argc] = NULL;
		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "dmesg"))
			return -1;
		if (exit_code != 0 && err[0] &&
		    (strstr(err, "read kernel buffer failed") ||
		     strstr(err, "Operation not permitted"))) {
			free(out);
			return rd_err(e, "E_UNAVAILABLE",
				      L_("dmesg 不可用（dmesg_restrict 或权限）：%.200s"),
				      err);
		}
		if (rd_exit_fail(e, exit_code, err, "dmesg", NULL)) {
			free(out);
			return -1;
		}
		{
			char *p = out, *line;
			size_t n = 0;

			e->source = "host";
			r->arr_key = "records";
			while ((line = rd_next_line(&p)) != NULL) {
				aik_json *o;
				char ts[80] = "", msg[600], red[600];
				const char *rest = line;

				if (!line[0])
					continue;
				if (line[0] == '[') {
					char *rb = strchr(line, ']');

					if (rb) {
						*rb = '\0';
						snprintf(ts, sizeof(ts), "%.70s",
							 line + 1);
						rest = rb + 1;
					}
				}
				if (n >= (size_t)limit)
					continue;
				rd_clean_str(rest, msg, sizeof(msg), 512);
				redacted += rd_redact(msg, red, sizeof(red));
				o = aik_json_new_obj();
				if (!o)
					continue;
				o_str(o, "ts", ts);
				o_str(o, "unit", "");
				o_int(o, "priority", -1);
				o_str(o, "message", red);
				rd_list_add(&r->list, o);
				n++;
			}
			free(out);
			o_int(r->data, "count", (long long)r->list.n);
			o_bool(r->data, "truncated", 0);
			o_str(r->data, "source", source);
			r->redacted = redacted;
			return rd_ok(r, e->out);
		}
	}
	/* source=file */
	{
		char pp[RD_MAX_PATH], real[RD_MAX_PATH];
		char *buf = NULL;
		size_t len = 0, total = 0, skip, n = 0;
		int pem = 0;
		char *p, *line;
		struct stat st;

		e->source = "host";
		rd_pref(path, pp, sizeof(pp));
		/* R4：先 lstat 拒符号链接，realpath 后复查仍在允许日志根下，
		 * open 带 O_NOFOLLOW——防 /tmp/x -> /etc/shadow 直读。 */
		if (lstat(pp, &st) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到或无权访问日志文件 %.300s"),
				      path);
		if (S_ISLNK(st.st_mode))
			return rd_err(e, "E_ARG",
				      L_("path 是符号链接（拒绝）"));
		if (!realpath(pp, real))
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到或无权访问日志文件 %.300s"),
				      path);
		if (!rd_real_under_roots(real, LQ_FILE_ROOTS))
			return rd_err(e, "E_ARG",
				      L_("path 解析后不在 /var/log、/run/log、/tmp 之下（拒绝）"));
		if (lstat(real, &st) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到或无权访问日志文件 %.300s"),
				      path);
		if (S_ISDIR(st.st_mode))
			return rd_err(e, "E_ARG", L_("path 是目录，不是文件"));
		if (st.st_size > (off_t)OCC_READ_EXEC_MAX)
			total = 1;
		if (rd_read_file(real, OCC_READ_EXEC_MAX, 1, 1, &buf,
				 &len) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("读取日志文件失败：%.200s"),
				      strerror(errno));
		/* 行数统计 → 只保留最后 limit 行 */
		{
			size_t cnt = 0, i;

			for (i = 0; i < len; i++)
				if (buf[i] == '\n')
					cnt++;
			if (len && buf[len - 1] != '\n')
				cnt++;
			skip = cnt > (size_t)limit ? cnt - (size_t)limit : 0;
		}
		r->arr_key = "records";
		p = buf;
		while ((line = rd_next_line(&p)) != NULL) {
			aik_json *o;
			char msg[600], red[600];
			int is_pem;

			if (!line[0])
				continue;
			/* PEM 状态对 skip/limit 行同样推进（BEGIN 可能在尾窗
			 * 之外，正文落在窗内）。 */
			is_pem = rd_pem_line(line, &pem);
			if (skip) {
				skip--;
				continue;
			}
			if (n >= (size_t)limit)
				continue;
			if (is_pem) {
				snprintf(msg, sizeof(msg), "%s",
					 "[REDACTED]");
				snprintf(red, sizeof(red), "%s",
					 "[REDACTED]");
				redacted++;
			} else {
				rd_clean_str(line, msg, sizeof(msg), 512);
				redacted += rd_redact(msg, red,
						      sizeof(red));
			}
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "ts", "");
			o_str(o, "unit", "");
			o_int(o, "priority", -1);
			o_str(o, "message", red);
			rd_list_add(&r->list, o);
			n++;
		}
		free(buf);
		o_int(r->data, "count", (long long)r->list.n);
		o_bool(r->data, "truncated", (int)total);
		o_str(r->data, "source", source);
		r->redacted = redacted;
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.3 process_list ---------------- */

static const char *const PL_KEYS[] = {
	"action", "pid", "sort", "limit", "include_cmdline", NULL
};

typedef struct {
	long long pid, ppid, rss_kb, threads;
	unsigned uid;
	char comm[80];
	char state[8];
	double cpu;
} rd_proc;

static int rd_proc_sort_key;

static int rd_proc_cmp(const void *a, const void *b)
{
	const rd_proc *x = a, *y = b;

	if (rd_proc_sort_key == 1) {
		if (x->cpu < y->cpu)
			return 1;
		if (x->cpu > y->cpu)
			return -1;
	} else if (rd_proc_sort_key == 2) {
		if (x->rss_kb < y->rss_kb)
			return 1;
		if (x->rss_kb > y->rss_kb)
			return -1;
	}
	return x->pid < y->pid ? -1 : x->pid > y->pid ? 1 : 0;
}

static int rd_read_uptime(double *out)
{
	char pp[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;
	double up = 0;
	int rc;

	rd_pref("/proc/uptime", pp, sizeof(pp));
	rc = rd_read_text(pp, 4096, &buf, &len);
	if (rc != 0)
		return -1;
	up = strtod(buf, NULL);
	free(buf);
	if (up <= 0)
		up = 1;
	*out = up;
	return 0;
}

/* 读 /proc/<pid>/stat → rd_proc（comm/state/ppid/threads/rss/cpu ticks）。 */
static int rd_proc_stat(const char *pp, rd_proc *pr, double uptime, long hz)
{
	char *buf = NULL;
	size_t len = 0;
	char *lp, *rp;
	long long tok[24];
	int i;

	if (rd_read_text(pp, 8192, &buf, &len) != 0)
		return -1;
	lp = strchr(buf, '(');
	rp = strrchr(buf, ')');
	if (!lp || !rp || rp < lp) {
		free(buf);
		errno = EINVAL;
		return -1;
	}
	rd_clean(lp + 1, (size_t)(rp - lp - 1), pr->comm, sizeof(pr->comm),
		 64);
	pr->pid = atoll(buf);
	{
		const char *q = rp + 1;
		char t[64];

		for (i = 0; i < 24; i++) {
			if (!rd_tok(&q, t, sizeof(t)))
				break;
			tok[i] = atoll(t);
			if (i == 0)
				snprintf(pr->state, sizeof(pr->state), "%.7s", t);
		}
		if (i < 22) {
			free(buf);
			errno = EINVAL;
			return -1;
		}
	}
	pr->ppid = tok[1];
	/* utime/stime：state 是字段 3，tok[11]/tok[12] */
	pr->threads = tok[17];
	pr->rss_kb = tok[21] * (sysconf(_SC_PAGESIZE) / 1024);
	if (uptime > 0 && hz > 0)
		pr->cpu = ((double)(tok[11] + tok[12]) / (double)hz /
			   uptime) * 100.0;
	pr->uid = 0;
	free(buf);
	return 0;
}

static int rd_proc_uid(const char *dir, unsigned *uid)
{
	char path[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;

	rd_join(path, sizeof(path), dir, "/status");
	if (rd_read_text(path, 16384, &buf, &len) != 0)
		return -1;
	{
		char *p = buf, *line;

		while ((line = rd_next_line(&p)) != NULL) {
			if (!strncmp(line, "Uid:", 4)) {
				*uid = (unsigned)strtoul(line + 4, NULL, 10);
				free(buf);
				return 0;
			}
		}
	}
	free(buf);
	return 0;
}

static int rd_process_list(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "list", *sort = "cpu", *sv, *bad;
	long long pid = -1, limit = 50;
	int include_cmdline = 0;
	char procp[RD_MAX_PATH];

	e->source = "proc";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, PL_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "list") && strcmp(action, "info") &&
	    strcmp(action, "top"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 list/info/top）"));
	switch (rd_arg_str(a, "sort", &sv)) {
	case 1:
		sort = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 sort 必须是字符串"));
	}
	if (strcmp(sort, "cpu") && strcmp(sort, "rss") && strcmp(sort, "pid"))
		return rd_err(e, "E_ARG",
			      L_("参数 sort 取值非法（允许 cpu/rss/pid）"));
	switch (rd_arg_int(a, "pid", &pid)) {
	case 0:
		pid = -1;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 pid 必须是整数"));
	}
	if (pid != -1 && (pid < 1 || pid > 4194304))
		return rd_err(e, "E_ARG", L_("参数 pid 越界（允许 1..4194304）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 200)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..200）"));
	switch (rd_arg_bool(a, "include_cmdline", &include_cmdline)) {
	case 0:
		include_cmdline = 0;
		break;
	case -1:
		return rd_err(e, "E_ARG",
			      L_("参数 include_cmdline 必须是布尔"));
	}
	if (!strcmp(action, "info") && pid < 0)
		return rd_err(e, "E_ARG", L_("action=info 时必须提供 pid"));
	rd_pref("/proc", procp, sizeof(procp));

	if (!strcmp(action, "info")) {
		char dir[RD_MAX_PATH], p[RD_MAX_PATH];
		char *buf = NULL;
		size_t len = 0;
		aik_json *status = aik_json_new_obj();
		aik_json *io = aik_json_new_obj();
		char cg[600] = "";

		if (!status || !io)
			return rd_oom(e);
		rd_join(dir, sizeof(dir), procp, "/");
	rd_join_int(dir, sizeof(dir), dir, pid, "");
		if (access(dir, F_OK) != 0)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /proc/%lld"), pid);
		rd_join(p, sizeof(p), dir, "/status");
		if (rd_read_text(p, 65536, &buf, &len) != 0) {
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("读取进程状态失败：%.160s"),
				      strerror(errno));
		}
		{
			char *pp = buf, *line;

			while ((line = rd_next_line(&pp)) != NULL) {
				const char *keys[] = { "Name", "State", "PPid",
						       "Uid", "Threads",
						       "VmRSS", NULL };
				size_t i;

				for (i = 0; keys[i]; i++) {
					size_t kl = strlen(keys[i]);
					char val[160];

					if (strncmp(line, keys[i], kl) ||
					    line[kl] != ':')
						continue;
					{
						const char *vs = line + kl + 1;

						while (*vs == ' ' || *vs == '	')
							vs++;
						rd_clean_str(vs, val,
							     sizeof(val), 120);
					}
					o_str(status, keys[i], val);
					break;
				}
			}
		}
		free(buf);
		buf = NULL;
		rd_join(p, sizeof(p), dir, "/io");
		if (rd_read_text(p, 16384, &buf, &len) == 0) {
			char *pp = buf, *line;

			while ((line = rd_next_line(&pp)) != NULL) {
				char *colon = strchr(line, ':');

				if (!colon)
					continue;
				*colon = '\0';
				if (!strcmp(line, "read_bytes") ||
				    !strcmp(line, "write_bytes"))
					o_int(io, line,
					      atoll(colon + 1));
			}
			free(buf);
			buf = NULL;
		}
		rd_join(p, sizeof(p), dir, "/cgroup");
		if (rd_read_text(p, 4096, &buf, &len) == 0) {
			char *nl = strchr(buf, '\n');

			if (nl)
				*nl = '\0';
			rd_clean_str(buf, cg, sizeof(cg), 400);
			free(buf);
			buf = NULL;
		}
		o_int(r->data, "pid", pid);
		aik_json_obj_set(r->data, "status", status);
		aik_json_obj_set(r->data, "io", io);
		o_str(r->data, "cgroup", cg);
		if (include_cmdline) {
			char cmd[600], red[600];

			rd_join(p, sizeof(p), dir, "/cmdline");
			if (rd_read_text(p, 4096, &buf, &len) == 0) {
				rd_clean(buf, len, cmd, sizeof(cmd), 256);
				(void)rd_redact(cmd, red, sizeof(red));
				o_str(r->data, "cmdline", red);
				free(buf);
			}
		}
		return rd_ok(r, e->out);
	}
	/* list/top：枚举 /proc/<pid> */
	{
		DIR *d = opendir(procp);
		struct dirent *de;
		rd_proc *arr = NULL;
		size_t n = 0, cap = 0, i;
		double uptime = 0;
		long hz = sysconf(_SC_CLK_TCK);

		if (!d)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("无法读取 /proc：%.160s"),
				      strerror(errno));
		(void)rd_read_uptime(&uptime);
		if (hz <= 0)
			hz = 100;
		while ((de = readdir(d)) != NULL) {
			char *end = NULL;
			long v;
			char sb[RD_MAX_PATH];
			rd_proc pr;

			if (de->d_name[0] < '0' || de->d_name[0] > '9')
				continue;
			v = strtol(de->d_name, &end, 10);
			if (!end || *end || v < 1)
				continue;
			rd_join(sb, sizeof(sb), procp, "/");
			rd_join(sb, sizeof(sb), sb, de->d_name);
			rd_join(sb, sizeof(sb), sb, "/stat");
			memset(&pr, 0, sizeof(pr));
			if (rd_proc_stat(sb, &pr, uptime, hz) != 0)
				continue;
			{
				char dir[RD_MAX_PATH];

				rd_join(dir, sizeof(dir), procp, "/");
				rd_join(dir, sizeof(dir), dir, de->d_name);
				(void)rd_proc_uid(dir, &pr.uid);
			}
			if (n == cap) {
				size_t nc = cap ? cap * 2 : 64;
				rd_proc *na = realloc(arr,
						      nc * sizeof(*na));

				if (!na)
					break;
				arr = na;
				cap = nc;
			}
			arr[n++] = pr;
		}
		closedir(d);
		rd_proc_sort_key = !strcmp(sort, "rss") ? 2 :
				   !strcmp(sort, "pid") ? 0 : 1;
		qsort(arr, n, sizeof(*arr), rd_proc_cmp);
		r->arr_key = "processes";
		{
			size_t emit = n < (size_t)limit ? n : (size_t)limit;

			for (i = 0; i < emit; i++) {
				aik_json *o = aik_json_new_obj();

				if (!o)
					continue;
				o_int(o, "pid", arr[i].pid);
				o_int(o, "ppid", arr[i].ppid);
				o_int(o, "uid", (long long)arr[i].uid);
				o_str(o, "comm", arr[i].comm);
				o_str(o, "state", arr[i].state);
				o_int(o, "rss_kb", arr[i].rss_kb);
				{
					char num[64];

					snprintf(num, sizeof(num), "%.2f",
						 arr[i].cpu);
					o_str(o, "cpu_pct", num);
				}
				o_int(o, "threads", arr[i].threads);
				if (include_cmdline) {
					char sb[RD_MAX_PATH], cmd[600],
					     red[600];
					char *buf = NULL;
					size_t len = 0;

					rd_join_int(sb, sizeof(sb), procp, arr[i].pid,
						   "/cmdline");
					if (rd_read_text(sb, 4096, &buf,
							 &len) == 0) {
						rd_clean(buf, len, cmd,
							 sizeof(cmd), 256);
						(void)rd_redact(cmd, red,
								sizeof(red));
						o_str(o, "cmdline", red);
						free(buf);
					}
				}
				rd_list_add(&r->list, o);
			}
		}
		free(arr);
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.4 disk_usage ---------------- */

static const char *const DU_KEYS[] = { "action", "path", "depth", "limit",
				       NULL };
static const char *const DU_ROOTS[] = { "/", "/var", "/tmp", "/var/log",
					"/var/ai", "/home", NULL };

static int rd_disk_usage(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "df", *path = NULL, *sv, *bad;
	long long depth = 1, limit = 20;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, DU_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "df") && strcmp(action, "du") &&
	    strcmp(action, "stat") && strcmp(action, "mounts"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 df/du/stat/mounts）"));
	switch (rd_arg_str(a, "path", &sv)) {
	case 1:
		path = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 path 必须是字符串"));
	}
	if (path && !rd_path_under(path, DU_ROOTS))
		return rd_err(e, "E_ARG",
			      L_("参数 path 非法（须为 /、/var、/tmp、/var/log、/var/ai、/home 下的绝对路径，禁止 ..）"));
	if ((!strcmp(action, "du") || !strcmp(action, "stat")) &&
	    (!path || !path[0]))
		return rd_err(e, "E_ARG", L_("%s 时必须提供 path"), action);
	switch (rd_arg_int(a, "depth", &depth)) {
	case 0:
		depth = 1;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 depth 必须是整数"));
	}
	if (depth < 1 || depth > 3)
		return rd_err(e, "E_ARG", L_("参数 depth 越界（允许 1..3）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 20;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 100)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..100）"));

	if (!strcmp(action, "df")) {
		char *p, *line;
		size_t n = 0, cand = 0;

		if (!rd_exec_available("/usr/bin/df"))
			return rd_err(e, "E_NOT_FOUND", L_("找不到 /usr/bin/df"));
		rd_pref("/usr/bin/df", exe, sizeof(exe));
		{
			const char *argv[] = { exe, "-P", "-k", NULL };

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
		}
		if (rd_spawn_fail(e, rc, timed, err, "df"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "df", NULL))
			return -1;
		r->arr_key = "filesystems";
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char t[6][128];
			int nt = 0;
			const char *q = line;
			aik_json *o;

			while (nt < 6 && rd_tok(&q, t[nt], sizeof(t[0])))
				nt++;
			if (!nt || !strcmp(t[0], "Filesystem"))
				continue;
			if (nt < 6)
				continue;
			cand++;
			if (n >= (size_t)limit)
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "mount", t[5]);
			o_str(o, "fstype", "");
			o_int(o, "total_bytes", atoll(t[1]) * 1024);
			o_int(o, "used_bytes", atoll(t[2]) * 1024);
			o_int(o, "avail_bytes", atoll(t[3]) * 1024);
			o_int(o, "used_pct", atoll(t[4]));
			rd_list_add(&r->list, o);
			n++;
		}
		free(out);
		if (cand && !n)
			return rd_err(e, "E_PARSE", L_("df 输出格式无法解析"));
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "du")) {
		char pp[RD_MAX_PATH], real[RD_MAX_PATH], dbuf[16];
		char *p, *line;
		size_t n = 0, cand = 0;

		if (!rd_exec_available("/usr/bin/du"))
			return rd_err(e, "E_NOT_FOUND", L_("找不到 /usr/bin/du"));
		rd_pref(path, pp, sizeof(pp));
		if (!realpath(pp, real))
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到路径 %.300s"), path);
		rd_pref("/usr/bin/du", exe, sizeof(exe));
		snprintf(dbuf, sizeof(dbuf), "%lld", depth);
		{
			const char *argv[] = { exe, "-x", "-d", dbuf, "-k",
					       "--", real, NULL };

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
		}
		if (rd_spawn_fail(e, rc, timed, err, "du"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "du", NULL))
			return -1;
		r->arr_key = "entries";
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *sp = strpbrk(line, " \t");
			aik_json *o;

			if (!line[0])
				continue;
			cand++;
			if (n >= (size_t)limit)
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			if (sp) {
				char kb[32];
				size_t kl = (size_t)(sp - line);

				if (kl >= sizeof(kb))
					kl = sizeof(kb) - 1;
				memcpy(kb, line, kl);
				kb[kl] = '\0';
				o_int(o, "bytes", atoll(kb) * 1024);
				while (*sp == ' ' || *sp == '\t')
					sp++;
				o_str(o, "path", sp);
			} else {
				o_int(o, "bytes", 0);
				o_str(o, "path", line);
			}
			rd_list_add(&r->list, o);
			n++;
		}
		free(out);
		if (cand && !n)
			return rd_err(e, "E_PARSE", L_("du 输出格式无法解析"));
		o_str(r->data, "path", path);
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "stat")) {
		char pp[RD_MAX_PATH], real[RD_MAX_PATH], tbuf[64];
		struct stat st;
		aik_json *o;

		rd_pref(path, pp, sizeof(pp));
		if (!realpath(pp, real))
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到路径 %.300s"), path);
		if (lstat(pp, &st) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("lstat 失败：%.160s"),
				      strerror(errno));
		o = aik_json_new_obj();
		if (!o)
			return rd_oom(e);
		o_str(o, "path", path);
		o_int(o, "size", (long long)st.st_size);
		{
			char mode[32];

			snprintf(mode, sizeof(mode), "%o",
				 (unsigned)st.st_mode);
			o_str(o, "mode", mode);
		}
		o_int(o, "uid", (long long)st.st_uid);
		o_int(o, "gid", (long long)st.st_gid);
		rd_iso_from_time(st.st_mtime, tbuf, sizeof(tbuf));
		o_str(o, "mtime", tbuf);
		o_bool(o, "is_dir", S_ISDIR(st.st_mode));
		o_bool(o, "is_link", S_ISLNK(st.st_mode));
		aik_json_obj_set(r->data, "stat", o);
		return rd_ok(r, e->out);
	}
	/* mounts */
	{
		char pp[RD_MAX_PATH];
		char *buf = NULL;
		size_t len = 0, n = 0, cand = 0;
		char *p, *line;

		rd_pref("/proc/mounts", pp, sizeof(pp));
		if (rd_read_text(pp, OCC_READ_EXEC_MAX, &buf, &len) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("无法读取 /proc/mounts"));
		r->arr_key = "mounts";
		p = buf;
		while ((line = rd_next_line(&p)) != NULL) {
			char t[5][256];
			int nt = 0;
			const char *q = line;
			aik_json *o;
			char opts[256], red[300];

			while (nt < 5 && rd_tok(&q, t[nt], sizeof(t[0])))
				nt++;
			if (nt < 4)
				continue;
			cand++;
			if (n >= (size_t)limit)
				continue;
			rd_clean_str(t[3], opts, sizeof(opts), 200);
			(void)rd_redact(opts, red, sizeof(red));
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "source", t[0]);
			o_str(o, "target", t[1]);
			o_str(o, "fstype", t[2]);
			o_str(o, "options", red);
			rd_list_add(&r->list, o);
			n++;
		}
		free(buf);
		if (cand && !n)
			return rd_err(e, "E_PARSE",
				      L_("/proc/mounts 格式无法解析"));
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.5 pkg_status ---------------- */

static const char *const PK_KEYS[] = { "action", "package", "limit", "query",
				       NULL };

static int rd_pkg_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "installed", *package = NULL, *query = NULL;
	const char *sv, *bad;
	long long limit = 200;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, PK_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "installed") && strcmp(action, "updates") &&
	    strcmp(action, "policy") && strcmp(action, "info"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 installed/updates/policy/info）"));
	switch (rd_arg_str(a, "package", &sv)) {
	case 1:
		package = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 package 必须是字符串"));
	}
	if (package &&
	    !rd_name_ok(package, 128, "abcdefghijklmnopqrstuvwxyz"
				      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				      "0123456789+.:~_-"))
		return rd_err(e, "E_ARG",
			      L_("参数 package 非法（≤128，字符集 [A-Za-z0-9+.:~_-]，首字符不得为 -）"));
	if ((!strcmp(action, "policy") || !strcmp(action, "info")) &&
	    (!package || !package[0]))
		return rd_err(e, "E_ARG", L_("%s 时必须提供 package"),
			      action);
	switch (rd_arg_str(a, "query", &sv)) {
	case 1:
		query = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 query 必须是字符串"));
	}
	if (query &&
	    (!query[0] || strlen(query) > 64 ||
	     !rd_charset_ok(query, "abcdefghijklmnopqrstuvwxyz"
				   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				   "0123456789+.:~_-")))
		return rd_err(e, "E_ARG",
			      L_("参数 query 非法（≤64，字符集 [A-Za-z0-9+.:~_-]）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 200;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 500)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..500）"));

	if (!strcmp(action, "installed")) {
		char *p, *line;
		size_t n = 0, cand = 0;
		const char *argv[8];

		if (!rd_exec_available("/usr/bin/dpkg-query"))
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/bin/dpkg-query"));
		rd_pref("/usr/bin/dpkg-query", exe, sizeof(exe));
		argv[0] = exe;
		argv[1] = "-W";
		argv[2] = "-f";
		argv[3] = "${Package}\\t${Version}\\t${Status}\\n";
		argv[4] = NULL;
		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "dpkg-query"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "dpkg-query", NULL))
			return -1;
		r->arr_key = "packages";
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *t1, *t2;
			aik_json *o;

			if (!line[0])
				continue;
			t1 = strchr(line, '\t');
			if (!t1)
				continue;
			*t1++ = '\0';
			t2 = strchr(t1, '\t');
			if (!t2)
				continue;
			*t2++ = '\0';
			if (query && query[0] && !strstr(line, query))
				continue;
			cand++;
			if (n >= (size_t)limit)
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "name", line);
			o_str(o, "version", t1);
			o_str(o, "status", t2);
			rd_list_add(&r->list, o);
			n++;
		}
		free(out);
		if (cand && !n && !query)
			return rd_err(e, "E_PARSE",
				      L_("dpkg-query 输出格式无法解析"));
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "updates")) {
		char *p, *line;
		size_t n = 0;

		if (!rd_exec_available("/usr/bin/apt"))
			return rd_err(e, "E_NOT_FOUND", L_("找不到 /usr/bin/apt"));
		rd_pref("/usr/bin/apt", exe, sizeof(exe));
		{
			const char *argv[] = { exe, "list", "--upgradable",
					       NULL };

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
		}
		if (rd_spawn_fail(e, rc, timed, err, "apt"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "apt", NULL))
			return -1;
		r->arr_key = "updates";
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *slash, *sp1, *sp2, *cur;
			char name[160], candv[160], cu[160] = "";
			aik_json *o;

			if (!line[0] || !strncmp(line, "Listing", 7) ||
			    !strncmp(line, "WARNING", 7))
				continue;
			slash = strchr(line, '/');
			if (!slash) {
				if (strstr(line, "upgradable"))
					continue;
				continue;
			}
			{
				size_t nl = (size_t)(slash - line);

				if (nl >= sizeof(name))
					nl = sizeof(name) - 1;
				memcpy(name, line, nl);
				name[nl] = '\0';
			}
			sp1 = strchr(slash, ' ');
			if (!sp1)
				continue;
			while (*sp1 == ' ')
				sp1++;
			sp2 = strchr(sp1, ' ');
			if (sp2) {
				size_t cl = (size_t)(sp2 - sp1);

				if (cl >= sizeof(candv))
					cl = sizeof(candv) - 1;
				memcpy(candv, sp1, cl);
				candv[cl] = '\0';
			} else {
				snprintf(candv, sizeof(candv), "%s", sp1);
			}
			cur = strstr(line, "[upgradable from: ");
			if (cur) {
				char *e;

				cur += strlen("[upgradable from: ");
				e = strchr(cur, ']');
				if (e) {
					size_t cl = (size_t)(e - cur);

					if (cl >= sizeof(cu))
						cl = sizeof(cu) - 1;
					memcpy(cu, cur, cl);
					cu[cl] = '\0';
				}
			}
			if (n >= (size_t)limit)
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "name", name);
			o_str(o, "current", cu);
			o_str(o, "candidate", candv);
			rd_list_add(&r->list, o);
			n++;
		}
		free(out);
		if (!n) {
			/* apt 无输出/无升级项：诚实空列表（不是解析失败） */
			o_int(r->data, "count", 0);
			return rd_ok(r, e->out);
		}
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "policy")) {
		char *p, *line;
		char installed[256] = "", candv[256] = "", repo[300] = "";
		aik_json *o;

		if (!rd_exec_available("/usr/bin/apt-cache"))
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/bin/apt-cache"));
		rd_pref("/usr/bin/apt-cache", exe, sizeof(exe));
		{
			const char *argv[] = { exe, "policy", package, NULL };

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
		}
		if (rd_spawn_fail(e, rc, timed, err, "apt-cache"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "apt-cache", NULL))
			return -1;
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			const char *s = line;

			while (*s == ' ')
				s++;
			if (!strncmp(s, "Installed:", 10)) {
				s += 10;
				while (*s == ' ')
					s++;
				snprintf(installed, sizeof(installed), "%.200s",
					 s);
			} else if (!strncmp(s, "Candidate:", 10)) {
				s += 10;
				while (*s == ' ')
					s++;
				snprintf(candv, sizeof(candv), "%.200s", s);
			} else if (!repo[0] && strstr(s, "http")) {
				char *u = strstr(s, "http");

				snprintf(repo, sizeof(repo), "%.250s", u);
			}
		}
		free(out);
		if (!installed[0] && !candv[0])
			return rd_err(e, "E_NOT_FOUND",
				      L_("apt-cache 找不到包 %.120s"),
				      package);
		o = aik_json_new_obj();
		if (!o)
			return rd_oom(e);
		o_str(o, "name", package);
		o_str(o, "installed", installed);
		o_str(o, "candidate", candv);
		o_str(o, "repo", repo);
		rd_list_add(&r->list, o);
		r->arr_key = "packages";
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	/* info */
	{
		char *p, *line;
		char desc[300] = "";
		const char *pk = "", *ver = "", *stat = "", *dep = "";

		if (!rd_exec_available("/usr/bin/dpkg-query"))
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/bin/dpkg-query"));
		rd_pref("/usr/bin/dpkg-query", exe, sizeof(exe));
		{
			const char *argv[] = { exe, "-s", package, NULL };

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
		}
		if (rd_spawn_fail(e, rc, timed, err, "dpkg-query"))
			return -1;
		if (exit_code != 0 &&
		    (strstr(err, "is not installed") ||
		     strstr(err, "no packages found"))) {
			free(out);
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到包 %.120s"), package);
		}
		if (rd_exit_fail(e, exit_code, err, "dpkg-query", NULL)) {
			free(out);
			return -1;
		}
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			const char *vs = NULL;

			if (!strncmp(line, "Package:", 8))
				vs = line + 8;
			else if (!strncmp(line, "Version:", 8))
				vs = line + 8;
			else if (!strncmp(line, "Status:", 7))
				vs = line + 7;
			else if (!strncmp(line, "Depends:", 8))
				vs = line + 8;
			if (!vs && !strncmp(line, "Description:", 12)) {
				const char *d2 = line + 12;

				while (*d2 == ' ')
					d2++;
				rd_clean_str(d2, desc, sizeof(desc), 200);
				continue;
			}
			if (vs) {
				while (*vs == ' ' || *vs == '	')
					vs++;
				if (!strncmp(line, "Package:", 8))
					pk = vs;
				else if (!strncmp(line, "Version:", 8))
					ver = vs;
				else if (!strncmp(line, "Status:", 7))
					stat = vs;
				else
					dep = vs;
			}
		}
		{
			char t1[160], t2[160], t3[160], t4[600];

			rd_clean_str(pk, t1, sizeof(t1), 120);
			rd_clean_str(ver, t2, sizeof(t2), 120);
			rd_clean_str(stat, t3, sizeof(t3), 120);
			rd_clean_str(dep, t4, sizeof(t4), 400);
			o_str(r->data, "package", t1[0] ? t1 : package);
			o_str(r->data, "version", t2);
			o_str(r->data, "status", t3);
			o_str(r->data, "depends", t4);
			o_str(r->data, "description", desc);
		}
		free(out);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.6 session_list ---------------- */

static const char *const SL_KEYS[] = { "action", "session", "limit", NULL };
static const char *const SL_PROPS[] = { "Id", "User", "Name", "Seat", "TTY",
					"State", "Timestamp", NULL };

static int rd_session_list(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "list", *session = NULL, *sv, *bad;
	long long limit = 50;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];

	e->source = "loginctl";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, SL_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "list") && strcmp(action, "show"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 list/show）"));
	switch (rd_arg_str(a, "session", &sv)) {
	case 1:
		session = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 session 必须是字符串"));
	}
	if (session &&
	    !rd_name_ok(session, 64, "abcdefghijklmnopqrstuvwxyz"
				     "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
				     "0123456789_.:-"))
		return rd_err(e, "E_ARG",
			      L_("参数 session 非法（≤64，字符集 [A-Za-z0-9_.:-]，首字符不得为 -）"));
	if (!strcmp(action, "show") && (!session || !session[0]))
		return rd_err(e, "E_ARG", L_("action=show 时必须提供 session"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 100)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..100）"));
	if (!rd_exec_available("/usr/bin/loginctl"))
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /usr/bin/loginctl"));
	rd_pref("/usr/bin/loginctl", exe, sizeof(exe));
	if (!strcmp(action, "list")) {
		const char *argv[] = { exe, "list-sessions", "--no-legend",
				       "--no-pager", NULL };
		char *p, *line;
		size_t n = 0;

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "loginctl"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "loginctl",
				 "Failed to connect to bus"))
			return -1;
		r->arr_key = "sessions";
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char t[6][128];
			int nt = 0;
			const char *q = line;
			aik_json *o;

			while (nt < 6 && rd_tok(&q, t[nt], sizeof(t[0])))
				nt++;
			if (!nt || !strcmp(t[0], "SESSION"))
				continue;
			if (nt < 2)
				continue;
			if (n >= (size_t)limit)
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "id", t[0]);
			o_int(o, "uid", atoll(t[1]));
			o_str(o, "user", nt > 2 ? t[2] : "");
			o_str(o, "seat", nt > 3 ? t[3] : "");
			o_str(o, "tty", nt > 4 ? t[4] : "");
			o_str(o, "state", "");
			o_str(o, "since", "");
			rd_list_add(&r->list, o);
			n++;
		}
		free(out);
		o_int(r->data, "count", (long long)r->list.n);
		return rd_ok(r, e->out);
	}
	{
		const char *argv[24];
		int argc = 0;
		size_t i;
		char *p, *line;
		aik_json *props = aik_json_new_obj();
		int remote = 0;

		if (!props)
			return rd_oom(e);
		argv[argc++] = exe;
		argv[argc++] = "show-session";
		argv[argc++] = session;
		argv[argc++] = "--no-pager";
		for (i = 0; SL_PROPS[i]; i++) {
			argv[argc++] = "-p";
			argv[argc++] = SL_PROPS[i];
		}
		argv[argc++] = "-p";
		argv[argc++] = "Remote";
		argv[argc] = NULL;
		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "loginctl")) {
			aik_json_free(props);
			return -1;
		}
		if (rd_exit_fail(e, exit_code, err, "loginctl",
				 "Failed to connect to bus")) {
			aik_json_free(props);
			return -1;
		}
		for (i = 0; SL_PROPS[i]; i++)
			aik_json_obj_put(props, SL_PROPS[i],
					 aik_json_new_str(""));
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *eq = strchr(line, '=');

			if (!eq)
				continue;
			*eq = '\0';
			if (!strcmp(line, "Remote")) {
				remote = !strcmp(eq + 1, "yes");
				continue;
			}
			if (!rd_in_list(line, SL_PROPS))
				continue;
			if (!strcmp(line, "Timestamp")) {
				char iso[64];

				rd_iso_from_us((long long)strtoll(eq + 1,
								 NULL, 10),
					       iso, sizeof(iso));
				aik_json_obj_set(props, line,
						 aik_json_new_str(
							 iso[0] ? iso :
							 eq + 1));
			} else {
				aik_json_obj_set(props, line,
						 aik_json_new_str(eq + 1));
			}
		}
		free(out);
		o_str(r->data, "id", session);
		aik_json_obj_set(r->data, "properties", props);
		o_bool(r->data, "remote_present", remote);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.7 boot_status ---------------- */

static const char *const BS_KEYS[] = { "action", "limit", NULL };

/* 读 cmdline 并脱敏；返回替换数。 */
static int rd_read_cmdline(char *dst, size_t cap, int *redacted)
{
	char pp[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;
	char clean[4200], red[4400];
	int n;

	rd_pref("/proc/cmdline", pp, sizeof(pp));
	if (rd_read_text(pp, 4096, &buf, &len) != 0)
		return -1;
	while (len && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		buf[--len] = '\0';
	rd_clean_str(buf, clean, sizeof(clean), 4000);
	n = rd_redact(clean, red, sizeof(red));
	*redacted += n;
	{
		size_t rl = strlen(red);

		if (rl >= cap)
			rl = cap - 1;
		memcpy(dst, red, rl);
		dst[rl] = '\0';
	}
	free(buf);
	return 0;
}

static int rd_slot_state(char *stable, char *next, char *trying,
			 char *last, size_t cap, int *present)
{
	char pp[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;
	char *p, *line;

	memset(stable, 0, cap);
	memset(next, 0, cap);
	memset(trying, 0, cap);
	memset(last, 0, cap);
	*present = 0;
	rd_pref("/boot/aik-slot-state", pp, sizeof(pp));
	if (rd_read_text(pp, 16384, &buf, &len) == 0) {
		*present = 1;
		p = buf;
		while ((line = rd_next_line(&p)) != NULL) {
			char *eq = strchr(line, '=');

			if (!eq)
				eq = strchr(line, ':');
			if (!eq)
				continue;
			*eq = '\0';
			if (!strcmp(line, "stable"))
				snprintf(stable, cap, "%.120s", eq + 1);
			else if (!strcmp(line, "next"))
				snprintf(next, cap, "%.120s", eq + 1);
			else if (!strcmp(line, "trying"))
				snprintf(trying, cap, "%.120s", eq + 1);
			else if (!strcmp(line, "last_result"))
				snprintf(last, cap, "%.120s", eq + 1);
		}
		free(buf);
		buf = NULL;
	}
	rd_pref("/boot/grub/grubenv", pp, sizeof(pp));
	if (rd_read_text(pp, 1024, &buf, &len) == 0) {
		*present = 1;
		p = buf;
		while ((line = rd_next_line(&p)) != NULL) {
			char *eq = strchr(line, '=');

			if (!eq || line[0] == '#')
				continue;
			*eq = '\0';
			if (!strcmp(line, "stable_entry") && !stable[0])
				snprintf(stable, cap, "%.120s", eq + 1);
		}
		free(buf);
	}
	return 0;
}

/* systemd-analyze time 解析：各相位毫秒。 */
static int rd_parse_analyze_time(const char *out, double *fw, double *ld,
				 double *kn, double *us, double *tot)
{
	static const char *const tags[] = { "(firmware)", "(loader)",
					    "(kernel)", "(userspace)", NULL };
	double *slots[4] = { fw, ld, kn, us };
	size_t i;
	char *p = (char *)out;
	char *line;

	while ((line = rd_next_line(&p)) != NULL) {
		if (!strstr(line, "Startup finished"))
			continue;
		for (i = 0; tags[i]; i++) {
			const char *t = strstr(line, tags[i]);
			const char *b, *e;
			char tmp[64];

			if (!t)
				continue;
			e = t;
			while (e > line && e[-1] == ' ')
				e--;
			b = e;
			while (b > line && b[-1] != ' ' && b[-1] != '+')
				b--;
			while (b < e && !(isdigit((unsigned char)*b) ||
					  *b == '.' || *b == '-'))
				b++;
			if (e - b < (int)sizeof(tmp)) {
				memcpy(tmp, b, (size_t)(e - b));
				tmp[e - b] = '\0';
				(void)rd_duration_ms(tmp, slots[i]);
			}
		}
		{
			const char *eq = strstr(line, "=");

			if (eq) {
				char tmp[64];

				eq++;
				while (*eq == ' ')
					eq++;
				snprintf(tmp, sizeof(tmp), "%.60s", eq);
				(void)rd_duration_ms(tmp, tot);
			}
		}
		return 0;
	}
	return -1;
}

static int rd_boot_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "summary", *sv, *bad;
	long long limit = 50;
	char cmdline[4200];
	int redacted = 0, slots_present = 0;
	char stable[128], next[128], trying[128], last[128];
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, BS_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "summary") && strcmp(action, "cmdline") &&
	    strcmp(action, "slots") && strcmp(action, "analyze"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 summary/cmdline/slots/analyze）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 100)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..100）"));
	cmdline[0] = '\0';
	rd_slot_state(stable, next, trying, last, sizeof(stable),
		      &slots_present);

	if (!strcmp(action, "cmdline")) {
		if (rd_read_cmdline(cmdline, sizeof(cmdline), &redacted) != 0)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /proc/cmdline"));
		o_str(r->data, "kernel_cmdline", cmdline);
		o_int(r->data, "redacted", redacted);
		r->redacted = redacted;
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "slots")) {
		if (!slots_present)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /boot/aik-slot-state 或 /boot/grub/grubenv"));
		o_str(r->data, "stable", stable);
		o_str(r->data, "next", next);
		o_str(r->data, "trying", trying);
		o_str(r->data, "last_result", last);
		o_str(r->data, "source", "/boot/aik-slot-state");
		return rd_ok(r, e->out);
	}
	if (rd_read_cmdline(cmdline, sizeof(cmdline), &redacted) != 0)
		return rd_err(e, "E_NOT_FOUND", L_("找不到 /proc/cmdline"));
	if (!rd_exec_available("/usr/bin/systemd-analyze"))
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /usr/bin/systemd-analyze"));
	rd_pref("/usr/bin/systemd-analyze", exe, sizeof(exe));
	{
		const char *argv[] = { exe, "time", NULL };

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
	}
	if (rd_spawn_fail(e, rc, timed, err, "systemd-analyze"))
		return -1;
	if (rd_exit_fail(e, exit_code, err, "systemd-analyze",
			 "not been booted"))
		return -1;
	{
		double fw = -1, ld = -1, kn = -1, us = -1, tot = -1;
		aik_json *times = aik_json_new_obj();

		if (!times) {
			free(out);
			return rd_oom(e);
		}
		if (rd_parse_analyze_time(out, &fw, &ld, &kn, &us, &tot) != 0) {
			free(out);
			aik_json_free(times);
			return rd_err(e, "E_PARSE",
				      L_("systemd-analyze 输出格式无法解析"));
		}
		free(out);
		out = NULL;
		o_int(times, "firmware_ms", (long long)fw);
		o_int(times, "loader_ms", (long long)ld);
		o_int(times, "kernel_ms", (long long)kn);
		o_int(times, "userspace_ms", (long long)us);
		o_int(times, "total_ms", (long long)tot);
		if (!strcmp(action, "summary")) {
			aik_json *slots = aik_json_new_obj();

			if (!slots) {
				aik_json_free(times);
				return rd_oom(e);
			}
			o_str(slots, "stable", stable);
			o_str(slots, "next", next);
			o_str(slots, "trying", trying);
			o_str(r->data, "kernel_cmdline", cmdline);
			aik_json_obj_set(r->data, "slots", slots);
			aik_json_obj_set(r->data, "times", times);
			r->redacted = redacted;
			return rd_ok(r, e->out);
		}
		/* analyze：times + blame */
		{
			const char *argv[] = { exe, "blame", "--no-pager",
					       NULL };
			char *bout = NULL;
			size_t blen = 0;
			int bexit = 0, btimed = 0;
			char berr[300];
			char *p, *line;
			size_t n = 0;

			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &bout, &blen,
				       &bexit, &btimed, berr, sizeof(berr));
			if (rd_spawn_fail(e, rc, btimed, berr,
					  "systemd-analyze")) {
				aik_json_free(times);
				return -1;
			}
			if (rd_exit_fail(e, bexit, berr, "systemd-analyze",
					 "not been booted")) {
				aik_json_free(times);
				return -1;
			}
			r->arr_key = "blame";
			p = bout;
			while ((line = rd_next_line(&p)) != NULL) {
				char tok[64], unit[256];
				const char *q = line;
				aik_json *o;
				double ms = 0;

				if (!rd_tok(&q, tok, sizeof(tok)))
					continue;
				while (*q == ' ' || *q == '\t')
					q++;
				if (!*q)
					continue;
				if (rd_duration_ms(tok, &ms) != 0)
					continue;
				if (n >= (size_t)limit)
					continue;
				rd_clean_str(q, unit, sizeof(unit), 160);
				o = aik_json_new_obj();
				if (!o)
					continue;
				o_str(o, "unit", unit);
				o_int(o, "ms", (long long)ms);
				rd_list_add(&r->list, o);
				n++;
			}
			free(bout);
			aik_json_obj_set(r->data, "times", times);
			o_int(r->data, "count", (long long)r->list.n);
			r->redacted = redacted;
			return rd_ok(r, e->out);
		}
	}
}

/* ---------------- A.8 firewall_status ---------------- */

static const char *const FW_KEYS[] = { "action", "family", "limit", NULL };

/* 从 nft -j JSON 提取链/规则计数（family 过滤）。 */
static int rd_nft_summary(const char *json, const char *family,
			  rd_list *chains, long long *rules_out)
{
	aik_json *root = aik_json_parse(json, strlen(json), NULL, 0);
	const aik_json *arr;
	size_t i, n;
	long long rules = 0;

	if (!root)
		return -1;
	arr = aik_json_get(root, "nftables");
	n = aik_json_count(arr);
	for (i = 0; i < n; i++) {
		const aik_json *el = aik_json_at(arr, i);
		const aik_json *ch = aik_json_get(el, "chain");
		const aik_json *ru = aik_json_get(el, "rule");

		if (ru) {
			rules++;
			continue;
		}
		if (!ch)
			continue;
		{
			const aik_json *fam = aik_json_get(ch, "family");
			const char *fs = aik_json_str(fam);

			if (strcmp(family, "all") && fs &&
			    strcmp(fs, family))
				continue;
		}
		{
			aik_json *o = aik_json_new_obj();

			if (!o)
				continue;
			o_str(o, "family", aik_json_str(
				      aik_json_get(ch, "family")));
			o_str(o, "table", aik_json_str(
				      aik_json_get(ch, "table")));
			o_str(o, "name", aik_json_str(
				      aik_json_get(ch, "name")));
			o_str(o, "type", aik_json_str(
				      aik_json_get(ch, "type")));
			o_str(o, "hook", aik_json_str(
				      aik_json_get(ch, "hook")));
			o_str(o, "policy", aik_json_str(
				      aik_json_get(ch, "policy")));
			rd_list_add(chains, o);
		}
	}
	*rules_out = rules;
	aik_json_free(root);
	return (int)chains->n;
}

/* 持久化配置里的链键（family/table/chain）。 */
static int rd_persist_chains(const char *text, char keys[][160], size_t max,
			     size_t *n)
{
	char *copy = strdup(text ? text : "");
	char *p, *line;
	char family[64] = "", table[64] = "";

	*n = 0;
	if (!copy)
		return -1;
	p = copy;
	while ((line = rd_next_line(&p)) != NULL) {
		char tok[8][96];
		int nt = 0;
		const char *q = line;
		size_t i;

		while (nt < 8 && rd_tok(&q, tok[nt], sizeof(tok[0])))
			nt++;
		if (!nt)
			continue;
		for (i = 0; i < (size_t)nt; i++) {
			if (!strcmp(tok[i], "table") && i + 2 < (size_t)nt) {
				snprintf(family, sizeof(family), "%s",
					 tok[i + 1]);
				snprintf(table, sizeof(table), "%s",
					 tok[i + 2]);
			}
			if (!strcmp(tok[i], "chain") && i + 1 < (size_t)nt &&
			    family[0] && *n < max) {
				snprintf(keys[*n], 160, "%s/%s/%s", family,
					 table, tok[i + 1]);
				(*n)++;
			}
		}
	}
	free(copy);
	return 0;
}

static int rd_firewall_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "runtime", *family = "all", *sv, *bad;
	long long limit = 200;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];
	char pp[RD_MAX_PATH];

	e->source = "nft";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, FW_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "runtime") && strcmp(action, "persistent") &&
	    strcmp(action, "diff"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 runtime/persistent/diff）"));
	switch (rd_arg_str(a, "family", &sv)) {
	case 1:
		family = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 family 必须是字符串"));
	}
	if (strcmp(family, "inet") && strcmp(family, "inet6") &&
	    strcmp(family, "all"))
		return rd_err(e, "E_ARG",
			      L_("参数 family 取值非法（允许 inet/inet6/all）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 200;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 500)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..500）"));

	if (!strcmp(action, "persistent")) {
		aik_json *o = aik_json_new_obj();
		char hex[OCC_SHA256_HEX + 1];
		char *buf = NULL;
		size_t len = 0;
		struct stat st;

		if (!o)
			return rd_oom(e);
		e->source = "host";
		rd_pref("/etc/nftables.conf", pp, sizeof(pp));
		if (stat(pp, &st) != 0) {
			aik_json_free(o);
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到 /etc/nftables.conf"));
		}
		if (stat(pp, &st) == 0 && st.st_size > 262144)
			return rd_err(e, "E_TOO_LARGE",
				      L_("/etc/nftables.conf 超过 256KB"));
		if (rd_read_text(pp, 262144, &buf, &len) != 0) {
			aik_json_free(o);
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("读取 /etc/nftables.conf 失败"));
		}
		{
			occ_sha256 ctx;
			unsigned char d[32];
			size_t i;

			occ_sha256_init(&ctx);
			occ_sha256_update(&ctx, buf, len);
			occ_sha256_final(&ctx, d);
			for (i = 0; i < 32; i++)
				snprintf(hex + i * 2, 3, "%02x", d[i]);
			hex[64] = '\0';
		}
		o_str(r->data, "path", "/etc/nftables.conf");
		o_str(r->data, "sha256", hex);
		o_int(r->data, "bytes", (long long)len);
		{
			char summary[300];
			char *first = buf;

			while (*first == ' ' || *first == '\n' ||
			       *first == '\r')
				first++;
			rd_clean_str(first, summary, sizeof(summary), 200);
			o_str(r->data, "summary", summary);
		}
		free(buf);
		return rd_ok(r, e->out);
	}
	if (!rd_exec_available("/usr/sbin/nft"))
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /usr/sbin/nft"));
	rd_pref("/usr/sbin/nft", exe, sizeof(exe));
	{
		const char *argv[] = { exe, "-j", "list", "ruleset", NULL };

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
	}
	if (rd_spawn_fail(e, rc, timed, err, "nft"))
		return -1;
	if (exit_code != 0 && err[0] &&
	    (strstr(err, "Operation not permitted") ||
	     strstr(err, "permission"))) {
		free(out);
		return rd_err(e, "E_PERM",
			      L_("权限不足：nft 需要 root 或 CAP_NET_ADMIN（%.200s）"),
			      err);
	}
	if (rd_exit_fail(e, exit_code, err, "nft", NULL)) {
		free(out);
		return -1;
	}
	{
		aik_json *ruleset = aik_json_new_obj();
		rd_list chains = { NULL, 0, 0 };
		long long rules = 0;
		int cn;

		if (!ruleset) {
			free(out);
			return rd_oom(e);
		}
		cn = rd_nft_summary(out, family, &chains, &rules);
		if (cn < 0) {
			free(out);
			aik_json_free(ruleset);
			return rd_err(e, "E_PARSE",
				      L_("nft -j 输出格式无法解析"));
		}
		if (!strcmp(action, "runtime")) {
			free(out);
			aik_json_obj_set(r->data, "ruleset", ruleset);
			o_int(ruleset, "rules", rules);
			o_int(r->data, "count", rules);
			o_str(r->data, "source", "nft -j");
			r->nested_parent = ruleset;
			r->nested_key = "chains";
			r->nested = chains;
			return rd_ok(r, e->out);
		}
		/* diff：运行时链 vs 持久化链（按 family/table/chain 键） */
		{
			char *ptext = NULL;
			size_t plen = 0;
			char pkeys[256][160];
			size_t pn = 0;
			size_t i, k, outn = 0;
			char rtkeys[256][160];
			size_t rn = 0;
			int prc;

			rd_pref("/etc/nftables.conf", pp, sizeof(pp));
			prc = rd_read_text(pp, 262144, &ptext, &plen);
			if (prc != 0) {
				int se = errno;

				if (se == EACCES || se == EPERM) {
					free(out);
					rd_list_free(&chains);
					aik_json_free(ruleset);
					return rd_err(e, "E_PERM",
						      L_("权限不足：无法读取 /etc/nftables.conf"));
				}
				if (se != ENOENT) {
					free(out);
					rd_list_free(&chains);
					aik_json_free(ruleset);
					return rd_err(e, "E_IO",
						      L_("读取 /etc/nftables.conf 失败：%.160s"),
						      strerror(se));
				}
				/* ENOENT：持久化缺失须在 meta.source 明示 */
				e->source = "nft+persistent-missing";
				o_bool(r->data, "persistent_missing", 1);
			} else {
				(void)rd_persist_chains(ptext, pkeys, 256,
							&pn);
			}
			free(ptext);
			for (i = 0; i < chains.n && rn < 256; i++) {
				const aik_json *ch = chains.v[i];

				snprintf(rtkeys[rn], sizeof(rtkeys[0]),
					 "%s/%s/%s",
					 aik_json_str(aik_json_get(ch,
								   "family")),
					 aik_json_str(aik_json_get(ch,
								   "table")),
					 aik_json_str(aik_json_get(ch,
								   "name")));
				rn++;
			}
			rd_list_free(&chains);
			aik_json_free(ruleset);
			free(out);
			r->arr_key = NULL;
			{
				aik_json *only_rt = aik_json_new_arr();
				aik_json *only_p = aik_json_new_arr();

				for (i = 0; i < rn && outn < (size_t)limit;
				     i++) {
					int found = 0;

					for (k = 0; k < pn; k++)
						if (!strcmp(rtkeys[i], pkeys[k]))
							found = 1;
					if (!found && only_rt &&
					    aik_json_arr_push(only_rt,
							      aik_json_new_str(
								      rtkeys[i])) == 0)
						outn++;
				}
				for (i = 0; i < pn && i < (size_t)limit; i++) {
					int found = 0;

					for (k = 0; k < rn; k++)
						if (!strcmp(pkeys[i], rtkeys[k]))
							found = 1;
					if (!found && only_p)
						aik_json_arr_push(only_p,
								  aik_json_new_str(
									  pkeys[i]));
				}
				aik_json_obj_set(r->data, "only_runtime",
						 only_rt ?
						 only_rt :
						 aik_json_new_arr());
				aik_json_obj_set(r->data, "only_persistent",
						 only_p ?
						 only_p :
						 aik_json_new_arr());
			}
			return rd_ok(r, e->out);
		}
	}
}

/* ---------------- A.9 time_status ---------------- */

static const char *const TS_KEYS[] = { "action", NULL };

static int rd_time_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "status", *sv, *bad;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, TS_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "status") && strcmp(action, "timesync") &&
	    strcmp(action, "timezone"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 status/timesync/timezone）"));
	if (!strcmp(action, "timezone")) {
		char pp[RD_MAX_PATH];
		char *buf = NULL;
		size_t len = 0;
		char tz[160];

		rd_pref("/etc/timezone", pp, sizeof(pp));
		if (rd_read_text(pp, 4096, &buf, &len) == 0) {
			char *nl = strchr(buf, '\n');

			if (nl)
				*nl = '\0';
			rd_clean_str(buf, tz, sizeof(tz), 128);
			free(buf);
			o_str(r->data, "timezone", tz);
			o_str(r->data, "source", "/etc/timezone");
			return rd_ok(r, e->out);
		}
		/* 回退 timedatectl show */
		action = "status";
	}
	if (!rd_exec_available("/usr/bin/timedatectl"))
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /usr/bin/timedatectl"));
	rd_pref("/usr/bin/timedatectl", exe, sizeof(exe));
	if (!strcmp(action, "status")) {
		const char *argv[] = { exe, "show", "--no-pager", NULL };
		char *p, *line;
		char tz[160] = "", sys[160] = "", rtc[160] = "", srv[160] = "";
		int ntp = 0;

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "timedatectl"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "timedatectl",
				 "not been booted"))
			return -1;
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *eq = strchr(line, '=');

			if (!eq)
				continue;
			*eq = '\0';
			if (!strcmp(line, "Timezone"))
				snprintf(tz, sizeof(tz), "%.128s", eq + 1);
			else if (!strcmp(line, "NTPSynchronized"))
				ntp = !strcmp(eq + 1, "yes");
			else if (!strcmp(line, "ServerName"))
				snprintf(srv, sizeof(srv), "%.128s", eq + 1);
			else if (!strcmp(line, "TimeUSec"))
				snprintf(sys, sizeof(sys), "%.128s", eq + 1);
			else if (!strcmp(line, "RTCTimeUSec"))
				snprintf(rtc, sizeof(rtc), "%.128s", eq + 1);
		}
		free(out);
		o_str(r->data, "timezone", tz);
		o_bool(r->data, "ntp_synchronized", ntp);
		o_str(r->data, "ntp_server", srv);
		o_str(r->data, "system_time", sys);
		o_str(r->data, "rtc_time", rtc);
		return rd_ok(r, e->out);
	}
	/* timesync */
	{
		const char *argv[] = { exe, "timesync-status", "--no-pager",
				       NULL };
		char *p, *line;
		char srv[200] = "";
		double off = 0;
		long long stratum = -1, poll_ms = -1;

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
		if (rd_spawn_fail(e, rc, timed, err, "timedatectl"))
			return -1;
		if (rd_exit_fail(e, exit_code, err, "timedatectl",
				 "not been booted"))
			return -1;
		p = out;
		while ((line = rd_next_line(&p)) != NULL) {
			char *colon = strchr(line, ':');
			const char *key, *val;
			char tmp[160];

			if (!colon)
				continue;
			*colon = '\0';
			key = line;
			val = colon + 1;
			while (*val == ' ')
				val++;
			if (!strcmp(key, "Server")) {
				snprintf(srv, sizeof(srv), "%.180s", val);
			} else if (!strcmp(key, "Offset")) {
				snprintf(tmp, sizeof(tmp), "%.120s", val);
				if (rd_duration_ms(tmp, &off) != 0)
					off = 0;
			} else if (!strcmp(key, "Stratum")) {
				stratum = atoll(val);
			} else if (!strcmp(key, "Poll interval")) {
				char *paren = strstr(val, " (");

				if (paren)
					*paren = '\0';
				snprintf(tmp, sizeof(tmp), "%.120s", val);
				{
					double d = 0;

					if (rd_duration_ms(tmp, &d) == 0)
						poll_ms = (long long)d;
				}
			}
		}
		free(out);
		o_str(r->data, "server", srv);
		o_int(r->data, "offset_ms", (long long)off);
		o_int(r->data, "stratum", stratum);
		o_int(r->data, "poll_interval_ms", poll_ms);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.10 cgroup_status ---------------- */

static const char *const CG_KEYS[] = { "action", "path", "limit", NULL };

/* 读 cgroup 标量（缺=null；"max"=-1）。返回 1=有值。 */
static int rd_cg_val(const char *dir, const char *name, long long *v)
{
	char p[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;

	rd_join(p, sizeof(p), dir, "/");
	rd_join(p, sizeof(p), p, name);
	if (rd_read_text(p, 4096, &buf, &len) != 0)
		return errno == EACCES || errno == EPERM ? -1 : 0;
	{
		char *s = buf;

		while (*s == ' ' || *s == '\t')
			s++;
		if (!strncmp(s, "max", 3))
			*v = -1;
		else
			*v = atoll(s);
	}
	free(buf);
	return 1;
}

static int rd_cg_entry(aik_json *o, const char *logical, const char *dir)
{
	long long v;
	int r;

	o_str(o, "path", logical);
	r = rd_cg_val(dir, "memory.current", &v);
	if (r < 0)
		return -1;
	if (r)
		o_int(o, "memory_current", v);
	else
		o_null(o, "memory_current");
	r = rd_cg_val(dir, "memory.max", &v);
	if (r < 0)
		return -1;
	if (r)
		o_int(o, "memory_max", v);
	else
		o_null(o, "memory_max");
	v = 0;
	{
		char p[RD_MAX_PATH];
		char *buf = NULL;
		size_t len = 0;
		int found = 0;

		snprintf(p, sizeof(p), "%s/cpu.stat", dir);
		if (rd_read_text(p, 16384, &buf, &len) == 0) {
			char *pp = buf, *line;

			while ((line = rd_next_line(&pp)) != NULL)
				if (!strncmp(line, "usage_usec ", 11)) {
					v = atoll(line + 11);
					found = 1;
				}
			free(buf);
		}
		if (found)
			o_int(o, "cpu_usage_usec", v);
		else
			o_null(o, "cpu_usage_usec");
	}
	r = rd_cg_val(dir, "pids.current", &v);
	if (r < 0)
		return -1;
	if (r)
		o_int(o, "pids_current", v);
	else
		o_null(o, "pids_current");
	r = rd_cg_val(dir, "pids.max", &v);
	if (r < 0)
		return -1;
	if (r)
		o_int(o, "pids_max", v);
	else
		o_null(o, "pids_max");
	return 0;
}

static int rd_cgroup_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "usage", *path = "/sys/fs/cgroup", *sv, *bad;
	long long limit = 50;
	char pp[RD_MAX_PATH], real[RD_MAX_PATH];
	size_t n = 0;

	e->source = "sysfs";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, CG_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "tree") && strcmp(action, "usage") &&
	    strcmp(action, "limits"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 tree/usage/limits）"));
	switch (rd_arg_str(a, "path", &sv)) {
	case 1:
		path = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 path 必须是字符串"));
	}
	if (!path || path[0] != '/' || rd_has_dotdot(path) ||
	    strncmp(path, "/sys/fs/cgroup", 14) ||
	    (path[14] && path[14] != '/'))
		return rd_err(e, "E_ARG",
			      L_("参数 path 非法（须为 /sys/fs/cgroup 下的绝对路径，禁止 ..）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 100)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..100）"));
	rd_pref(path, pp, sizeof(pp));
	if (!realpath(pp, real))
		return rd_err(e, errno == EACCES ? "E_PERM" : "E_NOT_FOUND",
			      L_("找不到 cgroup 路径 %.300s"), path);
	{
		char rp[RD_MAX_PATH];
		size_t rl;

		rd_pref("/sys/fs/cgroup", rp, sizeof(rp));
		rl = strlen(rp);
		if (strncmp(real, rp, rl) != 0 ||
		    (real[rl] != '\0' && real[rl] != '/'))
			return rd_err(e, "E_ARG",
				      L_("path 越界（realpath 不在 /sys/fs/cgroup 下）"));
	}
	{
		struct stat cst;

		if (lstat(real, &cst) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到 cgroup 路径 %.300s"),
				      path);
		if (!S_ISDIR(cst.st_mode))
			return rd_err(e, "E_ARG",
				      L_("path 不是 cgroup 目录"));
	}
	r->arr_key = "cgroups";
	{
		aik_json *o = aik_json_new_obj();

		if (!o)
			return rd_oom(e);
		if (rd_cg_entry(o, path, real) < 0) {
			aik_json_free(o);
			return rd_err(e, "E_PERM",
				      L_("权限不足：无法读取 cgroup 指标"));
		}
		rd_list_add(&r->list, o);
		n++;
	}
	{
		DIR *d = opendir(real);
		struct dirent *de;

		if (!d && errno == EACCES)
			return rd_err(e, "E_PERM",
				      L_("权限不足：无法读取 cgroup 目录"));
		if (d) {
			while ((de = readdir(d)) != NULL) {
				char child[RD_MAX_PATH], cpath[RD_MAX_PATH];
				struct stat st;

				if (!strcmp(de->d_name, ".") ||
				    !strcmp(de->d_name, ".."))
					continue;
				rd_join(child, sizeof(child), real, "/");
				rd_join(child, sizeof(child), child, de->d_name);
				if (stat(child, &st) != 0 ||
				    !S_ISDIR(st.st_mode))
					continue;
				if (n >= (size_t)limit)
					continue;
				rd_join(cpath, sizeof(cpath), path, "/");
				rd_join(cpath, sizeof(cpath), cpath, de->d_name);
				{
					aik_json *o = aik_json_new_obj();

					if (!o)
						continue;
					if (rd_cg_entry(o, cpath, child) < 0) {
						aik_json_free(o);
						closedir(d);
						return rd_err(e, "E_PERM",
							      L_("权限不足：无法读取 cgroup 指标"));
					}
					rd_list_add(&r->list, o);
					n++;
				}
			}
			closedir(d);
		}
	}
	o_int(r->data, "count", (long long)r->list.n);
	return rd_ok(r, e->out);
}

/* ---------------- A.11 upgrade_status ---------------- */

static const char *const UG_KEYS[] = { "action", "limit", NULL };

static int rd_upgrade_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "status", *sv, *bad;
	long long limit = 50;
	char stable[128], next[128], trying[128], last[128];
	int present = 0;
	char pp[RD_MAX_PATH];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, UG_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "status") && strcmp(action, "slots") &&
	    strcmp(action, "log"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 status/slots/log）"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 50;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 200)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..200）"));
	rd_slot_state(stable, next, trying, last, sizeof(stable), &present);

	if (!strcmp(action, "slots")) {
		if (!present)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /boot/aik-slot-state 或 /boot/grub/grubenv"));
		o_str(r->data, "stable", stable);
		o_str(r->data, "next", next);
		o_str(r->data, "trying", trying);
		o_str(r->data, "last_result", last);
		return rd_ok(r, e->out);
	}
	if (!strcmp(action, "status")) {
		if (rd_exec_available("/usr/local/sbin/aik-upgrade")) {
			char exe[RD_MAX_PATH];
			const char *argv[] = { exe, "status", NULL };
			char err[300];
			char *out = NULL;
			size_t outlen = 0;
			int exit_code = 0, timed = 0, rc;
			char cur[128] = "", st[128] = "", nx[128] = "",
			     tr[128] = "", lr[128] = "";
			int got = 0;

			rd_pref("/usr/local/sbin/aik-upgrade", exe,
				sizeof(exe));
			rc = read_exec(argv, OCC_READ_TIMEOUT_MS,
				       OCC_READ_EXEC_MAX, &out, &outlen,
				       &exit_code, &timed, err, sizeof(err));
			if (rd_spawn_fail(e, rc, timed, err, "aik-upgrade"))
				return -1;
			if (rd_exit_fail(e, exit_code, err, "aik-upgrade",
					 NULL))
				return -1;
			{
				char *p = out, *line;

				while ((line = rd_next_line(&p)) != NULL) {
					char *eq = strchr(line, '=');

					if (!eq)
						eq = strchr(line, ':');
					if (!eq)
						continue;
					*eq = '\0';
					{
						const char *v = eq + 1;
						char *k = line;

						if (*k == ' ')
							k++;
						while (*v == ' ')
							v++;
						if (!strcmp(k, "current_slot"))
							snprintf(cur, sizeof(cur),
								 "%.120s", v),
							got = 1;
						else if (!strcmp(k, "stable"))
							snprintf(st, sizeof(st),
								 "%.120s", v),
							got = 1;
						else if (!strcmp(k, "next"))
							snprintf(nx, sizeof(nx),
								 "%.120s", v),
							got = 1;
						else if (!strcmp(k, "trying"))
							snprintf(tr, sizeof(tr),
								 "%.120s", v),
							got = 1;
						else if (!strcmp(k,
								 "last_result"))
							snprintf(lr, sizeof(lr),
								 "%.120s", v),
							got = 1;
					}
				}
			}
			free(out);
			if (got) {
				o_str(r->data, "current_slot", cur);
				o_str(r->data, "stable", st);
				o_str(r->data, "next", nx);
				o_str(r->data, "trying", tr);
				o_str(r->data, "last_result", lr);
				o_str(r->data, "source", "aik-upgrade status");
				return rd_ok(r, e->out);
			}
		}
		if (!present)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /usr/local/sbin/aik-upgrade 与启动槽位状态"));
		o_str(r->data, "current_slot", trying[0] ? trying : stable);
		o_str(r->data, "stable", stable);
		o_str(r->data, "next", next);
		o_str(r->data, "trying", trying);
		o_str(r->data, "last_result", last);
		o_str(r->data, "source", "/boot/aik-slot-state");
		return rd_ok(r, e->out);
	}
	/* log */
	{
		char *buf = NULL;
		size_t len = 0, skip = 0, cnt = 0, i, redacted = 0;
		char *p, *line;
		struct stat st;

		rd_pref("/var/log/aik-upgrade.log", pp, sizeof(pp));
		if (stat(pp, &st) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("找不到 /var/log/aik-upgrade.log"));
		if (rd_read_file(pp, OCC_READ_EXEC_MAX, 1, 1, &buf, &len) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("读取升级日志失败"));
		for (i = 0; i < len; i++)
			if (buf[i] == '\n')
				cnt++;
		if (len && buf[len - 1] != '\n')
			cnt++;
		skip = cnt > (size_t)limit ? cnt - (size_t)limit : 0;
		r->arr_key = "log_tail";
		p = buf;
		{
		int pem = 0;

		while ((line = rd_next_line(&p)) != NULL) {
			char ts[80] = "", level[16] = "", msg[600], red[700];
			const char *rest = line;
			aik_json *o;
			int is_pem;

			if (!line[0])
				continue;
			/* PEM 状态对 skip 行同样推进。 */
			is_pem = rd_pem_line(line, &pem);
			if (skip) {
				skip--;
				continue;
			}
			{
				char t1[80];
				const char *q = line;

				if (!is_pem && rd_tok(&q, t1, sizeof(t1)) &&
				    (strchr(t1, '-') || strchr(t1, ':'))) {
					snprintf(ts, sizeof(ts), "%.70s", t1);
					rest = q;
					{
						char t2[32];

						if (rd_tok(&q, t2,
							   sizeof(t2))) {
							if (!strcmp(t2, "INFO") ||
							    !strcmp(t2,
								    "WARN") ||
							    !strcmp(t2,
								    "ERROR") ||
							    !strcmp(t2,
								    "DEBUG")) {
								snprintf(level,
									 sizeof(level),
									 "%.15s",
									 t2);
								rest = q;
							}
						}
					}
				}
			}
			if (is_pem) {
				snprintf(msg, sizeof(msg), "%s", "[REDACTED]");
				snprintf(red, sizeof(red), "%s", "[REDACTED]");
				ts[0] = '\0';
				level[0] = '\0';
				redacted++;
			} else {
				rd_clean_str(rest, msg, sizeof(msg), 512);
				redacted += rd_redact(msg, red,
						      sizeof(red));
			}
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "ts", ts);
			o_str(o, "level", level);
			o_str(o, "message", red);
			rd_list_add(&r->list, o);
		}
		}
		free(buf);
		o_int(r->data, "count", (long long)r->list.n);
		r->redacted = (int)redacted;
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.12 conntrack_list ---------------- */

static const char *const CT_KEYS[] = { "action", "proto", "src", "dst",
				       "limit", NULL };

typedef struct {
	char proto[16];
	char src[80], dst[80];
	long long sport, dport, timeout;
	char state[32];
} rd_ct;

/* 解析一行 nf_conntrack；返回 0=成功。 */
static int rd_ct_parse(const char *line, rd_ct *ct)
{
	char tok[64][160];
	int nt = 0;
	const char *q = line;
	int i, pi = -1;

	memset(ct, 0, sizeof(*ct));
	ct->sport = ct->dport = -1;
	while (nt < 64 && rd_tok(&q, tok[nt], sizeof(tok[0])))
		nt++;
	if (nt < 5)
		return -1;
	if (strcmp(tok[0], "ipv4") && strcmp(tok[0], "ipv6"))
		return -1;
	for (i = 2; i < nt && i < 6; i++) {
		if (!strcmp(tok[i], "tcp") || !strcmp(tok[i], "udp") ||
		    !strcmp(tok[i], "icmp") || !strcmp(tok[i], "icmpv6") ||
		    !strcmp(tok[i], "sctp") || !strcmp(tok[i], "dccp")) {
			pi = i;
			break;
		}
	}
	if (pi < 0)
		return -1;
	snprintf(ct->proto, sizeof(ct->proto), "%s", tok[pi]);
	if (pi + 2 < nt)
		ct->timeout = atoll(tok[pi + 2]);
	if (pi + 3 < nt && !strchr(tok[pi + 3], '='))
		snprintf(ct->state, sizeof(ct->state), "%s", tok[pi + 3]);
	for (i = pi + 1; i < nt; i++) {
		if (!strncmp(tok[i], "src=", 4) && !ct->src[0])
			snprintf(ct->src, sizeof(ct->src), "%.70s",
				 tok[i] + 4);
		else if (!strncmp(tok[i], "dst=", 4) && !ct->dst[0])
			snprintf(ct->dst, sizeof(ct->dst), "%.70s",
				 tok[i] + 4);
		else if (!strncmp(tok[i], "sport=", 6) && ct->sport < 0)
			ct->sport = atoll(tok[i] + 6);
		else if (!strncmp(tok[i], "dport=", 6) && ct->dport < 0)
			ct->dport = atoll(tok[i] + 6);
	}
	return 0;
}

/* IPv4/IPv6 字面量（粗校验：仅 [0-9a-fA-F:.]，长度 ≤64）。 */
static int rd_ip_ok(const char *s)
{
	size_t i;

	if (!s || !s[0] || strlen(s) > 64)
		return 0;
	for (i = 0; s[i]; i++)
		if (!isxdigit((unsigned char)s[i]) && s[i] != ':' &&
		    s[i] != '.')
			return 0;
	return 1;
}

static int rd_conntrack_list(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "summary", *proto = "all", *src = NULL,
		   *dst = NULL, *sv, *bad;
	long long limit = 200;
	char pp[RD_MAX_PATH];

	e->source = "proc";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, CT_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "list") && strcmp(action, "count") &&
	    strcmp(action, "summary"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 list/count/summary）"));
	switch (rd_arg_str(a, "proto", &sv)) {
	case 1:
		proto = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 proto 必须是字符串"));
	}
	if (strcmp(proto, "tcp") && strcmp(proto, "udp") &&
	    strcmp(proto, "icmp") && strcmp(proto, "all"))
		return rd_err(e, "E_ARG",
			      L_("参数 proto 取值非法（允许 tcp/udp/icmp/all）"));
	switch (rd_arg_str(a, "src", &sv)) {
	case 1:
		src = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 src 必须是字符串"));
	}
	switch (rd_arg_str(a, "dst", &sv)) {
	case 1:
		dst = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 dst 必须是字符串"));
	}
	if (src && !rd_ip_ok(src))
		return rd_err(e, "E_ARG", L_("参数 src 不是合法 IPv4/IPv6 字面量"));
	if (dst && !rd_ip_ok(dst))
		return rd_err(e, "E_ARG", L_("参数 dst 不是合法 IPv4/IPv6 字面量"));
	switch (rd_arg_int(a, "limit", &limit)) {
	case 0:
		limit = 200;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 limit 必须是整数"));
	}
	if (limit < 1 || limit > 500)
		return rd_err(e, "E_ARG", L_("参数 limit 越界（允许 1..500）"));
	rd_pref("/proc/net/nf_conntrack", pp, sizeof(pp));
	{
		char *buf = NULL;
		size_t len = 0;
		char *p, *line;
		long long total = 0, matched = 0, by_tcp = 0, by_udp = 0,
			  by_icmp = 0;

		if (rd_read_text(pp, OCC_READ_EXEC_MAX, &buf, &len) != 0) {
			if (errno == EACCES || errno == EPERM)
				return rd_err(e, "E_PERM",
					      L_("权限不足：无法读取 /proc/net/nf_conntrack"));
			return rd_err(e, "E_UNAVAILABLE",
				      L_("nf_conntrack 未加载（找不到 /proc/net/nf_conntrack）"));
		}
		r->arr_key = "entries";
		p = buf;
		while ((line = rd_next_line(&p)) != NULL) {
			rd_ct ct;

			if (!line[0])
				continue;
			if (rd_ct_parse(line, &ct) != 0)
				continue;
			total++;
			if (!strcmp(ct.proto, "tcp"))
				by_tcp++;
			else if (!strcmp(ct.proto, "udp"))
				by_udp++;
			else
				by_icmp++;
			if (strcmp(proto, "all") && strcmp(proto, ct.proto))
				continue;
			if (src && src[0] && strcmp(src, ct.src))
				continue;
			if (dst && dst[0] && strcmp(dst, ct.dst))
				continue;
			matched++;
			if (!strcmp(action, "count") ||
			    !strcmp(action, "summary"))
				continue;
			if (r->list.n >= (size_t)limit)
				continue;
			{
				aik_json *o = aik_json_new_obj();

				if (!o)
					continue;
				o_str(o, "proto", ct.proto);
				o_str(o, "src", ct.src);
				o_str(o, "dst", ct.dst);
				o_int(o, "sport", ct.sport);
				o_int(o, "dport", ct.dport);
				o_str(o, "state", ct.state);
				o_int(o, "timeout_s", ct.timeout);
				rd_list_add(&r->list, o);
			}
		}
		free(buf);
		if (!strcmp(action, "summary")) {
			aik_json *bp = aik_json_new_obj();

			if (bp) {
				o_int(bp, "tcp", by_tcp);
				o_int(bp, "udp", by_udp);
				o_int(bp, "icmp", by_icmp);
				aik_json_obj_set(r->data, "by_proto", bp);
			}
		}
		o_int(r->data, "count", matched);
		o_int(r->data, "total", total);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.13 file_hash ---------------- */

static const char *const FH_KEYS[] = { "path", "algo", "max_bytes", NULL };

static int rd_file_hash(rd_env *e, rd_args *a, rd_out *r)
{
	const char *path = NULL, *algo = "sha256", *sv, *bad;
	long long max_bytes = 268435456;
	char pp[RD_MAX_PATH], real[RD_MAX_PATH];
	char hex[OCC_SHA256_HEX + 1];
	long long bytes = 0, mtime = 0;
	int errkind = 0, redacted = 0;
	char tbuf[64];

	e->source = "host";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, FH_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "path", &sv)) {
	case 1:
		path = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 path 必须是字符串"));
	}
	if (!path || !path[0] || strlen(path) > 4096)
		return rd_err(e, "E_ARG",
			      L_("path 必填（≤4096 字节）"));
	switch (rd_arg_str(a, "algo", &sv)) {
	case 1:
		algo = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 algo 必须是字符串"));
	}
	if (strcmp(algo, "sha256"))
		return rd_err(e, "E_UNSUPPORTED",
			      L_("B4 只支持 algo=sha256（md5/sha1 暂不支持）"));
	switch (rd_arg_int(a, "max_bytes", &max_bytes)) {
	case 0:
		max_bytes = 268435456;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 max_bytes 必须是整数"));
	}
	if (max_bytes < 1 || max_bytes > 1073741824)
		return rd_err(e, "E_ARG",
			      L_("参数 max_bytes 越界（允许 1..1073741824）"));
	if (rd_has_dotdot(path))
		return rd_err(e, "E_ARG", L_("参数 path 禁止包含 .."));
	if (path[0] == '/') {
		rd_pref(path, pp, sizeof(pp));
	} else {
		if (!e->workdir || !e->workdir[0])
			return rd_err(e, "E_ARG",
				      L_("相对路径需要工作目录（ctx.workdir）"));
		rd_join(pp, sizeof(pp), e->workdir, "/");
		rd_join(pp, sizeof(pp), pp, path);
	}
	{
		/* 逻辑路径（去测试前缀）拒绝面第一判 */
		char logical[RD_MAX_PATH];

		rd_logical_path(pp, logical, sizeof(logical));
		if (rd_path_denied(logical))
			return rd_err(e, "E_ARG",
				      L_("path 命中禁止面（/proc、/sys、/dev、系统口令、私钥、SSH 授权、AI 凭据配置、~/.occ）"));
	}
	{
		struct stat lst;

		if (lstat(pp, &lst) == 0 && S_ISLNK(lst.st_mode))
			return rd_err(e, "E_ARG",
				      L_("path 是符号链接（拒绝）"));
	}
	if (!realpath(pp, real))
		return rd_err(e, errno == EACCES ? "E_PERM" :
			      errno == ENOENT ? "E_NOT_FOUND" : "E_IO",
			      L_("找不到路径 %.300s"), path);
	{
		/* R2：父目录软链可让逻辑路径合法而 realpath 落到禁止面——
		 * 对 realpath 结果去前缀后再跑同一拒绝面。 */
		char logical[RD_MAX_PATH];

		rd_logical_path(real, logical, sizeof(logical));
		if (rd_path_denied(logical))
			return rd_err(e, "E_ARG",
				      L_("path 解析后命中禁止面（符号链接绕行拒绝）"));
	}
	{
		struct stat st;

		if (lstat(real, &st) != 0)
			return rd_err(e, errno == EACCES ? "E_PERM" :
				      "E_NOT_FOUND",
				      L_("lstat 失败：%.160s"),
				      strerror(errno));
		if (!S_ISREG(st.st_mode))
			return rd_err(e, "E_ARG",
				      L_("path 必须是普通文件（不含目录/符号链接）"));
	}
	if (rd_hash_file(real, max_bytes, hex, &bytes, &mtime, &errkind) != 0) {
		if (errkind == EPERM)
			return rd_err(e, "E_PERM", L_("权限不足：无法读取该文件"));
		if (errkind == ENOENT)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到该文件"));
		if (errkind == EFBIG)
			return rd_err(e, "E_TOO_LARGE",
				      L_("文件超过 max_bytes=%lld 上限"),
				      max_bytes);
		return rd_err(e, "E_IO", L_("读取文件失败"));
	}
	rd_iso_from_time((time_t)mtime, tbuf, sizeof(tbuf));
	o_str(r->data, "path", path);
	o_str(r->data, "algo", "sha256");
	o_str(r->data, "hash", hex);
	o_int(r->data, "bytes", bytes);
	o_str(r->data, "mtime", tbuf);
	o_bool(r->data, "truncated", 0);
	r->redacted = redacted;
	return rd_ok(r, e->out);
}

/* ---------------- A.14 policy_status ---------------- */

static const char *const PS_KEYS[] = { "action", "key", NULL };

static int rd_key_ok(const char *key)
{
	if (!key || !key[0] || strlen(key) > 64)
		return 0;
	if (!strcmp(key, "root") || !strcmp(key, "wheel") ||
	    !strcmp(key, "default"))
		return 1;
	if (!strncmp(key, "user:", 5))
		return rd_name_ok(key + 5, 59, "abcdefghijklmnopqrstuvwxyz"
					      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
					      "0123456789_.-");
	return 0;
}

static int rd_policy_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "get", *key = NULL, *sv, *bad;
	char err[300];
	char *out = NULL;
	size_t outlen = 0;
	int exit_code = 0, timed = 0, rc;
	char exe[RD_MAX_PATH], pp[RD_MAX_PATH];
	char hex[OCC_SHA256_HEX + 1];
	char *conf = NULL;
	size_t conflen = 0;

	e->source = "aikctl";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, PS_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "get") && strcmp(action, "validate"))
		return rd_err(e, "E_ARG",
			      L_("参数 action 取值非法（允许 get/validate）"));
	switch (rd_arg_str(a, "key", &sv)) {
	case 1:
		key = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 key 必须是字符串"));
	}
	if (key && !rd_key_ok(key))
		return rd_err(e, "E_ARG",
			      L_("参数 key 非法（root/wheel/default/user:<name>，≤64）"));
	if (!rd_exec_available("/usr/local/bin/aikctl"))
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /usr/local/bin/aikctl"));
	rd_pref("/usr/local/bin/aikctl", exe, sizeof(exe));
	{
		const char *argv[] = { exe, "policy", "get", "--json", NULL };

		rc = read_exec(argv, OCC_READ_TIMEOUT_MS, OCC_READ_EXEC_MAX,
			       &out, &outlen, &exit_code, &timed, err,
			       sizeof(err));
	}
	if (rd_spawn_fail(e, rc, timed, err, "aikctl"))
		return -1;
	if (rd_exit_fail(e, exit_code, err, "aikctl", NULL))
		return -1;
	/* policy.conf 摘要（0600 非 root 诚实 E_PERM） */
	rd_pref("/etc/aikernel/policy.conf", pp, sizeof(pp));
	if (rd_read_text(pp, 262144, &conf, &conflen) != 0) {
		free(out);
		if (errno == EACCES)
			return rd_err(e, "E_PERM",
				      L_("权限不足：/etc/aikernel/policy.conf 需 root 读取"));
		if (errno == ENOENT)
			return rd_err(e, "E_NOT_FOUND",
				      L_("找不到 /etc/aikernel/policy.conf"));
		return rd_err(e, "E_IO", L_("读取 policy.conf 失败"));
	}
	{
		occ_sha256 ctx;
		unsigned char d[32];
		size_t i;

		occ_sha256_init(&ctx);
		occ_sha256_update(&ctx, conf, conflen);
		occ_sha256_final(&ctx, d);
		for (i = 0; i < 32; i++)
			snprintf(hex + i * 2, 3, "%02x", d[i]);
		hex[64] = '\0';
	}
	free(conf);
	{
		aik_json *root = aik_json_parse(out, strlen(out), NULL, 0);
		aik_json *modes = aik_json_new_obj();
		aik_json *users = aik_json_new_arr();
		aik_json *unparsed = aik_json_new_arr();
		aik_json *warnings = aik_json_new_arr();
		const aik_json *sections, *effective, *up;
		size_t i, n, nu = 0;
		int found_modes = 0;

		free(out);
		if (!root || !modes || !users || !unparsed || !warnings ||
		    aik_json_typeof(root) != AIK_JSON_OBJ) {
			aik_json_free(root);
			aik_json_free(modes);
			aik_json_free(users);
			aik_json_free(unparsed);
			aik_json_free(warnings);
			return rd_err(e, "E_PARSE",
				      L_("aikctl policy get --json 输出格式无法解析"));
		}
		/* 出厂 aikctl schema：modes 来自 sections[] 的 key=mode，
		 * 用户来自 effective[]；二者缺一即 E_PARSE（不得假成功）。 */
		sections = aik_json_get(root, "sections");
		effective = aik_json_get(root, "effective");
		up = aik_json_get(root, "unparsed");
		if (aik_json_typeof(sections) != AIK_JSON_ARR ||
		    aik_json_typeof(effective) != AIK_JSON_ARR ||
		    (up && aik_json_typeof(up) != AIK_JSON_ARR)) {
			aik_json_free(root);
			aik_json_free(modes);
			aik_json_free(users);
			aik_json_free(unparsed);
			aik_json_free(warnings);
			return rd_err(e, "E_PARSE",
				      L_("aikctl policy get --json 缺 sections/effective 数组"));
		}
		{
			const char *mk[] = { "root", "wheel", "default", NULL };
			size_t k;

			for (k = 0; mk[k]; k++)
				o_str(modes, mk[k], "");
		}
		n = aik_json_count(sections);
		for (i = 0; i < n; i++) {
			const aik_json *sec = aik_json_at(sections, i);
			const aik_json *keys, *kv;
			const char *sn, *kn, *vv;
			size_t j, kn_n;

			if (aik_json_typeof(sec) != AIK_JSON_OBJ)
				continue;
			sn = aik_json_str(aik_json_get(sec, "section"));
			if (!sn || (strcmp(sn, "root") && strcmp(sn, "wheel") &&
				    strcmp(sn, "default")))
				continue;
			keys = aik_json_get(sec, "keys");
			if (aik_json_typeof(keys) != AIK_JSON_ARR)
				continue;
			kn_n = aik_json_count(keys);
			for (j = 0; j < kn_n; j++) {
				kv = aik_json_at(keys, j);

				if (aik_json_typeof(kv) != AIK_JSON_OBJ)
					continue;
				kn = aik_json_str(aik_json_get(kv, "key"));
				if (!kn || strcmp(kn, "mode"))
					continue;
				vv = aik_json_str(aik_json_get(kv, "value"));
				if (vv) {
					o_str(modes, sn, vv);
					found_modes++;
				}
				break;
			}
		}
		if (!found_modes) {
			aik_json_free(root);
			aik_json_free(modes);
			aik_json_free(users);
			aik_json_free(unparsed);
			aik_json_free(warnings);
			return rd_err(e, "E_PARSE",
				      L_("aikctl policy get --json 缺 root/wheel/default 档位"));
		}
		n = aik_json_count(effective);
		for (i = 0; i < n && nu < 100; i++) {
			const aik_json *el = aik_json_at(effective, i);
			aik_json *o;
			const char *nm;

			if (aik_json_typeof(el) != AIK_JSON_OBJ)
				continue;
			nm = aik_json_str(aik_json_get(el, "name"));
			if (key && !strncmp(key, "user:", 5) &&
			    (!nm || strcmp(nm, key + 5)))
				continue;
			o = aik_json_new_obj();
			if (!o)
				continue;
			o_str(o, "name", nm);
			o_str(o, "mode",
			      aik_json_str(aik_json_get(el, "mode")));
			o_str(o, "source",
			      aik_json_str(aik_json_get(el, "source")));
			if (aik_json_arr_push(users, o) != 0)
				aik_json_free(o);
			else
				nu++;
		}
		n = aik_json_count(up);
		for (i = 0; i < n; i++) {
			const aik_json *el = aik_json_at(up, i);
			const aik_json *raw = aik_json_get(el, "raw");
			const aik_json *ln = aik_json_get(el, "line");
			aik_json *o = aik_json_new_obj();
			char rh[OCC_SHA256_HEX + 1];
			char wb[64];

			{
				const char *raws = raw ?
						   aik_json_str(raw) : NULL;

				(void)occ_sha256_hex(raws ? raws : "",
						     raws ? strlen(raws) : 0,
						     rh);
			}
			if (!o)
				continue;
			o_int(o, "line", aik_json_int(ln));
			o_str(o, "sha256", rh);
			aik_json_arr_push(unparsed, o);
			snprintf(wb, sizeof(wb), "line %lld 未解析",
				 aik_json_int(ln));
			aik_json_arr_push(warnings, aik_json_new_str(wb));
		}
		aik_json_obj_set(r->data, "modes", modes);
		aik_json_obj_set(r->data, "users", users);
		aik_json_obj_set(r->data, "warnings", warnings);
		aik_json_obj_set(r->data, "unparsed", unparsed);
		o_str(r->data, "source", "/etc/aikernel/policy.conf");
		o_str(r->data, "sha256", hex);
		if (!strcmp(action, "validate"))
			o_bool(r->data, "valid", aik_json_count(up) == 0);
		if (key && (!strncmp(key, "root", 4) ||
			    !strncmp(key, "wheel", 5) ||
			    !strncmp(key, "default", 7))) {
			aik_json *one = aik_json_new_obj();

			if (one) {
				o_str(one, key,
				      aik_json_str(aik_json_get(modes, key)));
				aik_json_obj_set(r->data, "modes", one);
			}
		}
		aik_json_free(root);
		return rd_ok(r, e->out);
	}
}

/* ---------------- A.15 audit_status ---------------- */

static const char *const AS_KEYS[] = { "action", NULL };

static int rd_audit_status(rd_env *e, rd_args *a, rd_out *r)
{
	const char *action = "status", *sv, *bad;
	char pp[RD_MAX_PATH];
	char *buf = NULL;
	size_t len = 0;
	char head[160] = "";
	long long nodes = -1, evicted = -1;
	char enable[64] = "", period[64] = "";

	e->source = "procfs";
	if (a->bad)
		return rd_err(e, "E_ARG", L_("参数不是合法 JSON 对象"));
	bad = rd_unknown_key(a, AS_KEYS);
	if (bad)
		return rd_err(e, "E_ARG", L_("未知参数「%.40s」"), bad);
	switch (rd_arg_str(a, "action", &sv)) {
	case 1:
		action = sv;
		break;
	case -1:
		return rd_err(e, "E_ARG", L_("参数 action 必须是字符串"));
	}
	if (strcmp(action, "status"))
		return rd_err(e, "E_ARG",
			      L_("B4 只支持 action=status（export 留 B5）"));
	rd_pref("/proc/ai/audit", pp, sizeof(pp));
	if (rd_read_text(pp, 512, &buf, &len) != 0) {
		if (errno == EACCES || errno == EPERM)
			return rd_err(e, "E_PERM",
				      L_("权限不足：/proc/ai/audit 需 root 读取"));
		return rd_err(e, "E_NOT_FOUND",
			      L_("找不到 /proc/ai/audit（AIKernel 审计未启用）"));
	}
	{
		char *p = buf, *line = rd_next_line(&p);
		char tok[24][160];
		int nt = 0;
		const char *q = line ? line : "";
		int i;

		while (nt < 24 && rd_tok(&q, tok[nt], sizeof(tok[0])))
			nt++;
		for (i = 0; i < nt; i++) {
			char *eq = strchr(tok[i], '=');

			if (!eq)
				continue;
			*eq = '\0';
			if (!strcmp(tok[i], "head"))
				snprintf(head, sizeof(head), "%.150s", eq + 1);
			else if (!strcmp(tok[i], "nodes"))
				nodes = atoll(eq + 1);
			else if (!strcmp(tok[i], "evicted"))
				evicted = atoll(eq + 1);
		}
		if (!head[0] && line && line[0]) {
			/* 无 key= 形态：首行整体当 head（≤150，去空白） */
			rd_clean_str(line, head, sizeof(head), 150);
		}
	}
	free(buf);
	{
		char eb[RD_MAX_PATH];
		char *b = NULL;
		size_t l = 0;

		rd_pref("/sys/kernel/ai/chain/enable", eb, sizeof(eb));
		if (rd_read_text(eb, 256, &b, &l) == 0) {
			char *nl = strchr(b, '\n');

			if (nl)
				*nl = '\0';
			rd_clean_str(b, enable, sizeof(enable), 48);
			free(b);
		}
		rd_pref("/sys/kernel/ai/chain/period", eb, sizeof(eb));
		b = NULL;
		if (rd_read_text(eb, 256, &b, &l) == 0) {
			char *nl = strchr(b, '\n');

			if (nl)
				*nl = '\0';
			rd_clean_str(b, period, sizeof(period), 48);
			free(b);
		}
	}
	{
		aik_json *chain = aik_json_new_obj();

		if (!chain)
			return rd_oom(e);
		o_str(chain, "head", head);
		o_int(chain, "nodes", nodes);
		o_int(chain, "evicted", evicted);
		o_str(chain, "enable", enable);
		o_str(chain, "period", period);
		aik_json_obj_set(r->data, "chain", chain);
		o_str(r->data, "source",
		      "/proc/ai/audit+/sys/kernel/ai/chain");
	}
	return rd_ok(r, e->out);
}

/* ====================================================================== */
/* 工具定义（LLM 请求面；全部 object + additionalProperties:false）        */
/* ====================================================================== */

static const char SCHEMA_SERVICE_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"list\",\"failed\","
	"\"show\",\"timers\"]},"
	"\"unit\":{\"type\":\"string\"},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":200}}"
	",\"required\":[]}";

static const char SCHEMA_LOG_QUERY[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"source\":{\"type\":\"string\",\"enum\":[\"journal\",\"dmesg\","
	"\"file\"]},"
	"\"unit\":{\"type\":\"string\"},"
	"\"priority\":{\"type\":\"integer\",\"minimum\":0,\"maximum\":7},"
	"\"since\":{\"type\":\"string\",\"maxLength\":64},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":200},"
	"\"path\":{\"type\":\"string\"}},\"required\":[]}";

static const char SCHEMA_PROCESS_LIST[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"list\",\"info\",\"top\"]},"
	"\"pid\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":4194304},"
	"\"sort\":{\"type\":\"string\",\"enum\":[\"cpu\",\"rss\",\"pid\"]},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":200},"
	"\"include_cmdline\":{\"type\":\"boolean\"}},\"required\":[]}";

static const char SCHEMA_DISK_USAGE[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"df\",\"du\",\"stat\","
	"\"mounts\"]},"
	"\"path\":{\"type\":\"string\"},"
	"\"depth\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":3},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":100}}"
	",\"required\":[]}";

static const char SCHEMA_PKG_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"installed\",\"updates\","
	"\"policy\",\"info\"]},"
	"\"package\":{\"type\":\"string\"},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":500},"
	"\"query\":{\"type\":\"string\"}},\"required\":[]}";

static const char SCHEMA_SESSION_LIST[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"list\",\"show\"]},"
	"\"session\":{\"type\":\"string\"},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":100}}"
	",\"required\":[]}";

static const char SCHEMA_BOOT_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"summary\",\"cmdline\","
	"\"slots\",\"analyze\"]},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":100}}"
	",\"required\":[]}";

static const char SCHEMA_FIREWALL_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"runtime\",\"persistent\","
	"\"diff\"]},"
	"\"family\":{\"type\":\"string\",\"enum\":[\"inet\",\"inet6\",\"all\"]},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":500}}"
	",\"required\":[]}";

static const char SCHEMA_TIME_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"status\",\"timesync\","
	"\"timezone\"]}},\"required\":[]}";

static const char SCHEMA_CGROUP_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"tree\",\"usage\","
	"\"limits\"]},"
	"\"path\":{\"type\":\"string\"},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":100}}"
	",\"required\":[]}";

static const char SCHEMA_UPGRADE_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"status\",\"slots\","
	"\"log\"]},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":200}}"
	",\"required\":[]}";

static const char SCHEMA_CONNTRACK_LIST[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"list\",\"count\","
	"\"summary\"]},"
	"\"proto\":{\"type\":\"string\",\"enum\":[\"tcp\",\"udp\",\"icmp\","
	"\"all\"]},"
	"\"src\":{\"type\":\"string\"},"
	"\"dst\":{\"type\":\"string\"},"
	"\"limit\":{\"type\":\"integer\",\"minimum\":1,\"maximum\":500}}"
	",\"required\":[]}";

static const char SCHEMA_FILE_HASH[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"path\":{\"type\":\"string\"},"
	"\"algo\":{\"type\":\"string\",\"enum\":[\"sha256\"]},"
	"\"max_bytes\":{\"type\":\"integer\",\"minimum\":1,"
	"\"maximum\":1073741824}},\"required\":[\"path\"]}";

static const char SCHEMA_POLICY_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"get\",\"validate\"]},"
	"\"key\":{\"type\":\"string\",\"maxLength\":64}},\"required\":[]}";

static const char SCHEMA_AUDIT_STATUS[] =
	"{\"type\":\"object\",\"additionalProperties\":false,\"properties\":{"
	"\"action\":{\"type\":\"string\",\"enum\":[\"status\"]}},"
	"\"required\":[]}";

static const occ_tool_def READ_DEFS[] = {
	{ OCC_T_SERVICE_STATUS,
	  "只读查询 systemd 单元/失败单元/timers/单元属性（固定 argv：systemctl list-units/list-timers/show；禁止任何写动词）。R。",
	  SCHEMA_SERVICE_STATUS },
	{ OCC_T_LOG_QUERY,
	  "只读查日志：journalctl -o json（白名单字段+脱敏）/ dmesg / 白名单日志文件尾部。R。",
	  SCHEMA_LOG_QUERY },
	{ OCC_T_PROCESS_LIST,
	  "只读进程枚举/属性/IO（纯 /proc 聚合，不调用 ps/top；cmdline 默认不输出且脱敏）。R。",
	  SCHEMA_PROCESS_LIST },
	{ OCC_T_DISK_USAGE,
	  "只读磁盘：df -P -k / du -x -d -k -- <path> / lstat / /proc/mounts。R。",
	  SCHEMA_DISK_USAGE },
	{ OCC_T_PKG_STATUS,
	  "只读包状态：dpkg-query -W/-s、apt list --upgradable、apt-cache policy（禁止安装/升级）。R。",
	  SCHEMA_PKG_STATUS },
	{ OCC_T_SESSION_LIST,
	  "只读登录会话：loginctl list-sessions/show-session（Remote 只给 bool）。R。",
	  SCHEMA_SESSION_LIST },
	{ OCC_T_BOOT_STATUS,
	  "只读启动状态：/proc/cmdline（脱敏）、/boot 槽位、systemd-analyze time/blame。R。",
	  SCHEMA_BOOT_STATUS },
	{ OCC_T_FIREWALL_STATUS,
	  "只读防火墙：nft -j list ruleset / /etc/nftables.conf 摘要与差异（禁止 add/delete/flush）。R。",
	  SCHEMA_FIREWALL_STATUS },
	{ OCC_T_TIME_STATUS,
	  "只读时间：timedatectl show/timesync-status、/etc/timezone。R。",
	  SCHEMA_TIME_STATUS },
	{ OCC_T_CGROUP_STATUS,
	  "只读 cgroup v2：/sys/fs/cgroup 下的 memory/cpu/pids 指标（realpath 前缀校验）。R。",
	  SCHEMA_CGROUP_STATUS },
	{ OCC_T_UPGRADE_STATUS,
	  "只读升级状态：aik-upgrade status（只读 verb）/ /boot 槽位 / 升级日志尾部（脱敏）。R。",
	  SCHEMA_UPGRADE_STATUS },
	{ OCC_T_CONNTRACK_LIST,
	  "只读连接跟踪：/proc/net/nf_conntrack 解析（proto/src/dst 过滤；不输出 payload）。R。",
	  SCHEMA_CONNTRACK_LIST },
	{ OCC_T_FILE_HASH,
	  "文件 SHA-256（流式；O_NOFOLLOW；拒绝 ~/.occ、/proc、/sys、/dev、系统口令、私钥、SSH 授权、AI 凭据配置；max_bytes 上限）。R。",
	  SCHEMA_FILE_HASH },
	{ OCC_T_POLICY_STATUS,
	  "只读策略状态：aikctl policy get --json（删除 unparsed[].raw，只留 line+sha256）。R。",
	  SCHEMA_POLICY_STATUS },
	{ OCC_T_AUDIT_STATUS,
	  "只读 AIKernel 审计链状态：/proc/ai/audit 首行 + /sys/kernel/ai/chain/<node>（不输出记录正文）。R。",
	  SCHEMA_AUDIT_STATUS },
};

const occ_tool_def *occ_read_tool_defs(size_t *n)
{
	if (n)
		*n = sizeof(READ_DEFS) / sizeof(READ_DEFS[0]);
	return READ_DEFS;
}

static const char *const READ_NAMES[] = {
	OCC_T_SERVICE_STATUS, OCC_T_LOG_QUERY, OCC_T_PROCESS_LIST,
	OCC_T_DISK_USAGE, OCC_T_PKG_STATUS, OCC_T_SESSION_LIST,
	OCC_T_BOOT_STATUS, OCC_T_FIREWALL_STATUS, OCC_T_TIME_STATUS,
	OCC_T_CGROUP_STATUS, OCC_T_UPGRADE_STATUS, OCC_T_CONNTRACK_LIST,
	OCC_T_FILE_HASH, OCC_T_POLICY_STATUS, OCC_T_AUDIT_STATUS, NULL
};

int occ_read_tool_known(const char *name)
{
	size_t i;

	if (!name)
		return 0;
	for (i = 0; READ_NAMES[i]; i++)
		if (!strcmp(READ_NAMES[i], name))
			return 1;
	return 0;
}

int occ_read_tool_exec(const occ_tool_ctx *ctx, const char *name,
		       const char *args_json, char **out_text)
{
	rd_env e;
	rd_args a;
	rd_out r;
	int rc;

	if (!out_text)
		return -1;
	*out_text = NULL;
	if (!name)
		return -1;
	memset(&e, 0, sizeof(e));
	e.tool = name;
	e.source = "host";
	e.t0 = occ_monotonic_ms();
	e.out = out_text;
	e.workdir = ctx ? ctx->workdir : NULL;
	if (rd_args_init(&a, args_json) != 0) {
		rd_args_free(&a);
		return rd_err_msg(&e, "E_ARG",
				  L_("参数不是合法 JSON 对象"));
	}
	rd_out_init(&r, &e, NULL);
	if (!r.data) {
		rd_args_free(&a);
		return rd_oom(&e);
	}
	if (!strcmp(name, OCC_T_SERVICE_STATUS))
		rc = rd_service_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_LOG_QUERY))
		rc = rd_log_query(&e, &a, &r);
	else if (!strcmp(name, OCC_T_PROCESS_LIST))
		rc = rd_process_list(&e, &a, &r);
	else if (!strcmp(name, OCC_T_DISK_USAGE))
		rc = rd_disk_usage(&e, &a, &r);
	else if (!strcmp(name, OCC_T_PKG_STATUS))
		rc = rd_pkg_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_SESSION_LIST))
		rc = rd_session_list(&e, &a, &r);
	else if (!strcmp(name, OCC_T_BOOT_STATUS))
		rc = rd_boot_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_FIREWALL_STATUS))
		rc = rd_firewall_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_TIME_STATUS))
		rc = rd_time_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_CGROUP_STATUS))
		rc = rd_cgroup_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_UPGRADE_STATUS))
		rc = rd_upgrade_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_CONNTRACK_LIST))
		rc = rd_conntrack_list(&e, &a, &r);
	else if (!strcmp(name, OCC_T_FILE_HASH))
		rc = rd_file_hash(&e, &a, &r);
	else if (!strcmp(name, OCC_T_POLICY_STATUS))
		rc = rd_policy_status(&e, &a, &r);
	else if (!strcmp(name, OCC_T_AUDIT_STATUS))
		rc = rd_audit_status(&e, &a, &r);
	else
		rc = rd_err(&e, "E_ARG", L_("未知只读工具「%.60s」"), name);
	rd_args_free(&a);
	if (rc != 0) {
		rd_list_free(&r.list);
		if (r.data)
			aik_json_free(r.data);
	}
	return rc;
}
