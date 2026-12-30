#!/usr/bin/env python3
"""Prepare the PC-side game outputs and write the files LBPPC's Android app reads.

The prep step is the same one run.py does on Windows; only the paths in the
resulting lbppc.args / lbppc.env are changed to those inside the emulator.

usage:
  python prepare_android.py --smoke        # only the --vulkan-only arguments
  python prepare_android.py                # full game: run the prep scripts too
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "android" / "prepared" / "out"
FILES = ROOT / "android" / "files"
GAME = Path(r"D:\LittleBigPlanet 3 - [US] [EN] [1.28]")

# Inside the emulator.
D_GAME = "/data/local/tmp/lbppc/game"
D_OUT = "/data/local/tmp/lbppc/out"
D_USER = "/data/data/com.lbpmobile.lbp3/files/user"


def script(name, *args):
    subprocess.run([sys.executable, str(ROOT / "scripts" / name), *(str(a) for a in args)],
                   cwd=ROOT, check=True)


def write(args, env):
    FILES.mkdir(parents=True, exist_ok=True)
    (FILES / "lbppc.args").write_text("".join(a + "\n" for a in args), encoding="utf-8")
    (FILES / "lbppc.env").write_text("".join(k + "=" + v + "\n" for k, v in env.items()), encoding="utf-8")
    print("wrote", FILES / "lbppc.args", "(%d arguments)" % len(args))
    print("wrote", FILES / "lbppc.env", "(%d settings)" % len(env))


def main():
    if "--smoke" in sys.argv:
        write(["--vulkan-only"], {})
        return
    if not (GAME / "eboot.bin").is_file():
        sys.exit("No eboot.bin in %s" % GAME)
    OUT.mkdir(parents=True, exist_ok=True)
    # run.py's setup, verbatim (no separate update: this dump already is 1.28).
    script("prepare.py", GAME, "--out", OUT)
    plugins = sorted(p.name for p in (GAME / "gamedata_orbis" / "spu").glob("*.prx"))
    script("link_modules.py", GAME, "--out", OUT, "--modules", "libc.prx", "libSceFios2.prx",
           *("gamedata_orbis/spu/" + p for p in plugins))
    script("content_profile.py", GAME, "--out", OUT)
    script("quit_menu.py", GAME, "--out", OUT)

    args = [D_OUT + "/boot-linked.bin", "--content-profile", D_OUT + "/content.bin",
            "--app0", D_GAME, "--user", D_USER, "--timeout", "0"]

    env = {
        "LBPPC_EXACT_MATH": "1",             # the AVD's host CPU is Intel, the game was made on AMD
        "LBPPC_LOW_BASE": "0x400000",        # the SPU code keeps pointers to the image in 32 bits
        "BB_DRAW_PIPE": "0",
        "BB_PREP_WORKERS": "0",
        "LBPPC_LBP_CAMERA": "1",
        "LBPPC_NO_BUFFER_IMAGE_INVALIDATE": "1",
        "DISABLE_VK_LAYER_VALVE_steam_fossilize_1": "1",
        "BB_GPU_USER_DIR": D_USER,
        "HOME": "/data/data/com.lbpmobile.lbp3/files",
        "TMPDIR": "/data/local/tmp",
    }
    if (OUT / "file_edits.bin").is_file():
        env["LBPPC_FILE_EDITS"] = D_OUT + "/file_edits.bin"
    if (OUT / "voice_fallback.txt").is_file():
        env["LBPPC_VOICE_FALLBACK_GUIDS"] = (OUT / "voice_fallback.txt").read_text(encoding="utf-8").strip()
    try:
        for module in json.loads((OUT / "link.json").read_text(encoding="utf-8")).get("modules", []):
            if str(module.get("file", "")).endswith("/spu.prx"):
                env["LBPPC_SPU_PRX_BASE"] = str(module["base"])
    except (OSError, ValueError, KeyError):
        pass
    icon = ROOT / "launcher" / "assets" / "logo-128.rgba"
    if icon.is_file():
        env["LBPPC_ICON"] = "/data/local/tmp/lbppc/logo-128.rgba"
    write(args, env)


if __name__ == "__main__":
    main()
