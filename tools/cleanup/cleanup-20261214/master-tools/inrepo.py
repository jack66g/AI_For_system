# -*- coding: utf-8 -*-
"""inrepo.py - 内容指纹与对象库核对工具（公共算法库 + 单文件 CLI）。

作为库：由 hash_all.py 导入（hash_all.py 先
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))）。
作为 CLI：供后续判定使用
    python -I -B -X utf8 inrepo.py <路径清单文件>
    路径清单：每行一个相对救援根的路径（正斜杠）；'-' 表示从标准输入读；
    空行与 '#' 开头的行忽略。输出打到标准输出（LF、UTF-8），与
    hashes.tsv 相同的六列格式：
        path <TAB> bytes <TAB> sha256 <TAB> blob <TAB> in_repo <TAB> note

约定：
  * blob 列语义：in_repo=1 时是「实际存在于对象库的那份 blob 指纹」
    （若靠 CRLF->LF 归一命中，即归一指纹，且 note=lf）；in_repo=0 时
    是文件的原样 blob 指纹。
  * note 取值：'' | 'lf' | 'skipped-log' | 'skipped-bin' |
    'skipped-secrets' | 'skipped-protected' | 'large' | 'E'
  * 跳过规则（优先级从高到低）：
      work/142/142-pipe-agent.log                             -> skipped-log
      work/gui-refresh/accept/bin/ 下全部                      -> skipped-bin
      work/gui-refresh/accept/secrets-0012/ 下全部             -> skipped-secrets
      docs/plans/integrated-system/companion-development-plan-2026-12-03.md
                                                              -> skipped-protected
      其余大于 512 MiB 的文件                                   -> large
  * 打不开的文件最多重试一次，仍失败记 'E'。
  * 对象库核对只读：git --git-dir=<AIKernel/.git> cat-file --batch-check
    / cat-file -p。绝不在仓库工作树里运行其他 git 命令。
"""

import hashlib
import os
import subprocess
import sys

LARGE_LIMIT = 512 * 1024 * 1024
SMALL_TEXT_LIMIT = 1024 * 1024  # 仅作抽样口径（小文件）
CHUNK_SIZE = 1 << 20

SKIP_EXACT = {
    'work/142/142-pipe-agent.log': 'skipped-log',
    'docs/plans/integrated-system/companion-development-plan-2026-12-03.md':
        'skipped-protected',
}
SKIP_PREFIX = (
    ('work/gui-refresh/accept/bin/', 'skipped-bin'),
    ('work/gui-refresh/accept/secrets-0012/', 'skipped-secrets'),
)

# 从 tools 目录推导救援根：
# tools -> master -> cleanup-20261214 -> accept -> gui-refresh -> work -> 救援根
ROOT_LEVELS_UP = 6


def derive_root():
    d = os.path.dirname(os.path.abspath(__file__))
    for _ in range(ROOT_LEVELS_UP):
        d = os.path.dirname(d)
    if not os.path.isdir(os.path.join(d, 'AIKernel', '.git')):
        sys.stderr.write('inrepo: cannot derive rescue root (no AIKernel/.git)\n')
        raise SystemExit(2)
    return d


def git_dir_of(root):
    return os.path.join(root, 'AIKernel', '.git')


def skip_reason(relpath, size):
    r = SKIP_EXACT.get(relpath)
    if r:
        return r
    for p, tag in SKIP_PREFIX:
        if relpath.startswith(p):
            return tag
    if size is not None and size > LARGE_LIMIT:
        return 'large'
    return ''


def sha1_blob_header(size):
    h = hashlib.sha1()
    h.update(b'blob %d\x00' % size)
    return h


def scan_stream(f):
    """第一遍流式：sha256、是否含 CRLF、是否含 NUL、实际字节数。"""
    h = hashlib.sha256()
    total = 0
    has_crlf = False
    has_nul = False
    prev_cr = False
    while True:
        chunk = f.read(CHUNK_SIZE)
        if not chunk:
            break
        total += len(chunk)
        h.update(chunk)
        if b'\x00' in chunk:
            has_nul = True
        if not has_crlf:
            if prev_cr and chunk.startswith(b'\n'):
                has_crlf = True
            elif b'\r\n' in chunk:
                has_crlf = True
        prev_cr = chunk.endswith(b'\r')
    return h.hexdigest(), has_crlf, has_nul, total


def count_crlf_pairs(path_full):
    """流式统计 (总字节数, CRLF 对数)。跨块边界用 carry 处理，孤立 \\r 不计。"""
    total = 0
    pairs = 0
    prev_cr = False
    try:
        with open(path_full, 'rb') as f:
            while True:
                chunk = f.read(CHUNK_SIZE)
                if not chunk:
                    break
                total += len(chunk)
                if prev_cr:
                    chunk = b'\r' + chunk
                if chunk.endswith(b'\r'):
                    prev_cr = True
                    chunk = chunk[:-1]
                else:
                    prev_cr = False
                pairs += chunk.count(b'\r\n')
    except OSError:
        return None, 0
    return total, pairs


