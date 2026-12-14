# 2026-12-13: shape count over files, numbers only. Used on the masked copies of
# the gate logs pulled back from the build machine.
#   python -I -X utf8 shape_count.py <dir> <glob>
import glob, os, re, sys
BS = chr(92)
pats = {
    'ipv4': re.compile(rb'(?<![\d.])(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})(?![\d.])'),
    'home-path': re.compile(rb'/home/[A-Za-z0-9_.-]+'),
    'user-host': re.compile(rb'[A-Za-z0-9_.-]+@[A-Za-z0-9_.-]+\.[a-z]{2,}'),
    'win-user-dir': re.compile(rb'(?i)[A-Z]:' + re.escape(BS.encode()) + rb'Users' + re.escape(BS.encode()) + rb'[^' + re.escape(BS.encode()) + rb'\s]+'),
    'slash-users': re.compile(rb'/Users/[A-Za-z0-9_.-]+/'),
}
for f in sorted(glob.glob(os.path.join(sys.argv[1], sys.argv[2]))):
    b = open(f, 'rb').read()
    out = []
    for k, p in pats.items():
        hits = p.findall(b)
        if k == 'ipv4':
            nonloop = [h for h in hits if h not in (b'127.0.0.1', b'0.0.0.0')]
            out.append('%s total %d, not loopback/unspecified %d, distinct %d' % (k, len(hits), len(nonloop), len(set(nonloop))))
        else:
            out.append('%s %d, distinct %d' % (k, len(hits), len(set(hits))))
    print(os.path.basename(f), '|', ' | '.join(out))
