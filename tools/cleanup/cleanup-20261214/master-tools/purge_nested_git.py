# -*- coding: utf-8 -*-
# 2026-12-15, the lead: robust removal of nested ".git" folders left in clone
# copies (they contain read-only files and sometimes dangling links, so walk
# and unlink one entry at a time). Only folders whose other entries are empty
# or symlinks are considered. Never touches AIKernel/.git, wt-gui-refresh/.git
# or the protected delivery folders.
#   python -I -B -X utf8 purge_nested_git.py <root> <execute: yes|no>
import os
import stat
import sys

root = os.path.abspath(sys.argv[1])
do = len(sys.argv) > 2 and sys.argv[2] == "yes"
PROTECT = ("archive-cleanup-20261214", "archive-cleanup-20261214-review", "archive-cleanup-20261214-landing",
           "bin", "cleanup-20261214", "iso-run-20261214", "promo-video-20261214", "promo-video-20261214-review",
           "secrets-0012", "tree-index-20261214")


def blocked(rel):
    parts = rel.split("/")
    if parts[0] == "AIKernel":
        return True
    if len(parts) >= 2 and parts[0] == "work" and parts[1] == "wt-gui-refresh":
        return True
    if len(parts) >= 4 and parts[0:3] == ["work", "gui-refresh", "accept"] and parts[3] in PROTECT:
        return True
    return False


def purge(p):
    for d, dirs, files in os.walk(p, topdown=False, followlinks=False):
        for f in files:
            fp = os.path.join(d, f)
            try:
                os.chmod(fp, stat.S_IWRITE)
            except OSError:
                pass
            os.remove(fp)
        for x in dirs:
            dp = os.path.join(d, x)
            if os.path.islink(dp):
                os.remove(dp)
            else:
                os.rmdir(dp)
    os.rmdir(p)


gits = []
for d, dirs, files in os.walk(root, followlinks=False):
    rel = os.path.relpath(d, root).replace("\\", "/")
    if rel != "." and blocked(rel):
        dirs[:] = []
        continue
    if rel != "." and "/.git" in ("/" + rel):
        dirs[:] = []
        continue
    if ".git" in dirs:
        gits.append(rel + "/.git" if rel != "." else ".git")
        dirs[:] = [x for x in dirs if x != ".git"]

removed = kept = 0
for g in gits:
    gp = os.path.join(root, *g.split("/"))
    par = os.path.dirname(gp)
    others = [x for x in os.listdir(par) if x != ".git"]
    # other entries that are not symlinks count as real content
    real = [x for x in others if not os.path.islink(os.path.join(par, x))]
    if real:
        kept += 1
        print("kept:", g, "->", real[:4])
        continue
    if do:
        try:
            purge(gp)
            removed += 1
        except OSError as e:
            print("could not remove", g, type(e).__name__, e)
    else:
        removed += 1
print("nested .git:", len(gits), "removed", removed, "kept", kept)
if do:
    # sweep empty folders, and folders holding only symlinks that are broken
    changed = True
    sweeps = 0
    while changed:
        changed = False
        for d, dirs, files in os.walk(root, topdown=False, followlinks=False):
            rel = os.path.relpath(d, root).replace("\\", "/")
            if rel == "." or blocked(rel):
                continue
            try:
                entries = os.listdir(d)
            except OSError:
                continue
            bad = True
            for x in entries:
                p = os.path.join(d, x)
                if not os.path.islink(p):
                    bad = False
                    break
                if os.path.exists(p):
                    bad = False
                    break
            if bad:
                for x in entries:
                    try:
                        os.remove(os.path.join(d, x))
                    except OSError:
                        pass
                try:
                    os.rmdir(d)
                    sweeps += 1
                    changed = True
                except OSError:
                    pass
    print("empty or dangling-only folders removed", sweeps)
