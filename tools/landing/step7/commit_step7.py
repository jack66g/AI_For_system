# commit_step7.py · landing-prep tool 5: one relocation batch as ONE commit.
#
# The step-7 batch commit mixes renames (byte-identical moves), additions
# and replacements (whole-file rewrites), and line-draft rewrites of
# multi-writer files.  Neither existing tool covers that mix
# (accept/mk/commit_batch.py: adds+replaces only; accept/tools2-prep/
# commit_moves.py: renames+deletes only, and its groups.tsv shape is the
# docs-round one) -- so this is the thin adaptation: the safety properties
# are copied from both, the input is the batch delivery directory itself.
#
# Safety properties (copied from commit_batch.py / commit_moves.py):
#   - everything is staged in a PRIVATE index; the shared index is only
#     aligned for these paths after the commits, nothing else is touched;
#   - every staged blob is read back and compared; moves reuse the base
#     blob OID unchanged;
#   - line drafts are applied to the bytes AS THEY ARE in the parent commit
#     (tools-round ruling 9: later drafts sit on the tree as it is then),
#     each anchor exactly once, all-or-nothing;
#   - the commit's difference from its parent must be exactly the batch's
#     actions; every rename must be detected by git (similarity threshold);
#   - commit mode moves the branch and aligns the shared tree conservatively:
#     a working file is written only when missing, an old path is removed
#     only when it still holds the base bytes, anything else is left alone;
#   - preview mode: plans and stats only, no ref, no working file.
#
# usage:
#   python -I -X utf8 commit_step7.py <repo> <batch dir> preview|commit
#          [--base <sha>] [--branch <ref>]   (base defaults to HEAD)
import glob
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import (Fail, read_bytes, write_bytes, parse_drop_list, scan_pycache,
                        rewrite_index, load_pair_file, replay_checked)
import apply_lines

BRANCH_DEFAULT = 'refs/heads/gui-refresh-2026-12'


def norm(p):
    return p.replace('\\', '/')


def glob_one(folder, pattern, label, required=True):
    hits = sorted(glob.glob(os.path.join(folder, pattern)))
    hits = [h for h in hits if os.path.isfile(h)]
    if len(hits) > 1:
        raise Fail('%s: more than one %s' % (label, pattern))
    if required and not hits:
        raise Fail('%s: missing %s' % (label, pattern))
    return hits[0] if hits else None


def name_status(raw):
    out = []
    for line in raw.split('\n'):
        if not line.strip():
            continue
        meta, paths = line.split('\t', 1)
        out.append((meta.split()[-1], paths))
    return out


