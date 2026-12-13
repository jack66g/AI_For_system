#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Install an edition on a disposable QEMU disk and verify the two-phase console."""
import argparse
import hashlib
import json
import re
from pathlib import Path
import shlex
import subprocess

import boot_acceptance as bench


def mounted_path(relative):
    return shlex.quote(str(Path(bench.MNT) / relative))


def read_guest(relative):
    return bench.run("sudo -n cat " + mounted_path(relative))


# B7-1：桌面生命周期快照覆盖 admin 的会话/模型/上下文目录与系统 SME 数据。
# SME 引擎数据在 /opt/sme/data（factory/etc/systemd/system/aikernel-memory.service），
# autocondense 每用户目录缺省 $HOME/.autocondense（user/ai-runtime/context/
# autocondensed.c:176-190）。目录不存在时快照为空，不视为失败。
USER_STATE_DIRS = (
    "home/admin/.occ",
    "home/admin/.aikernel",
    "home/admin/.autocondense",
    "home/admin/.local/share/aikernel/voice",
    "opt/sme/data",
)
DESKTOP_COMPONENTS = ("aik-desktop", "aik-desktop-x11",
                      "aik-desktop-x11-runtime", "aik-desktop-web")
# The desktop probe scripts copied into the guest, with every sibling
# helper they import: the guest python3 runs them from one directory by
# file name, so a missing helper is an ImportError before any check runs.
# Module constants so tests can hold this list against the imports of the
# scripts themselves.  test_x11.py ships only with an X11 package.
DESKTOP_PROBE_FILES = (
    ("tests/desktop/native/test_preview.py", "test_preview.py", "0644"),
    ("tests/desktop/native/test_canvas.py", "test_canvas.py", "0644"),
    ("tests/desktop/native/frame_input.py", "frame_input.py", "0644"),
)
DESKTOP_PROBE_X11_FILES = (
    ("tests/desktop/native/test_x11.py", "test_x11.py", "0644"),
)


def component_state(component):
    return json.loads(guest_upgrade("status components " + component))


def guest_upgrade(arguments):
    root = shlex.quote(bench.MNT)
    script = shlex.quote(str(Path(bench.MNT) / "usr/local/sbin/aik-upgrade"))
    return bench.run("sudo -n env AIK_UPGRADE_ROOT=%s %s %s"
                     % (root, script, arguments))


def guest_ok(command):
    return subprocess.run(command, shell=True, capture_output=True).returncode == 0


def guest_absent(relative):
    return guest_ok("sudo -n test ! -e " + mounted_path(relative))


def guest_executable(relative):
    return guest_ok("sudo -n test -x " + mounted_path(relative))


def user_state_hashes():
    """<相对路径> -> sha256；只算常规文件，目录缺失记空。"""
    rows = {}

    def body():
        for relative in USER_STATE_DIRS:
            out = bench.run("sudo -n find %s -type f -exec sha256sum {} + "
                            "2>/dev/null || true" % mounted_path(relative))
            for line in out.splitlines():
                digest, path = line.split(None, 1)
                rows[path.split(bench.MNT + "/", 1)[-1]] = digest

    bench.with_disk(body)
    return rows


def hash_diff(before, after):
    keys = sorted(set(before) | set(after))
    return [key for key in keys if before.get(key) != after.get(key)]


def boot_install():
    bench.install_round()
    bench.seed_payloads()
    # 首启只等 gate 与 admin 会话（check_firstboot 直读日志）；不用
    # ADMIN_DRIVE——那会等 .occ 并跑 mu2a，首启并不需要。
    return bench.boot_round("firstboot", bench.FIRSTBOOT_DRIVE,
                            b"FIRSTBOOT_DONE", 600, pre_sleep=15,
                            wizard=True, done_marker=b"FIRSTBOOT_DONE")


