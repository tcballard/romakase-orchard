#!/usr/bin/env bash
# Debian multiarch sysroot on an x86_64 Linux host. No downloads or device access.
set -euo pipefail
cd "$(dirname "$0")/.."
root=$(realpath "${ARM64_SYSROOT:?Set ARM64_SYSROOT to the ARM64 development root}")
lib=$root/usr/lib/aarch64-linux-gnu
build=work/omarchy-a-cross
export PKG_CONFIG_SYSROOT_DIR=$root
export PKG_CONFIG_LIBDIR=$lib/pkgconfig:$root/usr/share/pkgconfig
unset PKG_CONFIG_PATH
export QEMU_LD_PREFIX=$root
export JPEG_NOTICE=$root/usr/share/doc/libjpeg62-turbo-dev/copyright
test -s "$lib/libjpeg.a" && test -s "$JPEG_NOTICE" || { echo 'Need ARM64 libjpeg62-turbo-dev' >&2; exit 1; }
compiler=$(command -v "${CXX_AARCH64:-aarch64-linux-gnu-g++}")
emulator=$(command -v qemu-aarch64)
targets=(romakase-ui touch-test)
if [[ ${NATIVE_GAMES:-OFF} == ON ]]; then targets+=(b2d-window love-window); fi
cmake -S packages/romakase-ui -B "$build" \
    -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 -DCMAKE_SYSROOT="$root" \
    -DCMAKE_CXX_COMPILER="$compiler" -DCMAKE_CROSSCOMPILING_EMULATOR="$emulator" \
    -Dpkgcfg_lib_JPEG_jpeg="$lib/libjpeg.a" -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DROMAKASE_TOUCH_TESTS=ON -DROMAKASE_B2D_WINDOW="${NATIVE_GAMES:-OFF}" -DROMAKASE_NATIVE_TOUCH="${NATIVE_GAMES:-OFF}"
cmake --build "$build" --parallel "${JOBS:-2}" --target "${targets[@]}"
ctest --test-dir "$build" --output-on-failure
omarchy-a/package-arm64.sh "$build"
