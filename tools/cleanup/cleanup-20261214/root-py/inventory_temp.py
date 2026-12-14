# -*- coding: utf-8 -*-
"""Task A: read-only inventory of three temp dirs under work/.

Outputs (all paths written relative to work/):
  inventory-temp-dirs.tsv : relpath <TAB> bytes <TAB> mtime <TAB> sha256(16) or BIG
  stats-temp-dirs.json    : per-dir aggregates used to draft report.md

Read-only. Never enters bak/, artifacts/, .ssh/, .gnupg/.
Files whose names look like key material are listed with metadata only (sha = SKIPPED-NAME).
"""
import os, sys, json, hashlib, fnmatch
from datetime import datetime

HOME = os.path.expanduser("~")
WORK = os.path.join(HOME, "Desktop", "AIKernel_rescue", "work")
HERE = os.path.dirname(os.path.abspath(__file__))
OUT_TSV = os.path.join(HERE, "inventory-temp-dirs.tsv")
OUT_STATS = os.path.join(HERE, "stats-temp-dirs.json")
BIG_LIMIT = 5 * 1024 * 1024  # 5 MB
KEY_PATTERNS = ["id_*", "*.pem", "*key*", "*token*", "*secret*"]
PRUNE_DIRS = {"bak", "artifacts", ".ssh", ".gnupg"}
ROOTS = ["p3-tmp", "p4-scratch", "review-fuzz"]
REPARSE_ATTR = 0x400  # FILE_ATTRIBUTE_REPARSE_POINT: junction/symlink dirs


def prune_reparse(dirpath, dirnames, pruned_list, base):
    """Remove junction/symlink dirs from dirnames in place (never descend)."""
    for d in list(dirnames):
        try:
            st = os.lstat(os.path.join(dirpath, d))
        except OSError:
            dirnames.remove(d)
            continue
        if getattr(st, "st_file_attributes", 0) & REPARSE_ATTR:
            pruned_list.append(os.path.relpath(os.path.join(dirpath, d), base).replace("\\", "/"))
            dirnames.remove(d)


def is_key_name(name):
    low = name.lower()
    if low in (".ssh", ".gnupg"):
        return True
    for pat in KEY_PATTERNS:
        if fnmatch.fnmatch(low, pat):
            return True
    return False


def fmt_mtime(ts):
    return datetime.fromtimestamp(ts).strftime("%Y-%m-%d %H:%M:%S")


def sha256_head16(path):
    h = hashlib.sha256()
    try:
        with open(path, "rb") as f:
            while True:
                chunk = f.read(1024 * 1024)
                if not chunk:
                    break
                h.update(chunk)
        return h.hexdigest()[:16]
    except OSError:
        return "UNREADABLE"


def main():
    rows = []
    stats = {}
    for root in ROOTS:
        root_abs = os.path.join(WORK, root)
        if not os.path.isdir(root_abs):
            stats[root] = {"exists": False}
            continue
        st_info = {
            "files": 0,
            "total_bytes": 0,
            "max_mtime": 0.0,
            "max_mtime_file": "",
            "ext_counter": {},
            "top_level_subdirs": [],
            "empty_dirs": 0,
            "pruned_dirs": [],
            "skipped_name": 0,
            "skipped_name_files": [],
            "big_files": 0,
            "symlinks": 0,
            "unreadable": 0,
            "total_entries_walked": 0,
        }
        # top-level listing
        for entry in sorted(os.listdir(root_abs)):
            ap = os.path.join(root_abs, entry)
            if os.path.isdir(ap) and not os.path.islink(ap):
                st_info["top_level_subdirs"].append(entry)
        for dirpath, dirnames, filenames in os.walk(root_abs, topdown=True, followlinks=False):
            prune_reparse(dirpath, dirnames, st_info["pruned_dirs"], WORK)
            # prune forbidden dirs in place
            keep = []
            for d in sorted(dirnames):
                if d in PRUNE_DIRS:
                    st_info["pruned_dirs"].append(
                        os.path.relpath(os.path.join(dirpath, d), WORK).replace("\\", "/")
                    )
                elif is_key_name(d) and d.startswith("."):
                    st_info["pruned_dirs"].append(
                        os.path.relpath(os.path.join(dirpath, d), WORK).replace("\\", "/")
                    )
                else:
                    keep.append(d)
            dirnames[:] = keep
            if not dirnames and not filenames:
                st_info["empty_dirs"] += 1
            for name in sorted(filenames):
                ap = os.path.join(dirpath, name)
                rel = os.path.relpath(ap, WORK).replace("\\", "/")
                st_info["total_entries_walked"] += 1
                if os.path.islink(ap):
                    st_info["symlinks"] += 1
                    rows.append((rel, "0", "SYMLINK", "SYMLINK"))
                    continue
                try:
                    st = os.lstat(ap)
                except OSError:
                    st_info["unreadable"] += 1
                    rows.append((rel, "?", "UNKNOWN", "UNREADABLE"))
                    continue
                size = st.st_size
                mtime = fmt_mtime(st.st_mtime)
                st_info["files"] += 1
                st_info["total_bytes"] += size
                if st.st_mtime > st_info["max_mtime"]:
                    st_info["max_mtime"] = st.st_mtime
                    st_info["max_mtime_file"] = rel
                ext = os.path.splitext(name)[1].lower()
                if not ext:
                    ext = "(none)"
                st_info["ext_counter"][ext] = st_info["ext_counter"].get(ext, 0) + 1
                if is_key_name(name):
                    st_info["skipped_name"] += 1
                    st_info["skipped_name_files"].append(rel)
                    rows.append((rel, str(size), mtime, "SKIPPED-NAME"))
                elif size > BIG_LIMIT:
                    st_info["big_files"] += 1
                    rows.append((rel, str(size), mtime, "BIG"))
                else:
                    rows.append((rel, str(size), mtime, sha256_head16(ap)))
        st_info["max_mtime"] = fmt_mtime(st_info["max_mtime"]) if st_info["max_mtime"] else "-"
        ext_sorted = sorted(st_info["ext_counter"].items(), key=lambda kv: (-kv[1], kv[0]))
        st_info["ext_top15"] = ext_sorted[:15]
        st_info["ext_total_kinds"] = len(ext_sorted)
        del st_info["ext_counter"]
        stats[root] = st_info

    with open(OUT_TSV, "w", encoding="utf-8", newline="\n") as f:
        f.write("relpath\tbytes\tmtime\tsha256_16\n")
        for rel, size, mtime, sha in rows:
            f.write(f"{rel}\t{size}\t{mtime}\t{sha}\n")

    with open(OUT_STATS, "w", encoding="utf-8", newline="\n") as f:
        json.dump(stats, f, ensure_ascii=False, indent=2)

    total_rows = len(rows)
    print("rows:", total_rows)
    for root in ROOTS:
        s = stats.get(root, {})
        if s.get("exists") is False:
            print(root, ": MISSING")
        else:
            print(
                root,
                "files:", s["files"],
                "bytes:", s["total_bytes"],
                "max_mtime:", s["max_mtime"],
                "subdirs:", len(s["top_level_subdirs"]),
                "big:", s["big_files"],
                "skipped_name:", s["skipped_name"],
                "pruned:", s["pruned_dirs"],
            )


if __name__ == "__main__":
    sys.exit(main())
