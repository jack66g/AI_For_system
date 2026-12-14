# -*- coding: utf-8 -*-
"""l1disk-3 第 3 步核对脚本（只读）。
输入：
  logs/raw-b1..4.txt  —— 构建机逐树改动/未跟踪文件的 sha256 与字节数（l1m 读回，已打码）
  accept/_stage/*/changes.md5, combined.md5 —— 各批交付清单
  accept/commits-t3j/*/tree.md5, commits-t3l/*/tree.md5, commits-t3m/*/tree.md5 —— 入库清单
  共享树对象库（git show 9608742:<path>，只读）
输出：
  held.tsv（逐文件：树/路径/树上sha/字节/分支有无/分支sha/结论/冻结件核对/备注）
  not-held.tsv（分支无此路径 且 冻结件也无：树/路径/字节）
  logs/compare-summary.txt（读数）
"""
import hashlib
import io
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ACCEPT = os.path.dirname(os.path.dirname(HERE))          # .../accept
WT = os.path.normpath(os.path.join(ACCEPT, os.pardir, os.pardir, "wt-gui-refresh"))
BRANCH_REF = "9608742"
LOGS = os.path.join(HERE, "logs")
STAGE = os.path.join(ACCEPT, "_stage")
COMMIT_DIRS = [os.path.join(ACCEPT, "commits-t3j"),
               os.path.join(ACCEPT, "commits-t3l"),
               os.path.join(ACCEPT, "commits-t3m")]
ART_SUFFIX = ("/occ", "/aipd", "/aistreamd")

SHA_RE = re.compile(r"^(\\?)?([0-9a-f]{64})  (.*)$")
SIZE_RE = re.compile(r"^(\d+) (.*)$")


def unescape(p):
    """sha256sum/md5sum 转义名还原（行首反斜杠模式）。"""
    if not p.startswith("\\"):
        return p
    out, i = [], 0
    body = p[1:]
    while i < len(body):
        c = body[i]
        if c == "\\" and i + 3 < len(body) and body[i + 1] in "01234567":
            out.append(chr(int(body[i + 1:i + 4], 8)))
            i += 4
        else:
            out.append(c)
            i += 1
    return "".join(out)


