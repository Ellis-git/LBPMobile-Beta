#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/aosp12
grep -n 'hw_get_module' driver.cpp driver.h stubhal.cpp
grep -n 'methods' driver.cpp | head -5
grep -n 'hwvulkan_device_t' driver.cpp driver.h stubhal.cpp | head
grep -n 'open(' driver.cpp | head -5
