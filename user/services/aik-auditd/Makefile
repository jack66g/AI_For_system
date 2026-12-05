# SPDX-License-Identifier: GPL-2.0
#
# user/services/aik-auditd/Makefile - CON-02(g) 线 G：审计正式账本守护
# （root 专属账本 /var/log/aikernel/audit.log + 每用户影子副本；
#  systemd socket activation，socket=/run/aik-auditd.sock 0666）
#
#   make -C user/services/aik-auditd -j1 all
#   make -C user/services/aik-auditd -j1 clean
#
# 链接面（只读复用，各自编译进本目录对象；occ REUSE 同先例）：
#   ../../../user/shared/audit/audit_line.c   组行/报文/发送单点实现
#   ../../ai-runtime/policy/ai_user_policy.c  守护按凭据重算 uid→mode
#   ../../ai-runtime/i18n/lang.c              tr() 字符串表（policy 依赖）
#   ../../ai-runtime/trace/ai_trace.c         policy 依赖（gate 未被守护调用，
#                                             但符号解析需在位）
# 守护本体动态链接（systemd 服务；passwd/NSS 查询只发生在本件，
# occ 一族的静态链接 NSS 约束不适用）。

.NOTPARALLEL:

CC      ?= cc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP
INCLUDES := -I../../../user/shared/include
LDLIBS  := -lpthread

BIN := aik-auditd
REUSE_DIR := obj/reuse
OBJS := aik-auditd.o \
	$(REUSE_DIR)/audit_line.o \
	$(REUSE_DIR)/ai_user_policy.o \
	$(REUSE_DIR)/lang.o \
	$(REUSE_DIR)/ai_trace.o

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/audit_line.o: ../../../user/shared/audit/audit_line.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_user_policy.o: ../../ai-runtime/policy/ai_user_policy.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/lang.o: ../../ai-runtime/i18n/lang.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_trace.o: ../../ai-runtime/trace/ai_trace.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	rm -rf obj $(BIN) *.d

-include $(OBJS:.o=.d)

.PHONY: all clean
