#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_i18n_check_desktop.py - 机械检查脚本的自测（构建期专用）.

用法:
    python3 tests/build/i18n/test_i18n_check_desktop.py

检查脚本是多语言施工的门：它自己错了，漏译就会静默放行（对抗性复查
抓到过 C3 恒为假——包了但不在表里的键一个都报不出来）。这里先直接调
扫描器逐条断言识别结果，再在临时目录里搭最小的仓库骨架，逐个场景跑
检查脚本本体（AIK_I18N_REPO 接缝），断言退出码与关键输出。
只依赖 python3 stdlib；临时目录用完即删。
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
                      'i18n_check_desktop.py')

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


def table(rows):
    """最小的一份生成表，形状同 gen_desktop_lang.py 的输出：两字段的行
    复数列为 NULL，三字段的行（zh, en, en_plural）带复数串。"""
    def row(item):
        if len(item) == 2:
            return '\t{ "%s", "%s", NULL },\n' % item
        return '\t{ "%s", "%s", "%s" },\n' % item
    body = ''.join(row(item) for item in rows)
    return ('/* generated */\n'
            'static const struct { const char *zh, *en, *en_plural; } L_TAB[] = {\n'
            + body + '};\n')


class Repo(object):
    """临时目录里的最小仓库骨架：一个源文件、表、显示点清单、基线。"""

    def __init__(self, source, rows, display_keys=(), name='a.c'):
        self.root = tempfile.mkdtemp(prefix='aik-i18n-check-')
        self.native = os.path.join(self.root, 'user', 'desktop', 'native')
        i18n = os.path.join(self.root, 'build', 'i18n')
        os.makedirs(self.native)
        os.makedirs(i18n)
        self.name = name
        write(os.path.join(self.native, 'desktop_lang_tab.h'), table(rows))
        write(os.path.join(self.native, name), source)
        write(os.path.join(i18n, 'desktop_lang_display_keys.txt'),
              u''.join(k + u'\n' for k in display_keys))

    def rewrite(self, source):
        write(os.path.join(self.native, self.name), source)

    def run(self, *args):
        env = dict(os.environ)
        env['AIK_I18N_REPO'] = self.root
        env['PYTHONIOENCODING'] = 'utf-8'
        proc = subprocess.run([sys.executable, SCRIPT] + list(args), env=env,
                              stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT)
        return proc.returncode, proc.stdout.decode('utf-8', 'replace')

    def freeze(self):
        """按当前源码重写基线：之后 C5 只反映场景自己引入的差异。

        只要求基线写出来：场景自己缺的键会让 C2/C3/C4 照常报失败，
        脚本因此返回 1，这不是这里要看的事。"""
        _rc, out = self.run('--update-baseline')
        check('update-baseline writes the baseline',
              u'C5: 基线已重写' in out
              and os.path.isfile(os.path.join(self.root, 'build', 'i18n',
                                              'cjk_strings_baseline.txt')),
              out)

    def close(self):
        shutil.rmtree(self.root, ignore_errors=True)


def scenario_scanner(mod):
    """纯扫描器：每个字面量的身份与合并结果。"""
    source = (
        'void f(void)\n'
        '{\n'
        '\t/* "块注释里的中文" L_( */\n'
        '\t// "行注释里的中文"\n'
        "\tif (c == '\"')\n"
        '\t\tputchar(QUOTE);\n'
        '\tstrcmp(L_(name), "对比的中文");\n'
        '\tdraw(L_("前半" "后半"));\n'
        '\tjoin("左" "右");\n'
        '\tconst char *e = L_("说\\"你好\\"");\n'
        '\tspanning(buf, n,\n'
        '\t         L_("跨行的句子"),\n'
        '\t         x);\n'
        '\tPOOL("以大写 L 结尾的宏");\n'
        '\tconst char *d = desktop_lang_display( "显示点" );\n'
        '\tg(my_desktop_lang_display("像显示点"));\n'
        '\tsnprintf(b, n, LN_("带计数的中文 %zu 项。"), count);\n'
        '\tsay(cut ? LN_("剪切 %zu 项", n) : LN_("复制 %zu 项", n), n);\n'
        '\tPOOLN_("以 N 结尾的宏");\n'
        '\tmy_LN_("像带计数的中文");\n'
        '\tplain = "英文 only";\n'
        '}\n')
    root = tempfile.mkdtemp(prefix='aik-i18n-scan-')
    path = os.path.join(root, 'x.c')
    write(path, source)
    try:
        got = mod.scan_file(path)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    want = [
        (7, None, u'对比的中文'),
        (8, 'L', u'前半后半'),
        (9, None, u'左右'),
        (10, 'L', u'说\\"你好\\"'),
        (12, 'L', u'跨行的句子'),
        (14, None, u'以大写 L 结尾的宏'),
        (15, 'display', u'显示点'),
        (16, None, u'像显示点'),
        (17, 'LN', u'带计数的中文 %zu 项。'),
        (18, 'LN', u'剪切 %zu 项'),
        (18, 'LN', u'复制 %zu 项'),
        (19, None, u'以 N 结尾的宏'),
        (20, None, u'像带计数的中文'),
        (21, None, u'英文 only'),
    ]
    got = [(line, kind, text) for line, _func, text, kind in got]
    check('scanner: the literals, their lines, their kinds',
          got == want, '\n got  %r\n want %r' % (got, want))


