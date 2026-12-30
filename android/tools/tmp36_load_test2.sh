#!/usr/bin/env bash
# Build the compat stub and retry loading the API-36 driver from /data/local/tmp.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CC=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/loader-test
DIR=/data/local/tmp/lbppc/v36
mkdir -p "$OUT"
"$CC" -O2 -shared -fPIC -o "$(cygpath -m "$OUT/liblbppc_compat.so")" "$(cygpath -m "$ROOT/android/tools/stub_compat.c")"
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/liblbppc_compat.so")" $DIR/ >/dev/null
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=$DIR LD_PRELOAD=$DIR/liblbppc_compat.so /data/local/tmp/lbppc/loader-test/dlopen_test $DIR/vulkan.ranchu.so"
