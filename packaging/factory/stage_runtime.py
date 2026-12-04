#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Replay factory runtime files from locked Jammy archives."""

import argparse
from http.client import HTTPException
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import stat
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from stage_manifest import digest, directories, install_one, offline_root, present

BUILD = Path(__file__).resolve().parents[2] / "build"
sys.path.insert(0, str(BUILD))
import distro_base as base
from third_party_lock import load_lock


BIN = PurePosixPath("/usr/bin/python3.10")
STDLIB = PurePosixPath("/usr/lib/python3.10")
BUSYBOX = PurePosixPath("/usr/local/bin/busybox")
BUSYBOX_ARCHIVE_PATH = PurePosixPath("/bin/busybox")
PYTHON_PACKAGES = {"python3.10-minimal", "libpython3.10-minimal", "libpython3.10-stdlib"}
FBTERM_PACKAGES = {"fbterm", "libfontconfig1", "libfreetype6", "libpng16-16", "libx86-1"}
PROFILES = {
    "python": ({"python-runtime"}, PYTHON_PACKAGES, "amd64"),
    "fbterm": (FBTERM_PACKAGES, FBTERM_PACKAGES, "amd64"),
    "qemu-user-static": ({"qemu-user-static"}, {"qemu-user-static"}, "amd64"),
    "smartmontools": ({"smartmontools"}, {"smartmontools"}, "amd64"),
    "fonts-wqy-microhei": ({"fonts-wqy-microhei"}, {"fonts-wqy-microhei"}, "all"),
    "busybox-static": ({"busybox"}, {"busybox-static"}, "amd64"),
}
COMPILE = """
import json
import py_compile
import sys

for source, filename, destination in json.load(sys.stdin):
    py_compile.compile(source, cfile=destination, dfile=filename, doraise=True,
                       invalidation_mode=py_compile.PycInvalidationMode.TIMESTAMP)
"""


def locked_archives(profile):
    _, packages, architecture = PROFILES[profile]
    archives = base.read_artifact_table(BUILD / f"factory-{profile}.artifacts.tsv")
    identities = list(archives)
    if ({name for name, _, _ in identities} != packages or len(identities) != len(packages)
            or {arch for _, arch, _ in identities} != {architecture}):
        raise ValueError(f"{profile}: expected the locked {architecture} package set")
    if profile == "python" and len({version for _, _, version in identities}) != 1:
        raise ValueError("Python packages must come from the same build")
    return list(archives.values())


def runtime_inventory(profile):
    names, _, _ = PROFILES[profile]
    lock = load_lock(BUILD / "third_party.lock.json")
    components = {item["name"]: item for item in lock["components"] if item["name"] in names}
    if components.keys() != names:
        raise ValueError(f"{profile}: missing components in the third-party lock")
    sha256, links, seen = {}, {}, set()
    for item in components.values():
        items = [(path, bytes.fromhex(value), sha256) for path, value in item["sha256"].items()]
        items.extend((path, value, links) for path, value in item["links"].items())
        for name, value, records in items:
            path = PurePosixPath(name)
            if (path.anchor != "/" or len(path.parts) < 2 or ".." in path.parts
                    or path in seen):
                raise ValueError(f"{profile}: invalid or duplicate locked path: {name}")
            if profile == "python" and not (path in (BIN, BIN.with_name("python3")) or STDLIB in path.parents):
                raise ValueError(f"unexpected Python runtime path: {path}")
            seen.add(path)
            records[path] = value
    if not sha256 or (profile == "python" and BIN not in sha256):
        raise ValueError(f"{profile}: incomplete runtime inventory")
    if profile == "busybox-static" and (sha256.keys() != {BUSYBOX} or not links):
        raise ValueError("busybox-static: incomplete binary or applet inventory")
    return sha256, links


def extract_archives(cache, archives, scratch, extracted):
    for archive in archives:
        package = scratch / archive.filename
        with base.open_archive(cache / archive.filename, archive.size) as source, package.open("wb") as dest:
            shutil.copyfileobj(source, dest)
        base.verify_archive(package, archive)
        subprocess.run(["dpkg-deb", "-x", package, extracted], check=True)


def checked_file(extracted, path, expected):
    source = extracted / path.relative_to("/")
    if source.is_symlink() or not source.is_file():
        raise ValueError(f"{path}: regular archive payload is missing")
    with source.open("rb") as stream:
        if digest(stream) != expected:
            raise ValueError(f"{path}: SHA-256 differs from the factory lock")
    return source


def compile_caches(extracted, paths, links):
    jobs = []
    for path in paths:
        suffix = ".cpython-310.pyc"
        if path.parent.name != "__pycache__" or not path.name.endswith(suffix):
            raise ValueError(f"unexpected Python bytecode path: {path}")
        source = path.parent.parent / (path.name.removesuffix(suffix) + ".py")
        source_path = extracted / source.relative_to("/")
        link = links.get(source)
        if link and link.startswith("/"):
            source_path = extracted / link.lstrip("/")
        if not source_path.resolve(strict=True).is_relative_to(extracted):
            raise ValueError(f"{source}: bytecode input escapes the archive")
        jobs.append((str(source_path), str(source), str(extracted / path.relative_to("/"))))
    subprocess.run([extracted / BIN.relative_to("/"), "-sSB", "-c", COMPILE],
                   input=json.dumps(jobs), text=True, cwd=extracted, check=True,
                   env={"PYTHONHOME": str(extracted / "usr"), "LC_ALL": "C"})


