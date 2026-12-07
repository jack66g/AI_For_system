#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Reject model payloads in factory trees and ISO rootfs archives."""

import argparse
import os
from pathlib import Path, PurePosixPath
import stat
import sys
import tarfile


OLLAMA_MODELS = ("var", "lib", "ollama", "models")
HOME_MODELS = (".ollama", "models")
HOME_VOICE = (".local", "share", "aikernel", "voice")
WEIGHT_SUFFIXES = (".gguf", ".safetensors")


def is_model_path(parts):
    if not parts:
        return False
    name = parts[-1].lower()
    return (
        parts[:len(OLLAMA_MODELS)] == OLLAMA_MODELS
        or any(parts[i:i + 2] == HOME_MODELS for i in range(len(parts) - 1))
        or any(parts[i:i + 4] == HOME_VOICE for i in range(len(parts) - 3))
        or name.endswith(WEIGHT_SUFFIXES)
        or (name.startswith("ggml-") and name.endswith(".bin"))
    )


def verify_root(root):
    def walker_error(error):
        raise error

    for directory, dirs, files in os.walk(root, onerror=walker_error):
        parent = Path(directory).relative_to(root)
        for name in dirs + files:
            relative = parent / name
            if is_model_path(relative.parts):
                if not stat.S_ISDIR((root / relative).lstat().st_mode):
                    raise ValueError(f"model payload is not allowed: {relative.as_posix()!r}")


def verify_tar(archive):
    with tarfile.open(archive, "r|*") as factory:
        for entry in factory:
            parts = PurePosixPath(entry.name.lstrip("/")).parts
            if not entry.isdir() and is_model_path(parts):
                raise ValueError(f"model payload is not allowed: {entry.name!r}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--root", type=Path)
    source.add_argument("--tar", type=Path)
    args = parser.parse_args()
    try:
        if args.root is not None:
            verify_root(args.root)
        else:
            verify_tar(args.tar)
    except (OSError, ValueError, tarfile.TarError) as error:
        print(f"Factory model check: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
