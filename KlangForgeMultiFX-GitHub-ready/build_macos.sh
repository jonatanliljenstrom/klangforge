#!/usr/bin/env bash
set -euo pipefail

echo "==> Bygger KlangForge MultiFX (macOS Universal Binary VST3 & AU)..."

if ! command -v cmake >/dev/null 2>&1; then
  echo "Fel: cmake saknas. Installera via Homebrew: brew install cmake"
  exit 1
fi

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel 4

VST3_PATH="$HOME/Library/Audio/Plug-Ins/VST3/KlangForge MultiFX.vst3"
AU_PATH="$HOME/Library/Audio/Plug-Ins/Components/KlangForge MultiFX.component"

echo "==> Tar bort eventuell macOS-karantän och ad-hoc-signerar..."
if [ -d "$VST3_PATH" ]; then
  xattr -cr "$VST3_PATH" || true
  codesign --force --deep --sign - "$VST3_PATH"
  echo "VST3 installerad: $VST3_PATH"
fi

if [ -d "$AU_PATH" ]; then
  xattr -cr "$AU_PATH" || true
  codesign --force --deep --sign - "$AU_PATH"
  echo "AU installerad: $AU_PATH"
fi

echo "==> Klart! Starta Ableton Live och kör Rescan i Settings -> Plug-Ins."
