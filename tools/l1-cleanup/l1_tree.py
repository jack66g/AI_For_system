# -*- coding: utf-8 -*-
# 2026-12-15, the lead: directory tree of the build machine home directory after
# the cleanup, for the lead to annotate. Only names, counts and sizes.
# Hidden entries at depth 1 are skipped except three; nothing below a ".git"
# is listed; a prefix in COLLAPSE is shown only to the given number of levels
# below itself. Output TSV: depth, path, own files, all files, bytes.
#   python3 -B l1_tree.py
import os
import sys

H = os.path.expanduser("~")
LIST_HIDDEN = {".b7-2-gen", ".occ", ".aikernel"}
COLLAPSE = {
    "aikernel-repo-alpha11": 0, "aik-gui/freeze-build/freeze": 0, "aik-gui/wt/wt-gov02": 0,
    "linux-6.18.66": 0, "linux-k2": 0, "linux-6.18.66-vanilla": 0, "snap": 0,
    "w7i-rootfs": 1, "p55-poc": 1, "k2": 2, "sme": 1, "corpus": 1, "k0": 1, "k1": 1,
    "aik-gui": 3, "k10-evidence": 1, "lt-vm": 0, "aikernel-longterm": 1, "aikernel-longterm": 1,
    "k3-evidence": 1, "k4-evidence": 1, "k8-evidence": 1, "k9-evidence": 1, "k11-evidence": 1,
    "k3e-final": 1, "k3e-hp-k64": 1, "b7-1-build": 1, "w73-backup": 1, "accept": 1, ".occ": 1, ".aikernel": 1,
}
rows = []
direct = {}
root_files = []


def cut(rel):
    best = None
    for pre, n in COLLAPSE.items():
        if rel == pre or rel.startswith(pre + "/"):
            if best is None or len(pre) > len(best[0]):
                best = (pre, n)
    if best is None:
        return False
    return rel != best[0] and rel.count("/") - best[0].count("/") >= best[1]


def walk(path, rel, depth):
    n = b = 0
    own = 0
    try:
        names = sorted(os.listdir(path))
    except OSError:
        return 0, 0
    for name in names:
        if depth == 1 and name.startswith(".") and name not in LIST_HIDDEN:
            continue
        if name == ".git":
            continue
        full = os.path.join(path, name)
        r = (rel + "/" + name) if rel else name
        try:
            st = os.lstat(full)
        except OSError:
            continue
        import stat as S
        if S.S_ISDIR(st.st_mode):
            if cut(r):
                # collapsed: count everything below without listing
                for d, _, fs in os.walk(full):
                    for f in fs:
                        try:
                            b += os.lstat(os.path.join(d, f)).st_size
                            n += 1
                        except OSError:
                            pass
                rows.append((dcount(r), r, -1, -1, -1))
            else:
                sf, sb = walk(full, r, depth + 1)
                n += sf
                b += sb
        elif S.S_ISREG(st.st_mode):
            own += 1
            n += 1
            b += st.st_size
            if depth == 1:
                root_files.append((name, st.st_size))
    rows.append((dcount(rel) if rel else 0, rel or ".", own, n, b))
    direct[rel or "."] = own
    return n, b


def dcount(rel):
    return rel.count("/") + 1


walk(H, "", 1)
rows.sort(key=lambda r: r[1])
for depth, rel, own, n, b in rows:
    print("%d\t%s\t%d\t%d\t%d" % (depth, rel, own, n, b))
for name, size in sorted(root_files):
    print("F\t%s\t%d" % (name, size))
