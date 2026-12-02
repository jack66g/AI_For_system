#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""B7-3: committed first-boot guide must match the 26-tool runtime baseline."""
import importlib.util
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
GEN_PATH = ROOT / "build/gen_first_boot_guide.py"
GUIDE = ROOT / "factory/etc/aikernel/first-boot-guide.txt"
BASELINE = ROOT / "docs/architecture/ai-runtime/occ-capability-baseline.md"


def load_generator():
    spec = importlib.util.spec_from_file_location("gen_first_boot_guide",
                                                  GEN_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    gen = load_generator()
    text = BASELINE.read_text(encoding="utf-8")
    names1 = gen.section1_tools(text)
    names6 = gen.section6_tools(text)

    assert len(names6) == 26, "section 6 lists %d tools, expected 26" % len(names6)
    assert len(names6) == len(set(names6)), "section 6 has duplicate tools"
    assert set(names1) == set(names6), "section 1 and section 6 disagree"
    assert len(names1) == len(set(names1)) == 26, "section 1 list malformed"

    generated = gen.build_guide()
    committed = GUIDE.read_text(encoding="ascii")
    assert generated == committed, (
        "first-boot guide drifted from the baseline; run "
        "python3 build/gen_first_boot_guide.py")

    lines = committed.splitlines()
    assert len(lines) <= 24, "guide does not fit one 80x24 screen"
    assert all(len(line) <= 80 for line in lines), "guide line wider than 80"
    for name in names6:
        assert name in committed, "guide omits runtime tool %s" % name
    assert "(26)" in committed, "guide does not state the 26-tool count"
    assert "237" not in committed, "guide leaked the retired tools.json surface"
    for anchor in ("VGA tty1 and serial ttyS0", "Ctrl+Alt+F2 at graphical login",
                   "Alt+F2 in fbterm", "ISO Rescue opens read-only", "Physical access gives root"):
        assert anchor in committed, "guide omits the console or rescue entry %s" % anchor
    print("test_first_boot_guide: OK (%d lines, 26 tools)" % len(lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
