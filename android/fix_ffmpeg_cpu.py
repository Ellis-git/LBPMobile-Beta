from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '--target-os=android --arch=x86_64 --cpu=x86_64 \\\n'
new = '--target-os=android --arch=x86_64 --cpu=x86-64 \\\n'
if t.count(old) != 1:
    raise SystemExit("cpu anchor: %d" % t.count(old))
t = t.replace(old, new, 1)
old = '        --prefix="$PREFIX_WIN" --target-os=android --arch=x86_64 --cpu=x86-64 \\\n'
new = '        --prefix="$PREFIX_WIN" --host-cc=clang --target-os=android --arch=x86_64 --cpu=x86-64 \\\n'
if t.count(old) != 1:
    raise SystemExit("host-cc anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("fixed FFmpeg cpu name and host compiler")
