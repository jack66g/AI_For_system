/* SPDX-License-Identifier: GPL-2.0 */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "workspace.h"
#include "chat_process.h"

#include <dirent.h>
#include <ifaddrs.h>
#include <inttypes.h>
#include <net/if.h>
#include <sys/socket.h>
#include <unistd.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/prctl.h>
#include <time.h>
#include <wchar.h>

enum {
	PAPER = 0xf1f2ef, PANEL = 0xfdfefa, INK = 0x1f302a, MUTED = 0x4f6259,
	HEADER = 0x20292e, LIGHT = 0xf2f7ef, FOCUS = 0xe1eee6, LINE = 0xdadfd3,
	TEAL = 0x145647, AMBER = 0x79501c, WARN = 0x944524, SOFT = 0xf7f4eb,
};
enum {
	LEFT = 28, LEFT_W = 882, SETTINGS_X = 884, SETTINGS_Y = 62, SETTINGS_W = 528, TOP = 151,
	CONTENT_H = 710, INSET = 22, ROW_Y = 218, ROW_H = 60,
};

/* Layout uses a fixed aspect ratio. Rasterize at the device's fitted size. */
static void paint_box(struct surface *s, int x, int y, int width, int height,
		      int radius, uint32_t color)
{
	int left = x * s->width / FRAME_WIDTH;
	int top = y * s->height / FRAME_HEIGHT;
	int w = (x + width) * s->width / FRAME_WIDTH - left;
	int h = (y + height) * s->height / FRAME_HEIGHT - top;

	box(s, left, top, w > 0 ? w : 1, h > 0 ? h : 1, radius * s->width / FRAME_WIDTH, color);
}

static void paint_label(struct surface *s, int x, int y, int width, int size,
			int lines, uint32_t color, const char *value)
{
	int pixels = (size * s->width + FRAME_WIDTH / 2) / FRAME_WIDTH;

	label(s, x * s->width / FRAME_WIDTH, y * s->height / FRAME_HEIGHT,
	      width * s->width / FRAME_WIDTH, pixels > 0 ? pixels : 1, lines, color, value);
}

const char *workspace_state_text(const char *state)
{
	if (!strcmp(state, "active")) return "空闲";
	if (!strcmp(state, "running")) return "运行中";
	if (!strcmp(state, "pending")) return "待派发";
	if (!strcmp(state, "dispatched")) return "已派发";
	if (!strcmp(state, "in_review")) return "待审阅";
	if (!strcmp(state, "rework")) return "待返工";
	if (!strcmp(state, "done")) return "已完成";
	if (!strcmp(state, "archived")) return "已归档";
	if (!strcmp(state, "escalated")) return "已转人工";
	if (!strcmp(state, "interrupted") || !strcmp(state, "cancelled")) return "已中断";
	if (!strcmp(state, "error") || !strcmp(state, "failed")) return "出错";
	return state[0] ? state : "待同步";
}

static uint32_t task_color(const char *state)
{
	if (!strcmp(state, "done") || !strcmp(state, "running") || !strcmp(state, "dispatched"))
		return TEAL;
	if (!strcmp(state, "in_review") || !strcmp(state, "pending"))
		return AMBER;
	if (!strcmp(state, "error") || !strcmp(state, "failed"))
		return WARN;
	return MUTED;
}

static size_t selected_index(const struct workspace *w)
{
	for (size_t i = 0; i < w->task_count; ++i)
		if (!strcmp(w->selection, w->tasks[i].id))
			return i;
	return w->task_start;
}

static int seek_task(struct workspace *w, size_t index)
{
	if (index >= w->task_count)
		return 0;
	strcpy(w->selection, w->tasks[index].id);
	w->task_start = index / TASK_PAGE * TASK_PAGE;
	w->history_open = 0;
	w->panel = WORKSPACE_MAIN;
	return 1;
}

static const struct task_row *current_task(const struct workspace *w)
{
	if (!w->connected || !w->tasks_ready || !w->task_count)
		return NULL;
	size_t index = selected_index(w);

	return &w->tasks[index < w->task_count ? index : 0];
}

static const struct task_row *find_task(const struct task_row *rows, size_t count, const char *id)
{
	for (size_t i = 0; i < count; ++i)
		if (!strcmp(rows[i].id, id))
			return &rows[i];
	return NULL;
}

struct workspace_task_ref workspace_side_task(const struct workspace *w)
{
	const struct canvas_edge_target *pin = &w->edge_target;
	struct workspace_task_ref target = { .sid = w->sid };

	if (!w->connected)
		return target;
	if (!pin->sid[0]) {
		target.task = current_task(w);
		return target;
	}
	target.sid = pin->sid;
	if (!strcmp(w->edge_snapshot.sid, pin->sid) && !strcmp(w->edge_snapshot.task, pin->task)) {
		target.task = w->edge_snapshot_task.id[0] ? &w->edge_snapshot_task : NULL;
		return target;
	}
	if (!strcmp(pin->sid, w->sid) && w->tasks_ready)
		target.task = find_task(w->tasks, w->task_count, pin->task);
	if (!target.task && w->overview_ready)
		for (size_t i = 0; i < w->session_count; ++i)
			if (!strcmp(w->sessions[i].sid, pin->sid)) {
				target.task = find_task(w->sessions[i].tasks, w->sessions[i].task_count, pin->task);
				break;
			}
	return target;
}

int workspace_focus_task(struct workspace *w, const char *id)
{
	for (size_t i = 0; i < w->task_count; ++i)
		if (!strcmp(w->tasks[i].id, id))
			return seek_task(w, i);
	if (w->connected && !strcmp(w->edge_snapshot.sid, w->sid) &&
	    !strcmp(w->edge_target.task, id) && !strcmp(w->edge_snapshot_task.id, id)) {
		size_t kept = w->task_count < TASK_WINDOW ? w->task_count++ : TASK_WINDOW - 1;

		memmove(w->tasks + 1, w->tasks, kept * sizeof(w->tasks[0]));
		w->tasks[0] = w->edge_snapshot_task;
		return seek_task(w, 0);
	}
	return 0;
}

void workspace_record(struct workspace *w, const char *sid, const char *title,
		      const struct task_row *task)
{
	size_t slot = 0;
	struct workspace_activity incoming = { .task = *task };

	while (slot < w->activity_count) {
		const struct workspace_activity *entry = &w->activity[slot];

		if (!strcmp(entry->sid, sid) && !strcmp(entry->task.id, task->id)) {
			if (!strcmp(entry->task.state, task->state) && !strcmp(entry->task.title, task->title))
				return;
			break;
		}
		++slot;
	}
	if (slot == w->activity_count && w->activity_count < ACTIVITY_WINDOW)
		++w->activity_count;
	if (slot == ACTIVITY_WINDOW)
		--slot;
	snprintf(incoming.sid, sizeof(incoming.sid), "%s", sid);
	snprintf(incoming.session_title, sizeof(incoming.session_title), "%s", title);
	memmove(w->activity + 1, w->activity, slot * sizeof(*w->activity));
	memmove(w->unread + 1, w->unread, slot * sizeof(*w->unread));
	w->activity[0] = incoming;
	w->unread[0] = strcmp(task->state, "pending") && strcmp(task->state, "running") &&
			 strcmp(task->state, "dispatched");
}

static int read_cpu(unsigned long long *ticks, unsigned long long *idle)
{
	FILE *input = fopen("/proc/stat", "r");
	unsigned long long fields[8] = {0};
	unsigned long long total = 0;
	char line[256];
	int count = 0;

	if (!input)
		return -1;
	if (fgets(line, sizeof(line), input))
		count = sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
			      &fields[0], &fields[1], &fields[2], &fields[3],
			      &fields[4], &fields[5], &fields[6], &fields[7]);
	fclose(input);
	if (count < 4)
		return -1;
	for (int i = 0; i < count; ++i) {
		if (ULLONG_MAX - total < fields[i])
			return -1;
		total += fields[i];
	}
	*ticks = total;
	*idle = fields[3] + fields[4];
	return 0;
}

static void sample_cpu(struct workspace *w)
{
	unsigned long long ticks, idle;

	if (read_cpu(&ticks, &idle)) {
		strcpy(w->cpu, "不可用");
		w->cpu_seen = 0;
		return;
	}
	if (!w->cpu_seen || ticks < w->cpu_ticks || idle < w->cpu_idle) {
		strcpy(w->cpu, "采样中");
	} else if (ticks > w->cpu_ticks) {
		unsigned long long all = ticks - w->cpu_ticks;
		unsigned long long unused = idle - w->cpu_idle;

		if (unused <= all)
			snprintf(w->cpu, sizeof(w->cpu), "%.1f%%", 100.0 * (all - unused) / all);
		else
			strcpy(w->cpu, "采样中");
	}
	w->cpu_ticks = ticks;
	w->cpu_idle = idle;
	w->cpu_seen = 1;
}

static int network_ready(void)
{
	struct ifaddrs *list;
	int ready = 0;

	if (getifaddrs(&list))
		return 0;
	for (const struct ifaddrs *p = list; p; p = p->ifa_next)
		if (p->ifa_addr && (p->ifa_addr->sa_family == AF_INET || p->ifa_addr->sa_family == AF_INET6) &&
		    (p->ifa_flags & (IFF_UP | IFF_RUNNING | IFF_LOOPBACK)) == (IFF_UP | IFF_RUNNING)) {
			ready = 1;
			break;
		}
	freeifaddrs(list);
	return ready;
}

static int audio_ready(void)
{
	DIR *audio = opendir("/dev/snd");
	int ready = 0;

	if (!audio)
		return 0;
	for (const struct dirent *p; (p = readdir(audio));)
		if (!strncmp(p->d_name, "controlC", 8) && !faccessat(dirfd(audio), p->d_name, R_OK, 0)) {
			ready = 1;
			break;
		}
	closedir(audio);
	return ready;
}

