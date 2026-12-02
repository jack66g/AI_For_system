#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Exercise ISO rescue choices and mount cleanup without accessing disks."""

from pathlib import Path
import subprocess
import tempfile
import unittest


RESCUE = Path(__file__).resolve().parents[2] / "packaging/initramfs/aik-install-rescue.sh"


class RescueTest(unittest.TestCase):
    def shell(self, code, *args, stdin=""):
        return subprocess.run(["sh", "-c", '. "$1"; shift; ' + code, "rescue-test", RESCUE, *args],
                              text=True, input=stdin, capture_output=True, check=False)

    def test_blkid_identity_and_exit_status(self):
        probe = '''
          blkid() { printf 'TYPE=%s\\nLABEL=%s\\n' "$test_type" "$test_label"; return "$test_rc"; }
          test_type=$1 test_label=$2 test_rc=$3
          aik_rescue_is_root /dev/vda2
        '''
        for kind, label, rc, accepted in (
            ("ext4", "aikernel-root", "0", True),
            ("xfs", "aikernel-root", "0", False),
            ("ext4", "other", "0", False),
            ("ext4", "aikernel-root", "8", False),
        ):
            with self.subTest(kind=kind, label=label, rc=rc):
                self.assertEqual(self.shell(probe, kind, label, rc).returncode == 0, accepted)

    def test_select_defaults_and_retries(self):
        first = self.shell('aik_rescue_select /dev/vda2')
        self.assertEqual((first.returncode, first.stdout, first.stderr), (0, "/dev/vda2\n", ""))
        second = self.shell('aik_rescue_select /dev/sda2 /dev/vda2', stdin="3\n2\n")
        self.assertEqual((second.returncode, second.stdout), (0, "/dev/vda2\n"))
        self.assertIn("1) /dev/sda2", second.stderr)
        self.assertIn("Enter a listed number or q.", second.stderr)
        self.assertEqual(self.shell('aik_rescue_select /dev/sda2 /dev/vda2', stdin="q\n").returncode, 7)

    def test_readonly_default_and_explicit_write_choice(self):
        self.assertEqual(self.shell('aik_rescue_access', stdin="\n").stdout, "ro\n")
        self.assertEqual(self.shell('aik_rescue_access', stdin="y\nrw\n").stdout, "rw\n")
        self.assertEqual(self.shell('aik_rescue_access', stdin="q\n").returncode, 7)
        self.assertEqual(self.shell('aik_rescue_access').returncode, 7)

    def run_mock_mount(self, root, mode, failure="", shell_rc="0"):
        mock = '''
          fixture=$1
          access=$2
          fail_target=$3
          fixture_shell_rc=$4
          mktemp() { printf '%s\\n' "$fixture"; }
          mount() {
            printf 'MOUNT %s\\n' "$*"
            for last do :; done
            [ "$last" != "$fail_target" ]
          }
          umount() { printf 'UMOUNT %s\\n' "$1"; }
          rmdir() { printf 'RMDIR %s\\n' "$1"; }
          env() { printf 'SHELL %s\\n' "$*"; return "$fixture_shell_rc"; }
          aik_rescue_mount /dev/vda2 "$access"
        '''
        return self.shell(mock, root, mode, failure, shell_rc)

    def test_mounts_readonly_without_replay_and_unmounts_reverse(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            for name in ("dev", "proc", "sys"):
                (root / name).mkdir()
            result = self.run_mock_mount(root, "ro")
            self.assertEqual(result.returncode, 0, result.stderr)
            lines = result.stdout.splitlines()
            self.assertEqual(lines[0], f"MOUNT -t ext4 -o ro,noload /dev/vda2 {root}")
            self.assertIn(f"chroot {root} /bin/bash --noprofile --norc -i", result.stdout)
            self.assertEqual([line for line in lines if line.startswith("UMOUNT ")],
                             [f"UMOUNT {root / name}" for name in ("sys", "proc", "dev", "")])
            self.assertEqual(lines[-1], "Rescue mounts released.")

    def test_partial_bind_failure_releases_only_owned_mounts(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            for name in ("dev", "proc", "sys"):
                (root / name).mkdir()
            result = self.run_mock_mount(root, "rw", root / "proc")
            self.assertEqual(result.returncode, 5)
            self.assertIn(f"MOUNT -t ext4 -o rw /dev/vda2 {root}", result.stdout)
            self.assertNotIn("SHELL ", result.stdout)
            self.assertEqual([line for line in result.stdout.splitlines() if line.startswith("UMOUNT ")],
                             [f"UMOUNT {root / 'dev'}", f"UMOUNT {root}"])

    def test_symlink_bind_target_cannot_escape_chroot(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "dev").symlink_to("/dev", target_is_directory=True)
            result = self.run_mock_mount(root, "ro")
            self.assertEqual(result.returncode, 5)
            self.assertIn("real /dev directory", result.stderr)
            self.assertNotIn("-o bind", result.stdout)
            self.assertIn(f"UMOUNT {root}", result.stdout)


if __name__ == "__main__":
    unittest.main()
