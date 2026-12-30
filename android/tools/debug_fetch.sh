#!/usr/bin/env bash
set -uo pipefail
URL="https://android.googlesource.com/platform/hardware/libhardware/+/refs/heads/android12-release/include/hardware/hwvulkan.h?format=TEXT"
echo "URL: $URL"
curl -sS -o /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal/test.b64 -w 'http=%{http_code}\n' "$URL" || echo "curl failed: $?"
ls -la /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal/
head -c 200 /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal/test.b64 | base64 -d 2>/dev/null | head -5 || true
