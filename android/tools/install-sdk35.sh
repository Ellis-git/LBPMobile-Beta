#!/usr/bin/env bash
# Download the API 35 google_apis x86_64 system image (for an AVD whose guest
# Vulkan loader reports 1.3) and accept licences. Run from MSYS2 bash:
#   bash android/tools/install-sdk35.sh
set -euo pipefail
export PATH="/c/msys64/usr/bin:/c/msys64/clang64/bin:$PATH"
SDKMANAGER="/c/Users/pc/AppData/Local/Android/Sdk/cmdline-tools/latest/bin/sdkmanager.bat"
yes | "$SDKMANAGER" --licenses >/dev/null 2>&1 || true
"$SDKMANAGER" 'system-images;android-35;google_apis;x86_64'
echo "installed: $(ls -d /c/Users/pc/AppData/Local/Android/Sdk/system-images/android-35/google_apis/x86_64 2>/dev/null)"
