#!/usr/bin/env bash
set -uo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/gfxstream/src
mkdir -p "$DEST"
cd "$DEST"
BASE="https://raw.githubusercontent.com/google/gfxstream/main/guest/qemupipe"
for f in qemu_pipe_common.cpp qemu_pipe_guest.cpp include/qemu_pipe_bp.h include-types/qemu_pipe_types_bp.h; do
  out=$(basename "$f")
  curl -sf "$BASE/$f" -o "$out" && echo "got $out ($(wc -l < "$out") lines)" || echo "missing $f"
done
echo '--- device / transport selection ---'
grep -n 'goldfish_pipe\|qemu_pipe\|vsock\|dprctd\|open(\|__system_property\|getenv' qemu_pipe_common.cpp qemu_pipe_guest.cpp | head -60
