# -*- coding: utf-8 -*-
# 2026-12-15, the lead: copy the three build-machine decision tables into a
# fresh lanes directory with cross-lane duplicate ids removed. The first lane
# to judge an id owns it; a later duplicate is dropped only when both rows say
# keep, otherwise this stops without writing anything.
#   python -I -B -X utf8 l1_prepare.py <lanes dir> <out lanes dir>
import io
import os
import sys

lanes, out = sys.argv[1:3]
order = ("L1-home", "L1-aik-gui", "L1-unknown")
seen = {}
plans = {}
dropped = 0
for lane in order:
    with io.open(os.path.join(lanes, lane, "decide.tsv"), encoding="utf-8", newline="") as f:
        text = f.read().split("\n")
    header = text[0].rstrip("\r")
    cols = header.split("\t")
    ii, ia = cols.index("id"), cols.index("action")
    kept = []
    for line in text[1:]:
        if not line.strip():
            continue
        p = line.rstrip("\r").split("\t")
        rid = p[ii]
        if rid in seen:
            if not (seen[rid][1] == "keep" and p[ia] == "keep"):
                print("CONFLICT id", rid, seen[rid], (lane, p[ia]))
                sys.exit(1)
            dropped += 1
            continue
        seen[rid] = (lane, p[ia])
        kept.append(line.rstrip("\r"))
    plans[lane] = (header, kept)
for lane, (header, kept) in plans.items():
    d = os.path.join(out, lane)
    os.makedirs(d, exist_ok=True)
    with io.open(os.path.join(d, "decide.tsv"), "w", encoding="utf-8", newline="\n") as g:
        g.write(header + "\n" + "\n".join(kept) + "\n")
    print(lane, len(kept))
print("dropped keep/keep duplicates", dropped)
