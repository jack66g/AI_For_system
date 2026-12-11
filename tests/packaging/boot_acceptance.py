#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""w17o_boot.py — 17.11.1 出厂装机 E2E + 真实首启章 + 多用户台架章
（w17n_boot.py 机制克隆；w17n 是 17.11 的验收记录，不再就地改）。

与 w17n 的区别：**凭据文件不再预种**。
w17n 用 nbd 预写一份 0640 root:aik-gate 的 console-gate（admin+root 两行）
再开机——首启缺口（root 向导建出的文件是 0600 root:root，普通用户从此
登录不了）在台架上永远验不到。本脚本：

  轮1  ISO 装机（P2 优先有计划的无人值守项，兼容串口向导与旧 Y/n）
  种   nbd 只放载荷（bat.sh / fb.sh / mu2a.sh / mu2b.sh / b7*）与 WD 注入；
       **断言凭据文件与 .last 都不存在**（装机后的原样）
  轮FB 真实首启：串口自动登录 root → 首启向导（「首次使用：设置 admin
       密码」）→ VGA sendkey 打密码×2 → ttyS1 测试 getty 的 root shell
       → fb.sh：凭据文件 640 root:aik-gate、只有 admin 一行、哈希 $6$
       （F1-F6）
  桥1  nbd：向导建的文件**原样追加** root 条目（root 电池轮要以 root 登录；
       真实用户没有这一步）+ .last{,.vga,.serial}=root；并记下首启后
       .last 的原值
  轮2  root 电池（B1-B8 + M1-M3，同 w17n）
  桥2  nbd：删 .last 与两个席位文件（=真实用户第二次开机：缺省目标 admin）
  轮3  开机：控制台出厂归位（aikctl user add admin --wheel --from-gate）
       → 降权 → admin 读凭据登录；ttyS1 等 admin 号与 .occ 后 setpriv
       降权跑 mu2a.sh（A1-A9）
  轮4  root 收账（倒串口）
  桥3  nbd：把凭据文件改回**存量机形态**（0600 root:root，17.10/17.11 就
       是这样）；删掉上一章的结果文件（陈旧文件不得冒充通过）；
       .last{,.vga,.serial}=admin
  轮5  存量机场景：aik-console v12 每轮幂等归一 → admin 照常登录 → mu2a.sh
  轮6  root 收账（倒串口 + v12 归一日志）

