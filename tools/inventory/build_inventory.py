# -*- coding: utf-8 -*-
"""按工单口径分类并生成 inventory.tsv（只读，仅写自己的交付目录）。

用法: python -I -X utf8 build_inventory.py <workspace_root> <outdir>
"""
import datetime
import io
import json
import os
import sys

# ---- 类别常量 ----
KEEP = "必须保留-唯一副本"
KEEP_UNTIL = "保留到入库完成-可重建"
DEL = "候选删除-可重建的中间物"
TREE = "交付目录的本体"
SENS = "敏感-只记元数据"
PEND = "待核"

# accept/ 顶层项 -> (类别, 重建依据, 备注)
ACC = {}


def put(names, cat, basis, note):
    for n in names.split(";"):
        n = n.strip()
        if n:
            ACC[n] = (cat, basis, note)


# --- 工单点名：必须保留 ---
put("_verify;logs;l1-clean2;occ-asan-step;_old", KEEP,
    "工单口径点名", "工单必须保留清单点名（_verify 评审/日志、logs 门禁日志、l1-clean2 归档包+摘要、occ-asan-step、_old）")
ACC["l1-clean2"] = (KEEP, "工单口径点名",
                    "整体必须保留（unique-306.pack.tar.gz 与 SHA256SUMS 为唯一副本）；内含候选删除子项：unique-306/（306 文件 171221682B，与归档包及 SHA256SUMS 内容级核对 306/306 一致）、status/（112 文件 49669B，与 unique-306.status.tar.gz 核对 112/112 一致）、evidence/（空目录）；见 report.md 子项清单")
put("cand-0f0b487;cand-w4;cand04;candE", KEEP,
    "工单口径 cand-*（上机记录/截图/动作日志）", "工单 cand-* 口径；cand04/candE 为无连字符同前缀宽口径")
put("cand_connect_cd.py;cand_install_d.py;cand_install_ew.py;cand_install_ew_parts.py;cand_install_pkg.py", KEEP,
    "cand 前缀宽口径", "cand 前缀验收驱动脚本，按宽口径归必须保留")
put("acc2.tar;acc2.md5;acc2-lf.md5;acc2-diff-file_browser.c.txt;acc2-diff-file_browser.h.txt;acc2-diff-files_ui.c.txt;acc2-diff-files_ui.h.txt;acc2-diff-shell.c.txt;acc2_gate.sh;acc3;acc3_gate.sh;acc3_prep.sh;acc4_gate.sh;acc4_prep.sh;acc4_runners_test.sh;acc4e;acc4e.tar;acc4w;acc4w.tar;acc4w-draft.tar;acc4w_gen.sh;accept.sh", KEEP,
    "工单口径 acc*/**", "工单 acc* 前缀口径（accept.sh 亦匹配 acc*）")
ACC["acc4w-draft.tar"] = (KEEP, "工单口径 acc*/**",
                          "草稿暂存包：与 acc4w.tar 成员 69 个共同、68 个同哈希（1 个不同），被终版取代；字面属 acc* 口径故列必须保留，建议用户裁决是否降为候选删除")
ACC["acc4e"] = (KEEP, "工单口径 acc*/**", "含 tree/ 交付树；与 acc4e.tar 内容级核对 55/55 一致（verify_results.json）")
ACC["acc4w"] = (KEEP, "工单口径 acc*/**", "含 tree/ 交付树；与 acc4w.tar 内容级核对 70/71 一致（目录多 1 个清单文件 acc4w-draft.md5）")
ACC["acc2.md5"] = (KEEP, "工单口径 acc*/**",
                   "发现：acc2.md5 与 acc2-lf.md5 哈希相同（仅分隔符格式差异）；两清单与 acc2.tar 成员 md5 22/22 全部不一致（CRLF/LF 规范化后亦不匹配，见 acc2_verify2.txt）——清单与包不对应，包内容以包为准")
