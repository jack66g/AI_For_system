#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Check clean and historical K17 release-note rendering."""

from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "packaging/factory"))
from release_history import update_history


VERSION = "0.1.0-alpha.17.15.0"
NOTES = "17.15.0: Dual editions.\nA shared base.\n17.14.0: New kernel."
ENTRY = "17.15.0: Dual editions. A shared base. version=" + VERSION + "\n"
OLD = "17.11: Earlier entry. version=0.1.0-alpha.17.11\n"


class ReleaseHistoryTest(unittest.TestCase):
    def test_clean_release_and_repeat(self):
        self.assertEqual(update_history("", VERSION, NOTES), ENTRY)
        self.assertEqual(update_history(ENTRY, VERSION, NOTES), ENTRY)

    def test_legacy_block_migration_preserves_other_records(self):
        history = OLD + "\n" + OLD + NOTES + " version=" + VERSION + "\n"
        self.assertEqual(update_history(history, VERSION, NOTES), OLD + "\n" + OLD + ENTRY)

    def test_same_version_replaces_stale_duplicate_rows(self):
        stale = "Old description. version=" + VERSION + "\n"
        self.assertEqual(update_history(stale + OLD + stale, VERSION, NOTES), ENTRY + OLD)

    def test_override_without_matching_note(self):
        version = "0.1.0-alpha.18.0"
        self.assertEqual(update_history(OLD, version, NOTES),
                         OLD + "No release note recorded. version=" + version + "\n")


if __name__ == "__main__":
    unittest.main()
