#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Build both image editions from one freshly refreshed factory tree.
set -euo pipefail

if (( $# != 4 )); then
    echo "usage: $0 OUTPUT_DIRECTORY DESKTOP_PACKAGE X11_PACKAGE XVFB_DEB" >&2
    exit 2
fi
if (( EUID != 0 )); then
    echo "run on the image builder as root" >&2
    exit 2
fi
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
build_home=${AIK_BUILD_HOME:?set AIK_BUILD_HOME to the builder home directory}
kernel_build=${AIK_KERNEL_BUILD:-}
if [[ -z "$kernel_build" || ! -f "$kernel_build/arch/x86/boot/bzImage" ]]; then
    echo "set AIK_KERNEL_BUILD to the 6.18.66 build tree (e.g. $build_home/linux-6.18.66)" >&2
    exit 2
fi
kernel_build=$(realpath -- "$kernel_build")
seed=$(realpath -- "${AIK_FACTORY_SEED:-$build_home/w7i-rootfs}")
out=$(realpath -- "$1")
package=$(realpath -- "$2")
x11_package=$(realpath -- "$3")
xvfb_deb=$(realpath -- "$4")
version_file=${AIK_VERSION_FILE:-$repo/build/VERSION}
version=$(cat "$version_file")
[[ "$version" =~ ^0\.1\.0-alpha\.[0-9]+(\.[0-9]+)*$ ]]
[[ -d "$out" && -f "$package" && -f "$x11_package" && -f "$xvfb_deb" && -d "$seed/etc" && -d "$seed/usr/local" ]]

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

# Keep the seed read-only. Stage the console first and leave runtime state
# and machine-specific provisioning data outside both new editions.
tar -C "$seed" \
    --exclude='./opt/aikdesktop' \
    --exclude='./var/lib/aikdesktop' \
    --exclude='./etc/systemd/system/aik-desktop.service' \
    --exclude='./etc/systemd/system/multi-user.target.wants/aik-desktop.service' \
    --exclude='./root/.ssh/authorized_keys' \
    --exclude='./var/lib/ollama/.ollama/id_ed25519*' \
    -cf - . | tar -C "$root" -xpf -

export AIK_REPO="$repo" AIK_BUILD_HOME="$build_home" AIK_FACTORY_ROOT="$root"
export AIK_KERNEL_BUILD="$kernel_build"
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

# Keep the existing loopback-only Web desktop and let systemd make fresh state.
# B5：web 桌面改为「席位进程」——由 aik-console 在登录后以席位用户身份拉起
# （AI 走同一用户的 occ）。系统 unit 不再 enable（不建 wants 软链）：无席位
# 登录就没有桌面 AI，这是身份模型的结果；unit 文件保留供管理员显式启动静态壳。
for relative in opt/aikdesktop etc/systemd/system/aik-desktop.service; do
    cp -a -- "$seed/$relative" "$root/$relative"
done
install -m 0755 "$repo/user/desktop/web-demo/desktopd" "$root/opt/aikdesktop/desktopd"
cmp -- "$repo/user/desktop/web-demo/desktopd" "$root/opt/aikdesktop/desktopd"

check_component_occ() {
    local component=$1 archive=$2 pkg_occ root_occ
    pkg_occ=$(tar -xOf "$archive" component.json 2>/dev/null |
        python3 -c 'import json,sys; print(json.load(sys.stdin).get("occ_sha256",""))' 2>/dev/null || true)
    if [[ -z "$pkg_occ" ]]; then
        pkg_occ=$(tar -xOf "$archive" ./component.json 2>/dev/null |
            python3 -c 'import json,sys; print(json.load(sys.stdin).get("occ_sha256",""))' 2>/dev/null || true)
    fi
    root_occ=$(sha256sum "$root/usr/local/bin/occ" | cut -d ' ' -f 1)
    if [[ -z "$pkg_occ" || "$pkg_occ" != "$root_occ" ]]; then
        echo "$component occ_sha256 mismatch: package=${pkg_occ:-missing} root=$root_occ" >&2
        echo "repack desktop components against the current occ (build/desktop_component_pkg.py --occ ...)" >&2
        return 1
    fi
}

install_component() {
    local component=$1 archive=$2 digest
    digest=$(sha256sum "$archive" | cut -d ' ' -f 1)
    AIK_UPGRADE_ROOT="$root" "$root/usr/local/sbin/aik-upgrade" \
        install userland --component "$component" "$archive" "$digest"
}
check_component_occ aik-desktop "$package"
check_component_occ aik-desktop-x11 "$x11_package"
install_component aik-desktop "$package"
install_component aik-desktop-x11 "$x11_package"
python3 "$repo/packaging/desktop/stage_x11_runtime.py" "$root" "$xvfb_deb"
pack desktop "$desktop"

(cd "$work" && sha256sum "$console" "$desktop" > SHA256SUMS)
for name in "$console" "$desktop" SHA256SUMS; do
    ln -- "$work/$name" "$out/$name"
done
(cd "$out" && sha256sum -c SHA256SUMS)
