#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
SRC=$ROOT/android/vulkan-loader-build/extract36/sys36/system/lib64/libnativewindow.so
"$ADB" -s emulator-5554 push "$(cygpath -m "$SRC")" /vendor/lib64/libnativewindow.so >/dev/null
"$ADB" -s emulator-5554 shell 'chmod 644 /vendor/lib64/libnativewindow.so; restorecon /vendor/lib64/libnativewindow.so'
"$ADB" -s emulator-5554 shell logcat -c
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe3 2>&1 | head -12
echo '--- logcat ---'
"$ADB" -s emulator-5554 shell logcat -d -v brief 2>&1 | grep -iE 'sphal|vulkan|dlopen' | tail -6
