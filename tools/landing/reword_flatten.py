# -*- coding: utf-8 -*-
# 2026-12-14, the lead's reword of the two unpushed tip commits of the flatten
# batch (r2-batch-f): their Docs: lines used a half-width hyphen where the
# commit rule wants an em dash. The messages are replaced from the corrected
# drafts the executor delivered. Trees, parents, author and committer identity
# must be the same before and after; the script stops before writing anything
# if that cannot be guaranteed.
#   python -I -B -X utf8 reword_flatten.py <repo> <exec dir> <out log>
import io
import os
import subprocess
import sys

repo, exec_dir, out = sys.argv[1:4]
g = ['git', '--no-optional-locks', '-C', repo]


def git(*args, data=None, env=None):
    return subprocess.run(g + list(args), input=data, capture_output=True, env=env)


def run(*args, data=None, env=None):
    p = git(*args, data=data, env=env)
    if p.returncode != 0:
        sys.exit('STOP: git %s failed:\n%s' % (' '.join(args[:3]), p.stderr.decode('utf-8', 'replace')))
    return p.stdout


def fields(commit):
    return run('log', '-1', '--format=%an|%ae|%cn|%ce|%aI|%cI', commit).decode('utf-8').rstrip('\n')


def env_for(f):
    an, ae, cn, ce, ad, cd = f.split('|')
    e = dict(os.environ)
    e.update({'GIT_AUTHOR_NAME': an, 'GIT_AUTHOR_EMAIL': ae, 'GIT_AUTHOR_DATE': ad,
              'GIT_COMMITTER_NAME': cn, 'GIT_COMMITTER_EMAIL': ce, 'GIT_COMMITTER_DATE': cd})
    return e


tip = run('rev-parse', 'HEAD').decode().strip()
assert tip.startswith('291800e'), 'the head is not the flatten phase-2 commit'
assert git('status', '--porcelain').stdout == b'', 'the working tree is not clean'
base = run('rev-parse', 'HEAD~2').decode().strip()

old = []
for c in ('HEAD~1', 'HEAD'):
    old.append((run('rev-parse', c + '^{tree}').decode().strip(),
                run('rev-parse', c + '^').decode().strip(),
                fields(c),
                run('log', '-1', '--format=%B', c).decode('utf-8')))
assert old[0][1] == base and old[1][1] == tip[:0] + run('rev-parse', 'HEAD~1').decode().strip()

msgs = []
for name in ('commit-msg-1-corrected.txt', 'commit-msg-2-corrected.txt'):
    m = io.open(exec_dir + '/' + name, encoding='utf-8', newline='').read()
    assert '\r' not in m and m.count('Docs: ') == 1, name
    assert m.split('Docs: ')[1].count('\u2014') == 1, name
    # git commit-tree ends the stored message with one blank line; the drafts end with one newline
    msgs.append(m.rstrip('\n') + '\n\n')


def commit_tree(tree, parent, message, f):
    p = git('commit-tree', tree, '-p', parent, data=message.encode('utf-8'), env=env_for(f))
    if p.returncode != 0:
        sys.exit('STOP: commit-tree failed:\n' + p.stderr.decode('utf-8', 'replace'))
    return p.stdout.decode().strip()


new1 = commit_tree(old[0][0], base, msgs[0], old[0][2])
new2 = commit_tree(old[1][0], new1, msgs[1], old[1][2])

# every check is made on the new commits before the branch moves
assert run('rev-parse', new1 + '^{tree}').decode().strip() == old[0][0]
assert run('rev-parse', new1 + '^').decode().strip() == base
assert run('rev-parse', new2 + '^{tree}').decode().strip() == old[1][0]
assert run('rev-parse', new2 + '^').decode().strip() == new1
assert fields(new1) == old[0][2], 'identity or dates changed on phase 1'
assert fields(new2) == old[1][2], 'identity or dates changed on phase 2'
# git commit-tree folds the trailing blank lines away; compare the text itself
got1 = run('log', '-1', '--format=%B', new1).decode('utf-8')
got2 = run('log', '-1', '--format=%B', new2).decode('utf-8')
assert got1.rstrip('\n') == msgs[0].rstrip('\n'), 'phase 1 message differs'
assert got2.rstrip('\n') == msgs[1].rstrip('\n'), 'phase 2 message differs'
assert got1.endswith('\n') and got2.endswith('\n') and '\r' not in got1 + got2
assert got1.split('Docs: ')[1].startswith('none \u2014 ') and got2.split('Docs: ')[1].count(' \u2014 ') == 1

# the branch is the only ref that moves; HEAD must still be where it was
branch = run('symbolic-ref', 'HEAD').decode().strip()
assert run('rev-parse', branch).decode().strip() == tip, 'the branch moved during the reword'
p = git('update-ref', '-m', 'reword: Docs lines of the flatten commits', branch, new2, tip)
if p.returncode != 0:
    sys.exit('STOP: update-ref failed:\n' + p.stderr.decode('utf-8', 'replace'))
assert git('status', '--porcelain').stdout == b''
assert run('rev-parse', 'HEAD').decode().strip() == new2

lines = ['old tip %s' % tip, 'new tip %s' % new2,
         'phase 1  %s -> %s  tree same: %s  parent same: %s  fields same: %s'
         % (run('rev-parse', 'HEAD~1').decode().strip()[:10], new1[:10], True, True, fields(new1) == old[0][2]),
         'phase 2  tree same: %s  parent is the new phase 1: %s  fields same: %s' % (True, True, fields(new2) == old[1][2]),
         'base (unmoved) %s' % base[:10], 'working tree clean: True', '',
         '--- phase 1 message ---', got1, '--- phase 2 message ---', got2]
io.open(out, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
print('\n'.join(lines[:6]))
