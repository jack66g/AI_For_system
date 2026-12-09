/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_aik_seat_display.c - aik-seat-display 的组合键上报（控制台键位表装/卸）
 *
 * 测试直接包含产品源文件（main、ioctl 改名），不碰 /dev/ttyN、/dev/fb0、/dev/input。
 * 控制台有两种假法，共用同一份「内核状态」（16 张键位表 × 256 个 keycode 的
 * 键位值 + 256 个函数槽字符串）和同一份访问日志：
 *   - 假访问层 fake_io：逻辑层经函数指针拿到的就是它；
 *   - ioctl 改名到 fake_ioctl：产品自己的真实访问层（struct kbentry /
 *     struct kbsentry 的填法、EINTR 重试）原样跑，请求落到假控制台上。
 * 两种都能指定「第 N 次访问失败」，失败的那次不改任何状态。
 *   T  产品里的键位表与约定一致；
 *   U  正常安装：改了哪些格、用了哪些槽、字符串内容；
 *   R  正常退出：每格、每槽写回的都是保存值；写回途中失败不半途而废；
 *   F  任意一步失败（每一步都试；出厂 / 残留 / 槽被占三种起点）：已改动的
 *      全部原样回滚，函数返回「未安装」；
 *   S  自愈：旧值已是自己的键位 / 自己的字符串 → 写回下标 0 的值 / 空串；
 *   P  槽不空：顺延到下一个空闲槽；全不空时该项跳过，其余照常；
 *   X  真实访问层 + combo_setup：装/卸照常；失败时返回 0、stderr 恰好一行。
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <linux/major.h>
#include <linux/vt.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

/* 系统头都包含完了才改名 main / ioctl，宏波及不到它们。 */
static int fake_ioctl(int fd, unsigned long request, ...);

#define main seat_display_main
#define ioctl fake_ioctl
#include "../../user/console/session/aik-seat-display.c"
#undef ioctl
#undef main

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define FUNC_BASE 200		/* 本功能占用的第一个函数槽 */
#define TEXTS ((unsigned)COUNT(expect_texts))
#define FAKE_TABLES 16		/* 键位表下标 0–15；本功能用到 0、1、4、5 */
#define FAKE_CALLS 2048
#define FAKE_STRING_MAX (int)sizeof(((struct kbsentry *)0)->kb_string)
#define NO_MAP 0x0200		/* 这一格没有映射 */

enum { F_GET_ENTRY, F_SET_ENTRY, F_GET_STRING, F_SET_STRING };

/* 期望装上的 11 格。与产品里的表各写一份，哪边写错都抓得住。 */
static const struct { unsigned char table, key; const char *text; } expect_keys[] = {
	{ 4, 28, "\x1b[13;5u" }, { 5, 28, "\x1b[13;5u" }, { 4, 96, "\x1b[13;5u" },
	{ 5, 96, "\x1b[13;5u" },
	{ 1, 105, "\x1b[1;2D" }, { 1, 106, "\x1b[1;2C" }, { 1, 102, "\x1b[1;2H" },
	{ 1, 107, "\x1b[1;2F" },
	{ 1, 15, "\x1b[Z" }, { 1, 103, "\x1b[A" }, { 1, 104, "\x1b[B" },
};

/* 8 种不同的串，按在表里首次出现的顺序；每种占一个槽。 */
static const char *const expect_texts[] = {
	"\x1b[13;5u", "\x1b[1;2D", "\x1b[1;2C", "\x1b[1;2H",
	"\x1b[1;2F", "\x1b[Z", "\x1b[A", "\x1b[B",
};

struct fake_kernel {
	unsigned short entries[FAKE_TABLES][256];
	unsigned char strings[256][FAKE_STRING_MAX];
};

struct fake_call {
	int kind;
	int a, b;		/* 键位项：下标、keycode；字符串槽：槽号 */
	unsigned short value;	/* set_entry 写进去的键位值 */
	char text[16];		/* set_string 写进去的串 */
};

struct fake_console {
	struct fake_kernel kernel;
	struct fake_call calls[FAKE_CALLS];
	size_t count;		/* 访问次数，失败的那次也计 */
	ssize_t fail_at;	/* 第 fail_at 次访问失败；-1 不失败 */
	int interrupts;		/* fake_ioctl：还要以 EINTR 打断几次 */
	int unterminated;	/* fake_ioctl：收到的 KDSKBSENT 串没有结尾零 */
	int vt_mode;		/* 假控制台的切换方式（VT_AUTO / VT_PROCESS） */
	int vt_writes;		/* VT_SETMODE 写成功的次数 */
	int vt_refuse;		/* fake_ioctl：VT_SETMODE 一律失败 */
};

static struct fake_console *served;	/* fake_ioctl 服务的那一个 */
static char captured[4096];		/* 最近一次接到的那段 stderr */

