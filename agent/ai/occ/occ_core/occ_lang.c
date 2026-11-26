/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_lang.c - OCC 核心语档实现（O-20 A 部，LANG-IME-DESIGN §A）
 *
 * OCC_LANG=en|zh（缺省 zh，非法回 zh）+/lang 运行时切换（内存态——
 * 持久化走 env/出厂配置位）。en 双语表=occ_lang_tab.h（收编产物，
 * 由表生成器从收编 JSON 生成；zh=键本身恒等返回，不入表）。
 */
#include <stdlib.h>
#include <string.h>

#include "occ_lang.h"
#include "occ_lang_tab.h"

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
	legacy_language = occ_lang_parse(getenv("OCC_LANG"));
}

const char *tui_lang_get(const char *zh)
{
	return occ_lang_lookup(legacy_language, zh);
}
