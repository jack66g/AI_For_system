#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_catalog_map.py - tests/catalog.tsv 的薄包装门（P7-5 口径）。

判什么（只有一判，逐行复数）
----------------------------
catalog.tsv 每一数据行的 tracked_items 必须等于
`git ls-files -- <path>` 在该仓里数出的行数。
差值清单逐行输出并以非零退出；不判全树「恰在一行下」——那一判归仓内
生成器侧的 make_map.py --check，本工具不搞第二套判定。

用法
----
  python3 tools/test_catalog_map.py                    # 内嵌自测（临时目录造夹具仓）
  python3 tools/test_catalog_map.py --repo DIR         # 对仓跑薄门（缺省读 DIR/tests/catalog.tsv，缺失则读兄弟 ../tests/catalog.tsv）
  python3 tools/test_catalog_map.py --repo DIR --tests-root DIR2  # 显式指定 tests 树根
  python3 tools/test_catalog_map.py --fixture-red      # 只跑故意少 1 的红样例（预期退出 1）

退出码：0 全对；1 有差值（或红样例如期被抓）；2 输入错误。

夹具纪律
--------
夹具值全假（fixture-not-a-key 风格）；git 身份用 example.invalid 假域。
不联网、不写仓：对仓只跑 git ls-files（只读），并以 GIT_OPTIONAL_LOCKS=0
调用，不在被检仓里留锁文件或任何字节。
"""
import os
import shutil
import subprocess
import sys
import tempfile

USAGE = __doc__

CATALOG_REL = os.path.join("tests", "catalog.tsv")
HEADER_COLS = 4


def count_tracked(repo, rel):
    """git ls-files -- <rel> 在 repo 里的行数；git 失败按输入错误退出。"""
    env = dict(os.environ)
    env["GIT_OPTIONAL_LOCKS"] = "0"
    proc = subprocess.run(
        ["git", "-C", repo, "ls-files", "--", rel],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
    if proc.returncode != 0:
        sys.stderr.write("git ls-files failed (rc=%d): %s"
                         % (proc.returncode, proc.stderr.decode("utf-8", "replace")))
        sys.exit(2)
    text = proc.stdout.decode("utf-8", "replace")
    return len([line for line in text.splitlines() if line.strip()])


def count_filesystem(root, rel):
    """Count regular files under root/rel (file rows count 1); tests/ out of git."""
    full = os.path.join(root, rel.replace("/", os.sep)) if rel else root
    if os.path.isfile(full):
        return 1
    if os.path.isdir(full):
        total = 0
        for _folder, _dirs, names in os.walk(full):
            total += len(names)
        return total
    return 0


def default_tests_root(repo, catalog_path):
    parent = os.path.dirname(os.path.abspath(catalog_path))
    if os.path.basename(parent) == "tests":
        return parent
    sibling = os.path.abspath(os.path.join(repo, "..", "tests"))
    if os.path.isdir(sibling):
        return sibling
    return os.path.join(repo, "tests")


def load_rows(catalog_path):
    """读 catalog.tsv，返回数据行 [(domain, path, tracked_items, kind)]。

    表头（domain 开头）跳过；列数不足的行按输入错误退出（exit 2）。
    """
    with open(catalog_path, "r", encoding="utf-8-sig") as fh:
        lines = fh.read().splitlines()
    rows = []
    for no, line in enumerate(lines, 1):
        if not line.strip():
            continue
        cols = line.split("\t")
        if cols[0] == "domain" and no == 1:
            continue
        if len(cols) < HEADER_COLS:
            sys.stderr.write("%s:%d: expected %d tab columns, got %d\n"
                             % (catalog_path, no, HEADER_COLS, len(cols)))
            sys.exit(2)
        try:
            tracked = int(cols[2])
        except ValueError:
            sys.stderr.write("%s:%d: tracked_items is not a number: %r\n"
                             % (catalog_path, no, cols[2]))
            sys.exit(2)
        rows.append((cols[0], cols[1], tracked, cols[3]))
    return rows


def check_catalog(repo, catalog_path, tests_root=None):
    """逐行复数；返回 (exit_code, deltas)。deltas: [(path, claimed, actual)]。"""
    rows = load_rows(catalog_path)
    if tests_root is None:
        tests_root = default_tests_root(repo, catalog_path)
    deltas = []
    for domain, path, tracked, kind in rows:
        if path == "tests" or path.startswith("tests/"):
            actual = count_filesystem(tests_root, path[len("tests"):].lstrip("/"))
        else:
            actual = count_tracked(repo, path)
        if actual != tracked:
            deltas.append((path, tracked, actual))
    if deltas:
        print("catalog gate: FAIL (%d of %d rows off)" % (len(deltas), len(rows)))
        for path, claimed, actual in deltas:
            print("  DELTA %s: catalog says %d, git ls-files counts %d"
                  % (path, claimed, actual))
        return 1, deltas
    print("catalog gate: OK (%d/%d rows delta=0; per-row git ls-files counts only,"
          " whole-tree coverage belongs to make_map.py --check)" % (len(rows), len(rows)))
    return 0, deltas


# ---------------------------------------------------------------------------
# 夹具（临时目录现造现删；值全假）
# ---------------------------------------------------------------------------

FIXTURE_NAME = "fixture-not-a-key"
# 假 git 身份（假账号＋保留域）。@ 用 chr(64) 拼接构造：源码文本里不出现
# 完整 userhost 形状的字面量（同 tools/test_doc_gate.py 的夹具纪律）。
GIT_EMAIL = "fixture-user" + chr(64) + "example.invalid"


def build_fixture_repo(root):
    """在 root 下造一个最小 git 仓 + 一份对得上的 catalog.tsv，返回 catalog 路径。"""
    files = [
        "a/one.txt", "a/two.txt", "b/x.txt", "sub/deep/file.txt", "c/untracked.txt",
    ]
    for rel in files:
        full = os.path.join(root, rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("fixture content of %s\n" % FIXTURE_NAME)
    env = dict(os.environ)
    env["GIT_OPTIONAL_LOCKS"] = "0"
    def git(*args):
        proc = subprocess.run(["git", "-C", root] + list(args),
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env)
        if proc.returncode != 0:
            sys.stderr.write("fixture git step failed: %s\n"
                             % proc.stdout.decode("utf-8", "replace"))
            sys.exit(2)
    git("init", "-q")
    git("add", "a", "b", "sub")
    git("-c", "user.name=fixture-user",
        "-c", "user.email=" + GIT_EMAIL,
        "-c", "core.autocrlf=false", "commit", "-q", "-m", "fixture commit")
    os.makedirs(os.path.join(root, "tests"), exist_ok=True)
    catalog = os.path.join(root, "tests", "catalog.tsv")
    rows = [
        "domain\tpath\ttracked_items\tkind",
        "fixture-domain\ta\t2\tmodule",
        "fixture-domain\tb\t1\tstandalone",
        "fixture-domain\tsub/deep\t1\tmodule",
        "fixture-domain\tc\t0\tlegacy",
    ]
    with open(catalog, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(rows) + "\n")
    return catalog


def run_fixture(expect_off):
    """造夹具仓跑薄门。expect_off=False：样例全对，退出 0；
    expect_off=True：把 a 行改成故意多 1（3，实数 2），薄门必须抓到并退出 1。"""
    tmp = tempfile.mkdtemp(prefix="catalog-map-selftest-")
    try:
        catalog = build_fixture_repo(tmp)
        if expect_off:
            with open(catalog, "r", encoding="utf-8") as fh:
                text = fh.read()
            text = text.replace("fixture-domain\ta\t2\tmodule",
                                "fixture-domain\ta\t3\tmodule")
            with open(catalog, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(text)
        code, deltas = check_catalog(tmp, catalog)
        if expect_off:
            if code != 1 or deltas != [("a", 3, 2)]:
                print("RED-PROOF BROKEN: expected exit 1 with delta a 3->2,"
                      " got rc=%d deltas=%s" % (code, deltas))
                return 1
            print("RED-PROOF: poisoned row caught (exit 1, delta a: catalog 3,"
                  " git ls-files 2)")
            return 1  # 调用方预期本模式以 1 退出（红样例即退出非零）
        if code != 0 or deltas:
            print("GREEN-PROOF BROKEN: clean fixture exited %d with deltas %s"
                  % (code, deltas))
            return 1
        print("GREEN-PROOF: clean fixture passes (exit 0, 4/4 rows delta=0)")
        return 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest():
    """内嵌自测：红样例必须被抓（在本进程内断言），绿样例必须全过。"""
    if run_fixture(expect_off=True) != 1:
        return 1
    return run_fixture(expect_off=False)


def main(argv):
    repo = None
    catalog = None
    tests_root = None
    mode_red = False
    it = iter(argv)
    for arg in it:
        if arg == "--repo":
            repo = next(it, None)
        elif arg == "--catalog":
            catalog = next(it, None)
        elif arg == "--tests-root":
            tests_root = next(it, None)
        elif arg == "--fixture-red":
            mode_red = True
        elif arg in ("-h", "--help"):
            print(USAGE)
            return 0
        else:
            sys.stderr.write("unknown argument: %s\n" % arg)
            return 2
    if mode_red:
        return run_fixture(expect_off=True)
    if repo is not None:
        if not os.path.isdir(repo):
            sys.stderr.write("not a directory: %s\n" % repo)
            return 2
        if catalog is None:
            catalog = os.path.join(repo, CATALOG_REL)
            if not os.path.isfile(catalog):
                alt = os.path.abspath(os.path.join(repo, "..", "tests", "catalog.tsv"))
                if os.path.isfile(alt):
                    catalog = alt
        if not os.path.isfile(catalog):
            sys.stderr.write("catalog not found: %s\n" % catalog)
            return 2
        code, _ = check_catalog(repo, catalog, tests_root)
        return code
    return selftest()


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