PATHS = ('NATIVE', 'TAB_PATH', 'DISPLAY_KEYS_PATH', 'BASELINE_PATH')


def under(path, root):
    try:
        return os.path.commonpath([os.path.abspath(path), root]) == root
    except (TypeError, ValueError):
        return False


def load_checker():
    """按接缝加载检查脚本本体 -> (模块, 不拒绝时的空串 | 拒绝的原因)。

    接缝必须盖住读写的每一个路径：只盖住源码根的接缝下，一次
    --update-baseline 会写进真仓库（这份自测开发时真发生过两次）。"""
    probe = tempfile.mkdtemp(prefix='aik-i18n-seam-')
    saved = os.environ.get('AIK_I18N_REPO')
    os.environ['AIK_I18N_REPO'] = probe
    try:
        spec = importlib.util.spec_from_file_location('i18n_check_desktop',
                                                      SCRIPT)
        mod = importlib.util.module_from_spec(spec)
        try:
            spec.loader.exec_module(mod)
        except Exception as error:    # 被测脚本自己坏了：一个场景都不跑
            return None, 'the check script does not load (%r)' % (error,)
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


def scenario_clean():
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tconst char *a = L_("你好");\n'
        '\tsnprintf(b, n, L_("已保存 %d 项"), count);\n'
        '\tconst char *c = desktop_lang_display("超级画布");\n'
        '}\n',
        [(u'你好', 'Hello'), (u'已保存 %d 项', 'Saved %d items'),
         (u'超级画布', 'Super Canvas')])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('clean: strict rc=0', rc == 0, out)
    check('clean: two wrapped, one display point, none unwrapped',
          u'L_() 已包裹 2，显示点 1，未包裹 0' in out, out)
    check('clean: C3 counts both kinds',
          u'L_() 键 2 个、显示点字面量 1 个全部在表' in out, out)
    rc, out = repo.run('--strict', '--files', 'a.c')
    check('clean: --files strict rc=0', rc == 0, out)
    repo.close()


