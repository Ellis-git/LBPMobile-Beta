from pathlib import Path
p = Path(__file__).resolve().parent.parent / "gpu" / "shadps4" / "core" / "libraries" / "avplayer" / "avplayer_source.h"
t = p.read_text(encoding="utf-8")
old = """    template <class Pred>
    bool Wait(std::stop_token stop, Pred pred) {
        std::unique_lock lock(m_mutex);
        return m_cv.wait(lock, std::move(stop), std::move(pred));
    }
"""
new = """    template <class Pred>
    bool Wait(std::stop_token stop, Pred pred) {
        std::unique_lock lock(m_mutex);
        // The NDK's libc++ has no stop-token overload of condition_variable::wait.
        Common::CondvarWait(m_cv, lock, stop, [&] { return pred() || stop.stop_requested(); });
        return stop.stop_requested();
    }
"""
if t.count(old) != 1:
    raise SystemExit("anchor: %d" % t.count(old))
p.write_text(t.replace(old, new, 1), encoding="utf-8")
print("EventCV::Wait patched")
