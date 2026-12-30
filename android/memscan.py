import ctypes, ctypes.wintypes as wt, re, sys, os

PID = int(sys.argv[1])
CUTOFF = sys.argv[2] if len(sys.argv) > 2 else "11:30:52.755"

k32 = ctypes.windll.kernel32
PROCESS_QUERY_INFORMATION = 0x0400
PROCESS_VM_READ = 0x0010
h = k32.OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, False, PID)
if not h:
    print("OpenProcess failed", ctypes.GetLastError()); sys.exit(1)

class MBI(ctypes.Structure):
    _fields_ = [
        ("BaseAddress", ctypes.c_void_p),
        ("AllocationBase", ctypes.c_void_p),
        ("AllocationProtect", wt.DWORD),
        ("PartitionId", wt.WORD),
        ("RegionSize", ctypes.c_size_t),
        ("State", wt.DWORD),
        ("Protect", wt.DWORD),
        ("Type", wt.DWORD),
    ]

MEM_COMMIT = 0x1000
MEM_PRIVATE = 0x20000
PAGE_GUARD = 0x100
PAGE_NOACCESS = 0x01
MAX_REGION = 192 * 1024 * 1024

logline = re.compile(rb"\d{2}:\d{2}:\d{2}\.\d{6} \d+ [A-Z]+ +[^|]{0,80}\|")
addr = 0
buf = ctypes.create_string_buffer(0)
found = {}
scanned = 0
skipped_big = 0

mbi = MBI()
while True:
    rc = k32.VirtualQueryEx(h, ctypes.c_void_p(addr), ctypes.byref(mbi), ctypes.sizeof(mbi))
    if rc == 0:
        break
    size = mbi.RegionSize
    if (mbi.State == MEM_COMMIT and mbi.Type == MEM_PRIVATE
            and not (mbi.Protect & PAGE_GUARD) and not (mbi.Protect & PAGE_NOACCESS)
            and size <= MAX_REGION):
        tmp = ctypes.create_string_buffer(size)
        n = ctypes.c_size_t(0)
        if k32.ReadProcessMemory(h, ctypes.c_void_p(mbi.BaseAddress), tmp, size, ctypes.byref(n)):
            data = tmp.raw[:n.value]
            scanned += n.value
            for m in logline.finditer(data):
                line = data[m.start():m.start() + 400]
                line = line.split(b"\x00")[0]
                try:
                    txt = line.decode("ascii", "replace")
                except Exception:
                    continue
                ts = txt[:14]
                if ts > CUTOFF or "ERROR" in txt or "kill" in txt.lower() or "hutdown" in txt:
                    found.setdefault(txt[:200], m.start() + mbi.BaseAddress)
    elif size > MAX_REGION and mbi.State == MEM_COMMIT and mbi.Type == MEM_PRIVATE:
        skipped_big += 1
    addr += size
    if addr > 0x7FFFFFFFFFFF:
        break

print("scanned %.1f MB of private memory, %d big regions skipped" % (scanned / 1048576.0, skipped_big))
print("candidate unflushed/error lines:", len(found))
for txt, a in sorted(found.items(), key=lambda kv: kv[1])[:80]:
    print("0x%X  %s" % (a, txt))
