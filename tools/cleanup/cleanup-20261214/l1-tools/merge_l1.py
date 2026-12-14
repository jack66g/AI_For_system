# -*- coding: utf-8 -*-
"""merge_l1.py -- 合并 L1 各路判定表，套用裁决文件，产出执行计划。

用法（Windows 上跑）:
  python -I -B -X utf8 merge_l1.py <lanes 目录> <master/l1 目录> <裁决文件> <输出目录>

- lanes 目录下读 L1-home/decide.tsv、L1-aik-gui/decide.tsv、L1-unknown/decide.tsv；
  哪一路还没到就跳过并在报告里注明（本脚本可重复运行）。
- 裁决文件为 TSV，列: match, set_action, set_reason, set_target, note。
  match 是一个 id、一个相对家目录的路径，或以 * 结尾的路径前缀。
  按文件行序依次套用，后面的行覆盖前面的；空列表示不改；note 追加进 evidence。
- 覆盖核对: manifest 里 path 不含 "/" 的每一行（家目录第一层条目与 shape=1 的
  masked 行）必须恰好被一行判定覆盖；缺的、多的都列出。缺覆盖时仍输出计划，
  但报告顶部醒目标注"覆盖不完整，不可执行"。
- 同一 id 出现多行（任一路内重复或多路冲突）为硬错误: 列出全部重复，不输出计划。
- 判定行宽容解析: 6 列视为 target 缺省（仅当 action 为 keep/ask 时接受），
  多于 7 列把中间列并回 evidence；其余格式错误为硬错误，不输出计划。

输出:
  <输出目录>/l1-plan.tsv    列: id, path, kind, bytes, action, reason, evidence, target, lane
  <输出目录>/plan-report.md 汇总报告

退出码: 0=计划已输出（可能有警告）; 1=有硬错误，未输出计划; 2=用法/文件错误。
所有落盘文本 LF、无 BOM、以换行收尾；输出只含相对家目录路径与计数。
"""

import io
import os
import posixpath
import sys

LANES = ("L1-home", "L1-aik-gui", "L1-unknown")
PLAN_HEADER = ["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"]
RULING_HEADER = ["match", "set_action", "set_reason", "set_target", "note"]
VALID_ACTIONS = ("keep", "delete", "move", "ask")

# 与 l1_apply.py 的硬保护一致的警示清单（合并不拦，但报告里高危列出）
GUARD_TOPS = ("accept", "aikernel-repo-alpha11", "lt-vm", "k10-evidence",
              "aikernel-longterm", "aikkernel-longterm")
GUARD_SUB = ("aik-gui/stage/probe", "aik-gui/freeze-build/freeze", "aik-gui/evidence-20261214")


def read_tsv(path):
    """整体读入，按 "\n" 切分（路径里夹回车符也不能逐行迭代）。返回行列表，去末尾空行。"""
    with io.open(path, "r", encoding="utf-8", newline="") as fh:
        raw = fh.read()
    lines = raw.split("\n")
    while lines and lines[-1] == "":
        lines.pop()
    return lines


def read_tsv_text(path):
    with io.open(path, "r", encoding="utf-8", newline="") as fh:
        return fh.read()


class Report(object):
    def __init__(self):
        self.errors = []      # 硬错误（不输出计划）
        self.warnings = []    # 警告（输出计划）
        self.highrisk = []    # 高危（保护条目被判删/移）
        self.notes = []

    def error(self, msg):
        self.errors.append(msg)

    def warn(self, msg):
        self.warnings.append(msg)

    def high(self, msg):
        self.highrisk.append(msg)


def load_manifest(path, rep):
    """返回 (by_id, cover_ids)。by_id: id -> dict(path,kind,bytes,mtime,sha256,shape)。
    cover_ids: path 不含 "/" 的行 id 集合（第一层条目 + masked 行）。"""
    lines = read_tsv(path)
    if not lines:
        rep.error("manifest 空文件: %s" % path)
        return {}, set()
    hdr = lines[0].split("\t")
    want = ["id", "path", "kind", "bytes", "mtime", "sha256", "nlink", "shape"]
    if hdr != want:
        rep.error("manifest 表头不符: %r" % (hdr,))
    by_id = {}
    cover_ids = set()
    bad_rows = 0
    dup_ids = []
    for ln in lines[1:]:
        cols = ln.split("\t")
        if len(cols) != 8:
            bad_rows += 1
            continue
        i, p, kind, b, mtime, sha, nlink, shape = cols
        if i in by_id:
            dup_ids.append(i)
            continue
        by_id[i] = {"path": p, "kind": kind, "bytes": b, "mtime": mtime,
                    "sha256": sha, "shape": shape}
        if "/" not in p:
            cover_ids.add(i)
    if bad_rows:
        rep.error("manifest 列数 != 8 的行: %d" % bad_rows)
    if dup_ids:
        rep.error("manifest 重复 id: %s" % ", ".join(sorted(set(dup_ids))[:20]))
    return by_id, cover_ids


