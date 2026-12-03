#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Fetch, verify and rebuild the locked Ubuntu Jammy distribution base."""

import argparse
import csv
from dataclasses import dataclass
import gzip
import hashlib
from http.client import HTTPException
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile
from urllib.parse import unquote, urlsplit
from urllib.request import HTTPRedirectHandler, build_opener


BUILD = Path(__file__).resolve().parent
KEY_FIELDS = ("package", "architecture", "version")
ARTIFACT_FIELDS = KEY_FIELDS + ("size", "sha256", "url", "index_url", "index_sha256")
ARCHIVE_HOSTS = {"archive.ubuntu.com", "snapshot.ubuntu.com"}
CHUNK_SIZE = 1024 * 1024


@dataclass(frozen=True)
class Archive:
    identity: tuple[str, str, str]
    filename: str
    size: int
    sha256: str
    url: str


def read_table(path, expected):
    with path.open(encoding="ascii", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if reader.fieldnames != list(expected):
            raise ValueError(f"{path.name}: unexpected columns")
        rows = []
        for row in reader:
            if None in row or any(not value for value in row.values()):
                raise ValueError(f"{path.name}:{reader.line_num}: incomplete row")
            rows.append(row)
        return rows


def package_identity(row):
    package, architecture, version = (row[name] for name in KEY_FIELDS)
    if not re.fullmatch(r"[a-z0-9][a-z0-9.+-]+", package):
        raise ValueError(f"invalid Debian package name: {package!r}")
    if architecture not in ("all", "amd64"):
        raise ValueError(f"{package}: unsupported architecture {architecture!r}")
    if not re.fullmatch(r"(?:[0-9]+:)?[0-9][0-9A-Za-z.+~:-]*", version):
        raise ValueError(f"{package}: invalid Debian version {version!r}")
    return package, architecture, version


def ubuntu_url(url):
    parsed = urlsplit(url)
    if (not url.isascii() or any(ord(ch) <= 32 or ch == "\x7f" for ch in url)
            or parsed.scheme != "https" or parsed.hostname not in ARCHIVE_HOSTS
            or parsed.username is not None or parsed.password is not None
            or parsed.port not in (None, 443) or not parsed.path.startswith("/")
            or parsed.query or parsed.fragment):
        raise ValueError("archive and index URLs must use the official HTTPS Ubuntu archive or snapshot")
    return parsed


def read_artifact_table(path):
    archives = {}
    filenames = set()
    indexes = {}
    for row in read_table(path, ARTIFACT_FIELDS):
        identity = package_identity(row)
        parsed = ubuntu_url(row["url"])
        ubuntu_url(row["index_url"])
        filename = unquote(parsed.path.rsplit("/", 1)[-1])
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.+~_:-]*\.deb", filename):
            raise ValueError(f"{identity[0]}: invalid .deb filename")
        if identity in archives or filename in filenames:
            raise ValueError(f"{identity[0]}: duplicate artifact or cache filename")
        if not re.fullmatch(r"[1-9][0-9]*", row["size"]):
            raise ValueError(f"{filename}: invalid archive size")
        if any(not re.fullmatch(r"[0-9a-f]{64}", row[field])
               for field in ("sha256", "index_sha256")):
            raise ValueError(f"{filename}: invalid SHA256")
        if indexes.setdefault(row["index_url"], row["index_sha256"]) != row["index_sha256"]:
            raise ValueError(f"{filename}: conflicting hashes for the same signed index")
        archives[identity] = Archive(identity, filename, int(row["size"]),
                                     row["sha256"], row["url"])
        filenames.add(filename)
    return archives


def read_archives():
    locked = [package_identity(row) for row in read_table(BUILD / "distro-base.lock.tsv", KEY_FIELDS)]
    if not locked or len({key[0] for key in locked}) != len(locked):
        raise ValueError("package lock is empty or contains duplicate package names")
    archives = read_artifact_table(BUILD / "distro-base.artifacts.tsv")
    if set(locked) != archives.keys():
        missing = set(locked) - archives.keys()
        extra = archives.keys() - set(locked)
        raise ValueError(f"locks differ: missing artifacts={sorted(missing)}, extra artifacts={sorted(extra)}")
    return [archives[identity] for identity in locked]


def open_archive(path, expected_size):
    # Reject links and nonregular files before reading bytes from a shared cache.
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    stream = os.fdopen(fd, "rb")
    metadata = os.fstat(stream.fileno())
    if not stat.S_ISREG(metadata.st_mode) or metadata.st_size != expected_size:
        stream.close()
        raise ValueError(f"{path}: expected a regular archive of {expected_size} bytes")
    return stream


