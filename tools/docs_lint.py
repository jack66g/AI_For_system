#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
# The document check, for every registration and later for the gate (governance task book, 4.6):
#
#   links      every relative link in a Markdown file must resolve, and its #anchor must be a
#              heading of the target file (GitHub's rule: lower case, punctuation dropped,
#              spaces to hyphens, second occurrence gets -1)
#   paths     a path in backticks that starts with work/, docs/ or artifacts/ must exist
#              under the root the check runs against.  Two layouts: workspace - the root
#              is the workspace root (--root defaults to the current directory);
#              repository - pass the repository root with --root and docs/... resolves
#              against that root.  It must exist
#              (reported as warnings: a plan may name a folder that does not exist yet)
#   endings   a file must not hold carriage returns (the house rule is LF)
#   header    with --header: the block at the top of the file must name the fixed fields
#
# usage: docs_lint.py [--root <workspace root>] [--header] <file or directory>...
# Exit status 1 when a link is broken or a file holds carriage returns.
import os
import re
import sys

LINK = re.compile(r"\]\(([^)\s]+)\)")
ROOTED = re.compile(r"`((?:work/|docs/|artifacts/|engineering/)[^`\s*<>|]+)`")
HEADER_FIELDS = ("状态", "适用版本", "最后复核")


def headings(text):
    found, seen = set(), {}
    fenced = False
    for line in text.split("\n"):
        if line.startswith("```"):
            fenced = not fenced
            continue
        if fenced or not line.startswith("#"):
            continue
        slug = re.sub(r"[^\w\- ]", "", line.lstrip("#").strip().lower()).replace(" ", "-")
        n = seen.get(slug, 0)
        seen[slug] = n + 1
        found.add(slug if n == 0 else "%s-%d" % (slug, n))
    return found


def strip_code(text):
    text = re.sub(r"```.*?```", "", text, flags=re.S)
    return re.sub(r"`[^`\n]*`", "", text)


def check(path, root, want_header):
    raw = open(path, "rb").read()
    text = raw.decode("utf-8", errors="replace")
    body = strip_code(text)
    folder = os.path.dirname(os.path.abspath(path))
    broken, anchors = [], []
    for target in sorted(set(LINK.findall(body))):
        if target.startswith(("http://", "https://", "mailto:")):
            continue
        name, _, anchor = target.partition("#")
        resolved = os.path.normpath(os.path.join(folder, name)) if name else os.path.abspath(path)
        if not os.path.exists(resolved):
            broken.append(target)
        elif anchor and os.path.isfile(resolved) and anchor not in headings(
                open(resolved, encoding="utf-8", errors="replace").read()):
            anchors.append(target)
    missing = sorted(set(p for p in ROOTED.findall(text) if not os.path.exists(os.path.join(root, p))))
    header_note = ""
    if want_header:
        top = text[:1500]
        absent = [field for field in HEADER_FIELDS if field not in top]
        if absent:
            header_note = "  header lacks: " + ", ".join(absent)
    return len(broken) + raw.count(b"\r"), broken, anchors, missing, raw.count(b"\r"), header_note


def main(argv):
    root, want_header, files, i = os.getcwd(), False, [], 0
    args = list(argv)
    while i < len(args):
        if args[i] == "--root":
            root, i = args[i + 1], i + 2
        elif args[i] == "--header":
            want_header, i = True, i + 1
        else:
            files.append(args[i]); i += 1
    paths = []
    for name in files:
        if os.path.isdir(name):
            for folder, dirs, names in os.walk(name):
                dirs[:] = [d for d in dirs if d not in (".git", "node_modules", "__pycache__")]
                paths += [os.path.join(folder, n) for n in sorted(names) if n.endswith(".md")]
        else:
            paths.append(name)
    bad = 0
    for path in paths:
        status, broken, anchors, missing, cr, header_note = check(path, root, want_header)
        bad += status
        print("%-78s broken=%d anchors=%d cr=%d paths-missing=%d%s" % (
            os.path.relpath(path, root).replace(os.sep, "/"), len(broken), len(anchors), cr, len(missing), header_note))
        for item in (broken + anchors)[:6]:
            print("      BROKEN " + item)
        if header_note:
            bad += 1
    print("files=%d  problems=%d" % (len(paths), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
