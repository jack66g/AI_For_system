#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Exercise the ISO model check using only synthetic trees and tars."""

import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest


REPO = Path(__file__).resolve().parents[2]
CHECK = REPO / "packaging/iso/check_model_free.py"


class ISOModelFreeTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name) / "root"
        self.root.mkdir()
        self.archive = self.root.parent / "factory.tar"

    def write_file(self, name):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"fixture")
        return path

    def check(self, option, path):
        return subprocess.run(
            [sys.executable, str(CHECK), option, str(path)],
            capture_output=True, text=True, check=False,
        )

    def check_tree_and_tar(self, rejected=None):
        with tarfile.open(self.archive, "w") as archive:
            archive.add(self.root, arcname=".")
        for option, path in (("--root", self.root), ("--tar", self.archive)):
            with self.subTest(check=option, model=rejected):
                result = self.check(option, path)
                if rejected is None:
                    self.assertEqual(result.returncode, 0, result.stderr)
                else:
                    self.assertEqual(result.returncode, 1)
                    self.assertIn("model payload is not allowed", result.stderr)
                    self.assertIn(rejected, result.stderr)

    def test_allows_empty_models_and_ollama_runtime(self):
        for name in ("var/lib/ollama/models/blobs", "home/aiuser/.ollama/models/manifests",
                     "home/admin/.local/share/aikernel/voice"):
            (self.root / name).mkdir(parents=True)
        for name in ("usr/local/bin/ollama", "usr/local/lib/ollama/libggml.so",
                     "etc/systemd/system/ollama.service", "etc/aikernel/models.d/cloud.toml",
                     "var/lib/ollama/.ollama/config.json",
                     "var/lib/ollama/models-cache/metadata"):
            self.write_file(name)
        self.check_tree_and_tar()

    def test_rejects_model_files_and_common_weight_suffixes(self):
        for name in ("var/lib/ollama/models/blobs/sha256-fixture",
                     "var/lib/ollama/models/manifests/registry/name/latest",
                     "root/.ollama/models/manifests/name/latest",
                     "var/lib/ollama/.ollama/models/entry",
                     "opt/elsewhere/weight.GGUF",
                     "opt/elsewhere/shard-00001-of-00002.safetensors",
                     "opt/optional/GGML-tiny.BIN",
                     "home/admin/.local/share/aikernel/voice/cached-transcriber"):
            path = self.write_file(name)
            self.check_tree_and_tar(rejected=name)
            path.unlink()

    def test_rejects_links_without_following_them(self):
        self.write_file("usr/local/bin/ollama")
        extra = self.root / "extra"
        extra.mkdir()
        parent = self.root / "var/lib/ollama"
        parent.mkdir(parents=True)
        models = parent / "models"
        models.symlink_to(extra, target_is_directory=True)
        self.check_tree_and_tar(rejected="var/lib/ollama/models")
        models.unlink()
        models.mkdir()
        link = models / "link"
        link.symlink_to("missing-target")
        self.check_tree_and_tar(rejected="var/lib/ollama/models/link")
        link.unlink()
        # Place the other name first in directory order so the model member
        # is a GNU/PAX hardlink in the tar.
        source = self.write_file("etc/fixture")
        os.link(source, link)
        self.check_tree_and_tar(rejected="var/lib/ollama/models/link")
        with tarfile.open(self.archive, "r:") as archive:
            self.assertTrue(archive.getmember("./var/lib/ollama/models/link").islnk())

    def test_rejects_missing_input(self):
        missing = self.root / "missing"
        for option in ("--root", "--tar"):
            result = self.check(option, missing)
            self.assertEqual(result.returncode, 1)
            self.assertIn("Factory model check:", result.stderr)


if __name__ == "__main__":
    unittest.main()
