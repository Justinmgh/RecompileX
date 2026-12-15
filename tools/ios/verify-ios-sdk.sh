#!/usr/bin/env bash
set -euo pipefail

sdk_path=${IOS_SDK_PATH:-$(xcrun --sdk iphoneos --show-sdk-path)}
sdk_path=$(cd "$sdk_path" && pwd -P)
case "$sdk_path" in
    */iPhoneOS*.sdk) ;;
    *) echo "expected an iPhoneOS SDK, got: $sdk_path" >&2; exit 1 ;;
esac
case "$sdk_path" in
    *MacOSX*|*MacCatalyst*|*Simulator*) echo "unsupported Apple SDK: $sdk_path" >&2; exit 1 ;;
esac

target=arm64-apple-ios${IOS_DEPLOYMENT_TARGET:-18.0}
clang=$(xcrun --find clang)
for language in c c++ objective-c objective-c++; do
    command="$($clang -target "$target" -isysroot "$sdk_path" -### -fsyntax-only -x "$language" /dev/null 2>&1)"
    if [[ "$command" == *macabi* || "$command" == *-simulator* || "$command" != *"$target"* ]]; then
        echo "clang selected a non-device target for $language: $command" >&2
        exit 1
    fi
done

if ! printf '#import <UIKit/UIKit.h>\nint main(void) { return UIApplication.sharedApplication ? 0 : 0; }\n' |
    "$clang" -target "$target" -isysroot "$sdk_path" -x objective-c -fsyntax-only -; then
    echo "UIKit is unavailable in the selected iPhoneOS SDK" >&2
    exit 1
fi

export IOS_SDK_PATH="$sdk_path"
export IOS_TARGET_TRIPLE="$target"
printf 'IOS_SDK_PATH=%s\n' "$sdk_path"
printf 'IOS_TARGET_TRIPLE=%s\n' "$target"
printf 'iPhoneOS SDK version: %s\n' "$(xcrun --sdk iphoneos --show-sdk-version)"
