# The test catalog brought in line with the tree, by the counting rule the
# governance ruling fixed (inventory S2, 2026-12-11): tracked_items is the number
# of tracked files under the path; a directory row covers every file beneath it;
# a file row is always 1; every test-related file falls under exactly one row.
#
# The test-related files are the paths of tests-map.tsv, the table of the
# inventory generator (make_map.py --out <dir> --repo <repo> --rev <rev>).
#
# usage: catalog_fix.py <repo> <rev> <tests-map.tsv> <out catalog.tsv>
# It reads the catalog of <rev>, keeps its rows (domain, path, kind) and only
# corrects numbers, merges file rows a new directory row would cover, and adds
# the rows listed in NEW below. Exit status 1 when something is left uncovered
# or covered twice.
import csv
import subprocess
import sys

REPO, REV, MAP, OUT = sys.argv[1:5]
TAB = chr(9)


def git(*args):
    return subprocess.run(['git', '-C', REPO] + list(args), stdout=subprocess.PIPE, check=True).stdout.decode('utf-8')


tracked = [p for p in git('ls-tree', '-r', '--name-only', REV).split(chr(10)) if p]
tset = set(tracked)
related = [r['path'] for r in csv.DictReader(open(MAP, encoding='utf-8', newline=''), delimiter=TAB)]
assert len(related) == len(set(related))

old = [l.split(TAB) for l in git('show', REV + ':tests/catalog.tsv').split(chr(10)) if l.strip()]
assert old[0] == ['domain', 'path', 'tracked_items', 'kind'], old[0]
rows = [[d, p, n, k] for d, p, n, k in old[1:]]

# The rows added on 2026-12-11 (inventory S2, section 5: 9 places; the p6
# files and the two leftovers are registered so that nothing is uncovered).
NEW = [
    # domain, path, kind
    ('engineering', 'tests/Makefile', 'infra'),
    ('engineering', 'tests/README.md', 'infra'),
    ('engineering', 'tests/catalog.tsv', 'infra'),
    ('packaging', 'tests/packaging', 'module'),
    ('desktop', 'user/desktop/web-demo/tests', 'module'),
    ('desktop', 'user/desktop/web-demo/static/screenshot.py', 'legacy'),
    ('services', 'tests/api/test_act_closed.c', 'standalone'),
    ('console', 'tests/console/test_aik_seat_display.c', 'standalone'),
    ('shared', 'user/shared/lang/tests', 'module'),
    ('engineering', 'build/i18n/test_i18n_check_desktop.py', 'standalone'),
    ('engineering', 'build/i18n/test_gen_desktop_lang.py', 'standalone'),
    ('engineering', 'tools/mock_ollama.py', 'standalone'),
    ('engineering', 'tools/tests/console-watch-test.sh', 'standalone'),
    ('ai-runtime', 'user/ai-runtime/executor/test_sandbox_stubs.c', 'legacy'),
]
# The bench scripts of the sandbox, kept as file rows: their folder holds the
# product's sources as well, so a directory row there would count the wrong things.
SANDBOX = 'user/ai-runtime/sandbox/'
for p in tracked:
    if p.startswith(SANDBOX) and p in set(related) and not p.startswith(SANDBOX + 'tests/'):
        NEW.append(('ai-runtime', p, 'standalone'))

folder = {}                           # every folder the tree has (a path that is not a file)
for p in tracked:
    parts = p.split('/')
    for i in range(1, len(parts)):
        folder['/'.join(parts[:i])] = True

for d, p, k in NEW:
    if p not in tset and p not in folder:
        continue                       # not in this revision (an earlier one)
    if any(r[1] == p for r in rows):
        continue
    same = [i for i, r in enumerate(rows) if r[0] == d]
    at = same[-1] + 1 if same else len(rows)
    rows.insert(at, [d, p, '0', k])

# A directory row covers the file rows beneath it: those go.
rows = [r for r in rows
        if not any((o[1] in folder) and r[1] != o[1] and r[1].startswith(o[1] + '/') for o in rows)]

out = []
for d, p, n, k in rows:
    if p not in tset and p not in folder:
        raise SystemExit('row names a path that is not in the tree: ' + p)
    count = sum(1 for t in tracked if t == p or t.startswith(p + '/'))
    out.append([d, p, str(count), k])

# the rule, checked
covered = {}
for t in related:
    hits = [r for r in out if t == r[1] or t.startswith(r[1] + '/')]
    if len(hits) != 1:
        print('RULE: %s is under %d rows' % (t, len(hits)))
        covered[t] = len(hits)
extra = [r[1] for r in out if not any(t == r[1] or t.startswith(r[1] + '/') for t in related)]

with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
    f.write(TAB.join(['domain', 'path', 'tracked_items', 'kind']) + chr(10))
    for r in out:
        f.write(TAB.join(r) + chr(10))

print('rows %d (were %d); test-related files %d; under exactly one row: %d; sum of tracked_items %d'
      % (len(out), len(old) - 1, len(related), len(related) - len(covered), sum(int(r[2]) for r in out)))
bad = len(covered)
if extra:
    print('rows under which no test-related file lies (left as they were): %s' % extra)
for r in out:
    o = [x for x in old[1:] if x[1] == r[1]]
    if o and o[0][2] != r[2]:
        print('  number: %s  %s -> %s' % (r[1], o[0][2], r[2]))
    if not o:
        print('  new:    %s  %s  %s  %s' % tuple(r))
sys.exit(1 if bad else 0)
