#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
V=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35/v35/lib64
for f in libOpenglSystemCommon.so libandroidemu.so hw/vulkan.ranchu.so; do
  W=$(cygpath -m "$V/$f")
  echo "===== $f ====="
  strings "$W" | grep -E 'pipe|vsock|qemu|goldfish|gltransport|opengles|dprctd|ro\.|persist\.|vendor\.' | sort -u | head -40
done
