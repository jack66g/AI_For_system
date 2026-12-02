#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Check the P0 install plan library and initramfs script syntax."""

import pathlib
import subprocess
import tempfile
import unittest


INITRAMFS = pathlib.Path(__file__).resolve().parents[2] / "packaging/initramfs"
PLAN = INITRAMFS / "aik-install-plan.sh"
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


class InstallPlanTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.directory = pathlib.Path(scratch.name)

    def load(self, content):
        plan = self.directory / "plan.env"
        plan.write_text(content, encoding="ascii")
        return subprocess.run(
            ["sh", "-c", '. "$1"; aik_install_plan_load "$2"', "install-plan-check", PLAN, plan],
            cwd=self.directory,
            capture_output=True,
            text=True,
        )

    def assert_defaults(self, result):
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, "".join(f"{key}={value}\n" for key, value in DEFAULTS.items()))

    def assert_rejected(self, content, diagnostic):
        result = self.load(content)
        self.assertEqual(result.returncode, 2)
        self.assertEqual(result.stdout, "")
        self.assertIn(diagnostic, result.stderr)

    def test_initramfs_script_syntax(self):
        for script in (INITRAMFS / "init", *sorted(INITRAMFS.glob("*.sh"))):
            with self.subTest(script=script.name):
                subprocess.run(["sh", "-n", script], check=True)

    def test_omitted_fields_get_defaults(self):
        self.assert_defaults(self.load(""))

    def test_explicit_defaults_including_empty_values_and_unterminated_line(self):
        self.assert_defaults(self.load("target_disk=\nnetwork_iface=\nplan_version=1"))

    def test_unsupported_values(self):
        for line in ("plan_version=2", "plan_version=1=2", "timezone=Europe/Paris",
                     "locale=en_US.UTF-8", "keymap=uk", "mode=auto"):
            with self.subTest(line=line):
                self.assert_rejected(line, "Unsupported value")

    def test_unknown_key(self):
        self.assert_rejected("plan_version=1\nunknown_key=1", "Unknown key")

    def test_malformed_assignment(self):
        self.assert_rejected("plan_version", "Expected KEY=value")

    def test_values_are_plain_text(self):
        self.assert_rejected("plan_version=$(touch ran)", "Unsupported value")
        self.assertFalse((self.directory / "ran").exists())


if __name__ == "__main__":
    unittest.main()
