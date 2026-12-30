#!/usr/bin/env bash
# Install the API-35 gfxstream Vulkan HAL driver into the running API-31 AVD
# (/vendor), keeping a backup of the originals in android/vendor-backup/.
# The API-31 driver is Vulkan 1.1 only; the API-35 one implements 1.2/1.3.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
V35=$ROOT/android/vulkan-loader-build/extract35/v35/lib64
BAK=$ROOT/android/vendor-backup
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
mkdir -p "$BAK"
"$ADB" -s emulator-5554 root
sleep 3
"$ADB" -s emulator-5554 wait-for-device
"$ADB" -s emulator-5554 remount
echo "--- backup current driver ---"
if [ ! -f "$BAK/vulkan.ranchu.so" ]; then
  "$ADB" -s emulator-5554 pull /vendor/lib64/hw/vulkan.ranchu.so "$(cygpath -m "$BAK/vulkan.ranchu.so")"
fi
echo "--- push v35 driver ---"
"$ADB" -s emulator-5554 push "$(cygpath -m "$V35/hw/vulkan.ranchu.so")" /vendor/lib64/hw/vulkan.ranchu.so
"$ADB" -s emulator-5554 shell "chmod 644 /vendor/lib64/hw/vulkan.ranchu.so; restorecon /vendor/lib64/hw/vulkan.ranchu.so"
echo "--- probe via hw_get_module ---"
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | head -40
