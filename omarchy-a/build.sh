#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S packages/romakase-ui -B work/omarchy-a -DCMAKE_BUILD_TYPE=MinSizeRel -DROMAKASE_TOUCH_TESTS=ON -DROMAKASE_B2D_WINDOW=OFF
cmake --build work/omarchy-a --parallel "${JOBS:-1}" --target romakase-ui touch-test
ctest --test-dir work/omarchy-a --output-on-failure
omarchy-a/stage.sh
echo 'Built out/romakase-a. Run out/romakase-a/install.sh to add the desktop entries.'
