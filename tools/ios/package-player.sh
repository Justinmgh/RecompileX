#!/bin/bash
set -euo pipefail

script_dir=$(cd "$(dirname "$0")" && pwd)
build="$1"
moltenvk="$2"
mkdir -p "$(dirname "$3")"
output="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"

app="$build/core/recompiler/RxPlayer.app"
[ -x "$app/RxPlayer" ] || { echo "missing $app/RxPlayer" >&2; exit 1; }
[ -f "$build/core/recompiler/librx_runtime.dylib" ] || { echo "missing librx_runtime.dylib" >&2; exit 1; }
[ -f "$moltenvk" ] || { echo "missing $moltenvk" >&2; exit 1; }
prx_count=$(find "$build/core/libs/libs" -type f -name '*.prx' -print | wc -l | tr -d ' ')
[ "$prx_count" -gt 0 ] || { echo "no iOS PRX libraries were built" >&2; exit 1; }

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/Payload"
cp -R "$app" "$work/Payload/"
frameworks="$work/Payload/RxPlayer.app/Frameworks"
mkdir -p "$frameworks"
cp "$build"/core/libs/libs/*.prx "$frameworks/"
cp "$build/core/recompiler/librx_runtime.dylib" "$frameworks/"
cp "$moltenvk" "$frameworks/libMoltenVK.dylib"
install_name_tool -id @rpath/libMoltenVK.dylib "$frameworks/libMoltenVK.dylib"
manifest="$script_dir/../../ios-build-manifest.json"
if [ -f "$manifest" ]; then
    cp "$manifest" "$work/Payload/$(basename "$app")/RecompileXBuildManifest.json"
fi

rm -f "$output"
(cd "$work" && zip -qry "$output" Payload)
bash "$(dirname "$0")/package-unsigned-ipa.sh" "$output"
echo "packaged $prx_count PRX libraries and runtime into $output"
