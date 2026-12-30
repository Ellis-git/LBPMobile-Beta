import sys
from PIL import Image, ImageChops

a = Image.open(sys.argv[1]).convert('RGB')
b = Image.open(sys.argv[2]).convert('RGB')
print('sizes', a.size, b.size)
if a.size != b.size:
    print('size mismatch')
    sys.exit()
diff = ImageChops.difference(a, b)
bbox = diff.getbbox()
print('diff bbox:', bbox)
pa, pb = a.load(), b.load()
W, H = a.size
n = 0
tot = 0
for y in range(0, H, 4):
    for x in range(0, W, 4):
        d = abs(pa[x, y][0] - pb[x, y][0]) + abs(pa[x, y][1] - pb[x, y][1]) + abs(pa[x, y][2] - pb[x, y][2])
        if d > 30:
            n += 1
        tot += 1
print('sampled differing px frac: %.4f' % (n / max(1, tot)))
