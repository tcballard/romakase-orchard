#!/usr/bin/env bash
# Real core, original diagnostic, isolated state. No display or audio server.
set -euo pipefail
cd "$(dirname "$0")/.."
app=$(realpath "${1:-out/romakase-a}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export ROMAKASE_USERDATA="$tmp/data" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
export ROMAKASE_PLAY_HEADLESS=1 ROMAKASE_PLAY_FRAMES="${FRAMES:-60}"
unset ROMAKASE_PROFILE ROMAKASE_PLAY_SHOT
export ROMAKASE_PLAY_HUD_SHOT="$tmp/pad.png" ROMAKASE_PLAY_MENU_SHOT="$tmp/menu.png"
export ROMAKASE_PLAY_MENU_PRESS=down,a,down,a
"$app/romakase-a" --touch --test-pad --size 2048x1536 | tee "$tmp/log"
grep -q 'romakase-play: loaded state' "$tmp/log"
grep -q "core=mgba frames=$ROMAKASE_PLAY_FRAMES " "$tmp/log"
python3 - "$tmp" <<'PY'
import pathlib, struct, sys
for name in ('pad.png', 'menu.png'):
    data = (pathlib.Path(sys.argv[1])/name).read_bytes()
    if data[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', data[16:24]) != (2048,1536):
        raise SystemExit('Expected a 2048x1536 screenshot')
PY
echo "Full-resolution pad, pause and state round trip OK"
