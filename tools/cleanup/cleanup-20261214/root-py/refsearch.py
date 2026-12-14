# -*- coding: utf-8 -*-
"""Task A step 2: find references to the three temp-dir names.

Scope:
  governance/**/*.md, *.tsv
  gui-refresh/accept/**/*.md, *.tsv, *.txt
Excluded (per work order): any bak/ dir, temp-audit.md, accept/bin/,
  accept/secrets-0012/, accept/x11dev/downloads/.
Extra conservative exclusions (documented in report): accept/r3-polish/ (being
  written by another agent), accept/cleanup-20261214/ (this delivery dir).

Output: references-raw.tsv (match, file, line, context) - judgment filled later.
All paths written relative to work/.
"""
import os, sys

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "references-raw.tsv")
TERMS = ["p3-tmp", "p4-scratch", "review-fuzz"]
MAX_FILE = 50 * 1024 * 1024
SNIPPET_MAX = 200

PRUNE_NAMES = {"bak", "artifacts", ".ssh", ".gnupg"}
PRUNE_RELS = {
    "gui-refresh/accept/bin",
    "gui-refresh/accept/secrets-0012",
    "gui-refresh/accept/x11dev/downloads",
    "gui-refresh/accept/r3-polish",
    "gui-refresh/accept/cleanup-20261214",
}
ROOTS = {
    "governance": {".md", ".tsv"},
    "gui-refresh/accept": {".md", ".tsv", ".txt"},
}
REPARSE_ATTR = 0x400  # FILE_ATTRIBUTE_REPARSE_POINT: junction/symlink dirs


def prune_reparse(dirpath, dirnames, pruned_list):
    """Remove junction/symlink dirs from dirnames in place (never descend)."""
    for d in list(dirnames):
        try:
            st = os.lstat(os.path.join(dirpath, d))
        except OSError:
            dirnames.remove(d)
            continue
        if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
            pruned_list.append(os.path.relpath(os.path.join(dirpath, d), WORK).replace("\\", "/"))
            dirnames.remove(d)


def rel_of(path_abs):
    return os.path.relpath(path_abs, WORK).replace("\\", "/")


def read_text(path_abs):
    """Return (text, codec_used) trying utf-8 then gbk then latin-1."""
    with open(path_abs, "rb") as f:
        data = f.read()
    for codec in ("utf-8", "gbk", "latin-1"):
        try:
            return data.decode(codec), codec
        except UnicodeDecodeError:
            continue
    return data.decode("latin-1", errors="replace"), "latin-1-replace"


import re
SECRET_RE = re.compile(r"\bsk-[A-Za-z0-9]{16,}|-----BEGIN|PRIVATE KEY\b")


def redact(line):
    if SECRET_RE.search(line):
        return "[REDACTED-LINE]"
    return line.replace("\t", " ").strip()[:SNIPPET_MAX]


def main():
    matches = []
    scanned = 0
    skipped_big = []
    junctions_pruned = []
    for root_rel, exts in ROOTS.items():
        root_abs = os.path.join(WORK, root_rel)
        for dirpath, dirnames, filenames in os.walk(root_abs, topdown=True, followlinks=False):
            prune_reparse(dirpath, dirnames, junctions_pruned)
            keep = []
            for d in sorted(dirnames):
                child_rel = rel_of(os.path.join(dirpath, d))
                if d in PRUNE_NAMES or child_rel in PRUNE_RELS or child_rel.endswith("/downloads"):
                    continue
                keep.append(d)
            dirnames[:] = keep
            for name in sorted(filenames):
                ap = os.path.join(dirpath, name)
                rel = rel_of(ap)
                if os.path.islink(ap):
                    continue
                ext = os.path.splitext(name)[1].lower()
                if ext not in exts:
                    continue
                if name == "temp-audit.md":
                    continue
                try:
                    if os.path.getsize(ap) > MAX_FILE:
                        skipped_big.append(rel)
                        continue
                except OSError:
                    continue
                scanned += 1
                text, codec = read_text(ap)
                for lineno, line in enumerate(text.splitlines(), 1):
                    low = line.lower()
                    for term in TERMS:
                        if term in low:
                            matches.append((term, rel, lineno, redact(line), codec))
                            break  # one row per line, first matching term

    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("match\tfile\tline\tcontext\n")
        for term, rel, lineno, ctx, _codec in matches:
            f.write(f"{term}\t{rel}\t{lineno}\t{ctx}\n")

    print("files scanned:", scanned)
    print("skipped big:", skipped_big)
    print("matches:", len(matches))
    print("junctions pruned:", len(junctions_pruned))
    for j in junctions_pruned:
        print("  JUNCTION", j)
    from collections import Counter
    print("by term:", dict(Counter(m[0] for m in matches)))


if __name__ == "__main__":
    sys.exit(main())
