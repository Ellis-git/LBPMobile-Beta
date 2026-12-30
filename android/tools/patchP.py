p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
old = 'memcmp(data,"L3CONT01",8)) fail("invalid content profile");'
assert old in s
s = s.replace(old, 'memcmp(data,"L3CONT01",8) && memcmp(data,"BBCONT01",8))) fail("invalid content profile");', 1)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
