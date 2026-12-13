# SPDX-License-Identifier: GPL-2.0
#
# user/shared/lang/Makefile - P0 共享界面语言开关的单测入口。
#
# 模块本身（ui_lang.c）由各消费方直接编译（occ/tui/desktop native/
# observation 各自链入）；本 Makefile 只构建并运行单测，树内构建
# （惯例同 user/console/session）。单测源码在 tests/shared/lang/tests/
# 下（相对路径 ../../../tests/…），无扩展名产物就地落在源码旁，由
# 仓根 .gitignore 的 /tests/**/test_* 规则接管——make test 后
# tools/check_tree.sh 不留脏文件；make clean 兜底。

CC ?= cc
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -Werror

TEST := ../../../tests/shared/lang/tests/test_ui_lang

.PHONY: all test clean
all: $(TEST)

$(TEST): $(TEST).c ui_lang.c ../include/ui_lang.h
	$(CC) $(CFLAGS) -I../include $(LDFLAGS) -o $@ \
		$(TEST).c ui_lang.c $(LDLIBS)

test: $(TEST)
	./$(TEST)

clean:
	rm -f $(TEST)
