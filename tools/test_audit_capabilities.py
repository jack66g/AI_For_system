# -*- coding: utf-8 -*-
# SPDX-License-Identifier: GPL-2.0
"""
test_audit_capabilities.py - audit_capabilities.py 的 curl 风险用例自检

测什么
------
只用临时目录里现写的小样本，不依赖实测证据：
  1. 用例路径：exec_risk_cases.tsv 在 tests/ai-runtime/suite/ 之下，curl 行
     按风险列计数（W2/DENY/R）与夹具一致，标志覆盖照实收集
  2. 读不到要报错：用例文件缺失时必须抛 OSError，文案写明「用例文件缺失，
     curl 风险证据拒绝出空数」并给出完整路径，不许静默返回空数据
     （S2 裁决：不许悄悄记成「不在」）
  3. read_text 的既有容忍行为不变：读不到任意文件仍返回空串——该函数其余
     调用点故意容忍缺文件，本体不许顺手改

用法
----
  python3 tools/test_audit_capabilities.py
退出码：0 全过；1 有失败。不联网、不调 sudo，只写临时目录。
"""
import importlib.util
import os
import shutil
import sys
import tempfile
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "audit_capabilities.py")

if not os.path.isfile(TOOL):
    sys.stdout.write("FAIL 被测脚本不在同目录: %s\n" % TOOL)
    sys.exit(1)

SPEC = importlib.util.spec_from_file_location("audit_capabilities_under_test", TOOL)
mod = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(mod)

# 夹具形状照真数据：制表符分隔，第 1 列工具名、第 2 列参数、第 3 列风险列、
# 第 4 列说明；数值全是假值。
FIXTURE_ROWS = (
    'curl\t["-d", "fixture-payload"]\tW2\tpost form data\n'
    'curl\t["--data-raw", "fixture-body"]\tW2\tpost raw body\n'
    'curl\t["--upload-file", "fixture-blob"]\tDENY\tdenied upload\n'
    'curl\t["--head", "http://fixture.invalid/"]\tR\tread only\n'
)

ROOT = tempfile.mkdtemp(prefix="curl-risk-test-")
PASS = FAIL = 0


def run_case(name, fn):
    global PASS, FAIL
    try:
        fn()
    except AssertionError:
        FAIL += 1
        sys.stdout.write("FAIL %s\n" % name)
        traceback.print_exc()
    except Exception as exc:
        FAIL += 1
        sys.stdout.write("FAIL %s（意外异常 %r）\n" % (name, exc))
        traceback.print_exc()
    else:
        PASS += 1
        sys.stdout.write("PASS %s\n" % name)


def write_fixture(root):
    suite = os.path.join(root, "tests", "ai-runtime", "suite")
    os.makedirs(suite)
    target = os.path.join(suite, "exec_risk_cases.tsv")
    with open(target, "w", encoding="utf-8", newline="") as f:
        f.write(FIXTURE_ROWS)
    return target


def case_path_and_counts():
    root = os.path.join(ROOT, "case1")
    write_fixture(root)
    r = mod.scan_curl_risk(root)
    assert r["present"] is True, \
        "用例文件在 tests/ai-runtime/suite/ 下却没读到: %r" % r
    assert r["w2"] == 2, "W2 计数与夹具不符（应为 2）: %r" % r
    assert r["deny"] == 1, "DENY 计数与夹具不符（应为 1）: %r" % r
    assert r["r"] == 1, "R 计数与夹具不符（应为 1）: %r" % r
    assert "-d" in r["write_flags"] and "--upload-file" in r["write_flags"], \
        "标志覆盖与夹具不符: %r" % (r["write_flags"],)


def case_missing_file_raises():
    root = os.path.join(ROOT, "case2")
    os.makedirs(os.path.join(root, "tests"))
    try:
        mod.scan_curl_risk(root)
    except OSError as exc:
        msg = str(exc)
        want = os.path.join(root, "tests", "ai-runtime", "suite",
                            "exec_risk_cases.tsv")
        assert "用例文件缺失" in msg, "报错文案须写明用例文件缺失: %r" % msg
        assert want in msg, "报错文案须给出完整路径 %s: %r" % (want, msg)
    else:
        raise AssertionError("用例文件缺失时 scan_curl_risk 未报错，静默返回了空数据")


def case_read_text_still_tolerates_missing():
    root = os.path.join(ROOT, "case3")
    os.makedirs(root)
    missing = os.path.join(root, "no", "such", "file.txt")
    assert mod.read_text(missing) == "", \
        "read_text 对缺文件必须仍返回空串（既有容忍行为不许改）"


try:
    run_case("1 用例路径与计数（tests/ai-runtime/suite/）", case_path_and_counts)
    run_case("2 用例文件缺失必须报错", case_missing_file_raises)
    run_case("3 read_text 既有容忍行为不变", case_read_text_still_tolerates_missing)
finally:
    shutil.rmtree(ROOT, ignore_errors=True)

sys.stdout.write("\n%d passed, %d failed\n" % (PASS, FAIL))
sys.exit(1 if FAIL else 0)
