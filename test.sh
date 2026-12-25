#!/bin/bash
# Test against a user-supplied Cat Cursor.app without opening the desktop overlay.
set -euo pipefail
base="${1:-/Applications/Cat Cursor.app}"
if [[ ! -d "$base" || "$(basename "$base")" != "Cat Cursor.app" ]]; then
  echo 'Usage: bash test.sh "/path/to/Cat Cursor.app"  (0xlau/CatCursor v1.0.2)' >&2
  exit 1
fi
root="$(cd "$(dirname "$base")" && pwd -P)"
cd "$(dirname "$0")"
skin="$(bash build-skin.sh)"
swiftc -D EXTERNAL_PLAYER -swift-version 6 -target arm64-apple-macos14.0 \
  -module-cache-path "$PWD/build/ModuleCache" \
  Colors.swift ExternalPlayer.swift Tests/Preview.swift -o build/check-skin
build/check-skin "$skin" "$root" "$PWD/build/preview.png"
echo "Preview saved to build/preview.png"
