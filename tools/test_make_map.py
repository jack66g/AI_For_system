#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""make_map.py 的自测：--catalog-check 模式（按 tests/README.md 的计数规则核对
tests/catalog.tsv）用 --git-list 注入假的入库路径清单，不建真 git 仓；
--checks/--compare 的红绿与「对照表未到位」拦截用自建的临时 fixture 仓（用完即删，
不碰任何在档仓）。夹具全部是临时目录里的假值；夹具布局照 GOV-07 搬动波的落位口径
（tools/mock_ollama.py 已随 moves-B12.tsv:5 迁为 tests/harness/mock_ollama.py）。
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
tests/harness/mock_ollama.py
"""

CATALOG_GREEN = (
    HEADER
    + "infra\ttests/Makefile\t1\tinfra\n"
    + "infra\ttests/README.md\t1\tinfra\n"
    + "infra\ttests/catalog.tsv\t1\tinfra\n"
    + "desktop\ttests/desktop/native\t3\tmodule\n"
    + "packaging\ttests/packaging\t1\tmodule\n"
    + "harness\ttests/harness/mock_ollama.py\t1\tstandalone\n"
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

# fixture-not-a-key：支撑文件只有一行注释，内容不参与 --checks 的程序判定
SUPPORT_NOTE = "# fixture layout support file (not a key)\n"

# 落位支撑件（与 make_map.py 的 MOVED_KEYS/MOVED_PATTERNS 对应；moved 布局必备）
SUPPORT_FILES = [
    "tests/harness/test_occ_database.c",
    "tests/ai-runtime/occ/tests/occ_norm.c", "tests/ai-runtime/occ/tests/occ_norm.h",
    "tests/ai-runtime/occ/tests/occ_reqbuild.c", "tests/ai-runtime/occ/tests/occ_smoke.c",
    "tests/ai-runtime/occ/tests/occ_ssereplay.c",
    "tests/ai-runtime/occ/tests/test_orch.c", "tests/ai-runtime/occ/tests/test_http_headers.c",
    "tests/ai-runtime/occ/tests/test_catalog.c",
    "tests/ai-runtime/occ/tests/desktop_drill.sh",
    "tests/ai-runtime/occ/tests/run_p_smoke.sh",
    "tests/ai-runtime/occ/tests/t9d_factory_gate.sh",
    "tests/services/event-stream/tests/ai_inject.c", "tests/services/event-stream/tests/pq_dump.c",
    "tests/services/tls-gateway/tests/gen_certs.sh",
    "tests/sme/service/tests/bench_phases_shim.c",
    "tests/sme/service/tests/bench_coldstart.py", "tests/sme/service/tests/bench_phases.py",
    "tests/sme/service/tests/test_factory_config.py",
    "tests/ai-runtime/sandbox/tests/qemu/w64-init.c",
    "tests/ai-runtime/sandbox/tests/run.sh", "tests/ai-runtime/sandbox/tests/userns.sh",
    "tests/ai-runtime/sandbox/tests/concurrency.sh",
    "tests/ai-runtime/sandbox/tests/qemu/w64-guest-test.sh",
    "tests/ai-runtime/sandbox/tests/qemu/w64-qemu-drill.sh",
    "tests/ai-runtime/sandbox/w42-sandbox-live-test.sh",
    "tests/ai-runtime/sandbox/qemu/w42-qemu-drill.sh",
    "tests/ai-runtime/sandbox/build_guest_initramfs.sh",
    "tests/ai-runtime/sandbox/qemu/w42-build-initramfs.sh",
    "tests/input-method/aikime/tests/140/aik_keys.c", "tests/input-method/aikime/tests/140/fbcat.c",
    "tests/input-method/aikime/tests/140/p55it.sh", "tests/input-method/aikime/tests/140/p55fin.sh",
    "tests/input-method/aikime/tests/140/p55diag.sh", "tests/input-method/aikime/tests/140/p55drop.sh",
    "tests/input-method/aikime/tests/140/p55off.sh",
    "tests/input-method/aikime/tests/mock_fbterm.cpp",
    "tests/services/aikctl/tests/test_audit.sh", "tests/services/aikctl/tests/test_console_v9.sh",
    "tests/services/aikctl/tests/test_factory_templates.sh", "tests/services/aikctl/tests/test_lang.sh",
    "tests/services/aikctl/tests/test_media_list.py", "tests/services/aikctl/tests/test_policy.sh",
    "tests/services/aikctl/tests/test_quota.sh", "tests/services/aikctl/tests/test_session.sh",
    "tests/services/aikctl/tests/test_store_ensure_dir.sh", "tests/services/aikctl/tests/test_user.sh",
    "tests/tools/tests/console-watch-test.sh",
    "tests/harness/mock_ollama.py",
    "tests/ai-runtime/executor/test_sandbox_stubs.c",
    "user/desktop/native/file_browser_test.h",
]

# 两个程序件（进 --checks 表）：一个 C 单元、一个 Python 测试
ALPHA_C = "static void check_basic(void) { }\nint main(void) { check_basic(); return 0; }\n"
BETA_PY = "def test_ok():\n    assert 1 == 1\n"


def unmoved_path(p):
    """moved 落位 → GOV-07 搬动前的旧位置（照抄规则的逆；只覆盖本夹具用到的件）。"""
    if p == "tests/harness/mock_ollama.py":
        return "tools/mock_ollama.py"
    if p == "tests/tools/tests/console-watch-test.sh":
        return "tools/tests/console-watch-test.sh"
    if p == "user/desktop/native/file_browser_test.h":
        return "tests/desktop/native/file_browser_test.h"
    if p == "tests/ai-runtime/executor/test_sandbox_stubs.c":
        return "user/ai-runtime/executor/test_sandbox_stubs.c"
    if p.startswith("tests/"):
        return "user/" + p[len("tests/"):]
    return p


def run_tool(*argv):
    return subprocess.run([sys.executable, "-I", "-X", "utf8", TOOL] + list(argv),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def write(dirname, name, text):
    p = os.path.join(dirname, name)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    return p


def run_git(cwd, *args):
    p = subprocess.run(["git", "-c", "core.autocrlf=false"] + list(args), cwd=cwd,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert p.returncode == 0, (args, p.stderr)
    return p.stdout


def make_fixture_repo(root, moved):
    """最小 fixture 仓：moved=True 摆搬完后的落位，False 摆搬前旧位置。"""
    os.makedirs(root)
    run_git(root, "init", "-q")
    for p in SUPPORT_FILES:
        write(root, p if moved else unmoved_path(p), SUPPORT_NOTE)
    write(root, "tests/unit/demo/test_alpha.c" if moved else "user/unit/demo/tests/test_alpha.c", ALPHA_C)
    write(root, "tests/services/demo/tests/test_beta.py" if moved else "user/services/demo/tests/test_beta.py", BETA_PY)
    run_git(root, "-c", "user.name=fixture", "-c", "user.email=fixture", "add", "-A")
    run_git(root, "-c", "user.name=fixture", "-c", "user.email=fixture",
            "commit", "-q", "-m", "fixture layout (not a real commit of any project)")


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


class ChecksCompareLayoutTest(unittest.TestCase):
    """--checks/--compare 的红绿与「对照表未到位」拦截（GOV-07 刷新口径）。"""

    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.moved = os.path.join(cls.tmp.name, "moved")
        cls.unmoved = os.path.join(cls.tmp.name, "unmoved")
        make_fixture_repo(cls.moved, moved=True)
        make_fixture_repo(cls.unmoved, moved=False)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_checks_block_on_unmoved_layout(self):
        # 还没搬的树：落位核对报「对照表未到位」退出 1，不崩、不误报通过、无裸栈
        p = run_tool("--checks", "--repo", self.unmoved)
        self.assertEqual(p.returncode, 1, p.stdout + p.stderr)
        out = p.stdout.decode("utf-8")
        self.assertIn("对照表未到位", out)
        self.assertIn("tests/harness/test_occ_database.c", out)  # 缺失键=落位路径（截断头部第一项）
        self.assertNotIn(b"Traceback", p.stderr)

    def test_checks_and_compare_green_on_moved_layout(self):
        # 搬完后的树：--checks 存底稿退出 0（两个程序件）；--compare 对底稿退出 0（全同）
        p = run_tool("--checks", "--repo", self.moved)
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        table = p.stdout.decode("utf-8")
        self.assertIn("test_alpha.c", table)
        self.assertIn("test_beta.py", table)
        base = os.path.join(self.tmp.name, "checks-base.tsv")
        with open(base, "w", encoding="utf-8", newline="\n") as f:
            f.write(table)
        q = run_tool("--compare", base, "--repo", self.moved, "--rev", "HEAD")
        self.assertEqual(q.returncode, 0, q.stdout + q.stderr)
        self.assertIn("相同 2", q.stdout.decode("utf-8"))

    def test_compare_flags_changed_content(self):
        # 同一 basename 的件内容变了（多一个检查点）：--compare 报「不同」退出 1，不崩
        p = run_tool("--checks", "--repo", self.moved)
        base = os.path.join(self.tmp.name, "checks-base2.tsv")
        with open(base, "wb") as f:
            f.write(p.stdout)
        write(self.moved, "tests/unit/demo/test_alpha.c",
              ALPHA_C + "static void check_more(void) { check_basic(); }\n")
        run_git(self.moved, "-c", "user.name=fixture", "-c", "user.email=fixture",
                "commit", "-q", "-a", "-m", "fixture content change")
        q = run_tool("--compare", base, "--repo", self.moved, "--rev", "HEAD")
        self.assertEqual(q.returncode, 1, q.stdout + q.stderr)
        self.assertIn("不同", q.stdout.decode("utf-8"))
        self.assertNotIn(b"Traceback", q.stderr)


if __name__ == "__main__":
    unittest.main()
