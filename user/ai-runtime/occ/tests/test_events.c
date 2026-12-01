/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_events.c - B7-4a 工具进度帧（D/G）字段净化/组帧/开关主机单测
 *
 * 覆盖：
 *   1) 开关：confirm 通道 + OCC_DESKTOP_EVENTS=1 双重显式；plain 恒零；
 *   2) 净化：TAB/CR/LF/其它控制字符 → 空格；不产生额外 TAB；
 *   3) 截断：title 64B / detail 240B / note 240B；按 UTF-8 字符边界；
 *      半截多字节序列止于该处；
 *   4) 组帧：D/G 都是 5 段 TAB；D 总长 ≤1024、G 总长 ≤512；
 *      current/total 十进制、total=0 未知、unit 白名单；
 *   5) 越界：非法 state/unit、缓冲不够、超上限一律 -1（不产生半帧）。
 *
 * 纯 header-only（occ_events.h），零链接依赖。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "occ_events.h"

static int n_ok;
static int n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static int count_tabs(const char *s, size_t n)
{
	int tabs = 0;

	for (size_t i = 0; i < n; i++)
		if (s[i] == '\t')
			tabs++;
	return tabs;
}

/* 按 TAB 切 5 段；返回段数（>5 也算失败） */
static int split5(const char *s, size_t n, const char **f, size_t *fl)
{
	int idx = 0;
	size_t off = 0;

	f[idx] = s;
	for (size_t i = 0; i < n; i++) {
		if (s[i] != '\t')
			continue;
		if (idx >= 4)
			return 5;
		fl[idx] = i - off;
		f[++idx] = s + i + 1;
		off = i + 1;
	}
	fl[idx] = n - off;
	return idx + 1;
}

static void test_gate(void)
{
	OK(occ_events_enabled(1, "1") == 1, "gate-confirm-env1-on");
	OK(occ_events_enabled(0, "1") == 0, "gate-plain-env1-off");
	OK(occ_events_enabled(1, NULL) == 0, "gate-env-unset-off");
	OK(occ_events_enabled(1, "") == 0, "gate-env-empty-off");
	OK(occ_events_enabled(1, "0") == 0, "gate-env0-off");
	OK(occ_events_enabled(1, "2") == 0, "gate-env2-off");
	OK(occ_events_enabled(1, " 1") == 0, "gate-env-space-off");
}

static void test_sanitize(void)
{
	char out[256];
	size_t n;

	n = occ_event_field(out, sizeof(out), "a\tb\rc\nd", 64);
	OK(n == 7 && strcmp(out, "a b c d") == 0, "sanitize-tab-cr-lf");
	n = occ_event_field(out, sizeof(out), "x\x01y\x1fz\x7f", 64);
	OK(n == 6 && strcmp(out, "x y z ") == 0, "sanitize-c0-del");
	/* 控制字符替换后不引入新的分隔符：整帧仍恰 4 个 TAB */
	{
		char payload[AIK_CHAT_TOOL_DESC_BYTES + 1];
		int m = occ_event_desc(payload, sizeof(payload), 7, "running",
				       "to\tol\nname");

		OK(m > 0, "desc-ctrl-ok");
		OK(m > 0 && count_tabs(payload, (size_t)m) == 4,
		   "desc-ctrl-no-extra-tabs");
	}
	/* 半截 UTF-8：合法字节保留，坏序列止于此 */
	n = occ_event_field(out, sizeof(out), "ok\xe9", 64);
	OK(n == 2 && strcmp(out, "ok") == 0, "sanitize-partial-multibyte-stop");
	n = occ_event_field(out, sizeof(out), "a\xff" "b", 64);
	OK(n == 1 && strcmp(out, "a") == 0, "sanitize-invalid-byte-stop");
}

