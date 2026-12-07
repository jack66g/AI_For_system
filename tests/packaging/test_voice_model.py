#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Exercise the installed voice model transaction without network or weights."""

import hashlib
import io
import os
from pathlib import Path
import runpy
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[2]
COMMAND = ROOT / "factory/usr/local/bin/aik-voice-model"
TOOLS = runpy.run_path(str(COMMAND))
MODEL = TOOLS["MODEL"]
GOOD = b"test fixture for the expected model bytes"


class VoiceModelTest(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.home = Path(scratch.name)
        self.voice = self.home.joinpath(*TOOLS["DIRECTORIES"])
        fixture = patch.dict(TOOLS["verify"].__globals__, EXPECTED_SIZE=len(GOOD),
                             EXPECTED_SHA=hashlib.sha256(GOOD).hexdigest())
        fixture.start()
        self.addCleanup(fixture.stop)

    def test_valid_replace_and_corrupt_updates_leave_it_intact(self):
        with TOOLS["model_directory"](self.home, create=True) as directory:
            TOOLS["install"](io.BytesIO(GOOD), directory)
            for bad in (b"", GOOD[:-1], GOOD + b"x", b"x" * len(GOOD)):
                with self.subTest(size=len(bad)):
                    with self.assertRaisesRegex(ValueError, "size or SHA-256"):
                        TOOLS["install"](io.BytesIO(bad), directory)
                    self.assertEqual((self.voice / MODEL).read_bytes(), GOOD)
                    self.assertEqual(list(self.voice.iterdir()), [self.voice / MODEL])
        self.assertEqual(self.voice.stat().st_mode & 0o777, 0o700)
        self.assertEqual((self.voice / MODEL).stat().st_mode & 0o777, 0o600)
        with TOOLS["model_directory"](self.home, create=False) as directory:
            with TOOLS["regular_file"](MODEL, directory) as model:
                TOOLS["verify"](model)

    def test_unsafe_user_directories_and_model_links(self):
        unrelated = self.home / "unrelated"
        unrelated.mkdir()
        (self.home / ".local").symlink_to(unrelated, target_is_directory=True)
        with self.assertRaises(OSError):
            with TOOLS["model_directory"](self.home, create=True):
                pass
        self.assertEqual(list(unrelated.iterdir()), [])
        (self.home / ".local").unlink()
        with TOOLS["model_directory"](self.home, create=True) as directory:
            original = unrelated / MODEL
            original.write_bytes(b"untouched")
            (self.voice / MODEL).symlink_to(original)
            with self.assertRaises(OSError):
                with TOOLS["regular_file"](MODEL, directory):
                    pass
            TOOLS["install"](io.BytesIO(GOOD), directory)
        self.assertEqual(original.read_bytes(), b"untouched")
        self.assertFalse((self.voice / MODEL).is_symlink())

    def test_named_pipe_import_is_rejected_without_waiting(self):
        pipe = self.home / "fifo"
        os.mkfifo(pipe)
        with self.assertRaisesRegex(ValueError, "expected Whisper tiny size"):
            with TOOLS["regular_file"](pipe):
                pass

    def test_redirect_to_plain_http_is_rejected(self):
        handler = TOOLS["HTTPSRedirect"]()
        with self.assertRaisesRegex(ValueError, "requires HTTPS"):
            handler.redirect_request(None, None, 302, "", {}, "http://example.test/weights")


if __name__ == "__main__":
    unittest.main()
