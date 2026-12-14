# -*- coding: utf-8 -*-
"""ws_rescan.py — post-cleanup residual audit (read-only).

Usage: python -I -B -X utf8 ws_rescan.py <rescue_root>
"""
import os
import re
import stat
import csv
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(sys.argv[1])
LONG = "\\\\?\\" + ROOT
RE_SO = re.compile(r"\.so(\.\d+)+$")

ZONES = ("archive", "attic", "artifacts/archive", "work/p3-tmp", "work/p4-scratch", "work/review-fuzz")


def is_rep(st):
    return bool(getattr(st, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)


def walk_rel(start_rel):
    out = []
    start = os.path.join(LONG, start_rel.replace("/", "\\"))
    if not os.path.isdir(start):
        return out, 0

    def rec(dl, dr):
        try:
            entries = list(os.scandir(dl))
        except OSError:
            return
        for ent in entries:
            try:
                st = ent.stat(follow_symlinks=False)
            except OSError:
                continue
            rel = dr + "/" + ent.name
            if is_rep(st):
                continue
            if ent.is_dir(follow_symlinks=False):
                rec(os.path.join(LONG, rel.replace("/", "\\")), rel)
            else:
                out.append((rel, st.st_size))
    rec(start, start_rel)
    return out, len(os.listdir(start))


# 1. PENDING rows intact
rows = list(csv.reader(open(os.path.join(SCRIPT_DIR, "ws-decide.tsv"), encoding="utf-8"), delimiter="\t"))[1:]
pend = [r for r in rows if r[2] == "PENDING"]
missing = [r[0] for r in pend if not os.path.lexists(os.path.join(LONG, r[0].replace("/", "\\")))]
print("PENDING rows=%d missing_after_cleanup=%d" % (len(pend), len(missing)))
for m in missing[:10]:
    print("  MISSING " + m)

# 2. zone residuals: files remaining + regen-suffix leftovers + empty dirs
for z in ZONES:
    files, top = walk_rel(z)
    resid = [rel for rel, _ in files
             if rel.rsplit("/", 1)[-1].lower().endswith((".pyc", ".pyo", ".o", ".a", ".elf"))
             or rel.rsplit("/", 1)[-1].lower().endswith(".so")
             or RE_SO.search(rel.rsplit("/", 1)[-1].lower())]
    empties = []

    def empt(dl, dr):
        try:
            entries = list(os.scandir(dl))
        except OSError:
            return
        if not entries:
            empties.append(dr)
            return
        for ent in entries:
            try:
                st = ent.stat(follow_symlinks=False)
            except OSError:
                continue
            if is_rep(st) or not ent.is_dir(follow_symlinks=False):
                continue
            empt(os.path.join(LONG, (dr + "/" + ent.name).replace("/", "\\")), dr + "/" + ent.name)
    empt(os.path.join(LONG, z.replace("/", "\\")), z)
    print("zone %-22s files_remaining=%-6d bytes=%-12d regen_residual=%d empty_dirs=%d %s" % (
        z, len(files), sum(s for _, s in files), len(resid), len(empties),
        ("empties=" + ",".join(empties[:5])) if empties else ""))

# 3. temp-audit residuals under work/ excluding the main file
ta = []
for z in ("work",):
    files, _t = walk_rel(z)
    for rel, _s in files:
        base = rel.rsplit("/", 1)[-1].lower()
        if "temp-audit" in base and rel != "work/governance/temp-audit.md":
            ta.append(rel)
print("temp-audit named residual under work/ (excl main): %d %s" % (len(ta), ta[:6]))

# 4. tilde dir state
til = os.path.join(LONG, "~")
print("tilde exists=%s entries=%s" % (os.path.isdir(til), os.listdir(til) if os.path.isdir(til) else "-"))

# 5. sweep rows sanity: every post-sweep e-row must be inside zones / tilde / bak areas outside kept dirs
KEPT = ("work/gui-refresh/accept/cleanup-20261214", "work/gui-refresh/accept/archive-cleanup-20261214",
        "work/gui-refresh/accept/_verify/lead-gov-landing", "work/gui-refresh/accept/_verify/lead-dispatch",
        "work/gui-refresh/accept/iso-run-20261214", "work/gui-refresh/accept/promo-video-20261214",
        "work/gui-refresh/accept/tree-index-20261214", "work/gui-refresh/accept/bench-probe-fix2",
        "work/governance/round2-prep", "work/governance/engineering-rules", "work/governance/workspace-endstate")
bad = []
n_sweep = 0
for r in rows:
    if r[2] != "e" or not r[0]:
        continue
for line in open(os.path.join(SCRIPT_DIR, "ws-deleted.tsv"), encoding="utf-8"):
    p = line.rstrip("\n").split("\t")
    if len(p) == 5 and p[3] == "e":
        n_sweep += 1
        rel = p[0]
        ok = any(rel == z or rel.startswith(z + "/") for z in ZONES) or rel == "~" or rel.startswith("~/")
        if not ok:
            if rel.startswith("work/gui-refresh/accept/") or rel.startswith("work/governance/"):
                if any(rel == k or rel.startswith(k + "/") for k in KEPT):
                    ok = False
                elif any(seg in ("bak", "_bak") for seg in rel.split("/")[:-1]) or \
                        rel.rsplit("/", 1)[-1] in ("bak", "_bak"):
                    ok = True
        if not ok:
            bad.append(rel)
print("e-rows in delete log=%d outside_allowed_areas=%d %s" % (n_sweep, len(bad), bad[:6]))
