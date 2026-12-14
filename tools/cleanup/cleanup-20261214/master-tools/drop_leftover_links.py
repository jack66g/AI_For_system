# -*- coding: utf-8 -*-
# 2026-12-15, the lead: the executor kept every symlink (363), but 288 of them
# sit inside clone folders whose real files were deleted and are now broken
# leftovers. Remove those; the repo checkouts, the protected delivery folders
# and governance fixtures keep theirs.
#   python -I -B -X utf8 drop_leftover_links.py <root> <files.tsv> <execute: yes|no>
import io
import os
import sys

root, listing = sys.argv[1:3]
do = len(sys.argv) > 3 and sys.argv[3] == "yes"
PROTECT = ("archive-cleanup-20261214", "archive-cleanup-20261214-review", "archive-cleanup-20261214-landing",
           "bin", "cleanup-20261214", "iso-run-20261214", "promo-video-20261214", "promo-video-20261214-review",
           "secrets-0012", "tree-index-20261214")
n = 0
with io.open(listing, encoding="utf-8") as f:
    next(f)
    for line in f:
        p, b, m, s, k = line.rstrip("\n").split("\t")
        if k != "l":
            continue
        if p.startswith("AIKernel/") or p.startswith("work/wt-gui-refresh/"):
            continue
        parts = p.split("/")
        if len(parts) >= 4 and parts[0:3] == ["work", "gui-refresh", "accept"] and parts[3] in PROTECT:
            continue
        fp = os.path.join(root, *parts)
        if not os.path.islink(fp):
            print("not a link on disk, skipped:", p)
            continue
        if do:
            os.remove(fp)
        n += 1
print("leftover symlinks", n, "executed" if do else "list-only")
