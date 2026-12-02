#!/bin/sh
# SPDX-License-Identifier: GPL-2.0

aik_rescue_is_root() {
  local identity
  # Low-level probing does not use cached blkid results and rejects ambiguity.
  identity=$(blkid -p -s TYPE -s LABEL -o export "$1" 2>/dev/null) || return 1
  printf '%s\n' "$identity" | awk '
    $0 == "TYPE=ext4" { type=1 }
    $0 == "LABEL=aikernel-root" { label=1 }
    END { exit !(type && label) }
  '
}

aik_rescue_candidates() {
  local disk part dev
  for disk in /sys/block/*; do
    aik_install_whole_disk_name "${disk##*/}" || continue
    aik_install_node_busy "$disk" && continue
    for part in "$disk"/*; do
      [ -f "$part/partition" ] || continue
      dev=/dev/${part##*/}
      [ -b "$dev" ] && [ ! -L "$dev" ] || continue
      aik_install_node_busy "$part" && continue
      aik_rescue_is_root "$dev" && printf '%s\n' "$dev"
    done
  done
}

aik_rescue_select() {
  local index candidate answer
  if [ "$#" -eq 1 ]; then
    printf '%s\n' "$1"
    return 0
  fi
  printf 'AIKernel root partitions:\n' >&2
  index=1
  for candidate do
    printf '  %s) %s\n' "$index" "$candidate" >&2
    index=$((index + 1))
  done
  while :; do
    printf 'Select root partition [1-%s] or q to cancel: ' "$#" >&2
    IFS= read -r answer || return 7
    [ "$answer" != q ] || return 7
    index=1
    for candidate do
      if [ "$answer" = "$index" ]; then
        printf '%s\n' "$candidate"
        return 0
      fi
      index=$((index + 1))
    done
    printf 'Enter a listed number or q.\n' >&2
  done
}

aik_rescue_access() {
  local answer
  while :; do
    printf 'Mount access [ro/rw] (default ro, q to cancel): ' >&2
    IFS= read -r answer || return 7
    case "$answer" in
      ''|ro) printf 'ro\n'; return 0 ;;
      rw) printf 'rw\n'; return 0 ;;
      q) return 7 ;;
      *) printf 'Enter ro, rw, or q.\n' >&2 ;;
    esac
  done
}

aik_rescue_cleanup() {
  local result=$1 target
  trap - EXIT INT HUP TERM
  # Entries are added only after a successful mount in this private namespace.
  for target in $rescue_mounts; do
    if ! umount "$target"; then
      printf 'Rescue could not unmount %s.\n' "$target" >&2
      result=5
    fi
  done
  if rmdir "$rescue_root"; then
    printf 'Rescue mounts released.\n'
  else
    result=5
  fi
  exit "$result"
}

aik_rescue_mount() {
  local device=$1 access=$2 options access_name directory
  case "$access" in
    ro) options=ro,noload; access_name=read-only ;;
    rw) options=rw; access_name=read-write ;;
    *) return 2 ;;
  esac

  rescue_mounts=
  rescue_root=$(mktemp -d /run/aik-rescue.XXXXXX) || return 5
  trap 'aik_rescue_cleanup "$?"' EXIT
  trap 'exit 130' INT
  trap 'exit 129' HUP
  trap 'exit 143' TERM

  mount -t ext4 -o "$options" "$device" "$rescue_root" || return 5
  rescue_mounts=$rescue_root
  for directory in dev proc sys; do
    if [ ! -d "$rescue_root/$directory" ] || [ -L "$rescue_root/$directory" ]; then
      printf 'Rescue needs a real /%s directory inside the installed system.\n' "$directory" >&2
      return 5
    fi
    mount -o bind "/$directory" "$rescue_root/$directory" || return 5
    rescue_mounts="$rescue_root/$directory $rescue_mounts"
  done

  printf 'AIKernel Rescue: entering %s root shell on %s.\n' "$access_name" "$device"
  printf 'This shell has root privileges. Type exit to return.\n'
  if [ "$access" = rw ]; then printf 'Changes can write directly to the installed disk.\n'; fi
  env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/root TERM="${TERM:-linux}" \
    PS1='(aik-rescue) \w # ' chroot "$rescue_root" /bin/bash --noprofile --norc -i
}

aik_rescue_main() {
  local candidates device access attempt
  LC_ALL=C
  export LC_ALL
  . "${AIK_INSTALL_LIB_DIR:-/bin}/aik-install-probe.sh"
  for attempt in 1 2 3; do
    candidates=$(aik_rescue_candidates)
    [ -z "$candidates" ] || break
    if [ "$attempt" -lt 3 ]; then
      mdev -s 2>/dev/null
      sleep 1
    fi
  done
  if [ -z "$candidates" ]; then
    printf 'No unmounted AIKernel ext4 root partition found.\n'
    printf 'Opening an initramfs diagnostic shell. Type exit to return.\n'
    env -i PATH=/bin:/sbin:/usr/bin:/usr/sbin HOME=/ TERM="${TERM:-linux}" \
      PS1='(aik-rescue diagnostics) # ' /bin/sh -i
    return 3
  fi

  device=$(aik_rescue_select $candidates) || return 7
  printf 'Selected AIKernel root: %s\n' "$device"
  access=$(aik_rescue_access) || return 7
  # Ensure the same device is still eligible after user input.
  if ! aik_rescue_candidates | grep -Fxq -- "$device"; then
    printf 'Selected root partition is no longer available.\n' >&2
    return 3
  fi
  if [ "$access" = rw ] && [ "$(cat "/sys/class/block/${device##*/}/ro" 2>/dev/null)" != 0 ]; then
    printf 'Selected root partition is read-only.\n' >&2
    return 3
  fi
  aik_rescue_mount "$device" "$access"
}

if [ "${0##*/}" = aik-install-rescue.sh ]; then
  # Detach mount propagation before the rescue shell can change any mounts.
  exec unshare -m --propagation private /bin/sh -c '. "$1"; aik_rescue_main' aik-rescue "$0"
fi
