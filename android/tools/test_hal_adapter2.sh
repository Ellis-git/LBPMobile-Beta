#!/usr/bin/env bash
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
cat > "$ROOT/out/android/loader-test/hal_icd.json" <<'EOF'
{
  "file_format_version": "1.0.0",
  "ICD": {
    "library_path": "/data/local/tmp/lbppc/loader-test/libvulkan_icd_hal.so",
    "api_version": "1.3.0"
  }
}
EOF
"$ADB" -s emulator-5554 push "$(cygpath -m "$ROOT/out/android/loader-test/hal_icd.json")" /data/local/tmp/lbppc/loader-test/hal_icd.json >/dev/null
echo '--- probe: our loader + HAL adapter manifest ---'
"$ADB" -s emulator-5554 shell "LD_LIBRARY_PATH=/data/local/tmp/lbppc/loader-test VK_DRIVER_FILES=/data/local/tmp/lbppc/loader-test/hal_icd.json /data/local/tmp/lbppc/loader-test/probe_vulkan"
