# -*- coding: utf-8 -*-
"""l1disk-3 第 5 步：tmp/salvage 各对象名在 work/governance/temp-audit.md 中的行号检索。
只输出 对象名 → 命中行号列表（每个名字最多 8 个行号），不抄行内容；
第 492 行（带内部地址形状）只记 skip，不输出其内容。只读。
输出：logs/audit-grep.txt
"""
import io
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, os.pardir, os.pardir, os.pardir, os.pardir, os.pardir))
AUDIT = os.path.join(REPO, "work", "governance", "temp-audit.md")
SKIP_LINES = {492}
MAXLINES = 8

NAMES = [
    # tmp 子目录（构建机 du 枚举）
    "acc4e", "acc4-runners-test", "acc4w", "acc-r2-t3c", "asancov", "catcov",
    "chatfix", "chatfixr", "diag1208", "filesui-diag", "filesuifix", "f-p6m",
    "gatescripts", "imeflk", "l1dirty", "l1inv", "leadasan", "lead-catcov",
    "lead-clean", "lead-tools", "lead-xvfbprobe", "manireal", "manireh",
    "occclean", "occcleanr", "occsan", "occsanr", "p5a", "p5b", "p5b-frames-trial",
    "p6", "p6m", "pfont", "pfontr", "rootgrant", "rptsize", "rptsize2",
    "rptsizer", "sec1m", "sec2m", "sec3", "sec3c", "sec3c-accept", "sec4",
    "sec4b", "sec4br", "sec4br2", "sec4r", "sec4r2", "sec4r3", "sec5",
    "sec5-accept", "sec5-cand", "smalla", "smalla2", "smallar", "smallb",
    "smallbr", "t2", "t2-accept", "t3a", "t3b", "t3c", "t3d", "t3e", "t3e-lead",
    "t3f", "t3g", "t3h", "t3k", "t3l", "tipnotice", "tipnoticer", "vm",
    "w4m", "w5r2", "w6", "wcf", "wcfr", "wdiag", "writeback", "writeback2",
    "writebackr", "x1r2i", "x1r2ir", "x1r2t", "x1r2tr", "x1r2tr2", "x1r2w",
    "x1r2wr",
    # tmp 顶层散文件
    "sec4br2-md5list.txt", "sec4br2.tar", "writeback2-logs.tar", "w-stale.txt",
    # salvage
    "acc4_gate.sh.after-20261213-englishround",
    "acc4_gate.sh.before-20261213-englishround",
    "acc4_gate.sh.before-20261213-round2name",
    "ev_rm.sh.v1", "main-uncommitted-2026-12.tar.gz",
    # freeze-build
    "whisper.cpp-git-4979e04f.tgz", "x11dev",
]


def main():
    hits = {}
    total = 0
    skipped = 0
    with io.open(AUDIT, "r", encoding="utf-8", errors="replace") as f:
        for i, line in enumerate(f, 1):
            total = i
            if i in SKIP_LINES:
                skipped += 1
                continue
            for n in NAMES:
                if n in line:
                    hits.setdefault(n, []).append(i)
    out = io.open(os.path.join(HERE, "logs", "audit-grep.txt"), "w",
                  encoding="utf-8", newline="\n")
    out.write("audit file scanned to line %d; skipped line(s): %s (content withheld)\n\n"
              % (total, sorted(SKIP_LINES)))
    for n in NAMES:
        hs = hits.get(n, [])
        out.write("%s -> %s\n" % (n, ",".join(str(h) for h in hs[:MAXLINES])
                                  + ("(+%d more)" % (len(hs) - MAXLINES) if len(hs) > MAXLINES else "")))
    out.close()
    none_hit = [n for n in NAMES if not hits.get(n)]
    print("names=%d with-hits=%d no-hit=%d skipped_lines=%d" %
          (len(NAMES), len(NAMES) - len(none_hit), len(none_hit), skipped))
    print("no-hit names: %s" % ", ".join(none_hit))


if __name__ == "__main__":
    sys.exit(main())
