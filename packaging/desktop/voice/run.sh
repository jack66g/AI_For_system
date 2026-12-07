#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# The lock is shared by the packaged recorder and recognizer, including after exec.
set -eu
runtime=${0%/*}
root=${runtime%/usr/local/libexec/aikernel/desktop-voice}
[ "$root" != "$runtime" ] || exit 2
exec 9<"$root/var/lib/aikernel/components/desktop-voice.lock"
flock -s -n 9 || exit 75

case "${0##*/}" in
    arecord)
        if [ -z "${ALSA_CONFIG_PATH:-}" ] && [ ! -r /usr/share/alsa/alsa.conf ]; then
            export ALSA_CONFIG_PATH="$runtime/alsa.conf"
            for input in /dev/snd/pcmC*D*c; do
                [ -c "$input" ] && [ -r "$input" ] && [ -w "$input" ] || continue
                address=${input##*/pcmC}
                AIK_CAPTURE_CARD=${address%D*}
                address=${address#*D}
                AIK_CAPTURE_DEVICE=${address%c}
                export AIK_CAPTURE_CARD AIK_CAPTURE_DEVICE
                break
            done
        fi
        exec /lib64/ld-linux-x86-64.so.2 --argv0 arecord --library-path "$runtime" \
            "$runtime/arecord.bin" "$@"
        ;;
    whisper-cli)
        exec "$runtime/whisper-cli.bin" "$@"
        ;;
    *) exit 2 ;;
esac
