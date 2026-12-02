#!/bin/sh
# SPDX-License-Identifier: GPL-2.0

# Write a regular file without following an existing symlink at the destination.
aik_install_write_config() {
  local destination=$1 permissions=$2 temporary
  [ ! -d "$destination" ] || return 1
  temporary=$(mktemp "$destination.XXXXXX") || return 1
  if cat > "$temporary" && chmod "$permissions" "$temporary" &&
    mv -f "$temporary" "$destination"; then
    return 0
  fi
  rm -f "$temporary"
  return 1
}

aik_install_apply_infra() {
  local root=$1 net_mac=$2 network dns host_file ssh_dir
  printf '%s\n' "$hostname" | aik_install_write_config "$root/etc/hostname" 0644 || return 1

  host_file=$root/etc/hosts
  [ -f "$host_file" ] && [ ! -L "$host_file" ] || return 1
  # Build from the factory hosts file so IPv6 and additional mappings stay intact.
  local hosts
  hosts=$(awk '$1 != "127.0.1.1"' "$host_file") || return 1
  {
    printf '%s\n' "$hosts"
    printf '127.0.1.1 %s\n' "$hostname"
  } | aik_install_write_config "$host_file" 0644 || return 1

  # The P1 capability set is UTC/us/C.UTF-8. Retain the factory localtime link.
  printf '%s\n' "$timezone" | aik_install_write_config "$root/etc/timezone" 0644 || return 1
  printf 'LANG=%s\n' "$locale" | aik_install_write_config "$root/etc/default/locale" 0644 || return 1
  printf 'LANG=%s\n' "$locale" | aik_install_write_config "$root/etc/locale.conf" 0644 || return 1
  printf 'KEYMAP=%s\n' "$keymap" | aik_install_write_config "$root/etc/vconsole.conf" 0644 || return 1

  if [ -n "$net_mac" ]; then
    # Match the NIC after udev may rename it. Earlier priority than 80-wired.network.
    network=$root/etc/systemd/network/20-aik-install.network
    if [ "$network_mode" = static ]; then
      dns=$(printf '%s' "$network_dns" | tr ',' ' ') || return 1
      {
        printf '[Match]\nMACAddress=%s\n\n[Network]\n' "$net_mac"
        printf 'DHCP=no\nAddress=%s\nGateway=%s\nDNS=%s\n' "$network_address" "$network_gateway" "$dns"
      } | aik_install_write_config "$network" 0644 || return 1
      # Feed the per-link DNS configuration to clients through systemd-resolved.
      [ ! -d "$root/etc/resolv.conf" ] || return 1
      ln -sfn /run/systemd/resolve/stub-resolv.conf "$root/etc/resolv.conf" || return 1
    else
      {
        printf '[Match]\nMACAddress=%s\n\n[Network]\nDHCP=yes\n\n[DHCPv4]\nRouteMetric=100\n' "$net_mac"
      } | aik_install_write_config "$network" 0644 || return 1
    fi
  fi

  if [ -n "$ssh_authorized_key" ]; then
    ssh_dir=$root/root/.ssh
    [ ! -L "$ssh_dir" ] || return 1
    mkdir -p "$ssh_dir" && chmod 700 "$ssh_dir" || return 1
    printf '%s\n' "$ssh_authorized_key" |
      aik_install_write_config "$ssh_dir/authorized_keys" 0600 || return 1
  fi
  return 0
}
