#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Exercise factory account staging and the first-admin account path."""

from contextlib import redirect_stderr, redirect_stdout
import importlib.machinery
import importlib.util
import io
import os
from pathlib import Path
import shutil
import tarfile
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
SHADOW_FIXTURE = b"root:fixture:9:0:99999:7:::\noperator:unchanged:8:0:99999:7:::\n"
SHADOW_LOCKED = SHADOW_FIXTURE.replace(b"root:fixture:", b"root:!:")


def load_script(name, path):
    loader = importlib.machinery.SourceFileLoader(name, str(path))
    module = importlib.util.module_from_spec(importlib.util.spec_from_loader(name, loader))
    loader.exec_module(module)
    return module


factory = load_script("lock_root_password", ROOT / "packaging/iso/lock_root_password.py")
ctl = load_script("aikctl", ROOT / "user/services/aikctl/aikctl")


class FactoryRootPasswordTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.scratch = Path(scratch.name)
        self.seed = self.scratch / "seed"
        (self.seed / "etc").mkdir(parents=True)
        (self.seed / factory.SHADOW).write_bytes(SHADOW_FIXTURE)
        self.staged = self.scratch / "staged"
        shutil.copytree(self.seed, self.staged)
        self.shadow = self.staged / factory.SHADOW
        self.backup = self.staged / factory.SHADOW_BACKUP

    def make_tar(self):
        archive = self.scratch / "rootfs.tar"
        with tarfile.open(archive, "w") as tar:
            tar.add(self.staged, arcname=".")
        return archive

    def test_locks_both_copies_and_preserves_metadata(self):
        self.backup.write_bytes(SHADOW_FIXTURE.replace(b":9:", b":7:"))
        for path in (self.shadow, self.backup):
            path.chmod(0o640)
            os.utime(path, ns=(111_000_000_000, 222_000_000_000))
        prior_stats = [path.stat() for path in (self.shadow, self.backup)]
        factory.lock_staged_root(self.staged)
        factory.lock_staged_root(self.staged)
        for path, prior in zip((self.shadow, self.backup), prior_stats):
            after = path.stat()
            for attr in ("st_mode", "st_uid", "st_gid", "st_ino", "st_atime_ns", "st_mtime_ns"):
                self.assertEqual(getattr(after, attr), getattr(prior, attr), attr)
        self.assertEqual(self.shadow.read_bytes(), SHADOW_LOCKED)
        self.assertEqual(self.backup.read_bytes(), SHADOW_LOCKED.replace(b":9:", b":7:"))
        self.assertEqual((self.seed / factory.SHADOW).read_bytes(), SHADOW_FIXTURE)
        factory.verify_tar(self.make_tar())

    def test_backup_is_optional_but_if_present_must_be_locked(self):
        factory.lock_staged_root(self.staged)
        factory.verify_tar(self.make_tar())
        self.backup.write_bytes(SHADOW_FIXTURE.replace(b"root:fixture:", b"root:!fixture:"))
        with self.assertRaisesRegex(ValueError, "shadow-.*cleared and locked"):
            factory.verify_tar(self.make_tar())

    def test_rejects_malformed_backup_before_updating_primary(self):
        self.backup.write_bytes(b"root:fixture:9\n")
        with self.assertRaisesRegex(ValueError, "shadow-.*malformed"):
            factory.lock_staged_root(self.staged)
        self.assertEqual(self.shadow.read_bytes(), SHADOW_FIXTURE)

    def test_rejects_symlink_shadow(self):
        self.backup.symlink_to(self.seed / factory.SHADOW)
        with self.assertRaisesRegex(ValueError, "shadow-.*regular file"):
            factory.lock_staged_root(self.staged)
        self.assertEqual((self.seed / factory.SHADOW).read_bytes(), SHADOW_FIXTURE)
        self.shadow.write_bytes(SHADOW_LOCKED)
        with self.assertRaisesRegex(ValueError, "shadow-.*regular file"):
            factory.verify_tar(self.make_tar())


class FirstAdminTest(unittest.TestCase):
    def add_user(self, name, from_gate, *, exists=False, gate_group=True,
                 fail_password=False, fail_store=False):
        args = SimpleNamespace(name=name, from_gate=from_gate, wheel=from_gate)
        existing_row = {"name": name, "hash": "fixture"} if from_gate else None

        def run(argv):
            if argv[:2] == ["usermod", "-p"] and fail_password:
                return 1, "fixture failure"
            return 0, ""

        with (
            patch.multiple(ctl, _need_root=lambda _: True, _gate_path=lambda: "fixture",
                           gate_read=lambda _: ([], []), gate_row_find=lambda *_: existing_row,
                           _os_user_exists=lambda _: exists, _pw_acquire=lambda _: ("fixture", None),
                           _pw_hash=lambda _: "fixture", _home_skeleton=lambda _: ([], None)),
            patch.object(ctl, "_user_store_dirs",
                         return_value=([], "fixture store failure" if fail_store else None)) as store_dirs,
            patch.object(ctl, "_run_cmd", side_effect=run) as run_cmd,
            patch.object(ctl, "gate_write", return_value=None) as write_gate,
            patch.object(ctl.grp, "getgrnam", side_effect=None if gate_group else KeyError),
            patch.object(ctl.pwd, "getpwnam", return_value=SimpleNamespace(pw_uid=1000)),
            redirect_stdout(io.StringIO()),
            redirect_stderr(io.StringIO()),
        ):
            status = ctl._user_add_impl(args)
            if not exists and not fail_password:
                store_dirs.assert_called_once_with(name)
        return status, [call.args[0] for call in run_cmd.call_args_list], write_gate.call_count

    def test_shell_selection_respects_gate_and_user(self):
        for name, from_gate, gate_group, shell in (
            ("admin", True, True, "/bin/bash"),
            ("admin", True, False, "/bin/bash"),
            ("admin", False, True, "/bin/sh"),
            ("operator", True, True, "/bin/sh"),
            ("operator", False, True, "/bin/sh"),
        ):
            with self.subTest(name=name, from_gate=from_gate, gate_group=gate_group):
                status, commands, gate_writes = self.add_user(name, from_gate, gate_group=gate_group)
                group_args = ["-G", "aik-gate"] if gate_group else []
                self.assertEqual(status, 0)
                self.assertEqual(commands[0], ["useradd", "-m", "-s", shell, *group_args, name])
                self.assertEqual(gate_writes, 0 if from_gate else 1)

    def test_existing_admin_is_untouched(self):
        self.assertEqual(self.add_user("admin", True, exists=True), (0, [], 0))

    def test_password_failure_removes_new_account_and_keeps_gate(self):
        status, commands, gate_writes = self.add_user("admin", True, fail_password=True)
        self.assertEqual(status, 1)
        self.assertEqual(commands[-1], ["userdel", "-r", "admin"])
        self.assertEqual(gate_writes, 0)

    def test_store_failure_rolls_back_new_account_and_keeps_gate(self):
        status, commands, gate_writes = self.add_user("admin", True, fail_store=True)
        self.assertEqual(status, 1)
        self.assertEqual(commands[-1], ["userdel", "-r", "admin"])
        self.assertEqual(gate_writes, 0)


if __name__ == "__main__":
    unittest.main()
