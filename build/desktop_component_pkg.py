#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Build a deterministic, digest-pinned W-7 desktop preview package."""
import argparse
import gzip
import io
import json
import os
from pathlib import Path
import runpy
import stat
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SPEC = runpy.run_path(str(ROOT / "factory/usr/local/libexec/aikernel/desktop-component"))
WEB_PREFIX = "/opt/aikdesktop"
WEB_UNIT = "/etc/systemd/system/aik-desktop.service"
WEB_GREETER = "/usr/local/libexec/aikernel/aik-greeter"
WEB_GREETER_SOURCE = "user/console/greeter/aik-greeter"
WEB_LIMIT = 32 * 1024 * 1024
WEB_EXCLUDE = ("run.sh", "Makefile", "server.py")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def web_file(path):
    require(stat.S_ISREG(path.lstat().st_mode), f"desktop web source is not a regular file: {path}")
    return path.read_bytes()


def web_assets(source):
    files = {f"{WEB_PREFIX}/{name}": web_file(source / name)
             for name in ("README.md", "theme.json", "desktopd")}
    for tree in ("static", "data", "locales"):
        base = source / tree
        require(base.is_dir(), f"missing desktop web asset directory: {tree}")
        for path in sorted(base.rglob("*")):
            relative = path.relative_to(base)
            if any(part == "tests" for part in relative.parts[:-1]):
                continue
            if path.name in WEB_EXCLUDE or path.name.endswith(".c"):
                continue
            info = path.lstat()
            if stat.S_ISDIR(info.st_mode):
                continue
            require(stat.S_ISREG(info.st_mode),
                    f"desktop web asset is not a regular file: {path}")
            files[f"{WEB_PREFIX}/{tree}/{relative.as_posix()}"] = path.read_bytes()
    return files


def build_web(args):
    require(args.source_dir is not None, "--source-dir is required with --web")
    require(args.unit is not None, "--unit is required with --web")
    require(args.source_dir.is_dir(), f"no such desktop web source directory: {args.source_dir}")
    files = web_assets(args.source_dir)
    files[WEB_UNIT] = web_file(args.unit)
    greeter = args.greeter if args.greeter is not None else ROOT / WEB_GREETER_SOURCE
    greeter_data = web_file(greeter)
    require(greeter_data.startswith(b"#!") and
            b"python3" in greeter_data.split(b"\n", 1)[0],
            "aik-greeter is not a Python script")
    files[WEB_GREETER] = greeter_data
    binary = files[f"{WEB_PREFIX}/desktopd"]
    require(binary[:6] == b"\x7fELF\x02\x01" and binary[18:20] == b"\x3e\x00",
            "desktopd is not a native x86-64 ELF")
    modes = {name: (0o755 if name in (f"{WEB_PREFIX}/desktopd", WEB_GREETER)
                    else 0o644) for name in files}
    digest = SPEC["sha"](args.occ.read_bytes())
    metadata = {"format": "aikernel.desktop-web.v1", "id": "aik-desktop-web",
                "arch": "x86_64", "occ_sha256": digest}
    manifest = "".join(
        f"{SPEC['sha'](files[name])}\t{modes[name]:04o}\troot:root\tf\t{name}\n"
        for name in sorted(files)
    ).encode()
    package = {"component.json": json.dumps(metadata, sort_keys=True).encode() + b"\n",
               "manifest.tsv": manifest}
    package.update({f"files{name}": files[name] for name in sorted(files)})
    require(sum(len(data) for data in package.values()) <= WEB_LIMIT,
            "unpacked desktop web package is too large")
    with tempfile.TemporaryDirectory(dir=args.output.parent) as directory:
        staged = Path(directory) / "desktop-web.tar.gz"
        with staged.open("wb") as output:
            with gzip.GzipFile(filename="", fileobj=output, mode="wb", mtime=0) as compressed:
                with tarfile.open(fileobj=compressed, mode="w|", format=tarfile.USTAR_FORMAT) as tar:
                    for name in sorted(package):
                        data = package[name]
                        member = tarfile.TarInfo(name)
                        member.size = len(data)
                        member.mode = (0o644 if name in ("component.json", "manifest.tsv")
                                       else modes[name[len("files"):]])
                        tar.addfile(member, io.BytesIO(data))
        expected = SPEC["sha"](staged.read_bytes())
        require(staged.stat().st_size <= WEB_LIMIT, "desktop web package is too large")
        extra = runpy.run_path(str(ROOT / "factory/usr/local/libexec/aikernel/desktop-extra-component"))
        extra["read_package"](staged, expected)
        os.link(staged, args.output)
    print(f"{expected}  {args.output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--build-dir", type=Path)
    parser.add_argument("--occ", type=Path, default=ROOT / "user/ai-runtime/occ/occ")
    parser.add_argument("--ime", type=Path, default=ROOT / "user/input-method/aikime/aik-ime")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--x11", action="store_true", help="package the independent X11 compatibility worker")
    modes.add_argument("--web", action="store_true", help="package the Web desktop as an uninstallable component")
    modes.add_argument("--voice-runtime", type=Path, metavar="STAGE",
                       help="package verified voice runtime inputs staged by desktop_voice_runtime.sh")
    parser.add_argument("--source-dir", type=Path)
    parser.add_argument("--unit", type=Path)
    parser.add_argument("--greeter", type=Path,
                        help="override the B7-2 graphical login greeter source")
    args = parser.parse_args()
    if args.web:
        build_web(args)
        return
    if args.voice_runtime:
        names, destination = SPEC["select_component"]("aik-desktop-voice")
        voice = ROOT / "packaging/desktop/voice"
        source = {name: args.voice_runtime / name for name in names}
        source.update({"arecord": voice / "run.sh", "whisper-cli": voice / "run.sh",
                       "alsa.conf": voice / "alsa.conf"})
    else:
        if args.build_dir is None:
            parser.error("--build-dir is required for native component packages")
        names, destination = SPEC["select_component"]("aik-desktop-x11" if args.x11 else "aik-desktop")
        source = {"aik-desktop-graphics": args.build_dir / "aik-desktop-graphics",
                  "aik-occ-watch": args.build_dir / "aik-occ-watch", "aik-ime": args.ime,
                  "aik-x11-compat": args.build_dir / "aik-x11-compat"}
    files = {name: (web_file(source[name]) if args.voice_runtime else source[name].read_bytes()) for name in names}
    digest = SPEC["sha"](args.occ.read_bytes())
    meta = json.dumps(SPEC["describe"](digest), sort_keys=True).encode() + b"\n"
    package = {
        "manifest.tsv": SPEC["manifest"](files),
        "component.json": meta,
        **{f"files/{destination}/{name}": data for name, data in files.items()},
    }
    with tempfile.TemporaryDirectory(dir=args.output.parent) as directory:
        staged = Path(directory) / "desktop.tar.gz"
        with staged.open("wb") as output:
            with gzip.GzipFile(filename="", fileobj=output, mode="wb", mtime=0) as compressed:
                with tarfile.open(fileobj=compressed, mode="w|", format=tarfile.USTAR_FORMAT) as tar:
                    for name, data in package.items():
                        member = tarfile.TarInfo(name)
                        member.size = len(data)
                        member.mode = SPEC["payload_mode"](name.rsplit("/", 1)[-1]) if name.startswith("files/") else 0o644
                        tar.addfile(member, io.BytesIO(data))
        digest = SPEC["sha"](staged.read_bytes())
        SPEC["read_package"](staged, digest)
        os.link(staged, args.output)
    print(f"{digest}  {args.output}")


if __name__ == "__main__":
    main()