void workspace_sample(struct workspace *w)
{
	const double kib_per_gib = 1024.0 * 1024;
	struct statvfs root;
	struct tm local;
	time_t now = time(NULL);
	unsigned long long total = 0, available = 0;
	int have_available = 0;
	double average;
	char line[256];
	FILE *mem = fopen("/proc/meminfo", "r");

	sample_cpu(w);
	w->network_ready = network_ready();
	w->audio_ready = audio_ready();
	strcpy(w->ram, "不可用");
	strcpy(w->disk, "不可用");
	strcpy(w->load, "不可用");
	if (mem) {
		while (fgets(line, sizeof(line), mem)) {
			if (sscanf(line, "MemTotal: %llu", &total) == 1)
				continue;
			if (sscanf(line, "MemAvailable: %llu", &available) == 1)
				have_available = 1;
		}
		fclose(mem);
	}
	if (total && have_available && available <= total)
		snprintf(w->ram, sizeof(w->ram), "%.2f / %.2f GiB",
			 (total - available) / kib_per_gib, total / kib_per_gib);
	if (!statvfs("/", &root))
		snprintf(w->disk, sizeof(w->disk), "可用 %.2f GiB",
			 (double)root.f_bavail * root.f_frsize / (1024 * kib_per_gib));
	FILE *cpu = fopen("/proc/loadavg", "r");
	if (cpu) {
		if (fscanf(cpu, "%lf", &average) == 1 && average >= 0)
			snprintf(w->load, sizeof(w->load), "%.2f", average);
		fclose(cpu);
	}
	if (!localtime_r(&now, &local) ||
	    !strftime(w->sampled_at, sizeof(w->sampled_at), "%H:%M:%S", &local))
		strcpy(w->sampled_at, "未知");
}

static void target(struct workspace *w, int x, int y, int width, int height,
		   enum workspace_action action, size_t index)
{
	if (w->target_count >= sizeof(w->targets) / sizeof(w->targets[0]))
		return;
	w->targets[w->target_count++] = (struct workspace_target){
		.x = x, .y = y, .width = width, .height = height, .action = action, .index = index,
	};
}

static void button(struct workspace *w, struct surface *s, int x, int y, int width,
		   const char *text, enum workspace_action action, int theme)
{
	enum { BUTTON_HEIGHT = 44 };

	paint_box(s, x, y, width, BUTTON_HEIGHT, 6, theme < 0 ? SOFT : theme ? TEAL : FOCUS);
	paint_label(s, x + 13, y + 9, width - 26, 17, 1, theme < 0 ? MUTED : theme ? LIGHT : TEAL, text);
	if (theme >= 0)
		target(w, x, y, width, BUTTON_HEIGHT, action, 0);
}

static void bar_action(struct workspace *w, struct surface *s, int x, int width,
		       const char *text, enum workspace_action action, int state)
{
	surface_bar_item(s, x, width, text, state);
	if (state >= 0)
		target(w, x, DESKTOP_BAR_Y, width, DESKTOP_BAR_ITEM_HEIGHT, action, 0);
}

static void top_bar(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	char notices[48];

	surface_notice_label(notices, count);
	surface_desktop_bar(s);
	if (w->canvases)
		bar_action(w, s, 28, 111, "桌面 D", WORK_DESKTOP, 0);
	bar_action(w, s, w->canvases ? 156 : 28, 119, "会话 V", WORK_SESSIONS,
		   w->session_count ? w->panel == WORKSPACE_SESSIONS : -1);
	bar_action(w, s, 837, 143, notices, WORK_NOTICES, notices_open || count > 0);
	bar_action(w, s, DESKTOP_SETTINGS_X, DESKTOP_SETTINGS_W, "设置", WORK_SETTINGS, w->settings != SETTINGS_CLOSED);
	bar_action(w, s, 1222, 101, "退出 Q", WORK_QUIT, 0);
	surface_bar_clock(s);
}

static void task_counts(const struct task_row *tasks, size_t count,
			size_t *running, size_t *waiting)
{
	for (size_t i = 0; i < count; ++i) {
		*running += !strcmp(tasks[i].state, "dispatched");
		*waiting += !strcmp(tasks[i].state, "in_review");
	}
}

static void header(struct workspace *w, struct surface *s)
{
	char subtitle[152], counters[100];
	size_t running = 0, waiting = 0;
	const char *state = w->connected ? "观察连接在线" : "连接已断开";

	if (w->wanted_sid[0])
		state = "正在切换会话";
	else if (w->feedback == WORK_SWITCH_FAILED)
		state = "目标会话不可用，已保留原会话";
	else if (w->feedback == WORK_TASK_MISSING)
		state = "关联任务已离开近期窗口";
	snprintf(subtitle, sizeof(subtitle), "%s  ·  %s", state, w->chat.source ? "可对话" : "只读");
	task_counts(w->tasks, w->task_count, &running, &waiting);
	for (size_t i = 0; i < w->session_count; ++i) {
		const struct workspace_session *session = &w->sessions[i];

		if (strcmp(session->sid, w->sid))
			task_counts(session->tasks, session->task_count, &running, &waiting);
	}
	if (w->session_count)
		snprintf(counters, sizeof(counters), "近期 %zu 会话  %zu 派发  %zu 待审",
			 w->session_count, running, waiting);
	else
		snprintf(counters, sizeof(counters), "近期 %zu 项已派发  %zu 项待审阅", running, waiting);
	paint_label(s, LEFT, 67, 930, 29, 1, INK, w->title[0] ? w->title : "AI 会话");
	paint_label(s, LEFT + 1, 112, 880, 17, 1, MUTED, subtitle);
	if (w->tasks_ready && w->connected)
		paint_label(s, 1035, 115, 377, 18, 1, TEAL, counters);
}

static void systems(const struct workspace *w, struct surface *s, int x, int y, int width)
{
	char stamp[96];
	const char *labels[] = { "CPU 使用率", "系统 RAM", "根分区", "1 分钟系统负载" };
	const char *values[] = { w->cpu, w->ram, w->disk, w->load };

	paint_label(s, x, y, width, 23, 1, INK, "本机资源");
	for (size_t i = 0; i < sizeof(labels) / sizeof(labels[0]); ++i) {
		int row = y + 38 + 31 * (int)i;

		paint_label(s, x, row, width - 164, 17, 1, MUTED, labels[i]);
		paint_label(s, x + width - 166, row, 166, 17, 1, INK, values[i]);
	}
	snprintf(stamp, sizeof(stamp), "本机采样  %s%s", w->sampled_at,
		 w->periodic_sample ? "  ·  每 2 秒" : "");
	paint_label(s, x, y + 166, width, 16, 1, MUTED, stamp);
}

static void memory(struct surface *s, int x, int y, int width)
{
	paint_label(s, x, y, width, 23, 1, INK, "AI 记忆");
	paint_label(s, x, y + 41, width, 18, 1, MUTED, "本席位的授权读口待接入。");
}

static void conversation_preview(struct workspace *w, struct surface *s, int y, int width)
{
	if (!w->history_ready || w->history_stale || w->earlier || !w->message_count)
		return;
	size_t count = w->message_count > 2 ? 2 : w->message_count;
	int line_top = y + 53;

	paint_box(s, LEFT, y, width, 60 + (int)count * 62, 12, PANEL);
	paint_label(s, LEFT + INSET, y + 13, 270, 23, 1, INK, "最近对话");
	for (size_t i = 0; i < count; ++i) {
		const struct message_row *message = &w->messages[w->message_count - count + i];
		int top = line_top + (int)i * 62;
		const char *text = message->assistant && !strncmp(message->body, CANVAS_DRAFT_FENCE,
								    sizeof(CANVAS_DRAFT_FENCE) - 1) ?
			"AI 生成了画布草稿" : message->body;

		paint_box(s, LEFT + INSET, top, width - 2 * INSET, 1, 0, LINE);
		paint_label(s, LEFT + INSET, top + 10, 50, 17, 1, TEAL, message->assistant ? "AI" : "你");
		paint_label(s, LEFT + INSET + 62, top + 9, width - 127, 18, 2, INK, text);
	}
	target(w, LEFT, y, width, 60 + (int)count * 62, WORK_HISTORY, 0);
}

static void task_queue(struct workspace *w, struct surface *s)
{
	size_t pick = selected_index(w), end = w->task_start + TASK_PAGE;
	int detail_y, action_y, width = FRAME_WIDTH - 2 * LEFT;
	int edge = LEFT + width - INSET;
	char info[128];

	if (end > w->task_count)
		end = w->task_count;
	detail_y = ROW_Y + (int)(end - w->task_start) * ROW_H;
	action_y = detail_y + (w->task_count > TASK_PAGE ? 60 : 0);
	action_y += end == w->task_start ? 56 : 16;
	paint_box(s, LEFT, TOP, width, action_y + 64 - TOP, 12, PANEL);
	paint_label(s, LEFT + INSET, 170, 240, 23, 1, INK, "任务");
	paint_label(s, edge - 372, 177, 372, 16, 1, MUTED, "J / K 选择任务");
	for (size_t i = w->task_start; i < end; ++i) {
		const struct task_row *task = &w->tasks[i];
		int y = ROW_Y + (int)(i - w->task_start) * ROW_H;
		uint32_t tone = task_color(task->state);

		if (i == pick) {
			paint_box(s, LEFT + 1, y, width - 2, ROW_H, 0, FOCUS);
			paint_box(s, LEFT + 1, y, 4, ROW_H, 0, TEAL);
		}
		paint_box(s, LEFT + INSET, y, width - 2 * INSET, 1, 0, LINE);
		paint_box(s, LEFT + INSET + 2, y + 25, 9, 9, 4, tone);
		paint_label(s, LEFT + INSET + 27, y + 14, width - 239, 21, 1, INK,
		      task->title[0] ? task->title : "未命名任务");
		paint_label(s, edge - 148, y + 17, 148, 18, 1, tone, workspace_state_text(task->state));
		target(w, LEFT, y, width, ROW_H, WORK_TASK, i);
	}
	if (!w->task_count)
		paint_label(s, LEFT + INSET, ROW_Y + 17, width - 2 * INSET, 19, 1, MUTED,
		      w->tasks_ready ? "本会话暂无任务" : "等待任务快照");
	if (w->task_count > TASK_PAGE) {
		snprintf(info, sizeof(info), "近期 %zu 项 · %zu–%zu", w->task_count, w->task_start + 1, end);
		paint_label(s, LEFT + INSET, detail_y + 20, 500, 17, 1, MUTED, info);
		button(w, s, edge - 253, detail_y + 8, 120, "上一组", WORK_PREV, w->task_start ? 0 : -1);
		button(w, s, edge - 120, detail_y + 8, 120, "下一组", WORK_NEXT,
		       end < w->task_count ? 0 : -1);
	}
	button(w, s, LEFT + INSET, action_y, 187, "打开会话 C", WORK_HISTORY, 0);
	conversation_preview(w, s, action_y + 80, width);
}

