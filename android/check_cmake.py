from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "CMakeLists.txt"
b = p.read_bytes()
print("size", len(b), "head", repr(b[:40]))
i = b.find(b"bbgpu-capabilities")
print("index", i)
print(repr(b[i:i+180]))
