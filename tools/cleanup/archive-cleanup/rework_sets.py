# rework_sets.py · 评审退回项返工（2026-12-14）：评审 §8 改指方案 + §9 第 1 条观察项。
#   集 1：新增改件 docs/architecture/README.md（HEAD 原样仅第 8 行一处：链接改指
#         在用版、链接文字「已归档」→「在用版」）；files/baselines/tree.md5 同步；
#         台账第 3 行依据句改写为实情；message.txt 同步。
#   集 2：docs/archive/README.md 九行导航叙述末尾补去向一句；tree.md5 相应刷新。
# 用法：python -I -B -X utf8 rework_sets.py patch   —— 改字节与清单
#       python -I -B -X utf8 rework_sets.py md5     —— 仅按 files.txt 顺序重刷两集 tree.md5
# 只读外部：共享树 HEAD 的 docs/architecture/README.md（git show）。不改仓、不碰共享树工作区。
import hashlib
import io
import os
import subprocess
import sys

BASE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(BASE)
os.chdir(TOP)
SHARED = os.path.join(os.path.expanduser('~'), 'Desktop', 'AIKernel_rescue',
                      'work', 'wt-gui-refresh')
HEAD = '41475813923f2d15b41e960052e6790f8e6a53e2'
ARCH = 'docs/architecture/README.md'
SET1 = os.path.join('sets', 'archive-cleanup')
SET2 = os.path.join('sets', 'archive-rules')

OLD_TEXT = '（已归档，2026-12-05）'.encode('utf-8')
NEW_TEXT = '（在用版，2026-12-05）'.encode('utf-8')
OLD_TGT = '](../archive/architecture/ops-baseline-eval-2026-12-05.md)'.encode('utf-8')
NEW_TGT = '](../architecture/console/ops-baseline-eval-2026-12-05.md)'.encode('utf-8')

REG_OLD = ('在用版信息为超集；在用引用 0（主任务书 3 处链接原指向不存在的 '
           '`docs/archive/architecture/console/` 路径，随本笔改指在用版）').encode('utf-8')
REG_NEW = ('在用版信息为超集；在用入口页 `docs/architecture/README.md` 原有 1 条活链接'
           '指向本件，随本笔改指在用版（主任务书 3 处链接原指向不存在的 '
           '`docs/archive/architecture/console/` 路径，同笔改指在用版）').encode('utf-8')

ARC_ANCHOR = '已由归档总索引逐件承载，此处不重列表格。\n'.encode('utf-8')
ARC_ADD = ('其中 `agent-architecture-entry.md`、`w76-desktop-demo.md` 两件已删除，'
           '去处见清理台账 `docs/ledger/registers/archive-cleanup-2026-12.md`。\n').encode('utf-8')

MSG1 = """docs: retire six dead archive pieces and start the cleanup ledger

The 2026-12-14 policy stops archiving: useless archive files are deleted
outright and only the ledger records it. Six pieces go, each checked first
against the inventory and a content comparison: the nested legacy INDEX is
a 147-line prefix of the kept flat one; the transitional misc entry README
was registered obsolete and its navigation rows already live in the
archive README appendix; the archived ops-baseline eval is a cleaned
duplicate whose in-use twin carries everything; the pre-git v1.50 task
book was superseded by the v1.51 line and has no content references; the
W76 web-demo write-up belongs to an abandoned line; the agent/ai entry is
a pointer page whose merge target is system-architecture section 3.3.

The new register docs/ledger/registers/archive-cleanup-2026-12.md records
path, sha256, size, reason and basis per removal, including the one live
in-use reference: the architecture entry README linked to the archived
eval, and that link now aims at the in-use version. The ledger README
points at the register and fixes its interface-integration link to the
archived register; the archive README fixes the task-book and handoff
links. docs/archive/INDEX.md is regenerated with tools/gen_archive_index.py,
whose dead annotation keys and frozen-archive wording are cleaned; the
debt baseline is tightened by its own update command; the three task-book
links that aimed at a phantom archive path now aim at the in-use eval;
tree-charter recounts docs/ at 231 files (six removals, the new ledger
register included).

Docs: docs/ledger/registers/archive-cleanup-2026-12.md, docs/architecture/README.md \u2014 the ledger opens with the six removals and the entry-page link now aims at the in-use eval
"""

