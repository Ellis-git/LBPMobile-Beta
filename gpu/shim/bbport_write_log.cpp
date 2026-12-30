// SPDX-License-Identifier: GPL-2.0-or-later
#include "bbport_write_log.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#undef near
#elif defined(__APPLE__)
#include <signal.h>
#include <unistd.h>
#else
#include <ucontext.h>
#include <unistd.h>
#endif
#include "bbport_toggles.h"
#ifdef _WIN32
extern "C" __thread sigjmp_buf* runtime_driver_fault_recover; // src/runtime_memory.c, probe.c's handler
#endif

namespace BbWriteLog {
namespace {
struct Entry {
    std::uint64_t address, size, first, timestamp_ns;
    std::uint32_t source, tid;
};
constexpr std::size_t Size = 1 << 20;
std::array<Entry, Size> ring;
std::atomic<std::uint64_t> head{0};
// Writes that contained the suspicious qword (see Note), with the exact address.
std::array<Entry, 256> hits;
std::atomic<std::uint64_t> hits_head{0};
constexpr std::uint64_t Pattern = 0x0000005300000000ull;

std::uint64_t MonotonicNs() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

template <std::size_t N>
void Push(std::array<Entry, N>& r, std::atomic<std::uint64_t>& h, const Entry& e) {
    r[h.fetch_add(1, std::memory_order_relaxed) % r.size()] = e;
}
} // namespace

void Record(std::uint64_t address, const void* data, std::uint64_t size, Source source);

int Mode() {
    static const int mode = [] {
        const char* env = std::getenv("BB_WRITE_LOG");
        return env ? std::atoi(env) : 0;
    }();
    return mode;
}

bool Enabled() {
    return Mode() == 1;
}

void NoteIntent(std::uint64_t address, const void* data, std::uint64_t size, Source source) {
    if (Mode() != 2) {
        return;
    }
    const std::uint64_t v = (data && size >= 8) ? *static_cast<const std::uint64_t*>(data) : 0;
    const Entry e{address, size, v, MonotonicNs(), static_cast<std::uint32_t>(source),
#ifdef _WIN32
                  static_cast<std::uint32_t>(GetCurrentThreadId()),
#else
                  static_cast<std::uint32_t>(gettid()),
#endif
    };
    Push(ring, head, e);
}

void Note(std::uint64_t address, const void* data, std::uint64_t size, Source source) {
    if (Mode() == 0) {
        return;
    }
    const auto now = MonotonicNs();
#ifdef _WIN32
    const auto tid = static_cast<std::uint32_t>(GetCurrentThreadId());
#else
    const auto tid = static_cast<std::uint32_t>(gettid());
#endif
    const std::uint64_t v = (data && size >= 8) ? *static_cast<const std::uint64_t*>(data) : 0;
    const Entry e{address, size, v, now, static_cast<std::uint32_t>(source), tid};
    Push(ring, head, e);
    for (std::uint64_t at = 0; at + 8 <= size; at += 8) {
        std::uint64_t value = 0;
        std::memcpy(&value, static_cast<const char*>(data) + at, 8);
        if (value == Pattern) {
            Entry hit = e;
            hit.address = address + at;
            hit.first = v;
            Push(hits, hits_head, hit);
        }
    }
}
} // namespace BbWriteLog

extern "C" void bbgpu_dump_guest_writes(void* ucontext) {
    using namespace BbWriteLog;
    if (Mode() == 0) {
        return;
    }
#if defined(_WIN32)
    // The loader passes EXCEPTION_POINTERS (see signal_context.cpp).
    const CONTEXT* c = static_cast<const EXCEPTION_POINTERS*>(ucontext)->ContextRecord;
    const std::uint64_t regs[] = {c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->R14, c->R15};
    const char* names[] = {"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r14", "r15"};
    for (int i = 0; i < 8; ++i) {
        std::fprintf(stderr, "Write log: %s=%#llx\n", names[i], (unsigned long long)regs[i]);
    }
    const char* sources[] = {"backing",      "WriteData",           "fence",
                             "EOP (decoded)", "WriteData (decoded)", "EOS (decoded)"};
    const std::uint64_t now = MonotonicNs();
    const auto print = [&](const Entry& e, const char* what) {
        std::fprintf(stderr,
                     "Write log: %s %s %#llx +%llu first %#llx tid %u, %.3f s before the fault\n",
                     what, e.source < 6 ? sources[e.source] : "?", (unsigned long long)e.address,
                     (unsigned long long)e.size, (unsigned long long)e.first, e.tid,
                     double(now - e.timestamp_ns) / 1.0e9);
    };
    const std::uint64_t nh = hits_head.load();
    for (std::uint64_t i = nh > hits.size() ? nh - hits.size() : 0; i < nh; ++i) {
        print(hits[i % hits.size()], "pattern");
    }
    const std::uint64_t block = regs[0];
    for (std::uint64_t at = block - 0x30; at < block + 0x60; at += 8) {
        std::uint64_t value = 0;
        std::memcpy(&value, reinterpret_cast<const void*>(at), 8);
        std::fprintf(stderr, "Write log: [%#llx] = %#llx\n", (unsigned long long)at,
                     (unsigned long long)value);
    }
    {
        const std::uint64_t n = head.load();
        int shown = 0;
        for (std::uint64_t i = n; i-- > (n > Size ? n - Size : 0) && shown < 200;) {
            const Entry& e = ring[i % Size];
            if (e.address + e.size > block - 0x30 && e.address < block + 0x60) {
                print(e, "in block");
                ++shown;
            }
        }
        shown = 0;
        for (std::uint64_t i = n; i-- > (n > Size ? n - Size : 0) && shown < 40;) {
            const Entry& e = ring[i % Size];
            if (e.first == 0x53 || (e.first >> 32) == 0x53) {
                print(e, "value 0x53");
                ++shown;
            }
        }
    }
    std::fprintf(stderr, "Write log: %llu writes logged\n", (unsigned long long)head.load());
#else
    (void)ucontext;
#endif
}

