#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Stage the X11 and application catalog runtime in a desktop factory root."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


HOST_PROGRAMS = ("xauth", "xkbcomp", "xclock", "xmessage", "xev")
DATA = ("/usr/share/X11/xkb", "/usr/share/X11/locale",
        "/usr/share/fonts/X11/misc")
LOADER = "/lib64/ld-linux-x86-64.so.2"
CATALOG_LIBRARY = "/usr/lib/x86_64-linux-gnu/libgio-2.0.so.0"
WORKER = "/usr/local/libexec/aikernel/desktop-x11/aik-x11-compat"


def run(*args):
    return subprocess.check_output(args, text=True).strip()


def hash_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def stage(root, xvfb_deb):
    root = root.resolve(strict=True)
    if root == Path("/") or not (root / "etc/aikernel/FACTORY-MANIFEST.txt").is_file():
        raise ValueError("expected the refreshed disposable factory root")
    package = run("dpkg-deb", "-f", xvfb_deb, "Package")
    arch = run("dpkg-deb", "-f", xvfb_deb, "Architecture")
    if (package, arch) != ("xvfb", "amd64"):
        raise ValueError("expected an amd64 xvfb Debian package")
    manifest = {}

    def install(source, name, origin):
        source = source.resolve(strict=True)
        target = root / name.lstrip("/")
        if not target.parent.resolve().is_relative_to(root):
            raise ValueError(f"runtime path escapes the factory root: {name}")
        target.parent.mkdir(parents=True, exist_ok=True)
        if target.exists() or target.is_symlink():
            if not target.resolve(strict=True).is_relative_to(root) or not target.is_file():
                raise ValueError(f"invalid preexisting runtime path: {name}")
            origin = "factory base"
        else:
            shutil.copy2(source, target)
        manifest[name] = {"origin": origin, "sha256": hash_file(target)}

    def dependencies(executable):
        report = run("ldd", executable)
        if "not found" in report:
            raise ValueError(f"{executable}: unmet builder dependency\n{report}")
        for path in re.findall(r"=>\s+(/\S+)", report):
            if path not in manifest:
                install(Path(path), path, "builder package library")

    with tempfile.TemporaryDirectory() as directory:
        subprocess.run(("dpkg-deb", "-x", xvfb_deb, directory), check=True)
        package_root = Path(directory)
        xvfb = package_root / "usr/bin/Xvfb"
        origin = "xvfb " + run("dpkg-deb", "-f", xvfb_deb, "Version")
        install(xvfb, "/usr/bin/Xvfb", origin)
        license_path = "/usr/share/doc/xvfb/copyright"
        install(package_root / license_path.lstrip("/"), license_path, origin)
        dependencies(xvfb)

    for program in HOST_PROGRAMS:
        path = "/usr/bin/" + program
        install(Path(path), path, run("dpkg-query", "-S", path))
        dependencies(path)
    dependencies(root / WORKER.lstrip("/"))
    # The app catalog opens GIO with dlopen, so ldd on the worker omits it.
    install(Path(CATALOG_LIBRARY), CATALOG_LIBRARY, run("dpkg-query", "-S", CATALOG_LIBRARY))
    dependencies(CATALOG_LIBRARY)
    for directory in DATA:
        path = Path(directory)
        origin = run("dpkg-query", "-S", path)
        for source in sorted(path.rglob("*")):
            # fontconfig writes a per-directory .uuid marker at boot; it is
            # volatile and must not enter the uninstall/restore set.
            if source.is_file() and not source.name.startswith("."):
                install(source, str(source), origin)

    for path in ("/usr/bin/Xvfb", WORKER, CATALOG_LIBRARY, *("/usr/bin/" + p for p in HOST_PROGRAMS)):
        report = run("chroot", root, LOADER, "--list", path)
        if "not found" in report:
            raise ValueError(f"{path}: unmet image dependency\n{report}")
    report = root / "etc/aikernel/X11-RUNTIME.json"
    report.write_text(json.dumps({"xvfb_package_sha256": hash_file(xvfb_deb),
                                  "files": manifest}, sort_keys=True, indent=2) + "\n")
    print(f"X11 runtime checked in factory root: {len(manifest)} files")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("xvfb_deb", type=Path)
    args = parser.parse_args()
    stage(args.root, args.xvfb_deb)


if __name__ == "__main__":
    main()