MSG2 = """docs: rewrite the archive clauses for the delete-and-ledger policy

The eight must-rewrite clauses move to the 2026-12-14 wording: archive is
no longer frozen - useless archive files are deleted outright and recorded
in the cleanup ledger, kept files stay, archive body text is not rewritten.
documentation-standard drops the batch-archiving clause, ties historical
wording to ledger registration and ends the mirror-copy rule; the docs
entry rows and index line point at the ledger instead of an append-only
archive; the archive README now states the ledger governs dispositions,
keeps the preserved-directory pointer for location only, and retires its
append-only promise; its nine-row navigation note now records where the
two deleted rows went (the cleanup ledger register). The completion
criteria line (evidence archived and registered) stays untouched as
evidence retention per the ruling. zero-loss-rules keeps the
two-recoverable-copies precondition and adds the ledger duty for archive
cleanup; tree-charter 5.8 notes the host archive is no longer a
requirement. The archive index row for the README is regenerated in the
same stroke.

Docs: docs/standards/documentation-standard.md, docs/archive/README.md \u2014 the archive clauses follow the new delete-and-ledger policy
"""


def sha(b):
    return hashlib.sha256(b).hexdigest()


def md5(b):
    return hashlib.md5(b).hexdigest()


def read(p):
    return io.open(p, 'rb').read()


def write_text(p, b):
    assert b'\r' not in b, p
    assert not b.startswith(b'\xef\xbb\xbf'), p
    assert b.endswith(b'\n'), p
    io.open(p, 'wb').write(b)


def read_lines(p):
    return [l for l in read(p).decode('utf-8').split('\n') if l]


def write_list(p, rows):
    write_text(p, ('\n'.join(rows) + '\n').encode('utf-8'))


def check_message(p, files_rows):
    raw = read(p)
    assert b'\r' not in raw and not raw.startswith(b'\xef\xbb\xbf') and raw.endswith(b'\n'), p
    text = raw.decode('utf-8')
    title = text.split('\n', 1)[0]
    assert len(title.encode('utf-8')) <= 72, (p, len(title.encode('utf-8')))
    assert all(ord(c) < 128 for c in title), p
    docs = [l for l in text.split('\n') if l.startswith('Docs:')]
    assert len(docs) == 1, p
    assert ' \u2014 ' in docs[0], p
    listed = docs[0][len('Docs:'):].split(' \u2014 ')[0]
    for tok in [t.strip() for t in listed.split(',')]:
        assert tok in files_rows, (p, tok)


def refresh_md5(setdir):
    files = read_lines(os.path.join(setdir, 'files.txt'))
    dels = [r.split(None, 1)[0] for r in (read_lines(os.path.join(setdir, 'deletes.txt')) if os.path.exists(os.path.join(setdir, 'deletes.txt')) else [])]
    old = {r.split(None, 1)[1].strip(): r.split(None, 1)[0] for r in read_lines(os.path.join(setdir, 'tree.md5'))}
    rows = []
    for p in files:
        if p in dels:
            continue
        data = read(os.path.join(setdir, 'tree', *p.split('/')))
        assert b'\r' not in data and not data.startswith(b'\xef\xbb\xbf') and data.endswith(b'\n'), p
        rows.append('%s  %s' % (md5(data), p))
        if p in old and old[p] != md5(data):
            print('  md5 changed: %s  %s -> %s' % (p, old[p], md5(data)))
    write_list(os.path.join(setdir, 'tree.md5'), rows)


mode = sys.argv[1] if len(sys.argv) > 1 else 'patch'

if mode == 'md5':
    refresh_md5(SET1)
    refresh_md5(SET2)
    print('tree.md5 refreshed (both sets)')
    sys.exit(0)

assert mode == 'patch'

# ---------- 集 1：新增改件 docs/architecture/README.md ----------
head_readme = subprocess.run(['git', '-C', SHARED, 'show', HEAD + ':' + ARCH],
                             capture_output=True, check=True).stdout
