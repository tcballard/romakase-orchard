#!/usr/bin/env bash
# Populate a relocatable app directory from a native or cross build.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${1:-work/omarchy-a}
app=${2:-out/romakase-a}
theme=packages/romakase-theme
install -d "$app"/{fonts,scenes}
install -m755 "$build"/{romakase-ui,touch-test} omarchy-a/{romakase-a,install.sh} "$app/"
install -m644 config/defaults.yml LICENSE omarchy-a/Pad.gba docs/omarchy-a.md "$app/"
install -m644 "$theme"/fonts/* "$app/fonts/"
install -m644 "$theme"/art/scenes/*.webp "$app/scenes/"
install -m644 "$theme/branding/romakase-icon-256.png" "$app/romakase.png"

if [[ ${NATIVE_GAMES:-OFF} == ON ]]; then
    install -m755 "$build"/{love-window,b2d-window}.so "$app/"
    if [[ -n ${ORIGINALS_DIR:-} ]]; then
        test -f "$ORIGINALS_DIR/romakase/gamelist.xml"
        mkdir -p "$app/originals"
        cp -R "$ORIGINALS_DIR/." "$app/originals/"
    fi
elif [[ -n ${ORIGINALS_DIR:-} ]]; then
    echo "Use NATIVE_GAMES=ON with ORIGINALS_DIR." >&2
    exit 1
fi
