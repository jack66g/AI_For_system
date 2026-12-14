# -*- coding: utf-8 -*-
"""Read-only uniqueness probe: for a handful of files in the three temp dirs,
look for same-name-and-size copies under governance/** and gui-refresh/accept/**
(junction-safe, metadata only + hash only when name and size both match).
"""
import os, sys, hashlib, fnmatch

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
KEY_PATTERNS = ["id_*", "*.pem", "*key*", "*token*", "*secret*"]
PRUNE_NAMES = {"bak", "artifacts", ".ssh", ".gnupg"}
PRUNE_RELS = {
    "gui-refresh/accept/bin",
    "gui-refresh/accept/secrets-0012",
    "gui-refresh/accept/x11dev/downloads",
    "gui-refresh/accept/r3-polish",
    "gui-refresh/accept/cleanup-20261214",
    "gui-refresh/p3-tmp",
    "gui-refresh/p4-scratch",
    "gui-refresh/review-fuzz",
    "p3-tmp", "p4-scratch", "review-fuzz",
}
REPARSE_ATTR = 0x400
ROOTS = ["governance", "gui-refresh/accept"]

TARGETS = {
    "report.md": 17004,          # p3-tmp/deliver/report.md
    "wrap.diff": 109260,         # p3-tmp/deliver/wrap.diff
    "allowlist.txt": 4686,       # p3-tmp/deliver/allowlist.txt
    "tests-Makefile.diff": 1072, # p3-tmp/deliver/tests-Makefile.diff
    "review-workspace.diff": 90902,  # p3-tmp top level
    "adv_engine.c": 23741,       # review-fuzz
    "fuzz_driver.c": 3324,       # review-fuzz
    "stubs.c": 1620,             # review-fuzz
    "gen_seeds.py": 10829,       # review-fuzz
    "run_fuzz.py": 8332,         # review-fuzz
    "run_fuzz2.py": 11890,       # review-fuzz
    "shell.c.diff": 14889,       # p4-scratch/diffout
    "wallpaper_pick.c.diff": 11579,  # p4-scratch/diffout
}


def rel_of(p):
    return os.path.relpath(p, WORK).replace("\\", "/")


def is_key_name(name):
    low = name.lower()
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def sha16(ap):
    h = hashlib.sha256()
    with open(ap, "rb") as f:
        while True:
            c = f.read(1024 * 1024)
            if not c:
                break
            h.update(c)
    return h.hexdigest()[:16]


def main():
    hits = {name: [] for name in TARGETS}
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
                if d in PRUNE_NAMES or child_rel in PRUNE_RELS:
                    continue
                keep.append(d)
            dirnames[:] = keep
            for fn in filenames:
                if fn in TARGETS and not is_key_name(fn):
                    ap = os.path.join(dirpath, fn)
                    try:
                        if os.path.getsize(ap) == TARGETS[fn]:
                            hits[fn].append(rel_of(ap))
                    except OSError:
                        pass
    for name, size in TARGETS.items():
        others = [h for h in hits[name]]  # all same-name-same-size under scan roots
        print(f"{name} ({size}B): {len(others)} same-name-same-size hits under governance+accept")
        for h in others[:5]:
            print("   ", h)


if __name__ == "__main__":
    sys.exit(main())
