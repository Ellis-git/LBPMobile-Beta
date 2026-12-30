#!/usr/bin/env bash
set -uo pipefail
DEST=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/gfxstream
mkdir -p "$DEST"
cd "$DEST"
curl -sf "https://api.github.com/repos/google/gfxstream/git/trees/main?recursive=1" -o tree.json
echo "tree entries: $(grep -c '\"path\"' tree.json)"
grep -o '"path": "[^"]*"' tree.json | sed 's/"path": "//; s/"//' | grep -iE 'OpenglSystemCommon|goldfish_pipe|HostConnection|QemuPipeStream|ProcessPipe|AddressSpaceStream' | head -40
