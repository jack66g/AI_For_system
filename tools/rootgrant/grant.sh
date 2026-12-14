#!/bin/sh
# Give the account that ran this script password-less sudo: one line, one file.
# Run as root (through sudo). Undo any time with: sudo rm /etc/sudoers.d/aik-accept-nopasswd
# Prints no account name, no host name and no path outside /etc.
set -eu
[ "$(id -u)" = 0 ] || { echo "GRANT: not root; nothing done"; exit 9; }
[ -n "${SUDO_USER:-}" ] || { echo "GRANT: no invoking account recorded; nothing done"; exit 9; }
name=aik-accept-nopasswd
final=/etc/sudoers.d/$name
tmp=/etc/sudoers.d/.$name.tmp
if [ -e "$final" ]; then
  echo "GRANT: already present ($final); nothing changed"
  exit 0
fi
umask 077
printf '%s ALL=(ALL) NOPASSWD: ALL\n' "$SUDO_USER" > "$tmp"
chown root:root "$tmp"
chmod 0440 "$tmp"
if visudo -c -q -f "$tmp" >/dev/null 2>&1; then
  # a dotted name is ignored by sudo, so the file only takes effect at this rename
  mv "$tmp" "$final"
  echo "GRANT: installed $final"
else
  rm -f "$tmp"
  echo "GRANT: the new line did not pass visudo; nothing installed"
  exit 9
fi
visudo -c 2>&1 | sed -E 's#^/etc/[^ :]+#/etc/<sudoers-file>#' | tail -4
ls -la /etc/sudoers.d/ | awk 'NR>1 {print $1, $3, $4, $5, $9}'
