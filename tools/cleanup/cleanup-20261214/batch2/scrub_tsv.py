# -*- coding: utf-8 -*-
"""scrub_tsv.py — redact absolute local paths accidentally quoted inside
ws-decide.tsv basis/note columns. Plain line processing to preserve the
original raw TSV field format. Source files untouched.
"""
import os
import re

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
TSV = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "ws-decide.tsv"))

BS = chr(92)
re_rescue = re.compile("C:" + BS + BS + "Users" + BS + BS + "[^" + BS + BS + "]+\\Desktop\\AIKernel_rescue")
re_home = re.compile("C:" + BS + BS + "Users" + BS + BS + "[^" + BS + BS + "]+")
re_rescue_f = re.compile("C:/Users/[^/]+/Desktop/AIKernel_rescue")
re_home_f = re.compile("C:/Users/[^/]+")
re_user = re.compile("\u9ec4\u5c0f\u4e50")


def scrub(v):
    v2 = re_rescue.sub("<RESCUE_ROOT>", v)
    v2 = re_rescue_f.sub("<RESCUE_ROOT>", v2)
    v2 = re_home.sub("<HOME>", v2)
    v2 = re_home_f.sub("<HOME>", v2)
    v2 = re_user.sub("<USER>", v2)
    # collapse leftover "<HOME>" + "\Desktop\AIKernel_rescue" (first pass may
    # have consumed the user part only)
    tail = "<HOME>" + BS + "Desktop" + BS + "AIKernel_rescue"
    v2 = v2.replace(tail, "<RESCUE_ROOT>")
    return v2


n_lines = 0
n_scrub = 0
out = []
with open(TSV, "r", encoding="utf-8", newline="") as f:
    for line in f:
        line = line.rstrip("\n")
        parts = line.split("\t")
        changed = False
        for idx in (3, 5):
            if idx < len(parts):
                v2 = scrub(parts[idx])
                if v2 != parts[idx]:
                    parts[idx] = v2
                    changed = True
        n_scrub += changed
        out.append("\t".join(parts))
        n_lines += 1

with open(TSV, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(out) + "\n")

print("lines=%d rows_scrubbed=%d" % (n_lines, n_scrub))
