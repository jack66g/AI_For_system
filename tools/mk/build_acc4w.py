# The tree of the wrapping commit (W): the tree of the mechanism commit
# with the four wrapping packages over it. What more than one package
# delivered is merged here: the Makefile of the desktop (each package added
# the language mechanism to the link lines of its own test programs) and the
# allow list of the checker (each package added its entries). The English
# table's header is not made here: it is generated from the string files on
# the build machine and pulled back. The gate of the tests Makefile asks the
# checker for the strict answer from this commit on.
# usage: build_acc4w.py <out dir>
import ast
import os
import subprocess
import sys

A = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1]
E = os.path.join(A, 'acc4e', 'tree')
PKGS = ['p1', 'p2', 'p3', 'p4']
NATIVE = 'user/desktop/native/'


def read(path):
    data = open(path, 'rb').read()
    assert b'\r' not in data, ('a CR byte', path)
    return data.decode('utf-8')


def full(pkg, rel):
    return read(os.path.join(A, pkg, 'full', rel.replace('/', os.sep)))


FILES = {
    'p1': ['build/i18n/strings/p1-files.tsv', NATIVE + 'file_browser.c', NATIVE + 'files_ui.c'],
    'p2': ['build/i18n/strings/p2-canvas.tsv', 'tests/desktop/native/test_canvas_store.c',
           NATIVE + 'canvas_layout.c', NATIVE + 'canvas_store.c', NATIVE + 'canvas_store.h',
           NATIVE + 'canvas_ui.c'],
    'p3': ['build/i18n/strings/p3-settings.tsv', 'build/i18n/cjk_strings_baseline.txt',
           'tests/desktop/native/test_settings_lang.c', 'tests/desktop/native/test_settings_lang.py',
           NATIVE + 'workspace.c', NATIVE + 'workspace.h'],
    'p4': ['build/i18n/strings/p4-shell.tsv', 'build/i18n/desktop_lang_display_keys.txt',
           'tests/desktop/native/test_dock_tip.c', NATIVE + 'shell.c', NATIVE + 'notice_drawer.c',
           NATIVE + 'surface.c', NATIVE + 'wallpaper_pick.c', NATIVE + 'wallpaper_pick_jpeg.c'],
}

if os.path.exists(OUT):
    raise SystemExit('the output directory exists, remove it by hand first: ' + OUT)
tree = os.path.join(OUT, 'tree')
files = {}
for root, _dirs, names in os.walk(E):
    for name in names:
        path = os.path.join(root, name)
        files[os.path.relpath(path, E).replace(os.sep, '/')] = read(path)
print('the tree of the mechanism commit: %d files' % len(files))

for pkg in PKGS:
    for rel in FILES[pkg]:
        files[rel] = full(pkg, rel)
        print('%s: %s' % (pkg, rel))

