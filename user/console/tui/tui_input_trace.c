/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tui_input_trace.c - CON-01：输入到达留痕（契约见 tui_input_trace.h）
 *
 * 记录格式（定宽 TRACE_REC_CAP 字节，不足补空格；单行可 cat）：
 *   v=1 t=<epoch_ms> bytes=<累计读入字节> drop=<事件环累计丢弃> pend=<事件环占用>
 * 版本号供日后加字段时读者判别；旧字段只增不改。
 */
#define _DEFAULT_SOURCE 1
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "tui_input_trace.h"

#define TRACE_REC_CAP	160

/* -2=未初始化（首次 note 时按 env 定路径）；-1=关闭/打不开；>=0=已打开 */
static int g_fd = -2;
static unsigned long g_bytes;
static int g_dropped;
static int g_pend;

static unsigned long long trace_now_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_REALTIME, &ts);
	return (unsigned long long)ts.tv_sec * 1000u +
	       (unsigned long long)(ts.tv_nsec / 1000000u);
}

static void trace_open(void)
{
	const char *env = getenv("AIK_CONSOLE_INPUT_TRACE");
	const char *path = NULL;
	char def[4096];

	/* 缺省关闭：只有控制台链（aik-console）显式设 "1" 才开——嵌入方
	 * （桌面、occ -p、单测）不设即零副作用，不往别人家里落文件 */
	g_fd = -1;
	if (!env || !env[0] || strcmp(env, "0") == 0)
		return;
	if (strcmp(env, "1") != 0) {
		path = env;
	} else {
		const char *home = getenv("HOME");

		if (!home || !home[0])
			return;
		if (snprintf(def, sizeof(def), "%s/.aikernel", home) >=
		    (int)sizeof(def))
			return;
		/* 属主 0700；已存在（符号链接等）时 mkdir 失败无害——下面的
		 * O_NOFOLLOW 才是硬门 */
		(void)mkdir(def, 0700);
		if (snprintf(def, sizeof(def), "%s/.aikernel/console-input.last",
			     home) >= (int)sizeof(def))
			return;
		path = def;
	}
	/* O_NONBLOCK：绝不因这个文件挂住输入路径；O_NOFOLLOW：缺省位置在
	 * 用户可写的家目录里，不当 symlink 跳板 */
	g_fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW | O_CLOEXEC |
		    O_NONBLOCK, 0600);
	if (g_fd < 0)
		g_fd = -1;
}

static void trace_write(void)
{
	char rec[TRACE_REC_CAP];
	int n, i;

	if (g_fd < 0)
		return;
	n = snprintf(rec, sizeof(rec) - 1,
		     "v=1 t=%llu bytes=%lu drop=%d pend=%d",
		     trace_now_ms(), g_bytes, g_dropped, g_pend);
	if (n < 0 || n >= (int)sizeof(rec) - 1)
		return;
	for (i = n; i < (int)sizeof(rec) - 1; i++)
		rec[i] = ' ';
	rec[sizeof(rec) - 1] = '\n';
	/* 定宽整记录覆盖写：不留上一条记录的残尾。写失败静默 */
	if (pwrite(g_fd, rec, sizeof(rec), 0) < 0) {
		/* 诊断件：绝不因这个文件改终端语义 */
	}
}

void tui_input_trace_note(size_t nbytes, int dropped_total, int queued)
{
	if (g_fd == -2)
		trace_open();
	if (g_fd < 0)
		return;
	g_bytes += (unsigned long)nbytes;
	g_dropped = dropped_total;
	g_pend = queued;
	trace_write();
}

void tui_input_trace_flush(void)
{
	if (g_fd >= 0)
		trace_write();
}