def scenario_counted():
    """LN_( 与 L_( 同等对待：C1 算已包裹、C3 键必须在表里、与 L 键一起计数；
    形似调用（前面还有标识符字符）算未包裹。表的第三字段是复数串还是
    NULL，检查脚本都读得出 zh/en。"""
    rows = [(u'在表里', 'Listed'),
            (u'已复制 %zu 项。', 'Copied %zu item.', 'Copied %zu items.'),
            (u'已剪切 %zu 项。', 'Cut %zu item.', 'Cut %zu items.')]
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tconst char *a = L_("在表里");\n'
        '\tsnprintf(b, n, LN_("已复制 %zu 项。"), count);\n'
        '\tsay(cut ? LN_("已剪切 %zu 项。", n) : LN_("已复制 %zu 项。", n), n);\n'
        '}\n', rows)
    repo.freeze()
    rc, out = repo.run('--strict')
    check('LN_: keys in the table pass strict, with a plural string or NULL in the rows',
          rc == 0, out)
    check('LN_: counted as wrapped together with the L keys',
          u'L_() 已包裹 4，显示点 0，未包裹 0' in out, out)
    check('LN_: C3 counts them together with the L keys',
          u'L_() 键 3 个、显示点字面量 0 个全部在表' in out, out)
    check('LN_: the table is read whatever its third field',
          u'表行数：3；' in out and u'带复数列 2 行' in out and u'C2: OK' in out, out)
    check('LN_: every LN key has its plural column (C6)',
          u'C6: OK（LN_() 键 2 个全部带复数列）' in out, out)
    check('LN_: every plural row is asked for through LN_ (C7)',
          u'C7: OK（带复数列 2 行全部经 LN_() 取，无残留 L_() 调用）' in out, out)
    repo.close()

    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tconst char *a = L_("在表里");\n'
        '\tsnprintf(b, n, LN_("带计数却不在表里 %zu"), count);\n'
        '\tsnprintf(b, n, LN_("另一个缺键 %zu"), count);\n'
        '}\n', [(u'在表里', 'Listed')])
    repo.freeze()
    rc, out = repo.run()
    check('LN_: a key outside the table fails C3 even not strict',
          rc == 1, out)
    check('LN_: counts the missing keys together with the L keys',
          u'2 个 L_() 键不在表里' in out, out)
    check('LN_: names them',
          u'C3-MISSING "带计数却不在表里 %zu"' in out
          and u'C3-MISSING "另一个缺键 %zu"' in out, out)
    check('LN_: a missing key is still a wrapped literal for C1',
          u'L_() 已包裹 3，显示点 0，未包裹 0' in out, out)
    check('LN_: a key outside the table is C3\'s to report, not C6\'s',
          u'C6: OK' in out and u'C6-NO-PLURAL' not in out, out)
    repo.close()

    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tsnprintf(b, n, POOLN_("像带计数的中文"));\n'
        '\tg(my_LN_("也像带计数"));\n'
        '}\n', [])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('LN_: look-alike calls are unwrapped literals',
          rc == 1 and u'L_() 已包裹 0，显示点 0，未包裹 2' in out, out)
    repo.close()


def old_table(rows):
    """两字段的表：生成器加复数列之前的形状。"""
    body = ''.join('\t{ "%s", "%s" },\n' % (zh, en) for zh, en in rows)
    return ('/* generated */\n'
            'static const struct { const char *zh, *en; } L_TAB[] = {\n'
            + body + '};\n')


