/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_settings_lang.c - the action behind the Settings language row.
 *
 * The row (workspace.c, the 语言 page) flips the interface language at
 * once, tries to remember it in the user's file, and when it cannot, keeps
 * the reason on the row's status line written in the language the desktop
 * just went to. Asserted here:
 *   R0 factory zh; a pick of the running language succeeds and stays quiet
 *   R1 pick English: tier, OCC_LANG and the user file all say en, no notice
 *   R2 flip back with pick 2: the same in zh
 *   R3 the user file unwritable: negative reason code, the tier DID switch,
 *      and the status line carries the reason (en form on the way in)
 *   R4 the same on the way back: the notice speaks Chinese there
 *   R5 the counted sentences of the workbench, in both tiers: the
 *      expressions their call sites format with (workspace.c
 *      settings_memory and header, canvas_ui.c draw_apps) read in the
 *      singular in English for one and in the plural for two; in Chinese
 *      both are the one Chinese sentence
 *
 * Isolation as in test_desktop_lang.c: OCC_LANG cleared, UI_LANG_USER_CONF
 * pointed into a throwaway root, ui_lang_test_reset(), desktop_lang_init();
 * the real ~/.aikernel is never touched.
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "desktop_lang.h"
#include "ui_lang.h"
#include "workspace.h"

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

/* SAYS(want, name, 格串, 参数…): a sentence filled the way its call site
 * fills it, read back whole. */
#define SAYS(want, name, ...) do { \
	char out_[256]; \
	snprintf(out_, sizeof(out_), __VA_ARGS__); \
	OK(!strcmp(out_, (want)), name); \
} while (0)

