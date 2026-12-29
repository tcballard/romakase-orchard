# Romakase for Omarchy A

This is an experimental user-space port for an iPad mini 4 Wi-Fi (J96, A1538) already running Omarchy A. Launch it from the desktop and quit back to the desktop. Use the existing Orchard graphics, audio and input drivers. No flashing, repartitioning, boot changes, extra compositor or device services are involved. The upstream PC and H700 images are unsuitable for the iPad.

## iPad mini 4 compatibility

Read the [J96 hardware results](https://github.com/tcballard/romakase-orchard/blob/orchard/ipad-mini-4/docs/ipad-mini-4-results.md) before running the v0.0.1 release. Its original touch hooks have graphics problems on the tested A8. Use the updated hooks and wrapper from this branch. The 26 original games need no changes.

The wrapper recognises the `apple,j96` device-tree entry. The game window uses SDL's emulated 640 × 480 fullscreen mode on Wayland. Omarchy keeps its existing output mode. LÖVE uses GLES and a 480 × 272 target. The b2d game process alone selects Mesa software rendering and defaults to GL 4.5 with a 384 × 216 target. A library check alone cannot verify that the software driver supports this context. Keep the default on J96. Other machines retain the normal profile. Set `ROMAKASE_A8=1` to test the compact profile on a development host.

Download and verify the release on the host in a fresh directory. Transfer the inner tarball and its checksum via the existing Orchard connection.

```sh
gh release download v0.0.1 -R tcballard/romakase-orchard
sha256sum -c Romakase-Originals-ARM64.zip.sha256 &&
  unzip Romakase-Originals-ARM64.zip &&
  sha256sum -c romakase-a-arm64.tar.gz.sha256
```

Run this from the Orchard checkout on a J96 that already has the build dependencies. Set `release` to the absolute directory containing the transferred files. The build directory keeps the original verified files separate from the updated app.

```bash
(
  set -eu
  : "${release:?Set release to the directory containing the ARM64 tarball}"
  (cd "$release" && sha256sum -c romakase-a-arm64.tar.gz.sha256)
  stage=$(mktemp -d "$HOME/romakase-stage.XXXXXXXX")
  echo "$stage"
  tar -xzf "$release/romakase-a-arm64.tar.gz" -C "$stage"
  kit="$stage/romakase-a-arm64"
  (cd "$kit" && sha256sum --quiet -c SHA256SUMS)
  cmake -S packages/romakase-ui -B "$stage/build" -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DROMAKASE_NATIVE_TOUCH=ON -DROMAKASE_B2D_WINDOW=ON
  cmake --build "$stage/build" -j1 --target love-window b2d-window
  cp -R "$kit" "$stage/app"
  install -m755 "$stage/build/"{love,b2d}-window.so omarchy-a/{romakase-a,install.sh} "$stage/app/"
  install -m644 docs/omarchy-a.md "$stage/app/"
  cd "$stage/app"
  mv SHA256SUMS ../release-manifest
  ROMAKASE_USERDATA="$stage/trial" ./romakase-a --check
  ./install.sh
)
```

## Fast path for an updated ARM64 archive

Use the existing desktop as a normal user. Keep any cable that serves the root filesystem attached. Check that the tablet reports `aarch64`. The archive needs SDL2 (or sdl2-compat), the existing GLES stack, FreeType, WebP, PNG, libsndfile, libarchive, OpenSSL 3, zlib, libstdc++, Python 3 for installation and a separately installed mGBA libretro core for GBA only. See Originals below for the full kit. Check availability before changing packages. Never replace the Orchard Mesa stack to install this app.

In the directory containing the archive and checksum, extract into a fresh directory. This only writes the app and normal user data.

```sh
sha256sum -c romakase-a-arm64.tar.gz.sha256
dest=$(mktemp -d)
tar -xzf romakase-a-arm64.tar.gz -C "$dest"
cd "$dest/romakase-a-arm64"
sha256sum -c --quiet SHA256SUMS
./romakase-a --check && ./install.sh
~/.local/bin/romakase-a
```

Stop if a checksum or dependency check fails. The installer verifies the internal manifest when present. The cross-built package uses glibc 2.38 and GLIBCXX_3.4.32 symbols. Check `ldd ./romakase-ui`, `ldd ./touch-test` and `ldd /usr/lib/libretro/mgba_libretro.so` if needed. Never substitute incompatible library symlinks. Use a native build if the installed ABI differs. An archive built with JetBrains Mono included needs no extra system font. The checksum detects damage and does not authenticate the publisher.

## Originals collection

The full ARM64 kit includes 26 playable native games. The smaller build still works without them. The full kit needs the existing desktop libraries plus SDL 3.2 or newer, libOpenGL, libvorbis, mpg123 and OpenAL. b2d needs an OpenGL ES 3.1 or OpenGL 4.5 context. The touch renderer also needs GLES 3 or desktop GL 3.3 for LÖVE. Detecting the libraries does not establish driver support or acceptable speed. The packaged LÖVE 11.5, LuaJIT, libmodplug and Theora decoder stay local to the app. A build without that runtime uses the system's love command. No emulator, BIOS, game download, new service or system install is needed for Originals when those shared libraries are present.

To try the full kit before installing, extract it as above, then run from the app directory in an existing desktop session.

```sh
./romakase-a --check
trial=$(mktemp -d)
ROMAKASE_USERDATA="$trial" ./romakase-a --touch
```

- Choose **Originals** in the system heading. Swipe or tap a cover, then tap **Play**. Tap A to begin after the title animation. Navigate each game's own menus with the virtual D-pad and buttons. The touch deck emulates a local controller. No system input permissions are needed.
- In landscape, the single-player button guide sits below the picture. The game may change actions between modes. Hold direction and a button together. **Start** generally pauses, **Hide** hides the pad, and **Pad** restores it. Tap **Exit** twice within two seconds for a normal game quit. The launcher stays available. These games use their own progress and score systems rather than emulator slots. Save locations follow the active profile.
- To use a physical controller as player one, start in **Controller** mode. A previously connected controller can take the first slot. Support for shared controls varies by game. Local multiplayer, audio, Bluetooth, rotation, responsiveness and sustained play require physical testing.
- The app reads originals/romakase as its second library. It does not copy games into your personal folders. Local cartridges take precedence on name collisions. Keep executable .b2d files from trusted sources only. Set ROMAKASE_ORIGINALS=0 to hide the collection. Removing the app leaves your separate user data in place.
- Outside the compact profile, at 2048 × 1536 with the touch deck, the games see a 960 × 540 drawable. This limits the main game target to about a sixth of the display pixels, but effects, offscreen canvases, the overlay and the compositor still cost time. The overlay copies that area to one reusable GPU texture (about 2 MiB), composites it above the controls and restores game GL state. It does not read frames back to the CPU. Profile this on the iPad before changing the resolution. Stop on missing dependencies or a graphics error and keep the existing OS and graphics stack intact.

### Verify the touch overlay on the iPad

The v0.0.1 release predates the following source changes. In a new build the touch overlay draws solid strips around the game and uses a square bezel. It treats the copied frame as opaque even if the game leaves zeroes in the alpha channel. The copy texture and game resolution are unchanged. At 2048 × 1536 with controls visible this avoids shading roughly 2.6 million covered pixels per frame. This is a geometry estimate. Measure frame pacing and memory on hardware before drawing performance conclusions.

Launch a new build with `ROMAKASE_DEBUG=1 ./romakase-a --touch` in the existing desktop session. Each native touch hook prints the GL version and renderer on first presentation. Check Omarchy Dash (LÖVE) first, then Drift and Koi (b2d). Confirm the renderer in each game, check the picture edges with the pad shown and hidden, and compare the same scene with the FPS display enabled. Record the game and launcher RSS separately, along with MemAvailable. Stop on graphics errors and preserve the desktop's driver selection.

On a development host with a native `NATIVE_GAMES=ON` build, SDL2, SDL3 and GLES development files, run `./omarchy-a/test-deck.sh`. It exercises both overlays on offscreen Mesa without game binaries. It checks the simulated 2048 × 1536 screen, 960 × 540 drawable, frame opacity, margins, bezel and GL state restoration.

### Rebuild from the XPS

Use clean b2d and Blood checkouts in addition to the Orchard repository. The builder pins both commits. It gets the ten published demo checksums from upstream's own packaging recipe, compiles ten games from games-b2d, and uses the upstream inclusion rules for six LÖVE archives. Only the explicit fetch switch downloads game binaries. There are no game-specific code patches. The controller, artwork and hint integration stay in the launcher and its optional SDL hooks.

For a cross build, install Blood 0.0.22 on the build host. Provide Clang and LLD, the existing cross-build tools, Python with PyYAML and a Debian ARM64 sysroot with development headers for SDL3, libOpenGL, libvorbis, mpg123 and FreeType. For the private LÖVE runtime, include Debian trixie's love, libluajit-5.1-2, libmodplug1 and libtheoradec1 packages with notices. The packaged build used Clang 19 and GCC 14. Set ARM64_SYSROOT, JETBRAINS_MONO_DIR and optionally ARM64_GCC_DIR (directory containing the cross compiler's libgcc.a) before running these steps.

