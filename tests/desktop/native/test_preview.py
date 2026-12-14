#!/usr/bin/env python3
"""Exercise the same socket and C render path that the graphical shell uses."""
from pathlib import Path
import json
import os
import select
import socket
import sqlite3
import struct
import subprocess
import sys
import tempfile
import time

# The language of the desktop under test (AIK_TEST_LANG) is switched by the
# import of the fixture; this suite starts its previews itself.
import frame_input

PREVIEW, BRIDGE, FIXTURE, FONT = [Path(value).resolve() for value in sys.argv[1:5]]
FACE = sys.argv[5]
PNG_HEADER = b"\x89PNG\r\n\x1a\n"


def read_until(process, output, target, start=0, seconds=8):
    wanted = target.encode("utf-8")
    # The wait window is an anti-hang guard, not a speed assertion.
    end = time.monotonic() + seconds
    while True:
        found = output.find(wanted, start)
        if found >= 0:
            return found + len(wanted)
        ready, _, _ = select.select([process.stdout], [], [], max(0, end - time.monotonic()))
        if not ready:
            raise TimeoutError(f"Missing {target!r}\n{output.decode('utf-8', 'replace')}")
        chunk = os.read(process.stdout.fileno(), 8192)
        if not chunk:
            raise RuntimeError(f"Preview exited while waiting for {target!r}")
        output.extend(chunk)


def read_frame(path):
    frame = path.read_bytes()
    assert frame.startswith(PNG_HEADER)
    assert frame[12:16] == b"IHDR"
    assert struct.unpack(">II", frame[16:24]) == (1440, 900)
    assert frame[24:26] == b"\x08\x02"  # 8-bit RGB
    return frame


def stop(child):
    if child and child.poll() is None:
        child.kill()
        child.communicate(timeout=4)