/* 截断着拷一个串，保证有结尾零。 */
static void copy_text(char *dst, size_t size, const char *src)
{
	size_t length = strnlen(src, size - 1);

	memcpy(dst, src, length);
	dst[length] = '\0';
}

/* 往假控制台的槽里存串。整槽先清零：内核那边的槽就只有串本身，写回空串之后
 * 不能留下上一个串的尾巴，否则「等于安装前」的整块比较会误报。 */
static void fake_store(unsigned char *slot, const char *text)
{
	memset(slot, 0, FAKE_STRING_MAX);
	copy_text((char *)slot, FAKE_STRING_MAX, text);
}

/* 每次访问先过这里：记一笔，按需失败。 */
static int fake_step(struct fake_console *c, int kind, int a, int b, unsigned short value,
		     const char *text)
{
	size_t index = c->count++;
	int fail = (ssize_t)index == c->fail_at;

	if (fail)
		return -1;
	if (index < FAKE_CALLS) {
		struct fake_call *call = &c->calls[index];

		call->kind = kind;
		call->a = a;
		call->b = b;
		call->value = value;
		copy_text(call->text, sizeof(call->text), text ? text : "");
	}
	return 0;
}

static int fake_get_entry(void *ctx, unsigned char table, unsigned char key, unsigned short *value)
{
	struct fake_console *c = ctx;

	if (fake_step(c, F_GET_ENTRY, table, key, 0, NULL))
		return -1;
	*value = c->kernel.entries[table][key];
	return 0;
}

static int fake_set_entry(void *ctx, unsigned char table, unsigned char key, unsigned short value)
{
	struct fake_console *c = ctx;

	if (fake_step(c, F_SET_ENTRY, table, key, value, NULL))
		return -1;
	c->kernel.entries[table][key] = value;
	return 0;
}

static int fake_get_string(void *ctx, unsigned char func, char *text, size_t size)
{
	struct fake_console *c = ctx;

	if (fake_step(c, F_GET_STRING, func, 0, 0, NULL))
		return -1;
	memcpy(text, c->kernel.strings[func], size - 1);
	text[size - 1] = '\0';
	return 0;
}

static int fake_set_string(void *ctx, unsigned char func, const char *text)
{
	struct fake_console *c = ctx;

	if (fake_step(c, F_SET_STRING, func, 0, 0, text))
		return -1;
	fake_store(c->kernel.strings[func], text);
	return 0;
}

static const struct keymap_io fake_io = {
	.get_entry = fake_get_entry,
	.set_entry = fake_set_entry,
	.get_string = fake_get_string,
	.set_string = fake_set_string,
};

/* 产品里的 ioctl 改名到这里：请求按内核的样子落到假控制台上。 */
static int fake_ioctl(int fd, unsigned long request, ...)
{
	struct fake_console *c = served;
	struct kbentry *entry;
	struct kbsentry *string;
	const char *text;
	va_list ap;
	void *arg;

	(void)fd;
	va_start(ap, request);
	arg = va_arg(ap, void *);
	va_end(ap);
	if (!c)
		return -1;
	if (c->interrupts > 0) {
		c->interrupts--;
		errno = EINTR;
		return -1;
	}
	switch (request) {
	case KDGKBENT:
		entry = arg;
		if (entry->kb_table >= FAKE_TABLES ||
		    fake_step(c, F_GET_ENTRY, entry->kb_table, entry->kb_index, 0, NULL))
			break;
		entry->kb_value = c->kernel.entries[entry->kb_table][entry->kb_index];
		return 0;
	case KDSKBENT:
		entry = arg;
		if (entry->kb_table >= FAKE_TABLES ||
		    fake_step(c, F_SET_ENTRY, entry->kb_table, entry->kb_index, entry->kb_value,
			      NULL))
			break;
		c->kernel.entries[entry->kb_table][entry->kb_index] = entry->kb_value;
		return 0;
	case KDGKBSENT:
		string = arg;
		if (fake_step(c, F_GET_STRING, string->kb_func, 0, 0, NULL))
			break;
		/* 内核只保证串本身：结尾零后面是什么不许依赖，这里故意填垃圾。 */
		text = (const char *)c->kernel.strings[string->kb_func];
		memset(string->kb_string, 'X', sizeof(string->kb_string));
		memcpy(string->kb_string, text, strlen(text) + 1);
		return 0;
	case KDSKBSENT:
		string = arg;
		/* 内核把它当 C 串读：传进来的必须自己带结尾零。 */
		text = (const char *)string->kb_string;
		if (strnlen(text, sizeof(string->kb_string)) == sizeof(string->kb_string)) {
			c->unterminated++;
			break;
		}
		if (fake_step(c, F_SET_STRING, string->kb_func, 0, 0, text))
			break;
		fake_store(c->kernel.strings[string->kb_func], text);
		return 0;
	case VT_SETMODE:
		/* 不计入访问序号：按序号制造失败的那些测试只针对键位表。 */
		if (c->vt_refuse)
			break;
		c->vt_mode = ((const struct vt_mode *)arg)->mode;
		c->vt_writes++;
		return 0;
	default:
		break;
	}
	errno = EIO;
	return -1;
}

