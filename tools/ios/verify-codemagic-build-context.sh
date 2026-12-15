#!/usr/bin/env bash
set -euo pipefail

repo_slug=$(printf '%s' "${CM_REPO_SLUG:-}" | tr '[:upper:]/' '[:lower:]_')
if [ "$repo_slug" != "icbto09_recompilex" ]; then
    echo "Codemagic builds are restricted to icbto09/RecompileX" >&2
    exit 1
fi

if [ "${CM_TRIGGER_SOURCE:-}" != api ]; then
    echo "Codemagic builds must be started manually from the dashboard" >&2
    exit 1
fi

if [ "${CM_BRANCH:-}" != main ] || [ -n "${CM_TAG:-}" ] || [ "${CM_PULL_REQUEST:-false}" = true ]; then
    echo "Codemagic builds are restricted to manual builds of main" >&2
    exit 1
fi

if [ "$(uname -s)" != Darwin ] || [ "$(uname -m)" != arm64 ]; then
    echo "Codemagic builds require the Apple Silicon M2 host architecture" >&2
    exit 1
fi

if [ "${IOS_TARGET_ARCH:-arm64}" != arm64 ] || [ "${IOS_DEPLOYMENT_TARGET:-18.0}" != 18.0 ]; then
    echo "Codemagic builds require the iOS arm64 target with deployment target 18.0" >&2
    exit 1
fi

if [ -z "${CM_COMMIT:-}" ] || [ "$(git rev-parse HEAD)" != "$CM_COMMIT" ]; then
    echo "Codemagic checkout does not match the selected build commit" >&2
    exit 1
fi

GIT_TERMINAL_PROMPT=0 git fetch --no-tags origin +refs/heads/main:refs/remotes/origin/codemagic-main
trusted_commit=$(git rev-parse refs/remotes/origin/codemagic-main)
if [ "$CM_COMMIT" != "$trusted_commit" ]; then
    echo "Select the current published main revision in Codemagic" >&2
    exit 1
fi

developer_dir=$(xcode-select -p)
if [ ! -d "$developer_dir/Platforms/iPhoneOS.platform" ]; then
    echo "Selected Xcode has no iPhoneOS platform: $developer_dir" >&2
    exit 1
fi

xcode_version=$(xcodebuild -version | awk '$1 == "Xcode" { print $2; exit }')
if [ "$xcode_version" != 26.6 ]; then
    echo "Codemagic selected Xcode $xcode_version; expected stable Xcode 26.6" >&2
    exit 1
fi

printf 'Trusted repository revision: %s\n' "$CM_COMMIT"
printf 'Build source: %s; branch: %s; host: %s; Xcode: %s\n' "$CM_TRIGGER_SOURCE" "$CM_BRANCH" "$(uname -m)" "$xcode_version"
printf 'iPhoneOS SDK: %s\n' "$(xcrun --sdk iphoneos --show-sdk-version)"
