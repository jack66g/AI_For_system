/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_langtab_nl.c - CON-01 G7：en 双语表换行一致性
 *
 * 表里曾有 4 条把换行写成字面反斜杠+n（源码 "\\n"）——en 档的看门狗/
 * IO 错误/非 TTY 三条人话日志行尾吐出 "\n" 两个字符、行不结束，
 * journal 与链日志里与下一行粘连。zh 键是真换行，所以 zh 档看不出来。
 * 断言（整表扫描，不点名条目——以后新增条目同样被挡）：
 *   L1 任何条目的 zh/en 都不含「反斜杠+n」两字符
 *   L2 换行数对齐：每条 zh 与 en 的 '\n' 个数相等
 *   L3 en 档查表：以真换行结尾的键，译文也以真换行结尾且确实命中表
 *      （不是回中文原文）
 * 表头是生成物（gen_lang_tab.py），本测试只读不改。
 */
#define _DEFAULT_SOURCE 1

#include "occ_core/occ_lang.h"
#include "occ_core/occ_lang_tab.h"

#include <stdio.h>
#include <string.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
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

static void check_key(const char *zh, const char *name)
{
	const char *en = occ_lang_lookup(OCC_LANGUAGE_EN, zh);
	size_t n = strlen(en);

	OK(en != zh && strcmp(en, zh) != 0, name);
	OK(n > 0 && en[n - 1] == '\n' && !has_lit_bs_n(en), name);
}

int main(void)
{
	size_t i, bad_bs = 0, bad_nl = 0, lines = 0, nl_keys = 0;

	for (i = 0; i < sizeof(L_TAB) / sizeof(L_TAB[0]); i++) {
		const char *zh = L_TAB[i].zh, *en = L_TAB[i].en;

		if (has_lit_bs_n(zh) || has_lit_bs_n(en)) {
			if (bad_bs == 0)
				printf("  dbg: first literal-backslash-n entry: \"%s\"\n",
				       zh);
			bad_bs++;
		}
		if (count_nl(zh) != count_nl(en)) {
			if (bad_nl == 0)
				printf("  dbg: first newline-mismatch entry: \"%s\"\n",
				       zh);
			bad_nl++;
		}
		if (zh[strlen(zh) - 1] == '\n')
			nl_keys++;
		lines++;
	}
	OK(lines > 100, "L0-table-loaded");
	OK(bad_bs == 0, "L1-no-literal-backslash-n");
	OK(bad_nl == 0, "L2-newline-count-parity");
	OK(nl_keys >= 20, "L2b-saw-multiline-keys");

	/* 点名四条（本次修正面；之后由 L1/L2 整表守） */
	check_key("occ-tui: 输出 IO 错误（fbterm/pty 消亡？）——退出重启\n",
		  "L3-io-error");
	check_key("occ-tui: 输出看门狗 %dms 无消费（fbterm 楔死？）——退出重启\n",
		  "L3-watchdog");
	check_key("occ_tui: 需要真实 TTY（stdout 非 tty），拒绝进入全屏模式；headless 场景请用 occ -p\n",
		  "L3-need-tty");
	check_key("occ: models 层不可读，已跳过（%s）\n", "L3-models-unreadable");

	/* zh 档恒等（字节恒等契约不变） */
	{
		const char *k = "occ-tui: 输出看门狗 %dms 无消费（fbterm 楔死？）——退出重启\n";

		OK(occ_lang_lookup(OCC_LANGUAGE_ZH, k) == k, "L4-zh-identity");
	}

	printf("test_langtab_nl: %d ok, %d fail (entries=%zu newline-keys=%zu)\n",
	       n_ok, n_fail, lines, nl_keys);
	return n_fail ? 1 : 0;
}
