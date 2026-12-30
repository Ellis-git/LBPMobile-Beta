#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
export PATH=/c/msys64/clang64/bin:$PATH
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/icd
mkdir -p "$DEST"
DW=$(cygpath -m "$DEST/vulkan.ranchu.so")
"$ADB" -s emulator-5554 pull /vendor/lib64/hw/vulkan.ranchu.so "$DW"
llvm-readelf -d "$DW" | grep NEEDED
echo '--- exported vk_ symbols ---'
llvm-nm -D --defined-only "$DW" | grep -i 'vk_icd\|vkGetInstance\|vkGetDevice\|vkEnumerate' | head
echo '--- all exports (first 25) ---'
llvm-nm -D --defined-only "$DW" | head -25