int workspace_can_compose(const struct workspace *w)
{
	return w->chat.enabled && w->chat.source && w->connected && w->history_ready &&
	       !w->chat.sending && !w->history_unavailable;
}

const char *workspace_canvas_reply(const struct workspace *w)
{
	if (!w->canvases || !w->connected || w->history_stale || !w->history_ready ||
	    w->earlier || w->chat.sending || !w->message_count)
		return NULL;
	const struct message_row *row = &w->messages[w->message_count - 1];

	return row->assistant && row->complete &&
	       !strncmp(row->body, CANVAS_DRAFT_FENCE, sizeof(CANVAS_DRAFT_FENCE) - 1) ? row->body : NULL;
}

static void candidates(struct workspace *w, struct surface *s)
{
	const struct aik_ime_reply *ime = &w->chat.composition;
	char text[180];

	paint_box(s, 50, 637, 838, 65, 7, HEADER);
	paint_label(s, 63, 642, 478, 17, 1, LIGHT, ime->preedit);
	snprintf(text, sizeof(text), "第 %u 页  ·  - / = 翻页  ·  空格或数字选字", ime->page + 1);
	paint_label(s, 545, 643, 328, 15, 1, LIGHT, text);
	for (size_t i = 0; i < ime->count; ++i) {
		int x = 62 + (int)i * 163;

		snprintf(text, sizeof(text), "%zu  %s", i + 1, ime->candidate[i]);
		if (i == ime->selected)
			paint_box(s, x, 666, 154, 28, 5, FOCUS);
		paint_label(s, x + 8, 670, 138, 17, 1, i == ime->selected ? TEAL : LIGHT, text);
		target(w, x, 666, 154, 28, WORK_CANDIDATE, i);
	}
}

static void composer(struct workspace *w, struct surface *s)
{
	struct composer *chat = &w->chat;
	int enabled = workspace_can_compose(w), width = FRAME_WIDTH - 2 * (LEFT + INSET);
	const char *placeholder = chat->composition.composing ? "选字后，按 Enter 发送" :
		enabled ? (chat->canvas_design ? "描述你想要的画布，Enter 发送" : "输入消息，Enter 发送") :
		"等待同一会话库的连接";
	const char *notice = chat->notice;

	if (chat->sending) {
		paint_box(s, 50, 477, width, 192, 8, FOCUS);
		paint_label(s, 65, 488, 790, 19, 1, TEAL, "你  ·  本轮输入");
		paint_label(s, 65, 516, width - 41, 17, 1, INK, chat->draft);
		paint_label(s, 65, 546, 790, 19, 1, TEAL, "AI  ·  正在回复");
		paint_label(s, 65, 577, width - 41, 19, 3, INK, chat->live[0] ? chat->live : "等待回复…");
	} else if (chat->full) {
		notice = "草稿已达 4 KiB，请删减后发送。";
	} else if (chat->editing && !notice[0]) {
		notice = chat->ime == IME_READY ?
			"Enter 发送  ·  Ctrl+空格切换中英  ·  Ctrl+U 清空" :
			"Enter 发送  ·  Esc 结束编辑  ·  Ctrl+U 清空";
	}
	if (chat->editing && chat->composition.composing)
		candidates(w, s);
	else
		paint_label(s, 51, 675, 820, 17, 1, MUTED, notice);
	paint_box(s, 50, 707, width - 164, 66, 7, chat->editing ? FOCUS : SOFT);
	if (chat->editing)
		paint_box(s, 51, 710, 3, 60, 0, TEAL);
	paint_label(s, 63, 719, width - 190, 19, 2, chat->draft[0] ? INK : MUTED,
		    chat->sending ? "本轮输入已提交" : chat->draft[0] ? chat->draft : placeholder);
	if (enabled)
		target(w, 50, 707, width - 164, 66, WORK_EDIT, 0);
	button(w, s, 50 + width - 144, 715, 141, chat->sending ? "停止 X" : "发送",
	       chat->sending ? WORK_STOP : WORK_SEND,
	       chat->sending || (enabled && chat->length && !chat->full &&
				 !chat->composition.composing) ? 1 : -1);
	if (w->canvases)
		button(w, s, 50 + width - 220, 790, 216, chat->canvas_design ? "设计画布 · 已启用" : "设计画布  B",
		       WORK_CANVAS_DESIGN, enabled ? chat->canvas_design : -1);
	if (chat->ime != IME_ABSENT) {
		const char *name = chat->ime == IME_STARTING ? "输入法加载中" :
			chat->ime == IME_UNAVAILABLE ? "拼音不可用" :
			chat->pinyin ? "中 · 拼音" : "英 · 切换拼音";

		button(w, s, 50 + width - 408, 790, 176, name, WORK_IME,
		       chat->ime == IME_READY && enabled ? chat->pinyin : -1);
	}
}

static void history(struct workspace *w, struct surface *s)
{
	char count[72];
	int width = FRAME_WIDTH - 2 * LEFT;
	const char *draft = workspace_canvas_reply(w);
	size_t begin = w->chat.sending && w->message_count > 2 ? w->message_count - 2 : 0;
	int stride = w->chat.enabled ? 96 : 122;

	paint_box(s, LEFT, TOP, width, CONTENT_H, 12, PANEL);
	paint_label(s, LEFT + INSET, 169, 249, 23, 1, INK, "会话记录");
	if (draft)
		button(w, s, 427, 159, 232, "预览最新草稿  G", WORK_CANVAS_REVIEW, 1);
	snprintf(count, sizeof(count), "%s · %zu 条", w->earlier ? "更早" : "最近", w->message_count);
	if (w->history_ready && !w->history_stale)
		paint_label(s, LEFT + width - 209, 174, 180, 17, 1, MUTED, count);
	paint_box(s, LEFT + INSET, 213, width - 2 * INSET, 1, 0, LINE);
	if (w->history_unavailable)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED, "当前服务未启用历史分页。");
	else if (w->history_stale)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED, "历史已经变化，按 R 刷新。");
	else if (!w->history_ready || !w->message_count)
		paint_label(s, LEFT + INSET, 238, 777, 18, 1, MUTED,
		      w->history_ready ? "此会话暂无可见消息。" : "正在读取会话历史。");

	for (size_t i = begin; i < w->message_count; ++i) {
		const struct message_row *row = &w->messages[i];
		int y = 227 + (int)(i - begin) * stride;

		paint_box(s, LEFT + INSET, y, width - 2 * INSET, stride - 8, 8, row->assistant ? SOFT : FOCUS);
		paint_label(s, LEFT + INSET + 12, y + 13, 46, 18, 1, TEAL, row->assistant ? "AI" : "你");
		paint_label(s, LEFT + INSET + 62, y + 13, width - 125, 21, w->chat.enabled ? 2 : 3, INK,
			    row->body == draft ? "AI 生成了画布布局草稿" : row->body[0] ? row->body : "无正文");
	}
	if (w->chat.enabled)
		composer(w, s);
	button(w, s, LEFT + INSET, 790, 140, "回到任务 C", WORK_HISTORY, 0);
	button(w, s, 204, 790, 142, "更早记录 P", WORK_OLDER, w->more && w->connected && !w->chat.sending ? 0 : -1);
	button(w, s, 358, 790, 110, "刷新 R", WORK_REFRESH,
	       w->connected && !w->history_unavailable && !w->chat.sending ? 0 : -1);
	if (w->excerpt)
		paint_label(s, 701, w->chat.enabled && w->canvases ? 870 : 800, 175, 16, 1, MUTED, "长消息显示预览");
}

static void sessions(struct workspace *w, struct surface *s)
{
	enum { SESSION_ROW = 60 };
	int bottom = ROW_Y + (int)w->session_count * SESSION_ROW;

	paint_box(s, LEFT, TOP, LEFT_W, bottom + 77 - TOP, 12, PANEL);
	paint_label(s, LEFT + INSET, 169, 270, 23, 1, INK, "会话总览");
	paint_label(s, 485, 177, 380, 17, 1, MUTED,
		    w->overview_truncated ? "最近 8 个会话 · 数字键打开" : "数字键 1–8 打开会话");
	for (size_t i = 0; i < w->session_count; ++i) {
		const struct workspace_session *row = &w->sessions[i];
		int y = ROW_Y + (int)i * SESSION_ROW;
		int current = !strcmp(row->sid, w->sid);
		size_t running = 0, waiting = 0;
		char state[96];

		task_counts(row->tasks, row->task_count, &running, &waiting);
		snprintf(state, sizeof(state), "%s  ·  %zu 派发  %zu 待审%s",
			 current ? "当前" : workspace_state_text(row->status), running, waiting,
			 row->truncated ? "  · 近期" : "");
		if (current)
			paint_box(s, LEFT + 1, y, LEFT_W - 2, SESSION_ROW, 0, FOCUS);
		paint_box(s, LEFT + INSET, y, LEFT_W - 2 * INSET, 1, 0, LINE);
		paint_label(s, LEFT + INSET, y + 17, 463, 20, 1, INK,
			    row->title[0] ? row->title : "未命名会话");
		paint_label(s, 556, y + 19, 314, 17, 1, current ? TEAL : MUTED, state);
		target(w, LEFT, y, LEFT_W, SESSION_ROW, WORK_SESSION, i);
	}
	button(w, s, LEFT + INSET, bottom + 13, 171, "回到工作台 V", WORK_SESSIONS, 0);
}

static const char *protocol_name(unsigned protocol)
{
	return protocol == AIK_SETUP_ANTHROPIC ? "Anthropic Messages" : "OpenAI 兼容";
}

