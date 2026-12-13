# SPDX-License-Identifier: GPL-2.0
#
# user/sme/engine/Makefile - T4a SME Engine 核心静态库 + 自测
#
# 依赖 L1 既有静态库（本目录不改它们）：smeconfig / retrieval / space /
# store，以及 zlib + libm。库不存在时按依赖顺序递归构建；构建串行：本
# 目录显式 .NOTPARALLEL，子 make 也带 -j1。
#
#   make -C user/sme/engine -j1 all      # 产出 libaikengine.a
#   make -C user/sme/engine -j1 test     # 构建并运行 test_engine + test_dynamics
#   make -C user/sme/engine -j1 clean all test
#
# T4e-E1-B：新增 ../../../tests/sme/engine/tests/test_dynamics（consolidation/compression 差分测试，
# 数据走 $AIK_PARITY_VECTORS，默认 $HOME/aikernel-longterm/parity/vectors）。

.NOTPARALLEL:

.DEFAULT_GOAL := all

CC ?= cc
AR ?= ar
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -I../../../user/shared/include
LDLIBS := -lz -lm

STORE_LIB := ../../shared/storage/libaikstore.a
SPACE_LIB := ../space/libaikspace.a
RETR_LIB := ../retrieval/libaikretrieval.a
SME_LIB := ../config/libaiksmeconfig.a
LIB := libaikengine.a
OBJS := engine.o memory.o
TESTS := ../../../tests/sme/engine/tests/test_engine ../../../tests/sme/engine/tests/test_dynamics ../../../tests/sme/engine/tests/test_rebuild \
	../../../tests/sme/engine/tests/test_wal_engine ../../../tests/sme/engine/tests/test_mem09

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

engine.o: engine.c ../../../user/shared/include/engine/engine.h \
	../../../user/shared/include/memory/embed_hash.h ../../../user/shared/include/retrieval/ranker.h \
	../../../user/shared/include/retrieval/retriever.h ../../../user/shared/include/retrieval/text.h \
	../../../user/shared/include/space/space.h \
	../../../user/shared/include/store/store_json.h ../../../user/shared/include/store/store_npz.h \
	../../../user/shared/include/store/store_snapshot.h ../../../user/shared/include/store/store_wal.h
	$(CC) $(CFLAGS) -c -o $@ engine.c

memory.o: memory.c ../../../user/shared/include/engine/engine.h ../../../user/shared/include/store/store_json.h
	$(CC) $(CFLAGS) -c -o $@ memory.c

# 依赖库：总是交给子 make 判定是否重建（避免手写的过期判断）
$(STORE_LIB): FORCE
	$(MAKE) -C ../../shared/storage -j1 all

$(SPACE_LIB): $(STORE_LIB) FORCE
	$(MAKE) -C ../space -j1 all

$(RETR_LIB): $(SPACE_LIB) $(STORE_LIB) FORCE
	$(MAKE) -C ../retrieval -j1 all

$(SME_LIB): $(STORE_LIB) FORCE
	$(MAKE) -C ../config -j1 all

../../../tests/sme/engine/tests/test_engine: ../../../tests/sme/engine/tests/test_engine.c $(LIB) $(SME_LIB) $(RETR_LIB) \
	$(SPACE_LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/engine/tests/test_engine.c $(LIB) $(SME_LIB) \
		$(RETR_LIB) $(SPACE_LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/engine/tests/test_dynamics: ../../../tests/sme/engine/tests/test_dynamics.c $(LIB) $(SME_LIB) $(RETR_LIB) \
	$(SPACE_LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/engine/tests/test_dynamics.c $(LIB) $(SME_LIB) \
		$(RETR_LIB) $(SPACE_LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/engine/tests/test_rebuild: ../../../tests/sme/engine/tests/test_rebuild.c $(LIB) $(SME_LIB) $(RETR_LIB) \
	$(SPACE_LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/engine/tests/test_rebuild.c $(LIB) $(SME_LIB) \
		$(RETR_LIB) $(SPACE_LIB) $(STORE_LIB) $(LDLIBS)

# T4e-D：Engine WAL 接线（file backend / fsync / 恢复 / checkpoint；
# 向量走 $AIK_PARITY_VECTORS，默认 $HOME/aikernel-longterm/parity/vectors）
../../../tests/sme/engine/tests/test_wal_engine: ../../../tests/sme/engine/tests/test_wal_engine.c $(LIB) $(SME_LIB) $(RETR_LIB) \
	$(SPACE_LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/engine/tests/test_wal_engine.c $(LIB) $(SME_LIB) \
		$(RETR_LIB) $(SPACE_LIB) $(STORE_LIB) $(LDLIBS)

# MEM-09：记忆表 id 索引与装载路径的线性性（数据自合成，不需要对照向量）
../../../tests/sme/engine/tests/test_mem09: ../../../tests/sme/engine/tests/test_mem09.c $(LIB) $(SME_LIB) $(RETR_LIB) \
	$(SPACE_LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/engine/tests/test_mem09.c $(LIB) $(SME_LIB) \
		$(RETR_LIB) $(SPACE_LIB) $(STORE_LIB) $(LDLIBS)

test: $(TESTS)
	cd ../../../tests/sme/engine/ && ./tests/test_mem09
	cd ../../../tests/sme/engine/ && ./tests/test_engine
	cd ../../../tests/sme/engine/ && ./tests/test_dynamics
	cd ../../../tests/sme/engine/ && ./tests/test_rebuild
	cd ../../../tests/sme/engine/ && ./tests/test_wal_engine

# T4e-E1-B：consolidation/compression 差分测试（数据默认
# $HOME/aikernel-longterm/parity/vectors）
test-dynamics: $(TESTS)
	cd ../../../tests/sme/engine/ && ./tests/test_dynamics

clean:
	rm -f $(OBJS) $(LIB) $(TESTS)

FORCE:

.PHONY: all test test-dynamics clean FORCE
