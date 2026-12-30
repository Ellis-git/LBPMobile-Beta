from pathlib import Path

root = Path(__file__).resolve().parent.parent
prefix = root / "android" / "prefix"

# The Boost headers from MSYS2 are used by Boost.Asio in bbnet. Copy them into
# the Android prefix so they are not preceded by MSYS2's Win32 CRT headers.
src = Path("C:/msys64/clang64/include/boost")
dst = prefix / "include" / "boost"
if not (dst / "version.hpp").exists():
    import shutil
    shutil.copytree(src, dst, dirs_exist_ok=True)
print("boost headers:", (dst / "version.hpp").exists())

# Rewrite the generated shim and the source script the same way.
inc = (prefix / "include").as_posix()
old = 'C:/msys64/clang64/include'
for p in (prefix / "lib/cmake/Boost-1.92.0/BoostConfig.cmake",
          root / "android/build-deps.sh"):
    t = p.read_text(encoding="utf-8")
    if old in t:
        p.write_text(t.replace(old, inc if p.name == "BoostConfig.cmake" else '"$PREFIX/include"'),
                     encoding="utf-8")
        print("updated", p)