def load_lane_decide(lane_dir, lane, rep):
    """读一路 decide.tsv，返回 (rows, missing)。rows: list of dict；missing: 文件不存在。

    列序按表头列名映射（通用规则为 6 列 id/path/action/reason/evidence/target，
    L1-home 在中间多一列 kind；两种都吃）。宽容规则:
    - 行列数比表头少 1: 视为行尾 target 缺省（仅 keep/ask 接受）;
    - 行列数比表头多 n: 视为 evidence 内含 n 个制表符，并回 evidence;
    - 其余列数错位为硬错误。
    kind 缺列时由 manifest 补（计划输出的 kind 一律取 manifest）。"""
    path = os.path.join(lane_dir, lane, "decide.tsv")
    if not os.path.isfile(path):
        return [], True
    lines = read_tsv(path)
    rows = []
    loose = 0
    if not lines:
        rep.error("[%s] decide.tsv 空文件" % lane)
        return rows, False
    hdr = lines[0].split("\t")
    idx = {name: i for i, name in enumerate(hdr)}
    for need in ("id", "path", "action", "reason", "evidence", "target"):
        if need not in idx:
            rep.error("[%s] decide.tsv 表头缺 %r 列: %r" % (lane, need, hdr))
            return rows, False
    ev_i, tgt_i = idx["evidence"], idx["target"]
    kind_i = idx.get("kind")
    for line_no, ln in enumerate(lines[1:], start=2):
        if ln == "":
            continue
        cols = ln.split("\t")
        extra = len(cols) - len(hdr)
        if extra == -1:
            # 行尾 target 缺省
            if ln.endswith("\t"):
                rep.error("[%s] decide.tsv 第 %d 行列数=%d（少 1 列且行尾有 tab）: %r"
                          % (lane, line_no, len(cols), ln[:80]))
                continue
            loose += 1
            cols = cols + [""]
        elif extra > 0:
            # evidence 内含 tab: 多出的列并回 evidence
            cols = cols[:ev_i] + ["\t".join(cols[ev_i:ev_i + 1 + extra])] + cols[ev_i + 1 + extra:]
        elif extra < -1:
            rep.error("[%s] decide.tsv 第 %d 行列数=%d（不足）: %r" % (lane, line_no, len(cols), ln[:80]))
            continue
        if len(cols) != len(hdr):
            rep.error("[%s] decide.tsv 第 %d 行列数异常 %d: %r" % (lane, line_no, len(cols), ln[:80]))
            continue
        ident = cols[idx["id"]]
        p = cols[idx["path"]]
        kind = cols[kind_i] if kind_i is not None else ""
        action = cols[idx["action"]]
        reason = cols[idx["reason"]]
        evidence = cols[ev_i]
        target = cols[tgt_i]
        if not ident or not p or not action:
            rep.error("[%s] decide.tsv 第 %d 行关键字段为空: %r" % (lane, line_no, ln[:80]))
            continue
        if action not in VALID_ACTIONS:
            rep.error("[%s] decide.tsv 第 %d 行 action 非法 %r: id=%s" % (lane, line_no, action, ident))
            continue
        if action == "move" and not target:
            rep.error("[%s] decide.tsv 第 %d 行 move 缺 target: id=%s" % (lane, line_no, ident))
            continue
        if extra == -1 and action not in ("keep", "ask"):
            rep.error("[%s] decide.tsv 第 %d 行 target 缺省但 action=%s（仅 keep/ask 接受）: id=%s"
                      % (lane, line_no, action, ident))
            continue
        rows.append({"id": ident, "path": p, "kind": kind, "action": action,
                     "reason": reason, "evidence": evidence, "target": target,
                     "lane": lane, "line": line_no})
    if loose:
        rep.warn("[%s] decide.tsv 有 %d 行 target 缺省（按空 target 解析）" % (lane, loose))
    return rows, False