def check_firstboot(wizard, edition):
    checks = {"First boot wizard": wizard}

    def inspect():
        gate = mounted_path("etc/aikernel/console-gate")
        mode = bench.run("sudo -n stat -c '%a %u %g' " + gate)
        names = bench.run("sudo -n cut -d : -f 1 " + gate)
        users = bench.run("sudo -n awk -F : '$1 == \"admin\" {print $3}' "
                          + mounted_path("etc/passwd"))
        lifecycle = bench.run("sudo -n grep -F 'session-start /dev/tty1 user=admin' "
                              + mounted_path("var/log/aik-console/admin.log"))
        seat = read_guest("var/lib/aikernel/console-gate.last.vga")
        checks.update({
            "Gate created as 0640 root:aik-gate": mode.strip() == "640 0 942",
            "Fresh gate has one admin entry": names.splitlines() == ["admin"],
            "Admin account exists after first login": users.strip().isdigit() and int(users.strip()) > 0,
            "VGA session uses the authenticated UID":
                f"uid={users.strip()} seat=vga" in lifecycle and bool(users.strip()),
            "VGA seat remembers admin": seat.strip() == "admin",
            "First boot edition marker": read_guest(
                "etc/aikernel/edition").strip() == edition,
        })

    bench.with_disk(inspect)
    return bench.report(checks)


def seat_user(name):
    return f"""
umask 077
for seat in vga serial; do
    printf '%s\\n' '{name}' > "$1/var/lib/aikernel/console-gate.last.$seat"
done
"""



def seed_desktop_probe(build_dir, package, x11_package):
    repo = Path(bench.REPO)
    files = [(repo / relative, name, mode)
             for relative, name, mode in DESKTOP_PROBE_FILES]
    files.extend((
        (build_dir / "test_occ_database", "test_occ_database", "0755"),
        (package, "desktop.tar.gz", "0644"),
        # The fixture uses the guest Python sqlite3 module; product OCC and
        # the graphical clients link their SQLite implementation statically.
        (Path("/usr/lib/x86_64-linux-gnu/libsqlite3.so.0"), "libsqlite3.so.0", "0644"),
    ))
    if x11_package:
        xwininfo = Path(bench.STATE) / "fixture-xwininfo"
        xwininfo.write_text(
            '#!/bin/sh\n'
            'base=$(dirname -- "$0")\n'
            'LD_LIBRARY_PATH="$base/xwininfo-lib" exec "$base/xwininfo.real" "$@"\n'
        )
        files.extend(
            (repo / relative, name, mode)
            for relative, name, mode in DESKTOP_PROBE_X11_FILES)
        files.extend((
            (xwininfo, "xwininfo", "0755"),
            (Path("/usr/bin/xwininfo"), "xwininfo.real", "0755"),
            (Path("/usr/lib/x86_64-linux-gnu/libxcb-shape.so.0"),
             "xwininfo-lib/libxcb-shape.so.0", "0644"),
            (x11_package, "desktop-x11.tar.gz", "0644"),
        ))
    for source, _, _ in files:
        if not source.is_file():
            raise FileNotFoundError(source)

    def install():
        stage = mounted_path("var/tmp/edition-desktop")
        bench.run(f"sudo -n install -d -m 0755 {stage}")
        for source, name, mode in files:
            target = mounted_path(f"var/tmp/edition-desktop/{name}")
            bench.run(f"sudo -n install -D -m {mode} {shlex.quote(str(source))} {target}")

    bench.with_disk(install)
    extra = """echo ==DESKTOP==
fixture=/var/tmp/edition-desktop
graphics=/usr/local/libexec/aikernel/desktop/aik-desktop-graphics
bridge=/usr/local/libexec/aikernel/desktop/aik-occ-watch
font=/usr/share/fonts/truetype/wqy/wqy-microhei.ttc
aid=$(id -u admin)
gid=$(id -g admin)
if setpriv --reuid="$aid" --regid="$gid" --init-groups env LD_LIBRARY_PATH="$fixture" python3 "$fixture/test_preview.py" \\
   "$graphics" "$bridge" "$fixture/test_occ_database" "$font" 0 &&
   setpriv --reuid="$aid" --regid="$gid" --init-groups env LD_LIBRARY_PATH="$fixture" python3 "$fixture/test_canvas.py" \\
   "$graphics" "$bridge" "$fixture/test_occ_database" "$font" 0; then
    echo DESKTOP_RENDER=PASS
else
    echo DESKTOP_RENDER=FAIL
fi
digest=$(sha256sum "$fixture/desktop.tar.gz" | cut -d ' ' -f 1)
if aik-upgrade uninstall component aik-desktop &&
   ! test -e "$graphics" && test -x /usr/local/bin/aik-console &&
   aik-upgrade install userland --component aik-desktop "$fixture/desktop.tar.gz" "$digest" &&
   test -x "$graphics"; then
    echo DESKTOP_UNINSTALL_REINSTALL=PASS
else
    echo DESKTOP_UNINSTALL_REINSTALL=FAIL
fi
"""
    if x11_package:
        extra += """worker=/usr/local/libexec/aikernel/desktop-x11/aik-x11-compat
if setpriv --reuid="$aid" --regid="$gid" --init-groups env LD_LIBRARY_PATH="$fixture" AIK_TEST_XWININFO="$fixture/xwininfo" python3 "$fixture/test_x11.py" \\
   "$graphics" "$bridge" "$fixture/test_occ_database" "$font" 0 "$worker" /usr/bin/Xvfb; then
    echo DESKTOP_X11=PASS
else
    echo DESKTOP_X11=FAIL
fi
digest=$(sha256sum "$fixture/desktop-x11.tar.gz" | cut -d ' ' -f 1)
if aik-upgrade uninstall component aik-desktop-x11 &&
   ! test -e "$worker" && test -x "$graphics" &&
   aik-upgrade install userland --component aik-desktop-x11 "$fixture/desktop-x11.tar.gz" "$digest" &&
   test -x "$worker"; then
    echo DESKTOP_X11_UNINSTALL_REINSTALL=PASS
else
    echo DESKTOP_X11_UNINSTALL_REINSTALL=FAIL
fi
if [ -x /opt/aikdesktop/desktopd ] &&
   [ -f /etc/systemd/system/aik-desktop.service ] &&
   ! [ -e /etc/systemd/system/multi-user.target.wants/aik-desktop.service ]; then
    echo DESKTOP_WEB_LAYOUT=PASS
else
    echo DESKTOP_WEB_LAYOUT=FAIL
fi
"""
    bench.BAT = bench.BAT.replace("echo W17IDONE", extra + "echo W17IDONE", 1)

