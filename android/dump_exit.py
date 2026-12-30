import re, os, sys
emu = os.environ["LOCALAPPDATA"] + r"\Android\Sdk\emulator"
qemu = os.path.join(emu, "qemu", "windows-x86_64", "qemu-system-aarch64.exe")

def strings(data, minlen=4):
    return [(m.start(), m.group().decode("ascii", "replace"))
            for m in re.finditer(rb"[\x20-\x7e]{%d,}" % minlen, data)]

data = open(qemu, "rb").read()
strs = strings(data)

def dump(needle, before, after, maxhits=2):
    hits = [i for i, (o, s) in enumerate(strs) if needle in s]
    print("=" * 72)
    print("needle:", needle, "hits:", len(hits))
    for i in hits[:maxhits]:
        lo = max(0, i - before); hi = min(len(strs), i + after)
        print("--- offset %d ---" % strs[i][0])
        for j in range(lo, hi):
            mark = ">>" if j == i else "  "
            print(mark, strs[j][1][:170])

dump("exits abnormally", 45, 45, 2)
dump("Advertising in:", 20, 30, 1)
dump("SHUTDOWN_CAUSE", 10, 10, 3)
dump("emulator window", 15, 15, 3)
