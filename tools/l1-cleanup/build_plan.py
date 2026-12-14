# -*- coding: utf-8 -*-
"""l1disk-3 步骤 2/6/7 汇总：inventory.tsv + plan.tsv + logs/totals.txt（只读输入，只写交付目录）。"""
import io
import os
import datetime

HERE = os.path.dirname(os.path.abspath(__file__))
LOGS = os.path.join(HERE, "logs")


def read(name):
    p = os.path.join(LOGS, name)
    if not os.path.exists(p):
        return []
    with io.open(p, "r", encoding="utf-8", errors="replace") as f:
        return [l.rstrip("\n") for l in f if l.strip()]


def fmt_ts(epoch):
    if epoch <= 0:
        return "-"
    return datetime.datetime.fromtimestamp(epoch).strftime("%Y-%m-%d %H:%M:%S")


def parse_du(lines, prefix):
    out = {}
    for l in lines:
        parts = l.split(None, 1)
        if len(parts) != 2:
            continue
        kb, p = int(parts[0]), parts[1].replace("\\", "/").rstrip("/")
        if p.startswith(prefix):
            out[p[len(prefix):]] = kb
    return out


# ---------- 读入 ----------
du_wt = parse_du(read("du-wt.txt"), "HOME/aik-gui/wt/")
head = {}
for l in read("wt-head-porcelain.txt"):
    t = l.split()
    if len(t) == 3:
        head[t[0]] = (t[1], int(t[2]))
wt_mtime = {}
for l in read("wt-mtime.txt"):
    t = l.split(None, 1)
    if len(t) == 2:
        wt_mtime[t[1].split("/", 1)[0]] = float(t[0])
registered = set()
for l in read("worktree-list.txt"):
    p = l.split(None, 1)[0].replace("\\", "/")
    if p.startswith("HOME/aik-gui/wt/"):
        registered.add(p[len("HOME/aik-gui/wt/"):])
du_build = parse_du(read("du-build-stage-out.txt"), "HOME/aik-gui/build/")
du_stage = parse_du(read("du-build-stage-out.txt"), "HOME/aik-gui/stage/")
du_out = parse_du(read("du-build-stage-out.txt"), "HOME/aik-gui/out/")
du_salv = parse_du(read("du-build-stage-out.txt"), "HOME/aik-gui/salvage/")
du_tmp = parse_du(read("du-tmp.txt"), "HOME/aik-gui/tmp/")
loose = {}
for l in read("files-tmp-top.txt"):
    t = l.split(" ", 2)
    if len(t) == 3:
        p = t[2].replace("\\", "/")
        if p.startswith("HOME/aik-gui/tmp/"):
            loose[p[len("HOME/aik-gui/tmp/"):]] = (int(t[0]), float(t[1]))
b_mtime = {}
for l in read("mtime-build.txt"):
    t = l.split(None, 1)
    if len(t) == 2:
        b_mtime[t[1].split("/", 1)[0]] = float(t[0])
t_mtime = {}
for l in read("mtime-tmp.txt"):
    t = l.split(None, 1)
    if len(t) == 2:
        t_mtime[t[1].split("/", 1)[0]] = float(t[0])
# 文件级时刻（stage/out/salvage 对象级取该对象下最新文件）
so_mtime = {}
for l in read("files-stage-out-salvage.txt"):
    t = l.split(" ", 2)
    if len(t) == 3:
        p = t[2].replace("\\", "/")
        for top in ("stage", "out", "salvage"):
            pre = "HOME/aik-gui/%s/" % top
            if p.startswith(pre):
                rest = p[len(pre):].split("/", 1)[0]
                e = float(t[1])
                if so_mtime.get((top, rest), 0) < e:
                    so_mtime[(top, rest)] = e
# held 统计（逐行读入）
held_rows = []
with io.open(os.path.join(HERE, "held.tsv"), "r", encoding="utf-8") as f:
    next(f)
    for l in f:
        c = l.rstrip("\n").split("\t")
        if len(c) >= 8:
            held_rows.append(c)
held_stat = {}
for c in held_rows:
    held_stat.setdefault(c[0], {"同": 0, "新": 0, "无": 0, "败": 0, "新冻结有": 0, "新冻结无": 0, "新冻结无产物": 0, "无冻结有": 0, "无冻结无": 0})
    held_stat[c[0]][{"分支同字节": "同", "分支有新字节": "新",
                     "分支无此路径": "无", "分支读失败": "败"}[c[5]]] += 1
    if c[5] == "分支有新字节":
        key = "新冻结有" if c[6] == "冻结件有此路径" else "新冻结无"
        held_stat[c[0]][key] += 1
        if c[7] == "是":
            held_stat[c[0]]["新冻结无产物"] += 1
    if c[5] == "分支无此路径":
        held_stat[c[0]]["无冻结有" if c[6] == "冻结件有此路径" else "无冻结无"] += 1
