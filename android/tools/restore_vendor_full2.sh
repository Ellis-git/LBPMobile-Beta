#!/usr/bin/env bash
# Full restore of /vendor/lib64 (remounts first; overlayfs is lost on reboot).
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 root >/dev/null
sleep 2
"$ADB" -s emulator-5554 wait-for-device
"$ADB" -s emulator-5554 remount
check_push() { # file remote
  out=$("$ADB" -s emulator-5554 push "$(cygpath -m "$1")" "$2" 2>&1)
  case "$out" in *"1 file pushed"*) echo "restored $2";; *) echo "PUSH FAILED $2: $out";; esac
}
RESTORE="libGLESv1_enc.so libGLESv2_enc.so lib_renderControl_enc.so libOpenglCodecCommon.so libdrm.so libandroidemu.so libOpenglSystemCommon.so"
DELETE="libc++.so libcutils.so libbase.so libutils.so libnativewindow.so"
for f in $RESTORE; do
  [ -f "$BAK/$f" ] && check_push "$BAK/$f" /vendor/lib64/$f
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f" >/dev/null 2>&1
done
[ -f "$BAK/vulkan.ranchu.so" ] && check_push "$BAK/vulkan.ranchu.so" /vendor/lib64/hw/vulkan.ranchu.so
"$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/hw/vulkan.ranchu.so; restorecon /vendor/lib64/hw/vulkan.ranchu.so" >/dev/null 2>&1
for f in $DELETE; do
  "$ADB" -s emulator-5554 shell "rm -f /vendor/lib64/$f" >/dev/null 2>&1
  echo "removed $f"
done
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/hw/vulkan.ranchu.so /vendor/lib64/libc++.so 2>&1'
