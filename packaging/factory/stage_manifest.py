#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Stage repository-owned manifest files in a prepared offline root."""

import argparse
from contextlib import ExitStack, contextmanager
import hashlib
import os
from pathlib import Path, PurePosixPath
import secrets
import stat
import sys

# A check run may use temporary strip output, but does not write into the repo.
sys.dont_write_bytecode = True
import factory_manifest as FM  # noqa: E402


DIRECTORY = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW
FILE = os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK
API_PATH = "/usr/local/sbin/aikernel-api"
SERVICE_FILES = (
    "etc/systemd/network/80-wired.network",
    "etc/systemd/system/aik-cron.service",
    "etc/systemd/system/aik-disk-check.service",
    "etc/systemd/system/aik-disk-check.timer",
    "etc/systemd/system/aik-log-trim.service",
    "etc/systemd/system/aik-log-trim.timer",
    "etc/systemd/system/aik-tls-gateway.service",
    "etc/systemd/system/aikernel-aipd.service",
    "etc/systemd/system/aikernel-api.service",
    "etc/systemd/system/aikernel-backup.service",
    "etc/systemd/system/aikernel-backup.timer",
    "etc/systemd/system/aikernel-health.service",
    "etc/systemd/system/aikernel-health.timer",
    "etc/systemd/system/aikernel-memory.service",
    "etc/systemd/system/aikernel-streams.service",
    "etc/systemd/system/aikernel-upgrade-commit.service",
    "etc/systemd/system/aikernel-upgrade-commit.timer",
    "etc/systemd/system/autocondense.service",
    "etc/systemd/system/ollama.service",
    "etc/systemd/system/ssh-keygen.service",
    "etc/aikernel/aipd.conf",
    "etc/aikernel/aistreamd.conf",
    "etc/aikernel/policy.conf",
    "etc/aikernel/tools.json",
    "etc/sysusers.d/aikernel-runtime.conf",
    "etc/tmpfiles.d/aikernel-runtime.conf",
    "usr/local/share/aikernel/sme-seed.jsonl",
    "usr/local/share/aikernel/tools.json",
    "usr/local/share/doc/aik-tls-gateway/README.md",
    "usr/share/aikernel/sme-factory.json",
)
CONSOLE_FILES = (
    "etc/aikernel/first-boot-guide.txt",
    "etc/aikernel/models.d/cloud.toml",
    "etc/aikernel/sme-seed.jsonl",
    "etc/apt/apt.conf.d/51-aik-upgrade-policy",
    "etc/apt/sources.list",
    "etc/default/locale",
    "etc/fonts/fonts.conf",
    "etc/hosts",
    "etc/modules-load.d/aik-softdog.conf",
    "etc/ssh/sshd_config.d/50-aik-hardening.conf",
    "etc/sysctl.d/50-aik-console-quiet.conf",
    "etc/sysctl.d/99-aikernel.conf",
    "etc/sysusers.d/aik-gate.conf",
    "etc/tmpfiles.d/aikernel-console.conf",
    "root/.fbtermrc",
    "usr/local/share/aikernel/model-catalog.json",
    "usr/local/share/aikernel/tool_catalog.txt",
    "usr/local/share/aikernel/tools-sandbox.json",
    "usr/local/share/aikernel/tools.openai.json",
    "root/.profile",
    "etc/systemd/system/getty@tty1.service.d/autologin.conf",
    "etc/systemd/system/serial-getty@ttyS0.service.d/autologin.conf",
)
DISTRO_REPLACEMENTS = {
    "root/.profile": bytes.fromhex(
        "bbee58b1e0787bb851e7f7a4d0c187a8122d68eb67e5fa464696310398ac005b"
    ),
    "etc/apt/sources.list": hashlib.sha256(b"").digest(),
}


@contextmanager
def directories(start, parts, *, create=False):
    """Walk real directories relative to an already-open directory."""
    fd = os.dup(start)
    try:
        for part in parts:
            if create:
                try:
                    os.mkdir(part, mode=0o755, dir_fd=fd)
                except FileExistsError:
                    pass
            child = os.open(part, DIRECTORY, dir_fd=fd)
            os.close(fd)
            fd = child
        yield fd
    finally:
        os.close(fd)


def digest(stream, output=None):
    result = hashlib.sha256()
    for block in iter(lambda: stream.read(1024 * 1024), b""):
        result.update(block)
        if output is not None:
            output.write(block)
    return result.digest()


