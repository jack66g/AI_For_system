# -*- coding: utf-8 -*-
"""Read-only probe 2: list children types of the review-lab dirs and resolve
junction/symlink targets. Targets are printed with the home-directory prefix
redacted and mapped to work-relative form when applicable.
"""
import os, stat, sys

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
REPARSE_ATTR = 0x400
TAG_MOUNT = 0xA0000003
TAG_SYMLINK = 0xA000000C


def tag_name(tag):
    if tag == TAG_MOUNT:
        return "JUNCTION"
    if tag == TAG_SYMLINK:
        return "SYMLINK"
    return f"OTHER({tag:#x})"


def redact_target(t):
    if not t:
        return "?"
    norm = t.replace("\\\\?\\", "").replace("\\??\\", "")
    # both separators may appear
    for h in (HOME, HOME.replace("\\", "/")):
        if norm.startswith(h):
            norm = "<HOME>" + norm[len(h):]
    rel_marker = ("<HOME>\\Desktop\\AIKernel_rescue\\work\\",
                  "<HOME>/Desktop/AIKernel_rescue/work/")
    for m in rel_marker:
        if norm.startswith(m):
            norm = "work/" + norm[len(m):].replace("\\", "/")
    return norm


def child_type(ap):
    try:
        st = os.lstat(ap)
    except OSError as e:
        return f"ERROR:{e.__class__.__name__}"
    attr = getattr(st, "st_file_attributes", 0)
    if attr & REPARSE_ATTR:
        tag = getattr(st, "st_reparse_tag", 0)
        target = ""
        if tag in (TAG_MOUNT, TAG_SYMLINK):
            try:
                target = " -> " + redact_target(os.readlink(ap))
            except OSError:
                target = " -> <unreadable>"
        return tag_name(tag) + target
    if stat.S_ISDIR(st.st_mode):
        return "real-dir"
    return "file"


def list_children(rel):
    ap = os.path.join(WORK, rel)
    print(f"== {rel} ==")
    try:
        names = sorted(os.listdir(ap))
    except OSError as e:
        print(f"  ERROR {e.__class__.__name__}")
        return
    for name in names:
        print(f"  {name}\t{child_type(os.path.join(ap, name))}")


TARGETS = [
    "gui-refresh/accept/land2-prep-review/ws",
    "gui-refresh/accept/land2-prep-review/ws/work",
    "gui-refresh/accept/land2-prep-review/ws/work/gui-refresh",
    "gui-refresh/accept/land2-prep-review/ws/work/gui-refresh/accept",
    "gui-refresh/accept/land2-regen-20261213-review/lab",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run/work",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run/work/gui-refresh",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run/work/gui-refresh/accept",
    "gui-refresh/accept/land2-regen-20261213-review/lab/mirror",
    "gui-refresh/accept/land2-regen-20261213-review/lab/mirror/lab",
    "gui-refresh/accept/land2-regen-20261213-review/lab/run/work/gui-refresh/accept/r3-polish",
    "gui-refresh/accept/land2-prep-review/ws/work/gui-refresh/accept/r3-polish",
]

if __name__ == "__main__":
    for rel in TARGETS:
        list_children(rel)
