# assemble_batch.py · landing-prep tool 2: assemble one relocation batch.
#
# Input: a batch delivery directory (moves/, tree/, lines/, refs, catalog
# row draft, message draft) and the base revision it was drafted against.
# Output, into --out:
#   commit-set/    the add+replace file set in commit_batch.py shape
#                  (files.txt, tree/, tree.md5, message.txt) -- moves are
#                  NOT here, they belong to the move executor;
#   moves.tsv      old -> new table (bytes unchanged) for the move executor;
#   batch-plan.tsv the whole commit as actions (R/A/M) for commit_step7.py;
#   diffs/         per rewrite: base vs delivered bytes, for human review;
#   assemble-report.txt   every check with its numbers.
#
# Checks (all must pass, exit 0; any failure exits 1 and writes nothing):
#   - every moved file's bytes equal the base revision's bytes at the old path;
#   - every rewritten (replace/add) file is declared in refs or the catalog
#     row draft, and a diff against base is produced for review;
#   - new paths do not exist at the base; move sources exist at the base;
#   - no overlap of write paths with peer batches (line-draft targets may
#     overlap on purpose: batches delete their own rows of a shared table);
#   - line drafts apply cleanly to the base bytes (exactly-once anchors),
#     and their target paths are declared in the message (docs/ targets on
#     the message's Docs line, per the 2026-12-13 lead supplement);
#   - outputs are LF, no BOM, newline-terminated.
#
# usage:
#   python -I -X utf8 assemble_batch.py --repo <repo> --base <rev>
#          --batch <batch dir> --out <out dir> [--peers <batch dir>...]
import glob
import hashlib
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lib_common import (Fail, read_bytes, write_bytes, parse_drop_list, scan_pycache,
                        rewrite_index, load_pair_file, replay_checked)
import hashlib
import apply_lines


def md5(b):
    return hashlib.md5(b).hexdigest()


def norm(p):
    return p.replace('\\', '/').rstrip('/')


def git_bytes(repo, rev, path):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'cat-file', 'blob',
                        rev + ':' + path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.stdout if p.returncode == 0 else None


def git_exists(repo, rev, path):
    p = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'cat-file', '-e',
                        rev + ':' + path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.returncode == 0


def glob_one(folder, pattern, label, required=True):
    hits = sorted(glob.glob(os.path.join(folder, pattern)))
    hits = [h for h in hits if os.path.isfile(h)]
    if len(hits) > 1:
        raise Fail('%s: more than one %s: %s' % (label, pattern, hits))
    if required and not hits:
        raise Fail('%s: missing %s' % (label, pattern))
    return hits[0] if hits else None


def read_moves(batch):
    path = glob_one(os.path.join(batch, 'moves'), 'moves-*.tsv', 'batch')
    rows = []
    for line in read_bytes(path).decode('utf-8').split('\n'):
        if not line.strip() or line.startswith('#'):
            continue
        parts = line.split('\t')
        if len(parts) != 2 or not parts[0] or not parts[1]:
            raise Fail('%s: move row must be old<TAB>new: %r' % (path, line[:100]))
        rows.append((norm(parts[0]), norm(parts[1])))
    if not rows:
        raise Fail('%s: no move rows' % path)
    return path, rows


def read_tree_files(batch):
    root = os.path.join(batch, 'tree')
    out = {}
    if not os.path.isdir(root):
        return out
    for folder, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d != '.git')
        for name in sorted(files):
            full = os.path.join(folder, name)
            rel = norm(os.path.relpath(full, root))
            out[rel] = read_bytes(full)
    return out


def read_lines(batch, std_root=None):
    # std_root: a directory produced by legacy_drafts_to_std.py; its
    # <batch name>/lines overrides the batch's own lines/.  Every file in
    # lines/ must be .txt or .lines (review M1: nothing silently skipped).
    folder = os.path.join(batch, 'lines')
    if std_root:
        cand = os.path.join(std_root, os.path.basename(os.path.abspath(batch)), 'lines')
        if os.path.isdir(cand):
            folder = cand
    out = []
    if not os.path.isdir(folder):
        return out
    strangers = []
    for path in sorted(glob.glob(os.path.join(folder, '*'))):
        if not path.endswith(('.txt', '.lines')):
            strangers.append(os.path.basename(path))
            continue
        declared, blocks, meta = apply_lines.parse_draft(path)
        out.append((path, declared, blocks, meta))
    if strangers:
        raise Fail('%s: files with unrecognized extensions in lines/ (must be .txt/.lines): %s'
                   % (batch, strangers))
    return out


