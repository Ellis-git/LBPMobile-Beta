// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#if defined(__x86_64__) || defined(_M_X64)
#define ARCH_X86_64 1
#elif defined(__aarch64__) || defined(_M_ARM64)
#define ARCH_ARM64 1
#endif

#ifdef __cplusplus
#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace Common {

inline void SpinPause() noexcept {
#if defined(ARCH_X86_64)
#if defined(_MSC_VER)
    _mm_pause();
#else
    asm volatile("pause" ::: "memory");
#endif
#elif defined(ARCH_ARM64)
#if defined(_MSC_VER)
    __yield();
#else
    asm volatile("yield" ::: "memory");
#endif
#endif
}

} // namespace Common
#endif
