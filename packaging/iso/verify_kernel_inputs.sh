#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail

[[ $# -ge 1 && $# -le 2 ]] || {
    echo "usage: $0 KERNEL_BUILD [KERNEL_SHA256SUMS]" >&2
    exit 2
}
build=$1
manifest=${2:-}
image=arch/x86/boot/bzImage
watchdog=drivers/watchdog/softdog.ko

verify_legacy() {
    local relative=$1 expected=$2 actual
    actual=$(md5sum -- "$build/$relative")
    [[ ${actual%% *} == "$expected" ]] || {
        echo "Kernel input differs from the B6/B1 baseline: $relative" >&2
        return 1
    }
}

if [[ -z "$manifest" ]]; then
    verify_legacy "$image" 939943c47c68bbc412e576ce550d3a54
    verify_legacy "$watchdog" 0bb563a6a620dac265ebed7af575c1e6
    exit
fi

paths=(.config "$image" "$watchdog")
mapfile -t rows < "$manifest"
[[ ${#rows[@]} -eq ${#paths[@]} ]] || {
    echo "Kernel SHA-256 manifest must contain the config, image and watchdog rows" >&2
    exit 1
}
for i in "${!paths[@]}"; do
    read -r hash relative extra <<< "${rows[i]}"
    [[ $hash =~ ^[0-9a-f]{64}$ && $relative == "${paths[i]}" && -z $extra ]] || {
        echo "Malformed or unexpected kernel manifest entry: ${paths[i]}" >&2
        exit 1
    }
    actual=$(sha256sum -- "$build/$relative")
    [[ ${actual%% *} == "$hash" ]] || {
        echo "Kernel SHA-256 mismatch: $relative" >&2
        exit 1
    }
    printf '%s  %s\n' "$hash" "$relative"
done

description=$(file -b -- "$build/$image")
vermagic=$(modinfo -F vermagic "$build/$watchdog")
[[ $description == *"Linux kernel x86 boot executable"* &&
   $description == *"version 6.18.66 ("* && ${vermagic%% *} == 6.18.66 ]] || {
    echo "Kernel image and watchdog module must both have release 6.18.66" >&2
    exit 1
}
