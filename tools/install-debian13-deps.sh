#!/usr/bin/env bash
set -Eeuo pipefail

if [[ "$(id -u)" -eq 0 ]]; then SUDO=(); else command -v sudo >/dev/null || { echo 'sudo is required' >&2; exit 1; }; SUDO=(sudo); fi
source /etc/os-release
[[ "${ID:-}" == debian && "${VERSION_ID:-}" == 13 && "${VERSION_CODENAME:-}" == trixie ]] || { echo "Requires Debian 13 trixie; found ${PRETTY_NAME:-unknown}" >&2; exit 1; }
[[ "$(dpkg --print-architecture)" == amd64 ]] || { echo 'Requires amd64' >&2; exit 1; }
export DEBIAN_FRONTEND=noninteractive
"${SUDO[@]}" apt-get update
general=(build-essential binutils cmake ninja-build ccache pkg-config git git-lfs python3 python3-dev python3-venv python3-yaml zip unzip xz-utils file libx11-dev libxext-dev libxrandr-dev libxfixes-dev libxcursor-dev libxi-dev libxinerama-dev libxss-dev libwayland-dev libxkbcommon-dev libegl-dev libdecor-0-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev libibus-1.0-dev libusb-1.0-0-dev)
"${SUDO[@]}" apt-get install -y --no-install-recommends "${general[@]}"
vulkan=()
for package in libvulkan1 libvulkan-dev mesa-vulkan-drivers vulkan-tools vulkan-validationlayers; do
    candidate=$(apt-cache policy "$package" | awk '/Candidate:/ {print $2; exit}')
    if [[ -z "$candidate" || "$candidate" == '(none)' ]]; then
        echo "Vulkan package $package is unavailable from configured Debian repositories." >&2
        continue
    fi
    vulkan+=("$package")
done
if ((${#vulkan[@]})); then "${SUDO[@]}" apt-get install -y --no-install-recommends "${vulkan[@]}"; fi
llvm=()
for package in clang-18 lld-18 llvm-18 llvm-18-dev llvm-18-tools libclang-rt-18-dev; do
    candidate=$(apt-cache policy "$package" | awk '/Candidate:/ {print $2; exit}')
    if [[ -z "$candidate" || "$candidate" == '(none)' ]]; then
        echo "LLVM 18 package $package is unavailable from configured Debian repositories. General development tools were installed; no foreign repository or major-version substitution was used." >&2
        llvm=()
        break
    fi
    llvm+=("$package")
done
if ((${#llvm[@]})); then "${SUDO[@]}" apt-get install -y --no-install-recommends "${llvm[@]}"; fi
for tool in cmake ninja; do command -v "$tool" >/dev/null || { echo "Missing general tool: $tool" >&2; exit 3; }; done
if command -v llvm-config-18 >/dev/null; then printf "LLVM 18: "; llvm-config-18 --version; else echo "LLVM 18 unavailable; Linux conversion tools requiring it remain unavailable."; fi
python3 - <<'PY'
import glob, json, sys
layers = []
for path in glob.glob('/usr/share/vulkan/explicit_layer.d/*.json'):
    try:
        layer = json.load(open(path, encoding='utf-8')).get('layer', {})
        if layer.get('name') == 'VK_LAYER_KHRONOS_validation':
            layers.append((layer.get('api_version', '0.0.0'), path))
    except (OSError, ValueError):
        pass
def version(value):
    try: return tuple(map(int, value.split('.')))
    except ValueError: return (0,)
if not any(version(value) >= (1, 4, 335) for value, _ in layers):
    sys.exit('VK_LAYER_KHRONOS_validation 1.4.335 or newer is not available from configured Debian packages')
PY
printf 'CMake: '; cmake --version | head -n1
printf 'Ninja: '; ninja --version
printf 'Vulkan ICDs: '; find /usr/share/vulkan/icd.d -maxdepth 1 -type f -printf '%f ' 2>/dev/null || true
printf '\nValidation layer: '; find /usr/share/vulkan/explicit_layer.d -iname '*validation*' -printf '%f ' 2>/dev/null || true
echo