def verify_archive(path, archive):
    with open_archive(path, archive.size) as stream:
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(CHUNK_SIZE), b""):
            digest.update(block)
        if digest.hexdigest() != archive.sha256:
            raise ValueError(f"{path}: SHA256 mismatch")
        stream.seek(0)
        control = subprocess.check_output(
            ["dpkg-deb", "-f", "-", "Package", "Architecture", "Version"],
            stdin=stream, text=True,
        )
    fields = dict(line.split(": ", 1) for line in control.splitlines())
    actual = tuple(fields.get(name) for name in ("Package", "Architecture", "Version"))
    if actual != archive.identity:
        raise ValueError(f"{path}: expected package identity {archive.identity}, got {actual}")


class UbuntuRedirects(HTTPRedirectHandler):
    def redirect_request(self, request, response, code, message, headers, new_url):
        ubuntu_url(new_url)
        return super().redirect_request(request, response, code, message, headers, new_url)


def fetch(cache, archives):
    cache.mkdir(parents=True, exist_ok=True)
    opener = build_opener(UbuntuRedirects())
    downloaded = 0
    for archive in archives:
        path = cache / archive.filename
        if path.exists() or path.is_symlink():
            verify_archive(path, archive)
            continue
        with tempfile.NamedTemporaryFile(dir=cache, prefix=".download-", delete=False) as file:
            temporary = Path(file.name)
            try:
                remaining = archive.size
                with opener.open(archive.url, timeout=60) as response:
                    for block in iter(lambda: response.read(CHUNK_SIZE), b""):
                        remaining -= len(block)
                        if remaining < 0:
                            raise ValueError(f"{archive.filename}: download exceeds locked size")
                        file.write(block)
                file.flush()
                os.fsync(file.fileno())
                file.close()
                verify_archive(temporary, archive)
                try:
                    os.link(temporary, path)
                    downloaded += 1
                except FileExistsError:
                    # A parallel fetch published this name. Check the winner without replacing it.
                    verify_archive(path, archive)
            finally:
                temporary.unlink()
    print(f"Verified {len(archives)} archives ({downloaded} downloaded)")


def verify(cache, archives):
    for archive in archives:
        verify_archive(cache / archive.filename, archive)
    print(f"Verified {len(archives)} archives")


def make_repository(repository, cache, archives):
    pool = repository / "pool"
    pool.mkdir()
    for archive in archives:
        staged = pool / archive.filename
        with open_archive(cache / archive.filename, archive.size) as source, staged.open("wb") as dest:
            shutil.copyfileobj(source, dest, CHUNK_SIZE)
        # Check the copied bytes that will actually reach debootstrap.
        verify_archive(staged, archive)

    suite = repository / "dists/jammy"
    binary = suite / "main/binary-amd64"
    binary.mkdir(parents=True)
    packages = subprocess.check_output(["apt-ftparchive", "packages", "pool"], cwd=repository)
    (binary / "Packages").write_bytes(packages)
    (binary / "Packages.gz").write_bytes(gzip.compress(packages, mtime=0))
    release = subprocess.check_output([
        "apt-ftparchive",
        "-o", "APT::FTPArchive::Release::Suite=jammy",
        "-o", "APT::FTPArchive::Release::Codename=jammy",
        "-o", "APT::FTPArchive::Release::Architectures=amd64",
        "-o", "APT::FTPArchive::Release::Components=main",
        "release", "dists/jammy",
    ], cwd=repository)
    (suite / "Release").write_bytes(release)


def verify_installed(target, archives):
    output = subprocess.check_output([
        "dpkg-query", f"--admindir={target / 'var/lib/dpkg'}", "-W",
        "-f=${Package}\t${Architecture}\t${Version}\t${Status}\n",
    ], text=True)
    actual = set()
    for line in output.splitlines():
        package, architecture, version, status = line.split("\t")
        if status in ("install ok installed", "hold ok installed"):
            actual.add((package, architecture, version))

    expected = {archive.identity for archive in archives}
    if expected != actual:
        raise ValueError(f"installed set differs: missing={sorted(expected - actual)}, "
                         f"extra={sorted(actual - expected)}")

    audit = subprocess.run(["dpkg", f"--root={target}", "--audit"],
                           text=True, capture_output=True, check=True)
    if audit.stdout.strip() or audit.stderr.strip():
        raise ValueError(f"dpkg audit reported issues:\n{audit.stdout}{audit.stderr}".rstrip())


