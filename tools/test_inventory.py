#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
test_inventory.py - inventory.py（清单与对账）的最小自检

测什么
------
在临时目录里现写小样本，经 subprocess 走 make 与 reconcile 的真实命令面，
覆盖「零丢失」对账的六种情形：
  1. 相等：前后两次清单逐件同路径同字节，退出 0
  2. 改动：一个文件字节变了，退出 1，报 content changed
  3. 丢失：一个文件连字节都找不到，退出 1，报 LOST
  4. 未登记的搬动：同字节出现在别处，退出 1（多出来的新路径没人认领）
  5. 登记过的搬动：--map 两列对上，退出 0
  6. 密钥名跳过：名字像密钥的文件只按名字计数、不开读、不进清单。
     计数一行在 stdout——工具自工作区试用起就打在 stdout，进仓保持行为不变
     （模块头注写的 stderr 与这一行实现不一致，此处按实现断言）

用法
----
  python3 tools/test_inventory.py
退出码：0 全过；1 有失败。不联网、不调 sudo，只写临时目录。
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "inventory.py")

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


def make(root, out):
    return run(["make", root, out])


def case_equal():
    tmp = tempfile.mkdtemp()
    try:
        before = os.path.join(tmp, "before")
        after = os.path.join(tmp, "after")
        for base in (before, after):
            write(base, "a.txt", b"alpha\n")
            write(base, "sub/d.txt", b"delta\n")
        rc1, out1, _ = make(before, os.path.join(tmp, "before.tsv"))
        rc2, out2, _ = make(after, os.path.join(tmp, "after.tsv"))
        rc, out, _ = run(["reconcile",
                          os.path.join(tmp, "before.tsv"),
                          os.path.join(tmp, "after.tsv")])
        check("make runs clean", rc1 == 0 and rc2 == 0,
              "rc %d/%d" % (rc1, rc2))
        check("equal reconciles with exit 0", rc == 0, "rc %d" % rc)
        check("equal reports RECONCILED",
              any(line == "RECONCILED" for line in out.splitlines()),
              out.strip()[-60:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_changed():
    tmp = tempfile.mkdtemp()
    try:
        before = os.path.join(tmp, "before")
        after = os.path.join(tmp, "after")
        for base in (before, after):
            write(base, "a.txt", b"alpha\n")
        write(after, "a.txt", b"ALPHA\n")
        make(before, os.path.join(tmp, "before.tsv"))
        make(after, os.path.join(tmp, "after.tsv"))
        rc, out, _ = run(["reconcile",
                          os.path.join(tmp, "before.tsv"),
                          os.path.join(tmp, "after.tsv")])
        check("changed bytes exit 1", rc == 1, "rc %d" % rc)
        check("changed reports content changed: 1",
              "content changed: 1" in out, out.strip()[-60:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_lost():
    tmp = tempfile.mkdtemp()
    try:
        before = os.path.join(tmp, "before")
        after = os.path.join(tmp, "after")
        for base in (before,):
            write(base, "a.txt", b"alpha\n")
            write(base, "b.txt", b"bravo\n")
            write(base, "c.txt", b"charlie\n")
        for base in (after,):
            write(base, "a.txt", b"alpha\n")
            write(base, "b.txt", b"bravo\n")
        make(before, os.path.join(tmp, "before.tsv"))
        make(after, os.path.join(tmp, "after.tsv"))
        rc, out, _ = run(["reconcile",
                          os.path.join(tmp, "before.tsv"),
                          os.path.join(tmp, "after.tsv")])
        check("lost bytes exit 1", rc == 1, "rc %d" % rc)
        check("lost reports LOST: 1", "LOST (bytes not found anywhere): 1" in out,
              out.strip()[-60:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_move_unregistered():
    tmp = tempfile.mkdtemp()
    try:
        before = os.path.join(tmp, "before")
        after = os.path.join(tmp, "after")
        write(before, "a.txt", b"alpha\n")
        write(before, "b.txt", b"bravo\n")
        write(after, "a.txt", b"alpha\n")
        write(after, "moved/b.txt", b"bravo\n")
        make(before, os.path.join(tmp, "before.tsv"))
        make(after, os.path.join(tmp, "after.tsv"))
        rc, out, _ = run(["reconcile",
                          os.path.join(tmp, "before.tsv"),
                          os.path.join(tmp, "after.tsv")])
        check("unregistered move exit 1", rc == 1, "rc %d" % rc)
        check("unregistered move reported as moved elsewhere",
              "moved, bytes found elsewhere: 1" in out, out.strip()[-60:])
        check("unregistered move leaves an unexpected path",
              "not in before and not a planned move: 1" in out, out.strip()[-60:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_move_registered():
    tmp = tempfile.mkdtemp()
    try:
        before = os.path.join(tmp, "before")
        after = os.path.join(tmp, "after")
        write(before, "a.txt", b"alpha\n")
        write(before, "b.txt", b"bravo\n")
        write(after, "a.txt", b"alpha\n")
        write(after, "moved/b.txt", b"bravo\n")
        make(before, os.path.join(tmp, "before.tsv"))
        make(after, os.path.join(tmp, "after.tsv"))
        map_path = os.path.join(tmp, "moves.tsv")
        with open(map_path, "w", encoding="utf-8", newline="\n") as f:
            f.write("# old path\tnew path\n")
            f.write("b.txt\tmoved/b.txt\n")
        rc, out, _ = run(["reconcile",
                          os.path.join(tmp, "before.tsv"),
                          os.path.join(tmp, "after.tsv"),
                          "--map", map_path])
        check("registered move exit 0", rc == 0, "rc %d" % rc)
        check("registered move reports RECONCILED",
              any(line == "RECONCILED" for line in out.splitlines()),
              out.strip()[-60:])
        check("registered move still reported in the moved line",
              "moved, bytes found elsewhere: 1" in out, out.strip()[-60:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_key_named_skip():
    tmp = tempfile.mkdtemp()
    try:
        base = os.path.join(tmp, "tree")
        write(base, "good.txt", b"plain text\n")
        write(base, "fixture-fake-token.txt", b"placeholder bytes\n")
        inv = os.path.join(tmp, "inv.tsv")
        rc, out, err = make(base, inv)
        with open(inv, encoding="utf-8") as f:
            rows = f.read()
        check("make over a key-named file exits 0", rc == 0, "rc %d" % rc)
        check("key-named file not in the inventory",
              "fixture-fake-token.txt" not in rows, "")
        check("key-named skip counted as 1",
              "1 key-named files left out" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    cases = [case_equal, case_changed, case_lost,
             case_move_unregistered, case_move_registered, case_key_named_skip]
    for case in cases:
        case()
    print("total %d cases, failures %d" % (len(cases), len(failures)))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