# ---- the Makefile of the desktop: each package over the same base -----------
base = read(os.path.join(A, 'acc3', 'tree', NATIVE.replace('/', os.sep), 'Makefile'))
merged = base
work = os.path.join(OUT, '_makefile')
os.makedirs(work)
for pkg in PKGS:
    for name, text in (('ours', merged), ('base', base), ('theirs', full(pkg, NATIVE + 'Makefile'))):
        open(os.path.join(work, name), 'wb').write(text.encode('utf-8'))
    p = subprocess.run(['git', 'merge-file', '-p', os.path.join(work, 'ours'), os.path.join(work, 'base'),
                        os.path.join(work, 'theirs')], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise SystemExit('the Makefile does not merge cleanly at %s (conflicts %d):\n%s'
                         % (pkg, p.returncode, p.stdout.decode('utf-8', 'replace')[:3000]))
    merged = p.stdout.decode('utf-8')
    print('Makefile: merged with %s' % pkg)
files[NATIVE + 'Makefile'] = merged

# ---- the allow list of the checker -------------------------------------------
CHECKER = 'build/i18n/i18n_check_desktop.py'


def allowlist(text):
    """(prefix, ordered {file: [inner lines]}, suffix) of the ALLOWLIST of a checker."""
    start = text.index('ALLOWLIST = {')
    end = text.index('\n}\n', start) + 3
    body = text[start:end]
    order, inner, current = [], {}, None
    for line in body.split('\n')[1:-2]:
        s = line.strip()
        if s.endswith('[') and s.startswith("'"):
            current = ast.literal_eval(s[:-1].rstrip(': \t'))
            order.append(current)
            inner[current] = []
        elif s in ('],', ']'):
            current = None
        elif current is not None:
            inner[current].append(line)
    return text[:start], order, inner, text[end:]


def values(lines):
    out = []
    for line in lines:
        s = line.strip().rstrip(',')
        if s and not s.startswith('#'):
            out.extend(ast.literal_eval('[' + s + ']'))
    return out


master = read(os.path.join(A, 'acc4e', 'tree', CHECKER.replace('/', os.sep)))
prefix, order, inner, suffix = allowlist(master)
seen = {k: set(values(v)) for k, v in inner.items()}
for pkg in ['p1', 'p2', 'p3']:
    _p, p_order, p_inner, _s = allowlist(full(pkg, CHECKER))
    for key in p_order:
        lines = inner.setdefault(key, [])
        seen.setdefault(key, set())
        if key not in order:
            order.append(key)
        head = []
        for line in p_inner[key]:
            s = line.strip()
            if s.startswith('#'):
                # the reason of a group travels with it; a path into the
                # working directories of the acceptance does not.
                line = line.replace('，理由见 accept/%s/allowlist.txt' % pkg, '').replace(
                    '新增，', '：').replace('允许清单登记见 accept/%s/allowlist.txt' % pkg, '')
                head.append(line)
                continue
            head = [h for h in head]
            # an entry a package still carries the way the base had it is the
            # one the base lists now with its ~, not a second entry
            new = [v for v in values([line])
                   if v not in seen[key] and '~' + v not in seen[key]]
            if not new:
                continue
            lines.extend(head)
            head = []
            lines.append(line)
            seen[key].update(new)
text = prefix + 'ALLOWLIST = {\n'
# An exemption that rode on a fragment of another: under the exact rule of
# this checker it has to be listed on its own (the strict run of the draft
# named it). A category subtitle of the settings page, drawn through L_().
inner['workspace.c'].extend([
    '        # 「模型与连接」分类的副标题：静态结构表里的字面量，页面头经',
    '        # L_(cat->subtitle) 绘制；此前只是因为含着预设名「自定义接口」',
    '        # 才被片段放行，按整条相等的规则须自己登记。',
    "        '常用供应商预设（含 DeepSeek）、自定义接口、测试与保存',",
])
for key in order:
    text += "    '%s': [\n" % key
    text += ''.join(line + '\n' for line in inner[key])
    text += '    ],\n'
text += '}\n' + suffix
ast.parse(text)
files[CHECKER] = text
print('checker: the allow list has %s' % ', '.join('%s %d' % (k, len(values(v))) for k, v in inner.items()))

# ---- the tests Makefile: the gate asks for the strict answer ------------------
gate = files['tests/Makefile']
old = '\tpython3 "$(ROOT)/build/i18n/i18n_check_desktop.py"\n'
assert gate.count(old) == 1 and gate.count('--strict') == 0
files['tests/Makefile'] = gate.replace(old, '\tpython3 "$(ROOT)/build/i18n/i18n_check_desktop.py" --strict\n')

lines = []
for rel in sorted(files):
    data = files[rel].encode('utf-8')
    target = os.path.join(tree, rel.replace('/', os.sep))
    os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, 'wb').write(data)
    lines.append('%s  %s\n' % (__import__('hashlib').md5(data).hexdigest(), rel))
with open(os.path.join(OUT, 'acc4w-draft.md5'), 'w', encoding='utf-8', newline='\n') as f:
    f.writelines(lines)
print('%d files written to the draft (the table header is still the one of the mechanism commit)' % len(files))
