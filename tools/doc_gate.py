#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
doc_gate.py - 文档敏感形状门禁（只读扫描）

用途
    对给定的一个或多个根目录做敏感形状扫描：只报文件与计数，
    绝不打印命中内容。返回退出码 0=无命中；1=有命中；2=用法错误或读文件失败。

用法
    python -I -X utf8 doc_gate.py --root <目录> [--root <目录> ...]
        [--exclude-name <通配> ...] [--exclude-ip <地址> ...]
        [--exclude-first-octet <数字> ...] [--locations] [--list-files]

形状口径（七类）与排除口径的来历
    前四类形状与排除沿用 accept/_verify/lead-inventory/shape_scan.py 的
    既有口径（gov03-plan tools/scan_docs_shapes.py 同款正则）。2026-12-13
    验收负责人凌晨裁决：排除不扩、还收回一条（见下 c)）；检测形状加三类
    （homedir / vmhost / windir，认法见下 5)–7)）；排除项与名单做成参数
    与注释，不散落在逻辑里。
      1) ipv4：点分四段地址样式。默认排除（每条来历如下）：
         a) 单独一条回环地址（EXCLUDED_IPV4_EXACT_DEFAULT 第 1 条）——本机
            回环不算敏感，既有口径（shape_scan.py 同款）；
         b) 单独一条未指定地址（EXCLUDED_IPV4_EXACT_DEFAULT 第 2 条）——
            占位/未指定地址不算敏感，既有口径（shape_scan.py 同款）。
         以上两条精确地址常量在本文件下方常量区，写成「分段拼接」的形式
         （让本脚本自身也能被形状扫描 0 命中）；如需追加（口径扩容由验收
         负责人定），用 --exclude-ip 参数追加，不改逻辑。
         c) 既有口径里「首段为 10 的点分四段当版本号排除」一条已按
            2026-12-13 裁决取消（lead-rulings G3-D4 与 §11：82 处亲核全是
            网络地址、没有版本号，「当版本号排除」的理由不成立；不新增
            排除，放行靠清零）。默认不再排除任何首段；如个别场景确需
            排除，用 --exclude-first-octet 显式给出。
      2) userhost：用户名@主机样式（主机为点分四段或点分域名；两种主机
         认法不动）。@ 前的用户名段任何文字都算（不只英文——2026-12-13
         验收裁决「文档门盲区修复」：非英文账号写在主机前面此前认不出）。
      3) privkey：私钥块起头标记。
      4) skstring：sk- 开头长串（前缀后主体不少于 16 个字符）。
      5) homedir：家目录路径——/home/ 后跟一个非空名字段（光秃秃的
         /home/ 是代码里的常见写法，不算形状）。名字段任何文字都算
         （不只英文——2026-12-13 验收裁决「文档门盲区修复」；原「账号名
         不含点」的限定随之取消）。名字段的界定：分隔符后面、到下一个
         路径分隔符、空白、引号或尖括号为止的一段；尖括号包住的占位
         （如 <用户名>）与省略号（… 或 ...）起头不是真实路径、不算命中。
         出厂家目录走白名单参数 --factory-home-user <名>（可重复），
         比照「命中的名字段」做，命中段名字在名单内不计。名单值经
         2026-12-13 验收确认：出厂默认账号唯一（aiuser，出处=出厂树
         盘点脚本、ISO 工厂树卫生检查允许集、出厂树刷新脚本），不扩至
         家目录不在 /home/ 下的其他出厂账号；门禁缺省从严，本参数不带
         缺省值，需要排除时显式传 --factory-home-user aiuser。
      6) vmhost：虚拟机主机名样式——两种认法并用：泛化样式只收带
         -virtual-machine 或 -vm 两种后缀的主机名 token（后缀不分大小写，
         大写与混合大小写同样命中；名单认法的条目保持精确匹配）；另加
         --vmhost-list <文件> 名单认法（逐行一个已知主机名，井号注释行，
         可重复给多份；名单文件不进仓，由验收负责人维护）。同一处文本
         两认法都命中时按一处计。
      7) windir：Windows 用户目录路径——前缀四种写法：盘符、冒号、反斜杠
         接 Users 段接目录分隔符；盘符、冒号、正斜杠接 Users 段接目录
         分隔符；斜杠 c 斜杠与斜杠 mnt 斜杠盘斜杠两种斜杠前缀接 Users
         段接目录分隔符（首一种的反斜杠在本行按 Python 字符串转义写成
         两个）。名字段非空、任何文字都算（不只英文——2026-12-13 验收
         裁决「文档门盲区修复」），界定同 homedir：目录分隔符后面、到
         下一个路径分隔符、空白、引号或尖括号为止；尖括号包住的占位
         （如 <用户名>）与省略号（… 或 ...）起头不是真实路径、不算命中。
    误报容忍度 0：命中即红（退出码 1）；确属公开常量或示例的，逐条进
    --exclude-name（文件级）或 --exclude-ip 并写明理由，不做形状内豁免。
    文件级豁免（如归档路径、单份点名不扫的文件）一律走 --exclude-name：
    fnmatch 通配对相对路径的每一段做匹配（大小写敏感），任一段命中即
    整份文件跳过、不开读。

