#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""The seat interface face and its license files are shipped factory pieces.

The factory manifest must install the Noto Sans CJK face that desktop-seat
and the native desktop tests both name (face index 2 of
NotoSansCJK-Regular.ttc).  Before this entry existed, the seat silently fell
back to the wqy-microhei face on a shipped machine, so the build-machine
pixel gates measured one font while the installed machine drew with another.
The full license text ships with the faces (the font binaries embed only
the notice, and the shipped machines have no fontconfig CLI to read it).

Checks (all hermetic: no ISO, no root, no fontconfig, no display):
  1. the manifest carries the face entry and refresh installs it at
     desktop-seat's path with the asset shape (0644, root-owned, no strip);
  2. the repo carries the exact upstream bytes (size and sha256 pinned);
  3. two license files ship alongside (doc directory for the seat face,
     the mono face's own directory), same bytes, upstream text verbatim
     with the name-table copyright notice prepended, entry shape as the
     face entry, bytes pinned;
  4. neither edition's tar hygiene drops any of the three files (the
     build.sh TAR_DENY gauge extracts all 21 patterns; the
     build-editions.sh exclude gauge all 17);
  5. the image reconciliation gauge records the files like other factory
     content and keeps their drift fail-closed (no attribution rule);
  6. a repo without the font fails the refresh honestly: the missing
     artifact gate names the piece instead of silently dropping one file;
  7. the companion pieces stay in step: .gitattributes marks the ttc
     container binary, the third-party lock carries the face component,
     the tree inventory carries the evidence rows.
