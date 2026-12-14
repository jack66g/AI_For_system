# SPDX-License-Identifier: GPL-2.0
#
# user/console/tui/Makefile - T9c1 自研 C 终端库（零第三方依赖）
#
# 独立可构建，复用 occ_core 的纯 C 语言模块：
#   make            # 库对象 + 测试二进制
#   make test       # 构建并运行全部 golden 测试
#   make clean
#
# 只有 libc（termios/ioctl/signal/pty），无任何第三方库。

.NOTPARALLEL:

CC      ?= cc
# _DEFAULT_SOURCE：-std=c11 严格模式下暴露 POSIX（struct sigaction/termios/
# sigaction 等）；与各 .c 顶部的 #define _DEFAULT_SOURCE 同值共存。
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP -D_DEFAULT_SOURCE
OCC_DIR := ../../../user/ai-runtime/occ
SHARED_DIR := ../../../user/shared
TEST_DIR := ../../../../tests/console/tui
INCLUDES := -I. -I$(OCC_DIR) -I$(SHARED_DIR)/include

# c3：+theme（数据文件）+usage（token 公式）+keymap（键位表）+overlay
#（全屏覆盖层）——全 libc。tui_data（aik_json）刻意不入本库（头注不变）。
# CON-01：tui_input_trace（输入到达留痕——只记字节数/丢弃数，不记键内容）
LIB_SRCS := tui_utf8.c tui_core.c tui_input.c tui_input_trace.c tui_frame.c tui_chat.c \
	    tui_inputbox.c tui_sidebar.c tui_view.c tui_theme.c \
	    tui_usage.c tui_keymap.c tui_overlay.c tui_gate.c
LIB_OBJS := $(LIB_SRCS:%.c=obj/%.o) obj/occ_lang.o obj/ui_lang.o

# P-41/P-44：test_sinkbuf（缓冲汇+整帧原子刷+wd 单元）/ test_wd
# （pty 级 wd 禁用回归门——缓冲化字节总序全等）
# CON-01：test_wd_progress（看门狗判据分面——无进展=楔死 vs 慢消费；
# 单元级慢读/停读/硬上限/日志行 + 视图与登录门进程级慢读不误杀）；
# test_input_trace（输入到达留痕：缺省关闭/"1" 缺省位/显式路径/符号链接
# 不跟随/只记计数 + 视图与登录门进程级如实计数）；
# test_drain_reenter（排空重入：嵌套排空不重写整帧——pty 上真收口链
# 排空中收 SIGTERM 的读端字节上界 + 仍按信号死）；
# test_marker_kind（rc=72 marker "<code>:<kind>"：越界 kind 退纯数字、
# 旧版 console 的 "71" 整串判定不受扰）；test_langtab_nl（en 双语表
# 换行一致性——挡字面 "\n" 两字符与 zh/en 换行数不齐）
TEST_SRCS := $(TEST_DIR)/test_utf8.c $(TEST_DIR)/test_glyphwidth.c \
	     $(TEST_DIR)/test_render.c $(TEST_DIR)/test_input.c \
	     $(TEST_DIR)/test_frame.c $(TEST_DIR)/test_pty.c $(TEST_DIR)/test_chat.c \
	     $(TEST_DIR)/test_inputbox.c $(TEST_DIR)/test_view_pty.c \
	     $(TEST_DIR)/test_keymap.c $(TEST_DIR)/test_themefile.c \
	     $(TEST_DIR)/test_overlay.c $(TEST_DIR)/test_usage.c \
	     $(TEST_DIR)/test_gate.c $(TEST_DIR)/test_gate_pty.c \
     $(TEST_DIR)/test_rename_ai.c $(TEST_DIR)/test_history_load.c \
     $(TEST_DIR)/test_models_offline.c $(TEST_DIR)/test_su_pty.c \
     $(TEST_DIR)/test_sinkbuf.c $(TEST_DIR)/test_wd.c $(TEST_DIR)/test_exitmarker.c \
     $(TEST_DIR)/test_w2_confirm_pty.c $(TEST_DIR)/test_cmd_tailws.c \
     $(TEST_DIR)/test_undo_cmd.c $(TEST_DIR)/test_shell_pty.c $(TEST_DIR)/test_wd_progress.c \
     $(TEST_DIR)/test_tilde_pty.c $(TEST_DIR)/test_plan_pty.c \
     $(TEST_DIR)/test_settings_pty.c \
     $(TEST_DIR)/test_input_trace.c $(TEST_DIR)/test_drain_reenter.c \
     $(TEST_DIR)/test_marker_kind.c $(TEST_DIR)/test_langtab_nl.c
