# The file set of one commit made from a frozen candidate tree: every file
# of the tree whose bytes differ from the base commit, plus the tracked
# binaries the build made (with the digest they must have) and the lines of
# the manifest for them. Output, under <out>/<level>/: tree/ (the overlay),
# files.txt (the paths the commit changes), tree.md5 (every file of the
# overlay).
# usage: build_commit_from_tree.py <repo> <candidate dir> <base commit> <out dir> <level>
#          [--binary <file>=<sha256>:<repo path>]...
#          [--manifest <manifest path>#<line>:<repo path>]...
import hashlib
import io
import os
import subprocess
import sys

REPO, CAND, BASE, OUT, LEVEL = sys.argv[1:6]
args = sys.argv[6:]
binaries, manifests = [], []
while args:
    if args[0] == '--binary':
        file, _eq, rest = args[1].partition('=')
        digest, _c, path = rest.partition(':')
        binaries.append((file, digest, path))
    elif args[0] == '--manifest':
        where, _c, path = args[1].partition(':')
        name, _h, number = where.rpartition('#')
        manifests.append((name, int(number), path))
    else:
        raise SystemExit('unknown argument ' + args[0])
    args = args[2:]


def git(*args):
    p = subprocess.run(['git'] + list(args), cwd=REPO, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


def at_base(rel):
    p = subprocess.run(['git', 'cat-file', '-e', '%s:%s' % (BASE, rel)], cwd=REPO,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.returncode == 0


def md5(data):
    return hashlib.md5(data).hexdigest()


assert git('rev-parse', '--short=7', BASE).decode().strip() == BASE, 'the base commit is not in the repository'
files = {}
listed = [line.split('  ', 1) for line in
          io.open(os.path.join(CAND, os.path.basename(os.path.normpath(CAND)) + '-lf.md5'), encoding='utf-8')
          if line.strip()]
for digest, rel in listed:
    rel = rel.strip()
    data = open(os.path.join(CAND, 'tree', rel.replace('/', os.sep)), 'rb').read()
    assert md5(data) == digest, rel
    assert b'\0' in data[:8192] or b'\r' not in data, rel
    if at_base(rel) and git('cat-file', '-p', '%s:%s' % (BASE, rel)) == data:
        continue                                   # the base already has these bytes
    files[rel] = data
print('the candidate tree: %d files, %d differ from %s' % (len(listed), len(files), BASE))

digests = {}
for file, digest, rel in binaries:
    data = open(file, 'rb').read()
    got = hashlib.sha256(data).hexdigest()
    assert got == digest, ('the digest of a tracked binary', file, got)
    assert b'\0' in data[:8192], ('not a binary', file)
    files[rel] = data
    digests[rel] = digest
    print('%s: %d bytes, %s' % (rel, len(data), got))

for name, number, rel in manifests:
    assert rel in digests, ('no binary given for the manifest line', rel)
    text = git('cat-file', '-p', '%s:%s' % (BASE, name))
    lines = text.split(b'\n')
    old, _s, listed_name = lines[number - 1].partition(b'  ')
    assert listed_name.decode() == rel, (lines[number - 1],)
    lines[number - 1] = digests[rel].encode() + b'  ' + listed_name
    new = b'\n'.join(lines)
    assert len(text.split(b'\n')) == len(new.split(b'\n'))
    assert sum(1 for a, b in zip(text.split(b'\n'), new.split(b'\n')) if a != b) == 1
    files[name] = new
    print('%s line %d: %s -> %s' % (name, number, old.decode()[:12], digests[rel][:12]))

root = os.path.join(OUT, LEVEL)
if os.path.exists(root):
    raise SystemExit('the output directory exists, remove it by hand first: ' + root)
rows = []
for rel in sorted(files):
    dst = os.path.join(root, 'tree', rel.replace('/', os.sep))
    if not os.path.isdir(os.path.dirname(dst)):
        os.makedirs(os.path.dirname(dst))
    with io.open(dst, 'wb') as f:
        f.write(files[rel])
    assert open(dst, 'rb').read() == files[rel], rel
    rows.append('%s  %s\n' % (md5(files[rel]), rel))
with io.open(os.path.join(root, 'tree.md5'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(rows)
with io.open(os.path.join(root, 'files.txt'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(rel + '\n' for rel in sorted(files))
print('%s: %d files' % (LEVEL, len(files)))
for rel in sorted(files):
    print('  %s %s' % ('new    ' if not at_base(rel) else 'changed', rel))
