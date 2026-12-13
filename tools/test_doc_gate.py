#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
test_doc_gate.py - doc_gate.py 的自检（临时目录造夹具，跑完清理）

测什么
------
形状与口径（与 doc_gate.py 文件头一致）：
  1. 七类形状各至少一命中（ipv4 / userhost / privkey / skstring / homedir /
     vmhost / windir；三类新形状各含认法细分：家目录白名单认法、虚拟机
     主机名泛化样式与名单文件认法、Windows 用户目录三种写法各一）；
     「文档门盲区修复」裁决（2026-12-13）细分：windir / homedir 名字段与
     userhost 用户名段任何文字都算（非英文假名各一命中）、名字段须非空
     （裸前缀不算）、尖括号占位与省略号起头不算、非英文出厂账号白名单
     生效、原有英文用例结果不变
  2. 既有排除（回环、全零两条精确地址）与显式参数排除（--exclude-ip、
     --exclude-first-octet；默认排除只此两条，首段 10 已取消）
  3. --exclude-name 文件级豁免（文件名通配与目录段；密钥名文件亦可排除）
  4. 非 UTF-8 文本计数并按字节再扫、含零字节文本计数（NONUTF8 /
     BINARYTEXT 清单节）；UTF-16 夹具不再漏过
  5. --locations 行/列/长度；多根明细行行首根序号列；单根输出格式不变
  6. 退出码 0 / 1 / 2（含锁文件读失败 → exit 2）；--list-files 去重与
     合计聚合；密钥名文件默认算命中（KEYNAME 行、不开读、不出现内容）

夹具纪律
--------
夹具里的形状一律用拼接构造——前缀与主体分开再相接，本文件源码中不得
出现完整的 sk- 长串或私钥块起头标记的字面量；地址夹具一律用文档保留
示例段（RFC 5737：TEST-NET-1/2/3）；主机名与账号名一律假值（非英文
名字段用例甲、例乙、例丙这类编造字样）。

用法
----
  python3 tools/test_doc_gate.py
