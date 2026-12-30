#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:/c/Python315:$PATH
cd /c/Users/pc/Desktop/LBPMobile-androidfiles
./android/build-android.sh > /c/Users/pc/Desktop/LBPMobile-androidfiles/out/android/build.log 2>&1
code=$?
tail -5 /c/Users/pc/Desktop/LBPMobile-androidfiles/out/android/build.log
echo "build exit=$code"
ls -la /c/Users/pc/Desktop/LBPMobile-androidfiles/out/android/gpu/libmain.so
