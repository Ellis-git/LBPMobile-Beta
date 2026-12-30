#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/Vulkan-Loader
grep -n 'ANDROID' loader/loader.c loader/wsi.h CMakeLists.txt | head -40
echo '--- wsi files ---'
ls loader | grep -i 'wsi\|android'
