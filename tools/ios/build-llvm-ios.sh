#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(cd -- "$script_dir/../.." && pwd)
prefix=${1:?usage: build-llvm-ios.sh <install-prefix>}
source_dir="$repo_root/3rdparty/llvm-project"
work=${RX_LLVM_IOS_WORK:-$repo_root/build-llvm-ios}
jobs=${IOS_BUILD_JOBS:-5}
deployment_target=${IOS_DEPLOYMENT_TARGET:-18.0}

for tool in cmake ninja git xcrun xcodebuild shasum rsync; do
    command -v "$tool" >/dev/null 2>&1 || { echo "build-llvm-ios: $tool is required" >&2; exit 1; }
done
revision=$(git -C "$repo_root" ls-tree HEAD 3rdparty/llvm-project | awk '$2 == "commit" { print $3 }')
[ -n "$revision" ] || { echo "build-llvm-ios: 3rdparty/llvm-project is not a submodule of HEAD" >&2; exit 1; }
url=$(git -C "$repo_root" config -f .gitmodules submodule.3rdparty/llvm-project.url)
xcode=$(xcodebuild -version | tr '\n' ' ')
key=$(printf '%s\n%s\n%s\n%s\n' "$revision" "$(shasum -a 256 "$0" | awk '{ print $1 }')" "$xcode" "$deployment_target" | shasum -a 256 | awk '{ print $1 }')
if [ -f "$prefix/manifest.json" ] && grep -q "\"key\": \"$key\"" "$prefix/manifest.json"; then
    echo "build-llvm-ios: reusing $prefix for $revision"
    exit 0
fi

if [ ! -e "$source_dir/.git" ] || [ "$(git -C "$source_dir" rev-parse HEAD 2>/dev/null)" != "$revision" ]; then
    rm -rf "$source_dir"
    mkdir -p "$source_dir"
    git -C "$source_dir" init -q
    git -C "$source_dir" remote add origin "$url"
    git -C "$source_dir" sparse-checkout init --no-cone
    printf '%s\n' '/cmake/' '/llvm/' '!/llvm/test/' '!/llvm/unittests/' '!/llvm/docs/' '/clang/' '!/clang/test/' '!/clang/unittests/' \
        '!/clang/docs/' '/lld/' '!/lld/test/' '/third-party/' '/libunwind/include/' > "$source_dir/.git/info/sparse-checkout"
    git -C "$source_dir" fetch -q --depth 1 --filter=blob:none origin "$revision"
    git -C "$source_dir" checkout -q FETCH_HEAD
fi
checked_out=$(git -C "$source_dir" rev-parse HEAD)
[ "$checked_out" = "$revision" ] || { echo "build-llvm-ios: llvm-project is at $checked_out, not at the pinned commit $revision" >&2; exit 1; }

launcher=()
if command -v ccache >/dev/null 2>&1; then
    launcher=( -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache )
fi
common=( -G Ninja -DCMAKE_BUILD_TYPE=Release -DLLVM_TARGETS_TO_BUILD=AArch64 -DLLVM_ENABLE_ASSERTIONS=OFF
         -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF
         -DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF
         -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_TERMINFO=OFF -DLLVM_ENABLE_LIBEDIT=OFF -DLLVM_ENABLE_LIBPFM=OFF "${launcher[@]}" )

mkdir -p "$work"
cmake -S "$source_dir/llvm" -B "$work/host" "${common[@]}" -DLLVM_ENABLE_PROJECTS=clang > "$work/host-configure.log" 2>&1 ||
    { tail -50 "$work/host-configure.log" >&2; exit 1; }
ninja -C "$work/host" -j "$jobs" llvm-tblgen clang-tblgen > "$work/host-build.log" 2>&1 || { tail -50 "$work/host-build.log" >&2; exit 1; }

cmake -S "$source_dir/llvm" -B "$work/ios" "${common[@]}" \
    -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET="$deployment_target" \
    -DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_DEFAULT_TARGET_TRIPLE="arm64-apple-ios$deployment_target" -DLLVM_HOST_TRIPLE="arm64-apple-ios$deployment_target" \
    -DLLVM_TABLEGEN="$work/host/bin/llvm-tblgen" -DCLANG_TABLEGEN="$work/host/bin/clang-tblgen" -DLLVM_NATIVE_TOOL_DIR="$work/host/bin" \
    -DLLVM_BUILD_TOOLS=OFF -DLLVM_BUILD_UTILS=OFF -DCLANG_BUILD_TOOLS=OFF -DLLD_BUILD_TOOLS=OFF -DLLVM_ENABLE_PLUGINS=OFF \
    -DCLANG_PLUGIN_SUPPORT=OFF -DCLANG_ENABLE_ARCMT=OFF -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_OBJC_REWRITER=OFF \
    -DCLANG_TOOL_C_INDEX_TEST_BUILD=OFF -DCLANG_TOOL_LIBCLANG_BUILD=OFF -DCMAKE_MACOSX_BUNDLE=OFF \
    > "$work/ios-configure.log" 2>&1 || { tail -80 "$work/ios-configure.log" >&2; exit 1; }
ninja -C "$work/ios" -j "$jobs" clangFrontendTool clangCodeGen clangDriver clangFrontend lldMachO lldCommon \
    LLVMAArch64CodeGen LLVMAArch64AsmParser LLVMAArch64Desc LLVMAArch64Info LLVMAArch64Utils > "$work/ios-build.log" 2>&1 ||
    { grep -E "FAILED|error:" "$work/ios-build.log" | head -40 >&2; exit 1; }

staging="$prefix.partial"
rm -rf "$staging"
mkdir -p "$staging/include" "$staging/lib"
for include in "$source_dir/llvm/include" "$work/ios/include" "$source_dir/clang/include" "$work/ios/tools/clang/include" \
               "$source_dir/lld/include" "$work/ios/tools/lld/include"; do
    [ -d "$include" ] || continue
    rsync -a --prune-empty-dirs --include='*/' --include='*.h' --include='*.inc' --include='*.def' --exclude='*' "$include/" "$staging/include/"
done
cp "$work/ios/lib/"*.a "$staging/lib/"
cp "$source_dir/llvm/LICENSE.TXT" "$staging/LLVM-LICENSE.txt"
for archive in "$staging/lib/"*.a; do
    xcrun lipo -info "$archive" | grep -q "arm64" || { echo "build-llvm-ios: $archive is not arm64" >&2; exit 1; }
done
archives=$(find "$staging/lib" -name '*.a' | wc -l | tr -d ' ')
printf '{\n  "key": "%s",\n  "revision": "%s",\n  "xcode": "%s",\n  "deploymentTarget": "%s",\n  "archives": %s\n}\n' \
    "$key" "$revision" "$xcode" "$deployment_target" "$archives" > "$staging/manifest.json"
rm -rf "$prefix"
mv "$staging" "$prefix"
echo "build-llvm-ios: installed $archives archives for $revision in $prefix"
