# Romakase for Omarchy A

This is an experimental user-space port for an iPad mini 4 Wi-Fi (J96, A1538) already running Omarchy A. Launch it from the desktop and quit back to the desktop. Use the existing Orchard graphics, audio and input drivers. No flashing, repartitioning, boot changes, extra compositor or device services are involved. The upstream PC and H700 images are unsuitable for the iPad.

## Build and test on the tablet

Use an Arch Linux ARM desktop with the Orchard graphics stack. Hardware validation is pending. Keep the host cable attached for a host-served root filesystem. The repository contains source and a small original GBA input diagnostic. It does not include a prebuilt player or commercial games.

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

From `out/romakase-a`, run `./install.sh` as your regular user. It installs into `~/.local/share/romakase-a`, links `~/.local/bin/romakase-a` and adds Pad.gba to your GBA library if absent. The desktop entry offers actions for the pad test and controller mode. Run `~/.local/bin/romakase-a` to open the library.

Use left and right to choose Game Boy Advance, up and down to select Pad, then **OK** to play. In the game, tap **Menu**, choose **Quit to launcher** and tap **OK**. In the library, tap **Menu**, **Up** to reach System, **OK** to enter it and **OK** on Quit launcher.

## On-screen controls

- Touch controls are on by default. Use **Hide** in a game to leave only **Pad** and **Menu** at the top. Tap **Pad** to restore the buttons. This choice lasts for that game session.
- Launch with `--hidden` to start games with the pad hidden. Use `--controller` for no overlay anywhere, or `--touch` to enable it explicitly. These flags come first. You can also set `ROMAKASE_TOUCH=1`, `hidden` or `0`.
- Slide between D-pad directions for diagonals. Hold direction with one finger and press A, B or a shoulder with another. Virtual Select and Start go straight to the game. Touch does not trigger physical controller shortcuts.
- The library strip provides direction keys, X (search), Y (favourite in a list), Menu, Back and OK. Hold directions to repeat. The pause strip has page keys and Play. Use the strip to move the selection. Cover art and menu rows are not direct touch targets.
- The pad is digital and controls player one. Four-button systems use the RetroPad diamond. N64 analogue input, computer keyboards and external LÖVE or b2d games do not have a dedicated touch layout.

## Games and saves

The default data root is `~/.local/share/romakase`. Set `XDG_DATA_HOME` or override `ROMAKASE_USERDATA` to relocate it. Use your own dumps or homebrew. Restart or choose Rescan after copying files. Only the bundled input diagnostic has been tested in emulation.

| ROM folder | Arch Linux ARM package |
| --- | --- |
| roms/gb, roms/gbc, roms/gba | libretro-mgba |
| roms/nes | libretro-nestopia |
| roms/snes | libretro-snes9x |
| roms/megadrive | libretro-genesis-plus-gx |

Saves, states, screenshots and BIOS files have their own subdirectories in the data root. Configuration lives in `system/romakase.conf`. The launcher inherits Romakase's handheld defaults including sharp scaling, GBA fit and a 64 ms audio buffer target. The OS updater, network, remote access and power controls are omitted. No background music is packaged.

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

## Hardware acceptance

1. In landscape, hold up-right and A. Three symbols in the middle should turn green simultaneously. Release one finger at a time. Check L, R, S (Select) and T (Start). The cartridge is silent.
2. Rotate the device and switch away while holding a direction. Return and check for stuck buttons. Try Hide, Pad, Menu, save, load and quit.
3. Confirm `ROMAKASE_DEBUG=1 ./romakase-a --test-pad` opens an accelerated GLES context on the device. Test a game with audio for frame pacing and speaker output. Test a Bluetooth controller separately. QEMU software rendering cannot establish any of these hardware results.
4. To remove the default installation, remove the app directory, the command symlink, `~/.local/share/applications/romakase-a.desktop` and `~/.local/share/icons/hicolor/256x256/apps/romakase-a.png`. Keep your data root for saves.
