#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/hw/vulkan.ranchu.so'
echo '--- full HAL probe ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1
