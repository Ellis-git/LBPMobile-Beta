#!/usr/bin/env bash
# Restore /vendor/lib64 to the original API-31 graphics stack.
# Files that existed before are restored from android/vendor-backup;
# files we added (no original) are deleted.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
RESTORE="libGLESv1_enc.so libGLESv2_enc.so lib_renderControl_enc.so libOpenglCodecCommon.so libdrm.so libandroidemu.so libOpenglSystemCommon.so"
DELETE="libc++.so libcutils.so libbase.so libutils.so"
for f in $RESTORE; do
  if [ -f "$BAK/$f" ]; then
    "$ADB" -s emulator-5554 push "$(cygpath -m "$BAK/$f")" /vendor/lib64/$f >/dev/null 2>&1
    "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f" >/dev/null 2>&1
    echo "restored $f"
  else
    echo "no backup for $f"
  fi
done
if [ -f "$BAK/vulkan.ranchu.so" ]; then
  "$ADB" -s emulator-5554 push "$(cygpath -m "$BAK/vulkan.ranchu.so")" /vendor/lib64/hw/vulkan.ranchu.so >/dev/null 2>&1
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/hw/vulkan.ranchu.so; restorecon /vendor/lib64/hw/vulkan.ranchu.so" >/dev/null 2>&1
  echo "restored hw/vulkan.ranchu.so"
fi
for f in $DELETE; do
  "$ADB" -s emulator-5554 shell "rm -f /vendor/lib64/$f" >/dev/null 2>&1
  echo "removed $f"
done
echo '--- verify original driver back ---'
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/hw/vulkan.ranchu.so'
