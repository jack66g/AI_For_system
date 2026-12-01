#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Install an edition on a disposable QEMU disk and verify the two-phase console."""
import argparse
import re
from pathlib import Path
import shlex

import boot_acceptance as bench


def mounted_path(relative):
    return shlex.quote(str(Path(bench.MNT) / relative))


def read_guest(relative):
    return bench.run("sudo -n cat " + mounted_path(relative))


def boot_install():
    bench.install_round()
    bench.seed_payloads()
    # 首启只等 gate 与 admin 会话（check_firstboot 直读日志）；不用
    # ADMIN_DRIVE——那会等 .occ 并跑 mu2a，首启并不需要。
    return bench.boot_round("firstboot", bench.FIRSTBOOT_DRIVE,
                            b"FIRSTBOOT_DONE", 600, pre_sleep=15,
                            wizard=True, done_marker=b"FIRSTBOOT_DONE")


def check_firstboot(wizard):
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
    tests = Path(bench.REPO) / "tests/desktop/native"
    files = [
        (tests / "test_preview.py", "test_preview.py", "0644"),
        (tests / "test_canvas.py", "test_canvas.py", "0644"),
        (build_dir / "test_occ_database", "test_occ_database", "0755"),
        (package, "desktop.tar.gz", "0644"),
        # The fixture uses the guest Python sqlite3 module; product OCC and
        # the graphical clients link their SQLite implementation statically.
        (Path("/usr/lib/x86_64-linux-gnu/libsqlite3.so.0"), "libsqlite3.so.0", "0644"),
    ]
    if x11_package:
        xwininfo = Path(bench.STATE) / "fixture-xwininfo"
        xwininfo.write_text(
            '#!/bin/sh\n'
            'base=$(dirname -- "$0")\n'
            'LD_LIBRARY_PATH="$base/xwininfo-lib" exec "$base/xwininfo.real" "$@"\n'
        )
        files.extend((
            (xwininfo, "xwininfo", "0755"),
            (Path("/usr/bin/xwininfo"), "xwininfo.real", "0755"),
            (Path("/usr/lib/x86_64-linux-gnu/libxcb-shape.so.0"),
             "xwininfo-lib/libxcb-shape.so.0", "0644"),
            (tests / "test_x11.py", "test_x11.py", "0644"),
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


def battery(expect_desktop=False, expect_x11=False):
    bench.bridge("root-entry-v13", bench.ROOT_ENTRY_SH + seat_user("root"))
    add_service_checks()
    install_battery_payload()
    out, _, reached = bench.boot_round("root", bench.ROOT_DRIVE, b"==B1==", 90,
                                       pre_sleep=15, attempts=2)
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


def existing_user(legacy):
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
    bench.boot_round(tag, bench.ADMIN_DRIVE, b"MU2A_DONE", 600, pre_sleep=15)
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
        checks["Seat desktop launched by console"] = "desktop-start" in seat_launch

    bench.with_disk(inspect)
    return bench.report(checks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--resume-after-install", action="store_true",
                        help="verify the saved real first-boot witness, then run subsequent chapters")
    parser.add_argument("--keep-disk", action="store_true")
    parser.add_argument("--desktop-fixture-build", type=Path)
    parser.add_argument("--desktop-package", type=Path)
    parser.add_argument("--desktop-x11-package", type=Path)
    args = parser.parse_args()
    if bool(args.desktop_fixture_build) != bool(args.desktop_package):
        parser.error("supply the desktop fixture build and component package together")
    if args.desktop_x11_package and not args.desktop_package:
        parser.error("the X11 package requires the native desktop fixtures")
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
    if not check_firstboot(wizard):
        print("EDITION_BOOT_FAIL", flush=True)
        return 1
    if args.desktop_fixture_build:
        seed_desktop_probe(args.desktop_fixture_build, args.desktop_package, args.desktop_x11_package)
    for chapter in (lambda: battery(bool(args.desktop_fixture_build), bool(args.desktop_x11_package)),
                    lambda: existing_user(False), lambda: existing_user(True)):
        if not chapter():
            print("EDITION_BOOT_FAIL", flush=True)
            return 1
    if not args.keep_disk:
        Path(bench.DISK).unlink()
    print("EDITION_BOOT_PASS", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
