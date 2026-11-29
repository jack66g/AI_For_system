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
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SPEC = runpy.run_path(str(ROOT / "factory/usr/local/libexec/aikernel/desktop-component"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--occ", type=Path, default=ROOT / "user/ai-runtime/occ/occ")
    parser.add_argument("--ime", type=Path, default=ROOT / "user/input-method/aikime/aik-ime")
    parser.add_argument("--x11", action="store_true", help="package the independent X11 compatibility worker")
    args = parser.parse_args()
    names, destination = SPEC["select_component"]("aik-desktop-x11" if args.x11 else "aik-desktop")
    source = {"aik-desktop-graphics": args.build_dir / "aik-desktop-graphics",
              "aik-occ-watch": args.build_dir / "aik-occ-watch", "aik-ime": args.ime,
              "aik-x11-compat": args.build_dir / "aik-x11-compat"}
    files = {name: source[name].read_bytes() for name in names}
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
                        member.mode = 0o755 if name.startswith("files/") else 0o644
                        tar.addfile(member, io.BytesIO(data))
        digest = SPEC["sha"](staged.read_bytes())
        SPEC["read_package"](staged, digest)
        os.link(staged, args.output)
    print(f"{digest}  {args.output}")


if __name__ == "__main__":
    main()
