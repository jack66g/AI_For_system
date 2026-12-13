# SPDX-License-Identifier: GPL-2.0
#
# user/services/event-stream/Makefile - K3c 常驻事件流守护（I-5+I-4+I-6）
#
# 独立目标（不挂 agent/ai 根 Makefile 的 all——K3b 并行构建互斥考量，
# 见 K3C-REPORT.md「构建集成」）：在 agent/ai 下 `make aistreamd`。
#
#   make              # 构建 aistreamd + 注入器（../../../tests/services/event-stream/tests/ai_inject）
#   make test         # 构建并运行单测（14 项：K3c 6 + K3d-2 test_hotplug
#                      #          + I-10 test_outcome + T8 test_parquet
#                      #          + SENSE 脱敏 test_sense_redact
#                      #          + T8 遗留 test_decisions + LT-BUG 双证
#                      #          + L1 棒① test_value）
#                      # + python 面：P-27 test_pqdump（读者）+ P-27e
#                      #          test_pqwrite（写侧 oracle/读写闭环/
#                      #          aikctl export e2e）
#   make asan-leak    # LT-BUG-008 update_index 泄漏钻证（ASan/LSan）
#   make clean
#
# 只读链接兄弟目录源码（不改它们，各自编译进本目录 obj/reuse/）：
#   ../../../user/sme/client/sme_client.c        SME REST 客户端（POST /memories）
#   ../../ai-runtime/local/local_http.c         本地 HTTP 传输
#   ../../ai-runtime/runtime/ai_json_util.c     JSON 转义
#   ../../ai-runtime/runtime/ai_types.c         AI_OK/AI_ERR_*
#   ../../ai-runtime/runtime/netlink/ai_netlink_client.c  NETLINK_AI 客户端（REG）

.NOTPARALLEL:

CC      ?= gcc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -g -MMD -MP

INCLUDES := -I. -I../../../user/shared/include

OBJ_DIR := obj
REUSE_DIR := $(OBJ_DIR)/reuse

OWN_SRCS := as_util.c as_conf.c as_quota.c as_ring.c as_event.c \
	    as_stats.c as_sme.c as_streams.c as_hotplug.c as_outcome.c \
	    as_redact.c as_snappy.c as_parquet.c as_pq_sink.c \
	    as_decisions.c as_value.c aistreamd.c
OWN_OBJS := $(OWN_SRCS:%.c=$(OBJ_DIR)/%.o)

# 复用对象（显式规则，避免与本目录模式规则歧义）
REUSE_OBJS := $(REUSE_DIR)/sme_client.o $(REUSE_DIR)/local_http.o \
	      $(REUSE_DIR)/ai_json_util.o $(REUSE_DIR)/ai_types.o \
	      $(REUSE_DIR)/ai_netlink_client.o

BIN := aistreamd
INJECT := ai_inject
PQ_DUMP := pq_dump		# T8 差分向量驱动（仅链 snappy/parquet 库）
PQDUMP := aik-pqdump		# P-27 C 版 parquet IO（读 + P-27e 写；
				# 出厂件/W-7 通道——写侧与读侧同一件，
				# aikctl export 出厂闭环不另加件）

.PHONY: all test clean asan-leak

all: $(BIN) ../../../tests/services/event-stream/tests/$(INJECT) ../../../tests/services/event-stream/tests/$(PQ_DUMP) $(PQDUMP)

# P-27e：--write 模式链写入器（as_parquet+as_value——pq_dump 驱动同款
# 零 aistreamd 依赖组合；读面不因加写面变——仅二进制体积）
$(PQDUMP): aik_pqdump.c as_snappy.c as_parquet.c as_value.c \
		../../../user/shared/include/aistreamd/as_snappy.h \
		../../../user/shared/include/aistreamd/as_parquet.h as_value.h
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ aik_pqdump.c as_snappy.c \
		as_parquet.c as_value.c

