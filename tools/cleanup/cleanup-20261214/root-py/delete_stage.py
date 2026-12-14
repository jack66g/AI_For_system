# -*- coding: utf-8 -*-
"""Task B2: stale git bundles under construction stage areas.

Target: files *.bundle|*.tar|*.pack with mtime before 2026-12-14 00:00 local,
located under any directory named exactly `_stage` or `stage` inside
gui-refresh/accept/** (junction-safe walk).

Before deletion every candidate filename is searched (case-insensitive
substring) in gui-refresh/accept/**/*.{md,txt,tsv} with the usual exclusions;
any referenced candidate is KEPT.

Modes:
  scan   -> stage-candidates.tsv (all) + delete-list-stage.tsv (unreferenced)
  exec   -> read delete-list-stage.tsv, re-validate, os.remove each
  verify -> list remaining old bundles under stage dirs

All paths relative to work/. Python: python -I -B -X utf8
"""
import os, sys, hashlib, fnmatch, stat
from datetime import datetime

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
CAND = os.path.join(HERE, "stage-candidates.tsv")
LIST = os.path.join(HERE, "delete-list-stage.tsv")
LOG = os.path.join(HERE, "delete-log-stage.tsv")
ROOT = "gui-refresh/accept"
STAGE_NAMES = {"_stage", "stage"}
EXTS = (".bundle", ".tar", ".pack")
TEXT_EXTS = (".md", ".txt", ".tsv")
MIDNIGHT = datetime(2026, 12, 14, 0, 0, 0).timestamp()
MAX_HASH = 2 * 1024 * 1024 * 1024  # refuse to touch anything above 2 GB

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


def rel_of(p):
    return os.path.relpath(p, WORK).replace("\\", "/")


def is_key_name(name):
    low = name.lower()
    if low in (".ssh", ".gnupg"):
        return True
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def excluded(rel):
    parts = rel.split("/")
    if "wt-gui-refresh" in parts:
        return True
    if any(p in PRUNE_NAMES for p in parts[:-1]):
        return True
    joined = "/".join(parts[:-1])
    for pr in PRUNE_RELS:
        if joined == pr or joined.startswith(pr + "/"):
            return True
    return False


def prune_all(dirpath, dirnames):
    """Junction + name-based pruning, in place."""
    keep = []
    for d in list(dirnames):
        child_rel = rel_of(os.path.join(dirpath, d))
        try:
            st = os.lstat(os.path.join(dirpath, d))
        except OSError:
            dirnames.remove(d)
            continue
        if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
            continue  # junction/symlink: never descend
        if d in PRUNE_NAMES or child_rel in PRUNE_RELS:
            continue
        keep.append(d)
    dirnames[:] = keep


