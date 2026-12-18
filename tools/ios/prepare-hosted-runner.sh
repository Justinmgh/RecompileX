#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 1 ]; then
    echo "usage: $0 <runner-label>" >&2
    exit 2
fi

: "${GITHUB_OUTPUT:?GITHUB_OUTPUT is required}"
: "${GITHUB_ENV:?GITHUB_ENV is required}"

runner=$1
case "$runner" in
    macos-15|macos-26) expected_arch=arm64 ;;
    macos-15-intel|macos-26-intel) expected_arch=x86_64 ;;
    *) echo "unsupported hosted macOS runner: $runner" >&2; exit 2 ;;
esac

host_arch=$(uname -m)
case "$host_arch" in
    arm64|aarch64) host_arch=arm64 ;;
    x86_64|amd64) host_arch=x86_64 ;;
    *) echo "unsupported host architecture: $host_arch" >&2; exit 1 ;;
esac

if [ "$host_arch" != "$expected_arch" ]; then
    echo "runner $runner resolved to $host_arch; expected $expected_arch" >&2
    exit 1
fi

developer_dir=$(xcode-select -p)
if [ ! -d "$developer_dir/Platforms/iPhoneOS.platform" ]; then
    fallback=/Applications/Xcode.app/Contents/Developer
    if [ ! -d "$fallback/Platforms/iPhoneOS.platform" ]; then
        echo "selected developer directory has no iPhoneOS SDK: $developer_dir" >&2
        exit 1
    fi
    sudo xcode-select --switch "$fallback"
    developer_dir=$fallback
fi

xcode_info=$(DEVELOPER_DIR="$developer_dir" xcodebuild -version)
xcode_version=$(printf '%s\n' "$xcode_info" | awk '$1 == "Xcode" { print $2; exit }')
xcode_build=$(printf '%s\n' "$xcode_info" | awk '$1 == "Build" && $2 == "version" { print $3; exit }')
ios_sdk=$(DEVELOPER_DIR="$developer_dir" xcrun --sdk iphoneos --show-sdk-version)
ios_sdk_path=$(DEVELOPER_DIR="$developer_dir" xcrun --sdk iphoneos --show-sdk-path)
clang_path=$(DEVELOPER_DIR="$developer_dir" xcrun --find clang)
clang_version=$("$clang_path" --version | sed -n '1p')
cmake_version=$(cmake --version | sed -n '1p')
if ! brew_versions=$(brew list --versions ninja ccache pkg-config); then
    echo "Homebrew lacks ninja, ccache or pkg-config; install them before this step" >&2
    exit 1
fi
host_os=$(sw_vers -productVersion)
host_build=$(sw_vers -buildVersion)

for value in "$xcode_version" "$xcode_build" "$ios_sdk" "$ios_sdk_path" "$clang_version" "$cmake_version" "$brew_versions" "$host_os" "$host_build"; do
    if [ -z "$value" ]; then
        echo "could not identify the selected Xcode toolchain" >&2
        exit 1
    fi
done

toolchain=$(printf '%s\n' "$runner" "$host_arch" "$host_os" "$host_build" "$xcode_version" "$xcode_build" "$ios_sdk" "$ios_sdk_path" "$clang_version" "$cmake_version" "$brew_versions" arm64 18.0 | shasum -a 256 | awk '{ print $1 }')

printf 'runner=%s\n' "$runner" >> "$GITHUB_OUTPUT"
printf 'host_arch=%s\n' "$host_arch" >> "$GITHUB_OUTPUT"
printf 'host_os=%s\n' "$host_os" >> "$GITHUB_OUTPUT"
printf 'host_build=%s\n' "$host_build" >> "$GITHUB_OUTPUT"
printf 'xcode=%s\n' "$xcode_version" >> "$GITHUB_OUTPUT"
printf 'xcode_build=%s\n' "$xcode_build" >> "$GITHUB_OUTPUT"
printf 'ios_sdk=%s\n' "$ios_sdk" >> "$GITHUB_OUTPUT"
printf 'clang=%s\n' "$clang_version" >> "$GITHUB_OUTPUT"
printf 'cmake=%s\n' "$cmake_version" >> "$GITHUB_OUTPUT"
printf 'brew=%s\n' "$(printf '%s\n' "$brew_versions" | tr '\n' ' ')" >> "$GITHUB_OUTPUT"
printf 'target_arch=arm64\n' >> "$GITHUB_OUTPUT"
printf 'toolchain=%s\n' "$toolchain" >> "$GITHUB_OUTPUT"
printf 'DEVELOPER_DIR=%s\n' "$developer_dir" >> "$GITHUB_ENV"
printf 'IOS_TARGET_ARCH=arm64\n' >> "$GITHUB_ENV"
printf 'IOS_DEPLOYMENT_TARGET=18.0\n' >> "$GITHUB_ENV"

printf 'Selected runner: %s (%s)\n' "$runner" "$host_arch"
printf '%s\n' "$xcode_info"
printf 'iPhoneOS SDK: %s (%s)\n' "$ios_sdk" "$ios_sdk_path"
printf 'Clang: %s\n' "$clang_version"
printf 'CMake: %s\n' "$cmake_version"
printf 'Homebrew build tools: %s\n' "$(printf '%s\n' "$brew_versions" | tr '\n' ' ')"
printf 'iOS target: arm64, deployment 18.0\n'
