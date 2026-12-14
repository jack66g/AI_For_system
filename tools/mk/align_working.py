# Working files of the shared tree brought in line with a commit, one by
# one under a guard: a file is replaced only when what it holds now is
# exactly the version given with it (the digest of the older state this
# was verified to be); anything else is left alone and reported. The new
# bytes are the blob of the commit, read back and compared.
# usage: align_working.py <repo> <commit> <path>=<md5 of what the file holds now>...
import hashlib
import os
import subprocess
import sys

REPO, COMMIT, SPECS = sys.argv[1], sys.argv[2], sys.argv[3:]


def git(*args):
    p = subprocess.run(['git'] + list(args), cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


def md5(data):
    return hashlib.md5(data).hexdigest()


left = 0
for spec in SPECS:
    path, _eq, want = spec.partition('=')
    wpath = os.path.join(REPO, path.replace('/', os.sep))
    blob = git('cat-file', '-p', '%s:%s' % (COMMIT, path))
    assert blob, ('nothing at the commit for', path)
    if not os.path.exists(wpath):
        print('ABSENT IN THE WORKING TREE, nothing written: %s' % path)
        left += 1
        continue
    old = open(wpath, 'rb').read()
    binary = b'\0' in blob[:8192]
    held = old if binary else old.replace(b'\r\n', b'\n')
    if held == blob:
        print('already the commit: %s' % path)
        continue
    if not md5(held).startswith(want):
        print('HOLDS SOMETHING ELSE (%s), left alone: %s' % (md5(held)[:8], path))
        left += 1
        continue
    eol = b'\r\n' if (not binary and b'\r\n' in old) else b'\n'
    new = blob if eol == b'\n' or binary else blob.replace(b'\n', eol)
    with open(wpath, 'wb') as f:
        f.write(new)
    back = open(wpath, 'rb').read()
    assert back == new and (back if binary else back.replace(b'\r\n', b'\n')) == blob, path
    if subprocess.run(['git', 'diff', '--quiet', COMMIT, '--', path], cwd=REPO,
                      stdout=subprocess.PIPE, stderr=subprocess.PIPE).returncode != 0:
        print('   git still sees a difference at %s (the line-ending rules of this checkout)' % path)
    print('aligned (%s -> %s): %s' % (want, md5(blob)[:8], path))
print('%d left alone' % left)
sys.exit(1 if left else 0)