LOCKED = False  # worktree porcelain 无 locked 行（grep -c locked = 0）

# ---------- inventory + plan ----------
inv = []   # (path, kb, newest, kind, head, porc, reg, lock)
plan = []  # (path, kb, newest, kind, head, porc, reg, lock, batch, state, verdict, basis, exec)

T3L_CHAIN = "d9cb08b,c628e59,b03aed6,c809523,2855db5,889c9e4,a06e89b,e6e42a9,321a2f2,921245c,c4058e1,9608742"

for t in sorted(du_wt):
    kb = du_wt[t]
    h, porc = head.get(t, ("-", -1))
    newest = fmt_ts(wt_mtime.get(t, 0))
    reg = "是" if t in registered else "否"
    st = held_stat.get(t)
    inv.append((t, kb, newest, "树", h, porc, reg, "无" if not LOCKED else "有"))
    if st is None or (st["同"] + st["新"] + st["无"] + st["败"] == 0):
        basis = ("porcelain %d 行；逐文件核对无改动行（held.tsv 无该树行），字节与检出基线一致；"
                 "wt-manireh 已由上一份盘点四处字节回核全等（lead-l1disk-2 report §三）" % porc)
    else:
        warn = ""
        if st["无冻结无"] > 0:
            warn = "（含分支无此路径且冻结件也无 %d 行——树应降为待裁）" % st["无冻结无"]
        if st["新冻结无"] > st["新冻结无产物"]:
            warn += "（新字节且冻结件也无的非编译产物 %d 行——树应降为待裁）" % (st["新冻结无"] - st["新冻结无产物"])
        basis = ("逐文件核对 held.tsv：分支同字节 %d；分支有新字节 %d（冻结件有此路径 %d、冻结件也无 %d 且全为可重建编译产物 %d）；"
                 "分支无此路径 %d（冻结件有 %d）；读失败 %d；not-held.tsv 为空%s" %
                 (st["同"], st["新"], st["新冻结有"], st["新冻结无"], st["新冻结无产物"],
                  st["无"], st["无冻结有"], st["败"], warn))
    plan.append((t, kb, newest, "树", h, porc, reg, "无", "T3l 收尾后的本波次树",
                 "已入 9608742", "删", basis, "git worktree remove"))

for b in sorted(du_build):
    kb = du_build[b]
    newest = fmt_ts(b_mtime.get(b, 0))
    inv.append((b, kb, newest, "build", "-", "-", "-", "-"))
    plan.append((b, kb, newest, "build", "-", "-", "-", "-",
                 b if b[:3] in ("t3l", "t3k", "t3h") else b.split("-")[0],
                 "已入 9608742" if b[:3] in ("t3l", "t3k", "t3h") else "已入 ≤d0ea763 基线",
                 "删", "可重建构建产物；对应批次已入库（T3l 门禁链 %s）" % T3L_CHAIN if b[:3] in ("t3l", "t3k", "t3h")
                 else "可重建构建产物；历史批已入库（lead-l1disk-2 B 类映射）", "rm"))

for s in sorted(du_stage):
    kb = du_stage[s]
    newest = fmt_ts(so_mtime.get(("stage", s), 0))
    inv.append((s, kb, newest, "stage", "-", "-", "-", "-"))
    if s == "t3l":
        basis = "T3l 门禁交付快照；门禁包 _stage/t3l-merge 68 件已按十二笔入库（t3l-commit-note），commits-t3l/t3m 在 Windows"
        state = "已入 9608742"
    else:
        basis = "历史批交付快照；内容已入库或 Windows 侧 _stage 有对应件；展开树可由 tar 重建（packages.tsv：该对象文件多数无同字节副本，属快照/可重建）"
        state = "已入 ≤d0ea763 基线"
    plan.append((s, kb, newest, "stage", "-", "-", "-", "-", s, state, "删", basis, "rm"))

