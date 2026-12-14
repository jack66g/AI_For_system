#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""apply_plan.py —— 清理总表的落地执行器（带保护）。

用法:
  python -I -B -X utf8 apply_plan.py <救援根> <plan目录> dry-run|apply

输入: <plan目录>/all-decide.tsv、<救援根>/work/gui-refresh/accept/cleanup-20261214/master/out/
      下的 files.tsv（全量清单）与 hashes.tsv（sha256）。
dry-run: 把将要做的每一件事按执行顺序检查一遍，输出与 apply 相同格式的
         executed 明细与汇总，但不写任何东西、不动任何文件。
apply:   真正执行，写 plan目录/executed.tsv 与 exec-summary.txt。

执行顺序: move → restore → 主克隆内 delete（先打包两份 tar 备份并记 sha256）→
          其余 delete（逐文件，绝不递归删目录）→ 删空目录（只 rmdir 实空目录）。

保护（任何要删/要移的源路径与 move 目标都过同一道守卫）:
  - 规范化后必须仍在救援根之内；不得出现 ..、盘符、绝对路径；
  - 不得落在工单点名保护目录内（work/gui-refresh/accept/ 下 10 个目录）；
  - 不得是 .git 内部（路径中间出现 .git 段）；唯一的例外是裁决 1 点名的
    move 目标 cleanup-20261214/l1/removed-worktrees-backup.tgz；
  - 违反一律拒绝并记入日志。
