# -*- coding: utf-8 -*-
"""selftest.py -- merge_l1.py 与 l1_apply.py 的自测（Windows 上跑）。

在系统临时目录造假树与假数据（不碰救援根里的任何真实文件），测完删除临时目录。
覆盖: 硬保护 REFUSED、占用检查（junction + 注入）、CHANGED 跳过与嵌套传播、
dry-run 不写任何东西、apply 只动该动的、git 工作树四态、pid 文件两态、
裁决三种 match 与未命中警告、重复 id 拒出计划、缺覆盖警告、6 列宽容解析、
manifest 含回车路径行的读入、输出文件 LF/无 BOM/换行收尾。

注意: Windows 的 NT 层拒绝创建含回车等控制字符的文件名，故"带控制字符的文件"
在本机只能测到清单读入与处置不崩（该文件不存在 → CHANGED 跳过）；
物理删除控制字符路径的能力在构建机（Linux）上以 dry-run 验证。

运行: python -I -B -X utf8 selftest.py
结尾打印 SUMMARY: pass=N fail=M，全绿退出码 0。
"""

import contextlib
import io
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import l1_apply  # noqa: E402

TOOL = sys.executable
PASS = []
FAIL = []
NOTE = []

_OUTPUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "selftest-output.txt")
_out_fh = None


def _mask(s):
    """打印掩码: 家目录前缀替换为 ~，输出不落家目录绝对路径（只影响打印，不改测试逻辑）。
    repr() 文本里反斜杠被转义成 \\\\，故原样与转义两种形态都替换。"""
    home = os.path.expanduser("~")
    out = str(s).replace(home, "~")
    esc = home.replace("\\", "\\\\")
    if esc != home:
        out = out.replace(esc, "~")
    return out


class _Tee(object):
    """stdout 代理: 同步写终端与 LF 落盘的输出文件（保证交付物 LF 无 CRLF）。"""

    def __init__(self, fh, disk):
        self.fh = fh
        self.disk = disk

    def write(self, s):
        self.fh.write(s)
        self.disk.write(s)

    def flush(self):
        self.fh.flush()
        self.disk.flush()


def check(name, cond, detail=""):
    if cond:
        PASS.append(name)
        print("PASS  %s%s" % (name, ("  [%s]" % detail) if detail else ""))
    else:
        FAIL.append(name)
        print("FAIL  %s%s" % (name, ("  [%s]" % detail) if detail else ""))


def note(msg):
    NOTE.append(msg)
    print("NOTE  %s" % msg)


def run_py(script, args, env_extra=None, timeout=300):
    """python -I -B -X utf8 <script> <args>，返回 (rc, stdout)。"""
    env = dict(os.environ)
    env.pop("PYTHONPATH", None)
    if env_extra:
        env.update(env_extra)
    proc = subprocess.run([TOOL, "-I", "-B", "-X", "utf8", script] + args,
                          capture_output=True, encoding="utf-8", errors="replace",
                          env=env, timeout=timeout)
    return proc.returncode, proc.stdout + proc.stderr


def read_bytes(path):
    with io.open(path, "rb") as fh:
        return fh.read()


def is_lf_nobom_nl(path):
    b = read_bytes(path)
    return (not b.startswith(b"\xef\xbb\xbf")) and b"\r\n" not in b and b.endswith(b"\n")


def snap(root):
    """目录快照: (相对路径集合, 文件内容哈希摘要, mtime 集合)。"""
    out = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d != ".git"]
        rel_d = os.path.relpath(dirpath, root)
        out.append(("d", rel_d))
        for f in filenames:
            fp = os.path.join(dirpath, f)
            rel_f = os.path.relpath(fp, root)
            st = os.lstat(fp)
            out.append(("f", rel_f, st.st_size, st.st_mtime_ns))
    return tuple(sorted(repr(x) for x in out))


