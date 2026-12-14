#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""提交说明与门禁档位机检工具（只读；仓内 tools/ 定版）。

出处：2026-12-13 全量检查提前段在治理工作区（fc02-tool）制备的同名工具
原样迁入本仓 tools/，规则、档位分类表与行为逐字未动。迁入时核对过：工具
把仓路径、说明文件、改动清单一律当参数收，没有任何指向仓外临时路径的
默认值要清；档位与规矩的出处（--show-categories 可打印）仍引用当时的
裁决与计划文件原文，便于回溯。

对一段提交范围（git 只读命令）或一份说明草稿加改动清单做机检：
  1) 标题：小写类型前缀加冒号开头；前缀不在清单报「待登记」不判错；
     标题不写工单代号（gov 加两位数字[可带批号字母]再横线两位数字）、不写路线名；
  2) 文档标记行：正文恰一行以 Docs: 开头；合法形态
     `Docs: <仓内路径>, <仓内路径> — <一句话>`（路径须在本笔改动清单里）
     或 `Docs: none — <原因>`（本笔不得改 docs/ 或任何 .md）；
  3) 门禁档位分类：按改动路径分三类（全量门禁／两道树检查加新工具自测／
     顶层清单单独一笔）；工具只输出分类，不替人判门禁跑没跑；
  4) 报告式优先：默认列出全部问题、退出码 0；--enforce 才按不过退非 0。

只读命令：git rev-list / git diff-tree（均带 --no-optional-locks）。
用法：
  python -I -X utf8 tools/check_commits.py --repo <仓路径> --range <A..B>
        [--historic-all | --historic <sha[,sha…]>] [--json] [--enforce]
  python -I -X utf8 tools/check_commits.py --message <说明文件> --changed <改动清单文件>
        [--label <名字>] [--json] [--enforce]
  python -I -X utf8 tools/check_commits.py --show-categories   （打印分类表与出处）
