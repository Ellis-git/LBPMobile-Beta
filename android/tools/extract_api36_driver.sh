#!/usr/bin/env bash
# Extract the Vulkan HAL driver from the API-36 vendor image.
set -uo pipefail
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
WORK=$ROOT/android/vulkan-loader-build/extract36
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-36/google_apis/x86_64/vendor.img
SEVENZ="/c/Program Files/7-Zip/7z.exe"
mkdir -p "$WORK"
cd "$WORK"
echo '--- vendor.img listing (vulkan entries) ---'
"$SEVENZ" l "$(cygpath -m "$IMG")" 2>&1 | grep -iE 'vulkan|lib64/hw' | head -10
echo '--- extract ---'
"$SEVENZ" x -y "$(cygpath -m "$IMG")" 'lib64/hw/vulkan.ranchu.so' 'lib64/libvulkan_enc.so' -o"$(cygpath -m "$WORK/v36")" >/dev/null 2>&1 || true
find "$WORK/v36" -name '*.so' 2>/dev/null | head
