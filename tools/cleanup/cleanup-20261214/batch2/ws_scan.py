# -*- coding: utf-8 -*-
"""ws_scan.py — workspace cleanup batch 2: full inventory + per-file decision.

Usage: python -I -B -X utf8 ws_scan.py <rescue_root>

Outputs (next to this script):
  ws-decide.tsv   relpath, bytes, judgment(a/b/c/d/e/PENDING), basis, sha256_16, note
  ws-scanstats.json  counts/bytes per judgment + zone

Read-only: this script deletes nothing. All output paths are relative to the
rescue root. Reparse points (junctions/symlinks) are never descended or read.
"""
import os
import re
import sys
import json
import stat
import glob
import fnmatch
import hashlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(sys.argv[1])
LONG = "\\\\?\\" + ROOT

ZONES = (
    "archive",
    "attic",
    "artifacts/archive",
    "work/p3-tmp",
    "work/p4-scratch",
    "work/review-fuzz",
)
EMPTY_EXTRA = ("~",)  # literal tilde dir: emptiness judged for whole subtree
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
DEFER_DELETE_PREFIXES = ("work/gui-refresh/accept/r3-polish",)
GUARD_NAMES = (".ssh", ".gnupg", "id_*", "*.pem", "*token*", "*secret*")
READGUARD_EXTRA = ("*key*",)
BAK_FILE_PAT = ("*.bak", "*.bakbin", "*.before-*", "*.orig", "*.old")
BAK_DIR_NAMES = ("bak", "_bak")
RE_SO = re.compile(r"\.so(\.\d+)+$")

kept_dirs = set()
for pat in KEPT_GLOB:
    if "*" in pat or "?" in pat:
        for d in glob.glob(os.path.join(ROOT, pat.replace("/", "\\"))):
            kept_dirs.add(os.path.relpath(d, ROOT).replace("\\", "/"))
    elif os.path.exists(os.path.join(LONG, pat.replace("/", "\\"))):
        kept_dirs.add(pat)


def forbidden(rel):
    for f in FORBIDDEN:
        if rel == f or rel.startswith(f + "/"):
            return True
    return False


def in_zone(rel):
    for z in ZONES:
        if rel == z or rel.startswith(z + "/"):
            return True
    return False


def in_empty_extra(rel):
    for e in EMPTY_EXTRA:
        if rel == e or rel.startswith(e + "/"):
            return True
    return False


def kept_of(rel):
    for k in kept_dirs:
        if rel == k or rel.startswith(k + "/"):
            return k
    return None


