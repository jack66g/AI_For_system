#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# P0 plan library. The installer still runs the existing interactive flow.

aik_install_plan_defaults() {
  printf '%s\n' \
    plan_version=1 \
    mode=interactive \
    target_disk= \
    hostname=aikernel \
    timezone=UTC \
    locale=C.UTF-8 \
    keymap=us \
    network_mode=dhcp \
    network_iface= \
    network_address= \
    network_gateway= \
    network_dns=1.1.1.1,8.8.8.8 \
    ssh_authorized_key= \
    security_profile=standard \
    autoreboot=0 \
    on_error=shell
}

# Print the complete plan after validating each explicit default as plain text.
# Empty target_disk and network_iface defer discovery until an executor uses them.
aik_install_plan_load() {
  if [ "$#" -ne 1 ] || [ ! -f "$1" ] || [ ! -r "$1" ]; then
    printf '%s\n' 'An accessible install plan file is required.' >&2
    return 2
  fi

  local defaults newline line
  defaults=$(aik_install_plan_defaults)
  newline='
'
  while IFS= read -r line || [ -n "$line" ]; do
    case "$line" in
      '') continue ;;
      *=*) ;;
      *) printf '%s\n' 'Expected KEY=value in install plan.' >&2; return 2 ;;
    esac
    case "$newline$defaults$newline" in
      *"$newline$line$newline"*) ;;
      *"$newline${line%%=*}="*)
        printf '%s\n' 'Unsupported value in install plan.' >&2
        return 2 ;;
      *)
        printf '%s\n' 'Unknown key in install plan.' >&2
        return 2 ;;
    esac
  done < "$1" || return 2
  printf '%s\n' "$defaults"
}
