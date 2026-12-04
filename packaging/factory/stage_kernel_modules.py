#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Stage locked factory kernel modules and regenerate their depmod indexes."""

import argparse
import os
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from stage_manifest import digest, directories, install_one, offline_root, present


LOCK = Path(__file__).resolve().parents[2] / "build/factory-kernel-modules.sha256"
MODULES = PurePosixPath("/usr/lib/modules")
BUILD_METADATA = {"modules.builtin", "modules.builtin.modinfo", "modules.order"}
MODE = 0o644


def read_lock():
    entries = {}
    releases = set()
    for line in LOCK.read_text(encoding="ascii").splitlines():
        checksum, name = line.split()
        path = PurePosixPath(name)
        expected = bytes.fromhex(checksum)
        if (path.is_absolute() or ".." in path.parts or len(path.parts) < 2
                or len(expected) != 32 or path in entries):
            raise ValueError(f"invalid or duplicate kernel module lock entry: {name}")
        releases.add(path.parts[0])
        entries[path] = expected
    if len(releases) != 1 or not entries:
        raise ValueError("kernel module lock must describe one kernel release")
    return releases.pop(), entries


def verify_payload(path, expected):
    with path.open("rb") as stream:
        if digest(stream) != expected:
            raise ValueError(f"{path.name}: bytes differ from the kernel module lock")


def prepare(work, kernel_build, release, entries):
    stage = work / "lib/modules"
    for path, expected in entries.items():
        rel = path.relative_to(release)
        if len(rel.parts) == 1 and rel.name in BUILD_METADATA:
            source = kernel_build / rel
        elif rel.parts[0] == "kernel" and rel.suffix == ".ko":
            source = kernel_build / rel.relative_to("kernel")
        else:
            continue
        target = stage / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        verify_payload(target, expected)

    result = subprocess.run(["depmod", "-b", work, release],
                            capture_output=True, text=True, check=True)
    if result.stderr.strip():
        raise ValueError(f"depmod: {result.stderr.strip()}")

    actual = {PurePosixPath(path.relative_to(stage))
              for path in stage.rglob("*") if path.is_file()}
    if actual != entries.keys():
        raise ValueError("depmod output paths differ from the kernel module lock")
    for path, expected in entries.items():
        verify_payload(stage / path, expected)
    return stage


def stage_modules(root_path, kernel_build, check):
    release, entries = read_lock()
    with offline_root(root_path) as root:
        missing = {}
        for path, expected in entries.items():
            destination = MODULES / path
            try:
                with directories(root, destination.parts[1:-1]) as parent:
                    matches = present(parent, destination.name, MODE, expected)
            except FileNotFoundError:
                matches = False
            except (OSError, ValueError) as error:
                raise ValueError(f"{destination}: {error}") from error
            if not matches:
                missing[path] = expected

        if check and missing:
            raise ValueError("missing module paths: " + ", ".join(map(str, missing)))

        installed = 0
        if missing:
            if os.geteuid() != 0:
                raise ValueError("root is required to stage missing kernel modules")
            with tempfile.TemporaryDirectory(prefix="aik-kernel-modules-") as work:
                payload = prepare(Path(work), kernel_build, release, entries)
                for path, expected in missing.items():
                    installed += install_one(root, MODULES / path, MODE,
                                             payload / path, expected)
        print(f"Kernel {release}: {len(entries)} matching files, {installed} staged")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True, help="prepared offline distribution root")
    parser.add_argument("--kernel-build", type=Path, help="matching kernel build output")
    parser.add_argument("--check", action="store_true", help="check locked files without writing")
    args = parser.parse_args()
    if not args.check and args.kernel_build is None:
        parser.error("--kernel-build is required when staging")
    try:
        stage_modules(args.root, args.kernel_build, args.check)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"stage_kernel_modules: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
