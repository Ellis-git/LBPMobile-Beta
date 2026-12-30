from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '    ANDROID_NDK_HOME="$NDK" ./Configure android-x86_64 no-shared no-tests no-asm \\\n'
new = '    ANDROID_NDK_ROOT="$NDK" ANDROID_NDK_HOME="$NDK" ./Configure android-x86_64 no-shared no-tests no-asm \\\n'
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("set ANDROID_NDK_ROOT for OpenSSL")
