/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_wd_progress.c - CON-01 输出看门狗判据分面：终端楔死 vs 慢消费
 *
 * 背景（定位棒实证，docs/CONSOLE-STABILITY.md）：tui_sink_drain() 的旧
 * 判据是帧总时限——对端慢而持续地读，只要没在 wd_ms 内读完一整帧，
 * 就被判「终端楔死」（-2 → 退出码 72 重启）。新判据分两面：
 *   无进展时限 wd_ms：距最近一次成功写出满 wd_ms 才判楔死；
 *   帧硬上限 wd_cap_ms（=wd_ms×TUI_SINK_FRAME_CAP_X）：一帧到点仍在
 *   写出=涓流对端，同样放弃本帧退出重启，但记为「慢消费」而非「楔死」。
 *
 * 单元级（缓冲汇 + 独立原始模式 PTY；wd=500ms；240 KiB 可打印帧）：
 *   a. 快速持续读取 → 排空完成、逐字节一致
 *   b. 慢而持续读取（每 50ms 读一次）→ 必须完成且逐字节一致
 *      （旧判据下 500ms 即被判超时——修前为红）
 *   c. 完全停读 → 无进展满 wd 判楔死（面=无进展）
 *   d. 读一半停读 / 读一次停读 → 停读后满 wd 才判楔死，且远早于帧
 *      硬上限
 *   e. 空闲零输出（CON-10 不回归）：排空后的空闲窗零字节；空 drain
 *      不写任何探针字节、立即返回（有慢读者/无读者两态）
 *   f. 帧硬上限：持续进展但一帧远超硬上限 → 面=慢消费；明细粘性
 *   g. env 语义：缺省 15000/600000；0=两面全禁；负数/超大值回缺省
 *   h. 致命日志：楔死行与 IO 错行字节不变；慢消费新行；明细行 ASCII
 * 进程级（pty 上跑真视图 / 真登录门，56KB 心跳拍 + 慢读 master）：
 *   V. 会话界面慢读不退 72；关心跳 + 慢读 + 空闲零字节；无读者 → 72
 *      且 stderr 落楔死行 + 明细行
 *   G. 登录门慢读仍可正常登录（不退 72）；无读者 → 72 且日志同上
 *
 * 纪律：poll 无数据绝不阻塞 read；每段有界不挂起。时序断言留余度
 * （机器有负载时读端可能迟滞）。
 */
#define _XOPEN_SOURCE 700	/* posix_openpt 三件套（照 test_wd 口径） */
#define _DEFAULT_SOURCE 1

#include "tui_core.h"
#include "tui_gate.h"
#include "occ_core/occ_lang.h"
#include "tui_view.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define FRAME_BYTES (240 * 1024)
#define WD_MS 500

static uint64_t now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static char frame[FRAME_BYTES];
static char seen[FRAME_BYTES];

struct pty {
	int master;
	int slave;
};

static int pty_open(struct pty *p)
{
	const char *name;
	struct termios raw;

	p->master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
	if (p->master < 0)
		return -1;
	if (grantpt(p->master) != 0 || unlockpt(p->master) != 0) {
		close(p->master);
		return -1;
	}
	name = ptsname(p->master);
	if (!name) {
		close(p->master);
		return -1;
	}
	p->slave = open(name, O_RDWR | O_NOCTTY);
	if (p->slave < 0) {
		close(p->master);
		return -1;
	}
	if (tcgetattr(p->slave, &raw) == 0) {
		cfmakeraw(&raw);
		(void)tcsetattr(p->slave, TCSANOW, &raw);
	}
	return 0;
}

static void pty_close(struct pty *p)
{
	close(p->slave);
	close(p->master);
}

/* 对端（master 侧读者）：period_ms>0=每 period 读一次（≤4096B）；
 * 0=连读到 EAGAIN 再 poll 等。stop_after=读到这么多字节就停读。 */
struct consumer {
	int fd;
	int period_ms;
	size_t stop_after;
	atomic_int quit;
	size_t bytes;
	unsigned reads;
	uint64_t t0;
	uint64_t first_ms, last_ms, max_gap_ms;
	uint64_t stop_ms;	/* 读到 stop_after 的时刻（相对 t0） */
	int stopped;
	int io_err;
};

