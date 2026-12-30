#!/usr/bin/env bash
# Extract libnativewindow.so from the API-36 system image.
set -uo pipefail
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
WORK=$ROOT/android/vulkan-loader-build/extract36
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-36/google_apis/x86_64/system.img
SEVENZ="/c/Program Files/7-Zip/7z.exe"
mkdir -p "$WORK/sys36"
cd "$WORK"
if [ ! -f super36.img ]; then
  "$SEVENZ" x -y "$(cygpath -m "$IMG")" -o"$(cygpath -m "$WORK/gpt36")" >/dev/null
  ls -la gpt36
  SUP=$(ls gpt36/*.img | grep -iv vbmeta | head -1)
  cp "$SUP" super36.img
fi
if [ ! -f system36.img ]; then
  "$SEVENZ" x -y super36.img system.img -o"$(cygpath -m "$WORK")" >/dev/null || true
  mv system.img system36.img 2>/dev/null || true
fi
"$SEVENZ" x -y system36.img 'system/lib64/libnativewindow.so' -o"$(cygpath -m "$WORK/sys36")" >/dev/null
find "$WORK/sys36" -name 'libnativewindow.so'
