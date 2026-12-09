#!/usr/bin/env python3
"""Test the private setup channel and the native composer with synthetic keys."""
import json
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import termios
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

from test_chat import BRIDGE, FACE, FIXTURE, FONT, OCC, PREVIEW, history
from test_preview import read_frame, read_until, stop

REQUEST = struct.Struct("=III96s256s768s")
REPLY = struct.Struct("=IIII96s")
GOOD = "fixture-desktop-accepted-key"
BAD = "fixture-desktop-rejected-key"
OLD = (
    '# fixture: preserve this file outside the edited settings\n'
    '[ui]\nlang = "en"\n[default]\nmodel = "old"\n'
    'workdir = "/var/ai/work"\n[models.old]\n'
    'provider_type = "openai_compatible"\nmodel_name = "old-model"\n'
    'base_url = "http://127.0.0.1:1/v1"\n'
    'api_key = "fixture-old-key"\n'
)


class Loopback:
    def __init__(self):
        self.calls = []
        calls = self.calls

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_):
                pass

            def do_POST(self):
                body = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
                calls.append((self.path, self.headers.get("Authorization"), self.headers.get("x-api-key"), body))
                key = self.headers.get("Authorization") or self.headers.get("x-api-key")
                if key not in (f"Bearer {GOOD}", GOOD):
                    rejected = json.dumps({"error": {"message": f"fixture denied {key}"}}).encode()
                    self.send_response(401)
                    self.send_header("Content-Length", str(len(rejected)))
                    self.end_headers()
                    self.wfile.write(rejected)
                    return
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.end_headers()
                if self.path.endswith("/messages"):
                    events = [
                        {"type": "message_start", "message": {"usage": {"input_tokens": 1}}},
                        {"type": "content_block_start", "index": 0, "content_block": {"type": "text", "text": ""}},
                        {"type": "content_block_delta", "index": 0, "delta": {"type": "text_delta", "text": "OK"}},
                        {"type": "content_block_stop", "index": 0},
                        {"type": "message_delta", "delta": {"stop_reason": "end_turn"}},
                        {"type": "message_stop"},
                    ]
                else:
                    events = [
                        {"choices": [{"index": 0, "delta": {"content": "local configured reply"}}]},
                        {"choices": [{"index": 0, "delta": {}, "finish_reason": "stop"}]},
                    ]
                for item in events:
                    event = f"event: {item['type']}\n" if "type" in item else ""
                    self.wfile.write((event + "data: " + json.dumps(item) + "\n\n").encode())
                self.wfile.write(b"data: [DONE]\n\n")

        self.http = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.url = f"http://127.0.0.1:{self.http.server_port}/v1".encode()
        self.thread = threading.Thread(target=self.http.serve_forever, daemon=True)
        self.thread.start()

    def close(self):
        self.http.shutdown()
        self.http.server_close()
        self.thread.join(4)


