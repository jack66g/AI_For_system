# The tree of the language-mechanism commit (E): the frozen snapshot, the
# fixes of the third round of the mechanism over it, and the three files the
# acceptance owns (the checker with its self-test, the desktop's language
# test). Written out with a list of digests; every file must have LF ends.
# usage: build_acc4e.py <out dir>
import hashlib
import os
import shutil
import sys

A = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))      # accept
W = os.path.dirname(os.path.dirname(A))                              # work
OUT = sys.argv[1]
SNAP = os.path.join(A, 'acc3', 'tree')
P0R3 = os.path.join(A, 'p0r3', 'full')
MASTER = os.path.join(W, 'wt-gui-refresh')
FROM_ROUND = ['tests/console/test_aik_greeter.py', 'user/console/greeter/aik-greeter',
              'user/services/aikctl/aikctl', 'user/services/aikctl/tests/test_lang.sh',
              'user/shared/include/ui_lang.h', 'user/shared/lang/tests/test_ui_lang.c',
              'user/shared/lang/ui_lang.c']
FROM_MASTER = ['build/i18n/i18n_check_desktop.py', 'build/i18n/test_i18n_check_desktop.py',
               'tests/desktop/native/test_desktop_lang.c']


def md5(data):
    return hashlib.md5(data).hexdigest()


if os.path.exists(OUT):
    raise SystemExit('the output directory exists, remove it by hand first: ' + OUT)
tree = os.path.join(OUT, 'tree')
shutil.copytree(SNAP, tree)
files = {}
for root, _dirs, names in os.walk(tree):
    for name in names:
        path = os.path.join(root, name)
        files[os.path.relpath(path, tree).replace(os.sep, '/')] = open(path, 'rb').read()
print('snapshot: %d files' % len(files))
for source, listed in ((P0R3, FROM_ROUND), (MASTER, FROM_MASTER)):
    for rel in listed:
        data = open(os.path.join(source, rel.replace('/', os.sep)), 'rb').read()
        was = md5(files[rel]) if rel in files else None
        files[rel] = data
        print('%-52s %s -> %s' % (rel, was, md5(data)))
lines = []
for rel in sorted(files):
    data = files[rel]
    assert b'\0' in data[:8192] or b'\r' not in data, ('a CR byte', rel)
    target = os.path.join(tree, rel.replace('/', os.sep))
    if not os.path.exists(target):
        os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, 'wb').write(data)
    assert open(target, 'rb').read() == data, rel
    lines.append('%s  %s\n' % (md5(data), rel))
with open(os.path.join(OUT, 'acc4e-lf.md5'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(lines)
print('%d files written; %d' % (len(files), len(lines)))
