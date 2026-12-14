# The commit candidate of the batch as one snapshot, taken from the Windows
# shared tree by explicit path (the tree carries other work too), with the two
# Makefiles that were merged by hand and the reviewed English table in place of
# the provisional one. LF everywhere (binaries are copied as they are), a
# checksum list beside it, and consistency checks against what was verified
# before:
#   - files untouched since the first acceptance snapshot must equal it;
#   - the language mechanism's files must equal its delivery mirror, except
#     the ones changed on purpose (listed).
# usage: snap_acc3.py <work dir> <out dir>
import hashlib
import io
import os
import sys

WORK, OUT = sys.argv[1], sys.argv[2]
TREE = os.path.join(WORK, 'wt-gui-refresh')
ACCEPT = os.path.join(WORK, 'gui-refresh', 'accept')

# --- the files of the commits, by path in the repository -------------------
A = [  # the seat's terminal settings, the merge / replace / cancel move
    'user/desktop/native/tty_raw.c',
    'user/desktop/native/tty_raw.h',
    'user/desktop/native/shell.c',
    'user/desktop/native/file_browser.c',
    'user/desktop/native/file_browser.h',
    'user/desktop/native/files_ui.c',
    'user/desktop/native/files_ui.h',
    'tests/desktop/native/file_browser_test.h',
    'tests/desktop/native/test_file_ops.c',
    'tests/desktop/native/test_files_ui.c',
    'tests/desktop/native/test_wallpaper_cache.c',
    'tests/desktop/native/test_prepare_input.c',
    'tests/Makefile',
    'user/desktop/native/Makefile',
]
B = [  # the layout of the rename box while the input method composes
    'user/desktop/native/files_ui_text.c',
    'user/desktop/native/files_ui_text.h',
    'tests/desktop/native/test_files_text.c',
]
C = [  # the dock's tooltip panel
    'user/desktop/native/surface.c',
    'user/desktop/native/surface.h',
    'user/desktop/native/canvas_ui.c',
    'tests/desktop/native/test_dock_tip.c',
    'tests/desktop/native/test_dock_tip.py',
]
D = [  # the modifiers of a click on the seat
    'user/console/session/aik-seat-display.c',
    'user/desktop/native/seat_display_protocol.h',
    'user/desktop/native/fb_seat.c',
    'user/desktop/native/fb_seat.h',
    'tests/console/test_aik_seat_display.c',
    'tests/desktop/native/test_broker_modifiers.c',
]
E = [  # the language mechanism (table header and baseline are made on the
       # build machine from the LF sources and pulled back afterwards)
    'user/shared/include/ui_lang.h',
    'user/shared/lang/Makefile',
    'user/shared/lang/ui_lang.c',
    'user/shared/lang/tests/test_ui_lang.c',
    'build/i18n/gen_desktop_lang.py',
    'build/i18n/i18n_check_desktop.py',
    'build/i18n/test_i18n_check_desktop.py',
    'build/i18n/desktop_lang_display_keys.txt',
    'build/i18n/strings/base.tsv',
    'user/desktop/native/desktop_lang.c',
    'user/desktop/native/desktop_lang.h',
    'tests/desktop/native/test_desktop_lang.c',
    'user/ai-runtime/occ/occ.c',
    'user/ai-runtime/occ/occ_core/occ_lang.c',
    'user/ai-runtime/occ/occ_core/occ_lang_tab.h',
    'user/ai-runtime/occ/tests/test_lang.c',
    'user/ai-runtime/occ/Makefile',
    'user/ai-runtime/observation/Makefile',
    'user/console/tui/Makefile',
    'user/services/aikctl/aikctl',
    'user/services/aikctl/tests/test_lang.sh',
    'user/console/greeter/aik-greeter',
    'tests/console/test_aik_greeter.py',
    'tests/catalog.tsv',
]
OVER = {
    'tests/Makefile': os.path.join(ACCEPT, 'mk2', 'tests.Makefile.final'),
    'user/desktop/native/Makefile':
        os.path.join(ACCEPT, 'mk', 'native-Makefile.integrated'),
}
# The mechanism delivered these as a patch and a full copy but never wrote
# them into the shared tree (it still holds the committed head): the
# delivery mirror is the source.
for _p in ('user/ai-runtime/occ/Makefile', 'user/ai-runtime/observation/Makefile',
           'user/console/tui/Makefile', 'tests/catalog.tsv'):
    OVER[_p] = os.path.join(ACCEPT, 'p0', 'full', _p)
