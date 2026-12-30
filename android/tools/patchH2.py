p = r'C:\Users\pc\Desktop\LBPMobile-androidfiles\src\runtime_launcher_menu.c'
s = open(p, encoding='utf-8').read()
fw = s.index("static Hit widget_at(float x, float y) {")
beta_end = s.index("    if (g_wizard_open) {", fw)
wj = s.index("    if (g_popup.open) {", beta_end)
wizard_branch = """    if (g_wizard_open) {
        if (g_wizard_prog < 0.9f) return none;
        int wfids[3] = {FLD_WIZ_GAME, FLD_WIZ_UPDATE, FLD_WIZ_DLC};
        for (int i = 0; i < 3; i++)
            if (rect_hit(g_fields[wfids[i]].rect, x, ry)) {
                Hit h = {H_FIELD, wfids[i], 0};
                return h;
            }
        int wtabs[6] = {g_tab_wiz_browse[0], g_tab_wiz_browse[1], g_tab_wiz_browse[2],
                        g_tab_wiz_go_setup, g_tab_wiz_go_use, g_tab_wiz_cancel};
        for (int i = 0; i < 6; i++) {
            int ti = wtabs[i];
            if (ti >= 0 && rect_hit(tab_hit_rect(ti), x, ry)) {
                Hit h = {H_TAB, ti, 0};
                return h;
            }
        }
        return none;
    }
"""
s = s[:beta_end] + wizard_branch + s[wj:]
open(p, 'w', encoding='utf-8').write(s)
print('repaired')
