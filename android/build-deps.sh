#!/usr/bin/env bash
# Cross-build LBPPC's dependencies for an Android ABI.
#
# Run from MSYS2 CLANG64 (bash build-deps.sh). Everything is built into
# android/build and android/hostbuild and installed into android/prefix; nothing
# in the system/MSYS2 package caches is touched. A stamp per dependency means an
# interrupted build resumes without rebuilding what already succeeded. Keep
# jobs at four: the build PC has 4 cores and 16 GiB, about 3.8 GiB free.
set -euo pipefail
ROOT=$(cd -- "$(dirname -- "$0")/.." && pwd)
WIN_ROOT=$(cygpath -m "$ROOT")
SRC="$ROOT/android/src"
ABI="${LBPPC_ANDROID_ABI:-x86_64}"
case "$ABI" in
    x86_64)
        NDK_TRIPLE=x86_64-linux-android
        OPENSSL_TARGET=android-x86_64
        FF_ARCH=x86_64
        FF_CPU=x86-64
        PREFIX="$ROOT/android/prefix"
        ;;
    arm64-v8a)
        NDK_TRIPLE=aarch64-linux-android
        OPENSSL_TARGET=android-arm64
        FF_ARCH=aarch64
        FF_CPU=armv8-a
        PREFIX="$ROOT/androidarm64/prefix"
        BUILD="$ROOT/androidarm64/build"
        STAMPS="$ROOT/androidarm64/stamps"
        ;;
    *) echo "Unsupported Android ABI: $ABI" >&2; exit 1 ;;
esac
if [[ $ABI == x86_64 ]]; then BUILD="$ROOT/android/build/$ABI"; STAMPS="$ROOT/android/stamps/$ABI"; fi
HOST_BUILD="$ROOT/android/hostbuild"
PREFIX_WIN=$(cygpath -m "$PREFIX")
HOST_BIN="$ROOT/android/host/bin"

SDK=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}
if [[ -z $SDK ]]; then SDK="$(cygpath -u "${LOCALAPPDATA:-C:/Users/pc/AppData/Local}")/Android/Sdk"; fi
NDK="$SDK/ndk/28.2.13676358"
[[ -f "$NDK/build/cmake/android.toolchain.cmake" ]] || { echo "No NDK at $NDK" >&2; exit 1; }
NDK_WIN=$(cygpath -m "$NDK")
TOOLCHAIN="$NDK_WIN/build/cmake/android.toolchain.cmake"
LLVM="$NDK/toolchains/llvm/prebuilt/windows-x86_64/bin"
CLANG="$LLVM/clang.exe"
CLANGXX="$LLVM/clang++.exe"
AR="$LLVM/llvm-ar.exe"
BOOST_INC="$(cygpath -m "$ROOT/android/prefix/include")" # Shared, header-only Boost 1.92

mkdir -p "$BUILD" "$HOST_BUILD" "$STAMPS" "$HOST_BIN" "$PREFIX/include" "$PREFIX/lib/pkgconfig"
have() { [[ -f "$STAMPS/$1" ]]; }
done_() { : > "$STAMPS/$1"; echo "== done: $1"; }

# CMake configure/build/install for a target dependency (NDK toolchain, static).
cmake_dep() {
    local name=$1 src=$2; shift 2
    if have "$name"; then echo "== skip: $name"; return 0; fi
    echo "== build: $name"
    cmake -S "$src" -B "$BUILD/$name" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" -DANDROID_ABI="$ABI" \
        -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX_WIN" \
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF "$@"
    cmake --build "$BUILD/$name" -j4
    cmake --install "$BUILD/$name"
    done_ "$name"
}

# --- headers and hand-written package files (no compiler needed) -------------
if ! have headers; then
    cp -r "$SRC/vulkan-headers/include/vulkan" "$PREFIX/include/"
    cp -r "$SRC/vulkan-headers/include/vk_video" "$PREFIX/include/"
    cp "$SRC/vma/include/vk_mem_alloc.h" "$PREFIX/include/"
    cp "$SRC/xxhash/xxhash.h" "$PREFIX/include/"
    cat > "$PREFIX/lib/pkgconfig/libxxhash.pc" <<EOF
