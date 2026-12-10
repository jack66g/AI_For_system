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
 *
 * 隔离：UI_LANG_USER_CONF 指到 /tmp/desktop-lang-<pid>/；OCC_LANG
 * 显式清空；不动真实 ~/.aikernel。
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include "desktop_lang.h"
#include "desktop_lang_tab.h"
#include "ui_lang.h"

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
