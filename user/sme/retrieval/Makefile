# SPDX-License-Identifier: GPL-2.0
#
# user/sme/retrieval/Makefile - T3a 检索层静态库 + 自测
#
# 本目录自成一体（T4 再接入仓库既有构建；user/ai-runtime/Makefile、tests/、
# store/ 均不改）。读向量需要 T2 的 libaikstore.a 与 zlib；库不存在时
# 先 `make -C ../../shared/storage -j1 all`。构建串行：本目录显式 .NOTPARALLEL。
#
#   make -C user/sme/retrieval -j1 all      # 产出 libaikretrieval.a
#   make -C user/sme/retrieval -j1 test     # 构建并依次跑三个自测
#   make -C user/sme/retrieval -j1 clean all test

.NOTPARALLEL:

.DEFAULT_GOAL := all

CC ?= cc
AR ?= ar
# CTOPO2 棒2: unicode.h/blake2b.h 已提升 include/memory/（撤棒1例外 -I../client）
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -I../../../user/shared/include
LDLIBS := -lz -lm

STORE_LIB := ../../shared/storage/libaikstore.a
LIB := libaikretrieval.a
OBJS := text.o bm25.o embed_hash.o blake2b.o unicode.o ranker.o ppr.o retriever.o
TESTS := ../../../tests/sme/retrieval/tests/test_embed_hash ../../../tests/sme/retrieval/tests/test_text ../../../tests/sme/retrieval/tests/test_bm25 ../../../tests/sme/retrieval/tests/test_ranker ../../../tests/sme/retrieval/tests/test_ppr ../../../tests/sme/retrieval/tests/test_retrieval

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

text.o: text.c ../../../user/shared/include/retrieval/text.h ../../../user/shared/include/memory/unicode.h
	$(CC) $(CFLAGS) -c -o $@ text.c

bm25.o: bm25.c ../../../user/shared/include/retrieval/bm25.h ../../../user/shared/include/retrieval/text.h
	$(CC) $(CFLAGS) -c -o $@ bm25.c

embed_hash.o: ../client/embed_hash.c ../../../user/shared/include/memory/embed_hash.h \
	../../../user/shared/include/memory/blake2b.h ../../../user/shared/include/memory/unicode.h
	$(CC) $(CFLAGS) -c -o $@ ../client/embed_hash.c

blake2b.o: ../client/blake2b.c ../../../user/shared/include/memory/blake2b.h \
	../../../user/shared/include/memory/embed_hash.h
	$(CC) $(CFLAGS) -c -o $@ ../client/blake2b.c

unicode.o: ../client/unicode.c ../../../user/shared/include/memory/unicode.h \
	../client/unicode_lower_table.h
	$(CC) $(CFLAGS) -c -o $@ ../client/unicode.c

ranker.o: ranker.c ../../../user/shared/include/retrieval/ranker.h ../../../user/shared/include/store/store_json.h
	$(CC) $(CFLAGS) -c -o $@ ranker.c

ppr.o: ppr.c ../../../user/shared/include/retrieval/ppr.h
	$(CC) $(CFLAGS) -c -o $@ ppr.c

retriever.o: retriever.c ../../../user/shared/include/retrieval/retriever.h \
	../../../user/shared/include/retrieval/ranker.h ../../../user/shared/include/retrieval/bm25.h \
	../../../user/shared/include/retrieval/text.h ../../../user/shared/include/retrieval/ppr.h \
	../../../user/shared/include/space/space.h ../../../user/shared/include/store/store_json.h
	$(CC) $(CFLAGS) -c -o $@ retriever.c

$(STORE_LIB):
	$(MAKE) -C ../../shared/storage -j1 all

../../../tests/sme/retrieval/tests/test_embed_hash: ../../../tests/sme/retrieval/tests/test_embed_hash.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_embed_hash.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/retrieval/tests/test_text: ../../../tests/sme/retrieval/tests/test_text.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_text.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/retrieval/tests/test_bm25: ../../../tests/sme/retrieval/tests/test_bm25.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_bm25.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/retrieval/tests/test_ranker: ../../../tests/sme/retrieval/tests/test_ranker.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_ranker.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/retrieval/tests/test_ppr: ../../../tests/sme/retrieval/tests/test_ppr.c $(LIB) $(STORE_LIB)
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_ppr.c $(LIB) $(STORE_LIB) $(LDLIBS)

../../../tests/sme/retrieval/tests/test_retrieval: ../../../tests/sme/retrieval/tests/test_retrieval.c $(LIB) $(STORE_LIB) \
	../space/libaikspace.a
	$(CC) $(CFLAGS) -o $@ ../../../tests/sme/retrieval/tests/test_retrieval.c ../space/libaikspace.a $(LIB) $(STORE_LIB) $(LDLIBS)

test: $(TESTS)
	../../../tests/sme/retrieval/tests/test_embed_hash
	../../../tests/sme/retrieval/tests/test_text
	../../../tests/sme/retrieval/tests/test_bm25
	../../../tests/sme/retrieval/tests/test_ranker
	../../../tests/sme/retrieval/tests/test_ppr
	../../../tests/sme/retrieval/tests/test_retrieval

clean:
	rm -f $(OBJS) $(LIB) $(TESTS)

.PHONY: all test clean