def add_service_checks():
    services = """if systemctl is-active --quiet aikernel-memory.service; then
    echo C_MEMORY_SERVICE=PASS
else
    echo C_MEMORY_SERVICE=FAIL
fi
if systemctl is-active --quiet autocondense.service; then
    echo CONTEXT_SERVICE=PASS
else
    echo CONTEXT_SERVICE=FAIL
fi
"""
    bench.BAT = bench.BAT.replace("echo W17IDONE", services + "echo W17IDONE", 1)


def install_battery_payload():
    source = Path(bench.STATE) / "w17o-bat.sh"
    source.write_text("systemctl stop serial-getty@ttyS0 2>/dev/null\n"
                      "exec > /dev/ttyS0 2>&1\n" + bench.BAT)
    destination = mounted_path("root/bat.sh")

    def install():
        bench.run(f"sudo -n install -m 0700 {shlex.quote(str(source))} {destination}")

    bench.with_disk(install)


def disable_bench_watchdog():
    """Disable the systemd manager watchdog on the disposable bench disk.

    The factory image arms softdog at 15s.  Under TCG the desktop/X11
    rendering chapters can starve PID 1 past that margin, resetting the
    guest and losing the chapter.  This drop-in exists only on the
    acceptance disk; the product ISO and its watchdog stay untouched.
    """
    conf = Path(bench.STATE) / "bench-no-watchdog.conf"
    conf.write_text("[Manager]\nRuntimeWatchdogSec=0\n", encoding="utf-8")
    system_conf = mounted_path("etc/systemd/system.conf")

    def write():
        # The main system.conf wins over system.conf.d on this image, so
        # patch it directly (disposable bench disk only) and keep the
        # drop-in as documentation.
        bench.run("sudo -n sed -i "
                  "'s/^RuntimeWatchdogSec=.*/RuntimeWatchdogSec=0/' "
                  + system_conf)
        bench.run("sudo -n grep -q '^RuntimeWatchdogSec=0$' " + system_conf)
        bench.run("sudo -n install -D -m 0644 %s %s"
                  % (shlex.quote(str(conf)),
                     mounted_path("etc/systemd/system.conf.d/"
                                  "50-bench-no-watchdog.conf")))

    bench.with_disk(write)


