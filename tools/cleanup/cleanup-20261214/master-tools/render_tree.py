# -*- coding: utf-8 -*-
# 2026-12-15, the lead: print the directory tree of the workspace inventory as
# compact lines for the lead to annotate: relative path, own files, all files
# below, size. A prefix listed in LIMIT is shown only to the given depth
# (counted below the prefix); ".git" internals are never shown.
#   python -I -B -X utf8 render_tree.py <out dir of ws_inventory.py> <root name> [prefix=depth ...]
import io
import os
import sys

out, root = sys.argv[1], sys.argv[2]
limit = {}
for a in sys.argv[3:]:
    p, d = a.rsplit("=", 1)
    limit[p] = int(d)
dirs = {}
files = {}
with io.open(os.path.join(out, "dirs.tsv"), encoding="utf-8") as f:
    next(f)
    for line in f:
        p, nf, nd, b, nw, g = line.rstrip("\n").split("\t")
        if p != ".":
            dirs[p] = (int(nf), int(nd), int(b), g)
with io.open(os.path.join(out, "files.tsv"), encoding="utf-8") as f:
    next(f)
    for line in f:
        p, b, m, s, k = line.rstrip("\n").split("\t")
        files[p] = int(b)


def size(b):
    if b >= 1000000000:
        return "%.1fG" % (b / 1e9)
    if b >= 1000000:
        return "%.0fM" % (b / 1e6)
    if b >= 1000:
        return "%.0fK" % (b / 1e3)
    return "%dB" % b


def depth_of(p):
    return 0 if p == "." else p.count("/") + 1


def under(p, q):
    return p == q or p.startswith(q + "/")


# own files = files whose parent directory is exactly p
own = {}
direct = {}
for p, b in files.items():
    par = p.rsplit("/", 1)[0] if "/" in p else "."
    own[par] = own.get(par, 0) + 1
    direct[par] = direct.get(par, 0) + b
children = {}
for p in dirs:
    if p == ".":
        continue
    par = p.rsplit("/", 1)[0] if "/" in p else "."
    children.setdefault(par, []).append(p)
root_direct = [(p, b) for p, b in files.items() if "/" not in p]


def cut(p):
    for q, d in limit.items():
        if under(p, q) and depth_of(p) - depth_of(q) >= d and p != q:
            return True
    return False


lines = []


def walk(p, prefix, last):
    name = root if p == "." else (p.rsplit("/", 1)[1] if "/" in p else p)
    if p == ".":
        nf, nd, b = sum(v[0] for v in dirs.values()), sum(v[1] for v in dirs.values()), sum(v[2] for v in dirs.values())
    else:
        nf, nd, b, _g = dirs[p]
    tag = ""
    if p != "." and cut(p):
        tag = "  [更深层不展开]"
    lines.append("%s%s/  (%d/%d) %s%s" % (prefix, name, own.get(p, 0), nf, size(b), tag))
    fl = sorted((q, bb) for q, bb in root_direct if p == ".") if p == "." else []
    here = sorted((q, bb) for q, bb in files.items() if ("/" not in q) == (p == ".") and (p == "." or q.startswith(p + "/")) and q.rsplit("/", 1)[0] == p)
    if p != "." and len(here) > 10:
        lines.append("%s    · … 共 %d 个文件" % (prefix, len(here)))
    else:
        for q, bb in here:
            lines.append("%s    · %s  %s" % (prefix, q.rsplit("/", 1)[1], size(bb)))
    if p != "." and cut(p):
        return
    kids = sorted(children.get(p, []))
    for i, c in enumerate(kids):
        walk(c, prefix + ("    " if last else "│   "), i == len(kids) - 1)


walk(".", "", True)
sys.stdout.write("\n".join(lines) + "\n")
