# The list of digests of a candidate tree, the way the preparation on the
# build machine checks it (<tag>-lf.md5 next to tree/): every file must have
# LF ends. An earlier list is replaced.
# usage: freeze_tree.py <candidate dir> <tag>
import hashlib
import os
import sys

D = sys.argv[1]
TAG = sys.argv[2]
tree = os.path.join(D, 'tree')
lines = []
for root, _dirs, names in os.walk(tree):
    for name in names:
        path = os.path.join(root, name)
        data = open(path, 'rb').read()
        rel = os.path.relpath(path, tree).replace(os.sep, '/')
        assert b'\0' not in data[:8192] and b'\r' not in data, ('a CR byte', rel)
        lines.append((rel, hashlib.md5(data).hexdigest()))
lines.sort()
out = os.path.join(D, TAG + '-lf.md5')
with open(out, 'w', encoding='utf-8', newline='\n') as f:
    f.writelines('%s  %s\n' % (md5, rel) for rel, md5 in lines)
print('%s: %d files' % (out, len(lines)))