"""
import fnmatch
import hashlib
import io
import json
import re
import sys
import tarfile
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
# the manifest module lives next to the refresh script it drives
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE / ".." / ".." / "packaging" / "factory"))
sys.path.insert(0, str(HERE))
import factory_manifest as FM  # noqa: E402
import image_manifest as manifest  # noqa: E402

REPO = Path(FM.DEFAULT_REPO)
SEAT_FONT_PATH = "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"
SEAT_FONT_SRC = "factory" + SEAT_FONT_PATH
SEAT_FONT_SIZE = 19_484_784
SEAT_FONT_SHA256 = ("b76b0433203017ca80401b2ee0dd69350349871c4b19d504c34db"
                    "dd80541690a")
LICENSE_SHA256 = ("534c4a9998d0e662bf88258a826c9c0fae57e2be86df74e17c658fd"
                  "6378db24c")
LICENSE_COPIES = ["factory/usr/share/doc/fonts-noto-cjk/LICENSE",
                  "factory/usr/local/share/aikernel/fonts/LICENSE"]
LICENSE_FACTORY_PATHS = [p[len("factory/"):] for p in LICENSE_COPIES]
UPSTREAM_COMMIT = "523d033d6cb47f4a80c58a35753646f5c3608a78"
UPSTREAM_BLOB = "d952d62c065f3f35fb83a173496e90b21525aef3"

checks = 0
fails = 0


def check(cond, msg):
    global checks, fails
    checks += 1
    if not cond:
        fails += 1
        print("FAIL %s" % msg)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def extract_tar_deny(build_sh_text):
    """Every TAR_DENY pattern of build.sh, from all its assignment blocks.

    Line-based on purpose: the blocks close with a lone ')' line while the
    patterns themselves contain parentheses, so a regex over a block body
    stops at the first nested ')' and undercounts.
    """
    denies = []
    in_block = False
    for line in build_sh_text.splitlines():
        stripped = line.strip()
        if not in_block:
            if stripped.startswith("TAR_DENY") and stripped.endswith("("):
                in_block = True
            continue
        if stripped == ")":
            in_block = False
            continue
        denies += re.findall(r"'([^']+)'", stripped)
    return denies


entries = {e["path"]: e for e in FM.ENTRIES}
entry = entries.get(SEAT_FONT_PATH)
check(entry is not None, "manifest carries the seat face entry")
if entry is not None:
    check(entry["installer"] == "refresh",
          "seat face is refresh-installed, not a NO_RECIPE holdover")
    check(entry["kind"] == "asset", "seat face is an asset piece")
    check(entry.get("postprocess") == "none", "seat face is never stripped")
    check(entry.get("mode") == "0644" and int(entry["mode"], 8) == 0o644,
          "seat face installs 0644 (world-readable, not executable)")
    check("gid" not in entry, "seat face stays root-owned, no group trick")
    check(entry.get("src") == SEAT_FONT_SRC,
          "seat face installs from the tracked factory copy")
seat = REPO / "factory/usr/local/libexec/aikernel/desktop-seat"
if seat.is_file():
    check(seat.read_text(encoding="utf-8").find(SEAT_FONT_PATH) >= 0,
          "desktop-seat names the shipped face path (the consumer is real)")

src = REPO / SEAT_FONT_SRC
check(src.is_file(), "repo carries the tracked font: %s" % SEAT_FONT_SRC)
if src.is_file():
    check(src.stat().st_size == SEAT_FONT_SIZE,
          "font size pinned (%d != %d)" % (src.stat().st_size, SEAT_FONT_SIZE))
    check(sha256_file(src) == SEAT_FONT_SHA256,
          "font sha256 pinned (upstream bytes must not drift silently)")

# --- the shipped license files ---------------------------------------------
first_license_bytes = None
for rel in LICENSE_COPIES:
    lentry = entries.get("/" + rel[len("factory/"):])
    check(lentry is not None, "manifest carries the license entry for %s"
          % rel[len("factory/"):])
    if lentry is not None:
        check(lentry["installer"] == "refresh"
              and lentry["kind"] == "asset"
              and lentry.get("postprocess") == "none"
              and lentry.get("mode") == "0644"
              and lentry.get("src") == rel,
              "license entry ships like the face entry (%s)" % rel)
    lp = REPO / rel
    check(lp.is_file(), "repo carries the license file: %s" % rel)
    if lp.is_file():
        raw = lp.read_bytes()
        if first_license_bytes is None:
            first_license_bytes = raw
        else:
            check(raw == first_license_bytes,
                  "both license copies are the same bytes")
        check(sha256_file(lp) == LICENSE_SHA256,
              "license bytes pinned (%s)" % rel)
        text = raw.decode("utf-8")
        check("© 2014-2021 Adobe (http://www.adobe.com/)." in text,
              "license file carries the name-table copyright notice")
        check(UPSTREAM_COMMIT in text and UPSTREAM_BLOB in text,
              "license file records the upstream commit and blob")
        check("SIL OPEN FONT LICENSE Version 1.1 - 26 February 2007" in text,
              "license file contains the full OFL 1.1 text")
        check(text.endswith("OTHER DEALINGS IN THE FONT SOFTWARE.\n"),
              "upstream license text ends verbatim")
        check("Files-Excluded" not in text and "License: SIL-1.1" not in text,
              "not the distro packaging copyright (no debian/* sections)")

# --- both editions keep all three files ------------------------------------
rel_paths = ["." + SEAT_FONT_PATH] + ["." + p[len("factory/"):]
                                      for p in LICENSE_COPIES]
editions = (REPO / "packaging/iso/build-editions.sh").read_text(encoding="utf-8")
excludes = re.findall(r"--exclude='([^']+)'", editions)
check(len(excludes) == 17,
      "all 17 build-editions excludes extracted (got %d)" % len(excludes))
for target in rel_paths:
    hit = [p for p in excludes
           if fnmatch.fnmatchcase(target, p) or target.startswith(p)]
    check(not hit, "no build-editions exclude drops %s: %r" % (target, hit))
build_sh = (REPO / "packaging/iso/build.sh").read_text(encoding="utf-8")
denies = extract_tar_deny(build_sh)
check(len(denies) == 21,
      "all 21 TAR_DENY patterns of build.sh extracted (got %d)" % len(denies))
for target in rel_paths:
    hit = [p for p in denies if re.search(p, target)]
    check(not hit, "no TAR_DENY pattern drops %s from either ISO: %r"
          % (target, hit))
check(entry is not None and entry["installer"] == "refresh"
      and "edition" not in str(entry.get("note", "")).lower(),
      "the shared rootfs carries the face into both editions")

# --- the reconciliation gauge covers the files ------------------------------
payload = b"fixture face bytes for the table gauge\n"
license_payload = b"fixture license bytes for the table gauge\n"
fixture = {
    "etc/hostname": {"data": b"factory\n"},
    "usr/share/fonts": {"kind": "dir"},
    "usr/share/fonts/opentype": {"kind": "dir"},
    "usr/share/fonts/opentype/noto": {"kind": "dir"},
    "usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc": {"data": payload},
    "usr/share/doc": {"kind": "dir"},
    "usr/share/doc/fonts-noto-cjk": {"kind": "dir"},
    "usr/share/doc/fonts-noto-cjk/LICENSE": {"data": license_payload},
}
with tempfile.TemporaryDirectory() as td:
    tar_path = Path(td) / "rootfs.tar"
    with tarfile.open(tar_path, "w") as tar:
        for name, spec in sorted(fixture.items()):
            info = tarfile.TarInfo(name)
            info.mode = 0o755 if spec.get("kind") == "dir" else 0o644
            info.type = tarfile.DIRTYPE if spec.get("kind") == "dir" \
                else tarfile.REGTYPE
            info.size = 0
            if info.type == tarfile.REGTYPE:
                info.size = len(spec["data"])
            tar.addfile(info, io.BytesIO(spec["data"])
                        if info.type == tarfile.REGTYPE else None)
    records = manifest.table_from_tar(tar_path)
    for gauge_path, gauge_payload in (
            (SEAT_FONT_PATH.lstrip("/"), payload),
            ("usr/share/doc/fonts-noto-cjk/LICENSE", license_payload)):
        rec = records.get(gauge_path)
        check(rec is not None, "image table records %s" % gauge_path)
        if rec is not None:
            check(rec["type"] == "file" and rec["size"] == len(gauge_payload),
                  "image table records %s with its real size" % gauge_path)
            check(rec["sha256"] == hashlib.sha256(gauge_payload).hexdigest(),
                  "%s is not a secret class: the gauge keeps its digest"
                  % gauge_path)
    rules = manifest.load_rules(manifest.DEFAULT_RULES)
    for gauge_path in (SEAT_FONT_PATH.lstrip("/"),
                       "usr/share/doc/fonts-noto-cjk/LICENSE",
                       "usr/local/share/aikernel/fonts/LICENSE"):
        for cls in manifest.DIFF_CLASSES:
            item = {"path": gauge_path, "class": cls}
            check(manifest.rule_for(item, rules) is None,
                  "%s drift stays fail-closed (%s)" % (gauge_path, cls))

# --- honest failure when the repo lacks the font ---------------------------
with tempfile.TemporaryDirectory() as td:
    missing = FM.missing_refresh_artifacts(td)
    names = [path for path, _src, _recipe in missing]
    check(SEAT_FONT_PATH in names,
          "empty repo: the gate names the seat face as missing")
    license_missing = [path for path in names
                       if path == "/usr/share/doc/fonts-noto-cjk/LICENSE"
                       or path == "/usr/local/share/aikernel/fonts/LICENSE"]
    check(len(license_missing) == 2,
          "empty repo: the gate names the license files too (%d/2)"
          % len(license_missing))
missing_real = {path for path, _src, _recipe
                in FM.missing_refresh_artifacts(str(REPO))}
check(SEAT_FONT_PATH not in missing_real
      and not any(p.endswith("/LICENSE") for p in missing_real),
      "tracked files pass the gate in any checkout (only untracked build "
      "products may be absent)")
refresh_src = (REPO / "packaging/factory/refresh.py").read_text(encoding="utf-8")
check("missing_refresh_artifacts" in refresh_src,
      "refresh gates on missing artifacts before installing anything")
check('"/usr/share/fonts/opentype/noto"' in refresh_src,
      "refresh creates the face directory before the manifest loop")
check('"/usr/share/doc/fonts-noto-cjk"' in refresh_src,
      "refresh creates the license directory before the manifest loop")
check("NotoSansCJK-Regular.ttc" in refresh_src,
      "refresh carries a presence anchor for the face")

# --- companion pieces stay in step -----------------------------------------
ga = (REPO / ".gitattributes").read_text(encoding="utf-8")
check(re.search(r"^\*\.ttc binary$", ga, re.M) is not None,
      ".gitattributes marks the ttc container binary")
try:
    lock = json.loads((REPO / "build/third_party.lock.json")
                      .read_text(encoding="utf-8"))
    comp = next((c for c in lock["components"]
                 if c["name"] == "noto-sans-cjk-sc"), None)
    check(comp is not None, "third-party lock carries the seat face")
    if comp is not None:
        check(comp["license"] == ["OFL-1.1"], "lock records OFL-1.1")
        check(SEAT_FONT_SHA256 in set(comp["sha256"].values())
              and LICENSE_SHA256 in set(comp["sha256"].values()),
              "lock pins the face and the license file bytes")
        check("/usr/share/doc/fonts-noto-cjk/LICENSE" in comp["factory_paths"],
              "lock lists the shipped license file")
    mono = next((c for c in lock["components"]
                 if c["name"] == "noto-sans-mono-cjk-sc"), None)
    check(mono is not None
          and "/usr/local/share/aikernel/fonts/LICENSE" in mono["factory_paths"]
          and LICENSE_SHA256 in set(mono["sha256"].values()),
          "lock ships the license file with the mono face too")
    # the lock checker (third_party_lock.py --validate) rejects unsorted
    # orders; keep the entries we touched within its shape contract
    for touched in (comp, mono):
        if touched is None:
            continue
        check(list(touched["sha256"]) == sorted(touched["sha256"]),
              "%s: sha256 object keys sorted (checker contract)"
              % touched["name"])
        check(touched["factory_paths"] == sorted(touched["factory_paths"],
                                                 key=str),
              "%s: factory_paths sorted (checker contract)" % touched["name"])
        check(touched.get("repo_paths", []) ==
              sorted(touched.get("repo_paths", []), key=str),
              "%s: repo_paths sorted (checker contract)" % touched["name"])
except (OSError, ValueError, StopIteration) as exc:
    check(False, "third-party lock readable: %r" % (exc,))
inv = (REPO / "build/factory_tree_inventory.py").read_text(encoding="utf-8")
for needle in ('E("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", 3,',
               'E("/usr/share/doc/fonts-noto-cjk/LICENSE", 3, "noto-sans-cjk-sc",',
               'E("/usr/local/share/aikernel/fonts/LICENSE", 3, "noto-sans-mono-cjk-sc",'):
    check(needle in inv, "inventory evidence row present: %s" % needle[:52])

print("test_factory_seat_font: %d checks, %s"
      % (checks, "FAIL" if fails else "all pass"))
sys.exit(1 if fails else 0)
