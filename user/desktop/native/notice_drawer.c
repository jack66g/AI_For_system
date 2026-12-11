/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "notice_drawer.h"
#include "canvas_ui.h"
#include "desktop_lang.h"
#include "workspace.h"

#include <inttypes.h>
#include <stdio.h>
#include <time.h>

enum {
	X = DESKTOP_WIDTH - DESKTOP_NOTICE_WIDTH, Y = 0, WIDTH = DESKTOP_NOTICE_WIDTH,
	INSET = 20, TAB_Y = 64, ROW_Y = 120, ROW_H = 68,
	PANEL = 0x1b262c, EDGE = 0x394e59, ROW = 0x26353d, ACTIVE = 0x35534e,
	INK = 0xf0f4ef, MUTED = 0xbecdc7, ACCENT = 0xdbebdf, WARN = 0xffd49d,
};

static void frame(struct surface *s, int x, int y, int width, int height, int radius, uint32_t color)
{
	int left = x * s->width / DESKTOP_WIDTH;
	int top = y * s->height / DESKTOP_HEIGHT;

	box(s, left, top, (x + width) * s->width / DESKTOP_WIDTH - left,
	    (y + height) * s->height / DESKTOP_HEIGHT - top, radius * s->width / DESKTOP_WIDTH, color);
}

static void title(struct surface *s, int x, int y, int width, int size, uint32_t color, const char *value)
{
	label(s, x * s->width / DESKTOP_WIDTH, y * s->height / DESKTOP_HEIGHT,
	      width * s->width / DESKTOP_WIDTH, (size * s->width + DESKTOP_WIDTH / 2) / DESKTOP_WIDTH,
	      1, color, value);
}

static size_t row_count(const struct notice_drawer *drawer, const struct workspace *w,
			const struct canvas_ui *ui)
{
	return drawer->tab == NOTICE_TASKS ? w->activity_count : ui->reminders_count;
}

static int footer(size_t count)
{
	return ROW_Y + (count ? (int)count * ROW_H : 86);
}

static int drawer_top(const struct canvas_ui *ui, size_t count)
{
	(void)ui;
	(void)count;
	return 0;
}

static int drawer_left(const struct canvas_ui *ui)
{
	(void)ui;
	return X;
}

