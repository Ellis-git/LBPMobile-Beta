import sys
from PIL import Image
img = Image.open(sys.argv[1]).convert('RGB')
W, H = img.size
# log list: left panel of the Debug page
crop = img.crop((30, int(H*0.22), int(W*0.62), int(H*0.97)))
crop = crop.resize((crop.width*2, crop.height*2), Image.LANCZOS)
crop.save(sys.argv[2])
print(crop.size)
