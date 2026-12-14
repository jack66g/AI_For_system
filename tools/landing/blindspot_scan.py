# -*- coding: utf-8 -*-
# 2026-12-13, the lead's scan for the home-path shapes the documentation
# gate cannot see: its windir and homedir classes need an ASCII name field
# after the directory, so an account with non-ASCII letters is never matched
# and neither is a path that stops right after the directory.
# Prints counts and positions only; the matched text is never printed, and
# the account name is read from the environment, not written here.
#   python -I -X utf8 blindspot_scan.py git <repo> <commit>
#   python -I -X utf8 blindspot_scan.py dir <root>
import io
import os
import re
import subprocess
import sys

W_PREFIX = re.compile(rb"(?<![A-Za-z0-9_])(?:[A-Za-z]:[/\\]+Users(?![A-Za-z])|/(?:mnt/[A-Za-z]/)?[cC]/Users(?![A-Za-z]))")
H_PREFIX = re.compile(rb"(?<!\w)/home/")
CAP = 4 * 1024 * 1024
TEXT = set('.md .txt .tsv .tab .csv .json .jsonl .yaml .yml .toml .ini .cfg .conf .config .mk .service '
           '.path .timer .target .mount .socket .rule .rules .polkit .policy .desktop .html .htm .js .css '
           '.py .sh .bash .c .h .cc .cpp .hpp .s .S .asm .rst .xml .sgml .sed .awk .pl .lua .diff .patch '
           '.log .list .lst .map .in .out .err .tmpl .template .spec .cmake .gn .am .ac .m4 .m4s .proto '
           '.gitignore .gitattributes .gitmodules .build .timestamp .sudoers .bashrc .profile .env .rc '
           '.editorconfig .mailmap .asc .sha256 .md5 .sha1 .sum .lock .pid .tmp .bak .old .orig .rej . Po '
           '.pot .po .mo'.split())
account = os.environ.get('USERNAME', '').strip()
ACC = [account.encode('utf-8')] if account else []
ACC16 = [account.encode('utf-16-le')] if account else []


def classify(data, at):
    # what follows the directory: an ASCII name (the gate sees it), a
    # non-ASCII name (the gate is blind), or nothing of a name (blind too)
    while at < len(data) and data[at:at + 1] in b' \t':
        at += 1
    if at >= len(data):
        return 'end'
    b = data[at]
    if b < 0x80:
        return 'ascii' if (chr(b).isalnum() or chr(b) in '_.') else 'noname'
    return 'nonascii'


def scan_bytes(data):
    r = {'windir-ascii': [], 'windir-nonascii': [], 'windir-noname': [], 'windir-end': [],
         'home-ascii': [], 'home-nonascii': [], 'home-noname': [], 'home-end': [],
         'account': [], 'account-utf16': []}
    if b'\x00' in data[:4096] and data.count(b'\x00') > len(data) // 4:
        try:
            data = data.decode('utf-16-le' if data[:2] != b'\xfe\xff' else 'utf-16-be').encode('utf-8')
        except UnicodeError:
            return r
    for m in W_PREFIX.finditer(data):
        r['windir-' + classify(data, m.end())].append(data.count(b'\n', 0, m.start()) + 1)
    for m in H_PREFIX.finditer(data):
        r['home-' + classify(data, m.end())].append(data.count(b'\n', 0, m.start()) + 1)
    for needle, key in ((ACC[0], 'account') if ACC else (b'', None),):
        if needle:
            start = 0
            while True:
                i = data.find(needle, start)
                if i < 0:
                    break
                r[key].append(data.count(b'\n', 0, i) + 1)
                start = i + len(needle)
    return r


def show(rel, r, totals):
    keys = [k for k in sorted(r) if r[k]]
    if not keys:
        return
    print('%s\t%s' % (rel, '\t'.join('%s=%d@%s' % (k, len(r[k]), ','.join(str(x) for x in r[k][:12])) for k in keys)))
    for k in keys:
        totals[k] = totals.get(k, 0) + len(r[k])
    totals['_files'] = totals.get('_files', 0) + 1


def run_git(repo, commit):
    out = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'ls-tree', '-r', '-z', commit],
                         stdout=subprocess.PIPE, check=True).stdout
    rows = []
    for row in out.split(b'\0'):
        if row:
            meta, path = row.split(b'\t', 1)
            mode, typ, oid = meta.decode().split()
            if typ == 'blob' and mode in ('100644', '100755'):
                rows.append((oid, path.decode('utf-8')))
    p = subprocess.Popen(['git', '--no-optional-locks', '-C', repo, 'cat-file', '--batch'],
                         stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    totals, big = {}, []
    for oid, path in rows:
        p.stdin.write((oid + '\n').encode())
        p.stdin.flush()
        head = p.stdout.readline().split()
        size = int(head[2])
        data = p.stdout.read(size)
        p.stdout.read(1)
        # blobs of a commit are read whole, so the large ones are scanned too
        if len(data) > CAP:
            big.append(path)
        show(path, scan_bytes(data), totals)
    p.stdin.close()
    p.wait()
    return len(rows), totals, big


def run_dir(root):
    totals, big, n = {}, [], 0
    for folder, dirs, names in os.walk(root):
        dirs[:] = [d for d in dirs if d not in ('.git', '__pycache__', 'bak')]
        for name in sorted(names):
            full = os.path.join(folder, name)
            if os.path.splitext(name)[1] not in TEXT and name not in ('Makefile', 'LICENSE', 'COPYING', 'AUTHORS', 'README', 'VERSION', 'Doxyfile', 'CHANGELOG', 'NEWS', 'OWNERS', 'CODEOWNERS', 'FUNDING.yml'):
                continue
            if os.path.islink(full) or os.path.getsize(full) > CAP:
                if not os.path.islink(full):
                    big.append(os.path.relpath(full, root).replace(os.sep, '/'))
                continue
            n += 1
            with open(full, 'rb') as f:
                show(os.path.relpath(full, root).replace(os.sep, '/'), scan_bytes(f.read()), totals)
    return n, totals, big


mode = sys.argv[1]
if mode == 'git':
    n, totals, big = run_git(os.path.abspath(sys.argv[2]), sys.argv[3])
else:
    n, totals, big = run_dir(os.path.abspath(sys.argv[2]))
print('files read %d ; files with hits %d ; over the size cap (git mode scans them, dir mode skips them) %d'
      % (n, totals.get('_files', 0), len(big)))
print('totals: ' + ', '.join('%s=%d' % (k, v) for k, v in sorted(totals.items()) if k != '_files'))
for path in big[:10]:
    print('   large:', path)