def run(root):
    database = root / "sessions.db"
    home = root / "home"
    home.mkdir(mode=0o700)
    env = {**os.environ, "HOME": str(home)}

    def fixture(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    session = fixture("create")
    with sqlite3.connect(database) as writer:
        writer.execute("UPDATE occ_session SET title=? WHERE id=?",
                       ("AI 操作台布局讨论", session))
    messages = (
        ("user", "启用图形桌面后，我想直接继续原来的会话。"),
        ("answer", "会话继续保存在 AIKernel 核心，操作台会读取同一个会话。"),
        ("user", "旧消息也能从操作台里翻回来吗？"),
        ("answer", "可以按页看历史，同时保留对当前状态的观察。"),
        ("user", "我想在右侧一起看到会话状态和 Agent 进度。"),
        ("answer", "右侧显示实时状态，左边列出任务。你在翻历史时，状态仍会更新。"),
        ("user", "图形桌面按需启用，原来的文字控制台保留。"),
        ("answer", "已记录。接下来先验收只读操作台，再接入可编辑画布。"),
    )
    for role, text in messages:
        fixture(role, session, text)
    live = fixture("task", session, "绘制操作台布局")
    done = fixture("task", session, "校验会话历史分页")
    fixture("dispatch", done)
    fixture("review", done)
    fixture("done", done)
    fixture("task", session, "验证组件卸载回退")
    for number in range(5):
        fixture("task", session, f"读取真实任务 {number}")

    endpoint = root / "observe.sock"
    screen = root / "screen.png"
    master, slave = os.openpty()
    preview = bridge = peer = None
    output = bytearray()
    frames = {}
    try:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(4)
            preview = subprocess.Popen(
                (PREVIEW, screen, FONT, FACE, endpoint, session), stdin=slave,
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
            )
            peer, _ = listener.accept()
            bridge = subprocess.Popen((BRIDGE, database), stdin=peer,
                                      stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                      env=env)
        os.close(slave)
        slave = -1

        mark = read_until(preview, output, "Recent messages (4)")
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert "启用图形桌面后".encode() not in output[:mark]
        frames["01-workspace.png"] = read_frame(screen)

        def press(key, start):
            os.write(master, key + b"\r")
            return read_until(preview, output, "Graphical frame ready.", start)

        for _ in range(5):
            mark = press(b"j", mark)
        frames["02-task-page.png"] = read_frame(screen)
        assert frames["02-task-page.png"] != frames["01-workspace.png"]
        mark = press(b"s", mark)
        frames["03-settings.png"] = read_frame(screen)
        assert frames["03-settings.png"] != frames["02-task-page.png"]
        mark = press(b"s", mark)
        assert read_frame(screen) != frames["03-settings.png"]
        mark = press(b"n", mark)
        frames["04-notices.png"] = read_frame(screen)
        assert frames["04-notices.png"] != frames["01-workspace.png"]
        mark = press(b"n", mark)
        mark = press(b"c", mark)
        frames["05-history.png"] = read_frame(screen)
        output.extend("操作 > P + 回车\n".encode())
        os.write(master, b"p\r")
        mark = read_until(preview, output, "Older messages (4)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert "启用图形桌面后".encode() in output
        frames["06-older.png"] = read_frame(screen)

        output.extend("台架 > 会话开始运行，任务派发\n".encode())
        fixture("running", session)
        mark = read_until(preview, output, "Session status: running", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        fixture("dispatch", live)
        mark = read_until(preview, output, "Agent task: dispatched", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        frames["07-live.png"] = read_frame(screen)
        mark = press(b"n", mark)
        mark = press(b"1", mark)
        mark = press(b"c", mark)

        fixture("user", session, "先验收这一版的会话和状态，再做画布。")
        output.extend("操作 > R + 回车\n".encode())
        os.write(master, b"r\r")
        mark = read_until(preview, output, "先验收这一版的会话和状态", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        frames["08-refreshed.png"] = read_frame(screen)

        assert len(set(frames.values())) == len(frames) == 8
        assert b"fixture-reasoning-hidden" not in output
        peer.shutdown(socket.SHUT_WR)
        rest, err = preview.communicate(timeout=4)
        output.extend(rest)
        assert preview.returncode == 0 and not err, (preview.returncode, err)
        assert read_frame(screen) != frames["08-refreshed.png"]
        _, err = bridge.communicate(timeout=4)
        assert bridge.returncode == 0 and not err, (bridge.returncode, err)
        assert not list(home.iterdir())
    finally:
        if peer is not None:
            peer.close()
        os.close(master)
        if slave >= 0:
            os.close(slave)
        stop(preview)
        stop(bridge)

    if proof := os.environ.get("AIK_DESKTOP_PROOF"):
        destination = Path(proof)
        for name, data in frames.items():
            (destination / name).write_bytes(data)
        (destination / "preview.log").write_bytes(output)
    print("Graphical preview: workspace, settings, activity, history, live updates and paging passed (8 frames)")


def run_overview(root):
    database = root / "sessions.db"
    canvas = root / "canvas"
    canvas.mkdir(mode=0o700)
    env = {**os.environ, "HOME": str(root)}

    def fixture(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    primary = fixture("create")
    secondary = fixture("create")
    fixture("title", primary, "本地会话")
    fixture("title", secondary, "后台会话")
    fixture("task", primary, "会话一任务")
    source = fixture("task", secondary, "从通知定位的任务")
    fixture("user", primary, "本地可见历史")
    fixture("user", secondary, "后台可见历史")
    screen = root / "screen.png"
    endpoint = root / "observe.sock"
    master, slave = os.openpty()
    workers = []
    preview = None
    output = bytearray()

    def accept_worker(listener):
        peer, _ = listener.accept()
        with peer:
            child = subprocess.Popen((BRIDGE, database), stdin=peer, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, env=env)
        workers.append(child)

    def press(key):
        os.write(master, key + b"\r")

    try:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(2)
            listener.settimeout(5)
            preview = subprocess.Popen((PREVIEW, screen, FONT, FACE, "--canvas", canvas, endpoint, primary),
                                       stdin=slave, stdout=subprocess.PIPE,
                                       stderr=subprocess.PIPE, env=env)
            accept_worker(listener)
            mark = max(read_until(preview, output, "Recent messages (1)"),
                       read_until(preview, output, "Workspace overview updated."))
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"z")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            starting = read_frame(screen)
            sample_deadline = time.monotonic() + 4
            while read_frame(screen) == starting and time.monotonic() < sample_deadline:
                time.sleep(0.05)
            assert read_frame(screen) != starting, "opened system panel should redraw without an OCC event"
            os.write(master, b"\x1b")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            starting = read_frame(screen)
            press(b"v")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            frame_deadline = time.monotonic() + 4
            while read_frame(screen) == starting and time.monotonic() < frame_deadline:
                time.sleep(0.05)
            assert read_frame(screen) != starting

            # Whole-session pin and quiet preferences share the private canvas state.
            press(b"z")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"3")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"j")
            mark = read_until(preview, output, "AI edge session pinned.", mark)
            mark = read_until(preview, output, "AI pinned session updated.", mark)
            original = read_frame(screen)
            press(b"u")
            mark = read_until(preview, output, "AI edge notifications only.", mark)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            quiet = read_frame(screen)
            assert quiet != original
            with sqlite3.connect(canvas / "workspaces.db") as settings:
                assert settings.execute("SELECT quiet FROM edge_behavior").fetchone() == (1,)
                assert settings.execute("SELECT sid,task_id FROM edge_target").fetchone() == (primary, "")
            if proof := os.environ.get("AIK_DESKTOP_PROOF"):
                (Path(proof) / "edge-session-pin.png").write_bytes(original)
                (Path(proof) / "edge-quiet.png").write_bytes(quiet)
            os.write(master, b"\x1b")
            mark = read_until(preview, output, "Graphical frame ready.", mark)

            fixture("dispatch", source)
            mark = read_until(preview, output, "Workspace overview updated.", mark)
            fixture("task", secondary, "较新的同会话任务")
            mark = read_until(preview, output, "Workspace overview updated.", mark)
            press(b"n")
            mark = read_until(preview, output, "Notification drawer opened.", mark)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            drawer_frame = read_frame(screen)
            os.write(master, b"\x1b")
            mark = read_until(preview, output, "Notification drawer closed.", mark)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            assert read_frame(screen) != drawer_frame
            if proof := os.environ.get("AIK_DESKTOP_PROOF"):
                (Path(proof) / "task-notification.png").write_bytes(drawer_frame)
            os.write(master, b"\x1b[19~")
            mark = read_until(preview, output, "Canvas opened.", mark)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"n")
            mark = read_until(preview, output, "Notification drawer opened.", mark)
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"1")
            accept_worker(listener)
            mark = read_until(preview, output, "Session: 后台会话", mark)
            mark = max(read_until(preview, output, "Recent messages (1)", mark),
                       read_until(preview, output, "Workspace overview updated.", mark),
                       read_until(preview, output, "AI pinned session updated.", mark))
            assert "从通知定位的任务".encode() in output
            fixture("user", primary, "固定会话收到新的可见消息")
            mark = read_until(preview, output, "AI pinned session updated.", mark)

            press(b"v")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"2")
            accept_worker(listener)
            mark = read_until(preview, output, "Session: 本地会话", mark)
            mark = max(read_until(preview, output, "Recent messages (2)", mark),
                       read_until(preview, output, "Workspace overview updated.", mark))

            press(b"v")
            mark = read_until(preview, output, "Graphical frame ready.", mark)
            press(b"2")
            incoming, _ = listener.accept()
            with incoming:
                with sqlite3.connect(database) as writer:
                    writer.execute("DELETE FROM occ_session WHERE id=?", (secondary,))
                workers.append(subprocess.Popen((BRIDGE, database), stdin=incoming,
                                                stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                                env=env))
            accept_worker(listener)
            mark = read_until(preview, output, "Session: 本地会话", mark)
            read_until(preview, output, "Recent messages (2)", mark)
            read_until(preview, output, "Workspace overview updated.", mark)
            press(b"q")
            _, errors = preview.communicate(timeout=5)
            assert preview.returncode == 0, errors
            assert b"session.open:" in errors, errors
        for i, child in enumerate(workers):
            child.communicate(timeout=5)
            assert child.returncode == (1 if i == len(workers) - 2 else 0), (i, child.returncode)
    finally:
        os.close(slave)
        os.close(master)
        stop(preview)
        for child in workers:
            stop(child)
    print("Graphical overview: cross-session notice, direct navigation and deleted-target recovery passed")


