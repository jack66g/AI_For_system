#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""make_map.py 的自测：只测 --catalog-check 模式（按 tests/README.md 的计数规则核对
tests/catalog.tsv）。用 --git-list 注入假的入库路径清单，不建真 git 仓；
夹具全部是临时目录里的假值。地图生成四个模式（--check/--checks/--compare/--debug）
的判定规则不在本文件里，这里不覆盖它们。
"""
import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "make_map.py")

HEADER = "domain\tpath\ttracked_items\tkind\n"

LIST_GREEN = """\
# 假清单：每行一个入库路径，井号开头是注释
tests/Makefile
tests/README.md
tests/catalog.tsv
tests/desktop/native/test_one.c
tests/desktop/native/test_two.c
tests/desktop/native/data.tsv
tests/packaging/test_x.sh
tools/mock_ollama.py
"""

CATALOG_GREEN = (
    HEADER
    + "infra\ttests/Makefile\t1\tinfra\n"
    + "infra\ttests/README.md\t1\tinfra\n"
    + "infra\ttests/catalog.tsv\t1\tinfra\n"
    + "desktop\ttests/desktop/native\t3\tmodule\n"
    + "packaging\ttests/packaging\t1\tmodule\n"
    + "tools\ttools/mock_ollama.py\t1\tstandalone\n"
)

LIST_RED1 = """\
tests/Makefile
tests/README.md
tests/catalog.tsv
tests/desktop/native/test_one.c
tests/desktop/native/test_two.c
tests/desktop/native/test_three.c
"""

CATALOG_RED1 = (
    HEADER
    + "infra\ttests/Makefile\t1\tinfra\n"
    + "infra\ttests/README.md\t1\tinfra\n"
    + "infra\ttests/catalog.tsv\t1\tinfra\n"
    + "desktop\ttests/desktop/native\t2\tmodule\n"
)

# 目录行记 2 对实际 2 相符，但 packaging 下的文件没有任何一行登记：只漏盖，无行差值
LIST_RED2 = """\
tests/Makefile
tests/README.md
tests/catalog.tsv
tests/desktop/native/test_one.c
tests/desktop/native/test_two.c
tests/packaging/test_x.sh
"""

CATALOG_RED2 = (
    HEADER
    + "infra\ttests/Makefile\t1\tinfra\n"
    + "infra\ttests/README.md\t1\tinfra\n"
    + "infra\ttests/catalog.tsv\t1\tinfra\n"
    + "desktop\ttests/desktop/native\t2\tmodule\n"
)


def run_tool(*argv):
    return subprocess.run([sys.executable, "-I", "-X", "utf8", TOOL] + list(argv),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def write(dirname, name, text):
    p = os.path.join(dirname, name)
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    return p


class CatalogCheckTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = self.tmp.name

    def tearDown(self):
        self.tmp.cleanup()

    def test_row_count_mismatch_exits_1(self):
        # 目录行记 2、注入清单给该目录 3 件：退出 1，差值行报行号、路径与两个数
        lst = write(self.dir, "list.tsv", LIST_RED1)
        cat = write(self.dir, "catalog.tsv", CATALOG_RED1)
        p = run_tool("--catalog-check", cat, "--git-list", lst)
        self.assertEqual(p.returncode, 1, p.stdout + p.stderr)
        out = p.stdout.decode("utf-8")
        self.assertIn("tests/desktop/native", out)
        self.assertIn("登记 2 实际 3", out)

    def test_uncovered_file_exits_1(self):
        # tests/ 下有一件不在任何行的盖住范围：退出 1，漏盖清单含它
        lst = write(self.dir, "list.tsv", LIST_RED2)
        cat = write(self.dir, "catalog.tsv", CATALOG_RED2)
        p = run_tool("--catalog-check", cat, "--git-list", lst)
        self.assertEqual(p.returncode, 1, p.stdout + p.stderr)
        out = p.stdout.decode("utf-8")
        self.assertIn("tests/packaging/test_x.sh", out)
        self.assertIn("漏盖", out)
        # 该例没有行差值：desktop 行记 3 对实际 3 相符
        self.assertNotIn("件数不符", out)

    def test_all_matching_exits_0(self):
        # 行数全对、覆盖恰尽：退出 0，输出没有差值节
        lst = write(self.dir, "list.tsv", LIST_GREEN)
        cat = write(self.dir, "catalog.tsv", CATALOG_GREEN)
        p = run_tool("--catalog-check", cat, "--git-list", lst)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        out = p.stdout.decode("utf-8")
        self.assertNotIn("件数不符", out)
        self.assertNotIn("漏盖", out)
        self.assertNotIn("多盖", out)

    def test_missing_catalog_file_exits_2(self):
        # 给的 catalog 路径不存在：用法错误退出 2，不与「核对发现不符」的退出 1 混
        lst = write(self.dir, "list.tsv", LIST_GREEN)
        p = run_tool("--catalog-check", os.path.join(self.dir, "no-such.tsv"), "--git-list", lst)
        self.assertEqual(p.returncode, 2, p.stdout + p.stderr)

    def test_non_utf8_inputs_exit_2(self):
        # 注入清单或 catalog 含非 UTF-8 字节：用法错误退出 2，报一句「不是 UTF-8 文本」加路径，
        # 不与「核对发现不符」的退出 1 混，也不抛裸栈
        lst = os.path.join(self.dir, "bad-list.txt")
        with open(lst, "wb") as f:
            f.write(b"tests/Makefile\n\xff\xfe-not-utf8\n")
        cat = write(self.dir, "catalog.tsv", CATALOG_GREEN)
        p = run_tool("--catalog-check", cat, "--git-list", lst)
        self.assertEqual(p.returncode, 2, p.stdout + p.stderr)
        self.assertIn("不是 UTF-8 文本".encode("utf-8"), p.stderr)
        bad_cat = os.path.join(self.dir, "bad-cat.tsv")
        with open(bad_cat, "wb") as f:
            f.write(b"domain\tpath\ttracked_items\tkind\ntests\ttests\t1\tmodule\n\xff\xfe-not-utf8\n")
        ok_lst = write(self.dir, "ok-list.txt", "tests/Makefile\n")
        p = run_tool("--catalog-check", bad_cat, "--git-list", ok_lst)
        self.assertEqual(p.returncode, 2, p.stdout + p.stderr)
        self.assertIn("不是 UTF-8 文本".encode("utf-8"), p.stderr)

    def test_bad_catalog_rows_exit_1(self):
        # catalog 里有不是制表符四列的坏行：单独报一节「清单坏行」（只报行号）并退出 1，
        # 不静默跳过、不把坏行算成漏盖
        lst = write(self.dir, "list.tsv", "tests/Makefile\n")
        cat = write(self.dir, "catalog.tsv",
                    HEADER + "infra\ttests/Makefile\t1\tinfra\njust-one-column\n")
        p = run_tool("--catalog-check", cat, "--git-list", lst)
        self.assertEqual(p.returncode, 1, p.stdout + p.stderr)
        out = p.stdout.decode("utf-8")
        self.assertIn("坏行", out)
        self.assertIn("第3行", out)
        self.assertNotIn("漏盖", out)


if __name__ == "__main__":
    unittest.main()