static void *consume_fn(void *arg)
{
	struct consumer *c = arg;
	char tmp[4096];

	for (;;) {
		ssize_t n = read(c->fd, tmp, sizeof(tmp));

		if (n > 0) {
			uint64_t now = now_ms() - c->t0;

			if (c->bytes + (size_t)n > sizeof(seen)) {
				c->io_err = 1;	/* 多出字节=流不守恒 */
				break;
			}
			memcpy(seen + c->bytes, tmp, (size_t)n);
			c->bytes += (size_t)n;
			if (c->reads == 0) {
				c->first_ms = now;
			} else if (now - c->last_ms > c->max_gap_ms) {
				c->max_gap_ms = now - c->last_ms;
			}
			c->last_ms = now;
			c->reads++;
			if (c->stop_after && c->bytes >= c->stop_after) {
				c->stop_ms = now;	/* 读一半，停读 */
				c->stopped = 1;
				break;
			}
			/* 被要求退出：内核缓冲里剩的字节连读干净再走
			 * （静默窗见下），否则对拍会少尾巴 */
			if (c->period_ms && !atomic_load(&c->quit)) {
				usleep((useconds_t)c->period_ms * 1000);
				continue;
			}
			continue;
		}
		if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK &&
			       errno != EINTR)) {
			c->io_err = 1;
			break;
		}
		{
			struct pollfd p = { .fd = c->fd, .events = POLLIN };
			int tmo = c->period_ms ? c->period_ms : 20;

			if (atomic_load(&c->quit)) {
				/* 内核侧入队是异步的：静默一拍才走 */
				if (poll(&p, 1, 200) == 0)
					break;
			} else {
				(void)poll(&p, 1, tmo);
			}
		}
	}
	return NULL;
}

static void consumer_init(struct consumer *c, int fd, int period_ms,
			  size_t stop_after)
{
	memset(c, 0, sizeof(*c));
	c->fd = fd;
	c->period_ms = period_ms;
	c->stop_after = stop_after;
	atomic_init(&c->quit, 0);
}

static void consumer_quit_join(pthread_t th, struct consumer *c)
{
	atomic_store(&c->quit, 1);
	pthread_join(th, NULL);
}

