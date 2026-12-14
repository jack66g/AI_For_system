#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""merge_lanes.py —— 合并各清理判定路的 decide.tsv 为总表，套用验收负责人裁决，做机械核对。

用法:
  python -I -B -X utf8 merge_lanes.py <救援根> [--lanes 路1,路2,...] [--auto-ready]

路的选择:
  默认合并常量 READY_LANES 里的五路（本工单已回来的路）。
  --lanes      显式指定路名列表（逗号分隔，目录名）。
  --auto-ready 自动纳入 lanes/ 下同时存在 decide.tsv 与 coverage.txt 的所有路
               （等工单点名的 B/C/E/F 全部回来后，用这个参数重跑即可）。

输出（只写 master/out/plan/ 下的新文件，不改动任何既有文件）:
  all-decide.tsv        总表：path,action,reason,evidence,target,lane（按 path 排序）
  amendments.tsv        验收裁决逐条落行：pattern,set_action,set_target,note
  keep-destinations.tsv 每一件 keep 的去向（move 目标或 原地）
  links.tsv             全部 kind=l 链接与最终处置（不删不移）
  uncovered-pending.tsv 尚未覆盖（等未回路）的 kind=f 清单
  conflicts.tsv         move 冲突与异常
  empty-dirs-computed.txt  按总表推算「删完之后变成空壳」的目录
  empty-dirs-merged.txt    各路 empty-dirs.txt 并上推算结果
  plan-report.md        合并报告（含四项机械核对结果）

