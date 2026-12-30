from pathlib import Path
import shutil, time

root = Path(__file__).resolve().parent.parent
src = Path("C:/msys64/clang64/include/boost")
dst = root / "android" / "prefix" / "include" / "boost"
missing = []
for s in src.rglob("*"):
    if s.is_file():
        d = dst / s.relative_to(src)
        if not d.exists() or d.stat().st_size != s.stat().st_size:
            missing.append((s, d))
print("missing:", len(missing))
for s, d in missing:
    for attempt in range(5):
        try:
            d.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(s, d)
            break
        except OSError:
            time.sleep(0.05 * (attempt + 1))
    else:
        print("still locked:", s)

inc = (root / "android" / "prefix" / "include").as_posix()
p = root / "android" / "prefix" / "lib" / "cmake" / "Boost-1.92.0" / "BoostConfig.cmake"
t = p.read_text(encoding="utf-8")
t = t.replace("C:/msys64/clang64/include", inc)
p.write_text(t, encoding="utf-8")
p = root / "android" / "build-deps.sh"
t = p.read_text(encoding="utf-8")
t = t.replace('BOOST_INC="C:/msys64/clang64/include"', 'BOOST_INC="$PREFIX/include"')
p.write_text(t, encoding="utf-8")
print("BoostConfig:", inc)
