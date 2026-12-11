/* SPDX-License-Identifier: GPL-2.0 */
/*
 * desktop_lang.c - UI language for the native desktop programs (P0).
 *
 * See desktop_lang.h. Tier resolution and persistence live in the
 * shared module ui_lang (one setting drives both ends); this file adds
 * the static tier, the zh->en lookup over the generated table
 * (desktop_lang_tab.h), child inheritance (setenv OCC_LANG) and the
 * Settings-row switch.
 *
 * Lookup: the generator sorts the table by the UTF-8 bytes of zh, and
 * strcmp orders bytes as unsigned char, so the table is binary-
 * searchable. Every frame draws hundreds of strings in the en tier;
 * a linear scan would cost tens of thousands of strcmp calls per
 * frame, hence bsearch-by-hand over the sorted range below.
 *
 * Counted text (LN_): a row may carry a third string, en_plural, the
 * form the English takes for every count but one; desktop_lang_get_n
 * chooses between it and en. See desktop_lang.h.
 */
#define _POSIX_C_SOURCE 200809L

#include "desktop_lang.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui_lang.h"
#include "desktop_lang_tab.h"

static int g_en;		/* static tier (fixed by init; set flips it) */
static int g_inited;

const char *desktop_lang_get(const char *zh)
{
	size_t lo, hi;

	if (!zh)
		return NULL;
	if (!g_en)
		return zh;
	lo = 0;
	hi = sizeof(L_TAB) / sizeof(L_TAB[0]);
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		int cmp = strcmp(L_TAB[mid].zh, zh);

		if (cmp == 0)
			return L_TAB[mid].en;
		if (cmp < 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	return zh;		/* miss: honest zh fallback (visible) */
}

/*
 * The counted form of a key (LN_): the zh tier returns the input; the
 * en tier takes the singular (en) for exactly one, the plural
 * (en_plural) for every other count, and en again when the row has no
 * plural. The lookup is a second copy of the one above on purpose:
 * desktop_lang_get is on the path of every string of every frame and
 * stays as it was.
 */
const char *desktop_lang_get_n(const char *zh, long n)
{
	size_t lo, hi;

	if (!zh)
		return NULL;
	if (!g_en)
		return zh;
	lo = 0;
	hi = sizeof(L_TAB) / sizeof(L_TAB[0]);
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		int cmp = strcmp(L_TAB[mid].zh, zh);

		if (cmp == 0) {
			if (n == 1 || !L_TAB[mid].en_plural)
				return L_TAB[mid].en;
			return L_TAB[mid].en_plural;
		}
		if (cmp < 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	return zh;		/* miss: honest zh fallback (visible) */
}

void desktop_lang_init(void)
{
	char v[8];

	if (g_inited)
		return;
	ui_lang_init();
	if (ui_lang_resolve(v, sizeof(v)) == 0) {
		g_en = strcmp(v, UI_LANG_EN) == 0;
		/* children (occ --desktop-chat etc.) inherit the language */
		(void)setenv("OCC_LANG", v, 1);
	}
	g_inited = 1;
}

int desktop_lang_is_en(void)
{
	desktop_lang_init();
	return g_en;
}

int desktop_lang_set(const char *lang, char *err, size_t errlen)
{
	char persist_err[512];
	const char *norm = ui_lang_normalize(lang);
	int rc;

	if (err && errlen)
		err[0] = '\0';
	if (!norm)
		return UI_LANG_ERR_VALUE;
	desktop_lang_init();
	g_en = strcmp(norm, UI_LANG_EN) == 0;
	(void)setenv("OCC_LANG", norm, 1);
	/* The tier has switched; a persist failure never rolls the UI tier
	 * back -- the caller gets the reason code and the diagnostic. */
	rc = ui_lang_set_user(norm, persist_err, sizeof(persist_err));
	if (rc != UI_LANG_OK && err && errlen)
		snprintf(err, errlen, "%s", persist_err);
	return rc;
}

const char *desktop_lang_display(const char *stored)
{
	return desktop_lang_get(stored);
}