退出码：0 全过；1 有失败。不联网、不连任何主机，只写系统临时目录。
"""
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

try:
    import msvcrt  # Windows 文件锁，用于构造「读文件失败」夹具
except ImportError:  # 其余平台（如构建机）没有该模块，对应用例跳过
    msvcrt = None

HERE = os.path.dirname(os.path.abspath(__file__))
GATE = os.path.join(HERE, "doc_gate.py")

# ---------- 夹具形状（全部拼接构造，勿改成完整字面量） ----------
ADDR1 = "192.0.2." + "7"            # TEST-NET-1 示例段
ADDR2 = "198.51.100." + "19"        # TEST-NET-2 示例段
ADDR3 = "203.0.113." + "200"        # TEST-NET-3 示例段
LOOPBACK = "127." + "0.0.1"         # 既有排除：回环
ALLZERO = "0." + "0.0.0"            # 既有排除：全零
TENNET = "10." + "77.3.4"           # 既有排除取消后默认命中（见 test_08）
# 三类新形状夹具（2026-12-13 裁决 §10 表第 2 条、§14 第 6 条；主机名与
# 账号名一律假值，拼接构造保证源码文本不构成完整形状）
HOMEDIR = "/home/" + "fixuser"                      # 家目录路径（假账号名）
VMHOST = "fixbox" + "-virtual-machine"              # 泛化后缀样式（假主机名）
VMHOST2 = "fixnode" + "-vm"                         # 泛化后缀样式（假主机名）
VMNAME = "fix-vm-host-1"                            # 名单认法用（假主机名，无泛化后缀）
CASEVM1 = "Fixbox" + "-Virtual-Machine"             # 后缀混合大小写（假主机名）
CASEVM2 = "Node" + "-VM"                            # 后缀大写（假主机名）
WINDIR1 = "C:" + "\\Users\\" + "fixwin"             # 盘符:\Users\名
WINDIR2 = "D" + ":/Users/" + "fixalt"               # 盘符:/Users/名
WINDIR3 = "/c/Users/" + "fixmsys"                   # 斜杠 c 斜杠 Users 前缀
WINDIR4 = "/mnt/e/Users/" + "fixmnt"                # /mnt/<盘>/Users/名
USERHOST = "alice@" + "example.test"
# 「文档门盲区修复」裁决（2026-12-13）夹具：名字段任何文字都算（非英文
# 编造假名 例甲/例乙/例丙），界定到下一分隔符、空白、引号、尖括号；名字段
# 须非空（裸前缀不算）；尖括号占位与省略号起头不算；userhost 用户名段
# 任何文字都算。全部拼接构造，源码文本不构成完整形状。
WINDIR_CN1 = "C:" + "\\Users\\" + "例甲"            # 盘符:\Users\例甲
WINDIR_CN2 = "D" + ":/Users/" + "例乙"              # 盘符:/Users/例乙
WINDIR_CN3 = "/c/Users/" + "例丙"                   # 斜杠 c 前缀接非英文名
WINDIR_CN4 = "/mnt/e/Users/" + "例甲"               # /mnt/<盘>/Users/例甲
WINDIR_BARE = "C:" + "\\Users\\"                    # 名字段省略（裸前缀，不算）
WINDIR_PH = "C:" + "\\Users\\" + "<用户名>"         # 尖括号占位（不算）
WINDIR_ELL1 = "/c/Users/" + "…"                     # 省略号起头（不算）
WINDIR_ELL2 = "/c/Users/" + "..."                   # ASCII 三点起头（不算）
HOMEDIR_CN = "/home/" + "例甲"                      # /home/ 后接非英文名（命中）
HOMEDIR_BARE = "/home/"                             # 裸前缀（不算）
HOMEDIR_PH = "/home/" + "<例名>"                    # 尖括号占位（不算）
HOMEDIR_ELL = "/home/" + "…"                        # 省略号起头（不算）
HOMEDIR_FACTORY_CN = "/home/" + "例丙"              # 非英文出厂假名（白名单用）
USERHOST_CN = "张三" + "@" + "example.test"         # 非英文用户名@假主机
SK_BODY = "A1b2C3d4E5f6G7h8I9j0K1l2"        # 24 个字符的主体
SKSTR = "sk-" + SK_BODY
PKA = "-----BEGIN "
PKB = "PRIVATE KEY-----"
PRIVKEY = PKA + PKB


def run_gate(args):
    proc = subprocess.run([sys.executable, "-I", "-X", "utf8", GATE] + args,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return proc.returncode, proc.stdout.decode("utf-8", "replace"), \
        proc.stderr.decode("utf-8", "replace")


class GateTest(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp(prefix="docgate-test-")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def mk(self, rel, text, newline="\n"):
        path = os.path.join(self.root, rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with io.open(path, "wb") as fh:
            fh.write(text.replace("\n", newline).encode("utf-8"))
        return path

    def scan(self, extra=None, root=None):
        return run_gate(["--root", root or self.root] + (extra or []))

    # ---------- 形状各一 ----------
    def test_01_ipv4_hit(self):
        self.mk("a.md", "see " + ADDR1 + " here\n")
        code, out, err = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tipv4\t1", out)

    def test_02_userhost_hit(self):
        self.mk("a.md", USERHOST + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tuserhost\t1", out)

    def test_03_privkey_hit(self):
        self.mk("a.txt", PRIVKEY + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.txt\tprivkey\t1", out)

    def test_04_sk_hit(self):
        self.mk("a.md", "token = " + SKSTR + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tskstring\t1", out)

    def test_05_two_shapes_one_file(self):
        self.mk("a.md", ADDR1 + "\n" + USERHOST + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tipv4\t1", out)
        self.assertIn("a.md\tuserhost\t1", out)

    # ---------- 三种既有排除各一 ----------
    def test_06_exclude_loopback(self):
        self.mk("a.md", "at " + LOOPBACK + " ok\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("ipv4=0/0", out)

    def test_07_exclude_allzero(self):
        self.mk("a.md", "at " + ALLZERO + " ok\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("ipv4=0/0", out)

    def test_08_first_octet_ten_hits(self):
        # 2026-12-13 裁决（lead-rulings §10 表第 3 条、§11、G3-D4）：「首段
        # 为 10 当版本号排除」取消——82 处亲核全是网络地址、无版本号。
        # 默认口径下首段 10 的地址要命中（夹具前留空格保证形状命中）。
        self.mk("a.md", "see " + TENNET + " here\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tipv4\t1", out)

    def test_08b_first_octet_ten_explicit_exclude(self):
        # 取消默认排除之后，--exclude-first-octet 10 仍可作为显式追加排除。
        self.mk("a.md", "see " + TENNET + " here\n")
        code, out, _ = self.scan(["--exclude-first-octet", "10"])
        self.assertEqual(code, 0)
        self.assertIn("ipv4=0/0", out)

    def test_09_exclude_ip_param(self):
        self.mk("a.md", ADDR2 + "\n")
        code, out, _ = self.scan(["--exclude-ip", ADDR2])
        self.assertEqual(code, 0, out)
        code2, out2, _ = self.scan()
        self.assertEqual(code2, 1)  # 不带参数时仍命中，证明参数生效

    # ---------- --exclude-name ----------
    def test_10_exclude_name_glob(self):
        self.mk("keep-me.md", ADDR1 + "\n")
        self.mk("skip-me.md", ADDR1 + "\n")
        code, out, _ = self.scan(["--exclude-name", "skip-*.md"])
        self.assertEqual(code, 1)  # 通配只挡掉一份，另一份仍命中
        self.assertNotIn("skip-me.md", out)
        self.assertIn("keep-me.md\tipv4\t1", out)
        self.assertIn("scanned=1", out)

    def test_11_exclude_name_dir_segment(self):
        self.mk("archive/x.md", ADDR1 + "\n")
        code, out, _ = self.scan(["--exclude-name", "archive"])
        self.assertEqual(code, 0)
        self.assertIn("scanned=0", out)

    # ---------- --locations ----------
    def test_12_locations_line_col_len(self):
        self.mk("a.md", "hello\n" + ADDR1 + " world\n")
        code, out, _ = self.scan(["--locations"])
        self.assertEqual(code, 1)
        self.assertIn("a.md\tipv4\t1", out)
        self.assertIn("LOC\ta.md\tipv4\t2\t1\t%d" % len(ADDR1), out)

    def test_13_locations_mid_line_col(self):
        text = "ab " + ADDR1 + " cd"
        self.mk("a.md", text + "\n")
        code, out, _ = self.scan(["--locations"])
        self.assertEqual(code, 1)
        col = text.find(ADDR1) + 1
        self.assertIn("LOC\ta.md\tipv4\t1\t%d\t%d" % (col, len(ADDR1)), out)

    # ---------- 退出码 0 / 1 / 2 ----------
    def test_14_exit0_clean(self):
        self.mk("a.md", "nothing sensitive here\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("scanned=1", out)
        self.assertIn("ipv4=0/0", out)

    def test_15_exit2_no_root(self):
        code, _, _ = run_gate(["--locations"])
        self.assertEqual(code, 2)

    def test_16_exit2_root_missing(self):
        code, _, err = self.scan(root=os.path.join(self.root, "no-such"))
        self.assertEqual(code, 2)
        self.assertIn("USAGE-ERROR", err)

    @unittest.skipIf(msvcrt is None, "msvcrt（Windows 文件锁）不存在时跳过")
    def test_17_exit2_read_failure_locked(self):
        path = self.mk("a.md", ADDR1 + "\n")
        fh = io.open(path, "r+b")
        try:
            msvcrt.locking(fh.fileno(), msvcrt.LK_NBLCK, os.path.getsize(path))
            code, _, err = self.scan()
        finally:
            msvcrt.locking(fh.fileno(), msvcrt.LK_UNLCK, os.path.getsize(path))
            fh.close()
        self.assertEqual(code, 2)
        self.assertIn("ERROR\ta.md", err)

    # ---------- 跳过类 ----------
    def test_18_binary_skipped(self):
        # 2026-12-13 裁决 §10 表第 4 条：原 binary 计数细化为 binarytext
        # （文本扩展名含零字节），TOTAL 行字段名同步更新。
        with io.open(os.path.join(self.root, "bin.md"), "wb") as fh:
            fh.write(b"\x00\x01" + ADDR1.encode("ascii") + b"\x00")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("binarytext=1", out)
        self.assertIn("scanned=0", out)

    def test_19_git_dir_skipped(self):
        self.mk(".git/x.md", ADDR1 + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("scanned=0", out)

    def test_20_keyname_counted_as_hit(self):
        # 2026-12-13 裁决 §10 表第 6 条：讲口令处置的文档恰恰最可能带敏感
        # 内容，密钥名文件默认算命中——不开读（scanned 不计）、列 KEYNAME
        # 行（只列名）、退出码 1、不出现文件内容。
        self.mk("id_rsa_notes.md", ADDR1 + "\n" + SKSTR + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("keynamed=1", out)
        self.assertIn("KEYNAME\tid_rsa_notes.md", out)
        self.assertIn("scanned=0", out)
        self.assertNotIn(ADDR1, out)
        self.assertNotIn(SKSTR, out)

    def test_36_keyname_excluded_by_name(self):
        # --exclude-name 仍可整份排除密钥名文件。
        self.mk("id_rsa_notes.md", ADDR1 + "\n")
        code, out, _ = self.scan(["--exclude-name", "id_rsa_notes.md"])
        self.assertEqual(code, 0, out)
        self.assertIn("keynamed=0", out)
        self.assertIn("scanned=0", out)

    def test_21_suffix_whitelist(self):
        self.mk("shot.png", ADDR1 + "\n")
        self.mk("noext", ADDR1 + "\n")
        self.mk("code.py", "# " + ADDR1 + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("code.py\tipv4\t1", out)
        self.assertIn("scanned=1", out)

    # ---------- 输出不含命中内容 ----------
    def test_22_output_has_no_content(self):
        self.mk("a.md", ADDR1 + "\n" + USERHOST + "\n" + PRIVKEY + "\n" + SKSTR + "\n")
        for extra in ([], ["--locations"], ["--list-files"],
                      ["--locations", "--list-files"]):
            code, out, err = self.scan(extra)
            self.assertEqual(code, 1)
            for secret in (ADDR1, USERHOST, PRIVKEY, SKSTR, SK_BODY, PKB):
                self.assertNotIn(secret, out)
                self.assertNotIn(secret, err)

    # ---------- --list-files 与合计 ----------
    def test_23_list_files_dedup(self):
        self.mk("a.md", ADDR1 + "\n" + USERHOST + "\n")
        self.mk("b.md", ADDR2 + "\n")
        code, out, _ = self.scan(["--list-files"])
        self.assertEqual(code, 1)
        self.assertIn("FILES\t2", out)
        a_i = out.index("a.md")
        b_i = out.index("b.md")
        self.assertLess(a_i, b_i)

    def test_24_totals_aggregate(self):
        self.mk("a.md", ADDR1 + "\n" + ADDR3 + "\n")
        self.mk("b.md", ADDR1 + "\n")
        self.mk("c.md", USERHOST + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("ipv4=3/2", out)
        self.assertIn("userhost=1/1", out)
        self.assertIn("privkey=0/0", out)
        self.assertIn("skstring=0/0", out)
        self.assertIn("scanned=3", out)

    def test_25_multi_root_all_row(self):
        root2 = tempfile.mkdtemp(prefix="docgate-test2-")
        try:
            self.mk("a.md", ADDR1 + "\n")
            with io.open(os.path.join(root2, "b.md"), "wb") as fh:
                fh.write(ADDR2.encode("ascii") + b"\n")
            code, out, _ = self.scan(["--root", root2])
            self.assertEqual(code, 1)
            # 七类形状后 TOTAL/ALL 行按形状字母序，ipv4 不再是首列
            self.assertIn("ALL\t", out)
            self.assertIn("ipv4=2/2", out)
            self.assertIn("scanned=2", out)
        finally:
            shutil.rmtree(root2, ignore_errors=True)

    def test_26_crlf_file_ok(self):
        self.mk("a.txt", ADDR1 + "\nline2\n", newline="\r\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.txt\tipv4\t1", out)

    # ---------- 三类新形状（2026-12-13 裁决 §10 表第 2 条、§14 第 6 条） ----------
    def test_27_homedir_hit(self):
        self.mk("a.md", "see " + HOMEDIR + " notes here\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\thomedir\t1", out)

    def test_28_homedir_factory_whitelist(self):
        # 出厂家目录白名单认法：--factory-home-user 给出的账号名不计。
        self.mk("a.md", "see " + HOMEDIR + " notes here\n")
        code, out, _ = self.scan(["--factory-home-user", "fixuser"])
        self.assertEqual(code, 0, out)
        self.assertIn("scanned=1", out)
        code2, _, _ = self.scan()
        self.assertEqual(code2, 1)  # 不带白名单参数时仍命中

    def test_29_vmhost_generic_hits(self):
        # 泛化样式认法：只收 -virtual-machine 与 -vm 两种后缀。
        self.mk("a.md", VMHOST + " is up, " + VMHOST2 + " is down\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tvmhost\t2", out)

    def test_30_vmhost_list_hit(self):
        # 名单认法：--vmhost-list 给出的已知主机名整词命中；
        # 名单外的普通名（无泛化后缀）不命中。名单用假值、不进仓。
        listing = os.path.join(self.root, "vmnames.list")
        with io.open(listing, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("# fixture names only, not a real inventory\n")
            fh.write(VMNAME + "\n")
            fh.write("\n")
        self.mk("a.md", "host " + VMNAME + " reachable\n")
        code, _, _ = self.scan()
        self.assertEqual(code, 0)
        code2, out2, _ = self.scan(["--vmhost-list", listing])
        self.assertEqual(code2, 1)
        self.assertIn("a.md\tvmhost\t1", out2)

    def test_31_windir_three_forms(self):
        text = " ".join([WINDIR1, WINDIR2, WINDIR3, WINDIR4])
        self.mk("a.md", text + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\twindir\t4", out)

    def test_37_vmhost_list_nonutf8_usage_error(self):
        # 2026-12-13 验收返工：名单文件解不开 UTF-8 时报一行用法错误
        # （不带文件内容）并退出码 2，不与「有命中」的退出码 1 混淆。
        listing = os.path.join(self.root, "bad-encoding.list")
        with io.open(listing, "wb") as fh:
            fh.write(VMNAME.encode("ascii") + b"\n")
            fh.write(b"caf\xe9 not-utf8 bytes\n")   # 非 UTF-8 字节序列
        code, out, err = self.scan(["--vmhost-list", listing])
        self.assertEqual(code, 2)
        self.assertIn("USAGE-ERROR", err)
        self.assertNotIn(VMNAME, err)      # 不回显名单内容
        self.assertNotIn("Traceback", err)

    def test_38_vmhost_suffix_case_insensitive(self):
        # 2026-12-13 验收返工：主机名不分大小写，两种后缀大写与混合大小写
        # 都命中（小写行为不变，见 test_29）。
        self.mk("a.md", CASEVM1 + " is up, " + CASEVM2 + " is down\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tvmhost\t2", out)

    # ---------- 「文档门盲区修复」裁决（2026-12-13）：名字段任何文字都算 ----------
    def test_39_windir_nonenglish_names(self):
        # 四种前缀 × 非英文名字段全部命中（原纯英文限定认不出——盲区本体）。
        text = " ".join([WINDIR_CN1, WINDIR_CN2, WINDIR_CN3, WINDIR_CN4])
        self.mk("a.md", text + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\twindir\t4", out)

    def test_40_windir_bare_prefix_not_hit(self):
        # 名字段须非空：只有前缀、名字段省略（裸写法）不算命中。
        self.mk("a.md", "prefix " + WINDIR_BARE + " alone\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0, out)
        self.assertIn("windir=0/0", out)

    def test_41_windir_placeholder_and_ellipsis_not_hit(self):
        # 尖括号包住的占位与省略号（… 或 ...）起头不是真实路径：不算命中。
        text = " ".join([WINDIR_PH, WINDIR_ELL1, WINDIR_ELL2])
        self.mk("a.md", text + "\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0, out)
        self.assertIn("windir=0/0", out)

    def test_42_homedir_nonenglish_name_hit(self):
        # /home/ 后接非英文名：命中（原英数限定认不出——盲区本体）。
        self.mk("a.md", "see " + HOMEDIR_CN + " notes\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\thomedir\t1", out)

    def test_43_homedir_bare_placeholder_not_hit(self):
        # 裸写法（/home/ 后没有名字）、尖括号占位、省略号起头都不算。
        self.mk("a.md", HOMEDIR_BARE + " bare\n")
        self.mk("b.md", HOMEDIR_PH + " ph\n")
        self.mk("c.md", HOMEDIR_ELL + " ell\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0, out)
        self.assertIn("homedir=0/0", out)

    def test_44_homedir_factory_whitelist_nonenglish(self):
        # 出厂白名单对一个非英文出厂假名生效：带参数 0、不带参数仍命中。
        self.mk("a.md", "shell " + HOMEDIR_FACTORY_CN + " ok\n")
        code, out, _ = self.scan(["--factory-home-user", "例丙"])
        self.assertEqual(code, 0, out)
        self.assertIn("homedir=0/0", out)
        code2, out2, _ = self.scan()
        self.assertEqual(code2, 1)
        self.assertIn("a.md\thomedir\t1", out2)

    def test_45_userhost_nonenglish_local(self):
        # userhost 用户名段任何文字都算：非英文用户名@主机命中
        # （主机段两种认法不动）。
        self.mk("a.md", USERHOST_CN + " signed\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("a.md\tuserhost\t1", out)

    # ---------- 非 UTF-8 与含零字节文本的两类文件计数（裁决 §10 表第 4 条、
    # 三项口径第一条：按 UTF-8 解码，解不开逐字节再扫并进 NONUTF8 清单） ----------
    def test_32_nonutf8_counted_and_scanned(self):
        # 单字节编码（latin-1）文本：UTF-8 解不开 → nonutf8 计数、
        # 按字节再扫（形状均 ASCII）照常命中。
        raw = "caf\xe9 note " + ADDR1 + " end\n"
        path = os.path.join(self.root, "n.md")
        with io.open(path, "wb") as fh:
            fh.write(raw.encode("latin-1"))
        code, out, _ = self.scan()
        self.assertEqual(code, 1)
        self.assertIn("n.md\tipv4\t1", out)
        self.assertIn("nonutf8=1", out)
        code2, out2, _ = self.scan(["--list-files"])
        self.assertEqual(code2, 1)
        self.assertIn("NONUTF8\t1\nn.md\n", out2)

    def test_33_binarytext_nul_counted(self):
        # 文本扩展名含零字节 → binarytext 计数、列名、不开读内容。
        path = os.path.join(self.root, "b.md")
        with io.open(path, "wb") as fh:
            fh.write(b"report\x00tail\n")
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("binarytext=1", out)
        self.assertIn("scanned=0", out)
        code2, out2, _ = self.scan(["--list-files"])
        self.assertEqual(code2, 0)
        self.assertIn("BINARYTEXT\t1\nb.md\n", out2)

    def test_34_utf16_fixture_counted(self):
        # UTF-16 编码（带零字节）不再漏过：进 binarytext 清单。
        path = os.path.join(self.root, "u.md")
        with io.open(path, "wb") as fh:
            fh.write(("see " + ADDR1 + " here\n").encode("utf-16"))
        code, out, _ = self.scan()
        self.assertEqual(code, 0)
        self.assertIn("binarytext=1", out)
        self.assertIn("nonutf8=0", out)

    # ---------- 多根明细行加根序号列（裁决 §10 表第 5 条） ----------
    def test_35_multi_root_index_column(self):
        # 多根：每条明细行（含 LOC 行）行首加根序号列（1 起数）；
        # 单根输出格式不变（test_01 等既有单根断言继续有效）。
        root2 = tempfile.mkdtemp(prefix="docgate-test2-")
        try:
            self.mk("a.md", ADDR1 + "\n")
            with io.open(os.path.join(root2, "b.md"), "wb") as fh:
                fh.write(ADDR2.encode("ascii") + b"\n")
            code, out, _ = self.scan(["--root", root2, "--locations"])
            self.assertEqual(code, 1)
            self.assertIn("1\ta.md\tipv4\t1", out)
            self.assertIn("2\tb.md\tipv4\t1", out)
            self.assertIn("1\tLOC\ta.md\tipv4\t", out)
            self.assertIn("2\tLOC\tb.md\tipv4\t", out)
        finally:
            shutil.rmtree(root2, ignore_errors=True)


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    unittest.main(verbosity=2)
