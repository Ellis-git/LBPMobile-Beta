#!/usr/bin/env bash
# Install the API-36 (Aug 2025) gfxstream Vulkan driver into the running AVD and
# probe it. Everything replaced is restorable with restore_vendor.sh.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V36=$ROOT/android/vulkan-loader-build/extract36/v36/lib64
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 root >/dev/null
sleep 2
"$ADB" -s emulator-5554 wait-for-device
"$ADB" -s emulator-5554 remount
"$ADB" -s emulator-5554 shell 'rm -f /dev/goldfish_pipe_dprctd; mknod /dev/goldfish_pipe_dprctd c 10 122; chmod 666 /dev/goldfish_pipe_dprctd'
for f in libbase.so libcutils.so libdrm.so libOpenglCodecCommon.so libutils.so libc++.so hw/vulkan.ranchu.so; do
  out=$("$ADB" -s emulator-5554 push "$(cygpath -m "$V36/$f")" /vendor/lib64/$f 2>&1)
  case "$out" in *"1 file pushed"*) ;; *) echo "PUSH FAILED $f: $out";; esac
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f" >/dev/null 2>&1
done
"$ADB" -s emulator-5554 shell 'ls -la /vendor/lib64/hw/vulkan.ranchu.so'
echo '--- core-name probe ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe 2>&1 | tail -35
echo '--- api/proc-addr probe ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe3 2>&1
