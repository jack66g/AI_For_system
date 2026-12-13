#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
test_docs_lint.py - docs_lint.py（文档检查）的最小自检

测什么
------
在临时目录里现写小样本 Markdown，经 subprocess 走真实命令面（--root 指向
夹具根，模拟仓内口径），覆盖六种情形：
  1. 好链：相对链接与反引号路径都指得到，退出 0，各项计数 0
  2. 断链：链接目标不存在，退出 1，报 BROKEN
  3. 锚点不存在：目标文件在但锚点不是它的标题，退出 0（报告 anchors 计数，
     不计进 problems——与工具的退出码口径一致）
  4. 回车符：文件带 CR，退出 1，报 cr 计数
  5. 反引号路径存在：路径相对 --root 拼得上，paths-missing=0
  6. 反引号路径不存在：拼不上，退出 0（警告口径），paths-missing=1
另外断言输出只报位置与数字：夹具正文不出现在输出里。

用法
----
  python3 tools/test_docs_lint.py
退出码：0 全过；1 有失败。不联网、不调 sudo，只写临时目录。
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "docs_lint.py")

failures = []


def run(args):
    proc = subprocess.run([sys.executable, "-I", "-X", "utf8", TOOL] + args,
                          capture_output=True, text=True, encoding="utf-8",
                          errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def write(root, rel, data):
    path = os.path.join(root, rel.replace("/", os.sep))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def check(name, condition, detail=""):
    if condition:
        print("PASS %s" % name)
    else:
        failures.append(name)
        print("FAIL %s%s" % (name, (" " + detail) if detail else ""))


def build_root(tmp):
    root = os.path.join(tmp, "root")
    write(root, "docs/exists.md", b"# heading one\n\nbody text\n")
    write(root, "good.md",
          b"see [doc](docs/exists.md) and the file `docs/exists.md` listing\n"
          b"PLAINBODY-marker\n")
    write(root, "broken.md", b"see [doc](docs/missing.md) here\n")
    write(root, "anchor.md", b"see [doc](docs/exists.md#no-such-anchor) here\n")
    write(root, "crlf.md", b"line one\r\nline two\r\n")
    write(root, "backtick-missing.md", b"the plan names `docs/nope.md` here\n")
    return root


def case_good():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, os.path.join(root, "good.md")])
        check("good file exits 0", rc == 0, "rc %d" % rc)
        check("good file all counts zero",
              "broken=0 anchors=0 cr=0 paths-missing=0" in out, out.strip()[-80:])
        check("output reports position and numbers only",
              "PLAINBODY-marker" not in out, "")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_broken_link():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, os.path.join(root, "broken.md")])
        check("broken link exits 1", rc == 1, "rc %d" % rc)
        check("broken link reported as BROKEN with its position",
              "BROKEN docs/missing.md" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_anchor_missing():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, os.path.join(root, "anchor.md")])
        check("missing anchor is a warning, exit 0", rc == 0, "rc %d" % rc)
        check("missing anchor counted in anchors",
              "anchors=1" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_carriage_returns():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, os.path.join(root, "crlf.md")])
        check("carriage returns exit 1", rc == 1, "rc %d" % rc)
        check("carriage returns counted as 2",
              "cr=2" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_backtick_missing():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, os.path.join(root, "backtick-missing.md")])
        check("missing backtick path is a warning, exit 0", rc == 0, "rc %d" % rc)
        check("missing backtick path counted",
              "paths-missing=1" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_whole_root():
    tmp = tempfile.mkdtemp()
    try:
        root = build_root(tmp)
        rc, out, _ = run(["--root", root, root])
        check("whole-root run exits 1 (two files with problems)", rc == 1,
              "rc %d" % rc)
        check("whole-root summary counts files and problems",
              "files=6  problems=3" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    cases = [case_good, case_broken_link, case_anchor_missing,
             case_carriage_returns, case_backtick_missing, case_whole_root]
    for case in cases:
        case()
    print("total %d cases, failures %d" % (len(cases), len(failures)))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
