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
 */
#ifndef _DESKTOP_LANG_H
#define _DESKTOP_LANG_H

#include <stddef.h>

/* Text for the current tier: zh tier returns the input; en tier looks
 * the table up and returns the input on a miss. */
const char *desktop_lang_get(const char *zh);

/* UI macro (zh-keyed scheme, same shape as occ's). */
#define L_(s) desktop_lang_get(s)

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
