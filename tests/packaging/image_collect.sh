#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# ============================================================
# image_collect.sh - per-file manifest of an installed AIKernel machine.
#
# Usage (the file is piped over ssh and executed in place, so the machine's
# bytes never change; nothing is written on the target, everything goes to
# stdout):
#     ssh root@machine sh -s -- < image_collect.sh > image.tsv
# Self-test on a plain directory tree (no machine needed):
#     sh image_collect.sh --root /some/tree > tree.tsv
#
# Only busybox applets are used: sh, find, stat, sha256sum, awk, sort,
# sed, cat, printf.  The output columns are exactly the ones of
# tests/packaging/image_manifest.py (path type mode uid gid link size
# sha256), sorted by path; no clock value is printed, so two runs over the
# same unchanged machine are byte-identical.
#
# == Walk exclusions (evidence: /proc/mounts of the scanned machine)
# The walk keeps only the root filesystem.  Every mount point is pruned
# when its filesystem type is a pseudo filesystem (proc sysfs devtmpfs
# tmpfs devpts mqueue hugetlbfs cgroup cgroup2 bpf debugfs tracefs
# securityfs pstore efivarfs fusectl configfs autofs ramfs binfmt_misc
# selinuxfs) or when its source device differs from the device of "/".
# That leaves out /proc, /sys, /dev, /run (tmpfs), and the ESP mounted at
# /boot/efi (vfat, written by grub-install; its files live on the other
# partition, not on the root filesystem this manifest covers).
#
# == Paths the installer writes on the machine
# These paths exist (or differ) only after installation; the rules table
# tests/packaging/image_manifest_rules.tsv carries the same evidence:
#   swapfile                      2 GiB swap, 0600
#                                 (packaging/initramfs/aik-install-exec.sh:342-345)
#   boot/vmlinuz-aikernel         kernel copy (aik-install-exec.sh:350-351)
#   boot/grub/                    grub-install modules + menu
#                                 (aik-install-exec.sh:392-417,441-475)
#   boot/efi/                     ESP mount point + fallback loader
#                                 (aik-install-exec.sh:379-380,420-425)
#   etc/aikernel/api-token        random 32 hex token, 0600, secret
#                                 (aik-install-exec.sh:354-366)
#   etc/fstab                     rewritten with UUIDs + swap line
#                                 (aik-install-exec.sh:382-386)
#   etc/aikernel/recovery.bashrc  recovery shell instructions
#                                 (aik-install-exec.sh:429-438)
#   var/log/aik-install.log       installer log copy, 0600
#                                 (aik-install-exec.sh:66-71)
#   var/log/aik-install-events.jsonl   installer event copy, 0600
#                                 (aik-install-exec.sh:66-71)
#   etc/hostname                  hostname from the plan
#                                 (packaging/initramfs/aik-install-infra.sh:19)
#   etc/hosts                     127.0.1.1 line rewritten
#                                 (aik-install-infra.sh:21-29)
#   etc/timezone                  (aik-install-infra.sh:32)
#   etc/default/locale            (aik-install-infra.sh:33)
#   etc/locale.conf               (aik-install-infra.sh:34)
#   etc/vconsole.conf             (aik-install-infra.sh:35)
#   etc/systemd/network/20-aik-install.network  per-link network config
#                                 (aik-install-infra.sh:39-53)
#   etc/resolv.conf               re-linked to resolved stub on static
#                                 installs (aik-install-infra.sh:47-48; the
#                                 factory tar already ships that symlink,
#                                 packaging/iso/build-editions.sh:88)
#   root/.ssh/authorized_keys     plan-provided root key, 0600, secret
#                                 (aik-install-infra.sh:56-62)
#
# == Paths the first boot writes
#   etc/machine-id                shipped empty, systemd fills it
#                                 (packaging/iso/build-editions.sh:76)
#   etc/ssh/ssh_host_*            ssh-keygen -A generates the host keys
#                                 (factory/etc/systemd/system/ssh-keygen.service:11)
#   etc/aikernel/console-gate     gate credentials 0640 root:aik-gate,
#                                 secret (user/console/tui/tui_gate.c:46;
#                                 factory/root/README.md:28)
#   var/lib/aikernel/console-gate.last[.vga|.serial]
#                                 per-seat login memory
#                                 (user/console/tui/tui_gate.c:471)
#   etc/passwd[-] etc/group[-]    admin account + aik-gate group created at
#   etc/shadow[-] etc/gshadow[-]  SETUP (docs/architecture/console/
#                                 install-boot-flow.md section 5;
#                                 factory/etc/sysusers.d/aik-gate.conf:1)
#   home/admin/                   admin home created at SETUP
#                                 (install-boot-flow.md section 5;
#                                 tests/packaging/edition_acceptance.py:27-33)
#   var/lib/aikernel/             tmpfiles dirs + gate memory
#                                 (factory/etc/tmpfiles.d/aikernel-console.conf:1,
#                                 factory/etc/tmpfiles.d/aikernel-runtime.conf:6)
#   var/log/aik-console/          tmpfiles dir + session logs
#                                 (aikernel-console.conf:2;
#                                 edition_acceptance.py:101-102)
#   var/ai/work/                  tmpfiles dir (aikernel-console.conf:3)
#   root/aik-console.log          root seat session log
#                                 (edition_acceptance.py:383,434)
#   opt/sme/, opt/sme/data/,      tmpfiles dirs + sme.config.json copied
#   opt/sme/data/sme.config.json  from /usr/share/aikernel/sme-factory.json
#                                 (aikernel-runtime.conf:1-3)
#   var/lib/ollama/,              tmpfiles dirs; ollama first start adds
#   var/lib/ollama/models/,       .ollama/id_ed25519 (secret)
#   var/lib/ollama/.ollama/       (aikernel-runtime.conf:4-5;
#                                 build/factory_tree_inventory.py:210-215)
#   var/lib/systemd/              random-seed, persistent journal, catalog
#   var/lib/systemd/timers/       database, timer stamps (journald Storage=
#                                 persistent, factory/etc/systemd/journald.conf:21;
#                                 random-seed excluded from the tar at
#                                 build-editions.sh:64)
#   var/log/journal/              persistent journal
#                                 (factory/etc/systemd/journald.conf:21)
#
# == Secret-class paths: path and size only, sha256 column "-", never read
# (same list as image_manifest.py SECRET_PATTERNS; the test asserts both
# agree)
#   etc/aikernel/api-token                    installer token
#   etc/ssh/ssh_host_*                        SSH host keys (incl. .pub)
#   etc/aikernel/console-gate                 gate credential hashes ($6$)
#   var/lib/aikernel/console-gate.last*       gate seat memory
#   root/.ssh/*                               root key material
#   home/*/.ssh/*                             user key material
#   etc/shadow, etc/shadow-                   password hashes
#   etc/gshadow, etc/gshadow-                 group password hashes
#   var/lib/ollama/.ollama/id_ed25519*        ollama identity key
#   etc/aikernel/tls*                         TLS private keys (server.key
#                                             0600, written by
#                                             factory/usr/local/sbin/aik-cert-gen:48,51;
#                                             factory/etc/systemd/system/aik-tls-gateway.service:11)
#   root/.aikernel/*, home/*/.aikernel/*      AI runtime state tree
#                                             (provider keys, audit ledger,
#                                             seat tokens may land here;
#                                             tests/packaging/edition_acceptance.py:27-33)
#   root/.occ/*, home/*/.occ/*                session store and write-ahead
#                                             snapshots (whole-file copies
#                                             that may embed keys;
#                                             edition_acceptance.py:27-33)
#
# Limitations: paths containing a newline character cannot be collected
# (line-oriented pipeline, as in the tar gauge); mount points containing a
# single quote are excluded by name, not pruned.
# ============================================================
set -u

