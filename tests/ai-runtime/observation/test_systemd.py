#!/usr/bin/env python3
import hashlib
import json
import os
from pathlib import Path
import select
import stat
import subprocess
import sys
import tempfile
import time
import unittest


BRIDGE, PREVIEW, FIXTURE = [Path(arg).resolve() for arg in sys.argv[1:4]]
del sys.argv[1:4]
UNIT_DIR = Path(__file__).resolve().parents[3] / "user/ai-runtime/observation/systemd"


def ctl(*args, check=True):
    return subprocess.run(
        ["systemctl", "--user", "--no-pager", *args],
        check=check, capture_output=True, text=True, timeout=10,
    )


def unit_path(path):
    return json.dumps(str(path).replace("%", "%%"), ensure_ascii=False)


class UserSocketTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="aik-dsk-seat-")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.name = self.root.name
        self.socket_name = self.name + ".socket"
        self.service_name = self.name + "@.service"
        self.runtime = self.root / "runtime"
        self.runtime.mkdir(mode=0o700)
        self.socket = self.runtime / "aikernel/occ-watch.sock"
        self.database = self.root / "sessions.db"
        home = self.root / "home"
        home.mkdir(mode=0o700)
        original_runtime = os.environ.get("XDG_RUNTIME_DIR") or f"/run/user/{os.getuid()}"
        self.link_dir = Path(original_runtime) / "systemd/user"
        self.env = {**os.environ, "HOME": str(home), "XDG_RUNTIME_DIR": str(self.runtime)}
        self.addCleanup(lambda: self.assertEqual(list(home.iterdir()), []))
        self.session = self.fixture("create", self.database).strip()
        self.other = self.fixture("create", self.database).strip()
        self.task = self.fixture("task", self.database, self.session, "主桌面任务").strip()
        self.fixture("task", self.database, self.other, "另一观察端任务")
        self.units = {}
        for filename, template, substitutions in (
            (self.socket_name, "aik-occ-watch.socket", {
                "ListenStream=%t/aikernel/occ-watch.sock": "ListenStream=" + str(self.socket),
            }),
            (self.service_name, "aik-occ-watch@.service", {
                "PartOf=aik-occ-watch.socket": "PartOf=" + self.socket_name,
                "ExecStart=/usr/local/libexec/aikernel/desktop/aik-occ-watch %h/.occ/sessions.db":
                    "ExecStart=" + unit_path(BRIDGE) + " " + unit_path(self.database),
            }),
        ):
            path = self.root / filename
            contents = (UNIT_DIR / template).read_text(encoding="utf-8")
            for before, after in substitutions.items():
                self.assertEqual(contents.count(before), 1)
                contents = contents.replace(before, after)
            path.write_text(contents, encoding="utf-8")
            link = self.link_dir / filename
            self.assertFalse(link.exists() or link.is_symlink())
            self.units[link] = path
        self.addCleanup(self.stop_and_unlink)
        ctl("link", "--runtime", *map(str, self.units.values()))
        for link, target in self.units.items():
            self.assertTrue(link.is_symlink())
            self.assertEqual(link.resolve(), target)

    def fixture(self, *args):
        return subprocess.check_output(
            [FIXTURE, *args], env=self.env, timeout=4, text=True, encoding="utf-8",
        )

    def stop_and_unlink(self):
        if not self.units:
            return
        ctl("stop", self.socket_name, check=False)
        for link, target in self.units.items():
            if link.is_symlink() and link.resolve() == target:
                link.unlink()
        ctl("daemon-reload")
        self.units.clear()

    def workers(self):
        return ctl("list-units", "--type=service", "--state=running",
                   "--plain", "--no-legend", self.name + "@*.service").stdout.splitlines()

    def run_preview(self, sid, follow=False):
        args = [PREVIEW, *(["--follow"] if follow else []), sid]
        proc = subprocess.Popen(
            args, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=self.env,
        )
        self.addCleanup(self.stop_preview, proc)
        return proc

    @staticmethod
    def stop_preview(proc):
        if proc.poll() is None:
            proc.terminate()
        try:
            proc.communicate(timeout=4)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.communicate(timeout=4)

    def wait_output(self, proc, output, expected):
        deadline = time.monotonic() + 8
        while expected not in output:
            ready, _, _ = select.select([proc.stdout], [], [], max(0, deadline - time.monotonic()))
            self.assertTrue(ready, f"Timed out waiting for {expected!r}, stdout={output!r}")
            data = os.read(proc.stdout.fileno(), 4096)
            if not data:
                _, err = proc.communicate(timeout=4)
                self.fail(f"Preview closed, stderr={err!r}")
            output.extend(data)

    def test_socket_lifecycle_concurrent_clients_and_fresh_reconnect(self):
        ctl("start", self.socket_name)
        self.assertTrue(stat.S_ISSOCK(self.socket.stat().st_mode))
        self.assertEqual(stat.S_IMODE(self.socket.stat().st_mode), 0o600)
        self.assertEqual(self.socket.stat().st_uid, os.getuid())
        self.assertEqual(stat.S_IMODE(self.socket.parent.stat().st_mode), 0o700)
        self.assertEqual(self.workers(), [])

        main = self.run_preview(self.session, follow=True)
        other = self.run_preview(self.other)
        first, second = bytearray(), bytearray()
        self.wait_output(main, first, b"Listening for session events.")
        self.wait_output(other, second, b"Listening for session events.")
        self.assertIn("主桌面任务".encode(), first)
        self.assertNotIn("另一观察端任务".encode(), first)
        self.assertIn("另一观察端任务".encode(), second)
        self.assertNotIn("主桌面任务".encode(), second)
        workers = self.workers()
        self.assertEqual(len(workers), 2)
        for worker in workers:
            unit = worker.split()[0]
            pid = int(ctl("show", "-p", "MainPID", "--value", unit).stdout)
            self.assertGreater(pid, 0)
            self.assertEqual(Path(f"/proc/{pid}").stat().st_uid, os.getuid())
        self.fixture("dispatch", self.database, self.task)
        self.wait_output(main, first, b"Task activity: dispatch\n")

        ctl("stop", self.socket_name)
        self.assertFalse(self.socket.exists())
        self.assertEqual(self.workers(), [])
        self.wait_output(main, first, b"Waiting to reconnect and load a fresh snapshot.")
        out, err = other.communicate(timeout=4)
        self.assertEqual((other.returncode, err), (0, b""))
        self.assertIn(b"Session event stream disconnected.", out)

        self.fixture("running", self.database, self.session)
        self.fixture("review", self.database, self.task)
        self.fixture("done", self.database, self.task)
        before = hashlib.sha256(self.database.read_bytes()).digest()
        ctl("start", self.socket_name)
        self.wait_output(main, first, b"Status: running\n")
        self.wait_output(main, first, b"Agent task: done\n")
        self.wait_output(main, first, b"Task activity: done\n")
        events = [line.partition(b": ")[2] for line in first.splitlines()
                  if line.startswith(b"Task activity: ")]
        self.assertEqual(events, [b"dispatch", b"result", b"verdict", b"done"])
        self.assertEqual(first.count(b"AIKernel | Read-only desktop preview"), 2)
        self.assertEqual(len(self.workers()), 1)
        self.assertEqual(hashlib.sha256(self.database.read_bytes()).digest(), before)
        ctl("stop", self.socket_name)
        self.assertFalse(self.socket.exists())
        self.assertEqual(self.workers(), [])
        self.assertEqual(hashlib.sha256(self.database.read_bytes()).digest(), before)
        links = tuple(self.units)
        self.stop_and_unlink()
        self.assertFalse(any(link.exists() or link.is_symlink() for link in links))
        self.assertEqual(hashlib.sha256(self.database.read_bytes()).digest(), before)
        print("two same-UID workers; stop removed workers and socket; restart restored session and task")
        print("runtime links removed; database SHA-256 unchanged by activation and teardown")


if __name__ == "__main__":
    unittest.main(verbosity=2)
