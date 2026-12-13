#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""i18n_check_desktop.py - 桌面 i18n 机械检查（P0 B 部；构建期专用）.

用法（仓库根或任意目录）:
    python3 build/i18n/i18n_check_desktop.py              # 全套（C1 非 strict）
    python3 build/i18n/i18n_check_desktop.py --strict     # C1 违规也算失败
    python3 build/i18n/i18n_check_desktop.py --files workspace.c shell.c
                                                          # C1 只扫这些文件
    python3 build/i18n/i18n_check_desktop.py --update-baseline
                                                          # 重生成 C5 基线

检查项：
  C1 包裹覆盖：扫 user/desktop/native/ 根下 *.[ch]（机制文件
     desktop_lang.c/.h/desktop_lang_tab.h 除外——表本身就是中文）里含
     CJK 的字符串字面量；凡既不在 L_(...) / LN_(...) 内、也不是
     desktop_lang_display 的直接字面量、又不在允许清单里的 → 报出
     （--strict 才失败）。
     允许清单 = 文件 + 内容片段（不依赖行号）：
       * canvas_layout.c 的出厂布局 JSON 模板 4 条；
       * shell.c 的 AI 画布提示词（canvas_prompt，1 条拼接串）；
       * workspace.c 的设置搜索关键词行 11 条（zh+en 混合索引）。
  C2 表键 ⊆ 源码字面量 ∪ 显示点补充键（防丢键/键漂移，occ P-58）。
     不含中文、直接写在 L_(…) 里的键也算源码字面量（只放占位符的
     一行：两种语言之间只有写法不同）。
  C3 源码 L_( 键 ⊆ 表键；LN_( 键同等对待（同一张表、同一个键空间，
     同样必须在表里）；desktop_lang_display("…") 的直接字面量同样
     ⊆ 表键（防表漏译静默回落——显示点查不到，英文档也会显示中文）。
  C4 desktop_lang_display_keys.txt 每行 ⊆ 表键。
  C6 用了 LN_( 的键，表里那一行必须带复数列（en_plural，TSV 第三列）。
     没有第三列时 LN_ 对任何 n 都给 en——英文档要么 n≠1 显示单数、
     要么 n==1 显示复数（"Copied 1 items."），静默错，所以恒为硬失败。
  C7 带复数列的表行必须至少有一处 LN_( 调用点，且不得再经 L_( 取
     （这类行的第二列已是单数，L_( 对任何 n 都给单数）。恒为硬失败。
  C5 中文字面量多重集与基线相等（build/i18n/cjk_strings_baseline.txt；
     基线由 --update-baseline 生成并入库。基线口径 = 表格键尚未包裹
     的提交态；任何「改中文文案」的施工都会破坏 C5——这是中文逐字节
     不变的机械门。合并其它波次后如文案确有增删，由验收人重跑
     --update-baseline 并在提交说明里注明）。

只依赖 python3 stdlib；出厂运行时全 C，本脚本只在构建期/施工期运行。
"""

import glob
import io
import os
import re
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
# 自测接缝：AIK_I18N_REPO 指向另一个仓库根（只有 test_i18n_check_desktop.py
# 用）。读写的一切路径都从仓库根派生，接缝才盖得住（基线是会被写的）。
REPO = (os.environ.get('AIK_I18N_REPO') or
        os.path.dirname(os.path.dirname(HERE)))
NATIVE = os.path.join(REPO, 'user', 'desktop', 'native')
I18N = os.path.join(REPO, 'build', 'i18n')
TAB_PATH = os.path.join(NATIVE, 'desktop_lang_tab.h')
DISPLAY_KEYS_PATH = os.path.join(I18N, 'desktop_lang_display_keys.txt')
BASELINE_PATH = os.path.join(I18N, 'cjk_strings_baseline.txt')
STRINGS_DIR = os.path.join(I18N, 'strings')

# 机制文件本身不入 C1/C5 扫描（表即中文，扫描会把表键当字面量）
EXCLUDED_FILES = {'desktop_lang.c', 'desktop_lang.h', 'desktop_lang_tab.h'}

CJK = re.compile(r'[\u4e00-\u9fff\u3000-\u303f\uff00-\uffef\u2018\u2019\u201c\u201d]')
KEYWORDS = {'if', 'while', 'for', 'switch', 'return', 'else', 'do', 'sizeof'}

# C1 允许清单：文件 -> 条目（不依赖行号）。
#   普通条目是一个完整的字面量：与字面量原文逐字相等才放行。
#   以 ~ 开头的条目是片段：字面量原文含它即放行；只用于拼接串里的那一段、
#   或搜索索引行这类以固定词开头的数据行。每一条旁边写明理由。
#   一条放行只对「未包裹」的字面量生效；放行数与片段命中数随检查结果打印。
ALLOWLIST = {
    'canvas_layout.c': [
        r'~{\"id\":\"ram\"',
        r'~{\"id\":\"disk\"',
        r'~{\"id\":\"now\",\"type\":\"card\",\"rect\":[8,0,4,3]',
        r'~{\"id\":\"now\",\"type\":\"card\",\"rect\":[0,0,5,3]',
        # P2：存储值（写入点绝不翻，显示点 desktop_lang_display 查表）
        '峡湾晨光',
        '赤岩暮色',
        '素色',
        '定时提醒',
        # 另三条模板标题：文件作用域数组的 C 静态初始化不能带 L_()，
        # 在唯一取值点 canvas_template_title() 逐帧查表（L_）。
        '出厂布局',
        '工作布局',
        '专注布局',
    ],
    'shell.c': [
        # AI 画布提示词（canvas_prompt；协议文本，不翻）。拼接串逐行分段，
        # 唯一含 CJK 的段是示例 JSON 的 label（「时间」）——就放行该段。
        '~\\"label\\":\\"时间\\"',
        # 会话无标题时的占位名：存储值（shell.c 在会话与总览到达时以 zh
        # 字节写入 workspace.title / sessions[].title，随后进入
        # activity[].session_title）；显示点经 workspace_session_title()
        # 查表，语言运行中切换后占位名随之变化。显示点那份仍包 L_()。
        '未命名会话',
    ],
    'workspace.c': [
        # 设置搜索关键词行（zh+en 混合索引，11 条；find_preset 消费）：
        # 行以这几个词开头，后面还有别的词，所以是片段。
        '~外观 主题 壁纸',
        '~键盘 拼音 输入法',
        '~显示 分辨率 缩放',
        '~声音 音频 麦克风',
        '~网络 接口 连接',
        '~账号 用户 席位',
        '~ai 模型 连接 供应商',
        '~ai 默认模型 当前模型',
        '~ai 侧边助手 悬浮',
        '~ai 记忆 长期记忆',
        '~ai 对话 输入 发送',
        # 设置搜索关键词行（zh+en 混合索引，11 条；find_preset 消费）
        # P3 包裹（语言行）：SETTINGS_CATEGORIES 与 MODEL_PRESETS 是静态
        # const 结构表，C 初始化器不能调用 L_()——字符串在结构里保持原样，
        # 绘制点包 L_()（分类标题/副标题在页面头与侧栏，预设卡名/标语在
        # 预设卡）；末一条是新增「语言」分类的关键词行，contains_icase
        # 消费、永不绘制（与上面 11 条同性质）。
        '外观',
        '键盘',
        '显示',
        '声音',
        '网络',
        '账号',
        '语言',
        '模型与连接',
        '默认模型',
        '侧边助手',
        'AI 记忆',
        '对话输入',
        '当前主题、壁纸风格与桌面视觉',
        '输入法、快捷键与文本编辑交互反馈',
        '分辨率、缩放与本机实时资源状态',
        '本机音频设备、语音听写与播报开关',
        '本地网络接口状态与远端安全边界',
        '当前登录席位、会话隔离与配置边界',
        '切换桌面界面语言（中文 / English），立即生效',
        '查看当前生效默认模型与快捷切换入口',
        '悬浮入口、固定任务/会话、静默模式与快捷键',
        '席位长期记忆授权状态与隐私隔离边界',
        '发送按键（Enter / Ctrl+Enter）与上下文用量圆环',
        '语言 language 中文 英文 english',
        '自定义接口',
        '任意 OpenAI 兼容或 Anthropic 接口',
        'OpenAI 兼容 · deepseek-chat / reasoner',
        'OpenAI 兼容 · gpt-4o / gpt-4.1-mini',
        'OpenAI 兼容 · Kimi / moonshot-v1',
        # 「模型与连接」分类的副标题：静态结构表里的字面量，页面头经
        # L_(cat->subtitle) 绘制；此前只是因为含着预设名「自定义接口」
        # 才被片段放行，按整条相等的规则须自己登记。
        '常用供应商预设（含 DeepSeek）、自定义接口、测试与保存',
    ],
    'file_browser.c': [
        # 数据，不是文案：resolve_localized_subdir 在磁盘上查找的本机化目录名
        # （XDG 习惯名之外的中文目录名）；侧栏标签那份已在产生点 L_("下载")/L_("图片")。
        '下载',
        '图片',
    ],
    'files_ui.c': [
        # 静态初始化器不能调用 L_()（C 要求常量初始化），文案全部在最终绘制点
        # 过 L_()：工具栏 button(L_(tools[...].label))、对话框按钮
        # L_(dialog_label(...))、侧栏提示 L_(line)。数组内容与表键一一对应。
        # 工具栏标签（tools[]）：
        '新建文件夹', '复制', '剪切', '粘贴', '删除', '弹出', '设为壁纸', '排序', '刷新', '隐藏文件',
        # 对话框答案数组（conflict[]/merge[]/keep[]）：
        '替换', '跳过', '自动重命名', '取消', '合并',
        # 侧栏快捷键提示（hints[]）：
        'Enter 打开', 'Backspace 上一级', '空格 增选 · Ctrl+A 全选', 'Ctrl+C / X / V',
        '复制、剪切、粘贴', 'Delete 移到回收站', 'F2 重命名', 'Ctrl+F 搜索',
        'Ctrl+N 新建文件夹',
        # 取图说明（picking[]）：
        'Enter 或「设为壁纸」', '使用选中的图片。', '支持 JPG、PNG、', 'BMP 和 WebP。',
    ],
    'canvas_store.c': [
        # P2：存储默认标题（sqlite 写入点恒存 zh 字节；写入点格式与
        # 显示辅助函数 canvas_title_display 共用同一份「画布 %」字面量，
        # 显示查表走同一键）。
        '超级画布',
        '画布 %',
    ],
    'app_catalog.c': [
        # P2：内置 Files 项的显示名。文件作用域 const 对象的 C 静态
        # 初始化不能带 L_()；显示点（canvas_ui.c draw_apps）经
        # desktop_lang_display(item->name) 查表，排序/搜索仍按 zh 字节。
        '文件管理器',
    ],
}


def allowlisted(rel, toktext):
    """'whole' when an entry is the whole literal, 'part' when a ~ entry is in
    it, None when nothing allows it."""
    for entry in ALLOWLIST.get(rel, []):
        if entry[:1] == '~':
            if len(entry) > 1 and entry[1:] in toktext:
                return 'part'
        elif entry == toktext:
            return 'whole'
    return None


def detect_func(raw):
    """Kernel-style: function definitions start at column 0."""
    if not raw or raw[0] in ' \t#}':
        return None
    p = raw.find('(')
    if p <= 0:
        return None
    head = raw[:p]
    if ';' in head:
        return None
    e = p
    while e > 0 and (raw[e - 1].isalnum() or raw[e - 1] == '_'):
        e -= 1
    if e == p:
        return None
    name = raw[e:p]
    if name in KEYWORDS:
        return None
    prefix = raw[:e]
    if not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_ \t\*]*', prefix):
        return None
    return name


# 字面量前紧挨着的调用 → 字面量的身份。L_( 是翻译调用点；LN_( 是带计数
# 的翻译调用点（单复数机制）：与 L_( 同等对待——同一张表、同一个键空间，
# C1 算已包裹、C3 键必须在表里——只是身份另记为 'LN'，好让 C6/C7 把两种
# 调用点分开对表（LN_ 的键要带复数列；带复数列的行要由 LN_ 取）。
# 'L_(' 排在 'LN_(' 前面：LN_( 也以 L_( 结尾，靠「调用名之前不能再有
# 标识符字符」把它让给下一条。desktop_lang_display( 是存储值的显示点（键
# 即字面量本身，查不到原样显示）。POOL( / my_L_( / XLN_( 都不算。
WRAP_HEADS = (('L_(', 'L'), ('LN_(', 'LN'), ('desktop_lang_display(', 'display'))


def wrap_kind(head):
    """开引号之前的代码（已去尾空白）-> 'L' / 'display' / None。"""
    for mark, kind in WRAP_HEADS:
        if head.endswith(mark):
            before = head[:-len(mark)]
            if not before or not (before[-1].isalnum() or before[-1] == '_'):
                return kind
    return None


def scan_file(path):
    """-> [(line, func, raw_token_text, kind)]；相邻拼接合并。

    kind 见 WRAP_HEADS；None = 未包裹。"""
    out = []
    with io.open(path, 'r', encoding='utf-8', errors='replace') as f:
        text = f.read()
    lines = text.split('\n')
    state = 'code'   # code | block_comment | string | char
    func = '(file-scope)'
    tok = []
    tok_start = None
    has_cjk = False
    kind = None
    recent = ''      # 开引号之前的一段代码（看字面量跟在哪个调用后）

    def flush():
        nonlocal tok, tok_start, has_cjk, kind
        if tok_start is not None and has_cjk:
            out.append((tok_start, func, ''.join(tok), kind))
        tok = []
        tok_start = None
        has_cjk = False
        kind = None

    for idx, raw in enumerate(lines, 1):
        if state != 'string':
            m = detect_func(raw)
            if m:
                func = m
        i = 0
        n = len(raw)
        while i < n:
            c = raw[i]
            if state == 'code':
                recent = (recent + c)[-32:]
                if c == '/' and i + 1 < n and raw[i + 1] == '*':
                    state = 'block_comment'
                    i += 2
                    continue
                if c == '/' and i + 1 < n and raw[i + 1] == '/':
                    i = n
                    continue
                if c == '"':
                    flush()
                    tok_start = idx
                    # recent 的最后一个字符就是刚读到的这个引号：判断时去掉
                    kind = wrap_kind(recent[:-1].rstrip())
                    recent = ''
                    state = 'string'
                    i += 1
                    continue
                if c == "'":
                    state = 'char'
                    i += 1
                    continue
                i += 1
                continue
            if state == 'block_comment':
                if c == '*' and i + 1 < n and raw[i + 1] == '/':
                    state = 'code'
                    i += 2
                    continue
                i += 1
                continue
            if state == 'char':
                if c == '\\':
                    i += 2
                    continue
                if c == "'":
                    state = 'code'
                i += 1
                continue
            # state == 'string'
            if c == '\\':
                if i + 1 < n:
                    tok.append(raw[i:i + 2])
                    i += 2
                    continue
                # 反斜杠续行：字符串接下一行
                i += 1
                break
            if c == '"':
                # 检查相邻拼接（"a" "b"）
                j = i + 1
                while j < n and raw[j] in ' \t':
                    j += 1
                if j < n and raw[j] == '"':
                    # 同一条字面量接着下一片：文本留在同一格里（键是整句，
                    # 清空就只剩最后一片，查表会查错键）；是否含中文在收尾时判
                    i = j + 1
                    continue
                if CJK.search(''.join(tok)):
                    has_cjk = True
                flush()
                state = 'code'
                i += 1
                continue
            tok.append(c)
            i += 1
    flush()
    return out


def scan_sources(files=None):
    """扫 native 根 *.[ch]（除机制文件）-> [(rel, line, func, token, kind)]"""
    rows = []
    paths = sorted(glob.glob(os.path.join(NATIVE, '*.c')) +
                   glob.glob(os.path.join(NATIVE, '*.h')))
    for path in paths:
        rel = os.path.basename(path)
        if rel in EXCLUDED_FILES:
            continue
        if files and rel not in files:
            continue
        for line, func, toktext, kind in scan_file(path):
            rows.append((rel, line, func, toktext, kind))
    return rows


def unescape_c(text):
    """C 字面量原始文本（含反斜杠转义）-> 真实字符串。"""
    out = []
    i = 0
    while i < len(text):
        c = text[i]
        if c == '\\' and i + 1 < len(text):
            nxt = text[i + 1]
            mapped = {'n': '\n', 't': '\t', 'r': '\r', '"': '"',
                      '\\': '\\', "'": "'", '0': '\0'}.get(nxt)
            out.append(mapped if mapped is not None else '\\' + nxt)
            i += 2
        else:
            out.append(c)
            i += 1
    return ''.join(out)


def read_c_field(body, j):
    """body[j] 是开引号：读出这一个字符串字面量的原文（转义未解）-> (原文,
    收尾引号之后的下标)。"""
    j += 1
    buf = []
    while j < len(body):
        ch = body[j]
        if ch == '\\' and j + 1 < len(body):
            buf.append(body[j:j + 2])
            j += 2
            continue
        if ch == '"':
            break
        buf.append(ch)
        j += 1
    return ''.join(buf), j + 1


def next_field(body, j):
    """跳过字段之间的空白与一个逗号，停在下一个字段的开头。"""
    while j < len(body) and body[j] in ' \t\r\n':
        j += 1
    if j < len(body) and body[j] == ',':
        j += 1
        while j < len(body) and body[j] in ' \t\r\n':
            j += 1
    return j


def parse_tab_rows():
    """desktop_lang_tab.h -> {zh 真实键: (en 真实值, en_plural 真实值 | None)}。

    每行 { zh, en[, en_plural] }：第三个字段是引号串就是复数列（TSV 第三
    列）；NULL、或者干脆没有第三个字段（生成器加复数列之前的两字段表）
    都算没有。"""
    text = io.open(TAB_PATH, 'r', encoding='utf-8').read()
    body = text[text.index('L_TAB[] = {'):]
    rows = {}
    i = 0
    while True:
        i = body.find('{ "', i)
        if i < 0:
            break
        zh_raw, j = read_c_field(body, body.index('"', i + 1))
        en_raw, j = read_c_field(body, next_field(body, j))
        j = next_field(body, j)
        plural = None
        if j < len(body) and body[j] == '"':
            plural_raw, j = read_c_field(body, j)
            plural = unescape_c(plural_raw)
        rows[unescape_c(zh_raw)] = (unescape_c(en_raw), plural)
        i = j
    return rows


def parse_tab_keys():
    """desktop_lang_tab.h -> {zh 真实键: en 真实值}。"""
    return {zh: value[0] for zh, value in parse_tab_rows().items()}


def parse_display_keys():
    keys = []
    for raw in io.open(DISPLAY_KEYS_PATH, encoding='utf-8'):
        line = raw.rstrip('\r\n')
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        keys.append(line.strip())
    return keys

PLAIN_KEY = re.compile(r'L_\(\s*("(?:[^"\\]|\\.)*")')


def plain_l_keys():
    """不含中文、直接写在 L_(…) 里的键（真实的字符串）。扫描器只收含中文
    的字面量；一行只放占位符、两种语言之间只有写法不同的键（两句之间的
    连接方式）只能这样找到，否则在 C2 里永远是孤儿。"""
    keys = set()
    paths = sorted(glob.glob(os.path.join(NATIVE, '*.c')) +
                   glob.glob(os.path.join(NATIVE, '*.h')))
    for path in paths:
        if os.path.basename(path) in EXCLUDED_FILES:
            continue
        with io.open(path, 'r', encoding='utf-8', errors='replace') as f:
            text = f.read()
        for token in PLAIN_KEY.findall(text):
            key = unescape_c(token[1:-1])
            if not CJK.search(key):
                keys.add(key)
    return keys


def esc_store(text):
    """基线存储转义（tab/newline/backslash -> 可见转义）。"""
    return (text.replace('\\', '\\\\').replace('\t', '\\t')
                .replace('\n', '\\n').replace('\r', '\\r'))


def main():
    argv = sys.argv[1:]
    strict = '--strict' in argv
    update = '--update-baseline' in argv
    files = None
    if '--files' in argv:
        k = argv.index('--files')
        files = set(argv[k + 1:])

    rows = scan_sources(None)   # C2/C3/C5 恒全量
    total = len(rows)
    if files:
        c1_rows = [r for r in rows if r[0] in files]
    else:
        c1_rows = rows

    allow_hit = 0
    part_hit = 0
    violations = []
    n_wrapped = sum(1 for r in c1_rows if r[4] in ('L', 'LN'))
    n_display = sum(1 for r in c1_rows if r[4] == 'display')
    unwrapped_c1 = [r for r in c1_rows if r[4] is None]
    for rel, line, func, toktext, _w in unwrapped_c1:
        how = allowlisted(rel, toktext)
        if how:
            allow_hit += 1
            part_hit += how == 'part'
            continue
        violations.append((rel, line, func, toktext))

    print('C1 扫描%s：含 CJK 的字符串字面量 %d 条（其中 L_() 已包裹 %d，'
          '显示点 %d，未包裹 %d）'
          % ('（--files %s）' % ','.join(sorted(files)) if files else '',
             len(c1_rows), n_wrapped, n_display, len(unwrapped_c1)))
    print('C1 允许清单命中 %d 条（整条相等 %d，片段 %d）；未包裹且未豁免 %d 条'
          % (allow_hit, allow_hit - part_hit, part_hit, len(violations)))
    for rel, line, _func, toktext in violations[:40]:
        show = toktext if len(toktext) <= 48 else toktext[:45] + '...'
        print('  C1-UNWRAPPED %s:%d  "%s"' % (rel, line, show))
    if len(violations) > 40:
        print('  ... 其余 %d 条略' % (len(violations) - 40))
    c1_pass = not violations
    if not c1_pass and strict:
        print('C1: FAIL（--strict）')
    elif not c1_pass:
        print('C1: 报告模式（非 strict 不失败；包裹施工在 P1–P4 进行）')
    else:
        print('C1: OK（全部字面量已包裹或已豁免）')

    tab_rows = parse_tab_rows()
    table = {zh: value[0] for zh, value in tab_rows.items()}
    display_keys = parse_display_keys()
    plural_keys = set(k for k, (_en, plural) in tab_rows.items() if plural)
    print('表行数：%d；显示点补充键 %d 条；带复数列 %d 行'
          % (len(table), len(display_keys), len(plural_keys)))

    # C2：表键 ⊆ 源码字面量 ∪ 显示点键 ∪ 不含中文的 L_( 键
    source_keys = set()
    for rel, _line, _func, toktext, _w in rows:
        source_keys.add(unescape_c(toktext))
    plain = plain_l_keys()
    c2_missing = sorted(k for k in table
                        if k not in source_keys and k not in display_keys
                        and k not in plain)
    if c2_missing:
        print('C2: FAIL — %d 个表键既不是源码字面量也不在显示点清单：'
              % len(c2_missing))
        for k in c2_missing[:20]:
            print('  C2-ORPHAN "%s"' % k)
    else:
        print('C2: OK（表键 ⊆ 源码字面量 ∪ 显示点键）')

    # C3：源码 L_( / LN_( 键 ⊆ 表键；显示点的直接字面量同样 ⊆ 表键
    l_keys = set()
    ln_keys = set()
    d_keys = set()
    for _rel, _line, _func, toktext, kind in rows:
        if kind == 'L':
            l_keys.add(unescape_c(toktext))
        elif kind == 'LN':
            ln_keys.add(unescape_c(toktext))
        elif kind == 'display':
            d_keys.add(unescape_c(toktext))
    wrapped_keys = l_keys | ln_keys
    c3_missing = sorted(k for k in wrapped_keys if k not in table)
    d_missing = sorted(k for k in d_keys if k not in table)
    if c3_missing:
        print('C3: FAIL — %d 个 L_() 键不在表里：' % len(c3_missing))
        for k in c3_missing[:20]:
            print('  C3-MISSING "%s"' % k)
    if d_missing:
        print('C3: FAIL — %d 个显示点字面量不在表里（英文档会显示中文）：'
              % len(d_missing))
        for k in d_missing[:20]:
            print('  C3-DISPLAY-MISSING "%s"' % k)
    if not c3_missing and not d_missing:
        print('C3: OK（L_() 键 %d 个、显示点字面量 %d 个全部在表）'
              % (len(wrapped_keys), len(d_keys)))

    # C4：显示点键 ⊆ 表键
    c4_missing = [k for k in display_keys if k not in table]
    if c4_missing:
        print('C4: FAIL — %d 个显示点键不在表里：' % len(c4_missing))
        for k in c4_missing:
            print('  C4-MISSING "%s"' % k)
    else:
        print('C4: OK（显示点键全部在表）')

    # C6：LN_( 键在表里要带复数列。键不在表里的归 C3 报，这里不重复。
    c6_missing = sorted(k for k in ln_keys if k in table and k not in plural_keys)
    if c6_missing:
        print('C6: FAIL — %d 个 LN_() 键在表里没有复数列（en_plural）：'
              % len(c6_missing))
        for k in c6_missing[:20]:
            print('  C6-NO-PLURAL "%s"' % k)
    else:
        print('C6: OK（LN_() 键 %d 个全部带复数列）' % len(ln_keys))

    # C7：带复数列的表行至少有一处 LN_( 调用点（只剩 L_( 的、一处调用都
    # 没有的都算没有），且不再经 L_( 取（两种调用点并存的算混用）。
    c7_no_ln = sorted(k for k in plural_keys if k not in ln_keys)
    c7_mixed = sorted(k for k in plural_keys if k in ln_keys and k in l_keys)
    if c7_no_ln or c7_mixed:
        print('C7: FAIL — %d 个带复数列的表行没有 LN_() 调用点，%d 个仍在经 L_() 取：'
              % (len(c7_no_ln), len(c7_mixed)))
        for k in c7_no_ln[:20]:
            print('  C7-NO-LN "%s"%s' % (k, u'  (L_() 调用点仍在)' if k in l_keys else ''))
        for k in c7_mixed[:20]:
            print('  C7-MIXED "%s"' % k)
    else:
        print('C7: OK（带复数列 %d 行全部经 LN_() 取，无残留 L_() 调用）'
              % len(plural_keys))

    # C5：中文字面量多重集 == 基线
    counter = Counter(esc_store(toktext) for _rel, _l, _f, toktext, _w in rows)
    if update:
        with io.open(BASELINE_PATH, 'w', encoding='utf-8', newline='\n') as f:
            f.write('# cjk_strings_baseline.txt — 桌面原生源码中文字面量\n')
            f.write('# 多重集基线（i18n_check_desktop.py --update-baseline\n')
            f.write('# 生成；格式: 条数<TAB>转义后的字面量。C5 校验当前源码\n')
            f.write('# 与基线完全相等——中文逐字节不变的机械门。\n')
            for text in sorted(counter):
                f.write('%d\t%s\n' % (counter[text], text))
        print('C5: 基线已重写（%d 种字面量，共 %d 条）'
              % (len(counter), sum(counter.values())))
        c5_pass = True
    else:
        base = Counter()
        for raw in io.open(BASELINE_PATH, encoding='utf-8'):
            line = raw.rstrip('\r\n')
            if not line or line.startswith('#'):
                continue
            cnt, text = line.split('\t', 1)
            base[text] += int(cnt)
        only_base = base - counter
        only_now = counter - base
        c5_pass = not only_base and not only_now
        if c5_pass:
            print('C5: OK（多重集与基线相等：%d 种字面量，共 %d 条）'
                  % (len(counter), sum(counter.values())))
        else:
            print('C5: FAIL — 基线有而源码无 %d 条，源码有而基线无 %d 条'
                  % (sum(only_base.values()), sum(only_now.values())))
            for text in list(only_base)[:10]:
                print('  C5-BASELINE-ONLY "%s"' % text[:60])
            for text in list(only_now)[:10]:
                print('  C5-SOURCE-ONLY "%s"' % text[:60])

    hard_pass = c2_pass_ok = (not c2_missing) and (not c3_missing) \
        and (not d_missing) \
        and (not c4_missing) and c5_pass \
        and (not c6_missing) and (not c7_no_ln) and (not c7_mixed)
    if not hard_pass:
        print('i18n_check_desktop: FAIL')
        return 1
    if strict and not c1_pass:
        print('i18n_check_desktop: FAIL（C1 未包裹条目在 --strict 下算失败）')
        return 1
    print('i18n_check_desktop: PASS（C1 %s：%d 条未包裹未豁免）'
          % ('strict' if strict else '非 strict', len(violations)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
