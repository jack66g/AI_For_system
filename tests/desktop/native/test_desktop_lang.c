/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_desktop_lang.c - 桌面语言机制纪律测试（P0 B 部；对齐
 * tests/console/tui/test_langtab_nl.c 的整表纪律 + P0 新面）
 *
 * 断言（整表扫描，不点名条目——以后新增条目自动被挡）：
 *   Z1 zh 档恒等：desktop_lang_get(key) == key（指针相等）
 *   E1 en 档全命中：返回值就是表里的 en（指针相等）且 != zh
 *   L1 任何表条目的 zh/en 都不含「反斜杠+n」两字符
 *   L2 换行数对齐：每条 zh 与 en 的 '\n' 个数相等
 *   F1 printf 说明符序列（类型+顺序）zh/en 一致
 *   P1 显示点：zh 档 display 恒等；en 档 display 命中表、
 *      未登记存储值原样回落
 *   S  开关面：init 快照（init 后 setenv 不影响档位）；init 把生效值
 *      setenv 回 OCC_LANG（子进程继承）；desktop_lang_set 非法值 -1、
 *      合法值 0 + 写用户文件（UI_LANG_USER_CONF 指临时文件）+
 *      持久化失败仍返回 0 但 err 说明
 *   N  计数文案（LN_ / desktop_lang_get_n；英文单复数）：
 *      N0 带复数列的行过同一套 L1/L2/F1 纪律，单复数两列不得相同
 *      NZ zh 档：LN_ 对任何 n 都原样返回入参（指针相等，入参是表外
 *         的一份拷贝——返回的是传进去的那个指针本身）
 *      NE en 档：n == 1 给 en（单数），0/2/负数/极值都给 en_plural
 *         （复数）；没有复数列的行任何 n 都给 en，与 L_ 同一个结果；
 *         查不到的键回落入参、NULL 进 NULL 出
 *      E2 调用点用到的那 18 个键，n=1 与 n≠1 的整句（照调用点的填法）
 *
 * 隔离：UI_LANG_USER_CONF 指到 /tmp/desktop-lang-<pid>/；OCC_LANG
 * 显式清空；不动真实 ~/.aikernel。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "desktop_lang.h"
#include "desktop_lang_tab.h"
#include "ui_lang.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define N_KEYS (sizeof(L_TAB) / sizeof(L_TAB[0]))

/* 一句填好的话是否就是 `want`；不是时把两句都打出来。 */
static int says(const char *out, const char *want)
{
	if (!strcmp(out, want))
		return 1;
	printf("  dbg sentence: got \"%s\", want \"%s\"\n", out, want);
	return 0;
}

/* SAYS(want, name, 格串, 参数…)：格式串照调用点的写法向 LN_ 要来。 */
#define SAYS(want, name, ...) do { \
	char out_[512]; \
	snprintf(out_, sizeof(out_), __VA_ARGS__); \
	OK(says(out_, (want)), name); \
} while (0)

static int has_lit_bs_n(const char *s)
{
	size_t i, n = strlen(s);

	for (i = 0; i + 1 < n; i++)
		if (s[i] == '\\' && s[i + 1] == 'n')
			return 1;
	return 0;
}

static int count_nl(const char *s)
{
	int c = 0;

	while ((s = strchr(s, '\n')) != NULL) {
		c++;
		s++;
	}
	return c;
}

/* F1：逐条比较 % 说明符序列（类型归一+顺序）。
 * 归一：i/u→d，eEfFgGaA→f，xXo→x，%% 与结尾孤悬 % 忽略。
 * 正文里的字面 %（如「70% 为青色」/「70% is teal」——% 后紧跟空格或
 * 非 ASCII）不按转换解析；真实表条目的说明符从不带空格旗标。 */
