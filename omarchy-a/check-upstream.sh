#!/usr/bin/env bash
# Check committed changes only. No fetch, checkout, index update or branch move.
set -euo pipefail
cd "$(dirname "$0")/.."
up=$(git rev-parse --verify --end-of-options "${1:-upstream/main}^{commit}")
port=$(git rev-parse --verify --end-of-options "${2:-HEAD}^{commit}")
echo "Checking $port against $up"
git log --oneline "$port..$up" --max-count=15
if ! result=$(git merge-tree --write-tree "$port" "$up"); then
    printf '%s\n' "$result" >&2
    exit 1
fi
tree=${result%%$'\n'*}
git diff --check "$up" "$tree"
echo "Clean integration tree $tree"