# shell.c carries two work orders: the seat's terminal settings (commit A)
# and the language init (commit E). The mechanism delivered its two hunks as
# a patch and never wrote them into the shared tree, which still holds the
# terminal settings alone (the first gate run on the snapshot was green with
# a desktop that never called desktop_lang_init: every test runs in Chinese).
# The merged file is kept beside the two Makefiles; it is checked below.
_MERGED = os.path.join(ACCEPT, 'mk2', 'user', 'desktop', 'native', 'shell.c')
OVER['user/desktop/native/shell.c'] = _MERGED
# Mechanism files that differ from the delivery mirror on purpose.
CHANGED = {
    'build/i18n/i18n_check_desktop.py': 'the gate owner fixed the dead checks',
    'build/i18n/strings/base.tsv': 'the reviewed table, orphans removed',
    'tests/desktop/native/test_desktop_lang.c':
        'E1 compares the content: equal literals of two units share an '
        'address only without the sanitizer',
}
# Keys of the reviewed table that the second fix round of the Files window
# removed from the sources (the check reports them as orphans).
ORPHANS = [
    u'「%s」原来的位置上现在有一个同名的项目。',
    u'已移动 %zu 项%s。',
    u'已粘贴 %zu 项%s。',
    u'覆盖',
    u'这里已经有「%s」。要覆盖它，还是换一个名字？',
    u'，同名的项目跳过了',
]
BASE_HEAD = u"""# base.tsv — 桌面界面的英文表：审校版（2026-12-10），由设计稿
# work/gui-refresh/design/i18n/strings-en.tsv 逐条审校后整体替换掉施工期
# 的临时表。格式与增量纪律见 build/i18n/gen_desktop_lang.py 开头注释。
# 另含显示点补充键（出厂卡片 label、画布默认标题、内置壁纸名——见
# build/i18n/desktop_lang_display_keys.txt 与设计 open-questions Q9）。
# 各包裹的增量表放同目录的 <包裹>.tsv，生成器合并 strings/*.tsv。
zh	en
"""


def md5(data):
    return hashlib.md5(data).hexdigest()


def lf(data):
    if b'\0' in data[:8192]:
        return data                      # a binary: never touched
    return data.replace(b'\r\n', b'\n')


def read(path):
    with io.open(path, 'rb') as f:
        return f.read()


FILES = A + B + C + D + E
assert len(FILES) == len(set(FILES))
snap = {}
for path in FILES:
    src = OVER.get(path) or os.path.join(TREE, path.replace('/', os.sep))
    snap[path] = lf(read(src))

# The table: the reviewed rows, the orphans out, in the byte order of the keys.
reviewed = read(os.path.join(ACCEPT, 'i18n-base-reviewed.tsv')).decode('utf-8')
rows = {}
for raw in reviewed.split('\n'):
    raw = raw.rstrip('\r')
    if not raw.strip() or raw.startswith('#') or raw == u'zh\ten':
        continue
    zh, en = raw.split('\t', 1)
    rows[zh] = en
gone = [k for k in ORPHANS if rows.pop(k, None) is None]
assert not gone, gone
assert all(k in reviewed for k in ORPHANS)
table = BASE_HEAD + u''.join(u'%s\t%s\n' % (k, rows[k])
                             for k in sorted(rows, key=lambda k: k.encode('utf-8')))
snap['build/i18n/strings/base.tsv'] = table.encode('utf-8')
print('table rows: %d (reviewed %d, orphans out %d)'
      % (len(rows), len(rows) + len(ORPHANS), len(ORPHANS)))

