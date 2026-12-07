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
bash "$repo/packaging/iso/verify_kernel_inputs.sh" "$kernel_build" "${AIK_KERNEL_SHA256SUMS:-}"
seed=$(realpath -- "${AIK_FACTORY_SEED:-$build_home/w7i-rootfs}")
out=$(realpath -- "$1")
package=$(realpath -- "$2")
x11_package=$(realpath -- "$3")
xvfb_deb=$(realpath -- "$4")
voice_package=
if [[ -n "${AIK_DESKTOP_VOICE_PACKAGE:-}" ]]; then
    voice_package=$(realpath -e -- "$AIK_DESKTOP_VOICE_PACKAGE")
    [[ -f "$voice_package" ]]
fi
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
python3 "$repo/packaging/iso/check_model_free.py" --root "$seed"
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
    --exclude='./etc/machine-id' \
    --exclude='./var/lib/dbus/machine-id' \
    --exclude='./etc/ssh/ssh_host_*' \
    --exclude='./root/.ssh/authorized_keys' \
    --exclude='./var/lib/systemd/random-seed' \
    --exclude='./var/lib/aikernel-streams' \
    --exclude='./var/lib/ollama/.ollama/id_ed25519*' \
    --exclude='./etc/profile.d/auto-fbterm.sh.superseded17' \
    --exclude='./home/aiuser/.aikernel/history' \
    --exclude='./var/lib/apt/lists/*' \
    --exclude='./var/cache/apt/archives/*' \
    --exclude='./var/cache/apt/pkgcache.bin' \
    --exclude='./var/cache/apt/srcpkgcache.bin' \
    -cf - . | tar -C "$root" -xpf -

# Each installed system gets its machine identity and SSH host keys at boot.
install -m 0644 /dev/null "$root/etc/machine-id"
mkdir -p "$root/var/lib/dbus"
ln -s -- /etc/machine-id "$root/var/lib/dbus/machine-id"

# Let the target's package account write this directory while APT is sandboxed.
apt_uid=$(chroot "$root" id -u _apt)
install -d -m 0700 -o "$apt_uid" -g 0 \
    "$root/var/lib/apt/lists/partial" "$root/var/cache/apt/archives/partial"

# systemd-networkd passes the installed machine's per-link DNS to resolved.
# Use the same stub as the installer's static network configuration.
ln -sfnT -- /run/systemd/resolve/stub-resolv.conf "$root/etc/resolv.conf"

python3 "$repo/packaging/iso/lock_root_password.py" --stage-root "$root"

export AIK_REPO="$repo" AIK_BUILD_HOME="$build_home" AIK_FACTORY_ROOT="$root"
export AIK_KERNEL_BUILD="$kernel_build"
export AIK_VERSION_FILE="$version_file"
grub_source=${AIK_GRUB_CONFIG:-$repo/packaging/iso/grub.cfg}
export AIK_GRUB_CONFIG="$work/grub.cfg"
export AIK_INITRD="$work/initrd.img"
unset AIK_PROVISION_PUBKEY
cp -- "$grub_source" "$AIK_GRUB_CONFIG"
python3 "$repo/packaging/factory/refresh.py"
python3 "$repo/packaging/factory/factory_manifest.py" --check-installed --root "$root" --repo "$repo"
bash "$repo/packaging/initramfs/build.sh"

pack() {
    local edition=$1 name=$2
    AIK_ISO_EDITION="$edition" AIK_ISO_OUTPUT="$work/$name" \
        bash "$repo/packaging/iso/build.sh"
}
# B7-1：双 ISO 的 edition 标记。console 版不带 Web 桌面运行件、组件注册
# 目录和 default-mode.conf（build.sh 的 TAR_DENY 会逐条复核）。
mkdir -p "$root/etc/aikernel"
printf 'console\n' > "$root/etc/aikernel/edition"
rm -f "$root/etc/aikernel/console.d/default-mode.conf"
pack console "$console"

# B5：web 桌面改为「席位进程」——由 aik-console 在登录后以席位用户身份拉起
# （AI 走同一用户的 occ）。系统 unit 不再 enable（不建 wants 软链）：无席位
# 登录就没有桌面 AI，这是身份模型的结果；unit 文件保留供管理员显式启动静态壳。
# B7-1：Web 运行件不再从 seed 复制，改由 aik-desktop-web 组件包安装；
# 种子里的旧 /opt/aikdesktop 与 unit 在开头的 tar 排除里已剔除。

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
web_package="$work/aik-desktop-web.tar.gz"
python3 "$repo/build/desktop_component_pkg.py" "$web_package" --web \
    --source-dir "$repo/user/desktop/web-demo" \
    --unit "$repo/factory/etc/systemd/system/aik-desktop.service" \
    --occ "$root/usr/local/bin/occ"
check_component_occ aik-desktop "$package"
check_component_occ aik-desktop-x11 "$x11_package"
check_component_occ aik-desktop-web "$web_package"
install_component aik-desktop "$package"
install_component aik-desktop-x11 "$x11_package"
python3 "$repo/packaging/desktop/stage_x11_runtime.py" "$root" "$xvfb_deb"
install_component aik-desktop-web "$web_package"
if [[ -n "$voice_package" ]]; then
    check_component_occ aik-desktop-voice "$voice_package"
    install_component aik-desktop-voice "$voice_package"
fi

# 桌面版出厂默认模式=desktop（console 版无此文件；desktopd 对 ENOENT
# 保持存量兼容）。build.sh 会断言 edition 与 default-mode 两处内容。
mkdir -p "$root/etc/aikernel/console.d"
printf 'desktop\n' > "$root/etc/aikernel/edition"
printf 'desktop\n' > "$root/etc/aikernel/console.d/default-mode.conf"
pack desktop "$desktop"

(cd "$work" && sha256sum "$console" "$desktop" > SHA256SUMS)
for name in "$console" "$desktop" SHA256SUMS; do
    ln -- "$work/$name" "$out/$name"
done
(cd "$out" && sha256sum -c SHA256SUMS)
