#!/usr/bin/env bash
# Exercise the staged desktop app without changing the user's installation.
set -euo pipefail
cd "$(dirname "$0")/.."
app=${1:-out/romakase-a}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export HOME="$tmp/test user"
export XDG_DATA_HOME="$HOME/.local/share"
export ROMAKASE_USERDATA="$XDG_DATA_HOME/romakase"
link=$HOME/.local/bin/romakase-a
mkdir -p "$HOME/.local/bin"
ln -s "$tmp/other-program" "$link"
if "$app/install.sh" 2>/dev/null; then echo 'Replaced an unrelated link' >&2; exit 1; fi
[[ $(readlink "$link") == "$tmp/other-program" ]]
unlink "$link"
# The installer only checks availability, never loads this stand-in.
export ROMAKASE_CORE_DIR="$tmp/cores"
mkdir "$ROMAKASE_CORE_DIR"
touch "$ROMAKASE_CORE_DIR/mgba_libretro.so"

"$app/install.sh"
cmp "$ROMAKASE_USERDATA/roms/gba/Pad.gba" "$app/Pad.gba"
grep -Fq "Exec=\"$XDG_DATA_HOME/romakase-a/romakase-a\" --test-pad" "$XDG_DATA_HOME/applications/romakase-a.desktop"
mkdir -p "$ROMAKASE_USERDATA/saves/gba"
echo cartridge > "$ROMAKASE_USERDATA/roms/gba/Pad.gba"
echo progress > "$ROMAKASE_USERDATA/saves/gba/Pad.sav"
"$app/install.sh"
grep -qx cartridge "$ROMAKASE_USERDATA/roms/gba/Pad.gba"
grep -qx progress "$ROMAKASE_USERDATA/saves/gba/Pad.sav"
"$link" --controller --help >/dev/null

# Check the failure path even on machines that have the core installed.
export ROMAKASE_CORE_DIR="$tmp/no-cores"
if "$link" --test-pad 2>"$tmp/error"; then exit 1; fi
grep -q libretro-mgba "$tmp/error"
# An Originals-only install should not offer an unusable GBA diagnostic.
export ROMAKASE_USERDATA="$tmp/originals-only"
dest="$XDG_DATA_HOME/romakase-a"
mkdir -p "$dest/originals/romakase"
touch "$dest/originals/romakase/gamelist.xml"
"$dest/install.sh"
test ! -e "$ROMAKASE_USERDATA/roms/gba/Pad.gba"
grep -qx 'Actions=Controller;' "$XDG_DATA_HOME/applications/romakase-a.desktop"
if grep -q -- '--test-pad' "$XDG_DATA_HOME/applications/romakase-a.desktop"; then exit 1; fi
echo 'Desktop installation OK'
