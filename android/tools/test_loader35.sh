#!/usr/bin/env bash
# Try the API-35 system loader binary on the API-31 emulator (probe only).
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
SRC=$ROOT/android/vulkan-loader-build/extract35/sysroot/system/lib64/libvulkan.so
OUT=$ROOT/out/android/loader-test35
mkdir -p "$OUT"
cp "$SRC" "$OUT/libvulkan.so"
"$ADB" -s emulator-5554 shell mkdir -p /data/local/tmp/lbppc/loader-test35
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/libvulkan.so")" /data/local/tmp/lbppc/loader-test35/libvulkan.so >/dev/null
"$ADB" -s emulator-5554 push "$(cygpath -m "$ROOT/out/android/loader-test/probe_vulkan")" /data/local/tmp/lbppc/loader-test35/probe_vulkan >/dev/null
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/loader-test35/probe_vulkan
echo '--- API-35 loader on API-31 device ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test35 VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test35/probe_vulkan"
echo '--- without VK_DRIVER_FILES (HAL discovery) ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test35 /data/local/tmp/lbppc/loader-test35/probe_vulkan"
