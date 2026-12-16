#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(cd -- "$script_dir/../../.." && pwd)
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/rx-probe-tests.XXXXXX")
trap 'rm -rf "$build_dir"' EXIT
cxx=${CXX:-g++}
common=( -std=c++20 -Wall -Wextra -Werror -O2 )
strict=( -std=c++20 -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fsyntax-only )
includes=( -I"$repo_root/core/relinker/domain/include" -I"$repo_root/core/relinker/elfpatcher/include" )
signature="$repo_root/core/relinker/elfpatcher/src/macos/MacOsCodeSignature.cpp"
probe_sources=( "$script_dir/Probe.cpp" "$script_dir/Signature.cpp" "$script_dir/IpaArchive.cpp" "$signature" )

bash -n "$repo_root/tools/ios/build-rx-probe.sh" "$repo_root/tools/ios/package-unsigned-ipa.sh"
python3 -m py_compile "$script_dir/preflight.py" "$script_dir/test_preflight.py" "$script_dir/verify_artifacts.py" "$script_dir/test_verify_artifacts.py" "$script_dir/test_probe.py" "$script_dir/test_ipa_archive.py"
python3 "$script_dir/preflight.py" --root "$repo_root"
python3 "$script_dir/test_preflight.py"
python3 "$script_dir/test_verify_artifacts.py"

"$cxx" "${strict[@]}" "$script_dir/IpaArchive.cpp"
"$cxx" "${strict[@]}" "${includes[@]}" "$script_dir/Probe.cpp"

"$cxx" "${common[@]}" "${includes[@]}" "$script_dir/IpaArchiveTests.cpp" "${probe_sources[@]}" -lz -o "$build_dir/ipa_archive_tests"
"$build_dir/ipa_archive_tests"

"$cxx" "${common[@]}" "$script_dir/IpaArchive.cpp" "$script_dir/IpaArchiveHost.cpp" -lz -o "$build_dir/ipa_archive_host"
python3 "$script_dir/test_ipa_archive.py" "$build_dir/ipa_archive_host"

"$cxx" "${common[@]}" "${includes[@]}" "$script_dir/Host.cpp" "${probe_sources[@]}" -lz -o "$build_dir/probe_host"
python3 "$script_dir/test_probe.py" "$build_dir/probe_host"
