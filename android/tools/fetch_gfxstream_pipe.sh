#!/usr/bin/env bash
set -uo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/gfxstream
mkdir -p "$DEST/src"
cd "$DEST/src"
BASE="https://raw.githubusercontent.com/google/gfxstream/main/guest/OpenglSystemCommon"
for f in QemuPipeStream.cpp QemuPipeStream.h HostConnection.cpp ProcessPipe.cpp VirtioGpuPipeStream.cpp; do
  curl -sf "$BASE/$f" -o "$f" && echo "got $f ($(wc -l < "$f") lines)" || echo "missing $f"
done
echo '--- device paths and logic in QemuPipeStream.cpp ---'
grep -n 'goldfish_pipe\|qemu_pipe\|vsock\|dprctd\|open(\|connect(' QemuPipeStream.cpp | head -40
