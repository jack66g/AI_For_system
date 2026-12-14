# build_sets.py · 归档清理两笔提交集的组装脚本（2026-12-14）。
# 输入：verify/harvest/ 下的逐件字节（set1 与 final 两态）与 verify/repo（隔离副本）。
# 输出：sets/archive-cleanup/（commit_closing.py 形状）与 sets/archive-rules/（land_sets.sh 形状）。
# 重跑安全：整体重建 sets/，不改仓与共享树。
import hashlib, io, os, subprocess

BASE = os.path.dirname(os.path.abspath(__file__))          # .../archive-cleanup-20261214/scripts
TOP  = os.path.dirname(BASE)                                # .../archive-cleanup-20261214
os.chdir(TOP)
VERIFY = 'verify/repo'
HEAD = '41475813923f2d15b41e960052e6790f8e6a53e2'

def blob_at_head(p):
    r = subprocess.run(['git', '-C', VERIFY, 'show', HEAD + ':' + p], capture_output=True)
    return r.stdout if r.returncode == 0 else None

def wt(p):
    return open(os.path.join(VERIFY, p), 'rb').read()

def sha(b): return hashlib.sha256(b).hexdigest()
def md5(b): return hashlib.md5(b).hexdigest()

deletes = [
    'docs/archive/misc/archive/legacy-longterm/INDEX.md',
    'docs/misc/README.md',
    'docs/archive/architecture/ops-baseline-eval-2026-12-05.md',
    'docs/archive/misc/archive/plans-closeout-2026-12-02/task-book-before-v1.51.md',
    'docs/misc/archive/w76-desktop-demo.md',
    'docs/misc/archive/agent-architecture-entry.md',
]
mod1 = ['docs/archive/INDEX.md', 'docs/archive/README.md', 'docs/ledger/README.md',
        'docs/standards/tree-charter.md', 'docs/tasks/integrated-system/task-book.md',
        'tools/gen_archive_index.py', 'tools/check_tree_debt_baseline.txt']
new1 = ['docs/ledger/registers/archive-cleanup-2026-12.md']
set1_bytes = {
    'docs/archive/INDEX.md': 'verify/harvest/set1-docs-archive-INDEX.md',
    'docs/archive/README.md': 'verify/harvest/set1-docs-archive-README.md',
    'docs/ledger/README.md': 'verify/harvest/final-docs-ledger-README.md',
    'docs/standards/tree-charter.md': 'verify/harvest/set1-tree-charter.md',
    'docs/tasks/integrated-system/task-book.md': 'verify/harvest/final-task-book.md',
    'tools/gen_archive_index.py': 'verify/harvest/final-gen_archive_index.py',
    'tools/check_tree_debt_baseline.txt': 'verify/harvest/final-debt-baseline.txt',
    'docs/ledger/registers/archive-cleanup-2026-12.md': 'verify/harvest/final-register.md',
}
set2_files = ['docs/standards/documentation-standard.md', 'docs/README.md', 'docs/INDEX.md',
              'docs/archive/README.md', 'docs/standards/zero-loss-rules.md',
              'docs/standards/tree-charter.md', 'docs/archive/INDEX.md']

for p in ('docs/archive/README.md', 'docs/standards/tree-charter.md', 'docs/archive/INDEX.md'):
    assert open(set1_bytes[p], 'rb').read() != wt(p), p
print('overlap check OK (set1 bytes differ from final bytes)')

def write_set(level, files, dels, bytes_map, message):
    d = os.path.join('sets', level)
    os.makedirs(d, exist_ok=True)
    io.open(os.path.join(d, 'files.txt'), 'w', encoding='utf-8', newline='').write('\n'.join(files) + '\n')
    if dels:
        rows, bl = [], []
        for p in dels:
            rows.append('%s  %s' % (p, sha(blob_at_head(p))))
        io.open(os.path.join(d, 'deletes.txt'), 'w', encoding='utf-8', newline='').write('\n'.join(rows) + '\n')
        for p in files:
            if p in dels:
                continue
            head = blob_at_head(p)
            if head is not None:
                bl.append('%s  %s' % (p, sha(head)))
        io.open(os.path.join(d, 'baselines.txt'), 'w', encoding='utf-8', newline='').write('\n'.join(bl) + '\n')
    tmd5 = []
    for p in files:
        if p in dels:
            continue
        data = bytes_map[p]
        tp = os.path.join(d, 'tree', *p.split('/'))
        os.makedirs(os.path.dirname(tp), exist_ok=True)
        io.open(tp, 'wb').write(data)
        assert (b'\0' in data[:8192]) or (b'\r' not in data), p
        assert not data.startswith(b'\xef\xbb\xbf'), p
        assert data.endswith(b'\n'), p
        tmd5.append('%s  %s' % (md5(data), p))
    io.open(os.path.join(d, 'tree.md5'), 'w', encoding='utf-8', newline='').write('\n'.join(tmd5) + '\n')
    io.open(os.path.join(d, 'message.txt'), 'wb').write(message.encode('utf-8'))
    print(level, 'written: files=%d deletes=%d' % (len(files), len(dels)))

msg1 = """docs: retire six dead archive pieces and start the cleanup ledger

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
path, sha256, size, reason and basis per removal. The ledger README points
at the register and fixes its interface-integration link to the archived
register; the archive README fixes the task-book and handoff links.
docs/archive/INDEX.md is regenerated with tools/gen_archive_index.py,
whose dead annotation keys and frozen-archive wording are cleaned; the
debt baseline is tightened by its own update command; the three task-book
links that aimed at a phantom archive path now aim at the in-use eval;
tree-charter recounts docs/ at 231 files (six removals, the new ledger
register included).

Docs: docs/ledger/registers/archive-cleanup-2026-12.md, docs/archive/INDEX.md \u2014 the cleanup ledger opens with the six removals and the index is regenerated
"""

msg2 = """docs: rewrite the archive clauses for the delete-and-ledger policy

The eight must-rewrite clauses move to the 2026-12-14 wording: archive is
no longer frozen - useless archive files are deleted outright and recorded
in the cleanup ledger, kept files stay, archive body text is not rewritten.
documentation-standard drops the batch-archiving clause, ties historical
wording to ledger registration and ends the mirror-copy rule; the docs
entry rows and index line point at the ledger instead of an append-only
archive; the archive README now states the ledger governs dispositions,
keeps the preserved-directory pointer for location only, and retires its
append-only promise. The completion criteria line (evidence archived and
registered) stays untouched as evidence retention per the ruling.
zero-loss-rules keeps the two-recoverable-copies precondition and adds the
ledger duty for archive cleanup; tree-charter 5.8 notes the host archive
is no longer a requirement. The archive index row for the README is
regenerated in the same stroke.

Docs: docs/standards/documentation-standard.md, docs/archive/README.md \u2014 the archive clauses follow the new delete-and-ledger policy
"""

write_set('archive-cleanup', deletes + mod1 + new1, deletes,
          {p: open(set1_bytes[p], 'rb').read() for p in set1_bytes}, msg1)
write_set('archive-rules', set2_files, [], {p: wt(p) for p in set2_files}, msg2)