/* 出厂键位表：真机上逐项读过的值。没提到的格记成「没有映射」。 */
static void fake_factory(struct fake_console *c)
{
	static const unsigned char tables[] = { 0, 1, 4, 5 };

	memset(c, 0, sizeof(*c));
	c->fail_at = -1;
	for (unsigned t = 0; t < FAKE_TABLES; ++t) {
		for (unsigned k = 0; k < 256; ++k)
			c->kernel.entries[t][k] = NO_MAP;
		c->kernel.entries[t][28] = 0x0201;	/* Enter */
		c->kernel.entries[t][96] = 0x030e;	/* 小键盘 Enter */
	}
	for (size_t i = 0; i < COUNT(tables); ++i) {
		unsigned short *row = c->kernel.entries[tables[i]];

		row[102] = 0x0114;	/* Home → \x1b[1~ */
		row[107] = 0x0117;	/* End → \x1b[4~ */
		row[103] = 0x0603;	/* 上 */
		row[105] = 0x0601;	/* 左 */
		row[106] = 0x0602;	/* 右 */
		row[104] = 0x0118;	/* 下 → \x1b[B */
	}
	c->kernel.entries[1][104] = 0x020b;	/* Shift+下：进控制台回滚 */
	c->kernel.entries[0][15] = c->kernel.entries[1][15] = 0x0009;	/* Tab */
	/* F0–F24 出厂有内容，不许动；F25 以后出厂为空。 */
	for (unsigned f = 0; f <= 24; ++f)
		snprintf((char *)c->kernel.strings[f], sizeof(c->kernel.strings[f]),
			 "factory F%u", f);
}

static struct fake_kernel factory_kernel(void)
{
	struct fake_console c;

	fake_factory(&c);
	return c.kernel;
}

static void seed_none(struct fake_kernel *kernel)
{
	(void)kernel;
}

/* 上一个代理被 SIGKILL 后的残留：键位项指着我们的槽、槽里是我们的串。 */
static void seed_residue(struct fake_kernel *kernel)
{
	struct fake_console c;
	struct combo_keymap state;

	fake_factory(&c);
	combo_install(&state, &fake_io, &c);	/* 装上之后「忘记」恢复 */
	*kernel = c.kernel;
}

static void seed_occupied(struct fake_kernel *kernel)
{
	strcpy((char *)kernel->strings[200], "busy");
	strcpy((char *)kernel->strings[203], "busy");
}

/* 两份控制台状态是否相同。键位值整块比；槽在内核里是一个 C 串，只比串本身。 */
static int same_kernel(const struct fake_kernel *a, const struct fake_kernel *b)
{
	if (memcmp(a->entries, b->entries, sizeof(a->entries)))
		return 0;
	for (unsigned f = 0; f < 256; ++f) {
		if (strcmp((const char *)a->strings[f], (const char *)b->strings[f]))
			return 0;
	}
	return 1;
}

/* 某个串是第几种；找不到返回 -1。 */
static ssize_t text_index(const char *text)
{
	for (size_t ti = 0; ti < COUNT(expect_texts); ++ti) {
		if (!strcmp(expect_texts[ti], text))
			return (ssize_t)ti;
	}
	return -1;
}

static const char *slot_text(const struct fake_console *c, unsigned func)
{
	return (const char *)c->kernel.strings[func];
}

static size_t count_calls(const struct fake_console *c, size_t from, int kind)
{
	size_t times = 0;

	for (size_t i = from; i < c->count && i < FAKE_CALLS; ++i)
		times += c->calls[i].kind == kind;
	return times;
}

/* 从 from 起，set_entry 写 (下标, keycode) 的次数；last 收最后一次写入的值。 */
static size_t entry_writes(const struct fake_console *c, size_t from, unsigned table, unsigned key,
			   unsigned short *last)
{
	size_t times = 0;

	for (size_t i = from; i < c->count && i < FAKE_CALLS; ++i) {
		const struct fake_call *call = &c->calls[i];

		if (call->kind == F_SET_ENTRY && (unsigned)call->a == table &&
		    (unsigned)call->b == key) {
			times++;
			*last = call->value;
		}
	}
	return times;
}

/* 从 from 起，set_string 往槽 func 写入 text 的次数。 */
static size_t string_writes(const struct fake_console *c, size_t from, unsigned func,
			    const char *text)
{
	size_t times = 0;

	for (size_t i = from; i < c->count && i < FAKE_CALLS; ++i) {
		const struct fake_call *call = &c->calls[i];

		if (call->kind == F_SET_STRING && (unsigned)call->a == func &&
		    !strcmp(call->text, text))
			times++;
	}
	return times;
}