def wf(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with io.open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(content)


def mk_file(path, size):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with io.open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write("x" * size)


# ---------------------------------------------------------------- fixtures

HOME_IDS_TOP = [
    (1, "d-del", "d", "0"),
    (2, "f-del.txt", "f", "35"),
    (3, "f-moved.txt", "f", "40"),
    (4, "d-moved", "d", "0"),
    (5, "dst-dir", "d", "0"),
    (6, "keep-top", "d", "0"),
    (7, "ask-file.txt", "f", "7"),
    (8, "accept", "d", "0"),
    (9, ".hidden", "d", "0"),
    (10, "cred.pubkey", "f", "3"),
    (11, "id_thing.txt", "f", "3"),
    (12, "aik-gui", "d", "0"),
    (13, "f-changed.txt", "f", "100"),
    (14, "d-changed", "d", "0"),
    (15, "d-nested-del", "d", "0"),
    (16, "mv-conflict.txt", "f", "40"),
    (17, "mv-into-del.txt", "f", "9"),
    (22, "build-a.pid", "f", "7"),
    (23, "build-b.pid", "f", "10"),
    (24, "bad\rname.txt", "f", "12"),
    (25, "dst-dir2", "d", "0"),
    (90, "keep-masked-real.txt", "f", "15"),
    (91, "masked-real.txt", "f", "15"),
]
HOME_IDS_DEEP = [
    (101, "d-del/a.txt", "f", "10"),
    (102, "d-del/b.txt", "f", "20"),
    (103, "d-moved/inner.txt", "f", "50"),
    (104, "dst-dir/keepfile.txt", "f", "60"),
    (105, "keep-top/a.txt", "f", "1"),
    (106, "d-nested-del/inner.txt", "f", "5"),
    (108, "d-nested-del/x1.txt", "f", "11"),
    (109, "d-nested-del/x2.txt", "f", "22"),
    (110, "d-changed/a.txt", "f", "1"),
    (111, "d-changed/b.txt", "f", "1"),
    (112, "accept/x.txt", "f", "1"),
    (113, ".hidden/x.txt", "f", "1"),
    (114, "aik-gui/stage/probe/x", "f", "1"),
    (115, "dst-dir2/occupied.txt", "f", "5"),
]


def write_manifest(path, ids, mask_ids=()):
    """ids: (id, relpath, kind, bytes) 或原样元组(带 shape)。mask_ids: 要遮罩的 id 集。"""
    rows = ["\t".join(["id", "path", "kind", "bytes", "mtime", "sha256", "nlink", "shape"])]
    for it in ids:
        if len(it) == 4:
            ident, rel, kind, b = it
            shape = "1" if ident in mask_ids else "0"
            rel_out = "<masked>" if ident in mask_ids else rel
        else:
            ident, rel, kind, b, shape = it
            rel_out = rel
        rows.append("\t".join([str(ident), rel_out, kind, b, "2026-12-01", "-", "1", shape]))
    wf(path, "\n".join(rows) + "\n")


def build_home(home, cr_ok):
    mk_file(os.path.join(home, "d-del", "a.txt"), 10)
    mk_file(os.path.join(home, "d-del", "b.txt"), 20)
    mk_file(os.path.join(home, "f-del.txt"), 35)
    mk_file(os.path.join(home, "f-moved.txt"), 40)
    mk_file(os.path.join(home, "d-moved", "inner.txt"), 50)
    mk_file(os.path.join(home, "dst-dir", "keepfile.txt"), 60)
    mk_file(os.path.join(home, "dst-dir2", "occupied.txt"), 5)
    mk_file(os.path.join(home, "keep-top", "a.txt"), 1)
    mk_file(os.path.join(home, "ask-file.txt"), 7)
    mk_file(os.path.join(home, "accept", "x.txt"), 1)
    mk_file(os.path.join(home, ".hidden", "x.txt"), 1)
    mk_file(os.path.join(home, "cred.pubkey"), 3)
    mk_file(os.path.join(home, "id_thing.txt"), 3)
    mk_file(os.path.join(home, "aik-gui", "stage", "probe", "x"), 1)
    mk_file(os.path.join(home, "f-changed.txt"), 105)          # 清单 100 → CHANGED
    mk_file(os.path.join(home, "d-changed", "a.txt"), 1)
    mk_file(os.path.join(home, "d-changed", "b.txt"), 1)
    mk_file(os.path.join(home, "d-changed", "c.txt"), 1)       # 清单 2 → CHANGED
    mk_file(os.path.join(home, "d-nested-del", "x1.txt"), 11)
    mk_file(os.path.join(home, "d-nested-del", "x2.txt"), 22)
    mk_file(os.path.join(home, "d-nested-del", "inner.txt"), 9)  # 清单 5 → CHANGED
    mk_file(os.path.join(home, "mv-conflict.txt"), 40)
    mk_file(os.path.join(home, "mv-into-del.txt"), 9)
    wf(os.path.join(home, "build-a.pid"), "999999\n")
    wf(os.path.join(home, "build-b.pid"), "not-a-pid\n")
    mk_file(os.path.join(home, "keep-masked-real.txt"), 15)
    mk_file(os.path.join(home, "masked-real.txt"), 15)
    if cr_ok:
        try:
            with io.open(os.path.join(home, "bad\rname.txt"), "w", encoding="utf-8") as fh:
                fh.write("x" * 12)
        except Exception:
            return False
        return True
    return False


def write_home_decide(path):
    """L1-home: 覆盖除 12(aik-gui) 外的全部第一层/masked + 全部深层行。"""
    d1_actions = {1: "delete", 2: "delete", 3: "move", 4: "move", 5: "keep", 6: "keep",
                  7: "ask", 8: "delete", 9: "delete", 10: "delete", 11: "delete",
                  13: "delete", 14: "delete", 15: "delete", 16: "move",
                  17: "move", 22: "delete", 23: "delete", 24: "delete", 25: "keep",
                  90: "keep", 91: "delete"}
    deep_actions = {101: "delete", 102: "delete", 103: "move", 104: "keep", 105: "keep",
                    106: "delete", 108: "delete", 109: "delete", 110: "delete",
                    111: "delete", 112: "keep", 113: "keep", 114: "delete", 115: "keep"}
    move_targets = {3: "dst-dir/f-moved.txt", 4: "dst-dir/d-moved",
                    16: "dst-dir2/occupied.txt", 17: "d-del/inside.txt",
                    103: "dst-dir/d-moved/inner.txt"}
    rows = ["\t".join(["id", "path", "kind", "action", "reason", "evidence", "target"])]
    by_id = {i: (p, k, b) for i, p, k, b in HOME_IDS_TOP + HOME_IDS_DEEP}
    for ident, (rel, kind, b) in sorted(by_id.items()):
        if ident == 12:
            continue
        if ident in (90, 91):
            rel = "<masked>"
        if ident in d1_actions:
            act = d1_actions[ident]
        elif ident in deep_actions:
            act = deep_actions[ident]
        else:
            continue
        tgt = move_targets.get(ident, "") if act == "move" else ""
        reason = {"delete": "spent", "move": "misplaced", "keep": "record", "ask": "user-asset"}[act]
        rows.append("\t".join([str(ident), rel, kind, act, reason, "自测证据", tgt]))
    wf(path, "\n".join(rows) + "\n")


def write_aikgui_decide(path):
    rows = ["\t".join(["id", "path", "kind", "action", "reason", "evidence", "target"]),
            "\t".join(["12", "aik-gui", "d", "keep", "fixed-path", "本轮工作区", ""])]
    wf(path, "\n".join(rows) + "\n")


def write_rulings(path):
    rows = ["\t".join(["match", "set_action", "set_reason", "set_target", "note"]),
            "\t".join(["2", "ask", "user-asset", "", "自测裁决: id 精确改 ask"]),
            "\t".join(["f-changed.txt", "", "", "", "自测裁决: 路径精确补 note"]),
            "\t".join(["d-moved*", "", "", "", "自测裁决: 前缀补 note"]),
            "\t".join(["zzz-not-exist", "", "", "", "自测裁决: 未命中应警告"])]
    wf(path, "\n".join(rows) + "\n")


# ---------------------------------------------------------------- 场景

def sc_merge_dup(root):
    root2 = os.path.join(root, "dup")
    os.makedirs(os.path.join(root2, "lanes", "L1-home"))
    os.makedirs(os.path.join(root2, "lanes", "L1-unknown"))
    master = os.path.join(root2, "master")
    write_manifest(os.path.join(master, "manifest.tsv"), HOME_IDS_TOP + HOME_IDS_DEEP, {90, 91})
    write_home_decide(os.path.join(root2, "lanes", "L1-home", "decide.tsv"))
    wf(os.path.join(root2, "lanes", "L1-unknown", "decide.tsv"),
       "\t".join(["id", "path", "kind", "action", "reason", "evidence", "target"])
       + "\n2\tf-del.txt\tf\tkeep\trecord\t重复路判定\t\n")
    wf(os.path.join(root2, "rulings.tsv"),
       "match\tset_action\tset_reason\tset_target\tnote\n")
    out = os.path.join(root2, "out")
    merge = os.path.join(HERE, "merge_l1.py")
    rc, outtext = run_py(merge, [os.path.join(root2, "lanes"), master,
                                 os.path.join(root2, "rulings.tsv"), out])
    check("M2 重复 id → exit=1", rc == 1, "rc=%d" % rc)
    check("M2 不输出 l1-plan.tsv", not os.path.isfile(os.path.join(out, "l1-plan.tsv")))
    rep = read_bytes(os.path.join(out, "plan-report.md")).decode("utf-8")
    check("M2 报告列出重复 id=2", "id=2 出现于" in rep)
    return root2


def sc_merge_missing_cover(root):
    root2 = os.path.join(root, "miss")
    lanes = os.path.join(root2, "lanes")
    os.makedirs(os.path.join(lanes, "L1-home"))
    master = os.path.join(root2, "master")
    write_manifest(os.path.join(master, "manifest.tsv"), HOME_IDS_TOP + HOME_IDS_DEEP, {90, 91})
    write_home_decide(os.path.join(lanes, "L1-home", "decide.tsv"))
    # 删掉 id=7 的判定行 → 缺 1 条
    dp = os.path.join(lanes, "L1-home", "decide.tsv")
    dec = read_bytes(dp).decode("utf-8").split("\n")
    dec = [x for x in dec if not x.startswith("7\t")]
    wf(dp, "\n".join(dec) + "\n")
    wf(os.path.join(master, "rulings.tsv"), "match\tset_action\tset_reason\tset_target\tnote\n")
    out = os.path.join(root2, "out")
    merge = os.path.join(HERE, "merge_l1.py")
    rc, _ = run_py(merge, [lanes, master, os.path.join(master, "rulings.tsv"), out])
    check("M3 缺覆盖仍 exit=0", rc == 0, "rc=%d" % rc)
    check("M3 plan 仍输出", os.path.isfile(os.path.join(out, "l1-plan.tsv")))
    rep = read_bytes(os.path.join(out, "plan-report.md")).decode("utf-8")
    check("M3 报告标注覆盖不完整不可执行", "覆盖不完整" in rep and "不可执行" in rep)
    check("M3 报告列出缺的 id=7", "id=7" in rep)


def sc_merge_sixcol(root):
    """6 列 keep 行宽容解析; 6 列 delete 行硬错误。"""
    root2 = os.path.join(root, "sixcol")
    lanes = os.path.join(root2, "lanes")
    os.makedirs(os.path.join(lanes, "L1-home"))
    master = os.path.join(root2, "master")
    write_manifest(os.path.join(master, "manifest.tsv"),
                   HOME_IDS_TOP + HOME_IDS_DEEP
                   + [(116, "dst-dir/newkeep.txt", "f", "1"),
                      (117, "dst-dir/d6.txt", "f", "1")], {90, 91})
    dp = os.path.join(lanes, "L1-home", "decide.tsv")
    write_home_decide(dp)
    dec = read_bytes(dp).decode("utf-8").rstrip("\n")
    dec += "\n" + "\t".join(["116", "dst-dir/newkeep.txt", "f", "keep", "record", "6列宽容行"]) + "\n"
    wf(dp, dec + "\n")
    wf(os.path.join(master, "rulings.tsv"), "match\tset_action\tset_reason\tset_target\tnote\n")
    out = os.path.join(root2, "out")
    merge = os.path.join(HERE, "merge_l1.py")
    rc, _ = run_py(merge, [lanes, master, os.path.join(master, "rulings.tsv"), out])
    check("M5a 6 列 keep 行宽容解析", rc == 0, "rc=%d" % rc)
    plan = read_bytes(os.path.join(out, "l1-plan.tsv")).decode("utf-8")
    check("M5a 6 列行并入计划 target 空",
          "116\tdst-dir/newkeep.txt\tf\t1\tkeep\trecord\t6列宽容行\t\tL1-home" in plan)
    # 6 列 delete 行 → 硬错误
    dec2 = read_bytes(dp).decode("utf-8").rstrip("\n")
    dec2 += "\n" + "\t".join(["117", "dst-dir/d6.txt", "f", "delete", "spent", "6列delete"]) + "\n"
    wf(dp, dec2 + "\n")
    out2 = os.path.join(root2, "out2")
    rc, _ = run_py(merge, [lanes, master, os.path.join(master, "rulings.tsv"), out2])
    check("M5b 6 列 delete 行为硬错误 exit=1", rc == 1, "rc=%d" % rc)
    check("M5b 不输出计划", not os.path.isfile(os.path.join(out2, "l1-plan.tsv")))


def sc_dry_run(root, master, home, plan_path, full_manifest):
    before = snap(home)
    apply = os.path.join(HERE, "l1_apply.py")
    rc, outtext = run_py(apply, [full_manifest, plan_path,
                                 "dry-run", home],
                         env_extra={"L1_ALLOW_MISSING_TOOLS": "1"})
    check("A1 dry-run exit=1（有 refused/changed 预演）", rc == 1, "rc=%d" % rc)
    check("A1 dry-run 树快照不变", snap(home) == before)
    check("A1 dry-run 不写 k10-evidence", not os.path.exists(os.path.join(home, "k10-evidence")))
    check("A1 dry-run 输出含 dry-run 标记", "dry-run" in outtext)
    return rc, outtext


def sc_apply_main(root, master, home, plan_path, fx, full_manifest):
    apply = os.path.join(HERE, "l1_apply.py")
    rc, outtext = run_py(apply, [full_manifest, plan_path,
                                 "apply", home],
                         env_extra={"L1_ALLOW_MISSING_TOOLS": "1"})
    check("A2 apply exit=1（有 refused/changed）", rc == 1, "rc=%d" % rc)
    eng = os.path.join(home, "k10-evidence", "eng13-inventory-20261214-cleanup")
    executed = os.path.join(eng, "executed.tsv")
    check("A2 executed.tsv 已写", os.path.isfile(executed))
    check("A2 落盘文件 LF/无BOM", is_lf_nobom_nl(executed))
    res = {}
    for ln in read_bytes(executed).decode("utf-8").split("\n")[1:]:
        if not ln or ln.startswith("#"):
            continue
        cols = ln.split("\t")
        res[cols[0]] = (cols[2], cols[3], cols[4])
    # 正常执行
    check("A2 d-del 目录删除", not os.path.exists(os.path.join(home, "d-del")))
    check("A2 d-del result=ok", res["1"][1] == "ok", str(res.get("1")))
    check("A2 f-moved 移到 dst-dir", os.path.isfile(os.path.join(home, "dst-dir", "f-moved.txt")))
    check("A2 d-moved 移到 dst-dir", os.path.isdir(os.path.join(home, "dst-dir", "d-moved")))
    check("A2 d-moved 内文件随迁 50B",
          os.path.getsize(os.path.join(home, "dst-dir", "d-moved", "inner.txt")) == 50)
    check("A2 move id=3 result=ok", res["3"][1] == "ok")
    check("A2 move id=4 result=ok", res["4"][1] == "ok")
    check("A2 masked-real.txt 按 id 删除（plan 是 <masked>）",
          not os.path.exists(os.path.join(home, "masked-real.txt")) and res["91"][1] == "ok",
          str(res.get("91")))
    check("A2 build-a.pid 删除", not os.path.exists(os.path.join(home, "build-a.pid")))
    check("A2 build-b.pid 跳过（读不出 pid）", os.path.isfile(os.path.join(home, "build-b.pid"))
          and res["23"][1] == "skip", str(res.get("23")))
    # 硬保护
    for name, ident in (("accept", "8"), (".hidden", "9"), ("cred.pubkey", "10"),
                        ("id_thing.txt", "11"), ("aik-gui/stage/probe/x", "114")):
        ap = os.path.join(home, *name.split("/"))
        check("A2 硬保护原样: %s" % name, os.path.exists(ap) and res[ident][1] == "refused",
              str(res.get(ident)))
    # CHANGED
    check("A2 字节变更文件原样", os.path.getsize(os.path.join(home, "f-changed.txt")) == 105
          and res["13"][1] == "changed", str(res.get("13")))
    check("A2 文件数变更目录原样", os.path.isfile(os.path.join(home, "d-changed", "c.txt"))
          and res["14"][1] == "changed", str(res.get("14")))
    check("A2 嵌套传播: 含 CHANGED 子条的父目录跳过",
          os.path.isfile(os.path.join(home, "d-nested-del", "inner.txt"))
          and res["15"][1] == "changed", str(res.get("15")))
    # move 拒绝场景
    check("A2 move 目标已存在 → REFUSED 且源原样",
          os.path.isfile(os.path.join(home, "mv-conflict.txt")) and res["16"][1] == "refused",
          str(res.get("16")))
    check("A2 move 目标落待删子树 → REFUSED 且源原样",
          os.path.isfile(os.path.join(home, "mv-into-del.txt")) and res["17"][1] == "refused",
          str(res.get("17")))
    # ask/keep 不动
    check("A2 ask/keep 不动（裁决后 id=2 为 ask）", os.path.isfile(os.path.join(home, "f-del.txt"))
          and res["2"][1] == "skip", str(res.get("2")))
    check("A2 keep-masked（id=90）不动", os.path.isfile(os.path.join(home, "keep-masked-real.txt")))
    # ENG-13 落档
    items = os.path.join(eng, "items.tsv")
    check("A2 items.tsv 已写", os.path.isfile(items))
    ilines = [x for x in read_bytes(items).decode("utf-8").split("\n")[1:] if x]
    # 落档时点的"将删集合" = 最终 delete-ok 的条目 + 执行时因上层已删而 already-gone 的嵌套条目
    del_planned = sorted(i for i, v in res.items()
                         if v[0] == "delete" and (v[1] == "ok"
                                                  or (v[1] == "skip" and "已不存在" in v[2])))
    check("A2 items.tsv 只记将删条目（%d 个）" % len(del_planned),
          len(ilines) == len(del_planned),
          "items=%r del_planned=%r" % ([x.split("\t")[0] for x in ilines], del_planned))
    check("A2 items.tsv 的 id 与将删集合一致",
          sorted(x.split("\t")[0] for x in ilines) == del_planned)
    rehash = os.path.join(eng, "rehash.tsv")
    rlines = [x for x in read_bytes(rehash).decode("utf-8").split("\n")[1:] if x]
    # fixture 所有文件 sha256 均为 "-"，将删的文件条目全部现算；目录条目不 rehash
    rehash_expect = len([i for i in del_planned if i not in ("1", "15")])
    check("A2 rehash.tsv 与将删文件数一致（%d）" % rehash_expect, len(rlines) == rehash_expect,
          "实际 %d" % len(rlines))
    check("A2 rehash 值是 64 位十六进制", all(len(x.split("\t")[-1]) == 64 for x in rlines))
    ls_expect = len([i for i in del_planned if i in ("1", "15", "22", "91")])
    ls_files = [f for f in os.listdir(eng) if f.startswith("ls-d1-")]
    check("A2 第一层 ls 存档 %d 份" % ls_expect, len(ls_files) == ls_expect, str(ls_files))
    check("A2 summary.txt 已写且含 df", os.path.isfile(os.path.join(eng, "summary.txt"))
          and "df 前" in read_bytes(os.path.join(eng, "summary.txt")).decode("utf-8"))
    check("A2 输出无家目录绝对路径", fx["home"] not in read_bytes(os.path.join(eng, "summary.txt")).decode("utf-8"))
    # 回车路径行: Windows 上该文件建不出来 → CHANGED(missing)；建成了 → ok 且删除
    if fx["cr_ok"]:
        check("A2 回车路径行 result=ok", res["24"][1] == "ok", str(res.get("24")))
    else:
        check("A2 回车路径行读入不崩、按 CHANGED 跳过", res["24"][1] == "changed", str(res.get("24")))
    return eng


def sc_apply_rerun(root, master, home, plan_path, eng, full_manifest):
    """A8: 重跑幂等——已删条目按 CHANGED/already-gone 跳过，items.tsv 不追加。"""
    before_items = read_bytes(os.path.join(eng, "items.tsv")).decode("utf-8").split("\n")
    before_exec = read_bytes(os.path.join(eng, "executed.tsv")).decode("utf-8").count("\n")
    apply = os.path.join(HERE, "l1_apply.py")
    rc, _ = run_py(apply, [full_manifest, plan_path, "apply", home],
                   env_extra={"L1_ALLOW_MISSING_TOOLS": "1"})
    after_items = read_bytes(os.path.join(eng, "items.tsv")).decode("utf-8").split("\n")
    check("A8 重跑不崩（exit=1）", rc == 1, "rc=%d" % rc)
    check("A8 重跑 items.tsv 不追加", [x for x in after_items if x] == [x for x in before_items if x])
    after_exec = read_bytes(os.path.join(eng, "executed.tsv")).decode("utf-8").count("\n")
    check("A8 重跑 executed.tsv 追加轮次", after_exec > before_exec)


def make_git_tree(home, name, dirty=False, keepref=False, branch=False):
    d = os.path.join(home, name)
    os.makedirs(d, exist_ok=True)
    base = ["git", "-c", "user.name=t", "-c", "user.email=t@example.com"]
    def g(*args):
        p = subprocess.run(base + list(args), cwd=d, capture_output=True, text=True)
        if p.returncode != 0:
            raise RuntimeError("git %s 失败: %s" % (args, p.stderr))
        return p.stdout
    g("init", "-q")
    wf(os.path.join(d, "a.txt"), "a" * 5)
    g("add", ".")
    g("commit", "-q", "-m", "init")
    if dirty:
        wf(os.path.join(d, "dirty.txt"), "dirty")
    if keepref:
        g("update-ref", "refs/keep/hold", "HEAD")
    if branch:
        g("branch", "gui-refresh-accept", "HEAD")
    return d


def git_manifest_rows(d, ident, rel):
    rows = [(ident, rel, "d", "0")]
    n = 201
    for dirpath, dirnames, filenames in os.walk(d):
        dirnames[:] = [x for x in dirnames if x != ".git"]
        for f in filenames:
            fp = os.path.join(dirpath, f)
            r = os.path.relpath(fp, d).replace("\\", "/")
            rows.append((str(next_id(n)), rel + "/" + r, "f", str(os.path.getsize(fp))))
            n += 1
    # .git 内文件也要列（全量清单形态）
    for dirpath, dirnames, filenames in os.walk(os.path.join(d, ".git")):
        for f in filenames:
            fp = os.path.join(dirpath, f)
            r = os.path.relpath(fp, d).replace("\\", "/")
            rows.append((str(next_id(n)), rel + "/" + r, "f", str(os.path.getsize(fp))))
            n += 1
    return rows


_next = [200]
def next_id(n):
    return n


def sc_git(root, home):
    """A3: git 四态。每树独立 manifest/plan/家目录根。"""
    apply = os.path.join(HERE, "l1_apply.py")
    for name, dirty, keepref, branch, expect_rc, expect_del in (
            ("wt-clean", False, False, True, 0, True),
            ("wt-keepref", False, True, False, 0, True),
            ("wt-dirty", True, False, True, 2, False),
            ("wt-noanc", False, False, False, 2, False)):
        sub = os.path.join(root, "git-" + name)
        os.makedirs(sub)
        gh = os.path.join(sub, "home")
        os.makedirs(gh)
        d = make_git_tree(gh, name, dirty=dirty, keepref=keepref, branch=branch)
        rows = git_manifest_rows(d, 200, name)
        master = os.path.join(sub, "master")
        write_manifest(os.path.join(master, "manifest.tsv"), rows)
        wf(os.path.join(master, "plan.tsv"),
           "\t".join(["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"])
           + "\n200\t%s\td\t0\tdelete\tspent\tgit 自测\t\tT\n" % name)
        rc, outtext = run_py(apply, [os.path.join(master, "manifest.tsv"),
                                     os.path.join(master, "plan.tsv"), "apply", gh],
                             env_extra={"L1_ALLOW_MISSING_TOOLS": "1"})
        gone = not os.path.exists(d)
        check("A3 %s exit=%d" % (name, expect_rc), rc == expect_rc, "rc=%d" % rc)
        check("A3 %s 删除执行=%s" % (name, expect_del), gone == expect_del,
              "存在性=%s" % os.path.exists(d))
        if expect_rc == 2:
            check("A3 %s 停机原因提及 git" % name, "git" in outtext)


def sc_pgrep_missing_tool(root):
    """A5: pgrep 缺失且未开降级 → 整体停机 exit=2。"""
    sub = os.path.join(root, "pgrep-missing")
    os.makedirs(os.path.join(sub, "home"))
    master = os.path.join(sub, "master")
    write_manifest(os.path.join(master, "manifest.tsv"),
                   [(300, "a.txt", "f", "1")])
    mk_file(os.path.join(sub, "home", "a.txt"), 1)
    wf(os.path.join(master, "plan.tsv"),
       "\t".join(["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"])
       + "\n300\ta.txt\tf\t1\tdelete\tspent\t自测\t\tT\n")
    env = {k: v for k, v in os.environ.items() if k != "L1_ALLOW_MISSING_TOOLS"}
    proc = subprocess.run([TOOL, "-I", "-B", "-X", "utf8",
                           os.path.join(HERE, "l1_apply.py"),
                           os.path.join(master, "manifest.tsv"),
                           os.path.join(master, "plan.tsv"), "apply",
                           os.path.join(sub, "home")],
                          capture_output=True, encoding="utf-8", errors="replace",
                          env=dict(env, L1_ALLOW_MISSING_TOOLS=""))
    check("A5 pgrep 缺失且未降级 → exit=2", proc.returncode == 2, "rc=%d" % proc.returncode)
    check("A5 停机原因提及 pgrep", "pgrep" in proc.stdout + proc.stderr)


def sc_holders_injection():
    """A4a: hit_target 单元 + scan 逻辑注入（不依赖 /proc）。"""
    r = l1_apply.Runner("x", "y", "dry-run", os.sep == "\\" and "C:\\" or "/", proc_root="/proc")
    targets = [os.path.join("C:", "h", "victim") if os.sep == "\\" else "/h/victim"]
    a = targets[0]
    check("A4a 相等命中", r.hit_target(a, targets) == a)
    check("A4a 子路径命中", r.hit_target(a + os.sep + "in.txt", targets) == a)
    check("A4a 同前缀不同名不命中", r.hit_target(a + "x", targets) is None)
    check("A4a (deleted) 后缀命中", r.hit_target(a + " (deleted)", targets) == a)
    # 前缀越界保护: /h/victim2 不属于 /h/victim
    check("A4a 目录名前缀不误伤", r.hit_target(a + "2" + os.sep + "f", targets) is None)


def sc_holders_junction(root):
    """A4b: 造假 /proc（junction 指向待删目录）→ 占用 fatal 整体停机。"""
    sub = os.path.join(root, "holders")
    os.makedirs(os.path.join(sub, "home", "victim"))
    mk_file(os.path.join(sub, "home", "victim", "a.txt"), 1)
    fake_proc = os.path.join(sub, "proc")
    os.makedirs(os.path.join(fake_proc, "123", "fd"))
    victim = os.path.join(sub, "home", "victim")
    made = False
    try:
        p = subprocess.run(["cmd", "/c", "mklink", "/J",
                            os.path.join(fake_proc, "123", "cwd"), victim],
                           capture_output=True, encoding="utf-8", errors="replace")
        made = p.returncode == 0
        if made:
            subprocess.run(["cmd", "/c", "mklink", "/J",
                            os.path.join(fake_proc, "123", "fd", "3"), victim],
                           capture_output=True, encoding="utf-8", errors="replace")
    except Exception as exc:
        note("junction 创建失败: %s" % _mask(repr(exc)))
    if not made:
        note("本机建不了 junction，占用检查的物理路径未验证（逻辑已在 A4a 注入验证）")
        return
    master = os.path.join(sub, "master")
    write_manifest(os.path.join(master, "manifest.tsv"),
                   [(400, "victim", "d", "0"), (401, "victim/a.txt", "f", "1")])
    wf(os.path.join(master, "plan.tsv"),
       "\t".join(["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"])
       + "\n400\tvictim\td\t0\tdelete\tspent\t自测\t\tT\n")
    proc = subprocess.run([TOOL, "-I", "-B", "-X", "utf8", os.path.join(HERE, "l1_apply.py"),
                           os.path.join(master, "manifest.tsv"), os.path.join(master, "plan.tsv"),
                           "apply", os.path.join(sub, "home")],
                          capture_output=True, text=True,
                          env=dict(os.environ, L1_ALLOW_MISSING_TOOLS="1",
                                   L1_PROC_ROOT_OVERRIDE=""))
    # proc_root 不在命令行暴露——进程内构造 Runner 验证占用命中
    r = l1_apply.Runner(os.path.join(master, "manifest.tsv"), os.path.join(master, "plan.tsv"),
                        "apply", os.path.join(sub, "home"), proc_root=fake_proc)
    r.allow_missing_tools = True
    r.load_manifest()
    r.load_plan()
    r.build_trie()
    r.prepare_items()
    holders, mounts = r.check_holders([os.path.join(sub, "home", "victim")])
    check("A4b junction 假 /proc 命中占用", len(holders) >= 1,
          "holders=%s" % _mask(repr(holders[:2])))
    note("整跑占用停机依赖 /proc 与 findmnt，均只在构建机存在；本机已验证 Runner 层命中逻辑")


def sc_pid_alive(root):
    """A6: pid 仍活 → 跳过; pid 已死 → 删。用 proc_root 注入。"""
    sub = os.path.join(root, "pid")
    home = os.path.join(sub, "home")
    os.makedirs(home)
    fake_proc = os.path.join(sub, "proc")
    os.makedirs(os.path.join(fake_proc, "4242"))
    wf(os.path.join(home, "build-a.pid"), "4242\n")   # 活
    wf(os.path.join(home, "build-b.pid"), "999999\n")  # 死
    master = os.path.join(sub, "master")
    write_manifest(os.path.join(master, "manifest.tsv"),
                   [(500, "build-a.pid", "f", "5"), (501, "build-b.pid", "f", "7")])
    wf(os.path.join(master, "plan.tsv"),
       "\t".join(["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"])
       + "\n500\tbuild-a.pid\tf\t5\tdelete\tspent\t自测\t\tT\n"
       + "501\tbuild-b.pid\tf\t7\tdelete\tspent\t自测\t\tT\n")
    r = l1_apply.Runner(os.path.join(master, "manifest.tsv"), os.path.join(master, "plan.tsv"),
                        "apply", home, proc_root=fake_proc)
    r.allow_missing_tools = True
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        rc = r.run()
    check("A6 pid 活 → skip 且文件原样", os.path.isfile(os.path.join(home, "build-a.pid"))
          and r.items["500"]["result"] == "skip", str(r.items.get("500", {}).get("detail", "")))
    check("A6 pid 死 → 删除", not os.path.exists(os.path.join(home, "build-b.pid"))
          and r.items["501"]["result"] == "ok", str(r.items.get("501", {}).get("detail", "")))
    check("A6 rc=0（仅 skip 无 refused/changed/failed）", rc == 0, "rc=%d" % rc)


def sc_sanitize():
    """A7: 控制字符转义。"""
    s = l1_apply._sanitize("a\rb\tc\nd\x01e")
    check("A7 sanitize 转义 \\r/\\t/\\n/\\x01", s == "a\\rb\\tc\\nd\\x01e", repr(s))


# ---------------------------------------------------------------- main

def force_rmtree(path):
    """清只读位后递归删除（git 的 .git 内文件在 Windows 带只读位）。"""
    def onerr(func, p, exc):
        os.chmod(p, 0o700)
        func(p)
    shutil.rmtree(path, onerror=onerr)


def main():
    global _out_fh
    _out_fh = io.open(_OUTPUT, "w", encoding="utf-8", newline="\n")
    sys.stdout = _Tee(sys.__stdout__, _out_fh)
    root = tempfile.mkdtemp(prefix="l1-selftest-")
    print("临时目录: %s" % _mask(root))
    fx = {"home": None, "cr_ok": False}
    try:
        # merge 场景
        master_dir = os.path.join(root, "master")
        lanes = os.path.join(root, "lanes")
        os.makedirs(lanes)
        write_manifest(os.path.join(master_dir, "manifest.tsv"),
                       HOME_IDS_TOP + HOME_IDS_DEEP, mask_ids={90, 91})
        write_home_decide(os.path.join(lanes, "L1-home", "decide.tsv"))
        write_aikgui_decide(os.path.join(lanes, "L1-aik-gui", "decide.tsv"))
        write_rulings(os.path.join(master_dir, "rulings.tsv"))
        out = os.path.join(root, "out")
        merge = os.path.join(HERE, "merge_l1.py")
        rc, _ = run_py(merge, [lanes, master_dir, os.path.join(master_dir, "rulings.tsv"), out])
        check("M1 merge 正常跑 exit=0", rc == 0, "rc=%d" % rc)
        plan_path = os.path.join(out, "l1-plan.tsv")
        check("M1 plan 已输出", os.path.isfile(plan_path))
        check("M1 report 已输出", os.path.isfile(os.path.join(out, "plan-report.md")))
        check("M1 输出 LF/无BOM/换行收尾",
              is_lf_nobom_nl(plan_path) and is_lf_nobom_nl(os.path.join(out, "plan-report.md")))
        data = [x for x in read_bytes(plan_path).decode("utf-8").split("\n")[1:] if x]
        check("M1 plan 37 条判定行", len(data) == 37, "实际 %d" % len(data))
        check("M1 排序首行是字节最大的第一层条目 id=13",
              data[0].split("\t")[0] == "13", "首行 id=%s" % data[0].split("\t")[0])
        row2 = next(x for x in data if x.startswith("2\t"))
        check("M1 裁决 id 精确: id=2 改 ask", "\task\tuser-asset" in row2, row2[:60])
        check("M1 裁决 note 进 evidence", "自测裁决: id 精确改 ask" in row2)
        row13 = next(x for x in data if x.startswith("13\t"))
        check("M1 裁决路径精确: id=13 evidence 补 note", "自测裁决: 路径精确补 note" in row13)
        row4 = next(x for x in data if x.startswith("4\t"))
        row103 = next(x for x in data if x.startswith("103\t"))
        check("M1 裁决前缀: id=4 命中", "自测裁决: 前缀补 note" in row4)
        check("M1 裁决前缀: 深层 id=103 同样命中", "自测裁决: 前缀补 note" in row103)
        rep = read_bytes(os.path.join(out, "plan-report.md")).decode("utf-8")
        check("M1 报告注 lane 未到 L1-unknown", "L1-unknown" in rep)
        check("M1 报告有未命中裁决警告", "zzz-not-exist" in rep and "未命中" in rep)
        check("M1 报告无覆盖缺失警告", "覆盖不完整" not in rep)
        check("M1 masked 行 plan path=<masked>", "\t<masked>\t" in read_bytes(plan_path).decode("utf-8"))

        sc_merge_dup(root)
        sc_merge_missing_cover(root)
        sc_merge_sixcol(root)

        # apply 主轮（执行器用无遮罩正本 manifest，模拟构建机形态）
        full_manifest = os.path.join(master_dir, "manifest-full.tsv")
        write_manifest(full_manifest, HOME_IDS_TOP + HOME_IDS_DEEP)
        home = os.path.join(root, "home")
        os.makedirs(home)
        cr_ok = build_home(home, cr_ok=True)
        fx["home"] = home
        fx["cr_ok"] = cr_ok
        check("A0 回车文件名可建=%s" % cr_ok, True)
        sc_dry_run(root, master_dir, home, plan_path, full_manifest)
        eng = sc_apply_main(root, master_dir, home, plan_path, fx, full_manifest)
        sc_apply_rerun(root, master_dir, home, plan_path, eng, full_manifest)
        sc_git(root, home)
        sc_pgrep_missing_tool(root)
        sc_holders_injection()
        sc_holders_junction(root)
        sc_pid_alive(root)
        sc_sanitize()
    finally:
        force_rmtree(root)
        print("临时目录已删除: %s（存在=%s）" % (_mask(root), os.path.exists(root)))
    print("")
    print("SUMMARY: pass=%d fail=%d" % (len(PASS), len(FAIL)))
    for m in NOTE:
        print("NOTE: %s" % m)
    _out_fh.close()
    sys.stdout = sys.__stdout__
    print("自测输出已落盘: %s" % _mask(_OUTPUT))
    return 0 if not FAIL else 1


if __name__ == "__main__":
    sys.exit(main())
