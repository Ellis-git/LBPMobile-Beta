#!/usr/bin/env bash
set -uo pipefail
NDKBIN=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin
export PATH="/c/msys64/clang64/bin:$NDKBIN:/c/Program Files/CMake/bin:$PATH"
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
LOG=$ROOT/android/build-vulkan-fix.log
: > "$LOG"
cd "$ROOT" || exit 1
echo "=== BUILD START $(date) ===" >> "$LOG"
bash android/build-android.sh >> "$LOG" 2>&1 || { echo "BUILD_FAILED" >> "$LOG"; exit 1; }
echo "=== APK START $(date) ===" >> "$LOG"
bash android/make-apk.sh >> "$LOG" 2>&1 || { echo "APK_FAILED" >> "$LOG"; exit 1; }
echo "=== INSTALL START $(date) ===" >> "$LOG"
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 install -r "$(cygpath -m "$ROOT/out/android/LBPPC.apk")" >> "$LOG" 2>&1
echo "=== DONE $(date) ===" >> "$LOG"
