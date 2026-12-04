#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Replay factory target links after staging the unit files."""

import argparse
import os
from pathlib import Path
import re
import sys

from distro_base import read_table


TABLE = Path(__file__).resolve().with_name("factory-service-wants.tsv")
WANTS = Path("etc/systemd/system/multi-user.target.wants")
BOOT_LINKS = {
    "getty.target.wants": {
        "getty@tty2.service": "/lib/systemd/system/getty@.service",
    },
    "sockets.target.wants": {
        "dbus.socket": "/usr/lib/systemd/system/dbus.socket",
        "systemd-networkd.socket": "/lib/systemd/system/systemd-networkd.socket",
    },
    "timers.target.wants": {
        "aik-disk-check.timer": "/etc/systemd/system/aik-disk-check.timer",
        "aik-log-trim.timer": "../aik-log-trim.timer",
        "aikernel-backup.timer": "/etc/systemd/system/aikernel-backup.timer",
        "aikernel-health.timer": "../aikernel-health.timer",
        "aikernel-upgrade-commit.timer": "/etc/systemd/system/aikernel-upgrade-commit.timer",
    },
}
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


def wants_directory(root, wants, *, allow_missing=False):
    if root == Path(root.anchor):
        raise ValueError("use a prepared root tree instead of the live root")
    directory = root
    for part in wants.parts:
        directory /= part
        if directory.is_symlink():
            raise ValueError(f"{directory}: expected a real directory in the prepared root")
        if not directory.is_dir():
            if allow_missing and directory == root / wants and not directory.exists():
                return directory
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


def replay(root, check, *, with_boot_links=False):
    root = root.resolve(strict=True)
    groups = {WANTS: read_links()}
    if with_boot_links:
        groups.update({WANTS.with_name(name): links for name, links in BOOT_LINKS.items()})
    missing = {}
    for wants, links in groups.items():
        directory = wants_directory(root, wants, allow_missing=wants != WANTS)
        for unit, target in links.items():
            if target.startswith("/"):
                target_path = root / target.lstrip("/")
            else:
                target_path = directory.parent / target.removeprefix("../")
            resolved = target_path.resolve(strict=True)
            if not resolved.is_relative_to(root) or not resolved.is_file():
                raise ValueError(f"{unit}: unit file must resolve inside the prepared root")
            if not link_is_exact(directory / unit, target):
                missing[wants / unit] = target

    if check and missing:
        names = ", ".join(str(path.relative_to(WANTS.parent)) for path in missing)
        raise ValueError(f"{len(missing)} missing links: {names}")

    created = 0
    for relative, target in missing.items():
        directory = wants_directory(root, relative.parent, allow_missing=True)
        directory.mkdir(mode=0o755, exist_ok=True)
        path = wants_directory(root, relative.parent) / relative.name
        try:
            path.symlink_to(target)
        except FileExistsError:
            # A concurrent replay may already have installed the same link.
            if not link_is_exact(path, target):
                raise
        else:
            created += 1
    return sum(len(links) for links in groups.values()), created


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="prepared offline root tree")
    parser.add_argument("--check", action="store_true", help="validate links without writing")
    parser.add_argument("--with-boot-links", action="store_true",
                        help="include shared getty, socket and timer target links")
    args = parser.parse_args()
    try:
        total, created = replay(args.root, args.check, with_boot_links=args.with_boot_links)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"factory-service-wants: {error}", file=sys.stderr)
        return 1
    print(f"factory-service-wants: {total} matching links, {created} created")
    return 0


if __name__ == "__main__":
    sys.exit(main())