static const char *setup_error(unsigned result)
{
	switch (result) {
	case AIK_SETUP_INVALID: return "填写有效地址、模型和密钥后重试。远端使用 HTTPS。";
	case AIK_SETUP_PROBE_FAILED: return "连接测试未通过。请核对地址、模型和密钥。";
	case AIK_SETUP_STALE: return "配置在测试后被修改。请重新测试。";
	case AIK_SETUP_UNSAFE: return "当前用户配置目录或文件权限不允许写入。";
	case AIK_SETUP_WRITE_FAILED: return "保存失败。请检查用户配置目录后重试。";
	default: return "";
	}
}

static void model_editor(struct workspace *w, struct surface *s, int x, int width)
{
	const struct model_settings *m = &w->model;
	static const char *const names[] = { "Base URL", "模型 ID", "API 密钥" };
	const char *const values[] = {
		m->form.url, m->form.model,
		m->phase != MODEL_EDIT ? "已提交验证" : m->form.key[0] ? "● ● ● ● ● ●" : "输入密钥",
	};

	paint_label(s, x, 183, width, 22, 1, INK, "配置连接");
	button(w, s, x, 225, width, protocol_name(m->form.protocol), WORK_MODEL_PROTOCOL,
	       m->phase == MODEL_EDIT ? 0 : -1);
	for (size_t i = 0; i < 3; ++i) {
		int y = 294 + (int)i * 82;

		paint_label(s, x, y, width, 16, 1, MUTED, names[i]);
		paint_box(s, x, y + 24, width, 45, 6, m->field == i && m->phase == MODEL_EDIT ? FOCUS : SOFT);
		paint_label(s, x + 10, y + 34, width - 20, 17, 1, INK, values[i]);
		if (m->phase == MODEL_EDIT)
			target(w, x, y + 24, width, 45, WORK_MODEL_FIELD, i);
	}
	const char *notice = m->phase == MODEL_TESTING ? "正在连接并测试一条最短请求…" :
		m->phase == MODEL_TESTED ? "测试通过。应用后，下一轮使用新连接。" :
		m->phase == MODEL_APPLYING ? "正在保存用户配置…" :
		m->overflow ? "输入超过长度上限，请删减。" :
		m->error ? setup_error(m->error) : "Tab 切换输入项。先测试，再应用。";
	paint_label(s, x, 556, width, 18, 2, m->error ? WARN : TEAL, notice);
	button(w, s, x, 638, 210, m->phase == MODEL_TESTED ? "应用  Ctrl+S" : "测试连接  Ctrl+T",
	       m->phase == MODEL_TESTED ? WORK_MODEL_APPLY : WORK_MODEL_TEST,
	       m->phase == MODEL_TESTED || (m->phase == MODEL_EDIT && !m->overflow) ? 1 : -1);
	button(w, s, x + 229, 638, 170, "取消  Esc", WORK_MODEL_CANCEL,
	       m->phase == MODEL_APPLYING ? -1 : 0);
}

int workspace_edge_height(const struct workspace *w)
{
	enum { HEADER_AND_BUTTON = 98, RECENT_ROWS = 110 };

	if (w->edge_quiet)
		return HEADER_AND_BUTTON + WORKSPACE_EDGE_TASK_HEIGHT;
	return HEADER_AND_BUTTON + ((w->edge_items & CANVAS_EDGE_TASK) ? WORKSPACE_EDGE_TASK_HEIGHT : 0) +
	       ((w->edge_items & CANVAS_EDGE_RECENT) ? RECENT_ROWS : 0);
}

static int settings_bottom(const struct workspace *w)
{
	if (workspace_model_grabs(w))
		return 705;
	if (w->settings == SETTINGS_EDGE)
		return WORKSPACE_EDGE_PREVIEW_Y + workspace_edge_height(w) + 26;
	return w->settings == SETTINGS_STATUS ?
		(w->voice_configured || w->voice_setup ? 727 : 633) : 385;
}

static void settings_status(struct workspace *w, struct surface *s, int x, int width)
{
	systems(w, s, x, 180, width);
	paint_box(s, x, 381, width, 1, 0, LINE);
	memory(s, x, 396, width);
	paint_box(s, x, 473, width, 1, 0, LINE);
	paint_label(s, x, 488, 195, 21, 1, INK, "当前会话");
	paint_label(s, x, 525, width, 17, 1, w->connected ? TEAL : MUTED,
		    w->chat.sending ? "对话回复中" :
		    w->connected ? workspace_state_text(w->status) : "连接已断开");
	paint_label(s, x, 557, width, 17, 1, MUTED,
		    w->network_ready ? "网络 · 本地连接可用" : "网络 · 暂无可用连接");
	paint_label(s, x, 588, width, 17, 1, MUTED,
		    w->audio_ready ? "声音 · 已检测到音频设备" : "声音 · 本席位暂无音频设备");
	if (w->voice_configured) {
		paint_label(s, x, 630, width, 16, 1, MUTED, "开启后松手发送，已有文字草稿仍需手动发送");
		button(w, s, x, 658, 213, w->voice_turn ? "语音对话已开 · V" : "语音对话已关 · V",
		       WORK_VOICE_TURN, w->voice_turn);
		button(w, s, x + 224, 658, 213, w->voice_speak ? "播报已开 · Y" : "播报已关 · Y",
		       WORK_VOICE_SPEAK, w->voice_speaker_available ? w->voice_speak : -1);
	} else if (w->voice_setup) {
		paint_label(s, x, 629, width, 17, 1, INK, w->voice_setup);
		paint_label(s, x, 660, width, 16, 1, MUTED, "在文字终端运行 aik-voice-model download");
		paint_label(s, x, 687, width, 16, 1, MUTED, "准备好后重新登录桌面");
	}
}

static void settings_edge(struct workspace *w, struct surface *s, int x, int width)
{
	const int task = !!(w->edge_items & CANVAS_EDGE_TASK);
	const int recent = !!(w->edge_items & CANVAS_EDGE_RECENT);

	paint_label(s, x, 193, 300, 18, 1, INK, "任务状态");
	button(w, s, x + width - 114, 181, 114, task ? "已显示 T" : "已隐藏 T", WORK_EDGE_TASK, task);
	paint_label(s, x, 246, 300, 18, 1, INK, "近期对话");
	button(w, s, x + width - 114, 234, 114, recent ? "已显示 C" : "已隐藏 C", WORK_EDGE_RECENT, recent);
	const struct workspace_task_ref side = workspace_side_task(w);
	int pinned_task = w->edge_target.task[0] != 0;
	int pinned_session = w->edge_target.sid[0] && !pinned_task;
	paint_label(s, x, 291, 215, 18, 1, INK, pinned_task ? "跟踪固定任务" :
		    pinned_session ? "跟踪固定会话" : "跟随当前会话");
	if (pinned_task || pinned_session)
		paint_label(s, x, 315, 212, 14, 1, MUTED, pinned_task ?
			    (side.task ? side.task->title : "固定任务暂不可见") :
			    (w->edge_session_available ? w->edge_session_title : "固定会话暂不可见"));
	button(w, s, x + width - 258, 287, 123, pinned_task ? "取消任务 P" : "固定任务 P",
	       WORK_EDGE_PIN, pinned_task ? 1 : current_task(w) ? 0 : -1);
	button(w, s, x + width - 125, 287, 125, pinned_session ? "取消会话 J" : "固定会话 J",
	       WORK_EDGE_SESSION, pinned_session ? 1 : w->connected ? 0 : -1);
	paint_label(s, x, 353, 290, 18, 1, INK, "只显示更新通知");
	button(w, s, x + width - 114, 341, 114, w->edge_quiet ? "已开启 U" : "已关闭 U", WORK_EDGE_QUIET, w->edge_quiet);
	char shortcut[40];

	snprintf(shortcut, sizeof(shortcut), "F%u · 更改 K", w->edge_key);
	paint_label(s, x, 398, 290, 18, 1, INK, "收起与恢复快捷键");
	button(w, s, x + width - 140, 386, 140, shortcut, WORK_EDGE_KEY, 0);
	paint_box(s, x, 433, width, 1, 0, LINE);
	paint_label(s, x, 444, width, 15, 1, w->edge_save_error ? WARN : MUTED,
		    w->edge_save_error ? "保存失败，请重试。" : "实时预览");
}

void workspace_settings_draw(struct workspace *w, struct surface *s)
{
	const int x = SETTINGS_X + INSET, width = SETTINGS_W - 2 * INSET;
	const int bottom = settings_bottom(w);
	const struct model_settings *m = &w->model;
	int editing = workspace_model_grabs(w);

	/* Hit targets below the panel stay inactive until it closes. */
	w->target_count = 0;
	paint_box(s, SETTINGS_X + 2, SETTINGS_Y + 5, SETTINGS_W, bottom - SETTINGS_Y, 13, HEADER);
	paint_box(s, SETTINGS_X, SETTINGS_Y, SETTINGS_W, bottom - SETTINGS_Y, 13, LINE);
	paint_box(s, SETTINGS_X + 1, SETTINGS_Y + 1, SETTINGS_W - 2, bottom - SETTINGS_Y - 2, 12, PANEL);
	paint_label(s, x, 80, 224, 25, 1, INK, "设置");
	if (!editing)
		button(w, s, x + width - 113, 73, 113, "关闭 Esc", WORK_SETTINGS_CLOSE, 0);
	button(w, s, x, 125, 129, "模型连接", WORK_SETTINGS_MODEL,
	       editing ? -1 : w->settings == SETTINGS_MODEL);
	button(w, s, x + 139, 125, 129, "系统状态", WORK_SETTINGS_STATUS,
	       editing ? -1 : w->settings == SETTINGS_STATUS);
	if (w->edge_store)
		button(w, s, x + 278, 125, 129, "侧边助手 3", WORK_SETTINGS_EDGE,
		       editing ? -1 : w->settings == SETTINGS_EDGE);
	if (editing) {
		model_editor(w, s, x, width);
		return;
	}
	if (w->settings == SETTINGS_STATUS) {
		settings_status(w, s, x, width);
		return;
	}
	if (w->settings == SETTINGS_EDGE) {
		settings_edge(w, s, x, width);
		return;
	}
	unsigned flags = m->current.flags;
	const char *status = !m->enabled ? "沿用文字控制台配置" :
		m->phase == MODEL_LOADING ? "正在读取模型状态…" :
		m->saved ? "已保存，下一轮生效" : flags & AIK_SETUP_MANAGED ? "由运行环境指定配置" :
		flags & AIK_SETUP_HAS_KEY ? "密钥已配置" : flags & AIK_SETUP_CONFIGURED ? "未配置密钥" :
		flags & AIK_SETUP_WRITABLE ? "尚未配置模型" : "当前配置入口不可用";

	paint_box(s, x, 191, width, 74, 8, SOFT);
	paint_label(s, x + 13, 201, width - 26, 20, 1, INK, m->current.model[0] ? m->current.model : status);
	if (m->current.model[0])
		paint_label(s, x + 13, 234, width - 26, 16, 1, MUTED, status);
	if (flags & AIK_SETUP_WRITABLE)
		button(w, s, x, 280, 180, "配置连接 E", WORK_MODEL_EDIT, w->chat.sending ? -1 : 1);
	paint_label(s, x, 349, width, 16, 1, MUTED, "AIKernel · 图形桌面");
}

