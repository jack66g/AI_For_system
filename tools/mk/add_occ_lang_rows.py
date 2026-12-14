"""Append rows to the text terminal's language table (occ_lang_tab.h).

The table is a generated file whose generators are not in the repository
(work/refactor/.o20a3/); the practice since then is the incremental one its
own header names: the committed table stays as it is and new rows go at the
end (the lookup is a linear scan, so the order does not matter). This does
that one step with checks, instead of a hand edit:

  - a row is taken only when its Chinese is, byte for byte, the argument of
    an L_("...") call in one of the source files given (the key in the table
    must equal that argument or the lookup misses and English falls back);
  - a Chinese already in the table is refused (two rows with one key would
    make the lookup depend on their order);
  - neither side may hold a new line or a tab (the table is one C string
    literal per side on one line; the newline test L1/L2 of the console
    suite reads the whole table);
  - the file is written back with the line endings it had, and only LF is
    accepted.

usage: add_occ_lang_rows.py <occ_lang_tab.h> <wording.tsv> <source file>...
The wording table has a header row; the columns are found by name: the
Chinese column is the one whose header is 中文, the English one 英文.
"""
import io
import re
import sys

TAB, TSV = sys.argv[1], sys.argv[2]
SOURCES = sys.argv[3:]
assert SOURCES, 'no source file given'

ROW = re.compile(r'^\t\{ "((?:[^"\\]|\\.)*)", "((?:[^"\\]|\\.)*)" \},$')
CALL = re.compile(r'L_\("((?:[^"\\]|\\.)*)"\)')


def c_unescape(raw):
    out, i = [], 0
    while i < len(raw):
        c = raw[i]
        if c == '\\' and i + 1 < len(raw):
            n = raw[i + 1]
            out.append('\n' if n == 'n' else '\t' if n == 't' else '\r' if n == 'r' else n)
            i += 2
            continue
        out.append(c)
        i += 1
    return ''.join(out)


def cesc(s):
    return (s.replace('\\', '\\\\').replace('"', '\\"')
            .replace('\n', '\\n').replace('\t', '\\t').replace('\r', '\\r'))


def read(path):
    data = io.open(path, encoding='utf-8', newline='').read()
    assert '\r' not in data, path + ' has CR bytes'
    return data


tab = read(TAB)
lines = tab.split('\n')
rows = [(c_unescape(m.group(1)), c_unescape(m.group(2)))
        for l in lines for m in [ROW.match(l)] if m]
keys = {zh for zh, _ in rows}
last = max(i for i, l in enumerate(lines) if ROW.match(l))
tail = [l for l in lines[last + 1:] if l.strip()]
assert '};' in tail[:-1] and tail[-1].startswith('#endif'), 'unexpected end of table'

calls = set()
for path in SOURCES:
    calls.update(c_unescape(m) for m in CALL.findall(read(path)))

table = [l.rstrip('\n').split('\t') for l in io.open(TSV, encoding='utf-8') if l.strip()]
head = table[0]
cz, ce = head.index('中文'), head.index('英文')
added, skipped = [], []
for r in table[1:]:
    zh, en = r[cz], r[ce]
    assert zh and en, 'an empty cell in ' + repr(r[:2])
    if zh in keys:
        skipped.append((zh, 'already in the table'))
        continue
    assert zh in calls, 'not an L_() argument of the sources given: ' + zh[:40]
    assert '\n' not in zh and '\t' not in zh and '\n' not in en and '\t' not in en, zh[:40]
    lines.insert(last + 1 + len(added), '\t{ "%s", "%s" },' % (cesc(zh), cesc(en)))
    keys.add(zh)
    added.append(zh)

io.open(TAB, 'w', encoding='utf-8', newline='').write('\n'.join(lines))
back = [(c_unescape(m.group(1)), c_unescape(m.group(2)))
        for l in read(TAB).split('\n') for m in [ROW.match(l)] if m]
for zh in added:
    assert sum(1 for k, _ in back if k == zh) == 1, zh[:40]
print('%s: %d rows before, %d appended, %d skipped' % (TAB, len(rows), len(added), len(skipped)))
for zh, why in skipped:
    print('  skipped (%s): %s' % (why, zh[:50]))
for zh in added:
    print('  appended: %s' % zh[:70])