def battery(expect_desktop=False, expect_x11=False):
    bench.bridge("root-entry-v13", bench.ROOT_ENTRY_SH + seat_user("root"))
    disable_bench_watchdog()
    add_service_checks()
    install_battery_payload()
    out, _, reached = bench.boot_round(
        "root", bench.ROOT_DRIVE, b"==B1==", 90, pre_sleep=15, attempts=2,
        done_timeout=1800 if expect_desktop else 600)
    (Path(bench.EVD) / "w17o-battery.txt").write_text(out)
    b5 = bench.blk(out, "==B5==", "==B7==")
    b7 = bench.blk(out, "==B7==", "==B8==")
    b8 = bench.blk(out, "==B8==", "==M1==")
    m1 = bench.blk(out, "==M1==", "==M2==")
    m2 = bench.blk(out, "==M2==", "==M3==")
    m3 = bench.blk(out, "==M3==", "W17IDONE2")
    canary = dict(re.findall(r"(canary_\w+)=(\d+)", b7))
    redaction = [line.strip() for line in m2.splitlines() if line.strip()]
    checks = {
        "B1 version": bench.VERSION in bench.blk(out, "==B1==", "==B2=="),
        "C memory service is running": "C_MEMORY_SERVICE=PASS" in out,
        "Context compression service is running": "CONTEXT_SERVICE=PASS" in out,
        "B2 runnable": "runnable=1" in bench.blk(out, "==B2==", "==B3=="),
        "B3 hardware": "iommu_groups" in bench.blk(out, "==B3==", "==B4=="),
        "B4 GCM": "ok=3" in bench.blk(out, "==B4==", "==B5=="),
        "B5 features": bool(re.search(r"feat_ok=[1-9]", b5)),
        "B5 shadow data": bool(re.search(r"shadow_rows=[1-9]", b5)),
        # B2：直接契约——本轮 root 电池的 VGA 会话必须在
        # /root/aik-console.log 留 session-start（user=root uid=0
        # seat=vga）；marker 只证明载荷跑过，不再单独充当 TUI 证据。
        "B6 gate and TUI": reached and bench.root_console_session(),
        "B7 registered": canary.get("canary_reg_ok") == "1",
        "B7 dispatched": canary.get("canary_dispatched") == "1",
        "B7 confirmed": canary.get("canary_confirmed") == "1",
        "B7 no rollback": canary.get("canary_rolled_back") == "0",
        "B7 no errors": canary.get("canary_errors") == "0",
        "B7 agent ledger": bool(re.search(r"AGENTSL=[1-9]", b7)),
        "B7 decision and execution": bool(re.search(r"AG6N=[1-9]", b7)
                                          and re.search(r"AGXN=[1-9]", b7)),
        "B7 swappiness": "SWAP=100" in b7,
        "B8 system running": "ISR=running" in b8,
        "B8 no failed units": "FAILED=0" in b8,
        "B8 four active units": sum(line.strip() == "active" for line in b8.splitlines()) >= 4,
        "B8 softdog": bool(re.search(r"SOFTDOG=[1-9]", b8)),
        "B8 no unknown keys": "UK=0" in b8,
        "M1 root-owned directories": sum("root root" in line for line in m1.splitlines()) >= 3,
        "M2 streams configuration": redaction[:1] == ["1"],
        "M2 API configuration": redaction[1:2] == ["1"],
        "M2 streams log": len(redaction) >= 3 and redaction[2] != "0",
        "M2 API log": "sense_redact=soft" in m2,
        "M3 add alice": "UADD=0" in m3,
        "M3 Alice OS account": "alice:" in m3,
        "M3 gate accounts": all(user in m3 for user in ("admin", "root", "alice")),
    }
    if expect_desktop:
        checks.update(desktop_checks(out, expect_x11))
    return bench.report(checks)


# 桌面版的完整卸载/恢复（DESKTOP_FULL_UNINSTALL / DESKTOP_FULL_REINSTALL）
# 由 desktop_lifecycle() 报告：它依赖 admin/legacy 章落下的用户状态，不能
# 并入这里的装机电池输出；两者同属 --edition desktop 的检查集合。
def desktop_checks(out, expect_x11):
    checks = {
        "Desktop installed binaries rendered working spaces": "DESKTOP_RENDER=PASS" in out,
        "Desktop uninstall, text fallback and reinstall": "DESKTOP_UNINSTALL_REINSTALL=PASS" in out,
    }
    if expect_x11:
        checks.update({
            "X11 applications rendered and accepted input": "DESKTOP_X11=PASS" in out,
            "X11 compatibility can be removed and restored": "DESKTOP_X11_UNINSTALL_REINSTALL=PASS" in out,
            "Web desktop ships as a seat process (unit not enabled)":
                "DESKTOP_WEB_LAYOUT=PASS" in out,
        })
    return checks


