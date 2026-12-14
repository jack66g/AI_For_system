#!/usr/bin/env python3
"""Exercise the optional worker with actual X11 clients and the graphical stage."""
import array
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import select
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time

from test_preview import BRIDGE, FACE, FIXTURE, FONT, PREVIEW, read_frame, read_until, stop

WORKER, SERVER = map(Path, sys.argv[6:8])
XWININFO = os.environ.get("AIK_TEST_XWININFO", "/usr/bin/xwininfo")
PACKET = struct.Struct("=IIII")
CAPTURE_SIZE = 640 * 400 * 3


def child_ids(pid):
    try:
        text = Path(f"/proc/{pid}/task/{pid}/children").read_text()
        return [int(pid) for pid in text.split()]
    except FileNotFoundError:
        # /proc task/children is optional in the shipping kernel.
        matches = []
        for entry in Path("/proc").iterdir():
            if not entry.name.isdecimal():
                continue
            try:
                fields = (entry / "stat").read_text().rsplit(")", 1)[1].split()
            except (OSError, IndexError):
                continue
            if len(fields) >= 2 and fields[1] == str(pid):
                matches.append(int(entry.name))
        return matches


def children(process):
    return child_ids(process.pid)


def frame(peer):
    data, rights, flags, _ = peer.recvmsg(PACKET.size, socket.CMSG_SPACE(4))
    assert not flags & (socket.MSG_TRUNC | socket.MSG_CTRUNC)
    assert PACKET.unpack(data) == (1, 1, 640, 400)
    assert len(rights) == 1 and rights[0][:2] == (socket.SOL_SOCKET, socket.SCM_RIGHTS)
    fd, = array.array("i", rights[0][2])
    try:
        assert os.fstat(fd).st_size == CAPTURE_SIZE
        assert fcntl.fcntl(fd, fcntl.F_GET_SEALS) & 15 == 15
        return os.pread(fd, CAPTURE_SIZE, 0)
    finally:
        os.close(fd)


