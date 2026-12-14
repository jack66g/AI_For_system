# Acceptance lead: where the daily ledgers hold strings that look like login
# passwords.  Prints file:line, how many, how long, and the sentence around
# each with the string itself replaced by a marker.  Never prints the string.
# usage: python -I -X utf8 accept/mk/ledger_secret_scan.py <root> <mode> [file:line ...]
#   mode auto : every line of the given root's docs/ledger/daily/2026, lines that
#               hold a password-like token next to a login word
#   mode list : only the file:line pairs given
import glob
import io
import os
import re
import sys

root, mode = sys.argv[1], sys.argv[2]
WORDS = re.compile(r'root|admin|tty2|登录|PAM|口令|密码|passwd|password|gate|aiuser', re.I)
# a token of 6-11 characters with a letter and a digit, optionally symbols, not a
# word of the language, not a hex id, not a date, not a path piece
TOKEN = re.compile(r'(?<![A-Za-z0-9_./-])([A-Za-z][A-Za-z0-9!@#$%^&*_.-]{5,10})(?![A-Za-z0-9_./-])')
NO = re.compile(r'^(alpha|rc|v\d|utf|iso|ext|tmp|usr|bin|dev|etc|var|lib|sha|md5|true|false|null|none| gate|root|admin)$', re.I)


def shape(t):
    return '%d位%s%s%s' % (len(t), '字母' if re.search(r'[A-Za-z]', t) else '', '数字' if re.search(r'[0-9]', t) else '', '符号' if re.search(r'[^A-Za-z0-9]', t) else '')


def looks(t):
    if not re.search(r'[A-Za-z]', t) or not re.search(r'[0-9]', t):
        return False
    if re.fullmatch(r'[0-9a-fA-F]+', t) or re.fullmatch(r'[A-Za-z]+', t) or re.fullmatch(r'[A-Za-z]{1,3}[0-9]+', t):
        return False           # hex ids, plain words, model numbers like v5 / rc1 / sata0
    if re.search(r'\d{6,}', t) or re.fullmatch(r'[a-z]+\d', t):
        return False           # dates and sizes
    return True


found = 0
if mode == 'auto':
    files = sorted(glob.glob(os.path.join(root, 'docs', 'ledger', 'daily', '2026', '*.md')))
    want = None
else:
    want = {}
    for a in sys.argv[3:]:
        f, n = a.rsplit(':', 1)
        want.setdefault(f, []).append(int(n))
    files = sorted(want)
for path in files:
    rel = os.path.relpath(path, root).replace(os.sep, '/')
    try:
        lines = io.open(path, encoding='utf-8').read().split('\n')
    except OSError:
        continue
    for no, line in enumerate(lines, 1):
        if want is not None and no not in want.get(path, []):
            continue
        hits = []
        for m in TOKEN.finditer(line):
            t = m.group(1)
            if NO.match(t) or not looks(t):
                continue
            near = line[max(0, m.start() - 40):m.end() + 40]
            if not WORDS.search(near):
                continue
            hits.append(m)
        if not hits:
            continue
        shown, last = [], 0
        for k, m in enumerate(hits, 1):
            shown.append(line[last:m.start()])
            shown.append('⟨串%d:%s⟩' % (k, shape(m.group(1))))
            last = m.end()
        shown.append(line[last:])
        found += len(hits)
        print('%s:%d  %d 个' % (rel, no, len(hits)))
        print('    ' + ''.join(shown)[:360])
print('password-like strings found: %d' % found)
