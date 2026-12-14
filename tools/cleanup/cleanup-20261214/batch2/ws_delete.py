# -*- coding: utf-8 -*-
"""ws_delete.py — workspace cleanup batch 2: per-row deletion with assertions.

Usage: python -I -B -X utf8 ws_delete.py <rescue_root> [apply]
       (without 'apply' it only rehearses: runs every assertion, deletes nothing)

Reads ws-decide.tsv (rows with judgment a/b/c/d/e). For every row:
  1. relpath must not be inside a forbidden zone and must not match a
     secret-like name pattern;
  2. realpath must resolve inside the rescue root;
  3. current size must match the decided size;
  4. sha256 is recomputed and must match the decided hash;
  5. for dirs (e): must be truly empty at removal time.
Then removes with os.remove/os.rmdir one row at a time, appending to
ws-deleted.tsv. Afterwards an iterative bottom-up sweep removes empty shell
dirs inside allowed areas only, recording each as judgment e.
"""
import os
import re
import sys
import json
import stat
import glob
import time
import fnmatch
import hashlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(sys.argv[1])
LONG = "\\\\?\\" + ROOT
APPLY = len(sys.argv) > 2 and sys.argv[2] == "apply"

ZONES = (
    "archive",
    "attic",
    "artifacts/archive",
    "work/p3-tmp",
    "work/p4-scratch",
    "work/review-fuzz",
)
EMPTY_EXTRA = ("~",)
BAK_ROOTS = ("work/gui-refresh/accept", "work/governance")
MAIN_AUDIT = "work/governance/temp-audit.md"
FORBIDDEN = (
    "work/wt-gui-refresh",
    "AIKernel",
    "artifacts/candidates",
    "work/142",
    "work/refactor",
    MAIN_AUDIT,
    "work/gui-refresh/accept/bin",
    "work/gui-refresh/accept/secrets-0012",
    "work/gui-refresh/accept/x11dev/downloads",
    "HANDOFF-2026-12-05.md",
)
KEPT_GLOB = (
    "work/gui-refresh/accept/cleanup-20261214",
    "work/gui-refresh/accept/archive-cleanup-20261214",
    "work/gui-refresh/accept/_verify/lead-gov-landing",
    "work/gui-refresh/accept/_verify/lead-dispatch",
    "work/gui-refresh/accept/iso-run-20261214",
    "work/gui-refresh/accept/promo-video-20261214",
    "work/gui-refresh/accept/tree-index-20261214",
    "work/gui-refresh/accept/bench-probe-fix2",
    "work/gui-refresh/accept/r2-batch-*",
    "work/gui-refresh/accept/r3-polish*",
    "work/governance/round2-prep",
    "work/governance/engineering-rules",
    "work/governance/workspace-endstate",
)
DEFER_PREFIXES = ("work/gui-refresh/accept/r3-polish",)
GUARD_NAMES = (".ssh", ".gnupg", "id_*", "*.pem", "*token*", "*secret*")
BAK_DIR_NAMES = ("bak", "_bak")

kept_dirs = set()
for pat in KEPT_GLOB:
    if "*" in pat or "?" in pat:
        for d in glob.glob(os.path.join(ROOT, pat.replace("/", "\\"))):
            kept_dirs.add(os.path.relpath(d, ROOT).replace("\\", "/"))
    elif os.path.exists(os.path.join(LONG, pat.replace("/", "\\"))):
        kept_dirs.add(pat)

ROOT_NC = os.path.normcase(LONG)


def forbidden(rel):
    return any(rel == f or rel.startswith(f + "/") for f in FORBIDDEN)


def guard_name(base):
    return any(fnmatch.fnmatch(base, p) for p in GUARD_NAMES)


def kept_of(rel):
    return any(rel == k or rel.startswith(k + "/") for k in kept_dirs)


def in_zone(rel):
    return any(rel == z or rel.startswith(z + "/") for z in ZONES)


