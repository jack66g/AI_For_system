#!/usr/bin/env python3
# l1dirty_scan.py <tree-abs-path> <out.tsv> [cache.tsv]
# Read-only reconciliation of uncommitted files in one git worktree (workorder L1-2).
# Output TSV columns: tree<TAB>path<TAB>status<TAB>sha<TAB>in_store<TAB>commit
#   status  : two-char porcelain code (M/?/D/...), --no-renames
#   sha     : git hash-object of the worktree file ('' if deleted in worktree)
#   in_store: 1 if the blob exists in the shared object store, 0 otherwise
#   commit  : short hash of a commit containing this blob ('' = not looked up
#             because not in store; 'NONE' = looked up, no commit contains it)
import os
import subprocess
import sys


def run(args, inp=None):
    return subprocess.run(args, input=inp, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)


def main():
    tree = sys.argv[1]
    out = sys.argv[2]
    cache = (sys.argv[3] if len(sys.argv) > 3 else
             os.path.join(os.path.dirname(os.path.abspath(out)),
                          'sha_commit_cache.tsv'))

    # 1) full uncommitted list: tracked changes + untracked; ignored excluded
    r = run(['git', '-C', tree, 'status', '--porcelain', '-uall',
             '--no-renames', '-z'])
    if r.returncode != 0:
        sys.stderr.write('status failed: ' + r.stderr.decode('utf-8', 'replace'))
        sys.exit(2)
    entries = []  # [status, path, sha, in_store, commit]
    for rec in r.stdout.split(b'\0'):
        if not rec:
            continue
        st = rec[:2].decode('ascii', 'replace')
        path = rec[3:].decode('utf-8', 'surrogateescape')
        entries.append([st, path, '', '', ''])

    # 2) blob hash of every file still present in the worktree
    present = [e for e in entries if 'D' not in e[0]]
    if present:
        inp = ('\n'.join(e[1] for e in present) + '\n').encode()
        r = run(['git', '-C', tree, 'hash-object', '--stdin-paths'], inp)
        if r.returncode != 0:
            sys.stderr.write('hash-object failed: ' +
                             r.stderr.decode('utf-8', 'replace'))
            sys.exit(2)
        shas = [s for s in r.stdout.decode().split('\n') if s]
        if len(shas) != len(present):
            sys.stderr.write('hash count mismatch %d vs %d\n' %
                             (len(shas), len(present)))
            sys.exit(2)
        for e, s in zip(present, shas):
            e[2] = s

        # 3) does each blob exist in the (shared) object store
        inp = ('\n'.join(e[2] for e in present) + '\n').encode()
        r = run(['git', '-C', tree, 'cat-file',
                 '--batch-check=%(objectname) %(objecttype)'], inp)
        exist = set()
        for line in r.stdout.decode('utf-8', 'replace').splitlines():
            parts = line.split()
            if len(parts) == 2 and parts[1] in ('blob', 'tree', 'commit', 'tag'):
                exist.add(parts[0])
        for e in present:
            e[3] = '1' if e[2] in exist else '0'

        # 4) commit lookup via git log --all --find-object, cached across trees
        cache_map = {}
        if os.path.exists(cache):
            with open(cache, encoding='utf-8') as f:
                for line in f:
                    line = line.rstrip('\n')
                    if line:
                        s, c = line.split('\t')
                        cache_map[s] = c
        cf = open(cache, 'a', encoding='utf-8')
        for e in present:
            if e[3] != '1':
                continue
            sha = e[2]
            if sha in cache_map:
                e[4] = cache_map[sha]
                continue
            r = run(['git', '-C', tree, 'log', '--all', '--format=%h', '-1',
                     '--find-object=' + sha, '--'])
            c = r.stdout.decode().strip() or 'NONE'
            cache_map[sha] = c
            e[4] = c
            cf.write(sha + '\t' + c + '\n')
            cf.flush()
        cf.close()

    with open(out, 'w', encoding='utf-8', newline='\n') as f:
        for e in entries:
            f.write('\t'.join([tree, e[1], e[0], e[2], e[3], e[4]]) + '\n')

    n_committed = sum(1 for e in entries if e[4] not in ('', 'NONE'))
    n_cand = (sum(1 for e in entries if e[3] == '1' and e[4] == 'NONE') +
              sum(1 for e in entries if e[3] == '0'))
    sys.stderr.write('%s: entries=%d committed=%d unique_candidates=%d\n' %
                     (os.path.basename(tree.rstrip('/')), len(entries),
                      n_committed, n_cand))


main()
