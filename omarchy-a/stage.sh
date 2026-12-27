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
