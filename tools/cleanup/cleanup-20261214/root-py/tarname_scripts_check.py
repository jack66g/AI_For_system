# -*- coding: utf-8 -*-
"""Final pre-delete guard: search 'tools2-20261213.tar' by bytes in
governance/**/*.sh|*.py|*.pyw|*.bat|*.cmd|*.ps1|*.json|*.md5|*.sha256 and
gui-refresh/accept/** same extensions. Junction-safe. Read-only.
"""
import os, sys, fnmatch

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
TERM = "tools2-20261213.tar"
EXTS = (".sh", ".py", ".pyw", ".bat", ".cmd", ".ps1", ".json", ".md5", ".sha256", ".cfg", ".ini", ".toml", ".yaml", ".yml")
MAX_FILE = 50 * 1024 * 1024

PRUNE_NAMES = {"bak", "artifacts", ".ssh", ".gnupg"}
PRUNE_RELS = {
    "gui-refresh/accept/bin",
    "gui-refresh/accept/secrets-0012",
    "gui-refresh/accept/x11dev/downloads",
    "gui-refresh/accept/r3-polish",
    "gui-refresh/accept/cleanup-20261214",
}
KEY_PATTERNS = ["id_*", "*.pem", "*key*", "*token*", "*secret*"]
REPARSE_ATTR = 0x400
ROOTS = ["governance", "gui-refresh/accept"]


def rel_of(p):
    return os.path.relpath(p, WORK).replace("\\", "/")


def is_key_name(name):
    low = name.lower()
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def main():
    needle = TERM.encode("utf-8")
    hits = []
    scanned = 0
    for root in ROOTS:
        for dirpath, dirnames, filenames in os.walk(os.path.join(WORK, root), topdown=True, followlinks=False):
            keep = []
            for d in list(dirnames):
                child_rel = rel_of(os.path.join(dirpath, d))
                try:
                    st = os.lstat(os.path.join(dirpath, d))
                except OSError:
                    continue
                if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
                    continue
                if d in PRUNE_NAMES or child_rel in PRUNE_RELS or "wt-gui-refresh" in child_rel.split("/"):
                    continue
                keep.append(d)
            dirnames[:] = keep
            for fn in sorted(filenames):
                if os.path.splitext(fn)[1].lower() not in EXTS:
                    continue
                if is_key_name(fn):
                    continue
                ap = os.path.join(dirpath, fn)
                try:
                    if os.path.getsize(ap) > MAX_FILE:
                        continue
                    data = open(ap, "rb").read()
                except OSError:
                    continue
                scanned += 1
                if needle in data.lower():
                    hits.append(rel_of(ap))
    print("files scanned:", scanned)
    print("hits:", len(hits))
    for h in hits:
        print("  HIT", h)


if __name__ == "__main__":
    sys.exit(main())