put("review-r1-ld01.md;review-r1-ld01-output.txt", KEEP,
    "工单口径（评审报告，_verify 同类）", "ld01 评审报告与输出，位于根下，按评审报告口径必须保留")
put("lead-clean2-frozen.tsv", KEEP, "工单口径（冻结清单，交接单 A3 引用）", "l1-clean2 冻结清单，唯一副本")
put("iso-host.sha256", KEEP, "唯一记录", "宿主 ISO 摘要清单；ISO 本体已移除（iso_remove.sh），摘要为唯一记录")
put("NOTES.md", KEEP, "工单口径（NOTES.md）", "accept 根盘点笔记")
put("w7;w5d", KEEP, "工单口径（各交付目录 report.md/logs）", "w7=logs+report.md；w5d=diff/+report.md；交付记录")
put("proof-shots", KEEP, "工单口径（截图证据）", "proof 截图目录")

# --- 保留到入库完成 ---
for d in ("commits", "commits-docs0012", "commits-p6", "commits-sec1", "commits-sec2",
          "commits-t2", "commits-t3a", "commits-t3c", "commits-t3d", "commits-t3e",
          "commits-t3f", "commits-t3g", "commits-v", "commits-w4"):
    ACC[d] = (KEEP_UNTIL, "工单口径 commits-*/**", "提交说明与提交集；提交已在 git，入库核对完之前保留")
for f in ("commit_msg_catalog.txt", "commit_msg_catalog_fix.txt", "commit_msg_files.txt",
          "commit_msg_ime.txt", "commit_msg_ld01.txt", "commit_msg_recovery.txt"):
    ACC[f] = (KEEP_UNTIL, "工单口径 commits-*/** 同类", "提交说明文本；提交已在 git")
ACC["_stage"] = (KEEP_UNTIL, "工单口径 _stage/<标签>/tree 与 combined.md5",
                 "门禁与提交依据，各单入库并核对完之前必须留；内含候选删除子项：10 个 .tar 共 30576640B（工单授权：mk/mk_stage.py 可重建，脚本已确认存在）与 _old/")

# --- 候选删除（顶层项级） ---
ACC["i18n-kit"] = (DEL, "解包副本：与 i18n-kit.tar 内容级核对 14/14 同哈希（verify_results.json）", "解包目录，可由 i18n-kit.tar + i18n-kit.md5 重建；两 tar/md5 本体列待核（重建源须留）")
ACC["i18n-kit2"] = (DEL, "解包副本：与 i18n-kit2.tar 内容级核对 7/7 同哈希", "解包目录，可由 i18n-kit2.tar + i18n-kit2.md5 重建")
ACC["sec1m"] = (DEL, "解包副本：与 sec1m.tar 内容级核对 10/10 同哈希", "解包目录（tree/ 形态），可由 sec1m.tar 重建")
put("_dbg.sh;_dbg.txt", DEL, "临时调试残渣（各 138B）", "调试输出文件，无引用证据")

# --- 敏感 ---
ACC["secrets-0012"] = (SENS, "不可重建", "敏感·未读：含 bak-pw/ 明文口令备份；本次仅 stat 元数据（1 子目录、15 文件、854224B），未打开、未读内容、未算摘要")

# --- 交付目录本体（有 tree/） ---
for d in ("chat-input", "occ-sanitizer", "occclean", "p-font", "p5a", "p5b", "p5d", "p6",
          "sec1", "sec2", "sec3", "sec3c", "sec4", "sec4b", "sec5", "small-a", "small-a2",
          "small-b", "tipnotice", "v", "w4m-cand", "w5", "w6", "w7b", "world-check", "writeback"):
    ACC[d] = (TREE, "交付目录本体（tree/）；入库后可从 git 重建",
              "入库核对完之前保留；内部 logs/、report.md、NOTES.md 属工单必须保留性质；入库后是否删由用户定")

