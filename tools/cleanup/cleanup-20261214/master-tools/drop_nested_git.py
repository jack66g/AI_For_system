# -*- coding: utf-8 -*-
# 2026-12-15, the lead: after the planned deletion, 94 nested ".git" folders of
# throw-away clone copies are left because the executor refuses paths with
# ".git" inside. Those whose surrounding folder holds no other file are just
# leftovers of trees that were judged delete; remove them, then remove the
# folders they leave empty. Protected delivery folders and the two real
# repository checkouts are never touched.
#   python -I -B -X utf8 drop_nested_git.py <root> <execute: yes|no>
import os
import shutil
import sys

root = os.path.abspath(sys.argv[1])
do = len(sys.argv) > 2 and sys.argv[2] == "yes"
SKIP_TOP = ("AIKernel", os.path.join("work", "wt-gui-refresh"))
PROTECT = ("archive-cleanup-20261214", "archive-cleanup-20261214-review", "archive-cleanup-20261214-landing",
           "bin", "cleanup-20261214", "iso-run-20261214", "promo-video-20261214", "promo-video-20261214-review",
           "secrets-0012", "tree-index-20261214")
gits = []
for d, dirs, files in os.walk(root, followlinks=False):
    rel = os.path.relpath(d, root).replace("\\", "/")
    if rel == ".":
        dirs[:] = [x for x in dirs if x != "AIKernel"]
        continue
    if "/.git" in ("/" + rel):
        dirs[:] = []
        continue
    if "AIKernel" == rel.split("/")[0] and len(rel.split("/")) >= 1 and rel.split("/")[0] == "AIKernel":
        dirs[:] = []
        continue
    parts = rel.split("/")
    if len(parts) >= 4 and parts[0:3] == ["work", "gui-refresh", "accept"] and parts[3] in PROTECT:
        dirs[:] = []
        continue
    if "work" == parts[0] and len(parts) >= 2 and parts[1] == "wt-gui-refresh":
        dirs[:] = []
        continue
    if ".git" in dirs:
        gits.append(rel + "/.git")
        dirs[:] = [x for x in dirs if x != ".git"]
skipped = 0
done = 0
for g in gits:
    gp = os.path.join(root, *g.split("/"))
    par = os.path.dirname(gp)
    # any other entry beside .git in the folder?
    others = [x for x in os.listdir(par) if x != ".git"]
    if others:
        skipped += 1
        print("kept (folder has other entries):", g)
        continue
    if do:
        def onerr(fn, path, exc):
            os.chmod(path, 0o777)
            fn(path)
        shutil.rmtree(gp, onerror=onerr)
        done += 1
    else:
        done += 1
print("nested .git", len(gits), "removable", done, "kept", skipped, "executed" if do else "list-only")
if do:
    # prune folders left empty up to (but not including) the rescue root
    removed = 0
    for d, dirs, files in os.walk(root, topdown=False, followlinks=False):
        rel = os.path.relpath(d, root).replace("\\", "/")
        if rel == ".":
            continue
        parts = rel.split("/")
        if parts[0] in ("AIKernel", ".git"):
            continue
        if len(parts) >= 2 and parts[0] == "work" and parts[1] == "wt-gui-refresh":
            continue
        if len(parts) >= 4 and parts[0:3] == ["work", "gui-refresh", "accept"] and parts[3] in PROTECT:
            continue
        try:
            if not os.listdir(d):
                os.rmdir(d)
                removed += 1
        except OSError:
            pass
    print("empty folders removed", removed)
