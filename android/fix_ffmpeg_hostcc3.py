from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '''    chmod +x "$HOST_BIN/android-clang" "$HOST_BIN/android-clangxx"
    cd "$SRC/ffmpeg"
'''
new = '''    cat > "$HOST_BIN/host-clang" <<EOF
#!/bin/sh
unset MSYS2_ARG_CONV_EXCL
exec C:/msys64/clang64/bin/clang.exe "\\$@"
EOF
    chmod +x "$HOST_BIN/android-clang" "$HOST_BIN/android-clangxx" "$HOST_BIN/host-clang"
    cd "$SRC/ffmpeg"
'''
if t.count(old) != 1:
    raise SystemExit("wrapper anchor: %d" % t.count(old))
t = t.replace(old, new, 1)
old = '--host-cc="C:/msys64/clang64/bin/clang.exe" \\\n'
new = '--host-cc="$HOST_BIN/host-clang" \\\n'
if t.count(old) != 1:
    raise SystemExit("host-cc anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("added an MSYS2 host-clang wrapper for FFmpeg")
