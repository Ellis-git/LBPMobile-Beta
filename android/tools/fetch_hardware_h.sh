#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
export PATH=/c/msys64/clang64/bin:$PATH
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
# hardware.h (android12)
curl -sf "https://android.googlesource.com/platform/hardware/libhardware/+/refs/heads/android12-release/include/hardware/hardware.h?format=TEXT" | base64 -d > "$ROOT/android/vulkan-loader-build/hal/hardware/hardware.h"
echo "hardware.h lines: $(wc -l < "$ROOT/android/vulkan-loader-build/hal/hardware/hardware.h")"
grep -n 'hw_device_t {' -A 14 "$ROOT/android/vulkan-loader-build/hal/hardware/hardware.h" | head -20
# strings in the ICD
echo '--- ICD strings vk0/vulkan ---'
strings "$ROOT/android/vulkan-loader-build/icd/vulkan.ranchu.so" | grep -i '^vk0$\|vulkan' | head
