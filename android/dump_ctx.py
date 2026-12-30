import re, os, sys
emu = os.environ["LOCALAPPDATA"] + r"\Android\Sdk\emulator"
qemu = os.path.join(emu, "qemu", "windows-x86_64", "qemu-system-aarch64.exe")
exe  = os.path.join(emu, "emulator.exe")

def strings(data, minlen=4):
    return [(m.start(), m.group().decode("ascii", "replace"))
            for m in re.finditer(rb"[\x20-\x7e]{%d,}" % minlen, data)]

def dump(path, needle, before, after, maxhits=3):
    data = open(path, "rb").read()
    strs = strings(data)
    print("=" * 72)
    print(os.path.basename(path), "needle:", needle)
    hits = [i for i, (o, s) in enumerate(strs) if needle in s]
    for i in hits[:maxhits]:
        lo = max(0, i - before); hi = min(len(strs), i + after)
        print("--- offset %d ---" % strs[i][0])
        for j in range(lo, hi):
            mark = ">>" if j == i else "  "
            print(mark, strs[j][1][:180])

# wide context: who lives around the -kill code in qemu
dump(qemu, "ANDROID_EMULATOR_WAIT_TIME_BEFORE_KILL", 70, 70, 1)
# search qemu for shutdown / exit reasons
for nd in ["shutdown gracefully", "Failed to init", "cannot start", "exiting", "Aborting"]:
    dump(qemu, nd, 12, 12, 2)
# emulator.exe wide
dump(exe, "main-emulator.cpp", 30, 30, 1)
