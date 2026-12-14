# 2026-12-13, the acceptance lead's own delta of the document check over the
# workspace before and after a landing: turns a docs_lint output into a set of
# "file | problem" rows (broken links and anchors only), and compares two sets.
#   python -I -X utf8 lint_delta.py set  <docs_lint output> <set file>
#   python -I -X utf8 lint_delta.py diff <set before> <set after> [max rows]
import re, sys
DETAIL = re.compile(r'^\s+(BROKEN|ANCHOR\w*|CR)\s+(.*)$')
FILE = re.compile('^(\S.*?)\s{2,}(broken=\d+ anchors=\d+ cr=\d+ paths-missing=\d+)\s*$')


def load(p):
    rows, cur = set(), None
    for line in open(p, encoding='utf-8', errors='replace').read().split('\n'):
        m = FILE.match(line)
        if m:
            cur = m.group(1).strip()
            continue
        d = DETAIL.match(line)
        if d and cur:
            rows.add(cur + ' | ' + d.group(1) + ' ' + d.group(2).strip())
    return rows


if sys.argv[1] == 'set':
    rows = load(sys.argv[2])
    with open(sys.argv[3], 'w', encoding='utf-8', newline='\n') as f:
        for r in sorted(rows):
            f.write(r + '\n')
    print('rows', len(rows))
else:
    a, b = load(sys.argv[2]), load(sys.argv[3])
    n = int(sys.argv[4]) if len(sys.argv) > 4 else 40
    new, fixed = sorted(b - a), sorted(a - b)
    print('before %d, after %d, new %d, fixed %d' % (len(a), len(b), len(new), len(fixed)))
    for r in new[:n]:
        print('  NEW   ', r)
    for r in fixed[:n]:
        print('  FIXED ', r)
