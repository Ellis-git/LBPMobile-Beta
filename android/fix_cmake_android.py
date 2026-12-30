from pathlib import Path

path = Path(__file__).resolve().parent.parent / "gpu" / "CMakeLists.txt"
text = path.read_text(encoding="utf-8")
old = "target_link_libraries(bb-gpu-capabilities PRIVATE Vulkan::Vulkan d3d12 dxgi)\nendif()\n\nelseif (ANDROID)"
new = "target_link_libraries(bb-gpu-capabilities PRIVATE Vulkan::Vulkan d3d12 dxgi)\nelseif (ANDROID)"
if text.count(old) != 1:
    raise SystemExit("anchor count: %d" % text.count(old))
path.write_text(text.replace(old, new, 1), encoding="utf-8")
print("moved the Android branch inside if(WIN32)/endif()")
