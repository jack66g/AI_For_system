#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Stage the locked Ollama runtime from a verified amd64 release archive."""

import argparse
import json
import os
from pathlib import Path, PurePosixPath
import subprocess
import sys
import tarfile
import tempfile

sys.dont_write_bytecode = True
from stage_manifest import digest, offline_root
from stage_runtime import BUILD, base, install_locked, load_lock, pending_paths


PREFIX = PurePosixPath("/usr/local")


def inventory():
    lock = load_lock(BUILD / "third_party.lock.json")
    item = next((record for record in lock["components"] if record["name"] == "ollama"), None)
    if item is None:
        raise ValueError("missing Ollama runtime inventory")
    files = {PurePosixPath(name): bytes.fromhex(sha) for name, sha in item["sha256"].items()}
    links = {PurePosixPath(name): target for name, target in item["links"].items()}
    if not files or files.keys() & links.keys():
        raise ValueError("incomplete Ollama inventory")
    for path in files.keys() | links.keys():
        if ".." in path.parts or not (
                path == PREFIX / "bin/ollama" or PREFIX / "lib/ollama" in path.parents):
            raise ValueError(f"invalid Ollama runtime path: {path}")
    return files, links


def archive_lock(archive):
    records = json.loads((BUILD / "factory-ollama.archive.json").read_text(encoding="ascii"))
    size = archive.lstat().st_size
    for name in ("release", "runtime_bundle"):
        record = records[name]
        if record["size"] == size:
            return record, records["version"]
    raise ValueError("archive size differs from both locked Ollama artifacts")


def extract_inventory(source, target, expected_files, expected_links):
    members = {str(path.relative_to(PREFIX)): path for path in expected_files.keys() | expected_links.keys()}
    files = {}
    seen = set()
    with tarfile.open(fileobj=source, mode="r|") as archive:
        for entry in archive:
            path = members.get(entry.name.removeprefix("./"))
            if path is None:
                continue
            if path in seen:
                raise ValueError(f"{path}: duplicate archive member")
            seen.add(path)
            if path in expected_links:
                if not entry.issym() or entry.linkname != expected_links[path]:
                    raise ValueError(f"{path}: archive link differs from the runtime lock")
                continue
            if not entry.isfile() or entry.mode not in (0o644, 0o755):
                raise ValueError(f"{path}: expected a regular file with an archive install mode")
            file = target / path.relative_to(PREFIX)
            file.parent.mkdir(parents=True, exist_ok=True)
            expected = expected_files[path]
            with archive.extractfile(entry) as stream, file.open("xb") as output:
                if digest(stream, output) != expected:
                    raise ValueError(f"{path}: archive file differs from the runtime lock")
            files[path] = (entry.mode, file, expected, None)
    missing = set(members.values()) - seen
    if missing:
        raise ValueError(f"{len(missing)} locked Ollama paths absent from archive")
    return files


def prepare(archive, target, expected_files, links):
    record, version = archive_lock(archive)
    with base.open_archive(archive, record["size"]) as stream:
        if digest(stream).hex() != record["sha256"]:
            raise ValueError("archive SHA-256 differs from the Ollama artifact lock")
        stream.seek(0)
        with subprocess.Popen(["zstd", "-dc"], stdin=stream, stdout=subprocess.PIPE) as decoder:
            try:
                files = extract_inventory(decoder.stdout, target, expected_files, links)
                while decoder.stdout.read(1024 * 1024):
                    pass
            except BaseException:
                decoder.kill()
                raise
            if decoder.wait():
                raise ValueError("zstd failed to decode the locked Ollama archive")
    return files, version


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="locked release or runtime bundle")
    parser.add_argument("root", type=Path, help="prepared offline distribution root")
    parser.add_argument("--check", action="store_true", help="verify the target without writing")
    args = parser.parse_args()
    try:
        expected_files, links = inventory()
        with offline_root(args.root) as root, tempfile.TemporaryDirectory(prefix="factory-ollama-") as area:
            files, version = prepare(args.archive, Path(area), expected_files, links)
            pending = pending_paths(root, files, links)
            if args.check and pending:
                raise ValueError(f"{len(pending)} Ollama paths missing, first: {pending[0]}")
            if pending and os.geteuid() != 0:
                raise ValueError("root is required to stage missing Ollama runtime files")
            created = sum(install_locked(root, path, files, links) for path in pending)
        print(f"Ollama {version}: {len(files)} files, {len(links)} links, {created} staged")
    except (OSError, tarfile.TarError, ValueError) as error:
        print(f"stage_ollama: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
