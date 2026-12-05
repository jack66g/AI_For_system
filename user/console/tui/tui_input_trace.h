/* SPDX-License-Identifier: GPL-2.0 */
/*
 * tui_input_trace.h - CON-01：输入到达留痕（登录门与会话共用；纯 libc）
 *
 * 判据分面「输入能到达」此前没有任何被动留痕：aik-console 不记输入、
 * occ 不记输入、fbterm 不落日志。出了「按键没反应」只能靠回显反推，
 * 分不清是 fbterm 没把键转过来，还是 occ 进程内事件环丢弃。本件在每次
 * stdin read 成功后把累计字节数与事件环丢弃数写进一个小文件，外部
 * （ttyS1 采样口、巡检脚本）据此区分「用户没按键」与「键没到 occ」。
 *
 * 契约：
 *   - 只记计数与时间戳，绝不记键内容（口令与输入内容都不经过这里）；
 *   - 固定宽记录、pwrite 到偏移 0——读者要么读到旧记录、要么读到新记录；
 *   - 诊断件：任何失败静默，不改终端语义、退出码与输入路径。
 *
 * 开关：env AIK_CONSOLE_INPUT_TRACE——未设/空/"0"=关闭（缺省；嵌入方与
 * 单测零副作用）；"1"=开，落 $HOME/.aikernel/console-input.last（HOME 缺失
 * =关闭）；其它非空值=该路径（测试用）。控制台链由 aik-console 在登录门
 * 与会话两段显式设 "1"。缺省位置在 AI 工具写保护前缀内；同 uid 的 shell
 * 仍可改——本件是诊断面，不是信任锚。
 */
#ifndef _TUI_INPUT_TRACE_H
#define _TUI_INPUT_TRACE_H

#include <stddef.h>

/*
 * 每次 stdin read 成功后调用（主线程）。nbytes=本次读到的字节数；
 * dropped_total=事件环累计丢弃数（tui_input.dropped）；queued=此时事件环
 * 占用（tui_input.q_count）。每次调用落一次盘（人手速量级，无定时器）。
 */
void tui_input_trace_note(size_t nbytes, int dropped_total, int queued);

/* 收口前调用：把当前计数再落一次盘（未初始化或已关闭=无动作） */
void tui_input_trace_flush(void);

#endif /* _TUI_INPUT_TRACE_H */