def present(parent, name, mode, expected, mtime_ns=None, *, previous=None):
    """Return whether the destination exists and matches, or raise on conflict."""
    try:
        before = os.stat(name, dir_fd=parent, follow_symlinks=False)
    except FileNotFoundError:
        return False
    if not stat.S_ISREG(before.st_mode):
        raise ValueError("destination is not a regular file")
    fd = os.open(name, FILE, dir_fd=parent)
    with os.fdopen(fd, "rb") as stream:
        info = os.fstat(fd)
        if not os.path.samestat(before, info):
            raise ValueError("destination changed during preflight")
        if (info.st_uid, info.st_gid, stat.S_IMODE(info.st_mode)) != (0, 0, mode):
            raise ValueError(f"expected root:root and mode {mode:04o}")
        if mtime_ns is not None and info.st_mtime_ns != mtime_ns:
            raise ValueError("destination timestamp differs from the prepared source")
        if expected is not None:
            actual = digest(stream)
            if actual != expected:
                if actual == previous:
                    return False
                raise ValueError("destination bytes differ from the prepared manifest source")
    return True


def read_account_rows(etc, name):
    fd = os.open(name, FILE, dir_fd=etc)
    with os.fdopen(fd, "rb") as source:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            raise ValueError(f"etc/{name}: expected a regular account database")
        return [line.split(b":") for line in source.read().splitlines()]


def check_console_accounts(root):
    with directories(root, ("etc",)) as etc:
        accounts = [row for row in read_account_rows(etc, "passwd") if row[0] == b"root"]
        passwords = [row for row in read_account_rows(etc, "shadow") if row[0] == b"root"]
        for group in read_account_rows(etc, "group"):
            if len(group) >= 3 and (group[0] == b"aik-gate") != (group[2] == b"942"):
                raise ValueError("console entry requires GID 942 reserved for aik-gate")
    if (len(accounts) != 1 or len(accounts[0]) != 7
            or accounts[0][2:4] != [b"0", b"0"]
            or accounts[0][5:] != [b"/root", b"/bin/bash"]):
        raise ValueError("console entry requires the standard root account and bash")
    if (len(passwords) != 1 or len(passwords[0]) != 9
            or not passwords[0][1].startswith((b"!", b"*"))):
        raise ValueError("console entry requires the root password to be locked")
    with directories(root, ("root",)) as home:
        for name in (".bash_login", ".bash_profile"):
            try:
                os.stat(name, dir_fd=home, follow_symlinks=False)
            except FileNotFoundError:
                continue
            raise ValueError(f"/root/{name} would override the console entry profile")


def manifest_entries(with_api, with_service_files, with_console_files):
    for entry in FM.ENTRIES:
        if entry["installer"] == "refresh":
            yield entry
        elif with_api and entry["path"] == API_PATH:
            # Kept for older command lines that still pass --with-api.
            # The manifest entry is a refresh piece now, so the branch
            # above already yields it; should the entry ever lose its
            # install step again, this arm is what keeps --with-api
            # working, and it leans on the entry keeping rebuild_src
            # (the manifest selftest pins that field to the same file
            # as src).
            yield {**entry, "src": entry["rebuild_src"]}
    for paths in (SERVICE_FILES if with_service_files else (),
                  CONSOLE_FILES if with_console_files else ()):
        for path in paths:
            yield dict(path=f"/{path}", src=f"factory/{path}", mode="0644",
                       postprocess="none",
                       previous=DISTRO_REPLACEMENTS.get(path))


def preflight(root, repo, prepared, entries):
    missing = []
    pending = []
    errors = []
    seen = set()
    count = 0
    for entry in entries:
        count += 1
        destination = PurePosixPath(entry["path"])
        if (destination.anchor != "/" or len(destination.parts) < 2
                or ".." in destination.parts or destination in seen):
            errors.append(f"invalid or duplicate manifest destination: {destination}")
            continue
        seen.add(destination)

        mode = int(entry["mode"], 8)
        previous = entry.get("previous")
        payload = expected = None
        try:
            source = repo / entry["src"]
            if not source.is_file():
                raise ValueError(f"missing source: {entry['src']}")
            payload = prepared.enter_context(FM.prepared(entry, repo))
            with open(payload, "rb") as stream:
                expected = digest(stream)
        except (OSError, ValueError, RuntimeError) as error:
            errors.append(f"{destination}: {error}")

        try:
            try:
                with directories(root, destination.parts[1:-1]) as parent:
                    matches = present(parent, destination.name, mode, expected, previous=previous)
            except FileNotFoundError:
                matches = False
        except (OSError, ValueError) as error:
            errors.append(f"{destination}: conflict: {error}")
            continue
        if not matches:
            missing.append(destination)
            if expected is not None:
                pending.append((destination, mode, payload, expected, previous))
    return count, missing, pending, errors


