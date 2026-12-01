#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Compare the shared factory rootfs between console and desktop ISOs.

B7-1 gate: console/desktop images must share an identical factory base.
Differences in shared members, console-only members, or unexpected
desktop-only members are fail-closed (exit 1). Expected desktop-only
prefixes are passed explicitly and recorded in the JSON report.

One shared member is expected to differ between editions: the edition
marker (/etc/aikernel/edition). It is verified separately with
--edition-marker (console content must be "console", desktop "desktop")
and excluded from the general difference list; any other shared-member
difference still fails.

Inputs are either two ISOs (rootfs-factory.tar extracted with xorriso) or
two already-extracted tar files (for host self-tests).
"""
import argparse
import hashlib
import json
import os
import subprocess
import sys
import tarfile
from pathlib import Path

FIELDS = ("type", "mode", "uid", "gid", "link", "size", "sha256")


def extract_iso(iso, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        return target
    subprocess.run(
        ["xorriso", "-osirrox", "on", "-indev", str(iso),
         "-extract", "/rootfs-factory.tar", str(target)],
        check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return target


def scan(tar_path, marker=None):
    records = {}
    marker_data = None
    with tarfile.open(tar_path, "r") as tar:
        for member in tar:
            name = member.name.lstrip("./")
            if not name:
                continue
            digest = ""
            captured = bytearray() if name == marker else None
            if member.isfile():
                stream = tar.extractfile(member)
                h = hashlib.sha256()
                while True:
                    chunk = stream.read(1 << 20)
                    if not chunk:
                        break
                    h.update(chunk)
                    if captured is not None:
                        captured.extend(chunk)
                digest = h.hexdigest()
                if captured is not None:
                    marker_data = bytes(captured)
            records[name] = {
                "type": ("file" if member.isfile() else
                         "dir" if member.isdir() else
                         "symlink" if member.issym() else
                         "hardlink" if member.islnk() else "other"),
                "mode": member.mode, "uid": member.uid, "gid": member.gid,
                "size": member.size, "link": member.linkname,
                "sha256": digest,
            }
    return records, marker_data


def is_allowed(path, prefixes):
    return any(path == p or path.startswith(p.rstrip("/") + "/")
               for p in prefixes)


def merged_usr(path):
    """Map /lib, /bin, /lib64, /sbin entries to their merged-usr tar paths."""
    for source, target in (("lib64/", "usr/lib64/"), ("lib/", "usr/lib/"),
                           ("bin/", "usr/bin/"), ("sbin/", "usr/sbin/")):
        if path.startswith(source):
            return target + path[len(source):]
    return path


def x11_staged_paths(desktop_tar, rel):
    """Return the tar paths recorded as non-factory-base X11 runtime files."""
    data = None
    with tarfile.open(desktop_tar, "r") as tar:
        for candidate in (rel, "./" + rel):
            try:
                stream = tar.extractfile(candidate)
            except KeyError:
                continue
            if stream is not None:
                data = json.loads(stream.read())
                break
    if not isinstance(data, dict) or not isinstance(data.get("files"), dict):
        raise ValueError("invalid X11 runtime manifest: %s" % rel)
    staged = set()
    for name, entry in data["files"].items():
        if not isinstance(name, str) or not isinstance(entry, dict):
            raise ValueError("invalid X11 runtime manifest entry")
        if entry.get("origin") == "factory base":
            continue
        if not name.startswith("/"):
            raise ValueError("X11 runtime manifest path is not absolute: %r"
                             % name)
        staged.add(merged_usr(name.lstrip("/")))
    staged.add(rel)
    return staged


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--console",
                    help="console ISO containing /rootfs-factory.tar")
    ap.add_argument("--desktop",
                    help="desktop ISO containing /rootfs-factory.tar")
    ap.add_argument("--console-tar", help="already-extracted console tar")
    ap.add_argument("--desktop-tar", help="already-extracted desktop tar")
    ap.add_argument("--work", default="/tmp/compare-rootfs",
                    help="scratch directory for ISO extraction")
    ap.add_argument("--out", default="edition-payload-comparison.json")
    ap.add_argument("--allow-desktop-prefix", action="append", default=[],
                    help="expected desktop-only path prefix (repeatable)")
    ap.add_argument("--edition-marker",
                    help="path expected to hold 'console' in the console tar "
                         "and 'desktop' in the desktop tar; verified and "
                         "excluded from the shared-difference list")
    ap.add_argument("--allow-desktop-x11-manifest",
                    help="path of the X11-RUNTIME.json manifest inside the "
                         "desktop tar; every non-'factory base' entry (plus "
                         "the manifest itself and its parent directories) is "
                         "accepted as an expected desktop-only member")
    args = ap.parse_args()

    if bool(args.console) != bool(args.desktop):
        ap.error("--console and --desktop must be used together")
    if bool(args.console_tar) != bool(args.desktop_tar):
        ap.error("--console-tar and --desktop-tar must be used together")
    if not (args.console or args.console_tar):
        ap.error("provide ISOs or extracted tars")

    work = Path(args.work)
    if args.console_tar:
        console_tar = Path(args.console_tar)
        desktop_tar = Path(args.desktop_tar)
    else:
        console_tar = extract_iso(Path(args.console),
                                  work / "console-rootfs.tar")
        desktop_tar = extract_iso(Path(args.desktop),
                                  work / "desktop-rootfs.tar")

    marker = args.edition_marker.lstrip("./") if args.edition_marker else None
    console, console_marker = scan(console_tar, marker)
    desktop, desktop_marker = scan(desktop_tar, marker)
    shared = sorted(set(console) & set(desktop))
    diffs = []
    for name in shared:
        a, b = console[name], desktop[name]
        for field in FIELDS:
            if a[field] != b[field]:
                diffs.append({"path": name, "field": field,
                              "console": a[field], "desktop": b[field]})
                break

    marker_ok = True
    marker_info = None
    if marker:
        expected = {"console": b"console\n", "desktop": b"desktop\n"}
        marker_ok = (console_marker == expected["console"] and
                     desktop_marker == expected["desktop"])
        diffs = [item for item in diffs if item["path"] != marker]
        marker_info = {
            "path": marker,
            "console": (console_marker or b"").decode("utf-8", "replace"),
            "desktop": (desktop_marker or b"").decode("utf-8", "replace"),
            "ok": marker_ok,
        }

    console_only = sorted(set(console) - set(desktop))
    desktop_only = sorted(set(desktop) - set(console))
    x11_info = None
    x11_allowed = set()
    x11_missing = []
    if args.allow_desktop_x11_manifest:
        rel = args.allow_desktop_x11_manifest.lstrip("./")
        staged = x11_staged_paths(desktop_tar, rel)
        present = set(desktop)
        x11_missing = sorted(path for path in staged if path not in present)
        desktop_only_set = set(desktop_only)
        for path in staged:
            x11_allowed.add(path)
            parts = path.split("/")
            for index in range(1, len(parts)):
                ancestor = "/".join(parts[:index])
                if ancestor in desktop_only_set:
                    x11_allowed.add(ancestor)
        x11_info = {"path": rel, "staged_files": len(staged),
                    "allowed_paths": len(x11_allowed),
                    "missing": x11_missing}
    unexpected = [p for p in desktop_only
                  if not is_allowed(p, args.allow_desktop_prefix)
                  and p not in x11_allowed]
    by_prefix = {}
    for path in desktop_only:
        top = path.split("/", 1)[0] + (
            "/" + path.split("/", 1)[1].split("/", 1)[0]
            if "/" in path and len(path.split("/")) > 1 else "")
        by_prefix[top] = by_prefix.get(top, 0) + 1

    report = {
        "console_iso": str(args.console or ""),
        "desktop_iso": str(args.desktop or ""),
        "console_tar": str(console_tar),
        "desktop_tar": str(desktop_tar),
        "console_records": len(console),
        "desktop_records": len(desktop),
        "shared_records": len(shared),
        "differences": diffs,
        "console_only": console_only,
        "desktop_only_count": len(desktop_only),
        "desktop_only_sample": desktop_only[:200],
        "desktop_only_by_top": dict(sorted(by_prefix.items())),
        "allowed_desktop_prefixes": args.allow_desktop_prefix,
        "unexpected_desktop_only": unexpected,
        "edition_marker": marker_info,
        "x11_manifest": x11_info,
    }
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n",
                   encoding="utf-8")

    print("console=%d desktop=%d shared=%d diffs=%d console_only=%d "
          "desktop_only=%d unexpected=%d"
          % (len(console), len(desktop), len(shared), len(diffs),
             len(console_only), len(desktop_only), len(unexpected)))
    if diffs:
        for item in diffs[:10]:
            print("DIFF %s %s console=%r desktop=%r"
                  % (item["path"], item["field"], item["console"],
                     item["desktop"]))
    if console_only:
        for path in console_only[:10]:
            print("CONSOLE_ONLY %s" % path)
    if unexpected:
        for path in unexpected[:10]:
            print("UNEXPECTED_DESKTOP_ONLY %s" % path)
    if marker and not marker_ok:
        print("EDITION_MARKER_MISMATCH %s console=%r desktop=%r"
              % (marker, marker_info["console"], marker_info["desktop"]))
    if x11_missing:
        for path in x11_missing[:10]:
            print("X11_MANIFEST_FILE_MISSING %s" % path)
    if x11_info:
        print("x11_manifest=%s staged=%d allowed=%d missing=%d"
              % (x11_info["path"], x11_info["staged_files"],
                 x11_info["allowed_paths"], len(x11_missing)))
    return 1 if (diffs or console_only or unexpected or x11_missing or
                 (marker and not marker_ok)) else 0


if __name__ == "__main__":
    sys.exit(main())
