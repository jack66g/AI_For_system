# Acceptance lead: mask the login passwords that stand in plain text in the
# ledgers of the workspace (the user asked for it on 2026-12-12).
#
# The passwords are never printed, never written to a report and never
# compared by eye: they are taken from the lines a document review named,
# and every place they occur is found by exact match.
# Everything is done on bytes: a file keeps its line endings and every other
# byte; only the password itself is replaced by the marker.
#   scan : list where the passwords occur (file:line and shape only)
#   mask : replace each occurrence in the ledgers of the workspace root
#          (docs/ledger) with the marker; a copy of each file as it was goes
#          to work/gui-refresh/accept/secrets-0012/bak-pw/ first
#   restore : put every copy in that place back
# Never touched: the published source copy (work/wt-gui-refresh) and the
# copies of committed source files under work/gui-refresh/accept.
# usage (from the workspace root):
#   python -I -X utf8 work/gui-refresh/accept/mk/ledger_secret_mask.py scan|mask|restore
import os
import re
import shutil
import sys

LEDGER = os.path.join('docs', 'ledger')
NEVER = (os.path.join('work', 'wt-gui-refresh') + os.sep,
         os.path.join('work', 'gui-refresh', 'accept') + os.sep)
BAK = os.path.join('work', 'gui-refresh', 'accept', 'secrets-0012', 'bak-pw')
# where the reviews said a password stands: (file, line)
NAMED = [('2026-11-12.md', 209), ('2026-11-16.md', 396), ('2026-11-17.md', 491),
         ('2026-11-17.md', 636), ('2026-11-21.md', 246), ('2026-11-21.md', 254)]
TOKEN = re.compile(rb'(?<![A-Za-z0-9_./-])([A-Za-z0-9]{8}|[A-Za-z0-9]{11})(?![A-Za-z0-9_./-])')
MARK = '⟨口令已打码⟩'.encode('utf-8')


def read(path):
    with open(path, 'rb') as h:
        return h.read()


def rows(data):
    return data.split(b'\n')


def original(path):
    # the state before the first masking: the copy when there is one, the file itself otherwise
    bak = os.path.join(BAK, path.replace(os.sep, '__'))
    return bak if os.path.exists(bak) else path


def files():
    out = []
    for base in ('docs', os.path.join('work', 'governance'), os.path.join('work', 'gui-refresh', 'design'),
                 os.path.join('work', 'gui-refresh', 'accept'), os.path.join('work', 'wt-gui-refresh')):
        for r, _d, fs in os.walk(base):
            for f in fs:
                if f.endswith(('.md', '.tsv', '.txt', '.json', '.py', '.sh', '.c', '.h')):
                    out.append(os.path.join(r, f))
    return sorted(out)


if sys.argv[1:] == ['restore']:
    back = 0
    for name in sorted(os.listdir(BAK)):
        target = name.replace('__', os.sep)
        with open(target, 'wb') as h:
            h.write(read(os.path.join(BAK, name)))
        back += 1
    print('files put back from the copies: %d' % back)
    raise SystemExit(0)

# 1. the passwords, from the named lines as they were before any masking: in
#    each named line exactly one token of 8 or 11 letters and digits that has
#    both (a line that does not hold exactly one is reported, and nothing is
#    written when the count of distinct passwords is not the expected one)
EXPECT = 2
secrets = {}
for name, no in NAMED:
    path = os.path.join(LEDGER, 'daily', '2026', name)
    if not os.path.exists(path):
        print('MISSING %s:%d' % (name, no))
        continue
    line = rows(read(original(path)))[no - 1]
    found = [m.group(1) for m in TOKEN.finditer(line)
             if re.search(rb'[A-Za-z]', m.group(1)) and re.search(rb'[0-9]', m.group(1))]
    if len(found) != 1:
        print('NAMED LINE DOES NOT HOLD EXACTLY ONE CANDIDATE: %s:%d has %d' % (name, no, len(found)))
        continue
    secrets.setdefault(found[0], []).append('%s:%d' % (name, no))

print('%d distinct passwords taken from the %d named lines' % (len(secrets), len(NAMED)))
for i, (t, where) in enumerate(sorted(secrets.items()), 1):
    print('  #%d  %d letters and digits  from %s' % (i, len(t), ', '.join(where)))

# 2. every place they occur
places = {}
for path in files():
    data = read(path)
    for t in secrets:
        if t in data:
            places.setdefault(path, []).append((len(t), [n for n, l in enumerate(rows(data), 1) if t in l]))
print('--- where they occur (shape and lines only):')
total = 0
for path in sorted(places):
    kind = 'NOT TOUCHED' if path.startswith(NEVER) else 'ledger of the workspace'
    data = read(path)
    for size, line_nos in places[path]:
        t = [x for x in secrets if len(x) == size][0]
        count = sum(rows(data)[r - 1].count(t) for r in line_nos)
        total += 0 if path.startswith(NEVER) else count
        print('  [%s] %s  %d  lines %s' % (kind, path.replace(os.sep, '/'), size, ','.join(str(r) for r in line_nos[:12])))
print('occurrences in the ledgers of the workspace: %d' % total)

if sys.argv[1:] == ['mask']:
    if len(secrets) != EXPECT:
        print('REFUSED: expected %d distinct passwords, have %d - nothing is written' % (EXPECT, len(secrets)))
        raise SystemExit(2)
    changed = places_count = 0
    for path in sorted(places):
        if path.startswith(NEVER) or not path.startswith(LEDGER):
            continue
        data = read(path)
        new = data
        for t in secrets:
            new = new.replace(t, MARK)
        if new == data:
            continue
        os.makedirs(BAK, exist_ok=True)
        bak = os.path.join(BAK, path.replace(os.sep, '__'))
        if not os.path.exists(bak):  # the copy stays the state before the first masking
            shutil.copyfile(path, bak)
        with open(path, 'wb') as h:
            h.write(new)
        assert new.count(bytes([13])) == data.count(bytes([13])) and new.count(bytes([10])) == data.count(bytes([10]))
        changed += 1
        places_count += sum(data.count(t) for t in secrets)
        print('  masked %d place(s) in %s (%d -> %d bytes, line endings the same)' % (
            sum(data.count(t) for t in secrets), path.replace(os.sep, '/'), len(data), len(new)))
    print('files changed: %d, places masked: %d' % (changed, places_count))
