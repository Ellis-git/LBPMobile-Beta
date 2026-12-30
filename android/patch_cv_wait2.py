from pathlib import Path
root = Path(__file__).resolve().parent.parent

# The polyfill's stop_token has no C++20 condition_variable overload; use the
# project's Common::CondvarWait helper (which also exists on other platforms).
simple = {
    "gpu/shim/bbgpu.cpp": [
        ("cv_asio_req.wait(lock, stoken, [] { return asio_requests != 0; });",
         "Common::CondvarWait(cv_asio_req, lock, stoken, [] { return asio_requests != 0; });"),
    ],
    "gpu/shadps4/video_core/renderer_vulkan/vk_scheduler.cpp": [
        ("gw_cv.wait(lk, stoken, [this] { return !gw_queue.empty(); });",
         "Common::CondvarWait(gw_cv, lk, stoken, [this] { return !gw_queue.empty(); });"),
        ("recorder_cv.wait(lk, stoken, [this] { return !recorder_queue.empty(); });",
         "Common::CondvarWait(recorder_cv, lk, stoken, [this] { return !recorder_queue.empty(); });"),
        ("priority_pending_ops_cv.wait(lk, stoken,",
         "Common::CondvarWait(priority_pending_ops_cv, lk, stoken,"),
    ],
}
for rel, replacements in simple.items():
    p = root / rel
    t = p.read_text(encoding="utf-8")
    for old, new in replacements:
        if t.count(old) != 1:
            raise SystemExit("%s: %d for %s" % (rel, t.count(old), old[:50]))
        t = t.replace(old, new, 1)
    p.write_text(t, encoding="utf-8")
    print("patched", rel)

p = root / "gpu/shadps4/core/libraries/videoout/driver.cpp"
t = p.read_text(encoding="utf-8")
old = """            if (!swap_cv.wait(lock, token, [this] { return !swap_queue.empty(); })) {
                return;
            }
"""
new = """            Common::CondvarWait(swap_cv, lock, token,
                                [this] { return !swap_queue.empty() || token.stop_requested(); });
            if (token.stop_requested()) {
                return;
            }
"""
if t.count(old) != 1:
    raise SystemExit("driver.cpp anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("patched driver.cpp")
