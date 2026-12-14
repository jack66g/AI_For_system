# SPDX-License-Identifier: GPL-2.0
#
# user/desktop/web-demo/Makefile - T6b/T6c desktop/server.py C 化
#
# 依赖 store 的 JSON DOM(aik_json*/aik_json_dtoa)与 libm/libpthread。
# B5/W2 起桌面聊天走 `occ --desktop-chat` 子进程（席位用户身份），
# desktopd 不再直连模型端点：cloud/http http_client 与
# third_party/mbedtls 已从本组件移除（不再出网，也不再需要 TLS 底座）。
# 源文件通配 dt*.c 入库;测试三件在 tests/desktop/web-demo/tests，显式清单出二进制。
#
#   make -C user/desktop/web-demo -j1 all
#   make -C user/desktop/web-demo -j1 test
#   make -C user/desktop/web-demo -j1 tests/test_dtchat

.NOTPARALLEL:

.DEFAULT_GOAL := all

CC ?= cc
AR ?= ar
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -I../../../user/shared/include \
	  -MMD -MP

LDLIBS := -lm -lpthread

STORE_LIB := ../../../user/shared/storage/libaikstore.a
LIB := libaikdesktop.a
BINS := desktopd

SRCS := $(wildcard dt*.c)
OBJS := $(SRCS:.c=.o)
TEST_SRCS := ../../../tests/desktop/web-demo/tests/test_dtchat.c \
	  ../../../tests/desktop/web-demo/tests/test_dtjson.c \
	  ../../../tests/desktop/web-demo/tests/test_dtstate.c
TESTS := $(TEST_SRCS:.c=)

all: $(LIB) $(BINS)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

desktopd: desktopd.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ desktopd.c $(LIB) $(STORE_LIB) $(LDLIBS)

$(STORE_LIB): FORCE
	$(MAKE) -C ../../../user/shared/storage -j1 all

$(TESTS): %: %.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ $< $(LIB) $(STORE_LIB) $(LDLIBS)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -f $(OBJS) $(LIB) $(BINS) $(TESTS) *.d $(TEST_SRCS:.c=.d)

FORCE:

-include $(OBJS:.o=.d) $(TEST_SRCS:.c=.d)

.PHONY: all test clean FORCE
