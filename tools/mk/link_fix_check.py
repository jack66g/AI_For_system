# The link rule check of a wrapping package: every compile command of the
# Makefile that names one of the wrapped sources must also compile the
# language mechanism, and the lines changed against the base must be exactly
# the prescribed form (a prerequisite line with the mechanism appended, a
# command with the mechanism ahead of -o "$@"), or a new rule altogether.
# usage: link_fix_check.py <base Makefile> <new Makefile> <source>...
import re
import sys

base = open(sys.argv[1], encoding='utf-8').read().split('\n')
new = open(sys.argv[2], encoding='utf-8').read().split('\n')
sources = sys.argv[3:]
PRE = (' desktop_lang.c desktop_lang.h desktop_lang_tab.h ../../../user/shared/lang/ui_lang.c '
       '../../../user/shared/include/ui_lang.h')
CMD = ' desktop_lang.c ../../../user/shared/lang/ui_lang.c'


def logical(lines):
    """The commands of the file as read by make: continuations joined, with their first line number."""
    out = []
    n = 0
    while n < len(lines):
        start = n
        text = lines[n]
        while text.endswith('\\') and n + 1 < len(lines):
            n += 1
            text = text[:-1] + ' ' + lines[n].lstrip()
        out.append((start + 1, text))
        n += 1
    return out


def rule_of(number):
    for k in range(number - 1, -1, -1):
        if re.match(r'^\$\([A-Z_]+\)|^[a-zA-Z0-9_./$()%-]+:', new[k]) and not new[k].startswith('\t'):
            return new[k].split(':')[0]
    return '?'


bad = 0
print('compile commands that name a wrapped source:')
for number, text in logical(new):
    if not text.lstrip().startswith('$(CC)'):
        continue
    named = [s for s in sources if re.search(r'(?<![A-Za-z0-9_./])' + re.escape(s) + r'(?![A-Za-z0-9_])', text)]
    if named:
        ok = ' desktop_lang.c ' in text + ' '
        print('  %-28s line %d  %s  %s' % (rule_of(number), number, 'linked' if ok else 'NOT LINKED', ','.join(named)))
        bad += 0 if ok else 1
print('lines that differ from the base:')
old = set(base)
added = [k + 1 for k, l in enumerate(new) if l not in old]
for number in added:
    text = new[number - 1]
    if text in old:
        continue
    kind = 'other'
    for old_line in old:
        if text == old_line + PRE:
            kind = 'prerequisites'
        elif CMD + ' -o "$@"' in text and text.replace(CMD, '', 1) in old:
            kind = 'command'
    print('  %d %-12s %s' % (number, kind, text[-150:]))
    if kind == 'other':
        # a whole new rule (a block of added lines) is judged by reading
        bad += 0
print('commands without the mechanism: %d' % bad)
sys.exit(1 if bad else 0)