# --- 待核（accept 其余） ---
PEND_NAMES = {
    "_sec3_orig": "sec3 原始副本，疑可由 sec3/ 重建，未核",
    "_sec3_stage": "sec3 暂存副本，疑中间物，未核",
    "_sec3_stage2": "sec3 暂存副本2，疑中间物，未核",
    "p0": "补丁中间物（patch_p0_*.py + diffs/）；与 p0.tar 名字空间完全不相交，不能按包重建",
    "p0.tar": "包内容为 build/i18n+tests，与 p0/ 不相交；未见对应解包目录，归属未核",
    "p0r3": "p0 第三轮工作区（build_check/full/in/work），疑中间物，未核",
    "p1": "full/evidence 工作区，evidence 属证据性质，未核",
    "p1check": "base-d 校验工作区，未核",
    "p2": "_pull/full/logs 工作区，含 report.md（性质待归），未核",
    "p3": "full 工作区+logs，未核",
    "p4": "full 工作区，未核",
    "p5c": "_scratch 探针（sites.json），疑中间物，未核",
    "r2": "frozen+logs*3 工作区，未核",
    "r4": "仅 r4-changes.tgz（261375B），变更打包，未核",
    "r5": "mirror_build/mirror_user_shared 镜像，疑中间物，未核",
    "r6": "logs/probes 探测，未核",
    "rptsize": "work/（含 drop.tar.gz），未核",
    "stage": "recovery/ 暂存，未核",
    "w4": "_merge/_scratch/full/logs/merged 合并工作区，疑中间物，未核",
    "x1": "full/full_tmp_base 工作区，含 report.md（性质待归），未核",
    "x2": "tests/user 副本，未核",
    "mk": "构建脚本目录（a/b/构建脚本），工具性质，未核",
    "mk2": "tests/user 副本，未核",
    "bin": "6 个小工具（cand/cand_known_hosts/candscp/l1 等，2200B），未核",
    "md5-check": "md5 清单检查产物（12 文件 27394B），未核",
    "m": "before+logs 快照对比，疑中间物，未核",
    "f": "logs（f.log），疑临时，未核",
    "l1-cleanup": "另一轮 L1 清理（dirty/evidence/unique-174，385 文件 24034752B）；工单未点名，与 l1-clean2 关系未核",
    "x1r2": "x1r2 工作区大杂烩（base/dist/integrated/merged/logs/probes/scratch 等 616 文件 25855949B）；logs/ 属必须保留性质，其余未核",
    "x1r2-review": "x1r2 评审产物（6 文件 10723B，含 vmx-before-connect.txt），未核",
    "wdiag": "诊断工作区（logs + pty-raw，27 文件 898668B），未核",
    "comb.tar": "历史暂存包，无解包目录；疑由 rounds_comb.sh 产出，未核",
    "be1x.tar": "be1 轮暂存包，无解包目录，未核",
    "s4.tar": "暂存包（疑对应 sec4），无同名词目录，未核",
    "shellime.tar": "暂存包，无解包目录，未核",
    "ld1.tar": "ld1 轮暂存包，无解包目录，未核",
    "overlay-all.tar": "overlay 暂存包，疑由 pack_ime.sh 产出，未核",
    "overlay.tar": "overlay 暂存包，未核",
    "overlay-ime.tar": "overlay 暂存包，未核",
    "overlay-recovery.tar": "overlay 暂存包，未核",
    "inprogress-20261209-1603.tar": "进行中快照包，配套 inprogress-files.txt/inprogress-md5.txt 清单，未核",
    "inprogress-files.txt": "inprogress 包文件清单，唯一记录性质，未核",
    "inprogress-md5.txt": "inprogress 包 md5 清单，唯一记录性质，未核",
    "i18n-kit.tar": "i18n-kit/ 删除后的唯一重建源；内容是否已入库未核",
    "i18n-kit.md5": "i18n-kit.tar 配套摘要清单",
    "i18n-kit2.tar": "i18n-kit2/ 删除后的唯一重建源；内容是否已入库未核",
    "i18n-kit2.md5": "i18n-kit2.tar 配套摘要清单",
    "sec1m.tar": "sec1m/ 删除后的唯一重建源；内容是否已入库未核",
    "i18n-base-reviewed.tsv": "i18n 评审基线（54017B），唯一记录性质，未核是否已入库",
}
for n, note in PEND_NAMES.items():
    ACC[n] = (PEND, "未取得重建依据或唯一性证据", note)

