# -*- coding: utf-8 -*-
"""l1_apply.py -- L1 清理计划的构建机落地执行器（带硬保护）。

用法（构建机上跑，Python 3.10，只用标准库）:
  python3 -B l1_apply.py <manifest.tsv> <l1-plan.tsv> dry-run|apply [家目录]

- manifest.tsv: 家目录全量清单（相对家目录路径）。个别路径夹回车符，本脚本
  整体读入后按 "\\n" 切分，不逐行迭代。
- l1-plan.tsv: merge_l1.py 产出的计划（列 id,path,kind,bytes,action,reason,
  evidence,target,lane）。plan 中 path 为 <masked> 的行按 id 对 manifest 取真实路径。
- 家目录: 第 4 个参数 > 环境变量 L1_HOME > expanduser("~")。
- dry-run: 跑全部预检并打印与 apply 相同的汇总，不写任何东西（含不写 k10-evidence）。
- apply: 预检全过后，ENG-13 落档，先 move 后 delete；第一层条目按字节从大到小。

退出码: 0=完成（可有 skip）; 1=有条目 refused/changed/failed; 2=整体停机或用法错。

安全机制（按工单）:
  硬保护（逐条 REFUSED）: 规范化后不在家目录内；第一段属于 accept /
  aikernel-repo-alpha11 / lt-vm / k10-evidence / aikernel-longterm（另含拼写二义的
  aikkernel-longterm，保守一并保护）；位于 aik-gui/stage/probe、
  aik-gui/freeze-build/freeze、aik-gui/evidence-20261214 之内；第一段是以点开头的
  隐藏目录；文件名含 pubkey/pub.key/zhipu.key/.pem 或以 id_ 开头。move 的目标同样过检。
  预检（整体停机）: pgrep 门禁/台架/构建进程必须为空；/proc/*/cwd、/proc/*/fd/* 与
  findmnt 挂载点不得落在待处置路径内；git 工作树整删要求 porcelain 为空且 HEAD 是
  gui-refresh-accept 祖先或被 refs/keep/* 指着。
  预检（逐条跳过）: CHANGED（目录按清单文件数、文件按字节数，含嵌套传播）；
  build-a.pid/build-b.pid 的 pid 仍活着则跳过。

输出只含相对家目录路径、计数与哈希；所有打印与落盘把家目录绝对路径替换为 "~"。
落盘文本 LF、无 BOM、以换行收尾。
测试辅助: 环境变量 L1_ALLOW_MISSING_TOOLS=1 时，pgrep/findmnt 缺失降级为警告
（默认缺失即整体停机）；除此之外没有任何测试后门。
"""

import hashlib
import io
import os
import posixpath
import shutil
import stat
import subprocess
import sys
import time

PLAN_HEADER = ["id", "path", "kind", "bytes", "action", "reason", "evidence", "target", "lane"]
MANIFEST_HEADER = ["id", "path", "kind", "bytes", "mtime", "sha256", "nlink", "shape"]
GATE_PGREP_PATTERN = "acc4_gate|edition_acceptance|run_iso_s1_s7|collect.sh|qemu-system"
PID_BASENAMES = ("build-a.pid", "build-b.pid")
PROTECTED_TOPS = ("accept", "aikernel-repo-alpha11", "lt-vm", "k10-evidence",
                  "aikernel-longterm", "aikkernel-longterm")
PROTECTED_SUB = ("aik-gui/stage/probe", "aik-gui/freeze-build/freeze", "aik-gui/evidence-20261214")
CRED_SUBSTR = ("pubkey", "pub.key", "zhipu.key", ".pem")
BIG_FILE = 64 * 1024 * 1024  # 64 MiB
ENG13_DIR_REL = "k10-evidence/eng13-inventory-20261214-cleanup"
REFRESH_BRANCH = "gui-refresh-accept"

# 统计口径: per-item 结果
R_OK = "ok"
R_SKIP = "skip"
R_REFUSED = "refused"
R_CHANGED = "changed"
R_FAILED = "failed"


def read_tsv_lines(path):
    """整体读入按 "\\n" 切分（路径夹回车符也不能逐行迭代），去末尾空行。"""
    with io.open(path, "r", encoding="utf-8", newline="") as fh:
        raw = fh.read()
    lines = raw.split("\n")
    while lines and lines[-1] == "":
        lines.pop()
    return lines


def norm_rel(rel):
    """规范化相对家目录路径。返回 (ok, 规范结果或原因)。拒绝绝对路径与 ..。"""
    if rel == "" or rel is None:
        return False, "空路径"
    if rel.startswith("/") or rel.startswith("\\"):
        return False, "绝对路径"
    if "\\" in rel:
        rel = rel.replace("\\", "/")
    n = posixpath.normpath(rel)
    if n == "." or n == ".." or n.startswith("../") or "/../" in n:
        return False, "越出家目录"
    return True, n


def _sanitize(s):
    """把控制字符转成可见转义，用于日志打印与落盘 detail。"""
    out = []
    for ch in s:
        if ch == "\r":
            out.append("\\r")
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\t":
            out.append("\\t")
        elif ord(ch) < 0x20:
            out.append("\\x%02x" % ord(ch))
        else:
            out.append(ch)
    return "".join(out)


def guard_reason(rel):
    """硬保护检查（相对家目录路径）。返回拒绝原因或 None。"""
    ok, n = norm_rel(rel)
    if not ok:
        return "路径不可规范化: %s（%s）" % (_sanitize(rel), n)
    first = n.split("/")[0]
    base = n.split("/")[-1]
    if first in PROTECTED_TOPS:
        return "顶层属于硬保护集: %s" % first
    if first.startswith("."):
        return "顶层为隐藏目录: %s" % first
    for sub in PROTECTED_SUB:
        if n == sub or n.startswith(sub + "/"):
            return "位于保护子路径内: %s" % sub
    low = base.lower()
    for s in CRED_SUBSTR:
        if s in low:
            return "文件名疑似凭据（含 %s）: %s" % (s, base)
    if base.startswith("id_"):
        return "文件名以 id_ 开头: %s" % base
    return None


