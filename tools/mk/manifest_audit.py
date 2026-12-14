# What MANIFEST.sha256 covers at a revision and where it is stale: a line
# is stale when the digest it carries is not the sha256 of the file at that
# revision; a path is missing when the revision has no such file. Paths
# given after the revision are reported in full (their line, if any).
# usage: manifest_audit.py <repo> <revision> [path...]
import hashlib
import subprocess
import sys

REPO, REV = sys.argv[1:3]
ASKED = sys.argv[3:]


def git(*args, stdin=None):
    p = subprocess.run(['git'] + list(args), cwd=REPO, input=stdin,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


lines = git('cat-file', '-p', '%s:MANIFEST.sha256' % REV).decode('utf-8').split('\n')
rows = []
for number, line in enumerate(lines, 1):
    if not line.strip():
        continue
    digest, _sep, path = line.partition('  ')
    rows.append((number, digest.strip(), path.strip()))
kinds = {}
for _n, _d, path in rows:
    top = path.split('/')[0] if '/' in path else '(top)'
    kinds[top] = kinds.get(top, 0) + 1
print('%s: MANIFEST.sha256 has %d lines' % (REV, len(rows)))
print('by top folder: ' + ', '.join('%s %d' % kv for kv in sorted(kinds.items(), key=lambda kv: -kv[1])))

p = subprocess.Popen(['git', 'cat-file', '--batch'], cwd=REPO, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
out = subprocess.PIPE
stale, missing, same = [], [], 0
asked = set(ASKED)
for number, digest, path in rows:
    p.stdin.write(('%s:%s\n' % (REV, path)).encode('utf-8'))
    p.stdin.flush()
    head = p.stdout.readline().split()
    if head[1] == b'missing':
        missing.append((number, path))
                # nothing follows a missing object
        continue
    size = int(head[2])
    data = p.stdout.read(size)
    p.stdout.read(1)
    got = hashlib.sha256(data).hexdigest()
    if got == digest:
        same += 1
    else:
        stale.append((number, path, digest[:12], got[:12]))
p.stdin.close()
p.wait()
print('same %d, stale %d, missing %d' % (same, len(stale), len(missing)))
for number, path, was, is_ in stale[:80]:
    print('  stale  line %d  %s  %s -> %s' % (number, path, was, is_))
if len(stale) > 80:
    print('  ... %d more' % (len(stale) - 80))
for number, path in missing[:40]:
    print('  missing line %d  %s' % (number, path))
if len(missing) > 40:
    print('  ... %d more' % (len(missing) - 40))
print('asked paths:')
for path in ASKED:
    hit = [(number, digest[:12]) for number, digest, p_ in rows if p_ == path]
    print('  %-55s %s' % (path, ('line %d %s' % hit[0]) if hit else 'not in the manifest'))
