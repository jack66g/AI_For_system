# -*- coding: utf-8 -*-
"""Aggregate references-raw.tsv by file for judgment work."""
import os, csv, collections

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "references-raw.tsv")
DST = os.path.join(HERE, "refs-by-file.tsv")

rows = []
with open(SRC, encoding="utf-8", newline="") as f:
    r = csv.reader(f, delimiter="\t")
    header = next(r)
    rows = list(r)

byfile = collections.defaultdict(lambda: collections.Counter())
for term, rel, line, ctx in rows:
    byfile[rel][term] += 1

agg = sorted(
    ((f, c["p3-tmp"], c["p4-scratch"], c["review-fuzz"], sum(c.values())) for f, c in byfile.items()),
    key=lambda x: (-x[4], x[0]),
)
with open(DST, "w", encoding="utf-8", newline="\n") as f:
    f.write("file\tp3-tmp\tp4-scratch\treview-fuzz\ttotal\n")
    for a in agg:
        f.write("\t".join(map(str, a)) + "\n")

print("files with refs:", len(agg))
print("files with >=10 refs:", sum(1 for a in agg if a[4] >= 10))
for a in agg[:30]:
    print(a)
