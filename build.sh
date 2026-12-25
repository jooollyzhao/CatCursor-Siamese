#!/bin/bash
set -eu
cd "$(dirname "$0")"
# The original local workspace also supports rebuilding an existing customized
# bundle. A fresh checkout always builds the skin-only package by default.
if [[ "$#" == 0 && ! -f "../Cat Cursor.app/Contents/Resources/Coat.js" ]]; then
  exec /bin/bash ./build-skin.sh
fi
base='../Cat Cursor.app'
if [[ ! -f "$base/Contents/Resources/Coat.js" ]]; then
  echo 'The optional --local mode requires an existing customized developer bundle.' >&2
  exit 1
fi
codesign --verify --deep --strict "$base"
mkdir -p build
out="$(mktemp -d "$PWD/build/Build-XXXXXX")/Cat Cursor.app"
ditto "$base" "$out"
cat Tint.js Color.js > "$out/Contents/Resources/Coat.js"
swiftc -swift-version 6 -O -target arm64-apple-macos14.0 -module-cache-path "$PWD/build/ModuleCache" Agent.swift App.swift Colors.swift Input.swift Settings.swift -o "$out/Contents/MacOS/CatCursor"
codesign --force --sign - --timestamp=none "$out"
codesign --verify --deep --strict "$out"
printf '%s\n' "$out"
