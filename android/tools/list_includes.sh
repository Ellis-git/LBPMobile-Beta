#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/aosp12
grep -h '#include' *.cpp *.h | sort -u