驱动面=ttyS1（第二根 -serial 上的测试专用 autologin root getty；台架盘
注入 serial-getty@ttyS1，产品镜像不碰），VGA sendkey 只打 gate/向导密码；
出面=串口 ttyS0（载荷自重定向）。载荷末尾自己 sync + poweroff -f。
证据 ~/k10-evidence/w17o-*。版本号单点=同目录 VERSION。"""
import json
import os
import re
import socket
import subprocess
import sys
import threading
import time

L1 = os.path.expanduser("~")         # 打版机上的家目录（脚本以打版机用户跑，
WRK = L1 + "/k2/k3"                  # sudo 只用于其中的 qemu-nbd 等步骤）
sys.path.insert(0, WRK)
from k3_run import Serial, wait_after  # noqa: E402

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
VERSION = open(os.environ.get("AIK_VERSION_FILE") or os.path.join(REPO, "build/VERSION"),
               encoding="utf-8").read().strip()
ISO = os.environ.get("AIK_ISO_INPUT") or L1 + "/AIKernel-%s-x86_64.iso" % VERSION
EVD = os.environ.get("AIK_BOOT_EVIDENCE") or L1 + "/k10-evidence"
STATE = os.environ.get("AIK_BOOT_STATE")
SOCKET_DIR = STATE or WRK
PAYLOAD_DIR = STATE or "/tmp"
DISK = (STATE or "/tmp") + "/w17o-target.qcow2"
MON = SOCKET_DIR + "/w17o-mon.sock"
SER1 = SOCKET_DIR + "/w17o-ttyS1.sock"   # 第二串口：台架盘 ttyS1 测试 getty
NBD = "/dev/nbd1"
MNT = STATE + "/mnt" if STATE else "/mnt/w17o"
PW = "aik12345"                       # 台架自设测试钥（非真机 gate 密码）
ANSI = re.compile(rb"\x1b\[[0-9;?]*[A-Za-z]")
WIZ_RE = "首次使用|Set admin password \(6\+ chars\)".encode("utf-8")

sys.stdout.reconfigure(line_buffering=True)
PHASE_T0 = [0.0]


def phase(tag):
    print("== phase %-16s t=%.1fs ==" % (tag, time.time() - PHASE_T0[0]))


def start_reader(ser):
    """串口套接字持续排空（后台线程）。

    客户机上的登录门空闲时也在持续整屏重绘（约 50 次/秒、每次约 1.3KB；
    142 真机实测串口侧 occ 空闲 CPU 3–12%——已立项）。台架若在等待/打字期间
    不读套接字，两三秒就写满，客户机的串口输出随即堵住：occ 的输出看门狗
    （15 秒写不出去=终端楔死）会让串口那一侧的 occ 退出重启，载荷刚写出的
    结果也会在 poweroff 时丢掉。w17n 是靠「载荷跑几分钟、期间一直在读」蒙对
    的；这里改成一直读。首跑验尸：串口侧 occ 两次 rc=72，fb.sh 已执行
    （journal 有 stop serial-getty）但串口标记全丢。"""
    ser._stop_reader = False
    ser.eof = False

    def loop():
        while not ser._stop_reader:
            try:
                d = ser.s.recv(65536)
            except BlockingIOError:
                time.sleep(0.02)
                continue
            except OSError:
                ser.eof = True
                return
            if not d:
                ser.eof = True
                return
            ser.buf += d
            ser.log.write(d)
            ser.log.flush()

    threading.Thread(target=loop, daemon=True).start()
    ser.pump = lambda: True      # 读交给线程；wait/wait_after 只查缓冲


def stop_reader(ser):
    ser._stop_reader = True
    time.sleep(0.15)


def stop_qemu(process):
    try:
        process.wait(timeout=10)
    except subprocess.TimeoutExpired:
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()


B7GEN = (
    "import json,time\n"
    "f=open('/root/b7.fifo','w')\n"
    "seq=0\n"
    "def add(psi):\n"
    "    global seq\n"
    "    seq+=1\n"
    "    f.write(json.dumps({'seq':seq,"
    "'ts':time.clock_gettime_ns(time.CLOCK_MONOTONIC),"
    "'lat_ewma_ns':1000000,'iowait_pct':5,'psi_mem_some':psi,"
    "'cache_misses':0,'valid_bits':15},separators=(',',':'))+'\\n')\n"
    "    f.flush(); time.sleep(1)\n"
    "for _ in range(3): add(100)\n"
    "add(5000)\n"
    "for _ in range(26): add(100)\n"
    "print('B7GEN_DONE')\n")
B7CONF = (
    "FEAT_SOURCE=mock\nFEAT_MOCK_FILE=/root/b7.fifo\nPOLL_HZ=1\n"
    "MODEL_TABLE=builtin\nSHADOW=1\nPARQUET_DIR=/root/b7-pq\n"
    "SHADOW_FLUSH_SEC=2\nSHADOW_FLUSH_ROWS=256\nCOMPARE_ENABLED=0\n"
    "STATS_INTERVAL_SEC=2\nLOG_DEBUG=0\n"
    "STATS_FILE=/run/b7.stats\nPID_FILE=/run/b7.pid\nLOCK_FILE=/run/b7.lock\n"
    "CANARY_ENABLED=1\nCANARY_ROLLBACK_MS=15000\n"
    "CANARY_CONFIRM_SEC=2\nCANARY_MIN_INTERVAL_SEC=1\n")

# 台架盘 ttyS1 测试 getty（D-2 驱动面）：与出厂 ttyS0 的 drop-in 同形。
# 只注入 AIK_BOOT_STATE 台架盘；产品树/ISO 不含这一路，ttyS1 不在
# kernel cmdline 的 console= 里，systemd-getty-generator 也不会自动生成。
TTYS1_AUTOLOGIN = (
    "[Service]\n"
    "ExecStart=\n"
    "ExecStart=-/sbin/agetty --autologin root --noclear --keep-baud "
    "115200,57600,38400,9600 %I $TERM\n")

# root 电池（同 w17n；末尾 sync + poweroff -f）
BAT = ('echo ==B1==; grep -m1 ' + VERSION + ' /etc/motd\necho ==B2==; aik-compat probe /bin/sh 2>&1 | tail -1\necho ==B3==; aikctl compat hw 2>&1 | head -1\necho ==B4==; aik-gcm selftest 2>&1 | tail -1\necho ==B5==; (/usr/local/sbin/aipd --conf /etc/aikernel/aipd.conf >/tmp/aipd-e2e.log 2>&1 &)\nsleep 12; grep -o \'feat_ok=[0-9]*\' /run/aipd.stats | head -1\ngrep -o \'shadow_rows=[0-9]*\' /run/aipd.stats | head -1\nkill -TERM $(cat /run/aipd.pid); sleep 2\ntail -1 /tmp/aipd-e2e.log\necho ==B7==; mkdir -p /root/b7-pq; rm -f /root/b7.fifo\nmkfifo /root/b7.fifo\n(python3 /root/b7gen.py >/root/b7gen.log 2>&1 &)\n(/usr/local/sbin/aipd --conf /root/b7.conf >/root/b7.log 2>&1 &)\nsleep 40; echo AGENTSL=$(grep -c \'name=aipd\' /proc/ai/agents); echo AGRAW=$(head -2 /proc/ai/agents); kill -TERM $(cat /run/b7.pid); sleep 3\ngrep -E \'canary_reg_ok|canary_dispatched|canary_confirmed|canary_rolled_back|canary_errors\' /run/b7.stats\necho AG6N=$(grep -c \'agent=6\' /proc/ai/decisions)\necho AGXN=$(grep -c \'executed=1\' /proc/ai/decisions)\necho SWAP=$(grep \'mm.swappiness\' /proc/ai/control | grep -o \'current=[0-9]*\' | cut -d= -f2)\ntail -2 /root/b7.log\necho ==B8==; s=startup\nfor i in $(seq 1 60); do s=$(systemctl is-system-running)\n[ "$s" = running ] && break; sleep 5; done\necho ISR=$s\necho FAILED=$(systemctl --failed --no-legend | wc -l)\nsystemctl is-active aikernel-streams.service aikernel-api.service aik-cron.service aik-log-trim.timer\necho SOFTDOG=$(lsmod | grep -c softdog)\necho UK=$(journalctl -u aikernel-streams.service --no-pager | grep -ci \'unknown key\')\necho ==M1==; ls -ld /var/ai/work /etc/aikernel/models.d /var/log/aik-console 2>&1 | awk \'{print $1,$3,$4,$NF}\'\necho ==M2==; grep -c \'^SENSE_REDACT=soft$\' /etc/aikernel/aistreamd.conf\ngrep -c \'^sense_redact = "soft"$\' /root/.aikernel/model.toml\njournalctl -u aikernel-streams.service --no-pager | grep -c \'sense_redact=soft\'\njournalctl -u aikernel-api.service --no-pager | grep -m1 -o \'sense_redact=[a-z]*\'\necho ==M3==; printf \'aik12345\\n\' | aikctl user add alice --password-stdin >/tmp/uadd.log 2>&1; echo UADD=$?\ngetent passwd alice | cut -d: -f1,3\naikctl user list 2>&1 | head -3\ncut -d: -f1 /etc/aikernel/console-gate\necho W17IDONE$((1+1))\nsync\npoweroff -f\n')

# 真实首启检查（ttyS1 root shell 里跑，不依赖 VGA 会话身份）：向导刚建出的
# 凭据文件长什么样
FB = ("#!/bin/sh\n"
      "# 首启检查：凭据文件由向导建出（本脚本不碰它）\n"
      "systemctl stop serial-getty@ttyS0 2>/dev/null\n"
      "exec > /dev/ttyS0 2>&1\n"
      "echo ==F1==; stat -c '%a %u %g' /etc/aikernel/console-gate\n"
      "echo ==F2==; awk -F: '{print $1}' /etc/aikernel/console-gate\n"
      "echo ==F3==; awk -F: '{print substr($2,1,3)}' /etc/aikernel/console-gate\n"
      "echo ==F4==; getent group aik-gate\n"
      "echo ==F5==; ls /var/lib/aikernel/ 2>&1; "
      "cat /var/lib/aikernel/console-gate.last 2>&1\n"
      "echo ==F6==; getent passwd admin >/tmp/w17o-adm.tmp 2>/dev/null; "
      "echo ADMINLOOKUP=$?; cut -d: -f1,3 /tmp/w17o-adm.tmp\n"
      "echo ==F7==; ls /var/log/aik-console/ 2>&1; "
      "grep -h gate-perm /var/log/aik-console/*.log 2>/dev/null | tail -2\n"
      "echo W17OFB$((1+1))\n"
      "sync\n"
      "poweroff -f\n")

# admin 章载荷（无 sudo——出厂无 sudo 二进制，root 收账轮 cat）
MU2A = (
    "#!/bin/sh\n"
    "exec > /home/admin/mu2a.out 2>&1\n"
    "echo ==A1==; id -u; id -un\n"
    "echo ==A2==; ls -ld /var/ai/work/admin\n"
    "echo ==A3==; ls /home/admin/.occ/ 2>&1 | head -2\n"
    "echo ==A4==; ls /var/ai/work/ 2>&1\n"
    "echo ==A5==; getent passwd admin alice | cut -d: -f1,3\n"
    "echo ==A6==; aikctl policy get 2>&1 | head -4\n"
    "echo ==A7==; id -Gn admin\n"
    "echo ==A8==; stat -c %a:%u:%g /etc/aikernel/console-gate\n"
    "echo ==A9==; cat /var/lib/aikernel/console-gate.last 2>&1\n"
    "echo W17NADONE$((1+1))\n"
    "sync\n")
MU2B = (
    "#!/bin/sh\n"
    "# root 收账轮：admin 章结果倒串口 + v12 归一日志 + 凭据文件现状\n"
    "systemctl stop serial-getty@ttyS0 2>/dev/null\n"
    "cat /home/admin/mu2a.out > /dev/ttyS0 2>&1\n"
    "echo ==L1== > /dev/ttyS0\n"
    "# v13：gate_perm_fix 经 log_gate 固定写 /root/aik-console.log\n"
    "# （aik-console:176,462）；/var/log/aik-console/*.log 只有\n"
    "# session-start 行。两处都扫，断言文本不变。\n"
    "grep -h gate-perm /root/aik-console.log "
    "/var/log/aik-console/*.log 2>/dev/null "
    "| tail -3 > /dev/ttyS0\n"
    "echo ==L2== > /dev/ttyS0\n"
    "stat -c '%a %u %g' /etc/aikernel/console-gate > /dev/ttyS0\n"
    "echo ROUND4DONE$((1+1)) > /dev/ttyS0\n"
    "sync\n"
    "poweroff -f\n")

# 台架桥（宿主侧跑，sudo；只动台架盘）
ROOT_ENTRY_SH = (
    "#!/bin/sh\n"
    "# bridge 1: append a root entry to the wizard-created gate file in place\n"
    "# (>> keeps owner/mode) so the root battery round can log in as root.\n"
    "# Real users do not have this step.\n"
    "set -e\n"
    "mnt=$1\n"
    "g=$mnt/etc/aikernel/console-gate\n"
    "echo \"after-first-boot: gate $(stat -c '%a %u %g' $g) last="
    "$(cat $mnt/var/lib/aikernel/console-gate.last 2>/dev/null || echo absent)\"\n"
    "if grep -q '^root:' $g; then echo 'root entry already present'; exit 1; fi\n"
    "h=$(awk -F: '$1==\"admin\"{print $2; exit}' $g)\n"
    "[ -n \"$h\" ] || { echo 'no admin hash in gate'; exit 1; }\n"
    "printf 'root:%s:0\\n' \"$h\" >> $g\n"
    "# v13 per-seat .last：gate 用户名预填读 .last.$seat（vga/serial）。只写\n"
    "# 全局 .last 不会覆盖首启写下的 .last.vga=admin，轮 2 会以 admin 登录。\n"
    "for f in console-gate.last console-gate.last.vga "
    "console-gate.last.serial; do\n"
    "  printf 'root\\n' > $mnt/var/lib/aikernel/$f\n"
    "  chmod 600 $mnt/var/lib/aikernel/$f\n"
    "done\n"
    "# B6：本轮的 session-start 只从本轮日志算（清掉首启轮的旧行；\n"
    "# /root 只属于台架盘，产品侧不受影响）\n"
    "rm -f $mnt/root/aik-console.log\n"
    "echo \"bridge1: gate $(stat -c '%a %u %g' $g) names: "
    "$(cut -d: -f1 $g | tr '\\n' ' ') .last{,.vga,.serial}=root "
    "root-log cleared\"\n")
NO_LAST_SH = (
    "#!/bin/sh\n"
    "# bridge 2: remove .last -- a real user's second boot has no such file,\n"
    "# so the console default target is admin.\n"
    "# v13：vga/serial 两个席位文件也必须删，否则 gate 仍按旧席位预填。\n"
    "set -e\n"
    "mnt=$1\n"
    "for f in console-gate.last console-gate.last.vga "
    "console-gate.last.serial; do\n"
    "  rm -f $mnt/var/lib/aikernel/$f\n"
    "  test ! -e $mnt/var/lib/aikernel/$f\n"
    "done\n"
    "# v13：首启向导过 gate 后 aik-console 会对 admin 目标执行 place_admin\n"
    "# （aikctl user add admin --wheel --from-gate），所以 17.13.2 首启后\n"
    "# admin OS 号已经存在。旧断言「admin 号必须缺席」是 17.11.1 口径，\n"
    "# 会在这里 exit 1、admin 章根本进不去；改为如实记录现状。\n"
    "if chroot $mnt getent passwd admin > /dev/null 2>&1; then\n"
    "  echo 'bridge2: admin OS account present (v13 place_admin on first boot)'\n"
    "else\n"
    "  echo 'bridge2: admin OS account absent (pre-v13 first boot); console must place it on next boot'\n"
    "fi\n"
    "echo 'bridge2: .last{,.vga,.serial} removed; console default target is admin'\n")
LEGACY_SH = (
    "#!/bin/sh\n"
    "# bridge 3: simulate a legacy machine (17.10/17.11): gate is 0600\n"
    "# root:root. Remove the previous chapter's result file so a stale file\n"
    "# cannot pass for a fresh one.\n"
    "set -e\n"
    "mnt=$1\n"
    "g=$mnt/etc/aikernel/console-gate\n"
    "chown 0:0 $g\n"
    "chmod 600 $g\n"
    "rm -f $mnt/home/admin/mu2a.out\n"
    "test ! -e $mnt/home/admin/mu2a.out\n"
    "for f in console-gate.last console-gate.last.vga "
    "console-gate.last.serial; do\n"
    "  printf 'admin\\n' > $mnt/var/lib/aikernel/$f\n"
    "  chmod 600 $mnt/var/lib/aikernel/$f\n"
    "done\n"
    "echo \"bridge3: gate $(stat -c '%a %u %g' $g) (legacy form); "
    "mu2a.out cleared; .last{,.vga,.serial}=admin\"\n")


def run(s):
    r = subprocess.run(s, shell=True, capture_output=True, text=True)
    assert r.returncode == 0, "%s\n%s%s" % (s, r.stdout[-300:], r.stderr[-300:])
    if r.stdout.strip():
        print("   | " + r.stdout.strip().replace("\n", "\n   | "))
    return r.stdout


def with_disk(fn, need_lib=False):
    """挂台架盘根分区执行 fn()（每步 sudo；任一步非 0 即断言失败；必卸载）。
    need_lib：首启之后才用的桥要往 /var/lib/aikernel 写 .last——全新装机上
    这个目录可能还没有（旧台架种载荷时也是先建的）；首启之前不建，保持
    装机后的原样。"""
    run("sudo -n qemu-nbd -c %s %s" % (NBD, DISK))
    try:
        run("sleep 2 && sudo -n partx -u %s 2>/dev/null || true" % NBD)
        run("sudo -n mkdir -p %s" % MNT)
        run("sudo -n mount %sp2 %s" % (NBD, MNT))
        try:
            if need_lib:
                run("sudo -n mkdir -p %s/var/lib/aikernel" % MNT)
            fn()
        finally:
            run("sudo -n umount %s" % MNT)
    finally:
        run("sudo -n qemu-nbd -d %s" % NBD)



def bridge(name, body):
    p = os.path.join(PAYLOAD_DIR, "w17o-%s.sh" % name)
    with open(p, "w", newline="\n") as fh:
        fh.write(body)
    with_disk(lambda: run("sudo sh %s %s" % (p, MNT)), need_lib=True)


def disk_cat(relpath):
    """读台架盘上的文件（不存在=空串），给直接契约断言用。"""
    out = []

    def body():
        out.append(run("sudo -n cat %s/%s 2>/dev/null || true"
                       % (MNT, relpath)))

    with_disk(body)
    return out[0]


def console_vga_sessions():
    """台架盘上的 VGA session-start 行：[(user, uid, log)]。

    aik-console v13 契约（user/console/session/aik-console:537-538）：
    `<epoch> session-start /dev/tty1 user=<u> uid=<n> seat=vga`；root
    目标写 /root/aik-console.log，非 root 写 /var/log/aik-console/<u>.log。
    """
    rows = []
    for rel in ("root/aik-console.log", "var/log/aik-console/admin.log"):
        text = disk_cat(rel)
        for m in re.finditer(r"session-start /dev/tty1 user=(\S+) "
                             r"uid=(\d+) seat=vga", text):
            rows.append((m.group(1), m.group(2), rel))
    return rows


def firstboot_admin_timing():
    """F6：admin OS 号不存在，或存在但建于 gate 之后（因果时序）。

    旧断言「某一时刻 admin 不存在」与 aik-console 的 place_admin 竞态：
    向导写 gate 之后才建号，FB 载荷跑在窗口里时结果看机器快慢。改判
    /etc/passwd mtime 晚于 gate mtime——号是 gate 之后建的即合规。
    """
    obs = []

    def body():
        passwd = run("sudo -n cat %s/etc/passwd" % MNT)
        pm = int(run("sudo -n stat -c %%Y %s/etc/passwd" % MNT).strip())
        gm = int(run("sudo -n stat -c %%Y %s/etc/aikernel/console-gate"
                     % MNT).strip())
        obs.append((passwd, pm, gm))

    with_disk(body)
    passwd, pm, gm = obs[0]
    has_admin = re.search(r"^admin:", passwd, re.M) is not None
    ok = (not has_admin) or pm > gm
    if has_admin and pm == gm:
        # stat -c %Y 只到秒；同秒内用 %.9Y（纳秒）判先后，避免把合法的
        # 「gate 后建号」误判成失败（GNU coreutils stat 支持精度后缀）。
        ns = []

        def body_ns():
            for rel in ("etc/passwd", "etc/aikernel/console-gate"):
                ns.append(float(run("sudo -n stat -c %%.9Y %s/%s"
                                    % (MNT, rel)).strip()))

        with_disk(body_ns)
        ok = ns[0] > ns[1]
        print("F6 same-second: passwd=%.9f gate=%.9f" % (ns[0], ns[1]))
    print("F6 causal: admin=%s passwd_mtime=%d gate_mtime=%d -> %s"
          % ("present" if has_admin else "absent", pm, gm,
             "PASS" if ok else "FAIL"))
    return ok


def root_console_session():
    """B6：本轮 root 电池的 VGA 会话必须真在 /root/aik-console.log 留痕。"""
    rows = console_vga_sessions()
    print("B6 console sessions on disk: %r" % (rows,))
    return any(u == "root" and uid == "0" for u, uid, _ in rows)


def seed_payloads():
    """只放载荷；**不放**凭据文件（与 w17n 的根本区别）。"""
    ext = {"b7gen": "py", "b7conf": "conf", "ttyS1-autologin": "conf"}
    files = {"bat": "systemctl stop serial-getty@ttyS0 2>/dev/null\n"
                    "exec > /dev/ttyS0 2>&1\n" + BAT,
             "fb": FB, "mu2a": MU2A, "mu2b": MU2B,
             "b7gen": B7GEN, "b7conf": B7CONF,
             "ttyS1-autologin": TTYS1_AUTOLOGIN}
    for name, body in files.items():
        with open(os.path.join(PAYLOAD_DIR, "w17o-%s.%s" % (name, ext.get(name, "sh"))), "w",
                  newline="\n") as fh:
            fh.write(body)

    def body():
        # 真实首启：凭据文件与 .last 必须不存在（装机后的原样）
        run("sudo test ! -e %s/etc/aikernel/console-gate" % MNT)
        run("sudo test ! -e %s/var/lib/aikernel/console-gate.last" % MNT)
        run("sudo cp %s/w17o-bat.sh %s/root/bat.sh" % (PAYLOAD_DIR, MNT))
        run("sudo cp %s/w17o-fb.sh %s/root/fb.sh" % (PAYLOAD_DIR, MNT))
        run("sudo cp %s/w17o-mu2a.sh %s/var/tmp/mu2a.sh" % (PAYLOAD_DIR, MNT))
        run("sudo chmod 755 %s/var/tmp/mu2a.sh" % MNT)
        run("sudo cp %s/w17o-mu2b.sh %s/root/mu2b.sh" % (PAYLOAD_DIR, MNT))
        run("sudo cp %s/w17o-b7gen.py %s/root/b7gen.py" % (PAYLOAD_DIR, MNT))
        run("sudo cp %s/w17o-b7conf.conf %s/root/b7.conf" % (PAYLOAD_DIR, MNT))
        # ttyS1 测试 getty（D-2）：drop-in + getty.target.wants 链接。
        # 只在台架盘；产品镜像/ISO 不带这一路。
        run("sudo mkdir -p %s/etc/systemd/system/"
            "serial-getty@ttyS1.service.d" % MNT)
        run("sudo install -m 0644 %s/w17o-ttyS1-autologin.conf "
            "%s/etc/systemd/system/serial-getty@ttyS1.service.d/autologin.conf"
            % (PAYLOAD_DIR, MNT))
        run("sudo mkdir -p %s/etc/systemd/system/getty.target.wants" % MNT)
        run("sudo ln -sfn /lib/systemd/system/serial-getty@.service "
            "%s/etc/systemd/system/getty.target.wants/"
            "serial-getty@ttyS1.service" % MNT)
        run("sudo sed -i 's|exec /usr/local/bin/aik-console|export "
            "OCC_TUI_WD_MS=0; exec /usr/local/bin/aik-console|' "
            "%s/root/.profile" % MNT)
        run("sudo grep -c OCC_TUI_WD_MS %s/root/.profile" % MNT)
    with_disk(body)
    print("payloads seeded (NO gate, NO .last; ttyS1 root getty injected)")


def flip_last(user):
    def body():
        # v13 预填读 .last.$seat；全局 .last 只是旧 console 兼容面。
        for f in ("console-gate.last", "console-gate.last.vga",
                  "console-gate.last.serial"):
            run("echo %s | sudo tee %s/var/lib/aikernel/%s >/dev/null"
                % (user, MNT, f))
            run("sudo chmod 600 %s/var/lib/aikernel/%s" % (MNT, f))
        # 不删 /root/aik-console.log：轮 6 的 L1 要读轮 5 归一写的
        # gate-perm 行（v13 log_gate 固定写这里）。B6 的旧行由桥 1 在
        # root 电池轮之前清理，cat 轮不重算 B6。
    with_disk(body, need_lib=True)
    print("console-gate.last{,.vga,.serial} -> %s" % user)


def resume_install_guest(monitor):
    # Connect serial before the first firmware instruction so the GRUB menu is complete.
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as control:
        control.settimeout(10)
        control.connect(monitor)
        with control.makefile("rb") as replies:
            assert "QMP" in json.loads(replies.readline()), "missing QMP greeting"
            for action in ("qmp_capabilities", "cont"):
                control.sendall(json.dumps({"execute": action}).encode() + b"\n")
                while True:
                    reply = json.loads(replies.readline())
                    assert "error" not in reply, reply
                    if "return" in reply:
                        break


def iso_install_plan_present():
    result = subprocess.run(
        ["xorriso", "-indev", ISO, "-find", "/aikinstall.plan", "-exec", "echo", "--"],
        capture_output=True,
    )
    return result.returncode == 0 and b"/aikinstall.plan" in result.stdout


def install_round():
    sock = SOCKET_DIR + "/w17o-install.sock"
    monitor = SOCKET_DIR + "/w17o-install-qmp.sock"
    if any(os.path.lexists(path) for path in (DISK, sock, monitor)):
        raise FileExistsError("use a new AIK_BOOT_STATE for a fresh install")
    run("qemu-img create -f qcow2 %s 20G" % DISK)
    cmd = ["qemu-system-x86_64", "-name", "w17oinst", "-accel", "tcg", "-m", "2048",
           "-smp", "2", "-display", "none", "-nic", "none", "-no-reboot", "-S",
           "-serial", f"unix:{sock},server,nowait", "-qmp", f"unix:{monitor},server,nowait",
           "-drive", f"file={DISK},if=virtio,format=qcow2", "-cdrom", ISO, "-boot", "d"]
    q = subprocess.Popen(cmd, stdout=subprocess.DEVNULL,
                         stderr=subprocess.DEVNULL, start_new_session=True)
    ser = None
    try:
        ser = Serial(sock, os.path.join(EVD, "w17o-install-serial.log"))
        resume_install_guest(monitor)
        rescue_menu = b"Rescue existing AIKernel system"
        assert wait_after(ser, 0, rb"Rescue existing AIKernel system|\(serial console\)", 60), \
            "serial GRUB menu not reached"
        four_entries = rescue_menu in ser.buf
        unattended = four_entries and iso_install_plan_present()
        # The P2 verbose installer is serial, so media without a plan can still be tested.
        for _ in range(2 if four_entries and not unattended else 1):
            ser.send(b"\x1b[B")
            time.sleep(0.4)
        mark = len(ser.buf)
        ser.send(b"\r")
        if not unattended:
            assert wait_after(ser, mark, rb"\[Y/n\]|Press ENTER to continue", 900), \
                "installer prompt not reached"
            time.sleep(0.5)
            if b"Press ENTER to continue" in ser.buf[mark:]:
                mark = len(ser.buf)
                ser.send(b"\r")
                steps = (
                    (b"Select disk", b""),
                    (b"Type yes to continue", b"yes"),
                    (rb"Hostname \[", b""),
                    (rb"Timezone \[", b""),
                    (rb"Keyboard \[", b""),
                    (rb"Locale \[", b""),
                    (rb"Network mode \[", b""),
                    (rb"SSH public key \(optional\)", b""),
                    (rb"Proceed\? \[y/N\]", b"y"),
                )
                for prompt, answer in steps:
                    assert wait_after(ser, mark, prompt, 30), "missing installer prompt %r" % prompt
                    mark = len(ser.buf)
                    ser.send(answer + b"\r")
            else:
                mark = len(ser.buf)
                ser.send(b"y\r")
        assert wait_after(ser, mark, rb"AIKernel installation complete!|Install failed:", 3000), \
            "installer did not complete"
        assert b"AIKernel installation complete!" in ser.buf[mark:], "installer reported failure"
        if not unattended:
            assert wait_after(ser, mark, rb"Press ENTER to reboot", 30), \
                "installer did not offer reboot"
            ser.send(b"\r")
        stopped = rb"Power down|sleep state S5|Restarting system|machine restart"
        manual_reboot = rb"Unattended installation finished\."
        complete = stopped + b"|" + manual_reboot if unattended else stopped
        assert wait_after(ser, mark, complete, 300), "installer did not reboot"
        if not unattended or not re.search(manual_reboot, ser.buf[mark:]):
            deadline = time.monotonic() + 30
            while q.poll() is None and time.monotonic() < deadline:
                ser.pump()
                time.sleep(0.1)
            assert q.poll() == 0, "installer did not shut down or reboot"
    finally:
        if q.poll() is None:
            q.terminate()
        stop_qemu(q)
        if ser is not None:
            ser.drain_close()


def boot_round(tag, drive_cmd, marker, wait_cmd, pre_sleep=25,
               wizard=False, attempts=8, done_marker=None, done_timeout=600):
    """起盘→（首启向导：密码×2 / 常规：gate 预填 .last 用户，密码即登录）
    →ttyS1 发一条载荷命令→marker 从 ttyS0 读（载荷自重定向）。

    ttyS0=内核 console/观测面；ttyS1=台架盘注入的 autologin root getty
    （D-2 驱动面，支持 ; && | $() 等元字符，不受 VGA sendkey 限制）。
    VGA sendkey 只打 gate/向导密码。载荷自己 poweroff -f，末尾只等客机
    收尾，不再补发 poweroff（QEMU 退出后写 socket 会丢）。
    done_marker：载荷收尾 marker；None=按 tag 查 wait_done（edition 首启
    显式传 FIRSTBOOT_DONE，避免套用 boot 章的 W17OFB2）。
    返回 (out, 向导文案出现, 驱动到达)."""
    sock = SOCKET_DIR + "/w17o-boot.sock"
    for p in (sock, SER1, MON):
        if os.path.exists(p):
            os.unlink(p)
    cmd = ("qemu-system-x86_64 -name w17obookt -accel tcg -m 2048 -smp 2 "
           "-display none -nic none -no-reboot "
           "-serial unix:%s,server,nowait "
           "-serial unix:%s,server,nowait "
           "-monitor unix:%s,server,nowait "
           "-drive file=%s,if=virtio" % (sock, SER1, MON, DISK))
    q = subprocess.Popen(cmd.split(), stdout=subprocess.DEVNULL,
                         stderr=subprocess.DEVNULL, start_new_session=True)
    PHASE_T0[0] = time.time()
    phase("qemu-start[%s]" % tag)
    time.sleep(2)
    ser = Serial(sock, os.path.join(EVD, "w17o-boot-%s-serial.log" % tag))
    start_reader(ser)
    ser1 = None
    out = ""
    wizzed = False
    frame = False
    main_tui = False
    b1_mark = 0
    drive_sent = False
    try:
        ser1 = Serial(SER1, os.path.join(EVD,
                                         "w17o-boot-%s-ttyS1.log" % tag))
        start_reader(ser1)              # ttyS1 也必须持续排空，防写满堵住
        assert wait_after(ser, 0, rb"automatic login|Kernel panic - not syncing", 600), "no serial autologin"
        assert b"Kernel panic - not syncing" not in ser.buf, "guest kernel panicked before login"
        phase("autologin-seen")
        mark = len(ser.buf)           # 自动登录之后画的才是 gate/向导
        frame = wait_after(ser, mark, rb"\+--", 240)
        print("gate frame [%s]:" % tag, frame)
        assert frame, "gate frame not rendered on serial"
        if wizard:
            wizzed = wait_after(ser, mark, WIZ_RE, 30)
            print("first-run wizard text [%s]:" % tag, wizzed)
            assert wizzed, "FB FAIL: first-run wizard text not on serial"
        time.sleep(20)                  # 向导/双 gate 落定
        # ttyS1 测试 getty 就绪（有界；没看到也继续，真失败会落在 marker）
        s1_ready = wait_after(ser1, 0, rb"login:", 60)
        print("ttyS1 autologin prompt [%s]: %s" % (tag, s1_ready))
        mon = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        mon.connect(MON)
        mon.setblocking(False)
        time.sleep(1)
        try:
            mon.recv(4096)
        except BlockingIOError:
            pass

        def key(k, gap=0.12):
            mon.sendall(("sendkey %s\n" % k).encode())
            time.sleep(gap)

        def type_line(text):
            # 只打 gate/向导密码：无 shift 组合字符（sendkey 面限制）
            M = {" ": "spc", "/": "slash", ".": "dot", "-": "minus",
                 "=": "equal"}
            for ch in text:
                key(M.get(ch, ch))
            key("ret")

        for attempt in range(attempts):
            # 起点取在敲密码之前：载荷可能在「开始等」之前就跑完并关机
            # （首跑二验：F1..F7 与 Power down 全在日志里，只是落在等待
            # 起点之后——起点取在了敲完命令之后）。
            mark0 = len(ser.buf)

            def found():
                return ser.buf.find(marker, mark0)

            type_line(PW)
            if wizard:              # 首启向导：设置密码 / 确认密码
                time.sleep(6)
                type_line(PW)
            time.sleep(pre_sleep)   # TUI 冷启（WD-off 后应快）
            if not drive_sent:
                # 载荷命令只发一次：密码重试只重打密码，命令本身在
                # ttyS1 的等待循环里等 gate/账号，不重复叠加。
                ser1.sendline(drive_cmd)
                drive_sent = True
                print("ttyS1 drive [%s]: %s" % (tag, drive_cmd))
            t0 = time.time()
            while found() < 0 and not ser.eof and \
                    time.time() - t0 < wait_cmd:
                time.sleep(0.2)
            idx = found()
            if idx >= 0:
                main_tui = True
                b1_mark = idx
                print("ttyS1 drive OK [%s attempt %d]"
                      " - marker on serial" % (tag, attempt + 1))
                break
            if ser.eof:
                tail = ANSI.sub(b"", ser.buf[mark0:]).replace(
                    b"\r", b"").decode("utf-8", "replace")
                raise AssertionError(
                    "VM exited before marker %r [%s attempt %d]; "
                    "serial tail after attempt start:\n%s"
                    % (marker, tag, attempt + 1, tail[-1500:]))
            print("gate password attempt %d [%s]: no marker, retry"
                  % (attempt + 1, tag))
        phase("main-tui[%s]" % tag)
        print("gate frame / main TUI [%s]:" % tag, frame, main_tui)
        fin = wait_done.get(tag) if done_marker is None else done_marker
        if fin:
            wait_after(ser, b1_mark, fin, done_timeout)
        phase("done[%s]" % tag)
        out = ANSI.sub(b"", ser.buf[b1_mark:]).replace(
            b"\r", b"").decode("utf-8", "replace")
        # 载荷自己 poweroff -f；这里只等客机收尾（有界）。
        t0 = time.time()
        while b"Power down" not in ser.buf and not ser.eof and \
                time.time() - t0 < 180:
            time.sleep(0.2)
    finally:
        stop_reader(ser)
        if ser1 is not None:
            stop_reader(ser1)
            ser1.drain_close()
        ser.drain_close()
        stop_qemu(q)
    return out, wizzed, main_tui


# 四条章驱动都是 ttyS1 root 登录 shell 上的一条命令（; && | $() 可用，
# 不受 VGA sendkey 限制）；FIRSTBOOT_DRIVE 只给 edition 首启。等待循环
# 一律有迭代上限（900×0.2s≈180s），不无限挂；载荷自己重定向 ttyS0 /
# 落结果文件，并自己 poweroff -f。
FB_DRIVE = ("i=0; while [ ! -s /etc/aikernel/console-gate ]; do "
            "i=$((i+1)); [ $i -gt 900 ] && break; sleep 0.2; done; "
            # 等 VGA 控制台真进会话再跑 fb.sh：否则 fb.sh 的 poweroff 会
            # 抢在 place_admin/session-start 之前，FB 到达 TUI 无据可查
            "i=0; while ! grep -q 'session-start /dev/tty1 ' "
            "/root/aik-console.log /var/log/aik-console/admin.log "
            "2>/dev/null; do i=$((i+1)); [ $i -gt 900 ] && break; "
            "sleep 0.2; done; "
            "sh /root/fb.sh")
ROOT_DRIVE = "sh /root/bat.sh"
# admin 章：ttyS1 是 root；等 admin OS 号 + occ 会话库后 setpriv 降权
# （出厂无 sudo 二进制），最后 MU2A_DONE 打 ttyS0 供 marker。
ADMIN_DRIVE = ("i=0; while ! { getent passwd admin >/dev/null 2>&1 && "
               "[ -e /home/admin/.occ/sessions.db ]; }; do "
               "i=$((i+1)); [ $i -gt 900 ] && break; sleep 0.2; done; "
               "setpriv --reuid=$(id -u admin) --regid=$(id -g admin) "
               "--init-groups env HOME=/home/admin USER=admin "
               "sh /var/tmp/mu2a.sh; echo MU2A_DONE > /dev/ttyS0; "
               "sync; poweroff -f")
CAT_DRIVE = "sh /root/mu2b.sh"
# edition 首启：等 gate 与 admin 会话（check_firstboot 直读日志），
# echo 收尾 marker 后干净关机——不跑 admin 载荷、不等 .occ。
FIRSTBOOT_DRIVE = ("i=0; while [ ! -s /etc/aikernel/console-gate ]; do "
                   "i=$((i+1)); [ $i -gt 900 ] && break; sleep 0.2; done; "
                   "i=0; while ! { getent passwd admin >/dev/null 2>&1 && "
                   "grep -q 'session-start /dev/tty1 user=admin' "
                   "/var/log/aik-console/admin.log 2>/dev/null; }; do "
                   "i=$((i+1)); [ $i -gt 900 ] && break; sleep 0.2; done; "
                   "echo FIRSTBOOT_DONE > /dev/ttyS0; sync; poweroff -f")
wait_done = {"firstboot": b"W17OFB2", "root": b"W17IDONE2",
             "cat3": b"ROUND4DONE2", "cat5": b"ROUND4DONE2"}


def blk(out, tag, nxt):
    if tag not in out or nxt not in out:
        return ""
    return out.rsplit(tag, 1)[1].rsplit(nxt, 1)[0]


def report(ok):
    for k, v in ok.items():
        print("%-32s %s" % (k, "PASS" if v else "FAIL"))
    return all(ok.values())


def admin_checks(out2, pfx=""):
    a1 = blk(out2, "==A1==", "==A2==")
    a2 = blk(out2, "==A2==", "==A3==")
    a3 = blk(out2, "==A3==", "==A4==")
    a4 = blk(out2, "==A4==", "==A5==")
    a5 = blk(out2, "==A5==", "==A6==")
    a6 = blk(out2, "==A6==", "==A7==")
    a7 = blk(out2, "==A7==", "==A8==")
    a8 = blk(out2, "==A8==", "==A9==")
    a9 = blk(out2, "==A9==", "W17NADONE2")
    uid = None
    for ln in a1.splitlines():
        if ln.strip().isdigit():
            uid = re.match(r"^(\d+)$", ln.strip())
            break
    print("%sA7 groups=%r  A8 gate=%r  A9 .last=%r"
          % (pfx, a7.strip(), a8.strip(), a9.strip()))
    return {
        pfx + "A1 身份真化 uid!=0": bool(uid and uid.group(1) != "0"),
        pfx + "A1 归位名=admin": "admin" in a1,
        pfx + "A2 v10 预建属 admin": bool(re.search(r"admin\s+admin"
                                                r".*work/admin", a2)),
        pfx + "A2 v10 权限 0700": "drwx------" in a2,
        pfx + "A3 家 .occ 在": ("No such" not in a3 and "无法访问" not in a3
                            and a3.strip() != ""),
        pfx + "A4 alice 诚实缺席": ("alice" not in a4 and "admin" in a4),
        pfx + "A5 双号在册": ("admin" in a5 and "alice" in a5),
        pfx + "A6 policy 面": ("confirmed" in a6 or "restricted" in a6
                           or "privileged" in a6),
        pfx + "A7 admin 在 aik-gate 组": "aik-gate" in a7,
        pfx + "A8 凭据 0640 root:aik-gate": "640:0:942" in a8,
        pfx + "A 串口 marker": "W17NADONE2" in out2,
    }


def main():
    if STATE:
        assert os.path.isabs(STATE), "AIK_BOOT_STATE must be an absolute path"
        os.makedirs(STATE, mode=0o700, exist_ok=True)
    os.makedirs(EVD, exist_ok=True)
    assert os.path.isfile(ISO), "ISO missing: %s" % ISO
    if "--boot-only" not in sys.argv:
        print("== install round ==")
        install_round()
        print("== seed payloads (no gate) ==")
        seed_payloads()
    if "--install-only" in sys.argv:
        print("INSTALL-ONLY-DONE")
        return 0
    if "--seed-only" in sys.argv:      # 只验种载荷这一步（不开机）
        print("SEED-ONLY-DONE")
        return 0

    resumed = ("--resume-after-firstboot" in sys.argv or
               "--resume-before-round3" in sys.argv)
    if resumed:
        # 首启章已真跑过、证据在串口日志里（客户机按载荷末尾的 poweroff
        # 干净关了机）：从这里接着跑后续章节，不重装。证据必须完整——载荷
        # 收尾标记不在就断言失败，不拿半截日志充数。
        rawp = os.path.join(EVD, "w17o-boot-firstboot-serial.log")
        with open(rawp, "rb") as fh:
            raw = fh.read()
        i = raw.rfind(b"==F1==")
        assert i >= 0, "no first-boot evidence in " + rawp
        assert b"W17OFB2" in raw[i:], "first-boot payload did not finish"
        out_fb = ANSI.sub(b"", raw[i:]).replace(b"\r", b"").decode(
            "utf-8", "replace")
        fb_wiz = re.search(WIZ_RE, ANSI.sub(b"", raw)) is not None
        fb_tui = True
        with open(os.path.join(EVD, "w17o-firstboot.txt"), "w") as fh:
            fh.write(out_fb)
        print("== FB chapter: resumed from serial evidence ==")
    else:
        print("== boot round FB: real first boot (wizard) ==")
        # wait_cmd 覆盖 FB_DRIVE 内部两段等待（gate/会话各 180s 上限）
        out_fb, fb_wiz, _ = boot_round(
            "firstboot", FB_DRIVE, b"==F1==", 400, pre_sleep=60, wizard=True,
            attempts=4)
        with open(os.path.join(EVD, "w17o-firstboot.txt"), "w") as fh:
            fh.write(out_fb)
    fb1 = blk(out_fb, "==F1==", "==F2==")
    fb2 = blk(out_fb, "==F2==", "==F3==")
    fb3 = blk(out_fb, "==F3==", "==F4==")
    fb4 = blk(out_fb, "==F4==", "==F5==")
    fb5 = blk(out_fb, "==F5==", "==F6==")
    fb6 = blk(out_fb, "==F6==", "==F7==")
    fb7 = blk(out_fb, "==F7==", "W17OFB2")
    print("---- first-boot raw ----")
    print(out_fb[-1500:])
    # FB 到达 TUI：直接契约——console 自写的 session-start（seat=vga），
    # 而不是「载荷 marker 出现过」这个代理。首启可能是 root 或 admin，
    # 如实打印实际 user/uid。
    fb_sessions = console_vga_sessions()
    print("first-boot VGA sessions on disk: %r" % (fb_sessions,))
    if fb_sessions:
        u, uid, rel = fb_sessions[0]
        print("first-boot console session: user=%s uid=%s log=%s"
              % (u, uid, rel))
        fb_tui = True
    elif not resumed:
        fb_tui = False
    # F6：因果时序——admin 号不存在，或存在但 /etc/passwd mtime 晚于
    # gate mtime（号是 gate 之后由 place_admin 建的）。磁盘判定必须在
    # 桥 1 追加 root 条目（会改 gate mtime）之前做。
    if "--resume-before-round3" in sys.argv:
        # 桥 1 已在本进程之前改写 gate；磁盘时序不可再判，沿用首启串口
        # 证据（当时 admin 不存在 = 因果成立）。
        f6_ok = ("admin:" not in fb6 and "ADMINLOOKUP=2" in fb6)
        print("F6 (resume, from serial witness): %s" % f6_ok)
    else:
        f6_ok = firstboot_admin_timing()
    ok_fb = {
        "FB 首启向导渲染": bool(fb_wiz),
        "F1 凭据 640 root:aik-gate": "640 0 942" in fb1,
        "F2 只有 admin 一行": fb2.split() == ["admin"],
        "F3 哈希前缀 $6$": "$6$" in fb3,
        "F4 aik-gate 组在": "aik-gate:x:942:" in fb4,
        "F6 时序：admin 未建或建于 gate 之后": bool(f6_ok),
        "F7 首启无归一日志（本就合规）": "gate-perm" not in fb7,
        "FB 到达 TUI（session-start seat=vga）": bool(fb_tui),
    }
    print("---- F5 (.last after first boot) ----")
    print(fb5.strip() or "(empty)")
    good_fb = report(ok_fb)
    if not good_fb:
        return 1

    if "--resume-before-round3" not in sys.argv:
        # 桥1：追加 root 条目（电池轮用）
        print("== bridge 1: append root entry (bench-only) ==")
        bridge("root-entry", ROOT_ENTRY_SH)

        # 轮2：root 电池
        print("== boot round 2: root battery ==")
        out, _, _ = boot_round("root", ROOT_DRIVE, b"==B1==", 90)
        with open(os.path.join(EVD, "w17o-battery.txt"), "w") as fh:
            fh.write(out)
    else:
        # 电池章已跑过、证据已落盘：从证据复核，不重跑
        with open(os.path.join(EVD, "w17o-battery.txt"), encoding="utf-8") as fh:
            out = fh.read()
        assert "W17IDONE2" in out, "battery evidence incomplete"
        print("== battery chapter: resumed from saved evidence ==")
    # B6：root 电池轮的 VGA 会话直接契约（桥 1 已清日志，防旧行命中）
    print("== B6: console session-start on disk ==")
    b6t = root_console_session()
    b5 = blk(out, "==B5==", "==B7==")
    b7 = out.rsplit("==B7==", 1)[1].rsplit("==B8==", 1)[0] \
        if "==B8==" in out else ""
    b8 = blk(out, "==B8==", "==M1==")
    m1 = blk(out, "==M1==", "==M2==")
    m2 = blk(out, "==M2==", "==M3==")
    m3 = blk(out, "==M3==", "W17IDONE2")
    b7kv = dict(re.findall(r"(canary_\w+)=(\d+)", b7))
    units_active = sum(1 for ln in b8.splitlines()
                       if ln.strip() == "active")
    m1_lines = [ln for ln in m1.splitlines() if "root root" in ln]
    m2_lines = [ln.strip() for ln in m2.splitlines() if ln.strip()]
    ok = {
        "B1 motd==VERSION": VERSION in blk(out, "==B1==", "==B2=="),
        "B2 probe runnable": "runnable=1" in blk(out, "==B2==", "==B3=="),
        "B3 hw honest": "iommu_groups" in blk(out, "==B3==", "==B4=="),
        "B4 gcm nist": "ok=3" in blk(out, "==B4==", "==B5=="),
        "B5 feat_ok>=1": bool(re.search(r"feat_ok=[1-9]", b5)),
        "B5 shadow rows": bool(re.search(r"shadow_rows=[1-9]", b5)),
        "B6 gate+TUI": bool(b6t),
        "B7 reg_ok=1": b7kv.get("canary_reg_ok") == "1",
        "B7 dispatch=1": b7kv.get("canary_dispatched") == "1",
        "B7 confirm=1": b7kv.get("canary_confirmed") == "1",
        "B7 rollback=0": b7kv.get("canary_rolled_back") == "0",
        "B7 errors=0": b7kv.get("canary_errors") == "0",
        "B7 agent6 记账": bool(re.search(r"AGENTSL=[1-9]", b7)),
        "B7 agent6 决策": bool(re.search(r"AG6N=[1-9]", b7)
                         and re.search(r"AGXN=[1-9]", b7)),
        "B7 swap=100": "SWAP=100" in b7,
        "B8 ISR=running": "ISR=running" in b8,
        "B8 failed=0": "FAILED=0" in b8,
        "B8 units 4xactive": units_active >= 4,
        "B8 softdog>=1": bool(re.search(r"SOFTDOG=[1-9]", b8)),
        "B8 unknown-key=0": "UK=0" in b8,
        "M1 三目录 root:root": len(m1_lines) >= 3,
        "M2 conf soft": len(m2_lines) >= 1 and m2_lines[0] == "1",
        "M2 model.toml soft": len(m2_lines) >= 2 and m2_lines[1] == "1",
        "M2 streams journal soft": len(m2_lines) >= 3
        and m2_lines[2] != "0",
        "M2 api journal soft": "sense_redact=soft" in m2,
        "M3 alice 供给 rc0": "UADD=0" in m3,
        "M3 passwd 行": "alice:" in m3,
        "M3 gate 名册": ("admin" in m3 and "root" in m3
                    and "alice" in m3),
    }
    good_bat = report(ok)
    print("---- battery tail ----")
    print(out[-900:])
    if not good_bat:
        return 1

    # ---------------- 桥2：删 .last（真实第二次开机）----------------
    print("== bridge 2: remove .last (real second boot) ==")
    bridge("no-last", NO_LAST_SH)

    # ---------------- 轮3：admin 归位 + 登录 ----------------
    print("== boot round 3: admin chapter（ttyS1 等 admin 号+.occ 后降权）==")
    boot_round("admin", ADMIN_DRIVE, b"MU2A_DONE", 600, pre_sleep=25)
    flip_last("root")
    print("== boot round 4: root cat ==")
    out2, _, _ = boot_round("cat3", CAT_DRIVE, b"==A1==", 90)
    with open(os.path.join(EVD, "w17o-admin.txt"), "w") as fh:
        fh.write(out2)
    ok2 = admin_checks(out2)
    good2 = report(ok2)
    print("---- admin tail ----")
    print(out2[-700:])

    # ---------------- 桥3：存量机形态 ----------------
    print("== bridge 3: legacy gate form (0600 root:root) ==")
    bridge("legacy", LEGACY_SH)

    # ---------------- 轮5/6：存量机场景 ----------------
    print("== boot round 5: legacy-machine admin chapter ==")
    boot_round("legacy", ADMIN_DRIVE, b"MU2A_DONE", 600, pre_sleep=25)
    flip_last("root")
    print("== boot round 6: root cat (legacy) ==")
    out5, _, _ = boot_round("cat5", CAT_DRIVE, b"==A1==", 90)
    with open(os.path.join(EVD, "w17o-legacy.txt"), "w") as fh:
        fh.write(out5)
    ok3 = admin_checks(out5, "L ")
    l1 = blk(out5, "==L1==", "==L2==")
    l2 = blk(out5, "==L2==", "ROUND4DONE2")
    print("L1 gate-perm log: %r" % l1.strip()[:300])
    ok3["L1 v12 归一有账（原 600 root:root）"] = (
        "gate-perm normalized to 0644 root:aik-gate" not in l1
        and "gate-perm normalized to 0640 root:aik-gate" in l1
        and "was uid=0 gid=0 mode=600" in l1)
    ok3["L2 归一后 640 root:aik-gate"] = "640 0 942" in l2
    good3 = report(ok3)
    print("---- legacy tail ----")
    print(out5[-900:])

    print("\n==== SUMMARY %s ====" % VERSION)
    print("first-boot chapter : %s" % ("PASS" if good_fb else "FAIL"))
    print("root battery       : %s" % ("PASS" if good_bat else "FAIL"))
    print("admin chapter      : %s" % ("PASS" if good2 else "FAIL"))
    print("legacy-machine     : %s" % ("PASS" if good3 else "FAIL"))
    allok = good_fb and good_bat and good2 and good3
    if allok and "--keep-disk" not in sys.argv:
        try:
            os.unlink(DISK)
            print("disk cleaned (随跑随清)")
        except OSError:
            pass
    print("W17O_%s" % ("PASS" if allok else "FAIL"))
    return 0 if allok else 1


if __name__ == "__main__":
    sys.exit(main())
