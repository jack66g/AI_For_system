# A staging tar for the preparation on the build machine (acc4_prep.sh):
#   tree/<path>        every file under <delivery>/tree/, the bytes as delivered
#   <tag>-lf.md5       the list of digests the preparation checks before it builds
# The mode of a path is the one it has at the head of the work tree. A path
# that is not at the head yet gets what the commit tool gives it: 755 when
# every tracked file of the same extension in the same folder is 755, else
# 644. (Until 2026-12-12 this tool gave every new path 644 while saying it
# followed the commit tool; a gate tree then held two new tools/*.sh scripts
# without the exec bit, a test that calls one of them directly went red in
# the gate, and the commit would have been green.)
# usage (from work/gui-refresh): python -I -X utf8 accept/mk/mk_stage.py <delivery dir> <tag> <out.tar>
# Reads the delivery and the head of ../wt-gui-refresh; writes only <out.tar>.
import hashlib
import io
import os
import subprocess
import sys
import tarfile

here = os.path.dirname(os.path.abspath(__file__))
gui = os.path.abspath(os.path.join(here, '..', '..'))
delivery = os.path.abspath(os.path.join(gui, sys.argv[1]))
tag = sys.argv[2]
out = os.path.abspath(os.path.join(gui, sys.argv[3]))
tree = os.path.join(delivery, 'tree')
repo = os.path.join(gui, '..', 'wt-gui-refresh')

modes = {}
listing = subprocess.run(['git', '-C', repo, 'ls-files', '-s'], stdout=subprocess.PIPE).stdout
for line in listing.decode('utf-8', 'replace').split('\n'):
    if line.strip():
        meta, path = line.split('\t', 1)          # <mode> <object> <stage>\t<path>
        modes[path.strip()] = int(meta.split(' ')[0], 8) & 0o777


def new_mode(rel):
    folder, _, name = rel.rpartition('/')
    ext = os.path.splitext(name)[1]
    same = [m for path, m in modes.items()
            if path.rpartition('/')[0] == folder and path.endswith(ext)]
    return 0o755 if same and all(m == 0o755 for m in same) else 0o644


files = []
for root, _dirs, names in os.walk(tree):
    for name in names:
        full = os.path.join(root, name)
        files.append((os.path.relpath(full, tree).replace(os.sep, '/'), open(full, 'rb').read()))
files.sort()
if not files:
    sys.exit('no files under %s' % tree)

lines = []
with tarfile.open(out, 'w', format=tarfile.GNU_FORMAT) as tar:
    for rel, data in files:
        if b'\0' not in data[:8192] and (b'\r' in data or not data.endswith(b'\n')):
            sys.exit('not in text form: %s' % rel)
        info = tarfile.TarInfo('tree/' + rel)
        info.size = len(data)
        info.mode = modes[rel] if rel in modes else new_mode(rel)
        if rel not in modes:
            print('new path: %04o %s' % (info.mode, rel))
        info.mtime = 1733875200   # 2024-12-11 00:00:00 UTC: the tar does not depend on the clock
        tar.addfile(info, io.BytesIO(data))
        lines.append('%s  %s\n' % (hashlib.md5(data).hexdigest(), rel))
    listing = ''.join(lines).encode('utf-8')
    info = tarfile.TarInfo('%s-lf.md5' % tag)
    info.size = len(listing)
    info.mode = 0o644
    info.mtime = 1733875200
    tar.addfile(info, io.BytesIO(listing))

print('%s: %d files under x/tree, %s-lf.md5; sha256 %s' % (
    sys.argv[3], len(files), tag, hashlib.sha256(open(out, 'rb').read()).hexdigest()))
