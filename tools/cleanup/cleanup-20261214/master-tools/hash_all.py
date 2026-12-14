# -*- coding: utf-8 -*-
"""hash_all.py - 对 files.tsv 全部 kind=f 的文件做内容指纹与对象库核对。

用法:
    python -I -B -X utf8 hash_all.py

产出（路径相对 master/）:
    out/hashes.tsv    path/bytes/sha256/blob/in_repo/note，按 path 排序，LF 无 BOM
    out/dups.tsv      sha256/count/bytes/paths（count>=2 的同内容组），按 sha256 排序
    out/stats.txt     统计 + 三项自检结果
    out/HASHES.READY  仅当全部自检通过时最后创建（空文件）

依赖同目录 inrepo.py（公共算法，见其 docstring 的列语义与跳过规则）。
对象库只读（cat-file --batch-check / cat-file -p）。
"""

import hashlib
import os
import random
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import inrepo  # noqa: E402

SEED = 20261214
WORKERS = 6
MASTER_REL = ('work', 'gui-refresh', 'accept', 'cleanup-20261214', 'master')


def read_manifest(path):
    """返回 (rows[(path, bytes)], meta)。"""
    rows = []
    meta = {'header': 0, 'f': 0, 'l': 0, 'other_kind': 0, 'bad_lines': 0, 'dup_paths': 0}
    with open(path, 'rb') as f:
        data = f.read().decode('utf-8', 'replace')
    for i, ln in enumerate(data.splitlines()):
        if not ln.strip():
            continue
        parts = ln.split('\t')
        if len(parts) != 5:
            meta['bad_lines'] += 1
            continue
        p, bs, _mt, _suf, kind = parts
        if i == 0 and p == 'path':
            meta['header'] += 1
            continue
        if kind == 'f':
            try:
                size = int(bs)
            except ValueError:
                meta['bad_lines'] += 1
                continue
            rows.append((p, size))
            meta['f'] += 1
        elif kind == 'l':
            meta['l'] += 1
        else:
            meta['other_kind'] += 1
    seen = set()
    dedup = []
    for p, s in rows:
        if p in seen:
            meta['dup_paths'] += 1
            continue
        seen.add(p)
        dedup.append((p, s))
    return dedup, meta


def sha256_of_file(full):
    h = hashlib.sha256()
    try:
        with open(full, 'rb') as f:
            while True:
                c = f.read(inrepo.CHUNK_SIZE)
                if not c:
                    break
                h.update(c)
    except OSError:
        return None
    return h.hexdigest()


def top_of(path):
    head = path.split('/', 1)[0]
    return head if '/' in path else '(root)'


