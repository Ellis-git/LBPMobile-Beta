#!/usr/bin/env bash
# Load the API-36 gfxstream driver from /data/local/tmp with its own copy of the
# libraries it needs (LD_LIBRARY_PATH), without touching the running system.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
L=$ROOT/android/vulkan-loader-build
DIR=/data/local/tmp/lbppc/v36
"$ADB" -s emulator-5554 shell mkdir -p $DIR
for f in "$L/extract36/v36/lib64/hw/vulkan.ranchu.so" \
         "$L/extract36/v36/lib64/libbase.so" \
         "$L/extract36/v36/lib64/libcutils.so" \
         "$L/extract36/v36/lib64/libdrm.so" \
         "$L/extract36/v36/lib64/libOpenglCodecCommon.so" \
         "$L/extract36/v36/lib64/libutils.so" \
         "$L/extract36/v36/lib64/libc++.so" \
         "$L/extract36/sys36/system/lib64/libnativewindow.so"; do
  "$ADB" -s emulator-5554 push "$(cygpath -m "$f")" $DIR/ >/dev/null
done
"$ADB" -s emulator-5554 shell chmod 755 $DIR/vulkan.ranchu.so
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=$DIR /data/local/tmp/lbppc/loader-test/dlopen_test $DIR/vulkan.ranchu.so"