def scenario_plural_consistency(mod):
    """C6：LN_( 的键在表里要带复数列；C7：带复数列的行要由 LN_( 取、且不再
    经 L_( 取。两者恒为硬失败（非 strict 也失败）。表的第三字段是引号串、
    NULL 还是没有（两字段的旧表），检查脚本都读得出。"""
    plain = (u'已复制 %zu 项。', 'Copied %zu items.')
    both = (u'已复制 %zu 项。', 'Copied %zu item.', 'Copied %zu items.')

    # C6：LN_ 取一个没有第三列的键（NULL 的三字段表、两字段的旧表都一样）
    for name, text in (('a NULL third field', table([plain])),
                       ('the two-field table of an earlier generator', old_table([plain]))):
        repo = Repo('void f(void)\n{\n\tsnprintf(b, n, LN_("已复制 %zu 项。"), count);\n}\n', [])
        write(os.path.join(repo.native, 'desktop_lang_tab.h'), text)
        repo.freeze()
        rc, out = repo.run()
        check('C6: an LN key without a plural column (%s) fails even not strict'
              % name, rc == 1, out)
        check('C6: names it (%s)' % name,
              u'C6: FAIL — 1 个 LN_() 键在表里没有复数列' in out
              and u'C6-NO-PLURAL "已复制 %zu 项。"' in out, out)
        check('C6: the row itself is still a table row (%s)' % name,
              u'表行数：1；' in out and u'带复数列 0 行' in out
              and u'C2: OK' in out and u'C3: OK' in out and u'C7: OK' in out, out)
        repo.close()

    # C7：带复数列的行只剩 L_( 的调用点
    repo = Repo('void f(void)\n{\n\tsnprintf(b, n, L_("已复制 %zu 项。"), count);\n}\n',
                [both])
    repo.freeze()
    rc, out = repo.run()
    check('C7: a plural row still asked for through L_ only fails even not strict',
          rc == 1, out)
    check('C7: says it has no LN call site, and that the L call site remains',
          u'C7: FAIL — 1 个带复数列的表行没有 LN_() 调用点，0 个仍在经 L_() 取' in out
          and u'C7-NO-LN "已复制 %zu 项。"  (L_() 调用点仍在)' in out, out)
    check('C7: the L key is in the table, so C3 is quiet',
          u'C3: OK' in out and u'C6: OK' in out, out)
    repo.close()

    # C7：一处调用点都没有（C2 也报它，各报各的）
    repo = Repo('void f(void)\n{\n\treturn;\n}\n', [both])
    repo.freeze()
    rc, out = repo.run()
    check('C7: a plural row nobody asks for fails',
          rc == 1 and u'C7-NO-LN "已复制 %zu 项。"' in out
          and u'C7-NO-LN "已复制 %zu 项。"  (L_()' not in out, out)
    check('C7: a row no literal names is C2\'s too',
          u'C2-ORPHAN "已复制 %zu 项。"' in out, out)
    repo.close()

    # C7：LN_( 与 L_( 并存
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tsnprintf(b, n, LN_("已复制 %zu 项。", count), count);\n'
        '\tsay(L_("已复制 %zu 项。"), count);\n'
        '}\n', [both])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C7: a plural row asked for through both LN_ and L_ fails strict',
          rc == 1, out)
    check('C7: names it as mixed, and not as missing its LN call site',
          u'0 个带复数列的表行没有 LN_() 调用点，1 个仍在经 L_() 取' in out
          and u'C7-MIXED "已复制 %zu 项。"' in out and u'C7-NO-LN' not in out, out)
    check('C7: the LN key does have its plural column',
          u'C6: OK（LN_() 键 1 个全部带复数列）' in out, out)
    repo.close()

    # 两处 LN_ 调用点、同一键：一个键只算一次
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tsnprintf(b, n, LN_("已复制 %zu 项。", count), count);\n'
        '\tsay(LN_("已复制 %zu 项。", n), n);\n'
        '}\n', [both])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C6/C7: the same key asked for twice is one key, and all is well',
          rc == 0 and u'C6: OK（LN_() 键 1 个全部带复数列）' in out
          and u'C7: OK（带复数列 1 行全部经 LN_() 取，无残留 L_() 调用）' in out
          and u'带复数列 1 行' in out, out)
    repo.close()

    # 读表本身：三字段的引号串 / NULL、两字段的旧表，混在一张表里也读得出；
    # 第三列里的转义原样解回。
    root = tempfile.mkdtemp(prefix='aik-i18n-tab-')
    saved = mod.TAB_PATH
    mod.TAB_PATH = os.path.join(root, 'desktop_lang_tab.h')
    try:
        write(mod.TAB_PATH,
              'static const struct { const char *zh; const char *en; '
              'const char *en_plural; } L_TAB[] = {\n'
              '\t{ "一", "One", NULL },\n'
              '\t{ "二", "Two \\"2\\"" },\n'
              '\t{ "三", "Three\\nline", "Threes\\nlines" },\n'
              '\t{ "四", "Four" },\n'
              '};\n')
        check('table: every shape of row in one table is read',
              mod.parse_tab_rows() == {u'一': ('One', None), u'二': ('Two "2"', None),
                                       u'三': ('Three\nline', 'Threes\nlines'),
                                       u'四': ('Four', None)},
              repr(mod.parse_tab_rows()))
        check('table: parse_tab_keys gives the second column of the same rows',
              mod.parse_tab_keys() == {u'一': 'One', u'二': 'Two "2"',
                                       u'三': 'Three\nline', u'四': 'Four'},
              repr(mod.parse_tab_keys()))
        write(mod.TAB_PATH, old_table([(u'一', 'One'), (u'二', 'Two')]))
        check('table: the two-field table reads with no plural column',
              mod.parse_tab_rows() == {u'一': ('One', None), u'二': ('Two', None)},
              repr(mod.parse_tab_rows()))
    finally:
        mod.TAB_PATH = saved
        shutil.rmtree(root, ignore_errors=True)


def scenario_key_outside_table():
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tconst char *a = L_("在表里");\n'
        '\tconst char *b = L_("不在表里");\n'
        '\tconst char *c = L_("另一个缺键");\n'
        '}\n',
        [(u'在表里', 'Listed')])
    repo.freeze()
    rc, out = repo.run()
    check('C3: a wrapped key outside the table fails even not strict',
          rc == 1, out)
    check('C3: counts the missing keys', u'2 个 L_() 键不在表里' in out, out)
    check('C3: names the first', u'C3-MISSING "不在表里"' in out, out)
    check('C3: names the second', u'C3-MISSING "另一个缺键"' in out, out)
    repo.close()


