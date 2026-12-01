/* SPDX-License-Identifier: GPL-2.0 */
/*
 * occ_events.h - B7-4a 桌面工具进度帧（D/G）共用件
 *
 * header-only static inline：occ.c 的 desktop_chat_sink 用它与
 * tests/test_events.c 主机单测共享同一实现（净化/截断/组帧/开关），
 * 生产行为与单测口径不分叉。
 *
 * 契约（occ-protocol-v0 §8.7）：
 *   D = id \t state \t kind \t title \t detail（5 段，总长 ≤1024B）
 *   G = id \t current \t total \t unit \t note（5 段，总长 ≤512B）
 * 字段净化：TAB/CR/LF 与其它 C0/DEL 一律换空格；超长按 UTF-8 字符
 * 边界截断；坏/半截多字节序列止于该处。工具参数、prompt 与工具结果
 * 正文绝不进入 D/G。
 */
#ifndef _OCC_EVENTS_H
#define _OCC_EVENTS_H

#include <stdio.h>
#include <string.h>

#include "desktop/occ_chat.h"

/* 双重显式开关：confirm 通道 + OCC_DESKTOP_EVENTS=1；缺一即零发送。
 * plain（confirm_mode=0）下即使 env=1 也返回 0（旧客户端零 D/G）。 */
static inline int occ_events_enabled(int confirm_mode, const char *env)
{
	return confirm_mode && env && strcmp(env, "1") == 0;
}

/* 单字段净化拷贝：控制字符 → 空格；至多 max 字节且不超过 cap-1，
 * 截断只在 UTF-8 字符边界；坏序列止于此。返回写入字节数（不含 NUL）。 */
static inline size_t occ_event_field(char *out, size_t cap, const char *src,
				     size_t max)
{
	const unsigned char *p = (const unsigned char *)(src ? src : "");
	size_t n = 0;

	if (!out || cap == 0)
		return 0;
	if (max > cap - 1)
		max = cap - 1;
	while (*p && n < max) {
		size_t len = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
		size_t k;

		if (n + len > max)
			break;			/* 字符边界截断 */
		if (len == 1) {
			out[n++] = (*p < 0x20 || *p == 0x7f) ? ' ' : (char)*p;
			p++;
			continue;
		}
		for (k = 1; k < len && (p[k] & 0xC0) == 0x80; k++)
			;
		if (k < len)
			break;			/* 坏/半截序列：止于此 */
		memcpy(out + n, p, len);
		n += len;
		p += len;
	}
	out[n] = '\0';
	return n;
}

static inline int occ_event_state_ok(const char *state)
{
	return state && (!strcmp(state, "running") || !strcmp(state, "done") ||
			 !strcmp(state, "failed"));
}

static inline int occ_event_unit_ok(const char *unit)
{
	return unit && (!strcmp(unit, "items") || !strcmp(unit, "bytes") ||
			!strcmp(unit, "percent"));
}

/* rc → 终态（G 帧无 state 字段：note=rc=<n>，0=done，其余=failed） */
static inline const char *occ_event_state_from_rc(int rc)
{
	return rc == 0 ? "done" : "failed";
}

/* D 帧组帧：id \t state \t kind=tool \t title \t detail。
 * 返回 payload 字节数；超上限/非法 state/非法 id/非法入参返回 -1。 */
static inline int occ_event_desc(char *out, size_t cap, unsigned id,
				 const char *state, const char *tool)
{
	char title[AIK_CHAT_EVENT_TITLE_BYTES + 1];
	int n;

	if (!out || !occ_event_state_ok(state) || id < 1 || id > 999999)
		return -1;
	occ_event_field(title, sizeof(title), tool,
			AIK_CHAT_EVENT_TITLE_BYTES);
	n = snprintf(out, cap, "%u\t%s\ttool\t%s\t", id, state, title);
	if (n < 0 || (size_t)n >= cap ||
	    (size_t)n > AIK_CHAT_TOOL_DESC_BYTES)
		return -1;
	return n;
}

/* G 帧组帧：id \t current \t total \t unit \t note。
 * total=0 表示未知；note 为 rc/结果摘要（≤240B）。返回 payload 字节数；
 * 超上限/非法 unit/非法 id/非法数值返回 -1。 */
static inline int occ_event_progress(char *out, size_t cap, unsigned id,
				     int current, int total, const char *unit,
				     const char *note)
{
	char text[AIK_CHAT_EVENT_NOTE_BYTES + 1];
	int n;

	if (!out || !occ_event_unit_ok(unit) || id < 1 || id > 999999 ||
	    current < 0 || total < 0 ||
	    total > 0x7fffffff || current > 0x7fffffff)
		return -1;
	occ_event_field(text, sizeof(text), note, AIK_CHAT_EVENT_NOTE_BYTES);
	n = snprintf(out, cap, "%u\t%d\t%d\t%s\t%s", id, current, total, unit,
		     text);
	if (n < 0 || (size_t)n >= cap ||
	    (size_t)n > AIK_CHAT_PROGRESS_BYTES)
		return -1;
	return n;
}

/* 4a 工具收尾的固定形态：current=1 total=1 unit=items note=rc=<n> */
static inline int occ_event_progress_rc(char *out, size_t cap, unsigned id,
					int rc)
{
	char note[AIK_CHAT_EVENT_NOTE_BYTES + 1];

	snprintf(note, sizeof(note), "rc=%d", rc);
	return occ_event_progress(out, cap, id, 1, 1, "items", note);
}

#endif /* _OCC_EVENTS_H */
