#!/usr/bin/env python3
import json
import os
from pathlib import Path
import select
import socket
import subprocess
import sys
import tempfile
import time
import unittest


BINARY = Path(sys.argv.pop(1)).resolve()
SESSION = "fixture-session"


def frame(message):
    return (json.dumps(message, ensure_ascii=False) + "\n").encode("utf-8")


def event(name, seq, sid=SESSION, sub="watch", **body):
    return frame({"event": name, "seq": seq, "sub": sub, "body": {"sid": sid, **body}})


class WatchPreview(unittest.TestCase):
    def run_exchange(self, events=(), *, title="晨间画布", version=0, ack_sid=SESSION,
                     open_id="2", cursor="20", live_line=None):
        with tempfile.TemporaryDirectory(prefix="aik-preview-") as sandbox:
            home = Path(sandbox) / "home"
            home.mkdir(mode=0o700)
            path = Path(sandbox) / "fixture.sock"
            with socket.socket(socket.AF_UNIX) as server:
                server.settimeout(4)
                server.bind(str(path))
                server.listen(1)
                with subprocess.Popen(
                    [BINARY, path, SESSION], stdout=subprocess.PIPE,
                    stderr=subprocess.PIPE, env={**os.environ, "HOME": str(home)},
                ) as client:
                    live_output = bytearray()
                    try:
                        peer, _ = server.accept()
                        with peer, peer.makefile("rb") as requests:
                            peer.settimeout(4)
                            methods = []
                            responses = [
                                ("hello", {"versions": [0], "caps": ["sessions", "turn-stream", "watch-state", "watch-tasks", "task-replay"],
                                           "lang": "zh", "max_line": 65536}, "1",
                                 {"version": version, "caps": ["sessions", "turn-stream"],
                                  "max_line": 65536, "uid": os.getuid(), "connection": "fixture",
                                  "role": "headless", "base_tier": "user", "boot_id": "fixture"}),
                                ("session.open", {"sid": SESSION, "mode": "watch"}, open_id,
                                 {"session": {"sid": ack_sid, "title": title, "status": "active"},
                                  "driver": None, "head_mid": None}),
                                ("subscribe", {"sid": SESSION}, "3",
                                 {"sub": "watch", "seq": cursor, "boot_id": "fixture",
                                  "snapshot_head": None}),
                            ]
                            for method, params, response_id, result in responses:
                                request = requests.readline()
                                if not request:
                                    break
                                decoded = json.loads(request)
                                self.assertEqual(set(decoded), {"id", "method", "params"})
                                self.assertEqual(decoded["id"], str(len(methods) + 1))
                                self.assertEqual(decoded["method"], method)
                                self.assertEqual(decoded["params"], params)
                                methods.append(method)
                                data = frame({"id": response_id, "result": result})
                                peer.sendall(data[:7])
                                peer.sendall(data[7:].replace(b"\n", b"\r\n"))

                            if len(methods) == 3:
                                try:
                                    for packet in events:
                                        peer.sendall(packet)
                                    if live_line:
                                        deadline = time.monotonic() + 4
                                        expected = (live_line + "\n").encode("utf-8")
                                        while expected not in live_output:
                                            remaining = max(0, deadline - time.monotonic())
                                            ready, _, _ = select.select([client.stdout], [], [], remaining)
                                            self.assertTrue(ready, "event was not shown while connected")
                                            chunk = os.read(client.stdout.fileno(), 8192)
                                            self.assertTrue(chunk, "client exited before showing the event")
                                            live_output.extend(chunk)
                                    peer.shutdown(socket.SHUT_WR)
                                except BrokenPipeError:
                                    pass
                                self.assertEqual(requests.read(), b"")
                        out, err = client.communicate(timeout=4)
                    except BaseException:
                        client.kill()
                        client.communicate()
                        raise
                    self.assertEqual(list(home.iterdir()), [])
                    return client.returncode, (live_output + out).decode("utf-8"), err.decode("utf-8"), methods

    def test_read_only_chinese_and_realtime_events(self):
        result, out, err, methods = self.run_exchange([
            event("turn.started", "21", turn_id="turn-1"),
            event("task.changed", "22", state="running"),
            event("notice", "23", text="预览已就绪"),
            event("turn.finished", "24", state="done"),
        ], live_line="Notice: 预览已就绪")
        self.assertEqual((result, err), (0, ""))
        self.assertEqual(methods, ["hello", "session.open", "subscribe"])
        for line in ("Session: 晨间画布", "Status: active", "Turn started: turn-1",
                     "Agent task: running", "Notice: 预览已就绪", "Turn finished: done"):
            self.assertIn(line, out.splitlines())

    def test_replay_and_unrelated_events_do_not_render(self):
        result, out, err, _ = self.run_exchange([
            event("session.state", "20", status="REPLAY"),
            event("session.state", "21", sub="other", status="OTHER_SUB"),
            event("session.state", "21", sid="different", status="OTHER_SESSION"),
            event("future.event", "22", status="UNKNOWN"),
            event("session.state", "23", status="running"),
            event("session.state", "23", status="DUPLICATE"),
        ])
        self.assertEqual((result, err), (0, ""))
        self.assertEqual(out.count("Session status:"), 1)
        self.assertIn("Session status: running", out.splitlines())

    def test_visible_text_replaces_terminal_controls(self):
        result, out, err, _ = self.run_exchange(
            [event("notice", "21", text="a\nwarning\u009bend\u202e")],
            title="界面\x1b[0m\r状态",
        )
        self.assertEqual((result, err), (0, ""))
        self.assertIn("Session: 界面 [0m 状态", out.splitlines())
        self.assertIn("Notice: a warning end ", out.splitlines())

    def test_unsupported_hello_stops_before_open(self):
        result, out, err, methods = self.run_exchange(version=1)
        self.assertNotEqual(result, 0)
        self.assertEqual(methods, ["hello"])
        self.assertEqual(out, "")
        self.assertIn("hello:", err)

    def test_mismatched_open_stops_before_subscribe(self):
        for params in ({"ack_sid": "other"}, {"open_id": "9"}):
            with self.subTest(**params):
                result, out, err, methods = self.run_exchange(**params)
                self.assertNotEqual(result, 0)
                self.assertEqual(methods, ["hello", "session.open"])
                self.assertEqual(out, "")
                self.assertIn("session.open:", err)

    def test_gap_stops_and_requests_fresh_snapshot(self):
        result, _, err, _ = self.run_exchange([event("stream.gap", "21")])
        self.assertNotEqual(result, 0)
        self.assertIn("fresh snapshot", err)

    def test_incomplete_or_oversized_stream_frame(self):
        for packet in (b'{"event":', b' ' * (65536 + 1), b'{"event":\x00}\n'):
            with self.subTest(size=len(packet)):
                result, _, err, _ = self.run_exchange([packet])
                self.assertNotEqual(result, 0)
                self.assertIn("event stream stopped", err)

    def test_frame_at_negotiated_limit_with_crlf(self):
        payload = event("notice", "21", text="limit-ok").rstrip(b"\n")
        packet = payload + b" " * (65535 - len(payload)) + b"\r\n"
        result, out, err, _ = self.run_exchange([packet])
        self.assertEqual((result, err), (0, ""))
        self.assertIn("Notice: limit-ok", out.splitlines())

    def test_strict_decoder_rejects_invalid_object_frames(self):
        prefix = event("notice", "21", text="must not render").rstrip(b"\n")[:-1]
        for value in (
            b'"node": {"a": 1, "\\u0061": 2}',
            b'"node": "\\u0000"',
            b'"node": "\\ud800"',
            b'"node": "\xf4\x90\x80\x80"',
            b'"node": 1e999',
            b'"node": ' + b"[" * 32 + b"]" * 32,
        ):
            with self.subTest(value=value[:40]):
                packet = prefix + b', "unknown": {' + value + b"}}\n"
                result, out, err, _ = self.run_exchange([packet])
                self.assertNotEqual(result, 0)
                self.assertNotIn("must not render", out)
                self.assertIn("event stream stopped", err)

    def test_default_socket_requires_private_runtime(self):
        with tempfile.TemporaryDirectory(prefix="aik-preview-runtime-") as directory:
            os.chmod(directory, 0o755)
            result = subprocess.run(
                [BINARY, SESSION], capture_output=True, timeout=4,
                env={**os.environ, "XDG_RUNTIME_DIR": directory},
            )
            self.assertEqual(result.returncode, 2)
            self.assertIn(b"private XDG_RUNTIME_DIR", result.stderr)

    def test_invalid_subscription_cursor(self):
        for cursor in ("", "-1", "18446744073709551616"):
            with self.subTest(cursor=cursor):
                result, _, err, _ = self.run_exchange(cursor=cursor)
                self.assertNotEqual(result, 0)
                self.assertIn("invalid stream cursor", err)


if __name__ == "__main__":
    unittest.main(verbosity=2)
