#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""codename_scan.py —— 源码注释里的工单代号 / 路线批次说法 / 角色流程用语：只读盘点。

工单：work/gui-refresh/design/release/workorder-codename-inventory.md
规矩（用户 2026-12-12 认可）：注释里不写工单代号与路线名；注释要自己把
「这段为什么这样写」讲清楚。

只读：两种模式都不写入被扫的树——
  git 模式：--source 指向一个 git 仓，用 `git ls-files` 列跟踪文件、
            `git show HEAD:<path>` 读内容（读的是提交对象，不碰工作树）。
  dir 模式：--source 指向普通目录树（冻结副本），直接逐字节读文件。

用法（在任意目录）：
  python -I -X utf8 codename_scan.py --mode git  --source <repo>   --out <outdir> [--name repo]
  python -I -X utf8 codename_scan.py --mode dir  --source <tree>   --out <outdir> [--name stage]

输出（全部写在 --out 里，不碰源）：
  hits.tsv         每条候选命中：文件/行/列/类别/模式组/命中词/白名单判定/判定理由/注释种类/片段
  summary.txt      按类别、按模式组、按目录、按扩展名、按文件的计数，及白名单/边界计数
  files.tsv        每个文件的扫描方式与命中数

只看注释，不看代码与字符串字面量：
  C 族（c/h/cpp/cc/inc/frag/fmt/S）：状态机识别 //、块注释，跳过字符串与字符字面量；
  # 族（py/sh/mk/unit/conf/...）：py 用字符串状态机后找 #；其余按行的 # 规则
    （tsv 只认列 0 起的 # —— 与 gen_desktop_lang.py 的解析契约逐字一致；
      udev rules 只认行首 # —— udev 不支持行中注释）；
  XML 族（svg/html/vcxproj/sln）: <!-- -->；
  bat：rem 与 ::。
  py 的模块/函数 docstring 是字符串字面量，但行文上等于注释：单独标 kind=docstring
  另列计数，不计入主三类，供裁决。