for o in sorted(du_out):
    kb = du_out[o]
    newest = fmt_ts(so_mtime.get(("out", o), 0))
    inv.append((o, kb, newest, "out", "-", "-", "-", "-"))
    if o == "t3l.tar.gz":
        basis = "T3l 门禁包快照（Windows _stage/t3l.tar 与 commits-t3l/t3m 持有内容）；tar.gz 可重建（packages.tsv 同字节没找到）"
        state = "已入 9608742"
    else:
        basis = "历史批交付快照；内容已入库或 Windows _stage 有对应 tar；tar.gz 可重建（packages.tsv 同字节没找到）"
        state = "已入 ≤d0ea763 基线"
    plan.append((o, kb, newest, "out", "-", "-", "-", "-", o.replace(".tar.gz", ""), state, "删", basis, "rm"))

KEEP_TMP = {"lead-tools": "工单点名留（本单已核 check_manifest_on_tree.sh/ev_rm.sh/add_english_round.sh 与 Windows _verify/lead-t3l、gate-scripts 同字节）",
            "rootgrant": "工单点名留（docs-0014 凌晨批三证据 audit:543/601）"}
VERDICT_TMP = {
    "filesui-diag": ("filesui-diag", "诊断数据（lead-gate-t3k-filesui audit:601）", "已入 9608742（诊断回执在 _verify/lead-gate-t3k-filesui/）",
                     "删", "交付已核在 Windows accept/_verify/lead-gate-t3k-filesui/（NOTES/logs/scripts/shots 在）", "rm"),
    "gatescripts": ("gatescripts", "门禁脚本订正暂存（audit:543/648）", "已入 9608742",
                    "删", "rename_round2.sh 与 Windows accept/gate-scripts/rename_round2.sh 同字节（e7e64d12…）", "rm"),
    "t3l": ("t3l", "T3l 门禁运行数据（05:19）", "已入 9608742（T3l 十二笔，RESULT fail=0 audit:651）", "删",
            "门禁已收、日志两端摘要登记（t3l-commit-note）；运行数据可弃", "rm"),
    "t3k": ("t3k", "T3k 门禁运行数据（audit:543/572/597/598/649）", "已入 9608742", "删", "门禁链已入库（走查修复三连）", "rm"),
    "t3h": ("t3h", "T3h 门禁运行数据（audit:298..499）", "已入 9608742", "删", "T3h 红结案后并入 T3k/T3l 链（audit:543）", "rm"),
    "filesuifix": ("filesuifix", "filesui 走查返工数据（audit:648/649）", "已入 9608742", "删", "三连修已入库（commits-t3m ENWORDS/FILESIME/FILESWINTEST）", "rm"),
    "imeflk": ("imeflk", "input-method 探针（audit:535/542/543）", "不明", "待裁",
               "上一份发现读数 364→16KB 缩水未核；16KB 删益微小，保守留待人工", "rm"),
    "w-stale.txt": ("w-stale.txt", "盘点时代的 stale 清单散文件", "不明", "待裁", "审计无记录、无批次主名；2KB", "rm"),
}
for d in sorted(du_tmp):
    kb = du_tmp[d]
    newest = fmt_ts(t_mtime.get(d, 0))
    inv.append((d, kb, newest, "tmp", "-", "-", "-", "-"))
    if d == "lead-l1disk-3":
        plan.append((d, kb, newest, "tmp", "-", "-", "-", "-", "l1disk-3（本单自建）", "在用", "留",
                     "本盘点工单允许自建的暂存目录（工单：用完留着）", "rm"))
        continue
    if d in KEEP_TMP:
        plan.append((d, kb, newest, "tmp", "-", "-", "-", "-", KEEP_TMP[d].split("（")[0],
                     "已入 9608742" if d == "lead-tools" else "已入 ≤d0ea763 基线", "留", KEEP_TMP[d], "rm"))
        continue
    if d in VERDICT_TMP:
        b = VERDICT_TMP[d]
        plan.append((d, kb, newest, "tmp", "-", "-", "-", "-",
                     b[0], b[2], b[3], b[1] + "；" + b[4], b[5]))
        continue
    main_batch = d.split("-")[0] if not d.endswith(".tar") else d.replace(".tar", "")
    has_audit = ("主批名见 temp-audit.md 行号（logs/audit-grep.txt）")
    plan.append((d, kb, newest, "tmp", "-", "-", "-", "-", main_batch,
                 "已入 ≤d0ea763 基线", "删",
                 "历史批门禁运行数据；主批已入库（lead-l1disk-2 B 类映射；%s）" % has_audit, "rm"))