static void spec_seq(const char *s, char *out, size_t cap)
{
	size_t n = 0;

	while (*s && n + 1 < cap) {
		const char *q;
		char c;

		if (*s != '%') {
			s++;
			continue;
		}
		s++;
		if (!*s)
			break;	/* 孤悬 %（如「画布 %」后接 PRId64 的键） */
		if (*s == ' ' || (unsigned char)*s >= 0x80)
			continue;	/* 正文 %，不是转换 */
		q = s;
		while (*q == '-' || *q == '+' || *q == '#' || *q == '0')
			q++;
		while (*q >= '0' && *q <= '9')
			q++;
		if (*q == '.')
			q++;
		while (*q >= '0' && *q <= '9')
			q++;
		if (q[0] == 'h' && q[1] == 'h')
			q += 2;
		else if (q[0] == 'l' && q[1] == 'l')
			q += 2;
		else if (*q == 'h' || *q == 'l' || *q == 'L' || *q == 'z' ||
			 *q == 'j' || *q == 't')
			q++;
		c = *q;
		if (!strchr("diouxXeEfFgGaAcspn", c) || c == '\0') {
			/* 不是合法转换（正文 %）——整段按字面处理 */
			continue;
		}
		if (c != '%') {
			switch (c) {
			case 'i': case 'u':
				c = 'd';
				break;
			case 'e': case 'E': case 'f': case 'F':
			case 'g': case 'G': case 'a': case 'A':
				c = 'f';
				break;
			case 'x': case 'X': case 'o':
				c = 'x';
				break;
			}
			out[n++] = c;
		}
		s = q + 1;
	}
	out[n] = '\0';
}

