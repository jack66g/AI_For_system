#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# 2026-12-14, the lead's cleanup of the build machine (L1) after the gates:
# the gate checkouts, their sanitizer side trees, the gate build directories,
# the private gate tmp directories and the baseline build roots are all
# regenerable from commits that are pushed; their evidence (gate logs,
# baseline tables) lives elsewhere and is kept. Nothing here is a user asset.
#
#   python3 -I -B l1_cleanup.py inventory          # read-only, writes the inventory
#   python3 -I -B l1_cleanup.py remove-worktrees   # only clean, registered gate worktrees
#   python3 -I -B l1_cleanup.py remove-dirs        # only the listed side trees / build / tmp / bb dirs
#
# Every removal is refused unless the path is under $HOME/aik-gui, matches the
# explicit list, and (for worktrees) the checkout is clean. df is recorded
# before and after. Per-file sha256 is taken for small text files only; build
# outputs get path, size and mtime (they are not user assets).
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import time

HOME = os.path.expanduser('~')
ROOT = os.path.join(HOME, 'aik-gui')
EV = os.path.join(ROOT, 'evidence-20261214', 'l1-cleanup')
DRIVER = os.path.join(HOME, 'wt-gui-accept')      # any linked worktree of the same repository
KEEP_WORKTREES = {'wt-r3-20261214'}                 # the checkout of the head that was gated last
GATE_WORKTREES = ['wt-gov01-20261213', 'wt-gov01b-20261213', 'wt-b0head-20261214',
                  'wt-land2-20261214', 'wt-land2b-20261214', 'wt-step7-20261214',
                  'wt-step7b-20261214', 'wt-step7c-20261214', 'wt-step7d-20261214',
                  'wt-r2a-20261214', 'wt-r2b-20261214']
GATE_TAGS = ['gov01-20261213', 'gov01b-20261213', 'gov02-20261213', 'land1-20261213',
             'land2-20261214', 'land2b-20261214', 'r2a-20261214', 'r2b-20261214',
             'step7-20261214', 'step7b-20261214', 'step7c-20261214', 'step7d-20261214',
             'tools2-20261213']
BUILD_SUFFIXES = ['', '-asan', '-probe-copy', '-probe-ext4']
TEXT = ('.log', '.tsv', '.txt', '.md', '.sh', '.py', '.json', '.conf', '.out', '.sums')
SMALL = 1024 * 1024


