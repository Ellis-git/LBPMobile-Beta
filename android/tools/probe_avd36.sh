#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5556 shell mkdir -p /data/local/tmp/lbppc
"$ADB" -s emulator-5556 push "$(cygpath -m "$ROOT/out/android/loader-test/probe_vulkan")" /data/local/tmp/lbppc/probe_vulkan >/dev/null
"$ADB" -s emulator-5556 shell chmod 755 /data/local/tmp/lbppc/probe_vulkan
echo '--- probe on the Android 16 AVD (system loader) ---'
"$ADB" -s emulator-5556 shell /data/local/tmp/lbppc/probe_vulkan
