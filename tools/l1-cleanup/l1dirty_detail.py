#!/usr/bin/env python3
# l1dirty_detail.py <candidates.tsv> <out.tsv>
# candidates.tsv rows: tree<TAB>path<TAB>status<TAB>sha   (tree = wt-<name>)
# For every candidate file collect: size, mtime, first head lines.
# For every distinct path: does any commit contain that path (any version).
# For binary paths: ELF magic of HEAD version and of the worktree copy,
#                   plus the matching build rule line from the dir's Makefile.
# Read-only: only git read commands and file reads.
import os
import subprocess
import sys
import time

BIN_PATHS = {
    'user/ai-runtime/occ/occ',
    'user/console/greeter/aik-greeter',
    'user/services/aikctl/aikctl',
    'user/services/aipd/aipd',
    'user/services/event-stream/aistreamd',
}


def run(args):
    return subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def head_lines(fp, limit=3, width=90):
    try:
        with open(fp, 'rb') as f:
            data = f.read(600)
        text = data.decode('utf-8', 'replace').replace('\t', ' ')
        lines = [l.strip()[:width] for l in text.splitlines() if l.strip()]
        return ' | '.join(lines[:limit])
    except OSError as e:
        return 'READ-ERROR ' + str(e)


def main():
    home = os.path.expanduser('~')
    cands, outp = sys.argv[1], sys.argv[2]
    rows = [l.rstrip('\n').split('\t') for l in open(cands, encoding='utf-8')
            if l.strip()]

    def wt_dir(tree):
        return os.path.join(home, 'aik-gui', 'wt', 'wt-' + tree)

    first_tree = {}
    for r in rows:
        first_tree.setdefault(r[1], r[0])

    extra = {}
    for p in sorted(first_tree):
        t = first_tree[p]
        wd = wt_dir(t)
        fp = os.path.join(wd, p)
        e = {}
        r = run(['git', '-C', wd, 'log', '--all', '--format=%h', '-1', '--', p])
        e['path_commit'] = r.stdout.decode().strip() or 'NONE'
        if p in BIN_PATHS:
            g = run(['git', '-C', wd, 'cat-file', 'blob', 'HEAD:' + p])
            e['head_magic'] = g.stdout[:4].hex()
            try:
                with open(fp, 'rb') as f:
                    e['wt_magic'] = f.read(4).hex()
            except OSError:
                e['wt_magic'] = ''
            rule = ''
            mf = os.path.join(os.path.dirname(fp), 'Makefile')
            if os.path.exists(mf):
                name = os.path.basename(p)
                try:
                    txt = open(mf, encoding='utf-8', errors='replace').read()
                    for ln in txt.splitlines():
                        tgt = ln.split(':', 1)[0]
                        if name in tgt.split() or tgt == name:
                            rule = ln.strip()
                            break
                except OSError:
                    pass
            e['rule'] = rule
        extra[p] = e

    with open(outp, 'w', encoding='utf-8', newline='\n') as f:
        for tree, path, status, sha in rows:
            fp = os.path.join(wt_dir(tree), path)
            st = os.stat(fp)
            size = st.st_size
            mtime = time.strftime('%Y-%m-%d %H:%M', time.localtime(st.st_mtime))
            e = extra[path]
            f.write('\t'.join([
                tree, path, status, sha, str(size), mtime,
                e['path_commit'],
                e.get('head_magic', ''), e.get('wt_magic', ''),
                e.get('rule', '').replace('\t', ' '),
                head_lines(fp),
            ]) + '\n')
    sys.stderr.write('detail rows: %d, distinct paths: %d\n' %
                     (len(rows), len(extra)))


main()
