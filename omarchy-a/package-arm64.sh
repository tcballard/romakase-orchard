#!/usr/bin/env bash
# Package a native ARM64 or cross build. No devices, network or root required.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
umask 022
build=${1:-work/omarchy-a}
name=romakase-a-arm64
mkdir -p out
tmp=$(mktemp -d out/.arm64.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT
app=$tmp/$name
omarchy-a/stage.sh "$build" "$app"
# Supply the three unmodified JetBrains Mono faces for a standalone font set.
if [[ -n ${JETBRAINS_MONO_DIR:-} ]]; then
    install -m644 "$JETBRAINS_MONO_DIR"/JetBrainsMono-{Regular,Medium,Bold}.ttf \
        omarchy-a/JetBrainsMono-OFL.txt "$app/fonts/"
fi
files=(romakase-ui touch-test)
if [[ -f "$app/b2d-window.so" ]]; then files+=(love-window.so b2d-window.so); fi
for file in "${files[@]}"; do
    header=$(readelf -h "$app/$file")
    libs=$(readelf -d "$app/$file")
    if [[ $header != *AArch64* || $header != *ELF64* || $libs == *RPATH* || $libs == *RUNPATH* ]]; then
        echo "Expected an AArch64 executable without embedded library paths: $file" >&2
        exit 1
    fi
    if [[ $file == romakase-ui && $libs != *libjpeg.so* ]]; then
        # The Debian cross build links libjpeg-turbo statically.
        notice=${JPEG_NOTICE:-/usr/share/doc/libjpeg62-turbo-dev/copyright}
        echo 'This software is based in part on the work of the Independent JPEG Group.' >"$app/JPEG-NOTICE"
        cat "$notice" >>"$app/JPEG-NOTICE"
    fi
done
(
    cd "$app"
    find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum >SHA256SUMS
    sha256sum -c --quiet SHA256SUMS
)
tar -C "$tmp" --sort=name --format=gnu --mtime="@${SOURCE_DATE_EPOCH:-0}" \
    --owner=0 --group=0 --numeric-owner -cf - "$name" | gzip -n -9 >"$tmp/$name.tar.gz"
mv -f "$tmp/$name.tar.gz" out/
(cd out && sha256sum "$name.tar.gz" | tee "$name.tar.gz.sha256")