# 其余 accept 根下脚本/diff/文本（未点名前缀的操作与探测脚本）-> 待核
for extra in ("adv_rerun.sh", "be1-catalog.diff", "be1-chat.diff", "be1_accept.sh",
              "be1_base.sh", "be1_base2.sh", "be1_base_launch.sh", "catalog_shape.py",
              "category_each.sh", "chain_gate.sh", "check_inprogress.sh", "cleanup1.sh",
              "commit_check.sh", "dbg6.c", "dbg7.c", "dbg8.c", "dbg9.c", "disk_survey.sh",
              "disk_survey2.sh", "disklook.sh", "dock-tip-makefile-block.txt",
              "evidence_cleanup.sh", "evidence_inventory.sh", "evidence_phase1.sh",
              "f1-f1tui.py", "f1-src.diff", "f1-tests.diff", "launch.sh", "l1_archive.sh",
              "l1_rm.sh", "lead-clean2-audit.sh", "lead-clean2-keep.sh", "lead-clean2-pack.sh",
              "lead-catcov.sh", "ld1_accept.sh", "ld1_accept_b.sh", "links_uncovered.py",
              "makeroom.sh", "mech_gate.sh", "merge_probe.c", "merge_probe2.c", "mk_wt.sh",
              "occ_each.sh", "pack_ime.sh", "pkg_gate.sh", "planprobe.sh", "probe_build.sh",
              "probe_copy.sh", "probe_patch.py", "queue_gate.sh", "r2_acc.sh", "rounds.sh",
              "rounds_comb.sh", "sbx_exp.sh", "sec3c_rerun.sh", "sec5_rerun.sh", "seat_pkg.sh",
              "setup_ime.sh", "t2_r2.sh", "t2_sec3.sh", "t2_w6.sh", "t2_w7b_loop.sh",
              "tui_each.sh", "tui_suites.sh", "v_probe.sh", "verify_evidence_copy.py",
              "verify_levels.sh", "wait_file.sh", "wait_gate.sh", "world_comb.sh",
              "x1r2_roundA.sh", "x1r2_roundB.sh", "x1r2_swap.sh", "iso_remove.sh",
    "make_base_reviewed.py", "p0_gate.sh", "plansnap.sh", "run_ime.sh",
    "sandbox_probe.sh"):
    ACC[extra] = (PEND, "未取得重建依据或唯一性证据", "一次性验收操作/探测脚本或 diff，性质：历史操作记录")

# docs- 文档审计轮次
for d, extra in (("docs-0012", "delivery/diff/logs"), ("docs-0012b", "bak/diff/logs（bak/ 为文档备份副本）"),
                 ("docs-0012c", "bak/diff/logs"), ("docs-0012d", "bak/diff/logs"),
                 ("docs-0012e", "bak/diff/logs"), ("docs-0012f", "bak/diff/logs"),
                 ("docs-2010", "diff/logs"), ("docs-2200", "diff/logs"), ("docs-2250", "diff/logs")):
    ACC[d] = (PEND, "未取得重建依据", "文档审计轮次产物（%s）；内部 bak/ 副本属候选删除性质" % extra)

