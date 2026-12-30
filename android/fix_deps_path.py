from pathlib import Path

p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")

old = 'export PATH="$LLVM:$PATH"\n'
if t.count(old) != 1:
    raise SystemExit("global PATH anchor: %d" % t.count(old))
t = t.replace(old, "", 1)

old = '''    cmake -S "$SRC/protobuf/cmake" -B "$HOST_BUILD/protobuf" -G Ninja \\
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$WIN_ROOT/android/host" \\
        -Dprotobuf_BUILD_TESTS=OFF -Dprotobuf_BUILD_SHARED_LIBS=OFF \\
        -Dprotobuf_BUILD_PROTOC_BINARIES=ON
    cmake --build "$HOST_BUILD/protobuf" -j4 --target protoc
    cp "$HOST_BUILD/protobuf/protoc.exe" "$HOST_BIN/"
'''
new = '''    # Host build: do not put the NDK clang on PATH here, or CMake picks it and
    # cannot link a Windows .exe (the target dependencies below use the toolchain file).
    cmake -S "$SRC/protobuf/cmake" -B "$HOST_BUILD/protobuf-host" -G Ninja \\
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$WIN_ROOT/android/host" \\
        -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \\
        -Dprotobuf_BUILD_TESTS=OFF -Dprotobuf_BUILD_SHARED_LIBS=OFF \\
        -Dprotobuf_BUILD_PROTOC_BINARIES=ON
    cmake --build "$HOST_BUILD/protobuf-host" -j4 --target protoc
    cp "$HOST_BUILD/protobuf-host/protoc.exe" "$HOST_BIN/"
'''
if t.count(old) != 1:
    raise SystemExit("protoc anchor: %d" % t.count(old))
t = t.replace(old, new, 1)

old = '''    echo "== build: openssl"
    cd "$SRC/openssl"
'''
new = '''    echo "== build: openssl"
    export PATH="$LLVM:$PATH"
    cd "$SRC/openssl"
'''
if t.count(old) != 1:
    raise SystemExit("openssl anchor: %d" % t.count(old))
t = t.replace(old, new, 1)

old = '''    echo "== build: ffmpeg"
    cat > "$HOST_BIN/android-clang" <<EOF
'''
new = '''    echo "== build: ffmpeg"
    export PATH="$LLVM:$PATH"
    cat > "$HOST_BIN/android-clang" <<EOF
'''
if t.count(old) != 1:
    raise SystemExit("ffmpeg anchor: %d" % t.count(old))
t = t.replace(old, new, 1)

p.write_text(t, encoding="utf-8")
print("fixed host protoc compiler selection")