def remove_repository_source(target, repository):
    sources = target / "etc/apt/sources.list"
    if sources.is_symlink():
        raise ValueError(f"{sources}: unexpected symlink to APT source list")
    if not sources.is_file():
        return
    local_uris = {repository.as_uri(), f"file:{repository}"}
    lines = sources.read_text(encoding="utf-8").splitlines(keepends=True)
    retained = []
    for line in lines:
        fields = line.split()
        if len(fields) < 2 or fields[0] != "deb" or fields[1] not in local_uris:
            retained.append(line)
    if retained != lines:
        sources.write_text("".join(retained), encoding="utf-8")


PROFILE_OVERLAYS = (
    "etc/nftables.conf",
    "etc/systemd/journald.conf",
    "etc/systemd/timesyncd.conf",
)
RESOLVER_KEYS = ("DNS", "FallbackDNS")


def read_resolver_conf(path):
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
        with os.fdopen(fd, "rb") as stream:
            if not stat.S_ISREG(os.fstat(stream.fileno()).st_mode):
                raise ValueError("resolver configuration must be a regular file")
            text = stream.read().decode("utf-8")
    except (OSError, UnicodeError):
        raise ValueError("cannot read resolver configuration") from None

    settings = {}
    in_resolve = continued = previous_selected = False
    for raw in text.split("\n"):
        line = raw.removesuffix("\r").strip(" \t")
        if not line or line.startswith(("#", ";")):
            continue
        continues = line.endswith("\\")
        if continued:
            continued = continues
            continue
        continued = continues
        if line.startswith("[") and line.endswith("]"):
            in_resolve = line == "[Resolve]"
            previous_selected = False
            continue

        key, separator, value = line.partition("=")
        key = key.strip(" \t")
        if previous_selected and not separator:
            raise ValueError("resolver values must fit on one line")
        previous_selected = in_resolve and key in RESOLVER_KEYS
        if not previous_selected:
            continue
        if not separator or key in settings:
            raise ValueError("resolver configuration has an invalid or duplicate selected key")
        # Keep attached #server-name suffixes and discard separate inline comments.
        value = re.split(r"(?:^|[ \t])[#;]", value.strip(" \t"), maxsplit=1)[0].rstrip(" \t")
        if continues or value.endswith("\\") or not re.fullmatch(r"[\x20-\x7e\t]*", value):
            raise ValueError("resolver values must contain only printable single-line text")
        settings[key] = value.encode("ascii")

    if not settings:
        raise ValueError("resolver configuration must explicitly set DNS or FallbackDNS under [Resolve]")
    return settings


def render_resolver(stock, settings):
    values = {key.encode("ascii"): value for key, value in settings.items()}
    replaced = set()
    lines = stock.splitlines(keepends=True)
    in_resolve = False
    for index, line in enumerate(lines):
        content = line.strip()
        if content.startswith(b"[") and content.endswith(b"]"):
            in_resolve = content == b"[Resolve]"
        if not in_resolve or not content.startswith(b"#"):
            continue
        key, separator, _ = content[1:].partition(b"=")
        key = key.strip()
        if not separator or key not in values:
            continue
        if key in replaced:
            raise ValueError("stock resolver configuration has duplicate defaults")
        replaced.add(key)
        ending = line[len(line.rstrip(b"\r\n")):]
        lines[index] = key + b"=" + values[key] + ending
    if replaced != values.keys():
        raise ValueError("stock resolver configuration is missing an expected default")
    return b"".join(lines)


def profile_path(root, relative, *, directory=False, optional=False):
    parts = Path(relative).parts
    path = root
    for part in parts[:-1]:
        path /= part
        if not stat.S_ISDIR(path.lstat().st_mode):
            raise ValueError(f"factory profile requires a real directory at {path.relative_to(root)}")
    path /= parts[-1]
    try:
        metadata = path.lstat()
    except FileNotFoundError:
        if optional:
            return path
        raise
    valid = (stat.S_ISDIR(metadata.st_mode) if directory
             else stat.S_ISREG(metadata.st_mode) and metadata.st_nlink == 1)
    if not valid:
        raise ValueError(f"unsafe factory profile path: {relative}")
    return path