def parse_raw():
    """解析四段读回文件 → ({tree: {path: sha}}, {tree: {path: size}})。"""
    shas, sizes = {}, {}
    cur_sha_tree, cur_size_tree = None, None
    for b in ("raw-b1.txt", "raw-b2.txt", "raw-b3.txt", "raw-b4.txt"):
        with io.open(os.path.join(LOGS, b), "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                line = line.rstrip("\n")
                if line.startswith("== "):
                    tag = line[3:]
                    if tag.endswith(".sha"):
                        cur_sha_tree = tag[:-4]
                    elif tag.endswith(".size"):
                        cur_size_tree = tag[:-5]
                    continue
                m = SHA_RE.match(line)
                if m and cur_sha_tree:
                    esc, sha, p = m.group(1), m.group(2), m.group(3)
                    if esc:
                        p = unescape(p)
                    shas.setdefault(cur_sha_tree, {})[p] = sha
                    continue
                m = SIZE_RE.match(line)
                if m and cur_size_tree:
                    p2 = unescape(m.group(2)) if m.group(2).startswith("\\") else m.group(2)
                    sizes.setdefault(cur_size_tree, {})[p2] = int(m.group(1))
    return shas, sizes


def load_frozen_paths():
    """冻结件路径并集：_stage 清单 + commits-t3j/l/m 的 tree.md5。"""
    held = set()
    n_files = 0
    for pat in ("changes.md5", "combined.md5"):
        d = os.path.join(STAGE, "*")
        import glob
        for f in sorted(glob.glob(os.path.join(d, pat))):
            n_files += 1
            with io.open(f, "r", encoding="utf-8", errors="replace") as fh:
                for line in fh:
                    segs = [s for s in line.rstrip("\n").split("  ") if s != ""]
                    if len(segs) >= 2:
                        p = unescape(segs[-1]).replace("\\", "/")
                        held.add(p)
    import glob
    for d in COMMIT_DIRS:
        for f in sorted(glob.glob(os.path.join(d, "*", "tree.md5"))):
            n_files += 1
            with io.open(f, "r", encoding="utf-8", errors="replace") as fh:
                for line in fh:
                    segs = [s for s in line.rstrip("\n").split("  ") if s != ""]
                    if len(segs) >= 2:
                        p = unescape(segs[-1]).replace("\\", "/")
                        held.add(p)
    return held, n_files


_branch_cache = {}


def branch_sha(path):
    """分支 9608742 上该路径的字节 sha256；无此路径返回 None；读失败返回 FAIL:<原因>。"""
    if path in _branch_cache:
        return _branch_cache[path]
    try:
        r = subprocess.run(["git", "-C", WT, "--no-optional-locks", "show",
                            "%s:%s" % (BRANCH_REF, path)],
                           capture_output=True, timeout=120)
    except Exception as e:  # 超时等
        res = "FAIL:%s" % e.__class__.__name__
        _branch_cache[path] = res
        return res
    if r.returncode != 0:
        err = r.stderr.decode("utf-8", "replace")
        if "does not exist" in err or "exists on disk, but not in" in err or "path" in err.lower():
            res = None  # 分支无此路径
        else:
            res = "FAIL:git-show rc=%d" % r.returncode
        _branch_cache[path] = res
        return res
    res = hashlib.sha256(r.stdout).hexdigest()
    _branch_cache[path] = res
    return res


def main():
    shas, sizes = parse_raw()
    frozen, n_manifest = load_frozen_paths()
    rows = []
    missing_size = 0
    for tree in sorted(shas):
        for path in sorted(shas[tree]):
            sha = shas[tree][path]
            size = sizes.get(tree, {}).get(path)
            if size is None:
                missing_size += 1
                size = -1
            bsha = branch_sha(path)
            if bsha is None:
                verdict = "分支无此路径"
                bsha_out = "-"
            elif isinstance(bsha, str) and bsha.startswith("FAIL"):
                verdict = "分支读失败"
                bsha_out = bsha
            elif bsha == sha:
                verdict = "分支同字节"
                bsha_out = bsha
            else:
                verdict = "分支有新字节"
                bsha_out = bsha
            frozen_state = "不适用"
            if verdict in ("分支有新字节", "分支无此路径"):
                frozen_state = "冻结件有此路径" if path in frozen else "冻结件也无"
            art = "是" if path.replace("\\", "/").endswith(ART_SUFFIX) else ""
            rows.append((tree, path, sha, size, bsha_out, verdict, frozen_state, art))

    with io.open(os.path.join(HERE, "held.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("tree\tpath\ttree_sha256\tsize_bytes\tbranch_sha256\tverdict\tfrozen_check\tbuild_artifact\n")
        for r in rows:
            f.write("\t".join(str(x) for x in r) + "\n")

    not_held = [r for r in rows if r[5] == "分支无此路径" and r[6] == "冻结件也无"]
    with io.open(os.path.join(HERE, "not-held.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("tree\tpath\tsize_bytes\tbuild_artifact\n")
        for r in not_held:
            f.write("%s\t%s\t%d\t%s\n" % (r[0], r[1], r[3], r[7]))

    n_files = len(rows)
    cnt = {}
    for r in rows:
        cnt[r[5]] = cnt.get(r[5], 0) + 1
    nh_bytes = sum(r[3] for r in not_held)
    with io.open(os.path.join(LOGS, "compare-summary.txt"), "w", encoding="utf-8", newline="\n") as s:
        s.write("trees covered: %d\n" % len(shas))
        s.write("manifest files loaded: %d\n" % n_manifest)
        s.write("frozen paths union: %d\n" % len(frozen))
        s.write("per-file rows: %d\n" % n_files)
        for k in ("分支同字节", "分支有新字节", "分支无此路径", "分支读失败"):
            s.write("%s: %d\n" % (k, cnt.get(k, 0)))
        s.write("not-held rows (no path on branch, not in frozen manifests): %d\n" % len(not_held))
        s.write("not-held bytes total: %d\n" % nh_bytes)
        s.write("branch sha cache unique paths: %d\n" % len(_branch_cache))
        s.write("rows missing size entry: %d\n" % missing_size)
        fails = [p for p, v in _branch_cache.items() if isinstance(v, str) and v.startswith("FAIL")]
        s.write("branch read failures: %d %s\n" % (len(fails), fails[:5]))
    print("rows=%d same=%d new=%d nopath=%d fail=%d not-held=%d bytes=%d" %
          (n_files, cnt.get("分支同字节", 0), cnt.get("分支有新字节", 0),
           cnt.get("分支无此路径", 0), cnt.get("分支读失败", 0), len(not_held), nh_bytes))


if __name__ == "__main__":
    sys.exit(main())
