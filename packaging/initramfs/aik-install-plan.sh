#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# Plain-text install plan shared by the launcher, wizard and executor.

aik_install_plan_defaults() {
  plan_version=1
  mode=${1:-interactive}
  target_disk=
  hostname=aikernel
  timezone=UTC
  locale=C.UTF-8
  keymap=us
  network_mode=dhcp
  network_iface=
  network_address=
  network_gateway=
  network_dns=1.1.1.1,8.8.8.8
  ssh_authorized_key=
  security_profile=standard
  autoreboot=0
  on_error=shell
  [ "$mode" != auto ] || on_error=poweroff
}

aik_install_plan_error() {
  printf 'Invalid install plan: %s.\n' "$1" >&2
  return 2
}

aik_install_plan_load() {
  if [ "$#" -lt 1 ] || [ "$#" -gt 3 ] || [ ! -f "$1" ] || [ ! -r "$1" ]; then
    aik_install_plan_error 'an accessible plan file is required'
    return 2
  fi
  local line key value seen=' ' invalid
  invalid=$(LC_ALL=C tr -d '\012\040-\176' < "$1" | wc -c)
  if [ "$invalid" -ne 0 ]; then
    aik_install_plan_error 'only printable ASCII and LF are allowed'
    return 2
  fi

  aik_install_plan_defaults
  while IFS= read -r line || [ -n "$line" ]; do
    case "$line" in
      '') continue ;;
      *=*) key=${line%%=*}; value=${line#*=} ;;
      *) aik_install_plan_error 'expected KEY=value'; return 2 ;;
    esac
    case "$key" in
      plan_version|mode|target_disk|hostname|timezone|locale|keymap|network_mode|\
      network_iface|network_address|network_gateway|network_dns|ssh_authorized_key|\
      security_profile|autoreboot|on_error) ;;
      *) aik_install_plan_error 'unknown key'; return 2 ;;
    esac
    case "$seen" in
      *" $key "*) aik_install_plan_error "duplicate $key"; return 2 ;;
    esac
    seen="$seen$key "
    IFS= read -r "$key" <<EOF
$value
EOF
  done < "$1" || return 2

  mode=${2:-$mode}
  autoreboot=${3:-$autoreboot}
  case "$seen" in
    *' on_error '*) ;;
    *) [ "$mode" != auto ] || on_error=poweroff ;;
  esac
  aik_install_plan_validate
}

aik_install_plan_disk() {
  local suffix
  case "$1" in
    /dev/sd*|/dev/vd*)
      suffix=${1#/dev/??}
      case "$suffix" in ''|*[!a-z]*) return 1 ;; esac ;;
    /dev/nvme*n*)
      suffix=${1#/dev/nvme}
      case "${suffix%%n*}" in ''|*[!0-9]*) return 1 ;; esac
      case "${suffix#*n}" in ''|*[!0-9]*) return 1 ;; esac ;;
    *) return 1 ;;
  esac
}

aik_install_plan_hostname() {
  case "$1" in ''|-*|*-|*[!A-Za-z0-9-]*) return 1 ;; esac
  [ "${#1}" -le 63 ]
}

aik_install_plan_iface() {
  case "$1" in ''|lo|[!A-Za-z0-9]*|*[!A-Za-z0-9_.-]*) return 1 ;; esac
  [ "${#1}" -le 15 ]
}

aik_install_plan_ipv4() {
  case "$1" in ''|.*|*.|*..*|*[!0-9.]*) return 1 ;; esac
  local IFS=. octet
  set -- $1
  [ "$#" -eq 4 ] || return 1
  for octet do
    case "$octet" in
      0|[1-9]|[1-9][0-9]|[1-9][0-9][0-9]) [ "$octet" -le 255 ] || return 1 ;;
      *) return 1 ;;
    esac
  done
}

aik_install_plan_cidr() {
  case "${1#*/}" in [0-9]|[12][0-9]|3[0-2]) ;; *) return 1 ;; esac
  aik_install_plan_ipv4 "${1%/*}"
}

aik_install_plan_dns() {
  case "$1" in ''|,*|*,|*,,*|*[!0-9.,]*) return 1 ;; esac
  local IFS=, server
  for server in $1; do
    aik_install_plan_ipv4 "$server" || return 1
  done
}

aik_install_plan_ssh_key() {
  [ -n "$1" ] || return 0
  local LC_ALL=C key_type key_blob key_comment key_chars
  case "$1" in *[![:print:]]*) return 1 ;; esac
  [ "${#1}" -le 4096 ] || return 1
  IFS=' ' read -r key_type key_blob key_comment <<EOF