/* (下标, keycode) 是不是约定要改的那 11 格之一。 */
static int is_expect_key(unsigned table, unsigned key)
{
	for (size_t i = 0; i < COUNT(expect_keys); ++i) {
		if (expect_keys[i].table == table && expect_keys[i].key == key)
			return 1;
	}
	return 0;
}

/* 装好之后的样子对不对：第 ti 种串在槽 want[ti] 里，用它的格都指着 want[ti]。
 * 返回不对的地方数。 */
static int layout_bad(const struct fake_console *c, const unsigned *want, size_t texts)
{
	int bad = 0;

	for (size_t ti = 0; ti < texts; ++ti) {
		if (strcmp(slot_text(c, want[ti]), expect_texts[ti])) {
			printf("  槽 F%u：串 \"%s\"，应为 \"%s\"\n", want[ti],
			       slot_text(c, want[ti]), expect_texts[ti]);
			bad++;
		}
	}
	for (size_t i = 0; i < COUNT(expect_keys); ++i) {
		unsigned table = expect_keys[i].table, key = expect_keys[i].key;
		unsigned short value = c->kernel.entries[table][key];
		ssize_t ti = text_index(expect_keys[i].text);

		if (ti >= 0 && (size_t)ti < texts && value != (unsigned short)(0x0100 | want[ti])) {
			printf("  下标 %u keycode %u：值 0x%04x，应为 F%u\n", table, key, value,
			       want[ti]);
			bad++;
		}
	}
	return bad;
}

/* 用第 first 种及以后那些串的格，是不是都还是 before 里的原值。 */
static int untouched_bad(const struct fake_console *c, const struct fake_kernel *before,
			 size_t first)
{
	int bad = 0;

	for (size_t i = 0; i < COUNT(expect_keys); ++i) {
		unsigned table = expect_keys[i].table, key = expect_keys[i].key;
		ssize_t ti = text_index(expect_keys[i].text);

		if (ti >= (ssize_t)first &&
		    c->kernel.entries[table][key] != before->entries[table][key])
			bad++;
	}
	return bad;
}

/* 两份状态差在哪，最多报 6 处。 */
static void report_diff(const struct fake_kernel *now, const struct fake_kernel *want,
			const char *tag)
{
	int shown = 0;

	for (unsigned t = 0; t < FAKE_TABLES && shown < 3; ++t) {
		for (unsigned k = 0; k < 256 && shown < 3; ++k) {
			if (now->entries[t][k] != want->entries[t][k]) {
				printf("  [%s] 下标 %u keycode %u：现在 0x%04x，应为 0x%04x\n",
				       tag, t, k, now->entries[t][k], want->entries[t][k]);
				shown++;
			}
		}
	}
	for (unsigned f = 0; f < 256 && shown < 6; ++f) {
		if (strcmp((const char *)now->strings[f], (const char *)want->strings[f])) {
			printf("  [%s] 函数槽 F%u：现在 \"%s\"，应为 \"%s\"\n", tag, f,
			       (const char *)now->strings[f], (const char *)want->strings[f]);
			shown++;
		}
	}
}

/* 把 stderr 接到临时文件上，返回临时文件。 */
static FILE *capture_stderr(int *saved)
{
	FILE *file = tmpfile();

	fflush(stderr);
	*saved = dup(STDERR_FILENO);
	if (*saved >= 0 && file)
		dup2(fileno(file), STDERR_FILENO);
	return file;
}

/* 接回去，返回这段时间里 stderr 写了几行；内容留在 captured 里。 */
static size_t restore_stderr(FILE *file, int saved)
{
	size_t lines = 0, used = 0;
	ssize_t n;
	char buffer[512];

	fflush(stderr);
	if (saved >= 0) {
		dup2(saved, STDERR_FILENO);
		close(saved);
	}
	captured[0] = '\0';
	if (!file)
		return (size_t)-1;
	rewind(file);
	while ((n = fread(buffer, 1, sizeof(buffer), file)) > 0) {
		for (ssize_t i = 0; i < n; ++i)
			lines += buffer[i] == '\n';
		if (used + (size_t)n < sizeof(captured)) {
			memcpy(captured + used, buffer, (size_t)n);
			used += (size_t)n;
			captured[used] = '\0';
		}
	}
	fclose(file);
	return lines;
}

