#!/usr/bin/env bash
# Native Linux, SDL2 offscreen. Replay finger events through both real processes.
# This helper is compiled in a temporary directory and never installed.
set -euo pipefail
cd "$(dirname "$0")/.."
app=$(realpath "${1:-out/romakase-a}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export HOME=$tmp ROMAKASE_USERDATA=$tmp/data SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
export ROMAKASE_ORIGINALS=0
export ROMAKASE_PLAY_HEADLESS=1 LIBGL_ALWAYS_SOFTWARE=1 ROMAKASE_LIBRARY=shelf
unset ROMAKASE_PROFILE ROMAKASE_PLAY_FRAMES ROMAKASE_PLAY_HUD_SHOT ROMAKASE_PLAY_MENU_SHOT
mkdir -p "$tmp/bin" "$ROMAKASE_USERDATA/roms/gba"
cp "$app/Pad.gba" "$ROMAKASE_USERDATA/roms/gba/"
# Use a fixed menu layout without the host volume row.
printf '#!/bin/sh\nexit 1\n' >"$tmp/bin/wpctl"
chmod +x "$tmp/bin/wpctl"
cat >"$tmp/taps.cpp" <<'CPP'
#include <iterator>
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
struct Tap { float x, y, dx = 0; };
extern "C" int SDL_PollEvent(SDL_Event *e) {
    static auto next = reinterpret_cast<decltype(&SDL_PollEvent)>(dlsym(RTLD_NEXT, "SDL_PollEvent"));
    if (next(e)) return 1;
    if (!e) return 0;
    static const bool game = std::getenv("ROMAKASE_PROFILE") != nullptr;
    // Favourite, open search, type P, tap the result. On return, exit through System.
    static const Tap launcher[] = {{386,464}, {1243,64}, {1220,615}, {300,192},
                                   {1350,64}, {100,686}, {510,215}};
    // Grid, swipe to page two, pick card ten, favourite, filter and launch its artwork.
    static const Tap browse[] = {{1300,623}, {1020,401,-510}, {528,402}, {386,464}, {380,624},
                                 {997,342}, {1350,64}, {100,686}, {510,215}};
    static const bool covers = std::getenv("TEST_SHELF") != nullptr;
    // Open and leave core options, pick the second thumbnail, save and load, then quit.
    static const Tap player[] = {{1824,64}, {170,566}, {150,1008}, {1151,814},
                                 {170,310}, {170,310}, {170,390}, {170,390}, {150,909}, {150,909}};
    static size_t i = 0;
    static unsigned phase = 0;
    static Uint64 at = SDL_GetTicks64() + 1300;
    const auto count = game ? std::size(player) : covers ? std::size(browse) : std::size(launcher);
    if (i >= count || SDL_GetTicks64() < at) return 0;
    const auto p = game ? player[i] : covers ? browse[i] : launcher[i];
    *e = {};
    e->type = phase == 0 ? SDL_FINGERDOWN : phase == 1 ? SDL_FINGERMOTION : SDL_FINGERUP;
    e->tfinger.touchId = 3;
    e->tfinger.fingerId = 1;
    e->tfinger.x = (p.x + phase*p.dx/2) / (game ? 1920.f : 1440.f);
    e->tfinger.y = p.y / 1080.f;
    if (phase == 2) {
        std::fprintf(stderr, "%s tap %zu\n", game ? "player" : "launcher", ++i);
        // Allow the full page transition to settle on slower software renderers.
        at = SDL_GetTicks64() + (p.dx ? 1600 : 850);
    }
    if (p.dx && phase < 2) at = SDL_GetTicks64() + 120;
    phase = phase == 0 && p.dx ? 1 : phase == 2 ? 0 : 2;
    return 1;
}
CPP
"${CXX:-c++}" -std=c++20 -shared -fPIC $(pkg-config --cflags sdl2) "$tmp/taps.cpp" -o "$tmp/taps.so" -ldl
run_launcher() {
    PATH="$tmp/bin:$PATH" timeout 60 env LD_PRELOAD="$tmp/taps.so" "$app/romakase-a" --touch --windowed --size 1024x768
}
unset TEST_SHELF
run_launcher
test -s "$ROMAKASE_USERDATA/states/gba/Pad.state1"
test ! -e "$ROMAKASE_USERDATA/states/gba/Pad.state"
grep -q '"favorite": true' "$ROMAKASE_USERDATA/system/state.json"
test -s "$ROMAKASE_USERDATA/states/gba/Pad.state.auto"
grep -q '"play_count": 1' "$ROMAKASE_USERDATA/system/state.json"
echo 'Touch launch, manual state, return and exit OK'

export TEST_SHELF=1 ROMAKASE_USERDATA=$tmp/shelf
mkdir -p "$ROMAKASE_USERDATA/roms/gba"
for i in {01..12}; do
    cp "$app/Pad.gba" "$ROMAKASE_USERDATA/roms/gba/Pad-$i.gba"
done
run_launcher
test -s "$ROMAKASE_USERDATA/states/gba/Pad-10.state1"
test -s "$ROMAKASE_USERDATA/states/gba/Pad-10.state.auto"
grep -q '"favorite": true' "$ROMAKASE_USERDATA/system/state.json"
echo 'Grid swipe, direct cover, favourite and filtered launch OK'
