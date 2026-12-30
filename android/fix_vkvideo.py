from pathlib import Path
p = Path(__file__).resolve().parent.parent / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
old = '    cp -r "$SRC/vulkan-headers/include/vulkan" "$PREFIX/include/"\n'
new = '    cp -r "$SRC/vulkan-headers/include/vulkan" "$PREFIX/include/"\n    cp -r "$SRC/vulkan-headers/include/vk_video" "$PREFIX/include/"\n'
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("vk_video added to the headers step")
