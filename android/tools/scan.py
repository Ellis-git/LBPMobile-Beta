import re
s=open(r'C:\Users\pc\Desktop\LBPMobile-androidfiles\launcher\lbppc_launcher.py',errors='ignore').read()
# find labels / options
seen=set()
for m in re.finditer(r'"((?:Frame rate|Resolution|Upscaling|Frame generation|VSync|Anti-Lag|Reflex|Motion|Mouse|Local co-op|Play online|Server|Keyboard|Controller|Trophies|Fullscreen|Display|FPS|Graphics|Audio)[^"]{0,60})"', s):
    v=m.group(1)
    if v not in seen:
        seen.add(v)
        print(v[:120])
