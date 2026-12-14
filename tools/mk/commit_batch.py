# The commits of the step-04 batch, made from the per-commit file sets:
# each level's cumulative tree is staged in a private index (the shared
# index and the other work in the tree are not touched), every staged blob
# is read back and compared with the file it came from, and a commit is made
# only if its difference from its parent is exactly the level's file list.
#   preview: the trees and what each level changes (to write the messages)
#   commit:  the commits, the branch moved to the last one (old head
#            checked), then the shared tree brought in line for these paths
#            only: the index reset to the new head, and a working file
#            replaced only when it held the old head or an earlier commit of
#            this batch (it never got the change), or merged when the
#            three-way merge is clean; a working file with someone else's
#            hunks that does not merge is left alone, never overwritten.
#   sync:    only that last part, for a run that stopped after the commits
#            were made and the branch moved (the commits on the branch must
#            be this batch, tree for tree).
# usage: commit_batch.py <repo> <commits dir> preview|commit|sync <level>...
import hashlib
import io
import os
import subprocess
import sys

# absolute: git runs with the repository as its working directory, so a
# commits dir given relative to the caller would be looked up inside the
# repository (2026-12-11: the private index could not be created there)
REPO, CDIR, MODE = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), sys.argv[3]
LEVELS = sys.argv[4:]
assert MODE in ('preview', 'commit', 'sync') and LEVELS
BASE = os.environ.get('COMMIT_BASE', '73a99a7')   # the head the batch is made on
BRANCH = 'refs/heads/gui-refresh-2026-12'