def scenario_display_point():
    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tconst char *c = desktop_lang_display("新壁纸");\n'
        '\tconst char *d = desktop_lang_display( "在表里" );\n'
        '}\n',
        [(u'在表里', 'Listed')], display_keys=[u'在表里'])
    repo.freeze()
    rc, out = repo.run()
    check('display: a display literal outside the table fails',
          rc == 1, out)
    check('display: names it', u'C3-DISPLAY-MISSING "新壁纸"' in out, out)
    check('display: the one in the table is not reported',
          u'C3-DISPLAY-MISSING "在表里"' not in out, out)
    rc, out = repo.run('--strict')
    check('display: strict fails on the missing key only', rc == 1, out)
    check('display: display literals never count as unwrapped',
          u'显示点 2，未包裹 0' in out, out)
    repo.close()

    repo = Repo(
        'void f(void)\n'
        '{\n'
        '\tg(my_desktop_lang_display("像显示点"));\n'
        '}\n',
        [(u'像显示点', 'Look-alike')])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('display: a look-alike call is an unwrapped literal',
          rc == 1 and u'未包裹 1' in out, out)
    repo.close()


def scenario_unwrapped():
    source = ('void f(void)\n'
              '{\n'
              '\tconst char *a = "未包裹的中文";\n'
              '}\n')
    repo = Repo(source, [])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C1: an unwrapped literal fails strict',
          rc == 1 and u'C1: FAIL（--strict）' in out, out)
    check('C1: names file and line', u'C1-UNWRAPPED a.c:3' in out, out)
    rc, out = repo.run()
    check('C1: not strict only reports',
          rc == 0 and u'C1: 报告模式' in out, out)
    repo.close()

    repo = Repo('void f(void)\n{\n\tchar c = \'"\';\n}\n', [])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C1: a quote inside a character literal opens nothing',
          rc == 0 and u'字面量 0 条' in out, out)
    repo.close()


def scenario_allowlist(mod):
    both = ('void f(void)\n'
            '{\n'
            '\tconst char *rows[] = { "外观 主题 壁纸", "键盘 拼音 输入法" };\n'
            '\tconst char *x = "没有豁免的中文";\n'
            '}\n')
    repo = Repo(both, [], name='workspace.c')
    repo.freeze()
    rc, out = repo.run('--strict')
    check('allowlist: the keyword rows are exempt, the other literal is not',
          rc == 1 and u'允许清单命中 2 条（整条相等 0，片段 2）；未包裹且未豁免 1 条' in out
          and u'C1-UNWRAPPED workspace.c:4' in out, out)
    repo.close()
    repo = Repo(both.replace('\tconst char *x = "没有豁免的中文";\n', ''),
                [], name='workspace.c')
    repo.freeze()
    rc, out = repo.run('--strict')
    check('allowlist: keyword rows alone pass strict', rc == 0, out)
    repo.close()
    repo = Repo(both, [], name='shell.c')
    repo.freeze()
    rc, out = repo.run('--strict')
    check('allowlist: an exemption belongs to its file',
          rc == 1 and u'允许清单命中 0 条（整条相等 0，片段 0）；未包裹且未豁免 3 条' in out, out)
    repo.close()

    # An entry is a whole literal unless it starts with ~: a literal that
    # merely contains an allowed word is not allowed (a new unwrapped
    # "删除失败" must not ride on the entry for "删除").
    saved = dict(mod.ALLOWLIST)
    try:
        mod.ALLOWLIST['x.c'] = [u'删除', u'~跳过']
        check('allowlist: an entry that is the whole literal allows it',
              mod.allowlisted('x.c', u'删除') == 'whole')
        check('allowlist: a literal that only contains the entry is not allowed',
              mod.allowlisted('x.c', u'删除失败') is None
              and mod.allowlisted('x.c', u'彻底删除') is None
              and mod.allowlisted('x.c', u' 删除') is None)
        check('allowlist: a ~ entry allows what contains it, and only that',
              mod.allowlisted('x.c', u'跳过并继续') == 'part'
              and mod.allowlisted('x.c', u'跳过') == 'part'
              and mod.allowlisted('x.c', u'取消') is None)
        check('allowlist: an entry allows nothing in another file',
              mod.allowlisted('y.c', u'删除') is None)
        mod.ALLOWLIST['x.c'] = [u'~']
        check('allowlist: a bare ~ allows nothing',
              mod.allowlisted('x.c', u'任何中文') is None)
    finally:
        mod.ALLOWLIST.clear()
        mod.ALLOWLIST.update(saved)
    check('allowlist: the real entries are restored',
          all(v == saved[k] for k, v in mod.ALLOWLIST.items()))


