import os, sys, time
root = sys.argv[1]
outfile = sys.argv[2]
KEYS = ("archive", "attic", "bak", "old", "backup")
PRUNE = [
    os.path.join(root, "work", "142"),
    os.path.join(root, "work", "refactor"),
    os.path.join(root, "AIKernel"),
    os.path.join(root, "work", "wt-gui-refresh"),
    os.path.join(root, "work", "gui-refresh", "accept", "bin"),
    os.path.join(root, "work", "gui-refresh", "accept", "secrets-0012"),
    os.path.join(root, "work", "gui-refresh", "accept", "x11dev", "downloads"),
]
def pruned(p):
    for d in PRUNE:
        if p == d or p.startswith(d + os.sep):
            return True
    return False

matches = []  # (path, kind, size, files, maxmtime)
for dirpath, dirnames, filenames in os.walk(root):
    # prune forbidden and .git
    dirnames[:] = [d for d in dirnames if not pruned(os.path.join(dirpath, d)) and d not in (".git",)]
    dirnames.sort()
    for name in sorted(filenames):
        low = name.lower()
        if any(k in low for k in KEYS):
            p = os.path.join(dirpath, name)
            try:
                st = os.stat(p)
                matches.append((os.path.relpath(p, root), "file", st.st_size, "", st.st_mtime))
            except OSError as e:
                matches.append((os.path.relpath(p, root), "file-ERR", 0, "", 0))
    for name in sorted(dirnames):
        low = name.lower()
        if any(k in low for k in KEYS):
            p = os.path.join(dirpath, name)
            n = 0; tot = 0; mt = 0
            for dp, dn, fn in os.walk(p):
                dn[:] = [d for d in dn if d != ".git"]
                for f in fn:
                    fp = os.path.join(dp, f)
                    try:
                        st = os.stat(fp)
                        n += 1; tot += st.st_size
                        if st.st_mtime > mt: mt = st.st_mtime
                    except OSError:
                        n += 1
            matches.append((os.path.relpath(p, root), "dir", tot, n, mt))

with open(outfile, "w", encoding="utf-8", newline="\n") as fh:
    for rel, kind, size, n, mt in matches:
        mts = time.strftime("%Y-%m-%d %H:%M", time.localtime(mt)) if mt else "-"
        fh.write(f"{rel}\t{kind}\t{size}\t{n}\t{mts}\n")
print(f"matches: {len(matches)}")
