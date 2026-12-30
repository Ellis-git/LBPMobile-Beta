#!/usr/bin/env bash
set -euo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build
mkdir -p aosp
for f in api.cpp api_gen.cpp driver.cpp driver_gen.cpp swapchain.cpp; do
  curl -sf "https://android.googlesource.com/platform/frameworks/native/+/refs/heads/android15-release/vulkan/libvulkan/$f?format=TEXT" | base64 -d > "aosp/$f"
  echo "$f lines: $(wc -l < "aosp/$f")"
done
echo "--- EnumerateInstanceVersion in api_gen.cpp ---"
grep -n "EnumerateInstanceVersion" -A 12 aosp/api_gen.cpp | head -40 || true