def apply_factory_profile(root, resolver):
    if not stat.S_ISDIR(root.lstat().st_mode):
        raise ValueError("factory profile requires a real output root directory")

    # Preflight output paths and resolver defaults before changing the new tree.
    prune = [profile_path(root, f"usr/share/{name}", directory=True, optional=True)
             for name in ("man", "apport", "gcc", "gdb")]
    overlays = [(BUILD.parent / "factory" / relative, profile_path(root, relative, optional=True))
                for relative in PROFILE_OVERLAYS]
    for src, _ in overlays:
        if not stat.S_ISREG(src.lstat().st_mode):
            raise ValueError("factory profile overlay must be a regular file")
    system = profile_path(root, "etc/systemd/system.conf")
    stock_system = system.read_bytes()
    last_section = b""
    for line in stock_system.splitlines():
        line = line.strip()
        if line.startswith(b"[") and line.endswith(b"]"):
            last_section = line
    if last_section != b"[Manager]" or not stock_system.endswith(b"\n"):
        raise ValueError("stock system.conf must end with LF in the [Manager] section")
    watchdog = (BUILD / "distro-base-watchdog.append.conf").read_bytes()
    if resolver:
        resolved = profile_path(root, "etc/systemd/resolved.conf")
        resolved_content = render_resolver(resolved.read_bytes(), resolver)

    # rmtree removes links inside these directories without walking their targets.
    for path in prune:
        if path.exists():
            shutil.rmtree(path)
    for src, dst in overlays:
        shutil.copy2(src, dst)
    with system.open("ab") as stream:
        stream.write(watchdog)
    if resolver:
        resolved.write_bytes(resolved_content)


def rebuild(cache, target, archives, *, factory_profile=False, resolver=None):
    if target.exists() or target.is_symlink():
        raise ValueError(f"{target}: rebuild requires a new output directory")
    target = target.parent.resolve(strict=True) / target.name
    for name in ("apt-ftparchive", "unshare", "debootstrap", "dpkg-query", "dpkg"):
        if shutil.which(name) is None:
            raise ValueError(f"{name} is required to rebuild the distribution base")

    with tempfile.TemporaryDirectory(prefix="aik-distro-repo-") as scratch:
        repository = Path(scratch).resolve()
        make_repository(repository, cache, archives)
        include = ",".join(archive.identity[0] for archive in archives)
        environment = dict(os.environ, LC_ALL="C", DEBIAN_FRONTEND="noninteractive", SYSTEMD_OFFLINE="1")
        target.mkdir()
        # All repository inputs have been checked against signed-index material pinned in the lock.
        # Signature checking is disabled only for this private local repository, with networking off.
        subprocess.run([
            "unshare", "--mount", "--propagation", "private", "--net", "--pid", "--fork",
            "--kill-child", "--mount-proc", "--",
            "debootstrap", "--arch=amd64", "--variant=minbase", "--merged-usr",
            f"--include={include}", "--no-check-gpg", "jammy", str(target), repository.as_uri(),
        ], env=environment, check=True)
        verify_installed(target, archives)
        remove_repository_source(target, repository)
        if factory_profile:
            apply_factory_profile(target, resolver)
    print(f"Rebuilt {target} with {len(archives)} exact packages; dpkg audit clean")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    fetch_parser = commands.add_parser("fetch", help="download missing and verify existing locked .deb archives")
    verify_parser = commands.add_parser("verify", help="check all locked .deb archives without changing cache contents")
    build_parser = commands.add_parser("rebuild", help="as root, build a new base tree from verified archives")
    for command in (fetch_parser, verify_parser, build_parser):
        command.add_argument("cache", type=Path)
    build_parser.add_argument("target", type=Path)
    build_parser.add_argument("--factory-profile", action="store_true",
                              help="apply the factory pruning and base configuration")
    build_parser.add_argument("--resolver-conf", type=Path,
                              help="read site DNS/FallbackDNS overrides for the factory profile")
    args = parser.parse_args()

    if args.command == "rebuild" and args.resolver_conf is not None and not args.factory_profile:
        build_parser.error("--resolver-conf requires --factory-profile")
    try:
        if args.command == "rebuild" and os.geteuid() != 0:
            raise ValueError("rebuild requires root")
        archives = read_archives()
        if args.command == "fetch":
            fetch(args.cache, archives)
        elif args.command == "verify":
            verify(args.cache, archives)
        else:
            resolver = read_resolver_conf(args.resolver_conf) if args.resolver_conf is not None else None
            rebuild(args.cache, args.target, archives, factory_profile=args.factory_profile,
                    resolver=resolver)
    except subprocess.CalledProcessError as error:
        print(f"distro_base: {error.cmd[0]} exited with status {error.returncode}", file=sys.stderr)
        return 1
    except (OSError, ValueError, HTTPException) as error:
        print(f"distro_base: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
