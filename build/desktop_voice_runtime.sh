#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Build model-free x86-64 inputs for the W-7 voice runtime package on Ubuntu 22.04.
set -euo pipefail

[ "$#" -eq 2 ] || { echo "Usage: $0 WHISPER_CHECKOUT STAGE" >&2; exit 2; }
source_dir=$(realpath -- "$1")
stage=$(realpath -m -- "$2")
revision=4979e04f5dcaccb36057e059bbaed8a2f5288315
[ "$(git -C "$source_dir" rev-parse HEAD)" = "$revision" ] &&
    [ -z "$(git -C "$source_dir" status --porcelain)" ] ||
    { echo "Use a clean whisper.cpp v1.8.2 checkout ($revision)" >&2; exit 1; }

verify() {
    printf '%s  %s\n' "$1" "$2" | sha256sum --check --status ||
        { echo "Unexpected input digest: $2" >&2; exit 1; }
}
verify 27c5a655f2a03db27728c087177d466e72a7357b07fba887df3e1ef267a9e480 /usr/bin/aplay
verify 83007bd4730d242c8813fa60639ad5ae8a5afdb00a9b323c56d0e0775c882167 /usr/lib/x86_64-linux-gnu/libasound.so.2
verify 2b9301ce89dd7f2d7afcb4c31e9c45d5f6e2a02df6d19f6791cc07f462f31f97 /usr/share/doc/alsa-utils/copyright
verify 1e389062b3d44557d569d488e6075b162efd946e4bced56d20cbf62f9f53d7f6 /usr/share/doc/libasound2/copyright

mkdir -p -- "$stage/payload"
cmake -S "$source_dir" -B "$stage/whisper-build" -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_SHARED_LIBS=OFF -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_EXAMPLES=ON \
    -DGGML_NATIVE=OFF -DGGML_SSE42=OFF -DGGML_AVX=OFF -DGGML_AVX2=OFF \
    -DGGML_AVX_VNNI=OFF -DGGML_FMA=OFF -DGGML_F16C=OFF -DGGML_BMI2=OFF \
    -DGGML_OPENMP=OFF -DGGML_BLAS=OFF -DGGML_LLAMAFILE=OFF -DGGML_CPU_REPACK=OFF
cmake --build "$stage/whisper-build" --target whisper-cli --parallel 2

payload=$stage/payload
install -m 0755 "$stage/whisper-build/bin/whisper-cli" "$payload/whisper-cli.bin"
install -m 0755 /usr/bin/aplay "$payload/arecord.bin"
install -m 0644 /usr/lib/x86_64-linux-gnu/libasound.so.2 "$payload/libasound.so.2"
install -m 0644 "$source_dir/LICENSE" "$payload/WHISPER-LICENSE"
cat /usr/share/common-licenses/GPL-2 /usr/share/common-licenses/LGPL-2.1 > "$payload/ALSA-LICENSE"
cat /usr/share/doc/alsa-utils/copyright /usr/share/doc/libasound2/copyright > "$payload/ALSA-NOTICES"
cat > "$payload/SOURCE.txt" <<EOF
whisper.cpp v1.8.2 ($revision), compiled by build/desktop_voice_runtime.sh
https://github.com/ggml-org/whisper.cpp/tree/$revision

arecord from Ubuntu alsa-utils 1.2.6-1ubuntu1
https://archive.ubuntu.com/ubuntu/pool/main/a/alsa-utils/alsa-utils_1.2.6-1ubuntu1.dsc

libasound from Ubuntu alsa-lib 1.2.6.1-1ubuntu1.4
https://archive.ubuntu.com/ubuntu/pool/main/a/alsa-lib/alsa-lib_1.2.6.1-1ubuntu1.4.dsc
EOF
