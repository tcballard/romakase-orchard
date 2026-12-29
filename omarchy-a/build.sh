#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
targets=(romakase-ui touch-test)
if [[ ${NATIVE_GAMES:-OFF} == ON ]]; then targets+=(b2d-window love-window); fi
cmake -S packages/romakase-ui -B work/omarchy-a -DCMAKE_BUILD_TYPE=MinSizeRel -DROMAKASE_TOUCH_TESTS=ON -DROMAKASE_B2D_WINDOW="${NATIVE_GAMES:-OFF}" -DROMAKASE_NATIVE_TOUCH="${NATIVE_GAMES:-OFF}"
cmake --build work/omarchy-a --parallel "${JOBS:-1}" --target "${targets[@]}"
ctest --test-dir work/omarchy-a --output-on-failure
omarchy-a/stage.sh
echo 'Built out/romakase-a. Run out/romakase-a/install.sh to add the desktop entries.'
