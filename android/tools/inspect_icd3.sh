#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ICD=$(cygpath -m "$ROOT/android/vulkan-loader-build/icd/vulkan.ranchu.so")
ls -la "$ICD"
strings "$ICD" | grep -i 'vk0\|vulkan' | head -20
echo '--- hw_device_t rest ---'
sed -n '167,210p' "$ROOT/android/vulkan-loader-build/hal/hardware/hardware.h"