class Helper:
    def __init__(self, env):
        self.socket, child = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
        with child:
            self.process = subprocess.Popen((OCC, "--desktop-model"), stdin=child, env=env,
                                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.socket.settimeout(8)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.socket.close()
        try:
            stdout, stderr = self.process.communicate(timeout=5)
            assert not stdout and not stderr
        finally:
            stop(self.process)

    def command(self, operation, protocol=0, model=b"", url=b"", key=b""):
        self.socket.sendall(REQUEST.pack(1, operation, protocol, model, url, key))
        raw = self.socket.recv(REPLY.size)
        assert GOOD.encode() not in raw and BAD.encode() not in raw
        version, answer, flags, _, name = REPLY.unpack(raw)
        assert version == 1
        return answer, flags, name.partition(b"\0")[0]


def verify_helper(home, environment, model):
    config = home / ".aikernel/model.toml"

    def helper(**extra):
        return Helper({**environment, **extra})

    with helper() as run:
        reply, flags, _ = run.command(1)
        assert reply == 1 and flags & 1 and not config.parent.exists()
    with helper() as run:
        assert run.command(3)[0] == 4 and not config.parent.exists()
    with helper(OCC_MODEL_TOML=str(home / "elsewhere")) as run:
        assert run.command(1)[1] == 8
    with helper() as run:
        assert run.command(2, 1, b"fixture", b"http://example.invalid", GOOD.encode())[0] == 4
    assert not model.calls and not config.parent.exists()

    new_home = home.parent / "new-user-home"
    new_home.mkdir(mode=0o700)
    with helper(HOME=str(new_home)) as run:
        assert run.command(2, 1, b"first-model", model.url, GOOD.encode())[0] == 2
        assert not (new_home / ".aikernel").exists()
        assert run.command(3)[0] == 3
    fresh = new_home / ".aikernel/model.toml"
    assert fresh.stat().st_mode & 0o777 == 0o600 and 'model = "aik_desktop"' in fresh.read_text()

    config.parent.mkdir(mode=0o700)
    outside = home / "user-owned-fixture"
    outside.write_text(OLD)
    outside.chmod(0o600)
    config.symlink_to(outside)
    with helper() as run:
        assert run.command(2, 1, b"fixture", model.url, GOOD.encode())[0] == 7
    assert config.is_symlink() and outside.read_text() == OLD
    config.unlink()
    config.write_text(OLD)
    config.chmod(0o600)

    with helper() as run:
        code = run.command(2, 2, b"fixture-anthropic", model.url, GOOD.encode())[0]
        assert code == 2, (code, [(url, bool(bearer), bool(key)) for url, bearer, key, _ in model.calls])
        assert config.read_text() == OLD
    path, bearer, alternate, body = model.calls[-1]
    assert path == "/v1/messages" and not bearer and alternate == GOOD and body["max_tokens"] == 1
    assert config.read_text() == OLD

    with helper() as run:
        assert run.command(2, 1, b"fixture-stale", model.url, GOOD.encode())[0] == 2
        config.write_text(OLD + "# concurrent editor fixture\n")
        assert run.command(3)[0] == 6
    assert config.read_text() == OLD + "# concurrent editor fixture\n"
    config.write_text(OLD)
    print("PASS private model channel: status, same-user file boundary, managed scope, Anthropic and stale apply")


def verify_graphical(directory, env, model):
    database = directory / "sessions.db"
    canvas = directory / "canvas"
    canvas.mkdir(mode=0o700)
    config = Path(env["HOME"]) / ".aikernel/model.toml"

    def seed(command, *args):
        return subprocess.check_output((FIXTURE, command, database, *args),
                                       text=True, encoding="utf-8", env=env).strip()

    sid = seed("create")
    seed("title", sid, "模型设置联调")
    seed("user", sid, "历史消息应保留。")
    seed("answer", sid, "已记录。")
    master, slave = os.openpty()
    initial = termios.tcgetattr(slave)
    screen = directory / "model.png"
    spawn = None
    output = bytearray()
    frames = {}
    try:
        spawn = subprocess.Popen(
            (PREVIEW, screen, FONT, FACE, "--canvas", canvas, "--chat", OCC, database,
             "--model-setup", "--bridge", BRIDGE, sid),
            stdin=slave, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env,
        )
        mark = read_until(spawn, output, "Recent messages (2)")
        mark = read_until(spawn, output, "Graphical frame ready.", mark)

        def press(payload, announcement="Graphical frame ready."):
            nonlocal mark
            os.write(master, payload)
            mark = read_until(spawn, output, announcement, mark)
            if announcement in ("Canvas opened.", "AI workspace opened."):
                mark = read_until(spawn, output, "Graphical frame ready.", mark)
            return read_frame(screen)

        press(b"\x1b[19~", "Canvas opened.")
        frames["00-canvas-system-status.png"] = press(b"z")
        frames["01-model-status.png"] = press(b"1", "Model settings loaded.")
        assert frames["00-canvas-system-status.png"] != frames["01-model-status.png"]
        press(b"e")
        frames["02-masked-key.png"] = press(model.url + b"\tfixture-new-model\t" + BAD.encode())
        frames["03-test-denied.png"] = press(b"\x14", "Model setup test failed.")
        assert config.read_text() == OLD and len(history(database, sid)) == 2
        assert model.calls[-1][1] == f"Bearer {BAD}"
        press(GOOD.encode())
        frames["04-tested-before-apply.png"] = press(b"\x14", "Model connection tested.")
        assert config.read_text() == OLD
        press(b"\x1b")
        assert config.read_text() == OLD
        press(b"e")
        press(model.url + b"\tfixture-new-model\t" + GOOD.encode())
        press(b"\x14", "Model connection tested.")
        assert config.read_text() == OLD
        frames["05-applied.png"] = press(b"\x13", "Model settings applied.")
        saved = config.read_text()
        assert 'model = "aik_desktop"\n' in saved and 'workdir = "/var/ai/work"' in saved
        assert '[ui]\nlang = "en"' in saved and '[models.old]' in saved and 'fixture-old-key' in saved
        assert 'model_name = "fixture-new-model"' in saved and f'api_key = "{GOOD}"' in saved and BAD not in saved
        assert config.stat().st_mode & 0o777 == 0o600
        files = {p.name for p in config.parent.iterdir()}
        assert files == {"model.toml", "model.toml.lock", "audit.log"}, files
        audit = (config.parent / "audit.log").read_text()
        assert audit and all(secret not in audit for secret in (GOOD, BAD, "fixture-old-key"))
        assert len(history(database, sid)) == 2
        press(b"s")
        press(b"\x1b[18~", "AI workspace opened.")
        os.write(master, b"iTest next real OCC turn.\n")
        mark = read_until(spawn, output, "Chat turn saved.", mark)
        mark = read_until(spawn, output, "Recent messages (4)", mark)
        read_until(spawn, output, "Graphical frame ready.", mark)
        frames["06-chat-new-model.png"] = read_frame(screen)
        _, auth, _, body = model.calls[-1]
        assert auth == f"Bearer {GOOD}" and body["model"] == "fixture-new-model"
        assert body["messages"][-1]["content"] == "Test next real OCC turn."
        assert "local configured reply" in history(database, sid)[-1][1]
        os.write(master, b"q")
        remaining, stderr = spawn.communicate(timeout=6)
        assert spawn.returncode == 0 and not stderr, (spawn.returncode, stderr)
        for secret in (GOOD, BAD, "fixture-old-key"):
            assert secret.encode() not in output + remaining
        assert termios.tcgetattr(slave) == initial
        print("PASS native settings: masked entry, rejected key, cancel, explicit save, next OCC turn and restored tty")
    finally:
        os.close(master)
        os.close(slave)
        stop(spawn)
        if target := os.environ.get("AIK_DESKTOP_PROOF"):
            for name, data in frames.items():
                (Path(target) / name).write_bytes(data)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="aik-model-setup-") as name:
        directory = Path(name)
        home = directory / "home"
        home.mkdir(mode=0o700)
        env = {
            **os.environ, "HOME": str(home), "OCC_DB": str(directory / "sessions.db"),
            "OCC_PROVIDER_TOML": str(directory / "missing-providers.toml"),
            "OCC_BIND": "off", "OCC_ORCH_TOOLS": "0",
        }
        env.pop("OCC_MODEL_TOML", None)
        model = Loopback()
        try:
            verify_helper(home, env, model)
            verify_graphical(directory, env, model)
        finally:
            model.close()
