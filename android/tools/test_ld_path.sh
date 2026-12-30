#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/libc++.so /system/lib64/libc++.so 2>&1'
echo '--- with LD_LIBRARY_PATH=/vendor/lib64 ---'
"$ADB" -s emulator-5554 shell 'LD_LIBRARY_PATH=/vendor/lib64 /data/local/tmp/lbppc/loader-test/dlopen_test /vendor/lib64/hw/vulkan.ranchu.so'
