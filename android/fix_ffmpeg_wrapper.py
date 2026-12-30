from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '''    cat > "$HOST_BIN/android-clang" <<EOF
#!/bin/sh
exec "$CLANG" --target=x86_64-linux-android26 "\\$@"
EOF
    cat > "$HOST_BIN/android-clangxx" <<EOF
#!/bin/sh
exec "$CLANGXX" --target=x86_64-linux-android26 "\\$@"
EOF
'''
new = '''    # configure is a shell script and needs its MSYS2 arguments left alone, but the
    # clang it calls is a Windows program: convert /tmp/... to C:/msys64/tmp/... there.
    cat > "$HOST_BIN/android-clang" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec "$CLANG" --target=x86_64-linux-android26 "\\$@"
EOF
    cat > "$HOST_BIN/android-clangxx" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec "$CLANGXX" --target=x86_64-linux-android26 "\\$@"
EOF
'''
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("fixed FFmpeg compiler wrapper path conversion")
