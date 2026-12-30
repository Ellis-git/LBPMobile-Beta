#!/usr/bin/env bash
set -uo pipefail
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
IMG=/c/Users/pc/AppData/Local/Android/Sdk/system-images/android-36/google_apis/x86_64/vendor.img
SEVENZ="/c/Program Files/7-Zip/7z.exe"
"$SEVENZ" l "$(cygpath -m "$IMG")" 2>&1 | grep -iE 'libnativewindow|libhidlbase|libhardware\.so|libsync\.so|libcutils|libbase\.so|libutils\.so|libc\+\+\.so'