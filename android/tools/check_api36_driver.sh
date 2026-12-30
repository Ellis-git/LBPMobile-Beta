#!/usr/bin/env bash
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
ROOT=/c/Users/pc/Desktop/LBPMobile-androidfiles
D=$ROOT/android/vulkan-loader-build/extract36/v36/lib64/hw/vulkan.ranchu.so
W=$(cygpath -m "$D")
echo '--- NEEDED ---'
llvm-readelf -d "$W" | grep NEEDED
echo '--- 1.2/1.3 entry-point strings ---'
strings "$W" | grep -E '^vk(GetSemaphoreCounterValue|WaitSemaphores|SignalSemaphore|CmdBeginRendering|CmdEndRendering|QueueSubmit2|CmdPipelineBarrier2|CmdCopyBuffer2|GetDeviceImageMemoryRequirements)$' | sort -u
