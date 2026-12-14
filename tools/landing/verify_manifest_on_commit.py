# 2026-12-13, the acceptance lead's own check of the top-level file list against
# the tree of the commit that carries it: every entry's digest is recomputed from
# the committed blob, and the set of entries is compared with the tree's regular
# files. Read-only against the repository.
#   python -I -X utf8 verify_manifest_on_commit.py <work tree> <commit>
import hashlib, os, subprocess, sys, tempfile
wt, rev = sys.argv[1], sys.argv[2]
g = ['git', '--no-optional-locks', '-C', wt]
man = subprocess.run(g + ['show', rev + ':MANIFEST.sha256'], capture_output=True).stdout
entries = {}
for l in man.decode('utf-8').splitlines():
    if l.strip():
        d, p = l.split('  ', 1)
        entries[p] = d
ls = subprocess.run(g + ['ls-tree', '-r', '-z', rev], capture_output=True).stdout.decode('utf-8')
tree = {}
for row in ls.split('\0'):
    if not row:
        continue
    meta, path = row.split('\t', 1)
    mode, typ, oid = meta.split()
    tree[path] = (mode, typ)
regular = {p for p, (m, t) in tree.items() if t == 'blob' and m in ('100644', '100755')}
links = [p for p, (m, t) in tree.items() if m == '120000']
print('tree entries', len(tree), '| regular files', len(regular), '| symlinks', len(links),
      '| other', len(tree) - len(regular) - len(links))
print('list entries', len(entries), '| self in list', 'MANIFEST.sha256' in entries)
missing = sorted(regular - set(entries) - {'MANIFEST.sha256'})
extra = sorted(set(entries) - regular)
print('regular files not in the list (beside itself):', len(missing), missing[:5])
print('list entries that are not regular files of the tree:', len(extra), extra[:5])

# The requests and the answers go through files, not pipes: on this machine's
# Git for Windows an exchange over pipes with cat-file --batch stalled three
# times today, with all requests written first and with one request at a time.
order = sorted(entries)
bad = 0
here = os.path.dirname(os.path.abspath(__file__))
with tempfile.NamedTemporaryFile('wb', dir=here, delete=False, suffix='.req') as f:
    req = f.name
    f.write(''.join(rev + ':' + x + '\n' for x in order).encode('utf-8'))
ans = req[:-4] + '.out'
try:
    with open(req, 'rb') as fin, open(ans, 'wb') as fout:
        rc = subprocess.run(g + ['cat-file', '--batch'], stdin=fin, stdout=fout).returncode
    assert rc == 0, rc
    with open(ans, 'rb') as f:
        for path in order:
            head = f.readline().split()
            assert len(head) == 3 and head[1] == b'blob', (head, path)
            n = int(head[2]); data = f.read(n); f.read(1)
            if hashlib.sha256(data).hexdigest() != entries[path]:
                bad += 1
                print('MISMATCH', path)
finally:
    os.remove(req); os.remove(ans)
print('digests recomputed', len(order), '| mismatches', bad)
