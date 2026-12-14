import os, sys, time
root = sys.argv[1]; outfile = sys.argv[2]; rawfile = sys.argv[3]
KEYS = ("archive", "attic", "bak", "old", "backup")
rows = []
with open(rawfile, encoding="utf-8") as fh:
    for ln in fh:
        rows.append(ln.rstrip("\n").split("\t"))

mdir = set(p[0] for p in rows if p[1] == "dir")
mfile = {p[0]: p for p in rows if p[1].startswith("file")}

def is_under(rel, anc):
    a = anc.replace("/", os.sep)
    return rel.startswith(a + os.sep)

topdirs = []
for d in sorted(mdir):
    if any(o != d and is_under(d, o) for o in mdir):
        continue
    topdirs.append(d)

def agg(top):
    tp = os.path.join(root, top)
    n = 0; tot = 0; mt = 0
    for dp, dn, fn in os.walk(tp):
        dn[:] = [d for d in dn if d != ".git"]
        for f in fn:
            fp = os.path.join(dp, f)
            try:
                st = os.stat(fp); n += 1; tot += st.st_size
                if st.st_mtime > mt: mt = st.st_mtime
            except OSError:
                n += 1
    return n, tot, mt

out = []
for d in topdirs:
    n, tot, mt = agg(d)
    mts = time.strftime("%Y-%m-%d %H:%M", time.localtime(mt)) if mt else "-"
    out.append((d.replace(os.sep, "/"), "dir", n, tot, mts))

standalone = []
for rel, p in sorted(mfile.items()):
    if any(is_under(rel, d) for d in mdir):
        continue
    standalone.append((rel, "file", 1, int(p[2]), p[4]))

with open(outfile, "w", encoding="utf-8", newline="\n") as fh:
    for rel, kind, n, tot, mts in out + standalone:
        fh.write(f"{rel}\t{kind}\t{n}\t{tot}\t{mts}\n")
print(f"top-level dirs: {len(out)}  standalone files: {len(standalone)}")