改动清单文件两种格式都认：纯路径每行一条，或 `<摘要>  <路径>`（取行内最后一段）。
"""
import argparse
import json
import os
import re
import subprocess
import sys

EM_DASH = "\u2014"

# 规矩 1：标题前缀清单（治理轮既有提交里见过的用法；不在清单里的报「待登记」）。
# 出处：共享树 9608742..8c1b5591 四笔（docs/tools/tests/build）＋工单点名的
# desktop:（work/gui-refresh/accept/gov01b-01x/message.txt L1）。
TITLE_PREFIXES = ["build", "desktop", "docs", "tests", "tools"]

# 规矩 1：标题不写工单代号。工单给的形状是「gov 加两位数字再加横线加两位数字」；
# 实际工单号常带批号字母（如 gov01b-02），故正则放宽为可带一段字母数字后缀。
WORKORDER_RE = re.compile(r"gov\d{2}[a-z0-9]*-\d{2}", re.IGNORECASE)

# 规矩 1：标题不写路线名。默认清单是当前工作线的路线名（gui-refresh 轮，
# land1/land2 两轮批号），不在清单里的路线名按同款「待登记」口径报 register。
ROUTE_NAMES = ["gui-refresh", "land1", "land2"]

# 规矩 1 的复合前缀：如 `seat+desktop(click): …`（共享树旧历史见过）。
# 主前缀按 + 拆段逐段核清单；括号 scope 不参与清单核对。
TITLE_RE = re.compile(
    r"^([a-z][a-z0-9]*(?:\+[a-z][a-z0-9]*)*)(?:\([^)]*\))?:[ \t]"
)

# 规矩 3：门禁档位分类表（出处逐条注明；--show-categories 可打印）。
CATEGORIES = [
    {
        "tier": "tier-full",
        "name": "全量门禁（动了产品代码、测试或构建文件）",
        "prefixes": ["user/", "kernel/", "packaging/", "build/", "tests/"],
        "top_files": ["Makefile"],
        "suffixes": [],
        "sources": [
            "施工单 FC-02 规矩 3：动了产品代码、测试或构建文件（user/、kernel/、packaging/、build/、tests/、顶层 Makefile 等）→ 全量门禁",
            "work/governance/rulings-20261213-gov234/lead-rulings.md §23 末尾 L410："
            "「全量门禁留给动产品代码、测试与构建的入库」",
            "work/gui-refresh/accept/_verify/lead-gov-landing/land2-plan/plan.md §4 L33："
            "「动 tests/Makefile 会被读成动测试/构建而触全量门」",
            "work/gui-refresh/accept/_verify/lead-gov-landing/land2-rulings.md 裁10 L29："
            "「资产那一笔的门禁档位——随工具那一轮走全量门禁（它落在产品树下）」"
            "（资产路径 user/desktop/native/assets/，被 user/ 前缀覆盖）",
        ],
    },
    {
        "tier": "tier-two-gates",
        "name": "两道树检查＋新工具自测（只动文档或工具）",
        "prefixes": ["docs/", "tools/"],
        "top_files": [],
        "suffixes": [".md", ".gitignore"],
        "sources": [
            "施工单 FC-02 规矩 3：只动文档或工具 → 两道树检查加新工具自测",
            "work/governance/rulings-20261213-gov234/lead-rulings.md §23 末尾 L410："
            "「只改文档与工具、不动产品代码、测试与构建的入库，判据是同一棵树上的两道门"
            "（tools/check_tree.sh 的 SUMMARY: pass=9 fail=0 与能力审计检查），"
            "外加新工具自己的测试在构建机的 Python 3.10 上全绿」",
            "work/gui-refresh/accept/_verify/lead-gov-landing/land2-plan/plan.md §6 L44："
            "「每笔工具提交的门禁档位＝两道门＋该笔自测在构建机 Python 3.10 上实跑」",
        ],
    },
    {
        "tier": "tier-manifest",
        "name": "单独一笔（只动顶层清单文件）",
        "prefixes": [],
        "top_files": ["MANIFEST.sha256"],
        "suffixes": [],
        "sources": [
            "施工单 FC-02 规矩 3：只动顶层清单文件 → 单独一笔",
            "work/governance/rulings-20261213-gov234/lead-rulings.md §23 末尾 L410："
            "「每一轮入库的最后单独一笔重生成顶层清单（照 §22 的办法），"
            "让树与清单在每一步的边界上一致」",
            "work/gui-refresh/accept/_verify/lead-gov-landing/land2-rulings.md 裁12 L31："
            "「先文档轮（……→ 铺 → 清单单独一笔），后工具轮（……→ 全量门禁 → 铺 → 清单单独一笔）」",
            "work/gui-refresh/accept/_verify/lead-gov-landing/land2-plan/plan.md §4 L32："
            "「S15 收尾 MANIFEST 一笔」",
        ],
    },
]


def classify_paths(paths):
    """按规矩 3 把改动路径分档。返回 (tier, detail, issues)。

    合并规则：含全量类 → tier-full；否则含文档/工具类 → tier-two-gates；
    非空且全部是清单文件 → tier-manifest；清单文件混进别的档时随该档
    并附一条 register（清单单独一笔是笔次组织规矩）；出现未登记路径 →
    该路径归「未登记」，并报 register 交人定档。
    """
    per = []
    issues = []
    for p in paths:
        p_norm = p.replace("\\", "/")
        tag = None
        if p_norm in CATEGORIES[2]["top_files"]:
            tag = "manifest"
        elif p_norm in CATEGORIES[0]["top_files"]:
            tag = "full"
        elif any(p_norm.startswith(x) for x in CATEGORIES[0]["prefixes"]):
            tag = "full"
        elif any(p_norm.startswith(x) for x in CATEGORIES[1]["prefixes"]):
            tag = "two-gates"
        elif any(p_norm.endswith(x) for x in CATEGORIES[1]["suffixes"]):
            tag = "two-gates"
        else:
            tag = "unknown"
            issues.append({
                "severity": "register",
                "rule": "tier-unknown",
                "message": "改动路径不在分类表任何一档，档位待人定后登记: %s" % p_norm,
            })
        per.append({"path": p_norm, "class": tag})
    tags = set(x["class"] for x in per)
    if not per:
        return "tier-unknown", "无改动信息（空 diff 或 merge 笔）", issues
    if "full" in tags:
        tier = "tier-full"
    elif "two-gates" in tags:
        tier = "tier-two-gates"
    elif tags == {"manifest"}:
        tier = "tier-manifest"
    else:
        tier = "tier-unknown"
    if "manifest" in tags and tier != "tier-manifest":
        issues.append({
            "severity": "register",
            "rule": "tier-manifest-mixed",
            "message": "顶层清单文件混进非清单笔；按规矩清单要单独一笔（档位仍按其余改动算）",
        })
    if tier == "tier-unknown" and per:
        issues.append({
            "severity": "register",
            "rule": "tier-unknown",
            "message": "改动集无法归入三档之一，档位待人定",
        })
    trig = [x["path"] for x in per if x["class"] == tier.replace("tier-", "")] \
        if tier != "tier-unknown" else [x["path"] for x in per if x["class"] == "unknown"]
    return tier, trig, issues


TIER_LABEL = {
    "tier-full": "全量门禁",
    "tier-two-gates": "两道树检查＋新工具自测",
    "tier-manifest": "单独一笔（顶层清单）",
    "tier-unknown": "未定档（待人定/登记）",
}


def check_title(title):
    """规矩 1。返回 issues 列表。"""
    issues = []
    if any(ord(ch) > 127 for ch in title):
        issues.append({"severity": "fail", "rule": "title-ascii",
                       "message": "标题含非 ASCII 字符（规矩：英文陈述句；陈述句形状本身靠人判）"})
    m = TITLE_RE.match(title)
    if not m:
        issues.append({"severity": "fail", "rule": "title-prefix-shape",
                       "message": "标题不以「小写类型前缀＋冒号」开头"})
        prefix_groups = []
    else:
        prefix_groups = m.group(1).split("+")
        unknown = [p for p in prefix_groups if p not in TITLE_PREFIXES]
        if unknown:
            issues.append({"severity": "register", "rule": "title-prefix-unknown",
                           "message": "标题前缀不在已见清单 %s，待登记: %s"
                                      % (",".join(TITLE_PREFIXES), ",".join(unknown))})
    mwo = WORKORDER_RE.search(title)
    if mwo:
        issues.append({"severity": "fail", "rule": "title-workorder",
                       "message": "标题含工单代号样式: %s" % mwo.group(0)})
    low = title.lower()
    hit_routes = [r for r in ROUTE_NAMES if r in low]
    if hit_routes:
        issues.append({"severity": "fail", "rule": "title-route",
                       "message": "标题含路线名（清单 %s 之内）: %s"
                                  % (",".join(ROUTE_NAMES), ",".join(hit_routes))})
    return issues


def is_doc_path(p):
    p_norm = p.replace("\\", "/")
    return p_norm.startswith("docs/") or p_norm.endswith(".md")


def check_docs_lines(text, changed_paths, historic):
    """规矩 2。返回 issues 列表。text 是整份提交说明；changed_paths 是改动清单。"""
    issues = []
    lines = [ln for ln in text.split("\n") if ln.startswith("Docs:")]
    if len(lines) == 0:
        if historic:
            issues.append({"severity": "expected", "rule": "docs-line",
                           "message": "历史提交：标记行缺失属预期（规矩自下一轮入库起生效）"})
        else:
            issues.append({"severity": "fail", "rule": "docs-line",
                           "message": "文档标记行缺失（正文须恰有一行以 Docs: 开头）"})
        return issues
    if len(lines) > 1:
        issues.append({"severity": "fail", "rule": "docs-line",
                       "message": "文档标记行多于一行: %d 行" % len(lines)})
        return issues
    line = lines[0]
    if EM_DASH not in line:
        issues.append({"severity": "fail", "rule": "docs-form",
                       "message": "标记行缺 em dash（—）分隔；合法形态是 "
                                  "`Docs: <路径> — <一句话>` 或 `Docs: none — <原因>`"})
        return issues
    left, reason = line[len("Docs:"):].split(EM_DASH, 1)
    left = left.strip()
    reason = reason.strip()
    if not reason:
        issues.append({"severity": "fail", "rule": "docs-form",
                       "message": "标记行 em dash 之后的原因/一句话为空"})
    changed_set = set(p.replace("\\", "/") for p in changed_paths)
    if left == "none":
        doc_hits = sorted(p for p in changed_set if is_doc_path(p))
        if doc_hits:
            issues.append({"severity": "fail", "rule": "docs-none-but-docs",
                           "message": "标记行写 none 却改了文档（docs/ 或 .md）: %s"
                                      % ",".join(doc_hits)})
        return issues
    if not left:
        issues.append({"severity": "fail", "rule": "docs-form",
                       "message": "标记行 em dash 之前没有路径"})
        return issues
    for part in left.split(","):
        path = part.strip()
        if not path:
            issues.append({"severity": "fail", "rule": "docs-form",
                           "message": "标记行的路径段有空项（逗号后缺路径）"})
            continue
        if path not in changed_set:
            issues.append({"severity": "fail", "rule": "docs-path",
                           "message": "标记行路径不在本笔改动清单里: %s" % path})
    return issues


def git_readonly(repo, args):
    cmd = ["git", "--no-optional-locks", "-C", repo] + args
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0:
        sys.stderr.write("git 命令失败（只读）: %s\n%s"
                         % (" ".join(cmd), proc.stderr.decode("utf-8", "replace")))
        sys.exit(2)
    return proc.stdout.decode("utf-8", "replace")


def changed_paths_of_commit(repo, sha):
    out = git_readonly(repo, ["diff-tree", "--no-commit-id", "--name-only",
                              "-r", "--root", "-z", sha])
    return [p for p in out.split("\0") if p]


def check_commit(sha, message, changed, historic):
    first_nl = message.find("\n")
    title = message.strip("\r\n").split("\n", 1)[0].strip()
    tier, trig, tier_issues = classify_paths(changed)
    issues = []
    issues += check_title(title)
    issues += check_docs_lines(message, changed, historic)
    issues += tier_issues
    return {
        "sha": sha,
        "title": title,
        "historic": historic,
        "changed": [p.replace("\\", "/") for p in changed],
        "tier": tier,
        "tier_label": TIER_LABEL.get(tier, tier),
        "tier_detail": trig,
        "issues": issues,
    }


def run_range(repo, rev_range, historic_all, historic_set):
    shas = git_readonly(repo, ["rev-list", "--reverse"] + [rev_range]).split()
    results = []
    for sha in shas:
        message = git_readonly(repo, ["log", "--format=%B", "-n", "1", sha])
        changed = changed_paths_of_commit(repo, sha)
        historic = historic_all or (sha in historic_set)
        results.append(check_commit(sha, message, changed, historic))
    return results


def read_changed_list(path):
    with open(path, "rb") as f:
        raw = f.read()
    text = raw.decode("utf-8", "replace")
    paths = []
    for ln in text.split("\n"):
        ln = ln.strip()
        if not ln or ln.startswith("#"):
            continue
        parts = ln.split()
        paths.append(parts[-1])
    return paths


def main(argv):
    ap = argparse.ArgumentParser(add_help=True,
                                 description="FC-02 提交说明与门禁档位机检（只读）")
    ap.add_argument("--repo", help="仓路径（范围模式）")
    ap.add_argument("--range", dest="rev_range", help="提交范围，如 A..B（范围模式）")
    ap.add_argument("--historic-all", action="store_true",
                    help="范围内全部按历史提交对待（标记行缺失属预期）")
    ap.add_argument("--historic", default="",
                    help="逗号分隔的提交号列表，这些笔按历史提交对待")
    ap.add_argument("--message", help="说明草稿文件（草稿模式）")
    ap.add_argument("--changed", help="改动清单文件（草稿模式；纯路径或 摘要+路径）")
    ap.add_argument("--label", default="(草稿)", help="草稿模式报告里显示的名字")
    ap.add_argument("--show-categories", action="store_true",
                    help="打印门禁档位分类表与出处后退出")
    ap.add_argument("--json", action="store_true", help="输出结构化 JSON")
    ap.add_argument("--enforce", action="store_true",
                    help="按不过退出非 0（默认报告式恒 0）")
    args = ap.parse_args(argv)

    if args.show_categories:
        for cat in CATEGORIES:
            print("== %s · %s" % (cat["tier"], cat["name"]))
            if cat["prefixes"]:
                print("   前缀: " + "  ".join(cat["prefixes"]))
            if cat["top_files"]:
                print("   顶层文件: " + "  ".join(cat["top_files"]))
            if cat["suffixes"]:
                print("   后缀: " + "  ".join(cat["suffixes"]))
            for s in cat["sources"]:
                print("   出处: " + s)
        print("== 补充口径")
        print("   未登记路径（不在任何一档）报 register 交人定档，不判错。")
        print("   标题前缀清单: " + ",".join(TITLE_PREFIXES))
        print("   工单代号样式: gov\\d{2}[a-z0-9]*-\\d{2}（工单给的形状加上实际批号字母）")
        print("   路线名清单: " + ",".join(ROUTE_NAMES))
        return 0

    historic_set = set(x.strip() for x in args.historic.split(",") if x.strip())

    if args.message:
        if not args.changed:
            sys.stderr.write("草稿模式需要 --changed <改动清单文件>\n")
            return 2
        if args.repo or args.rev_range:
            sys.stderr.write("草稿模式不与 --repo/--range 同用\n")
            return 2
        with open(args.message, "rb") as f:
            message = f.read().decode("utf-8", "replace")
        changed = read_changed_list(args.changed)
        results = [check_commit(args.label, message, changed, historic=False)]
    elif args.repo and args.rev_range:
        results = run_range(args.repo, args.rev_range, args.historic_all, historic_set)
    else:
        sys.stderr.write("用法：范围模式要 --repo + --range；草稿模式要 --message + --changed\n")
        return 2

    summary = {
        "commits": len(results),
        "fail": sum(1 for r in results for i in r["issues"] if i["severity"] == "fail"),
        "register": sum(1 for r in results for i in r["issues"] if i["severity"] == "register"),
        "expected": sum(1 for r in results for i in r["issues"] if i["severity"] == "expected"),
    }

    if args.json:
        print(json.dumps({"results": results, "summary": summary},
                         ensure_ascii=False, indent=2))
    else:
        for r in results:
            print("== %s%s" % (r["sha"], "（历史提交）" if r["historic"] else ""))
            print("标题: %s" % r["title"])
            print("改动: %d 个文件" % len(r["changed"]))
            print("档位: %s · %s" % (r["tier_label"],
                                     "触发: " + ",".join(r["tier_detail"]) if r["tier_detail"] else "-"))
            if not r["issues"]:
                print("问题: 无")
            for i in r["issues"]:
                print("[%s] %s" % (i["severity"], i["message"]))
            print()
        print("汇总: %d 笔，fail=%d register=%d expected=%d"
              % (summary["commits"], summary["fail"], summary["register"], summary["expected"]))

    if args.enforce and (summary["fail"] > 0 or summary["register"] > 0):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
