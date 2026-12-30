#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/aosp12
grep -n 'GetDeviceProcAddr' driver_gen.cpp driver.cpp driver_gen.h driver.h | head -20
echo '--- how driver_gen fetches device functions (example) ---'
grep -n 'vkCreateCommandPool' driver_gen.cpp | head -3
sed -n "$(grep -n 'VKAPI_ATTR VkResult VKAPI_CALL vkCreateCommandPool' driver_gen.cpp | head -1 | cut -d: -f1),+8p" driver_gen.cpp