/* ---- a. 快速持续读取 → 完成、逐字节一致 ---- */
static void test_fast(void)
{
	struct pty pt;
	tui_sink s;
	struct consumer c;
	pthread_t th;
	uint64_t t0, el;
	int rc;

	OK(pty_open(&pt) == 0, "a-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "a-init");
	OK(s.wd_ms == WD_MS && s.wd_cap_ms == WD_MS * TUI_SINK_FRAME_CAP_X,
	   "a-init-wd-and-cap");
	s.fn(s.ctx, frame, sizeof(frame));
	OK(s.blen == sizeof(frame), "a-frame-queued");
	consumer_init(&c, pt.master, 0, 0);
	t0 = now_ms();
	c.t0 = t0;
	OK(pthread_create(&th, NULL, consume_fn, &c) == 0, "a-thread");
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	consumer_quit_join(th, &c);
	OK(rc == 0 && s.wd_fired == 0, "a-fast-drains-ok");
	OK(c.io_err == 0 && c.bytes == sizeof(frame) &&
	   memcmp(seen, frame, sizeof(frame)) == 0, "a-bytes-exact");
	OK(el < 3000, "a-fast-sane");
	printf("  a: rc=%d wd_fired=%d elapsed_ms=%llu read_bytes=%zu reads=%u max_gap_ms=%llu\n",
	       rc, s.wd_fired, (unsigned long long)el, c.bytes, c.reads,
	       (unsigned long long)c.max_gap_ms);
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- b. 慢而持续读取（每 50ms 读一次）→ 必须完成且逐字节一致。
 * 本帧耗时 ≥ 3×wd：旧帧总时限判据下 wd_ms 一到就被误判楔死 ---- */
static void test_slow_continuous(void)
{
	struct pty pt;
	tui_sink s;
	struct consumer c;
	pthread_t th;
	uint64_t t0, el;
	int rc;

	OK(pty_open(&pt) == 0, "b-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "b-init");
	OK(s.wd_ms == WD_MS, "b-wd-500");
	s.fn(s.ctx, frame, sizeof(frame));
	consumer_init(&c, pt.master, 50, 0);
	t0 = now_ms();
	c.t0 = t0;
	OK(pthread_create(&th, NULL, consume_fn, &c) == 0, "b-thread");
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	consumer_quit_join(th, &c);
	OK(rc == 0 && s.wd_fired == 0, "b-slow-drains-ok");
	OK(c.io_err == 0 && c.bytes == sizeof(frame) &&
	   memcmp(seen, frame, sizeof(frame)) == 0, "b-bytes-exact");
	OK(el >= 3 * WD_MS, "b-frame-slower-than-wd");
	printf("  b: rc=%d wd_fired=%d elapsed_ms=%llu read_bytes=%zu reads=%u max_gap_ms=%llu\n",
	       rc, s.wd_fired, (unsigned long long)el, c.bytes, c.reads,
	       (unsigned long long)c.max_gap_ms);
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- e. 空闲零输出（CON-10 不回归）：一帧排空后空闲窗零字节；空
 * drain 立即返回、不写任何探针字节 ---- */
static void test_idle_after_frame(void)
{
	struct pty pt;
	tui_sink s;
	struct consumer c;
	pthread_t th;
	uint64_t t0, el;
	long w0;
	int rc;

	OK(pty_open(&pt) == 0, "e-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "e-init");
	s.fn(s.ctx, frame, sizeof(frame));
	consumer_init(&c, pt.master, 0, 0);
	t0 = now_ms();
	c.t0 = t0;
	OK(pthread_create(&th, NULL, consume_fn, &c) == 0, "e-thread");
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	consumer_quit_join(th, &c);
	OK(rc == 0 && c.io_err == 0 && c.bytes == sizeof(frame),
	   "e-frame-drained");
	printf("  e: frame rc=%d elapsed_ms=%llu read_bytes=%zu\n", rc,
	       (unsigned long long)el, c.bytes);
	w0 = s.stats_writes;

	/* 慢读者在旁盯着信道；没有任何追加——空闲窗必须零字节 */
	{
		struct consumer w;
		pthread_t wth;

		consumer_init(&w, pt.master, 50, 0);
		w.t0 = now_ms();
		OK(pthread_create(&wth, NULL, consume_fn, &w) == 0, "e-watcher");
		usleep(1000 * 1000);
		t0 = now_ms();
		OK(tui_sink_drain(&s) == 0 && now_ms() - t0 < 50,
		   "e-empty-drain-immediate");
		OK(s.stats_writes == w0, "e-empty-drain-no-write");
		usleep(200000);
		consumer_quit_join(wth, &w);
		OK(w.io_err == 0 && w.bytes == 0 && w.reads == 0,
		   "e-idle-zero-bytes");
	}
	OK(s.wd_fired == 0, "e-not-fired");
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- c. 完全停读 → 无进展满 wd 判楔死（面=无进展） ---- */
static void test_no_reader(void)
{
	struct pty pt;
	tui_sink s;
	uint64_t t0, el;
	int rc;

	OK(pty_open(&pt) == 0, "c-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "c-init");
	s.fn(s.ctx, frame, sizeof(frame));
	t0 = now_ms();
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	OK(rc == -2 && s.wd_fired == 1, "c-noreader-wedge");
	OK(el >= WD_MS, "c-not-before-wd");
	OK(el < WD_MS + 3000, "c-within-margin");
	OK(s.wd_kind == TUI_WD_NO_PROGRESS, "c-kind-no-progress");
	OK(s.wd_total == sizeof(frame) && s.wd_written < sizeof(frame) &&
	   s.blen == 0, "c-facet-written-total");
	OK(s.wd_idle_ms >= WD_MS && s.wd_idle_ms < WD_MS + 3000,
	   "c-idle-ms");
	OK(s.wd_elapsed_ms >= WD_MS && s.wd_elapsed_ms <= el + 1,
	   "c-elapsed-ms");
	printf("  c: rc=%d kind=%d elapsed_ms=%llu sink_elapsed_ms=%u idle_ms=%u written=%zu/%zu\n",
	       rc, s.wd_kind, (unsigned long long)el, s.wd_elapsed_ms,
	       s.wd_idle_ms, s.wd_written, s.wd_total);
	/* 粘性：二次 drain 立返，且不改写触发明细 */
	{
		tui_sink f = s;

		t0 = now_ms();
		OK(tui_sink_drain(&s) == -2 && now_ms() - t0 < 200,
		   "c-sticky-fast");
		OK(memcmp(&f, &s, sizeof(s)) == 0, "c-sticky-keeps-facet");
	}
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- d. 读一部分后停读：仍是楔死，且从停读起满 wd 才判 ---- */
static void test_half_reader(size_t stop_after, const char *tag)
{
	struct pty pt;
	tui_sink s;
	struct consumer c;
	pthread_t th;
	uint64_t t0, el;
	int rc;

	OK(pty_open(&pt) == 0, "d-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "d-init");
	s.fn(s.ctx, frame, sizeof(frame));
	/* 每 10ms 读一次：读够 stop_after远早于 wd，随后彻底停读 */
	consumer_init(&c, pt.master, 10, stop_after);
	t0 = now_ms();
	c.t0 = t0;
	OK(pthread_create(&th, NULL, consume_fn, &c) == 0, "d-thread");
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	consumer_quit_join(th, &c);
	OK(rc == -2 && s.wd_fired == 1, tag);
	OK(c.stopped, "d-reader-did-stop");
	OK(el + 5 >= c.stop_ms + WD_MS, "d-not-before-wd-after-stop");
	OK(el < c.stop_ms + WD_MS + 3000, "d-within-margin");
	OK(s.wd_kind == TUI_WD_NO_PROGRESS, "d-kind-no-progress");
	OK(s.wd_idle_ms >= WD_MS, "d-idle-ms-ge-wd");
	OK(s.wd_written >= stop_after && s.wd_written < sizeof(frame),
	   "d-written-partial");
	OK(c.bytes < sizeof(frame), "d-stopped-before-end");
	printf("  %s: rc=%d kind=%d elapsed_ms=%llu read_bytes=%zu reads=%u stop_ms=%llu sink_idle_ms=%u written=%zu/%zu\n",
	       tag, rc, s.wd_kind, (unsigned long long)el, c.bytes, c.reads,
	       (unsigned long long)c.stop_ms, s.wd_idle_ms, s.wd_written,
	       s.wd_total);
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- e2. 无人读时的空 drain：立即返回、零写出、不触发看门狗 ---- */
static void test_idle_no_reader(void)
{
	struct pty pt;
	tui_sink s;
	uint64_t t0;

	OK(pty_open(&pt) == 0, "e2-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "e2-init");
	t0 = now_ms();
	OK(tui_sink_drain(&s) == 0 && now_ms() - t0 < 50,
	   "e2-empty-drain-immediate-no-reader");
	OK(s.stats_writes == 0, "e2-no-write");
	OK(s.wd_fired == 0, "e2-not-fired");
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- f. 帧硬上限（慢消费面）：读端持续读（每 100ms 一次，远密于无进展
 * 时限），但 240KiB 一帧照这个速度要 ~6s——硬上限（本例白盒设 1200ms）
 * 到点 → -2；面=慢消费，明细记「仍在进展」 ---- */
static void test_frame_cap(void)
{
	struct pty pt;
	tui_sink s;
	struct consumer c;
	pthread_t th;
	uint64_t t0, el;
	tui_sink f;
	int rc;

	OK(pty_open(&pt) == 0, "f-pty");
	OK(tui_sink_init_fd_buf(&s, pt.slave) == 0, "f-init");
	OK(s.wd_cap_ms == WD_MS * TUI_SINK_FRAME_CAP_X, "f-default-cap-40x");
	s.wd_cap_ms = 1200;		/* 缺省 40×500=20000ms：白盒调短 */
	s.fn(s.ctx, frame, sizeof(frame));
	consumer_init(&c, pt.master, 100, 0);
	t0 = now_ms();
	c.t0 = t0;
	OK(pthread_create(&th, NULL, consume_fn, &c) == 0, "f-thread");
	rc = tui_sink_drain(&s);
	el = now_ms() - t0;
	consumer_quit_join(th, &c);
	OK(rc == -2 && s.wd_fired == 1, "f-cap-fires-neg2");
	OK(s.wd_kind == TUI_WD_SLOW_PROGRESS, "f-kind-slow-progress");
	OK(s.wd_elapsed_ms >= 1200 && s.wd_elapsed_ms < 1200 + 2000,
	   "f-elapsed-at-cap");
	OK(s.wd_idle_ms < WD_MS, "f-was-progressing");
	OK(s.wd_total == sizeof(frame) && s.wd_written > 0 &&
	   s.wd_written < sizeof(frame), "f-written-partial");
	OK(c.bytes <= s.wd_written, "f-reader-behind-writer");
	printf("  f: rc=%d kind=%d elapsed_ms=%llu sink_elapsed_ms=%u idle_ms=%u read_bytes=%zu written=%zu/%zu\n",
	       rc, s.wd_kind, (unsigned long long)el, s.wd_elapsed_ms,
	       s.wd_idle_ms, c.bytes, s.wd_written, s.wd_total);
	f = s;
	t0 = now_ms();
	OK(tui_sink_drain(&s) == -2 && now_ms() - t0 < 200, "f-sticky-fast");
	OK(memcmp(&f, &s, sizeof(s)) == 0, "f-sticky-keeps-facet");
	tui_sink_set_blocking(&s);
	tui_sink_fini(&s);
	pty_close(&pt);
}

/* ---- g. env 语义：缺省 15000 + 硬上限 600000；0=两面全禁；非法回缺省 ---- */
static void test_env(void)
{
	tui_sink s;
	int pfd[2];

	OK(pipe(pfd) == 0, "g-pipe");
	unsetenv("OCC_TUI_WD_MS");
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-default");
	OK(s.wd_ms == 15000 && s.wd_cap_ms == 600000,
	   "g-default-15000-cap-600000");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "0", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-zero");
	OK(s.wd_ms == 0 && s.wd_cap_ms == 0, "g-zero-disables-both");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "500", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-500");
	OK(s.wd_ms == 500 && s.wd_cap_ms == 20000, "g-500-cap-20000");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "off", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-text");
	OK(s.wd_ms == 15000 && s.wd_cap_ms == 600000, "g-text-is-default");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "500ms", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-unit-suffix");
	OK(s.wd_ms == 15000 && s.wd_cap_ms == 600000, "g-unit-suffix-is-default");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "-5", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-neg");
	OK(s.wd_ms == 15000 && s.wd_cap_ms == 600000, "g-negative-is-default");
	tui_sink_fini(&s);

	setenv("OCC_TUI_WD_MS", "700000", 1);
	OK(tui_sink_init_fd_buf(&s, pfd[1]) == 0, "g-init-huge");
	OK(s.wd_ms == 15000 && s.wd_cap_ms == 600000, "g-huge-is-default");
	tui_sink_fini(&s);

	unsetenv("OCC_TUI_WD_MS");
	close(pfd[0]);
	close(pfd[1]);
}

/* ---- h. 致命日志（登录门与会话界面共用函数）：楔死行/IO 错行字节
 * 不变；慢消费是新行；明细行 ASCII 键值对、不随语档变。
 * en 档只断言明细行与新增的慢消费行——楔死/IO 两行的表键在基线里是
 * 二次转义（反斜杠+n 两字符），en 查表不中回落中文，属既有缺陷，
 * 不在本套钉住语种。 ---- */

static size_t capture_log(const tui_sink *s, int frc, int en, char *out,
			  size_t cap)
{
	int saved, fd;
	FILE *tf = tmpfile();
	size_t n = 0;

	if (!tf)
		return 0;
	fd = fileno(tf);
	fflush(stderr);
	saved = dup(STDERR_FILENO);
	if (saved >= 0) {
		dup2(fd, STDERR_FILENO);
		tui_lang_set_en(en);
		tui_sink_fatal_log(s, frc);
		fflush(stderr);
		dup2(saved, STDERR_FILENO);
		close(saved);
	}
	rewind(tf);
	n = fread(out, 1, cap - 1, tf);
	out[n] = '\0';
	fclose(tf);
	return n;
}

static void test_fatal_log(void)
{
	tui_sink s;
	char out[1024], want[1024];
	/* 楔死行与 IO 错行=P-41/P-44 原文（字节级钉住：台架/日志的既有
	 * 观察面不得变） */
	const char *wd_zh =
		"occ-tui: 输出看门狗 500ms 无消费（fbterm 楔死？）——退出重启\n";
	const char *io_zh =
		"occ-tui: 输出 IO 错误（fbterm/pty 消亡？）——退出重启\n";
	const char *detail =
		"occ-tui: output-watchdog kind=no-progress idle_ms=501 elapsed_ms=640 written=11776/245760\n";

	memset(&s, 0, sizeof(s));
	s.buf_mode = 1;
	s.wd_ms = 500;
	s.wd_cap_ms = 600000;
	s.wd_fired = 1;
	s.wd_kind = TUI_WD_NO_PROGRESS;
	s.wd_written = 11776;
	s.wd_total = 245760;
	s.wd_idle_ms = 501;
	s.wd_elapsed_ms = 640;

	capture_log(&s, -2, 0, out, sizeof(out));
	snprintf(want, sizeof(want), "%s%s", wd_zh, detail);
	OK(strcmp(out, want) == 0, "h-zh-wedge-line-unchanged-plus-detail");
	/* en：明细行不随语档变（人话行的语种见上注，不断言） */
	capture_log(&s, -2, 1, out, sizeof(out));
	OK(strlen(out) > strlen(detail) &&
	   strcmp(out + strlen(out) - strlen(detail), detail) == 0,
	   "h-en-detail-line-ascii");

	capture_log(&s, -1, 0, out, sizeof(out));
	OK(strcmp(out, io_zh) == 0, "h-zh-io-line-unchanged");

	s.wd_kind = TUI_WD_SLOW_PROGRESS;
	s.wd_idle_ms = 120;
	s.wd_elapsed_ms = 600012;
	s.wd_written = 235520;
	capture_log(&s, -2, 0, out, sizeof(out));
	snprintf(want, sizeof(want),
		 "occ-tui: 输出慢消费：600000ms 内未排完本帧（对端仍在读，不判楔死）——放弃本帧并退出重启\n"
		 "occ-tui: output-watchdog kind=slow-progress idle_ms=120 elapsed_ms=600012 written=235520/245760\n");
	OK(strcmp(out, want) == 0, "h-zh-slow-progress-line");
	capture_log(&s, -2, 1, out, sizeof(out));
	snprintf(want, sizeof(want),
		 "occ-tui: output slow consumer: frame not drained within 600000ms (peer still reading, not a wedge) -- drop frame, exit and restart\n"
		 "occ-tui: output-watchdog kind=slow-progress idle_ms=120 elapsed_ms=600012 written=235520/245760\n");
	OK(strcmp(out, want) == 0, "h-en-slow-progress-line");
	tui_lang_set_en(0);
}

/* ================= 进程级：pty 上跑真视图 / 真登录门 ================= */

struct child {
	pid_t pid;
	int master;
	char errpath[112];
};

static char g_home[88];			/* 子进程 HOME=空临时目录 */
static char g_gate_path[96], g_gate_last[128];
static const char g_gate_pw[] = "con01-slow-pw";
static int g_spawn_n;

static void view_child(void)
{
	tui_view *v = tui_view_create(NULL);
	int rc;

	if (!v)
		_exit(10);
	rc = tui_view_run(v);
	tui_view_destroy(v);
	_exit(rc < 0 || rc > 255 ? 1 : rc);
}

static void gate_child(void)
{
	int rc;

	setenv("AIK_CONSOLE_GATE", g_gate_path, 1);
	setenv("AIK_CONSOLE_GATE_LAST", g_gate_last, 1);
	unsetenv("AIK_CONSOLE_GATE_SKIP");
	rc = tui_gate_enter();
	_exit(rc < 0 || rc > 255 ? 1 : rc);
}

/* 子进程：stdin/stdout=pty slave，stderr=文件（断言日志行用）。
 * hb/wd=NULL=不设（走缺省）。 */
static int spawn_child(void (*fn)(void), const char *hb, const char *wd,
		       struct child *c)
{
	int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
	const char *name;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	pid_t pid;

	if (master < 0)
		return -1;
	if (grantpt(master) != 0 || unlockpt(master) != 0 ||
	    !(name = ptsname(master))) {
		close(master);
		return -1;
	}
	(void)ioctl(master, TIOCSWINSZ, &ws);
	c->master = master;
	snprintf(c->errpath, sizeof(c->errpath), "%s/child-%d.err", g_home,
		 g_spawn_n++);
	/* fork 前清空 stdio 缓冲：子进程继承的未落盘输出若在 exit() 时
	 * 冲到楔死的 tty 上，会把子进程挂死在阻塞写里 */
	fflush(NULL);
	pid = fork();
	if (pid < 0) {
		close(master);
		return -1;
	}
	if (pid == 0) {
		int s = open(name, O_RDWR | O_NOCTTY), efd;

		close(master);
		if (s < 0)
			_exit(90);
		if (setsid() < 0 || ioctl(s, TIOCSCTTY, 0) != 0)
			_exit(91);
		if (dup2(s, STDIN_FILENO) < 0 || dup2(s, STDOUT_FILENO) < 0 ||
		    dup2(s, STDERR_FILENO) < 0)
			_exit(92);
		efd = open(c->errpath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
		if (efd < 0 || dup2(efd, STDERR_FILENO) < 0)
			_exit(93);
		if (efd > STDERR_FILENO)
			close(efd);
		if (s > STDERR_FILENO)
			close(s);
		setenv("HOME", g_home, 1);
		unsetenv("FBTERM");		/* 本测试进程不得被击毙 */
		unsetenv("OCC_LANG");		/* 日志行断言按中文缺省档 */
		unsetenv("OCC_TUI_HB_MS");
		unsetenv("OCC_TUI_WD_MS");
		if (hb)
			setenv("OCC_TUI_HB_MS", hb, 1);
		if (wd)
			setenv("OCC_TUI_WD_MS", wd, 1);
		fn();
		_exit(99);
	}
	c->pid = pid;
	return 0;
}

static size_t read_file(const char *path, char *out, size_t cap)
{
	FILE *f = fopen(path, "r");
	size_t n = 0;

	if (!f)
		return 0;
	n = fread(out, 1, cap - 1, f);
	out[n] = '\0';
	fclose(f);
	return n;
}

/* 慢读 master：读一次（≤4096B）后睡 period——对端速率由此封顶 */
static long pump_slow(int fd, int period_ms)
{
	char buf[4096];
	ssize_t n = read(fd, buf, sizeof(buf));

	usleep((useconds_t)period_ms * 1000);
	return n > 0 ? (long)n : 0;
}

/* 不读 master，只等子进程退出（楔死检出场景） */
static int wait_child_quiet(struct child *c, int limit_ms)
{
	uint64_t t0 = now_ms();
	int st = 0;

	while (waitpid(c->pid, &st, WNOHANG) != c->pid) {
		if (now_ms() - t0 > (uint64_t)limit_ms) {
			kill(c->pid, SIGKILL);
			while (waitpid(c->pid, &st, 0) < 0 && errno == EINTR)
				;
			close(c->master);
			return -1;
		}
		usleep(20000);
	}

	/* 进程已退：pty 里可能还有残留字节，排掉再关 */
	while (pump_slow(c->master, 0) > 0)
		;
	close(c->master);
	return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* 等子进程退出（≤limit_ms），期间继续慢读；返回退出码（超时/信号死 -1） */
static int wait_child(struct child *c, int limit_ms, long *total)
{
	uint64_t t0 = now_ms();
	int st = 0;

	for (;;) {
		if (total)
			*total += pump_slow(c->master, 100);
		if (waitpid(c->pid, &st, WNOHANG) == c->pid) {
			close(c->master);
			return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
		}
		if (now_ms() - t0 > (uint64_t)limit_ms) {
			kill(c->pid, SIGKILL);
			while (waitpid(c->pid, &st, 0) < 0 && errno == EINTR)
				;
			close(c->master);
			return -1;
		}
	}
}

/* 子进程已退：把它最后写进内核缓冲、对端还没来得及读的字节读干净，
 * 让「心跳拍是否完整送达」按全量计数 */
static void pump_rest(int fd, long *total)
{
	char buf[4096];
	ssize_t n;
	int i;

	for (i = 0; i < 4096; i++) {
		n = read(fd, buf, sizeof(buf));
		if (n <= 0)
			break;
		*total += (long)n;
	}
}

/* V1. 会话界面 + 慢读（每 200ms 读 ≤4096B）：心跳 56KB 一拍，内核先
 * 收下约 15KB，其余靠对端每读一次腾出的地方，约 2.2s 才排得完。旧
 * 判据（wd=1000ms）下首拍 600ms + wd = 1.6s 时只被接收约 37KB，即
 * 退 72；新判据下持续进展不触发——过了 1.8s 才发 /exit，须 rc=0 */
static void proc_view_slow(void)
{
	struct child c;
	uint64_t t0, now;
	long total = 0;
	int sent = 0, alive_at_send = 0, rc = -1, st = 0;
	char err[4096];

	OK(spawn_child(view_child, "600", "1000", &c) == 0, "V1-spawn");
	t0 = now_ms();
	for (;;) {
		now = now_ms() - t0;
		total += pump_slow(c.master, 200);
		if (waitpid(c.pid, &st, WNOHANG) == c.pid) {
			rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
			pump_rest(c.master, &total);
			close(c.master);
			break;
		}
		if (!sent && now >= 1800) {
			alive_at_send = 1;
			sent = 1;
			(void)!write(c.master, "/exit\r", 6);
			continue;
		}
		if (now >= 15000) {
			kill(c.pid, SIGKILL);
			while (waitpid(c.pid, &st, 0) < 0 && errno == EINTR)
				;
			close(c.master);
			rc = -2;
			break;
		}
	}
	OK(alive_at_send == 1, "V1-alive-past-old-deadline");
	OK(rc == 0, "V1-slow-reader-exit-0");
	OK(total > (long)TUI_HB_BULK, "V1-heartbeat-consumed");
	read_file(c.errpath, err, sizeof(err));
	OK(strstr(err, "output-watchdog") == NULL, "V1-no-watchdog-log");
	printf("  V1: rc=%d alive_at_send=%d read_bytes=%ld\n", rc,
	       alive_at_send, total);
}

/* V2. 会话界面 + 关心跳 + 慢读：首帧排空后空闲窗零字节（CON-10） */
static void proc_view_idle(void)
{
	struct child c;
	uint64_t t0, now, snap_t = 0, last_change = 0;
	long total = 0, snap = 0;
	int rc, snap_taken = 0;

	OK(spawn_child(view_child, "0", NULL, &c) == 0, "V2-spawn");
	t0 = now_ms();
	for (;;) {
		long n = pump_slow(c.master, 100);

		now = now_ms() - t0;
		if (n > 0) {
			total += n;
			last_change = now;
		}
		if (!snap_taken && total > 0 && now - last_change >= 600) {
			snap_taken = 1;
			snap = total;
			snap_t = now;
		}
		if (snap_taken && now - snap_t >= 1500)
			break;
		if (now >= 8000)
			break;
	}
	OK(snap_taken == 1, "V2-first-frame-settled");
	OK(waitpid(c.pid, NULL, WNOHANG) == 0, "V2-alive-while-idle");
	OK(total == snap, "V2-idle-zero-bytes");
	(void)!write(c.master, "/exit\r", 6);
	rc = wait_child(&c, 8000, &total);
	OK(rc == 0, "V2-exit-0");
	printf("  V2: first_frame_bytes=%ld idle_delta=%ld rc=%d\n", snap,
	       total - snap, rc);
}

/* 楔死日志（两个调用点同一格式）：首行=楔死行原文（P-41/P-44 不变），
 * 次行=ASCII 明细行且面=无进展、距最近写出 ≥ wd */
static void check_wedge_log(const char *err, unsigned wd, const char *n_line,
			    const char *n_detail, const char *n_idle)
{
	const char *line =
		"occ-tui: 输出看门狗 800ms 无消费（fbterm 楔死？）——退出重启\n";
	const char *detail =
		"occ-tui: output-watchdog kind=no-progress idle_ms=";
	size_t ll = strlen(line), dl = strlen(detail);
	char *end;
	unsigned long idle;

	OK(strncmp(err, line, ll) == 0, n_line);
	OK(strncmp(err + ll, detail, dl) == 0, n_detail);
	idle = strtoul(err + ll + dl, &end, 10);
	OK(idle >= wd - 10 && strncmp(end, " elapsed_ms=", 12) == 0, n_idle);
}

/* V3. 会话界面 + 无读者（心跳开）：仍判楔死退 72，日志分面=无进展 */
static void proc_view_wedge(void)
{
	struct child c;
	char err[4096];
	int rc;

	OK(spawn_child(view_child, "300", "800", &c) == 0, "V3-spawn");
	rc = wait_child_quiet(&c, 5000);
	OK(rc == 72, "V3-noreader-exit-72");
	read_file(c.errpath, err, sizeof(err));
	check_wedge_log(err, 800, "V3-wedge-line", "V3-detail-line",
			"V3-detail-idle-ge-wd");
	printf("  V3: rc=%d err=%s", rc, err);
}

/* G1. 登录门 + 慢读（每 200ms 读 ≤4096B）：心跳 400ms 一拍、每拍
 * ~2.2s 才排得完——旧判据（wd=1000ms）下首拍 400ms + wd = 1.4s 即退
 * 72；新判据下持续进展，过了 1.6s 输对密码仍正常登录（rc=0） */
static void proc_gate_slow(void)
{
	struct child c;
	uint64_t t0, now;
	long total = 0;
	int sent = 0, alive_at_send = 0, rc = -1, st = 0;
	char err[4096], pw[64];

	OK(spawn_child(gate_child, "400", "1000", &c) == 0, "G1-spawn");
	snprintf(pw, sizeof(pw), "%s\r", g_gate_pw);
	t0 = now_ms();
	for (;;) {
		now = now_ms() - t0;
		total += pump_slow(c.master, 200);
		if (waitpid(c.pid, &st, WNOHANG) == c.pid) {
			rc = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
			pump_rest(c.master, &total);
			close(c.master);
			break;
		}
		if (!sent && now >= 1600) {
			alive_at_send = 1;
			sent = 1;
			(void)!write(c.master, pw, strlen(pw));
			continue;
		}
		if (now >= 15000) {
			kill(c.pid, SIGKILL);
			while (waitpid(c.pid, &st, 0) < 0 && errno == EINTR)
				;
			close(c.master);
			rc = -2;
			break;
		}
	}
	OK(alive_at_send == 1, "G1-alive-past-old-deadline");
	OK(rc == 0, "G1-slow-reader-logs-in");
	OK(total > (long)TUI_HB_BULK, "G1-heartbeat-consumed");
	read_file(c.errpath, err, sizeof(err));
	OK(strstr(err, "output-watchdog") == NULL, "G1-no-watchdog-log");
	printf("  G1: rc=%d alive_at_send=%d read_bytes=%ld\n", rc,
	       alive_at_send, total);
}

/* G2. 登录门 + 无读者（心跳开）：仍判楔死退 72，日志分面=无进展 */
static void proc_gate_wedge(void)
{
	struct child c;
	char err[4096];
	int rc;

	OK(spawn_child(gate_child, "300", "800", &c) == 0, "G2-spawn");
	rc = wait_child_quiet(&c, 5000);
	OK(rc == 72, "G2-noreader-exit-72");
	read_file(c.errpath, err, sizeof(err));
	check_wedge_log(err, 800, "G2-wedge-line", "G2-detail-line",
			"G2-detail-idle-ge-wd");
	printf("  G2: rc=%d err=%s", rc, err);
}

static void cleanup_home(void)
{
	DIR *d = opendir(g_home);
	struct dirent *e;
	char p[384];

	if (!d)
		return;
	while ((e = readdir(d)) != NULL) {
		if (e->d_name[0] == '.')
			continue;
		snprintf(p, sizeof(p), "%s/%s", g_home, e->d_name);
		unlink(p);
	}
	closedir(d);
}

int main(void)
{
	size_t i;
	char hdir[] = "/tmp/con01-wdp-XXXXXX";
	char h[TUI_GATE_HASH_LEN];

	signal(SIGPIPE, SIG_IGN);
	unsetenv("FBTERM");
	tui_lang_set_en(0);
	for (i = 0; i < sizeof(frame); i++)
		frame[i] = (char)('!' + (i * 7 + i / 251) % 90);
	if (mkdtemp(hdir) == NULL) {
		printf("FAIL mkdtemp %s\n", hdir);
		return 1;
	}
	snprintf(g_home, sizeof(g_home), "%s", hdir);
	snprintf(g_gate_path, sizeof(g_gate_path), "%s/gate", g_home);
	snprintf(g_gate_last, sizeof(g_gate_last), "%s/gate.last", g_home);
	OK(tui_gate_hash(g_gate_pw, h) == 0, "gate-hash");
	OK(tui_gate_write(g_gate_path, h) == 0, "gate-write");

	OK(setenv("OCC_TUI_WD_MS", "500", 1) == 0, "env-wd");
	test_fast();
	test_slow_continuous();
	test_idle_after_frame();
	test_no_reader();
	test_half_reader(FRAME_BYTES / 2, "d-halfreader-wedge");
	test_half_reader(1, "d2-oneread-wedge");
	test_idle_no_reader();
	test_frame_cap();
	test_env();
	test_fatal_log();

	proc_view_slow();
	proc_view_idle();
	proc_view_wedge();
	proc_gate_slow();
	proc_gate_wedge();

	cleanup_home();
	OK(rmdir(g_home) == 0, "cleanup-rmdir");
	printf("test_wd_progress: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
