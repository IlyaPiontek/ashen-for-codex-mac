#!/bin/sh
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
if [ "$(uname -sm)" != "Darwin arm64" ]; then
    echo "Use a native Apple Silicon terminal on macOS." >&2
    exit 1
fi
xcrun --find clang++ >/dev/null
for tool in ffmpeg ffprobe; do
    command -v "$tool" >/dev/null || { echo "Install FFmpeg first (brew install ffmpeg)." >&2; exit 1; }
done
/usr/bin/python3 -m venv .venv
.venv/bin/python3 -m pip install --only-binary=:all: -r requirements.txt
./ashen check