边界（能想到的「注释行其实是数据」的文件，逐一定了规则）：
  build/i18n/strings/*.tsv —— # 行是注释（生成器跳过，parse_tsv 契约 ^#）；数据行不扫。
  build/i18n/cjk_strings_baseline.txt —— 生成物；头 4 行 # 是生成器写的说明（内容来自
      i18n_check_desktop.py 源码，源头已在生成器里盘过），数据行（条数<TAB>字面量）不扫。
  tests/catalog.tsv —— 有 # 吗？由扫描实测；# 行标 kind=tsv-comment 另列（若消费方不跳
      # 会是数据；仓内实测见 inventory.md 风险节）。
  *.vec 夹具 —— 驱动 pq_dump.c 第 94 行按 line[0]=='#' 跳过，# 行可注释；数据行不扫。
  *.patch —— 内含的是补丁正文（含被补丁的源码注释），改了破坏补丁应用：只扫只报，
      清理建议里单独排除。

白名单（产品里正当的名字，不算代号——判定理由逐条给出）：
  wl-filename     命中词出现在文件路径字面里（含 / 或贴着已知扩展名），如 strings/p1-files.tsv、w42-sandbox-live-test.sh
  wl-occ-gate     W1/W2 在 OCC 写域确认门的语境（W1/W2 门、W2 确认、W2 档、W2 y/N、OCC 的 W1/W2）——产品概念，docs/architecture 有正名
  wl-sec-standard sec1-v2/sec2-v2/SEC1/secg.org —— SEC 椭圆曲线标准名（mbedtls 上游）
  wl-priority     P0/P1/P2 前面贴着 优先级/priority
  wl-macro-env    命中词贴着下划线标识符的一部分（如 OCC_W2_TIER_PRIVILEGED 里其实根本不产生 \\bW2\\b，此规则兜底）
边界单列（disposition=border，不并入主计数，供验收负责人裁决）：
  border-occ-gate W1/W2 像在说门但语境弱（如只写「W2」无上下文）
  border-suffix   W[0-9]+[a-z] 尾码（W7b）与波次号（W>=8）是否同一池

三类（工单点名的分法；③ 只单列，不并入①②）：
  1 codename   工单代号：W 数字、sec 数字、P-数字 / p 数字、T 数字、ENG-、x1r2、CON-、DSK-、DEC-、OPS-、AIF-、MEM-、LT-BUG-、UX
  2 route      路线名与批次说法：第 N 轮 [字母]、N 稿、返工、最终版、本轮/上一轮/上轮/这轮/下轮、K 数字（内核线）、深夜批/夜里批/上午批、alpha 波次、L1（台账里的开发仓别名，不当主机名展开）
  3 role       角色与流程用语：验收负责人、施工方、工单、批复、裁定、用户 日期 裁、主会话、子智能体、派
"""

import argparse
import collections
import os
import re
import subprocess
import sys

# ---------------------------------------------------------------------------
# 文件类型 -> 注释抽取器
# ---------------------------------------------------------------------------

C_LIKE = {'c', 'h', 'cpp', 'cc', 'cxx', 'hpp', 'inc', 'frag', 'fmt', 'S', 'jinja'}
HASH_LINE = {'sh', 'bash', 'mk', 'make', 'service', 'timer', 'socket', 'conf',
             'rules', 'yaml', 'yml', 'pl', 'pylintrc', 'toml', 'ini', 'cfg',
             'profile', 'hardening', 'globalrc', 'fbtermrc', 'network',
             'gitignore', 'gitattributes', 'gitmodules', 'allow', 'list',
             'golden', 'tcl', 'cmake', 'd', 'vec', 'json'}
# 上面 json 只是兜底进 hash 逐行扫（json 无注释，# 行会被当成命中候选，
# 但白名单/人工核对会拦；jsonl 同理）。
LINESTART_ONLY = {'tsv'}          # 生成器契约：只有列 0 的 # 是注释
LINESTART_WS = {'rules'}          # udev：行首（允许空白）#
XML_LIKE = {'svg', 'html', 'vcxproj', 'sln', 'xml'}
NO_EXT_HASH = {                   # 无扩展名但内容是 # 注释风格
    'Makefile', '.gitignore', '.gitattributes', '.gitmodules', '.pylintrc',
    '.gitconfig', '.config',
}
APT_CONF = ('d/',)                # apt 配置片段（factory/etc/apt/...d/xx）

SKIP_EXT = {'png', 'bin', 'so', '0', '70', '1', '1d', 'sha256', 'jsonl', 'jpg',
            'jpeg', 'gif', 'ico', 'pdf', 'gz', 'zip', 'o', 'a'}

BIN_SNIFF = 8192


def ext_of(path):
    base = os.path.basename(path)
    if base in NO_EXT_HASH:
        return base
    if base.startswith('.git'):
        return base.lstrip('.').replace('.', '_')
    i = base.rfind('.')
    if i <= 0:
        return ''
    e = base[i + 1:].lower()
    if e.startswith('service') or e in ('timer', 'socket', 'target', 'network'):
        return e
    return e


def is_binary(data):
    return b'\x00' in data[:BIN_SNIFF]


# ---- C 族：状态机 ----------------------------------------------------------

def extract_c(text):
    """返回 [(start_line, end_line, start_col, kind, body)]；kind: line|block。
    字符串/字符字面量跳过。"""
    out = []
    i, n = 0, len(text)
    line = 1
    state = 'code'   # code | line_comment | block_comment | string | char
    start_line = 1
    start_col = 0
    buf = []
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ''
        if ch == '\n':
            line += 1
        if state == 'code':
            if ch == '/' and nxt == '/':
                state = 'line_comment'
                start_line = line
                start_col = len(text[:i].rsplit('\n', 1)[-1])
                buf = []
                i += 2
                continue
            if ch == '/' and nxt == '*':
                state = 'block_comment'
                start_line = line
                start_col = len(text[:i].rsplit('\n', 1)[-1])
                buf = []
                i += 2
                continue
            if ch == '"':
                state = 'string'
            elif ch == "'":
                state = 'char'
            i += 1
        elif state in ('string', 'char'):
            if ch == '\\':
                i += 2
                continue
            if (state == 'string' and ch == '"') or (state == 'char' and ch == "'"):
                state = 'code'
            i += 1
        else:  # comment
            if state == 'line_comment' and (ch == '\n' or i + 1 >= n):
                out.append((start_line, line, start_col, 'line', ''.join(buf)))
                state = 'code'
                buf = []
                i += 1
                continue
            if state == 'block_comment' and ch == '*' and nxt == '/':
                out.append((start_line, line, start_col, 'block', ''.join(buf)))
                state = 'code'
                buf = []
                i += 2
                continue
            buf.append(ch)
            i += 1
    if state == 'line_comment' and buf:
        out.append((start_line, line, start_col, 'line', ''.join(buf)))
    elif state == 'block_comment' and buf:
        out.append((start_line, line, start_col, 'block', ''.join(buf)))
    return out


# ---- Python：先摘字符串（含三引号），剩余部分找 # ---------------------------

def extract_py(text):
    """返回 [(start_line, end_line, start_col, kind, body)]；kind: line|docstring。
    docstring = 三引号字符串（行文上是注释，但语法上是字面量）——另列。"""
    out = []
    i, n = 0, len(text)
    line = 1
    state = 'code'
    quote = ''
    start_line = 1
    start_col = 0
    buf = []
    while i < n:
        ch = text[i]
        if ch == '\n':
            line += 1
        if state == 'code':
            if ch == '#':
                j = text.find('\n', i)
                if j < 0:
                    j = n
                col = len(text[:i].rsplit('\n', 1)[-1])
                out.append((line, line, col, 'line', text[i:j]))
                i = j
                continue
            if ch in '"\'':
                triple = text[i:i + 3]
                if triple in ('"""', "'''"):
                    state = 'string'
                    quote = triple
                    start_line = line
                    start_col = len(text[:i].rsplit('\n', 1)[-1])
                    buf = []
                    i += 3
                    continue
                state = 'string'
                quote = ch
                i += 1
                continue
            i += 1
        elif state == 'string':
            if ch == '\\' and len(quote) == 1:
                i += 2
                continue
            if len(quote) == 3:
                if text[i:i + 3] == quote:
                    out.append((start_line, line, start_col, 'docstring', ''.join(buf)))
                    state = 'code'
                    buf = []
                    i += 3
                    continue
                buf.append(ch)
                i += 1
            else:
                if ch == quote:
                    state = 'code'
                i += 1
        else:
            i += 1
    return out


# ---- 行式 # 族 --------------------------------------------------------------

def extract_hash_lines(text, ext):
    """按行找注释。返回 [(line, line, col, kind, body)]。
    ext==tsv: 仅列 0 的 #（生成器契约）；ext==rules: 行首（允许空白）#；
    其余: 去掉引号段后出现的 #（近似：串内 # 不算）。
    vec/json 等数据文件也走这里，只抽 # 行，供风险节点核。"""
    out = []
    for ln, raw in enumerate(text.split('\n'), 1):
        stripped = raw.lstrip()
        if ext in LINESTART_ONLY:
            if raw.startswith('#'):
                out.append((ln, ln, 0, ext + '-comment', raw))
            continue
        if ext in LINESTART_WS:
            if stripped.startswith('#'):
                out.append((ln, ln, len(raw) - len(stripped), ext + '-comment', raw))
            continue
        # 通用：整行以 # 开头必是注释；行中 # 需粗查引号配平
        if stripped.startswith('#') and not stripped.startswith('#!'):
            out.append((ln, ln, len(raw) - len(stripped), 'hash', raw))
            continue
        if '#' in raw and not stripped.startswith('#!'):
            # 引号配平近似：把单双引号内的内容删掉再找 #
            nos = re.sub(r'"(?:[^"\\]|\\.)*"', '""', raw)
            nos = re.sub(r"'(?:[^'\\]|\\.)*'", "''", nos)
            k = nos.find('#')
            if k >= 0 and (k == 0 or nos[k - 1] in ' \t'):
                out.append((ln, ln, k, 'hash', raw))
    return out


def extract_xml(text):
    out = []
    for m in re.finditer(r'<!--(.*?)-->', text, re.S):
        sline = text.count('\n', 0, m.start()) + 1
        eline = text.count('\n', 0, m.end()) + 1
        scol = m.start() - (text.rfind('\n', 0, m.start()) + 1)
        out.append((sline, eline, scol, 'xml', m.group(1)))
    return out


def extract_bat(text):
    out = []
    for ln, raw in enumerate(text.split('\n'), 1):
        s = raw.lstrip()
        low = s.lower()
        if low.startswith('rem ') or low.startswith('rem\r') or s.startswith('::'):
            out.append((ln, ln, len(raw) - len(s), 'bat', raw))
    return out


def extract_comments(rel, text):
    """按文件路径/扩展名挑抽取器。返回 comment 段列表；None=不扫（二进制/内容件）。"""
    ext = ext_of(rel)
    rel_n = rel.replace('\\', '/')
    if is_binary(text.encode('utf-8', 'surrogateescape') if isinstance(text, str) else text):
        return None  # 二进制
    if ext == 'md' or rel_n.lower().endswith('.md'):
        # markdown：# 是标题不是注释；文档不在「源码注释」规矩的范围内
        return []
    if ext in C_LIKE:
        return extract_c(text)
    if ext == 'py':
        return extract_py(text)
    if ext in XML_LIKE:
        return extract_xml(text)
    if ext == 'bat':
        return extract_bat(text)
    if ext in HASH_LINE or ext in LINESTART_ONLY or ext in LINESTART_WS \
            or ext in NO_EXT_HASH or ext == '':
        return extract_hash_lines(text, ext)
    if '/apt/' in rel_n and ('/apt/' in rel_n and
                             (os.path.basename(rel)[:2].isdigit() or
                              '/apt/apt.conf.d/' in rel_n or '/apt/listchanges.conf' in rel_n
                              or rel_n.endswith('/d/51-aik-upgrade-policy')
                              or '/20auto-upgrades' in rel_n)):
        return extract_hash_lines(text, 'conf')
    # 未知扩展名：按 # 行处理并标记 kind=unknown-#，宁可多看不错过
    return extract_hash_lines(text, 'unknown')


def scope_of(rel):
    rel_n = rel.replace('\\', '/')
    if rel_n.startswith(UPSTREAM_PREFIX):
        return 'upstream'
    if rel_n in GENERATED_PATHS:
        return 'generated'
    return 'first-party'


# ---------------------------------------------------------------------------
# 代号 / 说法 / 用语的模式
# ---------------------------------------------------------------------------

# ① 工单代号
PAT_W = re.compile(r'\bW([1-9][0-9]{0,2})([a-z]?)\b')
PAT_W_LOW = re.compile(r'\bw([0-9]{1,3})([a-z]?)\b')   # 小写波次号（w58/w54 会话名口径）
PAT_SEC = re.compile(r'\bsec([1-9])([abc]?)\b')
PAT_SEC_UP = re.compile(r'\bSEC([1-9])([abc]?)\b')
PAT_P = re.compile(r'\bP-?([0-9]{1,3})([a-z]{0,2})\b')
PAT_P_LOW = re.compile(r'\bp([0-9])([a-z]{0,2})\b')
PAT_T = re.compile(r'\bT([0-9]{1,2})([a-z]{0,2})\b')
PAT_ENG = re.compile(r'\bENG-([0-9]{1,3})\b')
PAT_X1R2 = re.compile(r'\bx1r2\b', re.I)
PAT_TICKET = re.compile(r'\b(CON|DSK|DEC|OPS|AIF|MEM|UXAB|LT-BUG)-?[0-9]{1,3}[a-z]?\b')
PAT_UX = re.compile(r'\bUX\s?T?([0-9]{1,2})\b')

# ② 路线名与批次说法
PAT_ROUND = re.compile(r'第[一二三四五六七八九十0-9]+轮\s?[a-e一二三四五]?')
PAT_DRAFT = re.compile(r'[一二三四五六七八九十0-9]稿|初稿|终稿|定稿')
PAT_REWORK = re.compile(r'返工')
PAT_FINAL = re.compile(r'最终版[一二三四五六七八九十0-9]?|终版[二三四五]?')
PAT_THISROUND = re.compile(r'本轮|上一轮|上轮|这一轮|这轮|下轮|下一轮')
# 「本轮/下一轮」在算法/运行时语境是正当散文（本轮回收页数、下轮 flush、
# 下一轮请求），不是批次说法——负语境命中即洗白；正语境（工作批次动词）压不住负语境。
THISROUND_POS = re.compile(r'(返工|评审|验收|清理|盘点|定稿|交付|批次|施工|返修|改完|重写|审完|打扫)')
THISROUND_NEG = re.compile(r'(回收|flush|请求|续传|对话|轮询|超时|重试|迭代|循环|压缩|GC|扫描|刷新|采集|心跳|选举|重连|轮转|枚举|遍历|检测|巡检|probe|round\s?trip|回合|每轮|首轮|逐轮|turn|终止|EOF|chunk|投递|重渲|重连|握手|应答|问答)')
PAT_BATCHTIME = re.compile(r'深夜批|夜里批|凌晨批|上午批|当晚批|当日批')
PAT_BATTLE = re.compile(r'测试战役|实机战役')
PAT_K = re.compile(r'\bK([0-9]{1,2})([a-z]?)\b')     # 内核线 K10 / K4 补证轮
PAT_L1 = re.compile(r'\bL1\b')
# L1 的正当语境：KVM 嵌套虚拟化的 L1 客户机、CPU 缓存 L1——负语境过滤
L1_NEG = re.compile(r'(L1\s*/\s*L2|L2|cache|Cache|CACHE|guest|VM-Enter|vmexit|vmx|缓存|from L1|L1\s+guest|L1\s+TF|L1D|L1I)')
PAT_ALPHA = re.compile(r'\balpha\.[0-9]+(\.[0-9]+)?\b')
PAT_DOCREF = re.compile(r'\b[A-Z][A-Z0-9]{2,}-(PLAN|DESIGN|PROGRESS|REPORT|LOG)\b')