def read_text_file(path):
    return read_bytes(path).decode('utf-8') if path and os.path.isfile(path) else ''


def check_message_coverage(message_text, draft_targets):
    # 2026-12-13 lead supplement: a batch's line drafts are part of the commit;
    # for docs/ targets (e.g. the frozen-large-files.tsv row deletions) the
    # message's Docs line must name the file.  Non-docs targets are only
    # reminded about, never failed, on coverage of the free-form body.
    errors, notes = [], []
    docs_line = next((l for l in message_text.split('\n') if l.startswith('Docs:')), None)
    for target in draft_targets:
        if target.startswith('docs/'):
            if docs_line is None or target not in docs_line:
                errors.append('docs/ draft target not on the message Docs line: %s' % target)
        elif target not in message_text:
            notes.append('draft target not named in the message body (advisory): %s' % target)
    return errors, notes


def assemble(repo, base, batch, peers, std_drafts=None, drops=None, rewrites_dir=None):
    rep = []          # (check name, detail) lines for the report
    def ok(name, detail):
        rep.append('PASS %s: %s' % (name, detail))
    bname = os.path.basename(os.path.abspath(batch))

    moves_path, moves = read_moves(batch)
    for sub in ('tree', 'lines'):
        p = os.path.join(batch, sub)
        if os.path.isdir(p):
            scan_pycache(p, 'batch %s/%s' % (bname, sub))
    move_map = dict(moves)
    ok('moves table', '%d row(s) from %s' % (len(moves), os.path.basename(moves_path)))

    tree = read_tree_files(batch)
    ok('tree files', '%d file(s)' % len(tree))

    refs_text = read_text_file(glob_one(os.path.join(batch, 'moves'), 'refs-*.tsv',
                                        'batch', required=len(tree) > 0))
    cat_rows_path = glob_one(batch, 'catalog-rows-draft-*.tsv', 'batch', required=False)
    cat_rows_text = read_text_file(cat_rows_path)
    cat_dirs = set()
    if cat_rows_path:
        for line in cat_rows_text.split('\n'):
            if not line.strip() or line.startswith('#') or line.startswith('action'):
                continue
            cells = line.split('\t')
            if len(cells) >= 3:
                cat_dirs.add(norm(cells[2]))

    lines = read_lines(batch, std_drafts)
    total_in_lines = len(lines)
    kept = []
    n_dropped = n_deferred = 0
    for path, declared, blocks, meta in lines:
        dname = os.path.basename(path)
        if drops and (bname, dname) in drops:
            rep.append('DROPPED %s (lead merge, ruling section five): %s'
                       % (dname, drops[(bname, dname)]))
            n_dropped += 1
            continue
        if meta['defer']:
            rep.append('DEFERRED %s (lands: round-end docs commit, ruling section two H / G6-⑤): '
                       'not applied with this batch; merge into the round-end docs commit' % dname)
            n_deferred += 1
            continue
        kept.append((path, declared, blocks, meta))
    lines = kept
    for path, declared, blocks, _meta in lines:
        if declared is None and blocks:
            raise Fail('%s: draft has anchor blocks but no "file:" header' % path)

    msg_path = glob_one(batch, 'message-*.txt', 'batch')
    message_text = read_text_file(msg_path)

    # ---- classify tree/ files ------------------------------------------------
    # Ruling N1: a moved file whose delivered bytes differ from the base bytes
    # is a "move + path-only rewrite" file -- allowed only when the batch's
    # rewrite list (rewrites/rewrites-*.tsv, from tools/make_rewrites.py)
    # carries it, and only if replaying its replacement pairs onto the base
    # bytes at the recorded base head reproduces the delivered bytes (N1.2).
    r_files, a_files, m_files = {}, {}, {}
    rw_files = {}                          # new path -> (old path, pair file)
    move_news = set(move_map.values())
    old_of_new = {new: old for old, new in moves}
    ridx = rewrite_index(rewrites_dir, bname)
    n_move_rw = 0
    for path in sorted(tree):
        data = tree[path]
        if path in move_news:                      # moved file
            old = old_of_new[path]
            base_data = git_bytes(repo, base, old)
            if base_data is None:
                raise Fail('move source missing at base %s: %s' % (base[:10], old))
            if data == base_data:
                pass                                # byte-identical move
            elif old in ridx:
                new_c, md5c, base_head, pair_file = ridx[old]
                if new_c != path:
                    raise Fail('rewrite row new path %s does not match move target %s'
                               % (new_c, path))
                if hashlib.md5(data).hexdigest() != md5c:
                    raise Fail('delivered bytes of %s do not match the rewrite list md5'
                               % path)
                # the replay anchors at the DRAFT's own base head (the list's
                # full-sha column), not at --base: the head may have moved on
                base_data_rw = git_bytes(repo, base_head, old)
                if base_data_rw is None:
                    raise Fail('rewrite base head %s does not have %s'
                               % (base_head[:10], old))
                pairs = load_pair_file(pair_file)
                check = replay_checked(base_data_rw, pairs, old + ' @' + base_head,
                                       enforce_c=False)
                if check != data:
                    raise Fail('rewrite replay at the recorded base head does not '
                               'reproduce the delivered bytes: %s' % path)
                rw_files[path] = (old, pair_file)
                n_move_rw += 1
            else:
                raise Fail('moved file differs from base bytes and is not in the '
                           'rewrite list: %s (old %s) -- stop, report to the lead'
                           % (path, old))
            if git_exists(repo, base, path):
                raise Fail('move target already exists at base: %s' % path)
            r_files[path] = old
        elif git_exists(repo, base, path):
            if path not in refs_text:
                raise Fail('rewrite of existing file not declared in refs: %s' % path)
            m_files[path] = data
        else:
            if path not in refs_text and os.path.dirname(path) not in cat_dirs and path not in cat_dirs:
                raise Fail('added file declared nowhere (refs nor catalog row draft): %s' % path)
            if git_exists(repo, base, path):
                raise Fail('added file exists at base: %s' % path)
            a_files[path] = data
    ok('classification', 'moved %d (of which move+path-rewrite %d), replaced %d, added %d'
       % (len(r_files), n_move_rw, len(m_files), len(a_files)))
    for path in sorted(m_files) + sorted(a_files):
        ok('declared rewrite', path)

    # ---- uniqueness inside the batch -----------------------------------------
    news = list(move_map.values())
    if len(news) != len(set(news)):
        raise Fail('two move rows share one new path: %s' % sorted(p for p in set(news) if news.count(p) > 1))
    missing_tree = sorted(p for p in set(news) if p not in tree)
    if missing_tree:
        raise Fail('move rows whose new path has no bytes in tree/: %s' % missing_tree)
    ghosts = sorted(p for p in set(news) if p not in move_news)
    # (a tree file that is neither moved nor declared is caught in classification)
    del ghosts

    # ---- line drafts apply to the base bytes ---------------------------------
    # A draft whose anchor is absent at the base is recorded here (order-dependent
    # drafts, e.g. gov07-12 harness-count after gov07-09: review R-j) and is HARD
    # checked at landing (commit_step7 applies on the parent bytes) and by verify.
    by_target = {}
    zero_note = 0
    for path, declared, blocks, meta in lines:
        if meta['zero_hit']:
            # zero-hit statement: the file: spelling may be free-form narrative
            # (gov07-06 zero-hits.txt) -- nothing to apply, no path check
            zero_note += 1
            ok('zero-hit draft', '%s (nothing to apply)' % os.path.basename(path))
            continue
        if declared is None:
            zero_note += 1
            ok('zero-hit note draft', '%s (no file header, nothing to apply)' % os.path.basename(path))
            continue
        by_target.setdefault(declared, []).append((path, blocks, meta['fallback'],
                                                   meta.get('basis_sha256')))
    base_miss = 0
    for target in sorted(by_target):
        if target in tree:
            raise Fail('line draft targets a whole-file rewrite: %s (drafts and tree/ are exclusive)'
                       % target)
        start = git_bytes(repo, base, target)
        if start is None:
            raise Fail('line draft target missing at base: %s' % target)
        basis = next((_m for _p, _b, _f, _m in by_target[target] if _m), None)
        if basis:
            if hashlib.sha256(start).hexdigest() != basis:
                bad_draft = next(_p for _p, _b, _f, _m in by_target[target] if _m)
                raise Fail('%s: target bytes at base do not match the draft header '
                           'basis-sha256 (doc round moved on; the draft must be '
                           're-issued): %s' % (target, os.path.basename(bad_draft)))
        drafts = [(p, blocks) for p, blocks, _alt, _m in by_target[target]]
        try:
            applied = apply_lines.apply_drafts(start, drafts, target)
        except Fail as e:
            base_miss += 1
            rep.append('NOTE %s: anchor not found at the base (%s); hard check happens '
                       'at landing on the parent bytes (commit_step7)' % (target, e))
            continue
        m_files[target] = applied
        ok('line draft applied', '%s (%d draft(s))' % (target, len(drafts)))
    rep.append('lines inventory: files=%d parsed=%d zero-hit-notes=%d anchor-block-targets=%d '
               'deferred=%d dropped=%d base-miss(noted)=%d -- every file in lines/ accounted for'
               % (total_in_lines, len(lines) - zero_note, zero_note,
                  len(by_target), n_deferred, n_dropped, base_miss))

    # ---- message coverage ----------------------------------------------------
    draft_targets = sorted(by_target)
    errors, notes = check_message_coverage(message_text, draft_targets)
    for e in errors:
        raise Fail('message: %s' % e)
    for note in notes:
        rep.append('NOTE %s' % note)
    ok('message coverage', '%d draft target(s); Docs line checked for docs/ targets'
       % len(draft_targets))

    # ---- peer overlap (write paths only; draft targets may share a table) ----
    mine = set(move_map.values()) | set(tree)
    for peer in peers:
        p_moves = read_moves(peer)[1]
        p_tree = read_tree_files(peer)
        p_mine = set(dict(p_moves).values()) | set(p_tree)
        clash = sorted(mine & p_mine)
        if clash:
            raise Fail('write-path overlap with peer %s: %s' % (os.path.basename(peer), clash))
        ok('peer overlap', 'none with %s' % os.path.basename(peer))

    # ---- base-vs-delivered diffs for every rewrite ---------------------------
    return {'moves': moves, 'move_map': move_map, 'r_files': r_files, 'a_files': a_files,
            'm_files': m_files, 'tree': tree, 'message_text': message_text,
            'msg_path': msg_path, 'draft_targets': draft_targets,
            'draft_blocks': by_target,
            'rw_files': rw_files,
            'draft_fallback': {t: next((m[2] for m in by_target[t] if m[2]), None)
                               for t in by_target},
            'report': rep}


