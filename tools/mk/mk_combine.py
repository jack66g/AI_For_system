# Combine deliveries into the one staging directory an integration gate is
# built from (then: mk_stage.py <out dir> <tag> <tar>).
#   python -I -X utf8 accept/mk/mk_combine.py <out delivery dir> <delivery dir>...
# Every file a delivery lists in changes.md5 must be under its tree/ and equal
# the digest it names; a path may come from one delivery only.  The out
# directory must not hold a tree/ yet.  Writes only under the out directory.
import hashlib
import os
import shutil
import sys

here = os.path.dirname(os.path.abspath(__file__))
gui = os.path.abspath(os.path.join(here, '..', '..'))


def inside(rel):
    return os.path.abspath(os.path.join(gui, rel))


out = inside(sys.argv[1])
sources = [inside(a) for a in sys.argv[2:]]
if os.path.isdir(os.path.join(out, 'tree')):
    sys.exit('%s already holds a tree/' % out)
seen = {}
rows = []
for src in sources:
    name = os.path.basename(src.rstrip(os.sep))
    listed = 0
    for line in open(os.path.join(src, 'changes.md5'), encoding='utf-8'):
        line = line.rstrip('\n')
        if not line.strip():
            continue
        digest, path = line.split(None, 1)
        path = path.strip()
        data = open(os.path.join(src, 'tree', path), 'rb').read()
        got = hashlib.md5(data).hexdigest()
        if got != digest:
            sys.exit('%s: %s is %s, the delivery lists %s' % (name, path, got, digest))
        if path in seen:
            sys.exit('%s is listed by %s and by %s' % (path, seen[path], name))
        seen[path] = name
        target = os.path.join(out, 'tree', path)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, 'wb') as f:
            f.write(data)
        rows.append('%s  %s  %s' % (digest, name, path))
        listed += 1
    under = sum(len(n) for _r, _d, n in os.walk(os.path.join(src, 'tree')))
    if under != listed:
        sys.exit('%s: %d files under tree/, %d listed in changes.md5' % (name, under, listed))
with open(os.path.join(out, 'combined.md5'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('# digest  delivery  path\n')
    for r in rows:
        f.write(r + '\n')
print('combined %d files from %d deliveries into %s' % (len(rows), len(sources), os.path.relpath(out, gui)))