def git(*args, stdin=None, env=None):
    p = subprocess.run(['git'] + list(args), cwd=REPO, input=stdin,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
    if p.returncode != 0:
        raise SystemExit('git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


def lf(data):
    return data if b'\0' in data[:8192] else data.replace(b'\r\n', b'\n')


def md5(data):
    return hashlib.md5(data).hexdigest()


index = os.path.join(CDIR, 'private-index')
for f in (index,):
    if os.path.exists(f):
        os.remove(f)
env = dict(os.environ, GIT_INDEX_FILE=index)
head = git('rev-parse', 'HEAD' if MODE != 'sync' else BASE).decode().strip()
assert head.startswith(BASE), head
git('read-tree', head, env=env)

trees = {}
for level in LEVELS:
    d = os.path.join(CDIR, level)
    paths = [tuple(part.strip() for part in line.split('  ', 1))
             for line in io.open(os.path.join(d, 'tree.md5'), encoding='utf-8') if line.strip()]
    for digest, path in paths:
        data = open(os.path.join(d, 'tree', path.replace('/', os.sep)), 'rb').read()
        assert md5(data) == digest, path
        assert b'\0' in data[:8192] or b'\r' not in data, path
        at_head = git('ls-tree', head, '--', path).decode()
        mode = at_head.split(' ')[0] if at_head else None
        if mode is None:
            folder, name = os.path.split(path)
            ext = os.path.splitext(name)[1]
            siblings = git('ls-files', '-s', '--', folder).decode().split('\n')
            modes = [l.split(' ')[0] for l in siblings if l.endswith(ext)]
            mode = '100755' if modes and all(m == '100755' for m in modes) else '100644'
        blob = git('hash-object', '-w', '--no-filters', '--stdin', stdin=data).decode().strip()
        back = git('cat-file', '-p', blob)
        assert back == data, ('blob read back differs', path)
        git('update-index', '--add', '--cacheinfo', '%s,%s,%s' % (mode, blob, path), env=env)
    trees[level] = (git('write-tree', env=env).decode().strip(), set(path for _d, path in paths))

parent = head
made = []
for level in LEVELS:
    tree, _paths = trees[level]
    changed = set(git('diff-tree', '-r', '--name-only', parent, tree).decode().split('\n')) - {''}
    listed = set(io.open(os.path.join(CDIR, level, 'files.txt'), encoding='utf-8').read().split('\n')) - {''}
    assert changed == listed, (level, sorted(changed ^ listed))
    print('== %s: %d files, tree %s' % (level, len(changed), tree[:10]))
    print(git('diff-tree', '-r', '--stat', parent, tree).decode('utf-8', 'replace').rstrip())
    if MODE == 'commit':
        msg = io.open(os.path.join(CDIR, level, 'message.txt'), 'rb').read()
        assert b'\r' not in msg and msg.endswith(b'\n') and b'\n\n' in msg, level
        commit = git('commit-tree', tree, '-p', parent, stdin=msg).decode().strip()
        # The committed tree carries exactly the files of the set, byte for byte.
        checked = 0
        for line in io.open(os.path.join(CDIR, level, 'tree.md5'), encoding='utf-8'):
            if line.strip():
                digest, path = (part.strip() for part in line.split('  ', 1))
                assert md5(git('cat-file', '-p', '%s:%s' % (commit, path))) == digest, (level, path)
                checked += 1
        assert checked == len(trees[level][1]), (level, checked, len(trees[level][1]))
        print('   %d committed files read back and compared' % checked)
        made.append((level, commit))
        parent = commit
        print('   commit %s' % commit)
    else:
        parent = tree

if MODE == 'preview':
    sys.exit(0)
if MODE == 'sync':
    chain = git('rev-list', '--reverse', '%s..%s' % (BASE, BRANCH)).decode().split()
    assert len(chain) == len(LEVELS), ('the branch holds', chain)
    made = []
    for level, commit in zip(LEVELS, chain):
        assert git('rev-parse', '%s^{tree}' % commit).decode().strip() == trees[level][0], (level, commit)
        made.append((level, commit))

# ---- the branch and the shared tree --------------------------------------
last = made[-1][1]
if MODE == 'commit':
    git('update-ref', BRANCH, last, head)
    print('branch %s now at %s (was %s)' % (BRANCH, last[:10], head[:10]))
else:
    assert git('rev-parse', BRANCH).decode().strip() == last, 'the branch is not at the last commit'
for level, commit in made:
    print('%s %s' % (level, commit))

# The index of the shared tree follows the new head for these paths only.
allpaths = sorted(set().union(*[p for _t, p in trees.values()]))
git('reset', '-q', last, '--', *allpaths)

# Working files: the committed version where the file still held the old
# head or an earlier commit of this batch; a clean three-way merge where it
# holds more.
replaced = merged = clean = 0
conflicts = []
earlier = [(level, commit) for level, commit in made[:-1]]
for path in allpaths:
    wpath = os.path.join(REPO, path.replace('/', os.sep))
    s = git('cat-file', '-p', '%s:%s' % (last, path))
    had_it = subprocess.run(['git', 'cat-file', '-e', '%s:%s' % (head, path)],
                            cwd=REPO).returncode == 0
    h = git('cat-file', '-p', '%s:%s' % (head, path)) if had_it else None
    binary = b'\0' in s[:8192]
    if not os.path.exists(wpath):
        print('MISSING IN THE WORKING TREE: %s (left as it is)' % path)
        continue
    w = open(wpath, 'rb').read()
    if w == s:
        clean += 1
        continue
    wl, sl, hl = lf(w), s, (lf(h) if h is not None else None)
    if wl == sl:
        clean += 1
        continue
    stale = 'the old head' if hl is not None and wl == hl else None
    if stale is None:
        # Not the old head: the version of an earlier commit of this batch?
        for level, commit in earlier:
            had = subprocess.run(['git', 'cat-file', '-e', '%s:%s' % (commit, path)],
                                 cwd=REPO).returncode == 0
            if had and lf(git('cat-file', '-p', '%s:%s' % (commit, path))) == wl:
                stale = 'level %s' % level
    if stale:
        # The working file never got the change: it becomes the commit.
        print('aligned to the last commit (it held %s): %s' % (stale, path))
        eol = b'\r\n' if not binary and b'\r' in w else b'\n'
        with io.open(wpath, 'wb') as f:
            f.write(sl.replace(b'\n', eol) if eol == b'\r\n' else sl)
        assert open(wpath, 'rb').read() == (sl if eol == b'\n' else sl.replace(b'\n', eol)), path
        replaced += 1
        continue
    # Someone else's hunks: merge base = old head, ours = the commit, theirs = the working file.
    # (Until 2026-12-13 a binary file was counted as clean without being looked at,
    # so the step-02 landing left the four anchor binaries in the shared tree at
    # the old head while the commits carried the new bytes; the status showed
    # four modified files. A binary file is now replaced when it held the old
    # head or an earlier commit of the batch, and never merged.)
    if binary:
        conflicts.append(path)
        print('BINARY with bytes of neither the old head nor this batch, working file left alone: %s' % path)
        continue
    base_f = os.path.join(CDIR, '_base')
    ours_f = os.path.join(CDIR, '_ours')
    theirs_f = os.path.join(CDIR, '_theirs')
    for name, data in ((base_f, hl or b''), (ours_f, sl), (theirs_f, wl)):
        with io.open(name, 'wb') as f:
            f.write(data)
    p = subprocess.run(['git', 'merge-file', '-p', ours_f, base_f, theirs_f],
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        conflicts.append(path)
        print('CONFLICT, working file left alone: %s' % path)
        continue
    eol = b'\r\n' if b'\r\n' in w else b'\n'
    out = p.stdout
    with io.open(wpath, 'wb') as f:
        f.write(out.replace(b'\n', eol) if eol == b'\r\n' else out)
    merged += 1
for f in ('_base', '_ours', '_theirs'):
    if os.path.exists(os.path.join(CDIR, f)):
        os.remove(os.path.join(CDIR, f))
os.remove(index)
print('working files: %d already the same, %d replaced (they held an older state of this batch), '
      '%d merged, %d in conflict' % (clean, replaced, merged, len(conflicts)))
print(git('status', '--short', '--', *allpaths).decode('utf-8', 'replace').rstrip() or 'these paths are clean')
