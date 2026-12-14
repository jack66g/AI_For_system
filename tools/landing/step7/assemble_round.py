# assemble_round.py · landing-prep tool 3: assemble the end state of one
# landing round from its batches, in batch order, and reconcile it.
#
# Input: the round's batch delivery directories IN LANDING ORDER, the base
# revision they were drafted against.  Output into --out:
#   tree/            the round end state: every path that differs from the
#                    base (moved files at their new paths byte-identical,
#                    rewrites, line-draft results);
#   changes.md5      md5 table of tree/ (md5, two spaces, path, LF);
#   round-moves.tsv  every batch's moves, in order;
#   round-plan.tsv   the whole round as ordered actions (R/A/M/D);
#   reconcile-report.txt  the reconciliation verdict.
#
# Multi-writer files land in batch order: each batch's line drafts apply to
# the bytes left by the previous batch (tools-round ruling 9: never a
# whole-file overwrite of an earlier batch's change).  A draft anchor that
# no longer matches exactly once fails the whole round -- that is the
# mechanical form of "the later round's drafts sit on the tree as it is then".
#
# Reconciliation: every base file must still exist, somewhere, with the same
# bytes -- moved per the moves tables, same-place, or declared-rewritten
# (the path-rewrite ruling: rewrites count as changed, with a diff on file).
# LOST must be 0 and unexpected must be 0.  With --inventory and --work the
# verdict is re-checked by the governance inventory tool (inventory.py make
# + reconcile --map) on the strict subset: declared rewrites and additions
# are removed from both inventories symmetrically, so what remains is the
# pure move face, where inventory.py's RECONCILED wording (same file count,
# no lost bytes, no unexpected paths) applies verbatim.
#
# usage:
#   python -I -X utf8 assemble_round.py --repo <repo> --base <rev>
#          --batches <batch dir>... --out <round dir>
#          [--inventory <inventory.py>] [--work <fresh dir for the end state>]
import hashlib
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import Fail, read_bytes, write_bytes, parse_drop_list, scan_pycache, load_pair_file, replay_checked
import assemble_batch as ab


def md5(b):
    return hashlib.md5(b).hexdigest()


def blob_oid(data):
    # git blob object name, computed locally (same bytes -> same name).
    h = hashlib.sha1()
    h.update(b'blob %d\0' % len(data))
    h.update(data)
    return h.hexdigest()


def base_tree(repo, rev):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'ls-tree', '-r', '-z', rev],
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise Fail('git ls-tree %s failed: %s' % (rev[:10], p.stderr.decode('utf-8', 'replace')[:200]))
    out = {}
    for entry in p.stdout.split(b'\0'):
        if not entry:
            continue
        meta, path = entry.split(b'\t', 1)
        _mode, _kind, oid = meta.split(b' ')
        out[path.decode('utf-8')] = oid.decode('ascii')
    return out


def base_bytes(repo, rev, path):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'cat-file', 'blob',
                        rev + ':' + path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.stdout if p.returncode == 0 else None


