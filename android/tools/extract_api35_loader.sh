#!/usr/bin/env bash
set -euo pipefail
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-35/google_apis/x86_64/system.img
mkdir -p "$WORK"
cd "$WORK"
if [ ! -f 1.super.img ]; then
  "/c/Program Files/7-Zip/7z.exe" x -y "$(cygpath -w "$IMG")" 1.super.img >/dev/null
fi
ls -la
echo "--- try 7z on super.img ---"
"/c/Program Files/7-Zip/7z.exe" l 1.super.img 2>&1 | head -30 || true
