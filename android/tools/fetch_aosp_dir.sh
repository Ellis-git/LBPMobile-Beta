#!/usr/bin/env bash
set -euo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build
mkdir -p aosp
curl -sf "https://android.googlesource.com/platform/frameworks/native/+/refs/heads/android15-release/vulkan/libvulkan/" > aosp/dir.html
grep -o 'vulkan/libvulkan/[A-Za-z0-9_.-]*' aosp/dir.html | sort -u | head -40
