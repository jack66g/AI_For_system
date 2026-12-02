#!/bin/sh
# SPDX-License-Identifier: GPL-2.0

aik_install_media_valid() {
  [ -s /media/rootfs-factory.tar ] && [ -s /media/boot/bzImage ] &&
    [ -s /media/aik-version ] && [ -s /media/aik-edition ]
}

aik_install_mount_media() {
  local mounted dev round
  AIK_INSTALL_MEDIA_DEVICE=
  mounted=$(awk '$2 == "/media" { print $1, $3; exit }' /proc/mounts) || return 3
  case "$mounted" in
    '/dev/sr0 iso9660'|'/dev/sr1 iso9660'|'/dev/sr2 iso9660')
      aik_install_media_valid || return 3
      AIK_INSTALL_MEDIA_DEVICE=${mounted%% *}
      return 0
      ;;
    '') ;;
    *) return 3 ;;
  esac

  for round in 1 2 3; do
    for dev in /dev/sr0 /dev/sr1 /dev/sr2; do
      [ -b "$dev" ] || continue
      if mount -t iso9660 -o ro "$dev" /media 2>/dev/null; then
        if aik_install_media_valid; then
          AIK_INSTALL_MEDIA_DEVICE=$dev
          return 0
        fi
        umount /media || return 3
      fi
    done
    [ "$round" -eq 3 ] || sleep 2
  done
  return 3
}

aik_install_whole_disk_name() {
  case "$1" in
    sd*|vd*)
      case "${1#??}" in ''|*[!a-z]*) return 1 ;; esac
      ;;
    nvme*)
      # Whole NVMe namespaces do not include a partition suffix (pN).
      printf '%s\n' "$1" | grep -Eq '^nvme[0-9]+n[0-9]+$' || return 1
      ;;
    *) return 1 ;;
  esac
  return 0
}

aik_install_node_busy() {
  local node=$1 holder devno swap swapno nodehex
  devno=$(cat "$node/dev" 2>/dev/null) || return 0
  [ -n "$devno" ] || return 0

  # mountinfo identifies partitions by major:minor even when mounted via an alias.
  if ! awk -v devno="$devno" '$3 == devno { busy=1 } END { exit busy }' /proc/self/mountinfo; then
    return 0
  fi

  for holder in "$node"/holders/*; do
    if [ -e "$holder" ] || [ -L "$holder" ]; then return 0; fi
  done

  # Active swap is absent from mountinfo. Compare block numbers for aliases here too.
  nodehex=$(stat -c '%t:%T' "/dev/${node##*/}" 2>/dev/null) || return 0
  [ -r /proc/swaps ] || return 0
  while read -r swap _; do
    [ -b "$swap" ] || continue
    swapno=$(stat -L -c '%t:%T' "$swap" 2>/dev/null) || return 0
    [ "$swapno" != "$nodehex" ] || return 0
  done < /proc/swaps
  return 1
}

aik_install_disk_candidates() {
  local path name size part busy
  for path in /sys/block/*; do
    name=${path##*/}
    aik_install_whole_disk_name "$name" || continue
    [ "/dev/$name" != "${AIK_INSTALL_MEDIA_DEVICE:-}" ] || continue
    [ -b "/dev/$name" ] && [ ! -L "/dev/$name" ] && [ -e "$path/device" ] || continue
    [ "$(cat "$path/ro" 2>/dev/null)" = 0 ] || continue
    size=$(cat "$path/size" 2>/dev/null) || continue
    case "$size" in ''|*[!0-9]*) continue ;; esac
    [ "$size" -ge 12582912 ] || continue
    aik_install_node_busy "$path" && continue
    busy=0
    for part in "$path"/*; do
      [ -f "$part/partition" ] || continue
      if aik_install_node_busy "$part"; then
        busy=1
        break
      fi
    done
    [ "$busy" -eq 0 ] && printf '/dev/%s\n' "$name"
  done
  return 0
}

aik_install_iface_mac() {
  local name=$1 mac
  case "$name" in ''|*[!A-Za-z0-9_.-]*) return 1 ;; esac
  case "$name" in en*|eth*) ;; *) return 1 ;; esac
  [ -e "/sys/class/net/$name/device" ] || return 1
  [ "$(cat "/sys/class/net/$name/type" 2>/dev/null)" = 1 ] || return 1
  [ ! -d "/sys/class/net/$name/wireless" ] || return 1
  mac=$(cat "/sys/class/net/$name/address" 2>/dev/null) || return 1
  printf '%s\n' "$mac" | grep -Eq '^[0-9a-f]{2}(:[0-9a-f]{2}){5}$' || return 1
  [ "$mac" != 00:00:00:00:00:00 ] || return 1
  printf '%s\n' "$mac"
}

aik_install_network_ifaces() {
  local path name
  for path in /sys/class/net/*; do
    name=${path##*/}
    aik_install_iface_mac "$name" >/dev/null && printf '%s\n' "$name"
  done
  return 0
}
