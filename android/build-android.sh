#!/usr/bin/env bash
# Configure and build the Android libmain.so (runtime + bbgpu) with the NDK.
# Run from MSYS2 CLANG64 after build-deps.sh. Only writes under out/android/.
set -euo pipefail
# A login MSYS2 shell exports CPATH pointing at the host headers; they must never
# leak into the Android build (time.h and friends would shadow the sysroot's).
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH OBJC_INCLUDE_PATH
# Use the PATH that was set in the calling environment (e.g. by build-with-path.bat).
# Do not override PATH here to avoid bringing in MSYS2 library paths.
ROOT=$(cd -- "$(dirname -- "$0")/.." && pwd)
WIN_ROOT=$(cygpath -m "$ROOT")
ABI="${LBPPC_ANDROID_ABI:-x86_64}"
case "$ABI" in
    x86_64)
        NDK_TRIPLE=x86_64-linux-android
        PREFIX="$ROOT/android/prefix"
        DEFAULT_OUT="$ROOT/out/android/gpu"
        ;;
    arm64-v8a)
        NDK_TRIPLE=aarch64-linux-android
        PREFIX="$ROOT/androidarm64/prefix"
        DEFAULT_OUT="$ROOT/androidarm64/out/gpu"
        ;;
    *) echo "Unsupported Android ABI: $ABI" >&2; exit 1 ;;
esac
PREFIX_WIN=$(cygpath -m "$PREFIX")
HOST_BIN="$ROOT/android/host/bin"
HOST_BIN_WIN="$WIN_ROOT/android/host/bin"
OUT="${LBPPC_ANDROID_BUILD_DIR:-$DEFAULT_OUT}"

SDK=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}
if [[ -z $SDK ]]; then SDK="$(cygpath -u "${LOCALAPPDATA:-C:/Users/pc/AppData/Local}")/Android/Sdk"; fi
NDK="$SDK/ndk/28.2.13676358"
NDK_WIN=$(cygpath -m "$NDK")
TOOLCHAIN="$NDK_WIN/build/cmake/android.toolchain.cmake"
VULKAN_LIB="$NDK_WIN/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib/$NDK_TRIPLE/28/libvulkan.so"
GLSLANG="C:/msys64/clang64/bin/glslangValidator.exe"

[[ -f "$PREFIX/lib/libSDL3.so" ]] || { echo "Missing $PREFIX/lib/libSDL3.so - run build-deps.sh" >&2; exit 1; }
mkdir -p "$OUT"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"
# Do not prepend MSYS2 path; use NDK toolchain exclusively to avoid
# incompatible system libraries (libm, libz, etc.).

# Restore the Android libmain.so target in the project's shared CMake graph
# before configuring the cross-build.
"C:/Python315/python.exe" "$ROOT/android/patch_cmake_android.py"

# Resolve Android dependency packages from the cross root/prefix. NEVER can
# import host MSYS libraries (for example libZycore.dll) into libmain.so.
cmake -S "$ROOT/gpu" -B "$OUT" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" -DANDROID_ABI="$ABI" \
    -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PREFIX_WIN" \
    -DCMAKE_SYSTEM_PREFIX_PATH="$PREFIX_WIN" \
    -DCMAKE_SYSTEM_INCLUDE_PATH="$PREFIX_WIN/include" \
    -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH \
    -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
    -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=NEVER \
    -DVulkan_INCLUDE_DIR="$PREFIX_WIN/include" -DVulkan_LIBRARY="$VULKAN_LIB" \
    -DGLSLANG_COMPILER="$GLSLANG" -DBB_HOST_PROTOC="$HOST_BIN_WIN/protoc.exe" \
    -DBB_LTO=OFF -DBB_PGO=off -DBoost_DIR="$PREFIX_WIN/lib/cmake/Boost-1.92.0" \
    -DZydis_DIR="$PREFIX_WIN/lib/cmake/zydis" \
    -DZycore_DIR="$PREFIX_WIN/lib/cmake/zycore" \
    -DMINIUPNPC_LIBRARY="$PREFIX_WIN/lib/libminiupnpc.a" \
    -DMINIUPNPC_INCLUDE="$PREFIX_WIN/include/miniupnpc" \
    -DVMA_INCLUDE_DIR="$PREFIX_WIN/include" \
    -DOPENSSL_CRYPTO_LIBRARY="$PREFIX_WIN/lib/libcrypto.a" \
    -DOPENSSL_SSL_LIBRARY="$PREFIX_WIN/lib/libssl.a" \
    -DOPENSSL_INCLUDE_DIR="$PREFIX_WIN/include" \
    -DCMAKE_SYSROOT="/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/sysroot" \
    -DCMAKE_LIBRARY_PATH="$PREFIX_WIN/lib;/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/lib" \
    -DCMAKE_INCLUDE_PATH="/c/Users/pc/AppData/Local/Android/Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/include" \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,-Bdynamic -lm -L$PREFIX_WIN/lib" \
    -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-Bdynamic -lm -L$PREFIX_WIN/lib" \
    -DCMAKE_MODULE_LINKER_FLAGS="-Wl,-Bdynamic -lm -L$PREFIX_WIN/lib"
cmake --build "$OUT" -j4 --target main
ls -lh "$OUT/libmain.so"
