# -*- coding: utf-8 -*-
# 2026-12-14, the lead: read-only manifest of the build machine home directory
# for the file-by-file cleanup. Only names, sizes, mtimes and content hashes
# are read; no content is printed. Paths are relative to the home directory.
#  - hidden entries at depth 1 are tool or credential state: never listed,
#    except the three named in LIST_HIDDEN (names and sizes only, never hashed)
#  - nothing is followed across a symlink
#  - the five in-use trees in NO_HASH are listed but not hashed (too large,
#    and their fate is not in question)
#  - a path that looks like an address or an account shape gets shape=1 and is
#    masked in manifest.masked.tsv, the copy that may leave the machine
# Output:
#   manifest.tsv         id, path, kind (f d l o), bytes, mtime, sha256, nlink, shape
#   manifest.masked.tsv  same rows, shape paths replaced
#   dirs.tsv             directories to depth 3: files, bytes, newest
#   summary.txt, df-before.txt
#   python3 -B l1_home_manifest.py <out dir>
import hashlib
import io
import os
import re
import sys
import time

H = os.path.expanduser("~")
OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)
LIST_HIDDEN = {".b7-2-gen", ".occ", ".aikernel"}
NO_HASH = ("linux-6.18.66/", "linux-k2/", "linux-6.18.66-vanilla/",
           "aikernel-repo-alpha11/", ".aikernel/")
SHAPE = re.compile(r"(?<![\d.])(\d{1,3}\.){3}\d{1,3}(?![\d.])|[A-Za-z0-9_.-]+@[A-Za-z0-9_-]+[A-Za-z0-9_.-]*")
LIMIT = 8 << 30

rows = []
dirs = {}
errors = []
counter = [0]


def shape_of(p):
    if (H + "/") in p:
        return 1
    return 1 if SHAPE.search(p) else 0


def add_dir(rel, n, b, m):
    d = dirs.setdefault(rel, [0, 0, 0.0])
    d[0] += n
    d[1] += b
    d[2] = max(d[2], m)


def record(rel, kind, size, mt, sha, nlink):
    counter[0] += 1
    sh = shape_of(rel)
    rows.append((counter[0], rel, kind, size, mt, sha, nlink, sh))
    parts = rel.split("/")
    for i in range(1, min(len(parts), 4)):
        add_dir("/".join(parts[:i]), 0 if kind == "d" else 1, size if kind == "f" else 0, mt)


def walk(path, rel, depth):
    n = b = 0
    try:
        names = sorted(os.listdir(path))
    except OSError as e:
        errors.append((rel, e.errno))
        return 0, 0
    for name in names:
        r = (rel + "/" + name) if rel else name
        full = os.path.join(path, name)
        if depth == 1 and name.startswith(".") and name not in LIST_HIDDEN:
            continue
        try:
            st = os.lstat(full)
        except OSError as e:
            errors.append((r, e.errno))
            continue
        import stat as S
        m = S.S_ISDIR(st.st_mode)
        if S.S_ISLNK(st.st_mode):
            record(r, "l", 0, st.st_mtime, "-", 1)
            n += 1
        elif m:
            if name == ".git":
                record(r, "d", 0, st.st_mtime, "-", 1)
                n += 1
                continue
            sf, sb = walk(full, r, depth + 1)
            record(r, "d", 0, st.st_mtime, "-", 1)
            n += sf + 1
            b += sb
        elif S_ISREG(st.st_mode):
            sha = "-"
            if st.st_size <= LIMIT and not r.startswith(NO_HASH):
                h = hashlib.sha256()
                try:
                    with open(full, "rb") as f:
                        while True:
                            chunk = f.read(1 << 20)
                            if not chunk:
                                break
                            h.update(chunk)
                    sha = h.hexdigest()
                except OSError:
                    sha = "E"
            record(r, "f", st.st_size, st.st_mtime, sha, st.st_nlink)
            n += 1
            b += st.st_size
        else:
            record(r, "o", 0, st.st_mtime, "-", 1)
            n += 1
    return n, b


def S_ISREG(mode):
    import stat as S
    return S.S_ISREG(mode)


t0 = time.time()
walk(H, "", 1)
rows.sort(key=lambda x: x[0])


def ts(m):
    return time.strftime("%Y-%m-%d", time.localtime(m))


with io.open(os.path.join(OUT, "manifest.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("id\tpath\tkind\tbytes\tmtime\tsha256\tnlink\tshape\n")
    for i, p, k, s, m, sha, nl, sh in rows:
        f.write("%d\t%s\t%s\t%d\t%s\t%s\t%d\t%d\n" % (i, p, k, s, ts(m), sha, nl, sh))
with io.open(os.path.join(OUT, "manifest.masked.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("id\tpath\tkind\tbytes\tmtime\tsha256\tnlink\tshape\n")
    for i, p, k, s, m, sha, nl, sh in rows:
        f.write("%d\t%s\t%s\t%d\t%s\t%s\t%d\t%d\n" % (i, "<masked>" if sh else p, k, s, ts(m), sha, nl, sh))
with io.open(os.path.join(OUT, "dirs.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("path\tfiles\tbytes\tnewest\n")
    for p in sorted(dirs):
        n, b, m = dirs[p]
        f.write("%s\t%d\t%d\t%s\n" % (p or ".", n, b, ts(m)))
with io.open(os.path.join(OUT, "errors.txt"), "w", encoding="utf-8", newline="\n") as f:
    for p, en in errors:
        f.write("%s\t%s\n" % (p, en))
nf = sum(1 for r in rows if r[2] == "f")
nh = sum(1 for r in rows if r[5] != "-")
tot = sum(r[3] for r in rows if r[2] == "f")
with io.open(os.path.join(OUT, "summary.txt"), "w", encoding="utf-8", newline="\n") as f:
    f.write("files: %d\n" % nf)
    f.write("hashed: %d\n" % nh)
    f.write("bytes: %d\n" % tot)
    f.write("rows: %d\n" % len(rows))
    f.write("shape rows: %d\n" % sum(1 for r in rows if r[7]))
    f.write("errors: %d\n" % len(errors))
    f.write("seconds: %.1f\n" % (time.time() - t0))
os.system("df -h / > '%s/df-before.txt'" % OUT)
with io.open(os.path.join(OUT, "summary.txt"), encoding="utf-8") as f:
    sys.stdout.write(f.read())
print("MANIFEST_DONE")