```sh
git fetch --no-tags https://github.com/bjarneo/romakase.git main:refs/remotes/upstream/main
git clone --depth 1 --branch v0.9.0 https://github.com/bjarneo/b2d.git work/b2d-sdk
git clone --depth 1 --branch v0.0.22 https://github.com/anomalyco/blood.git work/blood-src
export BLOOD_CC="$PWD/omarchy-a/arm-cc"
export ORIGINALS_DIR="$PWD/work/originals-arm64"
./omarchy-a/originals.py --b2d work/b2d-sdk --blood work/blood-src \
  --programs work/arm-programs --fetch-demos --compile \
  --love-sysroot "$ARM64_SYSROOT" --out "$ORIGINALS_DIR"
NATIVE_GAMES=ON ./omarchy-a/cross-arm64.sh
```

Use a new output directory each time. Omit --compile to reuse trusted compiled games from the same sources, and omit --fetch-demos to work offline. Rebuilding the exact archive from an identical set of binaries is deterministic. Compiler versions and cross environments may change binary output.

For native XPS testing, select --arch x86_64, use separate program and output directories, omit --love-sysroot and use system LÖVE 11.5. Unset BLOOD_CC, set C_INCLUDE_PATH to include FreeType headers for Clang and use a native Linux toolchain. Export ORIGINALS_DIR for that architecture and run NATIVE_GAMES=ON ./omarchy-a/build.sh. With the SDL2 and SDL3 development packages, run ./omarchy-a/test-originals.sh to replay touches in all 26 game processes under offscreen Mesa. The test checks the simultaneous Right and A gamepad events, release and confirmed exit. It does not test full playthroughs or actual touch hardware.

