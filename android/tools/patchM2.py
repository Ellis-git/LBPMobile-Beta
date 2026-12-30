p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\probe.c'
s = open(p, encoding='utf-8').read()
old = "int lbppc_game_main(int argc, char **argv) {"
assert s.count(old) == 1
s = s.replace(old, """/* Diagnostics hooks called by the GPU layer (#43, see texture_cache.cpp). The moving
   volume watchpoint / read trap lived in the loader's periodic thread pass on Windows;
   on Android hardware watchpoints are unused, so these are inert here (their env-gated
   call sites only run when LBPPC_VOLUME_WATCH / LBPPC_VOLUME_TRAP are set). */
void lbppc_watch_set(uint64_t address) { (void)address; }
void lbppc_read_trap_set(uint64_t address, uint64_t size) { (void)address; (void)size; }

int lbppc_game_main(int argc, char **argv) {""", 1)
open(p, 'w', encoding='utf-8').write(s)
print('ok')
