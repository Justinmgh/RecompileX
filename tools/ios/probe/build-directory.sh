#!/usr/bin/env bash
set -euo pipefail

prepare_rxprobe_build_directory() {
    local directory=${1:?RxProbe build directory is required}
    mkdir -p -- "$directory"
    if [ ! -d "$directory" ] || [ -L "$directory" ]; then
        echo "RxProbe build path is not a regular directory: $directory" >&2
        return 1
    fi
}
