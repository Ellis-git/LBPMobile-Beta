from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '        --prefix="$PREFIX_WIN" --target-os=android --arch=x86_64 --cpu=x86-64 \\\n'
new = '        --prefix="$PREFIX_WIN" --host-cc="C:/msys64/clang64/bin/clang.exe" \\\n        --target-os=android --arch=x86_64 --cpu=x86-64 \\\n'
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("set FFmpeg host compiler to an absolute MSYS2 clang path")
