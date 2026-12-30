#!/usr/bin/env bash
# Print the dependency closure of the v35 Vulkan driver that lives in v35/lib64.
set -uo pipefail
export PATH=/c/msys64/clang64/bin:$PATH
V35=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build/extract35/v35/lib64
seen=""
queue="hw/vulkan.ranchu.so"
while [ -n "$queue" ]; do
  lib=${queue%% *}
  if [ "$queue" = "$lib" ]; then queue=""; else queue=${queue#* }; fi
  case " $seen " in *" $lib "*) continue ;; esac
  seen="$seen $lib"
  W=$(cygpath -m "$V35/$lib")
  [ -f "$V35/$lib" ] || { echo "MISSING IN V35: $lib"; continue; }
  echo "IN V35: $lib"
  for dep in $(llvm-readelf -d "$W" | grep NEEDED | sed 's/.*\[\(.*\)\]/\1/'); do
    if [ -f "$V35/$dep" ]; then queue="$queue $dep"; fi
  done
done