static void professional_navigation(struct workspace *w, struct surface *s)
{
	if (w->navigation_hidden)
		return;

	paint_box(s, 24, 94, 261, 717, 15, 0xe6ebee);
	button(w, s, 38, 111, 106, "会话", WORK_SESSIONS, w->panel == WORKSPACE_SESSIONS);
	button(w, s, 151, 111, 114, "任务", WORK_TASKS, w->panel == WORKSPACE_MAIN);
	if (w->panel == WORKSPACE_SESSIONS) {
		for (size_t i = 0; i < w->session_count; ++i) {
			const struct workspace_session *row = &w->sessions[i];
			int y = 175 + (int)i * 65;
			int current = !strcmp(row->sid, w->sid);

			paint_box(s, 38, y, 231, 56, 7, current ? PANEL : 0xe6ebee);
			paint_label(s, 48, y + 6, 203, 18, 1, INK, row->title);
			paint_label(s, 48, y + 30, 203, 14, 1, MUTED,
				    current ? "当前会话" : workspace_state_text(row->status));
			target(w, 38, y, 231, 56, WORK_SESSION, i);
		}
		if (!w->session_count)
			paint_label(s, 48, 193, 205, 17, 2, MUTED, "暂无其他会话");
		return;
	}
	size_t end = w->task_start + TASK_PAGE;
	if (end > w->task_count)
		end = w->task_count;
	for (size_t i = w->task_start; i < end; ++i) {
		const struct task_row *row = &w->tasks[i];
		int y = 176 + (int)(i - w->task_start) * 86;
		uint32_t tone = task_color(row->state);

		paint_box(s, 38, y, 231, 76, 8, w->detail_open && i == selected_index(w) ?
			  PANEL : 0xe6ebee);
		paint_label(s, 49, y + 7, 206, 18, 2, INK, row->title[0] ? row->title : "未命名任务");
		paint_box(s, 49, y + 54, 7, 7, 3, tone);
		paint_label(s, 65, y + 48, 188, 15, 1, tone, workspace_state_text(row->state));
		target(w, 38, y, 231, 76, WORK_TASK, i);
	}
	if (!w->task_count)
		paint_label(s, 48, 191, 200, 16, 2, MUTED,
			    w->tasks_ready ? "本会话暂无任务" : "正在读取任务");
	if (w->task_count > TASK_PAGE) {
		button(w, s, 39, 724, 102, "上一页", WORK_PREV, w->task_start ? 0 : -1);
		button(w, s, 152, 724, 111, "下一页", WORK_NEXT, end < w->task_count ? 0 : -1);
	}
}

static void professional_history(struct workspace *w, struct surface *s, int left, int right)
{
	const struct composer *chat = &w->chat;
	const char *draft = workspace_canvas_reply(w);
	int width = right - left;
	size_t count = w->message_count;
	size_t first = chat->sending && count > 2 ? count - 2 : 0;

	paint_box(s, left, 94, width, 602, 15, PANEL);
	paint_label(s, left + 26, 116, width - 64, 18, 1, MUTED, w->earlier ? "更早的消息" : "会话");
	button(w, s, right - 160, 104, 134, "更早消息", WORK_OLDER,
	       w->connected && w->more && !chat->sending ? 0 : -1);
	if (draft)
		button(w, s, left + 106, 104, 191, "查看画布草稿", WORK_DRAFT_DETAIL, 1);
	if (!w->history_ready || !count || w->history_stale)
		paint_label(s, left + 26, 202, width - 58, 19, 2, MUTED,
			    w->history_unavailable ? "历史服务暂不可用" : w->history_stale ? "历史已更新，按 R 刷新" :
			    w->history_ready ? "此会话还没有消息。" : "正在打开会话…");
	for (size_t i = first; i < count; ++i) {
		const struct message_row *row = &w->messages[i];
		int y = 179 + (int)(i - first) * 100;

		if (!row->assistant)
			paint_box(s, left + 24, y - 3, width - 48, 85, 10, 0xeef4f4);
		paint_label(s, left + 38, y + 4, 50, 16, 1, TEAL, row->assistant ? "AI" : "你");
		paint_label(s, left + 99, y + 2, width - 132, 21, 3, INK,
			    row->body == draft ? "AI 生成了画布布局草稿" : row->body);
	}
	if (chat->sending) {
		int y = 185 + (int)(count - first) * 100;

		paint_label(s, left + 38, y, 60, 16, 1, TEAL, "你");
		paint_label(s, left + 99, y, width - 132, 20, 2, INK, chat->draft);
		paint_label(s, left + 38, y + 67, 53, 16, 1, TEAL, "AI");
		paint_label(s, left + 99, y + 67, width - 132, 21, 4, INK,
			    chat->live[0] ? chat->live : "正在回复…");
	}
	if (chat->sending && w->tool && w->tool->id) {
		paint_label(s, left + 26, 596, width - 52, 18, 1, TEAL, w->tool->title);
		paint_label(s, left + 26, 625, width - 52, 16, 2, MUTED, w->tool->note);
	} else if (w->excerpt) {
		paint_label(s, left + 26, 661, 265, 15, 1, MUTED, "较长消息显示摘要");
	}
}

static void professional_composer(struct workspace *w, struct surface *s, int left)
{
	struct composer *chat = &w->chat;
	int enabled = workspace_can_compose(w);
	int right = w->voice_present ? WORK_VOICE_X - 12 : 1099;

	if (!chat->enabled)
		return;
	if (chat->editing && chat->composition.composing)
		candidates(w, s);
	else if (chat->notice[0])
		paint_label(s, left + 16, 677, right - left - 10, 16, 1, MUTED, chat->notice);
	paint_box(s, left, 706, right - left, 61, 11, chat->editing ? 0xe1efef : PANEL);
	paint_label(s, left + 19, 718, right - left - 38, 21, 2, INK,
		    chat->sending ? "本轮已发送" : chat->draft[0] ? chat->draft :
		    enabled ? (chat->canvas_design ? "描述你想要的画布" : "输入你的消息") : "等待会话接入");
	if (enabled)
		target(w, left, 706, right - left, 61, WORK_EDIT, 0);
	if (w->voice_present) {
		paint_box(s, WORK_VOICE_X, WORK_VOICE_Y, WORK_VOICE_W, WORK_VOICE_H, 10, 0xdce8ed);
		paint_label(s, WORK_VOICE_X + 11, WORK_VOICE_Y + 17, WORK_VOICE_W - 18, 17, 1, 0x243942,
			    w->voice_status ? w->voice_status : "按住听写");
	}
	button(w, s, 1113, 710, 114, chat->sending ? "停止" : "发送",
	       chat->sending ? WORK_STOP : WORK_SEND,
	       chat->sending || (enabled && chat->length && !chat->composition.composing && !chat->full) ? 1 : -1);
	if (w->canvases)
		button(w, s, left, 773, 180, chat->canvas_design ? "设计画布 · 已开启" : "设计画布",
		       WORK_CANVAS_DESIGN, enabled ? chat->canvas_design : -1);
	if (chat->ime != IME_ABSENT)
		button(w, s, left + 192, 773, 147, chat->pinyin ? "中 · 拼音" : "英 · 切换输入",
		       WORK_IME, enabled && chat->ime == IME_READY ? chat->pinyin : -1);
}

static void draft_detail(struct workspace *w, struct surface *s)
{
	const char *reply = workspace_canvas_reply(w);
	struct canvas_layout plan;
	char body[CANVAS_LAYOUT_BYTES + 1];
	struct canvas_change change;
	int kind = reply ? canvas_draft_read(reply, body, &plan, &change) : CANVAS_DRAFT_INVALID;

	paint_label(s, 1114, 120, 204, 22, 1, INK, "画布草稿");
	if (kind == CANVAS_DRAFT_INVALID) {
		paint_label(s, 1114, 194, 270, 18, 2, MUTED, "草稿暂不可用。");
		return;
	}
	if (kind == CANVAS_DRAFT_TIMER_ADD) {
		paint_label(s, 1114, 185, 270, 19, 3, INK, "添加一个定时提醒。其他布局继续沿用。");
	} else if (kind == CANVAS_DRAFT_CHANGE) {
		paint_label(s, 1114, 185, 270, 19, 3, INK, "这份改动基于指定画布的已保存版本。");
		paint_label(s, 1114, 255, 270, 17, 3, MUTED, "可先看整张画布，再选择要应用的改动。");
	} else {
		const int x = 1115, y = 180, width = 275, height = 172;

		paint_box(s, x, y, width, height, 9, 0x263e48);
		for (size_t i = 0; i < plan.count; ++i) {
			const struct canvas_tile *tile = &plan.tiles[i];
			int left = tile->x * (width - 18) / plan.columns;
			int right = (tile->x + tile->width) * (width - 18) / plan.columns;
			int top = tile->y * (height - 24) / CANVAS_ROWS;
			int bottom = (tile->y + tile->height) * (height - 24) / CANVAS_ROWS;

			paint_box(s, x + 9 + left, y + 8 + top, right - left - 3, bottom - top - 4, 3,
				  canvas_tile_is_shortcut(tile) ? 0xf4d393 : tile->accent ? 0xa9d3ce : 0xe0e9ed);
		}
		paint_label(s, x, 375, width, 17, 3, MUTED, "打开整屏后，可选目标画布并对照当前布局。");
	}
	button(w, s, 1114, 430, 217, "打开整屏对照", WORK_CANVAS_REVIEW, 1);
}

