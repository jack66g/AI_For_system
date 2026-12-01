#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_mode_file.py - B7-1 系统默认模式门（desktopd mode gate）.

模式文件缺省 /etc/aikernel/console.d/default-mode.conf，首行去首尾空白后
等于 desktop 才启动；其它值让桌面席位安静退出（rc=0），文字控制台继续。
文件不存在按存量镜像兼容继续；其它读错误 fail-closed（rc=1）。

断言：
  ① 首行 console / canvas → rc=0、stderr 一行 mode=<x>; desktop seat disabled、
     不打印 LISTENING；
  ② 首行带空白仍是 desktop → 继续启动并打印 LISTENING（随后终止）；
  ③ 模式文件不存在（ENOENT）→ 继续启动并 LISTENING；
  ④ 模式文件读错误（路径是目录）→ rc=1 fail-closed、不打印 LISTENING。

运行：python3 tests/desktop/web-demo/test_mode_file.py
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import DESKTOPD, Case, base_env, ensure_built, free_port

DEFAULT_MODE_FILE = "/etc/aikernel/console.d/default-mode.conf"
MODE_MESSAGE = "desktopd: mode=%s; desktop seat disabled"


def mode_env(tmp, mode_file):
    """隔离 HOME/端口/状态根；AIK_DESKTOP_MODE_FILE 由调用方显式给。"""
    env = base_env()
    env.pop("AIK_DESKTOP_MODE_FILE", None)
    env["HOME"] = os.path.join(tmp, "home")
    os.makedirs(env["HOME"], mode=0o700, exist_ok=True)
    env["AIK_DESKTOP_PORT"] = str(free_port())
    env["AIK_DESKTOP_BIND"] = "127.0.0.1"
    env["AIK_DESKTOP_ROOT"] = os.path.join(tmp, "root")
    env["AIK_DESKTOP_APPS_DIR"] = "/nonexistent-applications"
    if mode_file is not None:
        env["AIK_DESKTOP_MODE_FILE"] = mode_file
    return env


def launch(tmp, mode_file):
    env = mode_env(tmp, mode_file)
    out_path = os.path.join(tmp, "stdout")
    err_path = os.path.join(tmp, "stderr")
    with open(out_path, "wb") as out, open(err_path, "wb") as err:
        proc = subprocess.Popen([DESKTOPD], env=env, cwd=tmp,
                                stdin=subprocess.DEVNULL,
                                stdout=out, stderr=err)
    return proc, out_path, err_path


def read(path):
    with open(path, "rb") as fh:
        return fh.read().decode("utf-8", "replace")


def stop(proc):
    if proc.poll() is not None:
        return
    proc.terminate()
    try:
        proc.wait(timeout=5)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait(timeout=5)


def wait_listening(proc, out_path, timeout=15.0):
    end = time.time() + timeout
    while time.time() < end:
        if "LISTENING" in read(out_path):
            return True
        if proc.poll() is not None:
            return False
        time.sleep(0.05)
    return False


def write_mode(directory, text):
    path = os.path.join(directory, "default-mode.conf")
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)
    return path


def test_mode_file(c):
    base = tempfile.mkdtemp(prefix="b7mode-")
    try:
        for mode in ("console", "canvas"):
            tmp = os.path.join(base, "mode-" + mode)
            os.makedirs(tmp)
            proc, out_path, err_path = launch(
                tmp, write_mode(tmp, mode + "\n"))
            rc = proc.wait(timeout=15)
            out, err = read(out_path), read(err_path)
            c.check("mode-%s-rc0" % mode, rc == 0, rc)
            c.check("mode-%s-no-listening" % mode, "LISTENING" not in out, out)
            c.check("mode-%s-message" % mode,
                    (MODE_MESSAGE % mode) in err, err.strip())

        tmp = os.path.join(base, "mode-desktop")
        os.makedirs(tmp)
        proc, out_path, err_path = launch(
            tmp, write_mode(tmp, "  desktop \r\n"))
        listening = wait_listening(proc, out_path)
        c.check("mode-desktop-continues", listening, read(err_path))
        stop(proc)

        tmp = os.path.join(base, "mode-missing")
        os.makedirs(tmp)
        proc, out_path, err_path = launch(
            tmp, os.path.join(tmp, "absent-default-mode.conf"))
        listening = wait_listening(proc, out_path)
        c.check("mode-missing-continues", listening, read(err_path))
        stop(proc)

        if not os.path.exists(DEFAULT_MODE_FILE):
            # 未设 AIK_DESKTOP_MODE_FILE 时应落到缺省路径；本机没有该文件
            # 时走 ENOENT 兼容分支（有该文件的机器不做这条断言）。
            tmp = os.path.join(base, "mode-default-path")
            os.makedirs(tmp)
            proc, out_path, err_path = launch(tmp, None)
            listening = wait_listening(proc, out_path)
            c.check("default-path-enoent-continues", listening,
                    read(err_path))
            stop(proc)

        tmp = os.path.join(base, "mode-read-error")
        os.makedirs(tmp)
        directory = os.path.join(tmp, "mode-dir")
        os.makedirs(directory)
        proc, out_path, err_path = launch(tmp, directory)
        rc = proc.wait(timeout=15)
        out, err = read(out_path), read(err_path)
        c.check("read-error-rc1", rc == 1, rc)
        c.check("read-error-no-listening", "LISTENING" not in out, out)
        c.check("read-error-message", "cannot read mode file" in err,
                err.strip())
    finally:
        shutil.rmtree(base, ignore_errors=True)


def main():
    ensure_built()
    c = Case("test_mode_file")
    test_mode_file(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