prefix=$PREFIX_WIN
includedir=\${prefix}/include
libdir=\${prefix}/lib
Name: xxhash
Description: xxHash
Version: 0.8.3
Cflags: -I\${includedir}
Libs: -L\${libdir} -lxxhash
EOF
    done_ headers
fi
if ! have xxhash; then
    mkdir -p "$BUILD/xxhash"
    "$CLANG" --target="$NDK_TRIPLE"26 -O2 -fPIC -c "$SRC/xxhash/xxhash.c" -o "$BUILD/xxhash/xxhash.o"
    "$AR" rcs "$PREFIX/lib/libxxhash.a" "$BUILD/xxhash/xxhash.o"
    done_ xxhash
fi
if ! have boost; then
    mkdir -p "$PREFIX/lib/cmake/Boost-1.92.0"
    cat > "$PREFIX/lib/cmake/Boost-1.92.0/BoostConfig.cmake" <<EOF
# Header-only Boost for the Android cross build: the headers are portable and
# come from the MSYS2 CLANG64 installation on this PC.
set(Boost_FOUND TRUE)
set(Boost_VERSION 1.92.0)
set(Boost_INCLUDE_DIRS "$BOOST_INC")
foreach(target Boost::headers Boost::boost)
  if(NOT TARGET \${target})
    add_library(\${target} INTERFACE IMPORTED)
    set_property(TARGET \${target} PROPERTY INTERFACE_INCLUDE_DIRECTORIES "$BOOST_INC")
  endif()
endforeach()
EOF
    cat > "$PREFIX/lib/cmake/Boost-1.92.0/BoostConfigVersion.cmake" <<'EOF'
set(PACKAGE_VERSION "1.92.0")
if(PACKAGE_VERSION VERSION_LESS PACKAGE_FIND_VERSION)
  set(PACKAGE_VERSION_COMPATIBLE FALSE)
else()
  set(PACKAGE_VERSION_COMPATIBLE TRUE)
  if(PACKAGE_FIND_VERSION VERSION_EQUAL PACKAGE_VERSION)
    set(PACKAGE_VERSION_EXACT TRUE)
  endif()
endif()
EOF
    done_ boost
fi

# --- libraries with a CMake install ----------------------------------------
cmake_dep fmt "$SRC/fmt" -DFMT_DOC=OFF -DFMT_TEST=OFF -DFMT_INSTALL=ON
cmake_dep zlib "$SRC/zlib" -DZLIB_BUILD_EXAMPLES=OFF
cmake_dep zycore "$SRC/zydis/dependencies/zycore" -DZYCORE_BUILD_SHARED_LIB=OFF \
    -DZYCORE_BUILD_EXAMPLES=OFF -DZYCORE_BUILD_TESTS=OFF
cmake_dep zydis "$SRC/zydis" -DZYDIS_BUILD_TOOLS=OFF -DZYDIS_BUILD_EXAMPLES=OFF \
    -DZYDIS_BUILD_SHARED_LIB=OFF -DZYDIS_INSTALL=ON
cmake_dep robin-map "$SRC/robin-map" -DTSL_ROBIN_MAP_BUILD_EXAMPLES=OFF -DTSL_ROBIN_MAP_BUILD_TESTS=OFF
cmake_dep json "$SRC/nlohmann-json" -DJSON_BuildTests=OFF -DJSON_Install=ON
cmake_dep miniupnp "$SRC/miniupnp/miniupnpc" -DUPNPC_BUILD_STATIC=ON -DUPNPC_BUILD_SHARED=OFF \
    -DUPNPC_BUILD_TESTS=OFF -DUPNPC_BUILD_SAMPLE=OFF -DUPNPC_BUILD_SAMPLE5=OFF
cmake_dep sdl3 "$SRC/sdl3" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF \
    -DSDL_EXAMPLES=OFF -DSDL_INSTALL=ON -DSDL_INSTALL_TESTS=OFF

