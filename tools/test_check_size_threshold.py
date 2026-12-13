#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
test_check_size_threshold.py - check_size_threshold.py（源码大小阈值检查）的最小自检

测什么
------
临时目录里现写假仓库与假名单（不建真 git 仓，走 --git-list 注入清单，
行数从假仓库的磁盘文件数），覆盖七种情形：
  1. 全部上榜：超线与恰好等于阈值的文件都在名单上，退出 0
  2. 超线一行未上榜：退出 1，报 OVER 与行数
  3. 恰好等于阈值而未上榜：退出 1（≥ 的等号边不能漏）
  4. 陈旧行：名单里的路径树上没有，退出 0（只报告 STALE，名单只减不增，
     搬动过后的行由人到点清）
  5. --baseline 增行：当前名单有基线没有的行，退出 1，报 NEW
  6. --baseline 减行：当前名单是基线的子集，退出 0
  7. 仓根探测：从当前目录向上找到 .git 即可跑（不带 --repo）；
     探测不到退出 2
git 模式（ls-tree / cat-file / --rev）不在夹具覆盖内，由对实树的只读
读数验证。

用法
----
  python3 tools/test_check_size_threshold.py
退出码：0 全过；1 有失败。不联网、不调 sudo，只写临时目录。
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "check_size_threshold.py")

failures = []


def run(args, cwd=None):
    proc = subprocess.run([sys.executable, "-I", "-X", "utf8", TOOL] + args,
                          capture_output=True, text=True, encoding="utf-8",
                          errors="replace", cwd=cwd)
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


def build_repo(tmp):
    repo = os.path.join(tmp, "repo")
    write(repo, "user/small.c", b"line\n" * 10)
    write(repo, "user/exact.h", b"line\n" * 20)
    write(repo, "user/big.c", b"line\n" * 25)
    os.makedirs(os.path.join(repo, ".git"))
    return repo


def write_list(path, comment, rows):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s\n" % comment)
        f.write("path\tlines\n")
        for name, lines in rows:
            f.write("%s\t%d\n" % (name, lines))


def write_gitlist(path, names):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("# injected path list\n")
        for name in names:
            f.write(name + "\n")


GITLIST = ("user/small.c", "user/exact.h", "user/big.c")
GITLIST_SMALL = ("user/small.c", "user/exact.h")
GITLIST_TINY = ("user/small.c",)


def case_all_listed():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "frozen list fixture",
                   (("user/big.c", 25), ("user/exact.h", 20)))
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--git-list", gitlist])
        check("all listed exits 0", rc == 0, "rc %d" % rc)
        check("all listed enumerates 3 sources",
              "enumerated .c/.h under user/: 3" in out, out.strip()[-80:])
        check("all listed counts 2 frozen rows",
              "frozen list rows: 2, not on tree: 0" in out, out.strip()[-80:])
        check("all listed reports none over the threshold",
              "over threshold not on list: 0" in out, out.strip()[-80:])
        check("all listed ends STATUS ok", "STATUS ok" in out, out.strip()[-40:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_over_not_listed():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "frozen list fixture", (("user/exact.h", 20),))
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--git-list", gitlist])
        check("over but not listed exits 1", rc == 1, "rc %d" % rc)
        check("over but not listed names the file and its lines",
              "OVER user/big.c lines=25" in out, out.strip()[-80:])
        check("over but not listed counted",
              "over threshold not on list: 1" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_exact_not_listed():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "frozen list fixture", ())
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST_SMALL)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--git-list", gitlist])
        check("exactly at threshold but not listed exits 1", rc == 1,
              "rc %d" % rc)
        check("exactly at threshold reported with its line count",
              "OVER user/exact.h lines=20" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_stale_row():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "frozen list fixture", (("user/gone.c", 9999),))
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST_TINY)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--git-list", gitlist])
        check("stale row alone does not fail the check", rc == 0, "rc %d" % rc)
        check("stale row counted",
              "frozen list rows: 1, not on tree: 1" in out, out.strip()[-80:])
        check("stale row reported at its position",
              "STALE user/gone.c" in out, out.strip()[-80:])
        check("stale run ends STATUS ok", "STATUS ok" in out, out.strip()[-40:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_baseline_added():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "current list fixture",
                   (("user/big.c", 25), ("user/exact.h", 20),
                    ("user/newbie.c", 30)))
        baseline = os.path.join(tmp, "baseline.tsv")
        write_list(baseline, "baseline list fixture",
                   (("user/big.c", 25), ("user/exact.h", 20)))
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--baseline", baseline,
                          "--git-list", gitlist])
        check("baseline with an added row exits 1", rc == 1, "rc %d" % rc)
        check("baseline added row named",
              "NEW user/newbie.c" in out, out.strip()[-80:])
        check("baseline violation counted",
              "baseline rule violated: 1 row(s) added" in out, out.strip()[-80:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_baseline_subset():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "current list fixture",
                   (("user/big.c", 25), ("user/exact.h", 20)))
        baseline = os.path.join(tmp, "baseline.tsv")
        write_list(baseline, "baseline list fixture",
                   (("user/big.c", 25), ("user/exact.h", 20),
                    ("user/gone.c", 9999)))
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST)
        rc, out, _ = run(["--repo", repo, "--threshold", "20",
                          "--list", frozen, "--baseline", baseline,
                          "--git-list", gitlist])
        check("subset of the baseline exits 0", rc == 0, "rc %d" % rc)
        check("subset run ends STATUS ok", "STATUS ok" in out, out.strip()[-40:])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def case_repo_detection():
    tmp = tempfile.mkdtemp()
    try:
        repo = build_repo(tmp)
        frozen = os.path.join(tmp, "frozen.tsv")
        write_list(frozen, "frozen list fixture", ())
        gitlist = os.path.join(tmp, "gitlist.txt")
        write_gitlist(gitlist, GITLIST_TINY)
        rc, out, _ = run(["--threshold", "20", "--list", frozen,
                          "--git-list", gitlist], cwd=repo)

        check("repo found by walking up from the current directory", rc == 0,
              "rc %d" % rc)
        rc, out, err = run(["--threshold", "20", "--list", frozen,
                            "--git-list", gitlist], cwd=tmp)
        check("no repo found exits 2", rc == 2, "rc %d" % rc)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    cases = [case_all_listed, case_over_not_listed, case_exact_not_listed,
             case_stale_row, case_baseline_added, case_baseline_subset,
             case_repo_detection]
    for case in cases:
        case()
    print("total %d cases, failures %d" % (len(cases), len(failures)))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
