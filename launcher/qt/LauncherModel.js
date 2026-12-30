.pragma library

function combo(key, label, entries, help, excludes) {
    return { key: key, label: label, type: "combo", options: entries.map(function(e) {
        return { label: e[0], value: e[1] }
    }), help: help || "", excludes: excludes || {} }
}
function toggle(key, label, help) { return { key: key, label: label, type: "switch", help: help || "" } }
function slider(key, label, min, max, step, decimals) {
    return { key: key, label: label, type: "slider", min: min, max: max, step: step, decimals: decimals || 0 }
}
function text(key, label, type, help) {
    return { key: key, label: label, type: type || "text", help: help || "" }
}

var game = [
    combo("resolution", "Resolution", [
        ["1280 × 720", "1280x720"], ["1920 × 1080 (original)", "1920x1080"],
        ["2560 × 1440", "2560x1440"], ["3840 × 2160 (4K)", "3840x2160"],
        ["2560 × 1080 (21:9)", "2560x1080"], ["3440 × 1440 (21:9)", "3440x1440"],
        ["3840 × 1600 (21:9)", "3840x1600"], ["3840 × 1080 (32:9)", "3840x1080"],
        ["4480 × 1260 (32:9)", "4480x1260"]], "Lower resolutions use less GPU time."),
    combo("display", "Display mode", [["Fullscreen", "fullscreen"]]),
    combo("frame_rate", "Frame rate", [["30 (original)", "30"], ["60", "60"], ["120", "120"], ["Match display", "0"]]),
    combo("frame_gen", "Frame generation", [["Off", "off"], ["FSR 3.1", "fsr3"]]),
    toggle("vsync", "VSync", "Draw in step with your screen."),
    combo("upscaling", "Upscaler", [["Off", "off"], ["FSR 1", "fsr1"], ["FSR 3.1", "fsr3"]]),
    combo("upscaling_quality", "FSR 3.1 quality", [["Native AA", "native"], ["Quality", "quality"],
        ["Balanced", "balanced"], ["Performance", "performance"]]),
    combo("sharpening", "Sharpening", [["Off", "off"], ["Low", "low"], ["Medium", "medium"],
        ["High", "high"], ["Maximum", "max"]]),
    combo("language", "Language", [["Automatic", "auto"], ["English (US)", "1"], ["English (UK)", "18"],
        ["Français", "2"], ["Español (España)", "3"], ["Español (Latinoamérica)", "20"],
        ["Deutsch", "4"], ["Italiano", "5"], ["Nederlands", "6"], ["Português (Portugal)", "7"],
        ["Português (Brasil)", "17"], ["Suomi", "12"], ["Svenska", "13"], ["Dansk", "14"], ["Norsk", "15"]]),
]
var online = [
    toggle("online", "Play online on the LBPPC server"),
    combo("discord", "Discord status", [["Off", "off"], ["Playing LittleBigPlanet 3", "launcher"],
        ["Playing and location", "game"]]),
    text("online_name", "Online name", "text", "3–16 letters, digits, hyphens or underscores."),
    text("password", "Password", "password")
]
var folders = [
    text("game", "Game folder", "folder"),
    text("update", "Update folder", "folder", "Optional"),
    text("dlc", "DLC folder", "folder", "Optional"),
    text("prepared", "Prepared files", "folder", "Contains boot-linked.bin and content.bin.")
]
var controls = [
    toggle("pad_background", "Controllers in the background"),
    toggle("mouse_create", "Mouse in Create mode"),
    toggle("local_coop", "Local co-op"),
    slider("gyro_sensitivity", "Gyro sensitivity", 0, 4, 0.05, 2)
]
var touch = [
    toggle("touch_pad", "Touch controller")
]
var touchEdit = [
    slider("touch_pad_opacity", "Opacity", 0, 100, 1, 0),
    slider("touch_pad_scale", "Size", 50, 150, 1, 0),
    slider("touch_pad_x", "Position X", -260, 260, 1, 0),
    slider("touch_pad_y", "Position Y", -160, 160, 1, 0)
]
var touchButtons = [
    { label: "Whole controller", value: -1 },
    { label: "Cross / Jump", value: 0 },
    { label: "Square / Popit", value: 2 }, { label: "Triangle", value: 3 },
    { label: "L1 / Switch", value: 4 },
    { label: "L2 / Left arm", value: 6 }, { label: "R2 / Right arm", value: 7 },
    { label: "Left stick / Walk", value: 8 },
    { label: "Options / Pause", value: 12 },
    { label: "D-pad up", value: 14 }, { label: "D-pad down", value: 15 },
    { label: "D-pad left", value: 16 }, { label: "D-pad right", value: 17 },
    { label: "Grab", value: 18 }, { label: "S-Launcher", value: 19 }
]
// Direct-manipulation touch editor: every control the editor can select, in TBA_*
// order. Rects mirror g_tb_rect in src/runtime_launcher_menu.c (1280x576 design
// space); sticks carry their circle centre and radius instead of a rect, and the
// art mirror flags reproduce bbport_overlay.cpp's UV flips.
var touchControls = [
    { index: 0, label: "Cross / Jump", art: "qrc:/touch-assets/jump.png", x: 1085, y: 392, w: 168, h: 168 },
    { index: 2, label: "Square / Popit", art: "qrc:/touch-assets/popit_menu.png", x: 900, y: 278, w: 118, h: 118 },
    { index: 3, label: "Triangle", art: "qrc:/touch-assets/T_button.png", x: 915, y: 433, w: 98, h: 98 },
    { index: 4, label: "L1 / Switch", art: "qrc:/touch-assets/switch2tinyt.png", x: 913, y: 136, w: 94, h: 94 },
    { index: 6, label: "L2 / Left arm", art: "qrc:/touch-assets/movearmL.png", x: 90, y: 78, w: 152, h: 152, flipY: true },
    { index: 7, label: "R2 / Right arm", art: "qrc:/touch-assets/movearmR.png", x: 1044, y: 78, w: 152, h: 152, rotate180: true },
    { index: 8, label: "Left stick / Walk", art: "qrc:/touch-assets/walk.png", x: 116.5, y: 289.3, w: 192, h: 192 },
    { index: 12, label: "Options / Pause", pill: true, x: 585, y: 0, w: 116, h: 36 },
    { index: 14, label: "D-pad up", art: "qrc:/touch-assets/D_U.png", x: 338, y: 52, w: 68, h: 68 },
    { index: 15, label: "D-pad down", art: "qrc:/touch-assets/D_D.png", x: 338, y: 163, w: 68, h: 68 },
    { index: 16, label: "D-pad left", art: "qrc:/touch-assets/D_L.png", x: 283, y: 108, w: 68, h: 68 },
    { index: 17, label: "D-pad right", art: "qrc:/touch-assets/D_R.png", x: 395, y: 108, w: 68, h: 68 },
    { index: 18, label: "Grab", art: "qrc:/touch-assets/crab.png", x: 1004, y: 316, w: 138, h: 138 },
    { index: 19, label: "S-Launcher", art: "qrc:/touch-assets/SLauncher.png", x: 1196, y: 27, w: 66, h: 66 }
]
var gameMenu = [
    combo("menu_style", "Menu colour theme", [["LBPPC (lime and blue)", "4"], ["Blueprint (blue)", "3"],
        ["Plain", "0"], ["Dark", "1"], ["Craft (paper)", "2"]],
        "Changes the colours and styling of the in-game menu."),
    slider("menu_scale", "Menu size", 60, 160, 1, 0)
]
var launcherAppearance = [
    combo("launcher_theme", "Launcher colour theme", [["LBP3 (lime and blue)", "lbp3"],
        ["Ocean", "ocean"], ["Berry", "berry"], ["Craft", "craft"]],
        "Changes the launcher background, panels, buttons, and accent colour."),
    combo("launcher_dark_mode", "Light / dark mode", [["Follow system", "system"],
        ["Dark", "dark"], ["Light", "light"]],
        "Follow the device setting, or force the launcher light or dark."),
    toggle("launcher_button_glow", "Glow buttons",
        "A soft grass-cyan aura around the buttons."),
    combo("launcher_button_color", "Button colour",
        [["Grass cyan", "default"], ["Lime", "lime"], ["Blue", "blue"], ["Teal", "teal"],
         ["Berry", "berry"], ["Orange", "orange"], ["Violet", "violet"]],
        "The flat button colour. Picking one turns the gradient off.",
        { "launcher_button_gradient": "none" }),
    combo("launcher_button_gradient", "Button gradient",
        [["None", "none"], ["Cyan to teal", "cyan"], ["Lime to green", "lime"],
         ["Blue to indigo", "blue"], ["Sunset", "sunset"], ["Berry", "berry"]],
        "A two-tone button. Picking one turns the flat colour off.",
        { "launcher_button_color": "default" }),
    slider("launcher_scale", "Launcher size", 70, 130, 5, 0)
]
var counters = [
    toggle("show_fps", "FPS"), toggle("show_frame_times", "Frame times"),
    toggle("show_fps_graph", "Frame time graph"), toggle("show_gpu", "GPU usage"),
    toggle("show_cpu", "CPU usage"), toggle("show_ram", "RAM usage")
]
var moreCounters = [
    toggle("show_latency", "Render latency"), toggle("show_vram", "VRAM"),
    toggle("show_vram_driver", "VRAM (driver)"), toggle("show_gpu_3d", "GPU 3D engine"),
    toggle("show_upscaling", "Upscaler"), toggle("show_ram_total", "Total RAM"),
    toggle("graph_game_frames", "Graph the game's own frames"), toggle("counter_colors", "Colour-coded values")
]
var extras = [
    toggle("recording", "Video recording (F9)"), toggle("record_generated", "Include generated frames"),
    toggle("bug_report", "F12 saves a bug report"), toggle("report_picture", "Include picture in report"),
    toggle("trophies", "Trophies"), toggle("save_chooser", "Save list with pictures"),
    toggle("mute_unfocused", "Mute in the background")
]
var diagnostics = [
    toggle("diag.frame_stats", "Frame log", "Frame rate, pacing and slow frames."),
    toggle("diag.profile", "Slow-frame profiler"),
    toggle("diag.positions", "Player positions", "Produces large logs."),
    toggle("diag.no_readback", "Skip slow GPU reads"),
    toggle("diag.toggles", "Optimization switches"),
    toggle("diag.friends_log", "Friends menu log"),
    toggle("diag.async_shaders", "Background shader builds"),
    toggle("diag.disable_smoke", "Disable smoke particles"),
    toggle("diag.disable_gas", "Hide gas clouds"),
    toggle("effect_capture", "Effect capture (F10)")
]
