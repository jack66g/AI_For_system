# The top-level file list of a tree that does not exist as a checkout yet: the
# blobs of a base commit with the files of delivery trees laid over them.
# Regular files only (100644 / 100755); symlinks are left out, as they always
# were; MANIFEST.sha256 itself is left out. The bytes are the blob bytes, so no
# line-ending conversion of a working copy can enter.
# usage: python -I mk_manifest_local.py <repo> <base commit> <out file> <delivery tree>...
import hashlib
import os
import subprocess
import sys

repo, base, out, trees = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]

listing = subprocess.run(['git', '-C', repo, 'ls-tree', '-r', '-z', base],
                         stdout=subprocess.PIPE, check=True).stdout
entries = []
for record in listing.split(b'\0'):
    if record:
        meta, path = record.split(b'\t', 1)
        mode, _kind, oid = meta.split()
        entries.append((mode.decode(), oid.decode(), path.decode()))
wanted = {path for mode, _oid, path in entries
          if mode in ('100644', '100755') and path != 'MANIFEST.sha256'}

blobs = {}
proc = subprocess.Popen(['git', '-C', repo, 'cat-file', '--batch'],
                        stdin=subprocess.PIPE, stdout=subprocess.PIPE)
for _mode, oid, path in entries:
    if path in wanted:
        proc.stdin.write((oid + '\n').encode())
        proc.stdin.flush()
        size = int(proc.stdout.readline().split()[2])
        blobs[path] = proc.stdout.read(size)
        proc.stdout.read(1)
proc.stdin.close()
proc.wait()
base_count = len(blobs)

laid = new = 0
for tree in trees:
    for root, _dirs, names in os.walk(tree):
        for name in names:
            full = os.path.join(root, name)
            rel = os.path.relpath(full, tree).replace(os.sep, '/')
            if rel == 'MANIFEST.sha256':
                continue
            data = open(full, 'rb').read()
            if rel in blobs:
                if blobs[rel] != data:
                    laid += 1
                else:
                    continue
            else:
                new += 1
            blobs[rel] = data

with open(out, 'wb') as handle:
    for rel in sorted(blobs):
        handle.write(('%s  %s\n' % (hashlib.sha256(blobs[rel]).hexdigest(), rel)).encode('utf-8'))
print('base regular files %d; laid over %d; new %d; entries %d' % (base_count, laid, new, len(blobs)))