def existing_user(legacy, edition):
    tag = "legacy" if legacy else "admin"
    if legacy:
        bench.bridge("legacy-v13", bench.LEGACY_SH + seat_user("admin"))
    else:
        bench.bridge("admin-v13", seat_user("admin") + """
rm -f "$1/home/admin/mu2a.out"
rm -f "$1/var/lib/aikernel/console-gate.last"
for seat in vga serial; do
    rm -f "$1/var/lib/aikernel/console-gate.last.$seat"
done
""")
    drive = bench.ADMIN_DRIVE
    if edition == "desktop":
        done = "echo MU2A_DONE"
        assert drive.count(done) == 1
        probe = (
            'if pgrep -u "$(id -u admin)" -f '
            "'^/usr/local/libexec/aikernel/desktop/aik-desktop-graphics --fb ' "
            '>/dev/null; then echo EDITION_NATIVE_SEAT_READY >/dev/ttyS0; fi; '
        )
        drive = drive.replace(done, probe + done)
    bench.boot_round(tag, drive, b"MU2A_DONE", 600, pre_sleep=15)
    serial = (Path(bench.EVD) / f"w17o-boot-{tag}-serial.log").read_bytes()
    checks = {}

    def inspect():
        out = read_guest("home/admin/mu2a.out")
        (Path(bench.EVD) / f"w17o-{tag}.txt").write_text(out)
        checks.update(bench.admin_checks(out, f"{tag} "))
        if legacy:
            gate = mounted_path("etc/aikernel/console-gate")
            mode = bench.run("sudo -n stat -c '%a %u %g' " + gate)
            log = mounted_path("root/aik-console.log")
            normalization = bench.run(
                "sudo -n grep -F 'gate-perm normalized to 0640 root:aik-gate' " + log
            )
            checks["Legacy gate normalized from 0600"] = "was uid=0 gid=0 mode=600" in normalization
            checks["Legacy gate group and mode"] = mode.strip() == "640 0 942"
        logs = (mounted_path("var/log/aik-console") + " " +
                mounted_path("root/aik-console.log"))
        seat_launch = bench.run("sudo -n grep -rF 'desktop-start' " + logs +
                                " 2>/dev/null || true")
        if edition == "desktop":
            checks["Seat desktop launched by console"] = (
                "desktop-start" in seat_launch or b"EDITION_NATIVE_SEAT_READY" in serial)
            # B7-2：图形登录卡随 Web 组件安装；门阶段由底座 fbterm 包装器
            # 转给 greeter，会话阶段仍是真 fbterm。
            checks["Desktop edition ships the graphical login greeter"] = (
                guest_executable("usr/local/libexec/aikernel/aik-greeter"))
            checks["Desktop gate wrapper is executable"] = (
                guest_executable("usr/local/bin/fbterm"))
        else:
            checks["Console edition does not launch a desktop seat"] = (
                "desktop-start" not in seat_launch)
            # B7-2：console 版不带 greeter（底座 fbterm 包装器两版都在，
            # 找不到 greeter 时自动回文字门，不在本节断言）。
            checks["Console edition ships no graphical login greeter"] = (
                guest_absent("usr/local/libexec/aikernel/aik-greeter"))
            # 注意：/usr/local/libexec/aikernel/desktop-component 是出厂
            # 安装器，两版都在；这里只断言桌面运行目录与其 unit。
            checks["Console edition ships no Web desktop binary"] = (
                guest_absent("opt/aikdesktop")
                and guest_absent("etc/systemd/system/aik-desktop.service")
                and guest_absent("usr/local/libexec/aikernel/desktop")
                and guest_absent("usr/local/libexec/aikernel/desktop-x11")
                and guest_absent("etc/aikernel/X11-RUNTIME.json"))

    bench.with_disk(inspect)
    return bench.report(checks)


