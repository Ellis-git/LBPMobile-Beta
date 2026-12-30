#!/usr/bin/env bash
# Fetch the AOSP libvulkan sources for the API-31 branch (android12-release).
set -euo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/aosp12
BASE="https://android.googlesource.com/platform/frameworks/native/+/refs/heads/android12-release/vulkan/libvulkan"
mkdir -p "$DEST"
cd "$DEST"
for f in Android.bp api.cpp api.h api_gen.cpp api_gen.h debug_report.cpp debug_report.h driver.cpp driver.h driver_gen.cpp driver_gen.h layers_extensions.cpp layers_extensions.h libvulkan.map.txt stubhal.cpp stubhal.h swapchain.cpp swapchain.h; do
  if [ ! -s "$f" ]; then
    curl -sf "$BASE/$f?format=TEXT" | base64 -d > "$f" || true
  fi
  printf '%-20s %s lines\n' "$f" "$(wc -l < "$f")"
done