裁决（验收负责人 2026-12-14 工单）固定写在本脚本 AMENDMENTS 段，重跑自动重套。
本脚本只读各路判定与全量清单，不删除、不移动、不改任何已有文件。
所有落盘文本 LF、无 BOM、以换行收尾。
"""

import argparse
import collections
import csv
import os
import sys

ACCEPT = 'work/gui-refresh/accept'
CLEANUP = ACCEPT + '/cleanup-20261214'
MASTER = CLEANUP + '/master'
LANES_DIR = CLEANUP + '/lanes'
PLAN_DIR = MASTER + '/out/plan'

# 工单点名保护：任何路都不判、合并后原样保留（除裁决 1 点名的挪动目标外）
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

READY_LANES = ['G-artifacts', 'H-repos', 'D-design-ws', 'A1-gov07', 'A2-gov']
C_LEAD_LANE = 'C-lead'

# 裁决涉及的前缀与路径（均相对救援根，正斜杠）
TGZ_OLD = 'artifacts/candidates/final-20261214/l1-removed-worktrees-20261214/removed-worktrees-backup.tgz'
TGZ_NEW = CLEANUP + '/l1/removed-worktrees-backup.tgz'
RESTORE_FILES = [
    'AIKernel/docs/architecture/ai-runtime/occ-protocol-v0.md',
    'AIKernel/docs/architecture/desktop/canvas-protocol-v0.md',
    'AIKernel/docs/architecture/desktop/component-contract.md',
    'AIKernel/docs/plans/gui/README.md',
]
RUNBOOK_OLD = ACCEPT + '/gov07-landing-prep/landing-runbook.md'
RUNBOOK_NEW = ACCEPT + '/runbooks/landing-runbook.md'
PREP_TOOLS_PREFIX = ACCEPT + '/gov07-landing-prep/tools/'
TL_PREFIX = ACCEPT + '/_verify/lead-gov-landing/tools-landing/'
PREP_TOOLS = [
    'apply_lines.py', 'assemble_batch.py', 'assemble_round.py', 'commit_step7.py',
    'legacy_drafts_to_std.py', 'lib_common.py', 'make_rewrites.py', 'verify_landed.py',
]
C1_PREFIX = ACCEPT + '/gov07-landing-exec/archive-c1/'
MK_PREFIX = ACCEPT + '/mk/'
# 裁决 7：A2 两件 move 的落点（A2-gov/report.md「move 清单」给出的建议名）
A2_MOVE_TARGETS = {
    ACCEPT + '/taskbook-move-prep/lead-rulings-20261213.md':
        ACCEPT + '/records/taskbook-move-prep-lead-rulings-20261213.md',
    ACCEPT + '/gov04-H-followup/figures-17-check.md':
        ACCEPT + '/records/gov04-H-figures-17-check.md',
}

# 通用 keep 归位规则（工单：keep 不留任务目录；_COMMON 目标布局）
GENERIC_KEEP_DIRS = {'record': ACCEPT + '/records', 'tool': ACCEPT + '/tools',
                     'deliverable': ACCEPT + '/deliverables'}


def read_tsv(path, expect=None):
    rows = []
    with open(path, encoding='utf-8', newline='') as f:
        rd = csv.reader(f, delimiter='\t')
        header = next(rd)
        if expect is not None and header != expect:
            raise SystemExit('表头不符: %s -> %r (期望 %r)' % (rel(path), header, expect))
        for r in rd:
            if not r or all(x == '' for x in r):
                continue
            rows.append(r)
    return header, rows


def clean(text):
    """TSV 字段卫生：去掉制表与换行。"""
    return (text or '').replace('\t', ' ').replace('\r', ' ').replace('\n', ' ').strip()


def rel(p):
    """仅用于报错信息：显示相对样式，不外泄绝对位置。"""
    return p.replace('\\', '/')


def is_protected(path):
    if path.startswith(ACCEPT + '/'):
        rest = path[len(ACCEPT) + 1:]
        for d in PROTECTED_DIRS:
            if rest == d or rest.startswith(d + '/'):
                return True
    return False


def sha256_of(path):
    import hashlib
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('root')
    ap.add_argument('--lanes', default=None)
    ap.add_argument('--auto-ready', action='store_true')
    args = ap.parse_args()
    root = os.path.realpath(args.root)
    if not os.path.isdir(os.path.join(root, 'work', 'gui-refresh', 'accept')):
        raise SystemExit('救援根不对：找不到 work/gui-refresh/accept')

    out = os.path.join(root, *PLAN_DIR.split('/'))
    os.makedirs(out, exist_ok=True)

    # ---- 选路 ----
    if args.lanes:
        lanes = [x.strip() for x in args.lanes.split(',') if x.strip()]
    elif args.auto_ready:
        lanes = []
        for name in sorted(os.listdir(os.path.join(root, *LANES_DIR.split('/')))):
            d = os.path.join(root, *LANES_DIR.split('/'), name)
            if os.path.isfile(os.path.join(d, 'decide.tsv')) and os.path.isfile(os.path.join(d, 'coverage.txt')):
                lanes.append(name)
        if C_LEAD_LANE in lanes:
            lanes.remove(C_LEAD_LANE)  # mk 子树按裁决 8 优先取 C-lead，其余行等并入正式清单
    else:
        lanes = list(READY_LANES)

    # ---- 全量清单 ----
    files = {}   # path -> bytes
    kinds = {}   # path -> kind
    with open(os.path.join(root, *MASTER.split('/'), 'out', 'files.tsv'), encoding='utf-8', newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            files[row['path']] = int(row['bytes'])
            kinds[row['path']] = row['kind']
    shas = {}
    with open(os.path.join(root, *MASTER.split('/'), 'out', 'hashes.tsv'), encoding='utf-8', newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            shas[row['path']] = row['sha256']

    errors = []

    # ---- 读各路判定 ----
    lane_rows = collections.defaultdict(list)   # path -> list of (lane, dict)
    lane_names = []
    for ln in lanes:
        p = os.path.join(root, *LANES_DIR.split('/'), ln, 'decide.tsv')
        if not os.path.isfile(p):
            errors.append('缺判定表: %s' % ln)
            continue
        lane_names.append(ln)
        hdr, rows = read_tsv(p, ['path', 'action', 'reason', 'evidence', 'target'])
        for r in rows:
            d = dict(zip(hdr, r + [''] * (len(hdr) - len(r))))
            path = d['path'].strip()
            if path not in files:
                errors.append('%s: 判定表里的路径不在全量清单: %s' % (ln, path))
                continue
            lane_rows[path].append((ln, d))
    dup_multi = sorted(p for p, v in lane_rows.items() if len(v) > 1)
    for p in dup_multi:
        errors.append('同一文件多行（跨路重叠）: %s -> %s' % (p, [x[0] for x in lane_rows[p]]))

    final = {}   # path -> dict(action,reason,evidence,target,lane)
    for path, entries in lane_rows.items():
        if len(entries) != 1:
            continue
        ln, d = entries[0]
        final[path] = dict(action=d['action'], reason=d['reason'],
                           evidence=clean(d['evidence']), target=clean(d['target']).replace('\\', '/'),
                           lane=ln)

    amendments = []   # (pattern, set_action, set_target, note)

    def setrow(path, action=None, target=None, note=''):
        row = final.get(path)
        if row is None:
            errors.append('裁决对象不在判定表内: %s (%s)' % (path, note))
            return None
        if action:
            row['action'] = action
        if target is not None:
            row['target'] = target
        if note:
            row['evidence'] = (row['evidence'] + '; ' if row['evidence'] else '') + note
        row['lane'] = row['lane'] + '+adjudication'
        return row

    # ---- 裁决 1：工作树移除备份 tgz 挪进清理台账 l1/ ----
    if TGZ_OLD in final:
        setrow(TGZ_OLD, 'move', TGZ_NEW, '裁决1: 工作树移除备份归清理台账，原目录清空后删')
    amendments.append((TGZ_OLD, 'move', TGZ_NEW, '裁决1: 移除备份 tgz 归 cleanup-20261214/l1/'))

    # ---- 裁决 2：主克隆 4 个带本地修改的跟踪文件 → restore ----
    for p in RESTORE_FILES:
        setrow(p, 'restore', '', '裁决2: 先存本地改动补丁到 cleanup-20261214/main-clone-local-mods.patch，再 git checkout -- 还原 HEAD')
        amendments.append((p, 'restore', '', '裁决2: 主克隆跟踪文件还原到 HEAD（先出补丁）'))

    # ---- 裁决 3：落地手册 → runbooks ----
    setrow(RUNBOOK_OLD, 'move', RUNBOOK_NEW, '裁决3: 落地手册进 runbooks/')
    amendments.append((RUNBOOK_OLD, 'move', RUNBOOK_NEW, '裁决3: landing-runbook.md 进 accept/runbooks/'))

    # ---- 裁决 4：gov07-landing-prep/tools 8 件与 tools-landing 逐件比内容 ----
    tl_by_sha = collections.defaultdict(list)
    tl_by_base = collections.defaultdict(list)
    for p in shas:
        if p.startswith(TL_PREFIX) and p != TL_PREFIX.rstrip('/'):
            tl_by_sha[shas[p]].append(p)
            tl_by_base[p.rsplit('/', 1)[-1]].append(p)
    n4_del = n4_move = 0
    for name in PREP_TOOLS:
        src = PREP_TOOLS_PREFIX + name
        row = final.get(src)
        if row is None or row['action'] != 'keep':
            errors.append('裁决4: 预期 keep 的配套工具缺失或非 keep: %s (现状 %s)' %
                          (src, '无' if row is None else row['action']))
            continue
        s = shas.get(src, '')
        same = [q for q in tl_by_sha.get(s, []) if s]  # 同内容（含同名同内容）
        if same:
            other = sorted(same)[0]
            setrow(src, 'delete', '', '裁决4: 与 tools-landing 既有件逐字节相同（dup-kept）: %s' % other)
            amendments.append((src, 'delete', '', '裁决4: 与 %s 同内容，改判 delete dup-kept' % other))
            n4_del += 1
        else:
            tgt = ACCEPT + '/tools/landing/' + name
            setrow(src, 'move', tgt, '裁决4: tools-landing 无同名同内容件，落地工具链归 tools/landing/')
            amendments.append((src, 'move', tgt, '裁决4: tools-landing 无同名同内容件，move 到 tools/landing/'))
            n4_move += 1

    # ---- 裁决 5：gov07-landing-exec/archive-c1 keep 5 件 → records/retired-c1/ ----
    n5 = 0
    for p in sorted(final):
        if not p.startswith(C1_PREFIX):
            continue
        row = final[p]
        if row['action'] == 'keep':
            tgt = ACCEPT + '/records/retired-c1/' + p[len(C1_PREFIX):]
            setrow(p, 'move', tgt, '裁决5: 收尾 C1 退归档正本留 records/retired-c1/（待办销号后随目录删）')
            amendments.append((p, 'move', tgt, '裁决5: archive-c1 keep 件 → records/retired-c1/'))
            n5 += 1

    # ---- 裁决 6：A2 keep record 的全部 → records/gov-pending/<去前缀> ----
    n6 = 0
    for p in sorted(final):
        row = final[p]
        if row['lane'] == 'A2-gov' and row['action'] == 'keep' and row['reason'] == 'record' \
                and not is_protected(p) and not p.startswith(MK_PREFIX):
            tgt = ACCEPT + '/records/gov-pending/' + p[len(ACCEPT) + 1:]
            setrow(p, 'move', tgt, '裁决6: GOV-06/08..12 待用备料集中 records/gov-pending/（保留层级）')
            amendments.append((p, 'move', tgt, '裁决6: A2 keep record → records/gov-pending/'))
            n6 += 1

    # ---- 裁决 7：A2 move 2 件 → records/<建议名>（正斜杠完整相对路径） ----
    n7 = 0
    for p in sorted(final):
        row = final[p]
        if row['lane'] == 'A2-gov' and row['action'] == 'move':
            if p in A2_MOVE_TARGETS:
                tgt = A2_MOVE_TARGETS[p]
            elif row['target']:
                tgt = row['target'].replace('\\', '/')
            else:
                errors.append('裁决7: A2 出现未知 move 且无建议落点，需人裁: %s' % p)
                continue
            setrow(p, 'move', tgt, '裁决7: 目标统一为正斜杠完整相对路径')
            amendments.append((p, 'move', tgt, '裁决7: A2 move 件目标落 records/'))
            n7 += 1

    # ---- 裁决 8：accept/mk/ 整体 keep(tool)，落 tools/mk/；若 C-lead 有逐件判定则取它的 ----
    mk_override = {}
    p_cl = os.path.join(root, *LANES_DIR.split('/'), C_LEAD_LANE, 'decide.tsv')
    if os.path.isfile(p_cl):
        try:
            hdr, rows = read_tsv(p_cl)
            for r in rows:
                d = dict(zip(hdr, r + [''] * (len(hdr) - len(r))))
                if d['path'].strip().startswith(MK_PREFIX):
                    mk_override[d['path'].strip()] = d
        except Exception:
            mk_override = {}  # C-lead 表未定稿/在写时按无逐件判定处理
    n8 = 0
    for p in sorted(final):
        if not p.startswith(MK_PREFIX):
            continue
        under = p[len(MK_PREFIX):]
        if '/' in under:
            tgt = ACCEPT + '/tools/mk/' + under  # 嵌套件保层级，避免同名压平互撞
        else:
            tgt = ACCEPT + '/tools/mk/' + under
        if p in mk_override:
            d = mk_override[p]
            row = final[p]
            row.update(action=d['action'], reason=d['reason'], evidence=clean(d['evidence']),
                       target=clean(d['target']).replace('\\', '/'), lane=C_LEAD_LANE + '+mk-裁决8')
            if row['action'] == 'keep' and not row['target']:
                row['target'] = tgt
            amendments.append((p, row['action'], row['target'], '裁决8: 取 C-lead 逐件判定'))
        else:
            setrow(p, 'keep', '', '裁决8: mk 系落地工具集（land_sets.sh 引用 commit_batch.py），归 tools/mk/')
            final[p]['action'] = 'keep'
            final[p]['reason'] = 'tool'
            final[p]['target'] = tgt
            amendments.append((p, 'keep', tgt, '裁决8: mk/* keep(tool) → tools/mk/（嵌套件保层级）'))
        n8 += 1

    # ---- 保护覆盖：任何路误判到保护目录的，一律 keep(protected) ----
    n_prot_over = 0
    for p, row in final.items():
        if is_protected(p):
            if not (row['action'] == 'keep' and row['reason'] == 'protected'):
                orig = '%s/%s' % (row['action'], row['reason'])
                row.update(action='keep', reason='protected', target='', lane=row['lane'] + '+protect')
                row['evidence'] = '工单点名保护(原判 %s)' % orig
                n_prot_over += 1

    # ---- 链接规范化：kind=l 一律不删不移 ----
    n_link_norm = 0
    for p, row in final.items():
        if kinds.get(p) == 'l' and not is_protected(p):
            orig = '%s/%s' % (row['action'], row['reason'])
            row.update(action='keep', reason='link', target='')
            row['evidence'] = ((row['evidence'] + '; ') if row['evidence'] else '') + '链接不删不移(原判 %s)' % orig
            if orig.split('/')[0] != 'keep':
                n_link_norm += 1

    # ---- 通用 keep 归位规则（accept 内、非保护；record/tool/deliverable 三类） ----
    keep_dest = {}   # path -> 目标或 '(原地)'
    n_generic = 0
    for p in sorted(final):
        row = final[p]
        if row['action'] != 'keep' or is_protected(p):
            continue
        if kinds.get(p) == 'l':
            keep_dest[p] = '(原地链接)'
            continue
        if p.startswith(ACCEPT + '/') and row['reason'] in GENERIC_KEEP_DIRS:
            if row['reason'] == 'record' and 'runbook' in p.rsplit('/', 1)[-1].lower():
                tgt = ACCEPT + '/runbooks/' + p.rsplit('/', 1)[-1]
            else:
                tgt = GENERIC_KEEP_DIRS[row['reason']] + '/' + p[len(ACCEPT) + 1:]
            if tgt == p:
                keep_dest[p] = '(已在目标位)'
                continue
            row['action'] = 'move'
            row['target'] = tgt
            row['evidence'] = ((row['evidence'] + '; ') if row['evidence'] else '') + \
                '通用规则: keep 归位到目标布局（原任务目录不留存）'
            keep_dest[p] = tgt
            n_generic += 1
        else:
            keep_dest[p] = '(原地)'

    # ---- 补行：保护清单内缺失的文件、以及未出现在任何路的链接 ----
    n_add_prot = n_add_link = 0
    for p in files:
        if is_protected(p) and p not in final:
            final[p] = dict(action='keep', reason='protected', evidence='工单点名保护（未被判，补行）',
                            target='', lane='merge')
            keep_dest[p] = '(保护原地)'
            n_add_prot += 1
    for p in files:
        if kinds[p] == 'l' and p not in final and not is_protected(p):
            final[p] = dict(action='keep', reason='link', evidence='链接不删不移（补行）', target='', lane='merge')
            keep_dest[p] = '(原地链接)'
            n_add_link += 1

    # ---- 覆盖核对 ----
    n_f = sum(1 for k in kinds.values() if k == 'f')
    n_l = sum(1 for k in kinds.values() if k == 'l')
    in_table_f = sum(1 for p in final if kinds.get(p) == 'f')
    uncovered = sorted(p for p, k in kinds.items() if k == 'f' and p not in final)
    unc_groups = collections.Counter()
    for p in uncovered:
        parts = p.split('/')
        if p.startswith(ACCEPT + '/') and len(parts) > 3:
            g = '/'.join(parts[:4])
        elif len(parts) >= 2:
            g = '/'.join(parts[:2])
        else:
            g = parts[0]
        unc_groups[g] += 1
    # 未覆盖归路（按 lane-sets 的目录名单猜，供人核）
    guess = {}
    for name in ('A1', 'A2', 'B', 'C'):
        fp = os.path.join(root, *MASTER.split('/'), 'out', 'lane-sets', name + '.txt')
        if os.path.isfile(fp):
            with open(fp, encoding='utf-8') as f:
                guess[name] = set(l.strip() for l in f if l.strip())

    def guess_lane(p):
        if p.startswith(ACCEPT + '/'):
            top = p[len(ACCEPT) + 1:].split('/')[0]
            for name in ('B', 'C', 'A1', 'A2'):
                if top in guess.get(name, ()):
                    return {'B': 'B-design', 'C': 'C-lead', 'A1': 'A1-gov07', 'A2': 'A2-gov'}[name]
            return '?'
        if p.startswith('docs/') or p.startswith('work/governance/'):
            return 'E-docs-gov?'
        if p.startswith('archive') or p.startswith('attic') or p.startswith('artifacts/archive'):
            return 'F-archive?'
        return '?'

    # ---- move 冲突核对 ----
    conflicts = []   # (type, path, detail)
    by_target = collections.defaultdict(list)
    for p, row in final.items():
        if row['action'] == 'move' and row['target']:
            by_target[row['target']].append(p)
    for tgt, srcs in sorted(by_target.items()):
        if len(srcs) > 1:
            conflicts.append(('target-dup', tgt, '多源同目标: %s' % '; '.join(sorted(srcs))))
    n_dupconv = 0
    for p in sorted(final):
        row = final[p]
        if row['action'] != 'move' or not row['target']:
            continue
        q = row['target']
        if q in files:
            if shas.get(p) and shas.get(q) and shas[p] == shas[q]:
                row.update(action='delete', reason='dup-kept', target='', lane=row['lane'] + '+dupconv')
                row['evidence'] = '与目标处既有件逐字节相同: %s (sha 前12 %s)' % (q, shas[p][:12])
                conflicts.append(('target-same-content', p, '目标 %s 已有同内容件，改判 delete dup-kept' % q))
                n_dupconv += 1
            else:
                row.update(action='keep', target='', lane=row['lane'] + '+conflict')
                row['evidence'] = ((row['evidence'] + '; ') if row['evidence'] else '') + \
                    '冲突: move 目标 %s 已被占用且内容不同，留原地待裁决' % q
                conflicts.append(('target-exists-diff', p, '目标 %s 已有不同内容件，保留原地' % q))
                keep_dest[p] = '(冲突留原地)'

    # ---- 空壳目录推算（delete/move 移出文件后；链接与未判文件都算幸存） ----
    parent_dirs = set()
    for p in files:
        d = os.path.dirname(p.replace('\\', '/'))
        while d:
            parent_dirs.add(d)
            nd = os.path.dirname(d)
            if nd == d:
                break
            d = nd
    dir_files = collections.defaultdict(list)
    dir_subs = collections.defaultdict(set)
    for p in files:
        d = os.path.dirname(p)
        dir_files[d].append(p)
    for d in parent_dirs:
        dd = os.path.dirname(d)
        if dd:
            dir_subs[dd].add(d)

    def survives_file(p):
        row = final.get(p)
        if row is None:
            return True  # 未判（未回路）＝幸存
        if kinds.get(p) == 'l':
            return True  # 链接不删不移
        return row['action'] in ('keep', 'restore', 'ask')

    empty_flag = {}
    for d in sorted(parent_dirs, key=lambda x: x.count('/')):
        survivors = [q for q in dir_files.get(d, ()) if survives_file(q)]
        subs_ok = [s for s in dir_subs.get(d, ()) if not empty_flag.get(s, False)]
        empty_flag[d] = (not survivors) and (not subs_ok)
    # 「删完会空」＝判空且清单里确有它的条目（文件或子目录）；现在就空的目录不在此列
    will_empty = sorted(d for d in parent_dirs
                        if empty_flag.get(d) and (dir_files.get(d) or dir_subs.get(d)))
    # 内含 .git 内部的目录本轮不会真正移除（清单不含 .git 内部），列出供审
    git_dirs = set()
    fp_dirs = os.path.join(root, *MASTER.split('/'), 'out', 'dirs.tsv')
    if os.path.isfile(fp_dirs):
        with open(fp_dirs, encoding='utf-8', newline='') as f:
            for row in csv.DictReader(f, delimiter='\t'):
                if row.get('git') == '1':
                    git_dirs.add(row['path'])
    git_blocked = []
    if git_dirs:
        ancestors = set()
        for g in git_dirs:
            parts = g.split('/')
            for i in range(1, len(parts)):
                ancestors.add('/'.join(parts[:i]))
        git_blocked = [d for d in will_empty if d in ancestors]
    will_empty_set = set(will_empty)
    # 守恒检查：keep/restore/ask 的文件不许落进空壳目录
    for p, row in final.items():
        if row['action'] in ('keep', 'restore', 'ask'):
            d = os.path.dirname(p)
            if d in will_empty_set:
                errors.append('矛盾: %s 判 %s 却位于推算空壳目录 %s' % (p, row['action'], d))
    # move 目标落进空壳目录（执行顺序 move 在前、rmdir 只删真空，实际安全；列出供审）
    for p, row in final.items():
        if row['action'] == 'move' and row['target']:
            d = os.path.dirname(row['target'])
            if d in will_empty_set:
                conflicts.append(('target-in-emptied', p, 'move 目标 %s 位于将被清空的目录（执行顺序保证安全，请审）' % row['target']))

    # ---- 各路 empty-dirs.txt 合并（.git 内部的条目不进执行范围，单独计数） ----
    lane_empty = set()
    n_lane_empty_git = 0
    for ln in lane_names:
        fp = os.path.join(root, *LANES_DIR.split('/'), ln, 'empty-dirs.txt')
        if os.path.isfile(fp):
            with open(fp, encoding='utf-8') as f:
                for line in f:
                    line = line.strip().replace('\\', '/')
                    if not line:
                        continue
                    segs = line.split('/')
                    if any(s == '.git' for s in segs):
                        n_lane_empty_git += 1
                        continue
                    lane_empty.add(line)
    merged_empty = sorted(lane_empty | set(will_empty))

    # ---- 落盘 ----
    def wtext(name, text):
        with open(os.path.join(out, name), 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)

    rows_out = sorted(final.items())
    buf = ['path\taction\treason\tevidence\ttarget\tlane\n']
    for p, row in rows_out:
        buf.append('%s\t%s\t%s\t%s\t%s\t%s\n' % (p, row['action'], row['reason'],
                                                 clean(row['evidence']), row['target'], row['lane']))
    wtext('all-decide.tsv', ''.join(buf))

    buf = ['pattern\tset_action\tset_target\tnote\n']
    for a in sorted(amendments):
        buf.append('%s\t%s\t%s\t%s\n' % (a[0], a[1], a[2], clean(a[3])))
    wtext('amendments.tsv', ''.join(buf))

    buf = ['path\tfinal_action\treason\tdestination\tlane\n']
    for p in sorted(keep_dest):
        row = final[p]
        buf.append('%s\t%s\t%s\t%s\t%s\n' % (p, row['action'], row['reason'], keep_dest[p], row['lane']))
    wtext('keep-destinations.tsv', ''.join(buf))

    buf = ['path\tfinal_action\treason\tnote\n']
    for p in sorted(p for p in files if kinds[p] == 'l'):
        row = final.get(p)
        if row:
            buf.append('%s\t%s\t%s\t\n' % (p, row['action'], row['reason']))
        else:
            buf.append('%s\t%s\t%s\t保护清单内链接\n' % (p, 'keep', 'protected' if is_protected(p) else 'link'))
    wtext('links.tsv', ''.join(buf))

    buf = ['path\tguess_lane\n']
    for p in uncovered:
        buf.append('%s\t%s\n' % (p, guess_lane(p)))
    wtext('uncovered-pending.tsv', ''.join(buf))

    buf = ['type\tpath\tdetail\n']
    for c in sorted(conflicts):
        buf.append('%s\t%s\t%s\n' % (c[0], c[1], clean(c[2])))
    wtext('conflicts.tsv', ''.join(buf))

    wtext('empty-dirs-computed.txt', ''.join(d + '\n' for d in will_empty))
    wtext('empty-dirs-merged.txt', ''.join(d + '\n' for d in merged_empty))

    # ---- 统计与报告 ----
    stat = collections.defaultdict(lambda: [0, 0])
    for p, row in final.items():
        if kinds.get(p) != 'f':
            continue
        stat[row['action']][0] += 1
        stat[row['action']][1] += files[p]
    dest_stat = collections.defaultdict(lambda: [0, 0])
    for p, t in keep_dest.items():
        if t.startswith('('):
            key = t.strip('()')
        else:
            key = '-> ' + '/'.join(t.split('/')[:4]) + '/…'
        dest_stat[key][0] += 1
        dest_stat[key][1] += files[p]

    # 未覆盖区域猜路汇总
    unc_lane = collections.Counter()
    for p in uncovered:
        unc_lane[guess_lane(p)] += 1

    L = []
    L.append('# 合并报告（merge_lanes）\n')
    L.append('日期：2026-12-14。只合并不执行；本报告所有路径相对救援根。\n')
    L.append('参与合并的路：%s\n' % '、'.join(lane_names))
    if errors:
        L.append('**严重问题 %d 条（见下），合并结果不可执行**\n' % len(errors))
    L.append('')
    L.append('## 总表（all-decide.tsv）\n')
    L.append('| action | kind=f 件数 | 字节 |')
    L.append('| --- | --- | --- |')
    tot_n = tot_b = 0
    for a in ('keep', 'delete', 'move', 'restore', 'ask'):
        n, b = stat.get(a, (0, 0))
        L.append('| %s | %d | %d |' % (a, n, b))
        tot_n += n
        tot_b += b
    L.append('| 合计 | %d | %d |' % (tot_n, tot_b))
    L.append('')
    L.append('## 裁决套用情况\n')
    L.append('- 裁决1 tgz 挪 l1/：1 行（原目录随空壳清理）。')
    L.append('- 裁决2 restore：4 行（补丁 → main-clone-local-mods.patch，再 checkout）。')
    L.append('- 裁决3 landing-runbook → runbooks/：1 行。')
    L.append('- 裁决4 prep/tools 8 件：与 tools-landing 比内容——同内容改 delete %d 件、move tools/landing/ %d 件。' % (n4_del, n4_move))
    L.append('- 裁决5 archive-c1 keep → records/retired-c1/：%d 件。' % n5)
    L.append('- 裁决6 A2 keep record → records/gov-pending/（保层级）：%d 件。' % n6)
    L.append('- 裁决7 A2 move → records/ 建议名：%d 件。' % n7)
    L.append('- 裁决8 mk/* → keep(tool)、经通用归位规则落为 move 到 tools/mk/：%d 件'
             '（C-lead 逐件判定 %d 条；嵌套 2 件保层级防同名压平互撞）。'
             % (n8, len(mk_override)))
    L.append('- 通用 keep 归位规则（record→records/、tool→tools/、deliverable→deliverables/、'
             '含 runbook 的 record→runbooks/；保护与仓内件原地）：本轮改判 move %d 件'
             '——五路的 accept 内 keep 已全部被裁决覆盖，规则主要供未回路并入后使用。' % n_generic)
    L.append('- 保护覆盖：误判进保护目录改回 keep %d 行；补 keep(protected) 行 %d 条（保护清单内 kind=f 共 %d）。'
             % (n_prot_over, n_add_prot, sum(1 for p in files if is_protected(p) and kinds[p] == 'f')))
    L.append('- 链接规范化：kind=l 共 %d 条全部 keep/link（原判非 keep 被改 %d 条；补行 %d 条）。'
             % (n_l, n_link_norm, n_add_link))
    L.append('')
    L.append('## keep 去向分布（逐件见 keep-destinations.tsv）\n')
    L.append('| 去向 | 件数 | 字节 |')
    L.append('| --- | --- | --- |')
    for k, (n, b) in sorted(dest_stat.items(), key=lambda x: -x[1][0]):
        L.append('| %s | %d | %d |' % (k, n, b))
    L.append('')
    L.append('## 机械核对\n')
    L.append('1. 覆盖：全量 kind=f %d；总表内 kind=f %d（含保护补行）；未覆盖 %d（等未回路，逐件见 '
             'uncovered-pending.tsv，猜路分布 %s）。同一文件多行（跨路重叠）：%d。'
             % (n_f, in_table_f, len(uncovered), dict(unc_lane), len(dup_multi)))
    L.append('2. 父子/空壳：推算「删完变空壳」目录 %d 个（empty-dirs-computed.txt，其中 %d 个因内含 .git '
             '内部本轮不会被真正移除，执行时记 skip）；各路 empty-dirs.txt 合并 %d 条'
             '（另有 %d 条位于 .git 内部，按工单不纳入执行范围，未并入）；并集 %d 条'
             '（empty-dirs-merged.txt）。执行器逐文件删、目录只 rmdir 且须实空。'
             % (len(will_empty), len(git_blocked), len(lane_empty), n_lane_empty_git, len(merged_empty)))
    L.append('3. move 冲突：同目标多源 %d；目标被占同内容改 delete(dup-kept) %d；目标被占内容不同留原地 %d；'
             '目标落入将空目录 %d（move 在删前执行、rmdir 只删真空，实际安全）。'
             % (sum(1 for c in conflicts if c[0] == 'target-dup'), n_dupconv,
                sum(1 for c in conflicts if c[0] == 'target-exists-diff'),
                sum(1 for c in conflicts if c[0] == 'target-in-emptied')))
    L.append('4. 链接：%d 条不删不移，逐条见 links.tsv。' % n_l)
    L.append('')
    if conflicts:
        L.append('## 冲突清单（conflicts.tsv）\n')
        cnt = collections.Counter(c[0] for c in conflicts)
        for k, v in sorted(cnt.items()):
            L.append('- %s：%d 条' % (k, v))
        L.append('')
    if errors:
        L.append('## 严重问题（必须清零后才能出可执行计划）\n')
        for e in errors[:50]:
            L.append('- %s' % e)
        if len(errors) > 50:
            L.append('- …另有 %d 条' % (len(errors) - 50))
        L.append('')
    L.append('## 说明与边界\n')
    L.append('- 未回路（B-design、C-lead、E-docs-gov、F-archive）的判定未并入；其 decide.tsv 即使已在盘上'
             '也不读（可能仍在写），等工单通知后用 --auto-ready 或 --lanes 重跑。')
    L.append('- 未覆盖文件一律按幸存处理（不影响空壳推算的安全性）。')
    L.append('- move 的执行顺序在 delete 之前；空目录只 rmdir 不递归。')
    wtext('plan-report.md', ''.join(x + '\n' for x in L))

    # 控制台摘要（不落盘绝对路径）
    print('lanes=%s' % ','.join(lane_names))
    print('all-decide rows=%d (f=%d) uncovered_f=%d dup_multi=%d conflicts=%d will_empty=%d lane_empty=%d errors=%d'
          % (len(final), in_table_f, len(uncovered), len(dup_multi), len(conflicts), len(will_empty),
             len(lane_empty), len(errors)))
    for a in ('keep', 'delete', 'move', 'restore', 'ask'):
        n, b = stat.get(a, (0, 0))
        print('%s\t%d\t%d' % (a, n, b))
    if errors:
        for e in errors[:20]:
            print('ERROR: %s' % e, file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
