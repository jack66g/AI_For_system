# Freeze the commit candidate: every file under <dir>/tree gets a checksum
# line and the whole tree goes into one tarball, from which worktrees are
# made on the build machine. Text files must be LF (the repository keeps LF);
# binaries are taken as they are.
# usage: freeze_acc3.py <dir containing tree/>
import hashlib
import io
import os
import sys
import tarfile

root = os.path.join(sys.argv[1], 'tree')
rows = []
with tarfile.open(os.path.join(sys.argv[1], 'acc3-full.tar'), 'w',
                  format=tarfile.GNU_FORMAT) as tar:
    for base, _dirs, names in os.walk(root):
        for name in sorted(names):
            path = os.path.join(base, name)
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            with io.open(path, 'rb') as f:
                data = f.read()
            if b'\0' not in data[:8192]:
                assert b'\r' not in data, rel
            rows.append('%s  %s\n' % (hashlib.md5(data).hexdigest(), rel))
            info = tar.gettarinfo(path, arcname='tree/' + rel)
            info.uid = info.gid = 0
            info.uname = info.gname = ''
            info.mtime = 0
            with io.open(path, 'rb') as f:
                tar.addfile(info, f)
rows.sort(key=lambda line: line.split('  ', 1)[1])
with io.open(os.path.join(sys.argv[1], 'acc3-lf.md5'), 'w',
             encoding='utf-8', newline='\n') as f:
    f.write(''.join(rows))
print('frozen %d files' % len(rows))
