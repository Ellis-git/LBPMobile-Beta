#!/usr/bin/env bash
# Reinstall the v35 graphics stack after a reboot (overlayfs needs adb remount),
# alias /dev/goldfish_pipe_dprctd, and probe the HAL.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V35=$ROOT/android/vulkan-loader-build/extract35/v35/lib64
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 root >/dev/null
sleep 2
"$ADB" -s emulator-5554 wait-for-device
"$ADB" -s emulator-5554 remount
"$ADB" -s emulator-5554 shell 'rm -f /dev/goldfish_pipe_dprctd; mknod /dev/goldfish_pipe_dprctd c 10 122; chmod 666 /dev/goldfish_pipe_dprctd'
for f in hw/vulkan.ranchu.so libcutils.so libGLESv1_enc.so libGLESv2_enc.so lib_renderControl_enc.so libOpenglCodecCommon.so libbase.so libdrm.so libc++.so libandroidemu.so libutils.so libOpenglSystemCommon.so; do
  out=$("$ADB" -s emulator-5554 push "$(cygpath -m "$V35/$f")" /vendor/lib64/$f 2>&1)
  case "$out" in *"1 file pushed"*) ;; *) echo "PUSH FAILED $f: $out";; esac
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f" >/dev/null 2>&1
done
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/hw/vulkan.ranchu.so'
echo '--- probe with the v35 stack ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | head -30
