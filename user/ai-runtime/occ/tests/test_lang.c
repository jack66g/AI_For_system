/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_lang.c - O-20 A 部：语档基建单测（P0 C 部扩：优先级链+持久化）
 *
 * 红线断言=zh 档指针恒等（L_ 返回入参本尊——差分/既有断言零扰动的
 * 机制保证）；en 档查表命中/缺键诚实回 zh。
 *
 * P0 起 tui_lang_init_env() 走共享模块 ui_lang 的优先级链：
 *   OCC_LANG env（只读一次快照）> ~/.aikernel/lang.conf（UI_LANG_USER_CONF
 *   可覆盖）> /etc/aikernel/lang.conf（UI_LANG_CONF 可覆盖）> zh。
 * 「只在进程启动时读一次」：init 幂等，之后程序自己 setenv 的 OCC_LANG
 * 不影响档位——单测要重放 env/文件必须先 ui_lang_test_reset()（等效
 * 重启进程；生产代码不得调用）。
 *
 * 隔离：OCC_LANG 清空 + 两个文件路径指到 /tmp/occ-lang-<pid>/（退出
 * 清场），不碰真实 ~/.aikernel 与 /etc。
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "occ_core/occ_lang.h"
#include "ui_lang.h"

static int fails, checks;

#define CHECK(cond, msg) do { \
	checks++; \
	if (!(cond)) { \
		printf("FAIL: %s\n", msg); \
		fails++; \
	} \
} while (0)

static char g_root[64];
static char g_user[96];
static char g_sys[96];

static void isolate(void)
{
	char cmd[192];

	unsetenv("OCC_LANG");
	snprintf(g_root, sizeof(g_root), "/tmp/occ-lang-%ld", (long)getpid());
	snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", g_root, g_root);
	if (system(cmd) != 0) {
		printf("FAIL: harness mkdir\n");
		exit(2);
	}
	snprintf(g_user, sizeof(g_user), "%s/user.conf", g_root);
	snprintf(g_sys, sizeof(g_sys), "%s/sys.conf", g_root);
	setenv("UI_LANG_USER_CONF", g_user, 1);
	setenv("UI_LANG_CONF", g_sys, 1);
	ui_lang_test_reset();
}

static void write_conf(const char *path, const char *lang)
{
	FILE *f = fopen(path, "w");

	if (!f) {
		printf("FAIL: harness write %s\n", path);
		exit(2);
	}
	fprintf(f, "# test\nlang = %s\n", lang);
	fclose(f);
}

