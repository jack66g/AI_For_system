#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
test_check_commits.py - tools/check_commits.py 的自检

来历与口径
----------
适配自 2026-12-13 全量检查提前段的治理工作区自测（fc02-tool/selftest.py）：
端到端案例表逐案保留，运行方式从「子进程调脚本」改为「按文件路径导入
tools/check_commits.py 后进程内调 main()」；另加直测规则函数的一组小案
与「脚本本体独立运行」的烟测案。

测什么
------
  1. 端到端（临时演练仓 git init，红绿成对，每案范围＝上一笔..当前笔）：
     标题前缀（未知前缀报 register／合法前缀过）、标题工单代号、Docs
     标记行（缺失、多于一行、缺 em dash、路径不在本笔清单、none 却改
     文档）、档位三档各一绿（全量／两道门＋新工具自测／顶层清单单独
     一笔）加混合与未登记路径两案。断言：绿案 fail=0 register=0 且
     --enforce 退出 0；红案报告里出现预期 severe 规则且 --enforce 退出 1；
     档位绿案另核分类值。
  2. 直测规则函数（不建仓）：check_title（合法／未知前缀／工单代号／
     路线名／非 ASCII）、check_docs_lines（两种合法形态、缺失、历史笔
     豁免、两行、缺 em dash、空原因、none 却改文档、路径不在清单）、
     classify_paths（三档、混合、清单混笔、未登记、空清单）、
     check_commit（合法提交整体干净）。
  3. 脚本本体烟测（子进程）：--show-categories 可独立运行；草稿模式
     --enforce 绿退 0、红退 1（验「仓内独立可运行」与退出码语义）。

夹具纪律
--------
夹具值全假：git 身份用 fixture／fixture-no-mail（不带 @ 形状）；标题、
路径、说明全部编造；不含任何会被形状门命中的字面量。演练仓与说明文件
目录建在系统临时目录、跑完自删；本测试不向仓内写任何文件。

用法
----
  python -I -B -X utf8 tests/tools/test_check_commits.py
      缺省被测工具＝按本文件自身位置上两级定位仓根的 tools/check_commits.py
  python -I -B -X utf8 tests/tools/test_check_commits.py <工具文件路径>
      显式指定被测工具（供「改之前红」对照：把改坏的副本喂进来，本套
      必须红）

