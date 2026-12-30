import re, os
emu = os.environ["LOCALAPPDATA"] + r"\Android\Sdk\emulator"
targets = [
    os.path.join(emu, "emulator.exe"),
    os.path.join(emu, "qemu", "windows-x86_64", "qemu-system-aarch64.exe"),
]
# extra libs that may contain the android-emu core
libdir = os.path.join(emu, "qemu", "windows-x86_64", "lib64")
if os.path.isdir(libdir):
    for f in os.listdir(libdir):
        if f.lower().endswith(".dll") and os.path.getsize(os.path.join(libdir, f)) > 1_000_000:
            targets.append(os.path.join(libdir, f))

def strings(data, minlen=4):
    return [(m.start(), m.group().decode("ascii", "replace"))
            for m in re.finditer(rb"[\x20-\x7e]{%d,}" % minlen, data)]

for t in targets:
    if not os.path.exists(t):
        print("MISSING", t); continue
    data = open(t, "rb").read()
    strs = strings(data)
    hits = [i for i, (o, s) in enumerate(strs) if "-kill" in s or ("-sleep" in s and len(s) < 400)]
    if not hits:
        continue
    print("=" * 72)
    print(os.path.basename(t), len(data), "bytes, hits:", len(hits))
    for i in hits[:8]:
        lo = max(0, i - 8); hi = min(len(strs), i + 9)
        print("--- offset %d ---" % strs[i][0])
        for j in range(lo, hi):
            mark = ">>" if j == i else "  "
            print(mark, strs[j][1][:200])