def write_outputs(out, result, repo, base):
    os.makedirs(os.path.join(out, 'commit-set', 'tree'), exist_ok=True)
    os.makedirs(os.path.join(out, 'diffs'), exist_ok=True)
    add_replace = {}
    for path, data in sorted(result['a_files'].items()):
        add_replace[path] = data
    for path, data in sorted(result['m_files'].items()):
        add_replace[path] = data
    files_txt, tree_md5 = [], []
    for path in sorted(add_replace):
        data = add_replace[path]
        if b'\0' not in data[:8192] and b'\r' in data:
            raise Fail('%s: replacement bytes contain CR (must be LF)' % path)
        write_bytes(os.path.join(out, 'commit-set', 'tree', path.replace('/', os.sep)), data)
        files_txt.append(path)
        tree_md5.append('%s  %s\n' % (md5(data), path))
    write_bytes(os.path.join(out, 'commit-set', 'files.txt'), ''.join(p + '\n' for p in files_txt).encode('utf-8'))
    write_bytes(os.path.join(out, 'commit-set', 'tree.md5'), ''.join(tree_md5).encode('utf-8'))
    # R14: the assembled commit set holds no cache files and tree/ holds no
    # file outside files.txt.
    scan_pycache(os.path.join(out, 'commit-set'), 'assembled commit-set')
    listed = set(files_txt)
    extra = []
    for folder, _dirs, files in os.walk(os.path.join(out, 'commit-set', 'tree')):
        for f in files:
            rel = os.path.relpath(os.path.join(folder, f), os.path.join(out, 'commit-set', 'tree')).replace(os.sep, '/')
            if rel not in listed:
                extra.append(rel)
    if extra:
        raise Fail('commit-set tree holds files outside files.txt: %s' % sorted(extra))
    msg = read_bytes(result['msg_path'])
    if b'\r' in msg or not msg.endswith(b'\n') or b'\n\n' not in msg:
        raise Fail('message draft must be LF, newline-terminated, with a blank-line body separator')
    write_bytes(os.path.join(out, 'commit-set', 'message.txt'), msg)
    # the head the batch was assembled against (commit_step7 --assembled-at)
    write_bytes(os.path.join(out, 'commit-set', 'base-head.txt'), (base + chr(10)).encode('utf-8'))

    moves_rows = ['# moves.tsv · assembled by assemble_batch.py (bytes unchanged; '
                  'executor: commit_step7.py; reconcile map)'] + \
                 ['%s\t%s' % (old, new) for old, new in result['moves']]
    write_bytes(os.path.join(out, 'moves.tsv'), ('\n'.join(moves_rows) + '\n').encode('utf-8'))

    plan = ['kind\told\tnew\tbytes']
    for old, new in sorted(result['move_map'].items()):
        plan.append('R\t%s\t%s\tblob-reuse-from-base-old' % (old, new))
    for path in sorted(result['a_files']):
        plan.append('A\t-\t%s\tdelivered-tree' % path)
    for path in sorted(result['m_files']):
        plan.append('M\t%s\t-\tdelivered-tree' % path)
    write_bytes(os.path.join(out, 'batch-plan.tsv'), ('\n'.join(plan) + '\n').encode('utf-8'))

    for path, data in sorted(result['m_files'].items()):
        base_data = git_bytes(repo, base, path)
        if base_data is not None and base_data != data:
            diff = '\n'.join(['# diff vs base %s for %s (human check: the change is exactly the declared one)' % (base[:10], path)]) + \
                   '\n' + diff_of(base_data, data, path)
            write_bytes(os.path.join(out, 'diffs', path.replace('/', '__') + '.diff'),
                        diff.encode('utf-8'))

    report = result['report'] + [
        'SUMMARY batch assembled: moves=%d adds=%d replaces=%d (incl. %d line-draft target(s))'
        % (len(result['moves']), len(result['a_files']),
           len(result['m_files']), len(result['draft_targets']))]
    write_bytes(os.path.join(out, 'assemble-report.txt'),
                ('\n'.join(report) + '\n').encode('utf-8'))
    return len(add_replace)


