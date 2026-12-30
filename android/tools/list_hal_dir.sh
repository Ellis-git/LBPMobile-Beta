#!/usr/bin/env bash
set -uo pipefail
curl -sS "https://android.googlesource.com/platform/hardware/libhardware/+/refs/heads/android12-release/include/hardware/" -o /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal/dir.html
grep -o 'include/hardware/[A-Za-z0-9_.-]*' /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/hal/dir.html | sort -u