def load_rulings(path, rep):
    """读裁决文件。文件不存在视为硬错误（避免裁决悄悄没套上）。返回 list of dict。"""
    if not os.path.isfile(path):
        rep.error("裁决文件不存在: %s（裁决缺位会让计划带上未拍板的判定，拒绝输出）" % path)
        return []
    lines = read_tsv(path)
    if not lines:
        rep.error("裁决文件为空: %s" % path)
        return []
    hdr = lines[0].split("\t")
    if hdr != RULING_HEADER:
        rep.error("裁决文件表头不符: %r（应为 %r）" % (hdr, RULING_HEADER))
        return []
    rules = []
    for idx, ln in enumerate(lines[1:], start=2):
        if ln == "":
            continue
        cols = ln.split("\t")
        while len(cols) < 5:
            cols.append("")
        match, sa, sr, st, note = cols[0], cols[1], cols[2], cols[3], cols[4]
        if not match:
            rep.error("裁决文件第 %d 行 match 为空" % idx)
            continue
        if sa and sa not in VALID_ACTIONS:
            rep.error("裁决文件第 %d 行 set_action 非法 %r" % (idx, sa))
            continue
        if sa == "move" and not st:
            rep.error("裁决文件第 %d 行 set_action=move 但未给 set_target" % idx)
            continue
        if sa in ("keep", "delete", "ask") and st:
            rep.warn("裁决文件第 %d 行 set_action=%s 但给了 set_target=%r，将保留该 target 仅作记录"
                     % (idx, sa, st))
        rules.append({"match": match, "set_action": sa, "set_reason": sr,
                      "set_target": st, "note": note, "line": idx})
    return rules


def rule_matches(rule, ident, mpath):
    """match = id 精确 / 相对路径精确 / 以 * 结尾的前缀（按 manifest path 判）。"""
    m = rule["match"]
    if m == ident:
        return True
    if m.endswith("*"):
        prefix = m[:-1]
        if prefix == "":
            return False  # 裸 "*" 拒绝（会命中一切，过于危险）
        return mpath.startswith(prefix)
    return m == mpath


def guard_hits(rel):
    """返回该相对路径命中的保护描述（供高危清单）；无则 None。"""
    rel_n = posixpath.normpath(rel)
    first = rel_n.split("/")[0]
    base = rel_n.split("/")[-1]
    hits = []
    if first in GUARD_TOPS:
        hits.append("顶层属于硬保护集: %s" % first)
    if first.startswith("."):
        hits.append("顶层为隐藏目录: %s" % first)
    for sub in GUARD_SUB:
        if rel_n == sub or rel_n.startswith(sub + "/"):
            hits.append("位于保护子路径内: %s" % sub)
    low = base.lower()
    if "pubkey" in low or "pub.key" in low or "zhipu.key" in low or ".pem" in low or base.startswith("id_"):
        hits.append("文件名疑似凭据: %s" % base)
    return "; ".join(hits) if hits else None


def top_bytes_map(by_id):
    """一次遍历 manifest，按第一段聚合 bytes 合计（含第一段自身行），masked 行不计入。
    返回 dict: 第一段 -> bytes 合计。"""
    out = {}
    for row in by_id.values():
        if row["shape"] == "1":
            continue
        p = row["path"]
        first = p.split("/")[0]
        b = row["bytes"]
        if b.isdigit():
            out[first] = out.get(first, 0) + int(b)
    return out


