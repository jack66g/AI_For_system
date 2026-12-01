#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Self-test for compare_rootfs.py (no ISO/xorriso needed)."""
import io
import json
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOL = HERE / "compare_rootfs.py"
checks = 0
fails = 0


def check(cond, msg):
    global checks, fails
    checks += 1
    if not cond:
        fails += 1
        print("FAIL %s" % msg)


def make_tar(path, files):
    with tarfile.open(path, "w") as tar:
        for name, data in files.items():
            info = tarfile.TarInfo(name)
            info.mode = 0o644
            info.uid = 0
            info.gid = 0
            raw = data.encode("utf-8")
            info.size = len(raw)
            tar.addfile(info, io.BytesIO(raw))


def run(tmp, console_files, desktop_files, allow, marker=None):
    ctar = tmp / "console.tar"
    dtar = tmp / "desktop.tar"
    out = tmp / "report.json"
    make_tar(ctar, console_files)
    make_tar(dtar, desktop_files)
    cmd = [sys.executable, str(TOOL),
           "--console-tar", str(ctar), "--desktop-tar", str(dtar),
           "--out", str(out)]
    for prefix in allow:
        cmd += ["--allow-desktop-prefix", prefix]
    if marker:
        cmd += ["--edition-marker", marker]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    report = json.loads(out.read_text(encoding="utf-8")) if out.exists() else {}
    return proc, report


with tempfile.TemporaryDirectory() as td:
    tmp = Path(td)

    # 1) clean pair: identical base + expected desktop-only prefix -> PASS
    proc, rep = run(tmp,
                    {"etc/base": "same\n"},
                    {"etc/base": "same\n",
                     "opt/aikdesktop/desktopd": "web\n"},
                    ["opt/aikdesktop"])
    check(proc.returncode == 0, "clean pair rc=%d" % proc.returncode)
    check(rep.get("differences") == [], "clean pair diffs")
    check(rep.get("desktop_only_count") == 1, "clean pair desktop_only")
    check(rep.get("unexpected_desktop_only") == [], "clean pair unexpected")

    # 2) shared content differs -> FAIL
    proc, rep = run(tmp,
                    {"etc/base": "console\n"},
                    {"etc/base": "desktop\n"},
                    ["opt/aikdesktop"])
    check(proc.returncode == 1, "content diff rc=%d" % proc.returncode)
    check(len(rep.get("differences", [])) == 1, "content diff reported")

    # 3) member only in console -> FAIL
    proc, rep = run(tmp,
                    {"etc/base": "same\n", "etc/console": "x\n"},
                    {"etc/base": "same\n"},
                    [])
    check(proc.returncode == 1, "console-only rc=%d" % proc.returncode)
    check(rep.get("console_only") == ["etc/console"], "console_only list")

    # 4) unexpected desktop-only member -> FAIL
    proc, rep = run(tmp,
                    {"etc/base": "same\n"},
                    {"etc/base": "same\n", "usr/local/bin/extra": "x\n"},
                    ["opt/aikdesktop"])
    check(proc.returncode == 1, "unexpected desktop rc=%d" % proc.returncode)
    check(rep.get("unexpected_desktop_only") == ["usr/local/bin/extra"],
          "unexpected list")

    # 5) edition marker differs as expected -> PASS, excluded from diffs
    proc, rep = run(tmp,
                    {"etc/base": "same\n", "etc/edition": "console\n"},
                    {"etc/base": "same\n", "etc/edition": "desktop\n"},
                    [], marker="etc/edition")
    check(proc.returncode == 0, "marker pair rc=%d" % proc.returncode)
    check(rep.get("differences") == [], "marker pair diffs")
    check((rep.get("edition_marker") or {}).get("ok") is True, "marker ok")

    # 6) marker content wrong -> FAIL
    proc, rep = run(tmp,
                    {"etc/base": "same\n", "etc/edition": "console\n"},
                    {"etc/base": "same\n", "etc/edition": "console\n"},
                    [], marker="etc/edition")
    check(proc.returncode == 1, "marker wrong rc=%d" % proc.returncode)
    check((rep.get("edition_marker") or {}).get("ok") is False,
          "marker wrong reported")

    # 7) same marker difference without --edition-marker still fails
    proc, rep = run(tmp,
                    {"etc/base": "same\n", "etc/edition": "console\n"},
                    {"etc/base": "same\n", "etc/edition": "desktop\n"},
                    [])
    check(proc.returncode == 1, "marker no opt-in rc=%d" % proc.returncode)

print("test_compare_rootfs: %d checks, %s"
      % (checks, "FAIL" if fails else "all pass"))
sys.exit(1 if fails else 0)
