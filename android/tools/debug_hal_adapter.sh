#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/data/local/tmp/lbppc/loader-test/libvulkan_icd_hal.so VK_LOADER_DEBUG=error,warn,driver /data/local/tmp/lbppc/loader-test/probe_vulkan" 2>&1 | grep -v 'XDG\|HOME\|non-secure' | head -40