def selfcheck(root, results, dup_rows, by_path):
    """三项自检。返回 (checks{名字: 描述字符串}, all_ok)。"""
    rng = random.Random(SEED)
    gd = inrepo.git_dir_of(root)
    checks = {}
    ok = True

    # --- 自检 1: 20 个 in_repo=1（>=5 个 lf），cat-file -p 与文件内容比对 ---
    lf_pool = [r for r in results if r['in_repo'] == 1 and r['note'] == 'lf']
    hit_pool = [r for r in results if r['in_repo'] == 1 and r['note'] != 'lf']
    k_lf = min(5, len(lf_pool))
    k_hit = min(20 - k_lf, len(hit_pool))
    picks = rng.sample(lf_pool, k_lf) + rng.sample(hit_pool, k_hit)
    if len(picks) < 20:  # 池不足时从另一池补齐
        chosen = set(id(r) for r in picks)
        rest = [r for r in lf_pool + hit_pool if id(r) not in chosen]
        picks = picks + rng.sample(rest, min(20 - len(picks), len(rest)))
    n_lf = sum(1 for r in picks if r['note'] == 'lf')
    bad = []
    for r in picks:
        p = subprocess.run(['git', '--git-dir=' + gd, 'cat-file', '-p', r['blob_out']],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        full = os.path.join(root, *r['path'].split('/'))
        want = None
        try:
            with open(full, 'rb') as f:
                want = f.read()
            if r['note'] == 'lf':
                want = want.replace(b'\r\n', b'\n')
        except OSError:
            want = None
        if p.returncode != 0 or want is None or p.stdout != want:
            bad.append(r['path'])
    ok1 = (not bad) and len(picks) == 20 and n_lf >= 5
    if not ok1:
        ok = False
    checks['selfcheck1_catfile20'] = (
        'pass (picked=%d lf=%d)' % (len(picks), n_lf)) if ok1 else (
        'FAIL (picked=%d lf=%d bad=%s)' % (len(picks), n_lf, ';'.join(bad[:5])))

    # --- 自检 2: 10 个重复组，组内全部文件复算 sha256 ---
    k2 = min(10, len(dup_rows))
    picks2 = rng.sample(dup_rows, k2) if k2 else []
    n_files = 0
    bad2 = []
    for g in picks2:
        for pth in g['paths'].split(';'):
            r = by_path.get(pth)
            full = os.path.join(root, *pth.split('/'))
            got = sha256_of_file(full)
            n_files += 1
            if r is None or got is None or got != r['sha256']:
                bad2.append(pth)
    ok2 = (not bad2) and k2 == 10
    if not ok2:
        ok = False
    checks['selfcheck2_dups10'] = (
        'pass (groups=%d files=%d)' % (k2, n_files)) if ok2 else (
        'FAIL (groups=%d files=%d bad=%s)' % (k2, n_files, ';'.join(bad2[:5])))

    # --- 自检 3: 10 个 in_repo=0 小文本，指纹确实不在对象库 ---
    pool0 = [r for r in results
             if r['in_repo'] == 0 and r['note'] == ''
             and 0 < r['bytes'] <= inrepo.SMALL_TEXT_LIMIT]
    k3 = min(10, len(pool0))
    picks3 = rng.sample(pool0, k3) if k3 else []
    present3 = inrepo.batch_blob_check(gd, [r['blob_out'] for r in picks3])
    bad3 = [r['path'] for r in picks3 if r['blob_out'] in present3]
    ok3 = (not bad3) and k3 == 10
    if not ok3:
        ok = False
    checks['selfcheck3_missing10'] = (
        'pass (picked=%d all_missing=yes)' % k3) if ok3 else (
        'FAIL (picked=%d unexpectedly_present=%s)' % (k3, ';'.join(bad3[:5])))

    checks['seed'] = str(SEED)
    return checks, ok


def main():
    t0 = time.time()
    root = inrepo.derive_root()
    base = os.path.join(root, *MASTER_REL)
    out_dir = os.path.join(base, 'out')
    manifest = os.path.join(out_dir, 'files.tsv')

    rows, meta = read_manifest(manifest)
    tasks = [(root, p, s) for p, s in rows]

    if WORKERS > 1:
        import multiprocessing as mp
        with mp.Pool(WORKERS) as pool:
            results = list(pool.imap_unordered(inrepo.analyze_row, tasks, chunksize=128))
    else:
        results = [inrepo.analyze_row(t) for t in tasks]

    oids = set()
    for r in results:
        if r['blob']:
            oids.add(r['blob'])
        if r['blob_norm']:
            oids.add(r['blob_norm'])
    present = inrepo.batch_blob_check(inrepo.git_dir_of(root), sorted(oids), batch=20000)
    for r in results:
        inrepo.finalize_inrepo(r, present)
    results.sort(key=lambda r: r['path'])

    n_size_mismatch = sum(1 for r in results
                          if r['note'] in ('', 'lf') and r['size_actual'] >= 0
                          and r['size_actual'] != r['bytes'])

    # --- hashes.tsv ---
    by_path = {}
    with open(os.path.join(out_dir, 'hashes.tsv'), 'wb') as f:
        f.write(b'path\tbytes\tsha256\tblob\tin_repo\tnote\n')
        for r in results:
            f.write(inrepo.tsv_line(r).encode('utf-8') + b'\n')
            by_path[r['path']] = r

    # --- dups.tsv ---
    groups = {}
    for r in results:
        if r['note'] not in ('', 'lf') or not r['sha256']:
            continue
        if r['bytes'] <= 0:
            continue
        groups.setdefault(r['sha256'], []).append(r)
    dup_rows = []
    for sh, lst in groups.items():
        if len(lst) >= 2:
            lst2 = sorted(lst, key=lambda r: r['path'])
            dup_rows.append({'sha256': sh, 'count': len(lst2),
                             'bytes': lst2[0]['bytes'],
                             'paths': ';'.join(r['path'] for r in lst2)})
    dup_rows.sort(key=lambda d: d['sha256'])
    wasted = sum((d['count'] - 1) * d['bytes'] for d in dup_rows)
    zero_byte = sum(1 for r in results if r['note'] in ('', 'lf') and r['sha256']
                    and r['size_actual'] == 0)
    with open(os.path.join(out_dir, 'dups.tsv'), 'wb') as f:
        f.write(b'sha256\tcount\tbytes\tpaths\n')
        for d in dup_rows:
            f.write(('%s\t%d\t%d\t%s' % (d['sha256'], d['count'], d['bytes'],
                                         d['paths'])).encode('utf-8') + b'\n')

    # --- 统计（lf 行是成功哈希，计入分母；skip/E 才排除）---
    hashed_ok = [r for r in results if r['note'] in ('', 'lf') and r['sha256']]
    skipped = {}
    for r in results:
        if r['note'] and r['note'] != 'E' and r['note'] != 'lf':
            skipped[r['note']] = skipped.get(r['note'], 0) + 1
    n_E = sum(1 for r in results if r['note'] == 'E')
    in_yes = sum(1 for r in results if r['in_repo'] == 1)
    via_lf = sum(1 for r in results if r['note'] == 'lf')
    denom = len(hashed_ok)
    top = {}
    for r in hashed_ok:
        t = top_of(r['path'])
        c = top.setdefault(t, [0, 0])
        c[0] += 1
        if r['in_repo'] == 1:
            c[1] += 1

    elapsed = round(time.time() - t0, 1)
    checks, all_ok = selfcheck(root, results, dup_rows, by_path)

    def ratio(a, b):
        return ('%.4f' % (a / b)) if b else 'n/a'

    lines = []
    A = lines.append
    A('# hash_all.py 统计与自检（生成于 UTC %s）' % time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()))
    A('elapsed_seconds: %s' % elapsed)
    A('seed: %s' % checks.get('seed', ''))
    A('')
    A('# 清单')
    A('manifest_lines_total: %d' % (meta['header'] + meta['f'] + meta['l'] + meta['other_kind'] + meta['bad_lines']))
    A('manifest_header: %d' % meta['header'])
    A('kind_f: %d' % meta['f'])
    A('kind_l: %d' % meta['l'])
    A('kind_other: %d' % meta['other_kind'])
    A('manifest_bad_lines: %d' % meta['bad_lines'])
    A('manifest_dup_paths_dropped: %d' % meta['dup_paths'])
    A('')
    A('# 处理结果')
    A('hashed_ok: %d' % denom)
    A('hash_errors_E: %d' % n_E)
    A('size_mismatch_listed_vs_actual: %d' % n_size_mismatch)
    A('skipped_log: %d' % skipped.get('skipped-log', 0))
    A('skipped_bin: %d' % skipped.get('skipped-bin', 0))
    A('skipped_secrets: %d' % skipped.get('skipped-secrets', 0))
    A('skipped_protected: %d' % skipped.get('skipped-protected', 0))
    A('skipped_large: %d' % skipped.get('large', 0))
    A('skipped_total: %d' % sum(skipped.values()))
    A('zero_byte_files: %d' % zero_byte)
    A('')
    A('# in_repo（分母 = hashed_ok）')
    A('in_repo_yes: %d' % in_yes)
    A('in_repo_ratio_overall: %s' % ratio(in_yes, denom))
    A('in_repo_via_lf: %d' % via_lf)
    A('')
    A('# 按顶层目录: topdir<TAB>hashed<TAB>in_repo_yes<TAB>ratio')
    for t in sorted(top, key=lambda k: (-top[k][0], k)):
        c = top[t]
        A('%s\t%d\t%d\t%s' % (t, c[0], c[1], ratio(c[1], c[0])))
    A('')
    A('# 重复（排除 skipped-*/large/E 与零字节）')
    A('dup_groups: %d' % len(dup_rows))
    A('dup_wasted_bytes: %d' % wasted)
    A('')
    A('# 自检（seed=%s）' % checks.get('seed', ''))
    for k in ('selfcheck1_catfile20', 'selfcheck2_dups10', 'selfcheck3_missing10'):
        A('%s: %s' % (k, checks[k]))
    A('selfcheck_all: %s' % ('pass' if all_ok else 'FAIL'))
    A('hashes.tsv_rows: %d' % len(results))
    A('dups.tsv_rows: %d' % len(dup_rows))

    with open(os.path.join(out_dir, 'stats.txt'), 'wb') as f:
        f.write(('\n'.join(lines) + '\n').encode('utf-8'))

    if all_ok:
        with open(os.path.join(out_dir, 'HASHES.READY'), 'wb'):
            pass
        return 0
    return 1


if __name__ == '__main__':
    sys.exit(main())
