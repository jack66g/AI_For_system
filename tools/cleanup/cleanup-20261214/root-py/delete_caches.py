# -*- coding: utf-8 -*-
"""Task B1: delete regenerable caches (__pycache__ dirs, *.pyc|*.pyo).

Scope: gui-refresh/accept/** and governance/**.
Never enters: bak/, artifacts/, .ssh/, .gnupg/, accept/bin/, accept/secrets-0012/,
  accept/r3-polish/, accept/cleanup-20261214/ (this delivery dir).
Files whose names look like key material are never deleted (reported instead).

Modes:
  scan   -> write delete-list-caches.txt (one relpath per line; dirs end with '/')
  exec   -> read the list, re-validate each entry, delete exactly those
  verify -> count remaining cache entries in scope (post-check)

All paths relative to work/. Python: python -I -B -X utf8
"""
import os, sys, fnmatch

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
LIST = os.path.join(HERE, "delete-list-caches.txt")
LOG = os.path.join(HERE, "delete-log-caches.tsv")

PRUNE_NAMES = {"bak", "artifacts", ".ssh", ".gnupg"}
PRUNE_RELS = {
    "gui-refresh/accept/bin",
    "gui-refresh/accept/secrets-0012",
    "gui-refresh/accept/r3-polish",
    "gui-refresh/accept/cleanup-20261214",
}
SCOPE_PREFIXES = ("gui-refresh/accept/", "governance/")
KEY_PATTERNS = ["id_*", "*.pem", "*key*", "*token*", "*secret*"]
REPARSE_ATTR = 0x400  # FILE_ATTRIBUTE_REPARSE_POINT: junction/symlink dirs


def prune_reparse(dirpath, dirnames):
    """Remove junction/symlink dirs from dirnames in place (never descend)."""
    for d in list(dirnames):
        try:
            st = os.lstat(os.path.join(dirpath, d))
        except OSError:
            dirnames.remove(d)
            continue
        if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
            dirnames.remove(d)


def rel_of(p):
    return os.path.relpath(p, WORK).replace("\\", "/")


def is_key_name(name):
    low = name.lower()
    if low in (".ssh", ".gnupg"):
        return True
    return any(fnmatch.fnmatch(low, pat) for pat in KEY_PATTERNS)


def excluded(rel):
    if not rel.startswith(SCOPE_PREFIXES):
        return True
    parts = rel.split("/")
    # conservative guard: any path component named wt-gui-refresh is treated as
    # off-limits even if it is a snapshot copy inside a review lab (work order
    # says "never enter wt-gui-refresh")
    if "wt-gui-refresh" in parts:
        return True
    if any(p in PRUNE_NAMES for p in parts[:-1]):
        return True
    joined = "/".join(parts[:-1])
    for pr in PRUNE_RELS:
        if joined == pr or joined.startswith(pr + "/"):
            return True
    return False


def dir_stats(d_abs):
    """(file_count, total_bytes, has_non_cache, key_named_inside)"""
    n, total, foreign, keyhit = 0, 0, False, False
    for dp, _dn, fns in os.walk(d_abs, topdown=True, followlinks=False):
        prune_reparse(dp, _dn)
        for fn in fns:
            ap = os.path.join(dp, fn)
            n += 1
            try:
                total += os.lstat(ap).st_size
            except OSError:
                pass
            low = fn.lower()
            if not (low.endswith(".pyc") or low.endswith(".pyo")):
                foreign = True
            if is_key_name(fn):
                keyhit = True
    return n, total, foreign, keyhit


def walk_scope():
    roots = ["gui-refresh/accept", "governance"]
    for root_rel in roots:
        root_abs = os.path.join(WORK, root_rel)
        for dirpath, dirnames, filenames in os.walk(root_abs, topdown=True, followlinks=False):
            prune_reparse(dirpath, dirnames)
            keep = []
            for d in sorted(dirnames):
                child_rel = rel_of(os.path.join(dirpath, d))
                if d in PRUNE_NAMES or child_rel in PRUNE_RELS:
                    continue
                keep.append(d)
            dirnames[:] = keep
            yield dirpath, dirnames, filenames