退出码：0 全过；1 有失败。不联网、不连任何主机，只写系统临时目录。
"""
import contextlib
import importlib.util
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DEFAULT_TOOL = os.path.join(REPO, "tools", "check_commits.py")
TOOL_PATH = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_TOOL


def load_tool(path):
    """按文件路径加载被测工具（-I 隔离模式下无包上下文也能装）。"""
    if not os.path.isfile(path):
        sys.stderr.write("被测工具不存在: %s\n" % path)
        sys.exit(2)
    spec = importlib.util.spec_from_file_location("check_commits_under_test", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


CC = load_tool(TOOL_PATH)


def run_tool(argv):
    """进程内跑被测工具的 main()：返回 (退出码, 标准输出全文)。"""
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        rc = CC.main(list(argv))
    return rc, out.getvalue()


def run_script(args):
    """子进程跑被测工具脚本本体（退出码语义与「仓内独立可运行」）。"""
    proc = subprocess.run(
        [sys.executable, "-I", "-B", "-X", "utf8", TOOL_PATH] + list(args),
        stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return (proc.returncode,
            proc.stdout.decode("utf-8", "replace"),
            proc.stderr.decode("utf-8", "replace"))


# 端到端案例表（适配自治理工作区自测，逐案保留；em dash 缺失案为新加）。
# 案例元组：(名字, 期望 severe:rule 或 None, 期望 tier 或 None,
#           改动文件{仓内相对路径: 内容}, 提交说明全文)
CASES = [
    ("prefix-red", "register:title-prefix-unknown", None,
     {"tools/x.py": "helper = 1\n"},
     "feat: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("prefix-green", None, None,
     {"tools/x.py": "helper = 2\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("workorder-red", "fail:title-workorder", None,
     {"tools/x.py": "helper = 3\n"},
     "tools: gov01b-02 add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("workorder-green", None, None,
     {"tools/x.py": "helper = 4\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("missing-docs-red", "fail:docs-line", None,
     {"tools/x.py": "helper = 5\n"},
     "tools: add a helper\n\nA small helper with no doc line at all.\n"),
    ("missing-docs-green", None, None,
     {"tools/x.py": "helper = 6\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("emdash-red", "fail:docs-form", None,
     {"tools/x.py": "helper = 7\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py names it without the dash\n"),
    ("two-docs-red", "fail:docs-line", None,
     {"tools/x.py": "helper = 8\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\nDocs: tools/x.py — names it twice\n"),
    ("two-docs-green", None, None,
     {"tools/x.py": "helper = 9\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("path-mismatch-red", "fail:docs-path", None,
     {"tools/x.py": "helper = 10\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: docs/other.md — names a file this commit does not change\n"),
    ("path-mismatch-green", None, None,
     {"tools/x.py": "helper = 11\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"),
    ("none-but-docs-red", "fail:docs-none-but-docs", None,
     {"docs/guide.md": "guide line\n"},
     "docs: the guide gains a line\n\nOne line moves.\n\nDocs: none — no docs touched\n"),
    ("none-but-docs-green", None, None,
     {"tools/x.py": "helper = 12\n"},
     "tools: add a helper\n\nA small helper.\n\nDocs: none — tool code only\n"),
    ("tier-full-green", None, "tier-full",
     {"tests/probe.py": "probe = 1\n", "user/app.c": "int main(void){return 0;}\n"},
     "tests: the probe seeds a product file\n\nBoth sides move.\n\nDocs: none — code and tests only\n"),
    ("tier-two-gates-green", None, "tier-two-gates",
     {"docs/guide.md": "guide line 2\n", "tools/lint.py": "lint = 1\n"},
     "docs: the guide names the new lint tool\n\nOne guide line and its tool.\n\n"
     "Docs: docs/guide.md, tools/lint.py — names both changed files\n"),
    ("tier-manifest-green", None, "tier-manifest",
     {"MANIFEST.sha256": "generated list placeholder\n"},
     "build: the top-level list catches up\n\nRegenerated on its own.\n\nDocs: none — generated list only\n"),
    ("tier-mixed-green", None, "tier-full",
     {"tools/x.py": "helper = 13\n", "user/app.c": "int main(void){return 1;}\n"},
     "tools: the helper drives a product call\n\nTool plus product file.\n\nDocs: none — code and tool only\n"),
    ("tier-unknown", "register:tier-unknown", None,
     {"data/blob.bin": "opaque payload\n"},
     "tools: add an opaque data file\n\nAn unknown path class.\n\nDocs: none — data file only\n"),
]


class RehearsalBase(unittest.TestCase):
    """临时演练仓（类级共享一只仓，每案范围＝上一笔..当前笔；跑完自删）。"""

    @classmethod
    def setUpClass(cls):
        cls.repo = tempfile.mkdtemp(prefix="cck-selftest-repo-")
        cls.msgs = tempfile.mkdtemp(prefix="cck-selftest-msgs-")
        cls.msgfile = os.path.join(cls.msgs, "msg.txt")
        code, err = cls.git("init", "-q", cls.repo)
        if code != 0:
            raise AssertionError("git init 失败: %s" % err)
        cls.git("-C", cls.repo, "config", "user.name", "fixture")
        cls.git("-C", cls.repo, "config", "user.email", "fixture-no-mail")
        cls.put(os.path.join(cls.repo, "baseline.txt"), "baseline\n")
        cls.write_msg("baseline\n")
        cls.git("-C", cls.repo, "add", "baseline.txt")
        code, err = cls.git("-C", cls.repo, "commit", "-q", "-F", cls.msgfile)
        if code != 0:
            raise AssertionError("基线提交失败: %s" % err)
        cls.prev = cls.head()

    @classmethod
    def tearDownClass(cls):
        # 演练仓与说明文件目录都是本测试自建的，跑完删除
        shutil.rmtree(cls.repo, ignore_errors=True)
        shutil.rmtree(cls.msgs, ignore_errors=True)

    @staticmethod
    def git(*args):
        proc = subprocess.run(["git"] + list(args),
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return proc.returncode, proc.stderr.decode("utf-8", "replace")

    @staticmethod
    def put(path, text):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)

    @classmethod
    def write_msg(cls, text):
        # 提交说明文件放演练仓之外，避免它自己变成被提交的改动路径
        cls.put(cls.msgfile, text)

    @classmethod
    def head(cls):
        proc = subprocess.run(["git", "-C", cls.repo, "rev-parse", "HEAD"],
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        return proc.stdout.decode("ascii", "replace").strip()

    @classmethod
    def commit_case(cls, files, message):
        for rel, content in files.items():
            cls.put(os.path.join(cls.repo, rel.replace("/", os.sep)), content)
        cls.write_msg(message)
        code, err = cls.git("-C", cls.repo, "add", "-A")
        if code != 0:
            raise AssertionError("git add 失败: %s" % err)
        code, err = cls.git("-C", cls.repo, "commit", "-q", "-F", cls.msgfile)
        if code != 0:
            raise AssertionError("git commit 失败: %s" % err)
        sha = cls.head()
        rng = "%s..%s" % (cls.prev, sha)
        cls.prev = sha
        return rng

    def case_check(self, name, expect, expect_tier, files, message):
        """提交一案，报告式核对 issues、enforce 核对退出码、绿案核档位。"""
        rng = self.commit_case(files, message)
        rc, out = run_tool(["--repo", self.repo, "--range", rng, "--json"])
        self.assertEqual(rc, 0, "%s: 报告式退出 %d: %s" % (name, rc, out))
        data = json.loads(out)
        self.assertEqual(len(data["results"]), 1, name)
        r = data["results"][0]
        got = ["%s:%s" % (i["severity"], i["rule"]) for i in r["issues"]]
        rc_enf, _ = run_tool(["--repo", self.repo, "--range", rng, "--enforce"])
        if expect is None:
            self.assertEqual(got, [], "%s: 期望干净，实得 %s" % (name, got))
            self.assertEqual(rc_enf, 0, "%s: 绿案 enforce 应退 0" % name)
        else:
            self.assertIn(expect, got,
                          "%s: 期望 %s，实得 %s" % (name, expect, got))
            self.assertEqual(rc_enf, 1, "%s: 红案 enforce 应退 1" % name)
        if expect_tier is not None:
            self.assertEqual(r["tier"], expect_tier,
                             "%s: 档位期望 %s，实得 %s" % (name, expect_tier, r["tier"]))


def _make_case_test(case):
    def test_case(self):
        self.case_check(*case)
    test_case.__doc__ = "案例 %s" % case[0]
    return test_case


class EndToEnd(RehearsalBase):
    """演练仓端到端：案例表逐案一个测试（红案抓规则、绿案干净、档位核对）。"""


for _case in CASES:
    setattr(EndToEnd, "test_case_%s" % _case[0].replace("-", "_"),
            _make_case_test(_case))


class RuleFunctions(unittest.TestCase):
    """直测规则函数（不建仓）：标题、Docs 标记行、档位分类、整笔合成。"""

    # ---- 标题（规矩 1） ----
    def test_title_legal(self):
        self.assertEqual(CC.check_title("tools: add a helper"), [])

    def test_title_unknown_prefix_register(self):
        got = CC.check_title("feat: add a helper")
        self.assertEqual([(i["severity"], i["rule"]) for i in got],
                         [("register", "title-prefix-unknown")])

    def test_title_workorder_fail(self):
        got = CC.check_title("tools: gov01b-02 add a helper")
        self.assertEqual([(i["severity"], i["rule"]) for i in got],
                         [("fail", "title-workorder")])

    def test_title_route_fail(self):
        got = CC.check_title("tools: the gui-refresh helper")
        self.assertEqual([(i["severity"], i["rule"]) for i in got],
                         [("fail", "title-route")])

    def test_title_nonascii_fail(self):
        got = CC.check_title("tools: add a helper 助手")
        self.assertIn(("fail", "title-ascii"),
                      [(i["severity"], i["rule"]) for i in got])

    # ---- Docs 标记行（规矩 2） ----
    def test_docs_legal_path_form(self):
        msg = "tools: add a helper\n\nBody.\n\nDocs: tools/x.py — names it\n"
        self.assertEqual(CC.check_docs_lines(msg, ["tools/x.py"], False), [])

    def test_docs_legal_two_paths(self):
        msg = ("docs: the guide names the tool\n\nBody.\n\n"
               "Docs: docs/g.md, tools/lint.py — names both\n")
        self.assertEqual(CC.check_docs_lines(msg, ["docs/g.md", "tools/lint.py"],
                                            False), [])

    def test_docs_legal_none_form(self):
        msg = "tools: add a helper\n\nBody.\n\nDocs: none — tool code only\n"
        self.assertEqual(CC.check_docs_lines(msg, ["tools/x.py"], False), [])

    def test_docs_missing_fail(self):
        msg = "tools: add a helper\n\nNo docs line.\n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], False)],
                         [("fail", "docs-line")])

    def test_docs_missing_expected_for_historic(self):
        msg = "tools: add a helper\n\nNo docs line.\n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], True)],
                         [("expected", "docs-line")])

    def test_docs_two_lines_fail(self):
        msg = ("tools: add a helper\n\nBody.\n\nDocs: tools/x.py — names it\n"
               "Docs: tools/x.py — names it twice\n")
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], False)],
                         [("fail", "docs-line")])

    def test_docs_missing_emdash_fail(self):
        msg = "tools: add a helper\n\nBody.\n\nDocs: tools/x.py names it\n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], False)],
                         [("fail", "docs-form")])

    def test_docs_empty_reason_fail(self):
        msg = "tools: add a helper\n\nBody.\n\nDocs: tools/x.py —   \n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], False)],
                         [("fail", "docs-form")])

    def test_docs_none_but_docs_fail(self):
        msg = "docs: the guide gains a line\n\nBody.\n\nDocs: none — no docs touched\n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["docs/guide.md"], False)],
                         [("fail", "docs-none-but-docs")])

    def test_docs_path_not_in_changed_fail(self):
        msg = "tools: add a helper\n\nBody.\n\nDocs: docs/other.md — another file\n"
        self.assertEqual([(i["severity"], i["rule"]) for i in
                          CC.check_docs_lines(msg, ["tools/x.py"], False)],
                         [("fail", "docs-path")])

    # ---- 档位分类（规矩 3） ----
    def test_tier_full(self):
        tier, _trig, issues = CC.classify_paths(["user/app.c"])
        self.assertEqual(tier, "tier-full")
        self.assertEqual(issues, [])
        self.assertEqual(CC.classify_paths(["tests/probe.py"])[0], "tier-full")
        self.assertEqual(CC.classify_paths(["Makefile"])[0], "tier-full")

    def test_tier_two_gates(self):
        tier, _trig, issues = CC.classify_paths(["tools/lint.py", "docs/g.md"])
        self.assertEqual(tier, "tier-two-gates")
        self.assertEqual(issues, [])
        self.assertEqual(CC.classify_paths(["README.md"])[0], "tier-two-gates")

    def test_tier_manifest(self):
        tier, _trig, issues = CC.classify_paths(["MANIFEST.sha256"])
        self.assertEqual(tier, "tier-manifest")
        self.assertEqual(issues, [])

    def test_tier_mixed_full(self):
        tier, _trig, issues = CC.classify_paths(["tools/x.py", "user/app.c"])
        self.assertEqual(tier, "tier-full")
        self.assertEqual(issues, [])

    def test_tier_manifest_mixed_register(self):
        tier, _trig, issues = CC.classify_paths(["MANIFEST.sha256", "tools/x.py"])
        self.assertEqual(tier, "tier-two-gates")
        self.assertIn(("register", "tier-manifest-mixed"),
                      [(i["severity"], i["rule"]) for i in issues])

    def test_tier_unknown_register(self):
        tier, _trig, issues = CC.classify_paths(["data/blob.bin"])
        self.assertEqual(tier, "tier-unknown")
        self.assertTrue(all(i["severity"] == "register" for i in issues))
        self.assertTrue(issues)

    def test_tier_empty_unknown(self):
        tier, _trig, _issues = CC.classify_paths([])
        self.assertEqual(tier, "tier-unknown")

    # ---- 整笔合成：合法提交干净 ----
    def test_legal_commit_clean(self):
        msg = "tools: add a helper\n\nA small helper.\n\nDocs: tools/x.py — names it\n"
        r = CC.check_commit("fixture-label", msg, ["tools/x.py"], False)
        self.assertEqual(r["issues"], [])
        self.assertEqual(r["tier"], "tier-two-gates")
        self.assertEqual(r["title"], "tools: add a helper")


class CliScript(unittest.TestCase):
    """脚本本体烟测：--show-categories 与草稿模式 --enforce 的退出码语义。"""

    def test_show_categories_runs(self):
        rc, out, err = run_script(["--show-categories"])
        self.assertEqual(rc, 0, err)
        self.assertIn("tier-two-gates", out)
        self.assertIn("tier-manifest", out)

    def test_draft_enforce_green_and_red(self):
        tmp = tempfile.mkdtemp(prefix="cck-selftest-draft-")
        try:
            flist = os.path.join(tmp, "files.txt")
            green = os.path.join(tmp, "msg-green.txt")
            red = os.path.join(tmp, "msg-red.txt")
            with open(flist, "w", encoding="utf-8", newline="\n") as f:
                f.write("tools/x.py\n")
            with open(green, "w", encoding="utf-8", newline="\n") as f:
                f.write("tools: add a helper\n\nA small helper.\n\n"
                        "Docs: tools/x.py — names it\n")
            with open(red, "w", encoding="utf-8", newline="\n") as f:
                f.write("tools: add a helper\n\nNo doc line here.\n")
            rc, out, err = run_script(["--message", green, "--changed", flist,
                                       "--label", "green-case", "--enforce"])
            self.assertEqual(rc, 0, out + err)
            rc, out, err = run_script(["--message", red, "--changed", flist,
                                       "--label", "red-case", "--enforce"])
            self.assertEqual(rc, 1, out + err)
            self.assertIn("[fail]", out)          # 报告式正文列出 fail 行
            rc, out, err = run_script(["--message", red, "--changed", flist,
                                       "--label", "red-case", "--json"])
            self.assertEqual(rc, 0, err)
            self.assertIn("docs-line", out)       # JSON 里带规则名
        finally:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    unittest.main(verbosity=2, argv=[sys.argv[0]])
