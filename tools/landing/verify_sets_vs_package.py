# Before the commits: the twelve file sets, laid over one another in commit
# order, are exactly the gate package -- the bytes the gate ran on.
#   python -I -X utf8 accept/_verify/lead-t3l/verify_sets_vs_package.py <package dir> <commits dir>
import hashlib
import os
import sys

PKG, CDIR = sys.argv[1], sys.argv[2]
ORDER = ['SMALLB', 'TIPNOTICE', 'OCCCLEAN', 'WRITEBACK', 'FILESWIN', 'FILESWINTEST', 'FILESIME-TEST',
         'ENWORDS-TEST', 'RPTSIZE', 'SMALLA', 'GOV01A', 'MANIFEST']
laid = {}
overwritten = []
for level in ORDER:
    base = os.path.join(CDIR, level)
    listed = {}
    for line in open(os.path.join(base, 'tree.md5'), encoding='utf-8').read().split('\n'):
        if line.strip():
            digest, path = line.split(None, 1)
            listed[path.strip().lstrip('*')] = digest.lower()
    files = [l.strip() for l in open(os.path.join(base, 'files.txt'), encoding='utf-8').read().split('\n') if l.strip()]
    assert set(files) == set(listed), (level, 'files.txt and tree.md5 differ')
    for rel, md5 in sorted(listed.items()):
        data = open(os.path.join(base, 'tree', rel), 'rb').read()
        assert hashlib.md5(data).hexdigest() == md5, (level, rel, 'differs from tree.md5')
        if rel in laid and laid[rel] != hashlib.sha256(data).hexdigest():
            overwritten.append((level, rel))
        laid[rel] = hashlib.sha256(data).hexdigest()
    print('%-13s %2d file(s)' % (level, len(listed)))
package = {}
for root, _dirs, names in os.walk(os.path.join(PKG, 'tree')):
    for name in names:
        full = os.path.join(root, name)
        rel = os.path.relpath(full, os.path.join(PKG, 'tree')).replace(os.sep, '/')
        package[rel] = hashlib.sha256(open(full, 'rb').read()).hexdigest()
print('sets laid over one another: %d paths | package: %d files' % (len(laid), len(package)))
print('in the sets, not in the package:', sorted(set(laid) - set(package)))
print('in the package, not in the sets:', sorted(set(package) - set(laid)))
diff = [rel for rel in laid if rel in package and laid[rel] != package[rel]]
print('paths whose bytes differ:', diff)
print('paths written by more than one set (the later one wins):', overwritten)
print('RESULT', 'OK' if laid == package else 'MISMATCH')