TEST_BINS := $(TEST_SRCS:.c=)

.PHONY: all test clean

all: $(TEST_BINS)

# 单测入口：全部 golden（含 pty 集成）→ 一行 ALL GREEN
test: $(TEST_BINS)
	@set -e; for t in $(TEST_BINS); do ./$$t; done; \
	echo "occ_tui tests: ALL GREEN ($(TEST_BINS))"

obj/occ_lang.o: $(OCC_DIR)/occ_core/occ_lang.c $(OCC_DIR)/occ_core/occ_lang.h $(OCC_DIR)/occ_core/occ_lang_tab.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# P0：共享语言开关（occ_lang 的优先级链依赖；libc-only）
obj/ui_lang.o: $(SHARED_DIR)/lang/ui_lang.c $(SHARED_DIR)/include/ui_lang.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

# 测试直接链库对象（无外部依赖；test_pty 用 POSIX pty 三件套，无需 -lutil；
# tui_view 事件环用 pthread——链 -lpthread，tui_view 的自唤醒 pipe 依赖它；
# B8 test_rename_ai exec 真 $(OCC_DIR)/occ 二进制 + 本地 python3 mock（tests/
# mock_title_llm.py，127.0.0.1）——$(OCC_DIR)/occ 未构建时诚实 skip）
# P-35 test_models_offline 同样 exec 真 $(OCC_DIR)/occ（拷入 fixture 隔离快照
# 搜索链）——离线 /models 浮层不自退回归；未构建时诚实 skip
# P-47 test_exitmarker 同样 exec 真 $(OCC_DIR)/occ（FBTERM 门控 marker 出带外
# M1 写 71 / M2 无 FBTERM 零动作 / M3 /zoom=70 不写；未构建诚实 skip）
# P-52 test_w2_confirm_pty 同样 exec 真 $(OCC_DIR)/occ（拷入 fixture）+ 本地
# python3 mock（tests/mock_w2_llm.py）——W2 面板 y/Enter/n/Esc/超时
# 与写侧 w2_confirmed 豁免端到端；未构建时诚实 skip
# O-25 test_undo_cmd 同样 exec 真 $(OCC_DIR)/occ + tests/mock_w2_llm.py——
# TUI /undo /redo 端到端（write 落盘→/undo 注记+文件回滚+回填面板→
# Esc→/redo 文件恢复；S2 无会话 /undo 注记）；未构建时诚实 skip
# B2 test_shell_pty 同样 exec 真 $(OCC_DIR)/occ（死端口 fixture）——
# /shell 退役守卫（输入 /shell=unknown command、无退屏/无 bash 逃逸提示）
# + 单条命令语义迁移到 /~（/~sh -c 'echo …'→输出+块尾 [exit=0）+
# 收尾 rc=71；S1 交互往返已按 D5 登记由 test_tilde_pty 块头/块尾/exit/cwd
# 断言承接；未构建时诚实 skip
# PL-1 B1 test_tilde_pty 同样 exec 真 $(OCC_DIR)/occ + mock LLM——/~ 系统
# 命令端到端（块头/块尾、/~pwd /~cd cwd 持久、非零/信号分类、200 行与
# 64KiB 截断、ANSI SGR、TTY 预检拒绝、W2 面板拦截、turn 运行中拒绝+
# Esc 后恢复、console-shell 审计行）；未构建时诚实 skip
# T4 登录门纯逻辑测试（tui_gate.o 需 -lcrypt）
$(TEST_DIR)/test_gate: $(TEST_DIR)/test_gate.c $(LIB_OBJS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $(TEST_DIR)/test_gate.c $(LIB_OBJS) -lpthread -lcrypt

$(TEST_DIR)/%: $(TEST_DIR)/%.c $(LIB_OBJS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $< $(LIB_OBJS) -lpthread -lcrypt

clean:
	rm -rf obj $(TEST_BINS)

-include $(LIB_OBJS:.o=.d)
