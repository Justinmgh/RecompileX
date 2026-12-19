#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
bash tools/ios/verify-codemagic-build-context.sh
bash tools/ios/verify-ios-sdk.sh
export IOS_SDK_PATH=$(xcrun --sdk iphoneos --show-sdk-path)
export IOS_SDK_VERSION=$(xcrun --sdk iphoneos --show-sdk-version)
export IOS_TARGET_TRIPLE="arm64-apple-ios${IOS_DEPLOYMENT_TARGET:-18.0}"

jobs=${IOS_BUILD_JOBS:-3}
if ! [[ "$jobs" =~ ^[1-9][0-9]*$ ]]; then
    echo "IOS_BUILD_JOBS must be a positive integer: $jobs" >&2
    exit 2
fi

case "${IOS_BUILD_TARGET:-all}" in
    all) cmake_target=libs; manifest_mode=all; skip_ffmpeg=OFF; build_dir=build-ios ;;
    libSceAgcDriver) cmake_target=libs_libSceAgcDriver; manifest_mode=libSceAgcDriver; skip_ffmpeg=ON; build_dir=build-ios-agc-targeted ;;
    libc) cmake_target=libs_libc; manifest_mode=libc; skip_ffmpeg=ON; build_dir=build-ios-libc-targeted ;;
    libSceNpManager) cmake_target=libs_libSceNpManager; manifest_mode=libSceNpManager; skip_ffmpeg=ON; build_dir=build-ios-npmanager-targeted ;;
    *) echo "IOS_BUILD_TARGET must be all, libSceAgcDriver, libc or libSceNpManager" >&2; exit 2 ;;
esac

rm -f ios-build-manifest.json ios-build-summary.md
git submodule update --init --recursive
python3 tools/ios/verify-ios-build-provenance.py

cache_root="$HOME/Library/Caches/recompilex/codemagic/ios-libs/arm64-xcode-26.6"
mkdir -p "$cache_root"
export CCACHE_DIR="$cache_root/ccache"
export CCACHE_MAXSIZE=${CCACHE_MAXSIZE:-3G}
export CCACHE_COMPILERCHECK=content
ccache --max-size "$CCACHE_MAXSIZE"

host_tools=$(mktemp -d "${TMPDIR:-/tmp}/recompilex-host-tools.XXXXXX")
trap 'rm -rf "$host_tools"' EXIT
IOS_BUILD_JOBS="$jobs" bash tools/ios/build-host-tools.sh "$host_tools"

if [ "$skip_ffmpeg" = "OFF" ]; then
    ffmpeg_dir="$cache_root/ffmpeg-ios"
    ffmpeg_work="$cache_root/ffmpeg-work"
    ffmpeg_commit=$(git -C 3rdparty/ffmpeg-core rev-parse HEAD)
    clang_path=$(xcrun --find clang)
    clang_version=$("$clang_path" --version | sed -n '1p')
    xcode_info=$(xcodebuild -version)
    ios_sdk=$(xcrun --sdk iphoneos --show-sdk-version)
    cmake_version=$(cmake --version | sed -n '1p')
    ffmpeg_inputs=$(shasum -a 256 3rdparty/ffmpeg-core/ffmpeg.patch tools/ios/build-ffmpeg.sh tools/ios/triplets/arm64-ios-release.cmake 3rdparty/ffmpeg-core/scripts/package.py | shasum -a 256 | awk '{ print $1 }')
    ffmpeg_key=$(printf '%s\n' "$ffmpeg_commit" "$ffmpeg_inputs" "$xcode_info" "$ios_sdk" "$IOS_SDK_PATH" "$IOS_TARGET_TRIPLE" "$clang_version" "$cmake_version" arm64 | shasum -a 256 | awk '{ print $1 }')
    ffmpeg_marker="$ffmpeg_dir/.codemagic-cache-key"

    if [ ! -f "$ffmpeg_marker" ] || [ "$(cat "$ffmpeg_marker")" != "$ffmpeg_key" ] || [ ! -f "$ffmpeg_dir/include/libavcodec/avcodec.h" ] || [ ! -f "$ffmpeg_dir/lib/libavcodec.a" ]; then
        rm -rf "$ffmpeg_dir"
        bash tools/ios/build-ffmpeg.sh "$ffmpeg_dir" "$ffmpeg_work"
        printf '%s\n' "$ffmpeg_key" > "$ffmpeg_marker"
    fi
fi

if [ "$skip_ffmpeg" = "ON" ]; then
    rm -rf "$build_dir"
fi
configure_args=(
    -DCMAKE_SYSTEM_NAME=iOS
    -DCMAKE_OSX_SYSROOT="$IOS_SDK_PATH"
    -DCMAKE_OSX_ARCHITECTURES="$IOS_TARGET_ARCH"
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$IOS_DEPLOYMENT_TARGET"
    -DCMAKE_BUILD_TYPE=Release
    -DBUILD_TESTING=OFF
    -DCMAKE_C_COMPILER_LAUNCHER=ccache
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
    -DANYPS5_HOST_TOOLS_DIR="$host_tools"
    -DANYPS5_SKIP_FFMPEG="$skip_ffmpeg"
)
if [ "$skip_ffmpeg" = "ON" ]; then
    configure_args+=("-DANYPS5_TARGETED_LIBRARY=$manifest_mode")
else
    configure_args+=(-DFFMPEG_PREBUILT_DIR="$ffmpeg_dir")
fi
cmake -S . -B "$build_dir" -G Ninja "${configure_args[@]}" \
    2>&1 | tee configure.log

cmake --build "$build_dir" --target "$cmake_target" --parallel "$jobs" 2>&1 | tee build.log
ccache --show-stats
python3 tools/ios/summarize_build.py build.log --built "$build_dir/core/libs/libs" --root "$root" > ios-build-summary.md
python3 tools/ios/write-ios-library-manifest.py --mode "$manifest_mode" --build "$build_dir" --output ios-build-manifest.json
