#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"

jobs=${IOS_BUILD_JOBS:-3}
if ! [[ "$jobs" =~ ^[1-9][0-9]*$ ]]; then
    echo "IOS_BUILD_JOBS must be a positive integer: $jobs" >&2
    exit 2
fi

output=${1:-"$root/RxPlayer-unsigned.ipa"}
moltenvk_dir=${MOLTENVK_DIR:-"${TMPDIR:-/tmp}/recompilex-moltenvk"}
tag=${MOLTENVK_TAG:-v1.4.2}
moltenvk=$(bash tools/ios/fetch-moltenvk.sh "$moltenvk_dir" "$tag" | tail -n 1)
cmake --build build-ios --target rx_player rx_runtime --parallel "$jobs" 2>&1 | tee player-build.log
bash tools/ios/package-player.sh build-ios "$moltenvk" "$output"