int main(void)
{
	char root[96], userconf[160], dir[128], cmd[256], v[8];
	struct stat st;

	/* ---- isolation ---- */
	unsetenv("OCC_LANG");
	unsetenv("UI_LANG_CONF");
	snprintf(root, sizeof(root), "/tmp/settings-lang-%ld", (long)getpid());
	snprintf(dir, sizeof(dir), "%s/home/.aikernel", root);
	snprintf(cmd, sizeof(cmd), "mkdir -p %s", dir);
	OK(system(cmd) == 0, "harness-mkdir");
	/* let the module build the directory itself, as S2 of the mechanism
	 * test does */
	rmdir(dir);
	snprintf(userconf, sizeof(userconf), "%s/lang.conf", dir);
	setenv("UI_LANG_USER_CONF", userconf, 1);
	ui_lang_test_reset();
	desktop_lang_init();

	/* ---- R0: factory zh, a pick of the running language is quiet ---- */
	OK(desktop_lang_is_en() == 0, "R0-default-zh");
	OK(workspace_settings_lang_pick(0) == UI_LANG_OK, "R0-pick-zh-ok");
	OK(desktop_lang_is_en() == 0, "R0-still-zh");
	OK(workspace_settings_lang_notice()[0] == '\0', "R0-no-notice");

	/* ---- R1: pick English: tier, env, file; the row stays quiet ---- */
	OK(workspace_settings_lang_pick(1) == UI_LANG_OK, "R1-pick-en-ok");
	OK(desktop_lang_is_en() == 1, "R1-tier-en");
	OK(getenv("OCC_LANG") != NULL && strcmp(getenv("OCC_LANG"), "en") == 0,
	   "R1-occ-lang-en");
	OK(stat(userconf, &st) == 0, "R1-user-conf-exists");
	OK(ui_lang_read_file(userconf, v, sizeof(v)) == 0 && strcmp(v, "en") == 0,
	   "R1-user-conf-en");
	OK(workspace_settings_lang_notice()[0] == '\0', "R1-no-notice");

	/* ---- R2: flip back with pick 2 ---- */
	OK(workspace_settings_lang_pick(2) == UI_LANG_OK, "R2-flip-zh-ok");
	OK(desktop_lang_is_en() == 0, "R2-tier-zh");
	OK(getenv("OCC_LANG") != NULL && strcmp(getenv("OCC_LANG"), "zh") == 0,
	   "R2-occ-lang-zh");
	OK(ui_lang_read_file(userconf, v, sizeof(v)) == 0 && strcmp(v, "zh") == 0,
	   "R2-user-conf-zh");
	OK(workspace_settings_lang_notice()[0] == '\0', "R2-no-notice");

	/* ---- R3: the file cannot be written: switched, negative, honest ---- */
	{
		char ro[128], roconf[160];

		snprintf(ro, sizeof(ro), "%s/ro", root);
		OK(mkdir(ro, 0755) == 0, "R3-ro-mkdir");
		snprintf(roconf, sizeof(roconf), "%s/lang.conf", ro);
		setenv("UI_LANG_USER_CONF", roconf, 1);
		chmod(ro, 0555);
		if (getuid() == 0) {
			printf("SKIP R3/R4 not-remembered (euid=0 writes anywhere)\n");
		} else {
			int rc = workspace_settings_lang_pick(1);
			const char *notice = workspace_settings_lang_notice();

			OK(rc < 0 && rc != UI_LANG_ERR_VALUE, "R3-negative-not-value");
			OK(desktop_lang_is_en() == 1, "R3-tier-switched");
			OK(getenv("OCC_LANG") != NULL &&
			   strcmp(getenv("OCC_LANG"), "en") == 0, "R3-occ-lang-en");
			OK(notice[0] != '\0', "R3-notice-shown");
			OK(strstr(notice, "Permission denied") != NULL,
			   "R3-notice-carries-the-reason");
			OK(strstr(notice, "not remembered") != NULL,
			   "R3-notice-in-the-new-language");
		}

		/* ---- R4: the way back speaks Chinese there ---- */
		if (getuid() != 0) {
			int rc = workspace_settings_lang_pick(2);
			const char *notice = workspace_settings_lang_notice();

			OK(rc < 0 && rc != UI_LANG_ERR_VALUE, "R4-negative-not-value");
			OK(desktop_lang_is_en() == 0, "R4-tier-switched");
			OK(getenv("OCC_LANG") != NULL &&
			   strcmp(getenv("OCC_LANG"), "zh") == 0, "R4-occ-lang-zh");
			OK(strstr(notice, "界面语言已切换") != NULL,
			   "R4-notice-in-the-new-language");
			OK(strstr(notice, "Permission denied") != NULL,
			   "R4-notice-carries-the-reason");
		}
		chmod(ro, 0755);
	}

	/* ---- R5: the counted sentences of the workbench, in both tiers ----
	 * Each is formatted the way its call site formats it: settings_memory
	 * and header of workspace.c, draw_apps of canvas_ui.c. The frames
	 * that draw them belong to the frame tests; what is pinned here is
	 * that one entry reads in the singular in English, two in the plural,
	 * and that in Chinese both counts give the one Chinese sentence. */
	setenv("UI_LANG_USER_CONF", userconf, 1);
	OK(desktop_lang_set("en", NULL, 0) == UI_LANG_OK, "R5-set-en");
	OK(desktop_lang_is_en() == 1, "R5-tier-en");
	SAYS("Current session \"s\" · 1 recent message cached", "R5-memory-en-one",
	     LN_("当前会话「%s」· 近期缓存 %zu 条消息", (long)1), "s", (size_t)1);
	SAYS("Current session \"s\" · 2 recent messages cached", "R5-memory-en-two",
	     LN_("当前会话「%s」· 近期缓存 %zu 条消息", (long)2), "s", (size_t)2);
	SAYS("1 recent session  2 dispatched  3 to review", "R5-header-en-one",
	     LN_("近期 %zu 会话  %zu 派发  %zu 待审", (long)1), (size_t)1, (size_t)2, (size_t)3);
	SAYS("2 recent sessions  2 dispatched  3 to review", "R5-header-en-two",
	     LN_("近期 %zu 会话  %zu 派发  %zu 待审", (long)2), (size_t)2, (size_t)2, (size_t)3);
	SAYS("Recent · 1 item", "R5-history-en-one", LN_("%s · %zu 条", (long)1), L_("最近"), (size_t)1);
	SAYS("Earlier · 2 items", "R5-history-en-two", LN_("%s · %zu 条", (long)2), L_("更早"), (size_t)2);
	SAYS("1 item", "R5-apps-en-one", LN_("%zu 项", (long)1), (size_t)1);
	SAYS("2 items", "R5-apps-en-two", LN_("%zu 项", (long)2), (size_t)2);
	SAYS("0 items", "R5-apps-en-zero", LN_("%zu 项", (long)0), (size_t)0);

	OK(desktop_lang_set("zh", NULL, 0) == UI_LANG_OK, "R5-set-zh");
	OK(desktop_lang_is_en() == 0, "R5-tier-zh");
	SAYS("当前会话「s」· 近期缓存 1 条消息", "R5-memory-zh-one",
	     LN_("当前会话「%s」· 近期缓存 %zu 条消息", (long)1), "s", (size_t)1);
	SAYS("当前会话「s」· 近期缓存 2 条消息", "R5-memory-zh-two",
	     LN_("当前会话「%s」· 近期缓存 %zu 条消息", (long)2), "s", (size_t)2);
	SAYS("近期 1 会话  2 派发  3 待审", "R5-header-zh-one",
	     LN_("近期 %zu 会话  %zu 派发  %zu 待审", (long)1), (size_t)1, (size_t)2, (size_t)3);
	SAYS("最近 · 1 条", "R5-history-zh-one", LN_("%s · %zu 条", (long)1), L_("最近"), (size_t)1);
	SAYS("最近 · 2 条", "R5-history-zh-two", LN_("%s · %zu 条", (long)2), L_("最近"), (size_t)2);
	SAYS("1 项", "R5-apps-zh-one", LN_("%zu 项", (long)1), (size_t)1);
	SAYS("2 项", "R5-apps-zh-two", LN_("%zu 项", (long)2), (size_t)2);

	/* ---- cleanup ---- */
	snprintf(cmd, sizeof(cmd), "rm -rf %s", root);
	{
		int rc = system(cmd);

		if (rc != 0)
			printf("WARN cleanup rc=%d\n", rc);
	}
	/* back to the throwaway file so later uses in this process see a
	 * writable one, as test_desktop_lang does at its end */
	setenv("UI_LANG_USER_CONF", userconf, 1);

	printf("test_settings_lang: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
