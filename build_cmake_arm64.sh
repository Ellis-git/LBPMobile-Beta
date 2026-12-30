#!/bin/bash
set -euo pipefail

export PATH="/c/msys64/clang64/bin:/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains\llvm\prebuilt\windows-x86_64/bin:/usr/bin:/bin"

ROOT="/c/Users/pc/Desktop/LBPMobile-androidfiles"
OUT="${ROOT}/androidarm64/out/gpu"
PREFIX="${ROOT}/androidarm64/prefix"
NDK="/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358"

rm -rf "${OUT}"
mkdir -p "${OUT}"

cd "${OUT}"

/c/msys64/clang64/bin/cmake.exe -S "${ROOT}/gpu" -B "${OUT}" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="${NDK}/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-26 \
    -DANDROID_STL=c++_static \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="${PREFIX};${ROOT}/androidarm64/build/zydis" \
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=NEVER \
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=NEVER \
    -DVulkan_INCLUDE_DIR="${PREFIX}/include" \
    -DVulkan_LIBRARY="${NDK}/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/aarch64-linux-android/26/libvulkan.so" \
    -DGLSLANG_COMPILER="/c/msys64/clang64/bin/glslangValidator.exe" \
    -DBB_HOST_PROTOC="${ROOT}/android/host/bin/protoc.exe" \
    -DBB_LTO=OFF \
    -DBB_PGO=off \
    -DBoost_DIR="${PREFIX}/lib/cmake/Boost-1.92.0" \
    -DCMAKE_SYSROOT="${NDK}/toolchains/llvm/prebuilt/windows-x86_64/sysroot" \
    -DCMAKE_LIBRARY_PATH="${NDK}/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib" \
    -DCMAKE_INCLUDE_PATH="${NDK}/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/include" \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,-Bdynamic -lm" \
    -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-Bdynamic -lm" \
    -DCMAKE_MODULE_LINKER_FLAGS="-Wl,-Bdynamic -lm" \
    -DCMAKE_C_COMPILER_WORKS=TRUE \
    -DCMAKE_CXX_COMPILER_WORKS=TRUE \
    -DCMAKE_TRY_COMPILE_CONFIGURATION=Release \
    -DCMAKE_C_FLAGS="-Xclang -nobuiltininc" \
    -DCMAKE_CXX_FLAGS="-Xclang -nobuiltininc" \
    -DOPENSSL_ROOT_DIR="${PREFIX}" \
    -DOPENSSL_CRYPTO_LIBRARY="${PREFIX}/lib/libcrypto.a" \
    -DOPENSSL_SSL_LIBRARY="${PREFIX}/lib/libssl.a" \
    -DMINIUPNPC_LIBRARY="${PREFIX}/lib/libminiupnpc.a"

echo "CMAKE CONFIGURE DONE"

/c/msys64/clang64/bin/ninja.exe -C "${OUT}" -j4 main 2>&1

echo "BUILD DONE"
ls -lh "${OUT}/libmain.so"
