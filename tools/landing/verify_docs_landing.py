# -*- coding: utf-8 -*-
# 2026-12-14, the lead's check of the landed documentation round against its
# delivery lists: every row of the round's changes.md5 is recomputed from the
# blob at the head; the set of paths the range changed must be exactly the
# rows plus the files of the registration batch's commit sets; the history
# of the range must be a straight first-parent line without merges. Read-only
# against the repository.
#   python -I -B -X utf8 verify_docs_landing.py <repo> <base> <head> <changes.md5> <commit set dir>...
import hashlib
import io
import subprocess
import sys

repo, base, head, changes = sys.argv[1:5]
sets = sys.argv[5:]
g = ['git', '--no-optional-locks', '-C', repo]


def git(*args):
    return subprocess.run(g + list(args), capture_output=True)


rows = {}
batch = set()
for s0 in sets:
    batch.update(l.strip() for l in io.open(s0 + '/files.txt', encoding='utf-8') if l.strip())
for line in io.open(changes, encoding='utf-8'):
    if line.strip():
        d, p = line.rstrip('\n').split('  ', 1)
        rows[p.strip()] = d.strip()
ok = miss = bad = 0
bad_paths = []
for path, d in sorted(rows.items()):
    r = git('show', head + ':' + path)
    if r.returncode != 0:
        miss += 1
        bad_paths.append('MISSING ' + path)
        continue
    got = hashlib.md5(r.stdout).hexdigest()
    if got == d:
        ok += 1
    elif path in batch:
        print('changed again by the registration batch (expected): ' + path)
    else:
        bad += 1
        bad_paths.append('MISMATCH ' + path)
print('changes.md5 rows %d : ok %d ; missing at head %d ; mismatch %d' % (len(rows), ok, miss, bad))

extra_ok = extra_bad = 0
extra_paths = set()
for s in sets:
    files = [l.strip() for l in io.open(s + '/files.txt', encoding='utf-8') if l.strip()]
    extra_paths.update(files)
    for line in io.open(s + '/tree.md5', encoding='utf-8'):
        if line.strip():
            d, p = line.rstrip('\n').split('  ', 1)
            p = p.strip()
            r = git('show', head + ':' + p)
            got = hashlib.md5(r.stdout).hexdigest() if r.returncode == 0 else None
            if got == d.strip():
                extra_ok += 1
            else:
                extra_bad += 1
                bad_paths.append('SET-MISMATCH ' + p)
print('registration sets %d : rows ok %d ; bad %d ; files listed %d' % (len(sets), extra_ok, extra_bad, len(extra_paths)))

changed = [l for l in git('diff', '--name-only', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
deleted = [l for l in git('diff', '--name-only', '--diff-filter=D', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
added = [l for l in git('diff', '--name-only', '--diff-filter=A', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
renamed = git('diff', '--name-status', '-M', base + '..' + head).stdout.decode('utf-8').split('\n')
ren = [l for l in renamed if l.startswith('R')]
print('range %s..%s : changed paths %d (added %d, deleted %d, renamed rows %d)'
      % (base[:10], head[:10], len(changed), len(added), len(deleted), len(ren)))
unknown = sorted(set(changed) - set(rows) - extra_paths)
not_changed = sorted(set(rows) - set(changed))
print('changed paths that no list names: %d %s' % (len(unknown), unknown[:20]))
print('listed paths the range did not change: %d %s' % (len(not_changed), not_changed[:20]))
print('deleted paths (%d): %s' % (len(deleted), deleted[:12]))
line = [l for l in git('rev-list', '--first-parent', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
merges = [l for l in git('rev-list', '--merges', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
total = [l for l in git('rev-list', base + '..' + head).stdout.decode('utf-8').split('\n') if l]
print('commits in range %d ; first-parent line %d ; merges %d' % (len(total), len(line), len(merges)))
for p in bad_paths[:30]:
    print('  ' + p)
sys.exit(1 if (miss or bad or extra_bad or unknown or not_changed or merges or len(line) != len(total)) else 0)
