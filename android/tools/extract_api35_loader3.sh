#!/usr/bin/env bash
set -euo pipefail
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35
cd "$WORK"
SEVENZ="/c/Program Files/7-Zip/7z.exe"
mkdir -p sysroot
if [ ! -f sysroot/lib64/libvulkan.so ]; then
  # extract only the loader (and anything else under lib64 matching vulkan)
  "$SEVENZ" x -y system.img 'lib64/libvulkan.so' -osysroot >/dev/null || true
fi
ls -la sysroot/lib64/ 2>/dev/null || echo "not found - listing candidates"
"$SEVENZ" l system.img 2>/dev/null | grep -i vulkan | head -10 || true