static void test_table(void)
{
	int bad = 0;

	printf("== T: 键位表 ==\n");
	OK(COMBO_COUNT == COUNT(expect_keys), "T1 产品表恰好 11 格");
	for (size_t i = 0; i < COUNT(expect_keys) && i < COMBO_COUNT; ++i) {
		if (combo_keys[i].table != expect_keys[i].table ||
		    combo_keys[i].key != expect_keys[i].key ||
		    strcmp(combo_keys[i].text, expect_keys[i].text)) {
			printf("  第 %zu 格：下标 %u keycode %u 串 \"%s\"\n", i,
			       combo_keys[i].table, combo_keys[i].key, combo_keys[i].text);
			bad++;
		}
	}
	OK(bad == 0, "T2 下标、keycode、串与约定一致");
	OK(KEYMAP_STRING_MAX == FAKE_STRING_MAX, "T3 kb_string 长度与 <linux/kd.h> 一致");
	OK(offsetof(struct kbentry, kb_value) == 2 && sizeof(struct kbentry) == 4,
	   "T4 struct kbentry 的布局没变");
	OK(offsetof(struct kbsentry, kb_string) == 1 &&
	   sizeof(struct kbsentry) == 1 + FAKE_STRING_MAX, "T5 struct kbsentry 的布局没变");
}

static void test_install(void)
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel before;
	unsigned want[COUNT(expect_texts)];
	size_t mark;
	int bad;

	printf("== U: 正常安装 ==\n");
	for (size_t ti = 0; ti < COUNT(want); ++ti)
		want[ti] = FUNC_BASE + (unsigned)ti;
	fake_factory(&c);
	before = c.kernel;
	mark = c.count;
	OK(combo_install(&state, &fake_io, &c) == 1, "U1 返回已安装");
	OK(state.skipped == 0 && state.error == 0, "U2 没有跳过、没有出错");
	OK(layout_bad(&c, want, COUNT(want)) == 0,
	   "U3 11 格各指到函数槽，槽串就是桌面认的那一串；同一种串共用一个槽");
	OK(state.slot_count == COUNT(expect_texts) && state.cell_count == COUNT(expect_keys),
	   "U4 8 个槽、11 格都进了日志");

	/* 出厂的 F0–F24 和其余空槽没动 */
	bad = 0;
	for (unsigned f = 0; f < 256; ++f) {
		if ((f < FUNC_BASE || f >= FUNC_BASE + TEXTS) &&
		    strcmp(slot_text(&c, f), (const char *)before.strings[f]))
			bad++;
	}
	OK(bad == 0, "U5 出厂的 F0–F24 和其余空槽没动");

	/* 除了这 11 格，别的键位项没动 */
	bad = 0;
	for (unsigned t = 0; t < FAKE_TABLES; ++t) {
		for (unsigned k = 0; k < 256; ++k) {
			if (!is_expect_key(t, k) && c.kernel.entries[t][k] != before.entries[t][k])
				bad++;
		}
	}
	OK(bad == 0, "U6 别的键位项没动");
	OK(count_calls(&c, mark, F_SET_ENTRY) == COUNT(expect_keys) &&
	   count_calls(&c, mark, F_SET_STRING) == COUNT(expect_texts),
	   "U7 每格写一次、每个槽写一次");
}

static void test_restore(void)
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel before;
	unsigned stuck_table, stuck_key;
	size_t mark;
	int bad;

	printf("== R: 正常退出 ==\n");
	fake_factory(&c);
	before = c.kernel;
	combo_install(&state, &fake_io, &c);
	mark = c.count;
	OK(combo_restore(&state, 1) == 0, "R1 写回返回 0");

	/* 每格恰好写回一次，写的是保存值 */
	bad = 0;
	for (size_t i = 0; i < COUNT(expect_keys); ++i) {
		unsigned table = expect_keys[i].table, key = expect_keys[i].key;
		unsigned short value = 0;
		size_t times = entry_writes(&c, mark, table, key, &value);

		if (times != 1 || value != before.entries[table][key]) {
			printf("  下标 %u keycode %u：写 %zu 次，值 0x%04x，应写回 0x%04x\n", table,
			       key, times, value, before.entries[table][key]);
			bad++;
		}
	}
	OK(bad == 0, "R2 每格恰好写回一次，写的是保存值");

	/* 每个用到的槽恰好写回一次空串，别的槽没碰 */
	bad = 0;
	for (unsigned f = FUNC_BASE; f < FUNC_BASE + TEXTS; ++f)
		bad += string_writes(&c, mark, f, "") != 1;
	OK(bad == 0 && count_calls(&c, mark, F_SET_STRING) == COUNT(expect_texts),
	   "R3 每个用到的槽恰好写回一次空串，别的槽没碰");
	OK(same_kernel(&c.kernel, &before), "R4 整张键位表、全部槽回到安装前");
	mark = c.count;
	combo_restore(&state, 1);
	OK(c.count == mark, "R5 日志已清空，再写回一次不做任何事");

	/* 写回途中第 3 次失败：其余照常写回，返回 -1 */
	fake_factory(&c);
	before = c.kernel;
	combo_install(&state, &fake_io, &c);
	mark = c.count;
	c.fail_at = (ssize_t)mark + 2;
	OK(combo_restore(&state, 1) == -1, "R6 写回途中失败返回 -1");
	OK(c.count - mark == COUNT(expect_keys) + COUNT(expect_texts), "R7 11 格、8 个槽全都试过");
	/* 写回顺序与安装相反：第 3 次写的是倒数第 3 格 */
	stuck_table = expect_keys[COUNT(expect_keys) - 3].table;
	stuck_key = expect_keys[COUNT(expect_keys) - 3].key;
	bad = 0;
	for (unsigned t = 0; t < FAKE_TABLES; ++t) {
		for (unsigned k = 0; k < 256; ++k)
			bad += c.kernel.entries[t][k] != before.entries[t][k];
	}
	OK(bad == 1 && (c.kernel.entries[stuck_table][stuck_key] & 0xff00) == 0x0100,
	   "R8 只有没写回的那一格还指着函数槽");
	bad = 0;
	for (unsigned f = FUNC_BASE; f < FUNC_BASE + TEXTS; ++f)
		bad += c.kernel.strings[f][0] != 0;
	OK(bad == 0, "R9 槽照样全清");
}

