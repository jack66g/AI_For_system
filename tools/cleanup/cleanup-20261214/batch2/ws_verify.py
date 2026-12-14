# -*- coding: utf-8 -*-
"""ws_verify.py — independently re-verify a sample of ws-decide.tsv rows.

Usage: python -I -B -X utf8 ws_verify.py <rescue_root> [sample_per_class]

For each judgment class (a/b/c/d/e) re-derives the criterion independently:
  a: recompute git blob sha1 of the file, look it up in repo-lsfiles.txt /
     repo-objects.txt, and when basis names a repo path, recompute that
     repo worktree file's blob sha1 too (must equal).
  b: recompute sha256 of the file and of the referenced live path; must match.
  c: re-check the regenerable name/dir rule.
  d: re-check temp-audit backup name rule.
  e: re-check the dir is empty.
Prints one line per sampled row and a summary. Read-only.
"""
import os
import re
import sys
import json
import stat
import random
import fnmatch
import hashlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(sys.argv[1])
LONG = "\\\\?\\" + ROOT
SAMPLE = int(sys.argv[2]) if len(sys.argv) > 2 else 12

BAK_FILE_PAT = ("*.bak", "*.bakbin", "*.before-*", "*.orig", "*.old")
RE_SO = re.compile(r"\.so(\.\d+)+$")


def lp(rel):
    return os.path.join(LONG, rel.replace("/", "\\"))


def blob_sha1(path):
    st = os.lstat(path)
    h = hashlib.sha1()
    h.update(b"blob %d\0" % st.st_size)
    with open(path, "rb") as f:
        for c in iter(lambda: f.read(1 << 20), b""):
            h.update(c)
    return h.hexdigest()


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for c in iter(lambda: f.read(1 << 20), b""):
            h.update(c)
    return h.hexdigest()


repo_blobs = set()
repo_paths = {}
with open(os.path.join(SCRIPT_DIR, "repo-lsfiles.txt"), encoding="utf-8") as f:
    for line in f:
        a, b = line.rstrip("\n").split("\t")
        meta = a.split()
        repo_blobs.add(meta[1])
        repo_paths.setdefault(meta[1], b)
with open(os.path.join(SCRIPT_DIR, "repo-objects.txt"), encoding="utf-8") as f:
    for line in f:
        p = line.split()
        if len(p) == 3 and p[1] == "blob":
            repo_blobs.add(p[0])

rows = []
with open(os.path.join(SCRIPT_DIR, "ws-decide.tsv"), encoding="utf-8") as f:
    f.readline()
    for line in f:
        rows.append(line.rstrip("\n").split("\t"))

random.seed(20261214)
byclass = {}
for r in rows:
    if r[2] in ("a", "b", "c", "d", "e"):
        byclass.setdefault(r[2], []).append(r)
pending = [r for r in rows if r[2] == "PENDING"]

results = {}
fails = []
for cls, lst in sorted(byclass.items()):
    sample = random.sample(lst, min(SAMPLE, len(lst)))
    ok = 0
    for rel, size, j, basis, sha16 in [(r[0], r[1], r[2], r[3], r[4]) for r in sample]:
        verdict = "FAIL"
        detail = ""
        try:
            if j == "a":
                bs = blob_sha1(lp(rel))
                if bs not in repo_blobs:
                    detail = "blob not in repo set"
                elif basis.startswith("repo:") and os.path.isfile(lp_root := os.path.join(ROOT, "work", "wt-gui-refresh", basis[5:].replace("/", "\\"))):
                    if blob_sha1(lp_root) != bs:
                        detail = "repo worktree file differs"
                    else:
                        verdict = "PASS"
                else:
                    verdict = "PASS"
                    detail = "matched via repo object set"
            elif j == "b":
                ref = basis[len("live:"):]
                if not os.path.isfile(lp(ref)):
                    detail = "live ref missing"
                elif sha256(lp(rel)) != sha256(lp(ref)):
                    detail = "content differs from live ref"
                else:
                    verdict = "PASS"
            elif j == "c":
                base = rel.rsplit("/", 1)[-1].lower()
                good = base.endswith((".pyc", ".pyo", ".o", ".a", ".elf")) or \
                    base.endswith(".so") or RE_SO.search(base) or \
                    ".git" in rel.split("/")[:-1] or "__pycache__" in rel.split("/")[:-1]
                verdict = "PASS" if good else "FAIL"
                if not good:
                    detail = "no regen rule matched"
            elif j == "d":
                base = rel.rsplit("/", 1)[-1]
                good = "temp-audit" in base.lower() and rel != "work/governance/temp-audit.md"
                verdict = "PASS" if good else "FAIL"
                if not good:
                    detail = "not a temp-audit backup name"
            elif j == "e":
                verdict = "PASS" if os.path.isdir(lp(rel)) and not os.listdir(lp(rel)) else "FAIL"
                if verdict == "FAIL":
                    detail = "not an empty dir"
        except OSError as e:
            detail = "os error: %s" % e
        if verdict == "PASS":
            ok += 1
        else:
            fails.append("%s %s %s" % (rel, j, detail))
        print("%s %s %s B=%s %s %s" % (verdict, j, rel, size, sha16, detail))
    results[cls] = (len(lst), len(sample), ok)

print("SUMMARY per class (total, sampled, pass): " + json.dumps(results))
print("PENDING rows: %d (bytes %s)" % (len(pending), sum(int(r[1]) for r in pending)))
print("FAILS: %d" % len(fails))
for f_ in fails[:20]:
    print("  " + f_)
