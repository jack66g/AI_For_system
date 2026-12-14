# A delivery against its digest list and against the build machine.
#   1. every file under <delivery>/tree/ is listed in changes.md5 and equals its digest
#   2. the list names no path that is missing
#   3. text files are LF, have no BOM and end with a newline
#   4. the same paths in the work tree on the build machine equal the delivered bytes
# usage (from work/gui-refresh): python -I -X utf8 accept/mk/verify_delivery.py <delivery dir> <work tree tag>
#        example: accept/sec2 sec2   -> work tree ~/aik-gui/wt/wt-sec2 on the build machine
# Exit status 1 when anything differs. Reads only; the build machine is reached
# through accept/bin/l1 with one command. The wrapper is a bash script, so Git Bash
# is named in full (a bare "bash" on Windows may resolve to another subsystem's).
import hashlib
import io
import os
import subprocess
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='backslashreplace')   # output may hold any byte of the tree
here = os.path.dirname(os.path.abspath(__file__))
gui = os.path.abspath(os.path.join(here, '..', '..'))
delivery = os.path.abspath(os.path.join(gui, sys.argv[1]))
tag = sys.argv[2]
tree = os.path.join(delivery, 'tree')
ok = True


def say(good, text):
    global ok
    ok = ok and good
    print(('  ok   ' if good else '  BAD  ') + text)


listed = {}
for line in io.open(os.path.join(delivery, 'changes.md5'), encoding='utf-8').read().split('\n'):
    if line.strip():
        digest, path = line.split(None, 1)
        listed[path.strip().lstrip('*')] = digest.lower()

delivered = {}
for root, _dirs, files in os.walk(tree):
    for name in files:
        full = os.path.join(root, name)
        rel = os.path.relpath(full, tree).replace(os.sep, '/')
        delivered[rel] = open(full, 'rb').read()

print('== %s: listed %d, delivered %d, work tree wt-%s' % (sys.argv[1], len(listed), len(delivered), tag))
say(set(listed) == set(delivered), 'the list and the tree name the same paths%s' % (
    '' if set(listed) == set(delivered) else ' (%s)' % sorted(set(listed) ^ set(delivered))))
for rel in sorted(delivered):
    data = delivered[rel]
    good = rel in listed and hashlib.md5(data).hexdigest() == listed[rel]
    say(good, 'digest of %s' % rel)
    if b'\0' not in data[:8192]:
        problems = []
        if b'\r' in data:
            problems.append('CR')
        if data.startswith(b'\xef\xbb\xbf'):
            problems.append('BOM')
        if data and not data.endswith(b'\n'):
            problems.append('no final newline')
        say(not problems, 'text form of %s%s' % (rel, '' if not problems else ': ' + ', '.join(problems)))

paths = ' '.join("'%s'" % p for p in sorted(listed))
command = ("cd ~/aik-gui/wt/wt-%s && git rev-parse --short HEAD && for p in %s; do "
           "if [ -f \"$p\" ]; then md5sum \"$p\"; else echo \"MISSING  $p\"; fi; done" % (tag, paths))
shell = os.environ.get('AIK_BASH') or next(
    (s for s in ('C:/Program Files/Git/bin/bash.exe', 'C:/Program Files/Git/usr/bin/bash.exe')
     if os.path.exists(s)), 'bash')
proc = subprocess.run([shell, os.path.join(gui, 'accept', 'bin', 'l1'), command],
                      stdout=subprocess.PIPE, stderr=subprocess.PIPE)
out = proc.stdout.decode('utf-8', 'replace').split('\n')
print('  build machine work tree at %s' % out[0].strip())
remote = {}
for line in out[1:]:
    if line.strip():
        digest, path = line.split(None, 1)
        remote[path.strip()] = digest
for rel in sorted(listed):
    good = remote.get(rel, '').lower() == listed[rel]
    say(good, 'build machine copy of %s%s' % (rel, '' if good else ' (%s)' % remote.get(rel, 'absent')))
say(proc.returncode == 0, 'the command on the build machine ended well (rc=%d)' % proc.returncode)
print('RESULT: %s' % ('all the same' if ok else 'DIFFERENT'))
sys.exit(0 if ok else 1)
