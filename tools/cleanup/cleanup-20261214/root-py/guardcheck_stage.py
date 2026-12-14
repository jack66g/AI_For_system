# -*- coding: utf-8 -*-
"""SUPPLEMENTARY guard before deleting stage bundles (read-only).

The work order's reference check for B2 covers only accept md/txt/tsv. As an
extra safety net (conservative), search governance md/tsv/txt too; ANY hit
(including pure inventory enumeration rows) vetoes deletion.

Search terms: basenames of the currently deletable stage candidates.
Output: guard-stage-refs.tsv (term, file, line, context) + summary print.
"""
import os, sys, re, fnmatch

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "guard-stage-refs.tsv")
TERMS = ["gov01-20261213.tar", "tools2-20261213.tar"]
EXTS = (".md", ".tsv", ".txt")
MAX_FILE = 50 * 1024 * 1024

PRUNE_NAMES = {"bak", "artifacts", ".ssh", ".gnupg"}
KEY_PATTERNS = ["id_*", "*.pem", "*key*", "*token*", "*secret*"]
REPARSE_ATTR = 0x400
SECRET_RE = re.compile(r"\bsk-[A-Za-z0-9]{16,}|-----BEGIN|PRIVATE KEY\b")


def rel_of(p):
    return os.path.relpath(p, WORK).replace("\\", "/")


def is_key_name(name):
    low = name.lower()
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def main():
    rows = []
    scanned = 0
    root = os.path.join(WORK, "governance")
    for dirpath, dirnames, filenames in os.walk(root, topdown=True, followlinks=False):
        # junction + name prune
        keep = []
        for d in list(dirnames):
            try:
                st = os.lstat(os.path.join(dirpath, d))
            except OSError:
                continue
            if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
                continue
            if d in PRUNE_NAMES:
                continue
            keep.append(d)
        dirnames[:] = keep
        for fn in sorted(filenames):
            if os.path.splitext(fn)[1].lower() not in EXTS:
                continue
            if fn == "temp-audit.md" or is_key_name(fn):
                continue
            ap = os.path.join(dirpath, fn)
            rel = rel_of(ap)
            try:
                if os.path.getsize(ap) > MAX_FILE:
                    continue
                data = open(ap, "rb").read()
            except OSError:
                continue
            scanned += 1
            low = data.lower()
            for term in TERMS:
                if term.encode("utf-8") not in low and term.encode("gbk") not in low:
                    continue
                text = None
                for codec in ("utf-8", "gbk", "latin-1"):
                    try:
                        text = data.decode(codec)
                        break
                    except UnicodeDecodeError:
                        continue
                if text is None:
                    text = data.decode("latin-1", errors="replace")
                for lineno, line in enumerate(text.splitlines(), 1):
                    if term in line.lower():
                        ctx = line.replace("\t", " ").strip()[:200]
                        if SECRET_RE.search(ctx):
                            ctx = "[REDACTED-LINE]"
                        rows.append((term, rel, lineno, ctx))
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("term\tfile\tline\tcontext\n")
        for term, rel, lineno, ctx in rows:
            f.write(f"{term}\t{rel}\t{lineno}\t{ctx}\n")
    print("governance text files scanned:", scanned)
    print("hits:", len(rows))
    from collections import Counter
    print("by term:", dict(Counter(r[0] for r in rows)))
    for r in rows[:10]:
        print("  HIT", r[1] + ":" + str(r[2]), "|", r[3][:120])


if __name__ == "__main__":
    sys.exit(main())