static void professional_detail(struct workspace *w, struct surface *s)
{
	const struct task_row *task = current_task(w);

	paint_box(s, 1091, 94, 324, 602, 15, 0xd4e0e5);
	paint_box(s, 1093, 96, 320, 598, 13, 0xf4f8f8);
	button(w, s, 1321, 109, 75, "关闭", WORK_DETAIL_CLOSE, 0);
	if (w->detail_open == 2) {
		draft_detail(w, s);
		return;
	}
	paint_label(s, 1114, 120, 204, 22, 1, INK, "任务详情");
	if (task) {
		paint_label(s, 1114, 195, 275, 23, 3, INK, task->title);
		paint_label(s, 1114, 286, 275, 18, 1, task_color(task->state), workspace_state_text(task->state));
		if (!strcmp(task->state, "in_review"))
			paint_label(s, 1114, 334, 275, 17, 3, MUTED, "子智能体已交回，等待主会话验收。");
	} else {
		paint_label(s, 1114, 195, 275, 18, 3, MUTED,
			    w->feedback == WORK_TASK_MISSING ? "原任务暂不在当前可见范围。" : "在左侧选择任务。");
	}
}

enum { CONFIRM_LEFT = 746, CONFIRM_TOP = 124, CONFIRM_WIDTH = 653,
       CONFIRM_BUTTON_Y = 736, CONFIRM_DENY_X = 988, CONFIRM_ALLOW_X = 1174,
       CONFIRM_BUTTON_W = 174 };

static void confirm_button(struct surface *s, int x, const char *text, int focused, int approve)
{
	paint_box(s, x, CONFIRM_BUTTON_Y, CONFIRM_BUTTON_W, 53, 9,
		  focused ? 0x0d584e : approve ? 0xd8e8e7 : 0xeee8dd);
	paint_label(s, x + 16, CONFIRM_BUTTON_Y + 14, CONFIRM_BUTTON_W - 32, 19, 1,
		    focused ? 0xffffff : INK, text);
}

void workspace_confirm_draw(struct surface *s, const struct chat_confirmation *confirmation, int focus)
{
	char line[170];
	int left = CONFIRM_LEFT + 25, width = CONFIRM_WIDTH - 50;

	paint_box(s, CONFIRM_LEFT, CONFIRM_TOP, CONFIRM_WIDTH, 686, 16, 0x465e66);
	paint_box(s, CONFIRM_LEFT + 2, CONFIRM_TOP + 2, CONFIRM_WIDTH - 4, 682, 14, PANEL);
	paint_label(s, left, 149, width, 28, 1, INK, "等待你的确认");
	snprintf(line, sizeof(line), "%s  ·  %s", confirmation->tool, confirmation->risk);
	paint_label(s, left, 201, width, 22, 1, TEAL, line);
	if (confirmation->scope[0]) {
		snprintf(line, sizeof(line), "操作范围  %s", confirmation->scope);
		paint_label(s, left, 240, width, 17, 1, MUTED, line);
	}
	paint_label(s, left, 275, width, 19, 5, INK, confirmation->reason);
	paint_box(s, left, 410, width, 1, 0, LINE);
	paint_label(s, left, 435, width, 18, 10, INK, confirmation->summary);
	paint_label(s, left, 699, width, 16, 1, MUTED, "Tab 选择 · 回车确认选择 · Esc 拒绝");
	confirm_button(s, CONFIRM_DENY_X, "拒绝", focus == 1, 0);
	confirm_button(s, CONFIRM_ALLOW_X, "仅这次允许", focus == 2, 1);
}

int workspace_confirm_action(int x, int y)
{
	if (y < CONFIRM_BUTTON_Y || y >= CONFIRM_BUTTON_Y + 53)
		return 0;
	if (x >= CONFIRM_DENY_X && x < CONFIRM_DENY_X + CONFIRM_BUTTON_W)
		return -1;
	return x >= CONFIRM_ALLOW_X && x < CONFIRM_ALLOW_X + CONFIRM_BUTTON_W ? 1 : 0;
}

static void professional_footer(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	surface_desktop_dock(s);
	surface_desktop_icon(s, DESKTOP_ICON_SPACES, 51, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, 40, DESKTOP_DOCK_Y + 4, 50, 44, WORK_DESKTOP, 0);
	paint_label(s, WORK_HIDE_X, WORK_HIDE_Y + 11, WORK_HIDE_W, 16, 1, LIGHT, "收起 AI");
	surface_desktop_icon(s, DESKTOP_ICON_NETWORK, DESKTOP_DOCK_NET_X + 12, DESKTOP_DOCK_Y + 10,
			     w->network_ready ? LIGHT : 0x8a9fa9);
	target(w, DESKTOP_DOCK_NET_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_STATUS, 0);
	surface_desktop_icon(s, DESKTOP_ICON_SOUND, DESKTOP_DOCK_SOUND_X + 12, DESKTOP_DOCK_Y + 10,
			     w->audio_ready ? LIGHT : 0x8a9fa9);
	target(w, DESKTOP_DOCK_SOUND_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_STATUS, 0);
	surface_desktop_icon(s, DESKTOP_ICON_SETTINGS, DESKTOP_DOCK_SETTINGS_X + 12, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, DESKTOP_DOCK_SETTINGS_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_SETTINGS, 0);
	if (notices_open)
		paint_box(s, DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y + 4, 48, 44, 8, 0x405966);
	surface_desktop_icon(s, DESKTOP_ICON_BELL, DESKTOP_DOCK_NOTICE_X + 12, DESKTOP_DOCK_Y + 10, 0xecf3f4);
	target(w, DESKTOP_DOCK_NOTICE_X, DESKTOP_DOCK_Y + 4, 48, 44, WORK_NOTICES, 0);
	if (count > 0)
		paint_box(s, DESKTOP_DOCK_NOTICE_X + 32, DESKTOP_DOCK_Y + 9, 8, 8, 4, 0xffc37d);
	surface_dock_clock(s);
}

static void professional(struct workspace *w, struct surface *s, int64_t count, int notices_open)
{
	int left = w->navigation_hidden ? 46 : 303;
	int right = w->detail_open ? 1077 : 1415;

	paint_box(s, 0, 0, FRAME_WIDTH, FRAME_HEIGHT, 0, 0xedf1f3);
	button(w, s, 31, 19, 115, w->navigation_hidden ? "展开导航" : "收起导航", WORK_NAV_TOGGLE, 0);
	paint_label(s, 169, 24, 1080, 30, 1, INK, w->title[0] ? w->title : "专业 AI 桌面");
	if (!w->connected || w->wanted_sid[0] || w->feedback == WORK_SWITCH_FAILED)
		paint_label(s, 171, 65, 712, 16, 1, WARN, w->wanted_sid[0] ? "正在切换会话" :
			    w->connected ? "目标会话不可用，仍在原会话" : "观察连接暂不可用");
	professional_navigation(w, s);
	professional_history(w, s, left, right);
	professional_composer(w, s, left);
	if (w->detail_open)
		professional_detail(w, s);
	professional_footer(w, s, count, notices_open);
}

void workspace_draw(struct workspace *w, struct surface *s, int64_t notice_count, int notices_open)
{
	size_t selected;

	if (w->task_start >= w->task_count)
		w->task_start = 0;
	selected = selected_index(w);
	if (selected < w->task_count)
		w->task_start = selected / TASK_PAGE * TASK_PAGE;
	w->target_count = 0;
	if (w->canvases) {
		professional(w, s, notice_count, notices_open);
		return;
	}
	paint_box(s, 0, 0, FRAME_WIDTH, FRAME_HEIGHT, 0, PAPER);
	top_bar(w, s, notice_count, notices_open);
	header(w, s);
	if (w->panel == WORKSPACE_SESSIONS)
		sessions(w, s);
	else if (w->history_open)
		history(w, s);
	else
		task_queue(w, s);
}

enum dsk_control workspace_open_task(struct workspace *w, const char *sid,
					const char *task)
{
	if (!w->connected || !dsk_wire_session_id(sid))
		return DSK_CONTROL_NONE;
	if (strcmp(sid, w->sid) && (w->chat.length || w->chat.sending)) {
		strcpy(w->chat.notice, "请先完成当前回复，或清空草稿后再切换会话。");
		w->panel = WORKSPACE_MAIN;
		w->history_open = 1;
		return DSK_CONTROL_NONE;
	}
	w->feedback = WORK_FEEDBACK_NONE;
	if (!strcmp(sid, w->sid)) {
		w->panel = WORKSPACE_MAIN;
		w->history_open = 0;
		w->detail_open = task != NULL;
		if (task && !workspace_focus_task(w, task))
			w->feedback = WORK_TASK_MISSING;
		return DSK_CONTROL_NONE;
	}
	strcpy(w->wanted_sid, sid);
	snprintf(w->wanted_task, sizeof(w->wanted_task), "%s", task ? task : "");
	return DSK_CONTROL_SWITCH;
}

enum dsk_control workspace_open_activity(struct workspace *w, size_t index)
{
	if (!w->canvases)
		w->chat.editing = 0;
	return workspace_open_task(w, w->activity[index].sid, w->activity[index].task.id);
}

static enum dsk_control select_settings(struct workspace *w, enum settings_page page)
{
	if (workspace_model_grabs(w) || w->settings == page)
		return DSK_CONTROL_NONE;
	if (page == SETTINGS_EDGE) {
		if (!w->edge_store)
			return DSK_CONTROL_NONE;
		w->edge_items = canvas_edge_items(w->edge_store);
		w->edge_key = canvas_edge_key(w->edge_store);
		w->edge_quiet = canvas_edge_quiet(w->edge_store);
		w->edge_save_error = canvas_edge_target_get(w->edge_store, &w->edge_target) != CANVAS_OK;
	}
	w->settings = page;
	if (page == SETTINGS_STATUS)
		workspace_sample(w);
	if (page == SETTINGS_MODEL && w->model.enabled && w->model.phase == MODEL_VIEW) {
		w->model.saved = 0;
		return DSK_CONTROL_MODEL_STATUS;
	}
	return DSK_CONTROL_NONE;
}