int main(void)
{
	const char *zh1 = "新对话";

	isolate();

	/* 1) 缺省 zh：指针恒等（字节+指针双保证） */
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "default is zh");
	CHECK(L_(zh1) == zh1, "zh returns identical pointer");
	CHECK(strcmp(L_("不在表里的中文"), "不在表里的中文") == 0,
	      "zh unknown key identity");

	/* 2) en：表命中/缺键诚实回 zh */
	tui_lang_set_en(1);
	CHECK(tui_lang_is_en() == 1, "set en");
	CHECK(strcmp(L_("已切中文档"), "Switched to Chinese") == 0,
	      "en table hit (/lang 通知键)");
	CHECK(strcmp(L_("已切英文档（已写入 ~/.aikernel/lang.conf）"),
		     "Switched to English (saved to ~/.aikernel/lang.conf)")
	      == 0, "P0 persist notice en");
	CHECK(strcmp(L_("已切英文档（本次生效；没有记住：%s）"),
		     "Switched to English (effective now; not remembered: %s)")
	      == 0, "P0 not-remembered notice en");
	CHECK(L_(zh1) == zh1 || strcmp(L_(zh1), zh1) == 0,
	      "en missing key falls back zh");

	/* 3) 回 zh 恒等复归 */
	tui_lang_set_en(0);
	CHECK(L_(zh1) == zh1, "back to zh identity");

	/* 4) OCC_LANG 解析：精确 en 开；空/非法/zh 全回 zh。
	 *    P0 快照语义：每次重放先 ui_lang_test_reset()（等效重启）。 */
	setenv("OCC_LANG", "en", 1);
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 1, "OCC_LANG=en");
	setenv("OCC_LANG", "en-US", 1);
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "OCC_LANG=en-US rejected");
	setenv("OCC_LANG", "zh", 1);
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "OCC_LANG=zh");
	unsetenv("OCC_LANG");
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "OCC_LANG unset -> zh");

	/* 4b) P0 快照：init 后程序自己 setenv 的 OCC_LANG 不被读回 */
	ui_lang_test_reset();
	tui_lang_init_env();
	setenv("OCC_LANG", "en", 1);
	tui_lang_init_env();	/* 幂等：不重读 */
	CHECK(tui_lang_is_en() == 0,
	      "snapshot: late setenv(OCC_LANG) ignored");
	unsetenv("OCC_LANG");

	/* 5) O-20 A3 键面抽检：工具定义面+occ_ac err 表命中（en） */
	tui_lang_set_en(1);
	CHECK(strcmp(L_("读取文件内容（带行号，支持行窗 offset/limit）。"
			"二进制文件拒绝。"),
		     "Read file contents (with line numbers; supports "
		     "offset/limit window). Binary files are rejected.") == 0,
	      "A3 tool description en");
	CHECK(strcmp(L_("快照 %s 不可读"), "snapshot %s unreadable") == 0,
	      "A3 ac err fmt en");
	CHECK(strcmp(L_("compact: ac 不可达（@ac:off）"),
		     "compact: ac unreachable (@ac:off)") == 0,
	      "A3 compact err en");
	tui_lang_set_en(0);

	/* Per-connection choices can coexist without changing the legacy UI. */
	occ_language chinese = occ_lang_parse("zh");
	occ_language english = occ_lang_parse("en");
	const char *label = "已切中文档";

	CHECK(occ_lang_lookup(chinese, label) == label, "explicit zh identity");
	CHECK(strcmp(occ_lang_lookup(english, label), "Switched to Chinese") == 0,
	      "explicit en lookup");
	CHECK(occ_lang_parse(NULL) == OCC_LANGUAGE_ZH, "explicit language default");
	CHECK(occ_lang_parse("en-US") == OCC_LANGUAGE_ZH, "explicit invalid language fallback");
	CHECK(!tui_lang_is_en() && L_(label) == label, "explicit lookup preserves legacy language");

	/* 6) P0 优先级全序：env > 用户文件 > 系统文件 > zh */
	write_conf(g_sys, "en");
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 1, "prio: system file en");
	write_conf(g_user, "zh");
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "prio: user file beats system");
	setenv("OCC_LANG", "en", 1);
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 1, "prio: env beats user file");
	setenv("OCC_LANG", "bogus", 1);	/* 非法 env → 落下一级（用户 zh） */
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 0, "prio: invalid env falls down");
	unsetenv("OCC_LANG");
	{
		char cmd[224];

		/* 用户文件坏值 → 落系统文件（en） */
		write_conf(g_user, "fr");
		ui_lang_test_reset();
		tui_lang_init_env();
		CHECK(tui_lang_is_en() == 1, "prio: bad user value -> system");
		/* 两个文件都删 → zh */
		snprintf(cmd, sizeof(cmd), "rm -f %s %s", g_user, g_sys);
		if (system(cmd) != 0)
			printf("WARN: harness rm\n");
		ui_lang_test_reset();
		tui_lang_init_env();
		CHECK(tui_lang_is_en() == 0, "prio: no files -> zh");
	}

	/* 7) P0 持久化：ui_lang_set_user 写用户文件（原子写、0644）→
	 *    reset+init 后按文件生效（等效重启读回） */
	CHECK(ui_lang_set_user("en", NULL, 0) == 0, "persist: set_user en");
	{
		struct stat st;

		CHECK(stat(g_user, &st) == 0 && (st.st_mode & 0777) == 0644,
		      "persist: user conf 0644");
	}
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 1, "persist: re-read user conf en");
	CHECK(ui_lang_set_user("fr", NULL, 0) == -1, "persist: invalid value refused");
	ui_lang_test_reset();
	tui_lang_init_env();
	CHECK(tui_lang_is_en() == 1, "persist: refused write left file");

	{
		char cmd[192];
		int crc;

		snprintf(cmd, sizeof(cmd), "rm -rf %s", g_root);
		crc = system(cmd);
		if (crc != 0)
			printf("WARN cleanup rc=%d\n", crc);
	}

	printf("test_lang: %d checks, %d failures\n", checks, fails);
	return fails ? 1 : 0;
}
