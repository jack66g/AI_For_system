/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_lang.c - OCC 核心语档实现（O-20 A 部，LANG-IME-DESIGN §A；
 *              P0 桌面多语言施工包 C 部改优先级）
 *
 * 生效优先级（与桌面端逐字一致，共享模块 ui_lang 实现）：
 *   进程启动时的 OCC_LANG env（值合法才生效；只在进程启动时读一次
 *   并记住——之后程序自己 setenv 的 OCC_LANG 不被读回来）>
 *   用户文件 ~/.aikernel/lang.conf（UI_LANG_USER_CONF 可覆盖）>
 *   系统文件 /etc/aikernel/lang.conf（UI_LANG_CONF 可覆盖）> zh。
 *
 * en 双语表=occ_lang_tab.h（收编产物；zh=键本身恒等返回，不入表）。
 */
#define _POSIX_C_SOURCE 200809L

#include <stdlib.h>
#include <string.h>

#include "occ_lang.h"
#include "occ_lang_tab.h"
#include "ui_lang.h"

static occ_language legacy_language;

occ_language occ_lang_parse(const char *name)
{
	return name && strcmp(name, "en") == 0 ? OCC_LANGUAGE_EN : OCC_LANGUAGE_ZH;
}

const char *occ_lang_lookup(occ_language language, const char *zh)
{
	if (language != OCC_LANGUAGE_EN || zh == NULL)
		return zh;
	for (size_t i = 0; i < sizeof(L_TAB) / sizeof(L_TAB[0]); i++)
		if (strcmp(L_TAB[i].zh, zh) == 0)
			return L_TAB[i].en;
	return zh;
}

int tui_lang_is_en(void)
{
	return legacy_language == OCC_LANGUAGE_EN;
}

void tui_lang_set_en(int en)
{
	legacy_language = en ? OCC_LANGUAGE_EN : OCC_LANGUAGE_ZH;
}

void tui_lang_init_env(void)
{
	char v[8];

	/* P0：优先级链进共享模块 ui_lang（快照只读一次；幂等）。
	 * 单测需重放 env 时先调 ui_lang_test_reset()（见 test_lang.c）。 */
	ui_lang_init();
	if (ui_lang_resolve(v, sizeof(v)) == 0)
		legacy_language = occ_lang_parse(v);
	else
		legacy_language = OCC_LANGUAGE_ZH;
}

const char *tui_lang_get(const char *zh)
{
	return occ_lang_lookup(legacy_language, zh);
}