# ③ 角色与流程用语（单列，供裁决；只收流程语，产品概念词不收——
#   occ 的「子智能体」「主会话」是产品功能名，见 user/ai-runtime/occ 的工具面）
PAT_ROLE = re.compile(r'验收负责人|验收人|施工方|施工轮|派单|批复|甲方|乙方|工单')
PAT_USER_DECISION = re.compile(r'用户\s*[0-9]{1,2}-[0-9]{1,2}\s?(裁定|定的|认可|拍板|要求|说)|[裁定]定?于\s*[0-9]{1,2}-[0-9]{1,2}|用户裁定')

WHITELIST = {
    'wl-filename': '命中词在文件路径字面里（文件名是产品正当名，不随注释清理）',
    'wl-occ-gate': 'OCC 写域确认门 W1/W2：产品概念名（docs/architecture/ai-runtime 有正名、'
                   '环境变量 OCC_W2_TIER_* 也在用），不算工单代号',
    'wl-risk-tier': 'W1/W2 在风险分级语境（R/W1/W2、「W1 = 低危写」、"risk":"W1"）——'
                    '工具风险档位是产品正名，不是工单号',
    'wl-sec-standard': 'SEC 椭圆曲线标准名（sec1-v2/sec2-v2/SEC1/secg.org），mbedtls 上游',
    'wl-priority': '优先级口径 P0/P1/P2（前面贴着 优先级/priority），不是工单号',
    'wl-process-label': 'P0/P1 指进程树标签（父进程/子进程），不是工单号',
    'wl-arch-name': 'T32 等是 ARM 指令集名（A32/T32），不是任务号',
    'wl-runtime-round': '「本轮/下一轮」指运行时的一轮循环/请求/回收（算法语义），不是工作批次',
    'wl-l1-hw': 'L1 指硬件/虚拟化语境（CPU 缓存、KVM L1 客户机），不是台账里的开发仓别名',
    'wl-product-version': 'alpha.12.0 一类是产品版本号（BUILD.md/VERSION 口径），不是批次说法',
    'wl-score-weight': 'VALUE_W1..W6 是 as_value 评分权重常量（产品内部记法），不是工单号',
    'wl-local-label': 'p1=/p2= 一类是注释里的分区/声明标签（本地记法），不是工单号',
    'wl-upstream': '上游件（third_party、kernel/overlays 跟上游的文件）——照报不清理',
}