static void test_truncate(void)
{
	char out[600];
	char payload[AIK_CHAT_TOOL_DESC_BYTES + 1];
	char big[400];
	size_t n;
	int m;
	const char *f[5];
	size_t fl[5];

	/* 70 个 ASCII → title 截到 64B */
	memset(big, 'a', 70);
	big[70] = '\0';
	n = occ_event_field(out, sizeof(out), big,
			    AIK_CHAT_EVENT_TITLE_BYTES);
	OK(n == AIK_CHAT_EVENT_TITLE_BYTES, "truncate-ascii-64");

	/* 63 ASCII + 3B 汉字：64B 上限装不下整字 → 63B（字符边界） */
	memset(big, 'a', 63);
	big[63] = '\0';
	strcpy(big + 63, "长");
	n = occ_event_field(out, sizeof(out), big,
			    AIK_CHAT_EVENT_TITLE_BYTES);
	OK(n == 63, "truncate-utf8-boundary");
	OK(out[0] == 'a' && strlen(out) == 63, "truncate-utf8-content");

	/* D 帧：超长工具名也不破 1024/5 段 */
	memset(big, 'b', 70);
	big[70] = '\0';
	m = occ_event_desc(payload, sizeof(payload), 1, "running", big);
	OK(m > 0 && (size_t)m <= AIK_CHAT_TOOL_DESC_BYTES,
	   "desc-overlong-fits");
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "desc-5-fields");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5) {
		OK(fl[0] == 1 && f[0][0] == '1', "desc-id");
		OK(fl[1] == 7 && !memcmp(f[1], "running", 7), "desc-state");
		OK(fl[2] == 4 && !memcmp(f[2], "tool", 4), "desc-kind");
		OK(fl[3] == AIK_CHAT_EVENT_TITLE_BYTES, "desc-title-64");
		OK(fl[4] == 0, "desc-detail-empty");
	}

	/* D 帧 detail 上限 240：detail 是 4a 固定空串，但组帧路径必须
	 * 在 title 超长时也不越界 */
	m = occ_event_desc(payload, sizeof(payload), 999999, "failed", big);
	OK(m > 0 && (size_t)m <= AIK_CHAT_TOOL_DESC_BYTES, "desc-id6-fits");

	/* G 帧：note 截到 240B，仍 5 段且 ≤512 */
	memset(big, 'n', 300);
	big[300] = '\0';
	m = occ_event_progress(payload, sizeof(payload), 12, 1, 1, "items", big);
	OK(m > 0 && (size_t)m <= AIK_CHAT_PROGRESS_BYTES, "prog-note-fits");
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "prog-5-fields");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5) {
		OK(fl[4] == AIK_CHAT_EVENT_NOTE_BYTES, "prog-note-240");
		OK(fl[1] == 1 && f[1][0] == '1', "prog-current");
		OK(fl[2] == 1 && f[2][0] == '1', "prog-total");
		OK(fl[3] == 5 && !memcmp(f[3], "items", 5), "prog-unit");
	}
}

static void test_build(void)
{
	char payload[AIK_CHAT_TOOL_DESC_BYTES + 1];
	const char *f[5];
	size_t fl[5];
	int m;

	m = occ_event_desc(payload, sizeof(payload), 3, "running", "read_file");
	OK(m > 0, "desc-basic-ok");
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "desc-basic-5");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5) {
		OK(fl[0] == 1 && f[0][0] == '3', "desc-basic-id");
		OK(fl[3] == 9 && !memcmp(f[3], "read_file", 9),
		   "desc-basic-title");
	}

	m = occ_event_progress_rc(payload, sizeof(payload), 3, 0);
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "prog-rc0-5");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5)
		OK(fl[4] == 4 && !memcmp(f[4], "rc=0", 4), "prog-rc0-note");
	m = occ_event_progress_rc(payload, sizeof(payload), 4, 1);
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "prog-rc1-5");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5)
		OK(fl[4] == 4 && !memcmp(f[4], "rc=1", 4), "prog-rc1-note");
	OK(strcmp(occ_event_state_from_rc(0), "done") == 0, "state-rc0-done");
	OK(strcmp(occ_event_state_from_rc(1), "failed") == 0,
	   "state-rc1-failed");

	/* total=0 = 未知；unit 白名单三值 */
	m = occ_event_progress(payload, sizeof(payload), 5, 3, 0, "bytes", "");
	OK(m > 0 && split5(payload, (size_t)m, f, fl) == 5, "prog-total0-5");
	if (m > 0 && split5(payload, (size_t)m, f, fl) == 5) {
		OK(fl[1] == 1 && f[1][0] == '3', "prog-current3");
		OK(fl[2] == 1 && f[2][0] == '0', "prog-total0");
	}
	m = occ_event_progress(payload, sizeof(payload), 6, 50, 100, "percent",
			       "half");
	OK(m > 0, "prog-percent-ok");
	m = occ_event_progress(payload, sizeof(payload), 6, 7, 9, "widgets", "");
	OK(m == -1, "prog-bad-unit-reject");
	m = occ_event_desc(payload, sizeof(payload), 6, "RUNNING", "x");
	OK(m == -1, "desc-bad-state-reject");
	m = occ_event_desc(payload, sizeof(payload), 6, "done", "x");
	OK(m > 0, "desc-done-ok");
	m = occ_event_desc(payload, sizeof(payload), 6, "failed", "x");
	OK(m > 0, "desc-failed-ok");
	/* id 契约 1..999999：0 与超界拒绝（防长轮次把 6 位 id 撑破） */
	m = occ_event_desc(payload, sizeof(payload), 0, "running", "x");
	OK(m == -1, "desc-id0-reject");
	m = occ_event_desc(payload, sizeof(payload), 1000000, "running", "x");
	OK(m == -1, "desc-id-over-reject");
	m = occ_event_progress_rc(payload, sizeof(payload), 1000000, 0);
	OK(m == -1, "prog-id-over-reject");

	/* 缓冲不够：绝不产出半帧 */
	m = occ_event_desc(payload, 8, 1, "running", "read_file");
	OK(m == -1, "desc-cap-too-small");
	m = occ_event_progress(payload, 8, 1, 1, 1, "items", "rc=0");
	OK(m == -1, "prog-cap-too-small");
	m = occ_event_desc(NULL, sizeof(payload), 1, "running", "x");
	OK(m == -1, "desc-null-out");
}

int main(void)
{
	test_gate();
	test_sanitize();
	test_truncate();
	test_build();
	printf("test_events: %d ok, %d fail\n", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