usage() {
    printf 'usage: image_collect.sh [--root DIR]\n' >&2
    exit 2
}

ROOT=
while [ $# -gt 0 ]; do
    case "$1" in
    --root)
        [ $# -ge 2 ] || usage
        ROOT=$2
        shift 2
        ;;
    --root=*)
        ROOT=${1#--root=}
        shift
        ;;
    *)
        printf 'unknown argument: %s\n' "$1" >&2
        usage
        ;;
    esac
done

ON_MACHINE=0
if [ -z "$ROOT" ]; then
    ROOT=/
    ON_MACHINE=1
fi
ROOT=${ROOT%/}
[ -n "$ROOT" ] || ROOT=/
case $ROOT in
/*) ;;
*)  ROOT=$(cd "$ROOT" 2>/dev/null && pwd) || {
        printf 'cannot enter --root %s\n' "$ROOT" >&2
        exit 2
    } ;;
esac

# stat format: raw mode (hex) uid gid size device inode, tab separated.
STAT_FMT='%f\t%u\t%g\t%s\t%d\t%i'

# Prune every mount point that is not the root filesystem (see the
# exclusion block above).  Arguments are passed through "$@" so mount
# names are never re-parsed by a shell.
set --
if [ "$ON_MACHINE" -eq 1 ]; then
    rootdev=$(awk '$2 == "/" { print $1; exit }' /proc/mounts)
    while read -r dev mnt fstype rest; do
        [ -n "$rootdev" ] || break
        [ "$mnt" != "/" ] || continue
        pseudo=0
        case " proc sysfs devtmpfs tmpfs devpts mqueue hugetlbfs cgroup cgroup2 bpf debugfs tracefs securityfs pstore efivarfs fusectl configfs autofs ramfs binfmt_misc selinuxfs " in
        *" $fstype "*) pseudo=1 ;;
        esac
        if [ "$pseudo" -eq 0 ] && [ "$dev" = "$rootdev" ]; then
            continue
        fi
        set -- "$@" -path "$mnt" -prune -o
    done < /proc/mounts
fi
set -- "$@" -print

printf 'path\ttype\tmode\tuid\tgid\tlink\tsize\tsha256\n'
LC_ALL=C find "$ROOT" "$@" | LC_ALL=C sort | awk -v ROOT="$ROOT" -v FMT="$STAT_FMT" '
BEGIN {
    Q = sprintf("%c", 39)
    if (ROOT == "/") { RPREFIX = "/"; RLEN = 1 }
    else { RPREFIX = ROOT "/"; RLEN = length(RPREFIX) }
}
function shq(s,  q) {
    q = sprintf("%c", 39)
    if (index(s, q) > 0) gsub(q, q "\\&" q q, s)
    return q s q
}
function hexval(c) {
    return index("0123456789abcdef", tolower(c)) - 1
}
function hex2dec(s,  i, v) {
    v = 0
    for (i = 1; i <= length(s); i++) v = v * 16 + hexval(substr(s, i, 1))
    return v
}
function esc(s) {
    gsub(/\\/, "\\\\", s)
    gsub(/\t/, "\\t", s)
    return s
}
function is_secret(rel) {
    if (rel == "etc/aikernel/api-token") return 1
    if (rel ~ /^etc\/ssh\/ssh_host_/) return 1
    if (rel == "etc/aikernel/console-gate") return 1
    if (rel ~ /^var\/lib\/aikernel\/console-gate\.last/) return 1
    if (rel ~ /^root\/\.ssh\//) return 1
    if (rel ~ /^home\/[^\/]+\/\.ssh\//) return 1
    if (rel == "etc/shadow" || rel == "etc/shadow-") return 1
    if (rel == "etc/gshadow" || rel == "etc/gshadow-") return 1
    if (rel ~ /^var\/lib\/ollama\/\.ollama\/id_ed25519/) return 1
    if (rel ~ /^etc\/aikernel\/tls/) return 1
    if (rel ~ /^root\/\.aikernel\//) return 1
    if (rel ~ /^home\/[^\/]+\/\.aikernel\//) return 1
    if (rel ~ /^root\/\.occ\//) return 1
    if (rel ~ /^home\/[^\/]+\/\.occ\//) return 1
    return 0
}
{
    p = $0
    rel = p
    if (substr(rel, 1, RLEN) == RPREFIX) rel = substr(rel, RLEN + 1)
    if (rel == "" || p == ROOT) next
    line = ""
    cmd = "stat -c " Q FMT Q " " shq(p) " 2>/dev/null"
    cmd | getline line
    close(cmd)
    if (split(line, f, "\t") < 6) next
    raw = f[1]; uid = f[2]; gid = f[3]; size = f[4]; dev = f[5]; ino = f[6]
    tc = substr(raw, 1, 1)
    if (tc == "8") type = "file"
    else if (tc == "4") type = "dir"
    else if (tc == "a") type = "symlink"
    else if (tc == "6") type = "blk"
    else if (tc == "2") type = "chr"
    else if (tc == "1") type = "fifo"
    else if (tc == "c") type = "sock"
    else type = "other"
    mode = hex2dec(raw) % 4096
    if (type != "file") size = 0
    link = ""
    sha = ""
    if (type == "symlink") {
        lline = ""
        lcmd = "readlink " shq(p) " 2>/dev/null"
        if ((lcmd | getline lline) > 0) link = lline
        close(lcmd)
    }
    if (type == "file") {
        key = dev ":" ino
        if (key in first) {
            type = "hardlink"
            link = first[key]
            size = 0
        } else {
            first[key] = rel
            if (is_secret(rel)) sha = "-"
            else {
                dline = ""
                dcmd = "sha256sum " shq(p) " 2>/dev/null"
                if ((dcmd | getline dline) > 0) {
                    split(dline, df, " ")
                    sha = df[1]
                }
                close(dcmd)
            }
        }
    }
    print esc(rel) "\t" type "\t" mode "\t" uid "\t" gid \
        "\t" esc(link) "\t" size "\t" sha
}' | LC_ALL=C sort
