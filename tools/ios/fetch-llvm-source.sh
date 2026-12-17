#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(cd -- "$script_dir/../.." && pwd)
source_dir="$repo_root/3rdparty/llvm-project"

revision=$(git -C "$repo_root" ls-tree HEAD 3rdparty/llvm-project | awk '$2 == "commit" { print $3 }')
[ -n "$revision" ] || { echo "fetch-llvm-source: 3rdparty/llvm-project is not a submodule of HEAD" >&2; exit 1; }
url=$(git -C "$repo_root" config -f .gitmodules submodule.3rdparty/llvm-project.url)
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
[ "$checked_out" = "$revision" ] || { echo "fetch-llvm-source: llvm-project is at $checked_out, not at the pinned commit $revision" >&2; exit 1; }
[ -f "$source_dir/clang/tools/driver/cc1as_main.cpp" ] || { echo "fetch-llvm-source: the checkout lacks clang/tools/driver/cc1as_main.cpp" >&2; exit 1; }
echo "fetch-llvm-source: llvm-project at $revision"
