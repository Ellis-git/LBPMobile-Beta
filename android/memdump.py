import ctypes, ctypes.wintypes as wt, sys

PID = int(sys.argv[1])
START = int(sys.argv[2], 16)
LEN = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x4000

k32 = ctypes.windll.kernel32
h = k32.OpenProcess(0x0400 | 0x0010, False, PID)
if not h:
    print("OpenProcess failed", ctypes.GetLastError()); sys.exit(1)

buf = ctypes.create_string_buffer(LEN)
n = ctypes.c_size_t(0)
ok = k32.ReadProcessMemory(h, ctypes.c_void_p(START), buf, LEN, ctypes.byref(n))
if not ok:
    print("ReadProcessMemory failed", ctypes.GetLastError()); sys.exit(1)

data = buf.raw[:n.value]
# printable-ASCII rendering, keep line structure
out = []
for b in data:
    if 32 <= b < 127:
        out.append(chr(b))
    elif b in (10, 13):
        out.append("\n")
    else:
        out.append(".")
text = "".join(out)
print("read %d bytes from 0x%X" % (n.value, START))
print("=" * 72)
print(text)