void notice_draw(const struct notice_drawer *drawer, const struct workspace *w,
		 const struct canvas_ui *ui, struct surface *s)
{
	int left = drawer_left(ui), x = left + INSET;
	size_t count = row_count(drawer, w, ui);
	int bottom = footer(count);
	int top = drawer_top(ui, count);
	int panel_h = canvas_ui_dock_y(ui);
	char tab[56];

	frame(s, left, 0, WIDTH, panel_h, 0, PANEL);
	frame(s, left, 0, 1, panel_h, 0, EDGE);
	title(s, x, top + (Y + 17), 168, 25, INK, L_("通知"));
	frame(s, left + WIDTH - 110, top + (Y + 13), 90, 34, 6, ROW);
	title(s, left + WIDTH - 99, top + (Y + 21), 78, 16, MUTED, L_("关闭"));
	frame(s, x, top + (TAB_Y), 97, 36, 7, drawer->tab == NOTICE_TASKS ? ACTIVE : ROW);
	title(s, x + 12, top + (TAB_Y + 9), 78, 18, INK, L_("任务"));
	if (ui->store) {
		if (ui->reminders_total > 99)
			snprintf(tab, sizeof(tab), "%s", L_("定时提醒 · 99+"));
		else if (ui->reminders_total)
			snprintf(tab, sizeof(tab), L_("定时提醒 · %" PRId64), ui->reminders_total);
		else
			snprintf(tab, sizeof(tab), "%s", L_("定时提醒"));
		frame(s, x + 106, top + (TAB_Y), 179, 36, 7, drawer->tab == NOTICE_REMINDERS ? ACTIVE : ROW);
		title(s, x + 118, top + (TAB_Y + 9), 157, 18, INK, tab);
	}
	if (!count)
		title(s, x + 3, top + (ROW_Y + 22), WIDTH - 2 * INSET - 6, 20, MUTED,
		      drawer->tab == NOTICE_TASKS ? L_("暂无任务更新") :
		      ui->reminders_result == CANVAS_OK ? L_("暂无到期提醒") : L_("暂时无法读取定时提醒"));
	for (size_t i = 0; i < count; ++i) {
		int y = ROW_Y + (int)i * ROW_H;
		char number[16];

		frame(s, x, top + (y), WIDTH - 2 * INSET, ROW_H - 7, 8, ROW);
		snprintf(number, sizeof(number), "%u", (unsigned)i + 1);
		title(s, x + 13, top + (y + 19), 24, 19, MUTED, number);
		if (drawer->tab == NOTICE_TASKS) {
			const struct workspace_activity *entry = &w->activity[i];

			title(s, x + 45, top + (y + 9), 268, 20, INK, entry->task.title[0] ? entry->task.title : L_("未命名任务"));
			title(s, x + 45, top + (y + 35), 268, 16, MUTED,
			      workspace_session_title(entry->session_title));
			title(s, x + 320, top + (y + 21), 101, 17, ACCENT, workspace_state_text(entry->task.state));
		} else {
			const struct canvas_reminder *row = &ui->reminders[i];
			time_t deadline = (time_t)row->deadline;
			struct tm local;
			char when[40] = "";

			if (localtime_r(&deadline, &local))
				strftime(when, sizeof(when), "%m-%d %H:%M", &local);
			title(s, x + 45, top + (y + 9), 286, 20, INK, row->title);
			title(s, x + 45, top + (y + 35), 286, 16, MUTED, when);
			title(s, x + 320, top + (y + 21), 101, 17, WARN, L_("已到期"));
		}
	}
	if (drawer->tab == NOTICE_REMINDERS && count) {
		if (ui->reminders_offset) {
			frame(s, x, top + (bottom + 1), 110, 30, 6, ROW);
			title(s, x + 9, top + (bottom + 8), 94, 16, INK, L_("上一页"));
		}
		if (ui->reminders_offset + (int64_t)count < ui->reminders_total) {
			frame(s, x + 121, top + (bottom + 1), 110, 30, 6, ROW);
			title(s, x + 130, top + (bottom + 8), 94, 16, INK, L_("下一页"));
		}
	}
	const char *hint = drawer->feedback ? drawer->feedback :
		count ? (ui->store ? L_("Tab 切换分类 · 数字键打开来源") : L_("数字键打开来源会话")) :
		ui->store ? L_("Tab 切换分类") : L_("F9 · 切换通知");

	title(s, x + 3, top + (bottom + 42), WIDTH - 2 * INSET - 6, 16, drawer->feedback ? WARN : MUTED, hint);
}

int notice_click(const struct notice_drawer *drawer, const struct workspace *w,
		 const struct canvas_ui *ui, int x, int y)
{
	size_t count = row_count(drawer, w, ui);
	int bottom = footer(count), left = drawer_left(ui);

	y -= drawer_top(ui, count);
	if (x < left || x >= left + WIDTH || y < Y || y >= canvas_ui_dock_y(ui))
		return 27;
	if (x >= left + WIDTH - 110 && x < left + WIDTH - INSET && y >= Y + 13 && y < Y + 47)
		return 27;
	x -= left + INSET;
	if (x < 0 || x >= WIDTH - 2 * INSET)
		return 0;
	if (y >= TAB_Y && y < TAB_Y + 36) {
		if (x < 97)
			return 't';
		if (x >= 106 && x < 285 && ui->store)
			return 'm';
	}
	if (y >= ROW_Y && y < ROW_Y + (int)count * ROW_H && (y - ROW_Y) % ROW_H < ROW_H - 7)
		return '1' + (y - ROW_Y) / ROW_H;
	if (drawer->tab == NOTICE_REMINDERS && y >= bottom + 1 && y < bottom + 31) {
		if (x < 110)
			return 'p';
		if (x >= 121 && x < 231)
			return ']';
	}
	return 0;
}
