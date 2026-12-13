# SPDX-License-Identifier: GPL-2.0
#
# user/services/automount/Makefile - AM-1 可移动介质自动挂载辅助
# （设计稿 removable-media/design.md §3/§5.1；P1+P3 合一件）
#
#   make -C user/services/automount -j1 all        出厂件 aik-automount
#   make -C user/services/automount -j1 test       单元测试（普通构建）
#   make -C user/services/automount -j1 test-asan  同套用例 ASAN+UBSAN 再跑
#   make -C user/services/automount -j1 test-wiring  出厂接线件静态核对
#                                                  （规则/单元/源码 + systemd-analyze verify）
#   make -C user/services/automount -j1 clean
#
# 链接面（只读复用，各自编译进本目录对象；aik-auditd REUSE 同先例）：
#   ../../shared/audit/audit_line.c   审计组行/报文/发送单点实现
#
# 生产件（all）静态链接（-static）：setuid 免疫 LD_PRELOAD/LD_LIBRARY_PATH；
# 全代码纯 libc、不做 NSS 调用（audit_line.c 同纪律），静态链接无警告。
# 消毒器与 setuid 程序不兼容：test/test-asan 按普通（动态）构建单独
# 编一份测试件，不给 setuid 生产产物加消毒器（W82 验收约定）。

.NOTPARALLEL:

CC	?= cc
CFLAGS	:= -Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP
INCLUDES := -I../../shared/include

BIN	 := aik-automount
AUDIT_SRC := ../../shared/audit/audit_line.c
TEST_SRC  := ../../../tests/services/automount/tests/test_aik_automount.c
TEST_BIN  := ../../../tests/services/automount/tests/test_aik_automount
TEST_ASAN := ../../../tests/services/automount/tests/test_aik_automount_asan
# 树里真正的出厂配置的绝对路径：单测直接加载它（上机返工二版 D1——单测与
# --selftest 当初都不加载它，带行尾注释的出厂配置就这样带着 E_CONF 出了厂）。
FACTORY_CONF := $(abspath ../../../factory/etc/aikernel/automount.conf)
TESTDEFS := -DAM_UNIT_TEST -DAM_FACTORY_CONF='"$(FACTORY_CONF)"'
# 单测链接期把 open/close 包一层（--wrap）：内核模型按「进程实际打开了
# 什么」判严格 umount2 的忙，绕过注入面的直接 open() 也逃不掉（x1 旧代码
# 正是直接 open 挂载点）。只给测试件加，出厂件不带。
WRAPFLAGS := -Wl,--wrap=open,--wrap=open64,--wrap=close

.PHONY: all test test-asan test-wiring clean

all: $(BIN)

$(BIN): aik-automount.c aik_automount.h $(AUDIT_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -static -o $@ aik-automount.c $(AUDIT_SRC)

# 单元测试：AM_UNIT_TEST 去掉 main（被测源码同 TU 直链，含 static 面）
$(TEST_BIN): $(TEST_SRC) aik-automount.c aik_automount.h $(AUDIT_SRC)
	@mkdir -p tests
	$(CC) $(CFLAGS) $(TESTDEFS) $(INCLUDES) -I. -o $@ $(TEST_SRC) \
		aik-automount.c $(AUDIT_SRC) $(WRAPFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_ASAN): $(TEST_SRC) aik-automount.c aik_automount.h $(AUDIT_SRC)
	@mkdir -p tests
	$(CC) $(CFLAGS) $(TESTDEFS) -fsanitize=address,undefined \
		-fno-omit-frame-pointer $(INCLUDES) -I. -o $@ $(TEST_SRC) \
		aik-automount.c $(AUDIT_SRC) $(WRAPFLAGS)

test-asan: $(TEST_ASAN)
	ASAN_OPTIONS=detect_leaks=1 ./$(TEST_ASAN)

test-wiring:
	bash ../../../tests/services/automount/tests/test_wiring.sh

clean:
	rm -f $(BIN) $(TEST_BIN) $(TEST_ASAN) *.d tests/*.d