/* 在 seed 过的起点上，把安装过程的每一次访问都失败一遍。 */
static void check_rollback(const char *tag, void (*seed)(struct fake_kernel *))
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel before;
	ssize_t total, at, bad = -1;

	fake_factory(&c);
	seed(&c.kernel);
	printf("   起点：%s\n", tag);
	OK(combo_install(&state, &fake_io, &c) == 1, "F1 不失败时装得上");
	total = (ssize_t)c.count;
	for (at = 0; at < total; ++at) {
		fake_factory(&c);
		seed(&c.kernel);
		before = c.kernel;
		c.fail_at = at;
		if (combo_install(&state, &fake_io, &c) != 0 || !same_kernel(&c.kernel, &before) ||
		    state.cell_count || state.slot_count) {
			bad = at;
			break;
		}
	}
	printf("   一次安装 %zd 次访问，逐个失败 %zd 遍\n", total, bad < 0 ? total : bad);
	OK(bad < 0, "F2 每一次访问失败：已改动的原样回滚，返回未安装");
	if (bad >= 0)
		report_diff(&c.kernel, &before, tag);
}

static void test_failure(void)
{
	printf("== F: 任意一步失败 ==\n");
	check_rollback("出厂状态", seed_none);
	check_rollback("上个代理的残留", seed_residue);
	check_rollback("槽被别人占着", seed_occupied);
}

static void test_self_heal(void)
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel want;
	unsigned slots[COUNT(expect_texts)];

	printf("== S: 自愈 ==\n");
	for (size_t ti = 0; ti < COUNT(slots); ++ti)
		slots[ti] = FUNC_BASE + (unsigned)ti;

	/* 上一个代理被 SIGKILL：旧值全是自己的键位、槽里全是自己的串 */
	fake_factory(&c);
	seed_residue(&c.kernel);
	OK(combo_install(&state, &fake_io, &c) == 1, "S1 残留之上照常装上");
	OK(state.cell_count == COUNT(expect_keys) && state.slot_count == COUNT(expect_texts),
	   "S2 11 格、8 个槽都进了日志");
	OK(layout_bad(&c, slots, COUNT(slots)) == 0, "S3 复用残留的那 8 个槽，没有多占");
	OK(combo_restore(&state, 1) == 0, "S4 写回返回 0");
	/* 整表 = 出厂，只是 Shift+下 写回下标 0 的 0x0118（出厂下标 1 是 0x020b） */
	want = factory_kernel();
	want.entries[1][104] = want.entries[0][104];
	if (!same_kernel(&c.kernel, &want))
		report_diff(&c.kernel, &want, "残留");
	OK(same_kernel(&c.kernel, &want), "S5 每格写回下标 0 的值，残留的串全部清空");
	OK(c.kernel.entries[4][28] == 0x0201 && c.kernel.entries[5][28] == 0x0201 &&
	   c.kernel.entries[4][96] == 0x030e && c.kernel.entries[5][96] == 0x030e,
	   "S6 Ctrl+Enter 四格写回 0x0201 / 0x030e，不是残留的 F200");
	OK(c.kernel.entries[1][104] == 0x0118,
	   "S7 Shift+下 写回下标 0 的 0x0118（出厂下标 1 是 0x020b）");

	/* 旧值是自己范围的键位，但那个槽里已是别人的串：照样写回下标 0 的值，别人的槽不动 */
	fake_factory(&c);
	strcpy((char *)c.kernel.strings[250], "busy");
	c.kernel.entries[1][15] = 0x0100 | 250;
	OK(combo_install(&state, &fake_io, &c) == 1 && combo_restore(&state, 1) == 0,
	   "S8 装上又写回");
	OK(c.kernel.entries[1][15] == 0x0009, "S9 Shift+Tab 写回下标 0 的 0x0009");
	OK(!strcmp(slot_text(&c, 250), "busy"), "S10 别人的槽没动");
	want = factory_kernel();
	strcpy((char *)want.strings[250], "busy");
	OK(same_kernel(&c.kernel, &want), "S11 其余整表回到出厂");

	/* 槽里已是自己的串、没有键位项指着：复用它，退出时写回空串 */
	fake_factory(&c);
	strcpy((char *)c.kernel.strings[205], "\x1b[Z");
	OK(combo_install(&state, &fake_io, &c) == 1 && state.slot_count == COUNT(expect_texts),
	   "S12 装上，仍是 8 个槽");
	OK(layout_bad(&c, slots, COUNT(slots)) == 0, "S13 8 种串仍在 F200–F207，F205 是复用的");
	OK(combo_restore(&state, 1) == 0, "S14 写回返回 0");
	want = factory_kernel();
	OK(same_kernel(&c.kernel, &want), "S15 复用的槽写回空串，整表回到出厂");

	/* 旧值是别的函数键（F200 以外，且和下标 0 的值不同）：只是普通的保存值，
	 * 不能算成自己的键位、换成下标 0 的值写回 */
	fake_factory(&c);
	c.kernel.entries[1][102] = 0x0120;
	strcpy((char *)c.kernel.strings[32], "busy");
	OK(combo_install(&state, &fake_io, &c) == 1 && combo_restore(&state, 1) == 0,
	   "S16 装上又写回");
	OK(c.kernel.entries[1][102] == 0x0120, "S17 别的函数键（F32）原样写回，没换成下标 0 的值");
}