void workspace_open_edge_settings(struct workspace *w)
{
	(void)select_settings(w, SETTINGS_EDGE);
}

static void toggle_edge_item(struct workspace *w, enum canvas_edge_item item)
{
	if (w->settings != SETTINGS_EDGE)
		return;
	int visible = !(w->edge_items & item);

	w->edge_save_error = canvas_edge_set(w->edge_store, item, visible) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_items = canvas_edge_items(w->edge_store);
		puts("AI edge preferences saved.");
	}
}

static void toggle_edge_pin(struct workspace *w, int session)
{
	if (w->settings != SETTINGS_EDGE)
		return;
	struct canvas_edge_target target = {0};
	int clear = w->edge_target.sid[0] && (session == !w->edge_target.task[0]);

	if (!clear) {
		const struct task_row *task = current_task(w);

		if (!w->connected || !dsk_wire_session_id(w->sid) ||
		    (!session && (!task || !dsk_wire_task_id(task->id))))
			return;
		if (!session)
			strcpy(target.task, task->id);
		strcpy(target.sid, w->sid);
	}
	w->edge_save_error = canvas_edge_target_set(w->edge_store, clear ? NULL : &target) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_target = target;
		w->edge_snapshot = (struct canvas_edge_target){0};
		w->edge_session_available = 0;
		w->edge_message_count = 0;
		puts(session ? (clear ? "AI edge session unpinned." : "AI edge session pinned.") :
		     (clear ? "AI edge task unpinned." : "AI edge task pinned."));
	}
}

static void toggle_edge_quiet(struct workspace *w)
{
	if (w->settings != SETTINGS_EDGE)
		return;
	w->edge_save_error = canvas_edge_quiet_set(w->edge_store, !w->edge_quiet) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_quiet = !w->edge_quiet;
		puts(w->edge_quiet ? "AI edge notifications only." : "AI edge previews enabled.");
	}
}

static void cycle_edge_key(struct workspace *w)
{
	if (w->settings != SETTINGS_EDGE)
		return;
	unsigned next = w->edge_key == CANVAS_EDGE_DEFAULT_KEY ? 1 :
		w->edge_key == 4 ? CANVAS_EDGE_DEFAULT_KEY : w->edge_key + 1;

	w->edge_save_error = canvas_edge_key_set(w->edge_store, next) != CANVAS_OK;
	if (!w->edge_save_error) {
		w->edge_key = next;
		printf("AI edge shortcut saved: F%u.\n", next);
	}
}

enum dsk_control workspace_settings_toggle(struct workspace *w, int status)
{
	enum settings_page page = status ? SETTINGS_STATUS : SETTINGS_MODEL;

	return select_settings(w, (status ? w->settings == page : w->settings != SETTINGS_CLOSED) ?
				SETTINGS_CLOSED : page);
}

static enum dsk_control apply(struct workspace *w, enum workspace_action action, size_t index)
{
	if (w->settings == SETTINGS_CLOSED && action != WORK_EDIT && action != WORK_SEND &&
	    action != WORK_IME && action != WORK_CANDIDATE && action != WORK_NOTICES &&
	    action != WORK_SETTINGS && action != WORK_STATUS &&
	    (!w->canvases || (action != WORK_TASK && action != WORK_DETAIL_CLOSE &&
			      action != WORK_NAV_TOGGLE && action != WORK_TASKS && action != WORK_DRAFT_DETAIL)))
		w->chat.editing = 0;
	switch (action) {
	case WORK_EDIT:
		if (workspace_can_compose(w)) {
			w->panel = WORKSPACE_MAIN;
			w->history_open = 1;
			w->chat.editing = 1;
			w->chat.notice[0] = 0;
		}
		break;
	case WORK_IME:
		if (w->chat.ime == IME_READY && workspace_can_compose(w)) {
			w->chat.pinyin = !w->chat.pinyin;
			return apply(w, WORK_EDIT, 0);
		}
		break;
	case WORK_CANDIDATE:
		if (w->chat.editing && w->chat.composition.composing &&
		    index < w->chat.composition.count)
			w->chat.ime_pick = (int)index + AIK_IME_PICK_FIRST;
		break;
	case WORK_CANVAS_DESIGN:
		if (w->canvases && workspace_can_compose(w)) {
			w->chat.canvas_design = !w->chat.canvas_design;
			return apply(w, WORK_EDIT, 0);
		}
		break;
	case WORK_CANVAS_REVIEW:
		if (workspace_canvas_reply(w))
			return DSK_CONTROL_CANVAS_REVIEW;
		break;
	case WORK_SEND:
		if (workspace_can_compose(w) && !w->chat.composition.composing &&
		    !w->chat.full && w->chat.length &&
		    strspn(w->chat.draft, " ") != w->chat.length)
			return DSK_CONTROL_SEND;
		break;
	case WORK_STOP:
		if (w->chat.sending)
			return DSK_CONTROL_STOP;
		break;
	case WORK_STATUS:
	case WORK_SETTINGS:
		return workspace_settings_toggle(w, action == WORK_STATUS);
	case WORK_SETTINGS_MODEL:
	case WORK_SETTINGS_STATUS:
		return select_settings(w, action == WORK_SETTINGS_MODEL ? SETTINGS_MODEL : SETTINGS_STATUS);
	case WORK_SETTINGS_EDGE:
		return select_settings(w, SETTINGS_EDGE);
	case WORK_EDGE_TASK:
	case WORK_EDGE_RECENT:
		toggle_edge_item(w, action == WORK_EDGE_TASK ? CANVAS_EDGE_TASK : CANVAS_EDGE_RECENT);
		break;
	case WORK_EDGE_PIN:
	case WORK_EDGE_SESSION:
		toggle_edge_pin(w, action == WORK_EDGE_SESSION);
		break;
	case WORK_EDGE_QUIET:
		toggle_edge_quiet(w);
		break;
	case WORK_VOICE_TURN:
		if (w->settings == SETTINGS_STATUS && w->voice_configured) {
			w->voice_turn = !w->voice_turn;
			puts(w->voice_turn ? "Voice turn mode enabled." : "Voice turn mode disabled.");
		}
		break;
	case WORK_VOICE_SPEAK:
		if (w->settings == SETTINGS_STATUS && w->voice_speaker_available) {
			w->voice_speak = !w->voice_speak;
			puts(w->voice_speak ? "Voice playback enabled." : "Voice playback disabled.");
		}
		break;
	case WORK_EDGE_KEY:
		cycle_edge_key(w);
		break;
	case WORK_SETTINGS_CLOSE:
		return select_settings(w, SETTINGS_CLOSED);
	case WORK_DESKTOP:
		if (w->canvases)
			return DSK_CONTROL_DESKTOP_SWITCHER;
		break;
	case WORK_MODEL_EDIT:
		if (w->settings == SETTINGS_MODEL && w->model.phase == MODEL_VIEW &&
		    (w->model.current.flags & AIK_SETUP_WRITABLE) && !w->chat.sending &&
		    !prctl(PR_SET_DUMPABLE, 0, 0, 0, 0)) {
			w->model.phase = MODEL_EDIT;
			w->model.saved = 0;
			w->model.error = w->model.overflow = 0;
			w->model.field = 0;
			w->model.form = (struct aik_setup_request){
				.version = AIK_SETUP_VERSION, .operation = AIK_SETUP_TEST,
				.protocol = w->model.current.protocol == AIK_SETUP_ANTHROPIC ?
					AIK_SETUP_ANTHROPIC : AIK_SETUP_OPENAI,
			};
		}
		break;
	case WORK_MODEL_FIELD:
		if (w->model.phase == MODEL_EDIT && index < 3)
			w->model.field = index;
		break;
	case WORK_MODEL_PROTOCOL:
		if (w->model.phase == MODEL_EDIT)
			w->model.form.protocol = w->model.form.protocol == AIK_SETUP_OPENAI ?
				AIK_SETUP_ANTHROPIC : AIK_SETUP_OPENAI;
		break;
	case WORK_MODEL_TEST:
		if (w->model.phase == MODEL_EDIT && !w->model.overflow)
			return DSK_CONTROL_MODEL_TEST;
		break;
	case WORK_MODEL_APPLY:
		if (w->model.phase == MODEL_TESTED)
			return DSK_CONTROL_MODEL_APPLY;
		break;
	case WORK_MODEL_CANCEL:
		if (w->model.phase != MODEL_APPLYING)
			return DSK_CONTROL_MODEL_CANCEL;
		break;
	case WORK_NOTICES:
		return DSK_CONTROL_NOTICES;
	case WORK_QUIT:
		return DSK_CONTROL_QUIT;
	case WORK_NAV_TOGGLE:
		w->navigation_hidden = !w->navigation_hidden;
		break;
	case WORK_TASKS:
		w->panel = WORKSPACE_MAIN;
		break;
	case WORK_DETAIL_CLOSE:
		w->detail_open = 0;
		break;
	case WORK_DRAFT_DETAIL:
		w->detail_open = workspace_canvas_reply(w) ? 2 : 0;
		break;
	case WORK_HISTORY:
		if (w->canvases) {
			w->detail_open = !w->detail_open;
			break;
		}
		w->panel = WORKSPACE_MAIN;
		w->history_open = !w->history_open;
		break;
	case WORK_OLDER:
	case WORK_REFRESH:
		if (w->chat.sending)
			break;
		w->panel = WORKSPACE_MAIN;
		w->history_open = 1;
		if (w->connected && !w->history_unavailable &&
		    (action == WORK_REFRESH || w->more))
			return action == WORK_OLDER ? DSK_CONTROL_OLDER : DSK_CONTROL_REFRESH;
		break;
	case WORK_TASK:
		if (seek_task(w, index) && w->canvases)
			w->detail_open = 1;
		break;
	case WORK_NEXT:
		seek_task(w, w->task_start + TASK_PAGE);
		break;
	case WORK_PREV:
		seek_task(w, w->task_start ? w->task_start - TASK_PAGE : 0);
		break;
	case WORK_SESSIONS:
		if (w->session_count)
			w->panel = w->panel == WORKSPACE_SESSIONS ? WORKSPACE_MAIN : WORKSPACE_SESSIONS;
		break;
	case WORK_SESSION:
		if (index < w->session_count)
			return workspace_open_task(w, w->sessions[index].sid, NULL);
		break;
	}
	return DSK_CONTROL_NONE;
}

