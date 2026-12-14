# Integrity manifest for an evidence pack that has no copy script of its own.
#
# Packs assembled by make_step04_artifacts.py and make_multilingual_artifacts.py carry a
# sources.txt that says where each file came from. The other packs were assembled by hand
# over several rounds; for them this writes a manifest of what is there now -- path, bytes,
# sha256 -- so that a later check can tell whether anything in the pack moved or changed.
#
# usage: pack_manifest.py make <pack dir> [<pack dir>...]
#        pack_manifest.py check <pack dir> [<pack dir>...]
#
# make   writes sources.txt in each pack (every file except sources.txt itself, sorted by path)
# check  recomputes and reports files that are missing, extra or changed; exit status 1 if any
import hashlib
import os
import sys

NAME = "sources.txt"


def scan(root):
    rows = []
    for folder, dirs, files in os.walk(root):
        dirs[:] = [d for d in dirs if d != ".git"]
        for name in files:
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            if rel == NAME:
                continue
            data = open(path, "rb").read()
            rows.append((rel, len(data), hashlib.sha256(data).hexdigest()))
    return sorted(rows)


def load(root):
    path = os.path.join(root, NAME)
    if not os.path.exists(path):
        return None
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                rel, size, digest = line.rstrip("\n").split("\t")
                rows.append((rel, int(size), digest))
    return sorted(rows)


def make(root):
    rows = scan(root)
    with open(os.path.join(root, NAME), "w", encoding="utf-8", newline="\n") as f:
        f.write("# path\tbytes\tsha256\n")
        for row in rows:
            f.write("%s\t%d\t%s\n" % row)
    print("%-52s %4d files" % (os.path.basename(os.path.normpath(root)), len(rows)))
    return 0


def check(root):
    have, want = load(root), scan(root)
    if have is None:
        print("%-52s no %s" % (os.path.basename(os.path.normpath(root)), NAME))
        return 1
    h = {r[0]: r[1:] for r in have}
    w = {r[0]: r[1:] for r in want}
    missing = sorted(p for p in h if p not in w)
    extra = sorted(p for p in w if p not in h)
    changed = sorted(p for p in h if p in w and h[p] != w[p])
    for title, items in (("missing", missing), ("extra", extra), ("changed", changed)):
        for p in items[:10]:
            print("   %-8s %s" % (title, p))
    ok = not (missing or extra or changed)
    print("%-52s %4d files  %s" % (os.path.basename(os.path.normpath(root)), len(want), "same as manifest" if ok else "DIFFERS"))
    return 0 if ok else 1


def main(argv):
    if len(argv) >= 2 and argv[0] == "make":
        return max(make(root) for root in argv[1:])
    if len(argv) >= 2 and argv[0] == "check":
        return max(check(root) for root in argv[1:])
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
