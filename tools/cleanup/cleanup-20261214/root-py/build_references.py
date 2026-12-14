# -*- coding: utf-8 -*-
"""Build final references.tsv from the clean (junction-safe) references-raw.tsv.

Judgment method (documented in report.md):
  - every non-enumeration match line of the 32 citing files was reviewed;
  - enumeration snapshots (workspace inventories listing the 103 files) were
    reviewed at shape level (one sample line each) - they enumerate, not cite;
  - result: no md/tsv/txt treats the three temp dirs as must-keep evidence;
    several governance docs actively plan their deletion (with user approval).
  => judgment column is 历史提及 for all rows; nothing is marked 必留证据.
"""
import os, csv

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "references-raw.tsv")
DST = os.path.join(HERE, "references.tsv")
JUDGMENT = "历史提及"

rows = list(csv.reader(open(SRC, encoding="utf-8", newline=""), delimiter="\t"))
header, body = rows[0], rows[1:]
assert header == ["match", "file", "line", "context"], header

with open(DST, "w", encoding="utf-8", newline="\n") as f:
    f.write("match\tfile\tline\tcontext\tjudgment\n")
    for term, rel, lineno, ctx in body:
        f.write(f"{term}\t{rel}\t{lineno}\t{ctx}\t{JUDGMENT}\n")

print("rows written:", len(body), "->", DST)
