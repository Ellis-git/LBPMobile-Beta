p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
old = '    if (fread(magic, 1, 8, f) != 8 || (memcmp(magic, "L3PROBE1", 8) && memcmp(magic, "L3PROBE2", 8) && memcmp(magic,"L3PROBE3",8) && memcmp(magic,"L3PROBE4",8) && memcmp(magic,"L3PROBE5",8))) fail("bad boot file signature");'
assert old in s
new = """    if (fread(magic, 1, 8, f) != 8) fail("bad boot file signature");
    if (!memcmp(magic, "BBPROBE", 7)) { magic[0] = 'L'; magic[1] = '3'; } /* this tree's prepare scripts write BBPROBE* */
    if (memcmp(magic, "L3PROBE1", 8) && memcmp(magic, "L3PROBE2", 8) && memcmp(magic,"L3PROBE3",8) && memcmp(magic,"L3PROBE4",8) && memcmp(magic,"L3PROBE5",8)) fail("bad boot file signature");"""
s = s.replace(old, new, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
