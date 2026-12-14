# -*- coding: utf-8 -*-
"""verify_blobhash.py — independent check that our blob sha1 matches git ls-files."""
import os
import sys
import hashlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(sys.argv[1])

m = {}
with open(os.path.join(SCRIPT_DIR, "repo-lsfiles.txt"), encoding="utf-8") as f:
    for line in f:
        a, b = line.rstrip("\n").split("\t")
        mode, sha = a.split()[:2]
        m[b] = sha

checked = ok = bad = missing = 0
for path, sha in m.items():
    if checked >= 8:
        break
    p = os.path.join(ROOT, "work", "wt-gui-refresh", path.replace("/", "\\"))
    if not os.path.isfile(p):
        missing += 1
        continue
    st = os.lstat(p)
    h = hashlib.sha1()
    h.update(b"blob %d\0" % st.st_size)
    with open(p, "rb") as f:
        for c in iter(lambda: f.read(1 << 20), b""):
            h.update(c)
    got = h.hexdigest()
    print("%s  ours=%s  git=%s  %s" % (path, got[:12], sha[:12], "OK" if got == sha else "MISMATCH"))
    ok += got == sha
    bad += got != sha
    checked += 1
print("checked=%d ok=%d bad=%d missing_from_worktree=%d" % (checked, ok, bad, missing))
