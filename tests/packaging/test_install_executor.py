#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Run installer configuration against disposable fixture directories."""

import os
from pathlib import Path
import stat
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2] / "packaging/initramfs"
INFRA = ROOT / "aik-install-infra.sh"
PROBE = ROOT / "aik-install-probe.sh"
KEY = "ssh-ed25519 Zml4dHVyZQ== fixture-only"


class InstallExecutorTest(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.etc = self.root / "etc"
        (self.etc / "default").mkdir(parents=True)
        (self.etc / "systemd/network").mkdir(parents=True)
        (self.root / "root").mkdir()
        (self.etc / "localtime").symlink_to("/usr/share/zoneinfo/UTC")
        (self.etc / "hosts").write_text("127.0.0.1 localhost\n127.0.1.1 aikernel\n::1 localhost\n")
        (self.etc / "resolv.conf").write_text("nameserver 192.0.2.53\n")
        self.wired = self.etc / "systemd/network/80-wired.network"
        self.wired.write_text("[Match]\nName=en* eth*\n\n[Network]\nDHCP=yes\n")

    def apply(self, mode="dhcp", mac="", key=""):
        environment = dict(os.environ, hostname="lab01", timezone="UTC", locale="C.UTF-8",
                           keymap="us", network_mode=mode, network_dns="192.0.2.53,198.51.100.53",
                           network_address="192.0.2.11/24", network_gateway="192.0.2.1",
                           ssh_authorized_key=key)
        return subprocess.run(["sh", "-c", '. "$1"; aik_install_apply_infra "$2" "$3"',
                               "install-test", INFRA, self.root, mac],
                              env=environment, check=True, capture_output=True)

    def test_default_dhcp_preserves_network_and_localtime(self):
        prior = (self.wired.read_bytes(), (self.etc / "resolv.conf").read_bytes())
        result = self.apply()
        self.assertEqual(result.stdout, b"")
        self.assertEqual((self.wired.read_bytes(), (self.etc / "resolv.conf").read_bytes()), prior)
        self.assertFalse((self.etc / "systemd/network/20-aik-install.network").exists())
        self.assertFalse((self.root / "root/.ssh").exists())
        self.assertEqual(os.readlink(self.etc / "localtime"), "/usr/share/zoneinfo/UTC")
        self.assertEqual((self.etc / "hostname").read_text(), "lab01\n")
        self.assertEqual((self.etc / "hosts").read_text(),
                         "127.0.0.1 localhost\n::1 localhost\n127.0.1.1 lab01\n")
        self.assertEqual((self.etc / "timezone").read_text(), "UTC\n")
        self.assertEqual((self.etc / "default/locale").read_text(), "LANG=C.UTF-8\n")
        self.assertEqual((self.etc / "vconsole.conf").read_text(), "KEYMAP=us\n")

    def test_static_uses_mac_and_installs_ssh_key_once(self):
        for _ in range(2):
            result = self.apply("static", "52:54:00:00:00:01", KEY)
            self.assertEqual(result.stdout + result.stderr, b"")
        network = self.etc / "systemd/network/20-aik-install.network"
        self.assertEqual(network.read_text(),
                         "[Match]\nMACAddress=52:54:00:00:00:01\n\n[Network]\nDHCP=no\n"
                         "Address=192.0.2.11/24\nGateway=192.0.2.1\nDNS=192.0.2.53 198.51.100.53\n")
        self.assertEqual(os.readlink(self.etc / "resolv.conf"), "/run/systemd/resolve/stub-resolv.conf")
        self.assertIn("DHCP=yes", self.wired.read_text())
        keyfile = self.root / "root/.ssh/authorized_keys"
        self.assertEqual(keyfile.read_text(), KEY + "\n")
        self.assertEqual(stat.S_IMODE(keyfile.stat().st_mode), 0o600)
        self.assertEqual(stat.S_IMODE(keyfile.parent.stat().st_mode), 0o700)

    def test_only_supported_whole_disk_names(self):
        accepted = {"sda", "sdaa", "vda", "vdab", "nvme0n1", "nvme10n256"}
        rejected = {"", "sda1", "vda3", "nvme0n1p2", "mmcblk0", "loop0", "sr0", "sda/device", "nvme0"}
        for name in sorted(accepted | rejected):
            with self.subTest(name=name):
                result = subprocess.run(["sh", "-c", '. "$1"; aik_install_whole_disk_name "$2"',
                                         "probe-test", PROBE, name], check=False)
                self.assertEqual(result.returncode == 0, name in accepted)


if __name__ == "__main__":
    unittest.main()