def scenario_table_key_without_source():
    source = 'void f(void)\n{\n\tconst char *a = L_("在表里");\n}\n'
    rows = [(u'在表里', 'Listed'), (u'孤儿键', 'Orphan')]
    repo = Repo(source, rows)
    repo.freeze()
    rc, out = repo.run()
    check('C2: a table key neither in the sources nor a display key fails',
          rc == 1 and u'C2-ORPHAN "孤儿键"' in out, out)
    repo.close()
    repo = Repo(source, rows, display_keys=[u'孤儿键'])
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C2: a registered display key covers it, and C4 is satisfied',
          rc == 0, out)
    repo.close()
    repo = Repo(source, [(u'在表里', 'Listed')],
                display_keys=[u'清单里有表里没有'])
    repo.freeze()
    rc, out = repo.run()
    check('C4: a display key outside the table fails',
          rc == 1 and u'C4-MISSING "清单里有表里没有"' in out, out)
    repo.close()

def scenario_plain_key():
    """A row of the table that holds no Chinese: the way two sentences are
    joined differs between the tiers, so it is looked up through L_(). The
    scanner keeps the literals with Chinese alone; C2 looks for such keys in
    the sources by their text, or every such row is an orphan for good."""
    source = ('void f(void)\n{\n'
              '\tsnprintf(b, n, L_("%s%s"), L_("第一句。"), L_("第二句。"));\n'
              '}\n')
    rows = [(u'%s%s', '%s %s'), (u'第一句。', 'First.'), (u'第二句。', 'Second.')]
    repo = Repo(source, rows)
    repo.freeze()
    rc, out = repo.run('--strict')
    check('C2: a key without Chinese that L_() names is no orphan', rc == 0, out)
    check('C1: the key without Chinese is not a literal of the count',
          u'含 CJK 的字符串字面量 2 条' in out, out)
    repo.close()
    repo = Repo('void f(void)\n{\n\tconst char *a = L_("在表里");\n}\n',
                [(u'在表里', 'Listed'), (u'%s%s', '%s %s')])
    repo.freeze()
    rc, out = repo.run()
    check('C2: a key without Chinese that no L_() names is an orphan',
          rc == 1 and u'C2-ORPHAN "%s%s"' in out, out)
    repo.close()


def scenario_baseline():
    repo = Repo('void f(void)\n{\n\tconst char *a = "第一处中文";\n}\n', [])
    repo.freeze()
    rc, out = repo.run()
    check('C5: an equal multiset passes', rc == 0 and u'C5: OK' in out, out)
    repo.rewrite('void f(void)\n'
                 '{\n'
                 '\tconst char *a = "第一处中文";\n'
                 '\tconst char *b = "第一处中文";\n'
                 '}\n')
    rc, out = repo.run()
    check('C5: one more occurrence fails (it is a multiset)',
          rc == 1 and u'C5-SOURCE-ONLY' in out, out)
    repo.rewrite('void f(void)\n{\n\tconst char *a = "改过的中文";\n}\n')
    rc, out = repo.run()
    check('C5: a changed byte fails on both sides',
          rc == 1 and u'C5-BASELINE-ONLY' in out and u'C5-SOURCE-ONLY' in out,
          out)
    repo.close()


def main():
    try:
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    except AttributeError:
        pass
    mod, why = load_checker()
    if mod is None:
        print('test_i18n_check_desktop: REFUSED - %s; the scenarios could '
              'write into the real tree (nothing was run)' % why)
        return 2
    # 真仓库的基线：场景前后必须是同一串字节（接缝之外的最后一道栏）
    real = os.path.join(HERE, '..', '..', '..', 'build', 'i18n',
                            'cjk_strings_baseline.txt')
    with io.open(real, 'rb') as f:
        before = f.read()
    scenario_scanner(mod)
    scenario_clean()
    scenario_counted()
    scenario_plural_consistency(mod)
    scenario_key_outside_table()
    scenario_display_point()
    scenario_unwrapped()
    scenario_allowlist(mod)
    scenario_table_key_without_source()
    scenario_plain_key()
    scenario_baseline()
    with io.open(real, 'rb') as f:
        check('the real baseline is the same bytes before and after',
              f.read() == before)
    print('test_i18n_check_desktop: %d checks, %d failed'
          % (checks, fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
