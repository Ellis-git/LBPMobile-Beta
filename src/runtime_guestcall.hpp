#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>

#if defined(__aarch64__) && (defined(__ANDROID__) || defined(__APPLE__))
#include "cpu/bbcpu.h"
extern "C" const char* runtime_thread_name(void);
extern "C" void runtime_thread_attach_host(const char* name);
#endif

template <typename T>
static inline uint64_t runtime_guest_arg(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(value));
    } else if constexpr (std::is_enum_v<T>) {
        return static_cast<uint64_t>(value);
    } else {
        static_assert(std::is_integral_v<T>, "guest callbacks need integer or pointer arguments");
        return static_cast<uint64_t>(value);
    }
}

template <typename Fn, typename... Args>
static inline auto runtime_call_guest(Fn fn, Args... args) -> decltype(fn(args...)) {
    using Result = decltype(fn(args...));
#if defined(__aarch64__) && (defined(__ANDROID__) || defined(__APPLE__))
    static_assert(sizeof...(Args) <= 6, "bbcpu guest-call bridge supports up to six arguments");
    if (fn && bbcpu_is_guest(reinterpret_cast<uintptr_t>(fn))) {
        if (std::strcmp(runtime_thread_name(), "host") == 0) runtime_thread_attach_host("callback");
        const std::array<uint64_t, sizeof...(Args)> guest_args{runtime_guest_arg(args)...};
        const uint64_t result = bbcpu_call(reinterpret_cast<uintptr_t>(fn),
                                           static_cast<int>(sizeof...(Args)), guest_args.data());
        if constexpr (std::is_void_v<Result>) return;
        else return static_cast<Result>(result);
    }
#endif
    return fn(args...);
}