安全行为
    - 密钥名样式的文件不开读、默认算命中（2026-12-13 裁决 §10 表第 6 条：
      讲口令处置的文档恰恰最可能带敏感内容——列「KEYNAME<TAB>相对路径」
      一行、退出码 1；--exclude-name 仍可整份排除。沿用 shape_scan.py
      口径，正则同款：id_rsa 一类起名、pem/key/p12/pfx/kdbx 扩展、
      token/secret/credential/password 字样、authorized_keys、
      known_hosts、netrc、_key. 结尾段）。
    - 文本扩展名含零字节的文件（含 UTF-16 等宽字节编码）→ binarytext
      计数、不开读、只列名（裁决 §10 表第 4 条：进仓前要么转成 UTF-8，
      要么明确不进仓）；.git/ 与 __pycache__ 目录跳过；符号链接
      （文件与目录）一律不跟随。
    - 只扫文本扩展名：md txt tsv csv py sh json yaml yml toml。

输出
    明细：每个有命中的文件每形状一行「相对根路径<TAB>形状<TAB>计数」；
      密钥名文件一行「KEYNAME<TAB>相对路径」（不开读、只列名）；
      --locations 时把该（文件,形状）的每处命中追加一行
      「LOC<TAB>路径<TAB>形状<TAB>行<TAB>列<TAB>长度」（行、列从 1 起数，
      长度为命中串字符数；仍然不出现命中内容）。多根时每条明细行行首
      加根序号列（1 起数）；单根不加、输出与单根口径一致。
    --list-files 时在明细后追加三节（每根各一套、只列相对路径、排序）：
      FILES<TAB>份数 及有命中文件各行；NONUTF8<TAB>份数 及非 UTF-8 文本
      各行；BINARYTEXT<TAB>份数 及含零字节文本各行。
    合计：每个根一行「TOTAL<TAB>homedir=<处>/<份>... 」按形状字母序，
      末尾附 scanned=<开读份数> keynamed=<按名命中不开读份数>
      binarytext=<含零字节跳过份数> nonutf8=<非 UTF-8 已按字节再扫份数>；
      多根时最后加一行「ALL ...」汇总全部根。
    读文件失败：向 stderr 写一行「ERROR<TAB>相对根路径<TAB>原因」，继续扫
      其余文件，最终退出码 2。
    路径一律相对各自的根、正斜杠分隔；任何输出（含 stderr 与出错路径）
    都不出现绝对路径，故不含家目录与用户名。

已知限制
    - 非 UTF-8 文本按 2026-12-13 裁决三项口径第一条处理：按 UTF-8 解码，
      解不开的单独计数进 NONUTF8 清单、并按字节再扫一遍（七类形状的前缀
      与主干部均为 ASCII，名字段按解码后的文字照常匹配，逐字节扫描照常
      命中；该类文件的命中位置行、列按字节计）。
      文本扩展名含零字节的文件进 BINARYTEXT 清单、不开读；UTF-16 等宽字节
      编码都含零字节，会进该清单（不再悄悄漏过）。进仓前这类文件要么转成
      UTF-8，要么明确不进仓。
