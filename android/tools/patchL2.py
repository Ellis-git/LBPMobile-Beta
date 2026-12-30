p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
assert s.count('runtime_set_orbis_fpu();') == 2
s = s.replace('runtime_set_orbis_fpu();', 'runtime_guest_fp_state();')
old = '        _putenv_s("LBP3_IMAGE_BASE", base);'
assert old in s
s = s.replace(old, """#ifdef _WIN32
        _putenv_s("LBP3_IMAGE_BASE", base);
#else
        setenv("LBP3_IMAGE_BASE", base, 1);
#endif""", 1)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
