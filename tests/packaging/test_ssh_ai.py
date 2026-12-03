#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Exercise the SSH entry with a real PTY and isolated logger and OCC stubs."""

import json
import os
from pathlib import Path
import pty
import shlex
import subprocess
import sys
import tempfile
import unittest


AI = Path(__file__).resolve().parents[2] / "factory/usr/local/bin/ai"
FLAGS = ("OCC_NETCFG_TOOLS", "OCC_READ_TOOLS", "OCC_RECALL_TOOL")


class SshEntryTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.scratch = Path(scratch.name)
        self.log = self.scratch / "logger.args"
        self.install_script("logger", """#!/bin/sh
printf '%s\\n' "$@" > "$TEST_LOG"
exit "${TEST_LOGGER_EXIT:-0}"
""")
        occ = self.install_script("occ", f"""#!{sys.executable}
import json
import os
import sys
print(json.dumps({{
    "uid": os.getuid(),
    "home": os.environ.get("HOME"),
    "flags": [os.environ.get(flag) for flag in {FLAGS!r}],
    "gate": [os.environ.get("AIK_CONSOLE_AUTHED"), os.environ.get("AIK_CONSOLE_GATE_ONLY")],
    "already_logged_in": os.environ.get("AIK_CONSOLE_GATE_SKIP"),
    "args": sys.argv[1:],
}}))
sys.exit(42)
""")
        source = AI.read_text(encoding="ascii")
        needle = 'exec /usr/local/bin/occ "$@"'
        self.assertEqual(source.count(needle), 1)
        self.wrapper = self.install_script(
            "ai", source.replace(needle, f'exec {shlex.quote(str(occ))} "$@"')
        )
        self.env = dict(os.environ, PATH=f"{self.scratch}:{os.defpath}",
                        HOME=str(self.scratch), TEST_LOG=str(self.log),
                        USER="spoofed-environment-user", LOGNAME="spoofed-logname",
                        AIK_CONSOLE_AUTHED="1", AIK_CONSOLE_GATE_ONLY="1",
                        AIK_CONSOLE_GATE_SKIP="0",
                        **{flag: "0" for flag in FLAGS})

    def install_script(self, name, source):
        path = self.scratch / name
        path.write_text(source, encoding="ascii")
        path.chmod(0o755)
        return path

    def run_ai(self, *args, with_pty, ssh_tty=True):
        if not with_pty:
            return subprocess.run([self.wrapper, *args], stdin=subprocess.DEVNULL,
                                  capture_output=True, text=True, env=self.env, timeout=5)
        master, slave = pty.openpty()
        try:
            env = {**self.env, "SSH_TTY": os.ttyname(slave) if ssh_tty else ""}
            return subprocess.run([self.wrapper, *args], stdin=slave,
                                  capture_output=True, text=True, env=env, timeout=5)
        finally:
            os.close(slave)
            os.close(master)

    def test_no_pty_refuses_before_logging_or_exec(self):
        result = self.run_ai("--help", with_pty=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("interactive terminal required (ssh -t)", result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertFalse(self.log.exists())

    def test_local_pty_cannot_be_logged_as_ssh(self):
        result = self.run_ai(with_pty=True, ssh_tty=False)
        self.assertEqual(result.returncode, 2)
        self.assertIn("SSH interactive terminal required", result.stderr)
        self.assertFalse(self.log.exists())

    def test_pty_preserves_identity_home_args_and_exec_status(self):
        args = ("--", "two words", "", "$literal")
        result = self.run_ai(*args, with_pty=True)
        self.assertEqual(result.returncode, 42, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual(json.loads(result.stdout), {
            "uid": os.getuid(), "home": str(self.scratch), "args": list(args),
            "flags": ["1", "1", "1"], "gate": [None, None],
            "already_logged_in": "1",
        })
        user = subprocess.check_output(["id", "-un"], text=True).strip()
        uid = subprocess.check_output(["id", "-u"], text=True).strip()
        self.assertEqual(self.log.read_text(encoding="utf-8").splitlines(), [
            "-t", "aik-console", f"session-start channel=ssh user={user} uid={uid}",
        ])

    def test_logger_failure_warns_but_still_execs_occ(self):
        self.env["TEST_LOGGER_EXIT"] = "1"
        result = self.run_ai(with_pty=True)
        self.assertEqual(result.returncode, 42)
        self.assertIn("could not record session start", result.stderr)
        self.assertEqual(json.loads(result.stdout)["flags"], ["1", "1", "1"])

    def test_identity_lookup_failure_refuses_without_fabricating_audit(self):
        self.install_script("id", "#!/bin/sh\nexit 1\n")
        result = self.run_ai(with_pty=True)
        self.assertEqual(result.returncode, 1)
        self.assertIn("could not determine the session identity", result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertFalse(self.log.exists())


if __name__ == "__main__":
    unittest.main()
