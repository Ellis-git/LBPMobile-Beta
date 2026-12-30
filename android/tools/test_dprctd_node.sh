#!/usr/bin/env bash
# Test: give the newer gfxstream driver the /dev/goldfish_pipe_dprctd node it
# expects (aliased to the existing goldfish pipe) and see if it connects.
set -uo pipefail
export MSYS2_ARG_CONV_EXCL='*'
ADB=/c/Users/pc/AppData/Local/Android/Sdk/platform-tools/adb.exe
"$ADB" -s emulator-5554 root >/dev/null
sleep 2
"$ADB" -s emulator-5554 wait-for-device
"$ADB" -s emulator-5554 shell 'rm -f /dev/goldfish_pipe_dprctd; mknod /dev/goldfish_pipe_dprctd c 10 122; chmod 666 /dev/goldfish_pipe_dprctd; ls -la /dev/goldfish_pipe_dprctd'
echo '--- probe with the v35 stack ---'
"$ADB" -s emulator-5554 shell /data/local/tmp/lbppc/loader-test/hal_probe2 2>&1 | head -12