$1
EOF
  case "$key_type" in
    ssh-ed25519|ssh-rsa|ecdsa-sha2-nistp256|ecdsa-sha2-nistp384|ecdsa-sha2-nistp521) ;;
    *) return 1 ;;
  esac
  [ "$((${#key_blob} % 4))" -eq 0 ] || return 1
  key_chars=${key_blob%=}
  key_chars=${key_chars%=}
  case "$key_chars" in ''|*[!A-Za-z0-9+/]*) return 1 ;; esac

  # OpenSSH stores length-prefixed strings in the base64 payload.
  printf '%s' "$key_blob" | base64 -d 2>/dev/null | od -An -v -tu1 | awk -v type="$key_type" '
    { for (i = 1; i <= NF; i++) bytes[++count] = $i }
    function field_size(    n) {
      if (pos + 3 > count) exit 1
      n = ((bytes[pos] * 256 + bytes[pos+1]) * 256 + bytes[pos+2]) * 256 + bytes[pos+3]
      pos += 4
      if (!n || pos + n - 1 > count) exit 1
      return n
    }
    function text_field(expected,    n, j) {
      n = field_size()
      if (n != length(expected)) exit 1
      for (j = 1; j <= n; j++)
        if (sprintf("%c", bytes[pos++]) != substr(expected, j, 1)) exit 1
    }
    END {
      pos = 1
      text_field(type)
      if (type == "ssh-rsa") {
        exponent = field_size()
        pos += exponent
      } else if (type ~ /^ecdsa-sha2-/) {
        text_field(substr(type, length("ecdsa-sha2-") + 1))
      }
      size = field_size()
      if (type == "ssh-ed25519" && size != 32) exit 1
      exit !(pos + size - 1 == count)
    }'
}

aik_install_plan_validate() {
  [ "$plan_version" = 1 ] || { aik_install_plan_error plan_version; return 2; }
  case "$mode" in
    auto) [ -n "$target_disk" ] || { aik_install_plan_error 'auto requires target_disk'; return 2; } ;;
    interactive|rescue) ;;
    *) aik_install_plan_error mode; return 2 ;;
  esac
  if [ -n "$target_disk" ] && ! aik_install_plan_disk "$target_disk"; then
    aik_install_plan_error target_disk
    return 2
  fi
  aik_install_plan_hostname "$hostname" || { aik_install_plan_error hostname; return 2; }
  [ "$timezone" = UTC ] || { aik_install_plan_error timezone; return 2; }
  [ "$locale" = C.UTF-8 ] || { aik_install_plan_error locale; return 2; }
  [ "$keymap" = us ] || { aik_install_plan_error keymap; return 2; }
  case "$network_mode" in
    static)
      [ -n "$network_iface" ] && [ -n "$network_address" ] && [ -n "$network_gateway" ] ||
        { aik_install_plan_error 'static networking requires interface, CIDR address and gateway'; return 2; } ;;
    dhcp) ;;
    *) aik_install_plan_error network_mode; return 2 ;;
  esac
  if [ -n "$network_iface" ] && ! aik_install_plan_iface "$network_iface"; then
    aik_install_plan_error network_iface
    return 2
  fi
  if [ -n "$network_address" ] && ! aik_install_plan_cidr "$network_address"; then
    aik_install_plan_error network_address
    return 2
  fi
  if [ -n "$network_gateway" ] && ! aik_install_plan_ipv4 "$network_gateway"; then
    aik_install_plan_error network_gateway
    return 2
  fi
  aik_install_plan_dns "$network_dns" || { aik_install_plan_error network_dns; return 2; }
  aik_install_plan_ssh_key "$ssh_authorized_key" || { aik_install_plan_error ssh_authorized_key; return 2; }
  [ "$security_profile" = standard ] || { aik_install_plan_error security_profile; return 2; }
  case "$autoreboot" in 0|1) ;; *) aik_install_plan_error autoreboot; return 2 ;; esac
  case "$on_error" in poweroff|shell) ;; *) aik_install_plan_error on_error; return 2 ;; esac
}

aik_install_plan_write() (
  [ "$#" -eq 1 ] || exit 2
  aik_install_plan_validate || exit 2
  case "$1" in
    /*) destination=$1 ;;
    *) destination=./$1 ;;
  esac
  if [ -z "$1" ] || [ -L "$destination" ] || { [ -e "$destination" ] && [ ! -f "$destination" ]; }; then
    aik_install_plan_error 'invalid output path'
    exit 2
  fi
  umask 077
  tmp=$(mktemp "$destination.XXXXXXXX") || exit 2
  trap 'rm -f "$tmp"' EXIT
  printf '%s\n' \
    "plan_version=$plan_version" "mode=$mode" "target_disk=$target_disk" \
    "hostname=$hostname" "timezone=$timezone" "locale=$locale" "keymap=$keymap" \
    "network_mode=$network_mode" "network_iface=$network_iface" \
    "network_address=$network_address" "network_gateway=$network_gateway" \
    "network_dns=$network_dns" "ssh_authorized_key=$ssh_authorized_key" \
    "security_profile=$security_profile" "autoreboot=$autoreboot" "on_error=$on_error" \
    > "$tmp" || exit 2
  mv -f "$tmp" "$destination" || exit 2
)

aik_install_plan_summary() {
  local key_status='not set'
  [ -z "$ssh_authorized_key" ] || key_status='provided'
  printf 'Mode: %s\nDisk: %s\nHostname: %s\nTimezone: %s\nKeyboard: %s\nLocale: %s\n' \
    "$mode" "${target_disk:-automatic}" "$hostname" "$timezone" "$keymap" "$locale"
  printf 'Network: %s\nInterface: %s\n' "$network_mode" "${network_iface:-automatic}"
  if [ "$network_mode" = static ]; then
    printf 'Address: %s\nGateway: %s\nDNS: %s\n' "$network_address" "$network_gateway" "$network_dns"
  fi
  printf 'SSH public key: %s\nSecurity profile: %s\nAuto shutdown: %s\nOn error: %s\n' \
    "$key_status" "$security_profile" "$autoreboot" "$on_error"
}