def exercise_worker(home, probe, pointer=False):
    native, endpoint = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    native.settimeout(12)
    child = subprocess.Popen((WORKER, probe, SERVER), stdin=endpoint, stdout=endpoint,
                             stderr=subprocess.PIPE, env={**os.environ, "AIK_X11_FIXTURE": "omit-me"})
    endpoint.close()
    try:
        pixels = frame(native)
        assert len(pixels) == CAPTURE_SIZE and max(pixels) > min(pixels)
        pids = children(child)
        assert len(pids) == 2
        xclient = next(pid for pid in pids if probe in Path(f"/proc/{pid}/comm").read_text())
        raw = Path(f"/proc/{xclient}/environ").read_bytes().split(b"\0")
        env = dict(item.decode().split("=", 1) for item in raw if item)
        assert "AIK_X11_FIXTURE" not in env and "OCC_MODEL_TOML" not in env
        assert env["HOME"] == "/dev/null" and env["XDG_CACHE_HOME"] == "/dev/null"
        directory = Path(env["XAUTHORITY"]).parent
        authority = Path(env["XAUTHORITY"])
        assert authority.parent == directory and directory.stat().st_mode & 0o777 == 0o700
        assert authority.stat().st_mode & 0o777 == 0o600
        subprocess.run((XWININFO, "-root"), env=env, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=5)
        no_cookie = {"DISPLAY": env["DISPLAY"], "HOME": str(home)}
        uninvited = subprocess.run((XWININFO, "-root"), env=no_cookie,
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=4)
        assert uninvited.returncode != 0
        if probe == "clock":
            after = pixels
            deadline = time.monotonic() + 4
            while after == pixels and time.monotonic() < deadline:
                after = frame(native)
            assert after != pixels, "xclock must publish a changed frame"
            native.close()
        else:
            if pointer:
                tree = subprocess.check_output((XWININFO, "-root", "-tree"),
                                               env=env, text=True, timeout=5)
                button = re.findall(r"(\d+)x(\d+)[+-]\d+[+-]\d+\s+\+(\d+)\+(\d+)$", tree, re.MULTILINE)[-1]
                width, height, x, y = map(int, button)
                native.sendall(PACKET.pack(1, 2, x + width // 2, y + height // 2))
            else:
                native.sendall(PACKET.pack(1, 3, 13, 0))
            while native.recv(1, socket.MSG_PEEK):
                frame(native)
        _, errors = child.communicate(timeout=6)
        assert child.returncode == 0 and not errors, (child.returncode, errors)
        assert all(not Path(f"/proc/{pid}").exists() for pid in pids)
        assert not directory.exists()
    finally:
        native.close()
        stop(child)


def desktop(path, name, command, extra=""):
    path.write_text(f"[Desktop Entry]\nType=Application\nName={name}\nExec={command}\n{extra}",
                    encoding="utf-8")


def reject_stale_registration(path, server, env):
    info = path.stat()
    seconds, nanos = divmod(info.st_ctime_ns, 10**9)
    stamp = f"{info.st_dev}:{info.st_ino}:{info.st_size}:{seconds}:{nanos}"
    with path.open("a", encoding="utf-8") as entry:
        entry.write("Comment=Changed after selection\n")
    native, endpoint = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    with native, endpoint:
        native.settimeout(12)
        process = subprocess.Popen((WORKER, "desktop", server, path.name, stamp),
                                   stdin=endpoint, stdout=endpoint, stderr=subprocess.PIPE, env=env)
        endpoint.close()
        try:
            assert native.recv(1) == b"", "changed registration must never publish a frame"
            _, errors = process.communicate(timeout=5)
            assert process.returncode == 1 and not errors, (process.returncode, errors)
        finally:
            stop(process)


def exercise_desktop(directory, server, working):
    state, home = directory / "canvas", directory / "home"
    directory.mkdir()
    state.mkdir(mode=0o700)
    home.mkdir(mode=0o700)
    apps = directory / "user-data" / "applications"
    apps.mkdir(parents=True)
    system_apps = directory / "system-data"
    system_apps.mkdir()
    trace_log = home / "xev-input"
    trace_launch = home / "trace-launch"
    trace_launch.write_text(
        '#!/bin/sh\n'
        'exec /usr/bin/stdbuf -oL /usr/bin/xev -geometry 640x400+0+0 -bw 0 '
        '-event keyboard > "$HOME/xev-input"\n'
    )
    trace_launch.chmod(0o700)
    desktop(apps / "input-trace.desktop", "Input Trace", str(trace_launch))
    marker_path = home / "x11-launch"
    launcher = home / "clock-launch"
    launcher.write_text(
        '#!/bin/sh\n'
        'test "$1" = "Canvas Clock" && test -z "$OCC_MODEL_TOML" || exit 1\n'
        '/usr/bin/sleep 120 &\n'
        'echo "$! $DISPLAY" > "$HOME/x11-launch"\n'
        'exec /usr/bin/xclock -geometry 640x400+0+0 -update 1\n'
    )
    launcher.chmod(0o700)
    clock = apps / "canvas-clock.desktop"
    desktop(clock, "Canvas Clock", f"{launcher} %c %U")
    desktop(apps / "canvas-dialog.desktop", "Canvas Dialog",
            "/usr/bin/xmessage -geometry 330x148+158+112 -buttons OK:0 -default OK Integration")
    desktop(apps / "canvas-terminal.desktop", "Canvas Terminal", str(launcher), "Terminal=true\n")
    desktop(apps / "org.aikernel.CanvasBus.desktop", "Canvas Bus", str(launcher), "DBusActivatable=true\n")
    desktop(apps / "canvas-nowindow.desktop", "Canvas NoWindow", "/usr/bin/sleep 60")
    for number in range(1, 6):
        desktop(apps / f"limit-{number}.desktop", f"Limit {number}", "/usr/bin/xclock")
    env = {**os.environ, "HOME": str(home), "XDG_DATA_HOME": str(apps.parent),
           "XDG_DATA_DIRS": str(system_apps), "OCC_MODEL_TOML": "/fixture/never-forward"}
    if working:
        reject_stale_registration(clock, server, env)
        assert not marker_path.exists()
    db, screen, endpoint = directory / "sessions.db", directory / "screen.png", directory / "watch.sock"
    sid = subprocess.check_output((FIXTURE, "create", db), env=env, text=True).strip()
    subprocess.run((FIXTURE, "user", db, sid, "X11 compatibility regression"), env=env,
                   check=True, stdout=subprocess.DEVNULL)
    master, slave = os.openpty()
    preview = bridge = None
    output = bytearray()
    proof = Path(target) if (target := os.environ.get("AIK_X11_PROOF")) else None
    try:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(8)
            preview = subprocess.Popen((PREVIEW, screen, FONT, FACE, "--canvas", state,
                                        "--files-root", home, "--x11-host", WORKER, server, endpoint, sid),
                                       stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
            peer, _ = listener.accept()
            with peer:
                bridge = subprocess.Popen((BRIDGE, db), stdin=peer, stdout=subprocess.PIPE,
                                          stderr=subprocess.PIPE, env=env)
        marker = read_until(preview, output, "Recent messages (1)")
        read_until(preview, output, "Graphical frame ready.", marker)

        def press(payload, marker="Graphical frame ready.", seconds=30):
            # The software-emulated bench needs wider anti-hang windows.
            while select.select([preview.stdout], [], [], 0)[0]:
                chunk = os.read(preview.stdout.fileno(), 8192)
                assert chunk
                output.extend(chunk)
            os.write(master, payload)
            return read_until(preview, output, marker, len(output), seconds)

        press(b"\x1b[19~", "Canvas opened.")
        press(b"m", "Application picker opened.")
        if working:
            press(b"\x17", "X11 application visible.")
            before = read_frame(screen)
            assert len(children(preview)) == 1
            deadline = time.monotonic() + 4
            while read_frame(screen) == before and time.monotonic() < deadline:
                time.sleep(0.05)
            after = read_frame(screen)
            assert before != after
            if proof:
                (proof / "native-xclock.png").write_bytes(after)
            press(b"\x1b", "X11 application closed.")
            assert not children(preview)

            press(b"Input Trace")
            press(b"\r", "X11 application visible.")
            for key in (b"Z", b"\x7f", b"\x1b[D", b"\x1b[C", b"\x1b[A", b"\x1b[B",
                        b"\x1b[1~", b"\x1b[4~", b"\x1b[3~", b"\x1b[5~", b"\x1b[6~", b"\x1b[2~"):
                press(key)
            expected = ["Shift_L", "Z", "BackSpace", "Left", "Right", "Up", "Down",
                        "Home", "End", "Delete", "Prior", "Next", "Insert"]
            observed = []
            deadline = time.monotonic() + 4
            while time.monotonic() < deadline:
                events = trace_log.read_text()
                observed = re.findall(r"KeyPress event,[^\n]*\n[^\n]*\n[^\n]*keysym [^,]+, ([^)]+)", events)
                if observed == expected:
                    break
                time.sleep(0.03)
            assert observed == expected, observed
            press(b"\x1b", "X11 application closed.")
            press(b"\x15")
            press(b"Canvas Terminal")
            press(b"\r", "Desktop app needs a terminal.")
            press(b"\x15")
            press(b"Canvas Bus")
            press(b"\r", "Desktop app needs D-Bus activation.")
            assert not children(preview) and not marker_path.exists()
            press(b"\x15")
            press(b"Canvas NoWindow")
            press(b"\r", "X11 application exited.")
            assert not children(preview)
            press(b"\x15")
            press(b"Canvas Dialog")
            press(b"\r", "X11 application visible.")
            if proof:
                (proof / "catalog-dialog.png").write_bytes(read_frame(screen))
            # Enter goes to the real XMessage default button, which exits.
            press(b"\r", "X11 application exited.")
            assert not children(preview)
            press(b"\x15")
            press(b"Canvas Clock")
            press(b"\r", "X11 application visible.")
            if proof:
                (proof / "catalog-clock.png").write_bytes(read_frame(screen))
            sleeper, display = marker_path.read_text().split()
            assert display.startswith(":") and Path(f"/proc/{sleeper}").exists()
            press(b"\x1b", "X11 application closed.")
            deadline = time.monotonic() + 3
            while Path(f"/proc/{sleeper}/stat").exists() and time.monotonic() < deadline:
                time.sleep(0.03)
            assert not children(preview)
            assert not Path(f"/proc/{sleeper}").exists()
            # Selection and search survive close, and the same entry can be pinned.
            press(b"\x07", "Canvas pin preview opened.")
            press(b"\r", "Canvas app pinned.")
            press(b"\t")  # Built-in files
            press(b"\t")  # Registered clock
            press(b"\r", "X11 application visible.")
            running = children(preview)
            assert len(running) == 1
            press(b"\x1b[17~", "X11 application minimized.")
            assert children(preview) == running
            press(b"\x1b[17~", "X11 application restored.")
            press(b"\x1b[18~", "AI workspace opened.")
            press(b"\x1b[19~", "Canvas opened.")
            press(b"d", "Desktop switcher opened.")
            press(b"n", "Canvas created.")
            press(b"m", "Application picker opened.")
            press(b"Canvas Dialog")
            press(b"\r", "X11 application visible.")
            assert len(children(preview)) == 2
            press(b"\r", "X11 application exited.")
            assert children(preview) == running
            press(b"\x1b")
            press(b"\x1b[18~", "Canvas opened.")
            press(b"\x1b[17~", "X11 application restored.")
            assert children(preview) == running
            active_display = marker_path.read_text().split()[1]
            press(b"\x1b[24~", "Application picker opened.")
            press(b"Canvas Dialog")
            press(b"\r", "X11 application visible.")
            both = children(preview)
            dialog_worker, = set(both) - set(running)
            dialog_pid, = [pid for pid in child_ids(dialog_worker)
                           if Path(f"/proc/{pid}/comm").read_text().strip() == "xmessage"]
            dialog_env = Path(f"/proc/{dialog_pid}/environ").read_bytes().split(b"\0")
            dialog_display, = [value.decode().split("=", 1)[1] for value in dialog_env
                               if value.startswith(b"DISPLAY=")]
            assert dialog_display.startswith(":") and dialog_display != active_display
            press(b"\x1b[17~", "X11 application minimized.")
            press(b"\r")
            assert children(preview) == both, "Enter must stay with the foreground clock"
            press(b"\x1b[24~", "Application picker opened.")
            press(b"Canvas Dialog")
            press(b"\r", "X11 application restored.")
            assert children(preview) == both
            press(b"\r", "X11 application exited.")
            assert children(preview) == running
            press(b"\x1b[24~", "Application picker opened.")
            press(b"\x1b")
            press(b"\x1b", "X11 application closed.")
            assert not children(preview)

            for number in range(1, 5):
                press(b"m" if number == 1 else b"\x1b[24~", "Application picker opened.")
                press(f"Limit {number}".encode())
                press(b"\r", "X11 application visible.")
                assert len(children(preview)) == number
            four = children(preview)
            press(b"\x1b[24~", "Application picker opened.")
            press(b"Limit 5")
            press(b"\r", "X11 window limit reached.")
            assert children(preview) == four
            press(b"\x1b")
            press(b"\x1b", "X11 application closed.")
            assert len(children(preview)) == 3
            press(b"\x1b[24~", "Application picker opened.")
            press(b"Limit 5")
            press(b"\r", "X11 application visible.")
            assert len(children(preview)) == 4
            for _ in range(4):
                press(b"\x1b", "X11 application closed.")
            press(b"\x1b")
            assert not children(preview)

            # A suspended application can also exit while another screen is open.
            press(b"m", "Application picker opened.")
            press(b"Canvas Dialog")
            press(b"\r", "X11 application visible.")
            worker, = children(preview)
            press(b"\x1b[19~", "Canvas opened.")
            press(b"f", "File manager opened.")
            begin = len(output)
            os.kill(worker, 15)
            read_until(preview, output, "X11 application exited.", begin)
            assert not children(preview)
            press(b"\x1b", "File manager closed.")
            press(b"\x1b[18~", "Canvas opened.")
            press(b"\x1b[17~")  # The exited app has no restore target.
            assert not children(preview)
            press(b"m", "Application picker opened.")
        else:
            press(b"\x17", "X11 application exited.")
            if proof:
                (proof / "worker-failure-return.png").write_bytes(read_frame(screen))
            assert not children(preview)
        press(b"\x1b")
        press(b"f", "File manager opened.")
        press(b"\x1b", "File manager closed.")
        os.write(master, b"q")
        _, errors = preview.communicate(timeout=5)
        assert preview.returncode == 0 and not errors, (preview.returncode, errors)
    finally:
        os.close(master)
        os.close(slave)
        stop(preview)
        stop(bridge)


def exercise_package(root, occ, base, package):
    repo = Path(__file__).resolve().parents[3]
    upgrade = repo / "factory/usr/local/sbin/aik-upgrade"
    binaries = root / "usr/local/bin"
    for path in (root, root / "usr", root / "usr/local", binaries):
        path.mkdir(mode=0o755)
    shutil.copy2(occ, binaries / "occ")
    shutil.copy2(repo / "user/console/session/aik-console", binaries / "aik-console")
    for name in ("occ", "aik-console"):
        (binaries / name).chmod(0o755)
    env = {**os.environ, "AIK_UPGRADE_ROOT": str(root)}

    def call(*args, code=0):
        done = subprocess.run((upgrade, *args), env=env, capture_output=True, timeout=10)
        assert done.returncode == code, done.stderr.decode("utf-8", "replace")
        return json.loads(done.stdout) if code == 0 else done.stderr

    def install(component, archive):
        return call("install", "userland", "--component", component, archive,
                    hashlib.sha256(archive.read_bytes()).hexdigest())

    assert not call("status", "components", "aik-desktop-x11")["installed"]
    original = install("aik-desktop", base)
    receipt = install("aik-desktop-x11", package)
    assert receipt["installed"] and set(receipt["files"]) == {"aik-x11-compat"}
    worker = root / "usr/local/libexec/aikernel/desktop-x11/aik-x11-compat"
    native, endpoint = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    native.settimeout(12)
    with endpoint:
        process = subprocess.Popen((worker, "clock", SERVER), stdin=endpoint, stdout=endpoint,
                                   stderr=subprocess.PIPE)
    try:
        frame(native)
        assert b"active" in call("uninstall", "component", "aik-desktop-x11", code=1)
        assert call("status", "components", "aik-desktop-x11") == receipt
        native.close()
        _, errors = process.communicate(timeout=6)
        assert process.returncode == 0 and not errors
    finally:
        native.close()
        stop(process)
    assert not call("uninstall", "component", "aik-desktop-x11")["installed"]
    assert call("status", "components") == original and not worker.exists()
    assert (binaries / "aik-console").exists()
    install("aik-desktop-x11", package)
    assert not call("uninstall", "component", "aik-desktop")["installed"]
    assert call("status", "components", "aik-desktop-x11") == receipt
    print("X11 W-7: independent install, live lease refusal, removal, reinstall and retained text console passed")


if __name__ == "__main__":
    assert os.getuid() != 0, "X11 worker runs as a regular account"
    with tempfile.TemporaryDirectory(prefix="aik-x11-test-") as name:
        root = Path(name)
        exercise_worker(root, "clock")
        exercise_worker(root, "message")
        exercise_worker(root, "message", pointer=True)
        exercise_desktop(root / "working", SERVER, True)
        exercise_desktop(root / "failing", Path("/bin/false"), False)
        if len(sys.argv) == 11:
            exercise_package(root / "system", *map(Path, sys.argv[8:11]))
    print("X11: authenticated display, real frames and input, stacked windows, editing keys, focus, canvas isolation, limit and slot reuse passed")
