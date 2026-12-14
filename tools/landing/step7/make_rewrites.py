# make_rewrites.py · derive machine-readable rewrite pairs for the
# "move + path-only rewrite" files (ruling N1, 2026-12-14).
#
# For every moved file whose delivered bytes differ from the base bytes at
# the old path, the row-level diff (base old bytes -> delivered bytes) is
# decomposed into ordered replacement pairs:
#   >>> OLD
#   ... old lines ...
#   <<< NEW
#   ... new lines ...
# stored as rewrites/<batch>/<name>.pair, with rewrites-B<NN>.tsv rows
#   old_path, new_path, delivered_md5, base_head, pair_file
# Proof (N1.2): replaying the pairs onto the base old bytes reproduces the
# delivered bytes exactly (checked here, exit 1 otherwise).
#
# usage:
#   python -B -I -X utf8 make_rewrites.py --repo <repo> --batches <batch dir>...
#          --out <rewrites dir> --heads <sha=tag>... [--only <batch>...]
import difflib
import glob
import hashlib
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import Fail, read_bytes, write_bytes, scan_pycache

CANDIDATE_HEADS = {
    '8cedd9af79ad263a68b75aae7241580d111d6440': '8cedd9a',
    '8c1b559179251e5dac4dec0e427ed55c69c90718': '8c1b5591',
    'c860f59dc7032d7e78936a83bdbaad26c09a2cdb': 'c860f59',
    'dbc4dd0e790a26fddc1d333ecb8de9ddb3e32fd6': 'dbc4dd0',
    '0a5d727164fcef5440e677cf58ba47d0328372f2': '0a5d7271',
    'b17a266f6802354db100a268c8e212baee016ead': 'b17a266',
}


def git_bytes(repo, rev, path):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'cat-file', 'blob',
                        rev + ':' + path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.stdout if p.returncode == 0 else None


def replay(data, pairs):
    # Sequential replay: pair i is located after pair i-1's insertion point.
    pos = 0
    for i, (old_lines, new_lines) in enumerate(pairs):
        old_text = ('\n'.join(old_lines) + '\n').encode('utf-8')
        new_text = ('\n'.join(new_lines) + '\n').encode('utf-8')
        at = data.find(old_text, pos)
        if at < 0 or data.count(old_text) != 1:
            raise Fail('replacement pair %d matches %d times during replay'
                       % (i, data.count(old_text)))
        data = data[:at] + new_text + data[at + len(old_text):]
        pos = at + len(new_text)
    return data


def derive_pairs(base_bytes, delivered):
    a = base_bytes.decode('utf-8').split('\n')
    b = delivered.decode('utf-8').split('\n')
    if a and a[-1] == '':
        a = a[:-1]
    if b and b[-1] == '':
        b = b[:-1]
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    pairs = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'replace':
            pairs.append((a[i1:i2], b[j1:j2]))
        elif tag in ('delete', 'insert'):
            raise Fail('pure %s block in a path-only rewrite diff (unexpected)' % tag)
    if not pairs:
        raise Fail('no differing lines found')
    return pairs


def replay_exact(base_bytes, pairs, delivered):
    out = replay(base_bytes, pairs)
    if out != delivered:
        # try unordered: each pair independently must match; report the first miss
        for old_lines, _n in pairs:
            if base_bytes.count(('\n'.join(old_lines) + '\n').encode('utf-8')) != 1:
                raise Fail('pair not found exactly once in base: %r' % old_lines[:1])
        raise Fail('replay does not reproduce the delivered bytes')
    if b'\r' in base_bytes and b'\r' not in delivered:
        pass  # crlf handled by exact equality already
    return True


def main(argv):
    repo = out_dir = None
    batches = []
    only = []
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--repo':
            repo = rest.pop(0)
        elif a == '--batches':
            while rest and not rest[0].startswith('--'):
                batches.append(rest.pop(0))
        elif a == '--out':
            out_dir = rest.pop(0)
        elif a == '--only':
            while rest and not rest[0].startswith('--'):
                only.append(rest.pop(0))
        elif a == '--heads':
            pass  # candidate heads are built in; kept for CLI symmetry
        else:
            raise Fail('unknown argument %r' % a)
    if not repo or not batches or not out_dir:
        raise Fail('--repo/--batches/--out are required')
    os.makedirs(out_dir, exist_ok=True)
    total = 0
    for bdir in batches:
        bname = os.path.basename(os.path.abspath(bdir))
        if only and bname not in only:
            continue
        mv = sorted(glob.glob(os.path.join(bdir, 'moves', 'moves-*.tsv')))
        if not mv:
            print('%s: no moves table, skipped' % bname)
            continue
        rows = ['old_path\tnew_path\tdelivered_md5\tbase_head\tpair_file']
        n_here = 0
        for line in read_bytes(mv[0]).decode('utf-8').split('\n'):
            if not line.strip() or line.startswith('#'):
                continue
            old, new = line.rstrip('\n').split('\t')
            delivered = read_bytes(os.path.join(bdir, 'tree', new.replace('/', os.sep)))
            base_head = base_bytes = None
            for rev, tag in CANDIDATE_HEADS.items():
                data = git_bytes(repo, rev, old)
                if data is None:
                    continue
                if data == delivered:
                    base_head, base_bytes = None, None     # byte-identical mover
                    break
                # first head whose old bytes differ = the draft's base head
                # (full sha in the tsv; the replayer needs an exact anchor)
                base_head, base_bytes = rev, data
                break
            if base_head is None:
                continue          # byte-identical mover, not a rewrite
            pairs = derive_pairs(base_bytes, delivered)
            replay_exact(base_bytes, pairs, delivered)
            pname = os.path.splitext(os.path.basename(new))[0] + '.pair'
            pdir = os.path.join(out_dir, bname)
            os.makedirs(pdir, exist_ok=True)
            body = []
            for old_lines, new_lines in pairs:
                body.append('>>> OLD')
                body += old_lines
                body.append('<<< NEW')
                body += new_lines
            write_bytes(os.path.join(pdir, pname),
                        ('\n'.join(body) + '\n').encode('utf-8'))
            rows.append('%s\t%s\t%s\t%s\t%s' % (old, new,
                                                hashlib.md5(delivered).hexdigest(),
                                                base_head, bname + '/' + pname))
            n_here += 1
            total += 1
            print('  %s %s (pairs %d, base %s)' % (old, new, len(pairs), base_head))
        write_bytes(os.path.join(out_dir, 'rewrites-%s.tsv' % bname.split('-')[-1]),
                    ('\n'.join(rows) + '\n').encode('utf-8'))
        print('%s: %d rewrite row(s)' % (bname, n_here))
    print('total rewrite files: %d' % total)
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
