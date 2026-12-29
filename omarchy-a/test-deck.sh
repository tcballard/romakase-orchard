#!/usr/bin/env bash
# Use a native NATIVE_GAMES=ON build. No game downloads or emulator required.
set -euo pipefail
cd "$(dirname "$0")/.."
app=$(realpath "${1:-out/romakase-a}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export SDL_VIDEO_DRIVER=offscreen SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1
export ROMAKASE_TOUCH=1 ROMAKASE_FONTS="$app/fonts"
for engine in love b2d; do
    flags=()
    sdl=sdl2
    if [[ $engine == b2d ]]; then flags=(-DRK_SDL3); sdl=sdl3; fi
    read -ra libs <<<"$(pkg-config --cflags --libs "$sdl" glesv2)"
    "${CXX:-c++}" -std=c++20 "${flags[@]}" -Ipackages/romakase-ui/app omarchy-a/test-deck.cpp \
        "$app/$engine-window.so" "${libs[@]}" -o "$tmp/deck"
    ROMAKASE_A8=0 "$tmp/deck"
    ROMAKASE_A8=1 "$tmp/deck"
    echo "$engine deck OK"
done
