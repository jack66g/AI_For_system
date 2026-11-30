#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_t9e_entry.py - T9e 出厂入口换代静态门（repo 侧，零 rootfs 依赖）

背景（OPENCODE-PLAN §0 用户裁定 #1 / T9e 交付 A）：aikernel-shell 出厂
移除，默认入口 = occ。本测试守两处 repo 正典不回退：

  1) agent/ai/build-rootfs.sh —— .profile 模板的控制台 exec 链必须指向
     /usr/local/bin/occ，且不再安装/执行 aikernel-shell 与 ai；
     新镜像从该脚本构建，exec 链回退 = 全新构建的镜像入口错位。
  2) tests/ai-runtime/suite/run_all.sh —— 依赖真 ai 二进制的两个 clarify e2e
     （test_clarify_gate / test_api_clarify_e2e）必须已从口径中退役
     （防静默加回：退役是 T9e 分母换代的一部分）。
  3) B2 构建面（2026-11-30）——aikernel-shell / ai 不再进 world 产物与
     默认 all，构建目录软链（build-ai-link / install-ui-link）不再出现；
     源码级显式目标（make ai / make aikernel-shell）保留供开发。

rootfs 侧的 .profile 实装由 qsmoke contentcheck 断言（T9e D 棒），此处
只守 repo 正典。退出码 0=全过，1=有 FAIL。
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
AGENT = os.path.dirname(HERE)                       # agent/ai
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
BUILD_ROOTFS = None  # retired to the host archive on 2026-11-30
RUN_ALL = os.path.join(HERE, "run_all.sh")
TOP_MAKEFILE = os.path.join(REPO, "Makefile")
RUNTIME_MAKEFILE = os.path.join(REPO, "user", "ai-runtime", "Makefile")

RESULTS = []


def check(cond, name, detail=""):
    RESULTS.append((bool(cond), name, detail))
    print(("PASS: " if cond else "FAIL: ") + name +
          (("  [" + str(detail) + "]") if (not cond and detail) else ""))


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def make_var_block(text, name):
    """取 'NAME := ...' 起、反斜杠续行的赋值块（含首行）；找不到返回 ""。"""
    lines = text.splitlines()
    out = []
    started = False
    for ln in lines:
        if not started:
            if ln.strip().startswith(name):
                started = True
                out.append(ln)
            continue
        out.append(ln)
        if not ln.rstrip().endswith("\\"):
            break
    return "\n".join(out)


def make_recipe(text, target):
    """取目标 target 的配方行（tab 缩进连续段，空行不切断）；无配方返回 ""。"""
    lines = text.splitlines()
    out = []
    started = False
    for ln in lines:
        if not started:
            if ln.startswith(target + ":"):
                started = True
            continue
        if ln.startswith("\t"):
            out.append(ln)
        elif ln.strip():
            break
        # 空行：配方内允许，继续看后续行
    return "\n".join(out)


def main():
    # ---- 1) build-rootfs.sh exec 链 / 安装段 ----
    if BUILD_ROOTFS is None:
        print("SKIP: build-rootfs-sh-exists（已退役入宿主档案；入口链由 packaging/factory/refresh.py 承接）")
    elif not os.path.exists(BUILD_ROOTFS):
        check(False, "build-rootfs-sh-exists", BUILD_ROOTFS)
    else:
        s = read(BUILD_ROOTFS)
        # q17 起接管层=aik-console（tty1=fbterm 内跑 occ）；
        # 断言对齐：occ 经接管层 exec（ORCH-E9 验尸实锤过期）
        check("exec aik-console" in s and
              "occ" in s,
              "rootfs-template-exec-occ")
        check("[ -x /usr/local/bin/occ ]" in s,
              "rootfs-template-guard-occ")
        check("exec /usr/local/bin/aikernel-shell" not in s,
              "rootfs-template-no-shell-exec")
        check("exec /usr/local/bin/ai " not in s and
              'exec /usr/local/bin/ai\n' not in s,
              "rootfs-template-no-ai-exec")
        check('install -D -m755 "$SRC/user/ai-runtime/occ/occ"' in s,
              "rootfs-install-occ")
        check('"$MNT/usr/local/bin/aikernel-shell"' not in s,
              "rootfs-no-shell-install")
        check('"$MNT/usr/local/bin/ai"' not in s,
              "rootfs-no-ai-install")

    # ---- 2) run_all 退役口径 ----
    if not os.path.exists(RUN_ALL):
        check(False, "run-all-exists", RUN_ALL)
    else:
        r = read(RUN_ALL)
        # 注释里允许出现退役项名字（记账说明）；只禁 spec 列表项（带 tests/ 前缀）
        check("tests/test_clarify_gate.py" not in r,
              "run-all-retired-clarity-gate")
        check("tests/test_api_clarify_e2e.py" not in r,
              "run-all-retired-api-clarify-e2e")
        check("tests/test_api_clarify.py" in r,
              "run-all-kept-mock-clarify")
        check("test_t9e_entry.py" in r,
              "run-all-has-t9e-entry")

    # ---- 3) B2 构建面：旧 shell/ai 不进 world 与默认 all ----
    if not os.path.exists(TOP_MAKEFILE):
        check(False, "top-makefile-exists", TOP_MAKEFILE)
    else:
        m = read(TOP_MAKEFILE)
        world_art = make_var_block(m, "WORLD_ARTIFACTS")
        check(bool(world_art) and "aikernel-shell" not in world_art,
              "top-world-artifacts-no-aikernel-shell")
        ai_entries = []
        for ln in world_art.splitlines()[1:]:
            tok = ln.strip().rstrip("\\").strip()
            if tok and (tok.endswith("/ai") or tok in ("ai",
                                                       "$(TARGET_AI)")):
                ai_entries.append(tok)
        check(bool(world_art) and not ai_entries,
              "top-world-artifacts-no-ai-entry", ai_entries)
        recipe = make_recipe(m, "world")
        check(bool(recipe) and "aikernel-shell" not in recipe and
              "build-ai-link" not in recipe,
              "top-world-recipe-no-shell-build")

    if not os.path.exists(RUNTIME_MAKEFILE):
        check(False, "ai-runtime-makefile-exists", RUNTIME_MAKEFILE)
    else:
        r = read(RUNTIME_MAKEFILE)
        all_lines = [ln for ln in r.splitlines()
                     if ln.startswith("all:")]
        check(bool(all_lines) and all(
            "$(TARGET_AI)" not in ln and "$(TARGET_SHELL)" not in ln
            for ln in all_lines),
            "ai-runtime-all-no-ai-shell")
        # 注释里允许出现旧目标名（退役记账）；只禁目标定义行
        check("install-ui-link:" not in r,
              "ai-runtime-no-install-ui-link")
        check("build-ai-link:" not in r,
              "ai-runtime-no-build-ai-link")
        check("$(TARGET_AI):" in r and "$(TARGET_SHELL):" in r,
              "ai-runtime-explicit-targets-kept")

    fails = [n for ok, n, _ in RESULTS if not ok]
    print("test_t9e_entry: %d pass, %d fail" %
          (len(RESULTS) - len(fails), len(fails)))
    if fails:
        print("FAILED: %s" % " ".join(fails))
        return 1
    print("ALL PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
