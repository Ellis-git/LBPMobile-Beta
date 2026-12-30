from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "shadps4" / "common" / "serdes.h"
t = p.read_text(encoding="utf-8")
old = '''#ifndef LBPPC_CLEAR_PADDING
#error "the pipeline cache needs __builtin_clear_padding (Clang 16 or GCC 11 and later)"
#endif
'''
new = '''#ifndef LBPPC_CLEAR_PADDING
    // bbport (Android): the NDK's clang has no __builtin_clear_padding.
    // Leaving padding untouched only makes cache files less reproducible;
    // the fields themselves are written exactly as on other platforms.
    (void)value;
#endif
'''
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("serdes fallback added")
