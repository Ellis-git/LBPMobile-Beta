// bbport (Android): NDK libc++ omits jthread/stop_token and atomic_ref.
// The project's own polyfill supplies the first two; this adds the small
// atomic_ref subset the texture cache uses. Force-included on Android.
#pragma once
#ifdef __ANDROID__
#include "../shadps4/common/polyfill_thread.h"

#ifndef __cpp_lib_atomic_ref
#include <atomic>
namespace std {
template <class T>
class atomic_ref {
public:
    explicit atomic_ref(T& value) noexcept : ptr_(&value) {}
    T load(memory_order = memory_order_seq_cst) const noexcept {
        return __atomic_load_n(ptr_, __ATOMIC_SEQ_CST);
    }
    void store(T value, memory_order = memory_order_seq_cst) const noexcept {
        __atomic_store_n(ptr_, value, __ATOMIC_SEQ_CST);
    }
    T exchange(T value, memory_order = memory_order_seq_cst) const noexcept {
        return __atomic_exchange_n(ptr_, value, __ATOMIC_SEQ_CST);
    }
    T operator=(T value) const noexcept { store(value); return value; }
    operator T() const noexcept { return load(); }

private:
    T* ptr_;
};
} // namespace std
#endif
#endif