def is_reparse(st):
    return bool(getattr(st, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)


def guard_name(base):
    return any(fnmatch.fnmatch(base, p) for p in GUARD_NAMES)


def readguard_name(base):
    return any(fnmatch.fnmatch(base, p) for p in READGUARD_EXTRA)


def under_bak_dir(rel):
    return any(p in BAK_DIR_NAMES for p in rel.split("/")[:-1])


def bak_file_match(base):
    return any(fnmatch.fnmatch(base, p) for p in BAK_FILE_PAT)


def ta_match(rel, base):
    return ("temp-audit" in base.lower()) and rel != MAIN_AUDIT


def empty_allowed(rel):
    """May this dir be rmdir'd once empty (post-sweep)?"""
    if in_zone(rel) or in_empty_extra(rel):
        return True
    if kept_of(rel):
        return False
    if rel.startswith("work/gui-refresh/accept/") or rel.startswith("work/governance/"):
        base = rel.rsplit("/", 1)[-1]
        if base in BAK_DIR_NAMES or fnmatch.fnmatch(base, "*.bak") or fnmatch.fnmatch(base, "*.bakbin") or under_bak_dir(rel):
            return True
    return False


def regen_match(rel, base):
    low = base.lower()
    if low.endswith((".pyc", ".pyo", ".o", ".a", ".elf")):
        return True
    if low.endswith(".so") or RE_SO.search(low):
        return True
    if ".git" in rel.split("/")[:-1]:
        return "temp-clone .git"
    if "__pycache__" in rel.split("/")[:-1]:
        return "__pycache__"
    return False


def hash_file(longpath, want_blob):
    h2 = hashlib.sha256()
    h1 = hashlib.sha1()
    size = 0
    blob = None
    with open(longpath, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h2.update(chunk)
            h1.update(chunk)
            size += len(chunk)
    if want_blob:
        h1b = hashlib.sha1()
        h1b.update(b"blob %d\0" % size)
        with open(longpath, "rb") as f:
            while True:
                chunk = f.read(1 << 20)
                if not chunk:
                    break
                h1b.update(chunk)
        blob = h1b.hexdigest()
    return h2.hexdigest(), blob, size


# ---------- load repo blob hashes ----------
repo_paths = {}
repo_blobs = set()
with open(os.path.join(SCRIPT_DIR, "repo-lsfiles.txt"), "r", encoding="utf-8") as f:
    for line in f:
        parts = line.rstrip("\n").split("\t")
        if len(parts) == 2:
            meta = parts[0].split()
            if len(meta) >= 2:
                repo_blobs.add(meta[1])
                repo_paths.setdefault(meta[1], parts[1])
with open(os.path.join(SCRIPT_DIR, "repo-objects.txt"), "r", encoding="utf-8") as f:
    for line in f:
        parts = line.split()
        if len(parts) == 3 and parts[1] == "blob":
            repo_blobs.add(parts[0])

# ---------- walk ----------
rows = []
retained = {}
retained_count = 0
skipped_forbidden_files = []
empty_dirs = []
reparse_entries = []
walk_errors = []
n_files_total = 0


def walk(dir_long, dir_rel):
    global n_files_total
    try:
        entries = list(os.scandir(dir_long))
    except OSError as e:
        walk_errors.append("%s: scandir %s" % (dir_rel, e))
        return
    if len(entries) == 0 and dir_rel and empty_allowed(dir_rel):
        empty_dirs.append(dir_rel)
        return
    for ent in entries:
        try:
            st = ent.stat(follow_symlinks=False)
        except OSError as e:
            walk_errors.append("%s/%s: stat %s" % (dir_rel, ent.name, e))
            continue
        rel = dir_rel + "/" + ent.name if dir_rel else ent.name
        if is_reparse(st):
            reparse_entries.append(rel)
            continue
        if ent.is_dir(follow_symlinks=False):
            if forbidden(rel):
                continue
            walk(os.path.join(LONG, rel.replace("/", "\\")), rel)
        else:
            if forbidden(rel):
                skipped_forbidden_files.append(rel)
                continue
            n_files_total += 1
            handle_file(rel, ent.name, os.path.join(LONG, rel.replace("/", "\\")), st.st_size)


def handle_file(rel, base, longpath, size):
    global retained_count
    cand_zone = in_zone(rel)
    cand_bak = rel.startswith(BAK_ROOTS) and (under_bak_dir(rel) or bak_file_match(base))
    cand_ta = ta_match(rel, base)
    if not (cand_zone or cand_bak or cand_ta):
        # retained live file: sha256 only, kept as (b) reference
        try:
            sha, _b, _sz = hash_file(longpath, False)
            retained.setdefault(sha, rel)
            retained_count += 1
        except OSError as e:
            walk_errors.append("%s: hash %s" % (rel, e))
        return
    if guard_name(base):
        rows.append(dict(rel=rel, bytes=size, j="PENDING", basis="name-guard",
                         sha="-", note="name matches secret-like pattern; not read/hashed",
                         defer=int(rel.startswith(DEFER_DELETE_PREFIXES)), guard=True))
        return
    try:
        sha, blob, real_size = hash_file(longpath, True)
    except OSError as e:
        walk_errors.append("%s: hash %s" % (rel, e))
        rows.append(dict(rel=rel, bytes=size, j="PENDING", basis="hash-error", sha="-",
                         note="read error", defer=0, guard=False))
        return
    defer = int(rel.startswith(DEFER_DELETE_PREFIXES))
    if cand_ta:
        rows.append(dict(rel=rel, bytes=real_size, j="d", basis="temp-audit backup copy (name)",
                         sha=sha[:16], note="", defer=defer, guard=False))
        return
    rg = regen_match(rel, base)
    if rg:
        basis = rg if isinstance(rg, str) else "regenerable build artifact"
        rows.append(dict(rel=rel, bytes=real_size, j="c", basis=basis, sha=sha[:16],
                         note="", defer=defer, guard=False))
        return
    if blob and blob in repo_blobs:
        rp = repo_paths.get(blob)
        rows.append(dict(rel=rel, bytes=real_size, j="a",
                         basis=("repo:" + rp) if rp else ("repo-object:" + blob[:12]),
                         sha=sha[:16], note="", defer=defer, guard=False))
        return
    rows.append(dict(rel=rel, bytes=real_size, j="?", basis="", sha=sha, note="", defer=defer, guard=False))


walk(LONG, "")
sys.stderr.write("walk done: files=%d candidates=%d retained=%d reparse=%d empty_dirs=%d errors=%d\n" % (
    n_files_total, len(rows), retained_count, len(reparse_entries), len(empty_dirs), len(walk_errors)))

# ---------- phase 2: (b) ----------
n_b = 0
for r in rows:
    if r["j"] == "?":
        if r["sha"] and r["sha"] in retained:
            r["j"] = "b"
            r["basis"] = "live:" + retained[r["sha"]]
            r["sha"] = r["sha"][:16]
            n_b += 1
        else:
            r["sha"] = r["sha"][:16] if r["sha"] else "-"
            r["j"] = "PENDING"

bysha = {}
for r in rows:
    if r["j"] == "PENDING" and r["sha"] != "-":
        bysha.setdefault(r["sha"], []).append(r["rel"])
for r in rows:
    if r["j"] == "PENDING" and r["sha"] != "-":
        others = [p for p in bysha.get(r["sha"], ()) if p != r["rel"]]
        if others:
            r["note"] = (r["note"] + "; " if r["note"] else "") + "dup-of:" + others[0]

for r in rows:
    if r["j"] != "PENDING":
        continue
    if r["guard"] or readguard_name(r["rel"].rsplit("/", 1)[-1]):
        r["note"] = (r["note"] + "; " if r["note"] else "") + "first-line not read (name guard)"
        continue
    try:
        with open(os.path.join(LONG, r["rel"].replace("/", "\\")), "rb") as f:
            data = f.read(400)
        if b"\0" in data:
            line = "(binary)"
        else:
            lines = data.decode("utf-8", "replace").splitlines()
            line = lines[0].strip()[:100].replace("\t", " ") if lines else "(empty)"
        r["note"] = (r["note"] + "; " if r["note"] else "") + "first-line: " + line
    except OSError as e:
        r["note"] = (r["note"] + "; " if r["note"] else "") + "first-line read error"

for d in empty_dirs:
    rows.append(dict(rel=d, bytes=0, j="e", basis="empty dir", sha="-", note="",
                     defer=0, guard=False))

rows.sort(key=lambda r: r["rel"])
with open(os.path.join(SCRIPT_DIR, "ws-decide.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("relpath\tbytes\tjudgment\tbasis\tsha256_16\tnote\n")
    for r in rows:
        f.write("%s\t%d\t%s\t%s\t%s\t%s\n" % (r["rel"], r["bytes"], r["j"], r["basis"], r["sha"], r["note"]))

stats = {}
for r in rows:
    s = stats.setdefault(r["j"], dict(count=0, bytes=0))
    s["count"] += 1
    s["bytes"] += r["bytes"]
zstats = {}
for z in ZONES + EMPTY_EXTRA + BAK_ROOTS:
    zstats[z] = dict(count=0, bytes=0, deletable=0, deletable_bytes=0, pending=0, deferred=0)
for r in rows:
    for z in ZONES + EMPTY_EXTRA + BAK_ROOTS:
        if r["rel"] == z or r["rel"].startswith(z + "/"):
            zs = zstats[z]
            zs["count"] += 1
            zs["bytes"] += r["bytes"]
            if r["j"] in ("a", "b", "c", "d", "e"):
                if r["defer"]:
                    zs["deferred"] += 1
                else:
                    zs["deletable"] += 1
                    zs["deletable_bytes"] += r["bytes"]
            if r["j"] == "PENDING":
                zs["pending"] += 1
            break
out = dict(files_total=n_files_total, rows=len(rows), retained_hashed=retained_count,
           reparse=len(reparse_entries), empty_dirs=len(empty_dirs),
           skipped_forbidden_files=skipped_forbidden_files,
           kept_dirs=sorted(kept_dirs), walk_errors=walk_errors[:80],
           by_judgment=stats, by_zone=zstats, reparse_sample=reparse_entries[:30])
with open(os.path.join(SCRIPT_DIR, "ws-scanstats.json"), "w", encoding="utf-8", newline="\n") as f:
    json.dump(out, f, ensure_ascii=False, indent=1)
print(json.dumps(dict(files_total=n_files_total, rows=len(rows), retained_hashed=retained_count,
                      reparse=len(reparse_entries), empty_dirs=len(empty_dirs), errors=len(walk_errors),
                      by_judgment=stats), ensure_ascii=False, indent=1))
