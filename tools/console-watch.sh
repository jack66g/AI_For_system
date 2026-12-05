#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail

if [[ $# -ne 2 || -z $1 || -z $2 || $2 == -* || $2 =~ [[:space:]] ]]; then
    printf 'Usage: %s STATE_DIRECTORY SSH_DESTINATION\n' "$0" >&2
    exit 2
fi

state_dir=$1
destination=$2
umask 077
mkdir -p -- "$state_dir"
if [[ -L $state_dir || ! -O $state_dir || $(stat -c '%a' -- "$state_dir") != 700 ]]; then
    printf 'Console watch state directory must be owned by the caller with mode 0700.\n' >&2
    exit 2
fi
state_file=$state_dir/state
exec 9>"$state_dir/lock"
flock -x 9

failures=0
if [[ -e $state_file ]]; then
    {
        IFS= read -r saved_destination
        IFS= read -r failures
    } < "$state_file"
    if [[ $saved_destination != "$destination" || ! $failures =~ ^[0-3]$ ]]; then
        printf 'Console watch state does not match the requested SSH destination.\n' >&2
        exit 2
    fi
fi

event=
if timeout --kill-after=2s 12s ssh -n -T \
    -o BatchMode=yes -o ConnectionAttempts=1 -o ConnectTimeout=5 \
    -o StrictHostKeyChecking=yes -o ClearAllForwardings=yes -o PermitLocalCommand=no \
    -o ControlMaster=no -o ControlPath=none -- "$destination" true >/dev/null 2>&1; then
    if [[ $failures == 3 ]]; then
        event="RECOVERED $destination: SSH command completed"
    fi
    failures=0
elif [[ $failures != 3 ]]; then
    failures=$((failures + 1))
    if [[ $failures == 3 ]]; then
        event="UNREACHABLE $destination: three consecutive SSH probes failed"
    fi
fi

staging=$(mktemp -- "$state_dir/.state.XXXXXXXX")
trap 'rm -f -- "$staging"' EXIT
printf '%s\n%s\n' "$destination" "$failures" > "$staging"
if [[ -n $event ]]; then
    logger -t aik-console-watch -- "$event"
    printf '%s\n' "$event"
fi
mv -fT -- "$staging" "$state_file"
