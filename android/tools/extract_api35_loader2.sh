#!/usr/bin/env bash
set -euo pipefail
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35
cd "$WORK"
SEVENZ="/c/Program Files/7-Zip/7z.exe"
if [ ! -f system.img ]; then
  "$SEVENZ" x -y 1.super.img system.img >/dev/null
fi
ls -la system.img
echo "--- system.img type ---"
"$SEVENZ" l system.img 2>&1 | head -20
