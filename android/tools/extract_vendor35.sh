#!/usr/bin/env bash
# Extract the Vulkan HAL driver from the API-35 vendor image and check which
# core functions its encoder implements.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
export PATH=/c/msys64/clang64/bin:$PATH
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-35/google_apis/x86_64/vendor.img
SEVENZ="/c/Program Files/7-Zip/7z.exe"
cd "$WORK"
if [ ! -f vendor-super.img ]; then
  "$SEVENZ" x -y "$(cygpath -m "$IMG")" -o"$(cygpath -m "$WORK/v35")" >/dev/null || true
  ls -la "$WORK/v35" 2>/dev/null || true
fi
