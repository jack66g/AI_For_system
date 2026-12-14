# A file set for the commit tool out of a delivery: <commits dir>/<level>/
# holds tree/ (the delivered files, the bytes as delivered), tree.md5 and
# files.txt, in the form commit_batch.py reads. message.txt is written by
# hand. The delivery's own list of digests is checked first, so a set is never
# made from files that were changed after they were verified.
# usage (from work/gui-refresh): python -I -X utf8 accept/mk/mk_commit_set.py <delivery dir> <commits dir> <level>
import hashlib
import io
import os
import shutil
import sys

here = os.path.dirname(os.path.abspath(__file__))
gui = os.path.abspath(os.path.join(here, '..', '..'))
delivery = os.path.abspath(os.path.join(gui, sys.argv[1]))
out = os.path.join(os.path.abspath(os.path.join(gui, sys.argv[2])), sys.argv[3])
tree = os.path.join(delivery, 'tree')
listed = {}
for line in io.open(os.path.join(delivery, 'changes.md5'), encoding='utf-8').read().split('\n'):
    if line.strip():
        digest, path = line.split(None, 1)
        listed[path.strip().lstrip('*')] = digest.lower()
rows = []
for root, _dirs, names in os.walk(tree):
    for name in names:
        full = os.path.join(root, name)
        rel = os.path.relpath(full, tree).replace(os.sep, '/')
        data = open(full, 'rb').read()
        digest = hashlib.md5(data).hexdigest()
        assert listed.get(rel) == digest, ('differs from the delivery list', rel)
        assert b'\0' in data[:8192] or (b'\r' not in data and data.endswith(b'\n') and not data.startswith(b'\xef\xbb\xbf')), rel
        rows.append((rel, digest, data))
assert rows and len(rows) == len(listed), (len(rows), len(listed))
rows.sort()
if os.path.isdir(out):
    # only an earlier set of the same level is replaced, never another directory
    assert set(os.listdir(out)) <= {'tree', 'tree.md5', 'files.txt', 'message.txt'}, ('not a file set', out)
    for name in ('tree', 'tree.md5', 'files.txt'):
        p = os.path.join(out, name)
        if os.path.isdir(p):
            shutil.rmtree(p)
        elif os.path.exists(p):
            os.remove(p)
os.makedirs(os.path.join(out, 'tree'))
for rel, _digest, data in rows:
    target = os.path.join(out, 'tree', rel.replace('/', os.sep))
    os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, 'wb').write(data)
with io.open(os.path.join(out, 'tree.md5'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines('%s  %s\n' % (digest, rel) for rel, digest, _data in rows)
with io.open(os.path.join(out, 'files.txt'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(rel + '\n' for rel, _digest, _data in rows)
print('%s: %d files, each equal to the digest the delivery lists' % (os.path.join(sys.argv[2], sys.argv[3]), len(rows)))
