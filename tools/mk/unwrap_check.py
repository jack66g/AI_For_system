# The inverse check of a wrapping package: every L_("...") of the delivered
# file is unwrapped (the literal put back in its place) and what remains
# different from the frozen base is printed as the delivered lines, so that
# each one can be read as it is in the file.
# usage: unwrap_check.py <base file> <delivered file>
import difflib
import hashlib
import re
import sys

LITERAL = r'"(?:[^"\\]|\\.)*"'
WRAPPED = re.compile(r'L_\((' + LITERAL + r')\)')
CJK = re.compile(r'[\u3400-\u9fff\u3000-\u303f\uff00-\uffef]')
out = sys.stdout.buffer

base = open(sys.argv[1], 'rb').read()
new = open(sys.argv[2], 'rb').read()
assert b'\r' not in base and b'\r' not in new, 'a CR byte'
text = new.decode('utf-8')
keys = WRAPPED.findall(text)
non_cjk = [k for k in keys if not CJK.search(k)]
orig = text.split('\n')
unwrapped = [WRAPPED.sub(lambda m: m.group(1), line) for line in orig]
left = [n + 1 for n, line in enumerate(unwrapped) if re.search(r'\bL_\(', line)]


def say(s):
    out.write((s + '\n').encode('utf-8'))


say('== %s base %s new %s | L_(literal) %d (distinct %d) | keys without CJK %d | L_( of something else at lines %s'
    % (sys.argv[2], hashlib.md5(base).hexdigest()[:8], hashlib.md5(new).hexdigest()[:8],
       len(keys), len(set(keys)), len(non_cjk), left))
for k in non_cjk:
    say('   KEY WITHOUT CJK ' + k)
old = base.decode('utf-8').split('\n')
changed = 0
for tag, a0, a1, b0, b1 in difflib.SequenceMatcher(None, old, unwrapped, autojunk=False).get_opcodes():
    if tag == 'equal':
        continue
    changed += (a1 - a0) + (b1 - b0)
    say('   @@ -%d,%d +%d,%d' % (a0 + 1, a1 - a0, b0 + 1, b1 - b0))
    for n in range(a0, a1):
        say('     - ' + old[n][:210])
    for n in range(b0, b1):
        say('     + ' + orig[n][:210])
say('   lines that differ after unwrapping: %d' % changed)
