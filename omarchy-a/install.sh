#!/usr/bin/env bash
# Install only per-user files. Never replace data, ROMs or compositor settings.
set -euo pipefail
cd "$(dirname "$0")"
if [[ -f SHA256SUMS ]]; then
    sha256sum --quiet -c SHA256SUMS || { echo 'Incomplete or modified package.' >&2; exit 1; }
fi
data=${XDG_DATA_HOME:-$HOME/.local/share}
dest=$data/romakase-a
if [[ ! -x ./romakase-ui ]]; then echo 'Run install.sh from the built app directory.' >&2; exit 1; fi
command -v python3 >/dev/null || { echo "Install python first." >&2; exit 1; }
link=$HOME/.local/bin/romakase-a
if [[ -L "$link" && "$(readlink "$link")" != "$dest/romakase-a" ]] ||
   [[ -e "$link" && ! -L "$link" ]]; then
    echo "Refusing to replace an existing command in ~/.local/bin." >&2
    exit 1
fi
for file in romakase-ui touch-test; do
    if ! "./$file" --help >/dev/null; then
        echo "Check the architecture and runtime libraries before installing." >&2; exit 1
    fi
done
mkdir -p "$dest" "$data/applications" "$HOME/.local/bin" "$data/icons/hicolor/256x256/apps"
if [[ ! . -ef "$dest" ]]; then
    cp -R romakase-ui touch-test romakase-a install.sh fonts scenes defaults.yml LICENSE Pad.gba romakase.png omarchy-a.md "$dest/"
    if [[ -f love-window.so && -f b2d-window.so ]]; then
        install -m755 love-window.so b2d-window.so "$dest/"
        if [[ -d originals ]]; then cp -R originals "$dest/"; fi
    fi
    if [[ -f JPEG-NOTICE ]]; then install -m644 JPEG-NOTICE "$dest/"; fi
fi
games="${ROMAKASE_USERDATA:-$data/romakase}/roms/gba"
pad=1
if [[ -f "$dest/originals/romakase/gamelist.xml" && ! -r "${ROMAKASE_CORE_DIR:-/usr/lib/libretro}/mgba_libretro.so" ]]; then
    pad=0
else
    mkdir -p "$games"
    if [[ ! -e "$games/Pad.gba" && ! -L "$games/Pad.gba" ]]; then
        install -m644 Pad.gba "$games/Pad.gba"
    fi
fi
ln -sfnT "$dest/romakase-a" "$link"
install -m644 romakase.png "$data/icons/hicolor/256x256/apps/romakase-a.png"
python3 - "$dest" "$data/applications" "$pad" <<'PY'
import pathlib, sys
path = sys.argv[1] + '/romakase-a'
if '\n' in path or '\r' in path:
    raise SystemExit('Newlines in the install path are unsupported')
for char in ('\\', '"', '`', '$'):
    path = path.replace(char, '\\' + char)
path = path.replace('\\', '\\\\').replace('%', '%%')
def command(arg):
    return 'Exec="' + path + '" ' + arg
show_pad = sys.argv[3] == '1'
entry = f"""[Desktop Entry]
Type=Application
Name=Romakase
Icon=romakase-a
Categories=Game;Emulator;
Terminal=false
{command('--touch')}
Actions={'PadTest;' if show_pad else ''}Controller;
"""
if show_pad:
    entry += f"""
[Desktop Action PadTest]
Name=Test on-screen controls
{command('--test-pad')}
"""
entry += f"""
[Desktop Action Controller]
Name=Use physical controller
{command('--controller')}
"""
(pathlib.Path(sys.argv[2])/'romakase-a.desktop').write_text(entry)
PY
echo "Installed. Run $HOME/.local/bin/romakase-a"
