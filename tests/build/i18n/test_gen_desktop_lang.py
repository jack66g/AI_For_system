#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_gen_desktop_lang.py - 双语表生成器的自测（构建期专用）.

用法:
    python3 tests/build/i18n/test_gen_desktop_lang.py

生成器是入库表的唯一来源：它错了，--check 拿来比对的就是一份同样错的
输出（错得一致也算通过），或者重跑一次就丢键、丢复数列。这里先按接缝
（AIK_I18N_REPO）加载脚本本体，直接调它的函数逐个断言——TSV 的两列与
三列、表头的两种写法、转义、冲突（第三列参与判定）、去重、排序、C
转义、已入库表的读回、增量并入（复数列一并带上）；再在临时目录里搭
最小的仓库骨架，把脚本本体当子进程跑，断言退出码、输出与写出的表。
只依赖 python3 stdlib；临时目录用完即删；真仓库的表在场景前后必须
是同一串字节。
"""

import importlib.util
import io
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, '..', '..', '..', 'build', 'i18n',
                      'gen_desktop_lang.py')
REAL_TAB = os.path.normpath(os.path.join(HERE, '..', '..', '..', 'user',
                                         'desktop', 'native',
                                         'desktop_lang_tab.h'))
PATHS = ('STRINGS_DIR', 'TAB_PATH')

fails = 0
checks = 0


def check(name, cond, detail=''):
    global fails, checks
    checks += 1
    if cond:
        return
    fails += 1
    print('FAIL %s %s' % (name, detail))


def write(path, text):
    parent = os.path.dirname(path)
    if not os.path.isdir(parent):
        os.makedirs(parent)
    io.open(path, 'w', encoding='utf-8', newline='\n').write(text)


def read(path):
    """文件的字节；文件不在时为 None。"""
    try:
        with io.open(path, 'rb') as f:
            return f.read()
    except OSError:
        return None


def under(path, root):
    try:
        return os.path.commonpath([os.path.abspath(path), root]) == root
    except (TypeError, ValueError):
        return False


def load_generator():
    """按接缝加载生成器 -> (模块, 不拒绝时的空串 | 拒绝的原因)。

    接缝必须盖住读写的每一个路径：只盖住一半的接缝下，一次生成就会写
    进真仓库的表。"""
    probe = tempfile.mkdtemp(prefix='aik-gen-seam-')
    saved = os.environ.get('AIK_I18N_REPO')
    os.environ['AIK_I18N_REPO'] = probe
    try:
        spec = importlib.util.spec_from_file_location('gen_desktop_lang', SCRIPT)
        mod = importlib.util.module_from_spec(spec)
        try:
            spec.loader.exec_module(mod)
        except Exception as error:    # 被测脚本自己坏了：一个场景都不跑
            return None, 'the generator does not load (%r)' % (error,)
        outside = [name for name in PATHS
                   if not under(getattr(mod, name, None), probe)]
    finally:
        if saved is None:
            os.environ.pop('AIK_I18N_REPO', None)
        else:
            os.environ['AIK_I18N_REPO'] = saved
        shutil.rmtree(probe, ignore_errors=True)
    if outside:
        return None, ('its paths do not follow the seam: %s'
                      % ', '.join(outside))
    return mod, ''


def load_default():
    """不设接缝再加载一次：只读模块级的路径常量，不读写任何文件。"""
    saved = os.environ.pop('AIK_I18N_REPO', None)
    try:
        spec = importlib.util.spec_from_file_location('gen_desktop_lang_default',
                                                      SCRIPT)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        return mod
    finally:
        if saved is not None:
            os.environ['AIK_I18N_REPO'] = saved


class Quiet(object):
    """把脚本写到 stderr 的冲突报告收进来（场景要断言它说了什么）。"""

    def __enter__(self):
        self.saved = sys.stderr
        self.buf = io.StringIO()
        sys.stderr = self.buf
        return self

    def __exit__(self, *_exc):
        sys.stderr = self.saved
        return False


def scenario_paths():
    """不设接缝时，路径与加接缝之前逐个相同（接缝不挪真仓库的任何路径）。"""
    mod = load_default()
    repo = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
    check('paths: without the seam the repo is the one around the script',
          mod.REPO == repo, mod.REPO)
    check('paths: without the seam the strings are the ones next to it',
          mod.STRINGS_DIR == os.path.normpath(os.path.join(
              HERE, '..', '..', '..', 'build', 'i18n', 'strings')),
          mod.STRINGS_DIR)
    check('paths: without the seam the table is the one in the sources',
          mod.TAB_PATH == os.path.join(repo, 'user/desktop/native/desktop_lang_tab.h')
          and os.path.normcase(os.path.normpath(mod.TAB_PATH)) == os.path.normcase(REAL_TAB),
          mod.TAB_PATH)


def scenario_tsv(mod):
    """parse_tsv：两列、三列、表头的两种写法、转义，与该报错的行。"""
    root = tempfile.mkdtemp(prefix='aik-gen-tsv-')
    path = os.path.join(root, 'a.tsv')
    try:
        write(path, u'# 注释\n'
                    u'\n'
                    u'zh\ten\n'
                    u'两列\tTwo columns\n'
                    u'三列\t%zu item\t%zu items\n'
                    u'带转义\t\\"quoted\\" \\\\ back\\nnew\\ttab\t\\"q\\" plural\n')
        got = mod.parse_tsv(path)
        check('tsv: two and three columns, the header skipped, escapes undone',
              got == [(u'两列', u'Two columns', None),
                      (u'三列', u'%zu item', u'%zu items'),
                      (u'带转义', u'"quoted" \\ back\nnew\ttab', u'"q" plural')],
              repr(got))
        write(path, u'zh\ten\ten_plural\n三列\tOne\tMany\n')
        check('tsv: the three-column header is a header too',
              mod.parse_tsv(path) == [(u'三列', 'One', 'Many')])
        write(path, u'数据\tData\nzh\ten\nzh\ten\ten_plural\n')
        check('tsv: zh/en once a row has come is a row, not a header',
              mod.parse_tsv(path) == [(u'数据', 'Data', None), ('zh', 'en', None),
                                      ('zh', 'en', 'en_plural')])
        write(path, u'未知\\q转义\tkept \\q as written\t%zu kept\\q\n')
        check('tsv: an unknown escape stays as written, in every column',
              mod.parse_tsv(path) == [(u'未知\\q转义', u'kept \\q as written',
                                       u'%zu kept\\q')])

        for name, text, why in [
            ('four columns', u'a\tb\tc\td\n', u'实得 4 列'),
            ('one column', u'只有一列\n', u'实得 1 列'),
            ('an empty zh', u'\tEnglish\n', u'zh 键为空'),
            ('an empty en', u'键\t\n', u'en 译值为空'),
            ('an empty third column', u'键\tEnglish\t\n', u'en_plural 第三列写了却是空的'),
            ('a bare tab in the third column', u'键\tEnglish\t复\t数\n', u'实得 4 列'),
            ('a CR', u'键\tEnglish\r\n', u'含 CR'),
        ]:
            write(path, text)
            try:
                mod.parse_tsv(path)
                ok, out = False, 'no error'
            except ValueError as error:
                ok, out = why in str(error), str(error)
            check('tsv: %s is refused' % name, ok, out)
        write(path, u'键\tEnglish\n')
        try:
            mod.parse_tsv(path)
            ok = True
        except ValueError:
            ok = False
        check('tsv: a plain row parses again after the refused ones', ok)
    finally:
        shutil.rmtree(root, ignore_errors=True)


def scenario_load(mod):
    """load_all：全部文件合并、相同的行去重、同一个 zh 的 (en, en_plural)
    不一致就是冲突——第三列参与判定。"""
    root = tempfile.mkdtemp(prefix='aik-gen-load-')
    mod.STRINGS_DIR = root
    try:
        write(os.path.join(root, 'base.tsv'), u'甲\tA\n乙\tB\tBs\n')
        write(os.path.join(root, 'p1.tsv'), u'# 增量\n乙\tB\tBs\n丙\tC\n')
        merged, dups = mod.load_all()
        check('load: every file, merged, the plural column with it',
              merged == {u'甲': ('A', None), u'乙': ('B', 'Bs'), u'丙': ('C', None)},
              repr(merged))
        check('load: an identical row is deduplicated', dups == 1, repr(dups))
        for name, text, old, new in [
            ('another en', u'甲\tA2\n', "('A', None)", "('A2', None)"),
            ('another en_plural', u'乙\tB\tBss\n', "('B', 'Bs')", "('B', 'Bss')"),
            ('a plural column on one of the rows only', u'乙\tB\n',
             "('B', 'Bs')", "('B', None)"),
        ]:
            write(os.path.join(root, 'p2.tsv'), text)
            with Quiet() as quiet:
                try:
                    mod.load_all()
                    code = 0
                except SystemExit as error:
                    code = error.code
            check('load: the same zh with %s is a conflict' % name,
                  code == 1 and 'CONFLICT' in quiet.buf.getvalue()
                  and old in quiet.buf.getvalue() and new in quiet.buf.getvalue(),
                  'code=%r out=%r' % (code, quiet.buf.getvalue()))
        os.remove(os.path.join(root, 'p2.tsv'))
        for name in ('base.tsv', 'p1.tsv'):
            os.remove(os.path.join(root, name))
        try:
            mod.load_all()
            code = 0
        except ValueError as error:
            code = str(error)
        check('load: not one TSV is refused', code != 0, repr(code))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def scenario_render(mod):
    """render：每行三个字段，没有复数列的是 NULL；按 zh 的 UTF-8 字节序；
    三列同一套 C 转义。parse_existing_tab 把它原样读回，旧的两字段表也
    读得出（复数列为 None）。"""
    root = tempfile.mkdtemp(prefix='aik-gen-render-')
    mod.TAB_PATH = os.path.join(root, 'tab.h')
    try:
        odd = u'A "q" \\ x\ny\tz'
        table = {u'甲': (odd, u'As "q" \\ x\ny\tz'), u'乙': ('B', None), u'丙': ('C', 'Cs')}
        text = mod.render(table)
        check('render: the struct has the plural field',
              '\tconst char *en_plural;\n} L_TAB[] = {\n' in text, text)
        check('render: sorted by the UTF-8 bytes of zh',
              text.index('\t{ "丙"') < text.index('\t{ "乙"') < text.index('\t{ "甲"'),
              text)
        check('render: a row without a plural column writes NULL',
              u'\t{ "丙", "C", "Cs" },\n\t{ "乙", "B", NULL },\n' in text, text)
        check('render: both English columns are escaped the same way',
              u'\t{ "甲", "A \\"q\\" \\\\ x\\ny\\tz", "As \\"q\\" \\\\ x\\ny\\tz" },\n'
              in text, text)
        check('render: the header of the table names the plural column',
              'en_plural' in text.split('L_TAB[]')[0], text)
        write(mod.TAB_PATH, text)
        check('render: the existing table is read back as it was written',
              mod.parse_existing_tab() == table, repr(mod.parse_existing_tab()))
        write(mod.TAB_PATH,
              'static const struct { const char *zh; const char *en; } L_TAB[] = {\n'
              '\t{ "旧", "Old" },\n'
              '\t{ "旧二", "Old \\"two\\" \\\\ x\\ny" },\n'
              '};\n')
        check('existing: the two-field table of an earlier generator still reads',
              mod.parse_existing_tab() == {u'旧': ('Old', None),
                                           u'旧二': ('Old "two" \\ x\ny', None)},
              repr(mod.parse_existing_tab()))
        write(mod.TAB_PATH,
              'static const struct { const char *zh; const char *en; '
              'const char *en_plural; } L_TAB[] = {\n'
              '\t{ "一", "One" },\n'
              '\t{ "二", "Two", NULL },\n'
              '\t{ "三", "Three \\"3\\"", "Threes" },\n'
              '};\n')
        check('existing: rows of both shapes in one table',
              mod.parse_existing_tab() == {u'一': ('One', None), u'二': ('Two', None),
                                           u'三': ('Three "3"', 'Threes')},
              repr(mod.parse_existing_tab()))
        os.remove(mod.TAB_PATH)
        check('existing: no table reads as empty', mod.parse_existing_tab() == {})
    finally:
        shutil.rmtree(root, ignore_errors=True)


class Skeleton(object):
    """临时目录里的最小仓库骨架：一份 strings/base.tsv。"""

    def __init__(self):
        self.root = tempfile.mkdtemp(prefix='aik-gen-repo-')
        self.strings = os.path.join(self.root, 'build', 'i18n', 'strings')
        self.tab = os.path.join(self.root, 'user', 'desktop', 'native',
                                'desktop_lang_tab.h')
        os.makedirs(self.strings)
        os.makedirs(os.path.dirname(self.tab))
        write(os.path.join(self.strings, 'base.tsv'),
              u'zh\ten\n'
              u'你好\tHello\n'
              u'已复制 %zu 项。\tCopied %zu item.\tCopied %zu items.\n'
              u'没有第三列\tNo plural\n')

    def base(self, text):
        write(os.path.join(self.strings, 'base.tsv'), text)

    def run(self, *args):
        env = dict(os.environ)
        env['AIK_I18N_REPO'] = self.root
        env['PYTHONIOENCODING'] = 'utf-8'
        proc = subprocess.run([sys.executable, SCRIPT] + list(args), env=env,
                              stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT)
        return proc.returncode, proc.stdout.decode('utf-8', 'replace')

    def close(self):
        shutil.rmtree(self.root, ignore_errors=True)


def scenario_script():
    """脚本本体当子进程：生成、--check、改了 TSV、增量并入带上复数列、
    --prune、冲突与坏行都不动已入库的表。"""
    repo = Skeleton()
    try:
        rc, out = repo.run('--check')
        check('script: --check without a table fails and writes nothing',
              rc == 1 and u'--check 失败' in out and not os.path.exists(repo.tab), out)
        rc, out = repo.run()
        first = read(repo.tab) if os.path.exists(repo.tab) else b''
        check('script: the table is written with its count and its plural count',
              rc == 0 and u'3 键写入' in out and u'并入旧表键 0' in out
              and u'带复数列 1' in out, out)
        check('script: LF only, and a NULL third field where there is no plural',
              b'\r' not in first and b'\t{ "\xe6\xb2\xa1\xe6\x9c\x89\xe7\xac\xac\xe4\xb8\x89\xe5\x88\x97", "No plural", NULL },\n' in first
              and b'\t{ "\xe5\xb7\xb2\xe5\xa4\x8d\xe5\x88\xb6 %zu \xe9\xa1\xb9\xe3\x80\x82", "Copied %zu item.", "Copied %zu items." },\n' in first,
              repr(first))
        rc, out = repo.run('--check')
        check('script: --check passes right after a run, naming both counts',
              rc == 0 and u'--check OK（3 键，带复数列 1）' in out, out)

        repo.base(u'你好\tHi\n'
                  u'已复制 %zu 项。\tCopied %zu item.\tCopied %zu items.\n'
                  u'没有第三列\tNo plural\n')
        rc, out = repo.run('--check')
        check('script: --check fails on a TSV changed behind the table, and writes nothing',
              rc == 1 and read(repo.tab) == first, out)
        rc, out = repo.run()
        check('script: a run after the change catches up',
              rc == 0 and read(repo.tab) != first and b'"Hi"' in read(repo.tab), out)

        repo.base(u'你好\tHi\n没有第三列\tNo plural\n')
        rc, out = repo.run()
        kept = read(repo.tab)
        check('script: a key gone from the TSV is kept, its plural column with it',
              rc == 0 and u'并入旧表键 1' in out and u'带复数列 1' in out
              and b'Copied %zu items.' in kept, out)
        rc, out = repo.run('--check')
        check('script: --check agrees with the kept key',
              rc == 0 and u'--check OK（3 键，带复数列 1）' in out, out)
        rc, out = repo.run('--prune')
        check('script: --prune alone drops the key',
              rc == 0 and u'并入旧表键 0' in out and u'2 键写入' in out
              and b'Copied' not in read(repo.tab), out)

        pruned = read(repo.tab)
        write(os.path.join(repo.strings, 'p1.tsv'), u'你好\tHi again\n')
        rc, out = repo.run()
        check('script: a conflict stops the run and leaves the table as it was',
              rc == 1 and u'CONFLICT' in out and read(repo.tab) == pruned, out)
        write(os.path.join(repo.strings, 'p1.tsv'), u'键\tEnglish\t\n')
        rc, out = repo.run()
        check('script: a bad row stops the run and leaves the table as it was',
              rc == 1 and u'en_plural' in out and read(repo.tab) == pruned, out)
        write(os.path.join(repo.strings, 'p1.tsv'), u'键\tEnglish\tMany\n')
        rc, out = repo.run('--check')
        check('script: a new row with a plural column is not in the table yet',
              rc == 1 and read(repo.tab) == pruned, out)
        for name in os.listdir(repo.strings):
            os.remove(os.path.join(repo.strings, name))
        rc, out = repo.run()
        check('script: not one TSV stops the run',
              rc == 1 and u'base.tsv' in out and read(repo.tab) == pruned, out)
    finally:
        repo.close()


def main():
    try:
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    except AttributeError:
        pass
    before = read(REAL_TAB) if os.path.exists(REAL_TAB) else None
    mod, why = load_generator()
    if mod is None:
        print('test_gen_desktop_lang: REFUSED - %s; the scenarios could write '
              'into the real tree (nothing was run)' % why)
        return 2
    scenario_paths()
    scenario_tsv(mod)
    scenario_load(mod)
    scenario_render(mod)
    scenario_script()
    after = read(REAL_TAB) if os.path.exists(REAL_TAB) else None
    check('the real table is the same bytes before and after', before == after)
    print('test_gen_desktop_lang: %d checks, %d failed' % (checks, fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