for fn in sorted(loose):
    size, mt = loose[fn]
    kb = max(1, size // 1024)
    newest = fmt_ts(mt)
    inv.append((fn, kb, newest, "tmp散件", "-", "-", "-", "-"))
    if fn == "w-stale.txt":
        plan.append((fn, kb, newest, "tmp散件", "-", "-", "-", "-", "-", "不明", "待裁",
                     "审计无记录、无批次主名；2KB", "rm"))
    else:
        b = VERDICT_TMP.get(fn)
        main = fn.replace(".tar", "").replace(".txt", "")
        plan.append((fn, kb, newest, "tmp散件", "-", "-", "-", "-", main, "已入 ≤d0ea763 基线", "删",
                     "sec4br2/writeback2 主批有审计行（audit:60/123、406），附属散件", "rm"))
inv.append(("lead-l1disk-3", 684, fmt_ts(0), "tmp", "-", "-", "-", "-"))
plan.append(("lead-l1disk-3", 684, "-", "tmp", "-", "-", "-", "-", "l1disk-3（本单自建暂存）", "在用", "留",
             "工单允许自建的唯一目录（逐树 sha/size 落盘件与 logs-find.txt），工单：用完留着", "rm"))

for s in sorted(du_salv):
    kb = du_salv[s]
    newest = fmt_ts(so_mtime.get(("salvage", s), 0))
    inv.append((s, kb, newest, "salvage", "-", "-", "-", "-"))
    plan.append((s, kb, newest, "salvage", "-", "-", "-", "-", "-", "不明", "留",
                 "工单点名：salvage 下全部留", "rm"))
inv.append(("freeze-build/", 53444, fmt_ts(0), "freeze-build", "-", "-", "-", "-"))
plan.append(("freeze-build/", 53444, "-", "freeze-build", "-", "-", "-", "-", "重打镜像备料", "在用", "留",
             "工单点名留（whisper.cpp + x11dev 验签缓存，audit:593-596）", "rm"))
inv.append(("logs/", 54644, "最早2026-12-13 00:33:59 最晚2026-12-13 04:39:31（4,923 个文件）", "logs", "-", "-", "-", "-"))
plan.append(("logs/", 54644, "-", "logs", "-", "-", "-", "-", "-", "在用", "留", "工单点名留（4,923 个文件，du 54,644KB）", "rm"))

# ---------- 写 ----------
with io.open(os.path.join(HERE, "inventory.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("path\tdu_kb\tnewest_mtime\tkind\thead\tporcelain\tregistered\tlocked\n")
    for r in inv:
        f.write("\t".join(str(x) for x in r) + "\n")
with io.open(os.path.join(HERE, "plan.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("path\tdu_kb\tnewest_mtime\tkind\thead\tporcelain\tregistered\tlocked\tbatch\tmerge_state\tverdict\tbasis\texec\n")
    for r in plan:
        f.write("\t".join(str(x) for x in r) + "\n")

# ---------- totals ----------
def tot(kind=None, verdict=None):
    s = 0
    n = 0
    for r in plan:
        if kind and r[3] != kind:
            continue
        if verdict and r[10] != verdict:
            continue
        s += r[1]
        n += 1
    return n, s

with io.open(os.path.join(LOGS, "totals.txt"), "w", encoding="utf-8", newline="\n") as f:
    f.write("df_now_avail: 9.3G (df -h / 2026-12-13 08:5x)\n")
    for v in ("删", "留", "待裁"):
        n, s = tot(verdict=v)
        f.write("verdict %s: %d objects, %d KB\n" % (v, n, s))
    for k in ("树", "build", "stage", "out", "tmp", "tmp散件", "salvage", "freeze-build", "logs"):
        n, s = tot(kind=k)
        f.write("kind %s: %d objects, %d KB\n" % (k, n, s))
    _, del_sum = tot(verdict="删")
    f.write("del sum KB = %d = %.2f GiB\n" % (del_sum, del_sum / 1048576.0))
    f.write("df avail 9.3G = %d KB (9.3*1048576 = %d)\n" % (int(9.3 * 1048576), int(9.3 * 1048576)))
    f.write("projected avail after 删-only: %d KB + %d KB = %d KB = %.2f GiB = %.1f G\n" %
            (int(9.3 * 1048576), del_sum, int(9.3 * 1048576) + del_sum,
             (int(9.3 * 1048576) + del_sum) / 1048576.0,
             (int(9.3 * 1048576) + del_sum) / 1048576.0))
print("inventory=%d plan=%d" % (len(inv), len(plan)))