"""
import argparse
import fnmatch
import io
import os
import re
import sys

# ---------------- 排除口径常量区（改动只动这里与模块注释） ----------------
# 来源：accept/_verify/lead-inventory/shape_scan.py 既有口径，见模块 docstring。
# 两个精确地址写成「分段拼接」的常量，是为了让本脚本自身也能被形状扫描 0 命中。
EXCLUDED_IPV4_EXACT_DEFAULT = ("127." + "0.0.1", "0." + "0.0.0")
# 「首段为 10 当版本号排除」已按 2026-12-13 裁决取消（lead-rulings §10 表
# 第 3 条、§11：82 处亲核全是网络地址、无版本号；G3-D4：不新增排除，还收回
# 这一条）。默认排除的首段集合为空；--exclude-first-octet 仍可显式追加。
EXCLUDED_IPV4_FIRST_OCTET_DEFAULT = ()

TEXT_SUFFIXES = (".md", ".txt", ".tsv", ".csv", ".py", ".sh",
                 ".json", ".yaml", ".yml", ".toml")
SKIP_DIRS = {".git", "__pycache__"}

# 密钥名样式（不开读、按名计数），沿用 shape_scan.py 同款正则。
KEY_NAME = re.compile(r"(^id_(rsa|dsa|ecdsa|ed25519)|\.(pem|key|p12|pfx|kdbx)$"
                      r"|(^|[._-])(token|secret|credential|password)([._-]|$)"
                      r"|authorized_keys|known_hosts|\.netrc|_key\.)", re.I)

# 七类形状正则：ipv4/privkey/skstring 与 scan_docs_shapes.py 同款不动；
# homedir/vmhost/windir 三类按 2026-12-13 裁决（§10 表第 2 条、§14 第 6 条）
# 加入；userhost 用户名段、homedir 与 windir 名字段的「任何文字都算」按
# 同日验收裁决「文档门盲区修复」放开（主机段与前缀认法不动）。为让本文件
# 自身也能被形状扫描 0 命中，privkey、skstring 与名字段的模式串拆成多段
# 拼接（运行期拼接结果与设计逐字符相同），源码文本不构成完整形状。
SHAPE_ORDER = ("homedir", "ipv4", "privkey", "skstring", "userhost",
               "vmhost", "windir")

# 名字段（windir 与 homedir 同一界定，见文件头 5)/7)）：目录分隔符后面、
# 到下一个路径分隔符、空白、引号或尖括号为止的一段；须非空；尖括号包住
# 的占位（如 <用户名>）与省略号（… 或 ...）起头不是真实路径，不算命中。
NAME_SEGMENT_SRC = (r"(?!…)(?!\.\.\.)"
                    "[^\\s/\\\\<>\"']+")

# homedir：/home/ 后跟一个非空名字段（任何文字都算，界定见上）；命中段
# 的名字可被出厂家目录白名单 --factory-home-user 排除，比照「命中的名字
# 段」做（名单由验收负责人从冻结提交实测确认）。
HOMEDIR_PREFIX = "/home/"
RX_HOMEDIR = re.compile(r"(?<!\w)/home/" + NAME_SEGMENT_SRC)

# vmhost：泛化样式源码（只收 -virtual-machine 与 -vm 两种后缀；后缀不分
# 大小写——主机名不区分大小写，2026-12-13 验收返工；局部内联标志 (?i:…)
# 只作用于后缀字面量，名单认法的条目匹配保持精确）；名单认法由
# build_shape_res 按 --vmhost-list 动态并入同一模式。
VMHOST_GENERIC_SRC = r"[A-Za-z0-9][A-Za-z0-9-]*(?i:(?:-virtual-machine|-vm))"

# windir：前缀四种写法（盘符、冒号、反斜杠或正斜杠接 Users 段接分隔符；
# 斜杠 c、斜杠 mnt 斜杠盘两种斜杠前缀接 Users 段接分隔符，见文件头 7)），
# 前缀认法不动；名字段非空、任何文字都算，界定见 NAME_SEGMENT_SRC。
RX_WINDIR = re.compile(r"(?<!\w)(?:[A-Za-z]:[/\\]Users[/\\]"
                       r"|/(?:mnt/[A-Za-z]|c|C)/Users[/\\])"
                       + NAME_SEGMENT_SRC)

STATIC_SHAPE_RES = (
    ("homedir", RX_HOMEDIR),
    ("ipv4", re.compile(r"(?<![\w.])(\d{1,3}(?:\.\d{1,3}){3})(?![\w.])")),
    ("privkey", re.compile("-----BEGIN(?: [A-Z0-9]+)*"
                           + " PRIVATE KEY(?: BLOCK)?-----")),
    ("skstring", re.compile(r"(?<![A-Za-z0-9_/-])sk-" + r"[A-Za-z0-9_-]{16,}")),
    ("userhost", re.compile(r"(?<![\w.-])[^\s@]+"
                            r"@(?:\d{1,3}(?:\.\d{1,3}){3}"
                            r"|[A-Za-z0-9][A-Za-z0-9.-]*\.[A-Za-z]{2,})"
                            r"(?![\w.-])")),
    ("windir", RX_WINDIR),
)


def build_shape_res(vmhost_names):
    """七类形状的编译表：静态六类 + vmhost 组合正则（泛化样式与名单条目
    交替并在一个模式里，同一处文本同形状只计一次）。"""
    alts = [VMHOST_GENERIC_SRC]
    alts.extend("(?:%s)" % re.escape(n) for n in sorted(set(vmhost_names)))
    vmhost_rx = re.compile("(?<![\\w.-])(?:%s)(?![\\w-])" % "|".join(alts))
    pairs = list(STATIC_SHAPE_RES)
    pairs.insert(5, ("vmhost", vmhost_rx))
    return tuple(pairs)

RE_FULL_IP = re.compile(r"\d{1,3}(?:\.\d{1,3}){3}")
RE_OCTET = re.compile(r"\d{1,3}")


def make_ip_excluded(exact_extra, first_extra):
    """合成 ipv4 排除判定：默认常量 + 命令行追加项（参数化，不散落逻辑）。"""
    exact = set(EXCLUDED_IPV4_EXACT_DEFAULT) | set(exact_extra)
    first = set(EXCLUDED_IPV4_FIRST_OCTET_DEFAULT) | set(first_extra)
    return lambda ip: ip in exact or ip.split(".")[0] in first


def iter_candidate_files(root):
    """按既有口径遍历：跳过 .git//__pycache__、符号链接目录与文件。"""
    for folder, dirs, names in os.walk(root):
        dirs[:] = sorted(
            d for d in dirs
            if d not in SKIP_DIRS and not os.path.islink(os.path.join(folder, d)))
        for name in sorted(names):
            path = os.path.join(folder, name)
            if os.path.islink(path):
                continue
            yield path


