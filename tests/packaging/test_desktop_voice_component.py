#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Verify W-7 voice registration, locking, ownership and model separation."""

import fcntl
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
COMPONENT = "aik-desktop-voice"
PAYLOAD = "usr/local/libexec/aikernel/desktop-voice"
UPGRADE = ROOT / "factory/usr/local/sbin/aik-upgrade"


class VoiceComponentTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.stage = Path(directory.name)
        self.root = self.stage / "root"
        self.core = self.root / "usr/local/bin/occ"
        for directory in (self.root, self.root / "usr", self.root / "usr/local", self.core.parent):
            directory.mkdir(mode=0o755)
        shutil.copyfile("/bin/true", self.core)
        self.core.chmod(0o755)
        target = self.core.with_name("aik-console")
        target.write_bytes(b"#!/bin/sh\nexit 0\n")
        target.chmod(0o755)
        binaries = self.stage / "payload"
        binaries.mkdir()
        for name in ("arecord.bin", "whisper-cli.bin", "libasound.so.2"):
            shutil.copyfile(self.core, binaries / name)
        for name in ("WHISPER-LICENSE", "ALSA-LICENSE", "ALSA-NOTICES", "SOURCE.txt"):
            (binaries / name).write_text("fixture metadata\n")
        self.package = self.stage / "voice.tar.gz"
        subprocess.run([sys.executable, str(ROOT / "build/desktop_component_pkg.py"),
                        str(self.package), "--voice-runtime", str(binaries),
                        "--occ", str(self.core)], check=True, capture_output=True)
        self.model = self.root / "home/admin/.local/share/aikernel/voice/ggml-tiny.bin"
        self.model.parent.mkdir(parents=True)
        self.model.write_bytes(b"independent account state")

    @staticmethod
    def digest(path):
        return hashlib.sha256(path.read_bytes()).hexdigest()

    def invoke(self, *args, ok=True, check=None):
        result = subprocess.run([str(UPGRADE), *map(str, args)], capture_output=True, text=True,
                                env={**os.environ, "AIK_UPGRADE_ROOT": str(self.root)})
        self.assertEqual(result.returncode == 0, ok, result.stdout + result.stderr)
        if check:
            self.assertIn(check, result.stdout + result.stderr)
        return result.stdout

    def install(self, path=None, sha=None, **checks):
        path = self.package if path is None else path
        return self.invoke("install", "userland", "--component", COMPONENT,
                           path, self.digest(path) if sha is None else sha, **checks)

    def test_lock_and_remove_leave_user_and_core_unchanged(self):
        self.assertFalse(json.loads(self.invoke("status", "components", COMPONENT))["installed"])
        self.assertTrue(json.loads(self.install())["installed"])
        installed = self.root / PAYLOAD
        self.assertEqual((installed / "arecord").stat().st_mode & 0o777, 0o755)
        self.assertEqual((installed / "alsa.conf").stat().st_mode & 0o777, 0o644)
        self.assertEqual((installed / "libasound.so.2").stat().st_mode & 0o777, 0o644)
        lock = self.root / "var/lib/aikernel/components/desktop-voice.lock"
        old = (self.digest(self.core), self.digest(self.model))
        with lock.open("rb") as handle:
            fcntl.flock(handle, fcntl.LOCK_SH | fcntl.LOCK_NB)
            self.invoke("uninstall", "component", COMPONENT, ok=False, check="voice operation")
            self.assertTrue((installed / "arecord").is_file())
        self.assertFalse(json.loads(self.invoke("uninstall", "component", COMPONENT))["installed"])
        self.assertFalse(installed.exists())
        self.assertEqual((self.digest(self.core), self.digest(self.model)), old)
        self.assertTrue(json.loads(self.install())["installed"])

    def test_bad_digest_wrong_core_and_extra_model_are_rejected(self):
        self.install(sha="0" * 64, ok=False, check="SHA-256 mismatch")
        previous = self.core.read_bytes()
        self.core.write_bytes(previous + b"another build")
        self.install(ok=False, check="installed occ does not match")
        self.core.write_bytes(previous)
        modified = self.stage / "with-extras.tar.gz"
        with tarfile.open(self.package, "r:gz") as src, tarfile.open(modified, "w:gz") as out:
            for item in src:
                out.addfile(item, src.extractfile(item))
            extra = tarfile.TarInfo("files/" + PAYLOAD + "/ggml-tiny.bin")
            extra.size = len(b"unexpected payload")
            out.addfile(extra, io.BytesIO(b"unexpected payload"))
        self.install(path=modified, ok=False, check="unexpected")
        self.assertFalse((self.root / PAYLOAD).exists())

    def test_generic_update_cannot_write_into_voice_component(self):
        ordinary = self.stage / "ordinary.tar.gz"
        data = b"unregistered update"
        destination = f"/{PAYLOAD}/arecord"
        manifest = f"{hashlib.sha256(data).hexdigest()}\t0755\troot:root\tf\t{destination}\n"
        with tarfile.open(ordinary, "w:gz") as tar:
            for name, content in (("manifest.tsv", manifest.encode()), ("files" + destination, data)):
                member = tarfile.TarInfo(name)
                member.size = len(content)
                tar.addfile(member, io.BytesIO(content))
        self.invoke("install", "userland", ordinary, ok=False, check="belongs to the component channel")
        self.assertFalse((self.root / PAYLOAD).exists())


if __name__ == "__main__":
    unittest.main()
