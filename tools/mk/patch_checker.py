# The mechanical check as it will be committed, with three gate-owner fixes
# over the mechanism's delivery (found by the adversarial review and by
# reading the script before the wrapping work orders start):
#   1. The wrap detection never fired: the look-behind window already held
#      the opening quote it was testing against, so C3 (wrapped keys must be
#      in the table) was dead and C1 counted every literal as unwrapped. The
#      adjacent pieces of one literal ("a" "b") were not joined either: only
#      the last piece stayed, which is the wrong key to look up.
#   2. A literal that is the direct argument of desktop_lang_display( is a
#      display point: not a C1 violation, and its key must be in the table
#      (checked with C3: a miss would show Chinese in the English desktop).
#   3. A test seam for the self-test (AIK_I18N_REPO) from which every path
#      derives, nothing else.
# Every anchor must be found exactly once.
# usage: patch_checker.py <current script, any line ending> <out, LF>
import io
import sys

raw = io.open(sys.argv[1], encoding="utf-8", newline="").read()
crlf = "\r\n" in raw
s = raw.replace("\r\n", "\n")
assert "\r" not in s


def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old[:70])
    s = s.replace(old, new)


# 1. What the checks are.
rep(u"""     CJK 的字符串字面量；凡不在 L_(...) 内、又不在允许清单里的 →
     报出（--strict 才失败）。允许清单 = 文件 + 内容片段（不依赖行号）：
""", u"""     CJK 的字符串字面量；凡既不在 L_(...) 内、也不是 desktop_lang_display
     的直接字面量、又不在允许清单里的 → 报出（--strict 才失败）。
     允许清单 = 文件 + 内容片段（不依赖行号）：
""")
rep(u"""  C3 源码 L_( 键 ⊆ 表键（防表漏译静默回落）。
""", u"""  C3 源码 L_( 键 ⊆ 表键；desktop_lang_display("…") 的直接字面量同样
     ⊆ 表键（防表漏译静默回落——显示点查不到，英文档也会显示中文）。
""")

# 2. The seam. Every path the script reads or writes derives from the root,
#    or the seam would not cover the baseline (which is written).
rep(u"""REPO = os.path.dirname(os.path.dirname(HERE))
NATIVE = os.path.join(REPO, 'user', 'desktop', 'native')
TAB_PATH = os.path.join(NATIVE, 'desktop_lang_tab.h')
DISPLAY_KEYS_PATH = os.path.join(HERE, 'desktop_lang_display_keys.txt')
BASELINE_PATH = os.path.join(HERE, 'cjk_strings_baseline.txt')
STRINGS_DIR = os.path.join(HERE, 'strings')
""", u"""# 自测接缝：AIK_I18N_REPO 指向另一个仓库根（只有 test_i18n_check_desktop.py
# 用）。读写的一切路径都从仓库根派生，接缝才盖得住（基线是会被写的）。
REPO = (os.environ.get('AIK_I18N_REPO') or
        os.path.dirname(os.path.dirname(HERE)))
NATIVE = os.path.join(REPO, 'user', 'desktop', 'native')
I18N = os.path.join(REPO, 'build', 'i18n')
TAB_PATH = os.path.join(NATIVE, 'desktop_lang_tab.h')
DISPLAY_KEYS_PATH = os.path.join(I18N, 'desktop_lang_display_keys.txt')
BASELINE_PATH = os.path.join(I18N, 'cjk_strings_baseline.txt')
STRINGS_DIR = os.path.join(I18N, 'strings')
""")