# gui-top / governance / docs-bak
GUI_TOP = {
    "__pycache__": (DEL, "Python 字节码缓存，解释器自动重建", "可安全删除"),
    "base": (DEL, "空目录（0 文件 0B）", "空目录"),
}
GOV = {
    "temp-audit.md": (KEEP, "治理审计日志，唯一副本", "本次已追加一条盘点审计记录"),
    "workspace-inventory.tsv": (KEEP, "盘点产物唯一副本", ""),
    "doc-inventory.tsv": (KEEP, "盘点产物唯一副本", ""),
    "l1-home-inventory.tsv": (KEEP, "盘点产物唯一副本", ""),
    "inventories": (KEEP, "盘点产物唯一副本", ""),
    "doc-review": (KEEP, "评审文档唯一副本", ""),
    "batches": (PEND, "未核", "批次记录（16 文件 26150B）"),
    "tools": (PEND, "未核", "治理工具（25 文件 450335B）"),
}
DOCS_BAK = {
    "README.md.bak-0012": (DEL, "*.bak-* 工单口径", "docs/plans/gui/README.md 的备份；主文件存在"),
    "README.md.bak-2200": (DEL, "*.bak-* 工单口径", "主文件存在"),
    "README.md.bak-2250": (DEL, "*.bak-* 工单口径", "主文件存在"),
}


def clean(s):
    return (s or "").replace("\t", " ").replace("\r", " ").replace("\n", " ")


def fmt_ts(ts):
    if not ts:
        return ""
    return datetime.datetime.fromtimestamp(ts).strftime("%Y-%m-%d %H:%M:%S")


def main():
    root = os.path.abspath(sys.argv[1])
    outdir = os.path.abspath(sys.argv[2])
    stats = json.load(io.open(os.path.join(outdir, "stats.json"), encoding="utf-8"))
    rows = []
    missing = []
    for it in stats["items"]:
        region, name = it["region"], it["path"]
        if region == "accept":
            if name in ACC:
                cat, basis, note = ACC[name]
            else:
                cat, basis, note = PEND, "未映射", "分类映射缺失"
                missing.append(name)
        elif region == "gui-top":
            if name in GUI_TOP:
                cat, basis, note = GUI_TOP[name]
            else:
                cat, basis, note = PEND, "工单仅要求列项与大小", "gui-refresh 顶层项（脚本/截图/数据目录），分类裁决不在本单范围"
        elif region == "governance":
            if name in GOV:
                cat, basis, note = GOV[name]
            elif ".bak-" in name:
                cat, basis, note = DEL, "*.bak-* 工单口径", "temp-audit.md 备份"
            else:
                cat, basis, note = PEND, "未映射", ""
        else:  # docs-bak
            cat, basis, note = DOCS_BAK.get(name, (PEND, "", ""))
        if it.get("sensitive"):
            note = clean(note)
            maxf = "<sensitive-skipped>"
        else:
            note = clean(note)
            maxf = clean(it.get("max_file", ""))
        rows.append([
            region, name, it["kind"], str(it.get("files", 0)), str(it.get("bytes", 0)),
            maxf, str(it.get("max_file_bytes", 0)), fmt_ts(it.get("mtime_max", 0)),
            cat, clean(basis), note,
        ])
    outp = os.path.join(outdir, "inventory.tsv")
    with io.open(outp, "w", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(["region", "path", "kind", "files", "bytes", "max_file",
                           "max_file_bytes", "mtime_max", "category", "rebuild_basis", "note"]) + "\n")
        for r in rows:
            f.write("\t".join(r) + "\n")
    print("rows:", len(rows), "missing mapping:", len(missing))
    for m in missing:
        print("MISSING:", m)
    # 类别汇总
    agg = {}
    for r in rows:
        c = agg.setdefault(r[8], [0, 0])
        c[0] += 1
        c[1] += int(r[4])
    for k in sorted(agg):
        print(k, "items:", agg[k][0], "bytes:", agg[k][1])


if __name__ == "__main__":
    main()
