#!/bin/bash
# Optional argument is a private editable character. All dimensions stay local.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
build=$(mktemp -d)
trap 'rm -f "$build/test"; rmdir "$build"' EXIT
clang++ -std=c++17 -O1 -Wno-c++11-narrowing -I"$root/Engine/Native" "$root/Engine/Tests/human_form.cpp" -o "$build/test"
if [ "$#" -eq 0 ]; then
 "$build/test"
else
 project=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
 cd "${ASHEN_HUMANOIT_EDITOR:-$HOME/Developer/ashen-tools/humanoit}"
 test "$(git rev-parse HEAD)" = 29ef3b4d429ff6211194d36fe369158e784d0e1c
 test -z "$(git status --porcelain)"
 export HUMANOIT_PACKAGES_ROOT="${ASHEN_HUMANOIT_HOME:-$HOME/Library/Application Support/ASHEN HUMAN}/PrivateAssets/Companion/Packages"
 node --input-type=module - "$project" < "$root/Engine/Human/proportions.mjs" | "$build/test" --reference
fi
