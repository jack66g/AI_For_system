#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Stage the pinned Noto Sans Mono CJK SC font in an offline factory root."""

import argparse
import hashlib
import os
from pathlib import Path, PurePosixPath
import stat
import sys
import tempfile

sys.dont_write_bytecode = True
from stage_manifest import FILE, install_one, offline_root
from stage_runtime import BUILD, load_lock, pending_paths


FONT = PurePosixPath("/usr/local/share/aikernel/fonts/NotoSansMonoCJKsc-Regular.otf")
FONT_SIZE = 16_393_784


def stage(source, root_path, check):
    lock = load_lock(BUILD / "third_party.lock.json")
    component = next(item for item in lock["components"]
                     if item["name"] == "noto-sans-mono-cjk-sc")
    expected = bytes.fromhex(component["sha256"][str(FONT)])
    with offline_root(root_path) as root:
        with os.fdopen(os.open(source, FILE), "rb") as stream:
            info = os.fstat(stream.fileno())
            if not stat.S_ISREG(info.st_mode) or info.st_size != FONT_SIZE:
                raise ValueError(f"expected a regular {FONT_SIZE}-byte font file")
            payload = stream.read(FONT_SIZE + 1)
        if len(payload) != FONT_SIZE or hashlib.sha256(payload).digest() != expected:
            raise ValueError("font SHA-256 differs from the factory lock")

        pending = pending_paths(root, {FONT: (0o644, source, expected, None)}, {})
        created = 0
        if pending:
            if check:
                raise ValueError(f"missing locked font: {FONT}")
            if os.geteuid() != 0:
                raise ValueError("root is required to stage the missing font")
            with tempfile.TemporaryDirectory(prefix="factory-noto-") as temp:
                prepared = Path(temp) / FONT.name
                prepared.write_bytes(payload)
                created = int(install_one(root, FONT, 0o644, prepared, expected))
        print(f"Noto Sans Mono CJK SC: 1 file, {created} staged")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font", type=Path, help="pinned upstream OTF file")
    parser.add_argument("root", type=Path, help="prepared offline distribution root")
    parser.add_argument("--check", action="store_true", help="verify the font without writing to the root")
    args = parser.parse_args()
    try:
        stage(args.font, args.root, args.check)
    except (KeyError, OSError, StopIteration, ValueError) as error:
        print(f"stage_noto_font: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
