from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "shadps4" / "video_core" / "renderer_vulkan" / "vk_draw_prep.cpp"
t = p.read_text(encoding="utf-8")
old = "cv.wait(lk, stop, [&] {"
if t.count(old) != 3:
    raise SystemExit("anchor: %d" % t.count(old))
t = t.replace(old, "Common::CondvarWait(cv, lk, stop, [&] {")
# CondvarWait takes (cv, lock, token, pred) and ends in '});' already, so the
# call sites need no further changes.
p.write_text(t, encoding="utf-8")
print("patched 3 stop-token waits")