int main(void)
{
	char root[96], userconf[160], dir[128], err[512], cmd[256];
	char zseq[128], eseq[128], v[8];
	size_t i, bad_bs = 0, bad_nl = 0, bad_spec = 0;
	struct stat st;

	/* ---- 隔离环境 ---- */
	unsetenv("OCC_LANG");
	unsetenv("UI_LANG_CONF");
	snprintf(root, sizeof(root), "/tmp/desktop-lang-%ld", (long)getpid());
	snprintf(dir, sizeof(dir), "%s/home/.aikernel", root);
	snprintf(cmd, sizeof(cmd), "mkdir -p %s", dir);
	OK(system(cmd) == 0, "harness-mkdir");
	/* 撤掉 harness 建的目录：S2 验证模块自己建目录（位沿用户 umask，只钉属主 rwx） */
	rmdir(dir);
	snprintf(userconf, sizeof(userconf), "%s/lang.conf", dir);
	setenv("UI_LANG_USER_CONF", userconf, 1);
	ui_lang_test_reset();

	/* ---- S0：缺省 zh + init 把生效值 setenv 回 OCC_LANG ---- */
	desktop_lang_init();
	OK(desktop_lang_is_en() == 0, "S0-default-zh");
	OK(getenv("OCC_LANG") != NULL && strcmp(getenv("OCC_LANG"), "zh") == 0,
	   "S0-setenv-occ-lang-zh");
	/* init 后程序自己 setenv 的 OCC_LANG 不改变档位（快照语义） */
	setenv("OCC_LANG", "en", 1);
	OK(desktop_lang_is_en() == 0, "S0-snapshot-ignores-late-setenv");
	unsetenv("OCC_LANG");

	/* ---- Z1：zh 档整表恒等（指针相等） ---- */
	for (i = 0; i < N_KEYS; i++) {
		if (desktop_lang_get(L_TAB[i].zh) != L_TAB[i].zh) {
			OK(0, "Z1-zh-identity");
			printf("  dbg first non-identity key: %s\n",
			       L_TAB[i].zh);
			break;
		}
	}
	OK(i == N_KEYS, "Z1-zh-identity-all");
	OK(desktop_lang_get(NULL) == NULL, "Z1-null-safe");
	OK(desktop_lang_get("表里没有的中文") ==
	   (const char *)"表里没有的中文", "Z1-missing-key-identity");

	/* ---- NZ：zh 档下 LN_ 对任何 n 都原样返回入参（指针相等） ----
	 * 入参用表外的一份拷贝：返回值必须就是传进去的那个指针，而不是
	 * 恰好同内容的另一个地址。整表 × n = 0/1/2/负数。 */
	{
		static const long ns[] = { 0, 1, 2, -1, LONG_MAX };
		char copy[1024];
		size_t bad = 0;

		for (i = 0; i < N_KEYS; i++) {
			size_t length = strlen(L_TAB[i].zh);

			if (length >= sizeof(copy)) {
				OK(0, "NZ-copy-fits");
				continue;
			}
			memcpy(copy, L_TAB[i].zh, length + 1);
			for (size_t k = 0; k < sizeof(ns) / sizeof(ns[0]); ++k)
				if (desktop_lang_get_n(copy, ns[k]) != copy)
					bad++;
		}
		OK(bad == 0, "NZ-zh-identity-all-counts");
		OK(desktop_lang_get_n("表里没有的中文", 1) ==
		   (const char *)"表里没有的中文", "NZ-missing-key-identity");
		OK(desktop_lang_get_n(NULL, 1) == NULL, "NZ-null-safe");
		/* 填好的整句：中文只有一种形态，与 n 无关。 */
		SAYS("已复制 1 项。", "Z2-copied-zh-1", LN_("已复制 %zu 项。", 1), (size_t)1);
		SAYS("已复制 2 项。", "Z2-copied-zh-2", LN_("已复制 %zu 项。", 2), (size_t)2);
		SAYS("已剪切 1 项，粘贴时会把它们移动过去。", "Z2-cut-zh-1",
		     LN_("已剪切 %zu 项，粘贴时会把它们移动过去。", 1), (size_t)1);
		SAYS("1 个项目", "Z2-items-zh-1", LN_("%zu 个项目", 1), (size_t)1);
		SAYS("回收站里的 2 个项目将被彻底删除，之后无法恢复。", "Z2-empty-zh-2",
		     LN_("回收站里的 %zu 个项目将被彻底删除，之后无法恢复。", 2), (size_t)2);
		SAYS("剪贴板：复制 1 项", "Z2-clipboard-zh-1",
		     LN_("剪贴板：%s %zu 项", 1), L_("复制"), (size_t)1);
	}

	/* ---- 整表纪律 L1/L2/F1 ---- */
	for (i = 0; i < N_KEYS; i++) {
		const char *zh = L_TAB[i].zh, *en = L_TAB[i].en;

		if (has_lit_bs_n(zh) || has_lit_bs_n(en))
			bad_bs++;
		if (count_nl(zh) != count_nl(en))
			bad_nl++;
		spec_seq(zh, zseq, sizeof(zseq));
		spec_seq(en, eseq, sizeof(eseq));
		if (strcmp(zseq, eseq) != 0) {
			bad_spec++;
			if (bad_spec <= 5)
				printf("  dbg spec mismatch: \"%s\" zh[%s] "
				       "en[%s]\n", zh, zseq, eseq);
		}
		if (strlen(en) == 0)
			OK(0, "L0-empty-en");
	}
	OK(bad_bs == 0, "L1-no-literal-backslash-n");
	OK(bad_nl == 0, "L2-newline-count-parity");
	OK(bad_spec == 0, "F1-printf-spec-parity");
	OK(N_KEYS > 500, "L0-table-loaded");

	/* ---- N0：带复数列的行过同一套 L1/L2/F1 纪律；两列都非空且不相同
	 * （整表扫描，不点名条目） ---- */
	{
		size_t plural_rows = 0, bad = 0;
		char pseq[128];

		for (i = 0; i < N_KEYS; i++) {
			const char *plural = L_TAB[i].en_plural;

			if (!plural)
				continue;
			plural_rows++;
			spec_seq(L_TAB[i].zh, zseq, sizeof(zseq));
			spec_seq(plural, pseq, sizeof(pseq));
			if (!*plural || has_lit_bs_n(plural) ||
			    count_nl(plural) != count_nl(L_TAB[i].zh) ||
			    strcmp(zseq, pseq) != 0 || !strcmp(plural, L_TAB[i].en)) {
				bad++;
				if (bad <= 5)
					printf("  dbg bad plural column: \"%s\" / \"%s\"\n",
					       L_TAB[i].en, plural);
			}
		}
		OK(plural_rows > 0, "N0-plural-rows-present");
		OK(bad == 0, "N0-plural-column-discipline");
	}

	/* ---- B0：表按 zh 的 UTF-8 字节序严格递增（二分查找前提；
	 * strcmp 按 unsigned char 比较字节，序即 UTF-8 字节序。今后
	 * 任何人改表、改生成器排序都会在这里被挡） ---- */
	for (i = 0; i + 1 < N_KEYS; i++) {
		if (strcmp(L_TAB[i].zh, L_TAB[i + 1].zh) >= 0) {
			OK(0, "B0-sorted-strict");
			printf("  dbg first out-of-order pair: %s >= %s\n",
			       L_TAB[i].zh, L_TAB[i + 1].zh);
			break;
		}
	}
	OK(i + 1 >= N_KEYS, "B0-sorted-strict-all");

	/* ---- S1：desktop_lang_set 非法值 → UI_LANG_ERR_VALUE，档位不变 ---- */
	OK(desktop_lang_set("fr", err, sizeof(err)) == UI_LANG_ERR_VALUE,
	   "S1-invalid-lang");
	OK(err[0] == '\0', "S1-invalid-err-empty");
	OK(desktop_lang_set("", err, sizeof(err)) == UI_LANG_ERR_VALUE,
	   "S1-invalid-empty");
	OK(desktop_lang_is_en() == 0, "S1-mode-unchanged");

	/* ---- S2：set en → 档位翻 + setenv + 写用户文件 ---- */
	OK(desktop_lang_set("en", err, sizeof(err)) == 0, "S2-set-en");
	OK(err[0] == '\0', "S2-persist-ok-no-err");
	OK(desktop_lang_is_en() == 1, "S2-mode-en");
	OK(getenv("OCC_LANG") != NULL && strcmp(getenv("OCC_LANG"), "en") == 0,
	   "S2-setenv-occ-lang-en");
	OK(stat(userconf, &st) == 0 && (st.st_mode & 0777) == 0644,
	   "S2-user-conf-mode-0644");
	OK(ui_lang_read_file(userconf, v, sizeof(v)) == 0 &&
	   strcmp(v, "en") == 0, "S2-user-conf-content");
	/* 目录位沿用户 umask（合理）：任何 umask 下属主 rwx 恒成立 */
	OK(stat(dir, &st) == 0 && (st.st_mode & 0700) == 0700,
	   "S2-aikernel-dir-owner-rwx");

	/* ---- E1：en 档整表全命中（二分路径逐键断言：返回值必须等于表内
	 * 那一行的 en）。比内容，不比指针：本测试和 desktop_lang.c 各包含
	 * 一份表头，两份字面量只在普通构建下被链接器并成一个地址，消毒器
	 * 构建下不是，指针相等在那里恒假。表外键回落入参，见下。 ---- */
	for (i = 0; i < N_KEYS; i++) {
		const char *got = desktop_lang_get(L_TAB[i].zh);

		if (got == L_TAB[i].zh || strcmp(got, L_TAB[i].en) != 0) {
			OK(0, "E1-en-hit");
			printf("  dbg first miss: \"%s\" -> \"%s\"\n",
			       L_TAB[i].zh, got ? got : "(null)");
			break;
		}
	}
	OK(i == N_KEYS, "E1-en-hit-all");
	OK(strcmp(desktop_lang_get("表里没有的中文"), "表里没有的中文") == 0,
	   "E1-missing-key-falls-back-zh");
	OK(desktop_lang_get(NULL) == NULL, "E1-null-safe");

	/* ---- NE：en 档整表按 n 选形（比内容不比指针，同 E1）：
	 * 带复数列的行 n == 1 给 en、其余给 en_plural；没有复数列的行任何 n
	 * 都给 en（LN_ 与 L_ 同一个结果）。 ---- */
	{
		static const long ns[] = { 0, 2, -1, LONG_MIN, LONG_MAX };
		size_t bad = 0, plural_rows = 0, plain_rows = 0;

		for (i = 0; i < N_KEYS; i++) {
			const char *got = desktop_lang_get_n(L_TAB[i].zh, 1);

			if (strcmp(got, L_TAB[i].en) != 0 || got == L_TAB[i].zh)
				bad++;
			for (size_t k = 0; k < sizeof(ns) / sizeof(ns[0]); ++k) {
				const char *want = L_TAB[i].en_plural ? L_TAB[i].en_plural : L_TAB[i].en;

				if (strcmp(desktop_lang_get_n(L_TAB[i].zh, ns[k]), want) != 0)
					bad++;
			}
			if (L_TAB[i].en_plural)
				plural_rows++;
			else
				plain_rows++;
		}
		OK(bad == 0, "NE-en-form-by-count-all");
		OK(plural_rows > 0 && plain_rows > 0, "NE-both-kinds-of-row-present");
		/* 没有复数列的行：LN_ 与 L_ 给出同一个字符串（指针相等） */
		{
			int found = 0;

			for (i = 0; i < N_KEYS && !found; i++)
				if (!L_TAB[i].en_plural) {
					found = 1;
					OK(desktop_lang_get_n(L_TAB[i].zh, 0) == desktop_lang_get(L_TAB[i].zh) &&
					   desktop_lang_get_n(L_TAB[i].zh, 1) == desktop_lang_get(L_TAB[i].zh) &&
					   desktop_lang_get_n(L_TAB[i].zh, 2) == desktop_lang_get(L_TAB[i].zh),
					   "NE-plain-row-same-as-L");
				}
		}
		OK(strcmp(desktop_lang_get_n("表里没有的中文", 1), "表里没有的中文") == 0,
		   "NE-missing-key-falls-back-zh");
		OK(desktop_lang_get_n(NULL, 1) == NULL, "NE-null-safe");

		/* ---- E2：调用点用到的 18 个键，照调用点的填法成句：
		 * n = 1 单数，n ≠ 1 复数（0 也是复数）。 ---- */
		SAYS("Copied 1 item.", "E2-copied-1", LN_("已复制 %zu 项。", 1), (size_t)1);
		SAYS("Copied 2 items.", "E2-copied-2", LN_("已复制 %zu 项。", 2), (size_t)2);
		SAYS("Copied 0 items.", "E2-copied-0", LN_("已复制 %zu 项。", 0), (size_t)0);
		SAYS("Cut 1 item; pasting moves it.", "E2-cut-1",
		     LN_("已剪切 %zu 项，粘贴时会把它们移动过去。", 1), (size_t)1);
		SAYS("Cut 2 items; pasting moves them.", "E2-cut-2",
		     LN_("已剪切 %zu 项，粘贴时会把它们移动过去。", 2), (size_t)2);
		SAYS("1 item", "E2-items-1", LN_("%zu 项", 1), (size_t)1);
		SAYS("2 items", "E2-items-2", LN_("%zu 项", 2), (size_t)2);
		SAYS("0 items", "E2-items-0", LN_("%zu 项", 0), (size_t)0);
		SAYS("1 item", "E2-projects-1", LN_("%zu 个项目", 1), (size_t)1);
		SAYS("2 items", "E2-projects-2", LN_("%zu 个项目", 2), (size_t)2);
		SAYS("1 match", "E2-match-1", LN_("匹配 %zu 项", 1), (size_t)1);
		SAYS("2 matches", "E2-match-2", LN_("匹配 %zu 项", 2), (size_t)2);
		SAYS("0 matches", "E2-match-0", LN_("匹配 %zu 项", 0), (size_t)0);
		SAYS("Clipboard: Copy 1 item", "E2-clipboard-1",
		     LN_("剪贴板：%s %zu 项", 1), L_("复制"), (size_t)1);
		SAYS("Clipboard: Cut 2 items", "E2-clipboard-2",
		     LN_("剪贴板：%s %zu 项", 2), L_("剪切"), (size_t)2);
		SAYS("1 task update · open notifications", "E2-notices-1",
		     LN_("%d 条任务更新 · 打开通知", 1), 1);
		SAYS("3 task updates · open notifications", "E2-notices-3",
		     LN_("%d 条任务更新 · 打开通知", 3), 3);
		SAYS("Recent · 1 item", "E2-history-1", LN_("%s · %zu 条", 1), L_("最近"), (size_t)1);
		SAYS("Earlier · 2 items", "E2-history-2", LN_("%s · %zu 条", 2), L_("更早"), (size_t)2);
		SAYS("1 item in Trash will be deleted forever; this cannot be undone.", "E2-empty-1",
		     LN_("回收站里的 %zu 个项目将被彻底删除，之后无法恢复。", 1), (size_t)1);
		SAYS("All 2 items in Trash will be deleted forever; this cannot be undone.", "E2-empty-2",
		     LN_("回收站里的 %zu 个项目将被彻底删除，之后无法恢复。", 2), (size_t)2);
		SAYS("Deleted 1 item forever.", "E2-deleted-1", LN_("已彻底删除 %zu 项。", 1), (size_t)1);
		SAYS("Deleted 2 items forever.", "E2-deleted-2", LN_("已彻底删除 %zu 项。", 2), (size_t)2);
		SAYS("Moved 1 item to Trash.", "E2-to-trash-1", LN_("已把 %zu 项移到回收站。", 1), (size_t)1);
		SAYS("Moved 2 items to Trash.", "E2-to-trash-2", LN_("已把 %zu 项移到回收站。", 2), (size_t)2);
		SAYS("Restored 1 item to its original place.", "E2-restored-1",
		     LN_("已把 %zu 项还原到原来的位置。", 1), (size_t)1);
		SAYS("Restored 2 items to their original place.", "E2-restored-2",
		     LN_("已把 %zu 项还原到原来的位置。", 2), (size_t)2);
		SAYS("1 item was not moved; the first failure was at \"a\": why.", "E2-not-moved-1",
		     LN_("有 %zu 项没有移动，第一条失败在「%s」：%s。", 1), (size_t)1, "a", "why");
		SAYS("2 items were not moved; the first failure was at \"a\": why.", "E2-not-moved-2",
		     LN_("有 %zu 项没有移动，第一条失败在「%s」：%s。", 2), (size_t)2, "a", "why");
		SAYS("Moved 1 item: why", "E2-moved-reason-1", LN_("%s %zu 项：%s", 1), L_("已移动"), (size_t)1, "why");
		SAYS("Pasted 2 items: why", "E2-pasted-reason-2", LN_("%s %zu 项：%s", 2), L_("已粘贴"), (size_t)2, "why");
		SAYS(", 1 item of the same name was skipped", "E2-skipped-1",
		     LN_("，同名的项目跳过了 %zu 项", 1), (size_t)1);
		SAYS(", 2 items of the same name were skipped", "E2-skipped-2",
		     LN_("，同名的项目跳过了 %zu 项", 2), (size_t)2);
		SAYS("Pasted 1 item.", "E2-pasted-1", LN_("%s %zu 项%s。", 1), L_("已粘贴"), (size_t)1, "");
		SAYS("Moved 2 items.", "E2-moved-2", LN_("%s %zu 项%s。", 2), L_("已移动"), (size_t)2, "");
		SAYS("Pasted 1 item, 1 item of the same name was skipped.", "E2-pasted-skipped-1",
		     LN_("%s %zu 项%s。", 1), L_("已粘贴"), (size_t)1, ", 1 item of the same name was skipped");
		SAYS("Current session \"s\" · 1 recent message cached", "E2-memory-1",
		     LN_("当前会话「%s」· 近期缓存 %zu 条消息", 1), "s", (size_t)1);
		SAYS("Current session \"s\" · 2 recent messages cached", "E2-memory-2",
		     LN_("当前会话「%s」· 近期缓存 %zu 条消息", 2), "s", (size_t)2);
		SAYS("1 recent session  2 dispatched  3 to review", "E2-header-1",
		     LN_("近期 %zu 会话  %zu 派发  %zu 待审", 1), (size_t)1, (size_t)2, (size_t)3);
		SAYS("2 recent sessions  2 dispatched  3 to review", "E2-header-2",
		     LN_("近期 %zu 会话  %zu 派发  %zu 待审", 2), (size_t)2, (size_t)2, (size_t)3);
	}

	/* ---- P1：显示点 ---- */
	OK(strcmp(desktop_lang_display("超级画布"), "Super Canvas") == 0,
	   "P1-display-title-en");
	OK(strcmp(desktop_lang_display("峡湾晨光"), "Fjord Dawn") == 0,
	   "P1-display-wallpaper-en");
	OK(strcmp(desktop_lang_display("用户自己改的标题"), "用户自己改的标题")
	   == 0, "P1-display-miss-identity");
	OK(desktop_lang_display(NULL) == NULL, "P1-display-null-safe");

	/* ---- S3：set zh 回中文档 + 持久化 zh ---- */
	OK(desktop_lang_set("zh", err, sizeof(err)) == 0, "S3-set-zh");
	OK(desktop_lang_is_en() == 0, "S3-mode-zh");
	OK(desktop_lang_get(L_TAB[0].zh) == L_TAB[0].zh, "S3-identity-back");
	OK(strcmp(getenv("OCC_LANG"), "zh") == 0, "S3-setenv-zh");
	OK(ui_lang_read_file(userconf, v, sizeof(v)) == 0 &&
	   strcmp(v, "zh") == 0, "S3-user-conf-zh");

	/* ---- P2：zh 档显示点恒等 ---- */
	OK(desktop_lang_display("超级画布") == (const char *)"超级画布",
	   "P2-display-zh-identity");
	OK(desktop_lang_display("峡湾晨光") == (const char *)"峡湾晨光",
	   "P2-display-wallpaper-zh-identity");

	/* ---- S4：持久化失败 → 仍返回 0，err 说明（非 root 才可构造） ---- */
	{
		char ro[128], roconf[160];

		snprintf(ro, sizeof(ro), "%s/ro", root);
		mkdir(ro, 0755);
		snprintf(roconf, sizeof(roconf), "%s/lang.conf", ro);
		setenv("UI_LANG_USER_CONF", roconf, 1);
		chmod(ro, 0555);
		if (getuid() == 0) {
			printf("SKIP S4-persist-eacces (euid=0 内核放行)\n");
		} else {
			err[0] = '\0';
			/* R2 契约：持久化失败 = 负原因码，但界面档位已切换 */
			OK(desktop_lang_set("en", err, sizeof(err)) ==
			   UI_LANG_ERR_WRITE, "S4-returns-err-write");
			OK(desktop_lang_is_en() == 1, "S4-mode-switched");
			OK(getenv("OCC_LANG") != NULL &&
			   strcmp(getenv("OCC_LANG"), "en") == 0,
			   "S4-occ-lang-switched");
			OK(strstr(err, "Permission denied") != NULL &&
			   strstr(err, ".tmp.") != NULL,
			   "S4-err-is-neutral-diagnostic");
		}
		chmod(ro, 0755);
	}

	/* ---- 清场 ---- */
	snprintf(cmd, sizeof(cmd), "rm -rf %s", root);
	{
		int rc = system(cmd);

		if (rc != 0)
			printf("WARN cleanup rc=%d\n", rc);
	}

	/* 回到缺省 zh 档收尾（防止环境变量影响同进程后续使用者的观察） */
	setenv("UI_LANG_USER_CONF", userconf, 1);

	printf("test_desktop_lang: %d ok, %d fail (entries=%zu)\n",
	       n_ok, n_fail, N_KEYS);
	return n_fail ? 1 : 0;
}
