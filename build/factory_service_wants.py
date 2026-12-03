#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Replay the factory multi-user target links after staging the unit files."""

import argparse
import os
from pathlib import Path
import re
import sys

from distro_base import read_table


TABLE = Path(__file__).resolve().with_name("factory-service-wants.tsv")
WANTS = Path("etc/systemd/system/multi-user.target.wants")
UNIT_NAME = re.compile(r"[A-Za-z0-9_-][A-Za-z0-9_.@-]*\.(?:service|target)")
TARGET_PREFIXES = ("../", "/etc/systemd/system/", "/lib/systemd/system/", "/usr/lib/systemd/system/")


def read_links():
    links = {}
    for row in read_table(TABLE, ("unit", "target")):
        unit = row["unit"]
        target = row["target"]
        if not UNIT_NAME.fullmatch(unit) or unit in links:
            raise ValueError(f"{TABLE.name}: invalid or duplicate unit {unit!r}")
        if target not in {f"{prefix}{unit}" for prefix in TARGET_PREFIXES}:
            raise ValueError(f"{TABLE.name}: invalid target for {unit}: {target!r}")
        links[unit] = target
    if not links:
        raise ValueError(f"{TABLE.name}: missing unit links")
    return links


def wants_directory(root):
    if root == Path(root.anchor):
        raise ValueError("use a prepared root tree instead of the live root")
    directory = root
    for part in WANTS.parts:
        directory /= part
        if directory.is_symlink() or not directory.is_dir():
            raise ValueError(f"{directory}: expected a real directory in the prepared root")
    return directory


def link_is_exact(path, target):
    if path.is_symlink():
        actual = os.readlink(path)
        if actual != target:
            raise ValueError(f"{path.name}: existing link {actual!r} differs from {target!r}")
        return True
    if path.exists():
        raise ValueError(f"{path.name}: existing entry is not a symlink")
    return False


def replay(root, check):
    root = root.resolve(strict=True)
    directory = wants_directory(root)
    links = read_links()
    missing = {}
    for unit, target in links.items():
        target_path = root / target.lstrip("/") if target.startswith("/") else directory / target
        resolved = target_path.resolve(strict=True)
        if not resolved.is_relative_to(root) or not resolved.is_file():
            raise ValueError(f"{unit}: unit file must resolve inside the prepared root")
        if not link_is_exact(directory / unit, target):
            missing[unit] = target

    if check and missing:
        raise ValueError(f"{len(missing)} missing links: {', '.join(missing)}")

    created = 0
    for unit, target in missing.items():
        path = directory / unit
        try:
            path.symlink_to(target)
        except FileExistsError:
            # A concurrent replay may already have installed the same link.
            if not link_is_exact(path, target):
                raise
        else:
            created += 1
    return len(links), created


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="prepared offline root tree")
    parser.add_argument("--check", action="store_true", help="validate links without writing")
    args = parser.parse_args()
    try:
        total, created = replay(args.root, args.check)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"factory-service-wants: {error}", file=sys.stderr)
        return 1
    print(f"factory-service-wants: {total} matching links, {created} created")
    return 0


if __name__ == "__main__":
    sys.exit(main())