static void test_slots(void)
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel before;
	unsigned want[COUNT(expect_texts)];
	size_t mark;

	printf("== P: 槽不空 ==\n");
	for (size_t ti = 0; ti < COUNT(want); ++ti)
		want[ti] = FUNC_BASE + 1 + (unsigned)ti;

	/* F200 被别人占着：顺延到 F201–F208，F200 不动 */
	fake_factory(&c);
	strcpy((char *)c.kernel.strings[200], "busy");
	before = c.kernel;
	OK(combo_install(&state, &fake_io, &c) == 1 && state.skipped == 0, "P1 装上，没有跳过");
	OK(layout_bad(&c, want, COUNT(want)) == 0, "P2 8 种串顺延到 F201–F208");
	OK(!strcmp(slot_text(&c, 200), "busy"), "P3 别人的 F200 没被改");
	OK(combo_restore(&state, 1) == 0 && same_kernel(&c.kernel, &before), "P4 写回后整表复原");

	/* 中间零散被占：各自跳到下一个空槽 */
	fake_factory(&c);
	strcpy((char *)c.kernel.strings[202], "busy");
	strcpy((char *)c.kernel.strings[203], "busy");
	strcpy((char *)c.kernel.strings[207], "busy");
	before = c.kernel;
	OK(combo_install(&state, &fake_io, &c) == 1 && state.skipped == 0, "P5 装上，没有跳过");
	want[0] = 200;
	want[1] = 201;
	want[2] = 204;
	want[3] = 205;
	want[4] = 206;
	want[5] = 208;
	want[6] = 209;
	want[7] = 210;
	OK(layout_bad(&c, want, COUNT(want)) == 0,
	   "P6 落到 200、201、204、205、206、208、209、210");
	OK(combo_restore(&state, 1) == 0 && same_kernel(&c.kernel, &before), "P7 写回后整表复原");

	/* 只剩 F250–F252 三个空槽：前 3 种串的 6 格装上，其余 5 格跳过、保持原值 */
	fake_factory(&c);
	for (unsigned f = FUNC_BASE; f < 256; ++f) {
		if (f < 250 || f > 252)
			strcpy((char *)c.kernel.strings[f], "busy");
	}
	before = c.kernel;
	OK(combo_install(&state, &fake_io, &c) == 1, "P8 装上");
	OK(state.skipped == (int)COUNT(expect_keys) - 6, "P9 5 格因为没有空闲槽被跳过");
	want[0] = 250;
	want[1] = 251;
	want[2] = 252;
	OK(layout_bad(&c, want, 3) == 0,
	   "P10 前 3 种串（Ctrl+Enter、Shift+左、Shift+右）用 F250–F252");
	OK(untouched_bad(&c, &before, 3) == 0, "P11 跳过的 5 格保持原值");
	OK(combo_restore(&state, 1) == 0 && same_kernel(&c.kernel, &before), "P12 写回后整表复原");

	/* 全部不空：一项都装不上，返回未安装，一个字节都没写 */
	fake_factory(&c);
	for (unsigned f = FUNC_BASE; f < 256; ++f)
		strcpy((char *)c.kernel.strings[f], "busy");
	before = c.kernel;
	mark = c.count;
	OK(combo_install(&state, &fake_io, &c) == 0, "P13 返回未安装");
	OK(state.skipped == (int)COUNT(expect_keys) && state.error == 0,
	   "P14 11 格全部跳过，没有 ioctl 失败");
	OK(same_kernel(&c.kernel, &before) && !count_calls(&c, mark, F_SET_ENTRY) &&
	   !count_calls(&c, mark, F_SET_STRING), "P15 一个字节都没写");
}