def fallback_console_boot():
    """B7-1：桌面全卸后的一轮文字机启动（独立 tag 与证据文件）。

    桥只动台架盘：admin 目标、清掉上一轮的 mu2a.out 与 console 日志，
    这样本轮 session-start 只能来自本次启动。断言文字会话在、桌面席位不在。
    """
    bench.bridge("fallback-v13", seat_user("admin") + """
rm -f "$1/home/admin/mu2a.out"
rm -f "$1/var/lib/aikernel/console-gate.last"
for seat in vga serial; do
    rm -f "$1/var/lib/aikernel/console-gate.last.$seat"
done
rm -f "$1/var/log/aik-console/admin.log" "$1/root/aik-console.log"
""")
    bench.boot_round("fallback", bench.ADMIN_DRIVE, b"MU2A_DONE", 600,
                     pre_sleep=15)
    checks = {}

    def inspect():
        out = read_guest("home/admin/mu2a.out")
        (Path(bench.EVD) / "w17o-fallback-admin.txt").write_text(out)
        checks.update(bench.admin_checks(out, "F "))
        logs = (mounted_path("var/log/aik-console") + " " +
                mounted_path("root/aik-console.log"))
        session = bench.run(
            "sudo -n grep -F 'session-start /dev/tty1 user=admin' "
            + mounted_path("var/log/aik-console/admin.log")
            + " 2>/dev/null || true")
        launched = bench.run("sudo -n grep -rF 'desktop-start' " + logs +
                             " 2>/dev/null || true")
        checks["Fallback boot starts a text console session"] = (
            "session-start /dev/tty1 user=admin" in session)
        checks["Fallback boot does not launch a desktop seat"] = (
            "desktop-start" not in launched)
        checks["Fallback boot keeps the console executable"] = (
            guest_executable("usr/local/bin/aik-console"))

    bench.with_disk(inspect)
    return bench.report(checks)


