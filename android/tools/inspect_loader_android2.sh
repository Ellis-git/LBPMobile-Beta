#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/Vulkan-Loader
echo '--- vk_loader_wsi.c ANDROID ---'
grep -n 'ANDROID' loader/generated/vk_loader_wsi.c | head -20
echo '--- wsi.c android ---'
grep -n -i 'android' loader/wsi.c | head -20
echo '--- vk_loader_extensions.c android ---'
grep -n 'ANDROID' loader/generated/vk_loader_extensions.c | head -10
