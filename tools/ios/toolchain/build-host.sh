#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
: "${RX_LLVM_SOURCE:?set RX_LLVM_SOURCE to an llvm-project 18.1.3 source tree}"
: "${RX_LLVM_BUILD:?set RX_LLVM_BUILD to its build tree with the generated headers and lib/liblldMachO.a and lib/liblldCommon.a}"
: "${RX_LLVM_LIBRARIES:?set RX_LLVM_LIBRARIES to the clang and LLVM libraries to link, separated by spaces}"
output=${1:?usage: build-host.sh <output>}
cxx=${CXX:-clang++}
work=$(mktemp -d "${TMPDIR:-/tmp}/rx-toolchain-build.XXXXXX")
trap 'rm -rf "$work"' EXIT

includes=( -isystem "$RX_LLVM_SOURCE/llvm/include" -isystem "$RX_LLVM_BUILD/include"
           -isystem "$RX_LLVM_SOURCE/clang/include" -isystem "$RX_LLVM_BUILD/tools/clang/include"
           -isystem "$RX_LLVM_SOURCE/lld/include" )
read -r -a libraries <<< "$RX_LLVM_LIBRARIES"
rpaths=()
for library in "${libraries[@]}"; do
    rpaths+=( "-Wl,-rpath,$(dirname -- "$library")" )
done

cmake -DRX_HEADER_DIR="$script_dir/../../../core/recompiler/include/rx" -DRX_OUTPUT="$work/EmbeddedHeaders.cpp" -P "$script_dir/EmbedHeaders.cmake"
"$cxx" -std=c++20 -O2 -fno-rtti -Wall -Wextra -Werror -I"$script_dir" -c "$work/EmbeddedHeaders.cpp" -o "$work/EmbeddedHeaders.o"
"$cxx" -std=c++17 -O2 -fno-rtti -fno-exceptions -w "${includes[@]}" -c "$RX_LLVM_SOURCE/clang/tools/driver/cc1as_main.cpp" -o "$work/cc1as_main.o"
"$cxx" -std=c++20 -O2 -fno-rtti -Wall -Wextra -Wconversion -Werror "${includes[@]}" -c "$script_dir/Toolchain.cpp" -o "$work/Toolchain.o"
"$cxx" -std=c++20 -O2 -fno-rtti -Wall -Wextra -Wconversion -Werror "${includes[@]}" -c "$script_dir/ToolchainHost.cpp" -o "$work/ToolchainHost.o"
"$cxx" "$work/ToolchainHost.o" "$work/Toolchain.o" "$work/EmbeddedHeaders.o" "$work/cc1as_main.o" "$RX_LLVM_BUILD/lib/liblldMachO.a" "$RX_LLVM_BUILD/lib/liblldCommon.a" \
    "${libraries[@]}" "${rpaths[@]}" -lpthread -o "$output"
