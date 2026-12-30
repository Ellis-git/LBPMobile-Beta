#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V35=$ROOT/android/vulkan-loader-build/extract35/v35/lib64
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
for f in libOpenglSystemCommon.so; do
  if "$ADB" -s emulator-5554 shell "test -f /vendor/lib64/$f" && [ ! -f "$BAK/$f" ]; then
    "$ADB" -s emulator-5554 pull /vendor/lib64/$f "$(cygpath -m "$BAK/$f")" >/dev/null 2>&1
  fi
  "$ADB" -s emulator-5554 push "$(cygpath -m "$V35/$f")" /vendor/lib64/$f >/dev/null 2>&1
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f" >/dev/null 2>&1
done
"$ADB" -s emulator-5554 shell logcat -c
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | head -3
echo '--- logcat ---'
"$ADB" -s emulator-5554 shell logcat -d -v brief 2>&1 | grep -i 'vulkan\|gfxstream\|goldfish\|vsock\|pipe\|MESA' | tail -12