## Build and test on the tablet

Use an Arch Linux ARM desktop with the Orchard graphics stack. See the J96 hardware results above for the tested scope. Keep the host cable attached for a host-served root filesystem. The repository contains source and a small original GBA input diagnostic. It does not include a prebuilt player or commercial games.

From the repository root, install missing dependencies for your distribution, then run the build as your normal user. If your distribution uses different package names, make sure pkg-config can find SDL2 and that the mGBA libretro core is present.

```sh
sudo pacman -S --needed base-devel cmake pkgconf libglvnd sdl2-compat freetype2 libarchive libwebp libpng libjpeg-turbo libsndfile openssl zlib ttf-jetbrains-mono libretro-mgba python
./omarchy-a/build.sh
./omarchy-a/test-install.sh
cd out/romakase-a
./romakase-a --check
./romakase-a --test-pad
```

The build runs the touch regression suite. The install test uses a temporary home directory. The check lists cores and resolves the test cartridge. Set `ROMAKASE_CORE_DIR` if `mgba_libretro.so` lives outside `/usr/lib/libretro`. The final command opens the diagnostic in mGBA. If a shared library is missing, check `ldd ./romakase-ui` and rebuild against your installed libraries. Keep the Orchard Mesa packages.

## Install for your user

From `out/romakase-a`, run `./install.sh` as your regular user. It installs into `~/.local/share/romakase-a`, links `~/.local/bin/romakase-a` and adds Pad.gba to your GBA library if absent. With Originals installed and mGBA missing, the current installer omits the diagnostic and its desktop action. It keeps existing cartridges. The desktop entry offers actions for the pad test and controller mode. Run `~/.local/bin/romakase-a` to open the library.

