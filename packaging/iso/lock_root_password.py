#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Lock the root password in an edition's staged tree and check its tar."""

import argparse
import os
from pathlib import Path
import stat
import sys
import tarfile


SHADOW = "etc/shadow"
SHADOW_BACKUP = "etc/shadow-"


def locked_shadow(contents, name):
    lines = contents.splitlines(keepends=True)
    root_rows = [i for i, line in enumerate(lines)
                 if line.partition(b":")[0].rstrip(b"\r\n") == b"root"]
    if len(root_rows) != 1:
        raise ValueError(f"{name}: expected one root shadow entry")
    index = root_rows[0]
    fields = lines[index].split(b":")
    if len(fields) != 9:
        raise ValueError(f"{name}: malformed root shadow entry")
    fields[1] = b"!"
    lines[index] = b":".join(fields)
    return b"".join(lines)


def lock_staged_root(root):
    if not stat.S_ISDIR((root / "etc").lstat().st_mode):
        raise ValueError("etc: expected a real directory in the staged tree")
    pending = []
    for name in (SHADOW, SHADOW_BACKUP):
        path = root / name
        try:
            metadata = path.lstat()
        except FileNotFoundError:
            if name == SHADOW_BACKUP:
                continue
            raise
        if not stat.S_ISREG(metadata.st_mode) or metadata.st_nlink != 1:
            raise ValueError(f"{name}: expected a single-link regular file")
        original = path.read_bytes()
        replacement = locked_shadow(original, name)
        pending.append((path, metadata, replacement if replacement != original else None))

    # Validate both copies before writing either. In-place writes retain inode metadata.
    for path, metadata, replacement in pending:
        if replacement is not None:
            with path.open("r+b") as shadow:
                shadow.write(replacement)
                shadow.truncate()
        os.utime(path, ns=(metadata.st_atime_ns, metadata.st_mtime_ns))


def verify_tar(archive):
    seen = set()
    with tarfile.open(archive, "r:") as factory:
        for member in factory:
            name = member.name.removeprefix("./")
            if name not in (SHADOW, SHADOW_BACKUP):
                continue
            if name in seen or not member.isreg():
                raise ValueError(f"{name}: expected one regular file in the factory tar")
            seen.add(name)
            with factory.extractfile(member) as shadow:
                contents = shadow.read()
            if contents != locked_shadow(contents, name):
                raise ValueError(f"{name}: root password is not cleared and locked")
    if SHADOW not in seen:
        raise ValueError(f"{SHADOW}: missing from the factory tar")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--stage-root", type=Path)
    action.add_argument("--verify-tar", type=Path)
    args = parser.parse_args()
    try:
        if args.stage_root is not None:
            lock_staged_root(args.stage_root)
        else:
            verify_tar(args.verify_tar)
    except (OSError, ValueError, tarfile.TarError) as error:
        print(f"Factory root password: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
