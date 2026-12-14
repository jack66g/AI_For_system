#!/usr/bin/env python3
# l1dirty_recheck.py <raw_dir> <out.tsv>
# Re-batch-check every sha seen in the per-tree scans against the CURRENT
# object store (repo gained commits during the audit: 699 -> 701).
# out.tsv rows: verdict<TAB>tree<TAB>path<TAB>sha<TAB>commit_now
#   verdict NEW-IN-STORE   : candidate content committed since the scan
#   verdict GONE           : previously committed blob missing from store
#   verdict OK-UNIQUE      : candidate sha still absent
#   verdict OK-COMMITTED   : committed sha still present
import glob
import os
import subprocess
import sys


def main():
    home = os.path.expanduser('~')
    raw_dir, outp = sys.argv[1], sys.argv[2]
    rows = []
    for fp in sorted(glob.glob(os.path.join(raw_dir, 'wt-*.tsv'))):
        tree = os.path.basename(fp)[3:-4]  # strip "wt-" and ".tsv"
        for line in open(fp, encoding='utf-8'):
            line = line.rstrip('\n')
            if not line:
                continue
            f = line.split('\t')
            # treepath, path, status, sha, in_store, commit
            rows.append((tree, f[1], f[3], f[4], f[5]))

    wd = os.path.join(home, 'aik-gui', 'wt', 'wt-sec1')
    shas = sorted(set(r[2] for r in rows if r[2]))
    inp = ('\n'.join(shas) + '\n').encode()
    r = subprocess.run(['git', '-C', wd, 'cat-file',
                        '--batch-check=%(objectname)'], input=inp,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    present = set(l.strip() for l in r.stdout.decode().splitlines() if l.strip())

    with open(outp, 'w', encoding='utf-8', newline='\n') as f:
        for tree, path, sha, in_store, commit in rows:
            now = sha in present
            if commit not in ('', 'NONE') and in_store == '1':
                verdict = 'OK-COMMITTED' if now else 'GONE'
            elif commit == '' and in_store == '0':
                verdict = 'OK-UNIQUE' if not now else 'NEW-IN-STORE'
            else:
                verdict = 'WEIRD'
            if verdict in ('NEW-IN-STORE', 'GONE', 'WEIRD'):
                c = ''
                if verdict == 'NEW-IN-STORE':
                    rr = subprocess.run(['git', '-C', wd, 'log', '--all',
                                         '--format=%h', '-1',
                                         '--find-object=' + sha, '--'],
                                        stdout=subprocess.PIPE)
                    c = rr.stdout.decode().strip() or 'NONE'
                f.write('\t'.join([verdict, tree, path, sha, c]) + '\n')
                f.flush()
    sys.stderr.write('checked %d files, %d distinct shas, store now has %d/%d\n'
                     % (len(rows), len(shas), len(present & set(shas)),
                        len(shas)))


main()
