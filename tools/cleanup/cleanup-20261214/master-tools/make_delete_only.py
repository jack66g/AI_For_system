# -*- coding: utf-8 -*-
# 2026-12-15, the lead: derive the delete-only plan from the merged plan.
# The user asked for the deletions first: moves and restores become keep
# (reason prefixed "deferred-"), and the paths named on the command line
# become keep as well (reason prefixed "lead-hold-"). Nothing else changes.
#   python -I -B -X utf8 make_delete_only.py <merged plan dir> <out plan dir> <held path>...
import io
import os
import shutil
import sys

src, dst = sys.argv[1:3]
held = set(sys.argv[3:])
os.makedirs(dst, exist_ok=True)
counts = {}
with io.open(os.path.join(src, "all-decide.tsv"), encoding="utf-8", newline="") as f, \
        io.open(os.path.join(dst, "all-decide.tsv"), "w", encoding="utf-8", newline="\n") as g:
    header = f.readline()
    cols = header.rstrip("\r\n").split("\t")
    ip, ia, ir = cols.index("path"), cols.index("action"), cols.index("reason")
    g.write(header)
    for line in f:
        p = line.rstrip("\r\n").split("\t")
        a = p[ia]
        if a in ("move", "restore"):
            p[ia] = "keep"
            p[ir] = "deferred-" + a + ":" + p[ir]
            a = "keep"
        elif a == "delete" and p[ip] in held:
            p[ia] = "keep"
            p[ir] = "lead-hold:" + p[ir]
            a = "keep"
        counts[a] = counts.get(a, 0) + 1
        g.write("\t".join(p) + "\n")
shutil.copyfile(os.path.join(src, "empty-dirs-merged.txt"), os.path.join(dst, "empty-dirs-merged.txt"))
for k in sorted(counts):
    print(k, counts[k])