# 上游/生成物范围标注（scope 列）：盘点照报，清理建议里不改
UPSTREAM_PREFIX = ('third_party/', 'kernel/overlays/')
GENERATED_PATHS = (
    'user/desktop/native/desktop_lang_tab.h',   # gen_desktop_lang.py 生成
    'build/i18n/cjk_strings_baseline.txt',     # i18n_check_desktop.py --update-baseline 生成
    'user/sme/config/config_items_data.h',     # 一次性生成入库（头行 GENERATED, do not edit）
)

OCC_GATE_CTX = re.compile(
    r'(W[12])\s*(门|确认|档|写域|惯例|y/N|门禁|确认面|应答|开门|裁决|二次确认)|OCC\s*的?\s*W[12]|W[12]\s*/\s*W[12]|门\s*W[12]')
RISK_TIER_CTX = re.compile(
    r'R\s*/\s*W1\s*/\s*W2|"W[12]"|W1-2|W2-4|W[12]\s*=\s*(低危|高危)|低危写|高危写|风险级|W[12]\s*(拒|放行)|全\s*W[12]|R7/W|R\s*→\s*W[12]|W[12]\s*全拒')
PROCESS_LABEL_CTX = re.compile(r'(父进程|子进程|P0\s*[:：]|P1\s*[:：])')
ARCH_NAME_CTX = re.compile(r'A32/T32|T32/A64|A64/T32')

