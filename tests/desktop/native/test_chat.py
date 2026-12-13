#!/usr/bin/env python3
"""Exercise the framebuffer application's real OCC child against a loopback model."""
import json
import os
from pathlib import Path
import socket
import sqlite3
import subprocess
import sys
import tempfile
import termios
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from test_preview import read_frame, read_until, stop

PREVIEW, BRIDGE, FIXTURE, FONT, OCC = (Path(sys.argv[i]).resolve() for i in (1, 2, 3, 4, 6))
FACE = sys.argv[5]


class Model:
    def __init__(self, replies=None):
        self.calls = []
        self.release = threading.Event()
        self.release_stop = threading.Event()
        fixture = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_):
                pass

            def do_POST(self):
                length = int(self.headers["Content-Length"])
                fixture.calls.append(json.loads(self.rfile.read(length)))
                number = len(fixture.calls)
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.end_headers()

                def event(delta, finish=None):
                    payload = {"choices": [{"index": 0, "delta": delta, "finish_reason": finish}]}
                    self.wfile.write(("data: " + json.dumps(payload, ensure_ascii=False) + "\n\n").encode())
                    self.wfile.flush()

                try:
                    text = replies[number - 1] if replies else {
                        1: "第一段回复。", 2: "上下文保留了蓝杉。", 3: "暂停测试正文。",
                    }[number]
                    event({"role": "assistant", "content": text})
                    if replies is None and number == 1:
                        fixture.release.wait(10)
                        event({"content": "已经读到此前的会话。"})
                    if replies is None and number == 3:
                        fixture.release_stop.wait(8)
                    event({}, "stop")
                    self.wfile.write(b"data: [DONE]\n\n")
                    self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError):
                    pass

        self.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()

    def close(self):
        self.release.set()
        self.release_stop.set()
        self.server.shutdown()
        self.server.server_close()
        self.thread.join(4)


def history(database, sid):
    with sqlite3.connect(database) as db:
        return db.execute(
            "SELECT role,content_json FROM occ_message WHERE session_id=? ORDER BY rowid", (sid,)
        ).fetchall()


def session_state(database, sid):
    with sqlite3.connect(database) as db:
        return db.execute("SELECT status FROM occ_session WHERE id=?", (sid,)).fetchone()[0]