# --- consistency against what was verified before -------------------------
old = {}
for raw in read(os.path.join(ACCEPT, 'acc2-lf.md5')).decode('utf-8').split('\n'):
    raw = raw.strip()
    if raw:
        digest, name = raw.split(None, 1)
        old[name.lstrip('*').strip()] = digest
MOVED_ON = set(A[2:7] + A[8:10] + A[12:14])   # changed by the fix rounds
# Changed after the first snapshot by the two rounds that were verified
# then (the rename box's buffer overrun, the dock tips): the checksums
# are of the working files as they were recorded at that time.
LATER = {
    'tests/desktop/native/test_files_text.c': 'bcc412ab',
    'user/desktop/native/surface.c': '11340d06',
    'tests/desktop/native/test_dock_tip.c': 'c9a8ecdb',
    # its header of the same fix has no recorded checksum: the buffer
    # itself is asserted below
    'user/desktop/native/files_ui_text.h': None,
}
same = differ = 0
for path in A[:14] + B + C:
    if path in MOVED_ON or path in LATER or path not in old:
        continue
    if old[path] == md5(snap[path]):
        same += 1
    else:
        differ += 1
        print('DIFFERS FROM THE FIRST SNAPSHOT %s' % path)
print('against the first acceptance snapshot: %d files the same, %d differ'
      % (same, differ))
assert differ == 0
for path, digest in LATER.items():
    if digest is None:
        continue
    raw = read(os.path.join(TREE, path.replace('/', os.sep)))
    assert md5(raw).startswith(digest), (path, md5(raw))
assert b'part[5]' in snap['user/desktop/native/files_ui_text.h']
assert b'part[4]' not in snap['user/desktop/native/files_ui_text.h']
print('the three files of the later rounds and the five-byte buffer: as verified then')

# The merged shell.c is the first snapshot's file plus exactly the four lines
# of the mechanism's patch, and nothing removed.
import difflib
import tarfile
with tarfile.open(os.path.join(ACCEPT, 'acc2.tar')) as _tar:
    _first = lf(_tar.extractfile(_tar.getmember('user/desktop/native/shell.c')).read())
_delta = list(difflib.ndiff(_first.decode('utf-8').split('\n'),
                            snap['user/desktop/native/shell.c'].decode('utf-8').split('\n')))
_added = [line[2:] for line in _delta if line.startswith('+ ')]
_removed = [line for line in _delta if line.startswith('- ')]
assert not _removed and len(_added) == 4, (_removed, _added)
assert _added[0].startswith(u'#include "desktop_lang.h"')
assert _added[3].strip() == u'desktop_lang_init();'
assert snap['user/desktop/native/shell.c'].count(b'desktop_lang_init') == 1
assert b'dsk_terminal_raw' in snap['user/desktop/native/shell.c']
print('shell.c: the terminal settings and the four lines of the language init')

mirror = os.path.join(ACCEPT, 'p0', 'full')
same = differ = 0
for path in E:
    m = os.path.join(mirror, path.replace('/', os.sep))
    if not os.path.isfile(m) or path in OVER or path in CHANGED:
        continue
    if lf(read(m)) == snap[path]:
        same += 1
    else:
        differ += 1
        print('DIFFERS FROM THE MECHANISM DELIVERY %s' % path)
print('against the mechanism delivery mirror: %d files the same, %d differ'
      % (same, differ))
assert differ == 0

# --- write ----------------------------------------------------------------
root = os.path.join(OUT, 'tree')
manifest = []
for path in sorted(snap):
    dst = os.path.join(root, path.replace('/', os.sep))
    d = os.path.dirname(dst)
    if not os.path.isdir(d):
        os.makedirs(d)
    with io.open(dst, 'wb') as f:
        f.write(snap[path])
    if b'\0' not in snap[path][:8192]:
        assert b'\r' not in snap[path], path
    manifest.append('%s  %s\n' % (md5(snap[path]), path))
with io.open(os.path.join(OUT, 'acc3-lf.md5'), 'w', encoding='utf-8',
             newline='\n') as f:
    f.write(''.join(manifest))
print('written %d files' % len(snap))
for path in sorted(snap):
    print('%s  %s' % (md5(snap[path])[:8], path))