def run_stalled_history(root):
    sid = "ses_" + "1" * 32
    endpoint = root / "stalled.sock"
    child = None
    try:
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(4)
            child = subprocess.Popen((PREVIEW, root / "out.png", FONT, FACE, endpoint, sid),
                                     stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE)
            peer, _ = listener.accept()
            with peer, peer.makefile("rb") as reader:
                peer.settimeout(4)

                def answer(method, result):
                    msg = json.loads(reader.readline())
                    assert msg["method"] == method, msg
                    peer.sendall((json.dumps({"id": msg["id"], "result": result}) + "\n").encode())

                answer("hello", {"version": 0, "uid": os.getuid(), "max_line": 65536,
                                 "caps": ["sessions", "watch-state", "history-page"]})
                answer("session.open", {"session": {"sid": sid, "title": "慢源", "status": "active"}})
                answer("subscribe", {"sub": "watch", "seq": "0"})
                assert json.loads(reader.readline())["method"] == "history.list"
                _, errors = child.communicate(timeout=13)
                assert child.returncode == 1, child.returncode
                assert b"History page request timed out." in errors, errors
    finally:
        stop(child)
    print("Graphical telemetry: idle sampling and history deadline under timer activity passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-graphics-") as directory:
        run(Path(directory))

    with tempfile.TemporaryDirectory(prefix="aik-overview-") as directory:
        run_overview(Path(directory))

    with tempfile.TemporaryDirectory(prefix="aik-stalled-history-") as directory:
        run_stalled_history(Path(directory))
