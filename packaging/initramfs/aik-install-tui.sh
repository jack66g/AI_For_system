#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# Installer wizard. The only output file is the confirmed plan.

[ "$#" -eq 1 ] || { printf 'Usage: aik-install-tui.sh PLAN_FILE\n' >&2; exit 2; }

plan_file=$1
lib=${AIK_INSTALL_LIB_DIR:-/bin}
media=${AIK_INSTALL_MEDIA_DIR:-/media}
. "$lib/aik-install-plan.sh"
. "$lib/aik-install-probe.sh"
aik_install_plan_defaults interactive

cancel() {
  printf 'Installation cancelled. No disk changes were made.\n'
  exit 7
}

fail_media() {
  printf 'Installation media is incomplete or invalid.\n' >&2
  exit 3
}

cr=$(printf '\r')
saved_tty=
restore_tty() {
  if [ -n "$saved_tty" ]; then
    stty "$saved_tty" 2>/dev/null
    saved_tty=
  fi
}

trap 'restore_tty' EXIT
trap 'exit 7' HUP INT TERM

read_answer() {
  local status=0
  printf '%s' "$1"
  IFS= read -r answer || status=$?
  if [ -n "$saved_tty" ]; then
    restore_tty
    printf '\n'
  fi
  [ "$status" -eq 0 ] || cancel
  answer=${answer%"$cr"}
  [ "$answer" != q ] || cancel
}

[ -r "$media/aik-version" ] && [ -r "$media/aik-edition" ] || fail_media
release=$(cat "$media/aik-version") || fail_media
edition=$(cat "$media/aik-edition") || fail_media
case "$release" in ''|*[!A-Za-z0-9.-]*) fail_media ;; esac
case "$edition" in console|desktop|legacy) ;; *) fail_media ;; esac

# Probe first, then disable glob expansion only while splitting these paths.
disks=$(aik_install_disk_candidates) || disks=
set -f
set -- $disks
set +f
disk_count=$#
[ "$disk_count" -gt 0 ] || {
  printf 'No eligible installation disk found (minimum 6 GiB).\n' >&2
  exit 3
}
memory=$(awk '/^MemTotal:/ {print int($2 / 1024) " MiB"}' /proc/meminfo)

show_disk() {
  local disk=$1 slot=$2 sys model sectors size=unknown
  sys=/sys/class/block/${disk#/dev/}
  model=disk
  if [ -r "$sys/device/model" ]; then
    model=$(LC_ALL=C tr -cd '[:print:]' < "$sys/device/model")
  fi
  if [ -r "$sys/size" ]; then
    IFS= read -r sectors < "$sys/size"
    case "$sectors" in ''|*[!0-9]*) ;; *) size="$((sectors / 2097152)) GiB" ;; esac
  fi
  printf '  %s) %s (%s, %s)\n' "$slot" "$disk" "$model" "$size"
}

choose_disk() {
  local disk index=1 selected= default=
  printf '\nInstallation disks\n'
  for disk do
    show_disk "$disk" "$index"
    if [ "$disk" = "$target_disk" ] || [ "$#" -eq 1 ]; then
      default=$index
    fi
    index=$((index + 1))
  done
  read_answer "Select disk [${default:--}] (b/q): "
  if [ "$answer" = b ]; then
    screen=welcome
    return
  fi
  answer=${answer:-$default}
  index=1
  for disk do
    [ "$answer" != "$index" ] || selected=$disk
    index=$((index + 1))
  done
  if [ -n "$selected" ]; then
    target_disk=$selected
    screen=erase
  else
    printf 'Select a listed disk number.\n'
  fi
}

region_settings() {
  while :; do
    read_answer 'Timezone [UTC] (b/q): '
    case "$answer" in
      b) screen=hostname; return ;;
      ''|UTC) break ;;
      *) printf 'Available timezone: UTC.\n' ;;
    esac
  done
  while :; do
    read_answer 'Keyboard [us] (b/q): '
    case "$answer" in
      b) screen=hostname; return ;;
      ''|us) break ;;
      *) printf 'Available keyboard: us.\n' ;;
    esac
  done
  while :; do
    read_answer 'Locale [C.UTF-8] (b/q): '
    case "$answer" in
      b) screen=hostname; return ;;
      ''|C.UTF-8) break ;;
      *) printf 'Available locale: C.UTF-8.\n' ;;
    esac
  done
  screen=network
}

