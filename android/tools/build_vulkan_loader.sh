#!/usr/bin/env bash
# Build a modern Vulkan loader (libvulkan.so) for Android x86_64 with the NDK.
# The API-31 system image's loader caps the instance at Vulkan 1.1, which leaves
# every 1.2/1.3 core entry point null even though gfxstream's driver is newer.
set -euo pipefail
WORK=/c/Users/pc/Desktop/LBPMobile-androidfiles/android/vulkan-loader-build
NDK=/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358
cd "$WORK"
cmake -S Vulkan-Loader -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=x86_64 -DANDROID_PLATFORM=android-31 \
  -DVULKAN_HEADERS_INSTALL_DIR="$WORK/headers-install" \
  -DUPDATE_DEPS=OFF -DBUILD_TESTS=OFF -DENABLE_WERROR=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --target vulkan
ls -la build/loader/libvulkan.so
