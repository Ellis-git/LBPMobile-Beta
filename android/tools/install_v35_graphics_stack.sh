#!/usr/bin/env bash
# Install the v35 gfxstream Vulkan driver and its v35 dependency closure into
# /vendor/lib64 of the running AVD. Every replaced file is backed up first.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V35=$ROOT/android/vulkan-loader-build/extract35/v35/lib64
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
mkdir -p "$BAK"
LIBS="libcutils.so libGLESv1_enc.so libGLESv2_enc.so lib_renderControl_enc.so libOpenglCodecCommon.so libbase.so libdrm.so libc++.so libandroidemu.so libutils.so"
for f in $LIBS; do
  if "$ADB" -s emulator-5554 shell "test -f /vendor/lib64/$f" ; then
    if [ ! -f "$BAK/$f" ]; then
      "$ADB" -s emulator-5554 pull /vendor/lib64/$f "$(cygpath -m "$BAK/$f")" >/dev/null 2>&1
      echo "backed up $f"
    fi
  fi
  "$ADB" -s emulator-5554 push "$(cygpath -m "$V35/$f")" /vendor/lib64/$f >/dev/null 2>&1
  "$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/$f; restorecon /vendor/lib64/$f"
  echo "installed $f"
done
echo '--- probe ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | tail -40
