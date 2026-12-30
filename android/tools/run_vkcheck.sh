#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
CXX=$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/x86_64-linux-android31-clang++
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
OUT=$ROOT/out/android/vkcheck
mkdir -p "$OUT"
"$CXX" -O0 -std=c++20 -o "$(cygpath -m "$OUT/vkcheck")" "$(cygpath -m "$ROOT/android/tools/vkcheck.cpp")" \
  -I"$(cygpath -m "$ROOT/android/prefix/include")" \
  -L"$(cygpath -m "$NDK/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/x86_64-linux-android/31")" \
  -lvulkan -ldl -static-libstdc++ 2>&1 | head -20
"$ADB" -s emulator-5554 push "$(cygpath -m "$OUT/vkcheck")" /data/local/tmp/lbppc/vkcheck >/dev/null
"$ADB" -s emulator-5554 shell chmod 755 /data/local/tmp/lbppc/vkcheck
echo '--- exact bbgpu_vulkan_ready() logic on the device ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/vkcheck
