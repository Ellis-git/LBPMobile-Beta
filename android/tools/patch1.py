p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p).read()
s = s.replace('#include <SDL3/SDL.h>', '#define _GNU_SOURCE 1\n#define _DEFAULT_SOURCE 1\n#define _POSIX_C_SOURCE 200809L\n#include <SDL3/SDL.h>\n#include <stdarg.h>', 1)
s = s.replace('#include <stdarg.h>\nstatic unsigned long crc32_table', 'static unsigned long crc32_table')
s = s.replace('static const ActionDef ACTIONS[28]', 'static const ActionDef ACTIONS[30]')
s = s.replace('{"tilt_back", "Tilt back", "head", "kp2", ""},',
              '{"tilt_back", "Tilt back", "head", "kp2", ""},\n    {"leftjoystick_halfmode", "Walk (half left stick)", "", "", ""},')
s = s.replace('g_bind[28]', 'g_bind[30]')
s = s.replace('i < 28', 'i < 30')
old = """    char *dir = strdup(path);
    char *slash = strrchr(dir, '/');
    if (slash) { *slash = 0; mkdir_p(dir); }
    free(dir);"""
new = """    {
        char dir[640];
        str_copy(dir, sizeof(dir), path);
        char *slash = strrchr(dir, '/');
        if (slash) { *slash = 0; mkdir_p(dir); }
    }"""
assert old in s
s = s.replace(old, new)
open(p, 'w').write(s)
print('patched ok, loops:', s.count('i < 30'))
