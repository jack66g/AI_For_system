#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
# Inventories for the "nothing is lost" rule (governance task book, section 5.2):
#
#   make      walk a tree and write one line per file: path, bytes, sha256, mtime
#   reconcile compare a "before" inventory with an "after" inventory by content
#
# usage:
#   inventory.py make <root> <out.tsv> [--exclude <glob> ...]
#   inventory.py reconcile <before.tsv> <after.tsv> [--map <moves.tsv>]
#
# reconcile answers one question: does every file of the before inventory still exist, somewhere,
# with the same bytes?  A file is identified by its sha256.  Paths are reported, not trusted:
# a file whose bytes are found under another path is "moved", bytes that are not found at all
# are "lost".  With --map (two columns: old path, new path) a move is accepted only when the
# mapped path holds the same bytes; the same bytes turning up somewhere else is then reported.
# Exit status 0 when the inventories reconcile (same number of files, no lost bytes, no
# unexpected paths), 1 otherwise.
#
# Key-named files are never inventoried: nothing under .ssh, .gnupg, .aws, .kube, and no file
# whose name looks like a key, a token or a credential.  They are counted, by name only, and
# reported on the standard output, so that a move plan can say "left in place on purpose".
import fnmatch
import hashlib
import os
import re
import sys

KEY_DIRS = {".ssh", ".gnupg", ".aws", ".kube", ".docker", ".password-store", ".netrc"}
KEY_NAME = re.compile(r"(^id_(rsa|dsa|ecdsa|ed25519)|\.(pem|key|p12|pfx|kdbx)$|(^|[._-])(token|secret|credential|password)"
                      r"([._-]|$)|authorized_keys|known_hosts|\.netrc|_key\.)", re.I)
COLUMNS = ("path", "bytes", "sha256", "mtime")


def is_key(rel):
    parts = rel.replace("\\", "/").split("/")
    if any(part in KEY_DIRS for part in parts[:-1]) or parts[-1] in KEY_DIRS:
        return True
    return bool(KEY_NAME.search(parts[-1]))


def make(root, out, excludes):
    rows, skipped = [], 0
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d != ".git")
        for name in sorted(files):
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            if any(fnmatch.fnmatch(rel, pattern) or fnmatch.fnmatch(name, pattern) for pattern in excludes):
                continue
            if is_key(rel):
                skipped += 1          # counted by name only: never opened, never hashed
                continue
            if os.path.islink(path):
                continue
            data = open(path, "rb").read()
            import time
            rows.append((rel, str(len(data)), hashlib.sha256(data).hexdigest(),
                         time.strftime("%Y-%m-%d %H:%M", time.localtime(os.path.getmtime(path)))))
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(COLUMNS) + "\n")
        for row in rows:
            f.write("\t".join(row) + "\n")
    print("%s: %d files inventoried, %d key-named files left out (by name only)" % (out, len(rows), skipped))
    return 0


def load(path):
    rows = {}
    with open(path, encoding="utf-8") as f:
        header = f.readline().rstrip("\n").split("\t")
        index = {name: header.index(name) for name in ("path", "sha256")}
        for line in f:
            if line.strip():
                cells = line.rstrip("\n").split("\t")
                rows[cells[index["path"]]] = cells[index["sha256"]]
    return rows


def reconcile(before_path, after_path, map_path):
    before, after = load(before_path), load(after_path)
    mapping = {}
    if map_path:
        for line in open(map_path, encoding="utf-8"):
            if line.strip() and not line.startswith("#"):
                old, new = line.rstrip("\n").split("\t")[:2]
                mapping[old] = new
    by_digest = {}
    for path, digest in after.items():
        by_digest.setdefault(digest, []).append(path)
    same, changed, moved, lost = [], [], [], []
    for path, digest in sorted(before.items()):
        expected = mapping.get(path, path)
        if after.get(path) == digest:
            same.append(path)
        elif after.get(expected) == digest:
            moved.append((path, expected))
        elif by_digest.get(digest):
            moved.append((path, " | ".join(by_digest[digest])))
        elif path in after or expected in after:
            changed.append((path, expected if expected in after and expected != path else path))
        else:
            lost.append(path)
    planned = {new for new in mapping.values()}
    unexpected = sorted(p for p in after if p not in before and p not in planned)
    ok = not lost and not changed and not unexpected and len(before) == len(after)
    print("before %d files, after %d files" % (len(before), len(after)))
    print("same path and bytes: %d" % len(same))
    print("moved, bytes found elsewhere: %d" % len(moved))
    print("content changed: %d" % len(changed))
    print("LOST (bytes not found anywhere): %d" % len(lost))
    print("not in before and not a planned move: %d" % len(unexpected))
    for title, items in (("moved", moved), ("changed", changed), ("LOST", [(p, "") for p in lost]),
                         ("unexpected", [(p, "") for p in unexpected])):
        for path, other in items[:20]:
            print("   %-10s %s%s" % (title, path, "  ->  " + other if other else ""))
        if len(items) > 20:
            print("   %-10s ... %d more" % (title, len(items) - 20))
    print("RECONCILED" if ok else "NOT RECONCILED")
    return 0 if ok else 1


def main(argv):
    if len(argv) >= 3 and argv[0] == "make":
        excludes = []
        rest = argv[3:]
        while "--exclude" in rest:
            i = rest.index("--exclude")
            excludes.append(rest[i + 1])
            del rest[i:i + 2]
        return make(argv[1], argv[2], excludes)
    if len(argv) >= 3 and argv[0] == "reconcile":
        map_path = argv[4] if len(argv) >= 5 and argv[3] == "--map" else None
        return reconcile(argv[1], argv[2], map_path)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