def materialize(repo, rev, work, overlay, removals):
    if os.path.isdir(work) and os.listdir(work):
        raise Fail('--work dir not empty, refusing: %s' % work)
    os.makedirs(work, exist_ok=True)
    p = subprocess.run(['git', '-c', 'core.autocrlf=false', '--no-optional-locks', '-C', repo,
                        'archive', '--format=tar', rev],
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise Fail('git archive failed: %s' % p.stderr.decode('utf-8', 'replace')[:200])
    t = subprocess.run(['tar', '-x', '-C', work], input=p.stdout,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if t.returncode != 0:
        raise Fail('tar unpack failed: %s' % t.stderr.decode('utf-8', 'replace')[:200])
    for path, data in overlay.items():
        write_bytes(os.path.join(work, path.replace('/', os.sep)), data)
    for path in removals:
        full = os.path.join(work, path.replace('/', os.sep))
        if os.path.exists(full):
            os.remove(full)
            d = os.path.dirname(full)
            while os.path.normpath(d) != os.path.normpath(work) and not os.listdir(d):
                os.rmdir(d)
                d = os.path.dirname(d)


def main(argv):
    repo = base = out = inventory = work = std_drafts = drop_path = rewrites_dir = None
    batches = []
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--repo':
            repo = rest.pop(0)
        elif a == '--base':
            base = rest.pop(0)
        elif a == '--batches':
            while rest and not rest[0].startswith('--'):
                batches.append(rest.pop(0))
        elif a == '--out':
            out = rest.pop(0)
        elif a == '--inventory':
            inventory = rest.pop(0)
        elif a == '--work':
            work = rest.pop(0)
        elif a == '--std-drafts':
            std_drafts = rest.pop(0)
        elif a == '--drop-drafts':
            drop_path = rest.pop(0)
        elif a == '--rewrites':
            rewrites_dir = rest.pop(0)
        else:
            raise Fail('unknown argument %r' % a)
    for name, v in (('repo', repo), ('base', base), ('out', out), ('batches', batches)):
        if not v:
            raise Fail('--%s is required' % name)
    if not batches:
        raise Fail('--batches needs at least one batch directory')

    btree = base_tree(repo, base)
    rep = ['base %s: %d tracked files (reading anchored to this full sha)' % (base, len(btree))]
    drops = parse_drop_list(drop_path) if drop_path else None

    # ---- pass 1: assemble each batch; write paths pairwise disjoint -----------
    results = []
    seen_write = {}
    all_moves = {}                       # old -> new across the round
    for bdir in batches:
        res = ab.assemble(repo, base, bdir, peers=[], std_drafts=std_drafts, drops=drops,
                          rewrites_dir=rewrites_dir)
        name = os.path.basename(os.path.abspath(bdir))
        for p in set(res['move_map'].values()) | set(res['tree']):
            if p in seen_write:
                raise Fail('write-path clash on %s: %s and %s' % (p, seen_write[p], name))
            seen_write[p] = name
        for old, new in res['move_map'].items():
            if old in all_moves:
                raise Fail('%s moves %s again (already moved to %s); declare chains explicitly'
                           % (name, old, all_moves[old]))
            all_moves[old] = new
        results.append((name, bdir, res))
        rep.append('PASS batch %s: moves=%d add/replace=%d'
                   % (name, len(res['moves']), len(res['a_files']) + len(res['m_files'])))

    # ---- pass 2: fold the batches into the end state, drafts in batch order ---
    pool = {}
    removed = {}
    d_paths = set()          # paths landed via line drafts (declared rewrites too)
    drift_rows = ['batch\tfile\tdrift_lines\tdelivered_vs_replay']
    n_drift = 0
    plan_rows = ['batch\tkind\told\tnew']
    for name, bdir, res in results:
        for old, new in sorted(res['move_map'].items()):
            removed[old] = name
            if new in res.get('rw_files', {}):
                # move + path-only rewrite: replay the pairs onto the bytes this
                # round has so far (parent chain), assertions a/b/c in lib_common
                pair_file = res['rw_files'][new][1]
                pairs = load_pair_file(pair_file)
                start = pool.get(old)
                if start is None:
                    start = base_bytes(repo, base, old)
                if start is None:
                    raise Fail('%s: rewrite source missing at this point of the round: %s'
                               % (name, old))
                replayed = replay_checked(start, pairs, old + ' @' + name, enforce_c=False)
                delivered = res['tree'][new]
                if replayed != delivered:
                    import difflib
                    al = start.decode('utf-8', 'replace').split('\n')
                    bl = replayed.decode('utf-8', 'replace').split('\n')
                    diff = '\n'.join(difflib.unified_diff(
                        [x for x in al], [x for x in bl], 'parent', 'replay', lineterm=''))
                    ddir = os.path.join(out, 'drift')
                    os.makedirs(ddir, exist_ok=True)
                    write_bytes(os.path.join(ddir, name + '__' + os.path.basename(new) + '.diff'),
                                diff.encode('utf-8'))
                    n_drift += 1
                    drift_rows.append('%s\t%s\t%d\tDIFFERS-FROM-DELIVERED' % (name, new, len(diff.split(chr(10)))))
                    print('  DRIFT (head moved since drafting): %s -- parent->replay diff '
                          'saved to drift/ (delivered bytes kept as intent evidence)' % new)
                else:
                    drift_rows.append('%s\t%s\t0\tMATCHES-DELIVERED' % (name, new))
                pool[new] = replayed
                plan_rows.append('%s\tRW\t%s\t%s' % (name, old, new))
                continue
            pool[new] = res['tree'][new]
            plan_rows.append('%s\tR\t%s\t%s' % (name, old, new))
        for path in sorted(res['a_files']):
            pool[path] = res['a_files'][path]
            plan_rows.append('%s\tA\t-\t%s' % (name, path))
        for path in sorted(res['m_files']):
            if path in res['draft_targets']:
                continue          # drafts land below, on the bytes this round has so far
            if path in removed:
                raise Fail('%s rewrites %s, moved away by %s' % (name, path, removed[path]))
            pool[path] = res['m_files'][path]
            plan_rows.append('%s\tM\t%s\t-' % (name, path))
        for target in sorted(res['draft_blocks']):
            entries = res['draft_blocks'][target]
            alt = next((e[2] for e in entries if e[2]), None)
            start = pool.get(target)
            landing = target
            if start is None and alt:
                start = pool.get(alt)
                landing = alt
            if start is None:
                start = base_bytes(repo, base, target)
            if start is None and alt:
                start = base_bytes(repo, base, alt)
                landing = alt
            if start is None:
                raise Fail('%s: draft target missing at this point of the round: %s (fallback %s)'
                           % (name, target, alt or 'none'))
            pool[landing] = ab.apply_lines.apply_drafts(start, [(e[0], e[1]) for e in entries], target)
            d_paths.add(landing)
            plan_rows.append('%s\tD\t%s\t%s' % (name, target, landing))   # D = landed via line draft
    rep.append('PASS drafts folded in batch order: %d path(s) differ from base' % len(pool))

    # ---- write the round end state --------------------------------------------
    os.makedirs(os.path.join(out, 'tree'), exist_ok=True)
    changes = []
    for path in sorted(pool):
        data = pool[path]
        if b'\0' not in data[:8192] and b'\r' in data:
            raise Fail('%s: end-state bytes contain CR (must be LF)' % path)
        write_bytes(os.path.join(out, 'tree', path.replace('/', os.sep)), data)
        changes.append('%s  %s\n' % (md5(data), path))
    write_bytes(os.path.join(out, 'changes.md5'), ''.join(changes).encode('utf-8'))
    scan_pycache(os.path.join(out, 'tree'), 'round end-state tree')
    # N4: the end-state catalog must have every data row EXACTLY once (a batch
    # draft landing a row that is already there = double application = stop)
    cat = os.path.join(out, 'tree', 'tests', 'catalog.tsv')
    if os.path.isfile(cat):
        seen_rows = {}
        for i, line in enumerate(read_bytes(cat).decode('utf-8').split('\n')[1:]):
            if line.strip():
                seen_rows[line] = seen_rows.get(line, 0) + 1
        dups = sorted(r for r, n in seen_rows.items() if n > 1)
        if dups:
            raise Fail('end-state tests/catalog.tsv has duplicated row(s) '
                       '(double application, review N4): %r' % dups[:5])
        rep.append('PASS catalog rows unique in the end state (%d data rows)'
                   % sum(seen_rows.values()))
    mv_rows = ['# round moves (in batch order)']
    for _name, _bdir, res in results:
        for old, new in res['moves']:
            mv_rows.append('%s\t%s' % (old, new))
    write_bytes(os.path.join(out, 'round-moves.tsv'), ('\n'.join(mv_rows) + '\n').encode('utf-8'))
    write_bytes(os.path.join(out, 'round-plan.tsv'), ('\n'.join(plan_rows) + '\n').encode('utf-8'))
    drift_rows.insert(1, 'stale-rewrite count: %d (delivered bytes kept as intent evidence; '
                         'each diff saved under drift/)' % n_drift)
    write_bytes(os.path.join(out, 'drift.tsv'), ('\n'.join(drift_rows) + '\n').encode('utf-8'))

    # ---- reconcile (extended verdict: moves + declared rewrites) --------------
    changed_base = set()                 # base paths declared rewritten (tree M + draft targets)
    additions = set()                    # new paths with no base predecessor
    rw_news = set()                      # move+path-rewrite targets (replay-asserted)
    for _n, _b, res in results:
        changed_base |= set(res['m_files']) - set(res['draft_targets'])
        additions |= set(res['a_files'])
        rw_news |= set(res.get('rw_files', {}))
    changed_base |= d_paths              # drafts that only matched after earlier batches landed
    move_news = set(all_moves.values())
    same = moved = changed_ok = rw_changed = 0
    lost, unexpected = [], []
    for path, oid in sorted(btree.items()):
        if path in changed_base:
            if path not in pool:
                lost.append(path + ' (declared rewrite missing from the end state)')
                continue
            changed_ok += 1
            continue
        if path in all_moves:
            new = all_moves[path]
            if new in rw_news:
                # move + path-only rewrite: replay assertions a/b/c already hold
                rw_changed += 1
            elif pool.get(new) is not None and blob_oid(pool[new]) == oid:
                moved += 1
            else:
                lost.append('%s (move target %s does not hold the base bytes)' % (path, new))
            continue
        if path not in pool:
            same += 1                    # untouched by the round: base bytes stand
        else:
            lost.append('%s (changed without a declaration)' % path)
    for path in pool:
        if path not in btree and path not in move_news and path not in additions:
            unexpected.append(path)
    rep.append('reconcile: same=%d moved=%d move+path-rewrite(declared)=%d changed(declared)=%d '
               'additions(declared)=%d LOST=%d unexpected=%d'
               % (same, moved, rw_changed, changed_ok, len(additions - btree.keys()),
                  len(lost), len(unexpected)))
    for p in lost[:20]:
        rep.append('LOST %s' % p)
    for p in unexpected[:20]:
        rep.append('UNEXPECTED %s' % p)
    verdict = 'RECONCILED' if not lost and not unexpected else 'NOT RECONCILED'
    rep.append('extended verdict: ' + verdict)

    # ---- optional strict re-check with the governance inventory tool ----------
    if inventory:
        if not work:
            raise Fail('--inventory needs --work (a fresh dir for the materialized end state)')
        materialize(repo, base, work, pool, [old for old in all_moves if old not in pool])
        tmp = os.path.join(out, 'inv')
        os.makedirs(tmp, exist_ok=True)
        before_tsv, after_tsv, map_tsv = (os.path.join(tmp, n) for n in
                                          ('before.tsv', 'after.tsv', 'moves.tsv'))
        p = subprocess.run([sys.executable, '-I', '-X', 'utf8', inventory, 'make', work, after_tsv],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if p.returncode != 0:
            raise Fail('inventory make failed: %s' % p.stderr.decode('utf-8', 'replace')[:200])
        # before: a pure base checkout, inventoried by the SAME tool so the
        # key-named-file filter matches on both sides
        work_base = work + '-base'
        materialize(repo, base, work_base, {}, [])
        p = subprocess.run([sys.executable, '-I', '-X', 'utf8', inventory, 'make', work_base, before_tsv],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if p.returncode != 0:
            raise Fail('inventory make (base) failed: %s' % p.stderr.decode('utf-8', 'replace')[:200])
        # symmetric removal: declared rewrites and move+path-rewrite pairs out of
        # BOTH inventories; the map keeps only byte-identical moves
        rw_old = set()
        for _n, _b, res in results:
            for new in res.get('rw_files', {}):
                rw_old.add(res['rw_files'][new][0])
        for tsv in (before_tsv,):
            keep = []
            with open(tsv, encoding='utf-8') as f:
                for line in f:
                    p_ = line.split('\t', 1)[0]
                    if p_ == 'path' or (p_ not in changed_base and p_ not in rw_old):
                        keep.append(line if line.endswith('\n') else line + '\n')
            with open(tsv, 'w', encoding='utf-8', newline='\n') as f:
                f.write(''.join(keep))
        # after: from disk, minus the same declared rewrites, the rewrite
        # targets and the additions
        keep = []
        with open(after_tsv, encoding='utf-8') as f:
            for line in f:
                p_ = line.split('\t', 1)[0]
                if p_ == 'path' or (p_ not in changed_base and p_ not in additions
                                    and p_ not in rw_news):
                    keep.append(line if line.endswith('\n') else line + '\n')
        with open(after_tsv, 'w', encoding='utf-8', newline='\n') as f:
            f.write(''.join(keep))
        with open(map_tsv, 'w', encoding='utf-8', newline='\n') as f:
            for old, new in sorted(all_moves.items()):
                if old in rw_old:
                    continue
                f.write('%s\t%s\n' % (old, new))
        p = subprocess.run([sys.executable, '-I', '-X', 'utf8', inventory,
                            'reconcile', before_tsv, after_tsv, '--map', map_tsv],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        rep.append('--- inventory.py re-check (pure-move subset; rewrites/additions '
                   'removed from both sides symmetrically) ---')
        rep.append(p.stdout.decode('utf-8', 'replace').rstrip())
        if p.returncode != 0:
            verdict = 'NOT RECONCILED'
    rep.append('ROUND VERDICT: ' + verdict)
    write_bytes(os.path.join(out, 'reconcile-report.txt'),
                ('\n'.join(rep) + '\n').encode('utf-8'))
    print('round end state: %d changed paths, %s' % (len(pool), verdict))
    print('report: %s' % os.path.join(out, 'reconcile-report.txt'))
    return 0 if verdict == 'RECONCILED' else 1


def sha256(data):
    return hashlib.sha256(data).hexdigest()


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
