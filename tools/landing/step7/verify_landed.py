# verify_landed.py · landing-prep tool 4: check a batch AFTER it landed.
#
# Given the repository, the landing commit (or any later rev), the base the
# batch was drafted against, and the batch delivery directory, verify:
#   - every moved file sits at its new path with the base bytes and is gone
#     from its old path;
#   - every delivered tree/ file (add or replace) is in the rev with exactly
#     the delivered bytes;
#   - every line draft is applied: a rewrite draft's replacement text is
#     there exactly once and its anchor text is gone; a deletion draft's
#     anchor is gone; an ownership draft's anchor is still there exactly
#     once; zero-hit drafts are skipped;
#   - optionally (--catalog-check --make-map <path>) run the in-tree
#     tools/make_map.py catalog check at the rev.
# usage:
#   python -I -X utf8 verify_landed.py --repo <repo> --rev <commit>
#          --base <base rev> --batch <batch dir> [--batch <batch dir>...]
#          [--make-map <make_map.py>] [--catalog-check]
import glob
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import (Fail, read_bytes, parse_drop_list, scan_pycache,
                        rewrite_index, load_pair_file, replay_checked)
import apply_lines


def norm(p):
    return p.replace('\\', '/')


def git(repo, *a, **kw):
    p = subprocess.run(['git', '--no-optional-locks', '-C', os.path.abspath(repo)] + list(a),
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise Fail('git %s failed: %s' % (' '.join(a[:3]), p.stderr.decode('utf-8', 'replace')[:200]))
    return p.stdout


def rev_bytes(repo, rev, path):
    probe = subprocess.run(['git', '--no-optional-locks', '-C', os.path.abspath(repo),
                            'cat-file', '-e', '%s:%s' % (rev, path)],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if probe.returncode != 0:
        return None
    p = subprocess.run(['git', '--no-optional-locks', '-C', os.path.abspath(repo),
                        'cat-file', 'blob', '%s:%s' % (rev, path)],
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.stdout if p.returncode == 0 else None


def rev_text(repo, rev, path):
    data = rev_bytes(repo, rev, path)
    return data.decode('utf-8', 'replace') if data is not None else None


def glob_one(folder, pattern, label, required=True):
    hits = [h for h in sorted(glob.glob(os.path.join(folder, pattern))) if os.path.isfile(h)]
    if len(hits) > 1:
        raise Fail('%s: more than one %s' % (label, pattern))
    if required and not hits:
        raise Fail('%s: missing %s' % (label, pattern))
    return hits[0] if hits else None


def verify(repo, rev, base, batch, rep, verify_std_root=None, drops=None, rewrites_dir=None,
           merged_final=False):
    name = os.path.basename(os.path.abspath(batch))
    for sub in ('tree', 'lines'):
        p = os.path.join(batch, sub)
        if os.path.isdir(p):
            scan_pycache(p, 'batch %s/%s' % (name, sub))
    moves_path = glob_one(os.path.join(batch, 'moves'), 'moves-*.tsv', 'batch')
    moves = []
    for line in read_bytes(moves_path).decode('utf-8').split('\n'):
        if line.strip() and not line.startswith('#'):
            old, new = line.split('\t')
            moves.append((norm(old.strip()), norm(new.strip())))
    move_news = set(dict(moves).values())
    ridx = rewrite_index(rewrites_dir, os.path.basename(os.path.abspath(batch))) if rewrites_dir else {}
    n_moved = n_rw = 0
    for old, new in moves:
        at_new = rev_bytes(repo, rev, new)
        if at_new is None:
            raise Fail('%s: moved file missing at %s: %s' % (name, rev[:10], new))
        if rev_bytes(repo, rev, old) is not None:
            raise Fail('%s: old path still present after landing: %s' % (name, old))
        if old in ridx:
            # move + path-only rewrite (ruling N2).  Per-batch verify: replay the
            # pairs onto THIS batch's parent bytes (rev^) and require the landed
            # bytes.  In the merged final check the parent is a later head, so
            # only the landed presence and the removed old spellings are checked
            # (the per-batch replay assertion already ran with --rev <that commit>).
            new_c, _md5c, _base_head, pair_file = ridx[old]
            if new_c != new:
                raise Fail('%s: rewrite row new path mismatch: %s' % (name, new))
            if merged_final:
                removed = load_pair_file(pair_file)
                landed = at_new.decode('utf-8', 'replace')
                import re as _re2b
                lit2 = _re2b.compile(r'[\"\']([\w./\\-]+)[\"\']')
                keep2 = set()
                for _ol, new_lines in removed:
                    for nl in new_lines:
                        keep2.update(m.group(1) for m in lit2.finditer(nl))
                for old_lines, _nl in removed:
                    for ol in old_lines:
                        for m in lit2.finditer(ol):
                            token = m.group(1)
                            if token in keep2:
                                continue
                            if ('"%s"' % token).encode('utf-8') in at_new or (
                                    "'%s'" % token).encode('utf-8') in at_new:
                                raise Fail('%s: removed old literal %r still present in '
                                           'the landed %s (merged final)' % (name, token, new))
                n_rw += 1
                continue
            rev_parent = git(repo, 'rev-parse', rev + '^').decode().strip()
            parent_bytes = rev_bytes(repo, rev_parent, old)
            if parent_bytes is None:
                raise Fail('%s: move source missing at the parent of %s: %s'
                           % (name, rev[:10], old))
            replayed = replay_checked(parent_bytes, load_pair_file(pair_file),
                                      old + ' @' + rev[:10], enforce_c=True)
            if replayed != at_new:
                raise Fail('%s: landed bytes of %s do not equal the parent replay '
                           '(N2)' % (name, new))
            n_rw += 1
        else:
            at_base = rev_bytes(repo, base, old)
            if at_base is None:
                raise Fail('%s: move source missing at base: %s' % (name, old))
            if at_new != at_base:
                raise Fail('%s: moved file bytes differ from base: %s' % (name, new))
        n_moved += 1
    rep.append('PASS %s: %d moved file(s) at the new paths (of which %d move+path-rewrite '
               'verified by parent replay), old paths gone' % (name, n_moved, n_rw))

    tree = {}
    root = os.path.join(batch, 'tree')
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d != '.git')
        for fname in sorted(files):
            full = os.path.join(folder, fname)
            tree[norm(os.path.relpath(full, root))] = read_bytes(full)
    n_tree = 0
    for path in sorted(tree):
        if path in move_news:
            continue
        landed = rev_bytes(repo, rev, path)
        if landed != tree[path]:
            raise Fail('%s: delivered bytes not in the rev (or missing): %s' % (name, path))
        n_tree += 1
    rep.append('PASS %s: %d delivered tree file(s) byte-exact in the rev' % (name, n_tree))

    lines_dir = os.path.join(batch, 'lines')
    if verify_std_root:
        cand = os.path.join(verify_std_root, os.path.basename(os.path.abspath(batch)), 'lines')
        if os.path.isdir(cand):
            lines_dir = cand
    n_draft = 0
    if os.path.isdir(lines_dir):
        strangers = []
        for dpath in sorted(glob.glob(os.path.join(lines_dir, '*'))):
            if not dpath.endswith(('.txt', '.lines')):
                strangers.append(os.path.basename(dpath))
                continue
            if drops and (os.path.basename(os.path.abspath(batch)), os.path.basename(dpath)) in drops:
                rep.append('NOTE dropped draft, not verified as an anchor: %s'
                           % os.path.basename(dpath))
                continue
            declared, blocks, meta = apply_lines.parse_draft(dpath)
            if meta['zero_hit'] and not blocks:
                rep.append('NOTE %s: zero-hit draft, nothing to verify' % os.path.basename(dpath))
                continue
            if meta['defer']:
                rep.append('NOTE deferred draft (round-end docs commit), not verified here: %s'
                           % os.path.basename(dpath))
                continue
            if declared is None:
                if blocks:
                    raise Fail('%s: anchor blocks but no "file:" header' % dpath)
                rep.append('NOTE %s: zero-hit note draft (no file header), skipped'
                           % os.path.basename(dpath))
                continue
            if not blocks:
                rep.append('NOTE %s: zero-hit draft, nothing to verify' % os.path.basename(dpath))
                continue
            # a move-resolved draft (parenthetical fallback, gov07-12) is verified
            # against whichever spelling exists at the rev
            targets = [declared] + ([meta['fallback']] if meta['fallback'] else [])
            body = None
            used = None
            for t in targets:
                body = rev_text(repo, rev, t)
                if body is not None:
                    used = t
                    break
            if body is None:
                raise Fail('%s: draft target missing in the rev (tried %s)'
                           % (name, ', '.join(targets)))
            rep.append('NOTE %s: draft target verified at %s'
                       % (os.path.basename(dpath), used))
            for anchor_lines, repl_lines in blocks:
                anchor = '\n'.join(anchor_lines) + '\n'
                if repl_lines is None:
                    # ownership draft: the line must still be there, exactly once
                    n = body.count(anchor)
                    if n != 1:
                        raise Fail('%s: ownership anchor count %d (need 1) in %s (%s)'
                                   % (os.path.basename(dpath), n, declared, name))
                    continue
                if body.count(anchor) != 0:
                    repl_probe = ('\n'.join(repl_lines) + '\n') if repl_lines else ''
                    if repl_lines and anchor in repl_probe:
                        # insertion-type rewrite (anchor kept, lines placed after it)
                        if body.count(repl_probe) != 1:
                            raise Fail('%s: insertion block count %d (need 1) in %s (%s)'
                                       % (os.path.basename(dpath), body.count(repl_probe), declared, name))
                        n_draft += 1
                        continue
                    raise Fail('%s: anchor still present after landing in %s (%s)'
                               % (os.path.basename(dpath), declared, name))
                if repl_lines == []:
                    pass                        # deletion: anchor gone is the proof
                else:
                    repl = '\n'.join(repl_lines) + '\n'
                    if body.count(repl) != 1:
                        raise Fail('%s: replacement text count %d (need 1) in %s (%s)'
                                   % (os.path.basename(dpath), body.count(repl), declared, name))
                n_draft += 1
        if strangers:
            raise Fail('%s: lines/ holds files with unrecognized extensions '
                       '(must be .txt/.lines): %s' % (name, strangers))
        rep.append('PASS %s: %d draft anchor(s) verified as applied in the rev' % (name, n_draft))
    return {'moves': n_moved, 'tree': n_tree, 'drafts': n_draft}


def main(argv):
    repo = rev_ = base = make_map = std_drafts = drop_path = rewrites_dir = merged_final = None
    batches = []
    catalog_check = False
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--repo':
            repo = rest.pop(0)
        elif a == '--rev':
            rev_ = rest.pop(0)
        elif a == '--base':
            base = rest.pop(0)
        elif a == '--batch':
            batches.append(rest.pop(0))
        elif a == '--make-map':
            make_map = rest.pop(0)
        elif a == '--std-drafts':
            std_drafts = rest.pop(0)
        elif a == '--rewrites':
            rewrites_dir = rest.pop(0)
        elif a == '--merged-final':
            merged_final = True
        elif a == '--drop-drafts':
            drop_path = rest.pop(0)
        elif a == '--out':
            rest.pop(0)               # report path, written after the report is built
        elif a == '--catalog-check':
            catalog_check = True
        else:
            raise Fail('unknown argument %r' % a)
    for name, v in (('repo', repo), ('rev', rev_), ('base', base), ('batch', batches)):
        if not v:
            raise Fail('--%s is required' % name)
    rev_ = git(repo, 'rev-parse', rev_).decode().strip()
    base = git(repo, 'rev-parse', base).decode().strip()
    drops = parse_drop_list(drop_path) if drop_path else None
    rep = ['rev %s, base %s (both anchored by full sha)' % (rev_, base)]
    totals = {'moves': 0, 'tree': 0, 'drafts': 0}
    for b in batches:
        t = verify(repo, rev_, base, b, rep, std_drafts, drops, rewrites_dir, merged_final)
        for k in totals:
            totals[k] += t[k]
    if catalog_check:
        if not make_map:
            raise Fail('--catalog-check needs --make-map <path to tools/make_map.py>')
        p = subprocess.run([sys.executable, '-B', '-I', '-X', 'utf8', make_map,
                            '--repo', os.path.abspath(repo), '--rev', rev_, '--catalog-check'],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        out = p.stdout.decode('utf-8', 'replace').rstrip()
        rep.append('--- make_map --catalog-check (exit %d) ---' % p.returncode)
        rep.append(out[-1500:])
        if p.returncode != 0:
            raise Fail('catalog check failed at %s' % rev_[:10])
    write = None
    rep.append('VERDICT: LANDED-OK (%d moved, %d delivered files, %d draft anchors; catalog check %s)'
               % (totals['moves'], totals['tree'], totals['drafts'],
                  'run' if catalog_check else 'not requested'))
    text = '\n'.join(rep) + '\n'
    sys.stdout.write(text)
    out_arg = None
    if '--out' in argv:
        out_arg = argv[argv.index('--out') + 1]
    if out_arg:
        from lib_common import write_bytes
        write_bytes(out_arg, text.encode('utf-8'))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
