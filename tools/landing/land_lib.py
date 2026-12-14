# -*- coding: utf-8 -*-
# 2026-12-13, helpers of the acceptance lead's landing driver for the tools
# round (land.sh calls them; nothing here writes into the shared tree's
# working files except where land.sh says so).
#   land_lib.py modes        <repo> <head> <tree> <files.txt>
#   land_lib.py verify-commit <repo> <old head> <files.txt>
#   land_lib.py materialize  <repo> <head> <commit set dir> <files.txt>
#   land_lib.py manifest-set <final-state list> <out commit set dir> <message template>
#   land_lib.py list-equals-tree <repo> <head> <list>
import hashlib
import io
import os
import subprocess
import sys


def git(repo, *args, data=None):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo] + list(args), input=data,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        sys.exit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


def read_list(path):
    return [l.strip() for l in io.open(path, encoding='utf-8') if l.strip()]


def stop(msg):
    sys.exit('STOP: ' + msg)


cmd = sys.argv[1]
if cmd == 'modes':
    repo, head, tree, files = sys.argv[2:6]
    bad = 0
    for path in read_list(files):
        at_head = git(repo, 'ls-tree', head, '--', path).decode().strip()
        in_tree = git(repo, 'ls-tree', tree, '--', path).decode().strip()
        if not in_tree:
            print('NOT IN THE PREVIEW TREE  %s' % path)
            bad += 1
            continue
        tm = in_tree.split(' ')[0]
        folder, name = os.path.split(path)
        ext = os.path.splitext(name)[1]
        if at_head:
            hm = at_head.split(' ')[0]
            ok, rule = tm == hm, 'replaced: keeps the mode of the head (%s)' % hm
        elif ext == '.sh':
            ok, rule = tm == '100755', 'new shell script: must be 100755'
        elif folder == 'tools' and ext == '.py':
            ok, rule = tm == '100755', 'new tools/*.py: must be 100755 (the folder convention)'
        else:
            ok, rule = tm == '100644', 'new file: must be 100644'
        print('%-8s %-7s %s  %s' % ('ok' if ok else 'WRONG', tm, path, rule))
        bad += 0 if ok else 1
    print('mode check: files %d ; wrong %d' % (len(read_list(files)), bad))
    sys.exit(1 if bad else 0)

elif cmd == 'verify-commit':
    repo, old, files = sys.argv[2:5]
    new = git(repo, 'rev-parse', 'HEAD').decode().strip()
    parent = git(repo, 'rev-parse', '%s^' % new).decode().strip()
    changed = sorted(x for x in git(repo, 'diff-tree', '-r', '--name-only', parent, new).decode().split('\n') if x)
    listed = sorted(read_list(files))
    porcelain = [x for x in git(repo, 'status', '--porcelain').decode().split('\n') if x.strip()]
    print('head %s -> %s ; parent is the old head: %s' % (old[:10], new[:10], parent == old))
    print('changed paths %d ; equal to the file list: %s' % (len(changed), changed == listed))
    if changed != listed:
        print('  only in the commit:', sorted(set(changed) - set(listed)))
        print('  only in the list  :', sorted(set(listed) - set(changed)))
    print('working tree status lines: %d' % len(porcelain))
    for l in porcelain[:10]:
        print('   ', l)
    sys.exit(0 if (parent == old and changed == listed and not porcelain) else 1)

elif cmd == 'materialize':
    # New files of the commit do not exist in the working tree yet (the
    # commit tool only replaces files that are there). They are written with
    # the committed bytes, and each one is compared with the committed blob.
    repo, head, cdir, files = sys.argv[2:6]
    written = present = 0
    for path in read_list(files):
        full = os.path.join(repo, path.replace('/', os.sep))
        if os.path.exists(full):
            present += 1
            continue
        blob = git(repo, 'cat-file', '-p', '%s:%s' % (head, path))
        src = open(os.path.join(cdir, 'tree', path.replace('/', os.sep)), 'rb').read()
        if src != blob:
            stop('the set copy differs from the committed blob: ' + path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, 'wb') as f:
            f.write(blob)
        if open(full, 'rb').read() != blob:
            stop('written file differs from the committed blob: ' + path)
        written += 1
        print('   written to the working tree: %s (%d bytes)' % (path, len(blob)))
    print('materialize: already there %d ; written %d' % (present, written))

elif cmd == 'manifest-set':
    src, out, template = sys.argv[2:5]
    data = open(src, 'rb').read()
    assert b'\r' not in data and data.endswith(b'\n') and not data.startswith(b'\xef\xbb\xbf')
    entries = len([l for l in data.split(b'\n') if l.strip()])
    msg = open(template, 'rb').read()
    msg = msg.replace(b'{{entries}}', str(entries).encode())
    assert b'{{' not in msg and b'\r' not in msg and b'\n\n' in msg and msg.endswith(b'\n')
    target = os.path.join(out, 'tree', 'MANIFEST.sha256')
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, 'wb') as f:
        f.write(data)
    with open(os.path.join(out, 'tree.md5'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('%s  MANIFEST.sha256\n' % hashlib.md5(data).hexdigest())
    with open(os.path.join(out, 'files.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('MANIFEST.sha256\n')
    with open(os.path.join(out, 'message.txt'), 'wb') as f:
        f.write(msg)
    print('manifest set written: entries %d ; list sha256 prefix %s' % (entries, hashlib.sha256(data).hexdigest()[:16]))

elif cmd == 'list-equals-tree':
    # every entry of the list is recomputed from the blob at the head, and
    # the entries are exactly the regular files of the head
    repo, head, path = sys.argv[2:5]
    entries = {}
    for line in io.open(path, encoding='utf-8'):
        if line.strip():
            d, p = line.split('  ', 1)
            entries[p.strip()] = d.strip()
    ls = git(repo, 'ls-tree', '-r', '-z', head).decode('utf-8')
    regular = set()
    for row in ls.split('\0'):
        if row:
            meta, p = row.split('\t', 1)
            mode, typ, _oid = meta.split()
            if typ == 'blob' and mode in ('100644', '100755'):
                regular.add(p)
    # the list does not list itself
    regular.discard('MANIFEST.sha256')
    bad = 0
    for p, d in sorted(entries.items()):
        if hashlib.sha256(git(repo, 'cat-file', '-p', '%s:%s' % (head, p))).hexdigest() != d:
            print('MISMATCH', p)
            bad += 1
    print('list entries %d ; mismatches %d ; files of the head not in the list %d ; entries not in the head %d'
          % (len(entries), bad, len(regular - set(entries)), len(set(entries) - regular)))
    for p in sorted(regular - set(entries))[:10]:
        print('   not listed:', p)
    sys.exit(1 if bad or regular != set(entries) else 0)