With a single profile the desktop opens the library by default. Tap a profile card if asked. Tap **Play** to start the selected game. In the game, tap **Menu**, tap **Quit to launcher** to focus it and tap again. In the library tap **Menu**, **System**, then **Quit launcher**. Restart still requires confirmation.

## On-screen controls

- Tokyo Night is the initial desktop colour scheme. Existing scheme choices take priority. The 4:3 landscape layout keeps the entire picture above the D-pad and between the shoulders. This trades display area for unobstructed controls. Portrait and unusually narrow or wide displays retain the overlay.
- Touch controls are on by default. Use **Hide** in a game to leave only **Pad** and **Menu** at the top. Tap **Pad** to restore the buttons. This choice lasts for that game session.
- Launch with `--hidden` to start games with the pad hidden. Use `--controller` for no overlay anywhere, or `--touch` to enable it explicitly. These flags come first. You can also set `ROMAKASE_TOUCH=1`, `hidden` or `0`.
- Slide between D-pad directions for diagonals. Hold direction with one finger and press A, B or a shoulder with another. Virtual Select and Start go straight to the game. Touch does not trigger physical controller shortcuts.
- Drag left or right across the covers to browse. Tap a cover to feature it. Tap the featured image, selected cover or **Play** to launch. Tap **Grid** for two rows per page, swipe horizontally to page, or tap the arrows next to the counter. Tap a grid cover to return to its feature view. Swipe the system heading or tap its arrows to change systems. Tap the heart to change favourites. A drag, a long hold or a second simultaneous finger cancels a tap.
- Tap **Search**, type on the keyboard and tap a result or its preview to play. Tap **Close** to dismiss search. Menu groups, settings rows, profile cards, avatars, name keys, kids lists and PIN keys respond directly. Use **Back** to leave a page and **Library** to close the menu. Profile management lets you focus a different profile before switching or editing it.
- In the pause menu, tap a slot thumbnail to select it. Tap **Save state** or **Load state** to focus that action, then tap the focused row to commit. A thumbnail alone never writes or loads a state. Swipe left or right on a focused state action to reach more slots. Tap **Resume** to continue. In core options, swipe vertically to move through the list, tap a row to cycle its value or swipe horizontally to adjust it.
- The landscape controls use a reusable 576 × 384 RGBA texture (864 KiB before driver overhead). The player creates it on first use. The bezel follows the actual game viewport. Controller-only mode skips both.
- The pad is digital and controls player one. Four-button systems use the RetroPad diamond. N64 analogue input, computer keyboards and computer mouse input do not have a dedicated touch layout.

## Cover library

Use the same filenames and folders as the upstream media scanner. For example, alongside `roms/gba/Afterglow.gba`, use `media/gba/covers/Afterglow.png` for box art and `media/gba/screenshots/Afterglow.png` for a wide backdrop. WebP, PNG, JPG and JPEG are supported. Portrait art is fitted in full. A screenshot can double as a labelled cover and missing artwork falls back to the system scene. Artwork is local and requires no scraping service. Rescan after adding games.

The shelf is the default touch view. Start directly in the grid with `ROMAKASE_LIBRARY=grid romakase-a`. Set `ROMAKASE_LIBRARY=classic` for the previous touch list. The controller-only launch still uses the upstream list. Favourites, restrictions, search, saves and play history use the existing profile and game records.

To reproduce the preview on a Linux host after building, run `./omarchy-a/preview-library.py out/preview` with Python 3 and PyYAML. The script uses existing game metadata, scenes and screenshots under games/ and games-b2d/. It creates temporary, non-playable entries, invokes the compiled screenshot mode and removes the temporary home. This is a UI test only. The temporary entries stay outside the archive. The optional Originals build supplies real programs instead.

## Tracking upstream

The shared branch keeps normal Git ancestry. From a clean local checkout of the Orchard branch, fetch and test the proposed combination before deciding whether to integrate it. This check uses committed files only and does not move the branch or update the index.

```sh
git fetch --no-tags https://github.com/bjarneo/romakase.git refs/heads/main:refs/remotes/upstream/main
./omarchy-a/check-upstream.sh upstream/main
```

For a full review, make a disposable branch from the Orchard tip and merge the fetched ref there. Run the build, cover size test, launcher checks, installer test and SDL journeys on the result. Keep shared history intact when bringing an approved merge back. Avoid rebasing the published PR.

