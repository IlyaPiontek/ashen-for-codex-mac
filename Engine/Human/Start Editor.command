#!/bin/bash
# Optional local authoring only. No package setup or licence decisions here.
set -euo pipefail
umask 077
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
tool="${ASHEN_HUMANOIT_EDITOR:-$HOME/Developer/ashen-tools/humanoit}"
export HUMANOIT_HOME="${ASHEN_HUMANOIT_HOME:-$HOME/Library/Application Support/ASHEN HUMAN}"
export HUMANOIT_EDITOR_ORIGIN=http://localhost:5848
cd "$tool"
test "$(git rev-parse HEAD)" = 29ef3b4d429ff6211194d36fe369158e784d0e1c &&
test -z "$(git status --porcelain)" &&
test "$(shasum -a 256 package-lock.json | cut -d' ' -f1)" = 5aedc0dace06d19c0b63a48a779a5766b991e53f76d23fc0c121f473cbffeacc ||
{ echo 'Unexpected editor version or changes. Preserve this checkout and verify it before launch.'; exit 1; }
node -e 'const [m,n]=process.versions.node.split(".").map(Number);process.exit(m>22||m===22&&n>=12?0:1)' || { echo 'Node 22.12 or newer is required.'; exit 1; }
test -d node_modules && test -d "$HUMANOIT_HOME" || { echo 'See docs/human.md for local setup.'; exit 1; }
if [ "${1:-}" = --check ]; then
  node services/character-tools/setup.mjs --check
  exec npm run packages:check
fi
printf '\nOpen http://localhost:5848/editor in Chrome once the editor is ready.\nConnect only to localhost:5848. Press Control-C to close this session.\n\n'
node companion/main.mjs &
companion=$!
cleanup() {
  trap - EXIT INT TERM HUP
  kill "$companion" 2>/dev/null || true
  wait "$companion" 2>/dev/null || true
}
trap cleanup EXIT
trap 'exit 130' INT TERM HUP
node scripts/start-editor.mjs
