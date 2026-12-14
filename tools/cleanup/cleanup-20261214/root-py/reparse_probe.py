# -*- coding: utf-8 -*-
"""Read-only probe: find NTFS reparse points (junctions/symlinks) under the
paths our walks traversed, so scans can be made junction-safe.

Prints relative paths of every reparse-point directory found (depth-limited),
plus the specific suspects. Never opens file contents.
"""
import os, stat, sys

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
REPARSE_ATTR = 0x400  # FILE_ATTRIBUTE_REPARSE_POINT
TAG_MOUNT = 0xA0000003
TAG_SYMLINK = 0xA000000C

SUSPECTS = [
    "gui-refresh/accept/land2-prep-review",
    "gui-refresh/accept/land2-prep-review/ws",
    "gui-refresh/accept/land2-prep-review/ws/work",
    "gui-refresh/accept/land2-regen-20261213-review",
    "gui-refresh/accept/land2-regen-20261213-review/lab",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run/work",
]

SCAN_ROOTS = [
    "gui-refresh/accept",
    "governance",
    "p3-tmp",
    "p4-scratch",
    "review-fuzz",
]


def tag_name(tag):
    if tag == TAG_MOUNT:
        return "JUNCTION"
    if tag == TAG_SYMLINK:
        return "SYMLINK"
    return f"OTHER({tag:#x})"


def probe(rel, out, depth, maxdepth):
    if depth > maxdepth:
        return
    ap = os.path.join(WORK, rel)
    try:
        st = os.lstat(ap)
    except OSError:
        return
    is_reparse = bool(getattr(st, "st_file_attributes", 0) & REPARSE_ATTR)
    if is_reparse:
        tag = getattr(st, "st_reparse_tag", 0)
        out.append(f"{rel}\t{tag_name(tag)}")
        return  # do not descend into reparse points here
    if not stat.S_ISDIR(st.st_mode):
        return
    try:
        entries = os.listdir(ap)
    except OSError:
        return
    for name in sorted(entries):
        child_rel = f"{rel}/{name}"
        low = name.lower()
        if name in ("bak", "artifacts", ".ssh", ".gnupg", "downloads") or "wt-gui-refresh" in low:
            # record existence of wt-gui-refresh dirs but do not descend
            try:
                cst = os.lstat(os.path.join(ap, name))
                if stat.S_ISDIR(cst.st_mode) and not (
                    getattr(cst, "st_file_attributes", 0) & REPARSE_ATTR
                ):
                    out.append(f"{child_rel}\tDIR(not-descended)")
                elif getattr(cst, "st_file_attributes", 0) & REPARSE_ATTR:
                    out.append(f"{child_rel}\t{tag_name(getattr(cst, 'st_reparse_tag', 0))}")
            except OSError:
                pass
            continue
        probe(child_rel, out, depth + 1, maxdepth)


def main():
    print("== specific suspects ==")
    for rel in SUSPECTS:
        ap = os.path.join(WORK, rel)
        try:
            st = os.lstat(ap)
            attr = getattr(st, "st_file_attributes", 0)
            rp = attr & REPARSE_ATTR
            tag = getattr(st, "st_reparse_tag", 0)
            print(f"{rel}\t{'REPARSE ' + tag_name(tag) if rp else 'real-dir'}")
        except OSError as e:
            print(f"{rel}\tERROR {e.__class__.__name__}")

    print("== reparse points found under scan roots (depth<=6, pruned names skipped) ==")
    out = []
    for root in SCAN_ROOTS:
        probe(root, out, 0, 6)
    for line in out:
        print(line)
    print("total reparse/unusual entries:", len([l for l in out if "DIR(not-descended)" not in l]))


if __name__ == "__main__":
    sys.exit(main())
