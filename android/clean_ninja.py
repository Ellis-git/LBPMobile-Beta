from pathlib import Path
p = Path(__file__).resolve().parent.parent / "out" / "android" / "gpu" / "build.ninja"
t = p.read_text(encoding="utf-8")
n = t.count(" -isystem C:/msys64/clang64/include")
p.write_text(t.replace(" -isystem C:/msys64/clang64/include", ""), encoding="utf-8")
print("removed", n, "stale host include entries")