network_settings() {
  local interfaces iface default_iface= candidate found
  read_answer "Network mode [$network_mode] (dhcp/static, b/q): "
  case "${answer:-$network_mode}" in
    b) screen=region; return ;;
    dhcp)
      network_mode=dhcp
      network_iface=
      network_address=
      network_gateway=
      network_dns=1.1.1.1,8.8.8.8
      screen=ssh
      return ;;
    static) ;;
    *) printf 'Choose dhcp or static.\n'; return ;;
  esac

  interfaces=$(aik_install_network_ifaces) || interfaces=
  for iface in $interfaces; do
    [ -n "$default_iface" ] || default_iface=$iface
    [ "$iface" != "$network_iface" ] || default_iface=$iface
  done
  if [ -z "$default_iface" ]; then
    printf 'No wired interface is available for static networking.\n'
    return
  fi
  network_mode=static
  printf 'Wired interfaces:'
  for iface in $interfaces; do printf ' %s' "$iface"; done
  printf '\n'
  while :; do
    read_answer "Network interface [$default_iface] (b/q): "
    if [ "$answer" = b ]; then
      screen=region
      return
    fi
    candidate=${answer:-$default_iface}
    found=0
    for iface in $interfaces; do
      [ "$candidate" != "$iface" ] || found=1
    done
    if [ "$found" -eq 1 ] && aik_install_plan_iface "$candidate"; then
      network_iface=$candidate
      break
    fi
    printf 'Select a listed wired interface.\n'
  done

  while :; do
    read_answer "IPv4 address (CIDR) [${network_address:--}] (b/q): "
    if [ "$answer" = b ]; then
      screen=region
      return
    fi
    candidate=${answer:-$network_address}
    if aik_install_plan_cidr "$candidate"; then
      network_address=$candidate
      break
    fi
    printf 'Enter a valid IPv4 address and prefix.\n'
  done
  while :; do
    read_answer "IPv4 gateway [${network_gateway:--}] (b/q): "
    if [ "$answer" = b ]; then
      screen=region
      return
    fi
    candidate=${answer:-$network_gateway}
    if aik_install_plan_ipv4 "$candidate"; then
      network_gateway=$candidate
      break
    fi
    printf 'Enter a valid IPv4 gateway.\n'
  done
  while :; do
    read_answer "DNS servers [$network_dns] (comma-separated, b/q): "
    if [ "$answer" = b ]; then
      screen=region
      return
    fi
    candidate=${answer:-$network_dns}
    if aik_install_plan_dns "$candidate"; then
      network_dns=$candidate
      break
    fi
    printf 'Enter a comma-separated list of IPv4 addresses.\n'
  done
  screen=ssh
}

screen=welcome
while :; do
  case "$screen" in
    welcome)
      printf '\nAIKernel Installer\nVersion: %s\nEdition: %s\nMemory: %s\nEligible disks: %s\n' \
        "$release" "$edition" "${memory:-unknown}" "$disk_count"
      read_answer 'Press ENTER to continue (q to cancel): '
      [ -n "$answer" ] || screen=disk ;;
    disk) choose_disk "$@" ;;
    erase)
      printf '\n%s: 512 MiB FAT32 ESP and ext4 root\nALL DATA WILL BE ERASED\n' "$target_disk"
      read_answer 'Type yes to continue (b to go back, ENTER to cancel): '
      case "$answer" in
        yes) screen=hostname ;;
        b) screen=disk ;;
        ''|n) cancel ;;
        *) printf 'Type the full word yes, or cancel.\n' ;;
      esac ;;
    hostname)
      read_answer "Hostname [$hostname] (b/q): "
      if [ "$answer" = b ]; then
        screen=erase
      elif aik_install_plan_hostname "${answer:-$hostname}"; then
        hostname=${answer:-$hostname}
        screen=region
      else
        printf 'Enter a hostname with 1-63 letters, digits or interior hyphens.\n'
      fi ;;
    region) region_settings ;;
    network) network_settings ;;
    ssh)
      if [ -t 0 ]; then
        saved_tty=$(stty -g) || exit 2
        stty -echo || exit 2
      fi
      if [ -n "$ssh_authorized_key" ]; then
        read_answer 'SSH public key (optional) [ENTER to keep, - to clear] (b/q): '
      else
        read_answer 'SSH public key (optional) [ENTER to skip] (b/q): '
      fi
      case "$answer" in
        b) screen=network ;;
        '') screen=summary ;;
        -) ssh_authorized_key=; screen=summary ;;
        *)
          if aik_install_plan_ssh_key "$answer"; then
            ssh_authorized_key=$answer
            screen=summary
          else
            printf 'Enter one OpenSSH public key or press ENTER to skip.\n'
          fi ;;
      esac ;;
    summary)
      aik_install_plan_validate || exit 2
      printf '\nInstallation summary\n'
      aik_install_plan_summary
      read_answer 'Proceed? [y/N] (b to go back): '
      case "$answer" in
        y) aik_install_plan_write "$plan_file"; exit $? ;;
        b) screen=ssh ;;
        ''|n|N) cancel ;;
        *) printf 'Enter y to proceed or n to cancel.\n' ;;
      esac ;;
  esac
done
