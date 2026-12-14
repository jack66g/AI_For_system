# -*- coding: utf-8 -*-
"""final_check.py — deliverable format check + local-path leak scan."""
import os

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DELIV = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))
ROOT = os.path.abspath(os.path.join(DELIV, "..", "..", ".."))

files = [
    "ws-decide.tsv",
    "ws-deleted.tsv",
    "report.md",
    "NOTES.md",
    "NOTES-batch1-archived.md",
    "report-batch1-archived.md",
    "scripts2/du-before.tsv",
    "scripts2/du-after.tsv",
    "scripts2/du-before-work.tsv",
    "scripts2/ws-scanstats.json",
    "scripts2/ws-deletestats.json",
    "scripts2/ws_scan.py",
    "scripts2/ws_delete.py",
    "scripts2/ws_verify.py",
    "scripts2/ws_rescan.py",
    "scripts2/probe1.py",
    "scripts2/verify_blobhash.py",
    "scripts2/final_check.py",
]

ok = True
for f in files:
    p = os.path.join(DELIV, f.replace("/", os.sep))
    b = open(p, "rb").read()
    crlf = b.count(b"\r\n")
    bom = b.startswith(b"\xef\xbb\xbf")
    tailnl = b.endswith(b"\n")
    good = crlf == 0 and not bom and tailnl
    ok = ok and good
    print(("OK " if good else "BAD"), f)

patterns = [chr(40644) + chr(23567) + chr(20048),
            "C:" + chr(92) + "Users",
            "C:" + chr(47) + "Users",
            "USER" + "PROFILE", "App" + "Data", "zcode" + "-bash",
            "Desktop" + chr(92)]
leaks = []
for f in files:
    p = os.path.join(DELIV, f.replace("/", os.sep))
    t = open(p, "r", encoding="utf-8", errors="replace").read()
    for pat in patterns:
        if pat in t:
            leaks.append((f, pat))
print("FORMAT:", "ALL OK" if ok else "SOME BAD")
print("LEAK:", leaks if leaks else "none")
