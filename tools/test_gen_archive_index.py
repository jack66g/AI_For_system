#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_archive_index.py 自测（GOV-04 归档总索引单；2026-12-13）。

覆盖（工单步 3 判据）：
  1 生成：夹具目录上生成 INDEX.md，行数=文件数-1（自身不列行），字节与 sha256 列正确。
  2 确定性：连跑两次输出逐字节相同。
  3 --check 正例：重跑与现有 INDEX 逐字节相同 → 退出 0。
  4 --check 负例（错位即红）：改动夹具文件一个字节后 --check 退出 1；
    手改 INDEX 一个字节后 --check 退出 1。
  5 敏感点名件：敏感名单路径的「是什么」列为占位说明（类别内容不记），
    裁决注记仍写入「被谁取代/被谁引用」。
  6 W69 复制件与去重候选注记存在。
只读扫描；夹具建在 tempfile 里，退出前清理。Python 3.10 可运行。
"""
import hashlib
import importlib.util
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
GEN = os.path.join(HERE, "gen_archive_index.py")

W69 = "docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md"
SENS_PATH = "docs/archive/misc/archive/legacy-longterm/reports/W77C-DESIGN.md"


def run_gen(root, extra):
    cmd = [sys.executable, "-I", "-X", "utf8", GEN, "--root", root] + extra
    p = subprocess.run(cmd, capture_output=True)
    return p.returncode, p.stdout.decode("utf-8", "replace"), p.stderr.decode("utf-8", "replace")


def sha(b):
    return hashlib.sha256(b).hexdigest()


def build_fixture(base):
    docs = os.path.join(base, "docs")
    os.makedirs(os.path.join(docs, "archive", "sub"))
    os.makedirs(os.path.join(docs, "ledger", "history"))
    a = os.path.join(docs, "archive", "a.md")
    with open(a, "wb") as f:
        f.write("# alpha fixture\n\ntext one\n".encode("utf-8"))
    b = os.path.join(docs, "archive", "sub", "b.md")
    with open(b, "wb") as f:
        f.write("beta\n".encode("utf-8"))
    h = os.path.join(docs, "ledger", "history", "h.txt")
    with open(h, "wb") as f:
        f.write("history\r\nlines\r\n".encode("utf-8"))
    return docs


def read(p):
    with open(p, "rb") as f:
        return f.read()


def main():
    fails = []
    base = tempfile.mkdtemp(prefix="genarchidx-selftest-")
    try:
        docs = build_fixture(base)
        idx = os.path.join(docs, "archive", "INDEX.md")

        # 1 生成
        rc, out, err = run_gen(docs, [])
        if rc != 0 or not os.path.isfile(idx):
            fails.append("step1 生成失败 rc=%s err=%s" % (rc, err.strip()))
        else:
            text = read(idx).decode("utf-8")
            nrows = text.count("\n| docs/")
            if nrows != 3:
                fails.append("step1 行数=%d 期望 3（文件数 4 − 自身）" % nrows)
            a_bytes = read(os.path.join(docs, "archive", "a.md"))
            if ("| docs/archive/a.md | %d | %s |" % (len(a_bytes), sha(a_bytes))) not in text:
                fails.append("step1 a.md 行缺失或字节/sha 不符")
            if "（生成器扫得归档层文件 3 份（不含本文件）" not in text:
                fails.append("step1 页脚计数缺失")
            if "索引数据行 3 行" not in text:
                fails.append("step1 页脚行数缺失")

        # 2 确定性
        rc1, out1, _ = run_gen(docs, ["--out", os.path.join(base, "i1.md")])
        rc2, out2, _ = run_gen(docs, ["--out", os.path.join(base, "i2.md")])
        if rc1 or rc2 or read(os.path.join(base, "i1.md")) != read(os.path.join(base, "i2.md")):
            fails.append("step2 连跑两次输出不同")

        # 3 --check 正例
        rc, out, _ = run_gen(docs, ["--check"])
        if rc != 0 or "up-to-date" not in out:
            fails.append("step3 --check 正例未过 rc=%s out=%s" % (rc, out.strip()))

        # 4a 负例：夹具文件被改一个字节 → 红
        p = os.path.join(docs, "archive", "sub", "b.md")
        with open(p, "wb") as f:
            f.write("betaX".encode("utf-8"))
        rc, out, _ = run_gen(docs, ["--check"])
        if rc == 0:
            fails.append("step4a 文件改动后 --check 仍过（应红）")
        with open(p, "wb") as f:
            f.write("beta".encode("utf-8"))

        # 4b 负例：INDEX 被手改一个字节 → 红
        raw = read(idx)
        marker = "# 归档总索引".encode("utf-8")
        tampered = raw.replace(marker, marker + b"X", 1)
        if tampered == raw:
            fails.append("step4b 无法构造改动手样（替换未命中）")
        else:
            with open(idx, "wb") as f:
                f.write(tampered)
            rc, out, _ = run_gen(docs, ["--check"])
            if rc == 0:
                fails.append("step4b INDEX 手改后 --check 仍过（应红）")
            with open(idx, "wb") as f:
                f.write(raw)

        # 5/6 注记语义（直接导入模块检查）
        spec = importlib.util.spec_from_file_location("gen_archive_index", GEN)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        w, s, r = mod.annotate(SENS_PATH)
        if not w.startswith(mod.SENS_WHAT):
            fails.append("step5 敏感件是什么列应为占位说明")
        saved = dict(mod.CRN)
        mod.CRN["docs/archive/a.md"] = 7
        w3, _, _ = mod.annotate("docs/archive/a.md")
        mod.CRN.clear()
        mod.CRN.update(saved)
        if "（原卷带回车符 7 个" not in w3:
            fails.append("step7 行尾备注未按 CRN 注入")
        if "R16b-1" not in s:
            fails.append("step5 敏感件被谁取代缺 R16b-1 注记")
        w2, _, r2 = mod.annotate(W69)
        if "复制件" not in w2 or "去重候选" not in w2:
            fails.append("step6 W69 复制件/去重候选注记缺失")
    finally:
        shutil.rmtree(base, ignore_errors=True)
    if fails:
        for m in fails:
            sys.stdout.write("FAIL " + m + "\n")
        return 1
    sys.stdout.write("PASS 7/7（生成、确定性、--check 正例、--check 负例×2、敏感占位、CRN 注入、复制件注记）\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