enum dsk_control workspace_click(struct workspace *w, int x, int y)
{
	for (size_t i = 0; i < w->target_count; ++i) {
		const struct workspace_target *hit = &w->targets[i];

		if (x >= hit->x && x < hit->x + hit->width && y >= hit->y && y < hit->y + hit->height)
			return apply(w, hit->action, hit->index);
	}
	if (w->settings != SETTINGS_CLOSED && (x < SETTINGS_X || x >= SETTINGS_X + SETTINGS_W ||
	    y < SETTINGS_Y || y >= settings_bottom(w)))
		return apply(w, WORK_SETTINGS_CLOSE, 0);
	return DSK_CONTROL_NONE;
}

enum dsk_control workspace_key(struct workspace *w, int command)
{
	size_t pick = selected_index(w);

	if (command >= 'A' && command <= 'Z')
		command += 'a' - 'A';
	if (command >= '1' && command <= '8') {
		size_t index = (size_t)(command - '1');

		if (w->panel == WORKSPACE_SESSIONS)
			return apply(w, WORK_SESSION, index);
	}
	switch (command) {
	case 'd': return apply(w, WORK_DESKTOP, 0);
	case 'b': return apply(w, WORK_CANVAS_DESIGN, 0);
	case 'g': return apply(w, WORK_CANVAS_REVIEW, 0);
	case 'e': return apply(w, WORK_MODEL_EDIT, 0);
	case 'i': return apply(w, WORK_EDIT, 0);
	case 'x': return apply(w, WORK_STOP, 0);
	case 'v': return apply(w, WORK_SESSIONS, 0);
	case 'c': return apply(w, WORK_HISTORY, 0);
	case 's': return apply(w, WORK_SETTINGS, 0);
	case 'z': return apply(w, WORK_STATUS, 0);
	case 'n': return apply(w, WORK_NOTICES, 0);
	case 'p': return apply(w, WORK_OLDER, 0);
	case 'r': return apply(w, WORK_REFRESH, 0);
	case 'q': return DSK_CONTROL_QUIT;
	case 'j':
		if (w->panel == WORKSPACE_MAIN && (w->canvases || !w->history_open))
			seek_task(w, pick + 1);
		break;
	case 'k':
		if (w->panel == WORKSPACE_MAIN && (w->canvases || !w->history_open) && pick)
			seek_task(w, pick - 1);
		break;
	}
	return DSK_CONTROL_NONE;
}

static void append_input(struct composer *chat, unsigned char value)
{
	wchar_t point;
	mbstate_t state = {0};

	if (chat->pending && (value & 0xc0) != 0x80)
		chat->pending = 0;
	chat->utf8[chat->pending++] = value;
	size_t decoded = mbrtowc(&point, (const char *)chat->utf8, chat->pending, &state);

	if (decoded == (size_t)-2 && chat->pending < sizeof(chat->utf8))
		return;
	if (decoded == chat->pending && point >= L' ' && point <= 0x10ffff &&
	    !(point >= 0x7f && point <= 0x9f) && !(point >= 0xd800 && point <= 0xdfff)) {
		if (chat->length + decoded <= AIK_CHAT_PROMPT_BYTES) {
			memcpy(chat->draft + chat->length, chat->utf8, decoded);
			chat->length += decoded;
			chat->draft[chat->length] = 0;
			chat->notice[0] = 0;
		} else {
			chat->full = 1;
		}
	}
	chat->pending = 0;
}

void workspace_commit(struct composer *chat, const char *text)
{
	const char *start = text;
	size_t size = strlen(text);
	size_t left = size;
	mbstate_t state = {0};

	if (size > AIK_CHAT_PROMPT_BYTES - chat->length) {
		strcpy(chat->notice, "候选文字超过草稿上限。草稿已保留。");
		return;
	}
	while (left) {
		wchar_t point;
		size_t n = mbrtowc(&point, text, left, &state);

		if (!n || n > left || point < L' ' || point > 0x10ffff ||
		    (point >= 0x7f && point <= 0x9f) || (point >= 0xd800 && point <= 0xdfff))
			return;
		text += n;
		left -= n;
	}
	memcpy(chat->draft + chat->length, start, size + 1);
	chat->length += size;
	chat->notice[0] = 0;
	chat->pending = 0;
}

int workspace_dictation(struct workspace *w, const char *text)
{
	struct composer *chat = &w->chat;
	size_t before = chat->length, size = strlen(text);
	int space = before && chat->draft[before - 1] != ' ';
	char input[AIK_CHAT_PROMPT_BYTES + 1];

	if (!workspace_can_compose(w) || !size || size + space > AIK_CHAT_PROMPT_BYTES - before)
		return 0;
	if (space)
		input[0] = ' ';
	memcpy(input + space, text, size + 1);
	workspace_commit(chat, input);
	if (chat->length == before)
		return 0;
	w->panel = WORKSPACE_MAIN;
	w->history_open = 1;
	chat->editing = 1;
	return 1;
}

int workspace_model_grabs(const struct workspace *w)
{
	return w->settings == SETTINGS_MODEL && w->model.phase >= MODEL_EDIT;
}

static enum dsk_control model_input(struct workspace *w, unsigned char value)
{
	struct model_settings *m = &w->model;

	if (value == 27)
		return apply(w, WORK_MODEL_CANCEL, 0);
	if (m->phase == MODEL_TESTED && value == 19) /* Ctrl+S */
		return apply(w, WORK_MODEL_APPLY, 0);
	if (m->phase != MODEL_EDIT)
		return DSK_CONTROL_NONE;
	if (value == 20) /* Ctrl+T */
		return apply(w, WORK_MODEL_TEST, 0);
	if (value == 16) /* Ctrl+P */
		return apply(w, WORK_MODEL_PROTOCOL, 0);
	if (value == '\t' || value == '\r' || value == '\n') {
		m->field = (m->field + 1) % 3;
		return DSK_CONTROL_NONE;
	}
	char *const fields[] = { m->form.url, m->form.model, m->form.key };
	const size_t sizes[] = { sizeof(m->form.url), sizeof(m->form.model), sizeof(m->form.key) };
	char *field = fields[m->field];
	size_t len = strlen(field);

	unsigned bit = 1u << m->field;

	if (value == 21) {
		explicit_bzero(field, sizes[m->field]);
		m->overflow &= ~bit;
	} else if (value == 8 || value == 127) {
		if (len)
			field[len - 1] = 0;
		m->overflow &= ~bit;
	} else if (value > 32 && value < 127) {
		if (len < sizes[m->field] - 1) {
			field[len] = (char)value;
			field[len + 1] = 0;
		} else {
			m->overflow |= bit;
		}
	}
	m->error = 0;
	return DSK_CONTROL_NONE;
}

enum dsk_control workspace_settings_input(struct workspace *w, int key)
{
	if (workspace_model_grabs(w))
		return model_input(w, (unsigned char)key);
	if (key >= 'A' && key <= 'Z')
		key += 'a' - 'A';
	switch (key) {
	case 27:
	case 's': return select_settings(w, SETTINGS_CLOSED);
	case 'z': return workspace_settings_toggle(w, 1);
	case '1': return select_settings(w, SETTINGS_MODEL);
	case '2': return select_settings(w, SETTINGS_STATUS);
	case '3': return select_settings(w, SETTINGS_EDGE);
	case 't': return apply(w, WORK_EDGE_TASK, 0);
	case 'c': return apply(w, WORK_EDGE_RECENT, 0);
	case 'p': return apply(w, WORK_EDGE_PIN, 0);
	case 'j': return apply(w, WORK_EDGE_SESSION, 0);
	case 'u': return apply(w, WORK_EDGE_QUIET, 0);
	case 'v': return apply(w, WORK_VOICE_TURN, 0);
	case 'y': return apply(w, WORK_VOICE_SPEAK, 0);
	case 'k': return apply(w, WORK_EDGE_KEY, 0);
	case '\t':
		if (w->settings == SETTINGS_MODEL)
			return select_settings(w, SETTINGS_STATUS);
		return select_settings(w, w->settings == SETTINGS_STATUS && w->edge_store ? SETTINGS_EDGE : SETTINGS_MODEL);
	case 'e': return apply(w, WORK_MODEL_EDIT, 0);
	default: return DSK_CONTROL_NONE;
	}
}

enum dsk_control workspace_input(struct workspace *w, unsigned char value)
{
	struct composer *chat = &w->chat;

	if (w->settings != SETTINGS_CLOSED)
		return workspace_settings_input(w, value);
	if (value == 27) {
		chat->editing = 0;
		chat->pending = 0;
		return DSK_CONTROL_NONE;
	}
	if (!value)
		return apply(w, WORK_IME, 0);
	if (!chat->editing)
		return workspace_key(w, value);
	switch (value) {
	case '\r':
	case '\n':
		chat->pending = 0;
		return apply(w, WORK_SEND, 0);
	case 21: /* Ctrl+U */
		chat->length = 0;
		chat->draft[0] = 0;
		chat->pending = chat->full = 0;
		break;
	case 8:
	case 127:
		if (chat->pending) {
			chat->pending = 0;
		} else if (chat->length) {
			do {
				--chat->length;
			} while (chat->length && ((unsigned char)chat->draft[chat->length] & 0xc0) == 0x80);
			chat->draft[chat->length] = 0;
			chat->full = 0;
		}
		break;
	default:
		if (value >= 0x20)
			append_input(chat, value);
		break;
	}
	return DSK_CONTROL_NONE;
}
