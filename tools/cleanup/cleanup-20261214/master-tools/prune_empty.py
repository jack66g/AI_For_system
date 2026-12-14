# -*- coding: utf-8 -*-
# 2026-12-15, the lead: the executor removed the directories its plan knew
# would become empty; directories that held only sub-directories were left as
# empty shells. Remove every directory that is really empty, bottom-up, except
# inside the two repository checkouts, inside any .git, and inside the
# protected list. Nothing but empty directories is touched.
#   python -I -B -X utf8 prune_empty.py <root>
import os
import sys

root = os.path.abspath(sys.argv[1])
SKIP = ("AIKernel", os.path.join("work", "wt-gui-refresh"))
PROTECT = ("archive-cleanup-20261214", "archive-cleanup-20261214-review", "archive-cleanup-20261214-landing",
           "bin", "cleanup-20261214", "iso-run-20261214", "promo-video-20261214", "promo-video-20261214-review",
           "secrets-0012", "tree-index-20261214")
removed = 0
for d, _, _ in os.walk(root, topdown=False, followlinks=False):
    rel = os.path.relpath(d, root).replace("\\", "/")
    if rel == ".":
        continue
    head = rel.split("/", 1)[0]
    if head in SKIP or "/.git" in ("/" + rel):
        continue
    parts = rel.split("/")
    if len(parts) >= 4 and parts[0:3] == ["work", "gui-refresh", "accept"] and parts[3] in PROTECT:
        continue
    try:
        if not os.listdir(d):
            os.rmdir(d)
            removed += 1
    except OSError:
        pass
print("empty directories removed", removed)
