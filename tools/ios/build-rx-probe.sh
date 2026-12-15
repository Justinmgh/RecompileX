#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(cd -- "$script_dir/../.." && pwd)
build_dir="$repo_root/build-rx-probe"
target_arch=${IOS_TARGET_ARCH:-arm64}
deployment_target=${IOS_DEPLOYMENT_TARGET:-18.0}
host_arch=$(uname -m)

case "$host_arch" in
    arm64|aarch64|x86_64|amd64) ;;
    *) echo "unsupported macOS host architecture: $host_arch" >&2; exit 1 ;;
esac

if [ "$target_arch" != arm64 ] || [ "$deployment_target" != 18.0 ]; then
    echo "RxProbe requires the fixed iOS arm64, deployment target 18.0" >&2
    exit 1
fi

for tool in cmake xcodebuild xcrun; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "required build tool is missing: $tool" >&2
        exit 1
    fi
done

developer_dir=${DEVELOPER_DIR:-$(xcode-select -p)}
if [ ! -d "$developer_dir/Platforms/iPhoneOS.platform" ]; then
    echo "selected Xcode has no iPhoneOS platform: $developer_dir" >&2
    exit 1
fi
export DEVELOPER_DIR="$developer_dir"

ipa_path=${1:-"$repo_root/RxProbe-unsigned.ipa"}
case "$ipa_path" in
    /*) ;;
    *) ipa_path="$(pwd)/$ipa_path" ;;
esac
mkdir -p "$(dirname -- "$ipa_path")"
rm -f "$ipa_path"

printf 'Build host architecture: %s\n' "$host_arch"
printf 'iOS target architecture: %s\n' "$target_arch"
printf 'iOS deployment target: %s\n' "$deployment_target"
printf 'Xcode developer directory: %s\n' "$DEVELOPER_DIR"
xcodebuild -version
printf 'iPhoneOS SDK: %s\n' "$(xcrun --sdk iphoneos --show-sdk-version)"

cmake -S "$repo_root/tools/ios/probe" -B "$build_dir" -G Xcode \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DCMAKE_OSX_ARCHITECTURES="$target_arch" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$deployment_target" \
    -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO

xcodebuild -project "$build_dir/RxProbe.xcodeproj" \
    -scheme RxProbe -configuration Release \
    -sdk iphoneos -destination 'generic/platform=iOS' \
    CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY= \
    build

app="$build_dir/Release-iphoneos/RxProbe.app"
test -f "$app/Info.plist"
test -x "$app/RxProbe"
test ! -e "$app/_CodeSignature"
test ! -e "$app/embedded.mobileprovision"
xcrun lipo "$app/RxProbe" -verify_arch arm64
reference="$app/Frameworks/RxReference.framework/RxReference"
xcrun lipo "$reference" -verify_arch arm64
xcrun nm -gUj "$reference" | grep -Fx _rx_probe_reference
/usr/libexec/PlistBuddy -c 'Print :UIApplicationSceneManifest' "$app/Info.plist"
/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$app/Info.plist" | grep -Fx RxProbe

package_dir=$(mktemp -d "${TMPDIR:-/tmp}/rxprobe-unsigned.XXXXXX")
trap 'rm -rf "$package_dir"' EXIT
mkdir -p "$package_dir/Payload"
ditto "$app" "$package_dir/Payload/RxProbe.app"
(cd "$package_dir" && zip -qry "$ipa_path" Payload)
unzip -t "$ipa_path"
bash "$script_dir/package-unsigned-ipa.sh" "$ipa_path"
