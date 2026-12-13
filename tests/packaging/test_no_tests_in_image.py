#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_no_tests_in_image.py - 门禁：出厂镜像永不携带 tests/。

静态断言（每次都跑）
--------------------
  1. factory/ 全树路径集合无 tests/ 段（路径按 / 或系统分隔符切段，
     任一段等于 tests 即违例）；
  2. packaging/factory/factory_manifest.py 的 ENTRIES 无指向仓内 tests/
     的 src / commit_paths（两者都是仓相对路径；src 允许 None）。

镜像成员扫描（可选）
--------------------
环境变量 AIK_ISO_TAR_FOR_GATE 给了 ISO 包（tar 形）路径时，逐成员核
路径无 tests/ 段；未给则打印一行 SKIP，不算红。

内嵌红样例（--poisoned-fixture）
--------------------------------
把假 tests 路径塞进夹具 manifest 条目（夹具值全假，fixture-not-a-key
风格），用与静态断言同一套检测器核它，必须抓到并退出 1——证明检测器
抓得住违例；正常跑（无参数）对真树全绿。

用法
----
  python3 tests/packaging/test_no_tests_in_image.py                # 全绿 + 可选 ISO 扫描
  python3 tests/packaging/test_no_tests_in_image.py --poisoned-fixture   # 只跑红样例（预期退出 1）

退出码：0 全过（含 SKIP 分支）；1 有违例（或红样例如期被抓）。
不联网、不写仓：导入被测模块前关 __pycache__，不在仓里留字节。
"""
import os
import sys
import tarfile

USAGE = __doc__

HERE = os.path.dirname(os.path.abspath(__file__))
# 缺省按本文件在仓内的深度（tests/packaging/）推仓根；AIK_REPO_ROOT 可显式
# 指仓根（测试夹具仓用），两种都不写死任何家目录或构建机路径。
REPO = os.environ.get("AIK_REPO_ROOT") or os.path.dirname(os.path.dirname(HERE))
FACTORY_DIR = os.path.join(REPO, "factory")
FACTORY_MANIFEST_DIR = os.path.join(REPO, "packaging", "factory")
ISO_TAR_ENV = "AIK_ISO_TAR_FOR_GATE"


def load_factory_manifest():
    """导入仓内 packaging/factory/factory_manifest.py，只取 ENTRIES。

    导入前关 __pycache__（不在被检仓里留字节）。
    """
    sys.dont_write_bytecode = True
    sys.path.insert(0, FACTORY_MANIFEST_DIR)
    import factory_manifest
    return factory_manifest.ENTRIES


def segments(path):
    """路径切段：两种分隔符都认；开头的 ./ 去掉。"""
    norm = path.replace("\\", "/")
    while norm.startswith("./"):
        norm = norm[2:]
    return [seg for seg in norm.split("/") if seg not in ("", ".")]


def has_tests_segment(path):
    return "tests" in segments(path)


def check_manifest_entries(entries):
    """ENTRIES 形状的列表：src / commit_paths 无仓内 tests/ 路径。

    返回违例字符串列表。夹具与真 ENTRIES 同一套检测器。
    """
    bad = []
    for no, entry in enumerate(entries, 1):
        where = "entry#%d(%s)" % (no, entry.get("path", "?"))
        src = entry.get("src")
        if src and has_tests_segment(src):
            bad.append("FAIL %s: src points into tests/: %s" % (where, src))
        for rel in entry.get("commit_paths") or []:
            if has_tests_segment(rel):
                bad.append("FAIL %s: commit_paths points into tests/: %s"
                           % (where, rel))
    return bad


def check_factory_tree():
    """factory/ 全树：无 tests/ 段。返回违例字符串列表。"""
    bad = []
    for dirpath, dirnames, filenames in os.walk(FACTORY_DIR):
        for name in dirnames + filenames:
            rel = os.path.relpath(os.path.join(dirpath, name), REPO)
            if has_tests_segment(rel):
                bad.append("FAIL factory/ tree carries a tests/ segment: %s" % rel)
    return bad


def check_iso_members(tar_path):
    """ISO 包（tar 形）逐成员：无 tests/ 段。返回违例字符串列表。"""
    bad = []
    with tarfile.open(tar_path, "r:*") as tar:
        for member in tar:
            if has_tests_segment(member.name):
                bad.append("FAIL ISO member carries a tests/ segment: %s"
                           % member.name)
    return bad


def poisoned_fixture():
    """夹具 manifest：一条假条目把 src/commit_paths 塞进假 tests 路径。

    值全假（fixture-not-a-key 风格）；用同一套检测器，必须抓到。
    退出 1（红样例即退出非零，供先红日志取用）。
    """
    entries = [
        dict(path="/usr/local/bin/fixture-clean-tool", kind="script",
             src="user/services/fixture-clean/fixture-clean",
             commit_paths=["user/services/fixture-clean"],
             note="fixture: clean entry, must pass"),
        dict(path="/usr/local/bin/fixture-not-a-key", kind="script",
             src="tests/fixture-not-a-key",
             commit_paths=["tests/fixture-not-a-key"],
             note="fixture: poisoned entry, must be caught"),
    ]
    bad = check_manifest_entries(entries)
    for line in bad:
        print(line)
    caught = len(bad) == 2 and any("fixture-not-a-key" in line for line in bad)
    if not caught:
        print("RED-PROOF BROKEN: detector missed the poisoned fixture entry"
              " (got %d violations)" % len(bad))
        return 1
    print("RED-PROOF: poisoned fixture caught (src and commit_paths both named)")
    return 1


def main(argv):
    if argv and argv[0] in ("-h", "--help"):
        print(USAGE)
        return 0
    if argv and argv[0] == "--poisoned-fixture":
        return poisoned_fixture()

    checks = 0
    fails = 0

    bad = check_factory_tree()
    checks += 1
    fails += len(bad)
    if bad:
        print("\n".join(bad))
    else:
        print("PASS factory/ tree has no tests/ segment")

    entries = load_factory_manifest()
    bad = check_manifest_entries(entries)
    checks += 1
    fails += len(bad)
    if bad:
        print("\n".join(bad))
    else:
        print("PASS factory_manifest ENTRIES (%d entries) has no src/commit_paths"
              " pointing into tests/" % len(entries))

    tar_path = os.environ.get(ISO_TAR_ENV, "")
    if tar_path:
        if not os.path.isfile(tar_path):
            print("FAIL %s=%s is not a file" % (ISO_TAR_ENV, tar_path))
            fails += 1
        else:
            bad = check_iso_members(tar_path)
            checks += 1
            fails += len(bad)
            if bad:
                print("\n".join(bad))
            else:
                print("PASS ISO members (%s) carry no tests/ segment" % tar_path)
    else:
        print("SKIP %s not set - ISO member scan not run (static assertions only)"
              % ISO_TAR_ENV)

    print("SUMMARY: checks=%d fail=%d" % (checks, fails))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