def is_excluded_by_name(rel_posix, patterns):
    """--exclude-name：相对路径任一段被通配命中即整份跳过。"""
    if not patterns:
        return False
    for seg in rel_posix.split("/"):
        for pat in patterns:
            if fnmatch.fnmatchcase(seg, pat):
                return True
    return False


def locations_of(text, match):
    """命中位置：1 起数的（行, 列）与命中串长度。"""
    line = text.count("\n", 0, match.start()) + 1
    line_start = text.rfind("\n", 0, match.start()) + 1
    col = match.start() - line_start + 1
    return line, col, len(match.group(0))


def scan_root(root, shape_res, name_pats, ip_excluded, factory_users,
              want_locations, line_prefix=""):
    """扫一个根。返回 (out_lines, file_set, totals, counters, nonutf8_set,
    binarytext_set, read_failed)。

    totals: 形状名 -> [处数, 份文件数]；
    counters: scanned/keynamed/binarytext/nonutf8；
    nonutf8_set / binarytext_set: 两类特殊文件的相对路径集合。
    factory_users: 出厂家目录白名单（账号名集合），homedir 命中段的名字
    在集合内不计。
    line_prefix: 多根时每条明细行的行首前缀（根序号列，形如「2<TAB>」；
    单根传空串、输出与改前逐字节一致）。
    """
    out = []
    file_set = set()
    nonutf8_set = set()
    binarytext_set = set()
    totals = {name: [0, 0] for name in SHAPE_ORDER}
    counters = {"scanned": 0, "keynamed": 0, "binarytext": 0, "nonutf8": 0}
    read_failed = False
    for path in iter_candidate_files(root):
        rel = os.path.relpath(path, root).replace(os.sep, "/")
        if is_excluded_by_name(rel, name_pats):
            continue
        if KEY_NAME.search(os.path.basename(path)):
            # 2026-12-13 裁决 §10 表第 6 条：讲口令处置的文档恰恰最可能带
            # 敏感内容——密钥名文件默认算命中（不开读、scanned 不计、只列
            # 名）；--exclude-name 仍可整份排除（上一道判断）。
            counters["keynamed"] += 1
            out.append("%sKEYNAME\t%s" % (line_prefix, rel))
            file_set.add(rel)
            continue
        if os.path.splitext(path)[1].lower() not in TEXT_SUFFIXES:
            continue
        try:
            with io.open(path, "rb") as fh:
                data = fh.read()
        except OSError as exc:
            sys.stderr.write("ERROR\t%s\t%s\n" % (rel, exc.strerror or str(exc)))
            read_failed = True
            continue
        if b"\x00" in data:
            counters["binarytext"] += 1
            binarytext_set.add(rel)
            continue
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            # 非 UTF-8 文本（2026-12-13 裁决三项口径第一条）：单独计数进
            # NONUTF8 清单，并按字节再扫一遍——七类形状的前缀与主干部均
            # 为 ASCII，名字段按 latin-1 解码后的文字同样匹配，latin-1 把
            # 字节逐一映射成同值码点、形状照常命中；该类文件的命中位置
            # 行、列按字节计。
            counters["nonutf8"] += 1
            nonutf8_set.add(rel)
            text = data.decode("latin-1")
        counters["scanned"] += 1
        per_file = []
        for name, rx in shape_res:
            matches = list(rx.finditer(text))
            if name == "ipv4":
                matches = [m for m in matches if not ip_excluded(m.group(0))]
            elif name == "homedir":
                matches = [m for m in matches if m.group(0)[len(HOMEDIR_PREFIX):]
                           not in factory_users]
            if matches:
                per_file.append((name, matches))
        for name, matches in per_file:
            rel_sh = rel
            out.append("%s%s\t%s\t%d" % (line_prefix, rel_sh, name, len(matches)))
            file_set.add(rel_sh)
            totals[name][0] += len(matches)
            totals[name][1] += 1
            if want_locations:
                for m in matches:
                    line, col, length = locations_of(text, m)
                    out.append("%sLOC\t%s\t%s\t%d\t%d\t%d"
                               % (line_prefix, rel_sh, name, line, col, length))
    return out, file_set, totals, counters, nonutf8_set, binarytext_set, \
        read_failed


