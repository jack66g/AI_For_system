#!/usr/bin/env python3
import hashlib
import json
import os
from pathlib import Path
import select
import shutil
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time
import unittest


BRIDGE, PREVIEW, FIXTURE = [Path(arg).resolve() for arg in sys.argv[1:4]]
del sys.argv[1:4]


class BridgeTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="aik-real-watch-")
        self.addCleanup(temporary.cleanup)
        self.directory = Path(temporary.name)
        self.database = self.directory / "sessions.db"
        home = self.directory / "home"
        home.mkdir()
        self.env = {**os.environ, "HOME": str(home)}
        self.session = self.fixture("create", self.database).strip()
        self.assertRegex(self.session, r"^ses_[0-9a-f]{32}$")
        self.addCleanup(lambda: self.assertEqual(list(home.iterdir()), []))

    def fixture(self, *args):
        return subprocess.check_output(
            [FIXTURE, *args], env=self.env, timeout=4, text=True, encoding="utf-8",
        )

    @staticmethod
    def stop(proc):
        if proc.poll() is None:
            proc.kill()
        proc.communicate(timeout=4)

    def launch(self, peer, db=None):
        proc = subprocess.Popen(
            [BRIDGE, db if db is not None else self.database],
            stdin=peer, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=self.env,
        )
        self.addCleanup(self.stop, proc)
        return proc

    def connected(self, db=None):
        client, peer = socket.socketpair()
        self.addCleanup(client.close)
        client.settimeout(4)
        with peer:
            proc = self.launch(peer, db)
        return client, proc

    def rpc(self, client, reader, method, params, id_):
        request = {"id": id_, "method": method, "params": params}
        client.sendall((json.dumps(request) + "\n").encode())
        line = reader.readline(65538)
        self.assertTrue(line.endswith(b"\n") and len(line) <= 65537)
        result = json.loads(line)
        self.assertEqual(result["id"], id_)
        return result

    def hello(self, client, reader, tasks=False, replay=False, history=False, overview=False, pin=False):
        capabilities = ["sessions", "watch-state", "turn-stream"]
        if tasks or replay:
            capabilities.append("watch-tasks")
        if replay:
            capabilities.append("task-replay")
        if history:
            capabilities.append("history-page")
        if overview:
            capabilities.append("workspace-overview")
        if pin:
            capabilities.append("workspace-pin")
        return self.rpc(client, reader, "hello", {
            "versions": [0], "caps": capabilities,
            "lang": "zh", "max_line": 65536,
        }, "1")["result"]

    def wait_output(self, proc, expected, accumulated):
        deadline = time.monotonic() + 5
        while expected not in accumulated:
            wait = max(0, deadline - time.monotonic())
            ready, _, _ = select.select([proc.stdout], [], [], wait)
            self.assertTrue(ready, f"missing client output {expected!r}")
            chunk = os.read(proc.stdout.fileno(), 8192)
            self.assertTrue(chunk, "preview exited before showing the expected output")
            accumulated.extend(chunk)

    def test_preview_reads_real_database_and_pushed_status(self):
        own_task = self.fixture("task", self.database, self.session).strip()
        foreign_session = self.fixture("create", self.database).strip()
        foreign_task = self.fixture("task", self.database, foreign_session).strip()
        path = self.directory / "watch.sock"
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(path))
            listener.listen(1)
            listener.settimeout(4)
            proc = subprocess.Popen(
                [PREVIEW, path, self.session], stdout=subprocess.PIPE,
                stderr=subprocess.PIPE, env=self.env,
            )
            self.addCleanup(self.stop, proc)
            peer, _ = listener.accept()
            with peer:
                bridge = self.launch(peer)
        output = bytearray()
        self.wait_output(proc, b"Listening for session events.", output)
        self.assertIn("Session: 真实会话·桌面测试".encode(), output)
        self.assertIn(b"Status: active", output)
        self.assertIn(b"Recent tasks: 1", output)
        self.assertIn(b"Agent task: pending", output)
        self.assertIn(own_task.encode(), output)
        self.fixture("dispatch", self.database, foreign_task)
        self.fixture("running", self.database, self.session)
        self.wait_output(proc, b"Session status: running\n", output)
        self.fixture("dispatch", self.database, own_task)
        self.wait_output(proc, b"Agent task: dispatched\n  Task ID: " +
                         own_task.encode() + b"\n", output)
        self.wait_output(proc, b"Task activity: dispatch\n  Task ID: " +
                         own_task.encode() + b"\n", output)
        self.assertNotIn(foreign_task.encode(), output)
        self.assertNotIn(b"fixture-brief-hidden", output)
        proc.terminate()
        proc.communicate(timeout=4)
        _, err = bridge.communicate(timeout=4)
        self.assertEqual((bridge.returncode, err), (0, b""))

    def test_pinned_task_projection_requires_its_session_and_tracks_removal(self):
        background = self.fixture("create", self.database).strip()
        task = self.fixture("task", self.database, background, "固定关注的任务").strip()
        for number in range(9):
            self.fixture("create", self.database)
            self.fixture("task", self.database, background, f"较新的任务 {number}")
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.assertIn("workspace-pin", self.hello(client, reader, overview=True, pin=True)["caps"])
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            self.rpc(client, reader, "subscribe", {"sid": self.session}, "3")

            def until(key, value):
                while line := reader.readline(65538):
                    packet = json.loads(line)
                    if packet.get(key) == value:
                        return packet
                self.fail(f"missing {key}={value}")

            def pin(sid):
                client.sendall((json.dumps({"id": "workspace-pin", "method": "workspace.pin",
                                           "params": {"sid": sid, "task_id": task}}) + "\n").encode())
                self.assertEqual(until("id", "workspace-pin")["result"], {})
                return until("event", "workspace.pin")["body"]

            overview = until("event", "workspace.snapshot")["body"]
            self.assertNotIn(background, [item["sid"] for item in overview["sessions"]])
            self.assertEqual(pin(self.session), {"sid": self.session, "task_sid": self.session,
                                                "task_id": task, "available": False})
            expected = {"sid": self.session, "task_sid": background, "task_id": task,
                        "available": True, "state": "pending", "title": "固定关注的任务"}
            self.assertEqual(pin(background), expected)
            self.fixture("dispatch", self.database, task)
            expected["state"] = "dispatched"
            self.assertEqual(until("event", "workspace.pin")["body"], expected)
            with sqlite3.connect(self.database) as writer:
                writer.execute("PRAGMA foreign_keys=ON")
                writer.execute("DELETE FROM occ_session WHERE id=?", (background,))
            self.assertEqual(until("event", "workspace.pin")["body"], {
                "sid": self.session, "task_sid": background, "task_id": task, "available": False,
            })
        client.close()
        _, err = bridge.communicate(timeout=4)
        self.assertEqual((bridge.returncode, err), (0, b""))

    def subscribe_history(self, client, reader):
        self.assertIn("history-page", self.hello(client, reader, history=True)["caps"])
        self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
        self.rpc(client, reader, "subscribe", {"sid": self.session}, "3")

    def history(self, client, reader, ordinal, **params):
        return self.rpc(client, reader, "history.list", {"sid": self.session, **params},
                        f"history-{ordinal}")

    def test_interactive_preview_pages_and_keeps_receiving_events(self):
        self.fixture("user", self.database, self.session, "历史最早的提问")
        self.fixture("answer", self.database, self.session, "先记录第一版。")
        for n in range(1, 19):
            self.fixture("user", self.database, self.session, f"跟进记录 {n:02d}")
        self.fixture("answer", self.database, self.session, "已整理最近进度。")

        path = self.directory / "history.sock"
        with socket.socket(socket.AF_UNIX) as listener:
            listener.bind(str(path))
            listener.listen(1)
            listener.settimeout(4)
            proc = subprocess.Popen(
                [PREVIEW, "--history", path, self.session], stdin=subprocess.PIPE,
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=self.env,
            )
            self.addCleanup(self.stop, proc)
            peer, _ = listener.accept()
            with peer:
                bridge = self.launch(peer)

        output = bytearray()
        self.wait_output(proc, b"Press p then Enter for older messages", output)
        self.assertIn(b"Recent messages (16)", output)
        self.assertIn("AI: 已整理最近进度。".encode(), output)
        self.assertNotIn("历史最早的提问".encode(), output)
        proc.stdin.write(b"p\n")
        proc.stdin.flush()
        self.wait_output(proc, b"Beginning of history.", output)
        self.assertIn(b"Older messages (5)", output)
        self.assertIn("You: 历史最早的提问".encode(), output)
        self.assertNotIn(b"fixture-reasoning-hidden", output)
        self.fixture("running", self.database, self.session)
        self.wait_output(proc, b"Session status: running\n", output)
        self.assertLess(output.index(b"Older messages"), output.index(b"Session status: running"))
        proc.terminate()
        _, client_err = proc.communicate(timeout=4)
        _, bridge_err = bridge.communicate(timeout=4)
        self.assertEqual((bridge.returncode, client_err, bridge_err), (0, b"", b""))

    def test_history_pages_hold_snapshot_and_token_is_per_connection(self):
        seen = [
            self.fixture("user", self.database, self.session, f"第 {n} 条").strip()
            for n in range(5)
        ]
        foreign = self.fixture("create", self.database).strip()
        other = self.fixture("user", self.database, foreign, "其他会话").strip()
        client, _ = self.connected()
        second, _ = self.connected()
        with client.makefile("rb") as reader, second.makefile("rb") as second_reader:
            self.subscribe_history(client, reader)
            self.subscribe_history(second, second_reader)
            newest = self.history(client, reader, 1, limit=2)["result"]
            self.assertEqual([item["mid"] for item in newest["items"]], seen[3:])
            token = newest["next"]
            self.assertRegex(token, r"^[0-9a-f]{32}$")
            self.assertEqual(self.history(second, second_reader, 1, before=token)["error"]["code"],
                             "E_CURSOR_STALE")
            self.assertEqual(self.history(client, reader, 2, sid=foreign)["error"]["code"],
                             "E_BAD_PARAMS")
            appended = self.fixture("user", self.database, self.session, "翻页中新增").strip()
            older = self.history(client, reader, 3, limit=2, before=token)["result"]
            self.assertEqual(older["snapshot_head"], newest["snapshot_head"])
            self.assertEqual([item["mid"] for item in older["items"]], seen[1:3])
            self.assertNotIn(other, json.dumps(older))
            self.assertNotIn(appended, json.dumps(older))
            self.assertEqual(self.history(client, reader, 4, before=token)["error"]["code"],
                             "E_CURSOR_STALE")
            first = self.history(client, reader, 5, before=older["next"])["result"]
            self.assertEqual([item["mid"] for item in first["items"]], seen[:1])
            self.assertIsNone(first["next"])
            fresh = self.history(client, reader, 6, limit=1)["result"]
            self.assertEqual(fresh["items"][0]["mid"], appended)
            self.assertGreater(int(fresh["snapshot_head"]), int(first["snapshot_head"]))

    def test_history_after_anchor_change_requires_a_new_first_page(self):
        original = [self.fixture("user", self.database, self.session, f"消息 {i}").strip()
                    for i in range(3)]
        client, _ = self.connected()
        with client.makefile("rb") as reader:
            self.subscribe_history(client, reader)
            page = self.history(client, reader, 1, limit=1)["result"]
            with sqlite3.connect(self.database) as writer:
                writer.execute("UPDATE occ_message SET reverted=1 WHERE id=?", (original[-1],))
            stale = self.history(client, reader, 2, before=page["next"])
            self.assertEqual(stale["error"]["code"], "E_CURSOR_STALE")
            fresh = self.history(client, reader, 3)["result"]
            self.assertEqual([item["mid"] for item in fresh["items"]], original[:-1])
            inclusive = self.history(client, reader, 4, include_reverted=True)["result"]
            self.assertTrue(inclusive["items"][-1]["reverted"])
            self.assertEqual(inclusive["items"][-1]["mid"], original[-1])

    def test_history_projects_only_visible_text_and_stays_in_the_frame_budget(self):
        long_text = "\x01" * 510 + "界" + "字" * 600
        for _ in range(15):
            self.fixture("user", self.database, self.session, long_text)
        parts = [
            {"type": "toolResult", "toolCallID": "fixture", "output": "hidden-output"},
            {"type": "reasoning", "text": "hidden-reasoning"},
            {"type": "toolCall", "toolCallID": "fixture", "arguments": "hidden-args"},
            {"type": "text", "text": "可见回答"},
        ]
        with sqlite3.connect(self.database) as writer:
            writer.execute(
                "INSERT INTO occ_message (id,session_id,role,content_json,created)"
                " VALUES ('msg_mixed',?,'assistant',?,42)", (self.session, json.dumps(parts))
            )

        client, _ = self.connected()
        with client.makefile("rb") as reader:
            self.subscribe_history(client, reader)
            self.assertEqual(self.history(client, reader, 1, limit=17)["error"]["code"],
                             "E_BAD_PARAMS")
            self.assertEqual(self.history(client, reader, 2, include_reverted=1)["error"]["code"],
                             "E_BAD_PARAMS")
            page = self.history(client, reader, 3, limit=16)["result"]
            self.assertEqual(len(page["items"]), 16)
            self.assertTrue(page["truncated"])
            for item in page["items"][:-1]:
                self.assertEqual(item["parts"], [{"type": "text", "text": "\x01" * 510}])
                self.assertTrue(item["text_truncated"])
            self.assertEqual(page["items"][-1]["parts"], [{"type": "text", "text": "可见回答"}])
            for private in ("hidden-output", "hidden-reasoning", "hidden-args"):
                self.assertNotIn(private, json.dumps(page))

    def test_history_requires_capability_and_rejects_reused_request_ids(self):
        client, _ = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            self.rpc(client, reader, "subscribe", {"sid": self.session}, "3")
            self.assertEqual(self.history(client, reader, 1)["error"]["code"], "E_UNSUPPORTED")
        client, _ = self.connected()
        with client.makefile("rb") as reader:
            self.subscribe_history(client, reader)
            self.assertEqual(self.history(client, reader, 1)["result"]["items"], [])
            self.assertEqual(self.history(client, reader, 1)["error"]["code"], "E_BAD_PARAMS")

    def test_history_rechecks_database_file_identity(self):
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.subscribe_history(client, reader)
            self.history(client, reader, 1)
            replacement = self.directory / "replacement.db"
            self.fixture("create", replacement)
            os.replace(replacement, self.database)
            self.assertEqual(self.history(client, reader, 2)["error"]["code"], "E_EVENT_GAP")
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)

    def open_overview(self, client, reader):
        self.assertIn("workspace-overview", self.hello(client, reader, overview=True)["caps"])
        self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
        self.rpc(client, reader, "subscribe", {"sid": self.session}, "3")

    def read_overview(self, reader):
        frame = reader.readline(65538)
        self.assertLessEqual(len(frame), 65537)
        event = json.loads(frame)
        self.assertEqual(event["event"], "workspace.snapshot")
        self.assertEqual(event["body"]["sid"], self.session)
        return event

    def test_workspace_overview_keeps_current_session_and_bounds_projection(self):
        other_db = self.directory / "other.db"
        excluded = self.fixture("create", other_db).strip()
        others = [self.fixture("create", self.database).strip() for _ in range(10)]
        newest = others[-1]
        for n in range(7):
            self.fixture("task", self.database, newest, "边界任务" + str(n))
        self.fixture("user", self.database, newest, "fixture-message-hidden")
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.open_overview(client, reader)
            event = self.read_overview(reader)
            body = event["body"]
            self.assertEqual(event["seq"], "1")
            self.assertTrue(body["truncated"])
            self.assertEqual(len(body["sessions"]), 8)
            self.assertEqual(body["sessions"][0]["sid"], self.session)
            self.assertEqual(body["sessions"][1]["sid"], newest)
            self.assertNotIn(excluded, json.dumps(body))
            entry = body["sessions"][1]
            self.assertEqual(set(entry), {"sid", "title", "status", "tasks", "tasks_truncated"})
            self.assertTrue(entry["tasks_truncated"])
            self.assertEqual(len(entry["tasks"]), 5)
            self.assertEqual(set(entry["tasks"][0]), {"task_id", "title", "state"})
            self.assertNotIn("fixture-", json.dumps(body))
        client.close()
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 0)

    def test_workspace_overview_only_emits_changed_projection(self):
        other = self.fixture("create", self.database).strip()
        task = self.fixture("task", self.database, other, "后台任务").strip()
        self.fixture("running", self.database, self.session)
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.open_overview(client, reader)
            self.read_overview(reader)
            self.fixture("user", self.database, self.session, "fixture-private-message")
            self.assertEqual(select.select([client], [], [], 0.5)[0], [])
            self.fixture("dispatch", self.database, task)
            event = self.read_overview(reader)
            self.assertEqual(event["seq"], "2")
            entry = event["body"]["sessions"][1]
            self.assertEqual(entry["sid"], other)
            self.assertEqual(entry["tasks"], [{
                "task_id": task, "title": "后台任务", "state": "dispatched",
            }])
        client.close()
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 0)

    def test_workspace_overview_stops_on_replaced_source(self):
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.open_overview(client, reader)
            self.read_overview(reader)
            moved = self.database.with_suffix(".previous")
            self.database.rename(moved)
            self.fixture("create", self.database)
            event = json.loads(reader.readline(65538))
            self.assertEqual(event["event"], "stream.gap")
            self.assertEqual(event["body"]["reason"], "storage_unavailable")
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)

    def test_task_snapshot_limit_excludes_other_sessions_and_private_fields(self):
        long_title = "桌" * 80
        own = {
            self.fixture("task", self.database, self.session, long_title).strip()
            for _ in range(2)
        }
        foreign = self.fixture("create", self.database).strip()
        self.fixture("task", self.database, foreign)
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.assertEqual(self.hello(client, reader, tasks=True)["caps"],
                             ["sessions", "watch-state", "watch-tasks"])
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            result = self.rpc(client, reader, "task.list", {"sid": self.session, "limit": 1}, "3")
            result = result["result"]
            self.assertTrue(result["truncated"])
            self.assertIsNone(result["next"])
            self.assertEqual(len(result["items"]), 1)
            task = result["items"][0]
            self.assertEqual(task["sid"], self.session)
            self.assertIn(task["task_id"], own)
            self.assertEqual(task["title"], "桌" * 42)
            self.assertEqual(set(task), {"sid", "task_id", "title", "state", "budget"})
            self.assertNotIn("fixture-brief-hidden", json.dumps(result))
        client.close()
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 0)

    def test_task_list_must_match_the_open_session(self):
        foreign = self.fixture("create", self.database).strip()
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, tasks=True)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            result = self.rpc(client, reader, "task.list", {"sid": foreign}, "3")
            self.assertEqual(result["error"]["code"], "E_BAD_PARAMS")
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)

    def test_commit_between_task_snapshot_and_subscribe_is_observed(self):
        own_task = self.fixture("task", self.database, self.session).strip()
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, tasks=True)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            result = self.rpc(client, reader, "task.list", {"sid": self.session}, "3")
            self.assertEqual(result["result"]["items"][0]["state"], "pending")
            self.fixture("dispatch", self.database, own_task)
            self.rpc(client, reader, "subscribe", {"sid": self.session}, "4")
            event = json.loads(reader.readline())
            self.assertEqual(event["event"], "task.changed")
            self.assertEqual(event["seq"], "1")
            self.assertEqual(event["body"]["task_id"], own_task)
            self.assertEqual(event["body"]["state"], "dispatched")
        client.close()
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 0)

    def test_task_replay_pages_and_filters_the_session_and_payload(self):
        first = self.fixture("task", self.database, self.session).strip()
        foreign_session = self.fixture("create", self.database).strip()
        foreign = self.fixture("task", self.database, foreign_session).strip()
        self.fixture("dispatch", self.database, first)
        self.fixture("dispatch", self.database, foreign)
        client, original = self.connected()
        with client.makefile("rb") as reader:
            caps = self.hello(client, reader, replay=True)["caps"]
            self.assertIn("task-replay", caps)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            self.rpc(client, reader, "task.list", {"sid": self.session}, "3")
            anchor = self.rpc(client, reader, "subscribe", {"sid": self.session}, "4")["result"]
            self.assertGreater(int(anchor["task_event_cursor"]), 0)
            client.close()
        original.communicate(timeout=4)
        self.assertEqual(original.returncode, 0)

        # All commits happen before the next connection. 73 records span two pages.
        self.fixture("notes", self.database, foreign)
        self.fixture("notes", self.database, first)
        self.fixture("review", self.database, first)
        self.fixture("done", self.database, first)
        client, resumed = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, replay=True)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            self.rpc(client, reader, "task.list", {"sid": self.session}, "3")
            ack = self.rpc(client, reader, "subscribe", {
                "sid": self.session,
                "after_task_event": anchor["task_event_cursor"],
                "task_db_id": anchor["task_db_id"],
            }, "4")["result"]
            self.assertEqual(ack["task_event_cursor"], anchor["task_event_cursor"])
            records = [json.loads(reader.readline()) for _ in range(73)]
            expected = ["return"] * 70 + ["result", "verdict", "done"]
            self.assertEqual([event["event"] for event in records], ["task.activity"] * len(expected))
            self.assertEqual([int(event["seq"]) for event in records], list(range(1, 74)))
            bodies = [event["body"] for event in records]
            self.assertEqual([body["kind"] for body in bodies], expected)
            self.assertEqual({body["task_id"] for body in bodies}, {first})
            cursors = [int(body["task_event_cursor"]) for body in bodies]
            self.assertEqual(cursors, sorted(set(cursors)))
            self.assertGreater(cursors[0], int(anchor["task_event_cursor"]))
            for body in bodies:
                self.assertEqual(set(body), {"task_id", "task_event_cursor", "kind", "sid", "created_ms"})
            client.settimeout(0.3)
            with self.assertRaises(TimeoutError):
                reader.readline()
            client.close()
        resumed.communicate(timeout=4)
        self.assertEqual(resumed.returncode, 0)

    def test_task_replay_rejects_wrong_database_and_foreign_cursor(self):
        foreign = self.fixture("create", self.database).strip()
        task = self.fixture("task", self.database, foreign).strip()
        self.fixture("dispatch", self.database, task)
        client, original = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, replay=True)
            self.rpc(client, reader, "session.open", {"sid": foreign, "mode": "watch"}, "2")
            anchor = self.rpc(client, reader, "subscribe", {"sid": foreign}, "3")["result"]
            client.close()
        original.communicate(timeout=4)
        self.assertGreater(int(anchor["task_event_cursor"]), 0)
        for sid, cursor, database in (
            (foreign, anchor["task_event_cursor"], "0:0"),
            (self.session, anchor["task_event_cursor"], anchor["task_db_id"]),
        ):
            client, bridge = self.connected()
            with client.makefile("rb") as reader:
                self.hello(client, reader, replay=True)
                self.rpc(client, reader, "session.open", {"sid": sid, "mode": "watch"}, "2")
                reply = self.rpc(client, reader, "subscribe", {
                    "sid": sid, "task_db_id": database, "after_task_event": cursor,
                }, "3")
                self.assertEqual(reply["error"]["code"], "E_EVENT_GAP")
            bridge.communicate(timeout=4)
            self.assertEqual(bridge.returncode, 1)

    def test_task_replay_detects_a_replaced_database_file(self):
        task = self.fixture("task", self.database, self.session).strip()
        self.fixture("dispatch", self.database, task)
        client, original = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, replay=True)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            self.rpc(client, reader, "task.list", {"sid": self.session}, "3")
            anchor = self.rpc(client, reader, "subscribe", {"sid": self.session}, "4")["result"]
        client.close()
        original.communicate(timeout=4)
        self.assertEqual(original.returncode, 0)

        original_file = self.database.stat()
        replacement = self.directory / "replacement.db"
        shutil.copyfile(self.database, replacement)
        replacement.replace(self.database)
        self.assertNotEqual(self.database.stat().st_ino, original_file.st_ino)
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            self.hello(client, reader, replay=True)
            self.rpc(client, reader, "session.open", {"sid": self.session, "mode": "watch"}, "2")
            reply = self.rpc(client, reader, "subscribe", {
                "sid": self.session, "task_db_id": anchor["task_db_id"],
                "after_task_event": anchor["task_event_cursor"],
            }, "3")
            self.assertEqual(reply["error"]["code"], "E_EVENT_GAP")
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)

    def test_same_user_observer_refuses_mutating_methods(self):
        before = hashlib.sha256(self.database.read_bytes()).digest()
        client, bridge = self.connected()
        with client.makefile("rb") as reader:
            caps = self.hello(client, reader)["caps"]
            self.assertEqual(caps, ["sessions", "watch-state"])
            row = self.rpc(client, reader, "session.open", {
                "sid": self.session, "mode": "watch",
            }, "2")["result"]["session"]
            self.assertEqual(row["sid"], self.session)
            self.rpc(client, reader, "subscribe", {"sid": self.session}, "3")
            result = self.rpc(client, reader, "turn.submit", {"sid": self.session}, "4")
            self.assertEqual(result["error"]["code"], "E_UNSUPPORTED")
        bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)
        self.assertEqual(hashlib.sha256(self.database.read_bytes()).digest(), before)

    def test_missing_database_is_not_created(self):
        path = self.directory / "absent" / "sessions.db"
        _, bridge = self.connected(path)
        _, err = bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)
        self.assertIn(b"existing database", err)
        self.assertFalse(path.parent.exists())

    def test_symlink_database_is_rejected(self):
        path = self.directory / "linked.db"
        path.symlink_to(self.database)
        _, bridge = self.connected(path)
        _, err = bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)
        self.assertIn(b"existing database", err)

    def test_readonly_handle_prevents_occ_write(self):
        before = hashlib.sha256(self.database.read_bytes()).digest()
        self.fixture("readonly", self.database, self.session)
        self.assertEqual(hashlib.sha256(self.database.read_bytes()).digest(), before)

    def test_old_schema_is_not_migrated(self):
        with sqlite3.connect(self.database) as db:
            db.execute("PRAGMA user_version = 3")
        db.close()
        _, bridge = self.connected()
        _, err = bridge.communicate(timeout=4)
        self.assertEqual(bridge.returncode, 1)
        self.assertIn(b"current schema required", err)
        with sqlite3.connect(self.database) as db:
            self.assertEqual(db.execute("PRAGMA user_version").fetchone(), (3,))
        db.close()

    def test_drive_and_unknown_session_are_rejected(self):
        for sid, mode, error in (
            (self.session, "drive", "E_BAD_PARAMS"),
            ("ses_" + "0" * 32, "watch", "E_NOT_FOUND"),
        ):
            with self.subTest(mode=mode, error=error):
                client, bridge = self.connected()
                with client.makefile("rb") as reader:
                    self.hello(client, reader)
                    result = self.rpc(client, reader, "session.open", {
                        "sid": sid, "mode": mode,
                    }, "2")
                    self.assertEqual(result["error"]["code"], error)
                bridge.communicate(timeout=4)
                self.assertEqual(bridge.returncode, 1)


if __name__ == "__main__":
    unittest.main(verbosity=2)