static void test_console_layer(void)
{
	struct fake_console c;
	struct combo_keymap state;
	struct fake_kernel before;
	unsigned slots[COUNT(expect_texts)];
	int tty = 7, saved, on;
	size_t lines;
	FILE *capture;

	printf("== X: 真实访问层（ioctl 改名到假控制台）==\n");
	for (size_t ti = 0; ti < COUNT(slots); ++ti)
		slots[ti] = FUNC_BASE + (unsigned)ti;

	/* struct kbentry / kbsentry 的填法；前 5 次请求被信号打断，重试后照样装全 */
	fake_factory(&c);
	before = c.kernel;
	served = &c;
	c.interrupts = 5;
	OK(combo_install(&state, &console_keymap, &tty) == 1, "X1 经真实访问层装上");
	OK(c.interrupts == 0, "X2 被 EINTR 打断的请求都重试过");
	OK(c.unterminated == 0, "X3 交给 KDSKBSENT 的串都带结尾零");
	OK(layout_bad(&c, slots, COUNT(slots)) == 0, "X4 格与槽和假访问层的结果一致");
	OK(combo_restore(&state, 1) == 0 && same_kernel(&c.kernel, &before),
	   "X5 写回保存值，整表复原");

	/* combo_setup 成功时 stderr 不说话 */
	capture = capture_stderr(&saved);
	on = combo_setup(&state, &tty);
	lines = restore_stderr(capture, saved);
	OK(capture && on == 1 && lines == 0, "X6 combo_setup 成功：返回 1，stderr 一行都不写");
	combo_restore(&state, 1);

	/* ioctl 失败：未安装、控制台没动、stderr 恰好一行 */
	fake_factory(&c);
	before = c.kernel;
	c.fail_at = 30;
	capture = capture_stderr(&saved);
	on = combo_setup(&state, &tty);
	lines = restore_stderr(capture, saved);
	OK(capture && on == 0 && same_kernel(&c.kernel, &before),
	   "X7 ioctl 失败：返回 0，控制台没动");
	OK(lines == 1 && !strcmp(captured,
		   "aik-seat-display: keymap: combo keys not installed (Input/output error)\n"),
	   "X8 stderr 恰好一行说明");

	/* 槽全满：未安装，一行说明跳过了几项 */
	fake_factory(&c);
	for (unsigned f = FUNC_BASE; f < 256; ++f)
		strcpy((char *)c.kernel.strings[f], "busy");
	before = c.kernel;
	capture = capture_stderr(&saved);
	on = combo_setup(&state, &tty);
	lines = restore_stderr(capture, saved);
	OK(capture && on == 0 && same_kernel(&c.kernel, &before),
	   "X9 槽全满：返回 0，控制台没动");
	OK(lines == 1 && !strcmp(captured,
		   "aik-seat-display: keymap: 11 of 11 combo keys skipped (function slots full)\n"),
	   "X10 stderr 恰好一行说明");
	served = NULL;
}

/* 桌面启动前把控制台的切换权收回来：文字会话（fbterm）退出后把它留给了已经不存在的
 * 进程，桌面会以「Device or resource busy」拒绝席位，直到重启。 */
static void test_switching(void)
{
	struct fake_console c;
	int tty = 7;

	printf("== V: 接管切换 ==\n");
	memset(&c, 0, sizeof(c));
	served = &c;
	c.vt_mode = VT_PROCESS;
	OK(take_switching(tty) == 0 && c.vt_mode == VT_AUTO && c.vt_writes == 1,
	   "V1 启动前把切换方式写回 VT_AUTO");
	c.interrupts = 3;
	OK(take_switching(tty) == 0 && c.interrupts == 0 && c.vt_writes == 2,
	   "V2 被 EINTR 打断的请求重试到成功");
	c.vt_refuse = 1;
	OK(take_switching(tty) == -1 && c.vt_writes == 2 && errno == EIO,
	   "V3 写不回去：返回 -1，errno 保留，控制台没动");
	served = NULL;
}

int main(void)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	printf("==== test_aik_seat_display: 组合键上报 ====\n");
	test_table();
	test_install();
	test_restore();
	test_failure();
	test_self_heal();
	test_slots();
	test_console_layer();
	test_switching();
	printf("==== test_aik_seat_display: %s (%d ok, %d fail) ====\n",
	       n_fail ? "FAIL" : "PASS", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