删除前三重核对: 文件还在、字节数与全量清单一致、sha256 与 hashes.tsv 一致；
不一致跳过并记录。move 完成后复算目标处 sha256 与源一致。
restore: 先把 4 个带本地修改文件的 git diff 存为补丁（确认非空），
再 `git --no-optional-locks -C AIKernel checkout -- <四文件>` 还原到 HEAD，
最后用 git status 校验已干净。不动分支、不提交。
"""

import collections
import csv
import hashlib
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile

ACCEPT = 'work/gui-refresh/accept'
CLEANUP = ACCEPT + '/cleanup-20261214'
MASTER = CLEANUP + '/master'
MAIN_CLONE = 'AIKernel'
PATCH_REL = CLEANUP + '/main-clone-local-mods.patch'
TAR_MAIN = CLEANUP + '/main-clone-untracked-backup.tar'
# 工单点名保护目录（accept 下）；与 merge_lanes.py 保持一致
PROTECTED_DIRS = [
    'archive-cleanup-20261214',
    'archive-cleanup-20261214-review',
    'archive-cleanup-20261214-landing',
    'bin',
    'cleanup-20261214',
    'iso-run-20261214',
    'promo-video-20261214',
    'promo-video-20261214-review',
    'secrets-0012',
    'tree-index-20261214',
]
# 唯一允许落在保护目录内的 move 目标（裁决 1）
TARGET_WHITELIST_PROTECTED = {CLEANUP + '/l1/removed-worktrees-backup.tgz'}


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def norm(rel_path):
    """规范化相对路径（正斜杠）；非法时返回 None。"""
    p = (rel_path or '').replace('\\', '/').strip()
    if not p or p.startswith('/'):
        return None
    if ':' in p:
        return None
    segs = p.split('/')
    if any(s in ('', '.', '..') for s in segs):
        return None
    return '/'.join(segs)


class Executor:
    def __init__(self, root, plan_dir, mode):
        self.root = os.path.realpath(root)
        self.plan_dir = plan_dir
        self.mode = mode           # 'dry-run' | 'apply'
        self.log = []              # (path, action, result, detail)
        self.stat = collections.defaultdict(lambda: [0, 0, 0, 0])  # ok,skip,fail,bytes
        self.errors = 0
        self.done = set()          # delete 阶段已过一遍的路径（防二次扫描）
        self.occupied = set()      # dry-run 里模拟已被 move 占用的目标

    # ---------- 守卫 ----------
    def guard(self, rel_path, kind):   # kind: 'source' | 'target' | 'dir'
        p = norm(rel_path)
        if p is None:
            return None, '路径不规范（绝对/盘符/..）'
        full = os.path.join(self.root, *p.split('/'))
        rp = os.path.realpath(full)
        root_rp = self.root if self.root.endswith(os.sep) else self.root + os.sep
        if rp != self.root and not rp.startswith(root_rp):
            return None, '规范化后逃出救援根'
        segs = p.split('/')
        if kind in ('source', 'dir') and any(s == '.git' for s in segs[:-1]):
            return None, '.git 内部'
        if kind == 'dir' and segs[-1] == '.git':
            return None, '.git 目录本身'
        if kind in ('source', 'dir') and p.startswith(ACCEPT + '/'):
            rest = p[len(ACCEPT) + 1:]
            for d in PROTECTED_DIRS:
                if rest == d or rest.startswith(d + '/'):
                    return None, '保护清单目录内: accept/%s' % d
        if kind == 'target' and p.startswith(ACCEPT + '/') and p not in TARGET_WHITELIST_PROTECTED:
            rest = p[len(ACCEPT) + 1:]
            for d in PROTECTED_DIRS:
                if rest == d or rest.startswith(d + '/'):
                    return None, '保护清单目录内且不在白名单: accept/%s' % d
        return p, ''

    def rec(self, path, action, result, detail, nbytes=0):
        self.log.append((path, action, result, detail))
        i = {'ok': 0, 'skip': 1, 'fail': 2}[result]
        self.stat[action][i] += 1
        self.stat[action][3] += nbytes
        if result == 'fail':
            self.errors += 1

    # ---------- 各阶段 ----------
    def phase_move(self, rows, inv, hashes):
        for p in sorted(rows):
            row = rows[p]
            src, why = self.guard(p, 'source')
            if src is None:
                self.rec(p, 'move', 'fail', '守卫拒绝: ' + why)
                continue
            tgt, why = self.guard(row['target'], 'target')
            if tgt is None:
                self.rec(p, 'move', 'fail', '目标守卫拒绝: ' + why)
                continue
            sp = os.path.join(self.root, *src.split('/'))
            tp = os.path.join(self.root, *tgt.split('/'))
            if not os.path.lexists(sp):
                self.rec(p, 'move', 'skip', '源已不存在')
                continue
            if not os.path.isfile(sp) or os.path.islink(sp):
                self.rec(p, 'move', 'fail', '源不是普通文件')
                continue
            got = os.path.getsize(sp)
            exp = inv.get(src)
            if exp is None:
                self.rec(p, 'move', 'fail', '源不在全量清单')
                continue
            if got != exp:
                self.rec(p, 'move', 'skip', '字节数与清单不符 %d≠%d' % (got, exp))
                continue
            if os.path.isdir(tp) or os.path.isfile(tp) or os.path.lexists(tp):
                self.rec(p, 'move', 'fail', '目标已存在，拒绝覆盖: ' + tgt)
                continue
            if tgt in self.occupied:
                self.rec(p, 'move', 'fail', '目标将被更早的 move 占用: ' + tgt)
                continue
            s = sha256_of(sp)
            parent = os.path.dirname(tp)
            mkparent = not os.path.isdir(parent)
            if self.mode == 'dry-run':
                d = '将 move 到 %s%s（复算 sha256 一致性待 apply）' % (tgt, '；将新建父目录' if mkparent else '')
                self.rec(p, 'move', 'ok', d, got)
                self.occupied.add(tgt)
                continue
            try:
                if mkparent:
                    os.makedirs(parent, exist_ok=True)
                shutil.move(sp, tp)
            except OSError as e:
                self.rec(p, 'move', 'fail', 'move 失败: %s' % e)
                continue
            if sha256_of(tp) != s:
                self.rec(p, 'move', 'fail', '移动后目标处 sha256 与源不一致')
                continue
            self.occupied.add(tgt)
            self.rec(p, 'move', 'ok', 'move → %s; sha256 复算一致' % tgt, got)

    def phase_restore(self, rows, hashes):
        ps = sorted(rows)
        goods = []
        for p in ps:
            src, why = self.guard(p, 'source')
            if src is None or not p.startswith(MAIN_CLONE + '/'):
                self.rec(p, 'restore', 'fail', '守卫拒绝: ' + (why or '不在主克隆内'))
            else:
                goods.append(p)
        if not goods:
            return
        repo = os.path.join(self.root, *MAIN_CLONE.split('/'))
        rel_repo = [p[len(MAIN_CLONE) + 1:] for p in goods]
        try:
            r = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'diff', '--'] + rel_repo,
                               capture_output=True)
        except OSError as e:
            self.rec(goods[0], 'restore', 'fail', 'git diff 起不动: %s' % e)
            return
        diff = r.stdout
        if r.returncode != 0:
            self.rec(goods[0], 'restore', 'fail', 'git diff 失败: ' + r.stderr.decode('utf-8', 'replace')[:200])
            return
        if not diff:
            for p in goods:
                self.rec(p, 'restore', 'skip', 'git diff 为空（无本地改动可存）')
            return
        patch_path = os.path.join(self.root, *PATCH_REL.split('/'))
        if self.mode == 'dry-run':
            for p in goods:
                self.rec(p, 'restore', 'ok', 'diff 非空(%d B)；将写补丁 %s 并 checkout 还原 HEAD' % (len(diff), PATCH_REL))
            return
        os.makedirs(os.path.dirname(patch_path), exist_ok=True)
        with open(patch_path, 'wb') as f:
            f.write(diff)
        if os.path.getsize(patch_path) == 0:
            for p in goods:
                self.rec(p, 'restore', 'fail', '补丁写出来是空的，中止还原')
            return
        r2 = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'checkout', '--'] + rel_repo,
                            capture_output=True)
        if r2.returncode != 0:
            for p in goods:
                self.rec(p, 'restore', 'fail', 'checkout 失败: ' + r2.stderr.decode('utf-8', 'replace')[:200])
            return
        r3 = subprocess.run(['git', '--no-optional-locks', '-C', repo, 'status', '--porcelain', '--'] + rel_repo,
                            capture_output=True)
        dirty = r3.stdout.decode('utf-8', 'replace').strip()
        for p in goods:
            self.rec(p, 'restore', 'skip' if dirty else 'ok',
                     ('补丁 %s(%d B)；' % (PATCH_REL, len(diff))) +
                     ('status 仍不干净，需人查' if dirty else '已还原到 HEAD'))
            if dirty:
                self.errors += 1

    def phase_delete(self, rows, inv, hashes, subset_prefix, do_backup):
        sel = sorted(p for p in rows if rows[p]['action'] == 'delete'
                     and p.startswith(subset_prefix) and p not in self.done)
        verified = []
        for p in sel:
            self.done.add(p)
            src, why = self.guard(p, 'source')
            if src is None:
                self.rec(p, 'delete', 'fail', '守卫拒绝: ' + why)
                continue
            fp = os.path.join(self.root, *src.split('/'))
            if not os.path.lexists(fp):
                self.rec(p, 'delete', 'skip', '已不存在')
                continue
            if not os.path.isfile(fp) or os.path.islink(fp):
                self.rec(p, 'delete', 'fail', '不是普通文件')
                continue
            got = os.path.getsize(fp)
            exp = inv.get(src)
            if exp is None:
                self.rec(p, 'delete', 'fail', '不在全量清单')
                continue
            if got != exp:
                self.rec(p, 'delete', 'skip', '字节数与清单不符 %d≠%d' % (got, exp))
                continue
            s = hashes.get(src)
            if s and sha256_of(fp) != s:
                self.rec(p, 'delete', 'skip', 'sha256 与清单不符，跳过待人核')
                continue
            verified.append((p, fp, got))
        if do_backup and verified:
            total = sum(v[2] for v in verified)
            label = '主克隆内 %d 件 / %d B' % (len(verified), total)
            # 日志里只写相对/代称，不落系统临时目录的真实路径（防家目录形态）
            targets = [(TAR_MAIN, os.path.join(self.root, *TAR_MAIN.split('/'))),
                       ('(系统临时目录)/main-clone-untracked-backup.tar',
                        os.path.join(tempfile.gettempdir(), 'main-clone-untracked-backup.tar'))]
            if self.mode == 'dry-run':
                for label_p, _ in targets:
                    self.rec(label_p, 'backup', 'ok', '将打包 %s' % label, 0)
            else:
                for label_p, name in targets:
                    try:
                        os.makedirs(os.path.dirname(name), exist_ok=True)
                        with tarfile.open(name, 'w', format=tarfile.GNU_FORMAT) as tf:
                            for p, fp, got in verified:
                                tf.add(fp, arcname=p, recursive=False)
                        h = sha256_of(name)
                        self.rec(label_p, 'backup', 'ok', '%s; sha256=%s' % (label, h), os.path.getsize(name))
                    except (OSError, tarfile.TarError) as e:
                        self.rec(label_p, 'backup', 'fail', '打包失败: %s' % e)
                        self.rec(TAR_MAIN, 'delete', 'fail', '备份不齐，本轮不动主克隆文件')
                        return
        for p, fp, got in verified:
            if self.mode == 'dry-run':
                self.rec(p, 'delete', 'ok', '存在、字节与 sha256 均核符；将删除', got)
            else:
                try:
                    os.remove(fp)
                except OSError as e:
                    self.rec(p, 'delete', 'fail', '删除失败: %s' % e)
                    continue
                self.rec(p, 'delete', 'ok', '', got)

    def phase_rmdir(self, plan_dir, final_actions):
        cands = []
        fp = os.path.join(plan_dir, 'empty-dirs-merged.txt')
        if os.path.isfile(fp):
            with open(fp, encoding='utf-8') as f:
                cands = [l.strip().replace('\\', '/') for l in f if l.strip()]
        else:
            cands = self.derive_empty(final_actions)
        cands.sort(key=lambda d: (-d.count('/'), d))
        for d in cands:
            g, why = self.guard(d, 'dir')
            if g is None:
                self.rec(d, 'rmdir', 'fail', '守卫拒绝: ' + why)
                continue
            dp = os.path.join(self.root, *g.split('/'))
            if not os.path.isdir(dp) or os.path.islink(dp):
                self.rec(d, 'rmdir', 'skip', '目录不存在（或非目录）')
                continue
            try:
                if os.listdir(dp):
                    self.rec(d, 'rmdir', 'skip', '目录非空，不删')
                    continue
                if self.mode == 'dry-run':
                    self.rec(d, 'rmdir', 'ok', '将 rmdir 空目录')
                else:
                    os.rmdir(dp)
                    self.rec(d, 'rmdir', 'ok', '')
            except OSError as e:
                self.rec(d, 'rmdir', 'fail', 'rmdir 失败: %s' % e)

    def derive_empty(self, final_actions):
        """无 empty-dirs-merged.txt 时兜底：按总表推算会空壳的目录（最深层优先由调用方排序）。"""
        inv_files = self.inv
        kinds = self.kinds
        parents = set()
        for p in inv_files:
            d = os.path.dirname(p)
            while d:
                parents.add(d)
                nd = os.path.dirname(d)
                if nd == d:
                    break
                d = nd
        dir_files = collections.defaultdict(list)
        dir_subs = collections.defaultdict(set)
        for p in inv_files:
            dir_files[os.path.dirname(p)].append(p)
        for d in parents:
            dd = os.path.dirname(d)
            if dd:
                dir_subs[dd].add(d)
        flag = {}
        for d in sorted(parents, key=lambda x: x.count('/')):
            surv = [q for q in dir_files.get(d, ()) if final_actions.get(q, 'keep') in ('keep', 'restore', 'ask')
                    or q not in final_actions or kinds.get(q) == 'l']
            subs = [s for s in dir_subs.get(d, ()) if not flag.get(s, False)]
            flag[d] = (not surv) and (not subs)
        return sorted(d for d in parents if flag.get(d) and (dir_files.get(d) or dir_subs.get(d)))

    # ---------- 汇总与落盘 ----------
    def render_summary(self, plan_rel):
        out = []
        out.append('mode=%s' % self.mode)
        out.append('plan=%s' % plan_rel)
        acts = ['move', 'restore', 'backup', 'delete', 'rmdir']
        out.append('action\tok\tskip\tfail\tbytes')
        toko = tos = tof = tob = 0
        for a in acts:
            ok, sk, fl, b = self.stat.get(a, (0, 0, 0, 0))
            out.append('%s\t%d\t%d\t%d\t%d' % (a, ok, sk, fl, b))
            toko += ok
            tos += sk
            tof += fl
            tob += b
        ok, sk, fl, b = self.stat.get('ask', (0, 0, 0, 0))
        out.append('ask\t0\t%d\t0\t%d' % (sk, b))
        out.append('total\t%d\t%d\t%d\t%d' % (toko, tos, tof, tob))
        return '\n'.join(out) + '\n'

    def write_logs(self, plan_rel):
        tsv = ''.join('%s\t%s\t%s\t%s\n' % r for r in self.log)
        summary = self.render_summary(plan_rel)
        if self.mode == 'dry-run':
            sys.stdout.write(tsv)
            sys.stdout.write('==== SUMMARY ====\n')
            sys.stdout.write(summary)
        else:
            with open(os.path.join(self.plan_dir, 'executed.tsv'), 'w', encoding='utf-8', newline='\n') as f:
                f.write('path\taction\tresult\tdetail\n')
                f.write(tsv)
            with open(os.path.join(self.plan_dir, 'exec-summary.txt'), 'w', encoding='utf-8', newline='\n') as f:
                f.write(summary)


def main():
    if len(sys.argv) != 4 or sys.argv[3] not in ('dry-run', 'apply'):
        raise SystemExit(__doc__)
    root, plan_dir, mode = sys.argv[1], sys.argv[2], sys.argv[3]
    ex = Executor(root, plan_dir, mode)

    out_dir = os.path.join(ex.root, *MASTER.split('/'), 'out')
    inv, kinds, hashes = {}, {}, {}
    with open(os.path.join(out_dir, 'files.tsv'), encoding='utf-8', newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            inv[row['path']] = int(row['bytes'])
            kinds[row['path']] = row['kind']
    with open(os.path.join(out_dir, 'hashes.tsv'), encoding='utf-8', newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            hashes[row['path']] = row['sha256']
    ex.inv = inv
    ex.kinds = kinds

    rows = {}
    with open(os.path.join(plan_dir, 'all-decide.tsv'), encoding='utf-8', newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            p = row['path']
            if p not in inv:
                ex.rec(p, row['action'], 'fail', '总表路径不在全量清单')
                continue
            rows[p] = dict(row)
    for p, row in rows.items():
        if row['action'] == 'move' and not row['target']:
            ex.rec(p, 'move', 'fail', 'move 行没有目标')
            row['action'] = 'invalid'
        if kinds.get(p) == 'l' and row['action'] in ('delete', 'move', 'restore'):
            ex.rec(p, row['action'], 'fail', '链接不许删移')
            row['action'] = 'invalid'

    moves = {p: r for p, r in rows.items() if r['action'] == 'move'}
    restores = {p: r for p, r in rows.items() if r['action'] == 'restore'}
    deletes = {p: r for p, r in rows.items() if r['action'] == 'delete'}
    asks = {p: r for p, r in rows.items() if r['action'] == 'ask'}

    ex.phase_move(moves, inv, hashes)
    ex.phase_restore(restores, hashes)
    ex.phase_delete(deletes, inv, hashes, MAIN_CLONE + '/', do_backup=True)
    ex.phase_delete(deletes, inv, hashes, '', do_backup=False)
    for p in sorted(asks):
        ex.rec(p, 'ask', 'skip', '待用户裁决，不动', inv.get(p, 0))
    ex.phase_rmdir(plan_dir, {p: r['action'] for p, r in rows.items()})

    plan_rel = os.path.relpath(plan_dir, ex.root).replace('\\', '/')
    ex.write_logs(plan_rel)
    skip_total = sum(v[1] for v in ex.stat.values())
    if mode == 'dry-run':
        sys.stderr.write('dry-run 完成: fail=%d skip=%d\n' % (ex.errors, skip_total))
    else:
        sys.stderr.write('apply 完成: fail=%d\n' % ex.errors)
    return 1 if ex.errors else 0


if __name__ == '__main__':
    sys.exit(main())
