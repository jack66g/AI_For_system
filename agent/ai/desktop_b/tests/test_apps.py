#!/usr/bin/env python3
"""Exercise the native Applications picker with isolated desktop registrations."""
from contextlib import contextmanager
from pathlib import Path
import os
import select
import socket
import sqlite3
import struct
import subprocess
import tempfile
import termios
import time
import zlib

from test_preview import BRIDGE, FACE, FIXTURE, FONT, PREVIEW, read_frame, read_until, stop


def write_icon(path):
    def chunk(key, data):
        return struct.pack(">I", len(data)) + key + data + struct.pack(">I", zlib.crc32(key + data))

    path.parent.mkdir(parents=True, exist_ok=True)
    header = struct.pack(">IIBBBBB", 48, 48, 8, 6, 0, 0, 0)
    row = b"\0" + b"\x6b\x9b\xf4\xff" * 48
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                     chunk(b"IDAT", zlib.compress(row * 48)) + chunk(b"IEND", b""))


def desktop(path, name, command="/bin/true", extra=""):
    path.write_text(f"[Desktop Entry]\nType=Application\nName={name}\nExec={command}\n"
                    f"Icon=aik-test-icon\n{extra}", encoding="utf-8")


@contextmanager
def x_server(temp, executable):
    display = next(f":{i}" for i in range(198, 247) if not Path(f"/tmp/.X11-unix/X{i}").exists()
                   and not Path(f"/tmp/.X{i}-lock").exists())
    authority = temp / "Xauthority"
    authority.touch(mode=0o600)
    # xauth consumes a one-off local fixture cookie on stdin, outside logs.
    subprocess.run(("xauth", "-q", "-f", authority),
                   input=f"add {display} . {os.urandom(16).hex()}\n".encode(), check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    env = {**os.environ, "DISPLAY": display, "XAUTHORITY": str(authority)}
    server = subprocess.Popen((executable, display, "-screen", "0", "800x600x24",
                               "-nolisten", "tcp", "-auth", authority),
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, env=env)
    try:
        wait_for(lambda: subprocess.run(
            ("xwininfo", "-root"), env=env, stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL).returncode == 0)
        yield {"DISPLAY": display, "XAUTHORITY": str(authority)}
    finally:
        if server.poll() is None:
            server.terminate()
            try:
                server.communicate(timeout=5)
            except subprocess.TimeoutExpired:
                stop(server)


def wait_for(predicate):
    for _ in range(80):
        if predicate():
            return
        time.sleep(0.075)
    raise AssertionError("Application or display did not become available")


def run(root):
    home, state, data, system = (root / n for n in ("home", "canvas", "data", "system-data"))
    for directory in (home, state, data, system):
        directory.mkdir(mode=0o700)
    (home / "Personal documents").mkdir()
    folder = data / "applications"
    folder.mkdir()
    desktop(folder / "aik-clock.desktop", "Analog Clock",
            'xclock -title "AIKernel isolated clock"')
    desktop(folder / "aik-terminal.desktop", "Console Tool", extra="Terminal=true\n")
    desktop(folder / "aik-hidden.desktop", "Never list hidden", extra="NoDisplay=true\n")
    desktop(folder / "aik-other.desktop", "Never list desktop-specific", extra="OnlyShowIn=OtherShell;\n")
    desktop(folder / "aik-removed.desktop", "Never list disabled", extra="Hidden=true\n")
    desktop(folder / "aik-bus.desktop", "Bus Activated", extra="DBusActivatable=true\n")
    desktop(folder / "aik-stale.desktop", "Stale Registration")
    for n in range(12):
        desktop(folder / f"aik-extra-{n:02}.desktop", f"Index Item {n:02}")
    write_icon(data / "icons/hicolor/48x48/apps/aik-test-icon.png")
    receipt = data / "receipt.txt"
    probe = root / "probe"
    probe.write_text("#!/usr/bin/python3\nimport os\nfrom pathlib import Path\n"
                     "expected = Path(os.environ['XDG_DATA_HOME']) / 'receipt.txt'\n"
                     "forbidden = ('OCC_MODEL_TOML', 'AIK_API_KEY', 'DBUS_SESSION_BUS_ADDRESS', 'PYTHONPATH')\n"
                     "assert os.environ.get('PATH') == '/usr/local/bin:/usr/bin:/bin'\n"
                     "expected.write_text('clean' if not any(k in os.environ for k in forbidden) else 'leak')\n")
    probe.chmod(0o700)
    desktop(folder / "aik-receipt.desktop", "Environment Probe", str(probe))

    env = {**os.environ, "HOME": str(home), "XDG_DATA_HOME": str(data), "XDG_DATA_DIRS": str(system),
           "XDG_CURRENT_DESKTOP": "AIKernel", "LC_ALL": "C.UTF-8",
           "OCC_MODEL_TOML": "/fixture/not-a-real-model", "AIK_API_KEY": "fixture-only"}
    env.pop("DISPLAY", None)
    env.pop("XAUTHORITY", None)
    database = root / "sessions.db"
    sid = subprocess.check_output((FIXTURE, "create", database), env=env, text=True).strip()
    subprocess.run((FIXTURE, "user", database, sid, "保持原会话。"), env=env, check=True,
                   stdout=subprocess.DEVNULL)
    frames = {}

    def canvas_rows(canvas_id=1):
        connection = sqlite3.connect(state / "workspaces.db")
        try:
            return connection.execute(
                "SELECT c.head, l.body FROM canvas c JOIN revision r ON c.id=r.canvas_id AND c.head=r.number"
                " JOIN layout l ON l.hash=r.hash WHERE c.id=?", (canvas_id,)
            ).fetchone()
        finally:
            connection.close()

    @contextmanager
    def seat(name, display=None, app_picker=True):
        endpoint = root / (name + ".sock")
        screen = root / (name + ".png")
        master, slave = os.openpty()
        original = termios.tcgetattr(slave)
        preview = bridge = None
        output = bytearray()
        try:
            with socket.socket(socket.AF_UNIX) as listener:
                listener.bind(str(endpoint))
                listener.listen(1)
                listener.settimeout(7)
                preview = subprocess.Popen(
                    (PREVIEW, screen, FONT, FACE, "--canvas", state, "--files-root", home, endpoint, sid),
                    env={**env, **(display or {})}, stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                )
                peer, _ = listener.accept()
                with peer:
                    bridge = subprocess.Popen((BRIDGE, database), env=env, stdin=peer,
                                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            mark = read_until(preview, output, "Recent messages (1)")
            read_until(preview, output, "Graphical frame ready.", mark)

            def send(keys, *markers, proof=None, quiet_launch=False):
                while select.select([preview.stdout], [], [], 0)[0]:
                    chunk = os.read(preview.stdout.fileno(), 8192)
                    assert chunk, preview.poll()
                    output.extend(chunk)
                start = len(output)
                os.write(master, keys)
                for marker in markers:
                    start = read_until(preview, output, marker, start)
                read_until(preview, output, "Graphical frame ready.", start)
                if quiet_launch:
                    assert b"Desktop app " not in output[start:]
                frame = read_frame(screen)
                if proof:
                    frames[proof + ".png"] = frame
                return frame

            send(b"d", "Desktop switcher opened.")
            send(b"1", "Canvas opened.")
            if app_picker:
                send(b"m", "Application picker opened.", proof=f"{name}-01-picker")
            yield send
            os.write(master, b"q")
            _, stderr = preview.communicate(timeout=7)
            assert preview.returncode == 0 and not stderr, (preview.returncode, stderr)
            assert termios.tcgetattr(slave) == original
            bridge.communicate(timeout=6)
            assert bridge.returncode == 0
        finally:
            os.close(master)
            os.close(slave)
            stop(preview)
            stop(bridge)

    try:
        with seat("no-display") as key:
            assert key(b"\x0e", proof="no-display-02-next-page") != frames["no-display-01-picker.png"]
            assert key(b"\x10") != frames["no-display-02-next-page.png"]
            first_tile = key(b"\x1b[D")
            assert key(b"\x1b[C", proof="no-display-arrow-selection") != first_tile
            key(b"analog")
            key(b"\r", "Desktop app needs an X11 session.", proof="no-display-03-prerequisite")
            key(b"\x15console")
            key(b"\r", "Desktop app needs a terminal.")
            key(b"\x15Never list", proof="no-display-04-empty")
            key(b"\r", quiet_launch=True)
            assert not receipt.exists()
            key(b"\x15" + "文件".encode())
            key(b"\r", "File manager opened.")
            key(b"\x1b", proof="no-display-returned-search")
            key(b"\r", "File manager opened.")
            key(b"\x1b")
            head, original_layout = canvas_rows()
            assert head == 1 and "aik-clock.desktop" not in original_layout
            key(b"\x15analog")
            key(b"\x07", "Canvas pin preview opened.", proof="pin-01-preview")
            assert canvas_rows() == (1, original_layout)
            key(b"\x1b")
            key(b"\x07", "Canvas pin preview opened.")
            with (folder / "aik-clock.desktop").open("a") as entry:
                entry.write("# registration changed during preview\n")
            key(b"\r", "Canvas pin registration changed.")
            assert canvas_rows() == (1, original_layout)
            key(b"\x1b")
            key(b"\x12")
            key(b"\x07", "Canvas pin preview opened.")
            key(b"\r", "Canvas app pinned.", proof="pin-02-applied")
            head, saved = canvas_rows()
            assert head == 2 and saved.count("aik-clock.desktop") == 1
            key(b"m", "Application picker opened.")
            key(b"analog")
            key(b"\x07", "Canvas app already pinned.")
            assert canvas_rows() == (2, saved)
            key(b"\x1b")
            key(b"d", "Desktop switcher opened.")
            key(b"n", "Canvas created.")
            assert canvas_rows(2)[0] == 1 and "aik-clock.desktop" not in canvas_rows(2)[1]
            key(b"m", "Application picker opened.")
            key(b"analog")
            key(b"\x07", "Canvas pin preview opened.")
            key(b"\r", "Canvas app pinned.")
            assert canvas_rows() == (2, saved)
            assert canvas_rows(2)[0] == 2 and "aik-clock.desktop" in canvas_rows(2)[1]
        with seat("missing-file-root", app_picker=False) as key:
            path = home.with_name("temporarily-unavailable")
            home.rename(path)
            try:
                key(b"f", "File manager could not open the directory.", proof="file-unavailable")
            finally:
                path.rename(home)
            key(b"f", "File manager opened.")
            key(b"\x1b")
        if x_binary := os.environ.get("AIK_TEST_XVFB"):
            with x_server(root, x_binary) as display:
                def clock_count():
                    return subprocess.check_output(
                        ("xwininfo", "-root", "-tree"), env={**env, **display}).count(b"AIKernel isolated clock")

                with seat("local-x11", display) as key:
                    key(b"analog")
                    key(b"\r", "Desktop app launch dispatched.", proof="local-x11-02-dispatch")
                    wait_for(lambda: clock_count() >= 1)
                    key(b"\x15bus act")
                    key(b"\r", "Desktop app needs D-Bus activation.")
                    key(b"\x15environment")
                    key(b"\r", "Desktop app launch dispatched.")
                    wait_for(receipt.exists)
                    assert receipt.read_text() == "clean"
                    key(b"\x15stale")
                    with (folder / "aik-stale.desktop").open("a") as entry:
                        entry.write("# changed during review\n")
                    key(b"\r", "Desktop app entry changed.")
                    key(b"\x1b")
                assert clock_count() == 1
                with seat("pinned-app", display, app_picker=False) as key:
                    assert canvas_rows()[1].count("aik-clock.desktop") == 1
                    key(b"\t\t\r", "Desktop app launch dispatched.", proof="pin-03-reopened")
                    wait_for(lambda: clock_count() == 2)
                    clock_file = folder / "aik-clock.desktop"
                    parked = folder / "aik-clock.disabled"
                    clock_file.rename(parked)
                    key(b"\r", "Desktop app entry changed.")
                    key(b"\r", "Pinned application unavailable.", proof="pin-04-unregistered")
                    assert canvas_rows()[0] == 2
                    parked.rename(clock_file)
                    key(b"r")
                    key(b"\t\t\r", "Desktop app launch dispatched.")
                    wait_for(lambda: clock_count() == 3)
                    key(b"u", "Canvas shortcut removed.")
                    assert canvas_rows() == (3, original_layout)
                    assert canvas_rows(2)[0] == 2 and "aik-clock.desktop" in canvas_rows(2)[1]
                    assert clock_count() == 3
                    key(b"h")
                    key(b"2", "Canvas revision preview.")
                    key(b"\r", "Canvas version committed.", proof="pin-05-rollback")
                    assert canvas_rows() == (4, saved)
                    assert canvas_rows(2)[0] == 2 and "aik-clock.desktop" in canvas_rows(2)[1]
                if output := os.environ.get("AIK_APP_PROOF"):
                    tree = subprocess.check_output(("xwininfo", "-root", "-tree"), env={**env, **display})
                    (Path(output) / "xclock-window-tree.txt").write_bytes(tree)
            print("Application launch: real Xclock window, cleaned environment, stale-entry refusal and D-Bus boundary passed.")
    finally:
        if output := os.environ.get("AIK_APP_PROOF"):
            for name, frame in frames.items():
                (Path(output) / name).write_bytes(frame)

    print("Applications picker: installed entries, search, pagination, display boundary, files and tty passed.")
    print("Application pin: preview, cancel, apply, duplicate, restart, missing entry, reinstall and rollback passed.")


with tempfile.TemporaryDirectory(prefix="aik-desktop-apps-") as directory:
    run(Path(directory))
