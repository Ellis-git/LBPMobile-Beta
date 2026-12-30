#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 shell logcat -c
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe3 2>&1 | head -3
echo '--- logcat ---'
"$ADB" -s emulator-5554 shell logcat -d -v brief 2>&1 | grep -iE 'sphal|vulkan|dlopen|HAL' | tail -10