def link_matches(parent, name, target):
    try:
        info = os.stat(name, dir_fd=parent, follow_symlinks=False)
    except FileNotFoundError:
        return False
    if (not stat.S_ISLNK(info.st_mode) or (info.st_uid, info.st_gid) != (0, 0)
            or os.readlink(name, dir_fd=parent) != target):
        raise ValueError("existing runtime link differs from the factory lock")
    return True


def pending_paths(root, files, links):
    pending = []
    for path, payload in {**files, **links}.items():
        try:
            with directories(root, path.parts[1:-1]) as parent:
                if path in files:
                    mode, _, expected, mtime_ns = payload
                    matches = present(parent, path.name, mode, expected, mtime_ns)
                else:
                    matches = link_matches(parent, path.name, payload)
        except FileNotFoundError:
            matches = False
        except (OSError, ValueError) as error:
            raise ValueError(f"{path}: {error}") from error
        if not matches:
            pending.append(path)
    return pending


def install_locked(root, path, files, links):
    if path in files:
        return install_one(root, path, *files[path])
    target = links[path]
    with directories(root, path.parts[1:-1], create=True) as parent:
        try:
            os.symlink(target, path.name, dir_fd=parent)
        except FileExistsError:
            if link_matches(parent, path.name, target):
                return False
            raise
    return True


def validate_busybox_links(binary, links):
    applets = set(subprocess.check_output([binary, "--list"], text=True).splitlines())
    for path, target in links.items():
        if path.parent != BUSYBOX.parent or target != BUSYBOX.name or path.name not in applets:
            raise ValueError(f"{path}: invalid locked BusyBox applet link")


def stage(profile, cache, root_path, archives, check):
    sha256, links = runtime_inventory(profile)
    with offline_root(root_path) as root, tempfile.TemporaryDirectory(prefix=f"factory-{profile}-") as area:
        scratch = Path(area)
        extracted = scratch / "root"
        extract_archives(cache, archives, scratch, extracted)
        bytecode = [path for path in sha256 if path.suffix == ".pyc"]
        files = {}
        for path, expected in sha256.items():
            if path.suffix != ".pyc":
                source = BUSYBOX_ARCHIVE_PATH if profile == "busybox-static" else path
                payload = checked_file(extracted, source, expected)
                info = payload.stat()
                mode = stat.S_IMODE(info.st_mode)
                # Timestamp-based bytecode is only reusable with the archive source mtime.
                mtime_ns = info.st_mtime_ns if path.suffix == ".py" else None
                files[path] = (mode, payload, expected, mtime_ns)
        if profile == "python":
            compile_caches(extracted, bytecode, links)
        elif profile == "busybox-static":
            validate_busybox_links(files[BUSYBOX][1], links)
        else:
            for path, target in links.items():
                link = extracted / path.relative_to("/")
                if not link.is_symlink() or os.readlink(link) != target:
                    raise ValueError(f"{path}: archive link differs from the factory lock")
        for path in bytecode:
            expected = sha256[path]
            files[path] = (0o644, checked_file(extracted, path, expected), expected, None)
        pending = pending_paths(root, files, links)
        if check and pending:
            raise ValueError(f"{len(pending)} missing runtime paths, first: {pending[0]}")
        if pending and os.geteuid() != 0:
            raise ValueError("root is required to stage missing runtime files")
        created = sum(install_locked(root, path, files, links) for path in pending)
        print(f"{profile} runtime: {len(files)} files ({len(bytecode)} rebuilt bytecode), "
              f"{len(links)} links, {created} staged")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", choices=PROFILES)
    commands = parser.add_subparsers(dest="command", required=True)
    fetch_parser = commands.add_parser("fetch", help="download and verify the locked Ubuntu packages")
    verify_parser = commands.add_parser("verify", help="check the cached packages without writing")
    stage_parser = commands.add_parser("stage", help="replay the locked runtime in a prepared root")
    for command in (fetch_parser, verify_parser, stage_parser):
        command.add_argument("cache", type=Path)
    stage_parser.add_argument("root", type=Path)
    stage_parser.add_argument("--check", action="store_true", help="verify the runtime without writing to the root")
    args = parser.parse_args()
    try:
        archives = locked_archives(args.profile)
        if args.command == "fetch":
            base.fetch(args.cache, archives)
        elif args.command == "verify":
            base.verify(args.cache, archives)
        else:
            stage(args.profile, args.cache, args.root, archives, args.check)
    except subprocess.CalledProcessError as error:
        print(f"stage_runtime: {error.cmd[0]} exited with status {error.returncode}", file=sys.stderr)
        return 1
    except (OSError, ValueError, HTTPException) as error:
        print(f"stage_runtime: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
