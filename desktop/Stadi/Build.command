#!/bin/zsh
# Optional local rebuild on a Mac with Xcode Command Line Tools.
set -eu
cd "$(dirname "$0")"
base="build/Stadi.app"
mkdir -p "$base/Contents/MacOS" "$base/Contents/Resources"
xcrun --sdk macosx clang -arch arm64 -mmacosx-version-min=12.0 -O2 -fobjc-arc -framework Cocoa -framework CoreGraphics -o "$base/Contents/MacOS/Stadi" Stadi.m
cp Info.plist "$base/Contents/"
cp Art/* "$base/Contents/Resources/"
codesign --force --sign - --timestamp=none "$base"
codesign --verify --strict --verbose=2 "$base"
if [[ -z "${CI:-}" ]]; then open -R "$base"; fi
