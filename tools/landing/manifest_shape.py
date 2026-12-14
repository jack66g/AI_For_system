# -*- coding: utf-8 -*-
# 2026-12-14, the lead's read-only look at the top-level file list: its shape
# at the pushed round head, at the batch-0 head, and in the working tree now,
# plus the charter clause and the consumers. Prints counts only.
#   python -I -B -X utf8 manifest_shape.py <repo>
import io
import subprocess
import sys

repo = sys.argv[1]
g = ['git', '--no-optional-locks', '-C', repo]


def git(*args):
    return subprocess.run(g + list(args), capture_output=True).stdout.decode('utf-8', 'replace')


def shape(text):
    rows = [l for l in text.split('\n') if l.strip()]
    two = [r for r in rows if '  ' in r]
    dirs = [r for r in rows if r.rstrip().endswith('/')]
    self = [r for r in rows if r.rstrip().endswith('MANIFEST.sha256')]
    return len(rows), len(two), len(dirs), len(self)


for label, ref in (('batch-0 head fc8a7a332a', 'fc8a7a332a'), ('pushed head', 'l1/gui-refresh-accept'), ('HEAD', 'HEAD')):
    t = git('show', ref + ':MANIFEST.sha256')
    rows, two, dirs, self = shape(t)
    tracked = [p for p in git('ls-tree', '-r', '--name-only', ref).split('\n') if p]
    listed = set(r.split('  ', 1)[1].strip() for r in t.split('\n') if '  ' in r)
    missing = [p for p in tracked if p != 'MANIFEST.sha256' and p not in listed]
    print('%-22s rows=%d two-column=%d dir-rows=%d self-rows=%d tracked=%d tracked-not-listed=%d'
          % (label, rows, two, dirs, self, len(tracked), len(missing)))
    print('   first rows:', [r[:60] for r in t.split('\n')[:2]])
    print('   not listed (first 8):', missing[:8])

print('--- charter lines naming the list')
print('\n'.join(l for l in io.open(repo + '/docs/standards/tree-charter.md', encoding='utf-8').read().split('\n')
                if 'MANIFEST' in l)[:1500])
print('--- consumers')
print(git('grep', '-n', 'MANIFEST.sha256', '--', 'Makefile', 'tools', 'build', 'packaging', 'tests/Makefile')[:2500])
