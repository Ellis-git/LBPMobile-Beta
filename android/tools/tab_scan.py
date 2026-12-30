"""Measure the painted page-tab positions in a launcher screenshot (native px)."""
import sys
from PIL import Image

path = sys.argv[1] if len(sys.argv) > 1 else r"C:\Users\pc\Desktop\LBPMobile-androidfiles\android\menu1.png"
y = int(sys.argv[2]) if len(sys.argv) > 2 else 258

im = Image.open(path).convert("RGB")
W, H = im.size
print("size", W, H, "scan y", y)
px = im.load()
segs = []
run = None
for x in range(W):
    r, g, b = px[x, y]
    blue = b > 120 and b > r + 40 and g > 40 and r < 120
    lime = g > 140 and 90 < r < 200 and b < 110
    on = blue or lime
    if on and run is None:
        run = x
    if not on and run is not None:
        if x - run > 30:
            segs.append((run, x - 1))
        run = None
if run is not None and W - run > 30:
    segs.append((run, W - 1))
for a, b_ in segs:
    c = (a + b_) // 2
    print(f"seg x {a}-{b_} center {c} design_x {(c - 481.2) / 1.218:.1f} width {b_ - a + 1}")
