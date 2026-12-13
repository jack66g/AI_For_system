# SPDX-License-Identifier: GPL-2.0
#
# user/sme/space/Makefile - T3b Region 几何 + Space 生命周期静态库 + 自测
#
# 本目录自成一体（T4 再接入仓库既有构建；store/、retrieval/、memory/ 均
# 不改）。读向量需要 T2 的 libaikstore.a 与 zlib；库不存在时先
# `make -C ../../shared/storage -j1 all`。构建串行：本目录显式 .NOTPARALLEL。
#
#   make -C user/sme/space -j1 all      # 产出 libaikspace.a
#   make -C user/sme/space -j1 test     # 构建并运行 ../../../tests/sme/space/tests/test_space、
#                                       # ../../../tests/sme/space/tests/test_space_load
#   make -C user/sme/space -j1 clean all test

.NOTPARALLEL:

.DEFAULT_GOAL := all

CC ?= cc
AR ?= ar
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -I../../../user/shared/include
LDLIBS := -lz -lm

STORE_LIB := ../../shared/storage/libaikstore.a
LIB := libaikspace.a
OBJS := region.o space.o space_load.o
TESTS := ../../../tests/sme/space/tests/test_space ../../../tests/sme/space/tests/test_space_load

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

region.o: region.c ../../../user/shared/include/space/region.h
	$(CC) $(CFLAGS) -c -o $@ region.c

space.o: space.c ../../../user/shared/include/space/space.h ../../../user/shared/include/space/region.h \
	 space_internal.h
	$(CC) $(CFLAGS) -c -o $@ space.c

space_load.o: space_load.c space_internal.h ../../../user/shared/include/space/space.h \
	 ../../../user/shared/include/space/region.h ../../../user/shared/include/store/store_json.h
	$(CC) $(CFLAGS) -c -o $@ space_load.c

$(STORE_LIB):
	$(MAKE) -C ../../shared/storage -j1 all

../../../tests/sme/space/tests/test_space: ../../../tests/sme/space/tests/test_space.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/space/tests/test_space.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/space/tests/test_space_load: ../../../tests/sme/space/tests/test_space_load.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/space/tests/test_space_load.c $(LIB) $(STORE_LIB) $(LDLIBS)

test: $(TESTS)
	../../../tests/sme/space/tests/test_space
	../../../tests/sme/space/tests/test_space_load

clean:
	rm -f $(OBJS) $(LIB) $(TESTS)

.PHONY: all test clean