def sh(*args, cwd=None):
    p = subprocess.run(args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return p.returncode, p.stdout.decode('utf-8', 'replace')


def du(path):
    rc, out = sh('du', '-sb', path)
    return int(out.split()[0]) if rc == 0 and out.split() else -1


def count_files(path):
    n = 0
    for _, _, files in os.walk(path):
        n += len(files)
    return n


def df():
    rc, out = sh('df', '-B1', '--output=avail', '/')
    return int(out.split()[1]) if rc == 0 else -1


def tree_record(path, out):
    """path, size, mtime for every file; sha256 for small text files"""
    lines = 0
    hashed = 0
    for dirpath, dirnames, filenames in os.walk(path):
        dirnames.sort()
        for name in sorted(filenames):
            fp = os.path.join(dirpath, name)
            try:
                st = os.lstat(fp)
            except OSError:
                continue
            rel = os.path.relpath(fp, ROOT)
            digest = '-'
            if name.endswith(TEXT) and st.st_size <= SMALL and os.path.isfile(fp) and not os.path.islink(fp):
                h = hashlib.sha256()
                with open(fp, 'rb') as f:
                    h.update(f.read())
                digest = h.hexdigest()
                hashed += 1
            if '\n' in rel:
                continue
            out.write('%s\t%d\t%d\t%s\n' % (rel, st.st_size, int(st.st_mtime), digest))
            lines += 1
    return lines, hashed


def safe(path):
    p = os.path.realpath(path)
    return p.startswith(ROOT + os.sep) and p != ROOT and os.path.exists(p)


def worktree_info(name):
    p = os.path.join(ROOT, 'wt', name)
    if not os.path.isdir(p):
        return None
    rc, head = sh('git', '--no-optional-locks', '-C', p, 'rev-parse', 'HEAD')
    rc2, dirty = sh('git', '--no-optional-locks', '-C', p, 'status', '--porcelain')
    rc3, reg = sh('git', '--no-optional-locks', '-C', DRIVER, 'worktree', 'list', '--porcelain')
    registered = ('worktree ' + p + '\n') in reg
    return {'path': p, 'head': head.strip()[:10] if rc == 0 else '?', 'dirty': len([l for l in dirty.splitlines() if l.strip()]),
            'registered': registered and rc3 == 0}


def dir_targets():
    t = []
    for tag in GATE_TAGS:
        for suf in BUILD_SUFFIXES:
            t.append(os.path.join(ROOT, 'build', tag + suf))
        t.append(os.path.join(ROOT, 'tmp', tag))
    for name in GATE_WORKTREES:
        t.append(os.path.join(ROOT, 'wt', name + '-occasan'))
    t.append(os.path.join(ROOT, 'stage', 'land2-20261214'))
    for bb in ('bb0', 'bb7', 'bb8'):
        t.append(os.path.join(ROOT, bb))
    return t


def do_inventory():
    os.makedirs(EV, exist_ok=True)
    out = io.open(os.path.join(EV, 'inventory.tsv'), 'w', encoding='utf-8', newline='\n')
    summ = io.open(os.path.join(EV, 'inventory-summary.txt'), 'w', encoding='utf-8', newline='\n')
    summ.write('time %s\nfree bytes before %d\n' % (time.strftime('%Y-%m-%d %H:%M:%S'), df()))
    total = 0
    for name in GATE_WORKTREES:
        info = worktree_info(name)
        if not info:
            summ.write('worktree %s: absent\n' % name)
            continue
        size = du(info['path'])
        total += max(size, 0)
        n, h = tree_record(info['path'], out)
        summ.write('worktree %s: head %s dirty %d registered %s bytes %d files %d hashed %d keep %s\n'
                   % (name, info['head'], info['dirty'], info['registered'], size, n, h, name in KEEP_WORKTREES))
    for path in dir_targets():
        if not os.path.exists(path):
            continue
        size = du(path)
        total += max(size, 0)
        n, h = tree_record(path, out)
        summ.write('dir %s: bytes %d files %d hashed %d\n' % (os.path.relpath(path, ROOT), size, n, h))
    summ.write('total bytes listed %d\n' % total)
    summ.write('free bytes after inventory %d\n' % df())
    out.close()
    summ.close()
    sys.stdout.write(io.open(os.path.join(EV, 'inventory-summary.txt'), encoding='utf-8').read())


def running_gates():
    rc, out = sh('pgrep', '-fc', 'acc4_gate.sh')
    return int(out.strip() or 0) > 1 if rc == 0 else True


def do_remove_worktrees():
    if running_gates():
        sys.exit('STOP: a gate is running')
    done = []
    for name in GATE_WORKTREES:
        if name in KEEP_WORKTREES:
            continue
        info = worktree_info(name)
        if not info:
            continue
        if not safe(info['path']):
            sys.exit('STOP: unsafe path ' + info['path'])
        if not info['registered'] or info['dirty'] != 0:
            sys.exit('STOP: %s is not a clean registered worktree (registered %s dirty %d)'
                     % (name, info['registered'], info['dirty']))
        rc, out = sh('git', '-C', DRIVER, 'worktree', 'remove', '--force', info['path'])
        if rc != 0 or os.path.exists(info['path']):
            sys.exit('STOP: worktree remove failed for %s:\n%s' % (name, out))
        done.append(name)
    print('removed worktrees: %d %s' % (len(done), ' '.join(done)))


def do_remove_dirs():
    if running_gates():
        sys.exit('STOP: a gate is running')
    inv = os.path.join(EV, 'inventory-summary.txt')
    if not os.path.exists(inv):
        sys.exit('STOP: no inventory on record')
    done = 0
    freed = 0
    for path in dir_targets():
        if not os.path.exists(path):
            continue
        if not safe(path):
            sys.exit('STOP: unsafe path ' + path)
        rel = os.path.relpath(path, ROOT)
        if not re.match(r'^(build|tmp)/[a-z0-9-]+(-asan|-probe-copy|-probe-ext4)?$', rel) \
                and not re.match(r'^wt/wt-[a-z0-9]+-2026121[34]-occasan$', rel) \
                and rel not in ('stage/land2-20261214', 'bb0', 'bb7', 'bb8'):
            sys.exit('STOP: path not in the allowed shapes: ' + rel)
        size = du(path)
        if rel.startswith('stage/'):
            shutil.rmtree(path)
        else:
            shutil.rmtree(path)
        if os.path.exists(path):
            sys.exit('STOP: still there: ' + rel)
        done += 1
        freed += max(size, 0)
        print('removed %s (%d bytes)' % (rel, size))
    with io.open(os.path.join(EV, 'removal.txt'), 'a', encoding='utf-8', newline='\n') as f:
        f.write('%s removed dirs %d freed bytes %d free bytes now %d\n'
                % (time.strftime('%Y-%m-%d %H:%M:%S'), done, freed, df()))
    print('removed dirs %d, freed %d bytes, free now %d' % (done, freed, df()))


if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else ''
    {'inventory': do_inventory, 'remove-worktrees': do_remove_worktrees, 'remove-dirs': do_remove_dirs}.get(mode, lambda: sys.exit(__doc__))()
