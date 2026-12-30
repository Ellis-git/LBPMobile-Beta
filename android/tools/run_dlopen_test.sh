#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/loader-test
mkdir -p "$OUT"
"$CC" -O2 -o "$(cygpath -m "$OUT/dlopen_test")" "$(cygpath -m "$ROOT/android/tools/dlopen_test.c")"
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/dlopen_test")" /data/local/tmp/lbppc/loader-test/dlopen_test >/dev/null
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/loader-test/dlopen_test
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/dlopen_test /vendor/lib64/hw/vulkan.ranchu.so
