#!/bin/bash
# Use an installed player, or opt into testing the first download in a fresh test folder.
set -euo pipefail
base="${1:-/Applications/Cat Cursor.app}"
if [[ "$base" == "--download" ]]; then
  cd "$(dirname "$0")"
  mkdir -p build
  temp="$(mktemp -d "$PWD/build/FirstLaunch-XXXXXX")"
  trap 'rm -rf -- "$temp"' EXIT
  swiftc -D EXTERNAL_PLAYER -swift-version 6 -target arm64-apple-macos14.0 \
    -module-cache-path "$PWD/build/ModuleCache" \
    Colors.swift ExternalPlayer.swift PlayerStore.swift Tests/Download.swift -o build/check-download
  build/check-download "$temp" | tee "$temp/result"
  root="$(tail -n 1 "$temp/result")"
else
  if [[ ! -d "$base" || "$(basename "$base")" != "Cat Cursor.app" ]]; then
    echo 'Usage: bash test.sh --download OR bash test.sh "/path/to/Cat Cursor.app"' >&2
    exit 1
  fi
  root="$(cd "$(dirname "$base")" && pwd -P)"
  cd "$(dirname "$0")"
fi
skin="$(bash build-skin.sh)"
swiftc -D EXTERNAL_PLAYER -swift-version 6 -target arm64-apple-macos14.0 \
  -module-cache-path "$PWD/build/ModuleCache" \
  Colors.swift ExternalPlayer.swift PlayerStore.swift FirstLaunch.swift Tests/Preview.swift -o build/check-skin
build/check-skin "$skin" "$root" "$PWD/build/preview.png"
echo "Preview saved to build/preview.png"
