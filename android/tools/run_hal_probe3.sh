#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
INC=$ROOT/android/vulkan-loader-build/headers-install/include
OUT=$ROOT/out/android/loader-test
mkdir -p "$OUT"
"$CC" -O2 -I"$(cygpath -m "$INC")" -o "$(cygpath -m "$OUT/hal_probe3")" "$(cygpath -m "$ROOT/android/tools/hal_probe3.c")"
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/hal_probe3")" /data/local/tmp/lbppc/loader-test/hal_probe3 >/dev/null
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/loader-test/hal_probe3
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe3
