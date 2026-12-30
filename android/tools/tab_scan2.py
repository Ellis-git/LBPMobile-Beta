"""Find the lime (active) tab and all tab segments at several y in a launcher screenshot."""
import sys
from PIL import Image

path = sys.argv[1]
im = Image.open(path).convert("RGB")
W, H = im.size
px = im.load()
print("size", W, H)
for y in range(200, 300, 8):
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
            if x - run > 25:
                segs.append((run, x - 1))
            run = None
    if segs:
        out = []
        for a, b_ in segs:
            c = (a + b_) // 2
            r, g, bb = px[c, y]
            lime = g > 140 and 90 < r < 200 and bb < 110
            out.append(f"{a}-{b_} c={c} d={(c - 481.2) / 1.218:.0f}{' LIME' if lime else ''}")
        print(y, " | ".join(out))
