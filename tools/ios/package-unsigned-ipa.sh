#!/usr/bin/env bash
set -euo pipefail

ipa_path=${1:?usage: package-unsigned-ipa.sh <input.ipa> [output.zip]}
case "$ipa_path" in
    *.ipa) ;;
    *) echo "unsigned IPA input must end with .ipa: $ipa_path" >&2; exit 2 ;;
esac

case "$ipa_path" in
    /*) ;;
    *) ipa_path="$(pwd)/$ipa_path" ;;
esac

zip_path=${2:-"${ipa_path%.ipa}.zip"}
case "$zip_path" in
    /*) ;;
    *) zip_path="$(pwd)/$zip_path" ;;
esac

if [ "$ipa_path" = "$zip_path" ]; then
    echo "ZIP output must differ from the input IPA" >&2
    exit 2
fi

if [ ! -f "$ipa_path" ]; then
    echo "unsigned IPA does not exist: $ipa_path" >&2
    exit 1
fi

for tool in zip unzip cmp; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "required packaging tool is missing: $tool" >&2
        exit 1
    fi
done

ipa_dir=$(dirname "$ipa_path")
ipa_name=$(basename "$ipa_path")
mkdir -p "$(dirname "$zip_path")"
rm -f "$zip_path"
(cd "$ipa_dir" && zip -q "$zip_path" "$ipa_name")
unzip -tq "$zip_path"
unzip -p "$zip_path" "$ipa_name" | cmp "$ipa_path" -
printf 'Verified ZIP artifact: %s\n' "$zip_path"
