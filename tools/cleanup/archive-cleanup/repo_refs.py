import sys, os, re, json, posixpath, subprocess
from collections import defaultdict

repo = sys.argv[1]
outdir = sys.argv[2]

def git(*args):
    p = subprocess.run(["git", "-C", repo, *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True)
    return p.stdout

all_files = git("ls-files").decode("utf-8").splitlines()
archive_files = sorted([f for f in all_files if f.startswith("docs/archive/") or f.startswith("docs/misc/")])

non_arch_docs_all = [f for f in all_files if f.startswith("docs/") and not (f.startswith("docs/archive/") or f.startswith("docs/misc/"))]
non_arch_docs = [f for f in non_arch_docs_all if os.path.splitext(f)[1] in (".md", ".tsv", ".py", ".sh")]
code_dirs = [f for f in all_files if f.startswith(("tools/", "tests/", "build/", "packaging/"))]
scope_non_arch = sorted(set(non_arch_docs + code_dirs))

print(f"archive={len(archive_files)}  scope_non_arch={len(scope_non_arch)}  (docs md/tsv/py/sh={len(non_arch_docs)}, tools/tests/build/packaging={len(code_dirs)})")

# Load content of scope_non_arch files (blob content via git show --batch)
contents = {}
for f in scope_non_arch:
    contents[f] = git("show", f"HEAD:{f}").decode("utf-8", "replace")

# Load content of archive files (for archive-to-archive references)
arch_contents = {}
for f in archive_files:
    arch_contents[f] = git("show", f"HEAD:{f}").decode("utf-8", "replace")

# Reference patterns per archive file: exact full path, relative (without docs/ prefix), bare basename
refs_ext_active = defaultdict(set)   # archive file -> set of active files referencing
refs_ext_archive = defaultdict(set)  # archive file -> set of other archive files referencing

def find_refs(target, content, src_file, ext_map):
    # target is like docs/archive/xxx.md
    b = posixpath.basename(target)
    stem = os.path.splitext(b)[0]
    hits = []
    # Full path: docs/archive/xxx.md or docs/misc/xxx.md (exact)
    if re.search(r'(?<![\w./-])' + re.escape(target) + r'(?![\w.-])', content):
        hits.append("full")
    # No 'docs/' prefix: archive/xxx.md or misc/xxx.md
    rel = target[len("docs/"):]
    if re.search(r'(?<![\w./-])' + re.escape(rel) + r'(?![\w.-])', content):
        hits.append("noprofx")
    # Bare basename with ext: xxx.md (word boundary, not preceded by path chars)
    if re.search(r'(?<![\w./-])' + re.escape(b) + r'(?![\w.-])', content):
        hits.append("bare")
    # Bare stem: xxx (only if unique basename)
    return hits

for target in archive_files:
    b = posixpath.basename(target)
    for src in scope_non_arch:
        hits = find_refs(target, contents[src], src, None)
        if hits:
            refs_ext_active[target].add((src, ",".join(hits)))
    for src in archive_files:
        if src == target:
            continue
        hits = find_refs(target, arch_contents[src], src, None)
        if hits:
            refs_ext_archive[target].add((src, ",".join(hits)))

# Save results
import csv
with open(os.path.join(outdir, "raw_refs.json"), "w", encoding="utf-8", newline="\n") as fh:
    json.dump({t: {"active": sorted(refs_ext_active.get(t, set())),
                   "archive": sorted(refs_ext_archive.get(t, set()))} for t in archive_files},
              fh, ensure_ascii=False, indent=1)

n_active = sum(1 for t in archive_files if refs_ext_active.get(t))
print(f"Archive files referenced by active scope: {n_active}/{len(archive_files)}")
for t in archive_files:
    a = refs_ext_active.get(t, set())
    r = refs_ext_archive.get(t, set())
    if a:
        print(f"ACTIVE-REF: {t}")
        for s, h in sorted(a):
            print(f"    {h}: {s}")
