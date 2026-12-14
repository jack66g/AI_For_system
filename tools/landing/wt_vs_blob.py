#!/usr/bin/env python3
# wt_vs_blob.py - compare worktree bytes against blob bytes for every tracked
# file: sha256 of the file on disk vs sha256 of `git cat-file HEAD:path`.
# Any path where the two differ is a file whose worktree bytes are not the
# committed bytes (line-ending or filter difference) - those are exactly the
# paths where "sha256sum -c MANIFEST.sha256" and manifest_audit.py can
# disagree. Read-only. usage: python3 wt_vs_blob.py
import hashlib
import subprocess
import sys

p = subprocess.run(['git', 'rev-parse', '--show-toplevel'],
                   stdout=subprocess.PIPE, stderr=subprocess.PIPE)
if p.returncode != 0:
    sys.exit('not inside a work tree')
root = p.stdout.decode().strip()

p = subprocess.run(['git', 'ls-files', '-z'], cwd=root, stdout=subprocess.PIPE)
paths = [x.decode('utf-8', 'surrogateescape') for x in p.stdout.split(b'\0') if x]

batch = subprocess.Popen(['git', 'cat-file', '--batch'], cwd=root,
                         stdin=subprocess.PIPE, stdout=subprocess.PIPE)
diff = []
missing_wt = 0
for n, path in enumerate(paths, 1):
    try:
        wt_data = open(root + '/' + path, 'rb').read()
    except (FileNotFoundError, IsADirectoryError, OSError):
        wt_data = None
    req = ('HEAD:%s\n' % path).encode('utf-8', 'surrogateescape')
    batch.stdin.write(req)
    batch.stdin.flush()
    head = batch.stdout.readline().split()
    if head[1] == b'missing':
        blob = None
    else:
        size = int(head[2])
        blob = batch.stdout.read(size)
        batch.stdout.read(1)
    if wt_data is None:
        missing_wt += 1
        diff.append(('%s (no worktree file)' % path, '-', '-'))
        continue
    a = hashlib.sha256(wt_data).hexdigest()
    b = hashlib.sha256(blob).hexdigest() if blob is not None else '-'
    if a != b:
        diff.append((path, a[:12], b[:12]))
    if n % 500 == 0:
        print('... %d/%d checked' % (n, len(paths)))
batch.stdin.close()
batch.wait()

print('tracked paths checked: %d' % len(paths))
print('worktree-vs-blob sha256 mismatches: %d' % len(diff))
for path, a, b in diff:
    print('  %s  wt %s blob %s' % (path, a, b))
