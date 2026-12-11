/* SPDX-License-Identifier: GPL-2.0 */
/*
 * desktop_lang.h - UI language for the native desktop programs (P0).
 *
 * Mechanism: the proven zh-keyed runtime lookup table, same shape as
 * occ's (occ_lang.c). The language tier comes from the shared module
 * ui_lang: OCC_LANG env snapshot > ~/.aikernel/lang.conf >
 * /etc/aikernel/lang.conf > zh (see user/shared/include/ui_lang.h).
 *
 * L_(s) -- in the zh tier it returns s itself (pointer equality: the
 * bytes are identical, existing Chinese assertions are untouched); in
 * the en tier it looks up desktop_lang_tab.h and falls back to the
 * Chinese input on a miss (visible, fixable later). The macro has the
 * same shape as occ's L_ but lives in a different header: the native
 * sources never include occ_lang.h, so there is no clash (grep-checked).
 *
 * Startup: every native program that draws text calls
 * desktop_lang_init() first thing in main() (parsed once and
 * remembered; a later setenv("OCC_LANG", ...) by the program itself
 * does not change this process's tier), and the resolved value is
 * exported back via setenv("OCC_LANG", ...) so children such as
 * `occ --desktop-chat` inherit the same language.
 *
 * Counted text (one English form per number): LN_(zh, n) below. A
 * string whose English changes with a count is written in the table
 * with a third column, the plural form, and asked for through
 * desktop_lang_get_n() with the count; the zh tier returns the Chinese
 * input itself, as L_() does. Strings that read the same for every
 * number ("%zu selected") stay on L_().
 */
#ifndef _DESKTOP_LANG_H
#define _DESKTOP_LANG_H

#include <stddef.h>

/* Text for the current tier: zh tier returns the input; en tier looks
 * the table up and returns the input on a miss. */
const char *desktop_lang_get(const char *zh);

/* UI macro (zh-keyed scheme, same shape as occ's). */
#define L_(s) desktop_lang_get(s)

/*
 * Counted text: LN_(zh, n).
 *
 * The English of a counted sentence has two forms ("Copied 1 item." /
 * "Copied 2 items."); the Chinese has one. The zh tier returns the
 * input itself, pointer-equal, whatever n is. The en tier picks the
 * form the table row of the key carries:
 *
 *   n == 1          en         the singular (the second TSV column)
 *   anything else   en_plural  the plural (the optional third TSV
 *                              column); 0 is plural, as in "0 items"
 *
 * A row without en_plural (every ordinary two-column row) gives en for
 * every n, so LN_(zh, n) and L_(zh) say the same thing there. A key
 * that is not in the table gives the input back. NULL in, NULL out.
 * The tier is the one desktop_lang_init() fixed, as for L_().
 *
 * Use: the count goes twice -- once to choose the form, once to fill
 * the format -- and it is the number the sentence is about:
 *
 *   say(view, 0, LN_("已复制 %zu 项。", count), count);
 *
 * The literal is the key, as with L_(): it has to be in the table
 * (i18n_check_desktop.py, C3). A row carries a third column only when
 * its English really changes with the count; then its second column is
 * the singular. A sentence with two counts of its own ("1 item moved
 * in, 2 remain") cannot be chosen by one n: leave it on L_() and have
 * its wording reviewed rather than guess.
 */
const char *desktop_lang_get_n(const char *zh, long n);

/* Counted-text macro (zh-keyed scheme, the same shape as L_()). */
#define LN_(s, n) desktop_lang_get_n(s, n)

/* Startup resolution (idempotent): one ui_lang resolution + setenv
 * ("OCC_LANG", resolved, 1). Call it early in main(), before any
 * L_() consumer and before spawning children. */
void desktop_lang_init(void);

/* Whether the current tier is English. */
int desktop_lang_is_en(void);

/*
 * Runtime switch (the Settings "Language" row):
 *
 *   UI_LANG_OK (0)            switched: the static tier flipped and
 *                             setenv("OCC_LANG") is updated; the user
 *                             file was written too (err is empty).
 *   UI_LANG_ERR_VALUE         lang is not zh/en; nothing changed.
 *   other negative            the UI language DID switch (tier +
 *                             setenv), but it was NOT remembered: the
 *                             reason code comes from
 *                             ui_lang_set_user() and err carries the
 *                             diagnostic detail. Callers must show it,
 *                             but must not treat this as a failed
 *                             switch. Already-running chat children
 *                             keep the old language until the next
 *                             spawn (accepted, design doc section 2).
 */
int desktop_lang_set(const char *lang, char *err, size_t errlen);

/*
 * Display-point lookup for stored values (canvas default titles kept as
 * zh bytes in sqlite, built-in wallpaper names, factory card labels --
 * keys that have no L_() call site). Same table as
 * desktop_lang_get: zh tier returns the input; en tier looks up the
 * exact key and falls back to the input (user-renamed or AI-generated
 * data misses by construction, which is safe).
 */
const char *desktop_lang_display(const char *stored);

#endif /* _DESKTOP_LANG_H */
