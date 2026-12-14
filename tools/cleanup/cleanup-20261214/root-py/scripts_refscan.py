# -*- coding: utf-8 -*-
"""SUPPLEMENTARY (beyond work-order scope, read-only):
scan tool scripts (*.py *.sh *.pyw *.bat *.cmd *.ps1) under governance/** and
gui-refresh/accept/** for mentions of the three temp-dir names, to verify the
governance claim of "~4 live references in tool scripts".

Exclusions as usual: bak/, artifacts/, .ssh/.gnupg, accept/bin/,
accept/secrets-0012/, accept/x11dev/downloads/, accept/r3-polish/,
accept/cleanup-20261214/, any wt-gui-refresh component, all junction/symlink
dirs, key-like filenames. Output: refs-scripts-side.tsv
"""
import os, sys, fnmatch

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "refs-scripts-side.tsv")
TERMS = ["p3-tmp", "p4-scratch", "review-fuzz"]
EXTS = {".py", ".sh", ".pyw", ".bat", ".cmd", ".ps1"}
MAX_FILE = 20 * 1024 * 1024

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


def prune_all(dirpath, dirnames):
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


def read_text(path_abs):
    with open(path_abs, "rb") as f:
        data = f.read()
    for codec in ("utf-8", "gbk", "latin-1"):
        try:
            return data.decode(codec)
        except UnicodeDecodeError:
            continue
    return data.decode("latin-1", errors="replace")


def is_key_name(name):
    low = name.lower()
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def main():
    rows = []
    scanned = 0
    for root in ROOTS:
        for dirpath, dirnames, filenames in os.walk(os.path.join(WORK, root), topdown=True, followlinks=False):
            prune_all(dirpath, dirnames)
            for fn in sorted(filenames):
                ext = os.path.splitext(fn)[1].lower()
                if ext not in EXTS:
                    continue
                if is_key_name(fn):
                    continue
                ap = os.path.join(dirpath, fn)
                rel = rel_of(ap)
                try:
                    if os.path.getsize(ap) > MAX_FILE:
                        continue
                except OSError:
                    continue
                scanned += 1
                text = read_text(ap)
                for lineno, line in enumerate(text.splitlines(), 1):
                    low = line.lower()
                    for term in TERMS:
                        if term in low:
                            rows.append((term, rel, lineno, line.replace("\t", " ").strip()[:200]))
                            break
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("match\tfile\tline\tcontext\n")
        for term, rel, lineno, ctx in rows:
            f.write(f"{term}\t{rel}\t{lineno}\t{ctx}\n")
    print("script files scanned:", scanned)
    print("matches:", len(rows))
    from collections import Counter
    print("by term:", dict(Counter(r[0] for r in rows)))


if __name__ == "__main__":
    sys.exit(main())
