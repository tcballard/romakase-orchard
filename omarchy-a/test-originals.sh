#!/usr/bin/env bash
# Run on the same architecture as the staged collection. No physical input.
set -euo pipefail
cd "$(dirname "$0")/.."
app=$(realpath "${1:-out/romakase-a}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export HOME=$tmp ROMAKASE_USERDATA=$tmp/user XDG_DATA_HOME=$tmp/save
export SDL_VIDEODRIVER=offscreen SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=offscreen
export SDL_AUDIODRIVER=dummy ALSOFT_DRIVERS=null SDL_TOUCH_MOUSE_EVENTS=0
export LIBGL_ALWAYS_SOFTWARE=1 ROMAKASE_HANDHELD=1 ROMAKASE_TOUCH=1 B2D_SIZE=1024x768
export ROMAKASE_FONTS=${ROMAKASE_FONTS:-$app/fonts}
unset RK_SCENE B2D_SHOT B2D_FILM
mkdir -p "$tmp/save"
for ext in love b2d; do
    flags=()
    if [[ $ext == b2d ]]; then flags+=(-DRK_SDL3); fi
    "${CXX:-c++}" -std=c++20 -shared -fPIC "${flags[@]}" omarchy-a/test-originals.cpp -o "$tmp/$ext-test.so" -ldl
done
count=0
for game in "$app"/originals/romakase/*.{love,b2d}; do
    ext=${game##*.}
    file=${game##*/}
    name=${file%.*}
    args=("$game")
    if [[ $ext == love ]]; then
        if [[ -x "$app/originals/runtime/love" ]]; then args=("$app/originals/runtime/love" "$game")
        else args=(love "$game"); fi
    fi
    guide=$(awk -F '\t' -v name="$name" '$1==name {print $2}' "$app/originals/controls.tsv")
    [[ -n $guide ]]
    "$app/romakase-a" --configgen --system romakase --rom "$game" --dry-run | grep -F "$game" >/dev/null
    # Run from the app directory. LD_PRELOAD cannot contain a space in a library path.
    (
        cd "$app"
        export ROMAKASE_GAME_HINT="$guide"
        if [[ -n ${CAPTURE_DIR:-} ]]; then export CAPTURE="$CAPTURE_DIR/$name.ppm"; fi
        timeout -k 3 90 env LD_PRELOAD="./$ext-window.so:$tmp/$ext-test.so" \
            LD_LIBRARY_PATH="$app/originals/runtime${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "${args[@]}"
    ) >"$tmp/test.log" 2>&1 || { echo "Exit failed for $name"; cat "$tmp/test.log"; exit 1; }
    grep -q 'chord and release OK' "$tmp/test.log" || { echo "Input failed for $name"; cat "$tmp/test.log"; exit 1; }
    echo "PASS  $name"
    ((++count))
done
[[ $count == 26 ]]
