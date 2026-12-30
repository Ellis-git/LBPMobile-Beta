#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
for f in libgraphicsenv.so libSurfaceFlingerProp.so libnativebridge_lazy.so libnativeloader_lazy.so libui.so libutils.so libbase.so libhidlbase.so libcutils.so libsync.so libhardware.so libvndksupport.so libnativewindow.so libziparchive.so libz.so android.hardware.configstore@1.0.so android.hardware.configstore-utils.so android.hardware.graphics.common@1.0.so libgrallocusage.so libc++.so; do
  r=$("$ADB" -s emulator-5554 shell "ls /system/lib64/$f 2>/dev/null || ls /vendor/lib64/$f 2>/dev/null" | tr -d "\r")
  if [ -n "$r" ]; then echo "OK   $f -> $r"; else echo "MISS $f"; fi
done