namespace BbCompileLog {
namespace {
struct Slot {
    std::atomic<bool> taken{false};
    std::atomic<bool> filled{false};
    std::uint32_t tid;
    std::uint64_t started_ns;
    char text[192];
};
std::array<Slot, 16> slots;
std::atomic<std::uint64_t> started{0};
} // namespace

int Begin(const char* kind, const char* what) {
    started.fetch_add(1, std::memory_order_relaxed);
    for (int i = 0; i < int(slots.size()); ++i) {
        bool expected = false;
        if (slots[i].taken.compare_exchange_strong(expected, true, std::memory_order_acquire)) {
            Slot& s = slots[i];
#ifdef _WIN32
            s.tid = static_cast<std::uint32_t>(GetCurrentThreadId());
#else
            s.tid = static_cast<std::uint32_t>(gettid());
#endif
            s.started_ns = BbWriteLog::MonotonicNs();
            std::snprintf(s.text, sizeof(s.text), "%s %s", kind, what ? what : "?");
            s.filled.store(true, std::memory_order_release);
            return i;
        }
    }
    return -1;
}

void End(int slot) {
    if (slot < 0 || slot >= int(slots.size())) {
        return;
    }
    slots[slot].filled.store(false, std::memory_order_relaxed);
    slots[slot].taken.store(false, std::memory_order_release);
}

namespace {
std::atomic<unsigned> compiler_faults{0};
}

bool GuardedCompile(void (*fn)(void*), void* ctx) {
#ifdef _WIN32
    sigjmp_buf fault;
    sigjmp_buf* old = runtime_driver_fault_recover;
    runtime_driver_fault_recover = &fault;
    if (sigsetjmp(fault, 1) == 0) {
        fn(ctx);
        runtime_driver_fault_recover = old;
        return true;
    }
    runtime_driver_fault_recover = old;
    compiler_faults.fetch_add(1, std::memory_order_relaxed);
    std::printf("GPU compiler fault: recovered (the game may be unstable).\n");
    return false;
#else
    /* Android/iOS (POSIX): probe.c's fault handler has no recovery point for
       runtime_driver_fault_recover, so a fault inside the driver's compiler ends
       the process with its own "Host fault" report rather than being caught here.
       The build therefore either ran to completion - report no compiler fault -
       or killed the process; returning true unconditionally made every pipeline
       "faulted", left them all empty, and showed only the overlay on a black
       screen (no game draws at all). */
    fn(ctx);
    return false;
#endif
}

unsigned FaultCount() {
    return compiler_faults.load(std::memory_order_relaxed);
}

void Dump(const char* reason) {
    const std::uint64_t now = BbWriteLog::MonotonicNs();
    std::fprintf(stderr, "Compile log: %s (%llu started)\n", reason ? reason : "?",
                 (unsigned long long)started.load(std::memory_order_relaxed));
    for (const Slot& s : slots) {
        if (!s.filled.load(std::memory_order_acquire)) {
            continue;
        }
        const double age = double(now - s.started_ns) / 1.0e9;
        std::fprintf(stderr, "Compile log: tid %u for %.3f s: %s\n", s.tid, age, s.text);
    }
}
} // namespace BbCompileLog

extern "C" void bbgpu_report_compiles(void) {
    BbCompileLog::Dump("crash");
}