- The layout and touch rendering live in `cover_shelf.hpp` and `ui_shelf.cpp`. The shared launcher still owns selection and launch policy. The scanner indexes alternate box art without replacing its normal screenshot choice.
- The image dimension patch and `scripts/test-cover-size.sh` are a standalone change. Apply that commit to a fresh branch based on upstream for an independent review. The shelf also depends on the earlier touch integration, so its commit alone is not a standalone port.
- The integration check detects textual conflicts. Compare the classic and shelf views and exercise the real launcher after each update for behavioural regressions.

## Games and saves

The default data root is `~/.local/share/romakase`. Set `XDG_DATA_HOME` or override `ROMAKASE_USERDATA` to relocate it. Use your own dumps or homebrew. Restart or choose Rescan after copying files. The bundled diagnostic tests GBA controls. Minimal synthetic cartridge probes do not establish compatibility with retail games.

| ROM folder | Core package to look for |
| --- | --- |
| roms/gb, roms/gbc, roms/gba | libretro-mgba |
| roms/nes | libretro-nestopia |
| roms/snes | libretro-snes9x |
| roms/megadrive | libretro-genesis-plus-gx |

Saves, states, screenshots and BIOS files have their own subdirectories in the data root. Configuration lives in `system/romakase.conf`. The launcher inherits Romakase's handheld defaults including sharp scaling, GBA fit and a 64 ms audio buffer target. The OS updater, network, remote access and power controls are omitted. No background music is packaged.

## A8 performance and core selection

The 2048 × 1536 output occupies 12 MiB per RGBA8 surface. Three such surfaces cost 36 MiB before compositor buffers. A single complete write at 60 Hz is 720 MiB/s of logical pixel traffic. These are dimensions and arithmetic, not measured RAM or bus usage. A 240 × 160 RGBA8 frame is only 150 KiB. Profile scaling, blending and the compositor alongside core CPU use. Keep sharp scaling, no rewind and zero run-ahead for first tests. The 64 ms audio target needs a game with sound.

Each 1536 × 1024 scene used to stay pinned at 6 MiB. On desktop the scene decode now tops out at 1152 × 768 (3.375 MiB) for that aspect ratio. The texture cache targets 48 MiB and trims unpinned artwork to six when possible. Current-frame textures can temporarily exceed the target. At 4:3 the grid requests eight cards at rest. Thumbnails use a 1024-pixel long edge cap before upload. A capped PNG decode or a JPEG after its initial decoder reduction that would exceed 16 megapixels falls back to system artwork. Font atlases, decode buffers, large user PNGs, emulator memory, save-state scratch and the waiting launcher are separate. Check both processes and system MemAvailable on the device. Avoid enabling heavy filters or extra emulation frames until measured.

