#!/usr/bin/env bash
# Native Linux, SDL2 offscreen. Replay finger events through both real processes.
# This helper is compiled in a temporary directory and never installed.
set -euo pipefail
cd "$(dirname "$0")/.."
app=$(realpath "${1:-out/romakase-a}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export HOME=$tmp ROMAKASE_USERDATA=$tmp/data SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
export ROMAKASE_PLAY_HEADLESS=1 LIBGL_ALWAYS_SOFTWARE=1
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
struct Tap { float x, y; };
extern "C" int SDL_PollEvent(SDL_Event *e) {
    static auto next = reinterpret_cast<decltype(&SDL_PollEvent)>(dlsym(RTLD_NEXT, "SDL_PollEvent"));
    if (next(e)) return 1;
    if (!e) return 0;
    static const bool game = std::getenv("ROMAKASE_PROFILE") != nullptr;
    // Favourite, open search, type P, tap the result. On return, exit through System.
    static const Tap launcher[] = {{1040,1002}, {330,76}, {1220,615}, {300,192},
                                   {100,76}, {100,686}, {510,215}};
    // Open and leave core options, pick the second thumbnail, save and load, then quit.
    static const Tap player[] = {{1824,64}, {170,566}, {150,1008}, {1151,814},
                                 {170,310}, {170,310}, {170,390}, {170,390}, {150,909}, {150,909}};
    static size_t i = 0;
    static bool release = false;
    static Uint64 at = SDL_GetTicks64() + 1300;
    if (i >= (game ? std::size(player) : std::size(launcher)) || SDL_GetTicks64() < at) return 0;
    const auto p = game ? player[i] : launcher[i];
    *e = {};
    e->type = release ? SDL_FINGERUP : SDL_FINGERDOWN;
    e->tfinger.touchId = 3;
    e->tfinger.fingerId = 1;
    e->tfinger.x = p.x / (game ? 1920.f : 1440.f);
    e->tfinger.y = p.y / 1080.f;
    if (release) {
        std::fprintf(stderr, "%s tap %zu\n", game ? "player" : "launcher", ++i);
        at = SDL_GetTicks64() + 850;
    }
    release = !release;
    return 1;
}
CPP
"${CXX:-c++}" -std=c++20 -shared -fPIC $(pkg-config --cflags sdl2) "$tmp/taps.cpp" -o "$tmp/taps.so" -ldl
PATH="$tmp/bin:$PATH" timeout 60 env LD_PRELOAD="$tmp/taps.so" "$app/romakase-a" --touch --windowed --size 1024x768
test -s "$ROMAKASE_USERDATA/states/gba/Pad.state1"
test ! -e "$ROMAKASE_USERDATA/states/gba/Pad.state"
grep -q '"favorite": true' "$ROMAKASE_USERDATA/system/state.json"
test -s "$ROMAKASE_USERDATA/states/gba/Pad.state.auto"
grep -q '"play_count": 1' "$ROMAKASE_USERDATA/system/state.json"
echo 'Touch launch, manual state, return and exit OK'