lines = head_readme.split(b'\n')
assert head_readme.count(OLD_TEXT) == 1 and head_readme.count(OLD_TGT) == 1, 'anchor not unique in HEAD README'
line8 = lines[7]
assert line8.count(OLD_TEXT) == 1 and line8.count(OLD_TGT) == 1, 'anchor not on line 8'
new_line8 = line8.replace(OLD_TEXT, NEW_TEXT).replace(OLD_TGT, NEW_TGT)
new_readme = b'\n'.join(lines[:7] + [new_line8] + lines[8:])
assert new_readme != head_readme
out = os.path.join(SET1, 'tree', *ARCH.split('/'))
os.makedirs(os.path.dirname(out), exist_ok=True)
write_text(out, new_readme)
head_sha = sha(head_readme)
new_md5 = md5(new_readme)
print('set1: tree/%s written (md5 %s, HEAD sha %s)' % (ARCH, new_md5[:12], head_sha[:12]))

files_p = os.path.join(SET1, 'files.txt')
files_rows = read_lines(files_p)
if ARCH not in files_rows:
    i = files_rows.index('docs/tasks/integrated-system/task-book.md')
    files_rows.insert(i + 1, ARCH)
    write_list(files_p, files_rows)
assert files_rows.count(ARCH) == 1

bl_p = os.path.join(SET1, 'baselines.txt')
bl_rows = read_lines(bl_p)
row = '%s  %s' % (ARCH, head_sha)
if row not in bl_rows:
    j = next(k for k, r in enumerate(bl_rows) if r.startswith('docs/tasks/integrated-system/task-book.md  '))
    bl_rows.insert(j + 1, row)
write_list(bl_p, bl_rows)

# tree.md5 全量按 files.txt 顺序重刷（含上面新件；未改件的行应与原值一致）
refresh_md5(SET1)

# ---------- 集 1：台账第 3 行依据句 ----------
reg_p = os.path.join(SET1, 'tree', 'docs', 'ledger', 'registers', 'archive-cleanup-2026-12.md')
reg = read(reg_p)
if reg.count(REG_OLD) == 1:
    reg = reg.replace(REG_OLD, REG_NEW)
else:
    assert reg.count(REG_NEW) == 1, 'register anchor not found (neither old nor new)'
write_text(reg_p, reg)
row3 = [l for l in reg.decode('utf-8').split('\n') if 'ops-baseline-eval-2026-12-05.md' in l][0]
assert '在用引用 0' not in row3, 'row 3 still claims zero in-use references'
print('set1: register row 3 basis rewritten')

# ---------- 集 1：message.txt ----------
m1p = os.path.join(SET1, 'message.txt')
write_text(m1p, MSG1.encode('utf-8'))
check_message(m1p, files_rows)
print('set1: message.txt rewritten, Docs line checked')

# ---------- 集 2：archive/README.md 补去向句 ----------
arc_p = os.path.join(SET2, 'tree', 'docs', 'archive', 'README.md')
arc = read(arc_p)
if arc.count(ARC_ADD[:-1]) == 0:
    assert arc.count(ARC_ANCHOR) == 1, 'archive README anchor not unique'
    arc = arc.replace(ARC_ANCHOR, ARC_ANCHOR[:-1] + ARC_ADD)
else:
    assert arc.count(ARC_ADD[:-1]) == 1, 'archive README addendum duplicated'
assert '在用引用 0'.encode('utf-8') not in arc
write_text(arc_p, arc)
print('set2: archive/README.md destination sentence appended')

# ---------- 集 2：message.txt ----------
files2 = read_lines(os.path.join(SET2, 'files.txt'))
m2p = os.path.join(SET2, 'message.txt')
write_text(m2p, MSG2.encode('utf-8'))
check_message(m2p, files2)
print('set2: message.txt rewritten, Docs line checked')

# ---------- 集 2：tree.md5（INDEX 行稍后在隔离副本重生成后再刷） ----------
print('patch done; run "md5" again after set-2 INDEX regeneration')
