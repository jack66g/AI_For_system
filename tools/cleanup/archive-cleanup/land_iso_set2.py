# land_iso_set2.py · 在隔离副本上落 land_sets 形状提交集（集 2）的前置检查。
# 镜像 accept/_verify/lead-gov-landing/tools-landing/land_sets.sh 对单集的全部检查，
# 但指向调用方给的仓（不碰共享树）。commit/materize/verify 由调用方按 land_sets.sh
# 依次跑 commit_batch.py 与 land_lib.py。
# 用法：python -I -B -X utf8 land_iso_set2.py <repo> <set dir>
import hashlib
import io
import os
import subprocess
import sys

REPO, SETDIR = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
_RESCUE = os.path.join(os.path.expanduser('~'), 'Desktop', 'AIKernel_rescue')
SCAN = os.path.join(_RESCUE, 'work', 'gui-refresh', 'accept', '_verify',
                    'lead-rulings-1213', 'scratch', 'blindspot_scan.py')
CHECK = os.path.join(_RESCUE, 'work', 'governance', 'fullcheck-20261213',
                     'fc02-tool', 'check_commits.py')


def read_lines(p):
    return [l for l in io.open(p, encoding='utf-8').read().split('\n') if l]


# 1) side files must be LF text with a final line end, no BOM
for f in ('files.txt', 'tree.md5', 'message.txt'):
    d = open(os.path.join(SETDIR, f), 'rb').read()
    assert b'\r' not in d and not d.startswith(b'\xef\xbb\xbf') and d.endswith(b'\n'), f

# 2) files.txt vs the folder: exactly the listed files, no cache files
listed = read_lines(os.path.join(SETDIR, 'files.txt'))
assert len(listed) == len(set(listed)), 'a path is listed twice'
on_disk = []
for folder, _dirs, names in os.walk(os.path.join(SETDIR, 'tree')):
    for name in names:
        full = os.path.join(folder, name)
        rel = os.path.relpath(full, os.path.join(SETDIR, 'tree')).replace(os.sep, '/')
        assert '__pycache__' not in rel.split('/') and not rel.endswith('.pyc'), rel
        on_disk.append(rel)
extra = sorted(set(on_disk) - set(listed))
missing = sorted(set(listed) - set(on_disk))
assert not extra and not missing, (extra[:5], missing[:5])

# 3) digest rows recomputed from the bytes they carry
n = 0
for line in read_lines(os.path.join(SETDIR, 'tree.md5')):
    digest, path = line.split(None, 1)
    path = path.strip()
    data = open(os.path.join(SETDIR, 'tree', *path.split('/')), 'rb').read()
    assert hashlib.md5(data).hexdigest() == digest.strip(), path
    assert b'\r' not in data and not data.startswith(b'\xef\xbb\xbf'), path
    n += 1
print('digest rows %d, all match' % n)

# 4) the account-name scan over tree/
r = subprocess.run([sys.executable, '-I', '-B', '-X', 'utf8', SCAN, 'dir', os.path.join(SETDIR, 'tree')],
                   capture_output=True)
out = (r.stdout + r.stderr).decode('utf-8', 'replace')
assert 'account=' not in out, out[:400]
print('account scan: no hits')

# 5) the message checker
r = subprocess.run([sys.executable, '-I', '-B', '-X', 'utf8', CHECK,
                    '--message', os.path.join(SETDIR, 'message.txt'),
                    '--changed', os.path.join(SETDIR, 'files.txt'), '--enforce'],
                   capture_output=True)
tail = (r.stdout + r.stderr).decode('utf-8', 'replace').strip().split('\n')[-3:]
print('check_commits: ' + ' | '.join(l.strip() for l in tail))
assert r.returncode == 0, 'message check failed'
print('pre-landing checks OK: %d files' % len(listed))