def in_tilde(rel):
    return any(rel == e or rel.startswith(e + "/") for e in EMPTY_EXTRA)


def under_bak_dir(rel):
    return any(p in BAK_DIR_NAMES for p in rel.split("/")[:-1])


def empty_allowed(rel):
    if in_zone(rel) or in_tilde(rel):
        return True
    if kept_of(rel):
        return False
    if rel.startswith("work/gui-refresh/accept/") or rel.startswith("work/governance/"):
        base = rel.rsplit("/", 1)[-1]
        if base in BAK_DIR_NAMES or fnmatch.fnmatch(base, "*.bak") or fnmatch.fnmatch(base, "*.bakbin") or under_bak_dir(rel):
            return True
    return False


def lp(rel):
    return os.path.join(LONG, rel.replace("/", "\\"))


def sha256_of(longpath):
    h = hashlib.sha256()
    with open(longpath, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def zone_of(rel):
    for z in ZONES:
        if rel == z or rel.startswith(z + "/"):
            return z
    if in_tilde(rel):
        return "~"
    if rel.startswith("work/governance/") or rel.startswith("work/gui-refresh/accept/"):
        if "temp-audit" in rel.rsplit("/", 1)[-1].lower():
            return "temp-audit-copies"
        return "bak-pattern"
    return "other"


if APPLY:
    LOG_PATH = os.path.join(SCRIPT_DIR, "ws-deleted.tsv")
    if not os.path.exists(LOG_PATH) or os.path.getsize(LOG_PATH) == 0:
        with open(LOG_PATH, "w", encoding="utf-8", newline="\n") as f:
            f.write("relpath\tbytes\tsha256\tjudgment\ttime\n")
    del_log = open(LOG_PATH, "a", encoding="utf-8", newline="\n")
else:
    del_log = open(os.path.join(SCRIPT_DIR, "ws-deleted-rehearsal.tsv"), "w",
                   encoding="utf-8", newline="\n")
    del_log.write("relpath\tbytes\tsha256\tjudgment\ttime\n")

now = lambda: time.strftime("%Y-%m-%dT%H:%M:%S")
deleted = []
failures = []
deferred = []
n_attempt = 0
n_dir_rows = 0

rows = []
with open(os.path.join(SCRIPT_DIR, "ws-decide.tsv"), "r", encoding="utf-8") as f:
    header = f.readline()
    for line in f:
        parts = line.rstrip("\n").split("\t")
        if len(parts) >= 5:
            rows.append(parts)

for parts in rows:
    rel, size_s, j, basis, sha16 = parts[0], parts[1], parts[2], parts[3], parts[4]
    note = parts[5] if len(parts) > 5 else ""
    if j not in ("a", "b", "c", "d", "e"):
        continue
    if rel.startswith(DEFER_PREFIXES):
        deferred.append(rel)
        continue
    if j != "e":
        if guard_name(rel.rsplit("/", 1)[-1]):
            failures.append((rel, "name-guard pattern (must never delete)"))
            continue
    if forbidden(rel):
        failures.append((rel, "inside forbidden zone"))
        continue
    if rel == "" or rel.startswith("/") or ".." in rel.split("/"):
        failures.append((rel, "bad relpath"))
        continue
    n_attempt += 1
    p = lp(rel)
    if not os.path.lexists(p):
        failures.append((rel, "missing"))
        continue
    rp = os.path.normcase(os.path.realpath(p))
    if not (rp == ROOT_NC or rp.startswith(ROOT_NC + "\\")):
        failures.append((rel, "realpath outside rescue root"))
        continue
    st = os.lstat(p)
    if stat.S_ISDIR(st.st_mode):
        # empty dir row (e): assert empty, rmdir
        n_dir_rows += 1
        t = now()
        try:
            if os.listdir(p):
                failures.append((rel, "dir not empty"))
                continue
            if APPLY:
                os.rmdir(p)
            deleted.append((rel, 0, "-", "e", t))
            del_log.write("%s\t0\t-\te\t%s\n" % (rel, t))
        except OSError as e:
            failures.append((rel, "rmdir %s" % e))
        continue
    if j == "e":
        failures.append((rel, "row is a file but judged e"))
        continue
    if not stat.S_ISREG(st.st_mode):
        failures.append((rel, "not a regular file"))
        continue
    if st.st_size != int(size_s):
        failures.append((rel, "size changed: %d != %s" % (st.st_size, size_s)))
        continue
    try:
        cur = sha256_of(p)
    except OSError as e:
        failures.append((rel, "hash %s" % e))
        continue
    if cur[:16] != sha16:
        failures.append((rel, "sha256 changed: %s != %s" % (cur[:16], sha16)))
        continue
    try:
        t = now()
        if APPLY:
            os.remove(p)
        deleted.append((rel, st.st_size, cur, j, t))
        del_log.write("%s\t%d\t%s\t%s\t%s\n" % (rel, st.st_size, cur, j, t))
    except OSError as e:
        failures.append((rel, "remove %s" % e))
        continue
    if len(deleted) % 200 == 0:
        sys.stderr.write("progress: %d deleted\n" % len(deleted))

del_log.flush()

# ---------- bottom-up empty shell sweep (single recursive pass) ----------
sweep = []


def sweep_dir(d_long, d_rel):
    """Recurse (read-only) into children; rmdir children and self when empty
    and allowed. Returns nothing; records removals."""
    try:
        entries = list(os.scandir(d_long))
    except OSError:
        return
    for ent in entries:
        try:
            st = ent.stat(follow_symlinks=False)
        except OSError:
            continue
        if getattr(st, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            continue
        rel = d_rel + "/" + ent.name if d_rel else ent.name
        if ent.is_dir(follow_symlinks=False) and not forbidden(rel):
            sweep_dir(os.path.join(LONG, rel.replace("/", "\\")), rel)
    if not d_rel or not empty_allowed(d_rel):
        return
    try:
        if os.listdir(d_long):
            return
        os.rmdir(d_long)
        sweep.append(d_rel)
        del_log.write("%s\t0\t-\te\t%s\n" % (d_rel, now()))
    except OSError as e:
        failures.append((d_rel, "sweep rmdir %s" % e))


if APPLY:
    for start in list(ZONES) + list(EMPTY_EXTRA) + list(BAK_ROOTS):
        if os.path.exists(lp(start)):
            sweep_dir(lp(start), start)
    del_log.flush()

del_log.close()

# ---------- stats ----------
zsum = {}
for rel, size, _sha, j, _t in deleted:
    z = zone_of(rel)
    s = zsum.setdefault(z, dict(count=0, bytes=0))
    s["count"] += 1
    s["bytes"] += size
jsum = {}
for rel, size, _sha, j, _t in deleted:
    s = jsum.setdefault(j, dict(count=0, bytes=0))
    s["count"] += 1
    s["bytes"] += size

mode = "APPLY" if APPLY else "REHEARSAL"
out = dict(mode=mode, attempt=n_attempt, deleted=len(deleted),
           deleted_bytes=sum(d[1] for d in deleted), dir_rows=n_dir_rows,
           sweep_dirs=len(sweep), failures=failures[:60], n_failures=len(failures),
           deferred=len(deferred), deferred_sample=deferred[:20],
           by_zone=zsum, by_judgment=jsum)
with open(os.path.join(SCRIPT_DIR, "ws-deletestats.json"), "w", encoding="utf-8", newline="\n") as f:
    json.dump(out, f, ensure_ascii=False, indent=1)
print(json.dumps(dict(mode=mode, attempt=n_attempt, deleted=len(deleted),
                      deleted_bytes=sum(d[1] for d in deleted), sweep_dirs=len(sweep),
                      n_failures=len(failures), deferred=len(deferred),
                      by_zone=zsum, by_judgment=jsum,
                      first_failures=failures[:10]), ensure_ascii=False, indent=1))
