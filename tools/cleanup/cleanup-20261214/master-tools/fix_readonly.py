# -*- coding: utf-8 -*-
# 2026-12-15, the lead: the executor could not remove 126 files because git
# stores its object files read-only on Windows. Clear the read-only bit on
# exactly those files, remove them, and drop the directories they leave
# empty (only inside the rescue root, only when really empty).
#   python -I -B -X utf8 fix_readonly.py <root> <executed.tsv>
import io
import os
import stat
import sys

root, log = sys.argv[1:3]
done = failed = 0
parents = set()
with io.open(log, encoding="utf-8", newline="") as f:
    for line in f.read().split("\n"):
        p = line.rstrip("\r").split("\t")
        if len(p) < 4 or p[1] != "delete" or p[2] != "fail":
            continue
        fp = os.path.join(root, *p[0].split("/"))
        if not os.path.isfile(fp):
            continue
        try:
            os.chmod(fp, stat.S_IWRITE)
            os.remove(fp)
            done += 1
            parents.add(os.path.dirname(fp))
        except OSError as e:
            failed += 1
            print("still failing:", p[0], type(e).__name__)
removed_dirs = 0
for d in sorted(parents, key=len, reverse=True):
    cur = d
    while len(cur) > len(root) and os.path.isdir(cur):
        if os.listdir(cur):
            break
        os.rmdir(cur)
        removed_dirs += 1
        cur = os.path.dirname(cur)
print("files removed", done, "still failing", failed, "empty dirs removed", removed_dirs)
