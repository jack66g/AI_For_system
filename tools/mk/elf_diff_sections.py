# Where two files of the same length differ, by section of the second one
# (an ELF), from the section table readelf prints; then each run of
# differing bytes with the bytes around it.
# usage: elf_diff_sections.py <a> <b>
import collections
import subprocess
import sys

a, b = sys.argv[1:3]
A = open(a, 'rb').read()
B = open(b, 'rb').read()
assert len(A) == len(B), (len(A), len(B))
offs = [i for i in range(len(A)) if A[i] != B[i]]
out = subprocess.run(['readelf', '-S', '-W', b], stdout=subprocess.PIPE).stdout.decode()
secs = []
for line in out.splitlines():
    line = line.strip()
    if not line.startswith('['):
        continue
    _head, _sep, rest = line.partition(']')
    parts = rest.split()
    if len(parts) < 5:
        continue
    try:
        off, size = int(parts[3], 16), int(parts[4], 16)
    except ValueError:
        continue
    secs.append((off, size, parts[0]))


def sec(o):
    for off, size, name in secs:
        if size and off <= o < off + size:
            return name
    return '(outside any section)'


print('%d differing bytes' % len(offs))
for name, n in sorted(collections.Counter(sec(o) for o in offs).items()):
    print('%5d bytes in %s' % (n, name))
groups = []
for o in offs:
    if groups and o == groups[-1][1] + 1:
        groups[-1][1] = o
    else:
        groups.append([o, o])
for s, e in groups:
    lo, hi = max(0, s - 12), min(len(A), e + 13)
    print('%#x-%#x %s' % (s, e, sec(s)))
    print('   a: %r' % A[lo:hi])
    print('   b: %r' % B[lo:hi])