$(BIN): $(OWN_OBJS) $(REUSE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/sme_client.o: ../../../user/sme/client/sme_client.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/local_http.o: ../../ai-runtime/local/local_http.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_json_util.o: ../../ai-runtime/runtime/ai_json_util.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_types.o: ../../ai-runtime/runtime/ai_types.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

$(REUSE_DIR)/ai_netlink_client.o: ../../ai-runtime/runtime/netlink/ai_netlink_client.c
	@mkdir -p $(REUSE_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

../../../tests/services/event-stream/tests/$(INJECT): ../../../tests/services/event-stream/tests/ai_inject.c
	$(CC) $(CFLAGS) -o $@ $<

# T8 差分向量驱动：只链 writer 库（as_snappy + as_parquet + as_value
# ——L1 棒① v3 尾列/curated 镜像在 writer 内，仍零 aistreamd 依赖）
../../../tests/services/event-stream/tests/$(PQ_DUMP): ../../../tests/services/event-stream/tests/pq_dump.c $(OBJ_DIR)/as_snappy.o \
		  $(OBJ_DIR)/as_parquet.o $(OBJ_DIR)/as_value.o
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $^

# ---- 单测（对象除 aistreamd.o：tests 自带 main） ----

TESTS := test_quota test_ring test_conf test_event test_sme test_shutdown \
	 test_hotplug test_outcome test_parquet test_sense_redact \
	 test_decisions test_update_index_leak test_pq_atomic test_value
TEST_LIBS := $(filter-out $(OBJ_DIR)/aistreamd.o,$(OWN_OBJS)) $(REUSE_OBJS)

test: $(BIN) ../../../tests/services/event-stream/tests/$(INJECT) ../../../tests/services/event-stream/tests/$(PQ_DUMP) $(PQDUMP) $(TESTS:%=../../../tests/services/event-stream/tests/%)
	@set -e; fail=0; \
	for t in $(TESTS); do \
		if timeout 300 ./../../../tests/services/event-stream/tests/$$t > /tmp/as-$$t.log 2>&1; then \
			echo "PASS $$t"; \
		else \
			echo "FAIL $$t (see /tmp/as-$$t.log)"; fail=1; \
		fi \
	done; \
	if timeout 300 python3 ../../../tests/services/event-stream/tests/test_pqdump.py \
			> /tmp/as-test_pqdump.log 2>&1; then \
		echo "PASS test_pqdump"; \
	else \
		echo "FAIL test_pqdump (see /tmp/as-test_pqdump.log)"; \
		fail=1; \
	fi; \
	if timeout 300 python3 ../../../tests/services/event-stream/tests/test_pqwrite.py \
			> /tmp/as-test_pqwrite.log 2>&1; then \
		echo "PASS test_pqwrite"; \
	else \
		echo "FAIL test_pqwrite (see /tmp/as-test_pqwrite.log)"; \
		fail=1; \
	fi; \
	exit $$fail

../../../tests/services/event-stream/tests/test_%: ../../../tests/services/event-stream/tests/test_%.c $(TEST_LIBS)
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $< $(TEST_LIBS)

# LT-BUG-008 泄漏钻证：ASan/LSan 构建（零 leak 报告）；需 gcc libasan
ASAN_CFLAGS := -Wall -Wextra -Werror -std=c11 -O1 -g -fsanitize=address \
	       -fno-omit-frame-pointer

asan-leak: ../../../tests/services/event-stream/tests/test_update_index_leak_asan
	ASAN_OPTIONS=detect_leaks=1 ./../../../tests/services/event-stream/tests/test_update_index_leak_asan

# L1 棒①：as_parquet.c 引 as_value（v3 尾列/curated 镜像）——同编入
../../../tests/services/event-stream/tests/test_update_index_leak_asan: ../../../tests/services/event-stream/tests/test_update_index_leak.c \
				   as_parquet.c as_snappy.c as_value.c
	$(CC) $(ASAN_CFLAGS) $(INCLUDES) -o $@ ../../../tests/services/event-stream/tests/test_update_index_leak.c \
		as_parquet.c as_snappy.c as_value.c

clean:
	rm -rf $(OBJ_DIR) $(BIN) ../../../tests/services/event-stream/tests/$(INJECT) ../../../tests/services/event-stream/tests/$(PQ_DUMP) \
		../../../tests/services/event-stream/tests/test_update_index_leak_asan $(TESTS:%=../../../tests/services/event-stream/tests/%)

-include $(OWN_OBJS:.o=.d) $(REUSE_OBJS:.o=.d)