def totals_line(label, totals, counters):
    parts = ["%s=%d/%d" % (n, totals[n][0], totals[n][1]) for n in SHAPE_ORDER]
    parts.append("scanned=%d" % counters["scanned"])
    parts.append("keynamed=%d" % counters["keynamed"])
    parts.append("binarytext=%d" % counters["binarytext"])
    parts.append("nonutf8=%d" % counters["nonutf8"])
    return "%s\t%s" % (label, "\t".join(parts))


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog="doc_gate.py",
        description="文档敏感形状门禁（只读；只报文件与计数，不打印命中内容）")
    ap.add_argument("--root", action="append", required=True, metavar="DIR",
                    help="扫描根目录，可重复")
    ap.add_argument("--exclude-name", action="append", default=[], metavar="GLOB",
                    help="文件级豁免：对相对路径每一段做 fnmatch（可重复）")
    ap.add_argument("--exclude-ip", action="append", default=[], metavar="A.B.C.D",
                    help="追加排除的完整点分四段（默认口径见文件头，可重复）")
    ap.add_argument("--exclude-first-octet", action="append", default=[], metavar="N",
                    help="显式追加排除首段为 N 的点分四段（默认不排除任何"
                         "首段；原首段 10 的默认排除已按 2026-12-13 裁决取消，"
                         "可重复）")
    ap.add_argument("--factory-home-user", action="append", default=[],
                    metavar="NAME",
                    help="出厂家目录白名单：/home/<NAME> 的命中不计"
                         "（可重复）。2026-12-13 验收确认：出厂默认账号唯一"
                         "（aiuser；出处=出厂树盘点脚本、ISO 工厂树卫生检查"
                         "允许集、出厂树刷新脚本），不扩至家目录不在 /home/"
                         "下的其他出厂账号；门禁缺省从严，本参数不带缺省值，"
                         "需要排除时显式传 --factory-home-user aiuser")
    ap.add_argument("--vmhost-list", action="append", default=[], metavar="FILE",
                    help="已知虚拟机主机名名单文件：逐行一个名字，井号注释行，"
                         "须 UTF-8（解不开报用法错误、退出码 2；可重复；"
                         "名单文件不进仓，由验收负责人维护）")
    ap.add_argument("--locations", action="store_true",
                    help="追加每处命中的行、列、长度（不含内容）")
    ap.add_argument("--list-files", action="store_true",
                    help="追加有命中文件的清单一节")
    args = ap.parse_args(argv)

    for ip in args.exclude_ip:
        if not RE_FULL_IP.fullmatch(ip):
            sys.stderr.write("USAGE-ERROR\t--exclude-ip 需为点分四段: %s\n" % ip)
            return 2
    for n in args.exclude_first_octet:
        if not RE_OCTET.fullmatch(n):
            sys.stderr.write("USAGE-ERROR\t--exclude-first-octet 需为 1-3 位数字: %s\n" % n)
            return 2

    roots = []
    for root in args.root:
        if not os.path.isdir(root):
            sys.stderr.write("USAGE-ERROR\troot 不是目录: %s\n" % os.path.basename(root))
            return 2
        roots.append(root)

    vmhost_names = []
    for path in args.vmhost_list:
        if not os.path.isfile(path):
            sys.stderr.write("USAGE-ERROR\tvmhost-list 不是文件: %s\n"
                             % os.path.basename(path))
            return 2
        try:
            with io.open(path, "r", encoding="utf-8") as fh:
                for line in fh:
                    s = line.strip()
                    if s and not s.startswith("#"):
                        vmhost_names.append(s)
        except UnicodeDecodeError:
            # 2026-12-13 验收返工：名单解不开 UTF-8 报一行用法错误退出码 2
            # （不带文件内容），不与「有命中」的退出码 1 混淆。
            sys.stderr.write("USAGE-ERROR\tvmhost-list 不是 UTF-8 文本: %s\n"
                             % os.path.basename(path))
            return 2
        except OSError as exc:
            sys.stderr.write("USAGE-ERROR\tvmhost-list 读取失败: %s\n"
                             % (exc.strerror or str(exc)))
            return 2

    ip_excluded = make_ip_excluded(args.exclude_ip, args.exclude_first_octet)
    shape_res = build_shape_res(vmhost_names)
    factory_users = set(args.factory_home_user)
    grand = {name: [0, 0] for name in SHAPE_ORDER}
    grand_counters = {"scanned": 0, "keynamed": 0, "binarytext": 0,
                      "nonutf8": 0}
    any_hit = False
    any_read_fail = False

    multi_root = len(roots) > 1
    for root_index, root in enumerate(roots, 1):
        prefix = ("%d\t" % root_index) if multi_root else ""
        out, file_set, totals, counters, nonutf8_set, binarytext_set, \
            read_failed = scan_root(
                root, shape_res, args.exclude_name, ip_excluded, factory_users,
                args.locations, prefix)
        any_read_fail = any_read_fail or read_failed
        if file_set:
            any_hit = True
        for line in out:
            sys.stdout.write(line + "\n")
        if args.list_files:
            sys.stdout.write("FILES\t%d\n" % len(file_set))
            for rel in sorted(file_set):
                sys.stdout.write(rel + "\n")
            sys.stdout.write("NONUTF8\t%d\n" % len(nonutf8_set))
            for rel in sorted(nonutf8_set):
                sys.stdout.write(rel + "\n")
            sys.stdout.write("BINARYTEXT\t%d\n" % len(binarytext_set))
            for rel in sorted(binarytext_set):
                sys.stdout.write(rel + "\n")
        sys.stdout.write(totals_line("TOTAL", totals, counters) + "\n")
        for name in SHAPE_ORDER:
            grand[name][0] += totals[name][0]
            grand[name][1] += totals[name][1]
        for key in grand_counters:
            grand_counters[key] += counters[key]

    if len(roots) > 1:
        sys.stdout.write(totals_line("ALL", grand, grand_counters) + "\n")
    sys.stdout.flush()
    if any_read_fail:
        return 2
    return 1 if any_hit else 0


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    sys.exit(main())