KNOWN_SRC_EXT = ('tsv', 'sh', 'py', 'c', 'h', 'service', 'rules', 'conf', 'txt',
                 'md', 'json', 'patch')


def wl_filename(rel, token, ctx):
    """命中词是否其实是文件路径字面的一部分。
    唯一判据：token 右边直接续成 `名字.已知扩展名`（如 p2-canvas.tsv、
    w42-sandbox-live-test.sh）。
    不认「左边以 / 结尾」——`P-47/P-2a`、`P-60/D7`、`T2/O-14` 是
    代号/代号、代号/决策号，不是路径；这一形状曾经把真代号洗白（实测）。"""
    k = ctx.find(token)
    if k < 0:
        return False
    right = ctx[k + len(token):k + len(token) + 40]
    if re.match(r'[\w.-]+\.(tsv|sh|py|c|h|service|rules|conf|txt|json|md|patch)\b', right):
        return True
    return False


def classify(rel, kind, body, lineno):
    """对一条注释段逐模式扫，产出 (category, pattern, token, disposition, wl_reason, span_text) 列表。"""
    found = []
    seen_spans = set()

    def add(cat, pat_name, token, disp, reason, ctx):
        key = (pat_name, token, disp)
        if key in seen_spans:
            return
        seen_spans.add(key)
        found.append((cat, pat_name, token, disp, reason, ctx))

    def ctx_around(m, text, token):
        a = max(0, m.start() - 40)
        b = min(len(text), m.end() + 40)
        return text[a:b].replace('\n', ' ')

    # ---- ① 工单代号 ----
    for m in PAT_W.finditer(body):
        num, suf = m.group(1), m.group(2)
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'W', tok, 'wl', 'wl-filename', ctx)
            continue
        if num in ('1', '2'):
            if RISK_TIER_CTX.search(ctx):
                add(1, 'W', tok, 'wl', 'wl-risk-tier', ctx)
                continue
            if OCC_GATE_CTX.search(ctx):
                add(1, 'W', tok, 'wl', 'wl-occ-gate', ctx)
                continue
            add(1, 'W', tok, 'border', 'border-occ-gate', ctx)
            continue
        disp = 'hit'
        reason = ''
        if re.search(r'VALUE_W[0-9]|\.\.W[0-9]', ctx):
            # VALUE_W1..W6：as_value 评分权重常量（产品内部记法）
            add(1, 'W', tok, 'wl', 'wl-score-weight', ctx)
            continue
        if int(num) >= 8:
            reason = 'wave>=8'   # 历史 17.x 波次号
        add(1, 'W' + ('-wave' if reason else ''), tok, disp, reason, ctx)

    for m in PAT_W_LOW.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'w-low', tok, 'wl', 'wl-filename', ctx)
            continue
        add(1, 'w-low', tok, 'hit', 'wave-lowercase', ctx)

    for m in PAT_SEC.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'sec', tok, 'wl', 'wl-filename', ctx)
            continue
        add(1, 'sec', tok, 'hit', '', ctx)

    for m in PAT_SEC_UP.finditer(body):
        tok = m.group(0)
        add(1, 'SEC-up', tok, 'wl', 'wl-sec-standard', ctx_around(m, body, tok))

    for m in PAT_P.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'P', tok, 'wl', 'wl-filename', ctx)
            continue
        if re.search(r'(优先级|priority)\s*[:：]?\s*$', body[max(0, m.start() - 12):m.start()]):
            add(1, 'P', tok, 'wl', 'wl-priority', ctx)
            continue
        if m.group(1) in ('0', '1') and not m.group(0).startswith('P-') \
                and PROCESS_LABEL_CTX.search(ctx):
            add(1, 'P', tok, 'wl', 'wl-process-label', ctx)
            continue
        if m.group(1) in ('1', '2', '3', '4') and not m.group(0).startswith('P-'):
            add(2, 'P-route', tok, 'hit', 'route-P', ctx)   # 桌面打磨 P1-P4 一类路线名
            continue
        add(1, 'P', tok, 'hit', '', ctx)

    for m in PAT_P_LOW.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'p-low', tok, 'wl', 'wl-filename', ctx)
            continue
        if re.search(r'p[0-9]\s*=|分区|布局', ctx):
            # p1=ESP / p2=Linux 分区标签、env 声明 p1+p3：产品内部记法
            add(1, 'p-low', tok, 'wl', 'wl-local-label', ctx)
            continue
        add(1, 'p-low', tok, 'hit', '', ctx)

    for m in PAT_T.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if wl_filename(rel, tok, body):
            add(1, 'T', tok, 'wl', 'wl-filename', ctx)
            continue
        if ARCH_NAME_CTX.search(ctx):
            add(1, 'T', tok, 'wl', 'wl-arch-name', ctx)
            continue
        add(1, 'T', tok, 'hit', '', ctx)

    for m in PAT_ENG.finditer(body):
        add(1, 'ENG', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_DOCREF.finditer(body):
        add(1, 'docref', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_X1R2.finditer(body):
        add(1, 'x1r2', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_TICKET.finditer(body):
        tok = m.group(0)
        if wl_filename(rel, tok, body):
            add(1, 'ticket', tok, 'wl', 'wl-filename', ctx_around(m, body, tok))
            continue
        add(1, 'ticket', tok, 'hit', '', ctx_around(m, body, tok))

    # UX T1/T2 一类单独不扫：两字母+'UX'裸词在上游注释里是普通散文，误报多；
    # UXAB 由 PAT_TICKET 承接，真要盯 UX 批次时靠人工补查。

    # ---- ② 路线名与批次说法 ----
    for m in PAT_DRAFT.finditer(body):
        tok = m.group(0)
        ctx = ctx_around(m, body, tok)
        if '稿' in tok and tok != '定稿' and tok != '终稿':
            add(2, 'draft', tok, 'hit', '', ctx)          # 二稿/三稿/初稿：批次说法
        else:
            # 定稿/终稿在产品里多为「定稿消息/定稿行」（live 的对面），转边界供裁决
            add(2, 'draft', tok, 'border', 'border-final-word', ctx)

    for m in PAT_REWORK.finditer(body):
        add(2, 'rework', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_FINAL.finditer(body):
        add(2, 'final', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_BATCHTIME.finditer(body):
        add(2, 'batch-time', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    # 「第 N 轮」「本轮/上一轮」：源码注释里几乎全是运行时语义（重试轮、
    # 回收轮、会话轮）。只有「工作批次动词在场且运行时词不在场」才算批次
    # 说法——保守方向，宁可少报不冤枉正当散文。
    for m in PAT_ROUND.finditer(body):
        a = max(0, m.start() - 30)
        b = min(len(body), m.end() + 30)
        ctx2 = body[a:b]
        if THISROUND_POS.search(ctx2) and not THISROUND_NEG.search(ctx2):
            add(2, 'round', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))
        elif m.group(0).endswith(('a', 'b', 'c', 'd', 'e')):
            add(2, 'round', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))
        else:
            add(2, 'round', m.group(0), 'wl', 'wl-runtime-round', ctx_around(m, body, m.group(0)))

    for m in PAT_THISROUND.finditer(body):
        a = max(0, m.start() - 30)
        b = min(len(body), m.end() + 30)
        ctx2 = body[a:b]
        if THISROUND_POS.search(ctx2) and not THISROUND_NEG.search(ctx2):
            add(2, 'this-round', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))
        else:
            add(2, 'this-round', m.group(0), 'wl', 'wl-runtime-round', ctx_around(m, body, m.group(0)))

    for m in PAT_BATTLE.finditer(body):
        add(2, 'battle', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    for m in PAT_K.finditer(body):
        tok = m.group(0)
        if wl_filename(rel, tok, body):
            add(2, 'K', tok, 'wl', 'wl-filename', ctx_around(m, body, tok))
            continue
        add(2, 'K', tok, 'hit', '', ctx_around(m, body, tok))

    for m in PAT_L1.finditer(body):
        ctx = ctx_around(m, body, m.group(0))
        if L1_NEG.search(ctx):
            add(2, 'L1-alias', m.group(0), 'wl', 'wl-l1-hw', ctx)
            continue
        add(2, 'L1-alias', m.group(0), 'hit', 'dev-repo-alias', ctx)

    for m in PAT_ALPHA.finditer(body):
        add(2, 'alpha-wave', m.group(0), 'wl', 'wl-product-version', ctx_around(m, body, m.group(0)))

    # ---- ③ 角色与流程用语（单列，供裁决） ----
    for m in PAT_ROLE.finditer(body):
        add(3, 'role', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))
    for m in PAT_USER_DECISION.finditer(body):
        add(3, 'user-decision', m.group(0), 'hit', '', ctx_around(m, body, m.group(0)))

    return found


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

def iter_files_git(repo, commit='HEAD'):
    # 用 ls-tree 而非 ls-files：ls-files 反映索引（会随后续提交漂移），
    # ls-tree 钉死提交，配合 --commit 完整复现某一笔的口径。
    p = subprocess.run(['git', 'ls-tree', '-r', '--name-only', '-z', commit],
                       cwd=repo, capture_output=True)
    if p.returncode != 0:
        raise SystemExit('git ls-tree failed: %s' % p.stderr.decode('utf-8', 'replace'))
    for name in p.stdout.split(b'\x00'):
        if name:
            yield name.decode('utf-8', 'replace')


def read_head(repo, rel, commit='HEAD'):
    p = subprocess.run(['git', 'show', commit + ':' + rel], cwd=repo, capture_output=True)
    if p.returncode != 0:
        return None
    return p.stdout


def strip_comments_for_compare(rel, text):
    """产出「代码骨架」：删除全部注释段后，把所有空白序列折叠成单个空格。
    骨架只由代码 token 构成——注释的新增/改写/删除、行数变化都不影响骨架，
    故「只动了注释」的两版骨架相同；动了代码 token 则骨架不同。
    返回 None 表示该文件类型没有注释抽取器（跳过核对并如实上报）。"""
    ext = ext_of(rel)
    if ext == 'md':
        return ' '.join(text.split())  # md 无注释可剥：只做空白归一
    try:
        comments = extract_comments(rel, text)
    except Exception:
        return None
    if comments is None:
        return None
    lines = text.split('\n')
    n_lines = len(lines)
    line_len = [len(x) for x in lines]
    offs = [0]
    for x in lines:
        offs.append(offs[-1] + len(x) + 1)

    spans = []   # (start_off, end_off) 删除区间（含开口与收尾记号）
    for (l1, l2, col1, kind, body) in comments:
        start = offs[l1 - 1] + col1
        if kind in ('line', 'hash', 'bat') or kind.endswith('-comment'):
            end = offs[l1 - 1] + line_len[l1 - 1]        # 行注释到行尾
        elif kind == 'block':
            end = start + 2 + len(body) + 2              # /* body */
        elif kind == 'xml':
            end = start + 4 + len(body) + 3              # <!-- body -->
        elif kind == 'docstring':
            q = text[start:start + 3]
            if q not in ('"""', "'''"):
                q = text[start:start + 1]
            end = start + len(q) + len(body) + len(q)
        else:
            end = offs[l2 - 1] + line_len[l2 - 1]
        spans.append((start, min(end, len(text))))
    spans.sort()
    out = []
    pos = 0
    for (a, b) in spans:
        if a < pos:
            continue   # 重叠（不该发生）——保守跳过后段
        out.append(text[pos:a])
        pos = b
    out.append(text[pos:])
    return ' '.join(''.join(out).split())


def verify_comments_only(repo):
    """只读核对：对工作树相对 HEAD 的每个改动文件，比较「去注释文本」。
    一致 => 该文件的改动只动了注释。输出明细到 stdout。"""
    p = subprocess.run(['git', 'diff', '--name-only', 'HEAD'], cwd=repo,
                       capture_output=True)
    names = [n for n in p.stdout.decode('utf-8', 'replace').split('\n') if n.strip()]
    p2 = subprocess.run(['git', 'diff', '--cached', '--name-only'], cwd=repo,
                        capture_output=True)
    cached = [n for n in p2.stdout.decode('utf-8', 'replace').split('\n') if n.strip()]
    names = sorted(set(names) | set(cached))
    if not names:
        print('no changes vs HEAD')
        return
    bad = 0
    skipped = 0
    for rel in names:
        rel_n = rel.replace('\\', '/')
        head = read_head(repo, rel_n)
        try:
            with open(os.path.join(repo, rel_n), 'rb') as f:
                wt = f.read()
        except OSError:
            print('MISSING-IN-WORKTREE\t%s' % rel_n)
            bad += 1
            continue
        if head is None:
            print('NEW-FILE\t%s（新文件无 HEAD 版本，人工看）' % rel_n)
            continue
        try:
            head_t = head.decode('utf-8')
            wt_t = wt.decode('utf-8')
        except UnicodeDecodeError:
            print('NON-UTF8\t%s（人工看）' % rel_n)
            continue
        h = strip_comments_for_compare(rel_n, head_t)
        w = strip_comments_for_compare(rel_n, wt_t)
        if h is None or w is None:
            print('SKIP(no-comment-extractor)\t%s' % rel_n)
            skipped += 1
            continue
        if h == w:
            print('OK comments-only\t%s' % rel_n)
        else:
            bad += 1
            # 找出第一处差异行，便于人工
            hl, wl = h.split('\n'), w.split('\n')
            for i in range(min(len(hl), len(wl))):
                if hl[i] != wl[i]:
                    print('DIFF\t%s:%d' % (rel_n, i + 1))
                    break
            else:
                print('DIFF\t%s（行数不同）' % rel_n)
    print('== files=%d diff-not-comments-only=%d skipped=%d ==' % (len(names), bad, skipped))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--mode', choices=['git', 'dir', 'verify'], required=True)
    ap.add_argument('--source', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--name', default='scan')
    ap.add_argument('--commit', default='HEAD',
                    help='git 模式读哪个提交（默认 HEAD；可钉 7090f18 复现工单口径）')
    args = ap.parse_args()

    os.makedirs(args.out, exist_ok=True)
    if args.mode == 'verify':
        verify_comments_only(args.source)
        return
    hits_path = os.path.join(args.out, 'hits-%s.tsv' % args.name)
    files_path = os.path.join(args.out, 'files-%s.tsv' % args.name)
    sum_path = os.path.join(args.out, 'summary-%s.txt' % args.name)

    rows = []
    file_rows = []
    n_files = 0
    n_binary = 0

    if args.mode == 'git':
        files = list(iter_files_git(args.source, args.commit))
    else:
        files = []
        for dp, _dn, fns in os.walk(args.source):
            for fn in fns:
                full = os.path.join(dp, fn)
                rel = os.path.relpath(full, args.source).replace('\\', '/')
                files.append(rel)

    for rel in files:
        n_files += 1
        rel_n = rel.replace('\\', '/')
        low = rel_n.lower()
        if args.mode == 'git':
            data = read_head(args.source, rel, args.commit)
            if data is None:
                continue
        else:
            try:
                with open(os.path.join(args.source, rel_n), 'rb') as f:
                    data = f.read()
            except OSError:
                continue
        if b'\x00' in data[:BIN_SNIFF] or low.rsplit('.', 1)[-1] in SKIP_EXT:
            n_binary += 1
            file_rows.append((rel_n, 'binary/skip', 0))
            continue
        try:
            text = data.decode('utf-8')
        except UnicodeDecodeError:
            text = data.decode('utf-8', 'replace')
        comments = extract_comments(rel_n, text)
        if comments is None:
            n_binary += 1
            file_rows.append((rel_n, 'binary/skip', 0))
            continue
        nhit = 0
        sc = scope_of(rel_n)
        for (l1, l2, col1, kind, body) in comments:
            for (cat, pat, tok, disp, reason, ctx) in classify(rel_n, kind, body, l1):
                frag = ' '.join(body.split())[:160]
                if sc == 'upstream' and disp == 'hit':
                    disp = 'upstream'    # 上游件：照报，不进清理清单
                if kind == 'docstring' and disp in ('hit', 'docstring') and sc != 'upstream':
                    disp = 'docstring'   # 单列：docstring 是字面量但行文是注释，供裁决
                clean = lambda s: re.sub(r'[\x00-\x1f\x7f]+', ' ', str(s))
                rows.append((rel_n, clean(l1 if l1 == l2 else '%d-%d' % (l1, l2)),
                             cat, clean(pat), clean(tok), disp, clean(reason), kind, sc,
                             clean(ctx[:120]), frag))
                if disp == 'hit':
                    nhit += 1
        file_rows.append((rel_n, 'ok', nhit))

    with open(hits_path, 'w', encoding='utf-8', newline='') as f:
        f.write('file\tline\tcategory\tpattern\ttoken\tdisposition\twl_reason\tcomment_kind\tscope\tctx\tfragment\n')
        for r in rows:
            f.write('\t'.join(str(x) for x in r) + '\n')

    with open(files_path, 'w', encoding='utf-8', newline='') as f:
        f.write('file\tstatus\thits\n')
        for r in file_rows:
            f.write('\t'.join(str(x) for x in r) + '\n')

    # ---- 汇总 ----
    def cnt(pred):
        return sum(1 for r in rows if pred(r))

    hit_rows = [r for r in rows if r[5] == 'hit']
    by_cat = collections.Counter(r[2] for r in hit_rows)
    by_pat = collections.Counter((r[2], r[3]) for r in hit_rows)
    by_disp = collections.Counter(r[5] for r in rows)
    by_scope = collections.Counter(r[8] for r in hit_rows)
    by_dir = collections.Counter()
    by_ext = collections.Counter()
    by_file = collections.Counter()
    fset = set()
    for r in hit_rows:
        top = r[0].split('/', 1)[0]
        by_dir[top] += 1
        e = r[0].rsplit('.', 1)[-1].lower() if '.' in r[0] else '(none)'
        by_ext[e] += 1
        by_file[r[0]] += 1
        fset.add(r[0])

    with open(sum_path, 'w', encoding='utf-8', newline='') as f:
        f.write('source=%s mode=%s files=%d binary_or_skipped=%d\n' %
                (args.source, args.mode, n_files, n_binary))
        f.write('hit rows=%d  files_with_hits=%d\n' % (len(hit_rows), len(fset)))
        f.write('dispositions: %s\n' % dict(by_disp))
        f.write('hit by scope: %s\n' % dict(by_scope))
        f.write('\n-- hits by category --\n')
        for k, v in sorted(by_cat.items()):
            f.write('cat%d %d\n' % (k, v))
        f.write('\n-- hits by pattern --\n')
        for (c, p), v in sorted(by_pat.items()):
            f.write('cat%d %-12s %d\n' % (c, p, v))
        f.write('\n-- hits by top dir --\n')
        for k, v in sorted(by_dir.items(), key=lambda kv: -kv[1]):
            f.write('%-24s %d\n' % (k, v))
        f.write('\n-- hits by ext --\n')
        for k, v in sorted(by_ext.items(), key=lambda kv: -kv[1]):
            f.write('%-12s %d\n' % (k, v))
        f.write('\n-- hits by file --\n')
        for k, v in sorted(by_file.items(), key=lambda kv: -kv[1]):
            f.write('%5d  %s\n' % (v, k))
    print('hits=%d files_with_hits=%d -> %s' % (len(hit_rows), len(fset), hits_path))


if __name__ == '__main__':
    main()
