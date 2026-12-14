#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
# Tree check for the source size rule (source-tree handbook, rules for writing
# code, rule 5): under user/, a .c or .h file that reaches the threshold
# (2,000 lines) must be on the frozen list, and the list only shrinks.  Line
# counts follow the frozen list convention: the number of newline bytes.
#
#   paths    enumerated from the committed tree (git ls-tree -r --name-only
#            <rev>, so the check follows --rev) or injected with --git-list
#            for tests; only user/ sources count in both modes
#   lines    counted from git blob objects in git mode; from the files on
#            disk under the repo root in injected mode (tests run without a
#            real repository)
#   list     the frozen list; rows whose path is no longer on the tree are
#            reported and left to a human (the list only shrinks), they do
#            not fail the check
#   baseline with --baseline, a row present now but absent from the baseline
#            fails the check: the list may shrink, never grow
#
# usage:
#   check_size_threshold.py [--repo <repo>] [--rev <rev>] [--threshold <n>]
#                           [--list <frozen list>] [--baseline <old list>]
#                           [--git-list <path list>]
# Exit status: 0 ok; 1 check failed; 2 usage or environment error.
# Output reports paths and numbers only, never file contents.
import argparse
import os
import subprocess
import sys

DEFAULT_LIST = "../docs/architecture/engineering/frozen-large-files.tsv"
DEFAULT_THRESHOLD = 2000


def is_source(path):
    return path.startswith("user/") and path.endswith((".c", ".h"))


def find_repo(start):
    p = os.path.abspath(start)
    while True:
        if os.path.exists(os.path.join(p, ".git")):
            return p
        parent = os.path.dirname(p)
        if parent == p:
            return None
        p = parent


def under_root(root, path):
    return path if os.path.isabs(path) else os.path.join(root, path)


def read_path_list(path):
    paths = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if line and not line.startswith("#"):
                paths.append(line)
    return paths


def read_frozen_list(path):
    rows = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip("\r\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            cells = line.split("\t")
            if cells[0].strip() == "path":
                continue
            rows.append(cells[0].strip())
    return rows


def git_out(repo, args):
    proc = subprocess.run(["git", "-C", repo] + args, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr.decode("utf-8", errors="replace"))
        return None
    return proc.stdout


def tree_paths(repo, rev):
    data = git_out(repo, ["ls-tree", "-r", "--name-only", rev])
    if data is None:
        return None
    return sorted(p for p in data.decode("utf-8", errors="replace").splitlines()
                  if is_source(p))


def blob_line_counts(repo, rev, paths):
    payload = "".join("%s:%s\n" % (rev, p) for p in paths).encode("utf-8")
    proc = subprocess.run(["git", "-C", repo, "cat-file", "--batch"],
                          input=payload, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr.decode("utf-8", errors="replace"))
        return None
    data = proc.stdout
    counts, pos = {}, 0
    for path in paths:
        nl = data.index(b"\n", pos)
        header = data[pos:nl].rsplit(b" ", 1)
        if len(header) != 2 or not header[1].isdigit():
            sys.stderr.write("cat-file --batch: unexpected header for %s\n" % path)
            return None
        size = int(header[1])
        counts[path] = data[nl + 1:nl + 1 + size].count(b"\n")
        pos = nl + 1 + size + 1
    return counts


def disk_line_counts(repo, paths):
    counts = {}
    for path in paths:
        full = os.path.join(repo, path.replace("/", os.sep))
        if not os.path.isfile(full):
            counts[path] = None
        else:
            with open(full, "rb") as f:
                counts[path] = f.read().count(b"\n")
    return counts


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="source size threshold check: files over the threshold must be "
                    "on the frozen list; the list only shrinks")
    ap.add_argument("--repo", help="repository root (default: walk up from the "
                                   "current directory looking for .git)")
    ap.add_argument("--rev", default="HEAD",
                    help="commit to check (default: HEAD)")
    ap.add_argument("--threshold", type=int, default=DEFAULT_THRESHOLD,
                    help="line threshold (default: %d)" % DEFAULT_THRESHOLD)
    ap.add_argument("--list", dest="list_path", default=DEFAULT_LIST,
                    help="frozen list, relative to the repo root or sibling docs (default: %s)"
                         % DEFAULT_LIST)
    ap.add_argument("--baseline",
                    help="old frozen list; the current list must not add rows "
                         "beyond it")
    ap.add_argument("--git-list", dest="git_list",
                    help="injected path list for tests: one path per line, "
                         "# comments; line counts come from the files on disk")
    args = ap.parse_args(argv)

    repo = args.repo or find_repo(os.getcwd())
    if not repo:
        ap.error("no repository found from the current directory; pass --repo")

    if args.git_list:
        try:
            injected = read_path_list(under_root(repo, args.git_list))
        except OSError as exc:
            sys.stderr.write("cannot read --git-list: %s\n" % exc)
            return 2
        paths = sorted(p for p in injected if is_source(p))
        counts = disk_line_counts(repo, paths)
        rev_label = "injected"
    else:
        paths = tree_paths(repo, args.rev)
        rev_label = args.rev
        if paths is None:
            return 2
        counts = blob_line_counts(repo, args.rev, paths)
        if counts is None:
            return 2

    try:
        frozen = read_frozen_list(under_root(repo, args.list_path))
    except OSError as exc:
        sys.stderr.write("cannot read the frozen list: %s\n" % exc)
        return 2

    listed = set(frozen)
    enumerated = set(paths)
    over = sorted((p, counts[p]) for p in paths if counts[p] is not None
                  and counts[p] >= args.threshold and p not in listed)
    unreadable = sorted(p for p in paths if counts[p] is None)
    stale = sorted(p for p in frozen if p not in enumerated)

    added = []
    if args.baseline:
        try:
            baseline = read_frozen_list(under_root(repo, args.baseline))
        except OSError as exc:
            sys.stderr.write("cannot read the baseline list: %s\n" % exc)
            return 2
        base_set = set(baseline)
        added = sorted(p for p in frozen if p not in base_set)

    failed = bool(over) or bool(unreadable) or bool(added)

    print("check_size_threshold: repo=%s threshold=%d rev=%s"
          % (repo, args.threshold, rev_label))
    print("enumerated .c/.h under user/: %d" % len(paths))
    print("frozen list rows: %d, not on tree: %d" % (len(frozen), len(stale)))
    print("over threshold not on list: %d" % len(over))
    for path, lines in over[:20]:
        print("   OVER %s lines=%d" % (path, lines))
    if len(over) > 20:
        print("   ... %d more over the threshold" % (len(over) - 20))
    for path in stale[:20]:
        print("   STALE %s" % path)
    if len(stale) > 20:
        print("   ... %d more stale rows" % (len(stale) - 20))
    for path in unreadable:
        print("   UNREADABLE %s" % path)
    if args.baseline:
        print("baseline rule violated: %d row(s) added since the baseline"
              % len(added))
        for path in added[:20]:
            print("   NEW %s" % path)
    print("STATUS fail" if failed else "STATUS ok")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
