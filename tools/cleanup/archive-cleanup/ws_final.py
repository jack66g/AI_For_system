import os, sys, time
root = sys.argv[1]; outfile = sys.argv[2]; rawfile = sys.argv[3]
rows = []
with open(rawfile, encoding="utf-8") as fh:
    for ln in fh:
        rows.append(ln.rstrip("\n").split("\t"))
mdir = set(p[0] for p in rows if p[1] == "dir")
mfile = [p for p in rows if p[1].startswith("file")]
def is_under(rel, anc):
    a = anc.replace("/", os.sep)
    return rel.startswith(a + os.sep)
topdirs = [d for d in sorted(mdir) if not any(o != d and is_under(d, o) for o in mdir)]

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

# standalone matched files grouped by parent directory
groups = {}
for rel, kind, size, n, mt in mfile:
    if any(is_under(rel, d) for d in mdir):
        continue
    par = os.path.dirname(rel).replace(os.sep, "/") or "."
    g = groups.setdefault(par, [0, 0, 0.0])
    g[0] += 1
    try: g[1] += int(size)
    except ValueError: pass
    try:
        t = time.mktime(time.strptime(mt, "%Y-%m-%d %H:%M"))
        if t > g[2]: g[2] = t
    except ValueError: pass
for par in sorted(groups):
    n, tot, mt = groups[par]
    mts = time.strftime("%Y-%m-%d %H:%M", time.localtime(mt)) if mt else "-"
    out.append((par, "bak-files-in-dir", n, tot, mts))

with open(outfile, "w", encoding="utf-8", newline="\n") as fh:
    for rel, kind, n, tot, mts in out:
        fh.write(f"{rel}\t{kind}\t{n}\t{tot}\t{mts}\n")
nd = sum(1 for r in out if r[1] == "dir"); nf = len(out) - nd
tf = sum(r[2] for r in out); tb = sum(r[3] for r in out)
print(f"rows={len(out)} (dirs={nd}, bak-file-groups={nf}) files={tf} bytes={tb}")
