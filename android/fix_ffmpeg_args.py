from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = "    MSYS2_ARG_CONV_EXCL='*' ./configure \\\n"
new = "    ./configure \\\n"
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("let MSYS2 convert FFmpeg's native tool arguments")
