#!/usr/bin/env bash
# Build probe_vulkan for Android x86_64, push it with the freshly built loader
# and run it on the emulator against the gfxstream ICD.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/loader-test
mkdir -p "$OUT"
"$CC" -O2 -o "$(cygpath -m "$OUT/probe_vulkan")" "$(cygpath -m "$ROOT/android/tools/probe_vulkan.c")"
cp "$ROOT/android/vulkan-loader-build/build/loader/libvulkan.so" "$OUT/libvulkan.so"
"$ADB" -s emulator-5554 shell mkdir -p /data/local/tmp/lbppc/loader-test
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/probe_vulkan")" /data/local/tmp/lbppc/loader-test/probe_vulkan
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/libvulkan.so")" /data/local/tmp/lbppc/loader-test/libvulkan.so
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/loader-test/probe_vulkan
echo '--- run with our loader ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test/probe_vulkan"
for api in 1 2 3; do
  echo "--- our loader, api 1.$api ---"
  "$ADB" -s emulator-5554 shell "PROBE_API=$api LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test/probe_vulkan"
done
echo '--- our loader, api 1.1, loader debug ---'
"$ADB" -s emulator-5554 shell "PROBE_API=1 VK_LOADER_DEBUG=error,warn,info LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test/probe_vulkan" 2>&1 | head -60
echo '--- run with system loader (reference) ---'
"$ADB" -s emulator-5554 shell "VK_DRIVER_FILES=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test/probe_vulkan"
echo '--- ICD directly ---'
"$ADB" -s emulator-5554 shell "PROBE_ICD=/vendor/lib64/hw/vulkan.ranchu.so /data/local/tmp/lbppc/loader-test/probe_vulkan"