# 3. The scanner tells the three kinds of a literal apart.
rep(u"""def scan_file(path):
    \"\"\"-> [(line, func, raw_token_text, wrapped_by_L)]；相邻拼接合并。\"\"\"
""", u"""# 字面量前紧挨着的调用 → 字面量的身份。L_( 是翻译调用点；
# desktop_lang_display( 是存储值的显示点（键即字面量本身，查不到原样
# 显示）。调用名之前不能再有标识符字符：POOL( / my_L_( 不算。
WRAP_HEADS = (('L_(', 'L'), ('desktop_lang_display(', 'display'))


def wrap_kind(head):
    \"\"\"开引号之前的代码（已去尾空白）-> 'L' / 'display' / None。\"\"\"
    for mark, kind in WRAP_HEADS:
        if head.endswith(mark):
            before = head[:-len(mark)]
            if not before or not (before[-1].isalnum() or before[-1] == '_'):
                return kind
    return None


def scan_file(path):
    \"\"\"-> [(line, func, raw_token_text, kind)]；相邻拼接合并。

    kind 见 WRAP_HEADS；None = 未包裹。\"\"\"
""")
rep(u"""    has_cjk = False
    wrapped = False
    recent = ''      # 最近一段非字符串/注释代码（看 L_( 用）

    def flush():
        nonlocal tok, tok_start, has_cjk, wrapped
        if tok_start is not None and has_cjk:
            out.append((tok_start, func, ''.join(tok), wrapped))
        tok = []
        tok_start = None
        has_cjk = False
        wrapped = False
""", u"""    has_cjk = False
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
""")
rep(u"""                recent = (recent + c)[-8:]
""", u"""                recent = (recent + c)[-32:]
""")
rep(u"""                    tok_start = idx
                    wrapped = recent.rstrip().endswith('L_(')
                    recent = ''
""", u"""                    tok_start = idx
                    # recent 的最后一个字符就是刚读到的这个引号：判断时去掉
                    kind = wrap_kind(recent[:-1].rstrip())
                    recent = ''
""")
rep(u"""    \"\"\"扫 native 根 *.[ch]（除机制文件）-> [(rel, line, func, token, wrapped)]\"\"\"
""", u"""    \"\"\"扫 native 根 *.[ch]（除机制文件）-> [(rel, line, func, token, kind)]\"\"\"
""")
rep(u"""        for line, func, toktext, wrapped in scan_file(path):
            rows.append((rel, line, func, toktext, wrapped))
""", u"""        for line, func, toktext, kind in scan_file(path):
            rows.append((rel, line, func, toktext, kind))
""")

rep(u"""                if j < n and raw[j] == '"':
                    if CJK.search(''.join(tok)):
                        has_cjk = True
                    tok = []
                    i = j + 1
                    continue
""", u"""                if j < n and raw[j] == '"':
                    # 同一条字面量接着下一片：文本留在同一格里（键是整句，
                    # 清空就只剩最后一片，查表会查错键）；是否含中文在收尾时判
                    i = j + 1
                    continue
""")

# 4. C1 counts the kinds; C3 covers the display points.
rep(u"""    unwrapped_c1 = [r for r in c1_rows if not r[4]]
""", u"""    n_wrapped = sum(1 for r in c1_rows if r[4] == 'L')
    n_display = sum(1 for r in c1_rows if r[4] == 'display')
    unwrapped_c1 = [r for r in c1_rows if r[4] is None]
""")
rep(u"""    print('C1 扫描%s：含 CJK 的字符串字面量 %d 条（其中 L_() 已包裹 %d，'
          '未包裹 %d）'
          % ('（--files %s）' % ','.join(sorted(files)) if files else '',
             len(c1_rows), len(c1_rows) - len(unwrapped_c1), len(unwrapped_c1)))
""", u"""    print('C1 扫描%s：含 CJK 的字符串字面量 %d 条（其中 L_() 已包裹 %d，'
          '显示点 %d，未包裹 %d）'
          % ('（--files %s）' % ','.join(sorted(files)) if files else '',
             len(c1_rows), n_wrapped, n_display, len(unwrapped_c1)))
""")
rep(u"""    # C3：源码 L_( 键 ⊆ 表键
    l_keys = set()
    for rel, _line, _func, toktext, wrapped in rows:
        if wrapped:
            l_keys.add(unescape_c(toktext))
    c3_missing = sorted(k for k in l_keys if k not in table)
    if c3_missing:
        print('C3: FAIL — %d 个 L_() 键不在表里：' % len(c3_missing))
        for k in c3_missing[:20]:
            print('  C3-MISSING "%s"' % k)
    else:
        print('C3: OK（L_() 键 %d 个全部在表）' % len(l_keys))
""", u"""    # C3：源码 L_( 键 ⊆ 表键；显示点的直接字面量同样 ⊆ 表键
    l_keys = set()
    d_keys = set()
    for _rel, _line, _func, toktext, kind in rows:
        if kind == 'L':
            l_keys.add(unescape_c(toktext))
        elif kind == 'display':
            d_keys.add(unescape_c(toktext))
    c3_missing = sorted(k for k in l_keys if k not in table)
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
              % (len(l_keys), len(d_keys)))
""")
rep(u"""    hard_pass = c2_pass_ok = (not c2_missing) and (not c3_missing) \\
""", u"""    hard_pass = c2_pass_ok = (not c2_missing) and (not c3_missing) \\
        and (not d_missing) \\
""")

io.open(sys.argv[2], "w", encoding="utf-8", newline="").write(s)
print("written %d lines (source was %s)" % (s.count("\n"), "CRLF" if crlf else "LF"))
