import sys, os, re, json, posixpath, subprocess
from collections import defaultdict

repo = sys.argv[1]
outdir = sys.argv[2]

def git(*args):
    return subprocess.run(["git", "-C", repo, *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True).stdout

all_files = git("ls-files").decode("utf-8").splitlines()
archive_files = sorted([f for f in all_files if f.startswith("docs/archive/") or f.startswith("docs/misc/")])

non_arch_docs_all = [f for f in all_files if f.startswith("docs/") and not (f.startswith("docs/archive/") or f.startswith("docs/misc/"))]
non_arch_docs = [f for f in non_arch_docs_all if os.path.splitext(f)[1] in (".md", ".tsv", ".py", ".sh")]
code_dirs = [f for f in all_files if f.startswith(("tools/", "tests/", "build/", "packaging/"))]
scope_non_arch = sorted(set(non_arch_docs + code_dirs))

contents = {}
for f in scope_non_arch:
    contents[f] = git("show", f"HEAD:{f}").decode("utf-8", "replace")

# Pattern check: look at surrounding context of each "bare" hit to judge whether it truly refers to archive file
# A hit is REAL if the matched token has "archive" somewhere in its path prefix or line context,
# or the stem is unique enough that it must be the archive file.
#
# More precise approach: build actual link/mention regexes:
#  - link: [text](path) where path resolves to the target
#  - path mention: token containing target path or suffix
# Let's extract for each (src,target) the actual matched snippets for manual review.

snippets = defaultdict(list)

def collect(target, src, content):
    b = posixpath.basename(target)
    rel = target[len("docs/"):]
    lines = content.splitlines()
    for i, ln in enumerate(lines, 1):
        for pat in (re.escape(target), re.escape(rel)):
            m = re.search(r'(?<![\w./-])' + pat + r'(?![\w.-])', ln)
            if m:
                snippets[(target, src)].append((i, "path", ln.strip()[:200]))
                break
        else:
            m = re.search(r'(?<![\w./-])' + re.escape(b) + r'(?![\w.-])', ln)
            if m:
                snippets[(target, src)].append((i, "bare", ln.strip()[:200]))

for target in archive_files:
    b = posixpath.basename(target)
    for src in scope_non_arch:
        collect(target, src, contents[src])

# Emit per-target snippets for bare hits only (path hits are exact)
with open(os.path.join(outdir, "bare_hit_snippets.txt"), "w", encoding="utf-8", newline="\n") as fh:
    for (t, s), lst in sorted(snippets.items()):
        bare_only = [x for x in lst if x[1] == "bare"]
        if not bare_only:
            continue
        fh.write(f"### {t}  <-  {s}\n")
        for i, kind, txt in lst[:5]:
            fh.write(f"  L{i} [{kind}] {txt}\n")
        fh.write("\n")
print(f"wrote snippets for {len(snippets)} (target,src) pairs")
