p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
# DIAG_ORDER must be declared before widget_at uses it
old = 'static Hit widget_at(float x, float y) {'
new = 'static int DIAG_ORDER[7] = {0, 1, 2, 5, 6, 3, 4};\nstatic Hit widget_at(float x, float y) {'
assert s.count(old) == 1
s = s.replace(old, new)
old2 = 'static int DIAG_ORDER[7] = {0, 1, 2, 5, 6, 3, 4};\nstatic void activate(Hit h) {'
# the later definition sits right before activate; remove it (now declared above)
assert old2 in s
s = s.replace(old2, 'static void activate(Hit h) {')
# drop the empty placeholder
s = s.replace('static void set_state2(void) {}\n', '')
open(p, 'w', encoding='utf-8').write(s)
print('ok')
