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
exts = defaultdict(int)
for f in non_arch_docs_all:
    exts[os.path.splitext(f)[1]] += 1
print("Non-archive docs/ extensions:", dict(exts))

non_arch_docs = [f for f in non_arch_docs_all if os.path.splitext(f)[1] in (".md", ".tsv", ".py", ".sh")]
code_dirs = [f for f in all_files if f.startswith(("tools/", "tests/", "build/", "packaging/"))]
scope_non_arch = sorted(set(non_arch_docs + code_dirs))
other_files = sorted(set(all_files) - set(archive_files) - set(scope_non_arch))

print(f"Counts: archive={len(archive_files)}, scope_non_arch={len(scope_non_arch)} (docs={len(non_arch_docs)}, code_dirs={len(code_dirs)}), other={len(other_files)}")

active_basenames = defaultdict(list)
for f in non_arch_docs_all:
    active_basenames[posixpath.basename(f)].append(f)

arch_basenames = defaultdict(list)
for f in archive_files:
    arch_basenames[posixpath.basename(f)].append(f)

print("\n=== Archive basenames that collide with active docs or multiple archive files ===")
for bn, paths in sorted(arch_basenames.items()):
    if len(paths) > 1 or bn in active_basenames:
        print(f"  {bn}: archive={paths} | active={active_basenames.get(bn, [])}")
