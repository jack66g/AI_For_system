#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Build both image editions from one freshly refreshed factory tree.
set -euo pipefail

if (( $# != 2 )); then
    echo "usage: $0 OUTPUT_DIRECTORY DESKTOP_COMPONENT_PACKAGE" >&2
    exit 2
fi
if (( EUID != 0 )); then
    echo "run on the image builder as root" >&2
    exit 2
fi
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
build_home=${AIK_BUILD_HOME:?set AIK_BUILD_HOME to the builder home directory}
seed=$(realpath -- "${AIK_FACTORY_SEED:-$build_home/w7i-rootfs}")
out=$(realpath -- "$1")
package=$(realpath -- "$2")
version_file=${AIK_VERSION_FILE:-$repo/build/VERSION}
version=$(cat "$version_file")
[[ "$version" =~ ^0\.1\.0-alpha\.[0-9]+(\.[0-9]+)*$ ]]
[[ -d "$out" && -f "$package" && -d "$seed/etc" && -d "$seed/usr/local" ]]

console="AIKernel-$version-x86_64-console.iso"
desktop="AIKernel-$version-x86_64-desktop.iso"
for name in "$console" "$desktop" SHA256SUMS; do
    if [[ -e "$out/$name" || -L "$out/$name" ]]; then
        echo "output exists: $out/$name" >&2
        exit 1
    fi
done
work=$(mktemp -d "$out/.aikernel-editions.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
chmod 0755 "$work"
root="$work/root"
mkdir "$root"

# Keep the seed read-only. Leave legacy Web demo state and machine-specific
# provisioning data outside both new editions.
tar -C "$seed" \
    --exclude='./opt/aikdesktop' \
    --exclude='./var/lib/aikdesktop' \
    --exclude='./etc/systemd/system/aik-desktop.service' \
    --exclude='./etc/systemd/system/multi-user.target.wants/aik-desktop.service' \
    --exclude='./root/.ssh/authorized_keys' \
    --exclude='./var/lib/ollama/.ollama/id_ed25519*' \
    -cf - . | tar -C "$root" -xpf -

export AIK_REPO="$repo" AIK_BUILD_HOME="$build_home" AIK_FACTORY_ROOT="$root"
export AIK_VERSION_FILE="$version_file"
export AIK_GRUB_CONFIG="$work/grub.cfg"
export AIK_INITRD="$work/initrd.img"
unset AIK_PROVISION_PUBKEY
cp "$repo/packaging/iso/grub.cfg" "$AIK_GRUB_CONFIG"
python3 "$repo/packaging/factory/refresh.py"
python3 "$repo/packaging/factory/factory_manifest.py" --check-installed --root "$root" --repo "$repo"
bash "$repo/packaging/initramfs/build.sh"
cp "$AIK_GRUB_CONFIG" "$work/grub-base.cfg"

pack() {
    local edition=$1 name=$2
    python3 - "$work/grub-base.cfg" "$AIK_GRUB_CONFIG" "$version" "$edition" <<'PY'
from pathlib import Path
import sys

source, destination, version, edition = sys.argv[1:]
title = f"Install AIKernel {version}"
Path(destination).write_text(Path(source).read_text().replace(title, f"{title} [{edition}]"))
PY
    AIK_ISO_EDITION="$edition" AIK_ISO_OUTPUT="$work/$name" \
        bash "$repo/packaging/iso/build.sh"
}
pack console "$console"

digest=$(sha256sum "$package" | cut -d ' ' -f 1)
AIK_UPGRADE_ROOT="$root" "$root/usr/local/sbin/aik-upgrade" \
    install userland --component aik-desktop "$package" "$digest"
pack desktop "$desktop"

(cd "$work" && sha256sum "$console" "$desktop" > SHA256SUMS)
for name in "$console" "$desktop" SHA256SUMS; do
    ln -- "$work/$name" "$out/$name"
done
(cd "$out" && sha256sum -c SHA256SUMS)