class Runner(object):
    """执行器状态容器，便于单条隔离与自测注入。"""

    def __init__(self, manifest_path, plan_path, mode, home, proc_root="/proc"):
        self.manifest_path = manifest_path
        self.plan_path = plan_path
        self.mode = mode
        self.home = home
        self.proc_root = proc_root
        self.allow_missing_tools = os.environ.get("L1_ALLOW_MISSING_TOOLS") == "1"
        self.fatal = []          # 整体停机原因
        self.warnings = []
        self.manifest = {}       # id -> dict(path,kind,bytes,mtime,sha256,shape)
        self.manifest_bad_rows = 0
        self.plan = {}           # id -> dict(...)
        self.plan_bad_rows = 0
        self.items = {}          # id -> 处置状态 dict（action/result/detail/...）
        self.order = []          # 执行顺序的 id 列表（move 批、delete 批分别生成）
        self.top_bytes = {}      # 第一段 -> 子树 bytes 合计（排序与汇总用）
        self.trie_fcount = {}    # 相对路径 -> 子树 f 行数（CHANGED 用，惰性）
        self.out_dir = os.path.join(home, ENG13_DIR_REL.replace("/", os.sep))
        self.results = {}        # action -> result -> [count, bytes]
        self.t_start = time.time()
        self.df_before = None
        self.df_after = None

    # ---------- 基础 ----------

    def mask(self, s):
        home = self.home
        if home and home != "~" and len(home) > 1:
            s = s.replace(home, "~")
            s = s.replace(home.rstrip("/\\") + "\\", "~\\")
        return s

    def sanitize(self, s):
        return _sanitize(s)

    def abs_path(self, rel):
        return os.path.join(self.home, rel.replace("/", os.sep))

    def p(self, msg):
        sys.stdout.write(self.mask(msg).rstrip("\n") + "\n")

    # ---------- 读入 ----------

    def load_manifest(self):
        lines = read_tsv_lines(self.manifest_path)
        if not lines:
            self.fatal.append("manifest 为空: %s" % self.manifest_path)
            return False
        hdr = lines[0].split("\t")
        if hdr != MANIFEST_HEADER:
            self.fatal.append("manifest 表头不符: %r" % (hdr,))
            return False
        for ln in lines[1:]:
            cols = ln.split("\t")
            if len(cols) != 8:
                self.manifest_bad_rows += 1
                continue
            i, ppath, kind, b, mtime, sha, nlink, shape = cols
            if i in self.manifest:
                self.fatal.append("manifest 重复 id: %s" % i)
                return False
            self.manifest[i] = {"path": ppath, "kind": kind, "bytes": b,
                                "mtime": mtime, "sha256": sha, "shape": shape}
        if self.manifest_bad_rows:
            self.warnings.append("manifest 列数!=8 的行 %d 条（这些行的 id 无法索引，"
                                 "若计划引用将逐条 REFUSED）" % self.manifest_bad_rows)
        return True

    def load_plan(self):
        lines = read_tsv_lines(self.plan_path)
        if not lines:
            self.fatal.append("plan 为空: %s" % self.plan_path)
            return False
        hdr = lines[0].split("\t")
        if hdr[:5] != PLAN_HEADER[:5] or hdr[-1] != PLAN_HEADER[-1]:
            self.fatal.append("plan 表头不符: %r" % (hdr,))
            return False
        for idx, ln in enumerate(lines[1:], start=2):
            cols = ln.split("\t")
            if len(cols) == 8:  # lane 缺省
                cols.append("")
            if len(cols) != 9:
                self.plan_bad_rows += 1
                self.warnings.append("plan 第 %d 行列数=%d（跳过）: %r" % (idx, len(cols), self.sanitize(ln[:60])))
                continue
            ident, ppath, kind, b, action, reason, evidence, target, lane = cols
            if ident in self.plan:
                self.fatal.append("plan 重复 id: %s" % ident)
                return False
            self.plan[ident] = {"id": ident, "path": ppath, "kind": kind, "bytes": b,
                                "action": action, "reason": reason, "evidence": evidence,
                                "target": target, "lane": lane, "line": idx}
        return True

    # ---------- 子树统计（trie，一次构建后序累计） ----------

    def build_trie(self):
        """trie 节点 = dict；节点自身的 [fcount, bytes] 存在键 None。
        后序累计 subtree: node[None] = [fcount, bytes, sub_fcount, sub_bytes]。"""
        root = {}
        for row in self.manifest.values():
            if row["shape"] == "1":
                continue  # masked 无法定位，不参与前缀统计
            ppath = row["path"]
            b = int(row["bytes"]) if row["bytes"].isdigit() else 0
            f = 1 if row["kind"] == "f" else 0
            node = root
            for seg in ppath.split("/"):
                node = node.setdefault(seg, {})
            cur = node.get(None)
            if cur is None:
                node[None] = [f, b, f, b]
            else:
                cur[0] += f
                cur[1] += b
                cur[2] += f
                cur[3] += b
        # 后序累计
        stack = [(root, False)]
        while stack:
            node, done = stack.pop()
            if done:
                info = node.get(None)
                if info is None:
                    node[None] = [0, 0, 0, 0]
                    info = node[None]
                sub_f, sub_b = 0, 0
                for k, child in node.items():
                    if k is None:
                        continue
                    ci = child.get(None)
                    if ci is not None:
                        sub_f += ci[2]
                        sub_b += ci[3]
                info[2] += sub_f
                info[3] += sub_b
                continue
            stack.append((node, True))
            for k, child in node.items():
                if k is not None:
                    stack.append((child, False))
        self.trie_root = root
        # 第一层条目 bytes（排序与汇总）
        for seg, child in root.items():
            if seg is None:
                continue
            ci = child.get(None)
            self.top_bytes[seg] = ci[3] if ci else 0

    def trie_query(self, rel):
        """返回 (子树 f 行数, 子树 bytes 合计)；查不到前缀返回 (0, 0)。"""
        node = self.trie_root
        for seg in rel.split("/"):
            if seg not in node:
                return 0, 0
            node = node[seg]
        info = node.get(None)
        if info is None:
            return 0, 0
        return info[2], info[3]

    # ---------- 条目状态初始化 ----------

    def prepare_items(self):
        """把 plan 条目映射到 manifest，做路径解析与硬保护判定。"""
        for ident, prow in sorted(self.plan.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0):
            action = prow["action"]
            mrow = self.manifest.get(ident)
            if mrow is None:
                self.items[ident] = {"action": action, "result": R_REFUSED,
                                     "detail": "plan id 不在 manifest（数据错位）",
                                     "rel": prow["path"], "bytes": prow["bytes"]}
                continue
            rel = mrow["path"]
            if prow["path"] != "<masked>" and prow["path"] != rel:
                self.items[ident] = {"action": action, "result": R_REFUSED,
                                     "detail": "plan path 与 manifest path 不一致: plan=%r manifest=%r"
                                               % (self.sanitize(prow["path"]), self.sanitize(rel)),
                                     "rel": rel, "bytes": mrow["bytes"]}
                continue
            if prow["path"] == "<masked>":
                if mrow["shape"] == "1":
                    self.items[ident] = {"action": action, "result": R_REFUSED,
                                         "detail": "manifest 该行也是 masked，真实路径未知",
                                         "rel": rel, "bytes": mrow["bytes"]}
                    continue
                # plan 来自带遮罩清单: 以构建机无遮罩 manifest 的真实路径为准
            self.items[ident] = {"action": action, "rel": rel, "kind": mrow["kind"],
                                 "bytes": mrow["bytes"], "mtime": mrow["mtime"],
                                 "sha256": mrow["sha256"], "shape": mrow["shape"],
                                 "result": None, "detail": ""}
            if action in ("delete", "move"):
                reason = guard_reason(rel)
                if reason:
                    self.items[ident]["result"] = R_REFUSED
                    self.items[ident]["detail"] = reason
                    continue
                if action == "move":
                    ok, nrel = norm_rel(prow["target"])
                    if not ok:
                        self.items[ident]["result"] = R_REFUSED
                        self.items[ident]["detail"] = "move 目标不可规范化: %r" % self.sanitize(prow["target"])
                        continue
                    if prow["target"] == "<masked>":
                        self.items[ident]["result"] = R_REFUSED
                        self.items[ident]["detail"] = "move 目标为 masked"
                        continue
                    reason = guard_reason(nrel)
                    if reason:
                        self.items[ident]["result"] = R_REFUSED
                        self.items[ident]["detail"] = "move 目标被硬保护拒绝: %s" % reason
                        continue
                    self.items[ident]["target"] = nrel
            elif action in ("keep", "ask"):
                self.items[ident]["result"] = R_SKIP
                self.items[ident]["detail"] = "no-op"
            else:
                self.items[ident]["result"] = R_REFUSED
                self.items[ident]["detail"] = "未知 action: %r" % action

    # ---------- 预检 1: 门禁进程 ----------

    def check_gate_procs(self):
        try:
            proc = subprocess.run(["pgrep", "-f", GATE_PGREP_PATTERN],
                                  capture_output=True, encoding="utf-8", errors="replace", timeout=30)
        except FileNotFoundError:
            if self.allow_missing_tools:
                self.warnings.append("pgrep 不可用（L1_ALLOW_MISSING_TOOLS=1，降级为警告）")
                return
            self.fatal.append("pgrep 不可用，无法执行门禁进程检查（停止；测试场景可设 L1_ALLOW_MISSING_TOOLS=1）")
            return
        except Exception as exc:  # noqa: BLE001
            self.fatal.append("pgrep 执行失败: %r" % exc)
            return
        pids = [x for x in proc.stdout.split() if x.strip()]
        if pids:
            detail = ""
            try:
                ps = subprocess.run(["ps", "-o", "pid=,args=", "-p", ",".join(pids[:20])],
                                    capture_output=True, encoding="utf-8", errors="replace", timeout=30)
                detail = ps.stdout.strip()
            except Exception:
                detail = " ".join(pids)
            self.fatal.append("门禁/台架/构建进程在跑（pgrep 命中 %d 个），整体停机:\n%s"
                              % (len(pids), self.sanitize(detail)[:1500]))

    # ---------- 预检 2: 占用与挂载 ----------

    def iter_proc_links(self):
        """产出 (pid, 链接名, 目标)；读不了的跳过并计数。"""
        unreadable = 0
        try:
            pids = [d for d in os.listdir(self.proc_root) if d.isdigit()]
        except Exception as exc:  # noqa: BLE001
            self.warnings.append("无法列 %s: %r" % (self.proc_root, exc))
            return
        for pid in sorted(pids, key=int):
            for sub, label in (("cwd", "cwd"),):
                target = self._readlink(os.path.join(self.proc_root, pid, sub))
                if target is None:
                    if os.path.exists(os.path.join(self.proc_root, pid, sub)):
                        unreadable += 1
                    continue
                yield pid, label, target
            fddir = os.path.join(self.proc_root, pid, "fd")
            try:
                fds = os.listdir(fddir)
            except Exception:
                continue
            for fd in fds:
                target = self._readlink(os.path.join(fddir, fd))
                if target is None:
                    unreadable += 1
                    continue
                yield pid, "fd/%s" % fd, target
        self.proc_unreadable = unreadable

    def _readlink(self, path):
        try:
            return os.readlink(path)
        except Exception:
            return None

    def hit_target(self, target, abs_targets):
        """目标是否落在任一待处置绝对路径内（含剥 (deleted) 后缀的保守复判）。
        Windows junction 的 readlink 结果带 \\?\\ 或 \\??\\ 前缀（如 \\?\\C:\\dir），
        剥掉后再判；Linux /proc 的链接目标是纯绝对路径，不受影响。"""
        cands = [target]
        for pref in ("\\\\??\\", "\\\\?\\"):
            if target.startswith(pref):
                cands.append(target[len(pref):])
        if target.endswith(" (deleted)"):
            cands.append(target[: -len(" (deleted)")])
        for t in cands:
            for a in abs_targets:
                if t == a or t.startswith(a.rstrip(os.sep) + os.sep):
                    return a
        return None

    def check_holders(self, abs_targets):
        holders = []
        for pid, label, target in self.iter_proc_links():
            a = self.hit_target(target, abs_targets)
            if a:
                holders.append((pid, label, target, a))
        mounts_hit = []
        try:
            proc = subprocess.run(["findmnt", "-rn", "-o", "TARGET"],
                                  capture_output=True, encoding="utf-8", errors="replace", timeout=60)
            mlines = [x.strip() for x in proc.stdout.split("\n") if x.strip()]
        except FileNotFoundError:
            if self.allow_missing_tools:
                self.warnings.append("findmnt 不可用（L1_ALLOW_MISSING_TOOLS=1，降级为警告）")
                mlines = []
            else:
                self.fatal.append("findmnt 不可用，无法执行挂载点检查（停止）")
                return holders, []
        except Exception as exc:  # noqa: BLE001
            self.fatal.append("findmnt 执行失败: %r" % exc)
            return holders, []
        for m in mlines:
            a = self.hit_target(m, abs_targets)
            if a:
                mounts_hit.append((m, a))
        return holders, mounts_hit

    # ---------- 预检 3: CHANGED ----------

    def count_files_fs(self, abs_dir):
        """实际数子树内常规文件（不跟符号链接）。返回 (count, error_msg or None)。"""
        count = 0
        errors = []
        for dirpath, dirnames, filenames in os.walk(abs_dir, followlinks=False):
            for name in filenames:
                fp = os.path.join(dirpath, name)
                try:
                    st = os.lstat(fp)
                    if stat.S_ISREG(st.st_mode):
                        count += 1
                except Exception:
                    errors.append(fp)
            # 剔除符号链接目录，不跟进
            dirnames[:] = [d for d in dirnames
                           if not os.path.islink(os.path.join(dirpath, d))]
        if errors:
            return count, "walk 读不了 %d 个条目" % len(errors)
        return count, None

    def check_changed(self):
        for ident, it in self.items.items():
            if it["action"] not in ("delete", "move", "ask") or it.get("result") == R_REFUSED:
                continue
            rel = it["rel"]
            ap = self.abs_path(rel)
            if it["kind"] == "d":
                if not os.path.isdir(ap) or os.path.islink(ap):
                    it["result"] = R_CHANGED
                    it["detail"] = "目录不存在或不是目录（清单 kind=d）"
                    continue
                want_f, _ = self.trie_query(rel)
                got_f, err = self.count_files_fs(ap)
                if err:
                    it["result"] = R_CHANGED
                    it["detail"] = err
                    continue
                if got_f != want_f:
                    it["result"] = R_CHANGED
                    it["detail"] = "文件数不一致: 清单 %d 实际 %d" % (want_f, got_f)
            elif it["kind"] == "f":
                if not os.path.isfile(ap) or os.path.islink(ap):
                    it["result"] = R_CHANGED
                    it["detail"] = "文件不存在或不是常规文件（清单 kind=f）"
                    continue
                try:
                    got = os.path.getsize(ap)
                except Exception as exc:  # noqa: BLE001
                    it["result"] = R_CHANGED
                    it["detail"] = "取大小失败: %r" % exc
                    continue
                want = int(it["bytes"]) if str(it["bytes"]).isdigit() else None
                if want is None or got != want:
                    it["result"] = R_CHANGED
                    it["detail"] = "字节数不一致: 清单 %s 实际 %d" % (it["bytes"], got)
            # kind l/o: 不核（清单本身多半无字节数）
        # 嵌套传播: 子树内有 CHANGED 条目时，其祖先条目一并跳过（防止整删吞掉已变内容）
        changed_rels = [posixpath.normpath(it["rel"])
                        for it in self.items.values() if it.get("result") == R_CHANGED]
        if changed_rels:
            for ident, it in self.items.items():
                if it.get("result") is not None:
                    continue
                rel_n = posixpath.normpath(it["rel"])
                for cr in changed_rels:
                    # cr 位于 rel 子树内 → rel 是祖先
                    if cr == rel_n or cr.startswith(rel_n + "/"):
                        it["result"] = R_CHANGED
                        it["detail"] = "子树内含 CHANGED 条目: %s" % self.sanitize(cr)
                        break

    # ---------- 预检 4: git 工作树 ----------

    def git_run(self, args, cwd):
        return subprocess.run(["git"] + args, cwd=cwd, capture_output=True,
                              encoding="utf-8", errors="replace", timeout=120)

    def check_git_trees(self):
        for ident, it in sorted(self.items.items(), key=lambda kv: int(kv[0]) if kv[0].isdigit() else 0):
            if it["action"] != "delete" or it.get("result") == R_REFUSED:
                continue
            if it["kind"] != "d":
                continue
            ap = self.abs_path(it["rel"])
            dotgit = os.path.join(ap, ".git")
            if not os.path.exists(dotgit):
                continue
            try:
                proc = self.git_run(["status", "--porcelain"], ap)
            except FileNotFoundError:
                self.fatal.append("git 不可用，无法对 git 工作树 %r 做整删检查（停止）" % it["rel"])
                return
            except Exception as exc:  # noqa: BLE001
                self.fatal.append("git status 失败（%r）: %r" % (it["rel"], exc))
                return
            if proc.returncode != 0:
                self.fatal.append("git status 非零退出（%r）: %s" % (it["rel"], self.sanitize(proc.stderr.strip()[:300])))
                return
            if proc.stdout.strip():
                self.fatal.append("git 工作树 %r 不干净（porcelain %d 行），整体停机"
                                  % (self.sanitize(it["rel"]), len(proc.stdout.rstrip("\n").split("\n"))))
                return
            # HEAD 与 refs/keep
            proc = self.git_run(["rev-parse", "HEAD"], ap)
            if proc.returncode != 0:
                self.fatal.append("git rev-parse HEAD 失败（%r）: %s" % (it["rel"], self.sanitize(proc.stderr.strip()[:300])))
                return
            head = proc.stdout.strip()
            keep = set()
            proc = self.git_run(["for-each-ref", "refs/keep", "--format=%(objectname)"], ap)
            if proc.returncode == 0:
                keep = set(x.strip() for x in proc.stdout.split("\n") if x.strip())
            if head in keep:
                it["detail"] = (it["detail"] or "") + "git: HEAD 被 refs/keep 指着"
                continue
            proc = self.git_run(["merge-base", "--is-ancestor", head,
                                 "refs/heads/" + REFRESH_BRANCH], ap)
            if proc.returncode != 0:
                self.fatal.append("git 工作树 %r 的 HEAD %s 既不是 %s 的祖先也不被 refs/keep 指着，整体停机"
                                  % (self.sanitize(it["rel"]), head[:12], REFRESH_BRANCH))
                return
            it["detail"] = (it["detail"] or "") + "git: HEAD 是 %s 祖先" % REFRESH_BRANCH

    # ---------- 预检 5: pid 文件 ----------

    def check_pid_files(self):
        for ident, it in self.items.items():
            if it["action"] != "delete" or it.get("result") is not None:
                continue
            if it["kind"] != "f" or it["rel"].split("/")[-1] not in PID_BASENAMES:
                continue
            ap = self.abs_path(it["rel"])
            try:
                with io.open(ap, "r", encoding="utf-8", errors="replace") as fh:
                    content = fh.read().strip()
                pid = int(content.split()[0])
            except Exception:
                it["result"] = R_SKIP
                it["detail"] = "pid 文件读不出 pid，保守跳过"
                continue
            if os.path.exists(os.path.join(self.proc_root, str(pid))):
                it["result"] = R_SKIP
                it["detail"] = "pid %d 仍存活，跳过" % pid
            else:
                it["detail"] = (it["detail"] or "") + "pid %d 已不存在" % pid

    # ---------- 执行顺序 ----------

    def build_order(self, action):
        """返回该 action 批次的执行序列: 第一层条目按子树 bytes 降序，深层行跟随，masked 殿后。"""
        seq = []
        for ident, it in self.items.items():
            if it["action"] != action:
                continue
            rel = it["rel"]
            masked = it.get("shape") == "1" or ("<masked>" in rel)
            b = int(it["bytes"]) if str(it["bytes"]).isdigit() else 0
            if masked:
                key = (1, 0, 0, -b, ident)
            else:
                top = rel.split("/")[0]
                deep = 0 if "/" not in rel else 1
                key = (0, -self.top_bytes.get(top, 0), deep, -b, ident)
            seq.append((key, ident))
        seq.sort()
        return [ident for _, ident in seq]

    # ---------- ENG-13 落档 ----------

    def tsv_open_append(self, path, header):
        """按 id 去重追加。返回 (fh, 已有 id 集合, 是否新文件)。"""
        exists = os.path.isfile(path)
        seen = set()
        if exists:
            lines = read_tsv_lines(path)
            for ln in lines[1:]:
                if ln.startswith("#") or ln == "":
                    continue
                cols = ln.split("\t")
                if cols and cols[0]:
                    seen.add(cols[0])
            with io.open(path, "r", encoding="utf-8", newline="") as fh:
                old = fh.read()
            need_nl = old != "" and not old.endswith("\n")
        else:
            need_nl = False
        fh = io.open(path, "a", encoding="utf-8", newline="")
        if not exists:
            fh.write("\t".join(header) + "\n")
        elif need_nl:
            fh.write("\n")
        return fh, seen, not exists

    def eng13_archive(self, delete_ids):
        """任何删除之前: items.tsv、第一层 ls 存档、大文件 rehash.tsv、df。"""
        os.makedirs(self.out_dir, exist_ok=True)
        # df before
        self.df_before = self.capture_df()
        # items.tsv: 本轮将执行 delete 的条目（pid-skip 等已剔除）
        items_path = os.path.join(self.out_dir, "items.tsv")
        fh, seen, fresh = self.tsv_open_append(items_path,
                                               ["id", "path", "bytes", "mtime", "sha256"])
        try:
            added = 0
            for ident in delete_ids:
                if ident in seen:
                    continue
                it = self.items[ident]
                fh.write("\t".join([ident, it["rel"], str(it["bytes"]),
                                    it.get("mtime", "-"), it.get("sha256", "-")]) + "\n")
                added += 1
        finally:
            fh.close()
        self.p("ENG-13: items.tsv %s（追加 %d 行，已有 %d 行）"
               % ("新建" if fresh else "续写", added, len(seen)))
        # 第一层条目 ls 存档
        ls_fail = 0
        for ident in delete_ids:
            it = self.items[ident]
            rel = it["rel"]
            if "/" in rel or it.get("shape") == "1":
                continue
            ls_path = os.path.join(self.out_dir, "ls-d1-%s.txt" % ident)
            try:
                proc = subprocess.run(["ls", "-la", "-b", "--", rel], cwd=self.home,
                                      capture_output=True, encoding="utf-8", errors="replace", timeout=120)
                body = self.mask(proc.stdout)
                if proc.returncode != 0:
                    raise RuntimeError(proc.stderr.strip()[:200])
                with io.open(ls_path, "w", encoding="utf-8", newline="") as ofh:
                    ofh.write("# id=%s rel=%s\n" % (ident, rel))
                    ofh.write(body)
                    if not body.endswith("\n"):
                        ofh.write("\n")
            except FileNotFoundError:
                if self.allow_missing_tools:
                    self.warnings.append("ls 不可用（L1_ALLOW_MISSING_TOOLS=1），跳过 id=%s 的 ls 存档" % ident)
                    ls_fail += 1
                else:
                    self.fatal.append("ls 不可用，无法做 ENG-13 ls 存档（停止）")
                    return False
            except Exception as exc:  # noqa: BLE001
                self.warnings.append("ls 存档失败 id=%s: %r" % (ident, exc))
                ls_fail += 1
        if ls_fail:
            self.warnings.append("ls 存档失败 %d 条（不阻断，详见警告）" % ls_fail)
        # 大文件 rehash
        rehash_path = os.path.join(self.out_dir, "rehash.tsv")
        fh, seen_r, fresh_r = self.tsv_open_append(rehash_path,
                                                   ["id", "path", "bytes", "sha256_now"])
        rehashed, rehash_fail = 0, 0
        try:
            for ident in delete_ids:
                it = self.items[ident]
                if it["kind"] != "f" or ident in seen_r:
                    continue
                big = str(it["bytes"]).isdigit() and int(it["bytes"]) > BIG_FILE
                nosha = it.get("sha256") == "-"
                if not (big or nosha):
                    continue
                ap = self.abs_path(it["rel"])
                try:
                    h = hashlib.sha256()
                    with io.open(ap, "rb") as bfh:
                        while True:
                            chunk = bfh.read(1024 * 1024)
                            if not chunk:
                                break
                            h.update(chunk)
                    fh.write("\t".join([ident, it["rel"], str(it["bytes"]), h.hexdigest()]) + "\n")
                    rehashed += 1
                except Exception as exc:  # noqa: BLE001
                    it["result"] = R_SKIP
                    it["detail"] = "现算 sha256 失败，保守跳过: %r" % exc
                    rehash_fail += 1
        finally:
            fh.close()
        self.p("ENG-13: rehash.tsv %s（现算 %d 个，失败转跳过 %d 个）" % ("新建" if fresh_r else "续写", rehashed, rehash_fail))
        return True

    def capture_df(self):
        try:
            proc = subprocess.run(["df", "-k", self.home], capture_output=True,
                                  encoding="utf-8", errors="replace", timeout=60)
            return proc.stdout
        except Exception as exc:  # noqa: BLE001
            self.warnings.append("df 失败: %r" % exc)
            return "(df 失败: %r)" % exc

    # ---------- 动作 ----------

    def do_move(self, ident):
        it = self.items[ident]
        rel, tgt = it["rel"], it["target"]
        ap, at = self.abs_path(rel), self.abs_path(tgt)
        if not os.path.exists(ap) and not os.path.islink(ap):
            it["result"] = R_SKIP
            it["detail"] = "源已不存在"
            return
        if os.path.exists(at) or os.path.islink(at):
            it["result"] = R_REFUSED
            it["detail"] = "目标已存在: %s" % self.sanitize(tgt)
            return
        # 目标不得落在任何待删条目子树内
        for ident2, it2 in self.items.items():
            if it2["action"] == "delete":
                d = posixpath.normpath(it2["rel"])
                t = posixpath.normpath(tgt)
                if t == d or t.startswith(d + "/"):
                    it["result"] = R_REFUSED
                    it["detail"] = "move 目标落在待删子树内: %s" % self.sanitize(it2["rel"])
                    return
        parent = os.path.dirname(at)
        if parent and not os.path.isdir(parent):
            os.makedirs(parent, exist_ok=True)
        shutil.move(ap, at)
        # 核对
        want_b = int(it["bytes"]) if str(it["bytes"]).isdigit() else None
        if it["kind"] == "f":
            got = os.path.getsize(at)
            if want_b is not None and got != want_b:
                it["result"] = R_FAILED
                it["detail"] = "已移动但字节数不符: 清单 %s 目标 %d" % (it["bytes"], got)
                return
        else:
            want_f, want_b2 = self.trie_query(rel)
            got_f, err = self.count_files_fs(at)
            got_b = 0
            for dirpath, dirnames, filenames in os.walk(at, followlinks=False):
                dirnames[:] = [d for d in dirnames if not os.path.islink(os.path.join(dirpath, d))]
                for name in filenames:
                    fp = os.path.join(dirpath, name)
                    try:
                        st = os.lstat(fp)
                        if stat.S_ISREG(st.st_mode):
                            got_b += st.st_size
                    except Exception:
                        pass
            if err or got_f != want_f or (want_b2 and got_b != want_b2):
                it["result"] = R_FAILED
                it["detail"] = "已移动但核对不符: 清单 f=%d b=%s，目标 f=%d b=%d%s" % (
                    want_f, it["bytes"], got_f, got_b, "（" + err + "）" if err else "")
                return
        it["result"] = R_OK
        it["detail"] = "moved → %s" % self.sanitize(tgt)

    @staticmethod
    def _rmtree_onerror(func, path, exc_info):
        """rmtree 出错时: 常见原因是只读位（Windows 下 git 对象文件带只读位），
        清掉只读位重试一次；再失败则抛出，由上层记 FAILED。"""
        import errno
        exc = exc_info[1]
        if isinstance(exc, (PermissionError, OSError)) and getattr(exc, "errno", None) in (
                errno.EACCES, errno.EPERM, 1311):
            os.chmod(path, 0o700)
            func(path)
            return
        raise exc

    def do_delete(self, ident):
        it = self.items[ident]
        rel = it["rel"]
        ap = self.abs_path(rel)
        if not os.path.exists(ap) and not os.path.islink(ap):
            it["result"] = R_SKIP
            it["detail"] = "已不存在（可能由上层条目一并处置）"
            return
        if it["kind"] == "d" and not os.path.islink(ap):
            shutil.rmtree(ap, onerror=self._rmtree_onerror)
        else:
            os.remove(ap)
        if os.path.exists(ap) or os.path.islink(ap):
            it["result"] = R_FAILED
            it["detail"] = "删除后仍存在"
            return
        it["result"] = R_OK
        it["detail"] = it["detail"] or "deleted"

    # ---------- 汇总 ----------

    def bump(self, ident):
        it = self.items[ident]
        b = int(it["bytes"]) if str(it["bytes"]).isdigit() else 0
        rel = it["rel"]
        if "<masked>" not in rel and "/" not in rel:
            b = self.top_bytes.get(rel.split("/")[0], b)
        slot = self.results.setdefault(it["action"], {})
        cur = slot.setdefault(it["result"] or R_SKIP, [0, 0])
        cur[0] += 1
        cur[1] += b

    def summary_lines(self):
        out = []
        out.append("L1 清理执行汇总")
        out.append("时间: %s  模式: %s" % (time.strftime("%Y-%m-%d %H:%M:%S"), self.mode))
        out.append("manifest: %s" % self.mask(os.path.abspath(self.manifest_path)))
        out.append("plan: %s" % self.mask(os.path.abspath(self.plan_path)))
        out.append("manifest 行 %d（坏行 %d）；plan 条目 %d" % (len(self.manifest), self.manifest_bad_rows, len(self.plan)))
        out.append("")
        out.append("按 action × result 的条目数与字节数（第一层条目按子树合计计）：")
        out.append("%-8s %-9s %10s %14s" % ("action", "result", "条目", "字节"))
        for action in ("move", "delete", "ask", "keep"):
            slot = self.results.get(action)
            if not slot:
                continue
            for result in ("ok", "skip", "refused", "changed", "failed"):
                if result in slot:
                    c, b = slot[result]
                    out.append("%-8s %-9s %10d %14d" % (action, result, c, b))
        out.append("")
        n_refused = sum(v[0] for a in self.results.values() for k, v in a.items() if k == R_REFUSED)
        n_changed = sum(v[0] for a in self.results.values() for k, v in a.items() if k == R_CHANGED)
        n_failed = sum(v[0] for a in self.results.values() for k, v in a.items() if k == R_FAILED)
        out.append("refused=%d changed=%d failed=%d fatal=%d" % (n_refused, n_changed, n_failed, len(self.fatal)))
        for w in self.warnings:
            out.append("WARN: %s" % self.sanitize(w))
        if self.df_before:
            out.append("")
            out.append("df 前（家目录替换为 ~）:")
            out.extend("  " + l for l in self.mask(self.df_before).rstrip("\n").split("\n"))
        if self.df_after:
            out.append("")
            out.append("df 后（家目录替换为 ~）:")
            out.extend("  " + l for l in self.mask(self.df_after).rstrip("\n").split("\n"))
        out.append("")
        out.append("耗时 %.1f 秒" % (time.time() - self.t_start))
        return out

    # ---------- 主流程 ----------

    def run(self):
        self.p("l1_apply.py 启动: mode=%s" % self.mode)
        self.p("家目录: ~（绝对路径不打印）")
        if not self.load_manifest():
            self.dump_fatal()
            return 2
        if not self.load_plan():
            self.dump_fatal()
            return 2
        self.build_trie()
        self.prepare_items()
        self.p("plan 条目 %d: delete=%d move=%d ask=%d keep=%d refused=%d" % (
            len(self.plan),
            sum(1 for i in self.items.values() if i["action"] == "delete"),
            sum(1 for i in self.items.values() if i["action"] == "move"),
            sum(1 for i in self.items.values() if i["action"] == "ask"),
            sum(1 for i in self.items.values() if i["action"] == "keep"),
            sum(1 for i in self.items.values() if i.get("result") == R_REFUSED)))

        # 预检 1: 门禁进程
        self.check_gate_procs()
        if self.fatal:
            self.dump_fatal()
            return 2

        # 待处置绝对路径集合（delete/move 源）
        abs_targets = []
        for it in self.items.values():
            if it["action"] in ("delete", "move") and it.get("result") != R_REFUSED:
                abs_targets.append(self.abs_path(it["rel"]))

        # 预检 2: 占用与挂载
        holders, mounts_hit = self.check_holders(abs_targets)
        if holders or mounts_hit:
            for pid, label, target, a in holders[:40]:
                self.fatal.append("路径被进程占用: pid=%s %s -> %s（属于待处置 %s）"
                                  % (pid, label, self.sanitize(target), self.sanitize(self.rel_of(a))))
            for m, a in mounts_hit[:20]:
                self.fatal.append("挂载点落在待处置路径内: %s（属于待处置 %s）"
                                  % (self.sanitize(m), self.sanitize(self.rel_of(a))))
        if self.fatal:
            self.dump_fatal()
            return 2
        unreadable = getattr(self, "proc_unreadable", 0)
        if unreadable:
            self.warnings.append("/proc 链接 %d 个读不了（权限），已跳过" % unreadable)
        self.p("预检: 占用检查通过（/proc 链接读不了 %d 个）" % unreadable)

        # 预检 3: CHANGED
        self.check_changed()
        n_changed = sum(1 for i in self.items.values() if i.get("result") == R_CHANGED)
        self.p("预检: CHANGED %d 条（逐条跳过，不停机）" % n_changed)

        # 预检 4: git
        self.check_git_trees()
        if self.fatal:
            self.dump_fatal()
            return 2
        self.p("预检: git 工作树检查通过")

        # 预检 5: pid 文件
        self.check_pid_files()

        move_ids = self.build_order("move")
        delete_ids = self.build_order("delete")
        self.p("执行序: move %d 条，delete %d 条（第一层条目按子树字节从大到小）" % (len(move_ids), len(delete_ids)))

        if self.mode == "dry-run":
            self.p("")
            self.p("=== dry-run: 以下为将执行的动作（不写任何东西） ===")
            for ident in move_ids:
                it = self.items[ident]
                self.p("  MOVE %-9s %-40s -> %s [%s]" % (ident, self.sanitize(it["rel"]), self.sanitize(it.get("target", "")), it.get("result") or "planned"))
            for ident in delete_ids:
                it = self.items[ident]
                self.p("  DEL  %-9s %-40s [%s]" % (ident, self.sanitize(it["rel"]), it.get("result") or "planned"))
            self.df_before = self.capture_df()
            for ident in self.items:
                self.bump(ident)
            for line in self.summary_lines():
                self.p(line)
            return 1 if (n_changed or any(i.get("result") == R_REFUSED for i in self.items.values())) else 0

        # apply: ENG-13 落档（任何删除之前）
        ok = self.eng13_archive([i for i in delete_ids if self.items[i].get("result") is None])
        if not ok or self.fatal:
            self.dump_fatal()
            return 2
        # delete_ids 中预检阶段已定 result 的（refused/changed/skip）不再执行

        self.p("")
        self.p("=== apply: 开始动作 ===")
        for ident in move_ids:
            it = self.items[ident]
            if it.get("result") is not None:
                continue
            try:
                self.do_move(ident)
            except Exception as exc:  # noqa: BLE001
                it["result"] = R_FAILED
                it["detail"] = "异常: %r" % exc
            self.p("  MOVE %-9s %-6s %s" % (ident, it["result"], self.sanitize(it["detail"])[:120]))
        for ident in delete_ids:
            it = self.items[ident]
            if it.get("result") is not None:
                continue
            try:
                self.do_delete(ident)
            except Exception as exc:  # noqa: BLE001
                it["result"] = R_FAILED
                it["detail"] = "异常: %r" % exc
            self.p("  DEL  %-9s %-6s %s" % (ident, it["result"], self.sanitize(it["detail"])[:120]))

        self.df_after = self.capture_df()

        # 写 executed.tsv
        executed_path = os.path.join(self.out_dir, "executed.tsv")
        fh, _, fresh = self.tsv_open_append(executed_path,
                                            ["id", "path", "action", "result", "detail"])
        try:
            if fresh:
                fh.write("# --- run %s mode=%s ---\n" % (time.strftime("%Y-%m-%dT%H:%M:%S"), self.mode))
            for ident in sorted(self.items, key=lambda x: int(x) if x.isdigit() else 0):
                it = self.items[ident]
                fh.write("\t".join([ident, it["rel"], it["action"],
                                    it.get("result") or R_SKIP,
                                    self.sanitize(it.get("detail", ""))]) + "\n")
        finally:
            fh.close()

        # 写 summary.txt（覆盖为本轮最新）
        for ident in self.items:
            self.bump(ident)
        summary_path = os.path.join(self.out_dir, "summary.txt")
        with io.open(summary_path, "w", encoding="utf-8", newline="") as ofh:
            ofh.write("\n".join(self.summary_lines()).rstrip("\n") + "\n")

        self.p("")
        self.p("=== 结果 ===")
        for line in self.summary_lines():
            self.p(line)
        bad = any(i.get("result") in (R_REFUSED, R_CHANGED, R_FAILED) for i in self.items.values())
        return 1 if bad else 0

    def rel_of(self, abs_p):
        """把绝对路径转回相对家目录（用于打印）。"""
        try:
            r = os.path.relpath(abs_p, self.home)
            return r.replace(os.sep, "/")
        except Exception:
            return "~/" + self.sanitize(abs_p)

    def dump_fatal(self):
        self.p("")
        self.p("!!! 整体停机（未做任何动作）:")
        for f in self.fatal:
            self.p("  FATAL: %s" % f)
        for w in self.warnings:
            self.p("  WARN: %s" % w)


def main(argv):
    if len(argv) < 4 or len(argv) > 5:
        sys.stderr.write("用法: python3 -B l1_apply.py <manifest.tsv> <l1-plan.tsv> dry-run|apply [家目录]\n")
        return 2
    manifest_path, plan_path, mode = argv[1], argv[2], argv[3]
    if mode not in ("dry-run", "apply"):
        sys.stderr.write("第三个参数必须是 dry-run 或 apply\n")
        return 2
    if len(argv) == 5:
        home = argv[4]
    else:
        home = os.environ.get("L1_HOME") or os.path.expanduser("~")
    if not os.path.isdir(home):
        sys.stderr.write("家目录不存在: %r\n" % home)
        return 2
    runner = Runner(manifest_path, plan_path, mode, home)
    try:
        return runner.run()
    except SystemExit:
        raise
    except Exception:
        import traceback
        sys.stdout.write(runner.mask(traceback.format_exc()) + "\n")
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
