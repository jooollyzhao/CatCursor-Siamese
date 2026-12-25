#!/bin/bash
# Build the public, skin-only app without accessing an upstream installation.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
target="$(mktemp -d "$PWD/build/Siamese-XXXXXX")/Cat Cursor Siamese.app"
contents="$target/Contents"
res="$contents/Resources"
mkdir -p "$contents/MacOS" "$res"
cp Resources/Info.plist "$contents/"
cp -R Resources/{CatCursor.icns,en.lproj,zh-Hans.lproj} LICENSE.txt THIRD_PARTY_NOTICES.md "$res/"
cat Tint.js Color.js > "$res/Coat.js"
swiftc -D EXTERNAL_PLAYER -swift-version 6 -O -target arm64-apple-macos14.0 \
  -module-cache-path "$PWD/build/ModuleCache" \
  Agent.swift App.swift Colors.swift ExternalPlayer.swift PlayerStore.swift FirstLaunch.swift Input.swift Settings.swift \
  -o "$contents/MacOS/CatCursorSiamese"
codesign --force --sign - --timestamp=none "$target"
codesign --verify --strict --deep "$target"
printf '%s\n' "$target"
