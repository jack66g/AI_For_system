#!/usr/bin/env python3
"""Exercise Rime preedit, candidate commit and desktop fallback through a PTY."""
import os
from pathlib import Path
import select
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import termios

from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW, Model, history
from test_preview import read_frame, read_until, stop


def run(directory):
    ime = Path(sys.argv[7]).resolve()
    home = directory / "isolated-home"
    home.mkdir()
    canvas = directory / "canvas"
    canvas.mkdir(mode=0o700)
    dictionary = directory / "desktop-dictionary"
    database = directory / "sessions.db"
    config = directory / "model.toml"
    terminal_dictionary = directory / "terminal-dictionary"
    model = Model()
    model.release.set()
    config.write_text(
        '[models.cloud]\nprovider_type="openai_compatible"\nmodel_name="fixture-chat"\n'
        f'base_url="http://127.0.0.1:{model.server.server_port}/v1"\napi_key="fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ,
        "HOME": str(home), "AIK_IME_SCHEMA": "luna_pinyin", "AIK_IME_USERDIR": str(terminal_dictionary),
        "AIK_DESKTOP_IME_USERDIR": str(dictionary), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(directory / "missing-provider.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    sid = seed("create")
    seed("title", sid, "桌面一中文输入联调")
    seed("user", sid, "我们在桌面一试用拼音。")
    seed("answer", sid, "可以从下方的输入框开始。")
    endpoint = directory / "observe.sock"
    screen = directory / "ime.png"
    master, slave = os.openpty()
    initial = termios.tcgetattr(slave)
    preview = bridge = None
    output = bytearray()
    evidence = {}
    try:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(6)
            preview = subprocess.Popen(
                (PREVIEW, screen, FONT, FACE, "--canvas", canvas,
                 "--chat", OCC, database, "--ime", ime, endpoint, sid),
                stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
            )
            peer, _ = listener.accept()
            with peer:
                bridge = subprocess.Popen((BRIDGE, database), stdin=peer, env=env,
                                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        mark = read_until(preview, output, "Pinyin input ready.")
        mark = max(mark, read_until(preview, output, "Recent messages (2)"))
        mark = max(mark, read_until(preview, output, "Workspace overview updated."))
        mark = read_until(preview, output, "Graphical frame ready.", mark)

        # The contract of frame_input.Desktop.keys() (frame_input.py:272-285),
        # for the reason the older test lacked: a terminal may hand one write
        # over in several parts, and the desktop repaints once per read, so
        # the frame line alone does not say the write was all processed;
        # draining the output until it is quiet and then sending a pointer
        # report that moves nothing -- its answer only comes once everything
        # before it is painted -- keeps the engine kill of the mixed draft
        # below from landing between the parts (W7: without these two steps
        # this test went red on `Englishwo fallback` in about 7% of runs).
        where = None

        def press(keys):
            nonlocal mark, where
            while select.select([preview.stdout], [], [], 0)[0]:
                chunk = os.read(preview.stdout.fileno(), 8192)
                if not chunk:
                    raise RuntimeError("Preview exited before receiving keys")
                output.extend(chunk)
            mark = len(output)
            os.write(master, keys)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            while select.select([preview.stdout], [], [], 0.15)[0]:
                chunk = os.read(preview.stdout.fileno(), 8192)
                if not chunk:
                    raise RuntimeError("Preview exited before receiving keys")
                output.extend(chunk)
            mark = len(output)
            if where is None:
                with open(screen, "rb") as frame:
                    width, height = struct.unpack(">II", frame.read(24)[16:24])
                where = (width // 2, height // 2)	# where the preview starts its pointer
            os.write(master, b"\x1b[<%d;%d;%dM" % (35, where[0] + 1, where[1] + 1))
            mark = read_until(preview, output, "Pointer %d,%d:" % where, mark)
            return read_frame(screen)

        press(b"\0")
        candidate = press(b"ni")
        evidence["01-first-page.png"] = candidate
        next_page = press(b"=")
        evidence["02-next-page.png"] = next_page
        assert next_page != candidate
        candidate = press(b"-")
        assert candidate != next_page
        press(b"\x1b")
        evidence["03-composition.png"] = press(b"nihaox\x7f")
        start = len(output)
        evidence["03-notification-drawer.png"] = press(b"\x1b[20~")
        assert b"Notification drawer opened." in output[start:]
        press(b"\t")
        press(b"\x1b")
        assert b"Notification drawer closed." in output[start:]
        assert not model.calls and len(history(database, sid)) == 2
        evidence["03-settings-over-composition.png"] = press(b"\x1b[21~")
        press(b"\t")
        press(b"\x1b")
        assert not model.calls and len(history(database, sid)) == 2
        press(b"\x1b[19~")
        assert b"Canvas opened." in output
        press(b"\x1b[18~")
        assert b"AI workspace opened." in output
        assert not model.calls
        evidence["04-committed-draft.png"] = press(b"\r")
        assert evidence["04-committed-draft.png"] != evidence["03-composition.png"]
        assert not model.calls and len(history(database, sid)) == 2
        press(b"\0 AI")
        os.write(master, b"\n")
        mark = read_until(preview, output, "Chat turn saved.", mark)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        evidence["05-saved-history.png"] = read_frame(screen)
        assert "你好 AI" in history(database, sid)[2][1]
        assert any(item["role"] == "user" and "你好 AI" in item["content"]
                   for item in model.calls[0]["messages"])

        press(b"iEnglish")
        press(b"\0wo")
        children = Path(f"/proc/{preview.pid}/task/{preview.pid}/children").read_text().split()
        assert len(children) == 1
        assert b"--desktop" in Path(f"/proc/{children[0]}/cmdline").read_bytes()
        os.kill(int(children[0]), signal.SIGKILL)
        mark = read_until(preview, output, "Pinyin input unavailable.", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        evidence["06-direct-fallback.png"] = read_frame(screen)
        assert len(model.calls) == 1
        os.write(master, b" fallback\n")
        mark = read_until(preview, output, "Chat turn saved.", mark)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert "English fallback" in history(database, sid)[4][1]
        assert len(model.calls) == 2 and not terminal_dictionary.exists()
        assert dictionary.stat().st_mode & 0o777 == 0o700
        os.write(master, b"q")
        _, error = preview.communicate(timeout=6)
        assert preview.returncode == 0 and not error, (preview.returncode, error)
        assert termios.tcgetattr(slave) == initial
        _, bridge_error = bridge.communicate(timeout=6)
        assert bridge.returncode == 0, (bridge.returncode, bridge_error)
    finally:
        if target := os.environ.get("AIK_DESKTOP_PROOF"):
            for name, image in evidence.items():
                (Path(target) / name).write_bytes(image)
        os.close(master)
        os.close(slave)
        stop(preview)
        stop(bridge)
        model.close()
    print("Desktop IME: preedit, paging, commit before send, mixed draft, loss fallback, readback and tty passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-ime-") as name:
        run(Path(name))
