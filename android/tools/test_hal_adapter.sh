#!/usr/bin/env bash
# Build the HAL->ICD adapter and test it with our modern loader on the emulator.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/loader-test
mkdir -p "$OUT"
INC=$ROOT/android/vulkan-loader-build/headers-install/include
"$CC" -O2 -shared -fPIC -I"$(cygpath -m "$INC")" \
  -o "$(cygpath -m "$OUT/libvulkan_icd_hal.so")" \
  "$(cygpath -m "$ROOT/android/tools/hal_icd_adapter.c")"
echo "adapter built"
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/libvulkan_icd_hal.so")" /data/local/tmp/lbppc/loader-test/libvulkan_icd_hal.so >/dev/null
echo '--- probe: our loader + HAL adapter ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/data/local/tmp/lbppc/loader-test/libvulkan_icd_hal.so /data/local/tmp/lbppc/loader-test/probe_vulkan"
