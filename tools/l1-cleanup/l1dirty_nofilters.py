#!/usr/bin/env python3
# l1dirty_nofilters.py <candidates.tsv> <out.tsv>
# Cross-check: hash every candidate with --no-filters as well; report rows
# where the no-filters blob IS in the store (would contradict the filtered
# not-in-store verdict) for manual review.
import os
import subprocess
import sys


def run(args, inp=None):
    return subprocess.run(args, input=inp, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE)


def main():
    home = os.path.expanduser('~')
    cands, outp = sys.argv[1], sys.argv[2]
    rows = [l.rstrip('\n').split('\t') for l in open(cands, encoding='utf-8')
            if l.strip()]
    seen = {}
    for tree, path, status, sha in rows:
        seen.setdefault((tree, path), sha)

    with open(outp, 'w', encoding='utf-8', newline='\n') as f:
        f.write('tree\tpath\tfiltered_sha\tfiltered_in_store\tnofilters_sha\t'
                'nofilters_in_store\n')
        for (tree, path), sha in sorted(seen.items()):
            wd = os.path.join(home, 'aik-gui', 'wt', 'wt-' + tree)
            r = run(['git', '-C', wd, 'hash-object', '--stdin-paths',
                     '--no-filters'],
                    (path + '\n').encode())
            raw_sha = r.stdout.decode().strip()
            rb = run(['git', '-C', wd, 'cat-file', '-e', raw_sha])
            in_store = '1' if rb.returncode == 0 else '0'
            fb = run(['git', '-C', wd, 'cat-file', '-e', sha])
            f_in_store = '1' if fb.returncode == 0 else '0'
            if in_store == '1' or f_in_store != '0':
                f.write('\t'.join([tree, path, sha, f_in_store, raw_sha,
                                   in_store]) + '\n')
                f.flush()
    sys.stderr.write('nofilters cross-check done over %d files\n' % len(seen))


main()
