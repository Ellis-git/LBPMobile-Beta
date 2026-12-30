#!/usr/bin/env bash
set -euo pipefail
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35
cd "$WORK"
SEVENZ="/c/Program Files/7-Zip/7z.exe"
mkdir -p sysroot
"$SEVENZ" x -y system.img 'system/lib64/libvulkan.so' -osysroot >/dev/null
ls -la sysroot/system/lib64/