def sha256_full(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(1024 * 1024)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def collect_candidates():
    """Return {relpath: (bytes, mtime_float)} for old bundle files under stage dirs."""
    found = {}
    for dirpath, dirnames, filenames in os.walk(os.path.join(WORK, ROOT), topdown=True, followlinks=False):
        prune_all(dirpath, dirnames)
        in_stage = any(d in STAGE_NAMES for d in rel_of(dirpath).split("/"))
        if not in_stage:
            continue
        for fn in sorted(filenames):
            low = fn.lower()
            if not low.endswith(EXTS):
                continue
            ap = os.path.join(dirpath, fn)
            try:
                st = os.lstat(ap)
            except OSError:
                continue
            if stat_reparse(st) or fnmatch.fnmatch(low, "*.pem"):
                continue
            if is_key_name(fn):
                continue
            if st.st_mtime >= MIDNIGHT:
                continue  # generated today: not eligible
            found[rel_of(ap)] = (st.st_size, st.st_mtime)
    return found


def stat_reparse(st):
    return bool(getattr(st, "st_file_attributes", 0) & REPARSE_ATTR)


def find_stage_dirs():
    dirs = []
    for dirpath, dirnames, _fns in os.walk(os.path.join(WORK, ROOT), topdown=True, followlinks=False):
        prune_all(dirpath, dirnames)
        rel = rel_of(dirpath)
        if rel.split("/")[-1] in STAGE_NAMES:
            dirs.append(rel)
    return dirs


def read_text(path_abs):
    with open(path_abs, "rb") as f:
        data = f.read()
    for codec in ("utf-8", "gbk", "latin-1"):
        try:
            return data.decode(codec)
        except UnicodeDecodeError:
            continue
    return data.decode("latin-1", errors="replace")


def referenced_by(basename, text_cache, text_files):
    hits = []
    low_target = basename.lower()
    for rel in text_files:
        text = text_cache[rel]
        if low_target in text.lower():
            hits.append(rel)
    return hits


def gather_text_files():
    """Rel paths of accept md/tsv/txt files eligible for the reference search."""
    out = []
    for dirpath, dirnames, filenames in os.walk(os.path.join(WORK, ROOT), topdown=True, followlinks=False):
        prune_all(dirpath, dirnames)
        for fn in filenames:
            ext = os.path.splitext(fn)[1].lower()
            if ext not in TEXT_EXTS:
                continue
            if fn == "temp-audit.md":
                continue
            out.append(rel_of(os.path.join(dirpath, fn)))
    return out


def scan():
    stage_dirs = find_stage_dirs()
    print("stage dirs found:", len(stage_dirs))
    for d in stage_dirs:
        print("  DIR", d)
    cands = collect_candidates()
    print("candidates (old bundles under stage dirs):", len(cands))
    text_files = gather_text_files()
    print("text files for reference search:", len(text_files))
    cache = {}
    for rel in text_files:
        ap = os.path.join(WORK, rel)
        try:
            if os.path.getsize(ap) > 50 * 1024 * 1024:
                continue
            cache[rel] = read_text(ap)
        except OSError:
            continue
    rows = []  # relpath, bytes, mtime, sha256, referenced_flag, refs
    for rel, (size, mtime) in sorted(cands.items()):
        if size > MAX_HASH:
            rows.append((rel, size, mtime, "TOO-BIG", "keep", "size guard"))
            continue
        basename = os.path.basename(rel)
        refs = referenced_by(basename, cache, text_files)
        flag = "keep" if refs else "deletable"
        rows.append((rel, size, mtime, sha256_full(os.path.join(WORK, rel)), flag, refs))
    with open(CAND, "w", encoding="utf-8", newline="\n") as f:
        f.write("relpath\tbasename\tbytes\tmtime\tsha256\tflag\trefs\n")
        for rel, size, mtime, sha, flag, refs in rows:
            f.write(f"{rel}\t{os.path.basename(rel)}\t{size}\t{datetime.fromtimestamp(mtime).strftime('%Y-%m-%d %H:%M:%S')}\t{sha}\t{flag}\t{';'.join(refs[:3])}\n")
    deletable = [r for r in rows if r[4] == "deletable"]
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        f.write("relpath\tbasename\tbytes\tmtime\tsha256\n")
        for rel, size, mtime, sha, _flag, _refs in deletable:
            f.write(f"{rel}\t{os.path.basename(rel)}\t{size}\t{datetime.fromtimestamp(mtime).strftime('%Y-%m-%d %H:%M:%S')}\t{sha}\n")
    kept = [r for r in rows if r[4] == "keep"]
    print("deletable:", len(deletable), "kept(referenced/guard):", len(kept))
    for rel, _s, _m, _h, flag, refs in kept:
        print("  KEEP", rel, "|", flag, "|", refs[:2])


def validate(rel, size, sha):
    parts = rel.split("/")
    if not rel.startswith(ROOT + "/"):
        return "outside accept"
    if "wt-gui-refresh" in parts:
        return "wt-gui-refresh guard"
    if excluded(rel):
        return "excluded dir"
    if not any(d in STAGE_NAMES for d in parts):
        return "not under a stage dir"
    low = parts[-1].lower()
    if not low.endswith(EXTS):
        return "extension not bundle/tar/pack"
    if is_key_name(parts[-1]):
        return "key-like name"
    ap = os.path.join(WORK, rel)
    try:
        st = os.lstat(ap)
    except OSError:
        return "missing"
    if stat_reparse(st):
        return "reparse point refused"
    if os.path.islink(ap) or not stat.S_ISREG(st.st_mode):
        return "not a regular file"
    if st.st_size != size:
        return "size changed since listing"
    if st.st_mtime >= MIDNIGHT:
        return "mtime today: re-scan needed"
    if sha and sha != "TOO-BIG":
        try:
            if sha256_full(ap) != sha:
                return "sha256 changed since listing"
        except OSError:
            return "unreadable"
    return ""


def do_exec():
    with open(LIST, "r", encoding="utf-8", newline="") as f:
        lines = [ln.rstrip("\n") for ln in f if ln.strip()]
    assert lines[0].startswith("relpath\t"), "unexpected list header"
    freed, ok_count, skip = 0, 0, []
    log_rows = []
    for ln in lines[1:]:
        rel, _base, size_s, _mtime, sha = ln.split("\t")
        size = int(size_s)
        reason = validate(rel, size, sha)
        if reason:
            skip.append((rel, reason))
            log_rows.append((rel, size, f"SKIPPED:{reason}"))
            continue
        try:
            os.remove(os.path.join(WORK, rel))
            log_rows.append((rel, size, "DELETED"))
            freed += size
            ok_count += 1
        except OSError as e:
            skip.append((rel, f"remove failed: {e.__class__.__name__}"))
            log_rows.append((rel, size, f"FAILED:{e.__class__.__name__}"))
    with open(LOG, "w", encoding="utf-8", newline="\n") as f:
        f.write("relpath\tbytes\tstatus\n")
        for rel, size, status in log_rows:
            f.write(f"{rel}\t{size}\t{status}\n")
    print("deleted:", ok_count, "freed bytes:", freed, "skipped:", len(skip))
    for rel, reason in skip[:20]:
        print("  SKIP", rel, reason)


def verify():
    cands = collect_candidates()
    print("remaining old bundles under stage dirs:", len(cands))
    for rel, (size, mtime) in sorted(cands.items())[:30]:
        print("  LEFT", rel, size)


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode == "scan":
        scan()
    elif mode == "exec":
        do_exec()
    elif mode == "verify":
        verify()
    else:
        print("usage: delete_stage.py scan|exec|verify")
        sys.exit(2)