# --- protobuf: host protoc for the generated sources, target library --------
if [[ ! -f "$HOST_BIN/protoc.exe" ]]; then
    echo "== build: host protoc"
    # Host build: do not put the NDK clang on PATH here, or CMake picks it and
    # cannot link a Windows .exe (the target dependencies below use the toolchain file).
    cmake -S "$SRC/protobuf/cmake" -B "$HOST_BUILD/protobuf-host" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$WIN_ROOT/android/host" \
        -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
        -Dprotobuf_BUILD_TESTS=OFF -Dprotobuf_BUILD_SHARED_LIBS=OFF \
        -Dprotobuf_BUILD_PROTOC_BINARIES=ON
    cmake --build "$HOST_BUILD/protobuf-host" -j4 --target protoc
    cp "$HOST_BUILD/protobuf-host/protoc.exe" "$HOST_BIN/"
    done_ protoc
fi
cmake_dep protobuf "$SRC/protobuf/cmake" -Dprotobuf_BUILD_TESTS=OFF \
    -Dprotobuf_BUILD_SHARED_LIBS=OFF -Dprotobuf_BUILD_PROTOC_BINARIES=OFF

# --- OpenSSL: static, with the NDK's android-x86_64 target -------------------
if ! have openssl; then
    echo "== build: openssl"
    export PATH="$LLVM:$PATH"
    OPENSSL_SOURCE="$BUILD/openssl-source"
    if [[ ! -f "$OPENSSL_SOURCE/Configure" ]]; then
        cp -a "$SRC/openssl" "$OPENSSL_SOURCE"
    fi
    cd "$OPENSSL_SOURCE"
    make clean
    ANDROID_NDK_ROOT="$NDK" ANDROID_NDK_HOME="$NDK" ./Configure \
        "$OPENSSL_TARGET" no-shared no-tests no-asm \
        --prefix="$PREFIX_WIN" --openssldir="$PREFIX_WIN/ssl"
    make -j4
    make install_sw
    done_ openssl
    cd "$ROOT"
fi

# --- FFmpeg: only the H.264 and MP3 pieces the runtime uses ------------------
if ! have ffmpeg; then
    echo "== build: ffmpeg"
    export PATH="$LLVM:$PATH"
    # configure is a shell script and needs its MSYS2 arguments left alone, but the
    # clang it calls is a Windows program: convert /tmp/... to C:/msys64/tmp/... there.
    cat > "$HOST_BIN/android-clang" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec "$CLANG" --target="$NDK_TRIPLE"26 "\$@"
EOF
    cat > "$HOST_BIN/android-clangxx" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec "$CLANGXX" --target="$NDK_TRIPLE"26 "\$@"
EOF
    cat > "$HOST_BIN/host-clang" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec C:/msys64/clang64/bin/clang.exe "\$@"
EOF
    chmod +x "$HOST_BIN/android-clang" "$HOST_BIN/android-clangxx" "$HOST_BIN/host-clang"
    cd "$SRC/ffmpeg"
    # This tree is shared by both ABIs' builds - every other dependency builds per-ABI under
    # $BUILD/$name. Without cleaning, make keeps the objects the other ABI compiled (their
    # sources did not change), the installed archive mixes architectures, and the link then
    # rejects those members as incompatible. OpenSSL above cleans for the same reason.
    if [[ -f Makefile ]]; then make clean; fi
    # FFmpeg's configure is a shell script: MSYS2 must not rewrite its arguments.
    ./configure \
        --prefix="$PREFIX_WIN" --host-cc="$HOST_BIN/host-clang" \
        --target-os=android --arch="$FF_ARCH" --cpu="$FF_CPU" \
        --enable-cross-compile --cc="$HOST_BIN/android-clang" --cxx="$HOST_BIN/android-clangxx" \
        --ar="$AR" --ranlib="$LLVM/llvm-ranlib.exe" --nm="$LLVM/llvm-nm.exe" \
        --disable-shared --enable-static --enable-pic --disable-x86asm --disable-inline-asm --disable-debug --enable-small \
        --extra-cflags=-fPIC --extra-cxxflags=-fPIC \
        --disable-everything --enable-decoder=h264,mp3 --enable-parser=h264,mpegaudio \
        --enable-demuxer=mov,mp3,mpegts --enable-protocol=file \
        --disable-programs --disable-doc --disable-network --disable-autodetect
    make -j4
    make install
    done_ ffmpeg
    cd "$ROOT"
fi

echo "Dependencies installed in $PREFIX"
ls -1 "$PREFIX/lib/pkgconfig"
