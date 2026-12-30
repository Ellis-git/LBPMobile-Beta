import sys
from PIL import Image
img = Image.open(sys.argv[1]).convert('RGB')
W, H = img.size
# bottom bar: design y 954..1046 at scale 0.915 in portrait
crop = img.crop((0, int(940 * 0.915), W, int(1046 * 0.915)))
crop = crop.resize((crop.width * 2, crop.height * 2), Image.LANCZOS)
crop.save(sys.argv[2])
print(img.size, '->', crop.size)
