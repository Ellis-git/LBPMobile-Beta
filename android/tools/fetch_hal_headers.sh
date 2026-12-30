#!/usr/bin/env bash
# Fetch the Android Vulkan HAL headers used by the HAL->ICD adapter.
set -euo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal
BASE="https://android.googlesource.com/platform/hardware/libhardware/+/refs/heads/android12-release/include/hardware"
mkdir -p "$DEST/hardware"
cd "$DEST/hardware"
for f in hwvulkan.h hardware.h; do
  curl -sf "$BASE/$f?format=TEXT" | base64 -d > "$f"
  printf '%-14s %s lines\n' "$f" "$(wc -l < "$f")"
done
grep -n 'hwvulkan_device_t' -A 12 hwvulkan.h | head -20
