# The files of each commit of the step-04 batch (A to D), as cumulative
# trees: the tree of level N is the head 73a99a7 plus every file of the
# commits up to N, each at the version that commit carries. The sources:
#   - the frozen snapshot (work/gui-refresh/accept/acc3/tree): the final
#     version of every file of the batch;
#   - the first acceptance snapshot (acc2.tar): shell.c with the seat
#     terminal settings only (the language init comes with commit E);
#   - the Windows tree's two Makefiles, cut by level by their generators.
# Output, under <out>/<level>/: tree/ (the cumulative overlay), files.txt
# (the paths level changes), tree.md5 (every file of the cumulative tree).
# usage: build_commit_set.py <work dir> <out dir>
import hashlib
import io
import os
import subprocess
import sys
import tarfile

WORK, OUT = sys.argv[1], sys.argv[2]
TREE = os.path.join(WORK, 'wt-gui-refresh')
ACCEPT = os.path.join(WORK, 'gui-refresh', 'accept')
SNAP = os.path.join(ACCEPT, 'acc3', 'tree')
MK = os.path.join(ACCEPT, 'mk')


def read(path):
    with io.open(path, 'rb') as f:
        return f.read()


def lf(data):
    return data if b'\0' in data[:8192] else data.replace(b'\r\n', b'\n')


def md5(data):
    return hashlib.md5(data).hexdigest()


def snap(path):
    return read(os.path.join(SNAP, path.replace('/', os.sep)))


def generated(script, source, level):
    """A Makefile at a level, straight from the Windows tree's file."""
    text = lf(read(os.path.join(TREE, source.replace('/', os.sep))))
    if not os.path.isdir(OUT):
        os.makedirs(OUT)
    src = os.path.join(OUT, '_in.Makefile')
    dst = os.path.join(OUT, '_out.Makefile')
    with io.open(src, 'wb') as f:
        f.write(text)
    subprocess.check_call([sys.executable, '-I', os.path.join(MK, script), src, dst, level])
    return read(dst)


NATIVE = 'user/desktop/native/'
TESTS = 'tests/desktop/native/'
A = [
    NATIVE + 'tty_raw.c', NATIVE + 'tty_raw.h', NATIVE + 'shell.c',
    NATIVE + 'file_browser.c', NATIVE + 'file_browser.h',
    NATIVE + 'files_ui.c', NATIVE + 'files_ui.h',
    NATIVE + 'Makefile',
    TESTS + 'file_browser_test.h', TESTS + 'test_file_ops.c',
    TESTS + 'test_files_ui.c', TESTS + 'test_wallpaper_cache.c',
    TESTS + 'test_prepare_input.c',
    'tests/Makefile',
]
B = [NATIVE + 'files_ui_text.c', NATIVE + 'files_ui_text.h',
     TESTS + 'test_files_text.c', NATIVE + 'Makefile', 'tests/Makefile']
C = [NATIVE + 'surface.c', NATIVE + 'surface.h', NATIVE + 'canvas_ui.c',
     TESTS + 'test_dock_tip.c', TESTS + 'test_dock_tip.py',
     NATIVE + 'Makefile', 'tests/Makefile']
D = ['user/console/session/aik-seat-display.c',
     NATIVE + 'seat_display_protocol.h', NATIVE + 'fb_seat.c', NATIVE + 'fb_seat.h',
     'tests/console/test_aik_seat_display.c', TESTS + 'test_broker_modifiers.c',
     NATIVE + 'Makefile']
LEVELS = [('A', A), ('B', B), ('C', C), ('D', D)]

# shell.c of commit A: the seat terminal settings alone, from the first
# acceptance snapshot, checked against the list made with it.
with tarfile.open(os.path.join(ACCEPT, 'acc2.tar')) as tar:
    member = tar.getmember('user/desktop/native/shell.c')
    shell_a = lf(tar.extractfile(member).read())
listed = dict(line.split(None, 1)[::-1] for line in
              read(os.path.join(ACCEPT, 'acc2-lf.md5')).decode('utf-8').split('\n')
              if line.strip())
assert md5(shell_a) == listed['user/desktop/native/shell.c'].strip(), 'shell.c of the first snapshot'
assert b'desktop_lang_init' not in shell_a and b'dsk_terminal_raw' in shell_a
shell_e = snap(NATIVE + 'shell.c')
assert b'desktop_lang_init' in shell_e and b'dsk_terminal_raw' in shell_e

cumulative = {}
for level, files in LEVELS:
    for path in files:
        if path == NATIVE + 'shell.c' and level == 'A':
            cumulative[path] = shell_a
        elif path == NATIVE + 'Makefile':
            cumulative[path] = generated('make_native_makefile.py', path, level)
        elif path == 'tests/Makefile':
            cumulative[path] = generated('make_tests_makefile.py', path, level)
        else:
            cumulative[path] = snap(path)
            assert b'\0' not in cumulative[path][:8192] and b'\r' not in cumulative[path], path
    root = os.path.join(OUT, level)
    rows = []
    for path in sorted(cumulative):
        dst = os.path.join(root, 'tree', path.replace('/', os.sep))
        d = os.path.dirname(dst)
        if not os.path.isdir(d):
            os.makedirs(d)
        with io.open(dst, 'wb') as f:
            f.write(cumulative[path])
        rows.append('%s  %s\n' % (md5(cumulative[path]), path))
    with io.open(os.path.join(root, 'tree.md5'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join(rows))
    with io.open(os.path.join(root, 'files.txt'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join(p + '\n' for p in files))
    with tarfile.open(os.path.join(root, 'tree.tar'), 'w',
                      format=tarfile.GNU_FORMAT) as tar:
        for path in sorted(cumulative):
            info = tar.gettarinfo(os.path.join(root, 'tree', path.replace('/', os.sep)),
                                  arcname='tree/' + path)
            info.uid = info.gid = 0
            info.uname = info.gname = ''
            info.mtime = 0
            with io.open(os.path.join(root, 'tree', path.replace('/', os.sep)), 'rb') as f:
                tar.addfile(info, f)
    print('%s: %d files changed, %d in the cumulative tree' % (level, len(files), len(cumulative)))

# The level-E Makefiles of the generators must be the frozen ones: the
# generators were rewritten by levels after the snapshot was frozen.
for path, script in ((NATIVE + 'Makefile', 'make_native_makefile.py'),
                     ('tests/Makefile', 'make_tests_makefile.py')):
    assert generated(script, path, 'E') == snap(path), ('level E differs from the snapshot', path)
print('the level-E Makefiles are the frozen ones')
for f in ('_in.Makefile', '_out.Makefile'):
    os.remove(os.path.join(OUT, f))
