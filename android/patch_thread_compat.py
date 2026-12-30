from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "bbnet" / "include" / "core" / "libraries" / "kernel" / "threads.h"
t = p.read_text(encoding="utf-8")
old = '#include <thread>\n'
new = '#include <thread>\n#ifdef __ANDROID__\n#include "bbnet/android_thread_compat.h"\n#endif\n'
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("threads.h includes the Android compat header")
