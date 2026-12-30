from PIL import Image
im = Image.open(r'C:\Users\pc\Desktop\LBPMobile-androidfiles\android\screenshot.png').convert('RGB')
w, h = im.size
print('size', w, h)
# tab blue is (33,99,196); find blue-ish pixels (drawn dimmed? beta tabs are NOT dimmed)
pts = []
px = im.load()
for y in range(h):
    for x in range(w):
        r, g, b = px[x, y]
        if b > 150 and g > 70 and r < 90 and b - r > 80:
            pts.append((x, y))
# cluster by x bands: print bounding boxes of connected-ish groups sorted by y then x
# simple: histogram columns
import collections
cols = collections.Counter(x for x, y in pts)
ys = collections.defaultdict(list)
for x, y in pts:
    ys[y].append(x)
rows = sorted(ys.keys())
print('blue px', len(pts))
# find two pill clusters in lower half: group points by proximity (grid flood)
remaining = set(pts)
clusters = []
while remaining:
    seed = remaining.pop()
    stack = [seed]
    comp = [seed]
    while stack:
        cx, cy = stack.pop()
        for dx in (-2, -1, 0, 1, 2):
            for dy in (-2, -1, 0, 1, 2):
                q = (cx + dx, cy + dy)
                if q in remaining:
                    remaining.discard(q)
                    stack.append(q)
                    comp.append(q)
    if len(comp) > 200:
        xs = [p[0] for p in comp]; ysl = [p[1] for p in comp]
        clusters.append((len(comp), min(xs), max(xs), min(ysl), max(ysl),
                         (min(xs) + max(xs)) // 2, (min(ysl) + max(ysl)) // 2))
clusters.sort(key=lambda c: -c[0])
for c in clusters[:12]:
    print('cluster n=%d x %d..%d y %d..%d centre %d,%d' % c)