| System | First choice | What to compare on the tablet |
| --- | --- | --- |
| GBA | [mGBA](https://docs.libretro.com/library/mgba/) | This is the tested diagnostic path. Check a real game with sound and restore after relaunch. |
| GB and GBC | mGBA for the single-core install | Compare [Gambatte](https://docs.libretro.com/library/gambatte/). It accepted both tiny logo-free test cartridges on the host. The tested mGBA build rejected those minimal headers. This is inconclusive for normal cartridges. |
| NES | [Nestopia](https://docs.libretro.com/library/nestopia/) | The default cycle-accurate core accepted a synthetic NROM loop. Test scrolling and audio with filters off. |
| SNES | [Snes9x](https://docs.libretro.com/library/snes9x/) | Try [Snes9x 2005](https://docs.libretro.com/library/snes9x_2005/) only for measured slowdowns. It sacrifices accuracy. Include a demanding enhancement-chip game. |
| Mega Drive | [Genesis Plus GX](https://docs.libretro.com/library/genesis_plus_gx/) | Compare [PicoDrive](https://docs.libretro.com/library/picodrive/), designed with ARM handhelds in mind, if pacing falls short. |

No cores or proprietary firmware ship in this archive. SNES and Mega Drive have no playback results here. Use a separate temporary data directory for each core. For example, use `ROMAKASE_USERDATA="$(mktemp -d)" ./romakase-a --play --system gbc --rom "$HOME/test.gbc" --core gambatte` with your own file. Keep saved states with their original core and version.

## Reproduce the package

On an ARM64 development system, run the native build above and then `./omarchy-a/package-arm64.sh`. For a Debian 13 cross host use GCC 14 for aarch64-linux-gnu, CMake, pkg-config, make, binutils, qemu-user, GNU tar and gzip. Use a complete ARM64 Debian 13 sysroot (including the /lib link, dynamic loader and dependencies). Install these packages **in that development sysroot** from the same distribution snapshot.

```text
libc6-dev linux-libc-dev libstdc++6 libsdl2-dev libgles-dev libgl-dev
libfreetype-dev libarchive-dev libwebp-dev libpng-dev libjpeg62-turbo-dev
libsndfile1-dev libssl-dev zlib1g-dev
```

From the repository root, point to the root and optionally to the unmodified JetBrains Mono 2.304 font directory containing the Regular, Medium and Bold TTFs. Omit the font variable to rely on system fonts.

```sh
export ARM64_SYSROOT=/path/to/debian-arm64
export JETBRAINS_MONO_DIR=/usr/share/fonts/truetype/jetbrains-mono
CXX_AARCH64=aarch64-linux-gnu-g++-14 JOBS=4 ./omarchy-a/cross-arm64.sh
(cd out && sha256sum -c romakase-a-arm64.tar.gz.sha256)
```

The cross build links libjpeg-turbo statically to avoid a dependency on Debian's libjpeg.so.62. The other dependencies stay dynamic. The packager checks both ELF headers, writes an internal file manifest, normalises timestamps, order and ownership, and emits the archive and checksum in out/. Repackaging the same inputs is deterministic. Compiler and library versions can change the binaries. Start with a fresh build directory when changing sysroots.

## Development

The desktop build skips the SDL3 b2d overlay. Standard RomakaseOS builds still include it. The desktop build uses one compile job by default to limit memory pressure. Increase `JOBS` on a build host. To stage an existing cross build, run `omarchy-a/stage.sh BUILD_DIR OUTPUT_DIR` with paths relative to the repository root or absolute paths.

The silent homebrew GBA diagnostic is included with its ARM7 source. Rebuild with GNU Arm Embedded binutils from the repository root.

```sh
arm-none-eabi-as -o /tmp/romakase-pad.o omarchy-a/pad-test.s
arm-none-eabi-objcopy -O binary /tmp/romakase-pad.o /tmp/romakase-pad.gba
cmp /tmp/romakase-pad.gba omarchy-a/Pad.gba
```

For an offscreen smoke test, run from the staged directory with SDL offscreen support and Mesa software rendering available.

```sh
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ROMAKASE_PLAY_HEADLESS=1 \
  ROMAKASE_PLAY_FRAMES=20 ROMAKASE_PLAY_HUD_SHOT=pad.png \
  ./romakase-a --test-pad --size 1024x768
```

For the full-resolution software test on a native Linux development host with Mesa offscreen rendering, run `./omarchy-a/test-play.sh` from the repository root. It uses temporary data, renders 60 frames, saves and reloads a slot, and checks both PNG sizes. `./omarchy-a/test-journey.sh` uses a temporary SDL test shim, a clean home and simulated touches to favourite Pad, search, launch, open core options, select the second slot, save, load and exit. A second journey browses 12 copies of the diagnostic, swipes to page two and checks that the tenth cartridge owns the saved state. It requires GNU timeout, pkg-config, the C++ compiler and a working SDL2 offscreen backend. Run `./scripts/test-kids.sh` for launcher and profile regressions.

## Hardware acceptance

1. In landscape, hold up-right and A. Three symbols in the middle should turn green simultaneously. Release one finger at a time. Check L, R, S (Select) and T (Start). The cartridge is silent.
2. Rotate the device and switch away while holding a direction. Return and check for stuck buttons. Try Hide, Pad, Menu, save, load and quit.
3. Confirm `ROMAKASE_DEBUG=1 ./romakase-a --test-pad` opens an accelerated GLES context on the device. Test a game with audio for frame pacing and speaker output. Test a Bluetooth controller separately. QEMU software rendering cannot establish any of these hardware results.
4. To remove the default installation, remove the app directory, the command symlink, `~/.local/share/applications/romakase-a.desktop` and `~/.local/share/icons/hicolor/256x256/apps/romakase-a.png`. Keep your data root for saves.
