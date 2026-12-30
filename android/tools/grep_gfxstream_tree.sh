#!/usr/bin/env bash
set -uo pipefail
cd /c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/gfxstream
grep -o '"path": "[^"]*"' tree.json | sed 's/"path": "//; s/"$//' | grep -iE 'qemu_pipe|goldfish' | head -30
