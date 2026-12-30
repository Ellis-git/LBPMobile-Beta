#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
export PATH=/c/msys64/clang64/bin:$PATH
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/icd
mkdir -p "$DEST"
"$ADB" -s emulator-5554 shell ls /vendor/lib64 | grep -i 'vulkan\|OpenglSystem\|androidemu' || true
for f in libvulkan_enc.so; do
  "$ADB" -s emulator-5554 pull /vendor/lib64/$f "$(cygpath -m "$DEST/$f")" >/dev/null
  echo "=== $f ==="
  llvm-nm -D --defined-only "$(cygpath -m "$DEST/$f")" | grep -i 'vk_icd\|vkGetInstance\|vkGetDevice\|vkEnumerateInstance' | head -10
done
