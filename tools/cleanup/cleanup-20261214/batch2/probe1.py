# -*- coding: utf-8 -*-
"""probe1.py — read-only census before workspace cleanup (batch 2).

Usage: python -I -B -X utf8 probe1.py <rescue_root>
Outputs: probe1-out.tsv next to this script. All paths printed are relative
to the rescue root; no absolute paths, no usernames.
"""
import os
import stat
import sys

ROOT = os.path.abspath(sys.argv[1])
LONG = "\\\\?\\" + ROOT

FORBIDDEN_REL = (
    "work/wt-gui-refresh",
    "AIKernel",
    "artifacts/candidates",
    "work/142",
    "work/refactor",
    "work/governance/temp-audit.md",
    "work/gui-refresh/accept/bin",
    "work/gui-refresh/accept/secrets-0012",
    "work/gui-refresh/accept/x11dev/downloads",
    "HANDOFF-2026-12-05.md",
)


def is_reparse(st):
    if getattr(st, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        return True
    return False


def forbidden(rel):
    rel = rel.replace("\\", "/")
    if rel == "":
        return False
    for f in FORBIDDEN_REL:
        if rel == f or rel.startswith(f + "/"):
            return True
    return False


def walk(root_long, root_disp):
    """Yield (relpath, is_dir, reparse) with reparse entries NOT descended."""
    try:
        entries = list(os.scandir(root_long))
    except OSError as e:
        yield (root_disp, True, "SCAN-ERROR %s" % e.winerror if hasattr(e, "winerror") else str(e))
        return
    for ent in entries:
        try:
            st = ent.stat(follow_symlinks=False)
        except OSError:
            continue
        rep = is_reparse(st)
        rel = root_disp + "/" + ent.name if root_disp else ent.name
        if ent.is_dir(follow_symlinks=False):
            yield (rel, True, rep)
            if not rep and not forbidden(rel):
                for item in walk(os.path.join(root_long, ent.name), rel):
                    yield item
        else:
            yield (rel, False, rep)


out = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "probe1-out.tsv"), "w", encoding="utf-8", newline="\n")
out.write("relpath\tkind\treparse\tsize\n")

ta_files = []
ta_bytes = 0
top_entries = []
n_files = 0
n_dirs = 0
n_reparse = 0
reparse_list = []

for rel, is_dir, rep in walk(LONG, ""):
    if isinstance(rep, str):  # scan error marker
        out.write("%s\t%s\t-\t-\n" % (rel, rep))
        continue
    if rep:
        n_reparse += 1
        if len(reparse_list) < 40:
            reparse_list.append(rel + (" [DIR]" if is_dir else " [FILE]"))
        continue
    if is_dir:
        n_dirs += 1
        continue
    n_files += 1
    try:
        sz = os.lstat(os.path.join(LONG, rel.replace("/", "\\"))).st_size
    except OSError:
        sz = -1
    low = rel.rsplit("/", 1)[-1].lower()
    if "temp-audit" in low:
        ta_files.append((rel, sz))
        ta_bytes += max(sz, 0)
    out.write("%s\tfile\t0\t%d\n" % (rel, sz))

out.close()

print("files=%d dirs=%d reparse_skipped=%d" % (n_files, n_dirs, n_reparse))
print("temp-audit named: count=%d bytes=%d" % (len(ta_files), ta_bytes))
print("temp-audit sample names (first 25, unique suffix shapes):")
seen = set()
for rel, sz in ta_files[:400]:
    base = rel.rsplit("/", 1)[-1]
    import re
    shape = re.sub(r"\d+", "#", base)
    if shape not in seen:
        seen.add(shape)
        print("  %s (%d B)" % (rel, sz))
    if len(seen) >= 25:
        break

print("top-level entries:")
for name in sorted(os.listdir(LONG)):
    st = os.lstat(os.path.join(LONG, name))
    kind = "reparse" if is_reparse(st) else ("dir" if stat.S_ISDIR(st.st_mode) else "file")
    print("  %-28s %s size=%d" % (name, kind, st.st_size))

for probe in ("~", "tmp-x1r2t"):
    p = os.path.join(LONG, probe)
    if os.path.isdir(p) and not is_reparse(os.lstat(p)):
        try:
            names = os.listdir(p)
            print("%s/: entries=%d %s" % (probe, len(names), names[:10]))
        except OSError as e:
            print("%s/: listdir error %s" % (probe, e))

print("reparse entries (up to 40):")
for r in reparse_list:
    print("  " + r)