def run(directory):
    model = Model()
    database = directory / "sessions.db"
    config = directory / "model.toml"
    home = directory / "isolated-home"
    home.mkdir()
    config.write_text(
        '[models.cloud]\nprovider_type = "openai_compatible"\nmodel_name = "fixture-chat"\n'
        f'base_url = "http://127.0.0.1:{model.server.server_port}/v1"\n'
        'api_key = "fixture-not-a-key"\n',
        encoding="utf-8",
    )
    env = {
        **os.environ,
        "HOME": str(home), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(directory / "missing-provider.toml"),
        "OCC_DB": str(database), "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
    }

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    sid = seed("create")
    seed("title", sid, "桌面会话联调")
    seed("user", sid, "此前记录的暗号是蓝杉。")
    seed("answer", sid, "已经记录。")
    endpoint = directory / "observe.sock"
    screen = directory / "chat.png"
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
                (PREVIEW, screen, FONT, FACE, "--chat", OCC, database, endpoint, sid),
                stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
            )
            peer, _ = listener.accept()
            with peer:
                bridge = subprocess.Popen((BRIDGE, database), stdin=peer, env=env,
                                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        mark = read_until(preview, output, "Chat source ready.")
        mark = read_until(preview, output, "Recent messages (2)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        assert not termios.tcgetattr(slave)[3] & (termios.ICANON | termios.ECHO)
        before = read_frame(screen)
        os.write(master, b"i" + "请接着刚才的话题甲".encode() + b"\x7f" + "。".encode())
        deadline = read_until(preview, output, "Graphical frame ready.", mark)
        assert read_frame(screen) != before
        assert len(history(database, sid)) == 2 and not model.calls
        os.write(master, b"\n")
        mark = read_until(preview, output, "Chat turn submitted.", deadline)
        mark = read_until(preview, output, "Chat reply streaming.", mark)
        assert len(model.calls) == 1
        assert all(message["role"] != "tool" for message in model.calls[0]["messages"])
        evidence["01-stream.png"] = read_frame(screen)

        children = Path(f"/proc/{preview.pid}/task/{preview.pid}/children").read_text().split()
        assert len(children) == 1
        command = Path(f"/proc/{children[0]}/cmdline").read_bytes()
        assert b"--desktop-chat" in command and "请接着".encode() not in command
        blocked = subprocess.run(
            (OCC, "-p", "这个并发输入不应入库", "--session", sid), env=env,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=6, check=False,
        )
        assert blocked.returncode == 1 and b"Session already has a turn" in blocked.stderr
        assert len(history(database, sid)) == 3 and len(model.calls) == 1
        model.release.set()
        mark = read_until(preview, output, "Chat turn saved.", mark)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        evidence["02-saved.png"] = read_frame(screen)

        os.write(master, b"i" + "--继续问刚才的暗号".encode() + b"\n")
        mark = read_until(preview, output, "Chat turn saved.", mark)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        evidence["03-second-turn.png"] = read_frame(screen)
        rows = history(database, sid)
        assert [row[0] for row in rows] == ["user", "assistant"] * 3
        assert "请接着刚才的话题。" in rows[2][1] and "话题甲" not in rows[2][1]
        assert "已经读到此前的会话" in rows[3][1] and "上下文保留了蓝杉" in rows[5][1]
        assert len(model.calls) == 2
        context = json.dumps(model.calls[1]["messages"], ensure_ascii=False)
        assert "此前记录的暗号是蓝杉" in context and "请接着刚才的话题" in context
        assert "已经读到此前的会话" in context and "--继续问刚才的暗号" in context
        for private in ("蓝杉", "请接着", "fixture-not-a-key"):
            assert private.encode() not in output
        db_file = database.stat()
        db_identity = f"{db_file.st_dev:x}:{db_file.st_ino:x}"
        for identity, extra_env, expected in (
            ("0:0", {}, 2),
            (db_identity, {"OCC_MODEL_TOML": str(directory / "missing-model.toml")}, 3),
        ):
            denied = subprocess.run(
                (OCC, "--desktop-chat", database, sid, identity),
                input=b"fixture attempt", env={**env, **extra_env},
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=6, check=False,
            )
            assert denied.returncode == expected, (denied.returncode, denied.stderr)
            assert history(database, sid) == rows and len(model.calls) == 2
        os.write(master, b"p")
        mark = read_until(preview, output, "Older messages (2)", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        evidence["04-older-history.png"] = read_frame(screen)
        os.write(master, b"i" + "停止生成用例".encode() + b"\n")
        mark = read_until(preview, output, "Chat turn submitted.", mark)
        mark = read_until(preview, output, "Chat reply streaming.", mark)
        os.write(master, b"x")
        stop_at = read_until(preview, output, "Chat stop requested.", mark)
        model.release_stop.set()
        mark = read_until(preview, output, "Chat turn ended.", stop_at)
        mark = read_until(preview, output, "Recent messages (4)", mark)
        read_until(preview, output, "Graphical frame ready.", mark)
        state_at = read_until(preview, output, "Session status: interrupted", stop_at)
        read_until(preview, output, "Workspace overview updated.", state_at)
        assert session_state(database, sid) == "interrupted"
        stopped = history(database, sid)
        assert len(stopped) == 7 and stopped[-1][0] == "user" and "停止生成用例" in stopped[-1][1]
        os.write(master, b"q")
        _, error = preview.communicate(timeout=6)
        assert preview.returncode == 0 and not error, (preview.returncode, error)
        assert termios.tcgetattr(slave) == initial
        _, bridge_error = bridge.communicate(timeout=6)
        assert bridge.returncode == 0, (bridge.returncode, bridge_error)
        if path := os.environ.get("AIK_DESKTOP_PROOF"):
            for name, image in evidence.items():
                (Path(path) / name).write_bytes(image)
    finally:
        os.close(master)
        os.close(slave)
        stop(preview)
        stop(bridge)
        model.close()
    print("Desktop chat: UTF-8 edit, stream, same-session lock, two turns, history, stop, tty and rejected sources passed")


def run_confirmation(directory):
    home = directory / "confirm-home"
    home.mkdir(mode=0o700)
    state = directory / "confirm-canvas"
    state.mkdir(mode=0o700)
    request_dir = directory / "confirm-requests"
    request_dir.mkdir(mode=0o700)
    database = directory / "confirm.db"
    config = directory / "confirm.toml"
    policy = directory / "confirm-policy.conf"
    control = directory / "confirm-control.json"
    screen = directory / "confirm.png"
    output = bytearray()
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    config.write_text(
        '[models.cloud]\nprovider_type = "openai_compatible"\n'
        'model_name = "confirm-fixture"\napi_key = "fixture-key"\n'
        f'base_url = "http://127.0.0.1:{port}/v1"\n'
    )
    policy.write_text("[default]\nmode = restricted\n")
    control.write_text("{}")
    env = {
        **os.environ, "HOME": str(home), "OCC_MODEL_TOML": str(config),
        "OCC_PROVIDER_TOML": str(directory / "confirm-missing-provider.toml"),
        "AIKERNEL_POLICY": str(policy), "OCC_AC": "off", "OCC_ORCH_TOOLS": "0",
        "OCC_DB": str(database),
    }
    mock = Path(__file__).resolve().parents[3] / "tests/ai-runtime/occ/tests/mock_desktop_llm.py"
    model = subprocess.Popen((sys.executable, mock, str(port), request_dir, control))
    master, slave = os.openpty()
    preview = bridge = None
    try:
        import time
        for _ in range(80):
            try:
                with socket.create_connection(("127.0.0.1", port), timeout=0.1):
                    break
            except OSError:
                if model.poll() is not None:
                    raise RuntimeError("Fixture model exited")
                time.sleep(0.04)
        else:
            raise RuntimeError("Fixture model did not start")
        sid = subprocess.check_output((FIXTURE, "create", database), env=env, text=True).strip()
        endpoint = directory / "confirm.sock"
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(endpoint))
            listener.listen(1)
            listener.settimeout(6)
            preview = subprocess.Popen(
                (PREVIEW, screen, FONT, FACE, "--canvas", state, "--chat", OCC, database, endpoint, sid),
                stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
            )
            peer, _ = listener.accept()
            with peer:
                bridge = subprocess.Popen((BRIDGE, database), stdin=peer, env=env,
                                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        mark = read_until(preview, output, "Chat source ready.")
        mark = read_until(preview, output, "Graphical frame ready.", mark)
        for allow in (False, True):
            destination = home / ("allowed.txt" if allow else "declined.txt")
            control.write_text(json.dumps({"mode": "write", "path": str(destination), "content": "DESKTOP-CONFIRM"}))
            os.write(master, b"i" + "写一个临时验收文件。".encode() + b"\n")
            mark = read_until(preview, output, "Chat confirmation ready.", mark)
            assert not destination.exists()
            if allow:
                os.write(master, b"\r")
                mark = read_until(preview, output, "Graphical frame ready.", mark)
                assert not destination.exists()
                if path := os.environ.get("AIK_DESKTOP_PROOF"):
                    (Path(path) / "10-confirmation.png").write_bytes(read_frame(screen))
                os.write(master, b"\t\t\r")
                mark = read_until(preview, output, "Chat confirmation approved once.", mark)
            else:
                os.write(master, b"\x1b")
                mark = read_until(preview, output, "Chat confirmation declined.", mark)
            mark = read_until(preview, output, "Chat turn saved.", mark)
            if allow:
                assert destination.read_text() == "DESKTOP-CONFIRM"
            else:
                assert not destination.exists()
        audit = (home / ".aikernel/audit.log").read_text()
        assert audit.count("result=CONFIRM=yes") == 1 and "confirm=desktop" in audit
        assert audit.count("result=CONFIRM=no") == 1 and "confirm=desktop-refused" in audit
        os.write(master, b"q")
        _, errors = preview.communicate(timeout=6)
        assert preview.returncode == 0 and not errors, errors
    finally:
        os.close(slave)
        os.close(master)
        stop(preview)
        stop(bridge)
        stop(model)
    print("Desktop confirmation: real restricted OCC, unarmed Enter, explicit rejection, once-only grant and audit passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-desktop-chat-") as name:
        run(Path(name))
        run_confirmation(Path(name))
