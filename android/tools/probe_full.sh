#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/loader-test
mkdir -p "$OUT"
"$CC" -O2 -o "$(cygpath -m "$OUT/probe_vulkan")" "$(cygpath -m "$ROOT/android/tools/probe_vulkan.c")"
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/probe_vulkan")" /data/local/tmp/lbppc/loader-test/probe_vulkan >/dev/null
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/loader-test/probe_vulkan
echo '--- full probe output ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/data/local/tmp/lbppc/loader-test/hal_icd.json /data/local/tmp/lbppc/loader-test/probe_vulkan"
echo "exit=$?"
