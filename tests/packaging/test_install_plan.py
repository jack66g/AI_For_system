#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Test plan data handling and drive the wizard with stub hardware probes."""

import base64
import os
import pathlib
import shutil
import stat
import struct
import subprocess
import tempfile
import unittest


INITRAMFS = pathlib.Path(__file__).resolve().parents[2] / "packaging/initramfs"
PLAN = INITRAMFS / "aik-install-plan.sh"
TUI = INITRAMFS / "aik-install-tui.sh"
SHELL = ["busybox", "ash"] if os.getenv("AIK_TEST_BUSYBOX") == "1" else ["sh"]
DEFAULTS = {
    "plan_version": "1",
    "mode": "interactive",
    "target_disk": "",
    "hostname": "aikernel",
    "timezone": "UTC",
    "locale": "C.UTF-8",
    "keymap": "us",
    "network_mode": "dhcp",
    "network_iface": "",
    "network_address": "",
    "network_gateway": "",
    "network_dns": "1.1.1.1,8.8.8.8",
    "ssh_authorized_key": "",
    "security_profile": "standard",
    "autoreboot": "0",
    "on_error": "shell",
}


def ssh_field(value):
    return struct.pack(">I", len(value)) + value


def ssh_key(key_type, *fields):
    blob = b"".join(ssh_field(field) for field in (key_type.encode("ascii"), *fields))
    return f"{key_type} {base64.b64encode(blob).decode('ascii')} fixture-comment=private"


ED25519 = ssh_key("ssh-ed25519", bytes(range(1, 33)))


def plan_values(path):
    return dict(line.split("=", 1) for line in path.read_text(encoding="ascii").splitlines())


class InstallPlanTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.directory = pathlib.Path(scratch.name)
        self.input = self.directory / "input.env"
        self.output = self.directory / "output.env"

    def load(self, content, mode="", autoreboot=""):
        self.input.write_bytes(content if isinstance(content, bytes) else content.encode("ascii"))
        call = '. "$1"; aik_install_plan_load "$2" "$4" "$5" && aik_install_plan_write "$3"'
        return subprocess.run(
            [*SHELL, "-c", call, "plan-test", PLAN, self.input, self.output, mode, autoreboot],
            cwd=self.directory, capture_output=True, text=True, timeout=10,
        )

    def assert_rejected(self, content, diagnostic):
        result = self.load(content)
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn(diagnostic, result.stderr)
        self.assertFalse(self.output.exists())

    def test_initramfs_script_syntax(self):
        for script in (INITRAMFS / "init", *sorted(INITRAMFS.glob("*.sh"))):
            with self.subTest(script=script.name):
                subprocess.run([*SHELL, "-n", script], check=True)

    def test_defaults_and_explicit_empty_values(self):
        result = self.load("target_disk=\nnetwork_iface=\nplan_version=1")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertEqual(plan_values(self.output), DEFAULTS)
        self.assertEqual(stat.S_IMODE(self.output.stat().st_mode), 0o600)

    def test_auto_accepts_an_explicit_disk_and_respects_overrides(self):
        result = self.load("target_disk=/dev/nvme12n3\nmode=interactive\nautoreboot=0\n", "auto", "1")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(plan_values(self.output), DEFAULTS | {
            "target_disk": "/dev/nvme12n3", "mode": "auto", "autoreboot": "1", "on_error": "poweroff",
        })

    def test_auto_requires_explicit_target_and_static_requires_all_parameters(self):
        self.assert_rejected("mode=auto", "requires target_disk")
        self.assert_rejected("network_mode=static\nnetwork_iface=eth0", "static networking requires")

    def test_static_round_trip_with_public_key_comment(self):
        data = {
            "mode": "auto",
            "on_error": "shell",
            "target_disk": "/dev/sdaa",
            "hostname": "lab-box",
            "network_mode": "static",
            "network_iface": "enp3s0",
            "network_address": "192.0.2.26/27",
            "network_gateway": "192.0.2.1",
            "network_dns": "8.8.8.8,1.1.1.1",
            "ssh_authorized_key": ED25519,
        }
        result = self.load("".join(f"{key}={value}\n" for key, value in data.items()))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(plan_values(self.output), DEFAULTS | data)

    def test_accepts_rsa_and_ecdsa_public_key_wire_formats(self):
        rsa = ssh_key("ssh-rsa", b"\x01\x00\x01", b"\x00\x80" + bytes(range(1, 128)))
        ecdsa = ssh_key("ecdsa-sha2-nistp256", b"nistp256", b"\x04" + bytes(range(1, 65)))
        for key in (rsa, ecdsa):
            with self.subTest(algorithm=key.partition(" ")[0]):
                result = self.load(f"ssh_authorized_key={key}")
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(plan_values(self.output)["ssh_authorized_key"], key)

    def test_invalid_values(self):
        for line in (
            "plan_version=2", "plan_version=1=2", "target_disk=/dev/vda1",
            "target_disk=/dev/nvme1n1p2", "target_disk=/dev/vda/..", "mode=other",
            "timezone=Europe/Paris", "locale=en_US.UTF-8", "keymap=uk",
            "hostname=-node", "hostname=node-", "hostname=node.invalid", "hostname=" + "a" * 64,
            "network_mode=wifi", "network_iface=lo", "network_iface=../x",
            "network_address=192.0.2.2/33", "network_address=192.0.2.999/24",
            "network_gateway=192.0.2.01", "network_dns=1.1.1.1,,8.8.8.8",
            "ssh_authorized_key=ssh-ed25519 AAAA",
            "ssh_authorized_key=" + ED25519.replace("ssh-ed25519", "ssh-rsa"),
            "ssh_authorized_key=non-public-key-input",
            "security_profile=hardened", "autoreboot=2", "on_error=reboot",
        ):
            with self.subTest(key=line.split("=", 1)[0]):
                self.assert_rejected(line, line.split("=", 1)[0])

    def test_unknown_duplicate_malformed_and_control_input(self):
        self.assert_rejected("plan_version=1\nunknown_key=1", "unknown key")
        self.assert_rejected("plan_version=1\nplan_version=1", "duplicate")
        self.assert_rejected("plan_version", "expected KEY=value")
        self.assert_rejected(b"plan_ver\x00sion=1", "printable ASCII")
        self.assert_rejected(b"plan_version=1\r\n", "printable ASCII")

    def test_values_are_plain_text(self):
        self.assert_rejected("hostname=$(touch ran)", "hostname")
        self.assertFalse((self.directory / "ran").exists())

    def test_invalid_plan_cannot_replace_existing_output(self):
        self.output.write_text("prior\n", encoding="ascii")
        result = self.load("plan_version=2")
        self.assertEqual(result.returncode, 2)
        self.assertEqual(self.output.read_text(encoding="ascii"), "prior\n")
        self.assertEqual(list(self.directory.glob("output.env.*")), [])

    def test_valid_write_atomically_replaces_output_with_private_mode(self):
        self.output.write_text("prior\n", encoding="ascii")
        self.output.chmod(0o644)
        prior_inode = self.output.stat().st_ino
        result = self.load("hostname=node")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(plan_values(self.output)["hostname"], "node")
        self.assertEqual(stat.S_IMODE(self.output.stat().st_mode), 0o600)
        self.assertNotEqual(self.output.stat().st_ino, prior_inode)


class InstallerWizardTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.directory = pathlib.Path(scratch.name)
        self.library = self.directory / "lib"
        self.media = self.directory / "media"
        self.library.mkdir()
        self.media.mkdir()
        shutil.copy(PLAN, self.library)
        (self.library / "aik-install-probe.sh").write_text(
            'aik_install_disk_candidates() { printf "%s" "$TEST_INSTALL_DISKS"; }\n'
            'aik_install_network_ifaces() { printf "%s" "$TEST_INSTALL_IFACES"; }\n',
            encoding="ascii",
        )
        (self.media / "aik-version").write_text("0.1.0-alpha.18.0\n", encoding="ascii")
        (self.media / "aik-edition").write_text("console\n", encoding="ascii")
        self.output = self.directory / "confirmed.env"

    def run_tui(self, responses, disks="/dev/vda\n", ifaces="eth0\neth1\n", sep="\n"):
        env = dict(os.environ, AIK_INSTALL_LIB_DIR=str(self.library),
                   AIK_INSTALL_MEDIA_DIR=str(self.media), TEST_INSTALL_DISKS=disks,
                   TEST_INSTALL_IFACES=ifaces)
        return subprocess.run(
            [*SHELL, TUI, self.output], input=sep.join([*responses, ""]).encode("ascii"),
            env=env, cwd=self.directory, capture_output=True, timeout=10,
        )

    def test_crlf_default_install_and_both_confirmations(self):
        result = self.run_tui(["", "", "yes", "", "", "", "", "", "", "y"], sep="\r\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(b"ALL DATA WILL BE ERASED", result.stdout)
        self.assertIn(b"Proceed? [y/N]", result.stdout)
        self.assertEqual(plan_values(self.output), DEFAULTS | {"target_disk": "/dev/vda"})

    def test_back_retains_hostname_and_static_interface_must_exist(self):
        result = self.run_tui([
            "", "2", "yes", "node-1", "b", "", "", "", "",
            "static", "eth9", "eth1", "192.0.2.31/24", "192.0.2.1", "",
            ED25519, "b", "", "y",
        ], disks="/dev/vda\n/dev/vdb\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(b"Hostname [node-1]", result.stdout)
        self.assertIn(b"Select a listed wired interface.", result.stdout)
        self.assertIn(b"SSH public key: provided", result.stdout)
        self.assertNotIn(b"fixture-comment", result.stdout)
        values = plan_values(self.output)
        self.assertEqual(values["target_disk"], "/dev/vdb")
        self.assertEqual(values["hostname"], "node-1")
        self.assertEqual(values["network_iface"], "eth1")
        self.assertEqual(values["ssh_authorized_key"], ED25519)

    def test_decline_quit_and_eof_leave_plan_absent(self):
        for responses in (
            ["", "", ""], ["", "", "y", "q"], ["", ""],
            ["", "", "yes", "", "", "", "", "", "", "N"],
        ):
            with self.subTest(responses=responses):
                result = self.run_tui(responses)
                self.assertEqual(result.returncode, 7)
                self.assertFalse(self.output.exists())

    def test_no_eligible_disks_and_missing_edition(self):
        result = self.run_tui([], disks="")
        self.assertEqual(result.returncode, 3)
        self.assertIn(b"No eligible installation disk", result.stderr)
        (self.media / "aik-edition").unlink()
        result = self.run_tui([])
        self.assertEqual(result.returncode, 3)
        self.assertIn(b"Installation media is incomplete", result.stderr)
        self.assertFalse(self.output.exists())


if __name__ == "__main__":
    unittest.main()
