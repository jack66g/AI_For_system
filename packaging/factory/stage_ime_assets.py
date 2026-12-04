#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Replay the tracked input method libraries and dictionaries offline."""

import argparse
import os
from pathlib import Path, PurePosixPath
import stat
import sys
import tempfile

sys.dont_write_bytecode = True
from stage_manifest import FILE, digest, offline_root
from stage_runtime import BUILD, install_locked, load_lock, pending_paths
from third_party_lock import companion


LIBRARIES = PurePosixPath("/usr/local/lib/aik-ime")
DICTIONARIES = PurePosixPath("/usr/share/rime-data")
LOADER_CONFIG = PurePosixPath("/etc/ld.so.conf.d/aik-ime.conf")
COMPONENTS = {
    "aik-ime-boost-regex", "aik-ime-icu", "aik-ime-leveldb", "aik-ime-marisa-trie",
    "aik-ime-opencc", "aik-ime-snappy", "aik-ime-yaml-cpp", "rime-data",
}
MODE_0644 = {LOADER_CONFIG, LIBRARIES / "libboost_regex.so.1.74.0"}


def prepare_file(source, output, path, expected=None):
    output.parent.mkdir(parents=True, exist_ok=True)
    with os.fdopen(os.open(source, FILE), "rb") as stream:
        if not stat.S_ISREG(os.fstat(stream.fileno()).st_mode):
            raise ValueError(f"{path}: expected a regular repository file")
        with output.open("xb") as destination:
            actual = digest(stream, destination)
    if expected is not None and actual != expected:
        raise ValueError(f"{path}: SHA-256 differs from the third-party lock")
    return (0o644 if path in MODE_0644 else 0o664), output, actual, None


def prepare(repo, scratch):
    lock = load_lock(BUILD / "third_party.lock.json")
    components = [item for item in lock["components"] if item["name"] in COMPONENTS]
    if {item["name"] for item in components} != COMPONENTS:
        raise ValueError("missing input method components in the third-party lock")

    files, links = {}, {}
    for item in components:
        directory = DICTIONARIES if item["name"] == "rime-data" else LIBRARIES
        checksums = item["sha256"]
        targets = item["links"]
        for name in [*checksums, *targets]:
            path = PurePosixPath(name)
            if directory not in path.parents or ".." in path.parts or path in files or path in links:
                raise ValueError(f"{name}: invalid or duplicate input method path")
            relative = path.relative_to("/")
            source = companion(item, name)
            if source != str(PurePosixPath("factory") / relative):
                raise ValueError(f"{name}: repository companion is missing or unexpected")
            source = repo / source
            if name in checksums:
                files[path] = prepare_file(source, scratch / relative, path, bytes.fromhex(checksums[name]))
            else:
                target = targets[name]
                if path.parent != LIBRARIES or not target or PurePosixPath(target).name != target:
                    raise ValueError(f"{name}: expected a relative library link")
                if not source.is_symlink() or os.readlink(source) != target:
                    raise ValueError(f"{name}: repository link differs from the third-party lock")
                links[path] = target
    for path, target in links.items():
        if path.parent / target not in files:
            raise ValueError(f"{path}: locked link has no staged library target")

    config = LOADER_CONFIG.relative_to("/")
    files[LOADER_CONFIG] = prepare_file(repo / "factory" / config, scratch / config, LOADER_CONFIG)
    return files, links


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True, help="prepared offline distribution root")
    parser.add_argument("--repo", type=Path, default=BUILD.parent, help="checkout containing the tracked assets")
    parser.add_argument("--check", action="store_true", help="verify the target without writing")
    args = parser.parse_args()
    try:
        with offline_root(args.root) as root, tempfile.TemporaryDirectory(prefix="factory-ime-") as temp:
            files, links = prepare(args.repo, Path(temp))
            missing = pending_paths(root, files, links)
            if args.check and missing:
                raise ValueError(f"{len(missing)} missing input method paths, first: {missing[0]}")
            if missing and os.geteuid() != 0:
                raise ValueError("root is required to stage missing input method paths")
            created = sum(install_locked(root, path, files, links) for path in missing)
        print(f"Input method assets: {len(files)} files, {len(links)} links, {created} staged")
    except (KeyError, OSError, ValueError) as error:
        print(f"stage_ime_assets: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
