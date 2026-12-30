import sys
from PIL import Image
img = Image.open(sys.argv[1]).convert('RGB')
W, H = img.size
crop = img.crop((0, 700, W, 1150))
crop = crop.resize((crop.width, crop.height), Image.LANCZOS)
crop.save(sys.argv[2])
print(img.size, '->', crop.size)