def blob_fp_stream(path_full, size, normalize):
    """流式算 blob 指纹。normalize=True 时内容先 CRLF->LF，且头部长度用
    归一后的字节数（blob 指纹语义）。IO 失败返回 None。"""
    if normalize:
        total_n, pairs = count_crlf_pairs(path_full)
        if total_n is None or total_n != size:
            return None
        h = sha1_blob_header(size - pairs)
    else:
        h = sha1_blob_header(size)
    total = 0
    prev_cr = False
    try:
        with open(path_full, 'rb') as f:
            while True:
                chunk = f.read(CHUNK_SIZE)
                if not chunk:
                    break
                total += len(chunk)
                if normalize:
                    if prev_cr:
                        chunk = b'\r' + chunk
                    if chunk.endswith(b'\r'):
                        prev_cr = True
                        chunk = chunk[:-1]
                    else:
                        prev_cr = False
                    h.update(chunk.replace(b'\r\n', b'\n'))
                else:
                    h.update(chunk)
    except OSError:
        return None
    if normalize and prev_cr:
        h.update(b'\r')
    if total != size:
        return None
    return h.hexdigest()


def new_result(relpath, listed_size, note=''):
    return {
        'path': relpath,
        'bytes': listed_size,
        'sha256': '',
        'blob': '',
        'blob_norm': '',
        'blob_out': '',
        'in_repo': 0,
        'note': note,
        'size_actual': -1,
    }


def analyze_file(root, relpath, listed_size):
    """对单个文件算指纹（不做对象库核对）。"""
    reason = skip_reason(relpath, listed_size)
    r = new_result(relpath, listed_size, reason)
    if reason:
        return r
    full = os.path.join(root, *relpath.split('/'))
    # 打开失败最多重试一次
    sha256_hex = has_crlf = has_nul = total = None
    for attempt in (0, 1):
        try:
            with open(full, 'rb') as f:
                sha256_hex, has_crlf, has_nul, total = scan_stream(f)
            break
        except OSError:
            if attempt == 1:
                r['note'] = 'E'
                return r
    r['sha256'] = sha256_hex
    r['size_actual'] = total
    blob = blob_fp_stream(full, total, normalize=False)
    if blob is None:
        r['note'] = 'E'
        r['sha256'] = ''
        r['size_actual'] = -1
        return r
    r['blob'] = blob
    if has_crlf and not has_nul:
        n = blob_fp_stream(full, total, normalize=True)
        if n is not None:
            r['blob_norm'] = n
    return r


def analyze_row(task):
    """multiprocessing worker：task = (root, relpath, listed_size)。"""
    root, relpath, listed_size = task
    return analyze_file(root, relpath, listed_size)


def batch_blob_check(git_dir, oids, batch=20000):
    """只读：批量核对 blob 是否存在于对象库。返回存在的 oid 集合。"""
    oids = list(oids)
    present = set()
    for i in range(0, len(oids), batch):
        chunk = oids[i:i + batch]
        payload = ('\n'.join(chunk) + '\n').encode('ascii')
        try:
            p = subprocess.run(
                ['git', '--git-dir=' + git_dir, 'cat-file', '--batch-check'],
                input=payload, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        except OSError as e:
            sys.stderr.write('inrepo: git batch-check failed: %s\n' % e)
            raise SystemExit(3)
        for line in p.stdout.decode('ascii', 'replace').splitlines():
            parts = line.split()
            if len(parts) >= 2 and parts[1] != 'missing':
                present.add(parts[0])
    return present


def finalize_inrepo(r, present):
    """回填 in_repo / note / blob_out。原样命中优先于归一命中。"""
    blob = r['blob']
    if blob and blob in present:
        r['in_repo'] = 1
        r['blob_out'] = blob
    elif r['blob_norm'] and r['blob_norm'] in present:
        r['in_repo'] = 1
        r['note'] = 'lf'
        r['blob_out'] = r['blob_norm']
    else:
        r['in_repo'] = 0
        r['blob_out'] = blob
    return r


def tsv_line(r):
    return '%s\t%d\t%s\t%s\t%d\t%s' % (
        r['path'], r['bytes'], r['sha256'], r['blob_out'], r['in_repo'], r['note'])


def read_path_list(src):
    """读路径清单（文件路径或 '-' 表示 stdin）。返回去重后的路径列表。"""
    if src == '-':
        lines = sys.stdin.buffer.read().decode('utf-8', 'replace').splitlines()
    else:
        with open(src, 'rb') as f:
            lines = f.read().decode('utf-8', 'replace').splitlines()
    seen = set()
    out = []
    for ln in lines:
        p = ln.strip()
        if not p or p.startswith('#'):
            continue
        p = p.replace('\\', '/')
        if p in seen:
            continue
        seen.add(p)
        out.append(p)
    return out


def run_cli(argv):
    if len(argv) < 2:
        sys.stderr.write('usage: python -I -B -X utf8 inrepo.py <path-list-file | ->\n')
        return 2
    root = derive_root()
    gd = git_dir_of(root)
    paths = read_path_list(argv[1])
    results = []
    for p in paths:
        try:
            size = os.stat(os.path.join(root, *p.split('/'))).st_size
        except OSError:
            size = -1
        results.append(analyze_file(root, p, size))
    oids = set()
    for r in results:
        if r['blob']:
            oids.add(r['blob'])
        if r['blob_norm']:
            oids.add(r['blob_norm'])
    present = batch_blob_check(gd, sorted(oids))
    out = sys.stdout.buffer
    for r in results:
        finalize_inrepo(r, present)
        out.write(tsv_line(r).encode('utf-8') + b'\n')
    out.flush()
    return 0


if __name__ == '__main__':
    sys.exit(run_cli(sys.argv))
