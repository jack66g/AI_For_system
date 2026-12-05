/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_marker_kind.c - CON-01 G4：带触发面的退出 marker（纯函数面）
 *
 * 看门狗退出（rc=72）此前不落 marker、日志也不分「楔死/慢消费」。
 * occ 退出侧改为落 "<code>:<kind>"（如 "72:no-progress"），aik-console
 * 据此在链日志里写 occ-wd kind=…。契约：
 *   - kind 只收小写字母与连字符；越界/为空 → 退回纯 "<code>"；
 *   - 首字段恒为十进制退出码——旧版 console 按 "71" 整串相等判定，
 *     其它值原样落 occ-exit-marker 行，不会误判；
 *   - env 显式路径照用（OCC_EXIT_MARKER 测试口）。
 * 直接编入 occ_exit_marker.c（纯 libc，无 occ 其它依赖）。
 */
#include "occ_exit_marker.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static char g_path[128];

static int write_expect(const char *name, int use_kind, int code,
			const char *kind, const char *want)
{
	char out[320] = "";
	char got[128];
	FILE *f;
	size_t n;
	int rc;

	unlink(g_path);
	if (use_kind)
		rc = occ_exit_marker_write_kind(1000, code, kind, g_path,
						out, sizeof(out));
	else
		rc = occ_exit_marker_write(1000, code, g_path, out,
					   sizeof(out));
	OK(rc == 0 && !strcmp(out, g_path), name);
	f = fopen(g_path, "r");
	n = f ? fread(got, 1, sizeof(got) - 1, f) : 0;
	if (f)
		fclose(f);
	got[n] = '\0';
	{
		char label[96];

		snprintf(label, sizeof(label), "%s-content", name);
		OK(n == strlen(want) && !strcmp(got, want), label);
		if (strcmp(got, want))
			printf("  dbg: %s got \"%s\" want \"%s\"\n", name, got,
			       want);
	}
	return 0;
}

int main(void)
{
	char tpl[] = "/tmp/con01-marker-XXXXXX";
	char *d = mkdtemp(tpl);

	if (!d) {
		printf("FAIL mkdtemp\n");
		return 1;
	}
	snprintf(g_path, sizeof(g_path), "%s/marker", d);

	write_expect("K1-no-progress", 1, 72, "no-progress", "72:no-progress\n");
	write_expect("K2-slow-progress", 1, 72, "slow-progress",
		     "72:slow-progress\n");
	write_expect("K3a-null-kind", 1, 72, NULL, "72\n");
	write_expect("K3b-empty-kind", 1, 72, "", "72\n");
	write_expect("K3c-upper-kind", 1, 72, "No-Progress", "72\n");
	write_expect("K3d-space-kind", 1, 72, "no progress", "72\n");
	write_expect("K3e-digit-kind", 1, 72, "72", "72\n");
	write_expect("K3f-path-kind", 1, 72, "../../x", "72\n");
	write_expect("K4-plain-71-unchanged", 0, 71, NULL, "71\n");
	write_expect("K5-exit-code-first", 1, 70, "zoom", "70:zoom\n");

	/* 路径面不变：非 root → /run/aik-occ-exit.<uid>；env 覆盖优先 */
	{
		char p[320];
		const char *r = occ_exit_marker_path(p, sizeof(p), 1000, NULL);

		OK(r == p && !strcmp(p, "/run/aik-occ-exit.1000"), "K6-path-uid");
		r = occ_exit_marker_path(p, sizeof(p), 1000, "/tmp/x");
		OK(r == p && !strcmp(p, "/tmp/x"), "K6-path-env");
	}

	unlink(g_path);
	OK(rmdir(d) == 0, "cleanup-rmdir");
	printf("test_marker_kind: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
