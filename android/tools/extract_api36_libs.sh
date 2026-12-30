#!/usr/bin/env bash
# Extract the API-36 Vulkan driver and the vendor libs it needs.
set -uo pipefail
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
WORK=$ROOT/android/vulkan-loader-build/extract36
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-36/google_apis/x86_64/vendor.img
SEVENZ="/c/Program Files/7-Zip/7z.exe"
mkdir -p "$WORK"
cd "$WORK"
for f in lib64/libbase.so lib64/libcutils.so lib64/libdrm.so lib64/libOpenglCodecCommon.so lib64/libutils.so lib64/libc++.so lib64/hw/vulkan.ranchu.so; do
  "$SEVENZ" x -y "$(cygpath -m "$IMG")" "$f" -o"$(cygpath -m "$WORK/v36")" >/dev/null 2>&1 || echo "could not extract $f"
done
find "$WORK/v36" -name '*.so' | sed "s|$WORK/v36/||"
