#!/usr/bin/env bash
set -euo pipefail

destination=${1:?usage: fetch-moltenvk.sh <directory> [tag]}
tag=${2:-v1.4.2}
mkdir -p "$destination"
archive="$destination/MoltenVK-ios.tar"
url="https://github.com/KhronosGroup/MoltenVK/releases/download/$tag/MoltenVK-ios.tar"

if command -v gh >/dev/null 2>&1 && [ -n "${GH_TOKEN:-}" ]; then
    gh release download "$tag" --repo KhronosGroup/MoltenVK --pattern MoltenVK-ios.tar --dir "$destination"
else
    curl --fail --location --retry 3 --silent --show-error "$url" --output "$archive"
fi

tar -xf "$archive" -C "$destination"
dylib=$(find "$destination" -name libMoltenVK.dylib -path '*iOS*' ! -path '*imulator*' | head -n 1)
if [ -z "$dylib" ]; then
    dylib=$(find "$destination" -path '*dynamic*' -path '*ios-arm64/MoltenVK.framework/MoltenVK' | head -n 1)
fi
if [ -z "$dylib" ]; then
    tar -tf "$archive" | head -n 200
    echo "the MoltenVK iOS archive contains no device library" >&2
    exit 1
fi

lipo -info "$dylib" >&2
vtool -show-build "$dylib" | grep -i platform >&2
printf '%s\n' "$dylib"