def main(argv):
    if len(argv) != 5:
        sys.stderr.write("用法: python -I -B -X utf8 merge_l1.py <lanes 目录> <master/l1 目录> <裁决文件> <输出目录>\n")
        return 2
    lanes_dir, master_dir, rulings_path, out_dir = argv[1], argv[2], argv[3], argv[4]
    manifest_path = os.path.join(master_dir, "manifest.tsv")
    rep = Report()

    by_id, cover_ids = load_manifest(manifest_path, rep)
    if rep.errors:
        sys.stdout.write("manifest 读取失败，停止:\n")
        for e in rep.errors:
            sys.stdout.write("  ERROR: %s\n" % e)
        return 1

    # ---- 读各路判定 ----
    merged = {}          # id -> row（保留最早出现路，重复报错）
    dup_map = {}         # id -> [row, ...]（跨路与路内重复的并排明细）
    missing_lanes = []
    lane_rows = {}
    for lane in LANES:
        rows, missing = load_lane_decide(lanes_dir, lane, rep)
        if missing:
            missing_lanes.append(lane)
            continue
        lane_rows[lane] = rows
        for r in rows:
            dup_map.setdefault(r["id"], []).append(r)
    dup_ids = sorted((i for i, v in dup_map.items() if len(v) > 1),
                     key=lambda x: int(x) if x.isdigit() else 0)
    if dup_ids:
        rep.error("同一 id 出现多行（共 %d 个，全部列出，不输出计划）:" % len(dup_ids))
        for i in dup_ids:
            rep.error("  id=%s 出现于 %s" % (i, " / ".join("%s:L%d" % (r["lane"], r["line"])
                                                          for r in dup_map[i])))
    # id 与 path 一致性
    for lane, rows in lane_rows.items():
        for r in rows:
            mrow = by_id.get(r["id"])
            if mrow is None:
                rep.error("[%s] 判定 id 不在 manifest: id=%s path=%r" % (lane, r["id"], r["path"]))
                continue
            if mrow["path"] != r["path"]:
                rep.error("[%s] 判定 path 与 manifest 不一致: id=%s 判定=%r manifest=%r"
                          % (lane, r["id"], r["path"], mrow["path"]))
                continue
            merged[r["id"]] = r

    # ---- 套用裁决（按行序，后行覆盖先行） ----
    ruling_log = []
    for rule in load_rulings(rulings_path, rep):
        hits = []
        for ident, row in merged.items():
            mpath = by_id[ident]["path"]
            if rule_matches(rule, ident, mpath):
                hits.append(ident)
                old = dict(row)
                if rule["set_action"]:
                    row["action"] = rule["set_action"]
                if rule["set_reason"]:
                    row["reason"] = rule["set_reason"]
                if rule["set_target"]:
                    row["target"] = rule["set_target"]
                if rule["note"]:
                    suffix = "；裁决%d: %s" % (rule["line"], rule["note"])
                    row["evidence"] = (row["evidence"] + suffix) if row["evidence"] else suffix
                ruling_log.append((rule["line"], ident, old, dict(row)))
        if not hits:
            rep.warn("裁决文件第 %d 行 match=%r 未命中任何判定行（检查 id/路径/前缀拼写）" % (rule["line"], rule["match"]))
        else:
            rep.notes.append("裁决第 %d 行 match=%r 命中 %d 条: %s"
                             % (rule["line"], rule["match"], len(hits), ", ".join(sorted(hits, key=lambda x: int(x))[:12])
                                + (" …" if len(hits) > 12 else "")))
        # move 裁决必须有 target
        for ident in hits:
            row = merged[ident]
            if row["action"] == "move" and not row["target"]:
                rep.error("裁决后 id=%s action=move 但 target 为空（裁决文件第 %d 行）"
                          % (ident, rule["line"]))

    # ---- 覆盖核对 ----
    covered = set(merged.keys()) & cover_ids
    missing_cover = sorted(cover_ids - set(merged.keys()), key=lambda x: int(x) if x.isdigit() else 0)
    # "多": 判定行中 path 不含 "/" 却不属于覆盖集合（即与 manifest 口径错位）
    extra = []
    for ident, row in merged.items():
        if "/" not in row["path"] and ident not in cover_ids:
            extra.append(ident)
    deep_rows = [r for ident, r in merged.items() if "/" in r["path"]]
    if missing_cover:
        rep.warn("覆盖缺失: 第一层条目+masked 共 %d 条，被覆盖 %d 条，缺 %d 条（两路未到齐也会导致；缺的条目不会进计划，不会被处置）"
                 % (len(cover_ids), len(covered), len(missing_cover)))
        for i in missing_cover:
            mrow = by_id[i]
            rep.warn("  缺: id=%s path=%r kind=%s bytes=%s" % (i, mrow["path"], mrow["kind"], mrow["bytes"]))
    if extra:
        rep.warn("覆盖多余（判定行 path 不含 / 但不在覆盖集合）: %d 条: %s" % (len(extra), ", ".join(extra[:30])))

    # ---- 高危核对：保护条目被判 delete/move ----
    for ident, row in sorted(merged.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0):
        if row["action"] not in ("delete", "move"):
            continue
        mpath = by_id[ident]["path"]
        hit = guard_hits(mpath)
        if hit:
            rep.high("id=%s path=%r action=%s lane=%s — %s（执行器会硬拒 REFUSED，合并侧仅警示）"
                     % (ident, mpath, row["action"], row["lane"], hit))
        tgt = row["target"]
        if row["action"] == "move" and tgt:
            hit2 = guard_hits(tgt)
            if hit2:
                rep.high("id=%s move 目标 %r 落在保护范围 — %s（执行器会硬拒 REFUSED）" % (ident, tgt, hit2))

    # ---- 输出 ----
    if not os.path.isdir(out_dir):
        os.makedirs(out_dir)
    plan_path = os.path.join(out_dir, "l1-plan.tsv")
    report_path = os.path.join(out_dir, "plan-report.md")

    has_errors = bool(rep.errors)
    tb = top_bytes_map(by_id)  # 第一段 -> bytes 合计（masked 不计）
    if not has_errors:
        # 计划行排序: 真实路径按第一层条目分组（子树 bytes 降序），组内第一层行在前、
        # 深层行按自身 bytes 降序跟随；masked 行按自身 bytes 降序殿后
        def sort_key(item):
            ident, row = item
            mpath = by_id[ident]["path"]
            masked = by_id[ident]["shape"] == "1"
            if masked:
                return (1, 0, 0, 0, -(int(by_id[ident]["bytes"]) if by_id[ident]["bytes"].isdigit() else 0),
                        int(ident) if ident.isdigit() else 0)
            top = mpath.split("/")[0]
            self_bytes = int(by_id[ident]["bytes"]) if by_id[ident]["bytes"].isdigit() else 0
            return (0, 0, -tb.get(top, 0), 0 if mpath == top else 1, -self_bytes,
                    int(ident) if ident.isdigit() else 0)
        items = sorted(merged.items(), key=sort_key)
        with io.open(plan_path, "w", encoding="utf-8", newline="") as fh:
            fh.write("\t".join(PLAN_HEADER) + "\n")
            for ident, row in items:
                mrow = by_id[ident]
                fh.write("\t".join([ident, mrow["path"], mrow["kind"], mrow["bytes"],
                                    row["action"], row["reason"], row["evidence"],
                                    row["target"], row["lane"]]) + "\n")

    # ---- 报告 ----
    # 各 action 汇总（按第一层条目归组；masked 行单独统计，不与第一层混计）
    def self_bytes(ident):
        b = by_id[ident]["bytes"]
        return int(b) if b.isdigit() else 0

    # top 名 = 判定行 path 的第一段（真第一层条目 path == top 名）
    top_rows = {}   # top 名 -> 第一层判定行（path == top）或 None
    top_seen = set()
    for ident, row in merged.items():
        mrow = by_id[ident]
        if mrow["shape"] == "1":
            continue  # masked 单独统计
        mpath = mrow["path"]
        top = mpath.split("/")[0]
        top_seen.add(top)
        if mpath == top and top not in top_rows:
            top_rows[top] = row
    act_count = {}
    act_bytes = {}
    for t in sorted(top_seen):
        row = top_rows.get(t)
        act = row["action"] if row else "keep"
        act_count[act] = act_count.get(act, 0) + 1
        act_bytes[act] = act_bytes.get(act, 0) + tb.get(t, 0)
    masked_ids = [ident for ident in merged if by_id[ident]["shape"] == "1"]
    masked_bytes = 0
    masked_act = {}
    for ident in masked_ids:
        masked_bytes += self_bytes(ident)
        act = merged[ident]["action"]
        masked_act[act] = masked_act.get(act, 0) + 1

    lines_out = []
    lines_out.append("# L1 清理计划报告（merge_l1.py 生成）")
    lines_out.append("")
    if has_errors:
        lines_out.append("**结论: 存在硬错误 %d 条，未输出 l1-plan.tsv。修好后重跑。**" % len(rep.errors))
    elif missing_cover:
        lines_out.append("**结论: 覆盖不完整（缺 %d 条），l1-plan.tsv 已输出但不可执行。等两路判定表到齐后重跑合并。**"
                         % len(missing_cover))
    else:
        lines_out.append("**结论: 覆盖完整、无硬错误，l1-plan.tsv 已输出（%d 条判定行，含深层行）。**" % len(merged))
    lines_out.append("")
    lines_out.append("- manifest 行数: %d（id 唯一）；覆盖集合（path 不含 /）: %d 条，其中 masked(shape=1) %d 条"
                     % (len(by_id), len(cover_ids),
                        sum(1 for r in by_id.values() if r["shape"] == "1")))
    n_d1_rows = sum(1 for i, r in merged.items()
                    if "/" not in by_id[i]["path"] and by_id[i]["shape"] != "1")
    lines_out.append("- 判定行: %d 条（第一层非 masked %d + deep %d + masked %d）；lane 未到: %s"
                     % (len(merged), n_d1_rows, len(deep_rows), len(masked_ids),
                        ", ".join(missing_lanes) if missing_lanes else "无"))
    lines_out.append("")
    lines_out.append("## 各 action 条目数与字节数（按第一层条目汇总，字节数为 manifest 子树合计）")
    lines_out.append("")
    if dup_ids:
        lines_out.append("（注意: 存在未消解的重复 id %d 个，本表数字是按最后一路判定行的预览；消重后重跑，以重跑为准）"
                         % len(dup_ids))
        lines_out.append("")
    lines_out.append("| action | 第一层条目数 | 字节数 |")
    lines_out.append("|---|---|---|")
    for act in ("keep", "delete", "move", "ask"):
        lines_out.append("| %s | %d | %d |" % (act, act_count.get(act, 0), act_bytes.get(act, 0)))
    if masked_ids:
        lines_out.append("")
        lines_out.append("masked(shape=1) 判定行 %d 条（%s），自身 bytes 合计 %d（无法定位子树，单独列出；"
                         "这些条目按 id 处置，执行器以构建机无遮罩 manifest 的真实路径为准）"
                         % (len(masked_ids),
                            ", ".join("%s=%d" % (a, n) for a, n in sorted(masked_act.items())),
                            masked_bytes))
    lines_out.append("")
    # ask 清单
    lines_out.append("## ask 清单（留用户拍板，执行器不动）")
    lines_out.append("")
    asks = [(i, r) for i, r in sorted(merged.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0)
            if r["action"] == "ask"]
    if not asks:
        lines_out.append("（无）")
    for i, r in asks:
        mrow = by_id[i]
        lines_out.append("- id=%s %s kind=%s bytes=%s — reason=%s evidence=%s"
                         % (i, mrow["path"], mrow["kind"], mrow["bytes"], r["reason"], r["evidence"][:120]))
    lines_out.append("")
    # move 清单
    lines_out.append("## move 清单")
    lines_out.append("")
    moves = [(i, r) for i, r in sorted(merged.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0)
             if r["action"] == "move"]
    if not moves:
        lines_out.append("（无）")
    for i, r in moves:
        mrow = by_id[i]
        lines_out.append("- id=%s %s → %s（bytes=%s，lane=%s）" % (i, mrow["path"], r["target"], mrow["bytes"], r["lane"]))
    lines_out.append("")
    # 需要执行前实测的项
    lines_out.append("## 需要执行前在构建机上实测的项（l1_apply.py 会自动做；人工不必重做）")
    lines_out.append("")
    lines_out.append("1. 门禁/台架/构建进程检查: pgrep -f 'acc4_gate|edition_acceptance|run_iso_s1_s7|collect.sh|qemu-system' 必须为空。")
    lines_out.append("2. 占用检查: /proc/*/cwd、/proc/*/fd/*、findmnt 挂载点不得落在任何待删/待移路径内。")
    lines_out.append("3. CHANGED 核对: 目录按清单文件数、文件按字节数核对，不一致跳过。")
    lines_out.append("4. git 工作树整删保护: git status --porcelain 必须为空，HEAD 须为 gui-refresh-accept 祖先或被 refs/keep/* 指着。")
    lines_out.append("5. build-a.pid / build-b.pid: 读出的 pid 须已不存在，否则跳过。")
    lines_out.append("6. ENG-13 落档: 删除前 items.tsv / ls 存档 / 大文件现算 sha256 落 k10-evidence/eng13-inventory-20261214-cleanup/。")
    lines_out.append("")
    pending_probe = [(i, r) for i, r in sorted(merged.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0)
                     if "补查" in r["evidence"]]
    if pending_probe:
        lines_out.append("### 判定 evidence 中带「补查」字样的行（判定时无法在 Windows 侧定案，执行侧按判定行动，如需改判走裁决文件）")
        lines_out.append("")
        for i, r in pending_probe:
            lines_out.append("- id=%s %s action=%s — %s" % (i, by_id[i]["path"], r["action"], r["evidence"][:150]))
        lines_out.append("")
    # 裁决
    lines_out.append("## 裁决套用记录（按行序套用，后行覆盖前行）")
    lines_out.append("")
    if ruling_log:
        for line_no, ident, old, new in ruling_log:
            chg = []
            for k in ("action", "reason", "target"):
                if old[k] != new[k]:
                    chg.append("%s: %r→%r" % (k, old[k], new[k]))
            lines_out.append("- 裁决第 %d 行 → id=%s: %s" % (line_no, ident, "; ".join(chg) if chg else "仅补 note"))
    else:
        lines_out.append("（本轮裁决文件无命中行）")
    lines_out.append("")
    # 高危
    lines_out.append("## 高危警示（保护条目被判 delete/move；执行器会硬拒，但请确认裁决本意）")
    lines_out.append("")
    if rep.highrisk:
        for h in rep.highrisk:
            lines_out.append("- %s" % h)
    else:
        lines_out.append("（无）")
    lines_out.append("")
    # 错误与警告
    lines_out.append("## 错误（%d 条，存在则不输出计划）" % len(rep.errors))
    lines_out.append("")
    if rep.errors:
        for e in rep.errors:
            lines_out.append("- ERROR: %s" % e)
    else:
        lines_out.append("（无）")
    lines_out.append("")
    # 重复并排明细（帮助裁决: 一致冗余还是真冲突）
    if dup_ids:
        n_agree = 0
        diff_list = []
        for i in dup_ids:
            sides = dup_map[i]
            if len(set((r["action"], r["target"]) for r in sides)) == 1:
                n_agree += 1
            else:
                diff_list.append(i)
        lines_out.append("## 重复并排明细（共 %d 个 id；其中 %d 个各路 action/target 一致（冗余确认，无冲突），%d 个存在 action/target 差异）"
                         % (len(dup_ids), n_agree, len(diff_list)))
        lines_out.append("")
        lines_out.append("修法提示: 各路对同一条目只许一行。冗余确认的行由各路负责人删去自己路里的副本"
                         "（或由主会话裁决保留哪一路的措辞），修好后重跑合并。")
        lines_out.append("")
        for i in dup_ids:
            mrow = by_id.get(i)
            lines_out.append("- id=%s path=%s" % (i, mrow["path"] if mrow else "?"))
            for r in dup_map[i]:
                lines_out.append("  - %s:L%d action=%s reason=%s target=%r evidence=%.60r"
                                 % (r["lane"], r["line"], r["action"], r["reason"], r["target"], r["evidence"]))
        lines_out.append("")
    lines_out.append("## 警告与说明")
    lines_out.append("")
    for w in rep.warnings:
        lines_out.append("- WARN: %s" % w)
    for n in rep.notes:
        lines_out.append("- NOTE: %s" % n)
    if missing_lanes:
        lines_out.append("- 注: %s 未到（目录里无 decide.tsv），本脚本可重复运行，到齐后重跑即可。"
                         % "、".join(missing_lanes))
    lines_out.append("")

    with io.open(report_path, "w", encoding="utf-8", newline="") as fh:
        fh.write("\n".join(lines_out).rstrip("\n") + "\n")

    sys.stdout.write("merge_l1.py 完成\n")
    sys.stdout.write("  硬错误: %d（%s）\n" % (len(rep.errors), "不输出计划" if rep.errors else "无"))
    sys.stdout.write("  警告: %d\n" % len(rep.warnings))
    sys.stdout.write("  高危: %d\n" % len(rep.highrisk))
    sys.stdout.write("  覆盖: %d/%d（缺 %d）\n" % (len(covered), len(cover_ids), len(missing_cover)))
    sys.stdout.write("  判定行并入计划: %d；lane 未到: %s\n" % (len(merged), ", ".join(missing_lanes) if missing_lanes else "无"))
    sys.stdout.write("  输出: %s\n" % (plan_path if not rep.errors else "（无计划，仅报告）"))
    sys.stdout.write("  报告: %s\n" % report_path)
    return 1 if rep.errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
