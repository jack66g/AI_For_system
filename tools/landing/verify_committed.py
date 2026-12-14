# After the commits: what is on the branch is what the gate ran on.
# For every file of the gate package: the blob on the branch at HEAD has the
# sha256 of the package's file and the md5 its list names; and the set of
# paths the batch changed is exactly the set of the package. Read only.
#   python -I -X utf8 accept/_verify/lead-t3l/verify_committed.py <repo> <package dir> <base commit>
import hashlib
import os
import subprocess
import sys

REPO, PKG, BASE = sys.argv[1], sys.argv[2], sys.argv[3]
# a fourth word makes it a check of a first batch only: the paths committed
# so far are compared, the rest of the package is counted, not required
PARTIAL = len(sys.argv) > 4


def git(*args):
    p = subprocess.run(['git', '--no-optional-locks', '-C', REPO] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


listed = {}
for line in open(os.path.join(PKG, 'changes.md5'), encoding='utf-8').read().split('\n'):
    if line.strip():
        digest, path = line.split(None, 1)
        listed[path.strip().lstrip('*')] = digest.lower()
head = git('rev-parse', 'HEAD').decode().strip()
print('HEAD', head[:12], '| base', BASE[:12], '| commits since base', git('rev-list', '--count', '%s..HEAD' % BASE).decode().strip())
print('package files', len(listed))
changed = set(git('diff', '--name-only', '-z', BASE, 'HEAD').decode('utf-8').split('\0')) - {''}
print('paths changed on the branch since base', len(changed))
print('in the package, not changed on the branch:', len(set(listed) - changed), 'paths' if PARTIAL else sorted(set(listed) - changed))
print('changed on the branch, not in the package:', sorted(changed - set(listed)))
bad_blob = bad_list = 0
for rel, md5 in sorted(listed.items()):
    if PARTIAL and rel not in changed:
        continue
    data = open(os.path.join(PKG, 'tree', rel), 'rb').read()
    if hashlib.md5(data).hexdigest() != md5:
        bad_list += 1
        print('PACKAGE FILE DIFFERS FROM ITS LIST', rel)
    if b'\0' not in data[:8192]:
        assert b'\r' not in data and data.endswith(b'\n') and not data.startswith(b'\xef\xbb\xbf'), ('not clean LF text', rel)
    blob = git('show', 'HEAD:' + rel)
    if hashlib.sha256(blob).digest() != hashlib.sha256(data).digest():
        bad_blob += 1
        print('BLOB ON BRANCH DIFFERS FROM PACKAGE', rel, len(blob), len(data))
print('blobs compared', len(changed & set(listed)), '| differing from the list', bad_list, '| differing on the branch', bad_blob)
whole = changed == set(listed)
part = not PARTIAL or (changed <= set(listed) and bad_blob == 0 and bad_list == 0)
print('RESULT', 'OK' if not bad_blob and not bad_list and part and (whole or PARTIAL) else 'MISMATCH')
