#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_desktop_lang.py - 桌面 zh→en 双语表生成器（P0 B 部；构建期专用）.

用法（仓库根）:
    python3 build/i18n/gen_desktop_lang.py            # 生成 desktop_lang_tab.h
    python3 build/i18n/gen_desktop_lang.py --check    # 校验已入库表与生成结果一致
    python3 build/i18n/gen_desktop_lang.py --prune    # 允许删除「TSV 里已没有的旧表键」

输入: build/i18n/strings/*.tsv（全部合并，按文件名序）。
输出: user/desktop/native/desktop_lang_tab.h（入库的生成物）。

TSV 格式约定（与本文件开头一致，审校版整体替换时照此办理）:
  - UTF-8、LF 行尾；'#' 开头的行是注释；空行忽略；
  - 首个非注释行若恰为 `zh\ten` 视为表头，跳过；
  - 每行两列: zh<TAB>en（zh=与源码 L_(...) 入参逐字节一致的中文原文；
    en=英文译文；两列都不得为空）；
  - 反斜杠转义约定: \\\\ -> 反斜杠, \\" -> 双引号, \\n -> 真换行,
    \\t -> 真制表符, \\r -> 真回车；其它「反斜杠+字符」原样保留（宽容）。
    值里的真换行/真制表符必须写成转义，否则该行列数错误直接报错；
  - 同一个 zh 在不同文件/行出现且 en 不一致 -> 报错退出（歧义必须
    在源头解决）；完全相同的行去重。

增量纪律（occ P-58 教训：全量再生成丢键）:
  默认把「已入库表中存在、但本轮 TSV 里没有」的键原样并入（重跑绝不
  丢键）；只有显式 --prune 才允许整表替换。C2/C3 双向机械检查由
  build/i18n/i18n_check_desktop.py 兜底。

排序: 按 zh 的 UTF-8 字节序。
C 转义由本脚本负责：反斜杠、双引号、真换行（\\n 输出为两个字符的反
斜杠+n 的 C 转义，即 C 字面量里的真转义，不是两个显示字符）、\\t。
出厂运行时全 C：本脚本只在构建期/施工期运行。
"""

import glob
import io
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
STRINGS_DIR = os.path.join(HERE, 'strings')
TAB_PATH = os.path.join(REPO, 'user/desktop/native/desktop_lang_tab.h')

ESCAPES = {'\\': '\\', '"': '"', 'n': '\n', 't': '\t', 'r': '\r'}


def unescape(text):
    """TSV 转义 -> 真实字符（宽容：未知转义原样保留）."""
    out = []
    i = 0
    while i < len(text):
        ch = text[i]
        if ch == '\\' and i + 1 < len(text):
            nxt = text[i + 1]
            out.append(ESCAPES.get(nxt, '\\' + nxt))
            i += 2
        else:
            out.append(ch)
            i += 1
    return ''.join(out)


def escape_c(text):
    """真实字符 -> C 字符串字面量转义（不含两端引号）。"""
    out = []
    for ch in text:
        if ch == '\\':
            out.append('\\\\')
        elif ch == '"':
            out.append('\\"')
        elif ch == '\n':
            out.append('\\n')
        elif ch == '\t':
            out.append('\\t')
        elif ch == '\r':
            out.append('\\r')
        else:
            out.append(ch)
    return ''.join(out)


def parse_tsv(path):
    """一个 TSV -> [(zh, en)]；格式错误抛 ValueError."""
    rows = []
    text = io.open(path, 'r', encoding='utf-8', newline='').read()
    if '\r' in text:
        raise ValueError('%s: 含 CR（须 LF 行尾）' % path)
    for lineno, raw in enumerate(text.split('\n'), 1):
        line = raw.strip('\n')
        if not line.strip() or line.startswith('#'):
            continue
        parts = line.split('\t')
        if len(parts) == 2 and parts[0] == 'zh' and parts[1] == 'en' and not rows:
            continue  # 表头
        if len(parts) != 2:
            raise ValueError('%s:%d: 应为两列 zh<TAB>en，实得 %d 列'
                             % (path, lineno, len(parts)))
        zh = unescape(parts[0])
        en = unescape(parts[1])
        if not zh:
            raise ValueError('%s:%d: zh 键为空' % (path, lineno))
        if not en:
            raise ValueError('%s:%d: en 译值为空（zh=%r）' % (path, lineno, zh))
        if '\n' in parts[0] or '\t' in parts[0] or '\r' in parts[0]:
            raise ValueError('%s:%d: zh 键含裸换行/制表符（须转义）'
                             % (path, lineno))
        rows.append((zh, en))
    return rows


def load_all():
    """合并全部 strings/*.tsv -> {zh: en}（冲突报错、重复去重）。"""
    merged = {}
    conflicts = []
    dups = 0
    paths = sorted(glob.glob(os.path.join(STRINGS_DIR, '*.tsv')))
    if not paths:
        raise ValueError('%s: 没有任何 TSV（至少需要 base.tsv）' % STRINGS_DIR)
    for path in paths:
        for zh, en in parse_tsv(path):
            if zh in merged:
                if merged[zh] != en:
                    conflicts.append((zh, merged[zh], en, path))
                else:
                    dups += 1
                continue
            merged[zh] = en
    if conflicts:
        for zh, old, new, path in conflicts[:20]:
            sys.stderr.write('CONFLICT zh=%r 旧=%r 新=%r (%s)\n'
                             % (zh, old, new, path))
        sys.stderr.write('gen_desktop_lang: 同一 zh 对应两个不同 en，'
                         '共 %d 条——请在 TSV 源头解决\n' % len(conflicts))
        sys.exit(1)
    return merged, dups


def parse_existing_tab():
    """已入库表的 zh 键 -> en（用于增量并入；没有/读不了返回 {}）。"""
    result = {}
    try:
        text = io.open(TAB_PATH, 'r', encoding='utf-8').read()
    except OSError:
        return result
    body = text[text.index('L_TAB[] = {'):] if 'L_TAB[] = {' in text else ''
    i = 0
    while True:
        i = body.find('{ "', i)
        if i < 0:
            break
        fields = []
        j = i + 1
        for _ in range(2):
            while body[j] != '"':
                j += 1
            j += 1
            buf = []
            while True:
                ch = body[j]
                if ch == '\\' and j + 1 < len(body):
                    buf.append(body[j:j + 2])
                    j += 2
                    continue
                if ch == '"':
                    break
                buf.append(ch)
                j += 1
            fields.append(''.join(buf))
            j += 1
        if len(fields) == 2:
            zh = unescape(fields[0])
            en = unescape(fields[1])
            result[zh] = en
        i = j
    return result


def render(table):
    lines = [
        '/* SPDX-License-Identifier: GPL-2.0 */',
        '/*',
        ' * desktop_lang_tab.h - 桌面 zh→en 双语表（生成物，勿手编）',
        ' *',
        ' * 由 build/i18n/gen_desktop_lang.py 从 build/i18n/strings/ 下全部 TSV',
        ' * 全量合并生成（TSV 格式与增量纪律见该脚本开头注释）。',
        ' * 键=zh 原文（与 L_() 入参逐字节一致）；en 缺键时 desktop_lang_get',
        ' * 回 zh（诚实降级，可见、可补译）。按 zh 的 UTF-8 字节序排序。',
        ' */',
        '#ifndef _DESKTOP_LANG_TAB_H',
        '#define _DESKTOP_LANG_TAB_H',
        '',
        'static const struct {',
        '\tconst char *zh;',
        '\tconst char *en;',
        '} L_TAB[] = {',
    ]
    for zh in sorted(table, key=lambda s: s.encode('utf-8')):
        lines.append('\t{ "%s", "%s" },' % (escape_c(zh), escape_c(table[zh])))
    lines += ['};', '', '#endif /* _DESKTOP_LANG_TAB_H */', '']
    return '\n'.join(lines)


def main():
    prune = '--prune' in sys.argv[1:]
    check = '--check' in sys.argv[1:]

    table, dups = load_all()
    kept_old = 0
    if not prune:
        old = parse_existing_tab()
        for zh, en in old.items():
            if zh not in table:
                table[zh] = en
                kept_old += 1

    content = render(table)
    if check:
        try:
            current = io.open(TAB_PATH, 'r', encoding='utf-8', newline='').read()
        except OSError:
            current = None
        if current != content:
            sys.stderr.write('gen_desktop_lang: --check 失败——'
                             'desktop_lang_tab.h 与 strings/*.tsv 不一致，'
                             '请重跑生成器\n')
            sys.exit(1)
        print('gen_desktop_lang: --check OK（%d 键）' % len(table))
        return 0

    io.open(TAB_PATH, 'w', encoding='utf-8', newline='\n').write(content)
    print('gen_desktop_lang: %d 键写入 %s（并入旧表键 %d，重复行去重 %d）'
          % (len(table), os.path.relpath(TAB_PATH, REPO), kept_old, dups))
    return 0


if __name__ == '__main__':
    sys.exit(main())
