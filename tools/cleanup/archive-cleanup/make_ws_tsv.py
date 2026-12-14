# -*- coding: utf-8 -*-
"""Generate ws-archive-copies.tsv with per-row suggestions from ws_final.tsv."""
import os, time
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
INT = os.path.join(os.path.dirname(HERE), "intermediate")
outdir = os.path.dirname(HERE)

def suggest(rel, kind, n, size):
    # rel uses forward slashes, relative to rescue root
    if rel == "archive":
        return ("待核",
                "救援根保全目录（含 work-frozen-20261130 批次包、backups/、old-kernel/、旧工树镜像）；"
                "仓内 docs/archive/archive-register.md 登记其定位；删除须按零丢失规则先记台账（路径+sha256+理由）")
    if rel == "attic":
        return ("待核",
                " attic 总述在 docs/archive/archive-register.md 登记；主任务书挂账「attic 独有件 46 份补进文档清单（按归档层读）」未完；删除须台账")
    if rel == "artifacts/archive":
        return ("待核",
                "证据目录 artifacts/ 下的归档快照（2 件、478,560,370 字节，12-06）；属证据保全范围，是否随「不再归档」政策清理待裁决")
    if rel == "docs/misc/archive":
        return ("留-待核",
                "工作区 misc 镜像：docs/ledger/registers/archive-deferred.tsv 登记的延后批次原件在此"
                "（如 kernel-interface-tables 13 份仅 2 份进仓）；仓内未进仓部分的唯一原件，进仓或裁定放弃前不可删")
    if rel.startswith("~/"):
        return ("建议直删",
                "误建的字面 ~ 目录（2026-12-13 17:52，疑似命令引号误写）下的空壳 bak（0 件）；非任务产物；删除时台账记一笔（inventory.md 顺带发现节）")
    if rel.startswith("work/governance/"):
        return ("留",
                "治理单在途（最新修改 2026-12-13/14）；bak 为搬前备份与工作底稿（零丢失纪律的凭证），随各自治理单收口后清理")
    if rel.startswith("work/gui-refresh/accept/"):
        return ("留",
                "验收交付目录内的备份/快照（gov04-F/J、land2、gov07、r2 等为近 48h 在途评审的比对基线）；"
                "各交付目录收口时随目录一并处置，不在本轮归档清理范围")
    if rel.startswith("artifacts/"):
        return ("留",
                "证据包内截图等原件备份（desktop-refresh-2026-12 等），属证据保全；验收未收口前不动")
    if rel.startswith("docs/"):
        return ("待核",
                "工作区活文档树内的 .bak 搬前备份；对账完成后可清，删除时按零丢失规则记台账")
    return ("待核",
            "工作区过程备份（gui-refresh 工作区非 accept 部分）；对应任务收口后随目录清理")

rows = []
with open(os.path.join(INT, "ws_final.tsv"), encoding="utf-8") as fh:
    for ln in fh:
        p = ln.rstrip("\n").split("\t")
        if len(p) < 5:
            continue
        rel, kind, n, size, mt = p[0], p[1], int(p[2]), int(p[3]), p[4]
        s, r = suggest(rel, kind, n, size)
        rows.append([rel, kind, str(n), str(size), mt, s, r])

with open(os.path.join(outdir, "ws-archive-copies.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("路径（相对救援根）\t类型\t文件数\t字节\t最新修改\t建议\t理由\n")
    for r in rows:
        fh.write("\t".join(r) + "\n")

c = Counter(r[5] for r in rows)
tf = sum(int(r[2]) for r in rows)
tb = sum(int(r[3]) for r in rows)
print("rows:", len(rows), dict(c), "files:", tf, "bytes:", tb)