def main(argv):
    args = argv[:]
    base = branch = std_drafts = drop_path = rewrites_dir = drift_dir = assembled_at = None
    mode = None
    pos = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == '--base':
            i += 1
            base = args[i]
        elif a == '--branch':
            i += 1
            branch = args[i]
        elif a == '--std-drafts':
            i += 1
            std_drafts = args[i]
        elif a == '--drop-drafts':
            i += 1
            drop_path = args[i]
        elif a == '--rewrites':
            i += 1
            rewrites_dir = args[i]
        elif a == '--drift-dir':
            i += 1
            drift_dir = args[i]
        elif a == '--assembled-at':
            i += 1
            assembled_at = args[i]
        elif a in ('preview', 'commit'):
            mode = a
        else:
            pos.append(a)
        i += 1
    if len(pos) != 2 or mode is None:
        raise Fail('usage: commit_step7.py <repo> <batch dir> preview|commit [--base <sha>] [--branch <ref>]')
    repo, batch = pos
    batch = os.path.abspath(batch)
    branch = branch or BRANCH_DEFAULT

    def git(*a, **kw):
        p = subprocess.run(['git', '--no-optional-locks'] + list(a), cwd=os.path.abspath(repo),
                           input=kw.get('stdin'), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           env=kw.get('env'))
        if p.returncode != 0:
            raise Fail('git %s failed:\n%s' % (' '.join(a[:3]), p.stderr.decode('utf-8', 'replace')[:400]))
        return p.stdout

    base = (base or git('rev-parse', 'HEAD').decode().strip())
    base = git('rev-parse', base).decode().strip()
    if assembled_at:
        seen = git('rev-parse', assembled_at).decode().strip()
        if seen != base:
            raise Fail('--assembled-at %s does not match the landing parent %s: the batch '
                       'was assembled against a different head; re-run assemble_batch on '
                       'the current head before committing (invariant: commit parent == '
                       'assembled-at head)' % (seen[:10], base[:10]))

    moves_path = glob_one(os.path.join(batch, 'moves'), 'moves-*.tsv', 'batch')
    moves = []
    for line in read_bytes(moves_path).decode('utf-8').split('\n'):
        if line.strip() and not line.startswith('#'):
            old, new = line.split('\t')
            moves.append((norm(old.strip()), norm(new.strip())))
    move_map = dict(moves)
    move_news = set(move_map.values())

    tree = {}
    root = os.path.join(batch, 'tree')
    scan_pycache(root, 'batch tree/')
    lines_probe = os.path.join(batch, 'lines')
    if os.path.isdir(lines_probe):
        scan_pycache(lines_probe, 'batch lines/')
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d != '.git')
        for name in sorted(files):
            full = os.path.join(folder, name)
            tree[norm(os.path.relpath(full, root))] = read_bytes(full)

    drops = parse_drop_list(drop_path) if drop_path else None
    drafts = []
    lines_dir = os.path.join(batch, 'lines')
    if std_drafts:
        cand = os.path.join(std_drafts, os.path.basename(batch), 'lines')
        if os.path.isdir(cand):
            lines_dir = cand
    if os.path.isdir(lines_dir):
        strangers = []
        for dpath in sorted(glob.glob(os.path.join(lines_dir, '*'))):
            if not dpath.endswith(('.txt', '.lines')):
                strangers.append(os.path.basename(dpath))
                continue
            if drops and (os.path.basename(batch), os.path.basename(dpath)) in drops:
                print('  DROPPED draft (lead merge, ruling section five): %s'
                      % os.path.basename(dpath))
                continue
            declared, blocks, meta = apply_lines.parse_draft(dpath)
            if meta['zero_hit'] and not blocks:
                print('  no-op draft (zero-hit statement): %s' % os.path.basename(dpath))
                continue
            if meta['defer']:
                print('  DEFERRED draft (lands: round-end docs commit, ruling H / G6-⑤): %s'
                      % os.path.basename(dpath))
                continue
            if declared is None and blocks:
                raise Fail('%s: anchor blocks but no "file:" header' % dpath)
            drafts.append((dpath, declared, blocks, meta['fallback'], meta.get('basis_sha256')))
        if strangers:
            raise Fail('lines/ holds files with unrecognized extensions (must be .txt/.lines): %s'
                       % strangers)
    drafts_by_target = {}
    for dpath, declared, blocks, alt, _basis in drafts:
        if declared is None:
            print('  no-op note draft (no file header): %s' % os.path.basename(dpath))
            continue
        if not blocks:
            print('  no-op draft (zero-hit statement): %s' % os.path.basename(dpath))
            continue
        drafts_by_target.setdefault(declared, []).append((dpath, blocks, alt, _basis))

    msg_path = glob_one(batch, 'message-*.txt', 'batch')
    msg = read_bytes(msg_path)
    if b'\r' in msg or not msg.endswith(b'\n') or b'\n\n' not in msg:
        raise Fail('%s: message must be LF, newline-terminated, with a body separator' % msg_path)

    index = os.path.join(tempfile.mkdtemp(prefix='commit-step7-'), 'private-index')
    env = dict(os.environ, GIT_INDEX_FILE=index)
    git('read-tree', base, env=env)

    parent = base
    plan = []            # (kind, old, new, oid_or_None)
    ridx = rewrite_index(rewrites_dir, os.path.basename(batch)) if rewrites_dir else {}
    n_rw = 0
    for old, new in moves:
        at = git('ls-tree', parent, '--', old).decode().strip()
        if not at:
            raise Fail('move source %s not in the parent tree' % old)
        mode_bit, _typ, oid = at.split('\t')[0].split(' ')
        if git('ls-tree', parent, '--', new).decode().strip():
            raise Fail('move target %s already exists in the parent tree' % new)
        if old in ridx:
            # move + path-only rewrite: landing-day replay (ruling N2) -- take
            # the parent bytes of the old path, apply the recorded replacement
            # pairs; the delivered bytes are intent evidence only.
            new_c, md5c, base_head, pair_file = ridx[old]
            if new_c != new:
                raise Fail('rewrite row new path %s does not match the move target %s'
                           % (new_c, new))
            parent_data = git('cat-file', '-p', '%s:%s' % (parent, old), env=env)
            pairs = load_pair_file(pair_file)
            replayed = replay_checked(parent_data, pairs, old + ' @' + parent[:10])
            if replayed != tree.get(new):
                drift_dir_made = os.path.join(os.path.dirname(os.path.abspath(batch)),
                                              'drift') if drift_dir is None else drift_dir
                os.makedirs(drift_dir_made, exist_ok=True)
                import difflib
                al = parent_data.decode('utf-8', 'replace').split('\n')
                bl = replayed.decode('utf-8', 'replace').split('\n')
                diff = '\n'.join(difflib.unified_diff(al, bl, 'parent', 'replay', lineterm=''))
                write_bytes(os.path.join(drift_dir_made,
                                          os.path.basename(batch) + '__' + os.path.basename(new) + '.diff'),
                            diff.encode('utf-8'))
                print('  DRIFT (head moved since drafting): %s -- parent->replay diff saved '
                      '(%s); delivered bytes kept as intent evidence' % (new, drift_dir_made))
            blob = git('hash-object', '-w', '--no-filters', '--stdin', stdin=replayed, env=env).decode().strip()
            if git('cat-file', '-p', blob) != replayed:
                raise Fail('blob read back differs: %s' % new)
            n_rw += 1
            plan.append(('RW', old, new, blob, mode_bit))
            continue
        plan.append(('R', old, new, oid, mode_bit))
    for path in sorted(tree):
        data = tree[path]
        if path in move_news:
            continue                                   # already planned as R
        blob = git('hash-object', '-w', '--no-filters', '--stdin', stdin=data, env=env).decode().strip()
        if git('cat-file', '-p', blob) != data:
            raise Fail('blob read back differs: %s' % path)
        at = git('ls-tree', parent, '--', path).decode().strip()
        if at:
            mode_bit = at.split('\t')[0].split(' ')[0]
            plan.append(('M', None, path, blob, mode_bit))
        else:
            mode_bit = '100644'
            plan.append(('A', None, path, blob, mode_bit))
    for target in sorted(drafts_by_target):
        if target in tree:
            raise Fail('draft targets a whole-file rewrite: %s' % target)
        real = [(t[0], t[1]) for t in drafts_by_target[target] if t[1]]
        if not real:
            print('  no-op draft target (zero-hit statements only): %s' % target)
            continue
        # draft target spelling: the declared path while it exists in the parent;
        # after an earlier batch moved it, the parenthetical fallback (gov07-12)
        alt = next((t[2] for t in drafts_by_target[target] if t[2]), None)
        if git('ls-tree', parent, '--', target).decode().strip():
            at = git('cat-file', '-p', '%s:%s' % (parent, target), env=env)
            landing = target
        elif alt and git('ls-tree', parent, '--', alt).decode().strip():
            at = git('cat-file', '-p', '%s:%s' % (parent, alt), env=env)
            landing = alt
            print('  draft target resolved through the earlier move: %s -> %s' % (target, alt))
        else:
            raise Fail('draft target %s not in the parent tree (fallback %s)'
                       % (target, alt or 'none'))
        applied = apply_lines.apply_drafts(at, real, target)
        if applied == at:
            print('  draft target unchanged after applying (ownership only): %s' % target)
            continue
        blob = git('hash-object', '-w', '--no-filters', '--stdin', stdin=applied, env=env).decode().strip()
        if git('cat-file', '-p', blob) != applied:
            raise Fail('blob read back differs: %s' % target)
        mode_bit = git('ls-tree', parent, '--', landing).decode().strip().split('\t')[0].split(' ')[0]
        plan.append(('M', None, landing, blob, mode_bit))

    for kind, old, new, oid, mode_bit in plan:
        if kind in ('R', 'RW'):
            git('update-index', '--force-remove', old, env=env)
            git('update-index', '--add', '--cacheinfo', '%s,%s,%s' % (mode_bit, oid, new), env=env)
        else:
            git('update-index', '--add', '--cacheinfo', '%s,%s,%s' % (mode_bit, oid, new), env=env)
    tree_oid = git('write-tree', env=env).decode().strip()

    expect = set()
    for kind, old, new, _oid, _mb in plan:
        if kind in ('R', 'RW'):
            expect.add('D\t%s' % old)
            expect.add('A\t%s' % new)
        elif kind == 'A':
            expect.add('A\t%s' % new)
        else:
            expect.add('M\t%s' % new)
    changed = set('%s\t%s' % st_p for st_p in name_status(
        git('diff-tree', '-r', '--name-status', '--no-renames', parent, tree_oid).decode()))
    if changed != expect:
        raise Fail('diff is not exactly the batch\n  extra: %s\n  missing: %s'
                   % (sorted(changed - expect), sorted(expect - changed)))
    scores = {}
    for st, paths in name_status(git('diff-tree', '-r', '-M', parent, tree_oid).decode()):
        if st.startswith('R'):
            op, np_ = paths.split('\t')
            scores[(op, np_)] = st
    undetected = [(o, n) for k, o, n, _o, _m in plan if k in ('R', 'RW') and (o, n) not in scores]
    for (o, n), st in scores.items():
        print('  rename detected %s: %s -> %s' % (st, o, n))
    if undetected and mode == 'commit':
        raise Fail('git did not detect %d rename(s); stop and report' % len(undetected))

    m_all = [p for p in plan if p[0] == 'M']
    m_draft = [p for p in m_all if p[2] in drafts_by_target]
    print('== batch %s: %d renames, %d adds, %d replaces (of which %d via line drafts), tree %s'
          % (os.path.basename(batch), len(moves), sum(1 for p in plan if p[0] == 'A'),
             len(m_all), len(m_draft), tree_oid[:10]))
    print(git('diff-tree', '-r', '--stat', parent, tree_oid).decode('utf-8', 'replace').rstrip())

    if mode == 'commit':
        commit = git('commit-tree', tree_oid, '-p', parent, stdin=msg).decode().strip()
        for kind, old, new, oid, _mb in plan:
            at = git('ls-tree', commit, '--', new).decode().strip() if new else ''
            if kind in ('R', 'RW', 'A', 'M'):
                if not at or at.split('\t')[0].split(' ')[2] != oid:
                    raise Fail('committed blob differs: %s' % new)
            if kind in ('R', 'RW') and git('ls-tree', commit, '--', old).decode().strip():
                raise Fail('old path still in the commit: %s' % old)
        probe = subprocess.run(['git', '--no-optional-locks', 'rev-parse', '--verify', '-q', branch],
                               cwd=os.path.abspath(repo), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if probe.returncode == 0:
            git('update-ref', branch, commit, base)
        else:
            git('update-ref', branch, commit)
        print('   commit %s (every entry read back and compared)' % commit)
        print('branch %s now at %s (was %s)' % (branch, commit[:10], base[:10]))
        affected = sorted(set(expect_str.split('\t')[1] for expect_str in expect))
        git('reset', '-q', commit, '--', *affected)
        for path in affected:
            wpath = os.path.join(os.path.abspath(repo), path.replace('/', os.sep))
            in_commit = git('ls-tree', commit, '--', path).decode().strip()
            # parent spelling of this path (the state this batch landed on)
            at_parent = git('cat-file', '-p', '%s:%s' % (parent, path)) if git(
                'ls-tree', parent, '--', path).decode().strip() else None
            if in_commit:
                data = git('cat-file', '-p', '%s:%s' % (commit, path))
                if not os.path.exists(wpath):
                    os.makedirs(os.path.dirname(wpath), exist_ok=True)
                    write_bytes(wpath, data)
                    print('  working file written: %s' % path)
                elif open(wpath, 'rb').read() == data:
                    pass
                elif at_parent is not None and open(wpath, 'rb').read() == at_parent:
                    # the working file never got this batch: it held the parent
                    # state of this very landing chain -> align to the commit
                    # (commit_batch.py stale-alignment precedent)
                    write_bytes(wpath, data)
                    print('  working file aligned to the commit (it held the parent state): %s' % path)
                else:
                    print('  CONFLICT, working file left alone: %s (holds other content)' % path)
            else:
                if os.path.exists(wpath) and at_parent is not None and open(wpath, 'rb').read() == at_parent:
                    os.remove(wpath)
                    print('  working file removed (held the parent state): %s' % path)
                elif os.path.exists(wpath):
                    print('  CONFLICT, working file left alone: %s (holds other content)' % path)
        print(git('status', '--short', '--', *affected).decode('utf-8', 'replace').rstrip()
              or 'these paths are clean')
    else:
        print('preview only: no commit, no ref, no working file touched')
    try:
        os.remove(index)
    except OSError:
        pass
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