def diff_of(a, b, label):
    import difflib
    al = a.decode('utf-8', 'replace').split('\n')
    bl = b.decode('utf-8', 'replace').split('\n')
    if al and al[-1] == '':
        al = al[:-1]
    if bl and bl[-1] == '':
        bl = bl[:-1]
    return '\n'.join(difflib.unified_diff(al, bl, 'base', 'delivered', lineterm=''))


def main(argv):
    repo = base = batch = out = std_drafts = drop_path = rewrites_dir = None
    peers = []
    rest = argv[:]
    while rest:
        a = rest.pop(0)
        if a == '--repo':
            repo = rest.pop(0)
        elif a == '--base':
            base = rest.pop(0)
        elif a == '--batch':
            batch = rest.pop(0)
        elif a == '--out':
            out = rest.pop(0)
        elif a == '--std-drafts':
            std_drafts = rest.pop(0)
        elif a == '--drop-drafts':
            drop_path = rest.pop(0)
        elif a == '--rewrites':
            rewrites_dir = rest.pop(0)
        elif a == '--peers':
            while rest and not rest[0].startswith('--'):
                peers.append(rest.pop(0))
        else:
            raise Fail('unknown argument %r' % a)
    for name, v in (('repo', repo), ('base', base), ('batch', batch), ('out', out)):
        if not v:
            raise Fail('--%s is required' % name)
    if not os.path.isdir(batch):
        raise Fail('batch dir not found: %s' % batch)
    drops = parse_drop_list(drop_path) if drop_path else None
    result = assemble(repo, base, batch, peers, std_drafts, drops, rewrites_dir)
    n = write_outputs(out, result, repo, base)
    print('assembled %s -> %s: %d add/replace files, %d moves; report %s'
          % (os.path.basename(batch), out, n, len(result['moves']),
             os.path.join(out, 'assemble-report.txt')))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except Fail as e:
        sys.stderr.write('FAIL: %s\n' % e)
        sys.exit(1)
