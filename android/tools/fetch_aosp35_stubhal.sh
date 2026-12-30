#!/usr/bin/env bash
set -uo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/aosp35
mkdir -p "$DEST"
curl -sf "https://android.googlesource.com/platform/frameworks/native/+/refs/heads/android15-release/vulkan/libvulkan/stubhal.cpp?format=TEXT" | base64 -d > "$DEST/stubhal.cpp"
echo "stubhal.cpp lines: $(wc -l < "$DEST/stubhal.cpp")"
grep -n 'kDevice = {' -A 25 "$DEST/stubhal.cpp" | head -30
