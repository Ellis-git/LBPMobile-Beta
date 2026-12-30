#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
V=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35/v35
ls -la "$V/lib64/hw/" 2>/dev/null | grep -i vulkan || echo 'no vulkan in hw'
for f in "$V/lib64/hw/vulkan.ranchu.so" "$V/lib64/libvulkan_enc.so"; do
  W=$(cygpath -m "$f")
  echo "=== $(basename "$f") ==="
  llvm-nm -D --defined-only "$W" 2>/dev/null | grep -c 'vkGetSemaphoreCounterValue' || true
  llvm-nm -D --defined-only "$W" 2>/dev/null | grep 'vkGetSemaphoreCounterValue\|vkCmdBeginRendering\|vkQueueSubmit2' | head -5 || true
  strings "$W" 2>/dev/null | grep -E 'vkGetSemaphoreCounterValue$|vkCmdBeginRendering$|vkQueueSubmit2$' | head -5 || true
done
