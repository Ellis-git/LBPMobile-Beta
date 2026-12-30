#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/data/local/tmp/lbppc/loader-test/hal_icd.json /data/local/tmp/lbppc/loader-test/probe_vulkan" 2>&1 | head -10
echo '--- logcat for the HAL load ---'
"$ADB" -s emulator-5554 shell "logcat -d -v brief" 2>&1 | grep -i 'hw_get_module\|vulkan.ranchu\|libdrm\|CANNOT LINK EXECUTABLE\|library .* not found' | tail -15
