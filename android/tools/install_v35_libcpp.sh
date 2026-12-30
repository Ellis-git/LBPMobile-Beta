#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V35=$ROOT/android/vulkan-loader-build/extract35/v35/lib64
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
mkdir -p "$BAK"
echo '--- existing /vendor/lib64/libc++.so? ---'
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/libc++.so 2>&1'
if "$ADB" -s emulator-5554 shell 'test -f /vendor/lib64/libc++.so' ; then
  if [ ! -f "$BAK/libc++.so" ]; then
    "$ADB" -s emulator-5554 pull /vendor/lib64/libc++.so "$(cygpath -m "$BAK/libc++.so")"
  fi
fi
"$ADB" -s emulator-5554 push "$(cygpath -m "$V35/libc++.so")" /vendor/lib64/libc++.so
"$ADB" -s emulator-5554 shell 'chmod 644 /vendor/lib64/libc++.so; restorecon /vendor/lib64/libc++.so'
echo '--- probe ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | tail -20