def desktop_lifecycle(desktop_package, x11_package, web_package, voice_package=None):
    """B7-1 桌面版主机侧完整卸载/恢复章（默认仍走主流程删盘）。

    1. 卸 native → x11 → x11-runtime → web，验组件状态/运行件/unit/mode
       与 admin 用户状态逐文件哈希不变；
    2. 独立 tag 起一轮文字机，验 session-start 且无 desktop-start；
    3. 从挂载盘 var/tmp 的包重装（先恢复 x11-runtime，再 native/x11/web），
       验桌面件/unit/mode 回来，且用户状态相对重装前不变。
    """
    components = DESKTOP_COMPONENTS
    voice = "aik-desktop-voice"
    voice_root = "usr/local/libexec/aikernel/desktop-voice"
    if voice_package:
        components = (*components, voice)
    snapshots = {}

    def capture(name):
        snapshots[name] = user_state_hashes()

    def digest(path):
        return hashlib.sha256(Path(path).read_bytes()).hexdigest()

    capture("before")
    uninstall = {}

    def uninstall_stage():
        if voice_package:
            uninstall["Factory voice component matches the supplied package"] = (
                component_state(voice).get("package_sha256") == digest(voice_package))
        for component in components:
            guest_upgrade("uninstall component " + component)
        states = {component: component_state(component)
                  for component in components}
        if voice_package:
            uninstall["Voice runtime removed"] = guest_absent(voice_root)
        uninstall["All desktop components uninstalled"] = all(
            not state.get("installed") for state in states.values())
        # X11 运行时卸载后保留 backup 供恢复/回滚，status 会如实标记
        # pending_cleanup；其余三件必须无残留事务。
        uninstall["No component cleanup left pending"] = all(
            not states[component].get("pending_cleanup")
            for component in components
            if component != "aik-desktop-x11-runtime")
        uninstall["X11 runtime backup retained for restore"] = (
            states["aik-desktop-x11-runtime"].get("pending_cleanup") is True)
        uninstall["Native desktop binary removed"] = guest_absent(
            "usr/local/libexec/aikernel/desktop/aik-desktop-graphics")
        uninstall["X11 compatibility binary removed"] = guest_absent(
            "usr/local/libexec/aikernel/desktop-x11/aik-x11-compat")
        # 组件卸载会移除收据登记的文件与静态资产；/opt/aikdesktop 空目录
        # 本身保留（卸载器只修剪空目录，不删可能被他人使用的父目录）。
        uninstall["Web desktop runtime removed"] = (
            guest_absent("opt/aikdesktop/desktopd")
            and guest_absent("opt/aikdesktop/static")
            and guest_absent("opt/aikdesktop/data")
            and guest_absent("opt/aikdesktop/locales"))
        uninstall["X11 runtime manifest removed"] = guest_absent(
            "etc/aikernel/X11-RUNTIME.json")
        uninstall["Desktop unit removed"] = guest_absent(
            "etc/systemd/system/aik-desktop.service")
        uninstall["Desktop unit start link absent"] = guest_absent(
            "etc/systemd/system/multi-user.target.wants/aik-desktop.service")
        # B7-2：卸 Web 组件只删 greeter；底座包装器留下并自动回文字门。
        uninstall["Graphical login greeter removed"] = guest_absent(
            "usr/local/libexec/aikernel/aik-greeter")
        uninstall["Text gate wrapper stays after Web uninstall"] = (
            guest_executable("usr/local/bin/fbterm")
            and "exec /usr/bin/fbterm" in
            read_guest("usr/local/bin/fbterm"))
        uninstall["Console is the system default mode"] = (
            read_guest("etc/aikernel/console.d/default-mode.conf").strip()
            == "console")
        uninstall["Text console entry still executable"] = guest_executable(
            "usr/local/bin/aik-console")

    bench.with_disk(uninstall_stage)
    capture("after_uninstall")
    diff = hash_diff(snapshots["before"], snapshots["after_uninstall"])
    if diff:
        print("user state changed on uninstall: %r" % diff[:12])
    uninstall["User state preserved across full uninstall"] = not diff
    uninstall["Text fallback after full uninstall"] = fallback_console_boot()
    capture("after_fallback")

    reinstall = {}
    stage = "var/tmp/edition-lifecycle"
    payloads = [("desktop.tar.gz", desktop_package),
                ("desktop-web.tar.gz", web_package)]
    if x11_package:
        payloads.append(("desktop-x11.tar.gz", x11_package))
    if voice_package:
        payloads.append(("desktop-voice.tar.gz", voice_package))

    def reinstall_stage():
        bench.run("sudo -n install -d -m 0755 " + mounted_path(stage))
        for name, source in payloads:
            bench.run("sudo -n install -D -m 0644 %s %s"
                      % (shlex.quote(str(source)),
                         mounted_path(stage + "/" + name)))
        guest_upgrade(
            "install userland --component aik-desktop-x11-runtime")
        guest_upgrade("install userland --component aik-desktop %s %s"
                      % (mounted_path(stage + "/desktop.tar.gz"),
                         digest(desktop_package)))
        if x11_package:
            guest_upgrade(
                "install userland --component aik-desktop-x11 %s %s"
                % (mounted_path(stage + "/desktop-x11.tar.gz"),
                   digest(x11_package)))
        guest_upgrade("install userland --component aik-desktop-web %s %s"
                      % (mounted_path(stage + "/desktop-web.tar.gz"),
                         digest(web_package)))
        if voice_package:
            guest_upgrade("install userland --component %s %s %s"
                          % (voice, mounted_path(stage + "/desktop-voice.tar.gz"),
                             digest(voice_package)))
            reinstall["Packaged recorder and recognizer restored"] = (
                guest_executable(voice_root + "/arecord")
                and guest_executable(voice_root + "/whisper-cli"))
        states = {component: component_state(component)
                  for component in components if component !=
                  "aik-desktop-x11" or x11_package}
        reinstall["Desktop components reinstalled"] = all(
            state.get("installed") for state in states.values())
        reinstall["Native desktop binary restored"] = guest_executable(
            "usr/local/libexec/aikernel/desktop/aik-desktop-graphics")
        if x11_package:
            reinstall["X11 compatibility binary restored"] = guest_executable(
                "usr/local/libexec/aikernel/desktop-x11/aik-x11-compat")
        reinstall["X11 runtime restored"] = (
            guest_executable("usr/bin/Xvfb")
            and guest_ok("sudo -n test -e "
                         + mounted_path("etc/aikernel/X11-RUNTIME.json")))
        reinstall["Web desktop binary restored"] = guest_executable(
            "opt/aikdesktop/desktopd")
        reinstall["Graphical login greeter restored"] = guest_executable(
            "usr/local/libexec/aikernel/aik-greeter")
        reinstall["Text gate wrapper still executable"] = guest_executable(
            "usr/local/bin/fbterm")
        reinstall["Desktop unit restored"] = guest_ok(
            "sudo -n test -e "
            + mounted_path("etc/systemd/system/aik-desktop.service"))
        reinstall["Desktop unit start link still absent"] = guest_absent(
            "etc/systemd/system/multi-user.target.wants/aik-desktop.service")
        reinstall["Desktop is the system default mode"] = (
            read_guest("etc/aikernel/console.d/default-mode.conf").strip()
            == "desktop")
        reinstall["Text console entry still executable"] = guest_executable(
            "usr/local/bin/aik-console")

    bench.with_disk(reinstall_stage)
    capture("after_reinstall")
    # 文字回退那轮会正常写会话/日志（控制台一次真实登录），因此重装前后
    # 的基线取 after_fallback；卸载前的快照已在上面单独比对。
    diff = hash_diff(snapshots["after_fallback"],
                     snapshots["after_reinstall"])
    if diff:
        print("user state changed on reinstall: %r" % diff[:12])
    reinstall["User state preserved across full reinstall"] = not diff

    uninstall_ok = all(uninstall.values())
    reinstall_ok = all(reinstall.values())
    print("DESKTOP_FULL_UNINSTALL=%s" % ("PASS" if uninstall_ok else "FAIL"))
    print("DESKTOP_FULL_REINSTALL=%s" % ("PASS" if reinstall_ok else "FAIL"))
    checks = dict(uninstall)
    checks.update(reinstall)
    checks["Desktop full uninstall"] = uninstall_ok
    checks["Desktop full reinstall"] = reinstall_ok
    return bench.report(checks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--resume-after-install", action="store_true",
                        help="verify the saved real first-boot witness, then run subsequent chapters")
    parser.add_argument("--keep-disk", action="store_true")
    parser.add_argument("--edition", choices=("console", "desktop"),
                        required=True, help="which ISO edition this disk came from")
    parser.add_argument("--desktop-fixture-build", type=Path)
    parser.add_argument("--desktop-package", type=Path)
    parser.add_argument("--desktop-x11-package", type=Path)
    parser.add_argument("--desktop-web-package", type=Path)
    parser.add_argument("--desktop-voice-package", type=Path)
    args = parser.parse_args()
    if bool(args.desktop_fixture_build) != bool(args.desktop_package):
        parser.error("supply the desktop fixture build and component package together")
    if args.desktop_x11_package and not args.desktop_package:
        parser.error("the X11 package requires the native desktop fixtures")
    if args.edition == "desktop":
        if not args.desktop_fixture_build or not args.desktop_package:
            parser.error("--edition desktop requires the desktop fixtures and package")
        if not args.desktop_web_package:
            parser.error("--edition desktop requires --desktop-web-package")
    elif (args.desktop_fixture_build or args.desktop_package or
          args.desktop_x11_package or args.desktop_web_package or args.desktop_voice_package):
        parser.error("--edition console does not take desktop packages")
    if not bench.STATE:
        parser.error("set AIK_BOOT_STATE to an exclusive test directory")
    Path(bench.STATE).mkdir(mode=0o700, parents=True, exist_ok=True)
    evidence = Path(bench.EVD)
    evidence.mkdir(parents=True, exist_ok=True)
    if args.resume_after_install:
        log = (evidence / "w17o-boot-firstboot-serial.log").read_bytes()
        wizard = bool(re.search(bench.WIZ_RE, bench.ANSI.sub(b"", log)))
    else:
        _, wizard, _ = boot_install()
    if not check_firstboot(wizard, args.edition):
        print("EDITION_BOOT_FAIL", flush=True)
        return 1
    if args.edition == "desktop":
        seed_desktop_probe(args.desktop_fixture_build, args.desktop_package, args.desktop_x11_package)
    for chapter in (lambda: battery(args.edition == "desktop", bool(args.desktop_x11_package)),
                    lambda: existing_user(False, args.edition),
                    lambda: existing_user(True, args.edition)):
        if not chapter():
            print("EDITION_BOOT_FAIL", flush=True)
            return 1
    if args.edition == "desktop":
        if not desktop_lifecycle(args.desktop_package, args.desktop_x11_package,
                                 args.desktop_web_package, args.desktop_voice_package):
            print("EDITION_BOOT_FAIL", flush=True)
            return 1
    if not args.keep_disk:
        Path(bench.DISK).unlink()
    print("EDITION_BOOT_PASS", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
