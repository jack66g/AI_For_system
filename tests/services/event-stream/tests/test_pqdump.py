#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_pqdump.py — P-27 aik-pqdump 回归（oracle 对照+fuzz+CLI 面）

链路：tests/pq_dump 向量驱动产 telemetry fixture（as_parquet.c 写入器
真产物）→ aik-pqdump --bycol 解出 → pyarrow oracle 逐列逐值全等 →
坏文件 fuzz 人话 rc=1 → --schema/--limit 面。L1 需 pyarrow（oracle）。
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..', 'user', 'services', 'event-stream'))
DUMP = os.environ.get('AIK_PQDUMP') or os.path.join(ROOT, 'aik-pqdump')
DRIVER = os.path.join(HERE, 'pq_dump')
VEC = os.path.join(HERE, 'fixtures', 'pqdump_fixture.vec')

P = 0
F = 0


def ck(cond, desc):
    global P, F
    if cond:
        P += 1
        print('  ok  ', desc)
    else:
        F += 1
        print('  FAIL', desc)


def main():
    import pyarrow.parquet as pq  # oracle（缺席=测试环境问题非产品问题）

    tmp = tempfile.mkdtemp(prefix='pqdump-t-')
    root = os.path.join(tmp, 'root')
    try:
        # 1) fixture 生成（真写入器）
        r = subprocess.run([DRIVER, root, VEC], capture_output=True)
        ck(r.returncode == 0, 'pq_dump 向量驱动产 fixture rc=0')
        pqs = []
        for dp, _, fs in os.walk(root):
            for f in fs:
                if f.endswith('.parquet'):
                    pqs.append(os.path.join(dp, f))
        ck(len(pqs) >= 1, 'fixture parquet 生成（%d 件）' % len(pqs))
        if not pqs:
            return 1

        path = pqs[0]

        # 2) oracle 全等
        mine = json.loads(subprocess.run(
            [DUMP, '--bycol', path], capture_output=True,
            check=True).stdout)
        gold = pq.read_table(path).to_pydict()
        ck(set(mine) == set(gold), '列集一致（%d 列）' % len(gold))
        bad = 0
        for c in gold:
            g, m = gold[c], mine.get(c, [])
            if len(g) != len(m):
                bad += 1
                continue
            for gv, mv in zip(g, m):
                if isinstance(gv, bytes):
                    ok = mv == gv.decode('utf-8', 'replace')
                elif isinstance(gv, float):
                    ok = float(mv) == gv
                else:
                    ok = gv == mv
                bad += 0 if ok else 1
        ck(bad == 0, 'oracle 逐列逐值全等（%d 值）'
           % sum(len(v) for v in gold.values()))

        # 3) schema/limit 面
        r = subprocess.run([DUMP, '--schema', path],
                           capture_output=True, text=True)
        ck(r.returncode == 0 and 'num_rows=' in r.stdout,
           '--schema 概要')
        nrows = int(r.stdout.split('num_rows=')[1].split()[0])
        want = min(2, nrows)
        r = subprocess.run([DUMP, '--limit', '2', path],
                           capture_output=True, text=True)
        ck(r.returncode == 0 and
           len(r.stdout.strip().splitlines()) == want,
           '--limit 2 行（nrows=%d 期望 %d）' % (nrows, want))

        # 4) fuzz（截断/坏头/坏尾）人话 rc=1
        d = open(path, 'rb').read()
        for tag, blob in (
            ('trunc', d[:len(d) // 2]),
            ('badmagic', b'XXXX' + d[4:]),
            ('badfooter', d[:-9] + b'\xff\xff\xff\xff' + d[-5:]),
        ):
            fp = os.path.join(tmp, 'fz-%s.parquet' % tag)
            open(fp, 'wb').write(blob)
            r = subprocess.run([DUMP, fp], capture_output=True)
            ck(r.returncode == 1 and b'aik-pqdump:' in r.stderr,
               'fuzz %s → 人话 rc=1' % tag)

        # 5) 整读上界：表观体量超过 64MB 的文件要在按体量分配之前拒绝
        #    ——rc=1 且 stderr 说「文件太大」。光看 rc 不够（坏魔数等
        #    一切坏文件也是 rc=1），这句文案是上界拒绝专属：没有上界
        #    时同一个文件会被整读进来、死在「缺 PAR1 尾」。稀疏文件
        #    （ftruncate 越末尾）造超大表观体量，不必真占盘；读它不
        #    应改变文件本身。再在地址空间压到上界之下的子进程里复测：
        #    若代码真去按体量分配，会先死在分配失败而不是「太大」；
        #    消毒剂构建的运行时映射不吃 RLIMIT_AS（子进程起不来），
        #    先用必败参数探子进程能否普通启动，探不出来就跳过。
        def run(argv, rlimit=None):
            if rlimit is None:
                return subprocess.run(argv, capture_output=True)
            import resource

            def cap():
                resource.setrlimit(resource.RLIMIT_AS, (rlimit, rlimit))
            return subprocess.run(argv, capture_output=True, preexec_fn=cap)

        huge = os.path.join(tmp, 'huge.parquet')
        with open(huge, 'wb') as f:
            f.write(b'PAR1')
            f.flush()
            os.ftruncate(f.fileno(), 64 * 1024 * 1024 + 1)
        sz0 = os.path.getsize(huge)
        r = run([DUMP, huge])
        ck(r.returncode == 1 and '文件太大'.encode() in r.stderr,
           '超上界(64MB+1) → rc=1 且 stderr 说「文件太大」（got %r）'
           % r.stderr[:80])
        ck(os.path.getsize(huge) == sz0, '超上界：文件字节不动')

        cap = 32 * 1024 * 1024
        probe = run([DUMP, '--nope'], rlimit=cap)
        if '未知参数'.encode() in probe.stderr:
            r = run([DUMP, huge], rlimit=cap)
            ck(r.returncode == 1 and '文件太大'.encode() in r.stderr,
               '地址空间压到上界之下 → 仍是上界拒绝文案（got %r）'
               % r.stderr[:80])
        else:
            print('  skip  setrlimit 格：RLIMIT_AS 下子进程不是普通行为'
                  '（消毒剂构建？）')

        # 6) 边界：恰好等于上界（64MB）的文件，整读层要读得下——不触发
        #    上界拒绝。形态：合法 fixture 复制后 ftruncate 到恰好 64MB
        #    （尾部成 \0，footer 校验会以别的文案失败——那是 footer 解析
        #    层的事，不在整读层的职责内；这里断言的只是上界比较没有把
        #    「恰好等于上界」的体量误判成超界）。
        edge = os.path.join(tmp, 'edge.parquet')
        want = 64 * 1024 * 1024
        shutil.copyfile(path, edge)
        with open(edge, 'r+b') as f:
            f.truncate(want)
        ck(os.path.getsize(edge) == want, '边界文件恰好 64MB')
        r = subprocess.run([DUMP, edge], capture_output=True)
        ck('文件太大'.encode() not in r.stderr,
           '边界：恰好上界的文件不触发上界拒绝（got %r）' % r.stderr[:80])

        print('test_pqdump: pass=%d fail=%d => %s'
              % (P, F, 'PASS' if F == 0 else 'FAIL'))
        return 1 if F else 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    sys.exit(main())
