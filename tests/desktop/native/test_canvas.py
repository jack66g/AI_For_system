#!/usr/bin/env python3
"""Verify the graphical canvas keys, persistent SQL state and AI workspace return."""
from contextlib import closing
from pathlib import Path
import os
import select
import socket
import sqlite3
import subprocess
import tempfile
import termios
import time

from test_preview import BRIDGE, FACE, FIXTURE, FONT, PREVIEW, read_frame, read_until, stop


def run(root):
    home = root / "home"
    state = root / "canvas"
    for directory in (home, state):
        directory.mkdir(mode=0o700)
    (home / "项目" / "资料" / "归档").mkdir(parents=True)
    env = {**os.environ, "HOME": str(home)}
    db = root / "sessions.db"
    screen = root / "screen.png"
    frames = {}

    def seed(*args):
        command, *args = args
        return subprocess.check_output((FIXTURE, command, db, *args), env=env, text=True).strip()

    def query(sql, *params):
        with closing(sqlite3.connect(state / "workspaces.db")) as connection:
            return connection.execute(sql, params).fetchall()

    def catalog():
        return query("SELECT id,title,head FROM canvas ORDER BY id")

    def hashes(canvas):
        return [row[0] for row in query("SELECT hash FROM revision WHERE canvas_id=? ORDER BY number", canvas)]

    sid = seed("create")
    seed("title", sid, "继续刚才的工作")
    seed("user", sid, "请保留我的会话。")
    seed("answer", sid, "可以从画布切回来继续。")
    task = seed("task", sid, "固定测试任务")

    for boot in ("first", "reopen"):
        output = bytearray()
        master, slave = os.openpty()
        original = termios.tcgetattr(slave)
        preview = bridge = None
        endpoint = root / (boot + ".sock")
        try:
            with socket.socket(socket.AF_UNIX) as listener:
                listener.bind(str(endpoint))
                listener.listen(1)
                listener.settimeout(6)
                preview = subprocess.Popen(
                    (PREVIEW, screen, FONT, FACE, "--canvas", state, "--files-root", home, endpoint, sid),
                    env=env,
                    stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                )
                peer, _ = listener.accept()
                with peer:
                    bridge = subprocess.Popen((BRIDGE, db), env=env, stdin=peer,
                                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            mark = max(read_until(preview, output, "Recent messages (2)"),
                       read_until(preview, output, "Workspace overview updated."))
            read_until(preview, output, "Graphical frame ready.", mark)
            ai_root = read_frame(screen)

            def press(keys, marker=None, proof=None):
                while select.select([preview.stdout], [], [], 0)[0]:
                    chunk = os.read(preview.stdout.fileno(), 8192)
                    assert chunk, preview.poll()
                    output.extend(chunk)
                index = len(output)
                os.write(master, keys)
                if marker:
                    index = read_until(preview, output, marker, index)
                read_until(preview, output, "Graphical frame ready.", index)
                frame = read_frame(screen)
                if proof:
                    frames[proof + ".png"] = frame
                return frame

            press(b"s")
            prefs = press(b"3", proof=boot + "-edge-settings")
            if boot == "first":
                assert query("SELECT items FROM edge_settings") == []
                tasks_off = press(b"t", "AI edge preferences saved.", "first-edge-task-hidden")
                assert tasks_off != prefs and query("SELECT items FROM edge_settings") == [(2,)]
                all_off = press(b"c", "AI edge preferences saved.", "first-edge-content-hidden")
                assert all_off != tasks_off and query("SELECT items FROM edge_settings") == [(0,)]
                press(b"c", "AI edge preferences saved.")
                press(b"p", "AI edge task pinned.", "first-edge-pinned")
                press(b"k", "AI edge shortcut saved: F1.")
                press(b"k", "AI edge shortcut saved: F2.", "first-edge-key")
            assert query("SELECT hotkey FROM edge_settings") == [(2,)]
            assert query("SELECT items FROM edge_settings") == [(2,)]
            assert query("SELECT sid,task_id FROM edge_target") == [(sid, task)]
            if boot == "reopen":
                press(b"p", "AI edge task unpinned.")
                assert query("SELECT sid,task_id FROM edge_target") == []
            press(b"\x1b")

            tucked = press(b"\x1b[[B", "AI workspace tucked away.", boot + "-edge-peek")
            assert tucked != ai_root
            if boot == "reopen":
                assert query("SELECT last_canvas FROM settings") == [(3,)]
            expanded = press(b"\x1b[[E", "AI edge panel opened.", boot + "-edge-panel")
            assert expanded != tucked
            press(b"\x1b[15~", "AI edge panel closed.")
            press(b"\x1b[97;10u", "AI workspace restored.", boot + "-edge-restored")

            if boot == "first":
                # The two parts of a terminal escape can arrive in separate reads.
                os.write(master, b"\x1b[")
                time.sleep(0.01)
                press(b"19~", "Canvas opened.")
                press(b"\x1b[18~", "AI workspace opened.")
            assert press(b"d", proof=boot + "-01-switcher") != ai_root
            if boot == "first":
                assert catalog() == [(1, "超级画布", 1)]
                press(b"n", "Canvas created.")
                press(b"t")
                press(b"\x15" + "工作画布".encode() + b"\r", "Canvas opened.")
                assert catalog()[1] == (2, "工作画布", 1)
                press(b"d", "Desktop switcher opened.")
                press(b"h", "Canvas order saved.")
                assert query("SELECT canvas_id FROM canvas_rank ORDER BY position") == [(2,), (1,)]
                press(b"1", "Canvas opened.")
                assert query("SELECT last_canvas FROM settings") == [(2,)]
                press(b"d", "Desktop switcher opened.")
                press(b"l", "Canvas order saved.")
                assert query("SELECT canvas_id FROM canvas_rank ORDER BY position") == [(1,), (2,)]
                press(b"2", "Canvas opened.")
                press(b"f", "File manager opened.")
                press(b"d", "Desktop switcher opened.")
                press(b"w")
                press(b"\x1b[D")
                press(b"\r", "Window moved across canvases.")
                press(b"1", "Canvas opened.")
                press(b"\x1b", "File manager closed.")
                press(b"d", "Desktop switcher opened.")
                press(b"2", "Canvas opened.")
                original_catalog = catalog()
                press(b"\x1b[15~", "AI edge panel opened.")
                press(b"\x1b[15~", "AI edge panel closed.")
                press(b"f", "File manager opened.")
                press(b"\x1bOQ", "AI workspace restored.")
                press(b"\x1b[12~", "AI workspace tucked away.")
                for _ in range(3):
                    press(b"\r", "File manager entered a folder.")
                press(b"-", "File manager minimized.", "first-window-dock")
                press(b"f", "File manager restored.", "first-window-restored")
                press(b"\x1b[18~", "Canvas opened.")
                press(b"f", "File manager opened.")
                press(b"\r", "File manager entered a folder.")
                press(b"\x1b[19~", "Canvas opened.")
                press(b"f", "File manager restored.")
                start = len(output)
                press(b"\r")
                assert b"File manager entered a folder." not in output[start:]
                press(b"\x1b", "File manager closed.")
                press(b"\x1b[18~", "Canvas opened.")
                press(b"f", "File manager restored.")
                press(b"\r", "File manager entered a folder.")
                press(b"\x1b", "File manager closed.")
                press(b"\x1b[19~", "Canvas opened.")
                press(b"f", "File manager opened.")
                press(b"\r", "File manager entered a folder.")
                press(b"\x1b", "File manager closed.")
                assert catalog() == original_catalog
                press(b"l", "Canvas layout preview.", "first-02-work-preview")
                assert catalog()[1][2] == 1
                press(b"\r", "Canvas version committed.", "first-03-work-applied")
                press(b"l", "Canvas layout preview.")
                press(b"3", "Canvas layout preview.", "first-04-focus-preview")
                press(b"\r", "Canvas version committed.")
                work, focus = hashes(2)[1:]
                assert work != focus
                press(b"h", proof="first-05-history")
                press(b"2", "Canvas revision preview.")
                press(b"n", "Canvas created.")
                assert hashes(3) == [work]
                assert query("SELECT source_id,source_revision FROM revision WHERE canvas_id=3") == [(2, 2)]
                press(b"d")
                press(b"2", "Canvas opened.")
                press(b"h")
                press(b"2", "Canvas revision preview.")
                press(b"\r", "Canvas version committed.")
                assert hashes(2)[3] == work
                press(b"h")
                press(b"f", "Canvas layout preview.", "first-06-reset-preview")
                press(b"\r", "Canvas version committed.")
                assert hashes(2)[4:] == hashes(1) and hashes(3) == [work]
                press(b"d")
                press(b"3", "Canvas opened.", "first-07-independent-copy")
                assert query("SELECT last_canvas FROM settings") == [(3,)]
            else:
                assert catalog() == [(1, "超级画布", 1), (2, "工作画布", 5), (3, "画布 3", 1)]
                assert query("SELECT last_canvas FROM settings") == [(3,)]
                press(b"r", "Canvas opened.", "reopen-02-latest")
                press(b"d", "Desktop switcher opened.")
                press(b"\x1b", "Desktop switcher closed.")
                assert query("SELECT last_canvas FROM settings") == [(3,)]
                press(b"h", proof="reopen-03-copy-history")
                assert len(hashes(2)) == 5 and len(hashes(3)) == 1
            assert press(b"a", proof=boot + "-08-return-ai") != frames[boot + "-01-switcher.png"]
            with closing(sqlite3.connect(db)) as sessions:
                assert sessions.execute("SELECT title FROM occ_session WHERE id=?", (sid,)).fetchone() == ("继续刚才的工作",)
            assert query("SELECT last_canvas FROM settings") == [(3,)]
            os.write(master, b"q")
            _, err = preview.communicate(timeout=6)
            assert preview.returncode == 0 and not err, (preview.returncode, err)
            assert termios.tcgetattr(slave) == original
            _, bridge_error = bridge.communicate(timeout=6)
            assert bridge.returncode == 0, (bridge.returncode, bridge_error)
        finally:
            if target := os.environ.get("AIK_CANVAS_PROOF"):
                for name, image in frames.items():
                    (Path(target) / name).write_bytes(image)
            os.close(master)
            os.close(slave)
            stop(preview)
            stop(bridge)

    print("Canvas desktop: native window lifetime, independent canvas state, preview, copy, restore, reset, restart and tty passed.")


with tempfile.TemporaryDirectory(prefix="aik-canvas-") as temp:
    run(Path(temp))