def install_one(root, destination, mode, payload, expected, mtime_ns=None, *, previous=None):
    with directories(root, destination.parts[1:-1], create=True) as parent:
        if present(parent, destination.name, mode, expected, mtime_ns, previous=previous):
            return False
        name = ".aik-stage-" + secrets.token_hex(12)
        fd = os.open(name, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW,
                     mode=0o600, dir_fd=parent)
        try:
            with os.fdopen(fd, "wb") as output, open(payload, "rb") as source:
                if digest(source, output) != expected:
                    raise ValueError("prepared source changed after preflight")
                output.flush()
                os.fchown(fd, 0, 0)
                os.fchmod(fd, mode)
                if mtime_ns is not None:
                    os.utime(fd, ns=(mtime_ns, mtime_ns))
                os.fsync(fd)
            try:
                os.link(name, destination.name, src_dir_fd=parent, dst_dir_fd=parent,
                        follow_symlinks=False)
            except FileExistsError:
                if present(parent, destination.name, mode, expected, mtime_ns, previous=previous):
                    return False
                if previous is None:
                    raise
                os.replace(name, destination.name, src_dir_fd=parent, dst_dir_fd=parent)
                name = None
            return True
        finally:
            if name is not None:
                os.unlink(name, dir_fd=parent)


@contextmanager
def offline_root(root_path):
    host = os.open("/", DIRECTORY)
    try:
        with directories(host, root_path.absolute().parts[1:]) as root:
            # Compare directory identity as well as handling a literal --root /.
            if os.path.samestat(os.fstat(host), os.fstat(root)):
                raise ValueError("refusing the running system root")
            try:
                with directories(root, ("var", "lib", "dpkg")) as db:
                    status = os.stat("status", dir_fd=db, follow_symlinks=False)
            except OSError as error:
                raise ValueError("offline root requires var/lib/dpkg/status") from error
            if not stat.S_ISREG(status.st_mode) or status.st_size == 0:
                raise ValueError("offline root requires a nonempty regular var/lib/dpkg/status")
            yield root
    finally:
        os.close(host)


def stage(root_path, repo, check, *, with_api=False, with_service_files=False,
          with_console_files=False):
    with offline_root(root_path) as root, ExitStack() as prepared:
        if with_console_files:
            check_console_accounts(root)
        entries = manifest_entries(with_api, with_service_files, with_console_files)
        count, missing, pending, errors = preflight(root, repo, prepared, entries)
        for error in errors:
            print(f"stage_manifest: {error}", file=sys.stderr)
        if errors or (check and missing):
            for path in missing:
                print(f"missing target: {path}", file=sys.stderr)
            return 1
        if pending and os.geteuid() != 0:
            raise ValueError("root is required to stage missing manifest files")

        installed = 0
        for path, mode, payload, expected, previous in pending:
            try:
                installed += install_one(root, path, mode, payload, expected, previous=previous)
            except (OSError, ValueError) as error:
                raise ValueError(f"{path}: {error}") from error
        print(f"Manifest: {count} files, {installed} staged, {count - installed} already match")
        return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path, help="prepared offline distribution root")
    parser.add_argument("--repo", type=Path, default=Path(FM.DEFAULT_REPO), help="source checkout")
    parser.add_argument("--check", action="store_true", help="require every file to exist and match")
    parser.add_argument("--with-api", action="store_true",
                        help="kept for older offline assembly command lines; the API "
                             "daemon is a refresh-manifest piece, so it is always "
                             "included and this flag adds nothing")
    parser.add_argument("--with-service-files", action="store_true",
                        help="include shared service units and their tracked inputs")
    parser.add_argument("--with-console-files", action="store_true",
                        help="include the offline console entry and its shared configuration")
    args = parser.parse_args()
    try:
        return stage(args.root, args.repo, args.check, with_api=args.with_api,
                     with_service_files=args.with_service_files,
                     with_console_files=args.with_console_files)
    except (OSError, ValueError) as error:
        print(f"stage_manifest: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