def scan():
    entries = []  # (relpath(+ '/' if dir), bytes)
    skipped_keyname = []
    foreign_dirs = []
    listed_cache_dirs = set()
    for dirpath, dirnames, filenames in walk_scope():
        for d in list(dirnames):
            if d == "__pycache__":
                ap = os.path.join(dirpath, d)
                if os.path.islink(ap):
                    continue
                rel = rel_of(ap)
                n, total, foreign, keyhit = dir_stats(ap)
                if foreign:
                    foreign_dirs.append((rel, n))
                    continue
                if keyhit:
                    skipped_keyname.append(rel)
                    continue
                entries.append((rel + "/", total))
                listed_cache_dirs.add(rel)
        for fn in sorted(filenames):
            low = fn.lower()
            if not (low.endswith(".pyc") or low.endswith(".pyo")):
                continue
            ap = os.path.join(dirpath, fn)
            if os.path.islink(ap):
                continue
            parent_rel = rel_of(dirpath)
            if parent_rel in listed_cache_dirs:
                continue  # will be removed with its __pycache__ dir
            if is_key_name(fn):
                skipped_keyname.append(rel_of(ap))
                continue
            try:
                total = os.lstat(ap).st_size
            except OSError:
                continue
            entries.append((rel_of(ap), total))
    entries.sort()
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        for rel, _b in entries:
            f.write(rel + "\n")
    total_bytes = sum(b for _r, b in entries)
    n_dirs = sum(1 for r, _b in entries if r.endswith("/"))
    n_files = len(entries) - n_dirs
    print("list entries:", len(entries), "dirs:", n_dirs, "files:", n_files)
    print("freed bytes:", total_bytes)
    print("skipped_keyname:", skipped_keyname)
    print("foreign_cache_dirs:", foreign_dirs)


def validate(rel):
    """Return (ok, kind, reason)."""
    if rel.endswith("/"):
        d_rel = rel[:-1]
        parts = d_rel.split("/")
        if parts[-1] != "__pycache__":
            return False, "dir", "basename not __pycache__"
        if excluded(d_rel):
            return False, "dir", "outside allowed scope"
        ap = os.path.join(WORK, d_rel)
        if os.path.islink(ap):
            return False, "dir", "symlink refused"
        if not os.path.isdir(ap):
            return False, "dir", "missing"
        _n, _t, foreign, keyhit = dir_stats(ap)
        if foreign:
            return False, "dir", "contains non-cache file"
        if keyhit:
            return False, "dir", "key-like name inside"
        return True, "dir", ""
    else:
        parts = rel.split("/")
        if parts[-1].lower().split(".")[-1] not in ("pyc", "pyo"):
            return False, "file", "extension not pyc/pyo"
        if excluded(rel):
            return False, "file", "outside allowed scope"
        if is_key_name(parts[-1]):
            return False, "file", "key-like name"
        ap = os.path.join(WORK, rel)
        if os.path.islink(ap):
            return False, "file", "symlink refused"
        if not os.path.isfile(ap):
            return False, "file", "missing"
        return True, "file", ""


def do_exec():
    with open(LIST, "r", encoding="utf-8", newline="") as f:
        rels = [ln.rstrip("\n") for ln in f if ln.strip()]
    ok_rows, freed = [], 0
    fail = []
    for rel in rels:
        ok, kind, reason = validate(rel)
        if not ok:
            fail.append((rel, reason))
            continue
        if kind == "dir":
            _n, total, _f, _k = dir_stats(os.path.join(WORK, rel[:-1]))
        else:
            total = os.lstat(os.path.join(WORK, rel)).st_size
        try:
            if kind == "dir":
                import shutil
                shutil.rmtree(os.path.join(WORK, rel[:-1]))
            else:
                os.remove(os.path.join(WORK, rel))
            ok_rows.append((rel, kind, total, "DELETED"))
            freed += total
        except OSError as e:
            fail.append((rel, f"remove failed: {e.__class__.__name__}"))
    with open(LOG, "w", encoding="utf-8", newline="\n") as f:
        f.write("relpath\tkind\tbytes\tstatus\n")
        for rel, kind, total, status in ok_rows:
            f.write(f"{rel}\t{kind}\t{total}\t{status}\n")
        for rel, reason in fail:
            f.write(f"{rel}\t?\t0\tSKIPPED:{reason}\n")
    print("deleted entries:", len(ok_rows), "freed bytes:", freed)
    print("skipped:", len(fail))
    for rel, reason in fail[:20]:
        print("  SKIP", rel, reason)


def verify():
    remaining = []
    for dirpath, dirnames, filenames in walk_scope():
        for d in dirnames:
            if d == "__pycache__":
                remaining.append(rel_of(os.path.join(dirpath, d)) + "/")
        for fn in filenames:
            low = fn.lower()
            if low.endswith(".pyc") or low.endswith(".pyo"):
                remaining.append(rel_of(os.path.join(dirpath, fn)))
    print("remaining cache entries in scope:", len(remaining))
    for r in remaining[:20]:
        print("  LEFT", r)


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode == "scan":
        scan()
    elif mode == "exec":
        do_exec()
    elif mode == "verify":
        verify()
    else:
        print("usage: delete_caches.py scan|exec|verify")
        sys.exit(2)
