#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
V=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35/v35
W=$(cygpath -m "$V/lib64/hw/vulkan.ranchu.so")
echo '--- NEEDED of v35 vulkan.ranchu.so ---'
llvm-readelf -d "$W" | grep NEEDED
echo '--- which of those exist in v35/lib64 ---'
for dep in $(llvm-readelf -d "$W" | grep NEEDED | sed 's/.*\[\(.*\)\]/\1/'); do
  if [ -f "$V/lib64/$dep" ]; then
    echo "v35 has $dep"
  else
    echo "v35 lacks $dep (system lib)"
  fi
done
