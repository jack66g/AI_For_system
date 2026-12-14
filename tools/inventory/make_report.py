# -*- coding: utf-8 -*-
"""从 inventory.tsv 计算 report.md 需要的表格数据片段 -> report_data.md（只读输入）。"""
import io
import os
import sys

outdir = os.path.abspath(sys.argv[1])
rows = []
with io.open(os.path.join(outdir, "inventory.tsv"), encoding="utf-8") as f:
    header = f.readline().rstrip("\n").split("\t")
    for line in f:
        rows.append(line.rstrip("\n").split("\t"))

col = {k: i for i, k in enumerate(header)}
out = io.StringIO()
W = out.write


def mb(b):
    return "%.1f MiB" % (b / 1048576.0)


# 总量
total_items = len(rows)
total_bytes = sum(int(r[col["bytes"]]) for r in rows)
acc_rows = [r for r in rows if r[col["region"]] == "accept"]
W("# 盘点数据片段（由 make_report.py 生成）\n\n")
W("总项数: %d；总字节: %d（%s）\n\n" % (total_items, total_bytes, mb(total_bytes)))
W("accept 区域: %d 项，%d B（%s）；其余区域见 inventory.tsv\n\n" % (
    len(acc_rows), sum(int(r[col["bytes"]]) for r in acc_rows),
    mb(sum(int(r[col["bytes"]]) for r in acc_rows))))

# 前 20 大
W("## 前 20 大项（全区域，按字节）\n\n")
W("| 路径 | 区域 | 文件数 | 字节 | 类别 |\n|---|---|---|---|---|\n")
for r in sorted(rows, key=lambda x: -int(x[col["bytes"]]))[:20]:
    W("| %s/%s | %s | %s | %d (%s) | %s |\n" % (
        r[col["region"]], r[col["path"]], r[col["region"]], r[col["files"]],
        int(r[col["bytes"]]), mb(int(r[col["bytes"]])), r[col["category"]]))
W("\n")

# 各类别统计
W("## 类别汇总（顶层项级）\n\n")
W("| 类别 | 项数 | 字节 | 占比 |\n|---|---|---|---|\n")
agg = {}
for r in rows:
    c = agg.setdefault(r[col["category"]], [0, 0])
    c[0] += 1
    c[1] += int(r[col["bytes"]])
for k in sorted(agg, key=lambda x: -agg[x][1]):
    W("| %s | %d | %d (%s) | %.1f%% |\n" % (k, agg[k][0], agg[k][1], mb(agg[k][1]), 100.0 * agg[k][1] / total_bytes))
W("\n")

# 候选删除清单（顶层项级明细）
W("## 候选删除清单（顶层项级明细）\n\n")
W("| 路径 | 文件数 | 字节 | 依据 |\n|---|---|---|---|\n")
for r in rows:
    if r[col["category"]] == "候选删除-可重建的中间物":
        W("| %s/%s | %s | %d | %s |\n" % (r[col["region"]], r[col["path"]],
          r[col["files"]], int(r[col["bytes"]]), r[col["rebuild_basis"]]))
W("\n")
del_top = sum(int(r[col["bytes"]]) for r in rows if r[col["category"]] == "候选删除-可重建的中间物")
W("顶层级小计: %d 项 %d B（%s）\n\n" % (
    sum(1 for r in rows if r[col["category"]] == "候选删除-可重建的中间物"), del_top, mb(del_top)))

# 子项级候选删除（核对所得，来自 verify_results/stats_extra/empty_dirs）
W("## 候选删除清单（子项级，已核对/有授权依据）\n\n")
W("| 子项 | 文件数 | 字节 | 依据 |\n|---|---|---|---|\n")
subs = [
    ("accept/l1-clean2/unique-306/", 306, 171221682, "与 unique-306.pack.tar.gz 及 unique-306.SHA256SUMS 内容级 SHA256 核对 306/306 一致"),
    ("accept/l1-clean2/status/", 112, 49669, "与 unique-306.status.tar.gz 内容级核对 112/112 一致"),
    ("accept/l1-clean2/evidence/", 0, 0, "空目录"),
    ("accept/_stage/*.tar（10 个）", 10, 30576640, "工单授权：accept/mk/mk_stage.py 可重建（脚本已确认存在）"),
    ("accept 下 16 个空目录（见 empty_dirs.txt）", 0, 0, "空目录（工单口径）"),
    ("work/governance/temp-audit.md.bak-*（6 个）", 6, 360924, "*.bak-* 工单口径"),
    ("docs/plans/gui/README.md.bak-*（3 个）", 3, 156310, "*.bak-* 工单口径；主文件存在"),
    ("work/gui-refresh/__pycache__/", 14, 87190, "Python 字节码缓存，自动重建"),
    ("work/gui-refresh/base/", 0, 0, "空目录"),
]
for p, n, b, b2 in subs:
    W("| %s | %d | %d | %s |\n" % (p, n, b, b2))
sub_bytes = sum(b for _, _, b, _ in subs) - 360924 - 156310 - 87190  # 顶层级已含三处
W("\n子项级独有小计（不含顶层级已计的 bak/pycache）: %d B（%s）\n\n" % (sub_bytes, mb(sub_bytes)))
W("候选删除总计（顶层级 + 子项级独有）: %d B（%s）\n\n" % (del_top + sub_bytes, mb(del_top + sub_bytes)))

# 必须保留清单
W("## 必须保留清单（顶层项级）\n\n")
W("| 路径 | 文件数 | 字节 | 依据摘要 |\n|---|---|---|---|\n")
keep_bytes = 0
for r in sorted([r for r in rows if r[col["category"]] == "必须保留-唯一副本"],
                key=lambda x: -int(x[col["bytes"]])):
    keep_bytes += int(r[col["bytes"]])
    W("| %s/%s | %s | %d | %s |\n" % (r[col["region"]], r[col["path"]], r[col["files"]],
      int(r[col["bytes"]]), r[col["rebuild_basis"]]))
W("\n必须保留小计: %d 项 %d B（%s）\n\n" % (
    sum(1 for r in rows if r[col["category"]] == "必须保留-唯一副本"), keep_bytes, mb(keep_bytes)))
W("注：l1-clean2 顶层项按整体计 255023715B，其中候选删除子项 171271351B；剔除后必须保留净字节为 %d B（%s）\n\n"
  % (keep_bytes - 171271351, mb(keep_bytes - 171271351)))

# 待核概览
W("## 待核概览（顶层项级，按字节降序，前 30）\n\n")
W("| 路径 | 文件数 | 字节 | 备注 |\n|---|---|---|---|\n")
pend = sorted([r for r in rows if r[col["category"]] == "待核"], key=lambda x: -int(x[col["bytes"]]))
for r in pend[:30]:
    W("| %s/%s | %s | %d | %s |\n" % (r[col["region"]], r[col["path"]], r[col["files"]],
      int(r[col["bytes"]]), r[col["note"]][:80]))
pend_b = sum(int(r[col["bytes"]]) for r in pend)
W("\n待核小计: %d 项 %d B（%s）\n\n" % (len(pend), pend_b, mb(pend_b)))

with io.open(os.path.join(outdir, "report_data.md"), "w", encoding="utf-8", newline="\n") as f:
    f.write(out.getvalue())
print("written report_data.md")
